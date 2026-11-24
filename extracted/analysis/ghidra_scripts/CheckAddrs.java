// Checks the address mentions of extract.py (TSV: file, line, addr, before, after, rangeEnd, text) against the
// program: a named symbol next to the address must be at it or contain it; a bare TEXT address must start a code
// unit (a range end: it or the next byte). Prints one line per suspect: verdict, file:line, addr, detail, text.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;
import java.nio.file.*;
import java.util.*;

public class CheckAddrs extends GhidraScript {
    static final long RUNTIME = 0x4A02;
    Listing listing; SymbolTable st; FunctionManager fm; Memory mem;

    List<Symbol> syms(String n) {
        List<Symbol> r = new ArrayList<>();
        if (n.isEmpty()) return r;
        for (Symbol s : st.getSymbols(n)) if (s.getAddress().isMemoryAddress()) r.add(s);
        if (r.isEmpty() && n.length() > 16) for (Symbol s : st.getSymbols(n.substring(0, 16))) if (s.getAddress().isMemoryAddress()) r.add(s);
        return r;
    }

    // a starts a code unit, or lies in data (an array or a table in TEXT: any byte of it can be meant)
    boolean start(Address a) {
        CodeUnit cu = listing.getCodeUnitContaining(a);
        return cu == null || cu instanceof Data || cu.getMinAddress().equals(a);
    }

    // true if symbol s is at a, or a lies in its function / data item
    boolean covers(Symbol s, Address a) {
        if (s.getAddress().equals(a)) return true;
        Function f = fm.getFunctionAt(s.getAddress());
        if (f != null && f.getBody().contains(a)) return true;
        Data d = listing.getDataAt(s.getAddress());
        if (d != null && a.compareTo(d.getMinAddress()) >= 0 && a.compareTo(d.getMaxAddress()) <= 0) return true;
        return false;
    }

    String where(Address a) {
        Function f = fm.getFunctionContaining(a);
        if (f != null) return f.getName() + "+0x" + Long.toHexString(a.subtract(f.getEntryPoint()));
        Symbol s = st.getPrimarySymbol(a);
        if (s != null) return s.getName();
        Data d = listing.getDataContaining(a);
        if (d != null) { Symbol ds = st.getPrimarySymbol(d.getMinAddress()); return (ds == null ? d.getMinAddress().toString() : ds.getName()) + "+0x" + Long.toHexString(a.subtract(d.getMinAddress())); }
        return "?";
    }

    @Override public void run() throws Exception {
        listing = currentProgram.getListing(); st = currentProgram.getSymbolTable(); fm = currentProgram.getFunctionManager(); mem = currentProgram.getMemory();
        MemoryBlock text = mem.getBlock("TEXT");
        int ok = 0, bad = 0;
        StringBuilder out = new StringBuilder();
        for (String line : Files.readAllLines(Paths.get(getScriptArgs()[0]))) {
            String[] p = line.split("\t", 7);
            if (p.length < 7) continue;
            Address a = toAddr(p[2]);
            Address rt = a.add(RUNTIME);
            boolean rangeEnd = p[5].equals("1");
            List<Symbol> named = new ArrayList<>();
            named.addAll(syms(p[3])); named.addAll(syms(p[4]));
            String verdict = null, detail = "";
            if (!named.isEmpty()) {
                boolean hit = false, rtHit = false;
                for (Symbol s : named) { if (covers(s, a) || rangeEnd && covers(s, a.add(1)) || rangeEnd && covers(s, a.subtract(1))) hit = true; if (covers(s, rt)) rtHit = true; }
                if (!hit) {
                    StringBuilder sb = new StringBuilder();
                    for (Symbol s : named) sb.append(s.getName()).append('@').append(s.getAddress()).append(' ');
                    if (rtHit) { verdict = "RUNTIME"; detail = sb.toString().trim(); }
                    else if (text.contains(a) && !start(a) && !(rangeEnd && start(a.add(1)))) { verdict = "NAMED-MID"; detail = sb + "| at " + where(a); }
                    else { verdict = "NAMED"; detail = sb + "| at " + where(a); }
                }
            } else if (text.contains(a) && !start(a) && !(rangeEnd && start(a.add(1)))) {
                verdict = text.contains(rt) && start(rt) ? "MID/RT?" : "MID";
                detail = "in " + where(a) + (start(rt) ? " | rt " + where(rt) : "");
            }
            if (verdict == null) { ok++; continue; }
            bad++;
            out.append(verdict).append('\t').append(p[0]).append(':').append(p[1]).append('\t').append(p[2]).append('\t').append(detail).append('\t').append(p[6]).append('\n');
        }
        Files.writeString(Paths.get(getScriptArgs()[1]), out.toString());
        println(ok + " ok, " + bad + " suspects");
    }
}
