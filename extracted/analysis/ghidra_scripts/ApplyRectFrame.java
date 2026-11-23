// Rectangle outline / inset and LineTo (offsets checked in the listing):
//   void FrameRect(Rect *r)                         0x27f22  r +8
//        saves gThePort->pnLoc, MoveTo(left, top), LineTo round (right, top) (right, bottom) (left, bottom) back to
//        (left, top), restores the pen. Unlike the Mac the right and bottom edges are drawn (lines go TO them).
//   void InsetRect(Rect *r, short dh, short dv)     0x28038  r +8, dh +12, dv +14 (the Mac signature)
//   void LineTo(short h, short v)                   0x281d8  h +8, v +10: DrawLineLow(gThePort, h - gOriginH, v - gOriginV)
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyRectFrame extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType rect = dtm.getDataType(new CategoryPath("/MacTypes"), "Rect");
        if (rect == null) throw new Exception("run ApplyHandleFunctions.java first");
        DataType rectp = new PointerDataType(rect, 4, dtm);
        sig(0x27F22L, "FrameRect", "Outlines r (local coordinates) in gThePort->fgColor with MoveTo/LineTo, keeping the pen; "
            + "right and bottom edges included (unlike the Mac).", "r", rectp);
        sig(0x28038L, "InsetRect", "Shrinks r by dh on the left and right and dv on the top and bottom (negative values grow it).",
            "r", rectp, "dh", shortT, "dv", shortT);
        sig(0x281D8L, "LineTo", "Draws a line from the pen to local (h, v) on gThePort (DrawLineLow) and moves the pen there.",
            "h", shortT, "v", shortT);
    }

    void sig(long addr, String name, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(VoidDataType.dataType);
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
