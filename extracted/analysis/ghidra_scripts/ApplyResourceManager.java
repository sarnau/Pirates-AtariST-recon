// Resource Manager port: GetResource / LoadResource and their helpers (offsets checked in the listing).
// Types (already created by ApplyGameData.java; refined here):
//   ResMap.next -> ResMap *;  ResRefEntry.attributes -> ResAttributes (Mac bits); ResRefEntry.handle -> Handle.
//   ResAttributes: 0x40 sysHeap, 0x20 purgeable (-> HPurge), 0x10 locked (-> MoveHHi + HLock), 0x08 protected,
//                  0x04 preload, 0x02 changed. The data offset is the low 24 bits of the long at ref+4.
// Handle GetResource(ResType theType, short theID)  0x28990 - walks gResFileList (ResMap chain), each map's type list and
//   its refs; on a match returns LoadPreloadResource(ref, map), else NULL.
// Handle LoadPreloadResource(ResRefEntry *ref, ResMap *map)  0x28b36 - if ref->handle is NULL: reopen the file if
//   closed (fileRef -1), seek to header.dataOffset + offset24, read the 4-byte length, NewHandle, read the data, set
//   the resource bit (HSetRBit), purgeable / locked as the attributes say. Returns ref->handle (not only for preload).
// void LoadResource(Handle theResource)  0x28a0a - FindResRefByHandle; if the handle was purged (master pointer NULL)
//   re-reads it the same way into the existing handle (ReallocHandle).
// Both read only the low 16 bits of the length (MWC read() count is a 16-bit int): a resource of 64 KB or more would be
// read short. The largest resource in the game is 15,451 bytes.
// ResRefEntry *FindResRefByHandle(Handle h, ResMap **mapOut)  0x28c2c - the entry holding h (and its map), or NULL.
// void ReopenResFile(ResMap *map)  0x28528 - asks for the disk (fileIndex & 1), reopens it, map->fileRef = handle.
// void ReleaseResourceRef(ResRefEntry *ref)  0x28c06 - DisposeHandle(ref->handle), ref->handle = NULL.
// void MaybeMoveHHi(Handle h)  0x293f6 - moves an unlocked block up into free space (heap compaction helper).
// short OpenResFile(short fileIndex)  0x285c6 - 0 APIRATES.REZ, 1 BPIRATES.REZ (gResFileNames). The first call also runs the
//   copy protection (see disk_protection.md). Then: disk prompt, open, PurgeResources, read the 16-byte ResHeader, NewPtr(mapLength),
//   read the map (low 16 bits of the length), fill its header copy / fileRef / fileIndex, push it on gResFileList, and
//   LoadPreloadResource every resPreload entry - for file 0 it starts sound effect 4 (0.6 s tone) once if nothing plays,
//   reusing fileIndex as the "started" flag (-1) after map->fileIndex is stored. Returns 1, or 0 if open or NewPtr fails
//   (both callers ignore it).
// void ReleaseResource(Handle theResource)  0x28b06 - FindResRefByHandle; if found DisposeHandle and ref->handle = NULL
//   (a handle that is not a resource is left alone).
// void PurgeResources(void)  0x28ca2 - EmptyHandle on every loaded resource whose master pointer flags say unlocked (0x80
//   clear) and purgeable (0x40 set) - the Memory Manager handle flags set by HLock/HPurge, not ResAttributes. Leaves 0 in
//   D0; called by OpenResFile and the heap code before allocating.
// void CloseResFiles(void)  0x28982 - calls CloseResFileHandles.
// void CloseResFileHandles(void)  0x28580 - only when playing from floppies (gDriveMode 0x37816 < 2): close every open
//   resource file and set fileRef = -1, so it is reopened (with a disk prompt) by ReopenResFile when next needed.
//   gDriveMode: 0 one floppy drive, 1 two floppy drives, 2 hard disk (DetectDriveMode).
// void DetectDriveMode(void)  0x265e0 - nflops = peekw(0x4A6) (TOS _nflops), drive = Dgetdrv() (GEMDOS 0x19, 0 = A:);
//   drive > 1 -> gDriveMode = 2 (hard disk); else nflops == 2 -> 1 (two floppy drives); else unchanged (initial 0 = one
//   floppy drive). The decompiler cannot see the trap's D0 and shows an unconditional "gDriveMode = 2".
// short IsFloppyMode(void)  0x2661e - 1 if gDriveMode < 2, else 0.
// LoadFileSelector / SaveFileSelector (0x25a54 / 0x25d1e): if (Dgetdrv() != gDriveMode) Dsetdrv(gDriveMode) - in floppy
//   mode gDriveMode doubles as the save-disk drive (A: one floppy drive, B: two); decompiled as 'gDriveMode != 0x19'.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyResourceManager extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates"), mac = new CategoryPath("/MacTypes");
        Structure map = (Structure) dtm.getDataType(cat, "ResMap"), ref = (Structure) dtm.getDataType(cat, "ResRefEntry");
        DataType handle = dtm.getDataType(mac, "Handle"), restype = dtm.getDataType(mac, "ResType");
        if (map == null || ref == null || handle == null) throw new Exception("ResMap / ResRefEntry / Handle missing");
        DataType shortT = ShortDataType.dataType.clone(dtm);

        EnumDataType a = new EnumDataType(cat, "ResAttributes", 1);
        a.add("resNone", 0x00);
        a.add("resChanged", 0x02);
        a.add("resPreload", 0x04, "read when the file is opened");
        a.add("resProtected", 0x08);
        a.add("resLocked", 0x10, "MoveHHi + HLock after loading");
        a.add("resPurgeable", 0x20, "HPurge after loading");
        a.add("resSysHeap", 0x40);
        a.setDescription("Resource attribute bits (as on the Macintosh), ResRefEntry.attributes");
        DataType attr = dtm.addDataType(a, DataTypeConflictHandler.REPLACE_HANDLER);

        for (DataTypeComponent c : map.getComponents())
            if ("next".equals(c.getFieldName()))
                map.replaceAtOffset(c.getOffset(), new PointerDataType(map, 4, dtm), 4, "next", "next open resource file (NULL = end)");
        for (DataTypeComponent c : ref.getComponents()) {
            if ("attributes".equals(c.getFieldName()))
                ref.replaceAtOffset(c.getOffset(), attr, 1, "attributes", "ResAttributes; the long at +4 & 0xFFFFFF is the data offset");
            if ("handle".equals(c.getFieldName()))
                ref.replaceAtOffset(c.getOffset(), handle, 4, "handle", "the resource's handle once loaded (NULL = not loaded)");
        }
        DataType mapp = new PointerDataType(map, 4, dtm), refp = new PointerDataType(ref, 4, dtm);

        sig(0x28990L, "GetResource", handle, "Looks theType/theID up in every open resource file (gResFileList, newest first) and "
            + "returns its handle via LoadPreloadResource (loading it if needed); NULL if there is no such resource.",
            "theType", restype, "theID", shortT);
        sig(0x28B36L, "LoadPreloadResource", handle, "Returns ref->handle, reading the resource first if it is not loaded: reopens the "
            + "file if closed, seeks to header.dataOffset + the 24-bit offset, reads the 4-byte length, NewHandle, reads the data "
            + "(only the low 16 bits of the length), HSetRBit, then HPurge / MoveHHi + HLock per the attributes. Used by "
            + "GetResource for every resource, not only preloaded ones.", "ref", refp, "map", mapp);
        sig(0x28A0AL, "LoadResource", VoidDataType.dataType, "Re-reads a purged resource into its existing handle (ReallocHandle), "
            + "the same way LoadPreloadResource reads it; does nothing if the handle still holds data or is not a resource.",
            "theResource", handle);
        sig(0x28C2CL, "FindResRefByHandle", refp, "Searches every open resource file's references for the one holding h; stores its "
            + "map in *mapOut if mapOut is not NULL. Returns the entry, or NULL.", "h", handle, "mapOut", new PointerDataType(mapp, 4, dtm));
        sig(0x28528L, "ReopenResFile", VoidDataType.dataType, "Re-opens a closed resource file after a disk swap: asks for disk "
            + "A or B (map->fileIndex & 1, OpenResFileWithDiskPrompt), opens gResFileNames[...] and stores the GEMDOS handle in "
            + "map->fileRef (-1 if it fails). Callers ignore any result.", "map", mapp);
        Function orf = getFunctionAt(toAddr(0x285C6L));
        String keep = orf == null ? null : orf.getComment();   // the long protection comment stays
        if (keep != null) keep = keep.replace("int OpenResFile(int fileIndex):", "short OpenResFile(short fileIndex):");
        sig(0x285C6L, "OpenResFile", shortT, keep != null ? keep : "Opens resource file fileIndex", "fileIndex", shortT);
        sig(0x28B06L, "ReleaseResource", VoidDataType.dataType, "Finds the resource entry holding theResource; if there is one, "
            + "disposes the handle and clears ref->handle so the next GetResource reads it again. Non-resource handles are left "
            + "alone.", "theResource", handle);
        sig(0x28CA2L, "PurgeResources", VoidDataType.dataType, "Empties (EmptyHandle) every loaded resource handle that is "
            + "unlocked and purgeable according to its master pointer flags (0x80 locked clear, 0x40 purgeable set - the handle "
            + "flags HLock/HPurge set, not ResAttributes). Leaves 0 in D0; callers ignore it.");
        sig(0x28982L, "CloseResFiles", VoidDataType.dataType, "Closes the resource files when playing from floppies: CloseResFileHandles.");
        sig(0x28580L, "CloseResFileHandles", VoidDataType.dataType, "If gDriveMode < 2 (floppies): close every open resource file "
            + "and set its fileRef to -1; ReopenResFile reopens it (with a disk prompt) when a resource is next loaded. On a "
            + "hard disk the files stay open.");
        ghidra.program.model.address.Address dm = toAddr(0x37816L);
        clearListing(dm, dm.add(1));
        createData(dm, shortT);
        ghidra.program.model.symbol.Symbol ds = getSymbolAt(dm);
        if (ds != null && ds.getSource() != SourceType.DEFAULT) ds.setName("gDriveMode", SourceType.USER_DEFINED);
        else createLabel(dm, "gDriveMode", true, SourceType.USER_DEFINED);
        setEOLComment(dm, "DetectDriveMode: 0 one floppy drive, 1 two floppy drives, 2 hard disk; < 2 = floppy mode");
        sig(0x265E0L, "DetectDriveMode", VoidDataType.dataType, "Sets gDriveMode at startup: nflops = peekw(0x4A6) (TOS _nflops), "
            + "drive = Dgetdrv() (GEMDOS 0x19, 0 = A:, 1 = B:, 2 = C: ...). drive > 1 -> 2 (started from a hard disk); else "
            + "nflops == 2 -> 1 (two floppy drives); otherwise gDriveMode keeps its initial 0 (one floppy drive). The decompiled "
            + "C shows an unconditional gDriveMode = 2 because Ghidra cannot see the GEMDOS result in D0 - see the listing.");
        sig(0x2661EL, "IsFloppyMode", shortT, "Returns 1 when playing from floppies (gDriveMode < 2), else 0.");
        setPreComment(toAddr(0x265E4L), "nflops = peekw(0x4A6): TOS system variable _nflops, number of floppy drives");
        setPreComment(toAddr(0x265F6L), "Dgetdrv() (GEMDOS 0x19): current drive in D0, 0 = A:, 1 = B:, 2 = C: ...");
        setPreComment(toAddr(0x265FEL), "drive > 1 -> gDriveMode = 2 (hard disk); else nflops == 2 -> 1; else gDriveMode is left at 0");
        for (long a : new long[]{0x25A54L, 0x25D1EL})   // LoadFileSelector, SaveFileSelector
            setPreComment(toAddr(a), "if (Dgetdrv() != gDriveMode) Dsetdrv(gDriveMode): in floppy mode the save disk is drive "
                + "gDriveMode (A: with one floppy drive, B: with two). The decompiler shows 'gDriveMode != 0x19' because it "
                + "assumes trap #1 leaves the function number 25 in D0.");
        sig(0x28C06L, "ReleaseResourceRef", VoidDataType.dataType, "Disposes ref->handle (if any) and clears it.", "ref", refp);
        sig(0x293F6L, "MaybeMoveHHi", VoidDataType.dataType, "Moves an unlocked handle's block up into free space higher in the heap "
            + "(compaction helper, used before HLock for locked resources).", "h", handle);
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
