// Removes the decompiler warning "Globals starting with '_' overlap smaller symbols at the same address". The warning
// comes from one 4-byte (clr.l) or 2-byte (clr.w) access spanning two smaller globals; the decompiler then invents a
// merged "_name". The pairs are really Points, so they are typed as such:
//   0x381E2 gMouseDX / gMouseDY      -> Point gMouseDelta    (h = dx, v = dy: mouse motion accumulated by the IKBD handler)
//   0x381E6 gMouseX / gMouseY        -> Point gMousePos      (h = x, v = y: mouse position, clamped to the screen)
//   0x381EA gCursorLeft / gCursorTop -> Point gCursorTopLeft (top-left of the drawn cursor = position - hot spot)
//   0x37418 errno                    -> short (it had no data type; every write is move.w)
//   0x38202 gCursorShielded          -> struct CursorShield {byte shielded; byte pad;}: ShieldCursor / UnshieldCursor
//                                       write and test the byte (st / tst.b), InitMouseDriver clears both with clr.w
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class FixMergedGlobals extends GhidraScript {
    DataType point;
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes("Point", l);
        for (DataType t : l) if (t.getLength() == 4 && t instanceof Structure) point = t;
        if (point == null) throw new Exception("Point missing");
        pair(0x381E2, "gMouseDelta", "gMouseDX", "gMouseDY", "mouse motion accumulated by the IKBD packet handler (h = dx, v = dy)");
        pair(0x381E6, "gMousePos", "gMouseX", "gMouseY", "mouse position in screen pixels (h = x 0..319, v = y 0..199)");
        pair(0x381EA, "gCursorTopLeft", "gCursorLeft", "gCursorTop", "top-left of the drawn cursor sprite (position - hot spot)");
        retype(0x37418, ShortDataType.dataType, "errno", "MWC libc errno (int); set by read / write / the maths routines");
        StructureDataType cs = new StructureDataType(new CategoryPath("/Pirates"), "CursorShield", 0, dtm);
        cs.add(ByteDataType.dataType, "shielded", "0xFF while ShieldCursor has the cursor hidden for drawing (st / tst.b)");
        cs.add(ByteDataType.dataType, "pad", "always 0; InitMouseDriver clears both bytes with one clr.w");
        cs.setDescription("gCursorShielded: the shield flag plus the pad byte the clr.w also clears - FixMergedGlobals.java");
        DataType cst = dtm.addDataType(cs, DataTypeConflictHandler.REPLACE_HANDLER);
        retype(0x38202, cst, "gCursorShielded", "CursorShield: .shielded = 0xFF while drawing over the cursor; cleared by InitMouseDriver (clr.w)");
        println("merged globals typed");
    }
    void pair(long off, String name, String a, String b, String cmt) throws Exception {
        Address ad = toAddr(off);
        Data d = getDataAt(ad);
        if (d != null && d.getDataType().isEquivalent(point) && name.equals(d.getLabel())) { println(name + " already done"); return; }
        clearListing(ad, ad.add(3));
        createData(ad, point);
        SymbolTable st = currentProgram.getSymbolTable();
        for (String old : new String[]{a, b})
            for (Symbol s : st.getGlobalSymbols(old)) s.delete();
        createLabel(ad, name, true, SourceType.USER_DEFINED);
        setPlateComment(ad, name + ": " + cmt + " (was " + a + " / " + b + ") - FixMergedGlobals.java");
    }
    void retype(long off, DataType t, String name, String cmt) throws Exception {
        Address ad = toAddr(off);
        clearListing(ad, ad.add(t.getLength() - 1));
        createData(ad, t);
        Symbol s = getSymbolAt(ad);
        if (s == null || !name.equals(s.getName())) createLabel(ad, name, true, SourceType.USER_DEFINED);
        setEOLComment(ad, cmt);
    }
}
