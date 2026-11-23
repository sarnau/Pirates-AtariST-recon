// The record passed to Melee / MeleeSetup (see land_and_melee.md, A.0).
//   MeleeRecord (12 bytes): +0 menP, +2 moraleP, +4 menE, +6 moraleE (words; menP / menE are written back after the
//   fight), +8 opponent, +9 nation, +10 skill, +11 mode (bytes).
//     opponent: role from CSt#24 (0 Guard, 1 Suitor, 2 Mutineer, 3 Enemy captain, 4 Captain) - or, when nation is 0xFF,
//               a CaptainId (named captain, FormatCaptainName)
//     nation:   CSt#9 adjective (0 Spanish, 1 English, 2 French, 3 Dutch, 4 pirate, 5 unknown - left out of the title);
//               0xFF = named captain
//     skill:    enemy fencing level (MeleeSetup: clamp(level + gDifficulty - fencing specialist, 0, 4))
//     mode:     MeleeMode - 0 crew battle (AttackTown, Boarding), 1 duel (Duel), -1 intro fight (RunIntroScript;
//               no weapon menu, no panel)
//   short Melee(short anim, MeleeRecord *rec)       0x2129e (anim +8, rec +10) - returns 1 won, 0 fled, -1 lost
//   short MeleeSetup(MeleeRecord *rec, short weapon) 0x21802 (rec +8, weapon +12) - weapon 0 Rapier, 1 Longsword, 2 Cutlass
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyMeleeRecord extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType shortT = ShortDataType.dataType.clone(dtm), byteT = ByteDataType.dataType;

        EnumDataType m = new EnumDataType(cat, "MeleeMode", 1);
        m.add("MELEE_CREW", 0, "crew battle: boarding, town assault");
        m.add("MELEE_DUEL", 1, "one-to-one sword fight (Duel)");
        m.add("MELEE_INTRO", 0xFF, "-1: the intro fight after the copy-protection quiz; no weapon menu, no panel");
        m.setDescription("MeleeRecord.mode (signed byte)");
        DataType mode = dtm.addDataType(m, DataTypeConflictHandler.REPLACE_HANDLER);

        StructureDataType s = new StructureDataType(cat, "MeleeRecord", 0, dtm);
        s.setPackingEnabled(false);
        s.add(shortT, 2, "menP", "player's men (written back after the fight)");
        s.add(shortT, 2, "moraleP", "player's morale");
        s.add(shortT, 2, "menE", "enemy men (written back after the fight)");
        s.add(shortT, 2, "moraleE", "enemy morale");
        s.add(byteT, 1, "opponent", "CSt#24 role (0 Guard, 1 Suitor, 2 Mutineer, 3 Enemy captain, 4 Captain); a CaptainId when nation == 0xFF");
        s.add(byteT, 1, "nation", "CSt#9 adjective (0 Spanish .. 4 pirate, 5 unknown = not shown); 0xFF = named captain");
        s.add(byteT, 1, "skill", "enemy fencing level");
        s.add(mode, 1, "mode", "MeleeMode: 0 crew battle, 1 duel, -1 intro fight");
        s.setDescription("Fight description passed to Melee / MeleeSetup (12 bytes)");
        DataType rec = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (rec.getLength() != 12) throw new Exception("MeleeRecord is " + rec.getLength());
        DataType recp = new PointerDataType(rec, 4, dtm);

        sig(0x2129EL, "Melee", shortT, null, "anim", shortT, "rec", recp);
        sig(0x21802L, "MeleeSetup", shortT, "Builds the 0xA0-byte engine block from rec (see land_and_melee.md A.1) and runs MeleeStep until "
            + "the fight ends; weapon 0 Rapier, 1 Longsword, 2 Cutlass. Writes the surviving men back to rec->menP / menE. "
            + "Returns 2 - event: 1 won, 0 fled, -1 lost.", "rec", recp, "weapon", shortT);
        Function f = getFunctionAt(toAddr(0x2129EL));
        String c = "Fight scene: shows picture anim and the title (nation adjective + opponent role, or the captain's name), "
            + "offers the weapon menu (not in the intro fight), runs MeleeSetup(rec, weapon) and handles the outcome (crew battle "
            + "lost -> CapturedByEnemy, crew losses subtracted; duel lost -> CStr 301). Returns 1 won, 0 fled, -1 lost.";
        String old = f.getComment();
        if (old == null || !old.contains("Fight scene")) f.setComment(c + (old == null ? "" : "\n" + old));
    }

    void sig(long addr, String name, DataType ret, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        if (comment != null) {
            String old = f.getComment();
            if (old == null || !old.contains(comment.substring(0, 30))) f.setComment(comment + (old == null ? "" : "\n" + old));
        }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
