// Window frames and animation stop (offsets checked in the listing):
//   void  DrawWindowFrame(Rect *r, short colour)                 0x1a8ba  r +8, colour +12 -> DrawWindowFrameEx(r, colour, 0)
//   void  DrawWindowFrameEx(Rect *r, short colour, short narrow) 0x1a8da  r +8, colour +12, narrow +14
//         corner notches (FillRectColor) 4 px deep, or 3 px if narrow; then narrow == 0: three nested FrameRects;
//         narrow != 0: FrameRect, inset 1,1, FrameRect, inset 1,0, FrameRect; finally one more inset FrameRect.
//   short RandomFrameStyle(void)                                 0x1a416  random colour 1..5, 3 replaced by 1
//   void  StopAnimsInRect(Rect *r)                               0x24146  r +8
//         clears the 'running' flag (+8) of every scene animation (0x13C-byte records from 0x3B08A, count 0x3EFC8)
//         whose box (x, y, w, h at +0..+6, shifted by the view offset 0x3D756 / 0x3D770) overlaps r.
// The call at 0x17692 pushes narrow = 1 BEFORE calling RandomFrameStyle (right-to-left argument order):
// DrawWindowFrameEx(&r, RandomFrameStyle(), 1) - not an extra argument to RandomFrameStyle.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyWindowFrame extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType rect = dtm.getDataType(new CategoryPath("/MacTypes"), "Rect");
        if (rect == null) throw new Exception("run ApplyHandleFunctions.java first");
        DataType rectp = new PointerDataType(rect, 4, dtm);
        sig(0x1A416L, "RandomFrameStyle", shortT, "Random window frame colour 1..5 (3 is replaced by 1).");
        sig(0x1A8BAL, "DrawWindowFrame", VoidDataType.dataType, "Draws the standard window frame round r in colour: DrawWindowFrameEx(r, colour, 0).",
            "r", rectp, "colour", shortT);
        sig(0x1A8DAL, "DrawWindowFrameEx", VoidDataType.dataType, "Draws a window frame round r in colour: corner notches 4 px deep "
            + "(3 if narrow), then three nested outlines (narrow == 0) or a narrower two-step frame (narrow != 0). Restores fgColor.",
            "r", rectp, "colour", shortT, "narrow", shortT);
        sig(0x24146L, "StopAnimsInRect", VoidDataType.dataType, "Stops every running scene animation whose box overlaps r, so a window "
            + "drawn over it is not painted over (clears flag +8 of the 0x13C-byte records at 0x3B08A).", "r", rectp);
        setPreComment(toAddr(0x176A2L), "narrow = 1: pushed at 0x17692 before the RandomFrameStyle() call (right-to-left argument "
            + "order), i.e. DrawWindowFrameEx(&r, RandomFrameStyle(), 1).");
    }

    void sig(long addr, String name, DataType ret, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
