// Writes every primary symbol of the program (functions and data labels) as "name<TAB>hex address",
// sorted by address, to the file given as the first argument. Used by source/tools/objdiff.py to
// check what each relocated long in a rebuilt module points at.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.symbol.*;
import java.io.PrintWriter;
import java.util.*;

public class ExportSymbolsTsv extends GhidraScript {
    @Override public void run() throws Exception {
        String out = getScriptArgs().length > 0 ? getScriptArgs()[0] : "/tmp/symbols.tsv";
        TreeMap<Long, String> m = new TreeMap<>();
        SymbolIterator it = currentProgram.getSymbolTable().getAllSymbols(true);
        while (it.hasNext()) {
            Symbol s = it.next();
            if (!s.isPrimary() || s.isExternal() || !s.getAddress().isMemoryAddress()) continue;
            SymbolType t = s.getSymbolType();
            if (t != SymbolType.FUNCTION && t != SymbolType.LABEL) continue;
            if (s.getSource() == SourceType.DEFAULT) continue;
            long a = s.getAddress().getOffset();
            if (a >= 0xF00000L) continue;
            m.put(a, s.getName());
        }
        try (PrintWriter w = new PrintWriter(out)) {
            for (Map.Entry<Long, String> e : m.entrySet()) w.printf("%s\t%x%n", e.getValue(), e.getKey());
        }
        println("wrote " + m.size() + " symbols to " + out);
    }
}
