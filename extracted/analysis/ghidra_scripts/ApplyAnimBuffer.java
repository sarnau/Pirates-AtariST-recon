// The picture / animation buffer and its bump allocator.
//   void InitAnimBuffer(void)            0x23f28  first call: gAnimBufBase = NewPtr(0x5F50); always: gAnimBufFree = 0x5F50
//                                                 (24,400 bytes), gAnimBufNext = gAnimBufBase (frees everything at once)
//   Ptr  AllocAnimBuffer(Size size)      0x23f68  returns gAnimBufNext, advances it by size, gAnimBufFree -= size;
//                                                 no overflow check
//   BitMap *AllocBitmap(short width, short height)  0x23f96  AllocAnimBuffer(14 + height * rowBytes) and fills the
//        14-byte BitMap header in front of the pixels: baseAddr = header + 14, rowBytes = ((width + 15) & ~15) / 2,
//        bounds = {0, 0, width, height}. (NewBitmap builds the same layout inside a handle.)
// Globals: gAnimBufNext 0x3A47A (Ptr), gAnimBufFree 0x3B086 (long), gAnimBufBase 0x3D7AA (Ptr), gAnimBufAllocated 0x376C6 (short), and
//   gScreenBits 0x3D79C (BitMap, the screen; OpenPort copies it into a port). The "lea 0x3d7aa" at 0x1d3d0 and 0x27e3a
//   is the END of gScreenBits (start of a backwards 14-byte copy), not a reference to gAnimBufBase.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyAnimBuffer extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType ptr = dtm.getDataType(mac, "Ptr"), size = dtm.getDataType(mac, "Size"), bitmap = dtm.getDataType(mac, "BitMap");
        if (ptr == null || size == null || bitmap == null) throw new Exception("run ApplyMacMemoryTypes.java and ApplyDrawTextWindow.java first");
        DataType shortT = ShortDataType.dataType.clone(dtm), longT = LongDataType.dataType.clone(dtm);

        put(0x3D79CL, bitmap, "gScreenBits", "the screen BitMap; OpenPort copies it into port->portBits");
        put(0x3D7AAL, ptr, "gAnimBufBase", "start of the 24,400-byte picture / animation buffer (NewPtr once, InitAnimBuffer)");
        put(0x3A47AL, ptr, "gAnimBufNext", "next free byte of the picture buffer (AllocAnimBuffer bumps it)");
        put(0x376C6L, shortT, "gAnimBufAllocated", "1 once InitAnimBuffer has allocated gAnimBufBase");
        put(0x3B086L, longT, "gAnimBufFree", "bytes left in the picture buffer (0x5F50 after InitAnimBuffer; never checked)");
        for (long a : new long[]{0x1D3D0L, 0x27E3AL})
            setEOLComment(toAddr(a), "end of gScreenBits (gScreenBits + 14): start of a backwards 14-byte copy into port->portBits");

        sig(0x23F28L, "InitAnimBuffer", VoidDataType.dataType, "Resets the picture / animation buffer. On the first call (gAnimBufAllocated == 0) it allocates the "
            + "24,400-byte (0x5F50) buffer with NewPtr into gAnimBufBase; the result is not checked. Every call "
            + "then sets gAnimBufFree = 0x5F50 and gAnimBufNext = gAnimBufBase, which frees all earlier "
            + "AllocAnimBuffer / AllocBitmap blocks at once. Called by InitSystem at start-up (so the buffer is "
            + "allocated early) and by LoadAnimPicture before each picture is decoded.");
        sig(0x23F68L, "AllocAnimBuffer", ptr, "Bump allocator in the picture buffer: returns gAnimBufNext and advances it by size; gAnimBufFree -= "
            + "size. There is no overflow check and gAnimBufFree is never read, so blocks past the 24,400 bytes run"
            + " into whatever follows. Nothing is freed individually - InitAnimBuffer resets the whole buffer. Only"
            + " caller: AllocBitmap.", "size", size);
        sig(0x23F96L, "AllocBitmap", new PointerDataType(bitmap, 4, dtm), "Allocates a width x height 4-plane bitmap in the picture buffer: AllocAnimBuffer(14 + height * "
            + "rowBytes), rowBytes = ((width + 15) & ~15) / 2, then fills the 14-byte BitMap header (baseAddr = "
            + "header + 14, bounds 0,0,width,height) and returns it. The NULL check can only trigger on the first "
            + "block when InitAnimBuffer's NewPtr failed. Only caller: DecodePackBitsPlanarBitmap (scene "
            + "backgrounds and animation frames).", "width", shortT, "height", shortT);
    }

    void put(long addr, DataType t, String name, String comment) throws Exception {
        Address a = toAddr(addr);
        clearListing(a, a.add(t.getLength() - 1));
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setEOLComment(a, comment);
        println(getSymbolAt(a) + " / " + t.getName());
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
        f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
