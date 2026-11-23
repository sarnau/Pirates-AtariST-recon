// Applies the runtime decryption of OpenResFile (PIRATES.DAT, base 0x10000) to the
// Ghidra database so the function disassembles and decompiles as it runs in RAM.
// The stored (encrypted) value of each word is kept in a comment. Idempotent.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.SourceType;

public class DecryptOpenResFile extends GhidraScript {
    static final int KEY = 0x3E0F;      // disk-check result with the original key disk
    static final int SELFPATCH = 0xB083; // CRC16(0x1f37a, 275 words, 0xFFFF, 0x8005)

    Memory mem;
    int changed = 0;

    void patch(long a, int delta, String why) throws Exception {
        Address ad = toAddr(a);
        String tag = "decrypted: stored ";
        String old = getEOLComment(ad);
        if (old != null && old.contains(tag)) return;              // already applied
        int stored = mem.getShort(ad) & 0xffff;
        int plain = (stored + delta) & 0xffff;
        mem.setShort(ad, (short) plain);
        String c = String.format("%s%04X, %s", tag, stored, why);
        setEOLComment(ad, old == null ? c : old + " | " + c);
        changed++;
    }

    @Override public void run() throws Exception {
        mem = currentProgram.getMemory();
        Address f0 = toAddr(0x285c6), f1 = toAddr(0x2896d);
        clearListing(f0, f1);

        patch(0x28682, SELFPATCH, "+0xB083 code CRC (0x28670)");
        patch(0x28836, -KEY, "-key (0x2872c)");
        for (long a = 0x28876; a <= 0x2887e; a += 2) patch(a, KEY, "+key (0x2875c)");
        patch(0x288bc, -KEY, "-key (0x28746)");
        for (long a = 0x288d6; a <= 0x288f6; a += 2) patch(a, -KEY, "-key (0x28772)");

        disassemble(f0);
        disassemble(toAddr(0x28682));
        disassemble(toAddr(0x2869c));
        disassemble(toAddr(0x286d8));
        disassemble(toAddr(0x286e8));
        disassemble(toAddr(0x28786));
        disassemble(toAddr(0x287a6));
        disassemble(toAddr(0x28810));

        Function f = getFunctionAt(f0);
        if (f != null) removeFunction(f);
        Function d = getFunctionAt(toAddr(0x286e8));
        if (d != null) removeFunction(d);
        Function w = getFunctionAt(toAddr(0x287a6));
        if (w != null) removeFunction(w);

        CreateFunctionCmd cmd = new CreateFunctionCmd("OpenResFile", f0, null, SourceType.USER_DEFINED);
        cmd.applyTo(currentProgram, monitor);
        CreateFunctionCmd cmd2 = new CreateFunctionCmd("DecryptOpenResFile", toAddr(0x286e8), null, SourceType.USER_DEFINED);
        cmd2.applyTo(currentProgram, monitor);
        createLabel(toAddr(0x287a6), "AfterDiskCheck_WipeProtection", true);

        f = getFunctionAt(f0);
        println("patched " + changed + " words; OpenResFile body " +
                (f == null ? "NOT CREATED" : f.getBody().getMinAddress() + "-" + f.getBody().getMaxAddress()));
    }
}
