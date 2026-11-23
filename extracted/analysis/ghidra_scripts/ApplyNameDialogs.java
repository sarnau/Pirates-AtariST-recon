// The two text-entry dialogs that use the TE field (ApplyTextEdit.java): AskFamilyName and SaveFileSelector.
//
// void AskFamilyName(char *name) 0x1B85C - called with gPlayerName (0x3E4FA). CStr 0x85 "What is your family name
//   (Smith, Jones, etc.)?" in a frame (colour 9) at (0x28, 0x50), a Continue button (CStr 0x43), a framed TE field
//   preset to CStr 0x42 "Incognito" and fully selected (TESetSelect 0, 50). Keys: Return / Enter (3) end; a printable
//   key is refused with SysBeep once the name has 11 characters (unless a range is selected); TEKey otherwise.
//   Clicks: the button (TrackSingleButton) ends, the field gets TEClick. The name (teLength characters) is copied to
//   name and terminated. BUG (existing pre-comment): DrawWrappedLines gets only 3 of its 4 arguments, so firstChoice
//   is whatever lies on the stack above them.
//
// void SaveFileSelector(char *prompt, char *defaultName, SaveReply *reply) 0x25CB2 - SaveGameDialog's file box with
//   prompt "Enter a name for the saved game" and defaultName = gSaveFileName. Floppy mode: PromptInsertDisk and drive
//   select (see the existing pre-comment). DrawSaveDialog / SetupFileDialogButtons(buttons, ..., 4); the TE field gets
//   defaultName up to its '.' (the '.' is overwritten with 0 in the caller's buffer!), fully selected. File list from
//   ScanSaveFiles (count) in colour 7; buttons[0]/[1] (page up / down) hidden when there are at most 12 files.
//   buttons[3] (Save) is the default (flags 1) with a name, dimmed (2) without; buttons[2] (Cancel) is the default when
//   the name is empty. Keys: Return = the default button; space is ignored; lower case is upper-cased; more than 8
//   characters -> SysBeep. Clicks: field -> TEClick, else FindAndTrackButton. Result 0/1 page the list; 2 Cancel:
//   reply->good = 0; 3 Save: reply->name = text + ".PIR", good = 1, and if FileExists an AlertBox "Replace existing
//   NAME?" (Yes / No) - No goes back to the dialog.
//
// SaveReply (18 bytes, like the Mac SFReply's good / fName): short good, char name[16].
// gSaveFileName (0x37E40, char[16]): the last save name, "SaveGame.PIR" by default (SaveGameDialog).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyNameDialogs extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, ch = CharDataType.dataType;
        DataType cp = new PointerDataType(ch, 4, dtm);

        StructureDataType r = new StructureDataType(new CategoryPath("/Pirates"), "SaveReply", 0, dtm);
        r.setPackingEnabled(false);
        r.add(sh, 2, "good", "1 = save under name, 0 = cancelled");
        r.add(new ArrayDataType(ch, 16, 1, dtm), 16, "name", "file name + \".PIR\"");
        r.setDescription("SaveFileSelector result (like the Mac SFReply good / fName) - ApplyNameDialogs.java");
        DataType reply = dtm.addDataType(r, DataTypeConflictHandler.REPLACE_HANDLER);

        sig(0x1B85CL, "AskFamilyName", "Family-name dialog: CStr 0x85 + Continue (CStr 0x43) + a TE field preset to CStr 0x42 'Incognito'.\n"
            + "Return / Enter or the button end it; at most 11 characters (SysBeep). Copies the text to name (terminated).",
            "name", cp);
        sig(0x25CB2L, "SaveFileSelector", "Save dialog: prompt, a TE field with defaultName up to its '.' (the '.' is overwritten with 0),\n"
            + "the save-file list (paged when > 12 files), Cancel / Save. Names: upper case, no spaces, at most 8 characters.\n"
            + "Save: reply->name = name + \".PIR\", good = 1, 'Replace existing NAME?' if it exists; Cancel: good = 0.",
            "prompt", cp, "defaultName", cp, "reply", new PointerDataType(reply, 4, dtm));

        // SaveGameDialog: short (1 saved, 0 cancelled / error); DrawSaveDialog's parameter names
        Function sg = getFunctionAt(toAddr(0x243AAL));
        sg.updateFunction("__stdcall", new ReturnParameterImpl(sh, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED);
        DataType rectP = new PointerDataType(findType("Rect"), 4, dtm);
        Function ds = getFunctionAt(toAddr(0x25090L));
        ds.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED,
            new ParameterImpl("title", cp, currentProgram), new ParameterImpl("dialogRect", rectP, currentProgram),
            new ParameterImpl("listRect", rectP, currentProgram), new ParameterImpl("fieldRect", rectP, currentProgram));
        println(sg.getPrototypeString(false, false) + " / " + ds.getPrototypeString(false, false));
        // SaveFileSelector: Button buttons[4] at -0x9C (page up, page down, Cancel, Save)
        DataType button = findType("Button");
        frameVar(getFunctionAt(toAddr(0x25CB2L)), -0x9C, "buttons", new ArrayDataType(button, 4, button.getLength(), dtm));
        // SaveGameDialog: SaveReply reply at -0x26
        frameVar(getFunctionAt(toAddr(0x243AAL)), -0x26, "reply", reply);

        Address g = toAddr(0x37E40L);
        currentProgram.getListing().clearCodeUnits(g, g.add(15), false);
        createData(g, new ArrayDataType(ch, 16, 1, dtm));
        Symbol s = getSymbolAt(g);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName("gSaveFileName", SourceType.USER_DEFINED);
        else createLabel(g, "gSaveFileName", true, SourceType.USER_DEFINED);
        setEOLComment(g, "last save file name; \"SaveGame.PIR\" by default (SaveGameDialog)");
        println("ok");
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    void frameVar(Function f, int off, String name, DataType t) throws Exception {
        StackFrame fr = f.getStackFrame();
        for (int o = off; o < off + t.getLength(); o++) { Variable v = fr.getVariableContaining(o); if (v != null) fr.clearVariable(v.getStackOffset()); }
        fr.createVariable(name, off, t, SourceType.USER_DEFINED);
    }

    void sig(long at, String name, String comment, Object... ps) throws Exception {
        Function f = getFunctionAt(toAddr(at));
        if (!f.getName().equals(name)) throw new Exception("expected " + name);
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED, p);
        f.setComment(comment);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
