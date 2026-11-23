// Bookmarks and comments every self-modifying-code site in PIRATES.DAT (base 0x10000).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;

public class SmcAnnot extends GhidraScript {
    void site(long at, String cat, String text) {
        Address a = toAddr(at);
        createBookmark(a, cat, text);
        String old = getEOLComment(a);
        if (old == null || !old.contains("[SMC]") && !old.contains("[data-in-text]"))
            setEOLComment(a, (old == null ? "" : old + " ") + "[" + cat + "] " + text);
    }
    void target(long at, String text) {
        Address a = toAddr(at);
        createBookmark(a, "SMC target", text);
        String old = getPreComment(a);
        if (old == null || !old.contains("SMC target"))
            setPreComment(a, (old == null ? "" : old + "\n") + "SMC target: " + text);
    }

    @Override public void run() throws Exception {
        String S = "SMC";
        // --- copy protection ---
        site(0x1f482, S, "stores vector $24 into code at 0x1f5a4 (saved_trace_vector)");
        target(0x1f5a4, "written by SaveTraceVector (0x1f482)");
        site(0x28670, S, "adds CRC 0xB083 to 0x28682 -> BRA.W");
        target(0x28682, "0xAF7D + 0xB083 = 0x6000 (by 0x28670)");
        site(0x2872c, S, "decrypt: 0x28836 -= key");
        site(0x28746, S, "decrypt: 0x288bc -= key");
        site(0x2875c, S, "decrypt: 0x28876..0x2887e += key");
        site(0x28772, S, "decrypt: 0x288d6..0x288f6 -= key");
        target(0x28836, "decrypted by DecryptOpenResFile (key 0x3E0F)");
        target(0x28876, "decrypted by DecryptOpenResFile (key 0x3E0F)");
        target(0x288bc, "decrypted by DecryptOpenResFile (key 0x3E0F)");
        target(0x288d6, "decrypted by DecryptOpenResFile (key 0x3E0F)");
        site(0x287ae, S, "zeroes the decryptor 0x286e8..0x2877b");
        target(0x286e8, "zeroed after use by 0x287ae");
        site(0x28806, S, "fills DiskProtectionCheck 0x1f37a..0x1f515 with $4ED0 (JMP (A0))");
        target(0x1f37a, "overwritten with $4ED0 by 0x28806 after the disk check");
        site(0x1f50e, S, "vector check A failed: fills RAM from $800 with $4ED0 forever (destroys all code)");
        site(0x1f586, S, "vector check B failed: fills RAM from $800 with $4ED0 forever (destroys all code)");
        // --- sound driver gate ---
        site(0x2ca86, S, "0x2cd80 = RTS: pause sound interrupt while (re)initialising");
        site(0x2ca98, S, "0x2cd80 = NOP: resume sound interrupt");
        site(0x2cb3e, S, "0x2cd80 = RTS: sound off");
        site(0x2cbaa, S, "0x2cd80 = NOP: sound on");
        site(0x2cf26, S, "0x2cd7e = RTS: lock sound interrupt while starting a sound");
        site(0x2cf34, S, "0x2cd7e = NOP: unlock sound interrupt");
        target(0x2cd7e, "Timer A sound tick entry; NOP<->RTS switch (0x2cf26/0x2cf34)");
        target(0x2cd80, "Timer A sound tick; NOP<->RTS on/off switch (0x2ca86..0x2cbaa)");
        // --- line drawing ---
        site(0x2e74c, S, "copies 4 BSET/BCLR/BCHG/NOP opcodes for the colour from 0x302a0 into 0x2e75a");
        site(0x2e7ca, S, "copies 7 words of BSET/BCLR/BCHG/NOP for the colour from 0x300a0 into 0x2e7de");
        target(0x2e75a, "per-plane pixel ops patched per colour (from table 0x302a0)");
        target(0x2e7de, "per-plane pixel ops patched per colour (from table 0x300a0)");
        target(0x300a0, "opcode table: 32 x 16 bytes (16 colours set/clear, 16 XOR), each ends in RTS; "
                      + "copied by 0x2e7ca and also executed directly via PEA/RTS at 0x2e86c");
        target(0x302a0, "opcode table: 32 x 8 bytes (BSET/BCLR or BCHG/NOP per plane), copied by 0x2e74c");
        // --- data in TEXT, not code ---
        String D = "data-in-text";
        site(0x2ceac, D, "writes sound-effect parameters into tables at 0x2d2ae..0x2d2da (data, not code)");
        site(0x2d314, D, "clears words 0x2dabe/0x2db36/0x2db9a in sound tables (data, not code)");
        println("SMC annotations applied.");
    }
}
