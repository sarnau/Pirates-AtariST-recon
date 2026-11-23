// Rectangle fill / invert (offsets checked in the listing):
//   void InvertRect(Rect *r)                    0x27f94  r +8
//   void FillRectColor(Rect *r, short colour)   0x27eb0  r +8, colour +12
//   void InvertRectLow(GrafPort *port, short left, short top, short right, short bottom)  0x2e9d8  +8, +12..+18
//   void FillRectLow(GrafPort *port, short left, short top, short right, short bottom)    0x2e8a2  +8, +12..+18
// The wrappers take local coordinates, subtract gOriginH/V and call the ...Low routine on gThePort.
// FillRectColor swaps gThePort->fgColor for colour around FillRectLow; InvertRectLow XORs all 4 planes.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyRectFill extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType rect = dtm.getDataType(mac, "Rect"), port = dtm.getDataType(mac, "GrafPort");
        if (rect == null || port == null) throw new Exception("run ApplyTextDrawing.java first");
        DataType rectp = new PointerDataType(rect, 4, dtm), portp = new PointerDataType(port, 4, dtm);

        sig(0x27F94L, "InvertRect", "XOR-inverts r (local coordinates) on gThePort via InvertRectLow.", "r", rectp);
        sig(0x27EB0L, "FillRectColor", "Fills r (local coordinates) with colour on gThePort: swaps fgColor around FillRectLow.",
            "r", rectp, "colour", shortT);
        sig(0x2E9D8L, "InvertRectLow", "XOR-inverts the screen rectangle (left, top)-(right, bottom) on all 4 planes of port's bitmap.",
            "port", portp, "left", shortT, "top", shortT, "right", shortT, "bottom", shortT);
        sig(0x2E8A2L, "FillRectLow", "Fills the screen rectangle (left, top)-(right, bottom) of port's bitmap with port->fgColor "
            + "(4-plane edge masks 0x371A0 / 0x371C0).", "port", portp, "left", shortT, "top", shortT, "right", shortT, "bottom", shortT);
    }

    void sig(long addr, String name, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(VoidDataType.dataType);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
