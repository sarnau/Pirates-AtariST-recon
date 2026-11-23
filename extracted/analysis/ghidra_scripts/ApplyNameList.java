// Names functions from a list file ("0xADDR Name" per line; '#' comments allowed).
// Only functions that still have a default FUN_ name (or no function yet) are renamed,
// so names applied by earlier scripts are never overwritten. Safe to run more than once.
// args: <list file> [plate-comment prefix]
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.*;

public class ApplyNameList extends GhidraScript {
    @Override public void run() throws Exception {
        String[] a = getScriptArgs();
        String prefix = a.length > 1 ? a[1] : null;
        int named = 0, kept = 0;
        StringBuilder log = new StringBuilder();
        for (String line : Files.readAllLines(Paths.get(a[0]))) {
            line = line.trim();
            if (line.isEmpty() || line.startsWith("#")) continue;
            String[] t = line.split("\\s+", 3);
            Address ad = toAddr(Long.decode(t[0]));
            Function f = getFunctionAt(ad);
            if (f == null) { disassemble(ad); f = createFunction(ad, t[1]); }
            if (f == null) { log.append("no function at ").append(ad).append('\n'); continue; }
            if (f.getName().startsWith("FUN_") || f.getName().equals(t[1])) {
                f.setName(t[1], SourceType.USER_DEFINED);
                if (prefix != null && getPlateComment(ad) == null)
                    setPlateComment(ad, prefix + (t.length > 2 ? ": " + t[2] : ""));
                named++;
            } else {
                log.append("kept ").append(f.getName()).append(" at ").append(ad)
                   .append(" (list says ").append(t[1]).append(")\n");
                kept++;
            }
        }
        println(named + " named, " + kept + " kept\n" + log);
    }
}
