// Scene animation groups (Anim resources; see tools/anim.py for the file format).
//
// AnimGroupHeader - 12 bytes at the start of each group in a decompressed Anim resource (big-endian words):
//   +0 frameCount  +2 width  +4 height  +6 x  +8 y  +0x0A speed
//   then a Pascal string (the animation script, e.g. "abc(d|e:3)>"), padded to even, then frameCount offset words
//   (from the start of the resource) of the PackBits frame bitmaps. ParseAnimGroupHeader reads it.
//
// AnimGroup - 0x13C-byte runtime record, AnimGroup gAnimGroups[30] at 0x3B08A (9,480 bytes up to 0x3D592; scenes use <= 10):
//   +0x00 x, +0x02 y, +0x04 width, +0x06 height   box relative to the picture (gScenePosH/V added when drawing)
//   +0x08 running    1 = animated by AnimateScenes; StopAnimsInRect sets 0 before a window is drawn over it
//   +0x0A scrollH, +0x0C scrollV   wrap-around offset inside the box: '>' '<' change H, '_' '^' change V (DrawAnimFrame
//                                  then draws the frame in up to 4 pieces)
//   +0x0E speed      added to +0x10 every animation tick (every 6th VBL); a script step runs each time it passes 255
//   +0x10 accum      that accumulator
//   +0x12 firstFrame index of frame 0 in gAnimFrames (0 = the background); letter 'a'/'A' = frame 0
//   +0x14 unused     cleared by ParseAnimGroupHeader, never read
//   +0x16 level      nesting level of '(' ... ')' in the script (index into the two stacks)
//   +0x18 repeat[20] repeat count per level (a number before a command sets it; ')' / '|' count it down)
//   +0x2C pos[20]    script position per level ('(' saves it, ')' jumps back to it)
//   +0x40 script[252] the script, NUL-terminated
// '(' picks one alternative at random, weighted with ':N' (XbiosRandom % total); the end of the script restarts it.
//
// Globals: gAnimGroupCount 0x3EFC8, gAnimFrames 0x3E9C8 (BitMap *[128], [0] = background), gAnimFrameCount 0x39BB0,
//   gScenePosH/V 0x3D756/0x3D770 (screen position of the picture), gSceneWidth/Height 0x3A482/0x3D5AC,
//   gAnimsRunning 0x39BAE (byte), gAnimLastTick 0x376C2 (VBL count of the last AnimateScenes step).
//
// void AnimateScenes(void)  0x234da - at most every 6th VBL (gVblCount > gAnimLastTick + 5) while gAnimsRunning: for each running group add speed to
//   accum and run one RunAnimScript step per 256; no result (D0 is left over).
// void LoadAnimPicture(short id, short twoPanels, short variantA, short variantB, Rect *frame)  0x23a26 (args +8..+16)
//   InitAnimBuffer; GetResource('Anim', id), LZW_Decompress into the off-screen buffer; gScenePosH/V = frame->left/top + 5;
//   reads the 0x2E-byte header (gSceneWidth/Height, gAnimGroupCount, group offsets), LoadPalC(id, variantA, variantB),
//   decodes the background into gAnimFrames[0], each group (ParseAnimGroupHeader) and its frames into gAnimFrames[1..];
//   fills and frames *frame, copies the background in - a second time 144 px further right when twoPanels.
//   No reliable result (only the error exits clear D0); its one caller (DrawPictureEx) ignores it.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyAnimGroups extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType shortT = ShortDataType.dataType.clone(dtm), ushortT = UnsignedShortDataType.dataType.clone(dtm);
        DataType byteT = ByteDataType.dataType, charT = CharDataType.dataType, longT = LongDataType.dataType.clone(dtm);
        DataType bitmap = dtm.getDataType(new CategoryPath("/MacTypes"), "BitMap");
        if (bitmap == null) throw new Exception("run ApplyDrawTextWindow.java first");

        StructureDataType h = new StructureDataType(cat, "AnimGroupHeader", 0, dtm);
        h.setPackingEnabled(false);
        String[][] hf = {{"frameCount", "frames in the group"}, {"width", null}, {"height", null}, {"x", "left of the frames inside the 144 x 112 picture"},
                         {"y", null}, {"speed", "added to AnimGroup.accum every animation tick (every 6th VBL); a script step per 256"}};
        for (String[] f : hf) h.add(ushortT, 2, f[0], f[1]);
        h.setDescription("Group header in a decompressed Anim resource (12 bytes); followed by the Pascal script (padded to even) "
            + "and frameCount offset words to the frame bitmaps");
        DataType hdr = dtm.addDataType(h, DataTypeConflictHandler.REPLACE_HANDLER);

        StructureDataType rh = new StructureDataType(cat, "AnimResourceHeader", 0, dtm);
        rh.setPackingEnabled(false);
        rh.add(new ArrayDataType(charT, 2, 1), 2, "magic", "'CA'");
        rh.add(ushortT, 2, "width", "picture width");
        rh.add(ushortT, 2, "height", "picture height");
        rh.add(ushortT, 2, "backgroundOffset", "offset of the PackBits background bitmap");
        rh.add(new ArrayDataType(ushortT, 16, 2), 32, "palette", "ST 0RGB words (masked with 0x777)");
        rh.add(ushortT, 2, "planeCount", "4 in all 65 Anims = the bit planes DecodePackBitsPlanarBitmap always decodes; not read");
        rh.add(ushortT, 2, "maxGroupFrames", "frameCount of the largest group (all 65 Anims); copied to gAnimMaxGroupFrames, which nothing reads");
        rh.add(ushortT, 2, "groupCount", "number of animation groups; groupCount offset words follow at +0x2E");
        rh.setDescription("Header of a decompressed Anim resource (0x2E bytes), see tools/anim.py");
        DataType rhdr = dtm.addDataType(rh, DataTypeConflictHandler.REPLACE_HANDLER);
        if (rhdr.getLength() != 0x2E) throw new Exception("AnimResourceHeader is " + rhdr.getLength());

        StructureDataType g = new StructureDataType(cat, "AnimGroup", 0, dtm);
        g.setPackingEnabled(false);
        g.add(shortT, 2, "x", "box relative to the picture");
        g.add(shortT, 2, "y", null);
        g.add(shortT, 2, "width", null);
        g.add(shortT, 2, "height", null);
        g.add(shortT, 2, "running", "1 = animated; StopAnimsInRect sets 0");
        g.add(shortT, 2, "scrollH", "wrap-around offset in the box ('>' / '<')");
        g.add(shortT, 2, "scrollV", "wrap-around offset in the box ('_' / '^')");
        g.add(ushortT, 2, "speed", "added to accum every animation tick (every 6th VBL)");
        g.add(ushortT, 2, "accum", "a script step runs each time it passes 255");
        g.add(shortT, 2, "firstFrame", "index of frame 0 in gAnimFrames ([0] = background)");
        g.add(shortT, 2, "unused14", "cleared by ParseAnimGroupHeader, never read");
        g.add(shortT, 2, "level", "nesting level of '(' ... ')' in the script");
        g.add(new ArrayDataType(byteT, 20, 1), 20, "repeat", "repeat count per level");
        g.add(new ArrayDataType(byteT, 20, 1), 20, "pos", "script position per level");
        g.add(new ArrayDataType(charT, 252, 1), 252, "script", "animation script, NUL-terminated");
        g.setDescription("Runtime state of one scene animation group (0x13C bytes); filled by ParseAnimGroupHeader, stepped by "
            + "AnimateScenes / RunAnimScript, drawn by DrawAnimFrame");
        DataType grp = dtm.addDataType(g, DataTypeConflictHandler.REPLACE_HANDLER);
        if (grp.getLength() != 0x13C || hdr.getLength() != 12) throw new Exception("sizes " + grp.getLength() + " / " + hdr.getLength());
        DataType grpp = new PointerDataType(grp, 4, dtm);

        put(0x3B08AL, new ArrayDataType(grp, 30, 0x13C), "gAnimGroups", "the scene's animation groups (30 slots, scenes use up to 10)");
        put(0x3E9C8L, new ArrayDataType(new PointerDataType(bitmap, 4, dtm), 128, 4), "gAnimFrames",
            "decoded bitmaps of the scene: [0] background, then each group's frames from AnimGroup.firstFrame");
        put(0x3EFC8L, shortT, "gAnimGroupCount", "number of groups in the current scene");
        put(0x39BB0L, shortT, "gAnimFrameCount", "1 + number of frames in gAnimFrames");
        put(0x3D756L, shortT, "gScenePosH", "screen x of the scene picture (pos + 5)");
        put(0x3D770L, shortT, "gScenePosV", "screen y of the scene picture (pos + 5)");
        put(0x3A482L, shortT, "gSceneWidth", "width of the scene picture");
        put(0x3D5ACL, shortT, "gSceneHeight", "height of the scene picture");
        put(0x39BAEL, byteT, "gAnimsRunning", "non-zero while a scene is animated (AnimateScenes)");
        put(0x3A6A4L, UnsignedShortDataType.dataType, "gAnimMaxGroupFrames", "AnimResourceHeader.maxGroupFrames of the current scene (1..8); written by LoadAnimPicture, never read");
        setPreComment(toAddr(0x23AE4L), "XBIOS 7 Setcolor(i, hdr.palette[i] & 0x777) for the 16 colours (shown as a Setcolor call through the XBIOS stub, ApplyXbiosStubs.java); the stray stack pushes are also why the "
            + "decompiler invents the large auStackY arrays.");
        put(0x376C2L, longT, "gAnimLastTick", "gVblCount of the last AnimateScenes step (runs when gVblCount > this + 5, i.e. every 6th VBL)");

        sig(0x23E3EL, "ParseAnimGroupHeader", shortT, "Fills group from the AnimGroupHeader at src (12 bytes: frameCount, width, height, x, y, speed): "
            + "copies the box and speed, sets running = 1 and clears scroll, accum, firstFrame (LoadAnimPicture "
            + "sets it afterwards), unused14, level and pos[0]. repeat[0] = 1 makes the first RunAnimScript step "
            + "re-run position 0 instead of starting at 1. The script is the Pascal string at src + 12: len bytes "
            + "are copied to group->script (one more when len is even, the pad byte) and terminated at script[len];"
            + " len is not checked against the 252-byte buffer. The frameCount offset words that follow (at src + "
            + "13 + len, rounded so the string ends on an even address) go to frameOffsets. Returns frameCount; 0 "
            + "makes LoadAnimPicture stop.",
            "src", new PointerDataType(UnsignedCharDataType.dataType, 4, dtm), "group", grpp, "frameOffsets", new PointerDataType(ushortT, 4, dtm));
        sig(0x2354EL, "RunAnimScript", VoidDataType.dataType, "Runs the group's script up to the next frame letter: numbers set repeat "
            + "counts, letters draw a frame (DrawAnimFrame), '(' ':' '|' ')' choose and repeat, '>' '<' '_' '^' scroll; the end "
            + "restarts it. Commands dispatch through the table at 0x31F38.", "group", grpp);
        DataType rect = dtm.getDataType(new CategoryPath("/MacTypes"), "Rect");
        sig(0x234DAL, "AnimateScenes", VoidDataType.dataType, "Steps the scene animations; called from the wait / input loops (GetNextEventHotkeys, "
            + "WaitClickToContinue, TrackButton, TradeLoop, LoadResourceNoPurge, MonthlyUpdate, ...) so scenes keep"
            + " moving behind dialogs. Only when gAnimsRunning and gVblCount > gAnimLastTick + 5, i.e. at most "
            + "every 6th VBL: for each of the gAnimGroupCount groups with running == 1, accum += speed; when accum "
            + "passes 255 it drops by 256 and one RunAnimScript(group) step runs (speed 256 = one step per tick). "
            + "Then gAnimLastTick = gVblCount.");
        sig(0x23A26L, "LoadAnimPicture", VoidDataType.dataType, "Loads and shows scene picture id in *frame. InitAnimBuffer; GetResource('Anim', id) (LoadResource if"
            + " purged); LZW_Decompress into the sprite offscreen bitmap's memory; on success: gScenePosH/V = "
            + "frame->left/top + 5, gAnimsRunning = 1, copies the 0x2E-byte AnimResourceHeader, gSceneWidth/Height "
            + "= its width/height, sets the 16 hardware colours from hdr.palette (XBIOS 7 Setcolor, & 0x777), "
            + "LoadPalC(id, variantA, variantB), gAnimMaxGroupFrames = hdr.maxGroupFrames, gAnimGroupCount = "
            + "hdr.groupCount. Decodes the background (DecodePackBitsPlanarBitmap) into gAnimFrames[0]; for each "
            + "group ParseAnimGroupHeader fills gAnimGroups[i] and its frames go to gAnimFrames[firstFrame..] "
            + "(gAnimFrameCount = 1 + all frames). Then fills and frames *frame and copies the background in at "
            + "gScenePosH/V, a second time 144 px further right when twoPanels. Any failure (no resource, LZW "
            + "error, a decode or a group failing) returns early, leaving whatever was set so far.",
            "id", shortT, "twoPanels", shortT, "variantA", shortT, "variantB", shortT, "frame", new PointerDataType(rect, 4, dtm));
        sig(0x23898L, "DrawAnimFrame", VoidDataType.dataType, "Draws frame number frame of group (gAnimFrames[group->firstFrame + frame]; script letter 'a' = 0, "
            + "not range-checked) into gThePort at the group's box: x + gScenePosH, y + gScenePosV, width x height."
            + " Not scrolled: one CopyBits of the whole box. Scrolled by (scrollH, scrollV): the frame is shown "
            + "rotated with wrap-around in both directions - source (scrollH, scrollV)..(width, height) goes to the"
            + " box's top-left, the wrapped parts fill the right strip (source x 0..scrollH), the bottom strip "
            + "(source y 0..scrollV) and the bottom-right corner (source 0,0, scrollH x scrollV); four CopyBits "
            + "calls in all.", "group", grpp, "frame", shortT);
    }

    void put(long addr, DataType t, String name, String comment) throws Exception {
        Address a = toAddr(addr);
        clearListing(a, a.add(t.getLength() - 1));
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setEOLComment(a, comment);
    }

    void sig(long addr, String name, DataType ret, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
