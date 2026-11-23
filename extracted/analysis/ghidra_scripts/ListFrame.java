// Prints a function's stack-frame variables (args: function name).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
public class ListFrame extends GhidraScript {
    @Override public void run() throws Exception {
        Function f = getGlobalFunctions(getScriptArgs()[0]).get(0);
        for (Variable v : f.getStackFrame().getStackVariables())
            println(String.format("%5d %-16s %-14s %s", v.getStackOffset(), v.getName(), v.getDataType().getName(), v.getComment()));
    }
}
