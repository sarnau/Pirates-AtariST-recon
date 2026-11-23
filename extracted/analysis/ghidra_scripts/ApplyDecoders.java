// Resource decoders (offsets checked in the listing).
//   short LZW_Decompress(uchar *src, uchar *dst, long srcLen)  0x303a0 (src +8, dst +12, srcLen +16)
//         MPS Labs LZW (tools/mpslzw.py is a direct port): big-endian words, codes LSB first, 9 bits up to the width in
//         the first byte (11), dictionary reset to the 256 literals when full; odd final byte read as 8 more bits.
//         Returns 0 on success, -1 on a corrupt stream. Dictionary: gLzwPrefix ushort[2048] (0xFFFF = none) at 0x3835A,
//         gLzwSuffix uchar[2048] at 0x3935A (entries 0..255 are the literals).
//   BitMap *DecodePackBitsPlanarBitmap(uchar *src, short width, short height)  0x23cca (src +8, width +12, height +14)
//         AllocBitmap(width, height); for every row, 4 PackBits plane rows (UnpackBitsRow) read through a 256-byte sliding
//         window on the stack, then interleaved into the bitmap (word of plane 0, 1, 2, 3 per 16 pixels). NULL if the
//         buffer is full or a row is corrupt.
//   short UnpackBitsRow(uchar **src, uchar **dst, short srcAvail, short dstLen)  0x2431c (+8, +12, +16, +18)
//         PackBits like the Mac's UnpackBits, plus a source bound: header n 0..127 = copy n + 1 literal bytes, -1..-127 =
//         repeat the next byte 1 - n times, -128 = no-op. Stops after exactly dstLen bytes; advances *src and *dst.
//         Returns 0 when the row is complete, 1 if srcAvail runs out or a run would pass dstLen (checked before copying).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyDecoders extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm), ushortT = UnsignedShortDataType.dataType.clone(dtm);
        DataType longT = LongDataType.dataType.clone(dtm), ucharp = new PointerDataType(UnsignedCharDataType.dataType, 4, dtm);
        DataType bitmap = dtm.getDataType(new CategoryPath("/MacTypes"), "BitMap");
        if (bitmap == null) throw new Exception("run ApplyDrawTextWindow.java first");

        put(0x3835AL, new ArrayDataType(ushortT, 2048, 2), "gLzwPrefix",
            "LZW dictionary: prefix code of each entry, 0xFFFF = none (entries 0..255 are the literals)");
        put(0x3935AL, new ArrayDataType(UnsignedCharDataType.dataType, 2048, 1), "gLzwSuffix",
            "LZW dictionary: last byte of each entry (entry i < 256 is byte i)");

        setPreComment(toAddr(0x23D16L), "in = &in: the cursor sits right after the 256-byte window on the stack, so this is the "
            + "window's end - it starts empty and the first row refills it (unread bytes moved to the front, topped up from src)");
        DataType ucharpp = new PointerDataType(ucharp, 4, dtm);
        sig(0x2431CL, "UnpackBitsRow", shortT, "PackBits row decoder (the Mac's UnpackBits plus a source bound): header n 0..127 copies n + 1 "
            + "literal bytes, -1..-127 repeats the next byte 1 - n times, -128 is skipped. Writes exactly dstLen "
            + "bytes and advances *src / *dst. Returns 0 when the row is complete, 1 if srcAvail runs out or a run "
            + "would pass dstLen (checked before copying, so it never overruns). Only caller: "
            + "DecodePackBitsPlanarBitmap (one call per plane row).", "src", ucharpp, "dst", ucharpp, "srcAvail", shortT, "dstLen", shortT);
        sig(0x303A0L, "LZW_Decompress", shortT, "MPS Labs LZW (analysis/tools/mpslzw.py is a direct port). Big-endian 16-bit words, codes taken "
            + "least-significant bit first; the low byte of the first word (src[1]) is the maximum code width (11 "
            + "in Pirates!) and its high byte (src[0]) already holds the first 8 code bits. Codes start at 9 bits "
            + "and widen when nextCode reaches the limit; no clear code - past the maximum width the dictionary "
            + "(gLzwPrefix / gLzwSuffix, 2048 entries) is reset to the 256 literals. An odd final byte is read as 8"
            + " more bits. KwKwK (code == nextCode) handled; the first code after a (re)start also adds an entry "
            + "with the previous code as prefix (prevCode is not initialised). Output is not bounded. Returns 0 "
            + "when the input runs out, -1 on a code above nextCode. Callers: LoadAnimPicture ('Anim' resources) "
            + "and ShowTitlePicture.", "src", ucharp, "dst", ucharp, "srcLen", longT);
        sig(0x23CCAL, "DecodePackBitsPlanarBitmap", new PointerDataType(bitmap, 4, dtm), "Decodes a planar PackBits picture (scene background or animation frame) into a new bitmap from "
            + "AllocBitmap(width, height). Per row: 4 plane rows of planeBytes = rowBytes / 4 each are unpacked "
            + "(UnpackBitsRow) into planeRows[4][40], reading src through a 256-byte window that is refilled when "
            + "fewer than maxPacked = planeBytes + ceil(planeBytes / 128) bytes remain (the unread rest moved to "
            + "the front, topped up from src); then the planes are interleaved word by word into the ST layout "
            + "(plane 0..3 words of each 16-pixel group). planeRows limits width to 320 pixels; nothing checks it. "
            + "Returns the BitMap, or NULL when AllocBitmap gives NULL (only after a failed NewPtr - a full picture"
            + " buffer is not detected) or a row is corrupt; the block of a corrupt picture stays allocated until "
            + "the next InitAnimBuffer. Callers: LoadAnimPicture (background and every group frame).", "src", ucharp, "width", shortT, "height", shortT);
    }

    void put(long addr, DataType t, String name, String comment) throws Exception {
        Address a = toAddr(addr);
        clearListing(a, a.add(t.getLength() - 1));
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setPlateComment(a, name + ": " + comment);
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
        if (old == null || !old.contains(comment.substring(0, 30))) f.setComment(comment + (old == null ? "" : "\n" + old));
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
