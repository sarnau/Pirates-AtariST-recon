// MeleeBlock (0xA0 bytes): the bytes the earlier scripts left undefined. Checked: every (d,An) displacement (A0..A5)
// and every (A3) / (A3)+ / -(A3) in Melee*, MeleeStep (the engine), MeleeSetup, MeleeInitPositions and Duel, plus Melee's
// stack block (MeleeBlock block, used through named fields only). The only hit at these offsets, pea (0x1,A0) in Melee,
// is a computed string pointer, not the block.
// Result: all unused - +0x00, +0x1C, +0x30..+0x33, +0x44..+0x4F, +0x56..+0x67, +0x6E, +0x7A, and the engine-block tail
// slots +0x82, +0x88, +0x8C..+0x8F, +0x98..+0x9B (sea battle's enemyShipOfs and a free slot), +0x9E (voyage's mainOfs2).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyMeleeBlockFields extends GhidraScript {
    Structure s;
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        s = (Structure) dtm.getDataType(new CategoryPath("/Pirates"), "MeleeBlock");
        if (s == null || s.getLength() != 0xA0) throw new Exception("MeleeBlock (0xA0 bytes) missing");
        DataType by = ByteDataType.dataType, sh = ShortDataType.dataType;
        put(0x00, sh, "unused00", "never accessed");
        put(0x1C, sh, "unused1C", "never accessed");
        put(0x30, arr(by, 4), "unused30", "never accessed");
        put(0x44, arr(by, 12), "unused44", "never accessed");
        put(0x56, arr(by, 18), "unused56", "never accessed");
        put(0x6E, sh, "unused6E", "never accessed");
        put(0x7A, sh, "unused7A", "never accessed");
        put(0x82, sh, "unused82", "engine-block tail slot, not used by any engine");
        put(0x88, sh, "unused88", "engine-block tail slot, not used by any engine");
        put(0x8C, arr(by, 4), "unused8C", "engine-block tail slots, not used by any engine");
        put(0x98, arr(by, 4), "unused98", "engine-block tail slots (sea battle: enemyShipOfs); not used by the melee");
        put(0x9E, sh, "unused9E", "engine-block tail slot (the voyage engine's mainOfs2); not used by the melee");
        println("MeleeBlock: gaps filled");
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
