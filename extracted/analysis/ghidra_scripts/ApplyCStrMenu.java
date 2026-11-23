// ShowCStrMenuFormatted (0x2744e): GetCStr(id) -> copy (HandToHand) -> ExpandFormatArgs with the
// printf-style arguments that start at fp+14 (lea fp@(14),a5) -> ShowTextMenu -> returns the chosen line
// (D0.w), or -1 if the CStr does not exist. Arguments: words x +8, y +10, id +12, then varargs.
// ShowTextMenu (0x1a2f2): words x +8, y +10, text pointer +12; returns the chosen line in D0.w.
// Same shape as ShowCStrWindowFormatted(short x, short y, short id, ...).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyCStrMenu extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType charp = new PointerDataType(CharDataType.dataType, 4, dtm);
        sig(0x2744EL, "ShowCStrMenuFormatted", shortT, true, "x", shortT, "y", shortT, "cstrId", shortT);
        sig(0x1A2F2L, "ShowTextMenu", shortT, false, "x", shortT, "y", shortT, "text", charp);
        Function f = getFunctionAt(toAddr(0x2744EL));
        f.setComment("Formats CStr cstrId with the printf-style arguments (GetCStr, HandToHand, ExpandFormatArgs) and shows it with "
                + "ShowTextMenu at (x, y); returns the chosen line, or -1 if the CStr does not exist.");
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
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
