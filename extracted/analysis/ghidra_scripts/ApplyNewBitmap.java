// BitMap **NewBitmap(short width, short height)  0x20bee
//   NewHandle(14 + height * rowBytes), rowBytes = ((width + 15) & ~15) / 2 (4 planes). The handle's data starts with a
//   BitMap header {baseAddr = data + 14, rowBytes, bounds 0,0,width,height}; the pixels follow it. Same layout as an
//   'MSpr' resource (FixupMSprBaseAddr). The only caller is InitSprites (gSpriteOffscreen, 320 x 200).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyNewBitmap extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes("BitMap", l);
        DataType bm = null;
        for (DataType d : l) if (!(d instanceof Pointer)) bm = d;
        if (bm == null || bm.getLength() != 14) throw new Exception("BitMap missing");
        DataType bmH = new PointerDataType(new PointerDataType(bm, 4, dtm), 4, dtm);
        DataType shortT = ShortDataType.dataType;

        Function f = getFunctionAt(toAddr(0x20BEEL));
        if (f == null || !f.getName().equals("NewBitmap")) throw new Exception("NewBitmap not found");
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("NewBitmap", dtm);
        d.setReturnType(bmH);
        d.setArguments(new ParameterDefinition[]{new ParameterDefinitionImpl("width", shortT, null),
                                                 new ParameterDefinitionImpl("height", shortT, null)});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(cmd.getStatusMsg());
        String c = "Allocates a bitmap handle: a 14-byte BitMap header (baseAddr = data + 14, rowBytes = ((width + 15) & ~15) / 2, "
            + "bounds 0,0,width,height) followed by the 4-plane pixels. Returns NULL if NewHandle fails.";
        String old = f.getComment();
        if (old == null || !old.contains("bitmap handle")) f.setComment(c + (old == null ? "" : "\n" + old));
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
