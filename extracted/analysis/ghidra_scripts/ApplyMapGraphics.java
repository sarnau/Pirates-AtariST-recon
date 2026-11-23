// Batch 5: tile and map drawing, the treasure-map border, menus, water colour cycling, map loading.
//   DrawTileString(tiles, screen, x, y, count, transparent): count 8x8 tiles (char 'P' = tile 0 of gMapTiles, 32 bytes
//     each, 4 planes) at pixel x, line y with MOVEP; transparent: tile pixels of colour 15 (all planes set) keep the
//     screen.
//   ReplaceColorInRect(port, left, top, right, bottom, from, to): low level of RecolorRect on port's bitmap.
//   DrawScreenTiles(pieces): draws gScreenTiles (25 rows x 40) with gTileTable's palette. pieces 0xFFFF: straight to
//     the screen (normal map). Otherwise a treasure map: offscreen, random border tiles, and every quadrant whose bit
//     (0..3) is clear in pieces is blanked with CSt#0x8C[3] in it; then copied to the screen.
//   BuildMapView(x64, y32) / DrawMapCell(row, col, x, y): see the existing comments; coast state in gCoastAbove[16]
//     (per x & 15) and gCoastLeft.
//   DrawHorizontalBorderTiles / DrawVerticalBorderTiles(screen), DrawBorderQuadrant(quadrant, screen): random border
//     tiles 0x80.. (top 0x84+rnd5, bottom 0x89+, left 0x8E+, right 0x93+).
//   TrackMenuChoice(firstLine, rect, rowLines): rows of rowLines * 8 pixels from line firstLine; hilites 9 -> 4 under the
//     mouse (skipping gDisabledChoices), the chosen row flashes 4 -> 1; returns the row.
//   DrawCaptionBox(s, x, y): s centred in an 80 x 22 framed box (MonthlyUpdate's date).
//   CycleWaterColors(): every other call steps colours 5 and 11 through gWaterColorsA / gWaterColorsB (6 each).
//   LoadMapData(): once (gMapDataLoaded) Font 16 -> gMapTiles, Data 1 -> gFencingMoves, Data 4 -> gMapBlockGrid; always
//     Data 3 -> gMapBlocks (released, or kept purgeable when gMemSizeClass > 0); stamps terrain 0 at every town.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyMapGraphics extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType, v = VoidDataType.dataType;
        DataType cp = new PointerDataType(CharDataType.dataType, 4, dtm), vp = new PointerDataType(v, 4, dtm);
        DataType rectP = new PointerDataType(findType("Rect"), 4, dtm), portP = new PointerDataType(findType("GrafPort"), 4, dtm);

        sig("DrawTileString", v, "Draws count 8x8 tiles (char 'P' = tile 0 of gMapTiles, 32 bytes, 4 planes) at pixel x, line y of screen\n"
            + "with MOVEP; transparent: tile pixels of colour 15 leave the screen as it is.", "tiles", cp, "screen", vp, "x", sh, "y", sh,
            "count", sh, "transparent", sh);
        sig("ReplaceColorInRect", v, "Pixels of colour from become colour to in (left, top) .. (right, bottom) of port's bitmap.",
            "port", portP, "left", sh, "top", sh, "right", sh, "bottom", sh, "from", sh, "to", sh);
        sig("DrawScreenTiles", v, "Draws gScreenTiles (25 x 40). pieces 0xFFFF: the normal map, on the screen. Else a treasure map,\n"
            + "offscreen with random border tiles; quadrants whose bit 0..3 is clear are blanked with CSt#0x8C[3]; then copied.",
            "pieces", us);
        sigKeep("BuildMapView", v, "x64", us, "y32", us);
        sigKeep("DrawMapCell", v, "row", sh, "col", sh, "x", us, "y", us);
        sig("DrawHorizontalBorderTiles", v, "Random border tiles along the top (0x84 + rnd 5) and bottom (0x89 +) rows; corners 0x80..0x83.",
            "screen", vp);
        sig("DrawVerticalBorderTiles", v, "Random border tiles down the left (0x8E + rnd 5) and right (0x93 +) edges.", "screen", vp);
        sig("DrawBorderQuadrant", v, "Inner border of one quadrant (bit 0 right half, bit 1 bottom half) of a treasure map.",
            "quadrant", sh, "screen", vp);
        sig("TrackMenuChoice", sh, "Rows of rowLines * 8 pixels from line firstLine of rect; hilites the row under the mouse (9 -> 4),\n"
            + "skipping gDisabledChoices; a click flashes it 4 -> 1 and returns the row.", "firstLine", sh, "rect", rectP,
            "rowLines", sh);
        sig("DrawCaptionBox", v, "s centred in an 80 x 22 framed box at (x, y) (MonthlyUpdate's date).", "s", cp, "x", sh, "y", sh);
        sig("CycleWaterColors", v, "Every other call: colour 5 steps through gWaterColorsA, colour 11 through gWaterColorsB.");
        sigKeep("LoadMapData", v);

        DataType ce = dtm.getDataType(new CategoryPath("/Pirates"), "CoastEdge"), ceW = dtm.getDataType(new CategoryPath("/Pirates"), "CoastEdgeW");
        global(0x37D68L, "gCoastAbove", new ArrayDataType(ce != null ? ce : ByteDataType.dataType, 16, 1, dtm), "BuildMapView / DrawMapCell: water flag of the point above, per x & 15");
        global(0x37D78L, "gCoastLeft", ceW != null ? ceW : sh, "BuildMapView / DrawMapCell: water flag of the point to the left");   // CoastEdge: ApplyMapTiles.java
        global(0x37698L, "gWaterColorsA", new ArrayDataType(sh, 6, 2, dtm), "colour 5 cycle (CycleWaterColors)");
        global(0x376A4L, "gWaterColorsB", new ArrayDataType(sh, 6, 2, dtm), "colour 11 cycle (CycleWaterColors)");
        global(0x376B0L, "gWaterIndexA", sh, null);
        global(0x376B2L, "gWaterIndexB", sh, null);
        global(0x376B4L, "gWaterFrame", sh, "CycleWaterColors runs on every other call");
        global(0x37608L, "gMapDataLoaded", sh, "LoadMapData: tiles, fencing moves and block grid loaded");
        println("ok");
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    void apply(Function f, DataType ret, Object... ps) throws Exception {
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void sig(String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = getGlobalFunctions(name).get(0);
        apply(f, ret, ps);
        f.setComment(comment);
    }

    void sigKeep(String name, DataType ret, Object... ps) throws Exception { apply(getGlobalFunctions(name).get(0), ret, ps); }

    void global(long at, String name, DataType t, String comment) throws Exception {
        Address a = toAddr(at);
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        if (comment != null) setEOLComment(a, comment);
    }
}
