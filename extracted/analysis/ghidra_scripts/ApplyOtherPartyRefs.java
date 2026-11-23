// RejoinParty (0x14aea) and DivideParty compute a pointer into gOtherParties with
// "mulsw #28 ; addil #0x3802C" (and subil for the reverse index), which Ghidra treats as an integer
// and folds into raw constants like 0x3803F (= gOtherParties[0].ships). Adding a data reference on
// those immediate operands lets the decompiler see &gOtherParties.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyOtherPartyRefs extends GhidraScript {
    @Override public void run() throws Exception {
        Address target = toAddr(0x3802CL);
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (long a : new long[]{0x14AFEL, 0x14AD0L}) {
            Instruction ins = getInstructionAt(toAddr(a));
            if (ins == null) { println("no instruction at " + Long.toHexString(a)); continue; }
            println(ins.getAddress() + "  " + ins);
            for (int op = 0; op < ins.getNumOperands(); op++) {
                Object[] objs = ins.getOpObjects(op);
                for (Object o : objs)
                    if (o instanceof ghidra.program.model.scalar.Scalar && ((ghidra.program.model.scalar.Scalar) o).getUnsignedValue() == 0x3802CL) {
                        Reference r = rm.addMemoryReference(ins.getAddress(), target, RefType.DATA, SourceType.USER_DEFINED, op);
                        rm.setPrimary(r, true);
                        println("  reference op " + op + " -> gOtherParties");
                    }
            }
        }
        // The decompiler still folds the pointer into "lVar3 + 0x3803f + i"; say what it is.
        setPreComment(toAddr(0x14B70L), "gParty-side copy of party->ships[d6]: A5 = &gOtherParties[gVoyageState.encounterParty - 1], 0x13(A5,D6) = ships[i]. "
            + "In the decompile '*(Ship *)(lVar3 + 0x3803f + i)' is gOtherParties[n].ships[i] (0x3803F = gOtherParties[0].ships).");
        Function rj = getFunctionAt(toAddr(0x14AEAL));
        String note = "Note: '*(Ship *)(lVar3 + 0x3803f + i)' below is gOtherParties[gVoyageState.encounterParty - 1].ships[i]; the code walks A5 = &gOtherParties[n] and Ghidra folds it into a constant.";
        if (rj.getComment() == null || !rj.getComment().contains("0x3803f")) rj.setComment((rj.getComment() == null ? "" : rj.getComment() + "\n") + note);
        Function mp = getFunctionAt(toAddr(0x2BBD0L));
        String note2 = "The base A5 + engine[+0x94] is &gParty - 1, so base + 28*i + 1 / + 2 / + 0xF are gOtherParties[i-1].x / .y / .shipCount for i = 1..3.";
        if (mp.getComment() == null || !mp.getComment().contains("gParty - 1")) mp.setComment((mp.getComment() == null ? "" : mp.getComment() + "\n") + note2);
    }
}
