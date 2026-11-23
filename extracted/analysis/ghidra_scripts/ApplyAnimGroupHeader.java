// AnimGroupHeader (12 bytes) and the full animation group record of a decompressed Anim resource, checked on all
// 65 Anims (tools/mpslzw.py):
//   +0  frameCount  1..8 frames (0 makes LoadAnimPicture stop)
//   +2  width       frame bitmap width in pixels (3..144)
//   +4  height      frame bitmap height in pixels (1..59)
//   +6  x           left of the frames inside the 144 x 112 picture (0..136)
//   +8  y           top of the frames inside the picture (0..105)
//   +10 speed       10..250: added to AnimGroup.accum on every animation tick (AnimateScenes, every 6th VBL); a
//                   script step runs each time accum passes 255
//   +12 scriptLen   Pascal length byte of the animation script (RunAnimScript: a letter draws frame (c & 0x1F) - 1,
//                   digits N repeat the next command N times, ( | :N ) weighted random alternatives, > < _ ^ scroll)
//   +13 script      scriptLen characters, plus a pad byte when scriptLen is even (the offsets start on an even address)
//   then frameOffsets[frameCount]: ushort offsets of the PackBits frame bitmaps from the start of the decompressed
//   picture (LoadAnimPicture: DecodePackBitsPlanarBitmap(data + frameOffsets[i], width, height))
// AnimGroupHeader stays 12 bytes (ParseAnimGroupHeader copies 12 bytes into a local); AnimGroupData models the record
// with the variable parts as 1-element arrays.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyAnimGroupHeader extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        Structure h = (Structure) dtm.getDataType(cat, "AnimGroupHeader");
        if (h == null || h.getLength() != 12) throw new Exception("AnimGroupHeader (12 bytes) missing");
        String[][] f = {
            {"frameCount", "1..8 frames in the group (0 makes LoadAnimPicture stop)"},
            {"width", "frame bitmap width in pixels (3..144)"},
            {"height", "frame bitmap height in pixels (1..59)"},
            {"x", "left of the frames inside the 144 x 112 picture (0..136)"},
            {"y", "top of the frames inside the picture (0..105)"},
            {"speed", "10..250, added to AnimGroup.accum every animation tick; a script step runs each time accum passes 255"}};
        for (int i = 0; i < f.length; i++) {
            DataTypeComponent c = h.getComponentAt(2 * i);
            if (c == null || !f[i][0].equals(c.getFieldName())) throw new Exception("unexpected field at " + 2 * i);
            c.setComment(f[i][1]);
        }
        h.setDescription("Animation group header in a decompressed Anim resource (12 bytes); the script and the frame offsets "
            + "follow (AnimGroupData) - ApplyAnimGroups.java / ApplyAnimGroupHeader.java");

        StructureDataType d = new StructureDataType(cat, "AnimGroupData", 0, dtm);
        d.setPackingEnabled(false);
        d.add(h, 12, "header", null);
        d.add(ByteDataType.dataType, 1, "scriptLen", "Pascal length of the animation script");
        d.add(new ArrayDataType(CharDataType.dataType, 1, 1, dtm), 1, "script",
            "scriptLen characters (letter = frame (c & 0x1F) - 1, digits N = repeat the next command N times, ( | :N ) random "
            + "alternatives, > < _ ^ scroll), + 1 pad byte when scriptLen is even; "
            + "then ushort frameOffsets[frameCount] (from the start of the decompressed picture) - variable length");
        d.setDescription("Animation group record at AnimPicture + groupOffsets[i] - ApplyAnimGroupHeader.java");
        dtm.addDataType(d, DataTypeConflictHandler.REPLACE_HANDLER);
        Structure g = (Structure) dtm.getDataType(cat, "AnimGroup");
        if (g != null) for (DataTypeComponent c : g.getDefinedComponents())
            if ("speed".equals(c.getFieldName())) c.setComment("added to accum every animation tick (every 6th VBL)");
        println("AnimGroupHeader comments; AnimGroupData");
    }
}
