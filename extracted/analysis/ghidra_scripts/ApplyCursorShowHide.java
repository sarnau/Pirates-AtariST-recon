// Cursor hide/show (all had no signature before; checked in the listing):
//   void HideCursor(void)          0x2f948  gCursorHideLevel++; on 0 -> 1 RestoreUnderCursor (erases the cursor)
//   void ShowCursor(void)          0x2f966  gCursorHideLevel--; at 0: SaveUnderCursor(gMouseX, gMouseY) and
//                                           DrawMouseCursor(gMouseX, gMouseY) (D1/D2, preserved by movem); below 0 -> 0
//   void RestoreUnderCursor(void)  0x2f6e6  puts back the background saved under the cursor (reads gCursorLeft/Top)
//   void SaveUnderCursor(short x /*D1*/, short y /*D2*/)  0x2f638  register args: subtracts the hotspot
//        (cursor record at *0x381DE, +200/+202), stores gCursorLeft/Top and saves the 16x20 area beneath
//   void DrawMouseCursor(short x /*D1*/, short y /*D2*/)  0x2f442  register args: draws the cursor image at
//        (x, y) - hotspot
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;

public class ApplyCursorShowHide extends GhidraScript {
    @Override public void run() throws Exception {
        DataType shortT = ShortDataType.dataType.clone(currentProgram.getDataTypeManager());
        noArgs(0x2F948L, "HideCursor", "Increments gCursorHideLevel; the first hide (0 -> 1) erases the cursor (RestoreUnderCursor).");
        noArgs(0x2F966L, "ShowCursor", "Decrements gCursorHideLevel (not below 0); when it reaches 0 saves the background and draws "
            + "the cursor at (gMouseX, gMouseY).");
        noArgs(0x2F6E6L, "RestoreUnderCursor", "Puts back the 16x20 background saved under the cursor at (gCursorLeft, gCursorTop).");
        regs(0x2F638L, "SaveUnderCursor", shortT, "Sets gCursorLeft/Top = (x, y) - hotspot and saves the 16x20 screen area there; "
            + "x, y in D1, D2.");
        regs(0x2F442L, "DrawMouseCursor", shortT, "Draws the mouse cursor image with its hotspot at (x, y); x, y in D1, D2.");
    }

    void noArgs(long addr, String name, String comment) throws Exception {
        Function f = check(addr, name);
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        String cur = f.getComment();
        if (cur == null || !cur.startsWith("Registers")) f.setComment(comment);   // ApplyBlitRegisters owns the full map
        report(f);
    }

    void regs(long addr, String name, DataType shortT, String comment) throws Exception {
        Function f = check(addr, name);
        Register d1 = currentProgram.getRegister("D1w"), d2 = currentProgram.getRegister("D2w");
        if (d1 == null) { d1 = currentProgram.getRegister("D1"); d2 = currentProgram.getRegister("D2"); }
        f.updateFunction(null, new ReturnParameterImpl(VoidDataType.dataType, currentProgram), FunctionUpdateType.CUSTOM_STORAGE,
            true, SourceType.USER_DEFINED,
            new ParameterImpl("x", shortT, d1, currentProgram, SourceType.USER_DEFINED),
            new ParameterImpl("y", shortT, d2, currentProgram, SourceType.USER_DEFINED));
        f.setComment(comment);
        report(f);
    }

    Function check(long addr, String name) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        return f;
    }

    void report(Function f) {
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
