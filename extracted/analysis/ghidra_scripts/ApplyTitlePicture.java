// void ShowTitlePicture(void) 0x1d630 - the title screen at start-up (called by InitSystem).
//   XPIRATES.REZ: long offset at 0; 30,372 (0x76A4) bytes LZW data at offset, read into the sprite offscreen bitmap and
//   decompressed (LZW_Decompress) into a 39,000-byte NewPtr block:
//     +0x00 short palette[16]  (XBIOS 6 Setpalette)
//     +0x20 BitMap header of the picture, +0x2E its pixels ((bottom + 1 - top) * rowBytes bytes, copied to the offscreen)
//     then a second 14-byte BitMap header (overlay) and its rows: rowBytes bytes per row from bounds.top to row 199,
//     copied right-aligned (x byte 160 - rowBytes) into the picture.
//   Sequence: flush events, sound 1, Setpalette, DissolveCopy of the picture to the screen, wait 45 ticks,
//   VerifyLoaderVectors_A, flush events, overlay copied in, version text gTitleVersion ("732.02" in the small-digit
//   glyphs 0xB0..0xB5) drawn at (290, 197) in colour 7, DissolveCopy of the overlay rect to the screen.
//   Any failure (no file, short read, no memory, LZW error) returns quietly.
//   BUG (original): the row loop counts with overlay.bounds.top, so the final DissolveCopy gets top 200 > bottom 199 and
//   copies nothing (data: picture 0,0..319,199 rowBytes 160; overlay 144,123..319,199 rowBytes 88; 38,836 bytes decoded).
//   void DissolveCopy(Ptr src, Ptr dst, Rect *area) 0x2fb0e copies area between two screen-layout (320 x 200, 4-plane)
//   buffers pixel by pixel in LFSR pseudo-random order (dissolve fade).
//   void DrawCString(char *s) 0x26fce: strlen + DrawText at the pen (typed here; its call sites showed split pointers).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyTitlePicture extends GhidraScript {
    DataTypeManager dtm;

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType d : l) if (!(d instanceof Pointer)) return d;
        throw new Exception(n + " missing");
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType bm = findType("BitMap"), gp = findType("GrafPort");
        DataType shortT = ShortDataType.dataType;

        Function f = getFunctionAt(toAddr(0x1D630L));
        if (f == null || !f.getName().equals("ShowTitlePicture")) throw new Exception("ShowTitlePicture not found");
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("ShowTitlePicture", dtm);
        d.setReturnType(VoidDataType.dataType);
        d.setArguments(new ParameterDefinition[0]);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(cmd.getStatusMsg());

        StackFrame fr = f.getStackFrame();
        local(fr, -0x6A, "offset", LongDataType.dataType);
        local(fr, -0x66, "palette", new ArrayDataType(shortT, 16, 2, dtm));
        local(fr, -0x46, "fd", shortT);
        local(fr, -0x44, "overlay", bm);
        local(fr, -0x36, "picture", bm);
        local(fr, -0x28, "savedPort", new PointerDataType(gp, 4, dtm));
        local(fr, -0x24, "port", gp);

        f.setComment("Title screen at start-up (InitSystem): opens XPIRATES.REZ, seeks to the long at its start, reads 30,372 "
            + "bytes of LZW data into the sprite offscreen bitmap and decompresses them into a 39,000-byte NewPtr block: "
            + "palette[16], the picture's BitMap header + pixels (copied to the offscreen bitmap), then an overlay BitMap "
            + "header + rows. Flushes events, plays sound 1, Setpalette (XBIOS 6), dissolves the picture onto the screen, "
            + "waits 45 ticks, VerifyLoaderVectors_A, copies the overlay rows right-aligned into the picture (from "
            + "overlay.bounds.top to row 199), draws gTitleVersion at (290, 197) in colour 7 and dissolves the overlay "
            + "rect onto the screen. Any failure returns quietly.");
        setPreComment(toAddr(0x1D8E4L), "BUG (original): the row loop above counts with overlay.bounds.top itself, so it is 200 "
            + "here; with bounds.bottom = 199 (XPIRATES.REZ: overlay 144,123 .. 319,199) DissolveCopy gets a rect of height 0 "
            + "and copies nothing - the overlay and the version text stay in the offscreen bitmap only.");
        setPreComment(toAddr(0x1D79CL), "XBIOS 6 Setpalette(palette) (shown as a call through the XBIOS stub, ApplyXbiosStubs.java).");

        clearListing(toAddr(0x375CAL), toAddr(0x375D0L));
        createData(toAddr(0x375CAL), new ArrayDataType(CharDataType.dataType, 7, 1, dtm));
        createLabel(toAddr(0x375CAL), "gTitleVersion", true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(0x375CAL), "B4 B3 B2 B5 B0 B2 = \"732.02\" in the font's small-digit glyphs (0xB0 '0' .. 0xB4 '7', 0xB5 '.')");

        Function cs = getFunctionAt(toAddr(0x26FCEL));
        if (cs == null || !cs.getName().equals("DrawCString")) throw new Exception("DrawCString not found");
        FunctionDefinitionDataType csd = new FunctionDefinitionDataType("DrawCString", dtm);
        csd.setReturnType(VoidDataType.dataType);
        csd.setArguments(new ParameterDefinition[]{new ParameterDefinitionImpl("s", new PointerDataType(CharDataType.dataType, 4, dtm), null)});
        csd.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cscmd = new ApplyFunctionSignatureCmd(cs.getEntryPoint(), csd, SourceType.USER_DEFINED);
        if (!cscmd.applyTo(currentProgram, monitor)) throw new Exception(cscmd.getStatusMsg());
        println(cs.getEntryPoint() + " " + cs.getPrototypeString(false, false));

        Function dc = getFunctionAt(toAddr(0x2FB0EL));
        if (dc == null || !dc.getName().equals("DissolveCopy")) throw new Exception("DissolveCopy not found");
        FunctionDefinitionDataType dd = new FunctionDefinitionDataType("DissolveCopy", dtm);
        dd.setReturnType(VoidDataType.dataType);
        DataType ptr = findType("Ptr");
        dd.setArguments(new ParameterDefinition[]{
            new ParameterDefinitionImpl("src", ptr, "screen-layout pixels (rowBytes 160)"),
            new ParameterDefinitionImpl("dst", ptr, "screen-layout pixels (rowBytes 160)"),
            new ParameterDefinitionImpl("area", new PointerDataType(findType("Rect"), 4, dtm), null)});
        dd.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd dcmd = new ApplyFunctionSignatureCmd(dc.getEntryPoint(), dd, SourceType.USER_DEFINED);
        if (!dcmd.applyTo(currentProgram, monitor)) throw new Exception(dcmd.getStatusMsg());
        println(dc.getEntryPoint() + " " + dc.getPrototypeString(false, false));
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void local(StackFrame fr, int off, String name, DataType t) throws Exception {
        for (int o = off; o < off + t.getLength(); o++) {
            Variable w = fr.getVariableContaining(o);
            if (w != null) fr.clearVariable(w.getStackOffset());
        }
        Variable v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        println("local " + v.getName() + " " + v.getDataType().getName() + " @ " + v.getStackOffset());
    }
}
