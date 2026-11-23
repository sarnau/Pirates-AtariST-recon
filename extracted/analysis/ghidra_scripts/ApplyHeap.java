// Batch 3: the Mac-style memory manager (heap block level). Handle-level calls (NewHandle, NewPtr, DisposeHandle,
// SetHandleSize, MoreMasters, ...) were typed earlier.
//   gHeap (0x38004): the Malloc'd heap. gHeap[0] = address of the heap end, the first block starts at gHeap + 4.
//   HeapBlock (8-byte header before the data): sizeFlags = flags << 24 | size (header included); flags 0 free,
//     0x80 handle block (relocatable), 0x40 pointer block (NewPtr), low nibble = padding bytes; master = the owning
//     master pointer (handle blocks). Master pointers carry Mac-style flags in their high byte: 0x80 locked,
//     0x40 purgeable.
//   gFreeMasters (0x3800C): free master-pointer list (MoreMasters adds 63 at a time).
//   gMemSizeClass (0x3D796): 0 < 512 KB free, 1 < 1 MB, 2 otherwise (InitMemoryManager).
//   MergeFreeBlocks(b): b absorbs the free blocks after it; returns its new size.
//   FindFreeBlock(size): first fit for size + 8 (+1 to even), splits off the rest if >= 12 bytes, else pads; NULL.
//   FreeBlock(b): flags 0 + merge.  NewMasterPointer(): from gFreeMasters (MoreMasters when empty).
//   AllocHeapBlock(size, master): FindFreeBlock, else CompactHeap / PurgeHeap + CompactHeap and retry; marks 0x80,
//     stores master, returns the data pointer (header + 8) or NULL.
//   ResizeHeapBlock(b, size): in place (growing into a following free block) or AllocHeapBlock + BlockMove + FreeBlock;
//     returns the data pointer or NULL.
//   CompactHeap(needed): slides unlocked handle blocks down over free space (fixing their master pointers) until a free
//     block of needed bytes exists; returns the largest free block size - 8.
//   PurgeHeap(needed): empties unlocked purgeable handles (master = NULL) until enough is free.
//   MaxMem(needed): CompactHeap, and PurgeHeap + CompactHeap if that is not enough (or needed == 0). Returns needed when
//     the first compaction sufficed, else the size after purging - not Apple's "largest block" in the first case.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyHeap extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType lg = LongDataType.dataType, ul = UnsignedLongDataType.dataType, v = VoidDataType.dataType;
        DataType handle = findType("Handle"), ptr = findType("Ptr");
        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "HeapBlock", 0, dtm);
        s.setPackingEnabled(false);
        s.add(ul, 4, "sizeFlags", "flags << 24 | size incl. header; flags 0 free, 0x80 handle, 0x40 pointer, low nibble padding");
        s.add(handle, 4, "master", "owning master pointer (handle blocks)");
        s.setDescription("Heap block header (8 bytes before the data) - ApplyHeap.java");
        DataType hb = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        DataType hbP = new PointerDataType(hb, 4, dtm);

        sig("MergeFreeBlocks", lg, "b absorbs the free blocks that follow it; returns its new size.", "b", hbP);
        sig("FindFreeBlock", hbP, "First fit for size + 8 (+1 to even); splits off the rest when >= 12 bytes, else pads. NULL if none.",
            "size", lg);
        sig("FreeBlock", v, "Marks b free and merges it with the following free blocks.", "b", hbP);
        sig("NewMasterPointer", handle, "Takes a master pointer from gFreeMasters (MoreMasters when it is empty); NULL if none.");
        sig("AllocHeapBlock", ptr, "FindFreeBlock, else CompactHeap (and PurgeHeap + CompactHeap) and retry; marks the block 0x80,\n"
            + "stores master; returns the data pointer (header + 8) or NULL.", "size", lg, "master", handle);
        sig("ResizeHeapBlock", ptr, "Grows / shrinks b in place (using a following free block) or moves it (AllocHeapBlock,\n"
            + "BlockMove, FreeBlock); returns the data pointer or NULL.", "b", hbP, "size", lg);
        sig("CompactHeap", lg, "Slides unlocked handle blocks down over free space (updating master pointers) until a free block\n"
            + "of needed bytes exists; returns the largest free block size - 8.", "needed", lg);
        sig("PurgeHeap", v, "Empties unlocked purgeable handles (master pointer = NULL, block freed) until needed bytes are free.",
            "needed", lg);
        sig("MaxMem", lg, "CompactHeap(needed); if that is not enough (or needed == 0) PurgeHeap + CompactHeap. Returns needed when\n"
            + "the first compaction sufficed, else the size after purging.", "needed", lg);

        global(0x38004L, "gHeap", new PointerDataType(ul, 4, dtm), "Malloc'd heap: [0] = heap end, blocks from +4");
        global(0x3800CL, "gFreeMasters", handle, "free master-pointer list (linked through the master pointers)");
        Data d = getDataAt(toAddr(0x3D796L));
        DataType mt = d != null && d.getLength() == 1 ? ByteDataType.dataType : ShortDataType.dataType;
        global(0x3D796L, "gMemSizeClass", mt, "0: < 512 KB free, 1: < 1 MB, 2: more (InitMemoryManager)");
        println("ok");
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    void sig(String name, DataType ret, String comment, Object... ps) throws Exception {
        java.util.List<Function> l = getGlobalFunctions(name);
        if (l.size() != 1) throw new Exception(name);
        Function f = l.get(0);
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        f.setComment(comment);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void global(long at, String name, DataType t, String comment) throws Exception {
        Address a = toAddr(at);
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setEOLComment(a, comment);
    }
}
