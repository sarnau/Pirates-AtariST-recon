// TravelMenu (0x13AD2): restore the second-level switch that Ghidra missed.
//   The menu choice (ShowCStrMenuFormatted CStr 0x8A, 0..7) jumps through the table at 0x31C5C via `jmp (A0)` at 0x13C1E.
//   Case 7 (0x13C7A) indexes a second table at 0x31C4C with the location kind (local -0x4: 0 on foot, 1 in town, 2 at
//   sea, 3 at sea with another party met) and branches back to the same jmp (0x13C92 bra 0x13C1C):
//     0 on foot      0x13CB8  SearchForTreasure
//     1 in town      0x13C94  DAT_0003e4c3 = gCurrentCityIndex; SaveGameDialog; SetCursor(gCursors)
//     2 at sea       0x13CC2  DivideParty
//     3 party met    0x13CCC  RejoinParty
//   The item's text is CSt#0x21[kind]. Ghidra only followed the first table, so these four blocks were outside the
//   function. Fix: COMPUTED_JUMP references from 0x13C1E to them, the function body rebuilt, and a jump-table override
//   listing all destinations so the decompiler includes them.
//@category Pirates
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.JumpTable;
import ghidra.program.model.symbol.*;

public class ApplyTravelMenuSwitch extends GhidraScript {
    @Override public void run() throws Exception {
        Address jmp = toAddr(0x13C1EL);
        Function f = getFunctionAt(toAddr(0x13AD2L));
        ReferenceManager rm = currentProgram.getReferenceManager();
        long[] second = {0x13CB8L, 0x13C94L, 0x13CC2L, 0x13CCCL};
        for (long t : second) {
            boolean have = false;
            for (Reference r : rm.getReferencesFrom(jmp)) if (r.getToAddress().getOffset() == t) have = true;
            if (!have) rm.addMemoryReference(jmp, toAddr(t), RefType.COMPUTED_JUMP, SourceType.USER_DEFINED, 0);
        }
        // the destination list: first table 0x31C5C (8 entries) + second table 0x31C4C (4 entries)
        java.util.LinkedHashSet<Address> dest = new java.util.LinkedHashSet<>();
        for (int i = 0; i < 8; i++) dest.add(toAddr(getInt(toAddr(0x31C5CL + 4 * i)) & 0xFFFFFFFFL));
        for (int i = 0; i < 4; i++) dest.add(toAddr(getInt(toAddr(0x31C4CL + 4 * i)) & 0xFFFFFFFFL));
        for (Address d : dest) if (getInstructionAt(d) == null) disassemble(d);
        CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor);
        new JumpTable(jmp, new java.util.ArrayList<>(dest), true, 0).writeOverride(f);   // 0 = default display format

        setPreComment(toAddr(0x13C7AL), "case 7: second table 0x31C4C [location kind]: 0 on foot SearchForTreasure, 1 in town save game,\n"
            + "2 at sea DivideParty, 3 another party met RejoinParty (item text CSt#0x21[kind])");
        setPreComment(toAddr(0x13C94L), "kind 1 (in town): save the game");
        setPreComment(toAddr(0x13CB8L), "kind 0 (on foot): search for treasure");
        setPreComment(toAddr(0x13CC2L), "kind 2 (at sea): divide the party");
        setPreComment(toAddr(0x13CCCL), "kind 3 (another party met): rejoin it");
        // the second table and the signature
        Address kt = toAddr(0x31C4CL);
        Symbol ks = getSymbolAt(kt);
        if (ks != null && ks.getSource() != SourceType.DEFAULT) ks.setName("gTravelMenuKindCases", SourceType.USER_DEFINED);
        else createLabel(kt, "gTravelMenuKindCases", true, SourceType.USER_DEFINED);
        setEOLComment(kt, "TravelMenu case 7 targets by location kind: on foot, in town, at sea, another party met");
        f.updateFunction("__stdcall", new ReturnParameterImpl(ghidra.program.model.data.ShortDataType.dataType, currentProgram),
            Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        String c = f.getComment();
        String add = "Loops until choice 0 (continue travels), returns 0. gDisabledChoices: 0x10 (maps) unless a site has pieces,\n"
            + "0x80 (divide party) at sea when gOtherParties[2] is in use or only one ship. Case 7 depends on the location kind.";
        if (c == null || !c.contains("gDisabledChoices")) f.setComment((c == null ? "" : c + "\n") + add);
        println("body " + f.getBody());
        StringBuilder b = new StringBuilder("dest:"); for (Address d : dest) b.append(" ").append(d); println(b.toString());
    }
}
