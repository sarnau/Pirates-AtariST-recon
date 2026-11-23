// Corrects function / plate comments that claim the plundered gold is "capped 65535": DrawTradeScreen 0x2247A adds
// gold10 + amounts[0] with a 16-bit add.w before zero-extending, so the > 0xFFFF cap never fires and the sum wraps.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
public class FixPlunderCapComments extends GhidraScript {
    @Override public void run() throws Exception {
        int n = 0;
        Listing lst = currentProgram.getListing();
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            String c = f.getComment();
            if (c != null && c.contains("capped 65535")) {
                f.setComment(c.replace("gold10 capped 65535", "gold10 meant to cap at 65535 but the 16-bit add wraps")
                              .replace("(capped 65535)", "(meant to cap at 65535, but the 16-bit add wraps)")
                              .replace("capped 65535", "meant to cap at 65535, but the 16-bit add wraps"));
                n++;
            }
        }
        CodeUnitIterator it = lst.getCommentCodeUnitIterator(CodeUnit.PRE_COMMENT, currentProgram.getMemory());
        while (it.hasNext()) {
            CodeUnit cu = it.next();
            for (int type : new int[]{CodeUnit.PRE_COMMENT, CodeUnit.PLATE_COMMENT, CodeUnit.EOL_COMMENT}) {
                String c = cu.getComment(type);
                if (c != null && c.contains("capped 65535")) {
                    cu.setComment(type, c.replace("capped 65535", "meant to cap at 65535, but the 16-bit add wraps")); n++;
                }
            }
        }
        println("fixed " + n + " comments");
    }
}
