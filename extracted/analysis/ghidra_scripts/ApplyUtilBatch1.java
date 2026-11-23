// Batch 1 of the remaining untyped functions: QuickDraw-style helpers, small game utilities, screen fills.
// Each signature was checked against the frame accesses ((0x8+k,A6) or (4+k,SP) for the link-less ones).
//   Line(dh, dv)                       DrawLineLow from the pen by (dh, dv)
//   SetPt(pt, h, v) / SubPt(src, dst)  Mac-style; SubPt: *dst -= src
//   UnionRect(a, b, dst)               bounding rectangle
//   RecolorRect(r, from, to)           ReplaceColorInRect in global coordinates (pixels of colour from become to)
//   NumToString(n, s)                  decimal via gPowersOf10 {0,1,10,100,1000,10000}: correct only for |n| < 100000
//   SetButtonHilite(b, flags)          redraws a Button when its flags change (1 default frame, 2 dimmed, 4 hidden)
//   ClosePort / MaybeDisposeSingleButton  empty stubs
//   Sign(x) -1 / 0 / 1;  Atan2(dx, dy) angle with 0x200 per turn: 0 for +dy, 0x80 +dx, 0x100 -dy, 0x180 -dx
//     (polynomial approximation in 16-bit fixed point)
//   NearestTown(x, y, count)           index of the town (gCities[0..count-1]) with the smallest |dx| + |dy|
//   GetTerrain(x, y)                   0 town, 1 shoals, 2 land, 3 sea (existing comment)
//   ClearScreen()                      colour 0, palette, arrow cursor, stops town animations
//   ShowCStrWindow / ShowCStrMenu(x, y, cstrId)   menu returns the line or -1
//   ShowTextMenuDoubleRows(x, y, text) TrackMenuChoice with 16-pixel rows
//   PayGold(gold10)                    1 and pays if gParty.gold10 suffices, else CStr 0x56 and 0
//   ShipTypeName(type)                 CSt#11 name index: type & 7, Frigate (5) shown as Fast galleon (8) before era 4
//   FormatCaptainName(id, buf)         (existing comment; see gNameListSel)
//   GetCurrentDirPath(buf)             "X:\path\"
//   EnsureResFileOpen()                re-opens the disk-B resource file or prompts for it
//   SetCursorFromHeading(heading)      mouse on a circle of radius 100 round (160, 100)
//   SelectTileTable(id)                gTileTable = 0x3EA ? gTileTableTreasure : gTileTableMap
//   FillScreenColor(screen, colour) / CopyScreen(src, dst)   32000-byte screens (stack args, no frame)
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyUtilBatch1 extends GhidraScript {
    DataTypeManager dtm;
    DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType, lg = LongDataType.dataType, v = VoidDataType.dataType;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType cp = new PointerDataType(CharDataType.dataType, 4, dtm), vp = new PointerDataType(v, 4, dtm);
        DataType point = findType("Point"), pointP = new PointerDataType(point, 4, dtm), rectP = new PointerDataType(findType("Rect"), 4, dtm);
        DataType buttonP = new PointerDataType(findType("Button"), 4, dtm);

        sig("Line", v, "Draws a line from the pen by (dh, dv) (DrawLineLow, global coordinates).", "dh", sh, "dv", sh);
        sig("SetPt", v, "pt->h = h, pt->v = v.", "pt", pointP, "h", sh, "v", sh);
        sig("SubPt", v, "*dst -= src (Mac SubPt).", "src", point, "dst", pointP);
        sig("UnionRect", v, "dst = bounding rectangle of a and b.", "a", rectP, "b", rectP, "dst", rectP);
        sig("RecolorRect", v, "Pixels of colour from become colour to inside r (ReplaceColorInRect, global coordinates).",
            "r", rectP, "from", sh, "to", sh);
        sig("NumToString", v, "Decimal ASCII of n with a '-' sign, using gPowersOf10 (5 digits: correct only for |n| < 100000).",
            "n", lg, "s", cp);
        sig("SetButtonHilite", v, "If b->flags != flags: undoes the frame inset (-2 for a default button, else -1), sets flags,\n"
            + "DrawButton(b). Flags: 0 normal, 1 default (double frame), 2 dimmed, 4 hidden.", "b", buttonP, "flags", sh);
        sig("ClosePort", v, "Empty (paired with OpenPort).");
        sig("MaybeDisposeSingleButton", v, "Empty (called after single-button dialogs).");
        sig("Sign", sh, "-1, 0 or 1.", "x", sh);
        sig("Atan2", sh, "Angle of (dx, dy), 0x200 per full turn: 0 for +dy, 0x80 for +dx, 0x100 for -dy, 0x180 for -dx\n"
            + "(polynomial approximation, 16-bit fixed point).\nGame rules, see analysis/game_rules.md", "dx", sh, "dy", sh);
        sig("NearestTown", sh, "Index of the town among gCities[0 .. count - 1] with the smallest |dx| + |dy| to (x, y).\n"
            + "Game rules, see analysis/game_rules.md", "x", us, "y", us, "count", sh);
        sigKeep("GetTerrain", ByteDataType.dataType, "x", us, "y", us);
        sig("ClearScreen", v, "Fills the screen with colour 0, sets the standard palette and the arrow cursor, stops the town\n"
            + "animations (gAnimsRunning = false).");
        sig("ShowCStrWindow", v, "ShowTextWindowHandle(x, y, GetCStr(cstrId)) if the CStr exists.", "x", sh, "y", sh, "cstrId", sh);
        sig("ShowCStrMenu", sh, "ShowMenuHandle(x, y, GetCStr(cstrId)): the chosen line, or -1 if the CStr does not exist.",
            "x", sh, "y", sh, "cstrId", sh);
        sig("ShowTextMenuDoubleRows", sh, "DrawTextWindow + TrackMenuChoice(firstChoice, content, 2): a menu with 16-pixel rows;\n"
            + "gDisabledChoices = 0 afterwards.", "x", sh, "y", sh, "text", cp);
        sig("PayGold", sh, "Pays gold10 from gParty.gold10 and returns 1; not enough: CStr 0x56, WaitClickToContinue, returns 0.\n"
            + "Game rules, see analysis/game_rules.md", "gold10", us);
        sig("ShipTypeName", sh, "CSt#11 name index of a ship: type & 7; type 5 (Frigate) is shown as 8 (Fast galleon) before era 4.\n"
            + "Game rules, see analysis/game_rules.md", "type", sh);
        sigKeep("FormatCaptainName", v, "id", us, "buf", cp);
        sigKeep("GetCurrentDirPath", v, "buf", cp);
        sigKeep("EnsureResFileOpen", v);
        sig("SetCursorFromHeading", v, "gMouseHeading = heading; puts the mouse at (160 + SinMul, 100 + CosMul), a circle of radius 100.",
            "heading", sh);
        sig("SelectTileTable", v, "gTileTable = id == 0x3EA ? gTileTableTreasure : gTileTableMap.", "id", sh);
        sig("FillScreenColor", v, "Fills a 32000-byte screen with colour (two planes longs from gColourPlanes[colour]).",
            "screen", vp, "colour", sh);
        sig("CopyScreen", v, "Copies a 32000-byte screen.", "src", vp, "dst", vp);

        global(0x37BAAL, "gPowersOf10", new ArrayDataType(sh, 6, 2, dtm), "{0, 1, 10, 100, 1000, 10000} for NumToString");
        global(0x3759CL, "gTileTable", vp, "current tile table: gTileTableMap or gTileTableTreasure (SelectTileTable)");
        global(0x3755CL, "gTileTableMap", new ArrayDataType(ByteDataType.dataType, 0x20, 1, dtm), "tile table of the normal map");
        global(0x3757CL, "gTileTableTreasure", new ArrayDataType(ByteDataType.dataType, 0x20, 1, dtm), "tile table of treasure maps (0x3EA)");
        println("ok");
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    Function fn(String name) throws Exception {
        java.util.List<Function> l = getGlobalFunctions(name);
        if (l.size() != 1) throw new Exception(name + ": " + l.size() + " functions");
        return l.get(0);
    }

    void apply(Function f, DataType ret, Object... ps) throws Exception {
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void sig(String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = fn(name);
        apply(f, ret, ps);
        f.setComment(comment);
    }

    void sigKeep(String name, DataType ret, Object... ps) throws Exception { apply(fn(name), ret, ps); }   // keeps the comment

    void global(long at, String name, DataType t, String comment) throws Exception {
        Address a = toAddr(at);
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setEOLComment(a, comment);
    }
}
