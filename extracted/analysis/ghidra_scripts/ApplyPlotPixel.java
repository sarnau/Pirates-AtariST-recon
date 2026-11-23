// Single-pixel plotting (screen coordinates):
//   void PlotPixel(GrafPort *port, short h, short v)   0x2e818 (was PlotPixelThunk) - C entry: A5 = port, D0/D1 = h/v
//        from the stack (+8, +12, +14), then SetPixel. Never called in this game (no jsr, no pointer to it).
//   void SetPixel(GrafPort *port /*A5*/, short h /*D0*/, short v /*D1*/)   0x2e836 - register routine:
//        ShieldCursor on the 1-pixel rect (h, v, h, v); PixelBitIndex -> A0 = plane-0 word, D0 = bit; if the bit is in
//        the odd byte the address is bumped by 1 (byte-wide BSET/BCLR); then "pea UnshieldCursor; pea gPixelPlotOps +
//        index * 16; rts" runs the colour's opcode entry in place, whose RTS continues into UnshieldCursor.
//        DrawLineLow calls it (bsr) when a line starts and ends on the same point.
//   uint PixelBitIndex(GrafPort *port /*A5*/, short h /*D0*/, short v /*D1*/)  0x2e87c - returns the bit number
//        15 - (h & 15) in D0 AND the address of the 16-pixel chunk in A0:
//        port->portBits.baseAddr + gScreenRowOffset[v] + (h >> 1 & ~7).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;

public class ApplyPlotPixel extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm), uintT = UnsignedIntegerDataType.dataType.clone(dtm);
        DataType port = dtm.getDataType(new CategoryPath("/MacTypes"), "GrafPort");
        if (port == null) throw new Exception("run ApplyTextDrawing.java first");
        DataType portp = new PointerDataType(port, 4, dtm);

        Function pp = getFunctionAt(toAddr(0x2E818L));
        if (pp == null) throw new Exception("no function at 0x2e818");
        pp.setName("PlotPixel", SourceType.USER_DEFINED);
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("PlotPixel", dtm);
        d.setReturnType(VoidDataType.dataType);
        d.setArguments(new ParameterDefinition[]{new ParameterDefinitionImpl("port", portp, null),
            new ParameterDefinitionImpl("h", shortT, "screen x"), new ParameterDefinitionImpl("v", shortT, "screen y")});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(pp.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception("PlotPixel: " + cmd.getStatusMsg());
        pp.setComment("C entry for SetPixel: plots one pixel at screen (h, v) on port in port->fgColor (XOR if mode bit 1). "
            + "Loads A5/D0/D1 and calls SetPixel. Unused in this game (no caller, no pointer).");

        regs(0x2E836L, "SetPixel", VoidDataType.dataType, portp, shortT,
            "Register routine (port A5, h D0, v D1, screen coordinates): shields the cursor, gets the address (A0) and bit (D0) from "
            + "PixelBitIndex, then runs gPixelPlotOps[colour or colour + 16] in place via pea/pea/rts, returning through "
            + "UnshieldCursor. Called by DrawLineLow for a zero-length line.");
        regs(0x2E87CL, "PixelBitIndex", uintT, portp, shortT,
            "Register routine (port A5, h D0, v D1): returns the bit number 15 - (h & 15) in D0 and ALSO sets A0 = "
            + "port->portBits.baseAddr + gScreenRowOffset[v] + (h >> 1 & ~7), the plane-0 word of the pixel's 16-pixel chunk.");
        for (long a : new long[]{0x2E818L, 0x2E836L, 0x2E87CL}) {
            Function f = getFunctionAt(toAddr(a));
            StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
            for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
            println(b.toString());
        }
    }

    void regs(long addr, String name, DataType ret, DataType portp, DataType shortT, String comment) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        Register a5 = currentProgram.getRegister("A5"), d0 = currentProgram.getRegister("D0w"), d1 = currentProgram.getRegister("D1w");
        ReturnParameterImpl r = ret instanceof VoidDataType ? new ReturnParameterImpl(ret, currentProgram)
            : new ReturnParameterImpl(ret, new ghidra.program.model.listing.VariableStorage(currentProgram, currentProgram.getRegister("D0")), currentProgram);
        f.updateFunction(null, r, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED,
            new ParameterImpl("port", portp, a5, currentProgram, SourceType.USER_DEFINED),
            new ParameterImpl("h", shortT, d0, currentProgram, SourceType.USER_DEFINED),
            new ParameterImpl("v", shortT, d1, currentProgram, SourceType.USER_DEFINED));
        String cur = f.getComment();
        if (cur == null || !cur.startsWith("Registers")) f.setComment(comment);   // ApplyBlitRegisters owns the full map
    }
}
