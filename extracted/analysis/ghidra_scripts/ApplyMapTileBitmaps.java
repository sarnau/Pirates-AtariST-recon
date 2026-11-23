// gMapTiles 0x3A6A6: the copy of 'Font' 16 "mapfont" (2304 bytes, LoadMapData), 72 tile bitmaps of 8 x 8 pixels.
//   MapTileBitmap (32 bytes) = ulong rows[8]. A row long holds the 4 bit planes of one 8-pixel line, plane 0 in the
//   high byte (bit 7 = leftmost pixel). DrawTileString reads it with one long per row and spreads the bytes with MOVEP
//   to the plane words of a low-resolution screen line (+0, +2, +4, +6; the next line is +160).
//   Tile n is drawn for the tile character 0x50 + n (MapTile, ApplyMapTiles.java): gMapTiles[c - 0x50].
//   Transparent drawing (DrawTileString transparent != 0): pixels where all 4 planes are set (colour 15) keep the
//   screen.
// Tiles 0..47: the map tiles (TILE_<class>_<v>, _TOP, _LEFT); 48..71: the treasure-map border (0x80..0x97).
// ApplyGlobals.java uses this type for gMapTiles when it exists.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyMapTileBitmaps extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        StructureDataType s = new StructureDataType(cat, "MapTileBitmap", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(UnsignedLongDataType.dataType, 8, 4, dtm), 32, "rows",
            "per pixel line: planes 0..3 in bytes 0..3 (plane 0 = high byte), bit 7 = leftmost pixel");
        s.setDescription("8 x 8 tile, 4 bit planes, row-interleaved (DrawTileString) - ApplyMapTileBitmaps.java");
        DataType tile = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);

        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols("gMapTiles");
        if (l.size() != 1) throw new Exception("gMapTiles: " + l.size());
        Address a = l.get(0).getAddress(), end = a.add(72 * 32 - 1);
        for (Symbol x : currentProgram.getSymbolTable().getSymbols(new AddressSet(a.add(1), end), SymbolType.LABEL, true))
            if (x.getSource() != SourceType.DEFAULT) throw new Exception("gMapTiles would cover " + x.getName());
        currentProgram.getListing().clearCodeUnits(a, end, false);
        createData(a, new ArrayDataType(tile, 72, 32, dtm));
        setEOLComment(a, "'Font' 16 (mapfont) copy: 72 tiles, tile n = char 0x50 + n (MapTile); 48..71 = treasure-map border");
        println("gMapTiles -> MapTileBitmap[72]");
    }
}
