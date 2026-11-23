// Villain (8 bytes, gVillains[4]): comments refined after checking every user - LostRelativeNews (creation),
// MoveVillains, CheckEvilSpaniardInTown, InquireAboutVillains, the ship's log (event 9: town | villain << 6),
// SearchForTreasure (reset), ClearGameState and the save game.
//   Creation (LostRelativeNews, only while slot 3 is free, so at most 4): nationPlus1 = 1, town = a random Spanish town,
//   trail = empty (gTownCount + 1), id = free group * 8 + rnd(8), unused2 = 6. It does not set the town's
//   City.villainPresent - only MoveVillains does when the villain moves, so until then that town gets no +128 land-fight
//   defenders (CheckEvilSpaniardInTown still finds him through town).
//   Reset: SearchForTreasure clears all four (nationPlus1 0, town / trail empty) when a relative is rescued;
//   CheckEvilSpaniardInTown frees one won in a duel (nationPlus1 = 0).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyVillainFields extends GhidraScript {
    @Override public void run() throws Exception {
        Structure s = (Structure) currentProgram.getDataTypeManager().getDataType(new CategoryPath("/Pirates"), "Villain");
        if (s == null || s.getLength() != 8) throw new Exception("Villain (8 bytes) missing");
        String[][] f = {
            {"nationPlus1", "active: nation + 1 (always 1 = Spain; MoveVillains indexes gNationAlertTownBy1 with it); 0 = free slot. "
                + "Set by LostRelativeNews (only while slot 3 is free: at most 4); cleared by a won duel and, for all four, by a rescue (SearchForTreasure)"},
            {"id", "villain id = group * 8 + rand(8), group chosen among the groups not in use (0-3); builds the name %n (FormatCaptainName)"},
            {"town", "current town index (bits 0-5); empty = gTownCount + 1; starts in a random Spanish town. The trail loops treat it as "
                + "trail[-1]. Creation does not set that town's villainPresent (only MoveVillains does)"}};
        int n = 0;
        for (String[] x : f)
            for (DataTypeComponent c : s.getDefinedComponents())
                if (x[0].equals(c.getFieldName())) { c.setComment(x[1]); n++; }
        if (n != f.length) throw new Exception("matched " + n + " of " + f.length);
        s.setDescription("Evil Spaniard who knows where a lost relative is (8 bytes; gVillains[4]) - ApplyVillainStruct.java / ApplyVillainFields.java");
        println("Villain: " + n + " comments refined");
    }
}
