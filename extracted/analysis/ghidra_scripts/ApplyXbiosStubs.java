// XBIOS stub functions so the decompiler treats a trap #14 as a call that returns D0.
// The m68k SLEIGH model's trap pcode (__m68k_trap) leaves D0 unchanged, so code like
//   moveq #-1,d0 ... trap #14 (Keytbl) ... movea.l d0,a0 ; move.l (a0)+,...
// is constant-folded to reads at 0xFFFFFFFF and InstallKeyboardHandler failed to decompile ("memory range beyond end of
// address space"). Fix: an uninitialized block XBIOS at 0xF00000 (outside the program, not real ST memory) holds stub
// functions; each trap gets a primary CALLOTHER_OVERRIDE_CALL reference to its stub. (An override to an EXTERNAL
// function is ignored by the decompiler, so the stubs have to be in memory.)
//   Stack layout at a trap: opcode word at SP+0, arguments after it. An override call has no return address, so the
//   opcode is Stack[0x0] and the arguments start at Stack[0x2]; the stubs use custom storage from Stack[0x2] so the
//   opcode is not shown. (Stack[0x6] - as for a jsr - picks up the caller's locals instead.)
//   The stubs have stack purge -4: the decompiler otherwise assumes the 'call' pops a 4-byte return address and loses
//   track of the caller's stack (later calls lose their arguments).
//   The trap at 0x2E640 is in the digital-sample start code (entries 0x2E5AE..0x2E5FC), which is not a function yet.
//   0xF00000 KEYTAB *Keytbl(void)           XBIOS 16 (the call passes -1, -1, -1: query only)
//   0xF00004 void *Physbase(void)            XBIOS 2
//   0xF00008 void Setpalette(short *palette) XBIOS 6
//   0xF0000C short Setcolor(short colorNum, short color)  XBIOS 7, returns the old colour (color -1: query)
//   0xF00010 short Floprd(void *buf, long filler, short dev, short sector, short track, short side, short count)  XBIOS 8
//   0xF00014 long Random(void)               XBIOS 17 (24-bit pseudo-random number)
//   0xF00018 KBDVECS *Kbdvbase(void)         XBIOS 34
//   0xF0001C long Supexec(void *func)        XBIOS 38 (runs func in supervisor mode)
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.lang.Register;

public class ApplyXbiosStubs extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        Memory mem = currentProgram.getMemory();
        Address base = toAddr(0xF00000L);
        MemoryBlock b = mem.getBlock(base);
        if (b == null) {
            b = mem.createUninitializedBlock("XBIOS", base, 0x40, false);
            b.setRead(true); b.setExecute(true); b.setWrite(false);
            b.setComment("Fake block for XBIOS trap stubs (ApplyXbiosStubs.java); not ST memory");
        }

        StructureDataType k = new StructureDataType(new CategoryPath("/Pirates"), "KEYTAB", 0, dtm);
        k.setPackingEnabled(false);
        DataType cp = new PointerDataType(CharDataType.dataType, 4, dtm);
        k.add(cp, 4, "unshift", "scan code -> ASCII");
        k.add(cp, 4, "shift", null);
        k.add(cp, 4, "capslock", null);
        k.setDescription("TOS key translation tables returned by Keytbl() (XBIOS 16)");
        DataType kt = dtm.addDataType(k, DataTypeConflictHandler.REPLACE_HANDLER);

        DataType shortT = ShortDataType.dataType, longT = LongDataType.dataType, voidP = new PointerDataType(VoidDataType.dataType, 4, dtm);
        DataType kbdvecsP = new PointerDataType(dtm.getDataType(new CategoryPath("/Pirates"), "KBDVECS"), 4, dtm);
        Function f = stub(base, "Keytbl", new PointerDataType(kt, 4, dtm),
            "XBIOS 16 Keytbl(unshift, shift, capslock): stub for the decompiler; returns the KEYTAB in D0.");
        stub(base.add(4), "Physbase", voidP, "XBIOS 2 Physbase(): physical screen address (stub).");
        stub(base.add(8), "Setpalette", VoidDataType.dataType, "XBIOS 6 Setpalette(palette): 16 colour words (stub).",
            "palette", new PointerDataType(shortT, 4, dtm));
        stub(base.add(12), "Setcolor", shortT, "XBIOS 7 Setcolor(colorNum, color): sets one colour, returns the old one; "
            + "color -1 only reads it (stub).", "colorNum", shortT, "color", shortT);
        stub(base.add(16), "Floprd", shortT, "XBIOS 8 Floprd: reads count sectors from a floppy track into buf; 0 or an "
            + "error code (stub).", "buf", voidP, "filler", longT, "dev", shortT, "sector", shortT, "track", shortT,
            "side", shortT, "count", shortT);
        stub(base.add(20), "Random", longT, "XBIOS 17 Random(): 24-bit pseudo-random number (stub).");
        stub(base.add(24), "Kbdvbase", kbdvecsP, "XBIOS 34 Kbdvbase(): the KBDVECS table (stub).");
        stub(base.add(28), "Supexec", longT, "XBIOS 38 Supexec(func): calls func in supervisor mode (stub).", "func", voidP);

        long[][] sites = {
            {16, 0x2F25AL},
            {2, 0x1D3A2L},
            {6, 0x13B3CL, 0x147CEL, 0x19C32L, 0x1D508L, 0x1D614L, 0x1D7A4L},
            {7, 0x114ACL, 0x15368L, 0x1BEECL, 0x1CF9AL, 0x1CFAAL, 0x1D4BCL, 0x1D4EAL, 0x1DD62L, 0x1E622L, 0x1E974L,
                0x21216L, 0x2124CL, 0x21960L, 0x23B06L, 0x242DEL},
            {8, 0x1F4B8L},
            {17, 0x19304L, 0x193A4L, 0x193E8L, 0x218E6L, 0x2C8F4L},
            {34, 0x2E4DCL, 0x2F848L},
            {38, 0x1F596L, 0x2CBF0L, 0x2CC7AL, 0x2CC9CL, 0x2CD08L, 0x2CD16L, 0x2E4D4L, 0x2E504L, 0x2E640L, 0x2F8DCL, 0x2F914L}};
        java.util.Map<Long, Address> stubFor = new java.util.HashMap<>();
        stubFor.put(16L, base); stubFor.put(2L, base.add(4)); stubFor.put(6L, base.add(8)); stubFor.put(7L, base.add(12));
        stubFor.put(8L, base.add(16)); stubFor.put(17L, base.add(20)); stubFor.put(34L, base.add(24)); stubFor.put(38L, base.add(28));
        int n = 0;
        for (long[] s : sites)
            for (int i = 1; i < s.length; i++) {
                Instruction ins = getInstructionAt(toAddr(s[i]));
                if (ins == null || !ins.getMnemonicString().equalsIgnoreCase("trap")) throw new Exception("no trap at " + Long.toHexString(s[i]));
                override(s[i], stubFor.get(s[0]));
                n++;
            }
        println(n + " trap #14 calls overridden");
        // the constant-folded D0 had also left a bogus READ reference to address 7 at 0x2F26E, and the purge was unknown
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (Reference r : rm.getReferencesFrom(toAddr(0x2F26EL)))
            if (r.getToAddress().getOffset() == 7) rm.delete(r);
        getFunctionAt(toAddr(0x2F222L)).setStackPurgeSize(0);

        // clean up an earlier attempt with an external XBIOS::Keytbl (the decompiler ignores external overrides)
        ExternalManager em = currentProgram.getExternalManager();
        ExternalLocation loc = em.getUniqueExternalLocation("XBIOS", "Keytbl");
        if (loc != null && currentProgram.getReferenceManager().getReferenceCountTo(loc.getExternalSpaceAddress()) == 0) {
            loc.getSymbol().delete();
            if (!em.getExternalLocations("XBIOS").hasNext()) em.removeExternalLibrary("XBIOS");
        }
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    Function stub(Address a, String name, DataType ret, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(a);
        if (f == null) f = currentProgram.getFunctionManager().createFunction(name, a, new AddressSet(a), SourceType.USER_DEFINED);
        if (!f.getName().equals(name)) f.setName(name, SourceType.USER_DEFINED);
        Parameter[] ps = new Parameter[params.length / 2];
        int off = 2;                                        // opcode word at Stack[0x0]: no return address for an override
        for (int i = 0; i < ps.length; i++) {
            DataType t = (DataType) params[2 * i + 1];
            ps[i] = new ParameterImpl((String) params[2 * i], t, off, currentProgram);
            off += t.getLength();
        }
        Register d0 = currentProgram.getRegister("D0");
        ReturnParameterImpl rp = ret.getLength() == 0 || ret instanceof VoidDataType
            ? new ReturnParameterImpl(VoidDataType.dataType, currentProgram)
            : new ReturnParameterImpl(ret, new VariableStorage(currentProgram, d0.getAddress().add(4 - ret.getLength()), ret.getLength()), currentProgram);
        f.updateFunction("__stdcall", rp, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, ps);
        f.setStackPurgeSize(-4);                           // no return address to pop: extrapop 0
        f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
        return f;
    }

    void override(long at, Address target) throws Exception {
        Address trap = toAddr(at);
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (Reference r : rm.getReferencesFrom(trap))
            if (r.getReferenceType() == RefType.CALLOTHER_OVERRIDE_CALL) rm.delete(r);
        Reference r = rm.addMemoryReference(trap, target, RefType.CALLOTHER_OVERRIDE_CALL, SourceType.USER_DEFINED, -1);
        rm.setPrimary(r, true);
        println("trap " + trap + " -> " + target);
    }
}
