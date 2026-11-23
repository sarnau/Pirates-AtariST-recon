// gVoyageState 0x3D5B2: the 0xA0-byte engine block of the map-sailing engine (MapVoyageEngine 0x2adbc), set up by
// SailVoyage 0x1c91c and saved / loaded with the game (block 11), so a voyage resumes exactly. InitBattleStruct does
// not clear it (only fills the shared tail). All fields are words; ...Ofs fields are offsets from A5 = 0x37D1C.
// Field roles from SailVoyage, the encounter code (+0x4E) and the food check (+0x16); +0x02/+0x04 and +0x64/+0x66
// are written / tested by the host but only interpreted inside the stack-coded engine.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyVoyageState extends GhidraScript {
    static final Object[][] F = {
        {0x02, "fineX", "fine x = map x * 256 + 0x80 (MapEngineInitPosition); fineX == fineY == 0 -> SailVoyage starts anew"},
        {0x04, "fineY", "fine y = map y * 128 + 0x40"},
        {0x06, "heading", "ship heading (0x40 at start, SetCursorFromHeading)"},
        {0x0C, "maxShipType", "largest ship type (& 7) in gParty's fleet"},
        {0x12, "nearestStormDist", "min stormDist over the storms this frame (9999 before the loop, 999 at init); < 700: target "
            + "speed (unk26) doubled; < skill * 64: heading pulled 0x10 towards windDir every other frame and speed halved; "
            + "noiseLevel target = nearestStormDist >> 2"},
        {0x14, "stormRespawnAngle", "windDir - Random(0x40) + 0x20: a storm that left the screen re-enters upwind on this bearing"},
        {0x20, "stormDx", "|fineX - stormX|"},
        {0x22, "stormDy", "|fineY - stormY|"},
        {0x2A, "stormRecOfs", "A5 offset of the current storm record: moveHistoryOfs + (i + 1) * 0x18"},
        {0x38, "stormDist", "distance ship - current storm: max(dx, dy) + min(dx, dy) / 2 (fine units)"},
        {0x68, "stormX", "current storm record (0x18 bytes copied to +0x68..+0x7F): fine x"},
        {0x6A, "stormY", "current storm record: fine y"},
        {0x1A, "mapX", "map x (NearestTown, MapFindPartyAtPosition)"},
        {0x1C, "mapY", "map y"},
        {0x1E, "scratch", "scratch; in the storm loop the storm's speed (i * 4 + 6) * 2 for SinMul/CosMulReg. The 6 written "
            + "inside a storm (0x2AF26) is a dead store: overwritten with 0 at 0x2B09E before any read"},
        {0x30, "viewX", "view origin x in fine/8 units (MapToScreenCoords); cleared on every start"},
        {0x32, "viewY", "view origin y in fine/8 units; cleared on every start"},
        {0x08, "townAlert", "copy of gTownAlert (was timeAtSea): alert level of the nearest town; 0 when the nearest town changes, "
            + "+ (8 - nearestTownDist) every 128 frames within 8 tiles; copied back after the voyage"},
        {0x0A, "onLand", "1 = the party is ashore (terrain & 1 == 0), 0 = at sea; set every frame (was named exitCode). On land: "
            + "GetSteeringInput(3) steps (walkDx/Dy), walking sprite, sea noise fades. Copied to gPartyLocation bit 0 after the voyage; "
            + "non-zero on resume -> mouse re-centred"},
        {0x0E, "leftTownTile", "1 once the party is on a tile other than a town (terrain != 0); reaching a town tile only ends "
            + "the voyage while it is set (so the start town does not count), then it is cleared"},
        {0x3A, "eventCode", "VoyageEventCode for this frame: 0 at the start of every frame; 1 sail ho (random), 2 food (days < 21, "
            + "every 4th), 3 reef (tile 0x5E/0x5F, ship type > 1), 4 a town reached, 5 crew < 8 per ship. Non-zero: "
            + "stored in gEngineResult and the engine returns"},
        {0x3C, "prevFineX", "fineX at the start of the frame (restored when the party may not enter the water)"},
        {0x3E, "prevFineY", "fineY at the start of the frame"},
        {0x44, "shipFineX", "where the ship is: fineX at the start of every frame at sea; prevFineX when landing in a town"},
        {0x46, "shipFineY", "where the ship is (y)"},
        {0x50, "steerLockFrames", "frames without steering (counts down; the ship keeps its heading): 6 after re-boarding"},
        {0x54, "arrivedByShip", "1 when the ship sailed into a town (the ship stays at shipFineX/Y = the last sea position); "
            + "on the next engine start the party begins ashore (onLand = 1, walks back to the ship) and it is cleared"},
        {0x60, "walkDx", "last on-land step from GetSteeringInput(3): -1 / 0 / 1 (x2 fine units)"},
        {0x62, "walkDy", "last on-land step (y). Re-boarding: heading = walkDy * 0x40 + 0x40, negated if walkDx < 0"},
        {0x10, "windDir", "wind direction (passed to sea battles, block +0x10)"},
        {0x16, "foodDays", "days of food left (CStr 161 'only %u days of food', capped at 20)"},
        {0x18, "windStrength", "season wind strength (|gMonth - 5| + 1) / 2"},
        {0x24, "initState", "0 new voyage, 1 resumed (SailVoyage), 2 running; MapVoyageEngine re-runs MapEngineInitPosition while < 2"},
        {0x26, "speed", "ship speed: moves speed / 2 fine units per frame along heading & 0xF0 (SinMul/CosMulReg); eases by 2 per "
            + "frame towards the target (signed byte at mainOfs2 + maxShipType * 16 + ((heading + 8 - windDir) >> 4 & 15) + (5 - skill) / 2) * 3, * 6 if nearestStormDist < 700, "
            + "halved inside a storm; 0 on a new voyage and when the ship runs aground"},
        {0x28, "frames", "frame counter; arriving costs frames / 64 + 1 days"},
        {0x2C, "townCount", "gTownCount at the start of the voyage"},
        {0x2E, "cityOfs", "current town as A5 offset (gCurrentCity - 0x37D1C); read back into gCurrentCity / gCurrentCityIndex"},
        {0x34, "nearestTownDist", "|town x - mapX| + |town y - mapY| in map tiles to the nearest town (MapEngineNearestTown), "
            + "updated every 128 frames at sea; < 8: townAlert += 8 - dist. Copied to gNearestTownDist after the voyage"},
        {0x4E, "encounterParty", "other party met: gOtherParties index + 1, 0 = none (MapFindPartyAtPosition)"},
        {0x52, "tileMapOfs", "0x688E: screen tile map 0x3E5AA - A5"},
        {0x5A, "noiseLevel", "sea-noise level for PlayNoiseBurst, 0 loud .. 0xFC silent (ApplyDigiVolumeTable.java)"},
        {0x64, "unused64", "-44 on a new voyage (SailVoyage); never read, only saved with the game"},
        {0x66, "unused66", "-88 on a new voyage (SailVoyage); never read, only saved with the game"},
        {0x80, "mainOfs", "0x2788: Main 0x3A4A4 - A5"},
        {0x84, "spriteFrameOfs", "0x6772: gSpriteFrame 0x3E48E - A5"},
        {0x86, "moveHistoryOfs", "0x680E: move history 0x3E52A - A5; 0x18-byte records, records 1..windStrength + 1 are the storms (stormX/Y at +0/+2)"},
        {0x8A, "resultOfs", "0x6CA0: gEngineResult 0x3E9BC - A5"},
        {0x90, "citiesOfs", "0x1EB8: gCities 0x39BD4 - A5"},
        {0x92, "skill", "clamp(gDifficulty - (gSpecialSkill == navigation), 0, 4)"},
        {0x94, "partyOfs", "0x02F3: &gParty - 1 (0x3800F) - A5"},
        {0x96, "hiddenSitesOfs", "0x32AA: gHiddenSites 0x3AFC6 - A5"},
        {0x9E, "mainOfs2", "0x2788: Main 0x3A4A4 - A5 (set by SailVoyage)"},
    };

    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "VoyageState", 0xA0, dtm);
        s.setPackingEnabled(false);
        for (Object[] f : F) s.replaceAtOffset((Integer) f[0], shortT, 2, (String) f[1], (String) f[2]);
        DataType evT = dtm.getDataType(new CategoryPath("/Pirates"), "VoyageEventCode");   // ApplyVoyageEvent.java
        if (evT != null && evT.getLength() == 2)
            s.replaceAtOffset(0x3A, evT, 2, "eventCode", s.getComponentAt(0x3A).getComment());
        // dead store inside a storm
        setPreComment(toAddr(0x2AF16L), "Inside a storm (nearestStormDist < skill * 64): every 32 frames scratch = 6 - a dead store,\n"
            + "scratch is set to 0 at 0x2B09E before anything reads it. Every other frame heading += 0x10 towards windDir.");
        s.setDescription("Map-sailing engine block (0xA0 bytes), saved with the game; see ApplyVoyageState.java");
        DataType d = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (d.getLength() != 0xA0) throw new Exception("VoyageState is " + d.getLength());

        clearListing(toAddr(0x3D5B2L), toAddr(0x3D5B2L + 0x9F));
        createData(toAddr(0x3D5B2L), d);
        createLabel(toAddr(0x3D5B2L), "gVoyageState", true, SourceType.USER_DEFINED);
        Address ta = toAddr(0x3A4A0L);
        clearListing(ta, ta.add(1));
        createData(ta, ShortDataType.dataType);
        createLabel(ta, "gTownAlert", true, SourceType.USER_DEFINED);
        setEOLComment(ta, "alert level of the nearest town (was DAT_0003a4a0). Raised by: lingering near it (VoyageState.townAlert), "
            + "avoided encounter +16 (VoyageEvent), sea battle ended without boarding +16, sea battle within 12 tiles "
            + "+ 24 - 2 * gNearestTownDist, land battle + frames / 99. Read by: SackTown (>= 12: gold hidden, CSt#26 "
            + "(alert - 12) / 15; loot = gold1000 * 1500 / (alert + 15)), SeaEncounter (ship strength alert / 6 + crew / 50 "
            + "- attitude; treasure galleon only if alert < Random() % 24), SailVoyage (> 15: DAT_0003e4e6[nation] = town)");
        // nearestTownDist after the voyage
        Address nd = toAddr(0x3A496L);
        clearListing(nd, nd.add(1));
        createData(nd, UnsignedShortDataType.dataType);   // compared unsigned (bcs/bhi)
        createLabel(nd, "gNearestTownDist", true, SourceType.USER_DEFINED);
        setEOLComment(nd, "VoyageState.nearestTownDist after the last voyage (map tiles). SeaEncounter: <= 12 on easy levels -> "
            + "ships of the nearest town's nation, > 12 random; < 7: attacking lowers the town's attitude. CaptureShip: "
            + "< its first argument + 5 costs the town 10 prosperity. SeaBattle: < 12 -> time at sea += 24 - 2 * dist");
        setPlateComment(toAddr(0x3D5B2L), "VoyageState gVoyageState: map-sailing engine block, saved as block 11. "
            + "Passed to InitBattleStruct (navigation skill) and MapVoyageEngine by SailVoyage.");
        println("gVoyageState @ 0x3d5b2: " + getDataAt(toAddr(0x3D5B2L)).getDataType().getName());
    }
}
