// EngineBlockU: the five 0xA0-byte views of one engine block (EngineBlock common tail, VoyageState, SeaBattleBlock,
// LandBattleBlock, MeleeBlock). Only AttackTown 0x10FC0 really shares one buffer between engines: its local at
// fp-0xB2 is first the fort's SeaBattleBlock (StartSeaBattle) and, when you come by land, the LandBattleBlock
// (SetupCoastalBattle + LandBattle). Everywhere else each function sees only its own engine and keeps the specific type.
// AttackTown's other locals:
//   fp-0xB6 crewElsewhere  block.sea.crewElsewhere after the fort battle: the crew not on the flagship (the flagship holds
//                          at most (type + 2) * 32). The town melee gets menP = crew - crewElsewhere, so after a fort battle
//                          only the flagship's men storm the town; by land (or with no forts) it is 0 and all your men fight.
//   fp-0xB4 soldiers10     garrison soldiers10 + 10 for the silver train + 10 for the treasure fleet, capped at 255
//   fp-0x12 unused12       set to 0, never read
//   fp-0x10 message        CStrId: CSTR_MEN_SCALE_WALLS_FORT, or CSTR_MEN_ENTER_TOWN_ENCOUNTER without forts
//   fp-0xE  picture        AnimId of the melee: ANIM_FORT, or ANIM_ALLEY without forts
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyEngineBlockUnion extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        String[][] members = {{"EngineBlock", "common", "shared tail filled by InitBattleStruct (+0x80..+0x9F)"},
            {"VoyageState", "voyage", "map sailing (gVoyageState)"}, {"SeaBattleBlock", "sea", "sea battle, incl. the fort battle"},
            {"LandBattleBlock", "land", "land battle at a town"}, {"MeleeBlock", "melee", "sword fight"}};
        UnionDataType u = new UnionDataType(cat, "EngineBlockU", dtm);
        for (String[] m : members) {
            DataType t = dtm.getDataType(cat, m[0]);
            if (t == null || t.getLength() != 0xA0) throw new Exception(m[0] + " (0xA0 bytes) missing");
            u.add(t, m[1], m[2]);
        }
        u.setDescription("One 0xA0-byte engine block seen as any engine; AttackTown reuses one for the fort and the land battle - ApplyEngineBlockUnion.java");
        DataType ut = dtm.addDataType(u, DataTypeConflictHandler.REPLACE_HANDLER);

        Function f = getGlobalFunctions("AttackTown").get(0);
        StackFrame fr = f.getStackFrame();
        // Ghidra offsets = fp offset - 4; clear stale pieces inside the block (-0xB6 .. -0x17)
        for (Variable v : fr.getStackVariables())
            if (v.getStackOffset() > -0xB6 && v.getStackOffset() < -0x16) fr.clearVariable(v.getStackOffset());
        set(fr, -0xB6, "block", ut, "fort battle (block.sea), then the land battle (block.land) - the same buffer");
        set(fr, -0xBA, "crewElsewhere", ShortDataType.dataType, "crew not on the flagship after the fort battle; the melee gets crew - this");
        set(fr, -0xB8, "soldiers10", UnsignedShortDataType.dataType, "garrison + 10 silver train + 10 treasure fleet, max 255");
        set(fr, -0x16, "unused12", ShortDataType.dataType, "set to 0, never read");
        set(fr, -0x14, "message", dtm.getDataType(cat, "CStrId"), "CSTR_MEN_SCALE_WALLS_FORT / CSTR_MEN_ENTER_TOWN_ENCOUNTER");
        set(fr, -0x12, "picture", dtm.getDataType(cat, "AnimId"), "melee picture: ANIM_FORT / ANIM_ALLEY");

        // MeleeRecord.menP: the town value is crew - crewElsewhere, not losses at sea
        Structure mr = (Structure) dtm.getDataType(cat, "MeleeRecord");
        for (DataTypeComponent c : mr.getDefinedComponents())
            if ("menP".equals(c.getFieldName()))
                c.setComment("player's men: town crew - crewElsewhere (after a fort battle only the flagship's men; else all), "
                    + "crew on the flagship (boarding), 1 (duel), 100 / 10 (intro); written back - crew fights lose the difference");
        println("EngineBlockU (5 views); AttackTown.block typed; MeleeRecord.menP comment fixed");
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        if (t == null) throw new Exception("type for " + name + " missing");
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception("offset " + off + " inside " + v.getName());
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }
}
