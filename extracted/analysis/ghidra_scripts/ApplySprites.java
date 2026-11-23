// The sprite system (0x20044-0x20f00) and its globals.
//   Sprite (0x4E): +0x00 SpriteFlags flags, +0x02 BitMap image, +0x10 BitMap mask, +0x1E BitMap save (background
//   buffer), +0x2C Handle res ('MSpr', locked), +0x30 Rect dest (clipped to gSpriteClip), +0x38 Rect dirty (old dest
//   union new dest), +0x40 Point hotspot (the MSpr bounds' top-left), +0x44 Rect drawRect (unclipped dest),
//   +0x4C char tint (RecolorRect colour + 1, 0 = none), +0x4D char tintTo.
//   'MSpr' resources are a 14-byte BitMap header followed by the 4-plane image and then the 1-plane mask
//   (mask base = image base + height * rowBytes).
//   gSprites[16] 0x3DFAE: slots 0-7 small (0x48-byte save buffer) = attachments (flag, weapon, wake) of the actor in
//   slot i + 8; slot 7 is also the wind indicator; slots 8-15 (0x200-byte buffer) = the 8 actors driven by
//   gSpriteFrame / gSpriteX / gSpriteY / gSpriteAttr. DrawSprites draws from slot 15 down to 0.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplySprites extends GhidraScript {
    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/Pirates");

    DataType findType(String name) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(name, l);
        for (DataType d : l) if (!(d instanceof Pointer)) return d;
        throw new Exception("type " + name + " missing");
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm), ushortT = UnsignedShortDataType.dataType.clone(dtm);
        DataType voidT = VoidDataType.dataType, ucharT = UnsignedCharDataType.dataType, charT = CharDataType.dataType;
        DataType bitmap = findType("BitMap"), rect = findType("Rect"), point = findType("Point"), handle = findType("Handle");
        if (bitmap.getLength() != 14 || rect.getLength() != 8) throw new Exception("BitMap/Rect sizes");
        DataType bitmapP = ptr(bitmap), rectP = ptr(rect), pointP = ptr(point);

        EnumDataType fl = new EnumDataType(cat, "SpriteFlags", 2);
        fl.add("SPR_LOADED", 1, "image set (SpriteSetImage)");
        fl.add("SPR_VISIBLE", 2, "to be drawn");
        fl.add("SPR_DRAWN", 4, "drawn; background saved in save");
        fl.add("SPR_DIRTY", 8, "dirty rect must be copied to the screen");
        fl.add("SPR_XOR", 0x10, "draw in XOR mode (DrawMaskedBitmap)");
        fl.add("SPR_FRAME", 0x20, "white selection frame around the sprite");
        fl.setDescription("Sprite.flags bits");
        DataType flags = dtm.addDataType(fl, DataTypeConflictHandler.REPLACE_HANDLER);

        StructureDataType s = new StructureDataType(cat, "Sprite", 0, dtm);
        s.setPackingEnabled(false);
        s.add(flags, 2, "flags", "SpriteFlags");
        s.add(bitmap, 14, "image", "4-plane image inside the MSpr resource; bounds 0,0,w,h");
        s.add(bitmap, 14, "mask", "1-plane mask after the image");
        s.add(bitmap, 14, "save", "background save buffer (NewPtr 0x48 or 0x200)");
        s.add(handle, 4, "res", "'MSpr' resource handle (locked)");
        s.add(rect, 8, "dest", "screen rect, clipped to gSpriteClip");
        s.add(rect, 8, "dirty", "rect to copy to the screen (old dest + new dest)");
        s.add(point, 4, "hotspot", "MSpr bounds top-left, added to the position");
        s.add(rect, 8, "drawRect", "unclipped screen rect");
        s.add(charT, 1, "tint", "RecolorRect source colour + 1; 0 = no tint");
        s.add(charT, 1, "tintTo", "RecolorRect target colour");
        s.setDescription("Sprite slot (0x4E bytes); gSprites[16] at 0x3DFAE");
        DataType spr = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (spr.getLength() != 0x4E) throw new Exception("Sprite is " + spr.getLength());
        DataType sprP = ptr(spr);

        StructureDataType sp = new StructureDataType(cat, "Sparkle", 0, dtm);
        sp.setPackingEnabled(false);
        sp.add(shortT, 2, "h", "pixel x");
        sp.add(shortT, 2, "v", "pixel y");
        sp.add(shortT, 2, "phase", "animation phase 0..19; 20 = place again (PlaceSparkle)");
        sp.setDescription("Water glitter pixel (6 bytes)");
        DataType sparkle = dtm.addDataType(sp, DataTypeConflictHandler.REPLACE_HANDLER);

        // globals
        glob(0x3DFAEL, "gSprites", arr(spr, 16), "16 sprite slots: 0-7 attachments (slot 7 also the wind indicator), 8-15 actors");
        glob(0x3D772L, "gSpriteOffscreen", ptr(bitmapP), "Handle of the 320x200 offscreen BitMap the sprites are composed in");
        glob(0x37612L, "gSpritesAllocated", shortT, "InitSprites: offscreen bitmap and save buffers allocated");
        glob(0x3760AL, "gSpriteClip", rect, "sprite clip rect (SetSpriteClipRect)");
        glob(0x37614L, "gSceneMode", shortT, "SetSceneMode: 0 sea battle, 1 melee, 3 map / default, 4 sun sight; selects the tint colours");
        glob(0x3D592L, "gSpriteLoadedFrame", arr(shortT, 8), "MSpr id currently loaded in actor slot i + 8 (0xFF = none)");
        glob(0x3D5A2L, "gSpriteFullCopy", shortT, "non-zero: DrawSprites copies the whole clip rect instead of dirty rects");
        glob(0x3E48EL, "gSpriteFrame", arr(ucharT, 8), "MSpr id per actor (0xFF = none)");
        glob(0x3D776L, "gSpriteX", arr(shortT, 8), "actor x (0 = hidden); drawn at x - 24");
        glob(0x3D786L, "gSpriteY", arr(shortT, 8), "actor y (0 = hidden); drawn at y - 50");
        glob(0x3A48EL, "gSpriteAttr", arr(ucharT, 8), "per-frame actor bits, cleared after use: 1 XOR, 8 frame, 0x30 attachment "
            + "(0x10 MSpr 0x100+dir, 0x20 MSpr 0x200+dir, 0x30 MSpr 0x100 at the heading offset), 0x40/0x80 tint");
        glob(0x3D5B0L, "gSteerDir", ucharT, "steering / joystick direction bits: 1 left, 2 right, 4 up, 8 down");
        glob(0x3D652L, "gMouseHeading", ucharT, "heading (0..255, multiple of 16) from the screen centre to the mouse");
        glob(0x37616L, "gAttachOffsets", arr(point, 16), "attachment offset per heading / 16 (attachment kind 0x30)");
        glob(0x37656L, "gWindIndicatorPos", arr(point, 16), "wind indicator position per wind direction / 16");
        glob(0x37696L, "gSparklesOn", ucharT, "water glitter running");
        glob(0x37D9EL, "gSparkles", arr(sparkle, 12), "water glitter pixels");
        glob(0x37DE6L, "gSparkleRows", shortT, "rows of tiles used (0x18 = full map screen: 12 sparkles + CycleWaterColors)");
        glob(0x37DE8L, "gSparkleCount", shortT, "6 or 12");

        // functions
        sig(0x20044L, "CopyBitsClipped", voidT, "CopyBits of the smaller of the two rects (mode / maskRgn are ignored, as on the Mac)",
            "src", bitmapP, "dst", bitmapP, "srcRect", rectP, "dstRect", rectP, "mode", shortT, "maskRgn", LongDataType.dataType);
        sig(0x200C2L, "DrawSpriteMasked", voidT, null, "image", bitmapP, "mask", bitmapP, "dst", bitmapP, "where", pointP, "xorMode", shortT);
        sig(0x20128L, "InitSprites", voidT, null);
        sig(0x201B8L, "CopyScreenToOffscreen", voidT, null);
        sig(0x201E2L, "SpriteShutdownNop", voidT, null);
        sig(0x201EAL, "EraseSprites", voidT, null);
        sig(0x20258L, "SpriteSetImage", shortT, "Loads 'MSpr' id into s unless it is already loaded: image / mask BitMaps, "
            + "hotspot = MSpr bounds top-left. Returns 1 if loaded, 0 otherwise.", "s", sprP, "id", shortT);
        sig(0x20330L, "SpriteRelease", voidT, null, "s", sprP);
        sig(0x20372L, "SpriteSetPosition", voidT, null, "s", sprP, "h", shortT, "v", shortT);
        sig(0x204BCL, "DrawSprites", voidT, null);
        sig(0x20710L, "SetSceneMode", voidT, null, "mode", shortT);
        sig(0x20720L, "GetSceneMode", shortT, null);
        sig(0x2072EL, "AnimateSprites", voidT, null);
        sig(0x208E4L, "ResetSprites", voidT, null);
        sig(0x2094CL, "ShutdownSprites", voidT, null);
        sig(0x2098AL, "SetSpriteClipRect", voidT, null, "left", shortT, "top", shortT, "right", shortT, "bottom", shortT);
        sig(0x209B2L, "SpriteUpdateAttachment", voidT, "Shows the attachment of actor sprite owner in the slot 8 below it "
            + "(owner - 8): kind 0x10 MSpr 0x100 + gSteerDir, 0x20 MSpr 0x200 + gSteerDir, 0x30 MSpr 0x100 at "
            + "gAttachOffsets[gMouseHeading / 16]; 0 (or no direction) hides it.", "owner", sprP, "kind", shortT);
        sig(0x20B70L, "DrawWindIndicator", voidT, null, "dir", shortT);
        sig(0x20BD2L, "FixupMSprBaseAddr", voidT, null, "h", ptr(bitmapP));
        sig(0x20C72L, "DisposeBitmap", voidT, null, "h", ptr(bitmapP));
        sig(0x20C86L, "InitSeaSparkles", voidT, null, "rows", shortT);
        sig(0x20CF8L, "StopSeaSparkles", voidT, null);
        sig(0x20D06L, "PlaceSparkle", voidT, null, "sp", ptr(sparkle));
        sig(0x20D98L, "DrawSeaSparkles", voidT, null);
    }

    DataType ptr(DataType t) { return new PointerDataType(t, 4, dtm); }
    DataType arr(DataType t, int n) { return new ArrayDataType(t, n, t.getLength(), dtm); }

    void glob(long a, String name, DataType t, String comment) throws Exception {
        clearListing(toAddr(a), toAddr(a + t.getLength() - 1));
        createData(toAddr(a), t);
        createLabel(toAddr(a), name, true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(a), comment);
        println(Long.toHexString(a) + " " + name + " : " + t.getName());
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
        if (comment != null) {
            String old = f.getComment();
            if (old == null || !old.contains(comment.substring(0, 25))) f.setComment(comment + (old == null ? "" : "\n" + old));
        }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
