// Puts the comment above each C function of the rebuilt source at the top of the function's plate comment, so
// Ghidra and source/dat/src read alike. Input: the TSV of source/tools/exportcomments.py (name, file, comment
// with \n escapes), path as the first argument. The plate becomes
//     <source comment>
//     [source: file.c]
//     ---- analysis note:
//     <the plate comment the function had before>
// The old note is kept unless the source comment already contains it. Re-runnable: a plate that already has a
// [source: ...] line keeps only its analysis note and gets the current source comment. Functions are matched by
// name (MWC's 16-character symbols are matched on their first 16 characters). Reports the names it cannot find.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import java.nio.file.*;
import java.util.*;

public class ApplySourceComments extends GhidraScript {
    static final String NOTE = "---- analysis note:\n";

    static String norm(String s) { return s.replaceAll("\\s+", " ").trim(); }

    @Override public void run() throws Exception {
        String path = getScriptArgs()[0];
        Map<String, Function> byName = new HashMap<>();
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) byName.put(f.getName(), f);
        Listing listing = currentProgram.getListing();
        int applied = 0, kept = 0, missing = 0;
        for (String line : Files.readAllLines(Paths.get(path))) {
            String[] p = line.split("\t", 3);
            if (p.length < 3) continue;
            String name = p[0], file = p[1];
            String text = p[2].replace("\\n", "\n").replace("\\\\", "\\");
            Function f = byName.get(name);
            if (f == null && name.length() > 16) f = byName.get(name.substring(0, 16));
            if (f == null) { println("not in Ghidra: " + name + " (" + file + ")"); missing++; continue; }
            String old = listing.getComment(CodeUnit.PLATE_COMMENT, f.getEntryPoint());
            String note = old == null ? "" : old;
            if (note.contains("\n[source: ")) {
                int i = note.indexOf(NOTE);
                note = i < 0 ? "" : note.substring(i + NOTE.length());
            }
            note = note.trim();
            String plate = text + "\n[source: " + file + "]";
            if (!note.isEmpty() && !norm(text).contains(norm(note))) { plate += "\n" + NOTE + note; kept++; }
            listing.setComment(f.getEntryPoint(), CodeUnit.PLATE_COMMENT, plate);
            applied++;
        }
        println(applied + " plate comments set (" + kept + " keep their analysis note), " + missing + " names not found");
    }
}
