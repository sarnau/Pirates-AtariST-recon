// Cursor shielding around low-level drawing.
//   void ShieldCursor(Rect *r /* A0 */)   0x2fa8e - register argument: a SCREEN-coordinate Rect in A0. Callers push
//        left, top, right, bottom with one movem and pass sp (DrawLineLow, CopyBitsLow ...); FillRectLow points A0
//        at its own (left, top, right, bottom) arguments. If the cursor is visible (gCursorHideLevel == 0) and the
//        area it occupies - x (gCursorLeft & ~15) - 16 .. + 48 (16-pixel chunks), y gCursorTop - 16 .. + 36 -
//        overlaps r, it calls HideCursor and sets gCursorShielded.
//   void UnshieldCursor(void)              0x2fafa - if gCursorShielded: clear it and ShowCursor.
// Globals: gCursorLeft 0x381EA / gCursorTop 0x381EC (short: top-left of the cursor image = mouse - hotspot, set by
//   SaveUnderCursor), gCursorHideLevel 0x38200 (short: HideCursor ++, ShowCursor --, redraws at 0),
//   gCursorShielded 0x38202 (byte: 0xFF while ShieldCursor has the cursor hidden).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyCursorShield extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType rect = dtm.getDataType(new CategoryPath("/MacTypes"), "Rect");
        if (rect == null) throw new Exception("run ApplyHandleFunctions.java first");
        DataType rectp = new PointerDataType(rect, 4, dtm);
        DataType shortT = ShortDataType.dataType.clone(dtm);

        Object[][] g = {
            {0x381EAL, "gCursorLeft", shortT, "screen x of the cursor image's left edge (mouse x - hotspot), set by SaveUnderCursor"},
            {0x381ECL, "gCursorTop", shortT, "screen y of the cursor image's top edge (mouse y - hotspot), set by SaveUnderCursor"},
            {0x38200L, "gCursorHideLevel", shortT, "HideCursor increments, ShowCursor decrements; the cursor is drawn at 0"},
            {0x38202L, "gCursorShielded", ByteDataType.dataType, "0xFF while ShieldCursor has hidden the cursor; UnshieldCursor shows it again"}};
        for (Object[] x : g) {
            Address a = toAddr((Long) x[0]);
            DataType t = (DataType) x[2];
            clearListing(a, a.add(t.getLength() - 1));
            createData(a, t);
            Symbol s = getSymbolAt(a);
            if (s != null && s.getSource() != SourceType.DEFAULT) s.setName((String) x[1], SourceType.USER_DEFINED);
            else createLabel(a, (String) x[1], true, SourceType.USER_DEFINED);
            setEOLComment(a, (String) x[3]);
        }

        Function sh = getFunctionAt(toAddr(0x2FA8EL));
        if (sh == null || !sh.getName().equals("ShieldCursor")) throw new Exception("ShieldCursor not at 0x2fa8e");
        Register a0 = currentProgram.getRegister("A0");
        ParameterImpl p = new ParameterImpl("r", rectp, a0, currentProgram, SourceType.USER_DEFINED);
        sh.updateFunction(null, new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, p);
        String cur = sh.getComment();
        if (cur == null || !cur.startsWith("Registers"))   // ApplyBlitRegisters owns the full register map
            sh.setComment("Hides the cursor if it is visible and the area it occupies (16-pixel chunks round gCursorLeft/Top) overlaps "
                + "the screen rectangle r, passed in A0; sets gCursorShielded. Pair with UnshieldCursor.");

        Function un = getFunctionAt(toAddr(0x2FAFAL));
        if (un == null || !un.getName().equals("UnshieldCursor")) throw new Exception("UnshieldCursor not at 0x2fafa");
        un.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        String cu = un.getComment();
        if (cu == null || !cu.startsWith("Registers"))   // ApplyBlitRegisters owns the full register map
            un.setComment("Shows the cursor again (ShowCursor) if ShieldCursor hid it, and clears gCursorShielded.");

        for (Function f : new Function[]{sh, un}) {
            StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
            for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
            println(b.toString());
        }
    }
}
