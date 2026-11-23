// EngineBlock (0xA0 bytes): the common view of the four engine blocks that InitBattleStruct prepares - VoyageState
// (gVoyageState), SeaBattleBlock, LandBattleBlock and MeleeBlock. InitBattleStruct clears all 0x28 longs (except for
// gVoyageState) and fills the shared tail; each engine then addresses its data A5-relative through these offsets.
// The slots below were checked with a scan of every (d,An) access in the engine functions (SeaBattle*, InitBattleShips,
// LandBattle*, Melee*, MapVoyageEngine, MapEngine*, SailVoyage, SetupCoastalBattle ...):
//   +0x00 engineData[0x20]  engine-specific part, 0x80 bytes as longs (InitBattleStruct clears it long by long)
//   +0x80 .. +0x96          the shared tail InitBattleStruct sets (mainOfs, spriteFrameOfs, moveHistoryOfs,
//                           resultOfs, citiesOfs, skill, partyOfs, hiddenSitesOfs) - already defined
//   +0x98 engineOfs98       sea battle: enemyShipOfs (gEncounterShip - A5; SeaBattle, InitBattleShips); unused elsewhere
//   +0x9C engineOfs9C       sea battle: panelOfs (&gSeaPanelLayout - A5); melee: moveTableOfs (&gFencingMoves - A5)
//   +0x9E engineOfs9E       voyage: mainOfs2 (Main - A5, set by SailVoyage, read by MapVoyageEngine)
//   unused in every engine: +0x82, +0x88, +0x8C..+0x8F, +0x9A
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyEngineBlockFields extends GhidraScript {
    Structure s;
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        s = (Structure) dtm.getDataType(new CategoryPath("/Pirates"), "EngineBlock");
        if (s == null || s.getLength() != 0xA0) throw new Exception("EngineBlock (0xA0 bytes) missing");
        DataType by = ByteDataType.dataType, sh = ShortDataType.dataType;
        // as longs: InitBattleStruct clears the block one long at a time (a byte array split that into 4 byte stores)
        put(0x00, new ArrayDataType(UnsignedLongDataType.dataType, 0x20, 4, dtm), "engineData",
            "engine-specific part (0x80 bytes): VoyageState / SeaBattleBlock / LandBattleBlock / MeleeBlock");
        put(0x82, sh, "unused82", "not used by any engine");
        put(0x88, sh, "unused88", "not used by any engine");
        put(0x8C, new ArrayDataType(by, 4, 1, dtm), "unused8C", "not used by any engine");
        put(0x98, sh, "engineOfs98", "sea battle: enemyShipOfs (gEncounterShip - A5; SeaBattle, InitBattleShips); unused elsewhere");
        put(0x9A, sh, "unused9A", "not used by any engine");
        put(0x9C, sh, "engineOfs9C", "sea battle: panelOfs (&gSeaPanelLayout - A5); melee: moveTableOfs (&gFencingMoves - A5)");
        put(0x9E, sh, "engineOfs9E", "voyage: mainOfs2 (Main - A5; SailVoyage sets, MapVoyageEngine reads)");
        s.setDescription("Common view of an engine block (0xA0): engine-specific head + the A5-offset tail InitBattleStruct fills "
            + "- ApplyEngineBlockFields.java");
        println("EngineBlock: fully defined");
    }

    void put(int off, DataType t, String name, String comment) throws Exception {
        for (int i = 0; i < t.getLength(); i++) {
            DataTypeComponent c = s.getComponentAt(off + i);
            if (c != null && c.getFieldName() != null && !c.getFieldName().equals(name))
                throw new Exception("+0x" + Integer.toHexString(off + i) + " is already " + c.getFieldName());
        }
        s.replaceAtOffset(off, t, t.getLength(), name, comment);
    }
}
