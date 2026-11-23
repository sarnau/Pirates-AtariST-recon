// LandBattleBlock (0xA0 bytes): the bytes the earlier scripts left undefined. Checked: every (d,An) displacement
// (A0..A5) and every (A3) / (A3)+ / -(A3) in LandBattle*, LandBattleStep, LandBattleInitSelection, SetupCoastalBattle
// (block in A5), DrawLandBattlePanel and UpdateLandBattlePanel. The hits at these offsets are other pointers:
// gThePort->fgColor (+0x12 through A0 = gThePort in LandBattle), gCurrentCity->nation / y (+3 / +2), and
// DrawLandBattlePanel's parameter, which is &block->musketsXP (its +2 is musketsXE). AttackTown uses the same stack
// block as a SeaBattleBlock for the approach and as a LandBattleBlock for the assault.
// Result: all unused - +0x02, +0x10..+0x13, +0x1A..+0x1D, +0x38..+0x3D, +0x4C..+0x55, +0x58, +0x78..+0x7F (after the
// 16-byte unit copy), and the engine-block tail slots +0x82, +0x88, +0x8C..+0x8F, +0x98..+0x9F.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyLandBattleBlockFields extends GhidraScript {
    Structure s;
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        s = (Structure) dtm.getDataType(new CategoryPath("/Pirates"), "LandBattleBlock");
        if (s == null || s.getLength() != 0xA0) throw new Exception("LandBattleBlock (0xA0 bytes) missing");
        DataType by = ByteDataType.dataType, sh = ShortDataType.dataType;
        put(0x02, sh, "unused02", "never accessed");
        put(0x10, arr(by, 4), "unused10", "never accessed");
        put(0x1A, arr(by, 4), "unused1A", "never accessed");
        put(0x38, arr(by, 6), "unused38", "never accessed");
        put(0x4C, arr(by, 10), "unused4C", "never accessed");
        put(0x58, sh, "unused58", "never accessed");
        put(0x78, arr(by, 8), "unused78", "never accessed (after the 16-byte unit copy)");
        put(0x82, sh, "unused82", "engine-block tail slot, not used by any engine");
        put(0x88, sh, "unused88", "engine-block tail slot, not used by any engine");
        put(0x8C, arr(by, 4), "unused8C", "engine-block tail slots, not used by any engine");
        put(0x98, arr(by, 8), "unused98", "engine-block tail slots (sea battle: enemyShipOfs / panelOfs; voyage: mainOfs2); not used by the land battle");
        for (DataTypeComponent c : s.getDefinedComponents())
            if ("garrisonY".equals(c.getFieldName()) && c.getComment() == null)
                c.setComment("town / garrison position y (setup: town map y, then centre tile << 5)");
        println("LandBattleBlock: gaps filled");
    }

    DataType arr(DataType t, int n) { return new ArrayDataType(t, n, t.getLength(), dtm); }

    void put(int off, DataType t, String name, String comment) throws Exception {
        for (int i = 0; i < t.getLength(); i++) {
            DataTypeComponent c = s.getComponentAt(off + i);
            if (c != null && c.getFieldName() != null && !c.getFieldName().equals(name))
                throw new Exception("+0x" + Integer.toHexString(off + i) + " is already " + c.getFieldName());
        }
        s.replaceAtOffset(off, t, t.getLength(), name, comment);
    }
}
