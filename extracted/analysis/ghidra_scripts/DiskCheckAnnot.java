// Annotates the Pirates! track-79 disk check in PIRATES.DAT (base 0x10000).
// Run with PIRATES.DAT as the active program.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class DiskCheckAnnot extends GhidraScript {
    private Address a(long off) { return toAddr(off); }

    private void fn(long off, String name, String plate) throws Exception {
        Address ad = a(off);
        Function f = getFunctionAt(ad);
        if (f == null) {
            disassemble(ad);
            f = createFunction(ad, name);
        }
        if (f != null) f.setName(name, SourceType.USER_DEFINED);
        else createLabel(ad, name, true);
        if (plate != null) setPlateComment(ad, plate);
    }

    private void lbl(long off, String name, String eol) throws Exception {
        createLabel(a(off), name, true);
        if (eol != null) setEOLComment(a(off), eol);
    }

    private void pre(long off, String c) { setPreComment(a(off), c); }

    @Override
    public void run() throws Exception {
        fn(0x1f360, "CRC16_Args",
            "CRC16_Args(ptr, nWords, init, poly): stack wrapper around CRC16_Words (0x1f51a).");
        fn(0x1f37a, "DiskProtectionCheck",
            "Key-disk check on track 79, side 0, drive A.\n"
          + "1. Malloc 0x1200; write 'HLS ' into the last long of each of 9 sector slots.\n"
          + "2. Floprd sectors 1-9. Fails (-16) if any sector holds $A1A1 + $FE/$FB (raw address\n"
          + "   marks) or a slot still ends in 'HLS ' (sector not read).\n"
          + "3. Floprd sector 247 -> buf+0, 245 -> buf+0x400, 246 -> buf+0x600; each must be OK or\n"
          + "   E_CRC (-4). 247 is a sector-in-sector holding sector 9's ID and data; 246 wraps past\n"
          + "   the index hole. Both read with CRC errors on the original.\n"
          + "4. Copy sector 9 to buf+0x200. key = CRC16(1f37a..1f59f, init=trace.hi, poly=trace.lo),\n"
          + "   result = CRC16(buf, 841 words, init=trace.lo, poly=key). 0x3E0F with the original disk\n"
          + "   and the loader's trace vector 's! S'.\n"
          + "Returns the result to (return address + 16), so 16 bytes after the call are a decoy.");
        lbl(0x1f46e, "diskcheck_extra_sectors", "{offset, sector}: {0,247} {0x400,245} {0x600,246}");
        fn(0x1f47a, "SaveTraceVector", "Supervisor: copy vector $24 into saved_trace_vector (code area).");
        fn(0x1f48c, "FillSectorSentinels", "Write 'HLS ' at buf+0x1fc+n*0x200, n=0..8.");
        fn(0x1f4a2, "Floprd_Track79", "Floprd(A0, 0, dev=D4, sect=D2, track=79, side=0, count=D3); flags from D0.");
        lbl(0x1f59e, "protect_code_words", "275 = words CRCed from 0x1f37a (0x1f37a..0x1f59f)");
        lbl(0x1f5a4, "saved_trace_vector", "written at runtime by SaveTraceVector");

        pre(0x19b06, "Tamper check: CRC16(0x1f37a, 267 words, init 0x1234, poly 0x4321) must be 0xC613, else Pterm(2).");
        pre(0x1d36e, "Tamper check: CRC16(0x1f37a, 275 words, init 0x8005, poly 0x0FFF) must be 0x574C, else Pterm(2).");

        fn(0x285c6, "OpenResFile",
            "OpenResFile(int index): opens APIRATES.REZ (0) / BPIRATES.REZ (1) from table 0x377fe,\n"
          + "reads the resource header and map, links the file into the list at 0x32012.\n"
          + "On the first call (index 0) it runs the key-disk check, then decrypts its own body\n"
          + "with the result. The zero words in this function are ORI.B #0,D0 (4-byte no-ops).");
        pre(0x28666, "CRC16(0x1f37a, 275 words, init 0xFFFF, poly 0x8005) = 0xB083 is added to the word at 0x28682.");
        pre(0x28682, "Self-patched: 0xAF7D + 0xB083 = 0x6000 -> BRA.W 0x2857c -> BRA.W 0x2869c.\n"
                   + "Tampered protection code leaves a Line-A opcode here instead.");
        lbl(0x2857c, "trampoline_to_diskcheck", null);
        pre(0x286c8, "Decoy: DiskProtectionCheck returns to 0x286d8, so this addq/jsr/cmp #6969 never runs.");
        pre(0x286d8, "Real return point. Result <= 0 -> prompt for the key disk and retry; else D6 = key.");
        fn(0x286e8, "DecryptOpenResFile",
            "Supervisor. key = 0x3E0F: word 0x28836 -= key, 0x288bc -= key, 0x28876..0x2887e += key,\n"
          + "0x288d6..0x288f6 -= key. Wiped with zeros afterwards (0x287a6).");
        pre(0x287a6, "Wipe the decryptor, then if the key disk was prompted for, ask for the backup copy\n"
                   + "of Disk A and loop until the disk check fails (key disk removed).\n"
                   + "Then fill DiskProtectionCheck with $4ED0, clear the trace vector, run check B.");
        fn(0x2624c, "PromptInsertDisk", "PromptInsertDisk(char *what, char *drive): 'insert <what> in drive <drive>'.");
        println("Disk-check annotations applied. Save the program (Ctrl+S).");
    }
}
