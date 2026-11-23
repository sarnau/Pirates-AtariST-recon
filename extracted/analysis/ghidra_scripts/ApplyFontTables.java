// DrawText / TextWidth / FillRectLow tables (0x368A0 .. 0x37260, contiguous):
//   gFontWidths  0x368A0 byte[256]     pixel width per character (Mac Roman), 0 = not drawn; TextWidth adds 1 for spacing.
//                                       115 printable: ASCII, the accents of the Spanish town names, small digits, symbols.
//   gFontGlyphs  0x369A0 byte[8][256]  glyph bitmaps stored ROW-MAJOR across all characters: row r of character c is
//                                       gFontGlyphs[r][c] (DrawText steps the glyph pointer by 256 per row), MSB = left pixel
//   gLeftEdgeMask  0x371A0 ushort[16]  0xFFFF >> n: pixels n..15 of a 16-pixel chunk (left edge of a span)
//   gRightEdgeMask 0x371C0 ushort[16]  0xFFFF << (15 - n): pixels 0..n (right edge of a span)
//   gColourPlanes  0x371E0 ushort[16][4] colour c -> the 4 bit-plane words (0xFFFF in plane p if bit p of c is set);
//                                       indexed with fgColor << 3 by DrawText and FillRectLow
// Rendered: images/font/font_8px.png (16 x 16 grid, grey = width 0).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;

public class ApplyFontTables extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType byteT = ByteDataType.dataType, ushortT = UnsignedShortDataType.dataType.clone(dtm);
        put(0x368A0L, new ArrayDataType(byteT, 256, 1), "gFontWidths",
            "pixel width of each character of the 8-pixel proportional font (Mac Roman), 0 = not drawn; TextWidth adds 1 per character");
        put(0x369A0L, new ArrayDataType(new ArrayDataType(byteT, 256, 1), 8, 256), "gFontGlyphs",
            "glyphs, row-major across characters: gFontGlyphs[row][char], 8 rows, MSB = leftmost pixel (DrawText steps +256 per row). "
            + "Rendered in images/font/font_8px.png");
        put(0x371A0L, new ArrayDataType(ushortT, 16, 2), "gLeftEdgeMask", "0xFFFF >> n: pixels n..15 of a 16-pixel chunk (left end of a span)");
        put(0x371C0L, new ArrayDataType(ushortT, 16, 2), "gRightEdgeMask", "0xFFFF << (15 - n): pixels 0..n of a 16-pixel chunk (right end of a span)");
        put(0x371E0L, new ArrayDataType(new ArrayDataType(ushortT, 4, 2), 16, 8), "gColourPlanes",
            "colour -> 4 bit-plane words (0xFFFF in plane p if bit p of the colour is set); indexed with fgColor << 3");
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
