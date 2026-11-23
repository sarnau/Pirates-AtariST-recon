// AnimResourceHeader +0x28 / +0x2A, checked on all 65 decompressed Anim resources (APIRATES 7, BPIRATES 58):
//   planeCount (was field_28)      4 everywhere = the bit planes DecodePackBitsPlanarBitmap always decodes; not read
//   maxGroupFrames (was field_2a)  = the frameCount of the largest AnimGroupHeader (65 of 65); LoadAnimPicture copies it
//                                  to gAnimMaxGroupFrames 0x3A6A4 (was gAnimHeaderField2a), which nothing reads
// ApplyAnimGroups.java defines the same names; this script renames in place so the later signatures (AnimId, the
// typed resource handle) stay as they are.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyAnimHeaderFields extends GhidraScript {
    @Override public void run() throws Exception {
        Structure h = (Structure) currentProgram.getDataTypeManager().getDataType(new CategoryPath("/Pirates"), "AnimResourceHeader");
        if (h == null) throw new Exception("AnimResourceHeader missing");
        rename(h, 0x28, "planeCount", "4 in all 65 Anims = the bit planes DecodePackBitsPlanarBitmap always decodes; not read");
        rename(h, 0x2A, "maxGroupFrames", "frameCount of the largest group (all 65 Anims); copied to gAnimMaxGroupFrames, which nothing reads");
        Symbol s = getSymbolAt(toAddr(0x3A6A4L));
        if (s != null && !s.getName().equals("gAnimMaxGroupFrames")) s.setName("gAnimMaxGroupFrames", SourceType.USER_DEFINED);
        setEOLComment(toAddr(0x3A6A4L), "AnimResourceHeader.maxGroupFrames of the current picture (LoadAnimPicture); not read");
        ghidra.program.model.listing.Function f = getGlobalFunctions("LoadAnimPicture").get(0);
        String c = f.getComment();
        if (c != null && c.contains("field_2a")) f.setComment(c.replace("gAnimHeaderField2a = hdr.field_2a", "gAnimMaxGroupFrames = hdr.maxGroupFrames"));
        println("AnimResourceHeader: planeCount, maxGroupFrames; gAnimMaxGroupFrames");
    }

    void rename(Structure h, int off, String name, String comment) throws Exception {
        DataTypeComponent c = h.getComponentAt(off);
        if (c == null || c.getOffset() != off) throw new Exception("no field at " + off);
        c.setFieldName(name);
        c.setComment(comment);
    }
}
