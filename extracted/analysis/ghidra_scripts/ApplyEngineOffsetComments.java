// Comments every A5-relative computed access in the three engine loops SeaBattleStep, MapVoyageEngine and
// MeleeStep with the global (and field) it reaches, and appends an offset-field -> global table to each loop's
// function comment. Re-runnable (pre-comments are overwritten, the table section is replaced).
//
// The engine loops load A5 = 0x37D1C (gEngineA5Base) and index it with offsets kept in the block. Every offset is
// "&global - 0x37D1C", stored at run time; all of them are constants except the city / ship ones:
//   InitBattleStruct (every engine):
//     +0x80 mainOfs        0x2788 -> gMainTables 0x3A4A4
//     +0x84 spriteFrameOfs 0x6772 -> gSpriteFrame 0x3E48E (MSprId8[8], per actor slot)
//     +0x86 moveHistoryOfs 0x680E -> gMoveHistory_gLandUnits 0x3E52A
//     +0x8A resultOfs      0x6CA0 -> gEngineResult 0x3E9BC
//     +0x90 citiesOfs      0x1EB8 -> gCities 0x39BD4 (City[], inside gCityData)
//     +0x94 partyOfs       0x02F3 -> 0x3800F = gParty - 1 (!): partyOfs + k reaches gParty byte k - 1
//     +0x96 hiddenSitesOfs 0x32AA -> gHiddenSites 0x3AFC6 (no loop reads it)
//   SeaBattle (SeaBattleBlock): +0x46 cityOfs = gCurrentCity - A5 (per call), +0x98 enemyShipOfs = gEncounterShip - A5
//     (per call), +0x9C panelOfs -0x72E -> gSeaPanelLayout 0x375EE, +0x4A tileMapOfs 0x688E -> gScreenTiles 0x3E5AA
//   SailVoyage (gVoyageState): +0x2E cityOfs = gCurrentCity - A5 (MapEngineNearestTown moves it to the nearest
//     gCities record), +0x9E mainOfs2 0x2788 -> gMainTables, +0x52 tileMapOfs 0x688E -> gScreenTiles
//   MeleeSetup (MeleeBlock): +0x9C moveTableOfs 0x235C -> gFencingMoves 0x3A078; MeleeStep derives
//     stateBaseOfs = moveTableOfs + 0x10 (-> gFencingMoves.states) and playerStateOfs / oppStateOfs /
//     playerPoseOfs / oppPoseOfs = stateBaseOfs + id * 0x18 (-> gFencingMoves.states[id]).
// A typed pointer local is not used: the offsets are loaded from the block at run time, and the decompiler already
// folds A5 to the constant (labels A5_00F etc. are just 0x37D1C + displacement), so comments are the deliverable.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import java.util.*;

public class ApplyEngineOffsetComments extends GhidraScript {
    static final String MARK = "A5 offset fields (A5 = gEngineA5Base 0x37D1C; ofs = &global - A5):";

    void c(long addr, String text) {
        Address a = toAddr(addr);
        Instruction in = getInstructionAt(a);
        if (in == null) throw new RuntimeException("no instruction at " + a);
        currentProgram.getListing().setComment(a, CommentType.PRE, text);
    }

    void table(String fn, String text) {
        Function f = getGlobalFunctions(fn).get(0);
        String old = f.getComment();
        if (old == null) old = "";
        int i = old.indexOf(MARK);
        if (i >= 0) old = old.substring(0, i);
        old = old.replaceAll("\\s+$", "");
        f.setComment((old.isEmpty() ? "" : old + "\n") + MARK + "\n" + text);
    }

    @Override
    public void run() throws Exception {
        String P = " (partyOfs = gParty - 1)";
        // ---------------- SeaBattleStep ----------------
        c(0x2994c, "A5[spriteFrameOfs + i] = gSpriteFrame[i], i 4..7 (0x11 for 4/5, 0x16 for 6/7)");
        c(0x29a54, "A5[mainOfs + playerType * 16 + sector] = gMainTables.speed[playerType][sector], sector = ((heading + 8 - windDir) >> 4) & 0xF");
        c(0x29aba, "A5[panelOfs + 0xE] = gSeaPanelLayout.speedY");
        c(0x29abe, "A5[panelOfs + 8] = gSeaPanelLayout.playerSpeedX");
        c(0x29bca, "A5[spriteFrameOfs + 1] = gSpriteFrame[1] (player ship)");
        c(0x29c02, "A5[tileMapOfs + row * 40 + col] = gScreenTiles[row][col]");
        c(0x29dc0, "A5[spriteFrameOfs + slot] = gSpriteFrame[slot]: 4 = player shot splash, 2 = hit on the enemy");
        c(0x2a1c2, "A5[mainOfs + 0x80 + idx] = gMainTables.aiManoeuvre (flat byte index idx)");
        c(0x2a2e6, "A5[mainOfs + enemyType * 16 + sector] = gMainTables.speed[enemyType][sector]");
        c(0x2a35a, "A5[panelOfs + 0xE] = gSeaPanelLayout.speedY");
        c(0x2a35e, "A5[panelOfs + 0xA] = gSeaPanelLayout.enemySpeedX");
        c(0x2a3fc, "A5[spriteFrameOfs + 3] = gSpriteFrame[3] (enemy ship)");
        c(0x2a62c, "A5[spriteFrameOfs + slot] = gSpriteFrame[slot]: 5 = enemy shot splash, 0 = hit on the player");
        c(0x2a82c, "A5[resultOfs] = gEngineResult = event");
        c(0x2a846, "A5[partyOfs + 3] = gParty.crew (word) = playerCrew + crewElsewhere" + P);
        c(0x2a862, "A5[partyOfs + 5] = gParty.cannon = playerGuns + gunsElsewhere" + P);
        c(0x2a882, "A5[partyOfs + 0x14] = gParty.ships[0] = playerType + (playerDamage & 0xF0)" + P);
        c(0x2a894, "A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = -1 (default: no other ship picked)");
        c(0x2a8be, "A5[partyOfs + 0xF] = gParty.shipCount" + P);
        c(0x2a8de, "A5[partyOfs + i + 0x14] = gParty.ships[i]" + P);
        c(0x2a90a, "A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = i: the other ship (1..shipCount-1) with the highest type (ships[i] & 7); only when fort == 0, aiStance bit 1 clear, enemyDamage < 16");
        table("SeaBattleStep",
            "  mainOfs +0x80 (0x2788) -> gMainTables: speed[type][sector] (+type*16), aiManoeuvre (+0x80)\n" +
            "  spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 1 player ship, 3 enemy ship, 4/5 shot splash, 2/0 hits\n" +
            "  moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits byte 0 (best other ship index, -1 = none)\n" +
            "  resultOfs +0x8A (0x6CA0) -> gEngineResult (event)\n" +
            "  partyOfs +0x94 (0x2F3) -> gParty - 1: +3 crew, +5 cannon, +0xF shipCount, +0x14 ships[]\n" +
            "  panelOfs +0x9C (-0x72E, SeaBattle) -> gSeaPanelLayout: +8/+0xA speed x, +0xE speedY\n" +
            "  tileMapOfs +0x4A (0x688E, SeaBattle) -> gScreenTiles[25][40]\n" +
            "  (helpers: cityOfs +0x46 = gCurrentCity, enemyShipOfs +0x98 = gEncounterShip, per call)");

        // ---------------- MapVoyageEngine ----------------
        c(0x2aecc, "A5[mainOfs2 + maxShipType * 16 + sector] = gMainTables.speed[maxShipType][sector], sector = ((heading + 8 - windDir) >> 4) & 0xF");
        c(0x2b02a, "A5[spriteFrameOfs + 6] = gSpriteFrame[6] = 0x2E / 0x2F (blinks with frames)");
        c(0x2b098, "A5[spriteFrameOfs + 4] = gSpriteFrame[4] (party sprite; +0x30 when maxShipType > 2)");
        c(0x2b16a, "A5[resultOfs] word = gEngineResult+0 = viewX * 2 (map view h; gEngineResult+0..3 used as a Point here)");
        c(0x2b1e0, "A5[resultOfs + 2] word = gEngineResult+2 = viewY * 2 (map view v)");
        c(0x2b1ee, "A5[resultOfs] long = gEngineResult+0..3 (Point view h, v) -> BuildMapView");
        c(0x2b33e, "A5[spriteFrameOfs + 6] = gSpriteFrame[6] = 0x3C");
        c(0x2b49e, "A5[cityOfs + 1] = gCities[n].x (nearest town; cityOfs = &gCities[n] - A5)");
        c(0x2b4ba, "A5[cityOfs + 2] = gCities[n].y (nearest town)");
        c(0x2b524, "A5[partyOfs + 3] = gParty.crew (word)" + P);
        c(0x2b52e, "A5[partyOfs + 0xF] = gParty.shipCount" + P);
        c(0x2b564, "A0 = A5 + partyOfs + i * 0x1C = (party i) - 1: i 0 = gParty, 1..3 = gOtherParties[i - 1]; " +
                   "(0xF,A0) shipCount, (3,A0) crew, (9,A0):(0xD,A0) = foodTons:foodFrac");
        c(0x2b642, "A5[tileMapOfs + row * 40 + col] = gScreenTiles[row][col]");
        c(0x2b670, "A5[partyOfs + 0xF] = gParty.shipCount" + P);
        c(0x2b68c, "A5[partyOfs + i + 0x14] = gParty.ships[i]" + P);
        c(0x2b6aa, "A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = i: the last ship with type (ships[i] & 7) > 1 (VOYAGE_REEF)");
        c(0x2b6ee, "A0 = A5 + stormRecOfs, stormRecOfs = moveHistoryOfs + (i + 1) * 0x18: storm record i in the gMoveHistory_gLandUnits buffer (read into block->stormX..)");
        c(0x2b920, "A0 = A5 + stormRecOfs: storm record in the gMoveHistory_gLandUnits buffer (written back from block->stormX..)");
        c(0x2b9b8, "A5[partyOfs + 1] = gParty.x = mapX" + P);
        c(0x2b9cc, "A5[partyOfs + 2] = gParty.y = mapY" + P);
        c(0x2ba24, "A5[resultOfs] = gEngineResult = eventCode");
        table("MapVoyageEngine",
            "  mainOfs2 +0x9E (0x2788, SailVoyage) -> gMainTables.speed[maxShipType][sector] (+type*16)\n" +
            "  spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 4 ship / walker, 6 marker (0x2E/0x2F, 0x3C)\n" +
            "  moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits: byte 0 ship index; +(i+1)*0x18 storm records (stormRecOfs)\n" +
            "  resultOfs +0x8A (0x6CA0) -> gEngineResult: byte = eventCode; words +0/+2 = view h/v * 2 for BuildMapView\n" +
            "  partyOfs +0x94 (0x2F3) -> gParty - 1: +1 x, +2 y, +3 crew, +0xF shipCount, +0x14 ships[]; + i*0x1C = gOtherParties[i-1]\n" +
            "  cityOfs +0x2E (gCurrentCity - A5, then the nearest gCities record) -> City: +1 x, +2 y\n" +
            "  tileMapOfs +0x52 (0x688E, SailVoyage) -> gScreenTiles[25][40]");

        // ---------------- MeleeStep ----------------
        String S = " (stateBaseOfs = moveTableOfs + 0x10 = gFencingMoves.states - A5)";
        c(0x2bd72, "A5[stateBaseOfs - 0x10 + bits] = gFencingMoves.joyToCommand[bits & 0xF]" + S);
        c(0x2bdba, "A5[playerStateOfs + command + 9] = gFencingMoves.states[playerState].next[command - 1]");
        c(0x2bde2, "A5[playerStateOfs + 0x13] = gFencingMoves.states[playerState].altNext");
        c(0x2be08, "A5[playerStateOfs + 0x16] = gFencingMoves.states[playerState].guard");
        c(0x2be18, "A5[playerStateOfs + 0x15] = gFencingMoves.states[playerState].attack");
        c(0x2bf3c, "A5[playerStateOfs + 9] = gFencingMoves.states[playerState].pose");
        c(0x2bf92, "A5[scratch] = gFencingMoves.states[playerPose].partFrame[i - 3] (scratch = playerPoseOfs + i - 3, i 3..5)");
        c(0x2bfa6, "A5[scratch + 3] = gFencingMoves.states[playerPose].partDx[i - 3]");
        c(0x2bfe0, "A5[scratch + 6] = gFencingMoves.states[playerPose].partDy[i - 3]");
        c(0x2c046, "A5[spriteFrameOfs + i] = gSpriteFrame[i] = partFrame + 0x80 (player bank, slots 3..5)");
        c(0x2c07c, "A5[playerStateOfs + 0x14] = gFencingMoves.states[playerState].step");
        c(0x2c0dc, "A5[playerStateOfs + 0x17] = gFencingMoves.states[playerState].code");
        c(0x2c0fa, "A5[moveHistoryOfs + ((frameCounter >> 1) & 0xF)] = gMoveHistory_gLandUnits byte n (16-byte move history) = code");
        c(0x2c15a, "A5[moveHistoryOfs + (((frameCounter >> 1) - aiDelay) & 0xF)] = gMoveHistory_gLandUnits byte n (AI replays the player's move)");
        c(0x2c1b2, "A5[oppStateOfs + (command & 0xF) + 9] = gFencingMoves.states[oppState].next[command - 1]");
        c(0x2c1da, "A5[oppStateOfs + 0x13] = gFencingMoves.states[oppState].altNext");
        c(0x2c200, "A5[oppStateOfs + 0x16] = gFencingMoves.states[oppState].guard");
        c(0x2c210, "A5[oppStateOfs + 0x15] = gFencingMoves.states[oppState].attack");
        c(0x2c344, "A5[oppStateOfs + 9] = gFencingMoves.states[oppState].pose");
        c(0x2c38c, "A5[scratch] = gFencingMoves.states[oppPose].partFrame[i] (scratch = oppPoseOfs + i, i 0..2)");
        c(0x2c39e, "A5[scratch + 3] = gFencingMoves.states[oppPose].partDx[i]");
        c(0x2c3e0, "A5[scratch + 6] = gFencingMoves.states[oppPose].partDy[i]");
        c(0x2c446, "A5[spriteFrameOfs + i] = gSpriteFrame[i] = partFrame + 0x20 + 0x80 (opponent bank, slots 0..2)");
        c(0x2c484, "A5[oppStateOfs + 0x14] = gFencingMoves.states[oppState].step");
        c(0x2c696, "A5[resultOfs] = gEngineResult = event");
        table("MeleeStep",
            "  moveTableOfs +0x9C (0x235C, MeleeSetup) -> gFencingMoves; stateBaseOfs = +0x10 -> .states, - 0x10 -> .joyToCommand\n" +
            "  playerStateOfs / oppStateOfs / playerPoseOfs / oppPoseOfs = stateBaseOfs + id * 0x18 -> gFencingMoves.states[id]:\n" +
            "    +0 partFrame[3], +3 partDx[3], +6 partDy[3], +9 pose, +0xA next[9], +0x13 altNext, +0x14 step, +0x15 attack, +0x16 guard, +0x17 code\n" +
            "  spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 0..2 opponent parts, 3..5 player parts\n" +
            "  moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits as byte[16] move history (the AI replays it with aiDelay)\n" +
            "  resultOfs +0x8A (0x6CA0) -> gEngineResult (event)");
        println("done");
    }
}
