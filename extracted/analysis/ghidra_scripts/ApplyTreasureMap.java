// ShowTreasureMap and SearchForTreasure: the three hidden sites (gHiddenSites, see ApplyDuelMapPiece.java).
//   site 0 pirate treasure  CSt#0x8C[0] "Pirate treasure map", 5 pieces (tavern map seller), (5..13) * 100 gold10
//   site 1 lost relative    CSt#0x8C[1] "Map to lost %s" (CSt#13[gLostRelative]), 4 pieces (beaten villains)
//   site 2 Inca treasure    CSt#0x8C[2], 4 pieces (one per rescued relative), 10000 gold10
//
// void ShowTreasureMap(short site) 0x145D4 - TravelMenu (view maps, every site) and AddTreasureMapPiece. Nothing if
//   pieces == 0. Treasure-map tiles (SelectTileTable 0x3EA), map view centred on (x - 4, y - 6), DrawScreenTiles
//   (pieces & 0x1F) reveals the pieces found, MSpr 0x14 (relative) / 0x15 (treasures), the title, plus
//   CSt#0x8C[4] "Somewhere near %s" (site town) once bit 4 is set: for site 0 that is one of its five random pieces,
//   for sites 1 and 2 only the complete map (0x1F). Waits for a click (event 2), restores tiles 0x3E9, palette, cursor.
//
// short SearchForTreasure(void) 0x140E2 - TravelMenu "search": AdvanceDays(3, 0x60, 0x50), then for each site with
//   pieces != 0 at the party's map position (gParty.x/y == x/y; any number of pieces is enough):
//     0: Anim 0x21, CStr 0x135, gold10 += (Random() % 9 + 5) * 100, log 8
//     1: CStr 0x136, then CStr 0x13A and an Inca map piece: AddTreasureMapPiece(2), log 0x1A, gLostRelative++,
//        all four villains wiped (nationPlus1 0, town and trail = gTownCount + 1)
//     2: Anim 0x21, CStr 0x137, gold10 += 10000, log 7
//   and the site is cleared (pieces = 0, so the next AddTreasureMapPiece creates a new one).
//   Nothing found: CStr 0x13B. Returns 1 if something was found, else WaitClickToContinue's result.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyTreasureMap extends GhidraScript {
    @Override public void run() throws Exception {
        DataType sh = ShortDataType.dataType;
        Function m = getFunctionAt(toAddr(0x145D4L));
        m.setName("ShowTreasureMap", SourceType.USER_DEFINED);
        m.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED, new ParameterImpl("site", sh, currentProgram));
        m.setComment("site 0 pirate treasure, 1 lost relative, 2 Inca treasure (gHiddenSites). Nothing if pieces == 0.\n"
            + "Treasure-map tiles around (x - 4, y - 6), DrawScreenTiles(pieces & 0x1F) shows the pieces found, MSpr 0x14 / 0x15,\n"
            + "title CSt#0x8C[site] ('Map to lost %s' for 1) and, once bit 4 is set, CSt#0x8C[4] 'Somewhere near %s' (town).\n"
            + "Waits for a click, then restores the map tiles, palette and cursor.");

        Function s = getFunctionAt(toAddr(0x140E2L));
        s.setName("SearchForTreasure", SourceType.USER_DEFINED);
        s.updateFunction("__stdcall", new ReturnParameterImpl(sh, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        s.setComment("TravelMenu 'search': three days (AdvanceDays 3), then every site with pieces at the party's x/y is dug up:\n"
            + "0 pirate treasure (5..13) * 100 gold10, log 8; 1 lost relative rescued (CStr 0x136, 0x13A): Inca map piece\n"
            + "(AddTreasureMapPiece 2), log 0x1A, gLostRelative++, all villains wiped; 2 Inca treasure 10000 gold10, log 7.\n"
            + "The site is cleared (pieces = 0). Nothing: CStr 0x13B. Returns 1 if found, else WaitClickToContinue's result.");

        for (Function f : new Function[]{m, s}) println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
