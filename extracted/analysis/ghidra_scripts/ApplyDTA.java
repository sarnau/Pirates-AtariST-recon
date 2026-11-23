// GEMDOS disk transfer address: struct DTA (44 bytes), as filled by Fsfirst / Fsnext.
//   +0  d_reserved[21]   used by GEMDOS between Fsfirst and Fsnext
//   +21 d_attrib         file attributes
//   +22 d_time, +24 d_date (DOS format)
//   +26 d_length         file size
//   +30 d_fname[14]      "NAME.EXT"
// Users: the Fsetdta stub (ApplyGemdosBiosStubs.java), ReadSaveFileInfo(DTA *dta, ...) (opens dta->d_fname),
// the local DTAs of FileExists (fp - 0x2E) and ScanSaveFiles. Run after ApplyGemdosBiosStubs.java / ApplyFileList.java.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyDTA extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType u8 = ByteDataType.dataType, us = UnsignedShortDataType.dataType, ch = CharDataType.dataType;
        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "DTA", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(u8, 21, 1, dtm), 21, "d_reserved", "GEMDOS search state");
        s.add(u8, 1, "d_attrib", "file attributes");
        s.add(us, 2, "d_time", "DOS time");
        s.add(us, 2, "d_date", "DOS date");
        s.add(UnsignedLongDataType.dataType, 4, "d_length", "file size");
        s.add(new ArrayDataType(ch, 14, 1, dtm), 14, "d_fname", "NAME.EXT");
        s.setDescription("GEMDOS disk transfer address (Fsetdta / Fsfirst / Fsnext) - ApplyDTA.java");
        DataType dta = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (dta.getLength() != 44) throw new Exception("DTA is " + dta.getLength());
        DataType dtaP = new PointerDataType(dta, 4, dtm);

        // Fsetdta stub: its only parameter (custom storage Stack[0x2])
        Function fs = getFunctionAt(toAddr(0xF00100L + 4 * 0x1A));
        Parameter p = fs.getParameter(0);
        p.setDataType(dtaP, SourceType.USER_DEFINED);
        p.setName("dta", SourceType.USER_DEFINED);

        // ReadSaveFileInfo(DTA *dta, short withInfo)
        Function r = getFunctionAt(toAddr(0x25710L));
        r.getParameter(0).setDataType(dtaP, SourceType.USER_DEFINED);
        r.setComment(r.getComment().replace("Opens the DTA's file (dta + 0x1E)", "Opens dta->d_fname"));

        // local DTAs
        frameVar(getFunctionAt(toAddr(0x259BCL)), -0x32, "dta", dta);
        frameVar(getFunctionAt(toAddr(0x25932L)), -0x36, "dta", dta);
        println(fs.getPrototypeString(false, false) + " / " + r.getPrototypeString(false, false));
    }

    void frameVar(Function f, int off, String name, DataType t) throws Exception {
        StackFrame fr = f.getStackFrame();
        for (int o = off; o < off + t.getLength(); o++) { Variable v = fr.getVariableContaining(o); if (v != null) fr.clearVariable(v.getStackOffset()); }
        fr.createVariable(name, off, t, SourceType.USER_DEFINED);
    }
}
