// 'Main' resource (512 bytes per era, ids 0, 2..6 = era) -> gMainTables 0x3A4A4 (LoadMainTables). Layout from
// open_data.md §3, checked against resources/APIRATES/Main/0000.bin (1560):
//   +0x000 speed[8][16]           signed: [ship type][point of sail], column = ((heading + 8 - wind) >> 4) & 15
//                                 (0 = wind from astern, 8 = head to wind); -1 = cannot sail
//   +0x080 aiManoeuvre[4][3][3][3] battle AI: [range][a][b][c] (a / b / c 0..2 from the crew, gun and hull
//                                 comparisons) -> steering mode 0..2; range 3 (+0x0D1) is reached only through the
//                                 unsigned-distance overflow (garbage data)
//   +0x0EC unusedEC[12]
//   +0x0F8 diplomacyVolatility    rand() % this < 28 moves a relation (gDiplomacyVolatility)
//   +0x0F9 spanishEmbargo         Spanish merchants refuse when this + 25 * gRank[Spain] < prosperity
//   +0x0FA unusedFA[6]
//   +0x100 nationShips[4][5]      ShipRecord per Nation8 0..3 (SeaEncounter)
//   +0x18C treasureGalleon        ShipRecord
//   +0x193 fortShip               ShipRecord, filled by AttackTown (file content is garbage)
//   +0x19A tileEffect[16]         land-battle terrain effect by tile char & 15
//   +0x1AA coastStartPos[16]      MapPoint, canned coastal battle positions
//   +0x1CA unused1CA[54]
// The struct covers the old separately typed globals (gNationShipTable, gTreasureGalleon, gFortShip, gTileEffect,
// gCoastStartPos, gDiplomacyVolatility, gSpanishEmbargo); their labels stay, the code now reads gMainTables.<field>.
// ApplyGlobals.java skips those globals once gMainTables is a MainTables. The engines read Main A5-relative
// (EngineBlock.mainOfs); those accesses are unchanged.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyMainTables extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType by = ByteDataType.dataType, sb = SignedByteDataType.dataType;
        DataType ship = need(dtm, cat, "ShipRecord"), point = need(dtm, cat, "MapPoint");

        StructureDataType s = new StructureDataType(cat, "MainTables", 0, dtm);
        s.setPackingEnabled(false);
        s.add(arr(dtm, sb, 8, 16), 128, "speed", "[ship type][point of sail ((heading + 8 - wind) >> 4) & 15]; -1 = cannot sail");
        s.add(arr(dtm, by, 4, 3, 3, 3), 108, "aiManoeuvre", "[range][crew][guns][hull] -> steering mode 0..2; range 3 only via the distance overflow");
        s.add(arr(dtm, by, 12), 12, "unusedEC", "never read");
        s.add(by, 1, "diplomacyVolatility", "rand() % this < 28 moves a relation by +-1 (150 in 1560)");
        s.add(by, 1, "spanishEmbargo", "Spanish merchants refuse when this + 25 * gRank[Spain] < prosperity");
        s.add(arr(dtm, by, 6), 6, "unusedFA", "zero");
        s.add(new ArrayDataType(new ArrayDataType(ship, 5, 7, dtm), 4, 35, dtm), 140, "nationShips", "[Nation8 0..3][5]: ships each nation sails (SeaEncounter)");
        s.add(ship, 7, "treasureGalleon", "the treasure fleet's galleon");
        s.add(ship, 7, "fortShip", "pseudo ship of a town fort, filled by AttackTown (file content is garbage)");
        s.add(arr(dtm, by, 16), 16, "tileEffect", "land battle: terrain effect by tile char & 15");
        s.add(new ArrayDataType(point, 16, 2, dtm), 32, "coastStartPos", "canned coastal battle start positions");
        s.add(arr(dtm, by, 54), 54, "unused1CA", "never read");
        s.setDescription("'Main' resource: per-era tables (512 bytes) - ApplyMainTables.java");
        DataType main = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (main.getLength() != 512) throw new Exception("MainTables is " + main.getLength());

        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols("gMainTables");
        if (l.size() != 1) throw new Exception("gMainTables: " + l.size());
        Address a = l.get(0).getAddress();
        currentProgram.getListing().clearCodeUnits(a, a.add(511), false);
        createData(a, main);
        setEOLComment(a, "'Main' copy for the current era (LoadMainTables); engines read it A5-relative (mainOfs)");
        println("gMainTables -> MainTables");
    }

    DataType arr(DataTypeManager dtm, DataType base, int... dims) {
        DataType t = base;
        for (int i = dims.length - 1; i >= 0; i--) t = new ArrayDataType(t, dims[i], t.getLength(), dtm);
        return t;
    }

    DataType need(DataTypeManager dtm, CategoryPath cat, String n) throws Exception {
        DataType t = dtm.getDataType(cat, n);
        if (t == null) throw new Exception(n + " missing");
        return t;
    }
}
