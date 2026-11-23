// LandUnit (16 bytes, gLandUnits[8] = gMoveHistory_gLandUnits; LandBattleBlock.unit is the work copy): flags typed with
// the LandUnitFlags enum (land_and_melee.md "unit record"; SetupCoastalBattle / LandBattleStep):
//   bits 0-2 type: LU_PIRATES 1 (units 1-3), LU_INFANTRY 2, LU_FORT 3 (the garrison: FORT sprite, always visible, never
//   dies, damage / 4), LU_CAVALRY 4 (unit 4: no muskets, strength x 4, +4 speed on clear); bits 4-6 the unit to merge
//   into on arrival (LU_MERGE_MASK; set to garrisonUnit << 4); bit 7 LU_VISIBLE. 0 = dead.
// The other fields keep their verified comments.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyLandUnitFields extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        EnumDataType e = new EnumDataType(cat, "LandUnitFlags", 2, dtm);
        e.add("LU_NONE", 0, "dead / empty slot");
        e.add("LU_PIRATES", 1, "type: the player's men (units 1-3), musket factor 10..15");
        e.add("LU_INFANTRY", 2, "type: defending infantry, musket factor (gDifficulty + 1) * 2 + rnd(6)");
        e.add("LU_FORT", 3, "type: the fort garrison - FORT sprite, always visible, never dies, damage against it / 4");
        e.add("LU_CAVALRY", 4, "type: cavalry (unit 4) - no muskets, strength x 4, +4 speed on clear ground");
        e.add("LU_TYPE_MASK", 7, "bits 0-2: the type");
        e.add("LU_MERGE_MASK", 0x70, "bits 4-6: index of the unit to merge into on arrival (garrisonUnit << 4)");
        e.add("LU_VISIBLE", 0x80, "bit 7: visible");
        e.setDescription("LandUnit.flags: type, merge target, visible - ApplyLandUnitFields.java");
        DataType fl = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);

        Structure s = (Structure) dtm.getDataType(cat, "LandUnit");
        if (s == null || s.getLength() != 16) throw new Exception("LandUnit (16 bytes) missing");
        DataTypeComponent c = s.getComponentAt(6);
        if (c == null || !"flags".equals(c.getFieldName())) throw new Exception("LandUnit.flags not at +6");
        s.replaceAtOffset(6, fl, 2, "flags", "LandUnitFlags: bits 0-2 type (pirates, infantry, fort garrison, cavalry), 4-6 merge target, 7 visible; 0 = dead");
        println("LandUnit.flags -> LandUnitFlags");
    }
}
