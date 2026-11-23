// SeaBattleBlock: the 0xA0-byte engine block of the sea battle (SeaBattle 0x1e424 -> SeaBattleStep 0x298be, block in A3).
// All fields are words. World coordinates are 16-bit units, the screen shows x >> 5 and y >> 6 (see sea_battle.md).
// The ...Ofs fields are offsets from the engine base A5 = 0x37D1C. Field roles from InitBattleShips, SeaBattleStep,
// SeaBattleRecenterOrEscape and SeaBattle.
//   short SeaBattleStep(SeaBattleBlock *block) is void; its bsr helpers (block in A3): SeaBattlePlayPendingSound,
//   SeaBattleRecenterOrEscape, SeaBattleDrawStatusNumbers, InitBattleShips.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;

public class ApplySeaBattleBlock extends GhidraScript {
    static final Object[][] F = {
        {0x02, "playerX", "player world x (16000 after re-centring)"},
        {0x04, "playerY", "player world y"},
        {0x06, "playerHeading", "0..255, 0 = north"},
        {0x08, "playerGuns", "min(gParty.cannon, crew / 4, (type + 2) * 4)"},
        {0x0A, "playerCrew", "min(gParty.crew + 8 - 8 * shipCount, (type + 2) * 32)"},
        {0x0C, "playerType", "flagship type (ships[0] & 7)"},
        {0x0E, "playerQuality", "gParty.morale / 2 + 4, clamped 0..16; reload = 0x90 - 8 * quality"},
        {0x10, "windDir", "wind direction (gVoyageState.windDir)"},
        {0x12, "playerDamage", "flagship damage (ships[0] & 0xF8); /16: 1 sails, 2 mast, 3+ hull, 5 sunk"},
        {0x14, "playerSails", "+1 full sails (speed x 1.5), -1 battle sails"},
        {0x16, "sailChange", "sail change in progress: counts 1..64, then playerSails flips"},
        {0x18, "playerTurnRate", "3 - (type + 2) / 4"},
        {0x1A, "windStrength", "0..2 (CSt#21)"},
        {0x1E, "scratch", "scratch word"},
        {0x20, "dx", "scratch: screen x / x distance to the enemy"},
        {0x22, "dy", "scratch: screen y / y distance to the enemy"},
        {0x24, "bearing", "direction from the player to the enemy (0..255)"},
        {0x26, "speed", "player speed this frame (-24..80)"},
        {0x28, "frames", "frame counter (0 -> InitBattleShips)"},
        {0x2A, "playerShotTimer", "-48 when a broadside is fired, counts up to 0"},
        {0x2C, "playerShotX", "player broadside position"},
        {0x2E, "playerShotY", ""},
        {0x30, "viewX", "world x of the screen's left edge"},
        {0x32, "viewY", "world y of the screen's top edge"},
        {0x34, "playerShotDir", "broadside direction (heading +- 64)"},
        {0x36, "playerShotRange", "19999 when fired"},
        {0x38, "range", "distance between the ships (start 2000 + rnd, 4000 against a fort)"},
        {0x3A, "event", "status event for SeaBattleStatusMessage: 2 guns ready, 5 contact, 6 out of range, "
            + "7 panel, 8 sunset, 9 enemy strikes, 10/11 sails changing / set, 12 enemy sails, ..."},
        {0x3C, "playerReload", "reload countdown"},
        {0x3E, "idleFrames", "frames without a hit; > 1500 -> event 8 (sunset)"},
        {0x40, "crewElsewhere", "gParty.crew not on the flagship (written back on escape)"},
        {0x42, "gunsElsewhere", "gParty.cannon not on the flagship"},
        {0x44, "fort", "0 at sea, 1 against a fort"},
        {0x46, "cityOfs", "current town as A5 offset (gCurrentCity - A5)"},
        {0x48, "aiStance", "enemy stance from Main+0x80[s]; bit 0 = sails"},
        {0x4A, "tileMapOfs", "0x688E: screen tile map - A5"},
        {0x54, "playerShotHit", "player broadside hit"},
        {0x56, "enemyShotHit", "enemy broadside hit"},
        {0x58, "queuedSound", "sound for SeaBattlePlayPendingSound, 0xFF = none"},
        {0x5A, "enemyShotScreenY", "scratch"},
        {0x5E, "enemyTurnRate", "3 - (type + 2) / 4"},
        {0x60, "enemyX", "enemy world x"},
        {0x62, "enemyY", "enemy world y"},
        {0x64, "enemyHeading", "0..255"},
        {0x66, "enemyTargetHeading", "AI course (multiple of 16)"},
        {0x68, "enemyShotTimer", "-48 when fired, counts up to 0"},
        {0x6A, "enemyShotX", ""},
        {0x6C, "enemyShotY", ""},
        {0x6E, "enemyShotDir", ""},
        {0x70, "enemyShotRange", "19999 when fired"},
        {0x72, "enemyDamage", "max 0x4F"},
        {0x74, "enemyGuns", "(|town attitude| & ~1) + record guns"},
        {0x76, "enemyCrew", "((|town attitude| & ~1) + record crew / 4) * 4"},
        {0x78, "enemyType", "ship type from the record"},
        {0x7A, "enemyReload", "reload countdown (0x90 - 8 * quality)"},
        {0x7C, "enemyQuality", "record quality"},
        {0x7E, "enemySails", "+1 full, 0 battle"},
        {0x80, "mainOfs", "0x2788: Main 0x3A4A4 - A5 (speed table +0, AI table +0x80)"},
        {0x84, "spriteFrameOfs", "0x6772: gSpriteFrame - A5"},
        {0x86, "moveHistoryOfs", "0x680E: 0x3E52A - A5"},
        {0x8A, "resultOfs", "0x6CA0: gEngineResult - A5"},
        {0x90, "citiesOfs", "0x1EB8: gCities - A5"},
        {0x92, "skill", "battle difficulty D = clamp(level + gDifficulty - (gSpecialSkill == gunnery), 0, 4)"},
        {0x94, "partyOfs", "0x02F3: &gParty - 1 - A5"},
        {0x96, "hiddenSitesOfs", "0x32AA: gHiddenSites - A5"},
        {0x98, "enemyShipOfs", "gEncounterShip (7-byte record) - A5"},
        {0x9C, "panelOfs", "0xF8D2: status panel coordinates - A5"},
    };

    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "SeaBattleBlock", 0xA0, dtm);
        s.setPackingEnabled(false);
        for (Object[] f : F) s.replaceAtOffset((Integer) f[0], shortT, 2, (String) f[1], (String) f[2]);
        s.setDescription("Sea-battle engine block (0xA0 bytes); see ApplySeaBattleBlock.java");
        DataType blk = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (blk.getLength() != 0xA0) throw new Exception("SeaBattleBlock is " + blk.getLength());
        DataType blkP = new PointerDataType(blk, 4, dtm);
        DataType point = dtm.getDataType(new CategoryPath("/Pirates"), "Point");
        if (point == null) {
            java.util.List<DataType> l = new java.util.ArrayList<>();
            dtm.findDataTypes("Point", l);
            point = l.get(0);
        }

        sig(0x1E424L, "SeaBattle", shortT, "block", blkP, "fort", shortT, "wind", shortT, "level", shortT);
        sig(0x1F23EL, "StartSeaBattle", shortT, "block", blkP, "fort", shortT, "level", shortT);
        sig(0x298BEL, "SeaBattleStep", VoidDataType.dataType, "block", blkP);
        sig(0x1F118L, "Boarding", shortT, "block", blkP);
        sig(0x1EFB2L, "SeaBattleStatusMessage", shortT, "event", shortT, "block", blkP, "windPos", point, "msgPos", point,
            "textPos", point);
        Function st = getFunctionAt(toAddr(0x298BEL));
        String c = "One sea battle on block (kept in A3; A5 = 0x37D1C engine base, A4 = soft stack at fp-4). Moves both "
            + "ships and broadsides until block->event is set; leaves via SeaBattleStepExit.";
        String old = st.getComment();
        if (old == null || !old.contains("One sea battle")) st.setComment(c + (old == null ? "" : "\n" + old));

        for (Object[] h : new Object[][]{{0x2A91CL, "SeaBattlePlayPendingSound"}, {0x2A932L, "SeaBattleRecenterOrEscape"},
                                         {0x2AA2EL, "SeaBattleDrawStatusNumbers"}, {0x2AAB6L, "InitBattleShips"}}) {
            Function f = getFunctionAt(toAddr((Long) h[0]));
            if (f == null || !f.getName().equals(h[1])) throw new Exception(h[1] + " not found");
            ParameterImpl p = new ParameterImpl("block", blkP, currentProgram.getRegister("A3"), currentProgram);
            f.updateFunction("__stdcall", null, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, p);
            f.setReturnType(VoidDataType.dataType, SourceType.USER_DEFINED);
            String o = f.getComment();
            if (o == null || !o.contains("bsr helper"))
                f.setComment("bsr helper of SeaBattleStep: block in A3 (not on the stack)." + (o == null ? "" : "\n" + o));
            println(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " | block@" + f.getParameter(0).getVariableStorage());
        }
    }

    void sig(long addr, String name, DataType ret, Object... params) throws Exception {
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
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
