// ShowCStrWindowFormatted (0x274ea): words x +8, y +10, cstrId +12, printf-style arguments from fp+14
// (lea fp@(14),a5). GetCStr -> HandToHand -> ExpandFormatArgs -> ShowTextWindow -> DisposeHandle.
// It has no real result: if the CStr is missing it returns with D0 = -1 (moveq #-1 at 0x27502), otherwise
// D0 is whatever DisposeHandle left; none of the 26 callers reads it, so it is declared void.
// ShowTextWindow (0x1a3b4): words x +8, y +10, text +12; returns (char)DrawTextWindow(x, y, text, 0, 0)
// sign-extended (ext.w), i.e. the box's first choice line; the 12 callers ignore it.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyCStrWindow extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType charp = new PointerDataType(CharDataType.dataType, 4, dtm);
        sig(0x274EAL, "ShowCStrWindowFormatted", VoidDataType.dataType, true, "x", shortT, "y", shortT, "cstrId", shortT);
        sig(0x1A3B4L, "ShowTextWindow", shortT, false, "x", shortT, "y", shortT, "text", charp);
        getFunctionAt(toAddr(0x274EAL)).setComment(
            "Formats CStr cstrId with the printf-style arguments (GetCStr, HandToHand, ExpandFormatArgs) and shows it with "
            + "ShowTextWindow at (x, y). No result: D0 = -1 if the CStr is missing (0x27502), otherwise undefined; callers ignore it.");
        getFunctionAt(toAddr(0x1A3B4L)).setComment(
            "Draws a text window at (x, y) without input (DrawTextWindow with no background save); "
            + "returns DrawTextWindow's first choice line as a signed byte.");
    }

    void sig(long addr, String name, DataType ret, boolean varargs, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) { println("unexpected function at " + Long.toHexString(addr)); return; }
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setVarArgs(varargs);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) { println("FAILED " + name + ": " + cmd.getStatusMsg()); return; }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " | src=" + f.getSignatureSource() + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
