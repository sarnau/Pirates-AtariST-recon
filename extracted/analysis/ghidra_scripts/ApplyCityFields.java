// City (28 bytes): refined comments from the users of daughter, forts and villainPresent (all other fields already had
// verified comments; the CityFlags enum is complete).
//   daughter  the low nibble is set at random (XbiosRandom & 0xF) by NewGovernor (unless married), SackTown and
//             InitNewCareerRandomState. Bits 2-3 = class 0..3 (GovernorsDaughter: (d & 0xC) >> 2): picture
//             ANIM_DAUGHT1 + class, courtship chance divisor class + 1, the suitor's captain id
//             class * 2 + 1 + nation * 0x20 + (town & 3) * 8 for the duel, gMarried = class + 1. Bits 0-1 are never
//             read. 0x40 married to the player, 0x80 informant (both set by GovernorsDaughter); a visit needs
//             (d & 0xE0) == 0 - bit 0x20 is tested but never set.
//   forts     0 none, 1 "One fort", n "%s forts"; AttackTown's fort ship gets (forts & 7) * 12 guns
//   villainPresent  0 / 1 (an evil Spaniard is in town); a land fight adds villainPresent * 128 defenders
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyCityFields extends GhidraScript {
    @Override public void run() throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        currentProgram.getDataTypeManager().findDataTypes("City", l);
        Structure s = null;
        for (DataType t : l) if (t instanceof Structure && t.getLength() == 28) s = (Structure) t;
        if (s == null) throw new Exception("City (28 bytes) missing");
        String[][] f = {
            {"daughter", "low nibble random (NewGovernor unless married, SackTown, new career). Bits 2-3 = class 0..3: picture "
                + "ANIM_DAUGHT1 + class, courtship divisor class + 1, suitor id class * 2 + 1 + nation * 0x20 + (town & 3) * 8, "
                + "gMarried = class + 1. Bits 0-1 never read. 0x40 married, 0x80 informant; a visit needs (d & 0xE0) == 0 "
                + "(bit 0x20 tested, never set)"},
            {"forts", "0 none, 1 'One fort', n '%s forts'; AttackTown's fort ship gets (forts & 7) * 12 guns"},
            {"villainPresent", "0 / 1: an evil Spaniard (gVillains) is in town; a land fight adds villainPresent * 128 defenders"}};
        int n = 0;
        for (String[] x : f)
            for (DataTypeComponent c : s.getDefinedComponents())
                if (x[0].equals(c.getFieldName())) { c.setComment(x[1]); n++; }
        if (n != f.length) throw new Exception("matched " + n + " of " + f.length);
        println("City: " + n + " comments refined");
    }
}
