// Screen save/restore, CopyBits and the low-level line routine (offsets checked in the listing):
//   void  SaveScreenBits(BitMap **bits, short h, short v)     0x27652  bits +8, h +12, v +14
//         HideCursor; CopyBits(gThePort, h, v, *bits, 0, 0, w, h) with w/h = (*bits)->bounds.right/bottom; ShowCursor.
//         Every caller passes the address of a BitMap * variable (e.g. DrawTextWindow: &saveBits).
//   void  RestoreScreenBits(BitMap **bits, short h, short v)  0x2769c  the reverse: CopyBits(*bits, 0, 0, gThePort, h, v, w, h)
//   void  CopyBits(BitMap *src, short srcH, short srcV, BitMap *dst, short dstH, short dstV, short width, short height)
//         0x24108: src +8, srcH +12, srcV +14, dst +16, dstH +20, dstV +22, width +24, height +26 (20 bytes);
//         calls CopyBitsLow when width and height are non-zero. No result: D0 is left over (the tested size or what
//         UnshieldCursor left). A GrafPort * is passed as either bitmap (portBits is its first field).
//   void  CopyBitsLow(same arguments)                          0x2ed68  same offsets; shifts and copies the 4-plane
//         rectangle with the cursor shielded, ends with UnshieldCursor; no result.
//   void  DrawLineLow(GrafPort *port, short h, short v)       0x2e686  port +8, h/v +12/+14 (movem)
//         4-plane Bresenham from port->pnLoc to (h, v) in fgColor (mode bit 1: alternate plot set, colour + 16);
//         patches its own plot opcodes (self-modifying); leaves the pen at (h, v).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyScreenBits extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType bitmap = dtm.getDataType(mac, "BitMap"), port = dtm.getDataType(mac, "GrafPort");
        if (bitmap == null || port == null) throw new Exception("run ApplyTextDrawing.java first");
        DataType bmp = new PointerDataType(bitmap, 4, dtm), bmpp = new PointerDataType(bmp, 4, dtm), portp = new PointerDataType(port, 4, dtm);

        sig(0x27652L, "SaveScreenBits", VoidDataType.dataType, "Copies the screen area at (h, v), the size of (*bits)->bounds, "
            + "into *bits (CopyBits from gThePort, cursor hidden).", "bits", bmpp, "h", shortT, "v", shortT);
        sig(0x2769CL, "RestoreScreenBits", VoidDataType.dataType, "Copies *bits back to the screen at (h, v) (CopyBits to gThePort, "
            + "cursor hidden).", "bits", bmpp, "h", shortT, "v", shortT);
        Object[] cb = {"src", bmp, "srcH", shortT, "srcV", shortT, "dst", bmp, "dstH", shortT, "dstV", shortT, "width", shortT, "height", shortT};
        sig(0x24108L, "CopyBits", VoidDataType.dataType, "Copies a width x height rectangle from src at (srcH, srcV) to dst at "
            + "(dstH, dstV) via CopyBitsLow, unless the size is empty. No result (D0 is left over). A GrafPort * works as either "
            + "bitmap (portBits comes first).", cb);
        sig(0x2ED68L, "CopyBitsLow", VoidDataType.dataType, "Copies a width x height rectangle between two 4-plane bitmaps, "
            + "shifting for the bit offset between srcH and dstH, with the cursor shielded (ShieldCursor ... UnshieldCursor).", cb);
        sig(0x2E686L, "DrawLineLow", VoidDataType.dataType, "4-plane Bresenham line from port->pnLoc to (h, v) (screen coordinates) "
            + "in port->fgColor (XOR when mode bit 1 is set: opcode set colour + 16); patches its own plot opcodes; "
            + "leaves the pen at (h, v).", "port", portp, "h", shortT, "v", shortT);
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
        String old = f.getComment();
        if (old != null && old.startsWith("Registers")) { /* ApplyBlitRegisters owns this comment */ }
        else if (old != null && old.contains("SMC") && !old.contains(comment.substring(0, 30))) f.setComment(old + "\n" + comment);
        else if (old == null || !old.contains("SMC")) f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
