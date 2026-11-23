// short AlertBox(short h, short v, char *text, char *button0, char *button1)  0x262ce (h +8, v +10, text +12, +16, +20)
//   Modal message box at (h, v): width = max(wrapped text width, 160) + 20, height = lines * 8 + 38; the screen under
//   it is saved in the sprite offscreen bitmap and restored afterwards. Two Buttons on the stack (Button buttons[2]):
//   [0] id 0 at the bottom left (left + 10 .. left + 88), title button0, hidden when button0 is NULL;
//   [1] id 1 at the bottom right (right - 88 .. right - 10), title button1, default (double frame).
//   Waits for a click on a button (clicks outside the box beep) or Return (= 1). Returns the button id (0 / 1).
//   Animations are paused and the arrow cursor shown while it is up; the caller's button list is saved and restored.
// Also: void LocalToGlobal(Point *pt) 0x2812c, void GlobalToLocal(Point *pt) 0x2814e.
// Button list: Button *gButtonList 0x37E70, short gButtonCount 0x37B74;
//   short GetButtonList(Button **list), void SetButtonList(Button *list, short count), void ClearButtonList(void),
//   void DrawButtonList(void), short FindAndTrackButton(Point pt) (id of the button released on, -1 for none).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyAlertBox extends GhidraScript {
    DataTypeManager dtm;

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType d : l) if (!(d instanceof Pointer)) return d;
        throw new Exception(n + " missing");
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType, voidT = VoidDataType.dataType;
        DataType charP = new PointerDataType(CharDataType.dataType, 4, dtm);
        DataType btn = findType("Button"), pt = findType("Point"), bm = findType("BitMap"), rect = findType("Rect");
        DataType btnP = new PointerDataType(btn, 4, dtm);

        sig(0x262CEL, "AlertBox", shortT, "Modal message box at (h, v) with the wrapped text and up to two buttons: "
            + "buttons[0] (id 0, bottom left, title button0; hidden when button0 is NULL) and buttons[1] (id 1, bottom right, "
            + "title button1, default). Size max(text width, 160) + 20 by lines * 8 + 38; the screen under it is saved in the "
            + "sprite offscreen bitmap and restored. Animations paused, arrow cursor shown, the caller's button list saved "
            + "and restored. Waits for a button (a click outside the box beeps) or Return (= 1); returns the button id.",
            "h", shortT, "v", shortT, "text", charP, "button0", charP, "button1", charP);
        sig(0x27ADCL, "GetButtonList", shortT, null, "list", new PointerDataType(btnP, 4, dtm));
        sig(0x27AF4L, "SetButtonList", voidT, null, "list", btnP, "count", shortT);
        sig(0x27B0CL, "ClearButtonList", voidT, null);
        sig(0x27B1AL, "DrawButtonList", voidT, "Draws every button of gButtonList (DrawButton).");
        sig(0x27B50L, "FindAndTrackButton", shortT, "For the first visible, enabled button of gButtonList under pt (ButtonHit): "
            + "TrackButton; returns its id when released inside, else -1.", "pt", pt);

        DataType ptP = new PointerDataType(pt, 4, dtm);
        sig(0x2812CL, "LocalToGlobal", voidT, "Converts *pt from local to screen coordinates (adds gOriginH / gOriginV).", "pt", ptP);
        sig(0x2814EL, "GlobalToLocal", voidT, "Converts *pt from screen to local coordinates (subtracts gOriginH / gOriginV).", "pt", ptP);
        glob(0x37E70L, "gButtonList", btnP, "current button array (SetButtonList)");
        glob(0x37B74L, "gButtonCount", shortT, "buttons in gButtonList");

        Function f = getFunctionAt(toAddr(0x262CEL));
        StackFrame fr = f.getStackFrame();
        local(fr, -0x56, "buttons", new ArrayDataType(btn, 2, 0x20, dtm));
        local(fr, -0x5A, "savedList", btnP);
        local(fr, -0x5C, "savedCount", shortT);
        local(fr, -0x5E, "result", shortT);
        local(fr, -0x60, "savedColor", shortT);
        local(fr, -0x16, "box", rect);
        local(fr, -0x6E, "save", bm);
        local(fr, -0x72, "savePtr", new PointerDataType(bm, 4, dtm));
        local(fr, -0x0C, "lineCount", shortT);
        local(fr, -0x0E, "lastLineWidth", shortT);
        local(fr, -0x08, "textWidth", shortT);
        local(fr, -0x06, "width", shortT);
        local(fr, -0x0A, "height", shortT);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void local(StackFrame fr, int off, String name, DataType t) throws Exception {
        for (int o = off; o < off + t.getLength(); o++) {
            Variable w = fr.getVariableContaining(o);
            if (w != null) fr.clearVariable(w.getStackOffset());
        }
        Variable v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        println("AlertBox local " + v.getName() + " " + v.getDataType().getName() + " @ " + v.getStackOffset());
    }

    void glob(long a, String name, DataType t, String c) throws Exception {
        clearListing(toAddr(a), toAddr(a + t.getLength() - 1));
        createData(toAddr(a), t);
        createLabel(toAddr(a), name, true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(a), c);
    }

    void sig(long addr, String name, DataType ret, String comment, Object... params) throws Exception {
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
        if (comment != null) {
            StringBuilder keep = new StringBuilder();
            String old = f.getComment();
            if (old != null) for (String line : old.split("\n")) if (line.startsWith("Named:")) keep.append("\n").append(line);
            f.setComment(comment + keep);
        }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
