// VoyageState (0xA0 bytes, gVoyageState 0x3D5B2): the bytes ApplyVoyageState.java left undefined. Checked:
//   - every (d,An) displacement in MapVoyageEngine, MapEngine*, MapFind*, MapToScreen*, SailVoyage and the functions
//     taking a VoyageState *, and
//   - every absolute / A5-relative reference to 0x3D5B2 + offset (only ClearGameState's whole-block clear and the
//     block copies in SailVoyage / WriteSaveGame / ReadSaveGame).
// Result: one scratch Point inside the storm-record copy, everything else unused (written as part of the block only).
//   +0x78 mouseCenter  Point scratch: MapVoyageEngine sets (h 160, v 100), GlobalToLocal + SetMousePosition when it
//                      resumes with the party ashore (the same centre InitBattleStruct uses). It lies in the storm
//                      record copy (+0x68..+0x7F), whose bytes past stormX / stormY are not read.
//   Unused: +0x00, +0x36, +0x40..+0x43, +0x48..+0x4D, +0x56..+0x59, +0x5C..+0x5F, storm record copy +0x6C..+0x77 and
//   +0x7C..+0x7F, and the engine-block tail slots the voyage engine does not use: +0x82, +0x88, +0x8C..+0x8F,
//   +0x98..+0x9D (other engines: ship record / move table; InitBattleStruct does not set them for the voyage).
// This port's Point is {h, v} and Rect {left, top, right, bottom} (x first).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyVoyageStateFields extends GhidraScript {
    Structure s;
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        s = (Structure) dtm.getDataType(new CategoryPath("/Pirates"), "VoyageState");
        if (s == null || s.getLength() != 0xA0) throw new Exception("VoyageState (0xA0 bytes) missing");
        DataType by = ByteDataType.dataType, sh = ShortDataType.dataType;
        DataType point = dtm.getDataType(new CategoryPath("/MacTypes"), "Point");

        put(0x00, sh, "unused00", "never accessed on its own (block base: ClearGameState clears the block, save / load copy it)");
        put(0x36, sh, "unused36", "never accessed");
        put(0x40, arr(by, 4), "unused40", "never accessed");
        put(0x48, arr(by, 6), "unused48", "never accessed");
        put(0x56, arr(by, 4), "unused56", "never accessed");
        put(0x5C, arr(by, 4), "unused5C", "never accessed");
        put(0x6C, arr(by, 12), "stormRecRest", "rest of the 0x18-byte storm record copy (+0x68..+0x7F); not read");
        put(0x78, point, "mouseCenter", "scratch Point (h 160, v 100): MapVoyageEngine re-centres the mouse here when it resumes ashore; inside the storm record copy");
        put(0x7C, arr(by, 4), "stormRecRest2", "last 4 bytes of the storm record copy; not read");
        put(0x82, sh, "unused82", "engine-block tail slot, not set or read by the voyage engine");
        put(0x88, sh, "unused88", "engine-block tail slot, not set or read by the voyage engine");
        put(0x8C, arr(by, 4), "unused8C", "engine-block tail slots, not set or read by the voyage engine");
        put(0x98, arr(by, 6), "unused98", "engine-block tail (other engines: ship record / move table), not used by the voyage engine");
        println("VoyageState: gaps filled");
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
