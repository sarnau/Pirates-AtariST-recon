// Ship lists: BuildShipListText, SelectShipsToLeave and the check-list helpers.
// Locals renamed with rename_variables (text, row, firstLine, listRect, bit, newMask, ship, nameIndex, buf, prevRow, ...).
//
// Handle BuildShipListText(Party *party, short headerCStr) 0x18504 - a text handle: CStr headerCStr (0 = empty), then
//   per ship "  " + CSt#11[type] (+ CSt#11[10] "(damaged)" if damage != 0) + "\r". Type 5 is shown as CSt#11[8]
//   while gEra < 4. Used with header 0x50 (ShowPartyStatus), 0xA5 (SelectShipsToLeave), 0x94 (CheckCrewAndHold),
//   0xA7 (RejoinParty / CaptureShip: pick a ship to abandon) and 0 (DivideParty, StartSeaBattle: plain lists).
//
// ushort SelectShipsToLeave(ushort mask) 0x14D88 - DivideParty's check list: CStr 0xA5 + gParty's ships in a text
//   window (DrawTextWindow, gDisabledChoices = 0, XOR drawing). TrackCheckListRow returns the clicked row: 0 (the
//   CStr's choice line) ends, row n toggles ship n - 1 (DrawCheckBox) unless that would select every ship (one has
//   to stay). Returns the mask (bit i = ship i stays behind); DivideParty starts with 0.
//
// short TrackCheckListRow(short firstLine, Rect *rect) 0x14E92 - rows are 8 pixels from line firstLine of the
//   window's content rect; highlights the row under the mouse (RecolorRect 4 <-> 9), skips rows disabled in
//   gDisabledChoices, returns the clicked row (0-based).
// void DrawCheckBox(short row, short firstLine, Rect *rect, short checked) 0x15024 - glyph 0xCB (checked) / 0xCA at
//   (rect.left + 4, rect.top + (row + firstLine) * 8 + 7) in colour 1. SelectShipsToLeave pushes three more words
//   that are not used.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyShipList extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType;
        DataType rectP = new PointerDataType(findType("Rect"), 4, dtm);
        DataType partyP = new PointerDataType(findType("Party"), 4, dtm);
        DataType handle = findType("Handle");

        sig(0x18504L, "BuildShipListText", handle, "Text handle: CStr headerCStr (0 = none), then per ship \"  \" + CSt#11[type]\n"
            + "(+ CSt#11[10] '(damaged)') + \"\\r\". Type 5 uses name 8 before era 4.", "party", partyP, "headerCStr", sh);
        sig(0x14D88L, "SelectShipsToLeave", us, "Check list CStr 0xA5 + gParty's ships: clicking row n toggles ship n - 1 unless every ship would\n"
            + "be selected (one stays); row 0 ends. Returns the mask (bit i = ship i stays behind).", "mask", us);
        sig(0x14E92L, "TrackCheckListRow", sh, "Highlights the 8-pixel row under the mouse from line firstLine of rect\n"
            + "(RecolorRect 4/9), ignores rows disabled in gDisabledChoices, returns the clicked row (0-based).",
            "firstLine", sh, "rect", rectP);
        sig(0x15024L, "DrawCheckBox", VoidDataType.dataType, "Check-box glyph 0xCB (checked) / 0xCA at (rect.left + 4,\n"
            + "rect.top + (row + firstLine) * 8 + 7), colour 1.", "row", sh, "firstLine", sh, "rect", rectP, "checked", sh);

        // TrackCheckListRow: local_12..local_c are one Rect (left, top, right, bottom) for RecolorRect
        StackFrame fr = getFunctionAt(toAddr(0x14E92L)).getStackFrame();
        DataType rect = findType("Rect");
        for (int o = -0x12; o < -0x12 + rect.getLength(); o++) { Variable v = fr.getVariableContaining(o); if (v != null) fr.clearVariable(v.getStackOffset()); }
        fr.createVariable("hilite", -0x12, rect, SourceType.USER_DEFINED);
        str(0x374B4L, "sListIndent", "\"  \": indent of a list line");
        str(0x374B7L, "sListNewline", "\"\\r\": end of a list line");
        println("ok");
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    void sig(long at, String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = getFunctionAt(toAddr(at));
        f.setName(name, SourceType.USER_DEFINED);
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        String c = f.getComment();
        String keep = c != null && c.contains("Game rules") ? "\nGame rules, see analysis/game_rules.md" : "";
        f.setComment(comment + keep);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void str(long at, String name, String comment) throws Exception {
        Address a = toAddr(at);
        Data d = getDataAt(a);
        if (d == null || !d.isDefined()) {
            currentProgram.getListing().clearCodeUnits(a, a, false);
            createData(a, TerminatedStringDataType.dataType);
        }
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setEOLComment(a, comment);
    }
}
