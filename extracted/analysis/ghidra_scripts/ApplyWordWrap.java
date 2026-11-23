// WordWrapText (0x1a678): text +8, lineCount* +12, firstChoice* +16; returns the widest line (D0.w).
//   Measures every CR-separated line (TextWidthNoCodes). If the widest exceeds 190 px it re-wraps IN PLACE,
//   turning spaces into CRs, at the width in gWrapWidth (0x3755A) or 1.5 x the widest choice line clamped
//   to 116..190; gWrapWidth is reset to 270 afterwards. firstChoice = index of the first line that starts
//   with a space (choice lines are indented), -1 if none.
// DrawWrappedLines (0x1ab6e): box* +8, text +12, lineCount word +16, firstChoice word +18.
//   SetOrigin to the box, draws line i at (10, 14 + 8i); '$n' sets the pen colour to n, except $3 -> 0 and $0 -> 9 (9 = normal text);
//   choice lines whose bit is set in gDisabledChoices (0x3D798, long) are drawn in colour 7.
// Original bug: the calls at 0x1b8fc (AskFamilyName) and 0x26416 (AlertBox) push only box, text, lineCount
// (10 bytes, addaw #10); firstChoice is read from whatever lies above on the caller's stack.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyWordWrap extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType shortp = new PointerDataType(shortT, 4, dtm);
        DataType charp = new PointerDataType(CharDataType.dataType, 4, dtm);
        DataType rect = dtm.getDataType(new CategoryPath("/MacTypes"), "Rect");
        if (rect == null) throw new Exception("run ApplyHandleFunctions.java first");
        DataType rectp = new PointerDataType(rect, 4, dtm);

        sig(0x1A678L, "WordWrapText", shortT, "text", charp, "lineCount", shortp, "firstChoice", shortp);
        sig(0x1AB6EL, "DrawWrappedLines", VoidDataType.dataType, "box", rectp, "text", charp, "lineCount", shortT, "firstChoice", shortT);
        getFunctionAt(toAddr(0x1A678L)).setComment(
            "Measures the CR-separated lines (widths in a 24-entry array, so at most 24 lines). If the widest exceeds 190 px it "
            + "re-wraps IN PLACE (spaces -> CR): with no choice lines all text at gWrapWidth, otherwise only the lines above the "
            + "choices, at 1.5 x the widest choice line clamped to 116..190. Resets gWrapWidth to 270. Returns the widest line "
            + "width; *lineCount = lines; *firstChoice = first line starting with a space (choices are indented), -1 if none.");
        getFunctionAt(toAddr(0x1AB6EL)).setComment(
            "Draws lineCount lines of text inside box: line i at (10, 14 + 8i) relative to the box; '$n' sets the pen colour "
            + "to n ($3 -> 0, $0 -> 9 = normal text); choice lines (i >= firstChoice) with their bit set in gDisabledChoices are greyed (colour 7).");
        for (long a : new long[]{0x1B8FCL, 0x26416L})   // AskFamilyName, AlertBox
            setPreComment(toAddr(a), "BUG (original): DrawWrappedLines is called with only box, text, lineCount (10 bytes pushed); "
                + "firstChoice is read from the caller's stack above the arguments.");

        Object[][] g = {{0x3755AL, "gWrapWidth", shortT, "wrap width for the next WordWrapText (callers set 208/240/256/...); reset to 270 after use"},
                        {0x3D798L, "gDisabledChoices", UnsignedLongDataType.dataType.clone(dtm), "bit i set: choice line i is disabled (drawn grey, not selectable)"}};
        for (Object[] x : g) {
            Address a = toAddr((Long) x[0]);
            DataType t = (DataType) x[2];
            clearListing(a, a.add(t.getLength() - 1));
            createData(a, t);
            Symbol s = getSymbolAt(a);
            if (s != null && s.getSource() != SourceType.DEFAULT) s.setName((String) x[1], SourceType.USER_DEFINED);
            else createLabel(a, (String) x[1], true, SourceType.USER_DEFINED);
            setEOLComment(a, (String) x[3]);
            println(getSymbolAt(a) + " / " + t.getName());
        }
    }

    void sig(long addr, String name, DataType ret, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
