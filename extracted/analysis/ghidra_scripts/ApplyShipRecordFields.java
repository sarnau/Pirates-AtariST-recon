// ShipRecord (7 bytes: MainTables.nationShips[4][5], treasureGalleon, fortShip; gEncounterShip): comments from every
// user - SeaEncounter, AttackTown, InitBattleShips (the engine, through SeaBattleBlock.enemyShipOfs), CaptureShip,
// SackTown, the melee setup and the sea-battle panel.
// type stays byte: 0..7 are ship types (speed-table rows), 8 is the fort - the ShipType enum's 8 is the CSt#11 display
// index SHIP_FAST_GALLEON, which would mislabel the fort.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyShipRecordFields extends GhidraScript {
    static final String[][] FIELDS = {
        {"type", "ship type 0..7 (speed-table row, SeaBattleBlock.enemyType; ShipTypeName gives the CSt#11 name); 8 = fort (AttackTown, named CSt#11[9])"},
        {"nation", "0-3, 4 = pirate (Nation8); becomes gCityNation in SeaEncounter"},
        {"crew", "battle crew ((|town attitude| & ~1) + crew / 4) * 4 (InitBattleShips); after a capture: food loot crew + rnd(crew), "
            + "men who may join rnd((fame + 5) * crew / 10) (CaptureShip); fort: (soldiers10 + 1) / 2"},
        {"guns", "battle guns (|town attitude| & ~1) + guns (InitBattleShips); fort: (forts & 7) * 12"},
        {"quality", "3..9 -> enemyQuality (reload 0x90 - 8 * quality); > 5: hunter / warship - attacks if your reputation with its "
            + "nation is < 0 (SeaEncounter), +1 morale when beaten (CaptureShip); melee moraleE = quality - damage / 16; fort 0"},
        {"gold", "capture gold loot rnd % (((prosperity + 64) >> 4) * gold) (CaptureShip); treasureGalleon.gold * 20 is added when "
            + "SackTown takes the treasure fleet or the silver train"},
        {"cargo", "capture loot of goods and second cargo: (rnd16 * rnd16 >> 16) * cargo >> 16 each (CaptureShip), skewed low"}};

    @Override public void run() throws Exception {
        Structure s = (Structure) currentProgram.getDataTypeManager().getDataType(new CategoryPath("/Pirates"), "ShipRecord");
        if (s == null || s.getLength() != 7) throw new Exception("ShipRecord (7 bytes) missing");
        int n = 0;
        for (String[] f : FIELDS)
            for (DataTypeComponent c : s.getDefinedComponents())
                if (f[0].equals(c.getFieldName())) { c.setComment(f[1]); n++; }
        if (n != FIELDS.length) throw new Exception("matched " + n + " of " + FIELDS.length);
        println("ShipRecord: " + n + " field comments");
    }
}
