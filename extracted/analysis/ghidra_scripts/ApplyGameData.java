// Names the map, city, setup, party and save-game code and globals of PIRATES.DAT.
// See analysis/game_data.md. Safe to run more than once.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class ApplyGameData extends GhidraScript {
    void fn(long a, String name, String plate) throws Exception {
        Address ad = toAddr(a);
        Function f = getFunctionAt(ad);
        if (f == null) { disassemble(ad); f = createFunction(ad, name); }
        if (f != null) f.setName(name, SourceType.USER_DEFINED); else createLabel(ad, name, true);
        if (plate != null) setPlateComment(ad, plate);
    }
    void lbl(long a, String name, String c) throws Exception {
        createLabel(toAddr(a), name, true);
        if (c != null) setEOLComment(toAddr(a), c);
    }

    @Override public void run() throws Exception {
        // ---- map
        fn(0x1f66e, "LoadMapData", "Loads Font 16 (map tiles) -> gMapTiles, Data 1 -> 0x3A078, Data 4 (40x25 block grid)\n"
            + "-> gMapBlockGrid, Data 3 (256 blocks x 8 rows, 2 bits per point) -> gMapBlocks; then stamps\n"
            + "terrain 0 (town) at every city position.");
        fn(0x19fe8, "GetTerrain", "GetTerrain(x 0..159, y 0..199): 0 town, 1 shoals, 2 land, 3 sea.\n"
            + "(gMapBlocks[gMapBlockGrid[(y>>3)*40 + (x>>2)]*8 + (y&7)] >> (6-2*(x&3))) & 3");
        fn(0x19dc8, "BuildMapView", "BuildMapView(x*64, y*32): fills gScreenTiles (40x25 tile chars) from a 10x13-point\n"
            + "window of the terrain, 4x2 tiles per point (DrawMapCell).");
        fn(0x19ea6, "DrawMapCell", "One terrain point -> 4x2 tile chars: 'P' | gTerrainTileBase[t] + rand()%4 with\n"
            + "srand((2x+1)*0x3001 + (2y+1)*0x4200); coast edge tiles (^0x30 top row, |0x31 left column) where\n"
            + "water and non-water meet.");
        fn(0x19b96, "DrawScreenTiles", "Draws gScreenTiles (25 rows x 40 chars) with DrawTileString.");
        fn(0x2c8fc, "DrawTileString", "Draws a string of tile chars ('P' = tile 0) from gMapTiles with MOVEP, 8x8 per char.");
        fn(0x1cc2a, "SetupCoastalBattle", "Builds the coastal battle screen around the current town (land mask of the 4\n"
            + "neighbours selects the start position from gCoastStartPos).");
        lbl(0x3a6a6, "gMapTiles", "Font 16 'mapfont': 72 tiles x 32 bytes");
        lbl(0x3a078, "gFencingMoves", "Data 1: fencing move table (see open_data.md)");
        lbl(0x3ebc8, "gMapBlockGrid", "Data 4: 40x25 block numbers");
        lbl(0x3d7ae, "gMapBlocks", "Data 3: 256 blocks x 8 bytes, 4 points x 2 bits per byte");
        lbl(0x3e5aa, "gScreenTiles", "40x25 tile characters of the current view");
        lbl(0x375a0, "gTerrainTileBase", "terrain -> tile base: town 0, shoal 0x0C, land 4, sea 8");
        // ---- cities / era data
        fn(0x1b19c, "LoadCities", "LoadCities(era id): City resource -> gCityHeader (routes, count, 28-byte records).");
        fn(0x1b224, "LoadMainTables", "LoadMainTables(era id): Main resource (512 bytes) -> gMainTables.");
        fn(0x11a72, "ShowCityInfo", "City Information text (CSt# 131): flags 0x80 known, +3 nation, +4 forts,\n"
            + "+5 soldiers/10, +6 citizens/100, +7 gold/1000, +8 prosperity (>>6 -> CSt# 14).");
        lbl(0x39bb2, "gCityHeader", "16 treasure-fleet + 16 silver-train city indices, then count");
        lbl(0x39bd2, "gCityCount", "number of City records (incl. 2 route waypoints)");
        lbl(0x39bd4, "gCities", "28-byte city records");
        lbl(0x3a49a, "gTownCount", "gCityCount - 2");
        lbl(0x3a4a4, "gMainTables", "Main resource, 512 bytes");
        lbl(0x3a5a4, "gNationShipTable", "Main+0x100: 4 nations x 5 x 7 bytes");
        lbl(0x3a63e, "gTileEffect", "Main+0x19A: 16 bytes indexed by tile char & 15");
        lbl(0x3a64e, "gCoastStartPos", "Main+0x1AA: 16 x (x, y) by coastline mask");
        // ---- starting setups
        fn(0x1b3a2, "ChooseFamousExpedition", "Menu (CStr 129) -> Char 17..22, loads its era's cities and tables, applies it.");
        fn(0x1b48e, "ChooseStartingSetup", "Offers up to 4 Char setups from gSetupChoices[nation*4..].");
        fn(0x1bbde, "ApplyStartingSetup", "Copies a Char record into the party block, ship list, reputation, ranks, nation\n"
            + "matrix; picks one of 4 start positions and the nearest town.");
        lbl(0x375a6, "gSetupChoices", "4 Char ids per option");
        // ---- party and player state
        lbl(0x38010, "gParty", "party block, 28 bytes (saved): x, y, crew.w, cannon, nation, gold/10.w, ...");
        lbl(0x38011, "gPartyY", null);
        lbl(0x38012, "gCrew", "word");
        lbl(0x38014, "gCannon", "byte");
        lbl(0x38015, "gPlayerNation", "0 Spain 1 England 2 France 3 Holland");
        lbl(0x38016, "gGold10", "word, gold / 10");
        lbl(0x38018, "gFoodHi", "food = gFoodHi<<8 | gFoodLo; days = food / crew");
        lbl(0x38019, "gGoodsTons", null);
        lbl(0x3801a, "gCargo2Tons", "name at 0x3A47E");
        lbl(0x3801c, "gFoodLo", null);
        lbl(0x3801d, "gFleetPoints", "sum of (ship type & 7)*2+2");
        lbl(0x3801e, "gShipCount", null);
        lbl(0x38020, "gMorale", "/4+1 -> CSt# 10 angry..happy");
        lbl(0x38023, "gShips", "8 ship bytes: type in low nibble (CSt# 11), damage in high nibble");
        lbl(0x3802c, "gOtherParties", "3 more 28-byte party blocks (saved)");
        lbl(0x3e4a6, "gPlayerState", "260 bytes saved as one block");
        lbl(0x3e4a7, "gDifficulty", "0..3 apprentice..swashbuckler (CSt# 17)");
        lbl(0x3e4aa, "gSetupId", "Char id");
        lbl(0x3e4ac, "gPersonalGold10", "personal share, gold / 10");
        lbl(0x3e4af, "gLand50Acres", "land in units of 50 acres");
        lbl(0x3e4b0, "gLostRelative", "CSt# 13: sister, father, mother, uncle");
        lbl(0x3e4b1, "gDiscontent", "rises with time, lowers morale");
        lbl(0x3e4b2, "gReputation", "5 signed bytes: Spain, England, France, Holland, pirates");
        lbl(0x3e4b7, "gRank", "5 bytes, CSt# 4 Mr. .. Duke");
        lbl(0x3e4bd, "gYearsElapsed", "gDay / 360");
        lbl(0x3e4c1, "gSpecialSkill", "1 fencing 2 navigation 3 gunnery 4 wit 5 medicine (CStr 135)");
        lbl(0x3e4c4, "gEra", "City/Main resource id");
        lbl(0x3e4ea, "gNationMatrix", "4x4 bytes between nations");
        lbl(0x3e4fa, "gPlayerName", null);
        lbl(0x3d5ae, "gDay", "days since the era began (360-day years)");
        lbl(0x3e9c4, "gCurrentCity", "pointer to a gCities record");
        lbl(0x3a06c, "gCurrentCityIndex", null);
        lbl(0x3afc6, "gHiddenSites", "3 x 8 bytes: flags, x, y, nearest town; positions from BPIRATES Data 2");
        // ---- save / load
        fn(0x245c4, "WriteSaveGame", "Blocks: gPlayerState 0x104, gParty 0x1C, gOtherParties 0x54, gHiddenSites 0x18,\n"
            + "0x3D5A4 8, 0x3D758 0x18, 0x3AFA6 0x20, 0x3A484 8, count.w + 4*count at 0x3D654,\n"
            + "gCityHeader 0x4BA, 0x3D5B2 0xA0, 0x3AFDE 0xA8. Preceded by a header (0x2454E).");
        fn(0x248d2, "ReadSaveGame", "Mirror of WriteSaveGame.");
        fn(0x24876, "ReadSaveHeader", "4-byte tag, word length, then that many bytes.");
        fn(0x2454e, "WriteSaveHeader", null);
        fn(0x13cda, "ShowPartyStatus", "CStr 139: crew, cannon, gold, food days, morale, goods, cargo; prisoners list.");
        fn(0x26f46, "FormatIndString", "FormatIndString(buf, CSt# id, index, args...): string from a list, printf-formatted.");
        println("game data annotations applied");
    }
}
