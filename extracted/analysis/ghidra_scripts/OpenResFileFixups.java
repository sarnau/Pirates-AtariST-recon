// Run after DecryptOpenResFile.java. Repairs the flow of OpenResFile (PIRATES.DAT) so the
// decompiler follows the real path: the self-patched BRA at 0x28682, the trampoline at
// 0x2857c, and DiskProtectionCheck returning 16 bytes past its call site. Also adds the
// resource-map types, prototypes and names. Safe to run more than once.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.util.parser.FunctionSignatureParser;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class OpenResFileFixups extends GhidraScript {
    void proto(long a, String name, String sig, boolean purge0) throws Exception {
        Function f = getFunctionAt(toAddr(a));
        if (f == null) { disassemble(toAddr(a)); f = createFunction(toAddr(a), name); }
        f.setName(name, SourceType.USER_DEFINED);
        FunctionDefinitionDataType d = new FunctionSignatureParser(currentProgram.getDataTypeManager(), null).parse(f.getSignature(), sig);
        new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED).applyTo(currentProgram, monitor);
        if (purge0) f.setStackPurgeSize(0);
    }

    DataType struct(DataTypeManager dtm, CategoryPath cp, String name, Object... fields) {
        StructureDataType s = new StructureDataType(cp, name, 0);
        for (int i = 0; i < fields.length; i += 3) s.add((DataType) fields[i], (String) fields[i+1], (String) fields[i+2]);
        return dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cp = new CategoryPath("/Pirates");
        DataType L = LongDataType.dataType, S = ShortDataType.dataType;
        DataType H = struct(dtm, cp, "ResHeader", L, "dataOffset", null, L, "mapOffset", null, L, "dataLength", null, L, "mapLength", null);
        DataType TE = struct(dtm, cp, "ResTypeEntry", DWordDataType.dataType, "type", "4-char type code",
                             S, "countMinus1", null, S, "refListOffset", "from the type list (map+28)");
        struct(dtm, cp, "ResRefEntry", S, "id", null, S, "nameOffset", null, ByteDataType.dataType, "attributes", "0x04 = resPreload",
               new ArrayDataType(ByteDataType.dataType, 3, 1), "dataOffset24", null, DWordDataType.dataType, "handle", null);
        DataType M = struct(dtm, cp, "ResMap", H, "header", "copy of the file header",
               new PointerDataType(VoidDataType.dataType), "next", "next open resource file",
               S, "fileRef", "GEMDOS handle", S, "fileIndex", "0 APIRATES, 1 BPIRATES",
               S, "typeListOffset", null, S, "nameListOffset", null, S, "numTypesMinus1", "type list starts here (+28)",
               new ArrayDataType(TE, 1, 8), "types", "numTypesMinus1+1 entries");

        // stale functions that split OpenResFile
        for (long a : new long[]{0x2857c, 0x2869c, 0x287a6}) {
            Function f = getFunctionAt(toAddr(a));
            if (f != null) removeFunction(f);
        }
        createLabel(toAddr(0x2857c), "trampoline_to_diskcheck", true);
        createLabel(toAddr(0x2869c), "diskcheck_retry", true);
        createLabel(toAddr(0x287a6), "AfterDiskCheck_WipeProtection", true);
        for (long a : new long[]{0x28682, 0x2857c, 0x286e4})
            getInstructionAt(toAddr(a)).setFlowOverride(FlowOverride.BRANCH);
        getInstructionAt(toAddr(0x286c2)).setFallThrough(toAddr(0x286d8));
        setEOLComment(toAddr(0x286c2), "returns to 0x286d8 (ret+16); fall-through overridden");

        proto(0x1f37a, "DiskProtectionCheck", "long DiskProtectionCheck(void)", true);
        proto(0x1f4c2, "VerifyLoaderVectors_A", "void VerifyLoaderVectors_A(void)", true);
        proto(0x1f538, "VerifyLoaderVectors_B", "void VerifyLoaderVectors_B(void)", true);
        proto(0x28d78, "ClearTraceVector", "void ClearTraceVector(void)", true);
        proto(0x286e8, "DecryptOpenResFile", "void DecryptOpenResFile(void)", true);
        getFunctionAt(toAddr(0x286e8)).setComment("key passed in D6 (disk-check result)");
        proto(0x30f3e, "open", "int open(char* name, int mode)", false);
        proto(0x30fa2, "read", "int read(int fd, void* buf, int count)", false);
        proto(0x30f16, "lseek", "long lseek(int fd, long offset, int whence)", false);
        proto(0x30dc2, "close", "int close(int fd)", false);
        proto(0x29628, "NewPtr", "void* NewPtr(long size)", false);
        proto(0x28b36, "LoadPreloadResource", "void LoadPreloadResource(ResRefEntry* ref, ResMap* map)", false);
        proto(0x285c6, "OpenResFile", "int OpenResFile(int fileIndex)", false);

        Function f = getFunctionAt(toAddr(0x285c6));
        AddressSet body = new AddressSet(f.getBody());
        body.add(toAddr(0x2857c), toAddr(0x2857f));
        body.add(toAddr(0x28686), toAddr(0x286e7));
        body.add(toAddr(0x28786), toAddr(0x2896d));
        f.setBody(body);
        for (Variable v : f.getStackFrame().getStackVariables())
            if (v.getStackOffset() == -0x14) { v.setDataType(H, true, true, SourceType.USER_DEFINED); v.setName("hdr", SourceType.USER_DEFINED); }

        createLabel(toAddr(0x377fe), "gResFileNames", true);
        createLabel(toAddr(0x32012), "gResFileList", true);
        clearListing(toAddr(0x32012), toAddr(0x32015));
        createData(toAddr(0x32012), new PointerDataType(M));
        setPlateComment(toAddr(0x285c6),
            "int OpenResFile(int fileIndex): open APIRATES.REZ (0) or BPIRATES.REZ (1) from gResFileNames.\n"
          + "Reads the 16-byte resource header, allocates mapLength, reads the map, fills the map's\n"
          + "header copy / next / fileRef / fileIndex, pushes it on gResFileList, then loads every\n"
          + "resource with the resPreload attribute (0x04). Returns 1, or 0 on error.\n"
          + "First call (fileIndex 0): code-CRC self-patch at 0x28682, vector check A, track-79 disk\n"
          + "check, DecryptOpenResFile(key), wipe, backup-disk prompt, check B. The bytes marked\n"
          + "'decrypted' were patched into this database by DecryptOpenResFile.java; on disk they are\n"
          + "encrypted (stored value in each EOL comment).");
        println("OpenResFile fixups applied; body " + f.getBody());
    }
}
