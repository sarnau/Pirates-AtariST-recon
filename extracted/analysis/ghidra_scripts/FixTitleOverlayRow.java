// ShowTitlePicture 0x1D630: the overlay row loop counts in D7 (0x1D838 move.w overlay.bounds.top,D7; 0x1D852 addq #1,D7)
// and never writes overlay.bounds.top back. The decompiler merged D7 with the field and showed the loop as
// "overlay.bounds.top = overlay.bounds.top + 1", which led to the false "bug 1.8" (overlay never shown).
// Hatari confirmed the final DissolveCopy 0x2FB0E gets 144,123 .. 319,199 and the overlay plus "732.02" appear.
// Ghidra still shows the field as the counter (copy propagation), so this script puts a warning comment on the loop
// at 0x1D838 and replaces the BUG comment at 0x1D8E4.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.ShortDataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class FixTitleOverlayRow extends GhidraScript {
    @Override public void run() throws Exception {
        Function f = getFunctionAt(toAddr(0x1D630));
        if (f == null || !f.getName().equals("ShowTitlePicture")) throw new Exception("ShowTitlePicture not found");
        // Remove the `row` local added by the first version of this script: the decompiler keeps merging D7 with the field.
        for (Variable v : f.getLocalVariables())
            if (v.isRegisterVariable() && v.getName().equals("row")) f.removeVariable(v);
        currentProgram.getListing().setComment(toAddr(0x1D838), CodeUnit.PRE_COMMENT,
            "DECOMPILER ARTEFACT: the loop below really counts in D7 (0x1D838 move.w overlay.bounds.top,D7; "
            + "0x1D852 addq #1,D7) and never writes overlay.bounds.top; it is NOT incremented.");
        Address a = toAddr(0x1D8E4);
        currentProgram.getListing().setComment(a, CodeUnit.PRE_COMMENT,
            "overlay.bounds is unchanged by the row loop (it counts in D7), so this dissolves the overlay rect "
            + "144,123 .. 319,199 with the version text onto the screen (verified in Hatari).");
        String plate = f.getComment();
        if (plate != null && plate.contains("(from\n   overlay.bounds.top to row 199)") == false
                && plate.contains("overlay.bounds.top to row 199"))
            println("plate comment already describes the rows correctly");
        println("ShowTitlePicture: loop warning at 0x1D838, comment at 0x1D8E4 replaced");
    }
}
