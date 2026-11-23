// LandUnit (16 bytes) and LandBattleBlock (0xA0) of the land assault (land_and_melee.md B.1-B.2).
//   void SetupCoastalBattle(LandBattleBlock *block, short mode)  0x1cc2a
//     Builds the battlefield in gScreenTiles: InitBattleStruct(block, 0, 0); approach dx/dy = sign(party - town);
//     4-bit mask of approach side + land neighbours -> gCoastStartPos[mask] -> BuildMapView; land tiles cleared to 'T';
//     9-24 woods / swamp clusters; the town ('P'/'Q') with spread citizens100 / 4 + 3. mode 1 (fort sea battle,
//     from SeaBattle) stops after DrawScreenTiles; mode 0 also places the units in gLandUnits[1..7]:
//     player units 1-3 from gParty.crew, defenders 7..4 (4 cavalry, a garrison of type 3 when the town has forts).
//     The setup reuses some engine fields: +0x04 crew left to place, +0x34/+0x36 approach dx/dy, +0x42 mode.
//   short LandBattle(LandBattleBlock *block) 0x152b4 - 1 victory, 0 defeat; void LandBattleStep(LandBattleBlock *block) 0x15cc8;
//   void PlaceRandomTerrainTile(LandBattleBlock *block) 0x1d240; void GetUnitTileEffect(LandBattleBlock *block) 0x1d302.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyLandBattleBlock extends GhidraScript {
    DataTypeManager dtm;

    static final Object[][] F = {
        {0x00, "counter", "setup: loop counter for PlaceRandomTerrainTile"},
        {0x04, "selectedUnit_crewLeft", "engine: selected player unit (1-3); setup: crew still to place"},
        {0x06, "tileEffect_defendersLeft", "engine: terrain effect under the current unit (0 clear, 1 cover, 2 swamp, 3 water); setup: defenders still to place"},
        {0x08, "speed_fortsLeft", "engine: speed of the current unit (2 * (9 / (effect + 3)), cavalry +4 on clear, x1.5 above morale 16); setup: forts left"},
        {0x0A, "event", "1 redraw player morale, 2 victory, 3 defeat, 4 redraw enemy morale, 5 redraw terrain"},
        {0x0C, "panelMoraleSel", "morale of the selected unit (panel)"},
        {0x0E, "frames", "frame counter"},
        {0x14, "targetUnit", "displayed enemy unit (nearest target of the selected unit)"},
        {0x16, "fireLatch", "fire latch"},
        {0x18, "aggressive", "AI aggressive flag"},
        {0x1E, "scratch", "setup: coast mask * 2"},
        {0x20, "cx", "setup: cluster / town centre tile x, then player start x"},
        {0x22, "cy", "setup: cluster / town centre tile y, then player start y"},
        {0x24, "spread", "setup: cluster spread (6) / town spread"},
        {0x26, "tileBase", "setup: tile char base ('V' woods, 'T' clear, 'P' town)"},
        {0x2C, "queuedSound", "sound of the shot (0x17 player, 0x16 defender); 0xFF each frame"},
        {0x28, "moved", "moved this frame (|dx| + |dy|; -1 after firing); GetUnitTileEffect result in the setup"},
        {0x2A, "panelMoraleEnemy", "morale of the displayed enemy unit (panel)"},
        {0x2E, "cityOfs", "gCurrentCity - A5"},
        {0x30, "garrisonX", "town / garrison position (setup: town map x, then centre tile << 5)"},
        {0x32, "garrisonY", ""},
        {0x34, "explosion_approachDx", "engine: explosion pending; setup: sign(party.x - town.x)"},
        {0x36, "fireButton_approachDy", "engine: fire button; setup: sign(party.y - town.y)"},
        {0x3E, "framesSinceShot", "frames since the last shot"},
        {0x40, "tileEffectSel", "terrain effect under the selected unit"},
        {0x42, "lastTileSel_mode", "engine: last tile char under the selected unit; setup: mode"},
        {0x44, "tileEffectEnemy", "terrain effect under the enemy unit"},
        {0x46, "lastTileEnemy", "last tile char under the enemy unit"},
        {0x48, "musketsXP", "x of the player musket number"},
        {0x4A, "musketsXE", "x of the enemy musket number"},
        {0x56, "garrisonUnit", "garrison unit index"},
        {0x5A, "scratch2", "scratch"},
        {0x5C, "nearestDist", "nearest target distance"},
        {0x5E, "nearestUnit", "nearest target index"},
        {0x60, "visPlayers_x", "every 16 frames: 54 per visible player unit; then attacker / target x"},
        {0x62, "enemies_y", "every 16 frames: 54 per living defender (0 -> victory); then attacker / target y"},
        {0x64, "playerMen_firepower", "every 16 frames: player men (< 2 -> defeat); then firepower = strength * muskets / 16"},
        {0x66, "strength", "attacker strength men * morale / 80 (cavalry x4); after a shot the target men"},
    };
    static final Object[][] TAIL = {
        {0x80, "mainOfs", "0x2788: Main - A5"}, {0x84, "spriteFrameOfs", "0x6772: gSpriteFrame - A5"},
        {0x86, "unitsOfs", "0x680E: gLandUnits 0x3E52A - A5"}, {0x8A, "resultOfs", "0x6CA0: gEngineResult - A5"},
        {0x90, "citiesOfs", "0x1EB8: gCities - A5"}, {0x92, "skill", "0 here"},
        {0x94, "partyOfs", "0x02F3: &gParty - 1 - A5"}, {0x96, "hiddenSitesOfs", "0x32AA: gHiddenSites - A5"},
    };

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType shortT = ShortDataType.dataType.clone(dtm);

        StructureDataType u = new StructureDataType(cat, "LandUnit", 0, dtm);
        u.setPackingEnabled(false);
        u.add(shortT, 2, "x", "0..0x4FF (sprite x = x / 4 + 14, tile = x >> 5)");
        u.add(shortT, 2, "y", "0..0x25F (sprite y = y / 4 + 40)");
        u.add(shortT, 2, "men", "0 = dead");
        u.add(shortT, 2, "flags", "bits 0-2 type (1 pirates, 2 infantry, 3 garrison, 4 cavalry), 4-6 merge target, 7 visible");
        u.add(shortT, 2, "muskets", "musket factor in 1/16 (muskets = men * f / 16)");
        u.add(shortT, 2, "morale", "0..79 (start 0x4F); CSt#25[morale / 16]");
        u.add(shortT, 2, "targetX", "movement target x (0 = none)");
        u.add(shortT, 2, "targetY", "movement target y");
        u.setDescription("Land-battle unit (16 bytes): gLandUnits[i] at 0x3E52A + 16 i; 1-3 player, 4-7 defenders");
        DataType unit = dtm.addDataType(u, DataTypeConflictHandler.REPLACE_HANDLER);
        if (unit.getLength() != 16) throw new Exception("LandUnit is " + unit.getLength());

        StructureDataType s = new StructureDataType(cat, "LandBattleBlock", 0xA0, dtm);
        s.setPackingEnabled(false);
        for (Object[] f : F) s.replaceAtOffset((Integer) f[0], shortT, 2, (String) f[1], (String) f[2]);
        s.replaceAtOffset(0x68, unit, 16, "unit", "work copy of the unit being processed (BlockMove to / from gLandUnits)");
        for (Object[] f : TAIL) s.replaceAtOffset((Integer) f[0], shortT, 2, (String) f[1], (String) f[2]);
        s.setDescription("Land-assault engine block (0xA0 bytes, land_and_melee.md B.2); SetupCoastalBattle reuses a few fields");
        DataType blk = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (blk.getLength() != 0xA0) throw new Exception("LandBattleBlock is " + blk.getLength());
        DataType blkP = new PointerDataType(blk, 4, dtm);
        DataType voidT = VoidDataType.dataType;

        sig(0x1CC2AL, "SetupCoastalBattle", voidT, "Builds the coastal battlefield in gScreenTiles: approach dx/dy = "
            + "sign(party - town) (land mode: horizontal only), coast template gCoastStartPos[mask] -> BuildMapView, land "
            + "cleared to 'T', 9-24 woods / swamp clusters, the town ('P'/'Q'). mode 1 (fort sea battle) stops after "
            + "DrawScreenTiles; mode 0 also places player units 1-3 (from gParty.crew) and defenders 7..4 (4 cavalry; "
            + "a garrison when the town has forts) in gLandUnits. Reuses +0x04, +0x34/+0x36, +0x42 as setup scratch.",
            "block", blkP, "mode", shortT);
        sig(0x152B4L, "LandBattle", shortT, "Land assault: panel, sprites (MSpr gLandBattleSprites[6] and 29-34), then "
            + "LandBattleStep until gEngineResult is 2 victory (returns 1) or 3 defeat (returns 0; CStr 317 unless the crew "
            + "is gone); 1 / 4 redraw the player / enemy morale (CSt#25[morale / 16]), 5 the terrain (CSt#141). Time at sea "
            + "+= frames / 99.", "block", blkP);
        sig(0x15CC8L, "LandBattleStep", voidT, "Runs land-battle frames (VBL + 15 each) until block->event is set: every 16 "
            + "frames totals (no defenders -> 2 victory, player men < 2 or 1000 frames without a shot -> 3 defeat; every 64 "
            + "frames aggressive = defenders outweigh half the visible player units); fire cycles the selected unit; each "
            + "unit moves by joystick (selected unit) or towards its target, gets terrain / visibility, fires at the "
            + "nearest enemy within 128 (damage halved in cover, doubled in water, /4 against the garrison), and the AI "
            + "picks attack / hold / fall back to the garrison. On 2 / 3 writes gParty.crew and town soldiers10 back.",
            "block", blkP);
        sig(0x16AA0L, "LandBattleInitSelection", voidT, "First frame of LandBattleStep: selects player unit 1 and enemy "
            + "unit 4 (targetUnit), and takes unit 4's position (gLandUnits[4], 0x3E56A) as garrisonX / garrisonY.",
            "block", blkP);
        sig(0x168EAL, "UpdateLandBattlePanel", voidT, "Every frame: draws men and muskets (men * muskets / 16) of the selected "
            + "player unit (x 8 / musketsXP, y 176) and of targetUnit (x 168 / musketsXE); keeps panelMoraleSel / "
            + "panelMoraleEnemy and tileEffectSel / tileEffectEnemy up to date. Sets event 4 when the enemy morale "
            + "changes its /16 step and event 5 when the tile char under either unit changes (lastTileSel_mode / "
            + "lastTileEnemy). +0x06 holds the tile char here.", "block", blkP);
        sig(0x1564CL, "DrawLandBattlePanel", voidT, "Draws the land-battle panel (0,155)-(319,199) with a window frame and the "
            + "CSt#141 labels: 'Pirate party' (x 72) / 'Defenders' (x 168) at y 168; '   men,    muskets' at x 8 and 168, "
            + "y 176; 'Morale:' with CSt#25[4] 'Strong' for both sides at y 184; 'Terrain:' at y 192. Stores the x of the "
            + "musket numbers: musketsX[0] = width of 'men, ' + 8 (player), musketsX[1] = musketsX[0] + 160 (defenders); "
            + "LandBattle passes &block->musketsXP.", "musketsX", new PointerDataType(shortT, 4, dtm));

        DataType ids = new ArrayDataType(shortT, 6, 2, dtm);
        clearListing(toAddr(0x37450L), toAddr(0x3745BL));
        createData(toAddr(0x37450L), ids);
        createLabel(toAddr(0x37450L), "gLandBattleSprites", true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(0x37450L), "MSpr ids loaded by LandBattle (16, 26, 27, 46, 47, 36)");
        sig(0x1D240L, "PlaceRandomTerrainTile", voidT, null, "block", blkP);
        sig(0x1D302L, "GetUnitTileEffect", voidT, null, "block", blkP);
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
