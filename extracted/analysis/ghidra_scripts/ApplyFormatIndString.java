// char *FormatIndString(char *buf, short listId, short index) 0x26F46 - locked prototype (190 call sites).
//   GetResource('CSt#', listId) (loaded if purged); if 0 <= index < count, copies string `index` into buf and returns
//   buf; otherwise buf = "" and returns NULL. It does NOT format: there are no varargs, despite the old comment.
//   The words callers push before calling it are arguments of the formatter they call next (FormatCString,
//   FormatHandle, ShowCStrWindowFormatted, ShowCStrMenuFormatted - all varargs). With the prototype unlocked the
//   decompiler gave those words to FormatIndString (e.g. ShowCityInfo, ShowPersonalStatus). A call-site prototype
//   override at 0x16E7C (ExpeditionReport, from an earlier pass) did the same for one call and is removed.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyFormatIndString extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, cp = new PointerDataType(CharDataType.dataType, 4, dtm);
        Function f = getFunctionAt(toAddr(0x26F46L));
        f.updateFunction("__stdcall", new ReturnParameterImpl(cp, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED,
            new ParameterImpl("buf", cp, currentProgram), new ParameterImpl("listId", sh, currentProgram),
            new ParameterImpl("index", sh, currentProgram));
        f.setVarArgs(false);
        f.setComment("Copies string `index` of CSt# list listId into buf and returns buf; buf = \"\" and NULL if the list or entry\n"
            + "is missing. No formatting and no varargs: words pushed before a call belong to the formatter called next\n"
            + "(FormatCString / FormatHandle / ShowCStrWindowFormatted / ShowCStrMenuFormatted).");
        // drop call-site prototype overrides on FormatIndString calls (one at 0x16E7C in ExpeditionReport forced 5 args)
        SymbolTable st = currentProgram.getSymbolTable();
        for (Reference r : currentProgram.getReferenceManager().getReferencesTo(f.getEntryPoint())) {
            for (Symbol sym : st.getSymbols(r.getFromAddress())) {
                Namespace ns = sym.getParentNamespace();
                if (sym.getName().startsWith("prt_") && ns != null && ns.getName().equals("override")) {
                    println("removing call-site override " + sym.getName() + " at " + r.getFromAddress());
                    sym.delete();
                    Symbol nsSym = ns.getSymbol();
                    if (!st.getChildren(nsSym).hasNext()) nsSym.delete();
                }
            }
        }
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " src=" + f.getSignatureSource());
    }
}
