// Creates the classic Macintosh Memory Manager types (Inside Macintosh / MacTypes.h) in /MacTypes:
//   typedef char  *Ptr;      typedef Ptr *Handle;     typedef long Size;
//   typedef short OSErr;     typedef unsigned long ResType;   (FourCharCode)
// and applies the Toolbox prototypes to the game's ported Memory / Resource Manager routines.
// The argument layout of every routine was checked in the listing (all pointers/sizes are 4-byte
// stack arguments, GetResource's id is a 2-byte short at +12). Results that callers seemed to use
// from void routines are only D0 passed through in tail position.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyMacMemoryTypes extends GhidraScript {
    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/MacTypes");
    DataType VOID = VoidDataType.dataType, ptr, handle, size, oserr, restype, cvoidp, longT, shortT;

    DataType td(String name, DataType base, String comment) {
        TypedefDataType t = new TypedefDataType(cat, name, base, dtm);   // (typedefs carry no description)
        return dtm.addDataType(t, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        longT = LongDataType.dataType.clone(dtm);
        shortT = ShortDataType.dataType.clone(dtm);
        ptr = td("Ptr", new PointerDataType(CharDataType.dataType, 4, dtm), "Pointer to a nonrelocatable block (Memory Manager)");
        handle = td("Handle", new PointerDataType(ptr, 4, dtm), "Pointer to a master pointer of a relocatable block (Memory Manager)");
        size = td("Size", longT, "Block size in bytes (Memory Manager)");
        oserr = td("OSErr", shortT, "Toolbox result code, 0 = noErr");
        restype = td("ResType", UnsignedLongDataType.dataType.clone(dtm), "Four-character resource type (FourCharCode)");
        cvoidp = new PointerDataType(VOID, 4, dtm);
        DataType handlePtr = new PointerDataType(handle, 4, dtm);
        println("long is " + longT.getLength() + " bytes, short " + shortT.getLength() + ", Handle " + handle.getLength());

        sig("NewHandle", handle, "byteCount", size);
        sig("DisposeHandle", VOID, "h", handle);
        sig("SetHandleSize", VOID, "h", handle, "newSize", size);
        sig("ReallocHandle", VOID, "h", handle, "byteCount", size);
        sig("EmptyHandle", VOID, "h", handle);
        sig("HLock", VOID, "h", handle);
        sig("HUnlock", VOID, "h", handle);
        sig("HPurge", VOID, "h", handle);
        sig("HNoPurge", VOID, "h", handle);
        sig("NewPtr", ptr, "byteCount", size);
        sig("DisposePtr", VOID, "p", ptr);
        sig("GetPtrSize", size, "p", ptr);
        sig("HandToHand", oserr, "theHndl", handlePtr);
        sig("PtrToHand", oserr, "srcPtr", cvoidp, "dstHndl", handlePtr, "size", longT);
        sig("PtrAndHand", oserr, "ptr1", cvoidp, "hand2", handle, "size", longT);
        sig("HandAndHand", oserr, "hand1", handle, "hand2", handle);
        sig("BlockMove", VOID, "srcPtr", cvoidp, "destPtr", cvoidp, "byteCount", size);
        sig("GetResource", handle, "theType", restype, "theID", shortT);
        sig("LoadResource", VOID, "theResource", handle);
        sig("ReleaseResource", VOID, "theResource", handle);
        sig("Munger", longT, "h", handle, "offset", longT, "ptr1", cvoidp, "len1", longT, "ptr2", cvoidp, "len2", longT);
    }

    void sig(String name, DataType ret, Object... params) throws Exception {
        Function f = null;
        for (Function g : currentProgram.getFunctionManager().getFunctions(true))
            if (g.getName().equals(name)) { f = g; break; }
        if (f == null) { println("missing: " + name); return; }
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++)
            p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) { println("FAILED " + name + ": " + cmd.getStatusMsg()); return; }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter q : f.getParameters()) b.append(" ").append(q.getName()).append("@").append(q.getVariableStorage());
        println(b.toString());
    }
}
