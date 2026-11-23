// The IKBD keyboard / mouse handlers (TOS KBDVECS, see ApplyKeyMap.java for gKeyMap).
//   KBDVECS (36 bytes, Kbdvbase()): midivec, vkbderr, vmiderr, statvec, mousevec (+16), clockvec, joyvec, midisys, ikbdsys (+32).
//   void InstallKeyboardHandler(KBDVECS *kv /A0/) 0x2f222: saves kv->ikbdsys in gOldIkbdSys and installs IkbdSysHandler,
//     clears gModifiers, gKeyMap and gIkbdSkip, and stores the TOS key tables (XBIOS 16 Keytbl(-1, -1, -1)) in
//     gKeytblNormal / gKeytblShift / gKeytblCaps.  void RemoveKeyboardHandler(KBDVECS *kv /A0/) 0x2f278 restores it.
//   void IkbdSysHandler(void) 0x2f0b4 (kv->ikbdsys): calls the old TOS handler first and uses the byte it leaves in D0.
//     Packet bytes: while gIkbdSkip > 0 they are skipped; a header 0xF6..0xFF sets gIkbdSkip from gIkbdPacketLen.
//     Keys (bit 7 = break): Control 0x1D / Alt 0x38 toggle gModifiers bits (on make and break), Caps Lock 0x3A toggles
//     on make, Left / Right Shift 0x2A / 0x36 toggle 0x4000 / 0x8000 and set 0x0200 while either is down.
//     Insert 0x52 and ClrHome 0x47 send gFakeButtonPackets to HandleMousePacket (left / right mouse button).
//     Any other key: gKeyMap bit set / cleared, ASCII = the code the TOS handler left in D0's upper word, or (when 0 or
//     Control is down) from the Shift / Caps / normal key table,
//     PostEvent(3 keyDown or 4 keyUp, scan << 8 | ascii).
//   void HandleMousePacket(uchar *packet /A0/) 0x2f786 (kv->mousevec, installed at 0x2f85e): relative packet (bit 7)
//     adds dx / dy to gMouseDX / gMouseDY; the button bits (or a fake packet 0x0A / 0x02 / 0x09 / 0x01) change
//     gMouseButtons: left -> event 1 mouseDown / 2 mouseUp (MOD_BUTTON_DOWN), right -> event 12 / 13.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;

public class ApplyKeyboardHandler extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType codeP = new PointerDataType(VoidDataType.dataType, 4, dtm);
        DataType ucharT = UnsignedCharDataType.dataType;
        DataType charP = new PointerDataType(CharDataType.dataType, 4, dtm);

        StructureDataType k = new StructureDataType(cat, "KBDVECS", 0, dtm);
        k.setPackingEnabled(false);
        for (String n : new String[]{"midivec", "vkbderr", "vmiderr", "statvec", "mousevec", "clockvec", "joyvec", "midisys", "ikbdsys"})
            k.add(codeP, 4, n, null);
        k.setDescription("TOS keyboard / MIDI vector table returned by Kbdvbase() (XBIOS 34)");
        DataType kv = dtm.addDataType(k, DataTypeConflictHandler.REPLACE_HANDLER);
        DataType kvP = new PointerDataType(kv, 4, dtm);

        Function h = fn(0x2F0B4L, "IkbdSysHandler");
        regSig(h, null, null);
        h.setComment("Replacement kv->ikbdsys: calls the old TOS handler (gOldIkbdSys) and uses the byte it leaves in D0. "
            + "Skips IKBD packet bytes (gIkbdSkip, lengths from gIkbdPacketLen for headers 0xF6..0xFF). Keys, bit 7 = break: "
            + "Control 0x1D / Alt 0x38 toggle their gModifiers bits on make and break, Caps Lock 0x3A on make, Left / Right "
            + "Shift 0x2A / 0x36 toggle 0x4000 / 0x8000 and keep 0x0200 set while either is down; Insert 0x52 / ClrHome 0x47 "
            + "send gFakeButtonPackets to HandleMousePacket (left / right button). Other keys set / clear their gKeyMap bit "
            + "and post keyDown (3) / keyUp (4) with message scan << 8 | ascii. ascii is the code the TOS handler left in "
            + "D0's upper word; when it is 0 or Control is down it comes from gKeytblShift / gKeytblCaps / gKeytblNormal "
            + "(by gModifiers Shift / Caps Lock) instead.");
        setEOLComment(toAddr(0x2F0BCL), "old TOS ikbdsys handler; the received byte is expected in D0 afterwards (undocumented TOS behaviour)");

        Function m = fn(0x2F786L, "HandleMousePacket");
        regSig(m, "packet", new PointerDataType(ucharT, 4, dtm));
        m.setComment("kv->mousevec (installed at 0x2f85e) and the target of Insert / ClrHome. packet[0] with bit 7 set: a relative "
            + "mouse packet, packet[1] / packet[2] added to gMouseDX / gMouseDY. The button bits (or a fake packet: 0x0A left "
            + "down, 0x02 left up, 0x09 right down, 0x01 right up) update gMouseButtons; a left change posts mouseDown (1) / "
            + "mouseUp (2) and sets / clears MOD_BUTTON_DOWN, a right change posts event 12 / 13.");

        Function in = fn(0x2F222L, "InstallKeyboardHandler");
        regSig(in, "kv", kvP);
        in.setComment("kv (A0) = Kbdvbase(): gOldIkbdSys = kv->ikbdsys, kv->ikbdsys = IkbdSysHandler; clears gModifiers, "
            + "gKeyMap and gIkbdSkip; Keytbl(-1, -1, -1) (XBIOS 16) -> gKeytblNormal / gKeytblShift / gKeytblCaps.");
        Function rm = fn(0x2F278L, "RemoveKeyboardHandler");
        regSig(rm, "kv", kvP);
        rm.setComment("kv (A0): kv->ikbdsys = gOldIkbdSys.");

        glob(0x381C8L, "gOldIkbdSys", codeP, "TOS ikbdsys handler saved by InstallKeyboardHandler, called first by IkbdSysHandler");
        glob(0x381CCL, "gIkbdSkip", ucharT, "IKBD packet bytes still to skip");
        glob(0x381CEL, "gKeytblNormal", charP, "TOS key table (Keytbl): scan code -> ASCII, unshifted");
        glob(0x381D2L, "gKeytblShift", charP, "TOS key table, Shift");
        glob(0x381D6L, "gKeytblCaps", charP, "TOS key table, Caps Lock");
        glob(0x381F8L, "gOldMouseVec", codeP, "TOS mousevec saved when HandleMousePacket is installed (0x2f85e)");
        glob(0x363CAL, "gIkbdPacketLen", new ArrayDataType(ucharT, 10, 1, dtm), "bytes per IKBD packet for headers 0xF6..0xFF: 8 6 3 3 3 3 7 3 2 2");
        glob(0x363D4L, "gFakeButtonPackets", new ArrayDataType(ucharT, 4, 1, dtm), "Insert make / break 0x0A 0x02 (left button), ClrHome make / break 0x09 0x01 (right)");
    }

    Function fn(long a, String name) throws Exception {
        Function f = getFunctionAt(toAddr(a));
        if (f == null) throw new Exception("no function at " + Long.toHexString(a));
        if (!f.getName().equals(name)) f.setName(name, SourceType.USER_DEFINED);
        return f;
    }

    void regSig(Function f, String pname, DataType ptype) throws Exception {
        Parameter[] ps = pname == null ? new Parameter[0]
            : new Parameter[]{new ParameterImpl(pname, ptype, currentProgram.getRegister("A0"), currentProgram)};
        f.updateFunction("__stdcall", null, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, ps);
        f.setReturnType(VoidDataType.dataType, SourceType.USER_DEFINED);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false)
            + (pname == null ? "" : " | " + pname + "@" + f.getParameter(0).getVariableStorage()));
    }

    void glob(long a, String name, DataType t, String c) throws Exception {
        clearListing(toAddr(a), toAddr(a + t.getLength() - 1));
        createData(toAddr(a), t);
        createLabel(toAddr(a), name, true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(a), c);
    }
}
