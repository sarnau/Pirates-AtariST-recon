// Sprite (0x4E bytes, gSprites[16]) and SpriteFlags: comments checked against every user - InitSprites,
// EraseSprites, SpriteSetImage, SpriteRelease, SpriteSetPosition, DrawSprites, AnimateSprites, ShutdownSprites,
// SpriteUpdateAttachment.
//   flags     SpriteFlags (below)
//   image     BitMap into the MSpr pixels: rowBytes from the resource, bounds 0, 0, width, height (SpriteSetImage)
//   mask      BitMap after the image (pixels + height * rowBytes); its rowBytes is set to the image's although the
//             mask rows are rowBytes / 4 wide - harmless, DrawMaskedBitmap only takes the base address
//   save      background save buffer: NewPtr(0x48) for slots 0..7, NewPtr(0x200) for 8..15 (InitSprites); rowBytes and
//             bounds copied from image; the sprite size is not checked against the buffer
//   res       the locked 'MSpr' handle; SpriteRelease only clears the flags (the resource stays locked and loaded)
//   dest      screen rect hotspot + position .. + size, clipped to gSpriteClip (SpriteSetPosition); DrawSprites saves
//             the offscreen there into save, EraseSprites copies save back; tint and frame use it
//   dirty     rect to copy to the screen: SpriteSetPosition unions the new dest into it (old dest kept); DrawSprites
//             copies it from the offscreen (unless gSpriteFullCopy) and then resets it to dest
//   hotspot   the MSpr bounds' top-left (offset of the image from the position)
//   drawRect  unclipped screen rect; DrawSprites passes it as a Point * (this port's Rect starts left, top and Point is h, v): the draw
//             position. SPR_FRAME draws a box from it 24 pixels wide
//   tint / tintTo  RecolorRect(dest, tint - 1, tintTo) after drawing; tint 0 = none. AnimateSprites from gSpriteAttr:
//             scene mode 0: 0x40 colour 3 -> 0, 0x80 colour 0 -> 13; mode 1: 0x40 6 -> 4, 0x80 10 -> 4;
//             mode 2: 0x40 3 -> 0. Modes 1 / 2 clear tint without a bit; mode 0 keeps the previous tint
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplySpriteFields extends GhidraScript {
    static final String[][] FIELDS = {
        {"flags", "SpriteFlags"},
        {"image", "into the MSpr pixels: rowBytes from the resource, bounds 0, 0, width, height (SpriteSetImage)"},
        {"mask", "1-plane mask after the image; rowBytes set to the image's although mask rows are rowBytes / 4 (unused: DrawMaskedBitmap takes only baseAddr)"},
        {"save", "background save buffer: NewPtr 0x48 (slots 0-7) / 0x200 (8-15); rowBytes / bounds from image; size not checked"},
        {"res", "locked 'MSpr' handle; SpriteRelease only clears the flags, the resource stays locked"},
        {"dest", "screen rect (hotspot + position, + size) clipped to gSpriteClip; background saved / restored there; tint and frame use it"},
        {"dirty", "rect copied to the screen: old dest + new dest (SpriteSetPosition); reset to dest after DrawSprites copies it"},
        {"hotspot", "MSpr bounds top-left: offset of the image from the position"},
        {"drawRect", "unclipped screen rect; passed to DrawSpriteMasked as a Point * (left, top = h, v) = the draw position; SPR_FRAME box is 24 wide"},
        {"tint", "RecolorRect source colour + 1; 0 = none (AnimateSprites from gSpriteAttr 0x40 / 0x80 and the scene mode; in mode 0 a frame without either bit keeps the old tint)"},
        {"tintTo", "RecolorRect target colour"}};
    static final String[][] FLAGS = {
        {"SPR_LOADED", "an MSpr is loaded (SpriteSetImage); SpriteRelease clears it"},
        {"SPR_VISIBLE", "draw it: set by SpriteSetImage, AnimateSprites clears it while the actor's x or y is 0"},
        {"SPR_DRAWN", "drawn into the offscreen with its background in save; EraseSprites restores and clears it"},
        {"SPR_DIRTY", "dirty must still be copied to the screen (DrawSprites clears it)"},
        {"SPR_XOR", "draw with XOR (DrawMaskedBitmap xorMode); gSpriteAttr bit 0x01"},
        {"SPR_FRAME", "draw a colour 15 box (24 wide) round it; gSpriteAttr bit 0x08"}};

    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        Structure s = (Structure) dtm.getDataType(cat, "Sprite");
        if (s == null || s.getLength() != 0x4E) throw new Exception("Sprite (0x4E bytes) missing");
        java.util.Map<String, String> m = new java.util.HashMap<>();
        for (String[] f : FIELDS) m.put(f[0], f[1]);
        int n = 0;
        for (DataTypeComponent c : s.getDefinedComponents())
            if (m.containsKey(c.getFieldName())) { c.setComment(m.get(c.getFieldName())); n++; }
        if (n != FIELDS.length) throw new Exception("matched " + n + " of " + FIELDS.length + " fields");
        s.setDescription("Sprite slot (0x4E bytes; gSprites[16]: 0-7 attachments, 8-15 actors) - ApplySpriteFields.java");

        DataType f = dtm.getDataType(cat, "SpriteFlags");
        if (!(f instanceof ghidra.program.model.data.Enum)) throw new Exception("SpriteFlags missing");
        ghidra.program.model.data.Enum e = (ghidra.program.model.data.Enum) f;
        EnumDataType copy = (EnumDataType) e.copy(dtm);
        for (String[] x : FLAGS) {
            if (!copy.contains(x[0])) throw new Exception("SpriteFlags." + x[0] + " missing");
            long v = copy.getValue(x[0]);
            copy.remove(x[0]);
            copy.add(x[0], v, x[1]);
        }
        dtm.replaceDataType(e, copy, true);
        println("Sprite: " + n + " field comments; SpriteFlags: " + FLAGS.length + " member comments");
    }
}
