// The background saved under the mouse cursor, and the screen line table.
//   gCursorSaveBuf 0x38218, 320 bytes (ushort[160], BSS): SaveUnderCursor (0x2f638) copies the screen there,
//     RestoreUnderCursor (0x2f6e6) copies it back, both at (gCursorLeft & ~15, gCursorTop) in gCursorScreen.
//     Normally 2 x 16-pixel chunks x 4 planes = 16 bytes per row (then +144 to the next 160-byte line); at the
//     screen's left or right edge (x < 0 or x >= 304) only one chunk, 8 bytes per row (+152). Up to 20 rows,
//     clipped at the top (y < 0) and bottom (y > 180). Rows are packed one after another.
//   gScreenRowOffset 0x37260, short[200] = y * 160: byte offset of screen line y (320x200 low resolution,
//     4 interleaved planes). Used by the cursor, text, fill, copy and line routines.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyCursorSaveBuffer extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType ushortT = UnsignedShortDataType.dataType.clone(dtm), shortT = ShortDataType.dataType.clone(dtm);
        put(0x38218L, new ArrayDataType(ushortT, 160, 2), "gCursorSaveBuf",
            "Background under the mouse cursor (320 bytes): up to 20 rows of 2 x 16-pixel chunks x 4 planes (16 bytes), "
            + "or 1 chunk (8 bytes) at the screen edge; filled by SaveUnderCursor, put back by RestoreUnderCursor.");
        put(0x37260L, new ArrayDataType(shortT, 200, 2), "gScreenRowOffset",
            "y * 160 for y = 0..199: byte offset of each screen line (320x200, 4 interleaved planes = 160 bytes per line).");
        Function r = getFunctionAt(toAddr(0x2F6E6L));
        if (r == null || !r.getName().equals("RestoreUnderCursor")) throw new Exception("RestoreUnderCursor not at 0x2f6e6");
        r.setComment("Copies gCursorSaveBuf back to the screen at (gCursorLeft & ~15, gCursorTop): 2 chunks (16 bytes) per row, "
            + "1 chunk at the left/right edge, up to 20 rows clipped to the screen - the reverse of SaveUnderCursor.");
        Function s = getFunctionAt(toAddr(0x2F638L));
        s.setComment("Sets gCursorLeft/Top = (x, y) - hotspot and copies the screen there into gCursorSaveBuf: 2 x 16-pixel chunks "
            + "(16 bytes) per row, 1 chunk at the left/right edge, up to 20 rows clipped to the screen; x, y in D1, D2.");
    }

    void put(long addr, DataType t, String name, String comment) throws Exception {
        Address a = toAddr(addr);
        clearListing(a, a.add(t.getLength() - 1));
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setPlateComment(a, name + ": " + comment);
        println(getSymbolAt(a) + " / " + getDataAt(a).getDataType().getName() + " (" + t.getLength() + ")");
    }
}
