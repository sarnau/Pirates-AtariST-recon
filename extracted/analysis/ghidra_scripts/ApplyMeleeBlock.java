// The 0xA0-byte engine block of the sword fight (land_and_melee.md, A.1) and the generic tail shared by all engine
// blocks (InitBattleStruct). All fields are words. The tail holds A5-relative offsets from the engine base
// A5 = 0x37D1C, so engine code reaches globals as A5 + block->xxxOfs.
//   EngineBlock (0xA0): generic view - only the tail set up by InitBattleStruct is named.
//   MeleeBlock  (0xA0): MeleeSetup's local block, passed to MeleeStep (fp@8 -> A3).
//   void InitBattleStruct(EngineBlock *block, long specialSkill, long level)   0x17aac
//   void MeleeStep(MeleeBlock *block)                                          0x2bc96
//   MeleeInitPositions / MaybeMeleeShiftToPlayer / MaybeMeleeShiftToEnemy / MeleePlayPendingSound: bsr helpers
//   inside MeleeStep that use the block in A3 (custom storage).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;
import java.util.*;

public class ApplyMeleeBlock extends GhidraScript {
    DataTypeManager dtm;
    DataType shortT;

    static final Object[][] TAIL = {
        {0x80, "mainOfs", "0x2788: Main 0x3A4A4 - A5"},
        {0x84, "spriteFrameOfs", "0x6772: gSpriteFrame 0x3E48E - A5"},
        {0x86, "moveHistoryOfs", "0x680E: move history 0x3E52A - A5"},
        {0x8A, "resultOfs", "0x6CA0: gEngineResult 0x3E9BC - A5"},
        {0x90, "citiesOfs", "0x1EB8: gCities 0x39BD4 - A5"},
        {0x92, "skill", "enemy skill: clamp(level + gDifficulty - (gSpecialSkill == specialSkill), 0, 4)"},
        {0x94, "partyOfs", "0x02F3: &gParty - 1 (0x3800F) - A5"},
        {0x96, "hiddenSitesOfs", "0x32AA: gHiddenSites 0x3AFC6 - A5"},
    };

    static final Object[][] MELEE = {
        {0x02, "playerX", "player x"},
        {0x04, "playerY", "player y"},
        {0x06, "playerWeapon", "0 Rapier, 1 Longsword, 2 Cutlass"},
        {0x08, "menP", "player's men (copied from / back to MeleeRecord.menP)"},
        {0x0A, "playerPoints", "player balance points"},
        {0x0C, "stateBaseOfs", "A5 offset of state 0"},
        {0x0E, "hitFlash", "hit-flash flags"},
        {0x10, "playerPose", "player pose index"},
        {0x12, "playerState", "player state index"},
        {0x14, "playerPoseOfs", "player pose offset"},
        {0x16, "playerStateOfs", "player state offset"},
        {0x18, "inputBits", "inverted input bits"},
        {0x1A, "command", "command 1..9"},
        {0x1E, "scratch", "scratch"},
        {0x20, "attack", "attack (low byte used)"},
        {0x22, "distance", "distance between the fighters"},
        {0x24, "farFlag", "fighters far apart"},
        {0x26, "playerFrontX", "player front x"},
        {0x28, "frameCounter", "frame counter"},
        {0x2A, "joyY", "joystick y"},
        {0x2C, "joyX", "joystick x"},
        {0x2E, "mode", "MeleeMode (0 crew, 1 duel, -1 intro)"},
        {0x34, "event", "1 won, 2 left the field, 3 lost, 4 redraw"},
        {0x36, "exhaustedSide", "side that ran out of balance points"},
        {0x38, "guardP", "player guard mask"},
        {0x3A, "guardE", "opponent guard mask"},
        {0x3C, "aiButtonMode", "AI button mode"},
        {0x3E, "queuedSound", "queued sound, 0xFF = none"},
        {0x40, "delayedSound1", "delayed sound"},
        {0x42, "delayedSound2", "delayed sound"},
        {0x50, "textXEnemy", "text x, enemy panel"},
        {0x52, "textXPlayer", "text x, player panel"},
        {0x54, "textY", "text y"},
        {0x68, "oppX", "opponent x"},
        {0x6A, "oppPose", "opponent pose index"},
        {0x6C, "oppY", "opponent y"},
        {0x70, "menE", "enemy men (copied from / back to MeleeRecord.menE)"},
        {0x72, "enemyPoints", "enemy balance points"},
        {0x74, "oppState", "opponent state index"},
        {0x76, "oppStateOfs", "opponent state offset"},
        {0x78, "oppPoseOfs", "opponent pose offset"},
        {0x7C, "oppFrontX", "opponent front x"},
        {0x7E, "enemyWeapon", "0 Rapier, 1 Longsword, 2 Cutlass"},
        {0x9C, "moveTableOfs", "0x235C: gFencingMoves 0x3A078 - A5"},
    };

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        shortT = ShortDataType.dataType.clone(dtm);
        CategoryPath cat = new CategoryPath("/Pirates");

        DataType eng = build(cat, "EngineBlock", "Engine block (0xA0 bytes); only the shared tail set by InitBattleStruct is named. "
            + "The ...Ofs fields are offsets from the engine base A5 = 0x37D1C.", TAIL);
        List<Object[]> all = new ArrayList<>(Arrays.asList(MELEE));
        all.addAll(Arrays.asList(TAIL));
        DataType mel = build(cat, "MeleeBlock", "Sword-fight engine block (0xA0 bytes, land_and_melee.md A.1): built by MeleeSetup, "
            + "stepped by MeleeStep. The ...Ofs fields are offsets from the engine base A5 = 0x37D1C.", all.toArray(new Object[0][]));
        DataType engP = new PointerDataType(eng, 4, dtm), melP = new PointerDataType(mel, 4, dtm);
        DataType longT = LongDataType.dataType;

        sig(0x17AACL, "InitBattleStruct", "Clears block (0x28 longs, not for gVoyageState) and the move history (0x20 longs), "
            + "fills the shared tail (A5 offsets, skill), flushes events and centres the mouse. block == NULL only does the reset.",
            "block", engP, "specialSkill", longT, "level", longT);
        sig(0x2BC96L, "MeleeStep", "One step of the sword fight on block (kept in A3; A5 = 0x37D1C engine base).", "block", melP);

        for (Object[] h : new Object[][]{{0x2C71AL, "MeleeInitPositions"}, {0x2C69EL, "MaybeMeleeShiftToPlayer"},
                                         {0x2C6DCL, "MaybeMeleeShiftToEnemy"}, {0x2C76EL, "MeleePlayPendingSound"}}) {
            Function f = getFunctionAt(toAddr((Long) h[0]));
            if (f == null || !f.getName().equals(h[1])) throw new Exception(h[1] + " not found");
            ParameterImpl p = new ParameterImpl("block", melP, currentProgram.getRegister("A3"), currentProgram);
            f.updateFunction("__stdcall", null, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, p);
            f.setReturnType(VoidDataType.dataType, SourceType.USER_DEFINED);
            String c = "bsr helper of MeleeStep: block in A3 (not on the stack).";
            String old = f.getComment();
            if (old == null || !old.contains("bsr helper")) f.setComment(c + (old == null ? "" : "\n" + old));
            println(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " | block@" + f.getParameter(0).getVariableStorage());
        }

        // MeleeSetup's local block at fp-0xA0 (Ghidra Stack[-0xa4]).
        Function ms = getFunctionAt(toAddr(0x21802L));
        StackFrame fr = ms.getStackFrame();
        Variable v = fr.getVariableContaining(-0xA4);
        if (v != null && v.getStackOffset() != -0xA4) throw new Exception("MeleeSetup: variable at " + v.getStackOffset());
        for (int o = -0xA4; o < -0xA4 + 0xA0; o++) {
            Variable w = fr.getVariableContaining(o);
            if (w != null && w.getStackOffset() != -0xA4) fr.clearVariable(w.getStackOffset());
        }
        if (v == null) v = fr.createVariable("block", -0xA4, mel, SourceType.USER_DEFINED);
        else { v.setDataType(mel, true, true, SourceType.USER_DEFINED); v.setName("block", SourceType.USER_DEFINED); }
        println("MeleeSetup local: " + v.getName() + " " + v.getDataType().getName() + " @ " + v.getStackOffset());
    }

    DataType build(CategoryPath cat, String name, String desc, Object[][] fields) throws Exception {
        StructureDataType s = new StructureDataType(cat, name, 0xA0, dtm);
        s.setPackingEnabled(false);
        for (Object[] f : fields) s.replaceAtOffset((Integer) f[0], shortT, 2, (String) f[1], (String) f[2]);
        s.setDescription(desc);
        DataType d = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (d.getLength() != 0xA0) throw new Exception(name + " is " + d.getLength());
        return d;
    }

    void sig(long addr, String name, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(VoidDataType.dataType);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        String old = f.getComment();
        if (old == null || !old.contains(comment.substring(0, 30))) f.setComment(comment + (old == null ? "" : "\n" + old));
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
