// Party (28 bytes; gParty 0x38010 and gOtherParties[3]): verification of the existing fields.
//   morale (+0x10) is signed: ComputeMorale sets int(2 * sqrt(gold10 / crew)) - gDiscontent + 4 - gDifficulty, and every
//   reader casts it to char - AdvanceDays (monthly at sea): < -3 mutiny, < 0 warning; LeaveTown: (3 - morale) * crew / 15
//   desert; the status word
//   CSt#10[clamp(morale / 4 + 1, 0, 3)], the melee rec.moraleP = rnd(3) + morale / 2 + 3. Retyped byte -> sbyte.
//   unused0b / unused0f / unused11 / unused12 stay unused. Checked: absolute references to gParty / gOtherParties[n]
//   + offset (the one hit, VisitMerchant's andi.b #0xF at 0x38022 + n, is ships[n - 1] with a 1-based n: the repair),
//   A5-relative accesses (&gParty = A5 + 0x2F4) and accesses through partyOfs (0x2F3 = &gParty - 1 - A5:
//   MapEngineInitPosition reads +0xF = shipCount and +0x13 + i = ships[i - 1]).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyPartyFields extends GhidraScript {
    @Override public void run() throws Exception {
        Structure s = (Structure) currentProgram.getDataTypeManager().getDataType(new CategoryPath("/Pirates"), "Party");
        if (s == null || s.getLength() != 28) throw new Exception("Party (28 bytes) missing");
        DataTypeComponent m = s.getComponentAt(0x10);
        if (m == null || !"morale".equals(m.getFieldName())) throw new Exception("Party.morale not at +0x10");
        s.replaceAtOffset(0x10, SignedByteDataType.dataType, 1, "morale",
            "signed: int(2 * sqrt(gold10 / crew)) - gDiscontent + 4 - gDifficulty (ComputeMorale, monthly). At sea: < -3 mutiny "
            + "(a third of the crew leaves, deck duel, fame - 4), < 0 sailing master's warning (AdvanceDays); LeaveTown: "
            + "(3 - morale) * crew / 15 desert; status CSt#10[clamp(morale / 4 + 1, 0, 3)]; melee moraleP = rnd(3) + morale / 2 + 3");
        String note = "never accessed (checked: absolute, A5-relative and partyOfs-relative accesses)";
        for (String f : new String[]{"unused0b", "unused0f", "unused11", "unused12"})
            for (DataTypeComponent c : s.getDefinedComponents())
                if (f.equals(c.getFieldName())) c.setComment(note);
        println("Party: morale -> sbyte; unused fields confirmed");
    }
}
