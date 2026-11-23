// DrawLineLow's colour opcode tables (self-modifying code). Index = fgColor, or fgColor + 16 when GrafPort.mode bit 1
// (XOR) is set. Entries 0..15 replace: plane p gets BSET if bit p of the colour is set, else BCLR. Entries 16..31 XOR:
// plane p gets BCHG if bit p is set, else NOP (0x4E71).
//   gLinePlotRegOps 0x302A0 ushort[32][4]: 4 opcodes "bxxx d0,D1..D4" (register form); 8 bytes are copied over
//     0x2E75A for flat lines (|dy| < |dx|), which assemble a 16-pixel word per plane in D1..D4. Data only.
//   gPixelPlotOps   0x300A0 32 x 16 bytes of CODE: "bxxx d0,(a0); bxxx d0,2(a0); bxxx d0,4(a0); bxxx d0,6(a0); rts"
//     (memory form, one per plane). 14 bytes are copied over 0x2E7DE for steep lines; the single-pixel routine at
//     0x2E836 also executes an entry in place (pea 0x2FAFA; pea gPixelPlotOps + idx * 16; rts -> runs it, then
//     returns into UnshieldCursor). Disassembled and labelled PlotOps_Set<c> / PlotOps_Xor<c>.
// Also fixes the GrafPort.mode comment: bit 1 is XOR drawing (verified from these tables).
//@category Pirates
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;

public class ApplyLinePlotOps extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType ushortT = UnsignedShortDataType.dataType.clone(dtm);

        Address r = toAddr(0x302A0L);
        clearListing(r, r.add(32 * 8 - 1));
        createData(r, new ArrayDataType(new ArrayDataType(ushortT, 4, 2), 32, 8));
        label(r, "gLinePlotRegOps");

        Address m = toAddr(0x300A0L);
        clearListing(m, m.add(32 * 16 - 1));
        int insns = 0;
        for (int i = 0; i < 32; i++) {
            Address e = m.add(16L * i);
            DisassembleCommand cmd = new DisassembleCommand(e, new AddressSet(e, e.add(15)), true);
            cmd.applyTo(currentProgram, monitor);
            String n = (i < 16 ? "PlotOps_Set" : "PlotOps_Xor") + (i % 16);
            createLabel(e, n, false, SourceType.USER_DEFINED);
            setEOLComment(e, (i < 16 ? "colour " + i + ": BSET/BCLR per plane" : "XOR colour " + (i - 16) + ": BCHG/NOP per plane") + ", then RTS");
        }
        for (ghidra.program.model.listing.Instruction ins : currentProgram.getListing().getInstructions(new AddressSet(m, m.add(511)), true)) insns++;
        label(m, "gPixelPlotOps");
        println("gLinePlotRegOps / " + getDataAt(r).getDataType().getName() + ";  gPixelPlotOps: " + insns + " instructions in 32 entries");

        Structure port = (Structure) dtm.getDataType(new CategoryPath("/MacTypes"), "GrafPort");
        if (port != null) {
            for (ghidra.program.model.data.DataTypeComponent c : port.getComponents())
                if ("mode".equals(c.getFieldName()))
                    c.setComment("bit 0: opaque text (bkColor behind glyphs); bit 1: XOR drawing for lines (DrawLineLow uses "
                        + "the BCHG/NOP opcode sets, colour + 16)");
        }
    }

    void label(Address a, String n) throws Exception {
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT && !s.getName().startsWith("PlotOps_")) s.setName(n, SourceType.USER_DEFINED);
        else createLabel(a, n, true, SourceType.USER_DEFINED);
    }
}
