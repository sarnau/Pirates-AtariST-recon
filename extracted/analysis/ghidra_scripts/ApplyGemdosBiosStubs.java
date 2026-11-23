// GEMDOS (trap #1) and BIOS (trap #13) stubs, the same way as ApplyXbiosStubs.java: the m68k trap pcode leaves D0
// unchanged, so results were lost (FileExists "return 0", "!= 0x19" after Dgetdrv, InitSystem's Setexc shown as
// "DAT = 5"). Fake uninitialized blocks hold one stub per function number:
//   GEMDOS at 0xF00100 + 4 * fn, BIOS at 0xF00300 + 4 * fn  (XBIOS stays at 0xF00000).
// Each trap site gets a primary CALLOTHER_OVERRIDE_CALL reference to its stub. The function number is the word pushed
// right before the trap (`move.w #n,-(SP)` or `moveq #n,Dx` + `move.w Dx,-(SP)`). Stub arguments use custom storage
// from Stack[0x2] (the function-number word is at Stack[0x0]; an override call has no return address) and purge -4
// so the caller's stack tracking stays right. Pterm is marked no-return. All results are longs (GEMDOS returns D0.l;
// callers compare all 32 bits).
// Not overridden: 0x28698 (inside the zeroed disk-protection code in OpenResFile, no function number).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.mem.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;

public class ApplyGemdosBiosStubs extends GhidraScript {
    DataTypeManager dtm;
    java.util.Map<Long, Address> gemdos = new java.util.HashMap<>(), bios = new java.util.HashMap<>();

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        block("GEMDOS", 0xF00100L, 0x200);
        block("BIOS", 0xF00300L, 0x40);
        DataType sh = ShortDataType.dataType, lg = LongDataType.dataType, v = VoidDataType.dataType;
        DataType cp = new PointerDataType(CharDataType.dataType, 4, dtm), vp = new PointerDataType(v, 4, dtm);

        g(0x08, "Cnecin", lg, false, "GEMDOS 0x08: read a key without echo (scan code << 16 | ASCII)");
        g(0x0A, "Cconrs", lg, false, "GEMDOS 0x0A: read an edited line into buf", "buf", cp);
        g(0x0B, "Cconis", lg, false, "GEMDOS 0x0B: -1 if a key is waiting, else 0");
        g(0x0E, "Dsetdrv", lg, false, "GEMDOS 0x0E: set the current drive; returns the drive bit map", "drive", sh);
        g(0x19, "Dgetdrv", lg, false, "GEMDOS 0x19: current drive (0 = A:)");
        DataType dtaT = dtm.getDataType(new CategoryPath("/Pirates"), "DTA");   // ApplyDTA.java defines it
        g(0x1A, "Fsetdta", v, false, "GEMDOS 0x1A: set the disk transfer address for Fsfirst / Fsnext", "dta",
            dtaT == null ? vp : new PointerDataType(dtaT, 4, dtm));
        g(0x20, "Super", lg, false, "GEMDOS 0x20: switch to supervisor mode (stack = 0: use the user stack) / back", "stack", vp);
        g(0x3C, "Fcreate", lg, false, "GEMDOS 0x3C: create a file; handle or negative error", "name", cp, "attr", sh);
        g(0x3D, "Fopen", lg, false, "GEMDOS 0x3D: open a file (mode 0 read, 1 write, 2 both); handle or error", "name", cp, "mode", sh);
        g(0x3E, "Fclose", lg, false, "GEMDOS 0x3E: close a file", "handle", sh);
        g(0x3F, "Fread", lg, false, "GEMDOS 0x3F: read count bytes; bytes read or error", "handle", sh, "count", lg, "buf", vp);
        g(0x40, "Fwrite", lg, false, "GEMDOS 0x40: write count bytes; bytes written or error", "handle", sh, "count", lg, "buf", vp);
        g(0x41, "Fdelete", lg, false, "GEMDOS 0x41: delete a file", "name", cp);
        g(0x42, "Fseek", lg, false, "GEMDOS 0x42: seek (mode 0 start, 1 current, 2 end); new position", "offset", lg, "handle", sh, "mode", sh);
        g(0x45, "Fdup", lg, false, "GEMDOS 0x45: duplicate a standard handle", "handle", sh);
        g(0x46, "Fforce", lg, false, "GEMDOS 0x46: redirect standard handle std to handle", "std", sh, "handle", sh);
        g(0x47, "Dgetpath", lg, false, "GEMDOS 0x47: current directory of drive (0 = current) into buf", "buf", cp, "drive", sh);
        g(0x48, "Malloc", vp, false, "GEMDOS 0x48: allocate size bytes (-1: largest free block)", "size", lg);
        g(0x49, "Mfree", lg, false, "GEMDOS 0x49: free a Malloc block", "block", vp);
        g(0x4A, "Mshrink", lg, false, "GEMDOS 0x4A: shrink a block (first word 0)", "zero", sh, "block", vp, "size", lg);
        g(0x4C, "Pterm", v, true, "GEMDOS 0x4C: terminate with code (does not return)", "code", sh);
        g(0x4E, "Fsfirst", lg, false, "GEMDOS 0x4E: first file matching spec into the DTA; 0 or error", "spec", cp, "attr", sh);
        g(0x4F, "Fsnext", lg, false, "GEMDOS 0x4F: next matching file; 0 or error");
        b(0x03, "Bconout", lg, "BIOS 3: write character c to device dev (2 = console)", "dev", sh, "c", sh);
        b(0x05, "Setexc", vp, "BIOS 5: set exception vector vec (0x101 etv_critic ...) to handler, -1 only reads; returns the old one",
            "vec", sh, "handler", vp);

        int n = 0, skipped = 0;
        InstructionIterator it = currentProgram.getListing().getInstructions(true);
        while (it.hasNext()) {
            Instruction i = it.next();
            if (!i.getMnemonicString().equalsIgnoreCase("trap")) continue;
            long tv = ((Scalar) i.getOpObjects(0)[0]).getValue();
            if (tv != 1 && tv != 13) continue;
            long fn = functionNumber(i);
            java.util.Map<Long, Address> m = tv == 1 ? gemdos : bios;
            if (fn < 0 || !m.containsKey(fn)) { println("skipped trap #" + tv + " at " + i.getAddress() + " fn " + fn); skipped++; continue; }
            override(i.getAddress(), m.get(fn));
            n++;
        }
        println(n + " GEMDOS/BIOS calls overridden, " + skipped + " skipped");
    }

    long functionNumber(Instruction trap) {
        Instruction p = trap.getPrevious();
        if (p == null) return -1;
        String s = p.toString();
        if (s.startsWith("move.w #")) return Long.decode(s.substring(8, s.indexOf(',')));
        java.util.regex.Matcher m = java.util.regex.Pattern.compile("^move\\.w (D[0-7])w,-\\(SP\\)$").matcher(s);
        if (m.find()) {
            String reg = m.group(1);
            Instruction q = p.getPrevious();
            for (int k = 0; q != null && k < 3; k++, q = q.getPrevious()) {
                String t = q.toString();
                if (t.startsWith("moveq ") && t.endsWith("," + reg)) return Long.decode(t.substring(6, t.indexOf(',')));
            }
        }
        return -1;
    }

    void block(String name, long at, int len) throws Exception {
        Memory mem = currentProgram.getMemory();
        if (mem.getBlock(toAddr(at)) == null) {
            MemoryBlock b = mem.createUninitializedBlock(name, toAddr(at), len, false);
            b.setRead(true); b.setExecute(true); b.setWrite(false);
            b.setComment("Fake block for " + name + " trap stubs (ApplyGemdosBiosStubs.java); not ST memory");
        }
    }

    void g(long fn, String name, DataType ret, boolean noReturn, String comment, Object... ps) throws Exception {
        Address a = toAddr(0xF00100L + 4 * fn);
        stub(a, name, ret, comment, ps).setNoReturn(noReturn);
        gemdos.put(fn, a);
    }

    void b(long fn, String name, DataType ret, String comment, Object... ps) throws Exception {
        Address a = toAddr(0xF00300L + 4 * fn);
        stub(a, name, ret, comment, ps);
        bios.put(fn, a);
    }

    Function stub(Address a, String name, DataType ret, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(a);
        if (f == null) f = currentProgram.getFunctionManager().createFunction(name, a, new AddressSet(a), SourceType.USER_DEFINED);
        if (!f.getName().equals(name)) f.setName(name, SourceType.USER_DEFINED);
        Parameter[] ps = new Parameter[params.length / 2];
        int off = 2;
        for (int i = 0; i < ps.length; i++) {
            DataType t = (DataType) params[2 * i + 1];
            ps[i] = new ParameterImpl((String) params[2 * i], t, off, currentProgram);
            off += t.getLength();
        }
        Register d0 = currentProgram.getRegister("D0");
        ReturnParameterImpl rp = ret instanceof VoidDataType
            ? new ReturnParameterImpl(VoidDataType.dataType, currentProgram)
            : new ReturnParameterImpl(ret, new VariableStorage(currentProgram, d0.getAddress().add(4 - ret.getLength()), ret.getLength()), currentProgram);
        f.updateFunction("__stdcall", rp, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, ps);
        f.setStackPurgeSize(-4);
        f.setComment(comment + " (stub for the decompiler)");
        return f;
    }

    void override(Address trap, Address target) throws Exception {
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (Reference r : rm.getReferencesFrom(trap))
            if (r.getReferenceType() == RefType.CALLOTHER_OVERRIDE_CALL) rm.delete(r);
        Reference r = rm.addMemoryReference(trap, target, RefType.CALLOTHER_OVERRIDE_CALL, SourceType.USER_DEFINED, -1);
        rm.setPrimary(r, true);
    }
}
