// DrawTextWindow (0x1a446): words x +8 (-1 = centre), y +10, text +12, contentRect +16, saveBits +20.
// Word-wraps the text, clamps the box to 320x200, optionally saves the background (saveBits: fills the
// BitMap header {baseAddr = *(handle 0x3d772), rowBytes = ((w + 15) & ~15) / 2, bounds {0, 0, w, h}}
// and calls SaveScreenBits), fills, frames and draws the lines. If contentRect is given it receives the
// box inset by (5, 7) - the text area. Returns the first choice line (from WordWrapText).
// Also defines BitMap in /MacTypes: {Ptr baseAddr; short rowBytes; Rect bounds}, 14 bytes - the same
// header NewBitmap puts in front of its pixel data.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyDrawTextWindow extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType ptr = dtm.getDataType(mac, "Ptr"), rect = dtm.getDataType(mac, "Rect");
        if (ptr == null || rect == null) throw new Exception("run ApplyMacMemoryTypes.java and ApplyHandleFunctions.java first");

        StructureDataType b = new StructureDataType(mac, "BitMap", 0, dtm);
        b.setPackingEnabled(false);
        b.add(ptr, 4, "baseAddr", "pixel data (4 interleaved ST bit planes)");
        b.add(shortT, 2, "rowBytes", "bytes per row = ((width + 15) & ~15) / 2");
        b.add(rect, 8, "bounds", "{0, 0, width, height} (x first in this port)");
        b.setDescription("QuickDraw BitMap header, 14 bytes (also the header of NewBitmap's handle)");
        DataType bitmap = dtm.addDataType(b, DataTypeConflictHandler.REPLACE_HANDLER);
        if (bitmap.getLength() != 14) throw new Exception("BitMap is " + bitmap.getLength());

        Function f = getFunctionAt(toAddr(0x1A446L));
        if (f == null || !f.getName().equals("DrawTextWindow")) throw new Exception("DrawTextWindow not at 0x1a446");
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("DrawTextWindow", dtm);
        d.setReturnType(shortT);
        d.setArguments(new ParameterDefinition[]{
            new ParameterDefinitionImpl("x", shortT, "-1 = centre horizontally"),
            new ParameterDefinitionImpl("y", shortT, null),
            new ParameterDefinitionImpl("text", new PointerDataType(CharDataType.dataType, 4, dtm), null),
            new ParameterDefinitionImpl("contentRect", new PointerDataType(rect, 4, dtm), "optional out: text area (box inset 5, 7)"),
            new ParameterDefinitionImpl("saveBits", new PointerDataType(bitmap, 4, dtm), "optional: background is saved here")});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(cmd.getStatusMsg());
        f.setComment("Word-wraps text, places the box at (x, y) (x = -1 centres; clamped to 320x200), optionally saves the background "
            + "into saveBits, fills, frames (frame style 0x37536 or random) and draws the lines. contentRect, if given, receives the "
            + "text area. Returns the first choice line.");
        StringBuilder s = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) s.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(s.toString());
    }
}
