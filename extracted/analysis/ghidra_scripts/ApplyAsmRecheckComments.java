// Corrects plate comments after the assembly recheck of original_game_bugs.md (entries 1.5, 2.1, 2.2, 2.3, 2.7, 2.8 and
// the 3.9 InquireAboutVillains item):
// - CheckEvilSpaniardInTown: villainPresent is only stale if the villain had moved in through MoveVillains, and it
//   is cleared again when another villain leaves that town through MoveVillains; the flee town is never flagged.
// - InquireAboutVillains: bit 7 is not "never tested" - for the current town it lands on villain.town, which
//   MoveVillains 0x1235C reads unmasked.
// - LoadPreloadResource / OpenResFile: MWC read sign-extends the 16-bit count, so 0x8000..0xFFFF overruns.
// - ReadSaveFileInfo / ReadSaveHeader / NearestTown: the unchecked lengths and the uninitialised result.
// - ParseAnimGroupHeader, AllocBitmap, LZW_Decompress, MidiSend3: the details found in the listing.
// - Munger / ExpandFormatArgs: the endless loop after a partial match (bug 2.8).
// Re-runnable: every change is skipped when its new text is already present.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class ApplyAsmRecheckComments extends GhidraScript {

    private int changed = 0;

    /** Regex for text with any whitespace (including the line breaks of the stored comment) between words. */
    private static Pattern flex(String text) {
        StringBuilder sb = new StringBuilder();
        for (String w : text.trim().split("\\s+")) {
            if (sb.length() > 0) sb.append("\\s+");
            sb.append(Pattern.quote(w));
        }
        return Pattern.compile(sb.toString());
    }

    private Address checkFunc(long addr, String name) throws Exception {
        Address a = toAddr(addr);
        Function f = getFunctionAt(a);
        if (f == null || !f.getName().equals(name))
            throw new Exception(name + " not found at " + a + (f == null ? "" : " (found " + f.getName() + ")"));
        return a;
    }

    private String plate(Address a) {
        return currentProgram.getListing().getComment(CodeUnit.PLATE_COMMENT, a);
    }

    private void setPlate(Address a, String c) {
        currentProgram.getListing().setComment(a, CodeUnit.PLATE_COMMENT, c);
        changed++;
    }

    /** Replaces oldText by newText in the plate comment; no-op when newText is already there. */
    private void replace(long addr, String name, String oldText, String newText) throws Exception {
        Address a = checkFunc(addr, name);
        String c = plate(a);
        if (c == null) { println("WARN " + name + ": no plate comment"); return; }
        if (flex(newText).matcher(c).find()) { println(name + ": already corrected"); return; }
        Matcher m = flex(oldText).matcher(c);
        if (!m.find()) { println("WARN " + name + ": old text not found: " + oldText); return; }
        setPlate(a, c.substring(0, m.start()) + newText + c.substring(m.end()));
        println(name + ": replaced");
    }

    /** Inserts text before the anchor (or appends it when anchor is null); no-op when text is already there. */
    private void insert(long addr, String name, String anchor, String text) throws Exception {
        Address a = checkFunc(addr, name);
        String c = plate(a);
        if (c != null && flex(text).matcher(c).find()) { println(name + ": already has the note"); return; }
        if (c == null) c = "";
        if (anchor != null) {
            Matcher m = flex(anchor).matcher(c);
            if (!m.find()) { println("WARN " + name + ": anchor not found: " + anchor); return; }
            setPlate(a, c.substring(0, m.start()) + text + "\n" + c.substring(m.start()));
        } else {
            setPlate(a, c.isEmpty() ? text : c + "\n" + text);
        }
        println(name + ": note added");
    }

    @Override public void run() throws Exception {
        // 1.5
        replace(0x10DD0, "CheckEvilSpaniardInTown",
            "BUG: villainPresent of this town stays set (+128 defenders, no villain can move here) until a new career.",
            "BUG: villainPresent (City +0xA) is not updated: the old town is not cleared, the flee town is not set. "
            + "If the villain had moved in through MoveVillains, this town keeps +128 defenders and is no MoveVillains "
            + "target until a villain that got here another way (created here, or fled here) leaves it through "
            + "MoveVillains, or a new career. The fled villain's next move clears his unflagged flee town, which can "
            + "remove a second villain's flag there.");

        // 3.9 InquireAboutVillains (bit 7)
        replace(0x18ECC, "InquireAboutVillains",
            "sets bit 7 on that entry (never tested)",
            "sets bit 7 on that entry (for 'is now in' that is villain.town itself, which MoveVillains 0x1235C takes "
            + "unmasked as its default best town while 0x1250E compares town & 0x3F: a month without a candidate "
            + "becomes a 'move' to the same town)");

        // 2.2
        replace(0x28B36, "LoadPreloadResource",
            "reads the data (only the low 16 bits of the length),",
            "reads the data (only the low 16 bits of the length, 0x28BA2, and MWC read sign-extends them: a low word "
            + ">= 0x8000 reads to the end of the file and overruns the handle),");
        replace(0x285C6, "OpenResFile",
            "allocates mapLength, reads the map,",
            "allocates mapLength, reads the map (only the low 16 bits of mapLength, 0x288B6, sign-extended by read),");

        // 2.1
        replace(0x25710, "ReadSaveFileInfo",
            "line2 the rest; no bounds).",
            "line2 the rest; no bounds). The length word is read into the 120-byte desc unchecked (MWC read "
            + "sign-extends it); with no CR or length 0 the line-1 counter ends at -1 (decrement before the test, "
            + "0x25820), the CR skip makes it -2, and the line-2 loop copies 65,534 bytes.");
        insert(0x24876, "ReadSaveHeader", null,
            "The length is not checked against the 256-byte desc (a longer one overwrites tag, descLen and the frame), "
            + "and the tag is not compared with 'mPir'.");

        // 2.3
        insert(0x1788E, "NearestTown", "Game rules, see analysis/game_rules.md",
            "best (-2(A6)) is set only inside the loop: count <= 0 (signed) returns stack garbage.");

        // 2.7
        replace(0x23E3E, "ParseAnimGroupHeader",
            "len is not checked against the 252-byte buffer.",
            "len is not checked against the 252-byte buffer: len 254 / 255 spills up to 4 bytes into the next "
            + "group's x / y.");
        insert(0x23F96, "AllocBitmap", "Only caller: DecodePackBitsPlanarBitmap",
            "The size is cut to a signed word (muls.w + ext.l, 0x23FB0), so a bitmap over 32,767 bytes gets a "
            + "negative size.");
        replace(0x303A0, "LZW_Decompress",
            "the first code after a (re)start also adds an entry with the previous code as prefix (prevCode is not "
            + "initialised). Output is not bounded.",
            "the first code after a start also adds an entry with the previous code as prefix (prevCode is not "
            + "initialised; after a restart it is the previous round's last code). Output is not bounded, and the "
            + "maximum code width is not checked against the 2048-entry tables (over 11, prefix runs into suffix "
            + "and suffix past 0x39B5A).");
        replace(0x2E47A, "MidiSend3",
            "(mod 30, no overflow check)",
            "(mod 30; the tail is never compared with the head, so nothing is written outside the ring, but with "
            + "more than 29 bytes pending queued messages are lost)");

        // 2.8
        insert(0x28272, "Munger", null,
            "BUG (latent): after a partial match the search does not advance: on a mismatch 0x28310-0x2831E branches "
            + "back to 0x282BE with A3 unchanged, the first byte matches again and the compare repeats for ever. "
            + "Only caller ExpandFormatArgs: a format with an unknown %x (skipped by the default case 0x271D4) "
            + "followed by a known conversion hangs.");
        insert(0x271C0, "ExpandFormatArgs", null,
            "An unknown %x is skipped (default entry 0x271D4) and stays in dst; the search for the next known "
            + "conversion then meets it first and Munger loops for ever (partial match, see Munger).");

        println("ApplyAsmRecheckComments: " + changed + " comment(s) changed");
    }
}
