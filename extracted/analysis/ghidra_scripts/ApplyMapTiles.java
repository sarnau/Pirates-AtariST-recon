// World-map data and tile characters (see analysis/game_data.md "World map").
//   Terrain   GetTerrain result: 0 town, 1 shoals, 2 land, 3 sea (2 bits per map point).
//   gMapBlocks 0x3D7AE: byte[256][8], the copy of 'Data' 3 (LoadMapData, BlockMove): 256 blocks of 8 rows; a block
//             covers 4 x 8 map points, a row byte holds 4 points (2 bits each, x & 3 == 0 in the high bits).
//   gMapBlockGrid 0x3EBC8: byte[25][40], the copy of 'Data' 4: block number per block (rows of 40); the resource's
//             remaining 24 bytes (1024 in all) are gMapBlockGridPad 0x3EFB0.
//             terrain(x, y) = gMapBlocks[gMapBlockGrid[(y >> 3) * 40 + (x >> 2)] * 8 + (y & 7)] >> (6 - 2 * (x & 3)) & 3
//             Both are 2D; the code computes one combined index for each, which the decompiler cannot split,
//             so they show as gMapBlocks[0][block * 8 + (y & 7)] and gMapBlockGrid[0][(y >> 3) * 40 + (x >> 2)].
//   MapTile   tile characters of gScreenTiles / DrawTileString (tile n of gMapTiles = char 0x50 + n):
//               0x50 | class << 2 | variant           interior: class town 0, land 1, sea 2, shoal 3 (TileClass,
//                                                     gTerrainTileBase[Terrain]);
//                                                     variant 0..3 = rand() % 4 (DrawMapCell)
//               0x60 | class << 2 | variant           top row of a point where water meets non-water above (^ 0x30)
//               0x70 | class << 2 | variant           left column where water meets non-water to the left (| 0x31,
//                                                     | 0x30 on a top-edge row)
//               0x80..0x83 treasure-map border corners (TL, TR, BL, BR), 0x84..0x88 top, 0x89..0x8D bottom,
//               0x8E..0x92 left, 0x93..0x97 right (DrawHorizontalBorderTiles / DrawVerticalBorderTiles)
//             Water classes (sea, shoal) have bit 3 set; gTileEffect is indexed by char & 15. MapTileW is the same
//             enum in 2 bytes (LandBattleBlock fields).
//   CoastEdge gCoastAbove[16] (per x & 15) / CoastEdgeW gCoastLeft: (class & 8) ^ 8 of the point above / to the left,
//             i.e. the water bit with which a point starts a coast edge (COAST_EDGE_IF_LAND 0, COAST_EDGE_IF_WATER 8).
// Run ApplyDecimalCoords.java again afterwards.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyMapTiles extends GhidraScript {
    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/Pirates");
    static final String[] CLASS = {"TOWN", "LAND", "SEA", "SHOAL"};

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType by = ByteDataType.dataType;

        EnumDataType te = new EnumDataType(cat, "Terrain", 2, dtm);       // GetTerrain returns D0.w
        te.add("TERRAIN_TOWN", 0, "towns are stamped in by LoadMapData");
        te.add("TERRAIN_SHOALS", 1, "shoals / reefs");
        te.add("TERRAIN_LAND", 2, null);
        te.add("TERRAIN_SEA", 3, null);
        te.setDescription("map point terrain (2 bits, GetTerrain) - ApplyMapTiles.java");
        DataType terrain = dtm.addDataType(te, DataTypeConflictHandler.REPLACE_HANDLER);

        DataType tile = tileEnum("MapTile", 1);
        DataType tileW = tileEnum("MapTileW", 2);

        global("gMapBlocks", new ArrayDataType(new ArrayDataType(by, 8, 1, dtm), 256, 8, dtm),
            "'Data' 3 copy: [block][y & 7]; a row byte = 4 map points, 2 bits (Terrain) each, x & 3 == 0 in the high bits");
        // gMapBlockGrid as [row][column]; the resource's 24 bytes past the 1000 used go to gMapBlockGridPad.
        global("gMapBlockGrid", new ArrayDataType(new ArrayDataType(by, 40, 1, dtm), 25, 40, dtm),
            "'Data' 4 copy: block number per 4 x 8 points, [y >> 3][x >> 2] (the code indexes it flat: (y >> 3) * 40 + (x >> 2))");
        Address pad = currentProgram.getSymbolTable().getGlobalSymbols("gMapBlockGrid").get(0).getAddress().add(1000);
        currentProgram.getListing().clearCodeUnits(pad, pad.add(23), false);
        createData(pad, new ArrayDataType(by, 24, 1, dtm));
        Symbol ps = getSymbolAt(pad);
        if (ps == null || !ps.getName().equals("gMapBlockGridPad")) createLabel(pad, "gMapBlockGridPad", true, SourceType.USER_DEFINED);
        setEOLComment(pad, "last 24 bytes of 'Data' 4 (1024 bytes, LoadMapData copies all of it); not read");
        // gTerrainTileBase[Terrain]: the tile class (bits 2-3 of a tile char) for each terrain value
        EnumDataType tc = new EnumDataType(cat, "TileClass", 1, dtm);
        tc.add("TILE_CLASS_TOWN", 0x00, "tile chars 0x50..0x53 (+ 0x10 top edge, + 0x20 left edge)");
        tc.add("TILE_CLASS_LAND", 0x04, "tile chars 0x54..0x57");
        tc.add("TILE_CLASS_SEA", 0x08, "tile chars 0x58..0x5B; bit 3 = water");
        tc.add("TILE_CLASS_SHOAL", 0x0C, "tile chars 0x5C..0x5F; water");
        tc.setDescription("tile class << 2 = bits 2-3 of a MapTile; bit 3 set = water - ApplyMapTiles.java");
        DataType tileClass = dtm.addDataType(tc, DataTypeConflictHandler.REPLACE_HANDLER);
        global("gTerrainTileBase", new ArrayDataType(tileClass, 4, 1, dtm),
            "[Terrain] -> TileClass: TOWN, SHOAL, LAND, SEA (DrawMapCell: 0x50 | class + rand() % 4; BuildMapView: & 8 = water)");
        // coast state of BuildMapView / DrawMapCell: (class & 8) ^ 8 of the previous point = the water bit a point
        // needs to start a coast edge (edge when (its class & 8) == flag)
        DataType coast = coastEnum("CoastEdge", 1), coastW = coastEnum("CoastEdgeW", 2);
        global("gCoastAbove", new ArrayDataType(coast, 16, 1, dtm),
            "[x & 15]: CoastEdge for the point above (BuildMapView seeds it, DrawMapCell: top-row edge tiles ^ 0x30)");
        global("gCoastLeft", coastW, "CoastEdge for the point to the left (DrawMapCell: left-column edge tiles | 0x31)");
        Address ttb = currentProgram.getSymbolTable().getGlobalSymbols("gTerrainTileBase").get(0).getAddress();
        String[] tn = {"TERRAIN_TOWN", "TERRAIN_SHOALS", "TERRAIN_LAND", "TERRAIN_SEA"};
        for (int i = 1; i < 4; i++) setEOLComment(ttb.add(i), "[" + tn[i] + "]");
        global("gScreenTiles", new ArrayDataType(new ArrayDataType(tile, 40, 1, dtm), 25, 40, dtm), "25 rows x 40 tile chars (MapTile)");

        Function gt = getGlobalFunctions("GetTerrain").get(0);
        gt.setReturnType(terrain, SourceType.USER_DEFINED);
        println("GetTerrain returns Terrain");
        // the 2-bit mask "& 3" would print as "& TERRAIN_SEA": pin it to hex with an equate on the andi operand
        EquateTable et = currentProgram.getEquateTable();
        Equate mask = et.getEquate("0x3");
        if (mask == null) mask = et.createEquate("0x3", 3);
        for (Instruction ins : currentProgram.getListing().getInstructions(gt.getBody(), true)) {
            if (!ins.getMnemonicString().startsWith("andi") && !ins.getMnemonicString().startsWith("and")) continue;
            for (int o = 0; o < ins.getNumOperands(); o++)
                for (Object x : ins.getOpObjects(o))
                    if (x instanceof ghidra.program.model.scalar.Scalar && ((ghidra.program.model.scalar.Scalar) x).getUnsignedValue() == 3) {
                        mask.addReference(ins.getAddress(), o);
                        println("  mask equate at " + ins.getAddress() + " " + ins);
                    }
        }

        // the final "& 3" is folded by the decompiler (no instruction operand): equate on its dynamic hash
        ghidra.app.decompiler.DecompInterface di = new ghidra.app.decompiler.DecompInterface();
        di.openProgram(currentProgram);
        ghidra.program.model.pcode.HighFunction hf = di.decompileFunction(gt, 60, monitor).getHighFunction();
        for (Iterator<ghidra.program.model.pcode.PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
            ghidra.program.model.pcode.PcodeOp op = it.next();
            if (op.getOpcode() != ghidra.program.model.pcode.PcodeOp.INT_AND) continue;
            for (int i = 0; i < op.getNumInputs(); i++) {
                ghidra.program.model.pcode.Varnode vn = op.getInput(i);
                if (!vn.isConstant() || vn.getOffset() != 3) continue;
                ghidra.program.model.pcode.DynamicHash dh = new ghidra.program.model.pcode.DynamicHash(vn, 0);
                mask.addReference(dh.getHash(), dh.getAddress());
                println("  mask equate (hash) at " + dh.getAddress());
            }
        }
        di.dispose();

        Structure lb = (Structure) findType("LandBattleBlock");
        for (String f : new String[]{"tileBase", "lastTileEnemy"}) {
            boolean done = false;
            for (DataTypeComponent c : lb.getDefinedComponents()) {
                if (!f.equals(c.getFieldName())) continue;
                DataType t = c.getLength() == 1 ? tile : c.getLength() == 2 ? tileW : null;
                if (t == null) throw new Exception(f + ": " + c.getLength() + " bytes");
                lb.replaceAtOffset(c.getOffset(), t, c.getLength(), c.getFieldName(), c.getComment());
                println("  LandBattleBlock." + f + " -> " + t.getName());
                done = true;
            }
            if (!done) throw new Exception("LandBattleBlock." + f + " not found");
        }
    }

    DataType coastEnum(String name, int size) {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        e.add("COAST_EDGE_IF_LAND", 0, "the previous point was water: a non-water point here starts a coast edge");
        e.add("COAST_EDGE_IF_WATER", 8, "the previous point was land / town: a water point here starts a coast edge");
        e.setDescription("(TileClass & 8) ^ 8 of the previous map point - ApplyMapTiles.java");
        return dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    DataType tileEnum(String name, int size) {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        String[] kind = {"", "_TOP", "_LEFT"};
        String[] what = {"interior", "coast edge on the top row", "coast edge in the left column"};
        for (int k = 0; k < 3; k++)
            for (int c = 0; c < 4; c++)
                for (int v = 0; v < 4; v++)
                    e.add("TILE_" + CLASS[c] + "_" + v + kind[k], 0x50 + 0x10 * k + 4 * c + v, CLASS[c].toLowerCase() + " variant " + v + ", " + what[k]);
        String[] corner = {"TL", "TR", "BL", "BR"};
        for (int i = 0; i < 4; i++) e.add("TILE_BORDER_" + corner[i], 0x80 + i, "treasure-map border corner");
        String[] side = {"TOP", "BOTTOM", "LEFT", "RIGHT"};
        for (int s = 0; s < 4; s++) for (int i = 0; i < 5; i++) e.add("TILE_BORDER_" + side[s] + "_" + i, 0x84 + 5 * s + i, "treasure-map border, random variant");
        e.setDescription("tile character (tile n of gMapTiles = 0x50 + n) - ApplyMapTiles.java");
        return dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    void global(String name, DataType t, String comment) throws Exception {
        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols(name);
        if (l.size() != 1) throw new Exception(name + ": " + l.size());
        Address a = l.get(0).getAddress(), end = a.add(t.getLength() - 1);
        for (Symbol s : currentProgram.getSymbolTable().getSymbols(new AddressSet(a.add(1), end), SymbolType.LABEL, true))
            if (s.getSource() != SourceType.DEFAULT) throw new Exception(name + " would cover " + s.getName());
        currentProgram.getListing().clearCodeUnits(a, end, false);
        createData(a, t);
        if (comment != null) setEOLComment(a, comment);
        println("  " + name + " -> " + t.getName());
    }

    DataType findType(String n) throws Exception {
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }
}
