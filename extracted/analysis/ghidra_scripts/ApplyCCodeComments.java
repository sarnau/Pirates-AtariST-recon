// Puts the comments of the C_CODE files (the C versions of the ten assembly modules, source/dat/src/seaeng.c etc.)
// into Ghidra. Input: the TSV of `source/tools/exportcomments.py ccode` (kind, address, name, file, text with \n
// escapes), path as the first argument.
//   plate: the comment above a C function goes to the end of the plate comment of the function at its address
//          (else the function of that name, else the one at the ~address the comment names in passing) as
//              ---- C version (file.c, C_CODE):
//              <text>
//   pre:   a comment inside a C function that names an address of the assembly becomes a line
//              [C_CODE file.c] <text>
//          of the PRE comment there (the decompiler shows these in the function body). So does the comment above a
//          C function whose address is a label inside an assembly function (sound.c's ChanMute), or code that
//          Ghidra holds as data words (the loader's LineA_ShowMouse: its 68000 language has no Line-A opcodes).
// Re-runnable: the C version sections and [C_CODE ...] lines from an earlier run are replaced; every other comment
// is kept. Reports what it cannot place.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import java.nio.file.*;
import java.util.*;

public class ApplyCCodeComments extends GhidraScript {
    static final String SECTION = "---- C version (";
    static final String LINE = "[C_CODE ";

    static String norm(String s) { return s.replaceAll("\\s+", " ").trim(); }

    @Override public void run() throws Exception {
        Listing listing = currentProgram.getListing();
        FunctionManager fm = currentProgram.getFunctionManager();
        Map<String, Function> byName = new HashMap<>();
        for (Function f : fm.getFunctions(true)) byName.put(f.getName(), f);
        Map<Function, List<String>> plates = new LinkedHashMap<>();
        Map<Address, List<String>> pres = new LinkedHashMap<>();
        int missing = 0;
        for (String line : Files.readAllLines(Paths.get(getScriptArgs()[0]))) {
            String[] p = line.split("\t", 5);
            if (p.length < 5) continue;
            String kind = p[0], addr = p[1], name = p[2], file = p[3];
            String text = p[4].replace("\\n", "\n").replace("\\\\", "\\");
            boolean hint = addr.startsWith("~");
            Address a = addr.isEmpty() ? null : toAddr(hint ? addr.substring(1) : addr);
            if (kind.equals("plate")) {
                Function f = a == null || hint ? null : fm.getFunctionAt(a);
                if (f == null) f = byName.get(name);
                if (f == null && name.length() > 16) f = byName.get(name.substring(0, 16));
                if (f == null && hint) f = fm.getFunctionAt(a);
                if (f == null && a != null && !hint
                        && (listing.getInstructionAt(a) != null || listing.getDefinedDataAt(a) != null)) {
                    // a label inside an assembly function (ChanMute in SoundUpdateChannel), or code that is
                    // data words in Ghidra (LineA_ShowMouse): a PRE line there
                    pres.computeIfAbsent(a, k -> new ArrayList<>()).add(LINE + file + "] " + name + ": " + norm(text));
                    continue;
                }
                if (f == null) { println("no function for " + name + " " + addr + " (" + file + ")"); missing++; continue; }
                plates.computeIfAbsent(f, k -> new ArrayList<>()).add(SECTION + file + ", C_CODE):\n" + text);
            } else {
                if (listing.getCodeUnitAt(a) == null || listing.getInstructionAt(a) == null) {
                    println("no instruction at " + addr + " (" + file + "): " + text); missing++; continue;
                }
                pres.computeIfAbsent(a, k -> new ArrayList<>()).add(LINE + file + "] " + text);
            }
        }
        int nPlate = 0, nPre = 0;
        for (Map.Entry<Function, List<String>> e : plates.entrySet()) {
            Address at = e.getKey().getEntryPoint();
            String old = listing.getComment(CodeUnit.PLATE_COMMENT, at);
            old = old == null ? "" : old;
            int i = old.startsWith(SECTION) ? 0 : old.indexOf("\n" + SECTION);
            if (i >= 0) old = old.substring(0, i);
            StringBuilder sb = new StringBuilder(old.trim());
            for (String s : e.getValue()) {
                String body = s.substring(s.indexOf('\n') + 1);
                if (!old.isEmpty() && norm(old).contains(norm(body))) continue;
                if (sb.length() > 0) sb.append('\n');
                sb.append(s);
                nPlate++;
            }
            listing.setComment(at, CodeUnit.PLATE_COMMENT, sb.length() == 0 ? null : sb.toString());
        }
        for (Map.Entry<Address, List<String>> e : pres.entrySet()) {
            String old = listing.getComment(CodeUnit.PRE_COMMENT, e.getKey());
            StringBuilder sb = new StringBuilder();
            if (old != null)
                for (String l : old.split("\n"))
                    if (!l.startsWith(LINE)) { if (sb.length() > 0) sb.append('\n'); sb.append(l); }
            for (String s : e.getValue()) { if (sb.length() > 0) sb.append('\n'); sb.append(s); nPre++; }
            listing.setComment(e.getKey(), CodeUnit.PRE_COMMENT, sb.toString());
        }
        println(nPlate + " C version sections on " + plates.size() + " plates, " + nPre + " PRE lines at "
                + pres.size() + " addresses, " + missing + " not placed");
    }
}
