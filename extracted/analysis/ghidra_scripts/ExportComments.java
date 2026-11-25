// Exports every comment of the program, one line of comment per row (TSV: address, type, line number, text), for
// source/tools/checkaddrs.py comments (the address check of Ghidra's own comments). Types: plate, pre, eol, post,
// repeatable. Argument: the output path.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.nio.file.*;

public class ExportComments extends GhidraScript {
    static final int[] TYPES = {CodeUnit.PLATE_COMMENT, CodeUnit.PRE_COMMENT, CodeUnit.EOL_COMMENT,
                                CodeUnit.POST_COMMENT, CodeUnit.REPEATABLE_COMMENT};
    static final String[] NAMES = {"plate", "pre", "eol", "post", "repeatable"};

    @Override public void run() throws Exception {
        Listing listing = currentProgram.getListing();
        StringBuilder out = new StringBuilder();
        int n = 0;
        AddressIterator it = listing.getCommentAddressIterator(currentProgram.getMemory(), true);
        while (it.hasNext()) {
            Address a = it.next();
            for (int t = 0; t < TYPES.length; t++) {
                String c = listing.getComment(TYPES[t], a);
                if (c == null) continue;
                String[] lines = c.split("\n", -1);
                for (int i = 0; i < lines.length; i++)
                    out.append(a).append('\t').append(NAMES[t]).append('\t').append(i + 1).append('\t')
                       .append(lines[i].replace('\t', ' ')).append('\n');
                n++;
            }
        }
        Files.writeString(Paths.get(getScriptArgs()[0]), out.toString());
        println(n + " comments exported");
    }
}
