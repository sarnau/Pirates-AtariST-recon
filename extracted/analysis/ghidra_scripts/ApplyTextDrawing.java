// Text drawing and the graphics port.
// GrafPort (0x20 bytes; TradeScreen saves/restores a port by copying 8 longs):
//   +0x00 portBits  BitMap (SetPortBits copies 14 bytes; OpenPort copies the screen BitMap at 0x3D79C)
//   +0x0E pnLoc     Point {h, v} (MoveTo: h = x - originX, v = y - originY)
//   +0x12 fgColor   short (OpenPort: 9 = normal text)        +0x14 bkColor short (OpenPort: 6)
//   +0x16 mode      bit 0: DrawText paints bkColor behind the glyphs (opaque); bit 1: XOR lines (DrawLineLow
//                   uses the BCHG/NOP opcode sets, colour + 16 - see ApplyLinePlotOps.java)
//   +0x18 portRect  Rect (OpenPort: the screen BitMap's bounds)
// gThePort 0x375D2: the current port (like the Mac's thePort); OpenPort makes a port current.
// Prototypes (offsets checked in the listing):
//   void  DrawText(GrafPort *port +8, char *text +12, short len +16)   len < 0 = up to the NUL
//   short TextWidth(char *text +8, short firstByte +12, short byteCount +14)       (the Mac's shape)
//   short TextWidthNoCodes(char *text +8, short firstByte +12, short byteCount +14) skips '$n' codes
//   void  OpenPort(GrafPort *port), void SetPortBits(BitMap *bm)
// DrawText is not the Mac's DrawText(textBuf, firstByte, byteCount): it takes the port explicitly.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyTextDrawing extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType shortT = ShortDataType.dataType.clone(dtm), ushortT = UnsignedShortDataType.dataType.clone(dtm);
        DataType bitmap = dtm.getDataType(mac, "BitMap"), point = dtm.getDataType(mac, "Point"), rect = dtm.getDataType(mac, "Rect");
        if (bitmap == null || point == null || rect == null) throw new Exception("run ApplyDrawTextWindow.java and ApplyEventQueue.java first");
        DataType charp = new PointerDataType(CharDataType.dataType, 4, dtm);

        StructureDataType g = new StructureDataType(mac, "GrafPort", 0, dtm);
        g.setPackingEnabled(false);
        g.add(bitmap, 14, "portBits", "bitmap drawn into (screen or off-screen buffer)");
        g.add(point, 4, "pnLoc", "pen position, relative to the origin set by SetOrigin");
        g.add(shortT, 2, "fgColor", "pen / text colour (9 = normal text)");
        g.add(shortT, 2, "bkColor", "background colour (fills, opaque text)");
        g.add(ushortT, 2, "mode", "bit 0: opaque text (bkColor behind glyphs); bit 1: XOR drawing for lines (BCHG/NOP opcode sets, colour + 16)");
        g.add(rect, 8, "portRect", "port rectangle");
        g.setDescription("This port's GrafPort, 0x20 bytes (not the Mac layout)");
        DataType port = dtm.addDataType(g, DataTypeConflictHandler.REPLACE_HANDLER);
        if (port.getLength() != 0x20) throw new Exception("GrafPort is " + port.getLength());
        DataType portp = new PointerDataType(port, 4, dtm);

        Address tp = toAddr(0x375D2L);
        clearListing(tp, tp.add(3));
        createData(tp, portp);
        Symbol s = getSymbolAt(tp);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName("gThePort", SourceType.USER_DEFINED);
        else createLabel(tp, "gThePort", true, SourceType.USER_DEFINED);
        setEOLComment(tp, "current GrafPort (Mac thePort); set by OpenPort, saved/restored around off-screen drawing");

        sig(0x2EABAL, "DrawText", VoidDataType.dataType, "port", portp, "text", charp, "len", shortT);
        sig(0x2ED38L, "TextWidth", shortT, "text", charp, "firstByte", shortT, "byteCount", shortT);
        sig(0x1A610L, "TextWidthNoCodes", shortT, "text", charp, "firstByte", shortT, "byteCount", shortT);
        sig(0x27E36L, "OpenPort", VoidDataType.dataType, "port", portp);
        sig(0x27E8EL, "SetPortBits", VoidDataType.dataType, "bm", new PointerDataType(bitmap, 4, dtm));
        getFunctionAt(toAddr(0x2EABAL)).setComment("Draws len characters of text (len < 0: up to the NUL) in the 8-pixel proportional font "
            + "(widths 0x368A0, glyphs 0x369A0) at port->pnLoc in port->fgColor, advancing the pen; mode bit 0 paints bkColor behind "
            + "the glyphs. Unlike the Mac's DrawText it takes the port explicitly.");
        getFunctionAt(toAddr(0x1A610L)).setComment("TextWidth of text[firstByte .. firstByte+byteCount) ignoring '$n' colour codes.");
    }

    void sig(long addr, String name, DataType ret, Object... params) throws Exception {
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
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
