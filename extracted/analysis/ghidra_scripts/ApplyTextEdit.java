// The one-line text-edit field (0x26884..0x26F0F): a cut-down TextEdit with the Mac API names but its own record.
//   Apple's TERec is ~104 bytes (hText at +62, selStart at +32); this TENew allocates 0x2A bytes and keeps only what
//   a single-line, 40-character field needs, in roughly the Mac order. Users: AskFamilyName, SaveFileSelector.
//
//   TERec (0x2A):
//     +0x00 Rect viewRect   the field (TENew's rect)
//     +0x08 Rect selRect    top/bottom = the field; left = caret / selection start x, right = selection end x
//     +0x10 4 bytes         unused
//     +0x14 short selStart, +0x16 short selEnd
//     +0x18 4 bytes         unused
//     +0x1C long caretTime  gVblCount of the next caret blink (every 30 VBLs, TEIdle)
//     +0x20 short caretState 1 while the caret line is drawn
//     +0x22 short caretMode  1 = insertion point (selStart == selEnd, caret blinks), 0 = range (selRect inverted)
//     +0x24 short teLength
//     +0x26 Handle hText    0x29 bytes: up to 40 characters
//   TEHandle = TERec **.
//
//   Arguments are MWC words where Apple has longs (TESetSelect), the record pointer where noted; TEUpdate's rUpdate and
//   TEClick's extend are not used. Point is this port's {h, v}: TEClick uses pt.h.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyTextEdit extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, lg = LongDataType.dataType, u8 = ByteDataType.dataType;
        DataType rect = findType("Rect"), point = findType("Point"), handle = findType("Handle");
        DataType cp = new PointerDataType(CharDataType.dataType, 4, dtm), rectP = new PointerDataType(rect, 4, dtm);

        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "TERec", 0, dtm);
        s.setPackingEnabled(false);
        s.add(rect, rect.getLength(), "viewRect", "the edit field (TENew's rect)");
        s.add(rect, rect.getLength(), "selRect", "top/bottom = field; left = caret / selection start x; right = selection end x");
        s.add(new ArrayDataType(u8, 4, 1, dtm), 4, "unused10", null);
        s.add(sh, 2, "selStart", null);
        s.add(sh, 2, "selEnd", null);
        s.add(new ArrayDataType(u8, 4, 1, dtm), 4, "unused18", null);
        s.add(lg, 4, "caretTime", "gVblCount of the next caret blink (30 VBLs)");
        s.add(sh, 2, "caretState", "1 while the caret line is drawn");
        s.add(sh, 2, "caretMode", "1 = insertion point (blinking caret), 0 = selected range (inverted selRect)");
        s.add(sh, 2, "teLength", null);
        s.add(handle, 4, "hText", "0x29 bytes: up to 40 characters");
        s.setDescription("Cut-down TextEdit record (0x2A bytes; not Apple's 104-byte TERec) - ApplyTextEdit.java");
        DataType te = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (te.getLength() != 0x2A) throw new Exception("TERec is " + te.getLength());
        DataType teP = new PointerDataType(te, 4, dtm);
        TypedefDataType th = new TypedefDataType(new CategoryPath("/Pirates"), "TEHandle", new PointerDataType(teP, 4, dtm), dtm);
        DataType teH = dtm.addDataType(th, DataTypeConflictHandler.REPLACE_HANDLER);
        DataType v = VoidDataType.dataType;

        sig(0x26884L, "TEHideCaret", v, "Draws the caret line (selRect.left, viewRect.top..bottom) in bkColor; caretState = 0.", "te", teP);
        sig(0x268E2L, "TEShowCaret", v, "Draws the caret line in colour 9; caretState = 1.", "te", teP);
        sig(0x2693CL, "TEShowSelection", v, "caretMode 0: InvertRect(selRect); else TEShowCaret.", "te", teP);
        sig(0x26968L, "TEHideSelection", v, "caretMode 0: InvertRect(selRect) again; else TEHideCaret.", "te", teP);
        sig(0x26994L, "TECalcSelection", v, "selRect.left = selRect.right = viewRect.left + TextWidth(text, 0, selStart) - 1, caretMode = 1;\n"
            + "with a range: caretMode = 0 and selRect.right += TextWidth(selStart .. selEnd), or viewRect.right when\n"
            + "selEnd == teLength + 1.", "te", teP);
        sig(0x26A0CL, "TENew", teH, "NewHandle(0x2A), locked: viewRect = selRect top/bottom = rect, selStart = selEnd = teLength = 0,\n"
            + "caretState 0, hText = NewHandle(0x29) (locked), caretTime = gVblCount.", "rect", rectP);
        sig(0x26A90L, "TESetText", v, "Copies min(length, 40) characters (strncpy) into hText; selStart = selEnd = teLength = n;\n"
            + "TECalcSelection.", "text", cp, "length", lg, "hTE", teH);
        sig(0x26AEAL, "TEUpdate", v, "Draws the whole text at (viewRect.left, viewRect.bottom - 1). rUpdate is not used.",
            "rUpdate", rectP, "hTE", teH);
        sig(0x26B28L, "TEActivate", v, "TEShowSelection(*hTE).", "hTE", teH);
        sig(0x26B3EL, "TESetSelect", v, "selStart = selStart; selEnd = min(selEnd, teLength + 1); TECalcSelection. (Words, not longs.)",
            "selStart", sh, "selEnd", sh, "hTE", teH);
        sig(0x26B7CL, "TEIdle", v, "In caret mode: once gVblCount >= caretTime, toggles the caret and sets caretTime += 30.", "hTE", teH);
        sig(0x26BCCL, "TEDeleteSelection", v, "Removes selStart .. selEnd from the text; teLength -= the count.", "te", teP);
        sig(0x26C1AL, "TEInsertChar", v, "Caret: inserts ch at selStart (shifting the tail right, teLength + 1). Range: replaces the\n"
            + "first selected character with ch and deletes the rest.", "ch", sh, "te", teP);
        sig(0x26CACL, "TEEraseFromCaret", v, "Fills (selRect.left, viewRect.top) .. viewRect.bottom-right with bkColor.", "te", teP);
        sig(0x26CE2L, "TEDrawFromCaret", v, "Draws text[selStart .. teLength] at (selRect.left + 1, viewRect.bottom - 1).", "te", teP);
        sig(0x26D32L, "TEKey", sh, "Accepts letters / digits (_ctype & 0x0B), backspace (8), '_' and ' '; returns 1 if handled.\n"
            + "selEnd = min(selEnd, teLength). Backspace in caret mode deletes the character before the caret. Redraws from\n"
            + "the caret and shows the caret (caretMode = 1). No length check: the callers cap it (AskFamilyName 11 characters,\n"
            + "SaveFileSelector 8 for a file name, upper-cased).", "key", sh, "hTE", teH);
        sig(0x26E20L, "TEPixelToChar", sh, "Character index under x, walking CharWidth from viewRect.left + width(text[0]) - 3.",
            "x", sh, "te", teP);
        sig(0x26E76L, "TEClick", v, "If there is text: hides the selection, caret = TEPixelToChar(pt.h), TECalcSelection, TEShowCaret.\n"
            + "extend is not used.", "pt", point, "extend", sh, "hTE", teH);
        sig(0x26EC2L, "TEGetText", handle, "Returns (*hTE)->hText.", "hTE", teH);
        sig(0x26ED4L, "TEDeactivate", v, "TEHideSelection(*hTE).", "hTE", teH);
        sig(0x26EEAL, "TEDispose", v, "Disposes hText and the record.", "hTE", teH);
        println("TERec " + te.getLength() + " bytes");
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    void sig(long at, String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = getFunctionAt(toAddr(at));
        if (!f.getName().equals(name)) throw new Exception("expected " + name + " at " + Long.toHexString(at) + ", found " + f.getName());
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        f.setComment(comment);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
