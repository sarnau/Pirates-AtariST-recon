// SeaBattleBlock (0xA0 bytes): the bytes the earlier scripts left undefined. Checked:
//   - every (d,An) displacement (A0..A5) and every (A3) / (A3)+ / -(A3) / movem in SeaBattle*, SeaBattleStep (the
//     engine), InitBattleShips and StartSeaBattle - the only hits at these offsets are ShipRecord.nation reads (+1 of
//     gEncounterShip through A0), not the block;
//   - the callers' stack blocks (SStack_b6 in AttackTown and the encounter path): only named fields are used. AttackTown
//     reuses the same block as a LandBattleBlock for the assault (SetupCoastalBattle / LandBattle).
// Result: all unused - +0x00, +0x1C, +0x4C..+0x53, +0x5C, and the engine-block tail slots +0x82, +0x88, +0x8C..+0x8F,
// +0x9A, +0x9E (the last is the voyage engine's mainOfs2; see EngineBlock).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplySeaBattleBlockFields extends GhidraScript {
    Structure s;
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        s = (Structure) dtm.getDataType(new CategoryPath("/Pirates"), "SeaBattleBlock");
        if (s == null || s.getLength() != 0xA0) throw new Exception("SeaBattleBlock (0xA0 bytes) missing");
        DataType by = ByteDataType.dataType, sh = ShortDataType.dataType;
        put(0x00, sh, "unused00", "never accessed (cleared with the block by InitBattleStruct)");
        put(0x1C, sh, "unused1C", "never accessed");
        put(0x4C, new ArrayDataType(by, 8, 1, dtm), "unused4C", "never accessed");
        put(0x5C, sh, "unused5C", "never accessed");
        put(0x82, sh, "unused82", "engine-block tail slot, not used by any engine");
        put(0x88, sh, "unused88", "engine-block tail slot, not used by any engine");
        put(0x8C, new ArrayDataType(by, 4, 1, dtm), "unused8C", "engine-block tail slots, not used by any engine");
        put(0x9A, sh, "unused9A", "engine-block tail slot, not used by any engine");
        put(0x9E, sh, "unused9E", "engine-block tail slot (the voyage engine's mainOfs2); not used by the sea battle");
        // named fields without a comment: the counterparts of the documented player fields
        String[][] cm = {{"playerShotY", "player broadside position y"}, {"enemyShotX", "enemy broadside position x"},
            {"enemyShotY", "enemy broadside position y"}, {"enemyShotDir", "enemy broadside direction: enemyHeading +- 64 (not rounded, unlike playerShotDir)"}};
        for (String[] x : cm)
            for (DataTypeComponent c : s.getDefinedComponents())
                if (x[0].equals(c.getFieldName()) && c.getComment() == null) c.setComment(x[1]);
        for (DataTypeComponent c : s.getDefinedComponents())
            if ("playerShotDir".equals(c.getFieldName()))
                c.setComment("broadside direction: ((playerHeading + 8) & 0xF0) +- 64 (heading rounded to 16 first)");
        println("SeaBattleBlock: gaps filled");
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
