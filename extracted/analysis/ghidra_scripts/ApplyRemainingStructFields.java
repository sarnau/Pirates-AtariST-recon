// Names and comments the last uncommented fields of the /Pirates structures (re-runnable; sizes / layouts unchanged).
//   CharSetup       cannon, foodTons, goodsTons, foodFrac, shipCount; pad29 is 0 in all 22 Char resources and never read
//   HallOfFameEntry name (copy of gPlayerName), score (PiratePointsAndJob points; the table is kept sorted by score)
//   SaveFileEntry   prev / next of the sorted doubly linked list (InsertFileSorted)
//   LogEntry        type (bits 0-5 = CSTL_LOG_ENTRIES index, bits 6-7 extra data), param (the event's argument)
//   ConsoleLine     len, text (GEMDOS Cconrs buffer; read() reuses maxLen / len as the read position / chars left)
//   AnimGroupData   header;  FormatCase handler (ExpandFormatArgs jumps to it)
//   ResHeader / ResMap / ResTypeEntry / ResRefEntry: Mac resource-fork layout, checked against APIRATES.REZ
//   EventQElem      event;  KBDVECS / KEYTAB: the TOS Kbdvbase() / Keytbl() layouts
//   TERec           unused10 / unused18 (never accessed), selStart, selEnd, teLength
//   M68kVectors     all 256 commented; renames initialPC -> resetPC, vec0C..0E / vec10..17 / vec30..3F -> reservedNN,
//                   trap2 -> trap2_aesVdi, autovector7 -> nmi_autovector7, vec50..FF -> userNN
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyRemainingStructFields extends GhidraScript {
    DataTypeManager dtm;
    int changed;

    Structure st(String name, int len) throws Exception {
        DataType t = dtm.getDataType(new CategoryPath("/Pirates"), name);
        if (!(t instanceof Structure)) throw new Exception(name + " missing");
        if (t.getLength() != len) throw new Exception(name + " is " + t.getLength() + " bytes, expected " + len);
        return (Structure) t;
    }

    // Sets name (if oldName or newName matches the field at off) and comment.
    void f(Structure s, int off, String oldName, String newName, String comment) throws Exception {
        DataTypeComponent c = null;
        for (DataTypeComponent x : s.getDefinedComponents()) if (x.getOffset() == off) { c = x; break; }
        if (c == null) throw new Exception(s.getName() + "+0x" + Integer.toHexString(off) + " missing");
        String cur = c.getFieldName();
        if (!newName.equals(cur)) {
            if (!oldName.equals(cur)) throw new Exception(s.getName() + "+0x" + Integer.toHexString(off) + " is " + cur + ", expected " + oldName);
            c.setFieldName(newName);
        }
        c.setComment(comment);
        changed++;
    }
    void f(Structure s, int off, String name, String comment) throws Exception { f(s, off, name, name, comment); }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        Structure s;

        s = st("CharSetup", 82);
        f(s, 0x16, "cannon", "-> gParty.cannon: guns (Seahawk 20)");
        f(s, 0x1A, "foodTons", "-> gParty.foodTons: food, whole tons");
        f(s, 0x1B, "goodsTons", "-> gParty.goodsTons: trade goods, tons");
        f(s, 0x1E, "foodFrac", "-> gParty.foodFrac: fraction of a ton (0 in all setups)");
        f(s, 0x20, "shipCount", "-> gParty.shipCount: ships used in ships[] (1..)");
        f(s, 0x29, "pad29", "padding: 0 in all 22 Char resources, never read (ships[] and reputation[] are copied separately)");

        s = st("HallOfFameEntry", 16);
        f(s, 0x00, "name", "captain's name (strcpy of gPlayerName); name[0] == 0 = empty slot, ends the table");
        f(s, 0x0E, "score", "pirate points (PiratePointsAndJob); entries are sorted by descending score, drawn with 3 digits");

        s = st("SaveFileEntry", 116);
        f(s, 0x6A, "prev", "previous entry in the strcmp-sorted doubly linked list (NULL = head)");
        f(s, 0x6E, "next", "next entry (NULL = end)");

        s = st("LogEntry", 4);
        f(s, 0x02, "type", "event kind: bits 0-5 = CSTL_LOG_ENTRIES index (1 arrived in town, 2 promotion, 9 villain news, 0x1B game saved, ...); "
            + "bits 6-7 carry extra data for kinds 0x1E / 0x22");
        f(s, 0x03, "param", "event argument by kind: town index, rank | nation << 6, ship type | nation << 4, town << 2 | nation, "
            + "villain town | villain << 6, nation, relative ...");

        s = st("ConsoleLine", 84);
        f(s, 0x01, "len", "characters returned by Cconrs; between read() calls: characters still unread");
        f(s, 0x02, "text", "the line (not NUL terminated); read() appends '\\n' after len characters");

        s = st("AnimGroupData", 14);
        f(s, 0x00, "header", "frameCount, width, height, x, y, speed (AnimGroupHeader)");

        s = st("FormatCase", 6);
        f(s, 0x02, "handler", "code ExpandFormatArgs jumps to (jmp, not jsr): % 0x2742E, c 0x2740C, d 0x27260, h 0x27358, "
            + "l 0x27322, n 0x273D6, s 0x2720A, u 0x272C0; the 9th entry (0x271D4) is the default");

        s = st("ResHeader", 16);
        f(s, 0x00, "dataOffset", "file offset of the resource data (0x100); ResRefEntry offsets count from here");
        f(s, 0x04, "mapOffset", "file offset of the resource map");
        f(s, 0x08, "dataLength", "length of the data area");
        f(s, 0x0C, "mapLength", "length of the map; OpenResFile allocates and reads it (low 16 bits only to read())");

        s = st("ResMap", 38);
        f(s, 0x18, "typeListOffset", "from the map start (0x1C in the files); not read, the code uses +0x1C directly");
        f(s, 0x1A, "nameListOffset", "from the map start; not read (resources are found by type and id only)");

        s = st("ResTypeEntry", 8);
        f(s, 0x04, "countMinus1", "number of resources of this type - 1");

        s = st("ResRefEntry", 12);
        f(s, 0x00, "id", "resource id (GetResource's second argument)");
        f(s, 0x02, "nameOffset", "offset into the name list, -1 = no name (all resources in the files); not read");
        f(s, 0x05, "dataOffset24", "24-bit offset from header.dataOffset to the resource (4-byte length, then the data)");

        s = st("EventQElem", 20);
        f(s, 0x04, "event", "the queued event: what, message, when (VBL count), where (mouse Point), modifiers");

        s = st("KBDVECS", 36);
        f(s, 0x00, "midivec", "MIDI input byte handler (byte in D0)");
        f(s, 0x04, "vkbderr", "keyboard ACIA overrun error handler");
        f(s, 0x08, "vmiderr", "MIDI ACIA overrun error handler");
        f(s, 0x0C, "statvec", "IKBD status packet handler (A0 = packet)");
        f(s, 0x10, "mousevec", "IKBD mouse packet handler (A0 = packet); the game installs HandleMousePacket (old in gOldMouseVec)");
        f(s, 0x14, "clockvec", "IKBD time-of-day packet handler (A0 = packet)");
        f(s, 0x18, "joyvec", "IKBD joystick packet handler (A0 = packet); the game installs HandleJoystickPacket (old in gOldJoyVec)");
        f(s, 0x1C, "midisys", "system MIDI ACIA interrupt handler; the game installs MidiSysHandler (old in gOldMidiSys)");
        f(s, 0x20, "ikbdsys", "system IKBD ACIA interrupt handler; the game installs IkbdSysHandler (old in gOldIkbdSys)");

        s = st("KEYTAB", 12);
        f(s, 0x04, "shift", "128-byte table: scan code -> ASCII with Shift (-> gKeytblShift)");
        f(s, 0x08, "capslock", "128-byte table: scan code -> ASCII with Caps Lock (-> gKeytblCaps)");
        // unshift already has a comment; extend it with the size / global.
        f(s, 0x00, "unshift", "128-byte table: scan code -> ASCII, no modifier (-> gKeytblNormal)");

        s = st("TERec", 42);
        f(s, 0x10, "unused10", "never accessed by the TE functions (Apple: lineHeight / fontAscent)");
        f(s, 0x14, "selStart", "selection start / caret, character index 0..teLength");
        f(s, 0x16, "selEnd", "selection end (exclusive), <= teLength + 1; == selStart for a caret");
        f(s, 0x18, "unused18", "never accessed by the TE functions");
        f(s, 0x24, "teLength", "characters in hText (callers cap it at 11 for the name, 8 for a file name)");

        vectors();
        println("ApplyRemainingStructFields: " + changed + " fields named / commented");
    }

    void vectors() throws Exception {
        Structure s = st("M68kVectors", 1024);
        String[] std = {
            "initialSSP", "initialSSP", "reset: initial supervisor stack pointer (ROM copy at 0; RAM here is the ST's)",
            "initialPC", "resetPC", "reset: initial program counter",
            "busError", "busError", "bus error (access fault)",
            "addressError", "addressError", "address error (odd word / long access)",
            "illegalInstruction", "illegalInstruction", "illegal instruction; included in VerifyLoaderVectors' CRC",
            "zeroDivide", "zeroDivide", "DIVS / DIVU by zero",
            "chk", "chk", "CHK out of bounds",
            "trapv", "trapv", "TRAPV with V set",
            "privilegeViolation", "privilegeViolation", "privileged instruction in user mode",
            "trace", "trace", "trace (T bit); copy protection: SaveTraceVector, ClearTraceVector, VerifyLoaderVectors (CRC init / data)",
            "lineA", "lineA", "line-A opcodes (0xAxxx): the TOS line-A graphics routines",
            "lineF", "lineF", "line-F opcodes (0xFxxx)",
        };
        int n = 0;
        for (int i = 0; i < std.length; i += 3) f(s, (n++) * 4, std[i], std[i + 1], std[i + 2]);
        for (int v = 0x0C; v <= 0x0E; v++) f(s, v * 4, String.format("vec%02X", v), String.format("reserved%02X", v), "reserved (68000)");
        f(s, 0x3C, "uninitializedIrq", "uninitialized interrupt vector (vector 0x0F)");
        for (int v = 0x10; v <= 0x17; v++) f(s, v * 4, String.format("vec%02X", v), String.format("reserved%02X", v), "reserved (68000)");
        f(s, 0x60, "spuriousIrq", "spurious interrupt (vector 0x18)");
        f(s, 0x64, "autovector1", "level 1 autovector (not used on the ST)");
        f(s, 0x68, "hbl_autovector2", "level 2 autovector: HBL (horizontal blank)");
        f(s, 0x6C, "autovector3", "level 3 autovector (not used on the ST)");
        f(s, 0x70, "vbl_autovector4", "level 4 autovector: VBL (vertical blank, drives gVblCount)");
        f(s, 0x74, "autovector5", "level 5 autovector (not used on the ST)");
        f(s, 0x78, "autovector6", "level 6: the MFP 68901, which supplies its own vectors 0x40..0x4F (0x100..), so unused");
        f(s, 0x7C, "autovector7", "nmi_autovector7", "level 7 autovector: NMI (not wired on the ST)");
        for (int t = 0; t < 16; t++) {
            String old = t == 1 ? "trap1_gemdos" : t == 13 ? "trap13_bios" : t == 14 ? "trap14_xbios" : "trap" + t;
            String nw = t == 2 ? "trap2_aesVdi" : old;
            String c = t == 1 ? "TRAP #1: GEMDOS" : t == 2 ? "TRAP #2: AES / VDI (GEM)" : t == 13 ? "TRAP #13: BIOS"
                : t == 14 ? "TRAP #14: XBIOS" : "TRAP #" + t + " (unused by TOS)";
            if (t == 0 || (t >= 3 && t <= 12) || t == 15) c += "; included in VerifyLoaderVectors' CRC";
            f(s, 0x80 + t * 4, old, nw, c);
        }
        for (int v = 0x30; v <= 0x3F; v++) f(s, v * 4, String.format("vec%02X", v), String.format("reserved%02X", v), "reserved (68000)");
        String[][] mfp = {
            {"mfp_centronicsBusy", "MFP int 0x0 (GPIP 0): Centronics busy"},
            {"mfp_rs232Dcd", "MFP int 0x1 (GPIP 1): RS-232 carrier detect"},
            {"mfp_rs232Cts", "MFP int 0x2 (GPIP 2): RS-232 clear to send"},
            {"mfp_blitter", "MFP int 0x3 (GPIP 3): blitter done"},
            {"mfp_timerD", "MFP int 0x4: timer D (RS-232 baud rate)"},
            {"mfp_timerC", "MFP int 0x5: timer C (200 Hz system timer)"},
            {"mfp_ikbdMidi", "MFP int 0x6 (GPIP 4): IKBD / MIDI ACIAs (TOS dispatches through KBDVECS ikbdsys / midisys)"},
            {"mfp_fdcHdc", "MFP int 0x7 (GPIP 5): floppy / hard disk controller"},
            {"mfp_timerB", "MFP int 0x8: timer B (HBL counter)"},
            {"mfp_sendError", "MFP int 0x9: USART transmit error"},
            {"mfp_sendEmpty", "MFP int 0xA: USART transmit buffer empty"},
            {"mfp_receiveError", "MFP int 0xB: USART receive error"},
            {"mfp_receiveFull", "MFP int 0xC: USART receive buffer full"},
            {"mfp_timerA", "MFP int 0xD: timer A; the game hooks it for the sound driver (SoundInstallTimerA, old in gSoundOldTimerA) "
                + "and the digitized samples (StartDigiTimerA / DigiSampleInterrupt, old in gDigiOldTimerA)"},
            {"mfp_rs232Ring", "MFP int 0xE (GPIP 6): RS-232 ring indicator"},
            {"mfp_monoDetect", "MFP int 0xF (GPIP 7): monochrome monitor detect"}};
        for (int i = 0; i < 16; i++) f(s, 0x100 + i * 4, mfp[i][0], mfp[i][1]);
        for (int v = 0x50; v <= 0xFF; v++) f(s, v * 4, String.format("vec%02X", v), String.format("user%02X", v), String.format("user interrupt vector 0x%02X (not used on the ST)", v));
    }
}
