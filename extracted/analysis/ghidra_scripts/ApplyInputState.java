// Input state kept by the IKBD / VBL handlers:
//   0x381E2 gMouseDX, 0x381E4 gMouseDY  (short) movement accumulated since the last VBL: the IKBD mouse
//            packet handler adds the signed packet bytes (0x2f7c4), the arrow-key mouse emulation
//            (0x2f3ba) adds +-1, or +-2/3 without Shift; the VBL handler (0x2f2d8) applies them to
//            gMouseX/Y (clamped) and clears both.
//   0x381C6 gModifiers (EventModifiers, word) copied into every EventRecord by PostEvent. The key bits sit
//            where the Mac has them; the button bit is set while the left button is DOWN (Mac: btnState
//            set when up). Byte ops at 0x381C6 touch the high (key) byte, word ops the button bit.
//   0x38204 gMouseButtons  IKBD button bits (bit 1 left, bit 0 right); Button() returns gMouseButtons & 2.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;

public class ApplyInputState extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        EnumDataType e = new EnumDataType(new CategoryPath("/Pirates"), "EventModifiers", 2);
        e.add("MOD_NONE", 0x0000, null);
        e.add("MOD_BUTTON_DOWN", 0x0080, "left mouse button down (Mac btnState, inverted)");
        e.add("MOD_CONTROL", 0x0100, "Control key (scan 0x1D), Mac cmdKey position");
        e.add("MOD_SHIFT", 0x0200, "either Shift key (Mac shiftKey)");
        e.add("MOD_CAPS_LOCK", 0x0400, "Caps Lock toggled (scan 0x3A, Mac alphaLock)");
        e.add("MOD_ALTERNATE", 0x0800, "Alternate key (scan 0x38), Mac optionKey position");
        e.add("MOD_LEFT_SHIFT", 0x4000, "left Shift (scan 0x2A)");
        e.add("MOD_RIGHT_SHIFT", 0x8000, "right Shift (scan 0x36)");
        e.setDescription("Event modifiers word at 0x381C6 (Mac EventRecord.modifiers layout, button bit inverted)");
        DataType mods = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);

        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType ushortT = UnsignedShortDataType.dataType.clone(dtm);
        Object[][] g = {
            {0x381E2L, "gMouseDX", shortT, "mouse x movement since the last VBL (IKBD packets + arrow-key emulation); applied and cleared at 0x2f2d8"},
            {0x381E4L, "gMouseDY", shortT, "mouse y movement since the last VBL; applied and cleared at 0x2f2d8"},
            {0x381C6L, "gModifiers", mods, "EventModifiers: key bits from IKBD scan codes, button bit from mouse packets; copied into EventRecord.modifiers"},
            {0x38204L, "gMouseButtons", ushortT, "IKBD mouse button bits: 2 = left, 1 = right; Button() returns gMouseButtons & 2"}};
        for (Object[] x : g) {
            Address a = toAddr((Long) x[0]);
            clearListing(a, a.add(1));
            createData(a, (DataType) x[2]);
            Symbol s = getSymbolAt(a);
            if (s != null && s.getSource() != SourceType.DEFAULT) s.setName((String) x[1], SourceType.USER_DEFINED);
            else createLabel(a, (String) x[1], true, SourceType.USER_DEFINED);
            setEOLComment(a, (String) x[3]);
            println(getSymbolAt(a) + " / " + getDataAt(a).getDataType().getName());
        }
        // EventRecord.modifiers gets the same type
        Structure er = (Structure) dtm.getDataType(new CategoryPath("/MacTypes"), "EventRecord");
        if (er != null) er.replaceAtOffset(0x0E, mods, 2, "modifiers", "gModifiers at the time the event was posted");
    }
}
