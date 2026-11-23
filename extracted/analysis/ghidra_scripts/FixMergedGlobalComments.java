// Rewrites comments that still use the old global names after FixMergedGlobals.java, and gives AskMonth its plate
// comment (the only function left without one).
//   gMouseDX/DY -> gMouseDelta, gMouseX/Y -> gMousePos, gMouseDX -> gMouseDelta.h, gMouseDY -> gMouseDelta.v,
//   gMouseX -> gMousePos.h, gMouseY -> gMousePos.v, gCursorLeft -> gCursorTopLeft.h, gCursorTop -> gCursorTopLeft.v
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class FixMergedGlobalComments extends GhidraScript {
    static final String[][] MAP = {
        {"\\bgMouseDX/DY\\b", "gMouseDelta"}, {"\\bgMouseX/Y\\b", "gMousePos"},
        {"\\bgMouseDX\\b", "gMouseDelta.h"}, {"\\bgMouseDY\\b", "gMouseDelta.v"},
        {"\\bgMouseX\\b", "gMousePos.h"}, {"\\bgMouseY\\b", "gMousePos.v"},
        {"\\bgCursorLeft/Top\\b", "gCursorTopLeft"},
        {"\\bgCursorLeft\\b", "gCursorTopLeft.h"}, {"\\bgCursorTop\\b(?!Left)", "gCursorTopLeft.v"}};
    String fix(String c) {
        if (c == null) return null;
        String r = c;
        for (String[] m : MAP) r = r.replaceAll(m[0], m[1]);
        return r;
    }
    @Override public void run() throws Exception {
        int n = 0;
        Listing lst = currentProgram.getListing();
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            String c = f.getComment(), r = fix(c);
            if (c != null && !c.equals(r)) { f.setComment(r); n++; }
        }
        CommentType[] types = {CommentType.PRE, CommentType.POST, CommentType.EOL, CommentType.PLATE, CommentType.REPEATABLE};
        AddressIterator it = lst.getCommentAddressIterator(currentProgram.getMemory(), true);
        while (it.hasNext()) {
            Address a = it.next();
            for (CommentType t : types) {
                String c = lst.getComment(t, a), r = fix(c);
                if (c != null && !c.equals(r)) { lst.setComment(a, t, r); n++; }
            }
        }
        Function am = getGlobalFunctions("AskMonth").get(0);
        if (am.getComment() == null || am.getComment().isEmpty())
            am.setComment("Intro quiz, first question: \"When will the treasure fleet arrive?\" (CSTR_CAREFULLY_CONSULT) in a framed box "
                + "(8, 88, 258, 165), with the 12 month names (CSTL_MONTHS_QUOTED) in two columns of 6 at x 14 / 134, y 30..70 (8 apart). "
                + "Returns the clicked month 0..11 (SelectMonthFromGrid on the box inset by 4, 7). RunIntroScript (op ')') turns it into "
                + "gSetupId = (month + 2) * 2, adds the early / late answer (op '*', CSTR_MORE_PRECISE_WILL_ARRIVE) and checks it with CheckQuizAnswer.");
        println("comments rewritten: " + n);
    }
}
