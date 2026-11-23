// Structs for the remaining resource types (the others: CharSetup ApplyCharSetup.java, CityResource
// ApplyCityResource.java, MainTables ApplyMainTables.java, PalCResource ApplyPalC.java, FencingMoveTable = 'Data' 1
// ApplyFencingMoves.java). Sizes checked against resources/*/.
//   'CStr'  CStrResource        char text[] NUL-terminated (Mac Roman, $n colour codes, printf-style %s/%u/%h/%n)
//   'CSt#'  CStListResource     short count; then count NUL-terminated strings (FormatIndString walks them)
//   'MSpr'  MSprResource        BitMap header (14 bytes: bounds left/top = hotspot, right/bottom = size; baseAddr is set
//                               to &pixels by FixupMSprBaseAddr), pixels: height * rowBytes (4 interleaved planes),
//                               then the 1-plane mask, height * rowBytes / 4 (file size = 14 + 1.25 * rowBytes * height)
//   'Anim'  AnimResource        MPS Labs LZW stream (LZW_Decompress); it decompresses to AnimPicture:
//                               AnimResourceHeader (0x2E bytes) + groupOffsets[groupCount] + background + groups
//   'Data' 0 IntroScriptResource  17 intro / quiz scripts, each ended by 0xFF (268 bytes; open_data.md §1)
//   'Data' 2 HiddenSitePointsResource  112 MapPoints on land (224 bytes, BPIRATES.REZ)
//   'Data' 3 MapBlocksResource  256 blocks x 8 rows (2048 bytes) -> gMapBlocks
//   'Data' 4 MapBlockGridResource  block numbers [25][40] + 24 unused (1024 bytes) -> gMapBlockGrid
//   'Font' 16 MapFontResource   72 MapTileBitmaps (2304 bytes) -> gMapTiles
// Typed handles (locals renamed res): FormatIndString, GetCStr, ShowMSprCentered, LoadAnimPicture, RunIntroScript,
// AddTreasureMapPiece; FixupMSprBaseAddr(MSprResource **h); Sprite.res. LoadMapData reuses one local for Font 16,
// Data 1, 4 and 3, so it keeps Handle.
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyResourceStructs extends GhidraScript {
    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/Pirates");
    DataType by = ByteDataType.dataType;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType bitmap = need("BitMap"), animHdr = need("AnimResourceHeader"), point = need("MapPoint"), tile = need("MapTileBitmap");

        DataType cstr = struct("CStrResource", "'CStr' resource: one NUL-terminated string",
            f("text", new ArrayDataType(CharDataType.dataType, 1, 1, dtm), "NUL-terminated (variable length); Mac Roman, $n colour codes, %s/%u/%h/%n formats"));
        DataType cstl = struct("CStListResource", "'CSt#' resource: string list",
            f("count", ShortDataType.dataType, "number of strings"),
            f("strings", new ArrayDataType(CharDataType.dataType, 1, 1, dtm), "count NUL-terminated strings back to back (variable length)"));
        DataType mspr = struct("MSprResource", "'MSpr' resource: sprite bitmap + mask (14 + 1.25 * rowBytes * height bytes)",
            f("header", bitmap, "bounds left / top = hotspot, right / bottom = width / height; baseAddr = &pixels (FixupMSprBaseAddr)"),
            f("pixels", new ArrayDataType(by, 1, 1, dtm), "height * rowBytes (4 interleaved planes), then the mask: height * rowBytes / 4 (variable length)"));
        DataType anim = struct("AnimResource", "'Anim' resource: MPS Labs LZW stream; LZW_Decompress gives an AnimPicture",
            f("lzw", new ArrayDataType(by, 1, 1, dtm), "compressed data (GetHandleSize bytes)"));
        struct("AnimPicture", "decompressed 'Anim' resource (LoadAnimPicture)",
            f("header", animHdr, "magic 'CA', width, height, backgroundOffset, palette[16], groupCount ..."),
            f("groupOffsets", new ArrayDataType(UnsignedShortDataType.dataType, 1, 1, dtm), "groupCount offsets of the AnimGroupHeaders; background bitmap at header.backgroundOffset (variable length)"));
        DataType intro = struct("IntroScriptResource", "'Data' 0: intro / quiz scripts (268 bytes)",
            f("code", new ArrayDataType(SignedByteDataType.dataType, 268, 1, dtm), "17 scripts, each ended by 0xFF: script 0 famous expeditions, 1..16 the setups (open_data.md §1)"));
        DataType sites = struct("HiddenSitePointsResource", "'Data' 2 (BPIRATES.REZ): candidate hidden sites (224 bytes)",
            f("points", new ArrayDataType(point, 112, 2, dtm), "map points on land; AddTreasureMapPiece picks one at random"));
        struct("MapBlocksResource", "'Data' 3: map blocks (2048 bytes) -> gMapBlocks",
            f("blocks", new ArrayDataType(new ArrayDataType(by, 8, 1, dtm), 256, 8, dtm), "[block][row]: 4 map points per row byte, 2 bits each"));
        struct("MapBlockGridResource", "'Data' 4: block grid (1024 bytes) -> gMapBlockGrid",
            f("grid", new ArrayDataType(new ArrayDataType(by, 40, 1, dtm), 25, 40, dtm), "[y >> 3][x >> 2] block numbers"),
            f("unused", new ArrayDataType(by, 24, 1, dtm), "not read"));
        struct("MapFontResource", "'Font' 16 \"mapfont\": map tiles (2304 bytes) -> gMapTiles",
            f("tiles", new ArrayDataType(tile, 72, 32, dtm), "tile n = char 0x50 + n (MapTile)"));

        DataType msprH = handle(mspr);
        local("FormatIndString", new String[]{"theResource"}, handle(cstl));
        local("GetCStr", new String[]{"theResource"}, handle(cstr));
        local("ShowMSprCentered", new String[]{"local_8"}, msprH);
        local("LoadAnimPicture", new String[]{"theResource"}, handle(anim));
        local("RunIntroScript", new String[]{"local_12"}, handle(intro));
        local("AddTreasureMapPiece", new String[]{"points"}, handle(sites));

        Function fx = getGlobalFunctions("FixupMSprBaseAddr").get(0);
        fx.getParameter(0).setDataType(msprH, SourceType.USER_DEFINED);
        println("  FixupMSprBaseAddr(MSprResource **h)");

        Structure sprite = (Structure) need("Sprite");
        for (DataTypeComponent c : sprite.getDefinedComponents())
            if ("res".equals(c.getFieldName())) {
                sprite.replaceAtOffset(c.getOffset(), msprH, 4, "res", c.getComment());
                println("  Sprite.res -> MSprResource **");
            }
    }

    Object[] f(String name, DataType t, String comment) { return new Object[]{name, t, comment}; }

    DataType struct(String name, String desc, Object[]... fields) {
        StructureDataType s = new StructureDataType(cat, name, 0, dtm);
        s.setPackingEnabled(false);
        for (Object[] x : fields) s.add((DataType) x[1], ((DataType) x[1]).getLength(), (String) x[0], (String) x[2]);
        s.setDescription(desc + " - ApplyResourceStructs.java");
        DataType t = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        println(name + " (" + t.getLength() + " bytes)");
        return t;
    }

    DataType handle(DataType t) { return new PointerDataType(new PointerDataType(t, 4, dtm), 4, dtm); }

    DataType need(String n) throws Exception {
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception(n + " missing");
    }

    // retypes and renames (to res) a decompiler local; accepts "res" from an earlier run
    void local(String fn, String[] names, DataType t) throws Exception {
        Function f = getGlobalFunctions(fn).get(0);
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        HighFunction hf = d.decompileFunction(f, 60, monitor).getHighFunction();
        boolean done = false;
        for (Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols(); it.hasNext() && !done; ) {
            HighSymbol hs = it.next();
            if (!hs.getName().equals("res") && !Arrays.asList(names).contains(hs.getName())) continue;
            HighFunctionDBUtil.updateDBVariable(hs, "res", t, SourceType.USER_DEFINED);
            done = true;
        }
        d.dispose();
        if (!done) throw new Exception(fn + ": local " + names[0] + " not found");
        println("  " + fn + ": res -> " + t.getName());
    }
}
