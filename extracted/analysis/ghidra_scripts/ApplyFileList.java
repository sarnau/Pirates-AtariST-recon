// The save-file list and the load selector (see ApplyFileDialogs.java for SaveFileEntry, DrawFileList, ScanSaveFiles).
//
// short FileExists(char *name) 0x259BC - Fsetdta(local 0x2E-byte DTA), Fsfirst(name, 0): 1 if found, else 0.
// SaveFileEntry *ReadSaveFileInfo(char *dta, short withInfo) 0x25710 - opens dta + 0x1E (the DTA file name), requires the
//   4-byte tag 'mPir', NewPtr(0x74) zeroed, name = the file name; withInfo: reads a word length and that many bytes of
//   description, line1 = up to the first CR, line2 = the rest (no bounds). NULL if not a save file.
// void InsertFileSorted(SaveFileEntry **head, SaveFileEntry *node) 0x258BC - strcmp-sorted insert into the doubly
//   linked list (prev +0x6A, next +0x6E).
// void FileListPage(short dir, Rect *listRect, Button *buttons, SaveFileEntry **top, SaveFileEntry *selected,
//   short count, SaveFileEntry *first) 0x25644 - dir 0 = page up, 1 = page down by 11 lines: new top number =
//   top->number -/+ 11, clamped to 1 .. count - 11; buttons[0] (Page Up) dimmed at the start, buttons[1] (Page Down)
//   dimmed at the end; walks from first to that number, DrawFileList, re-hilites selected, *top = that node.
// void LoadFileSelector(char *prompt, SaveReply *reply) 0x259E8 - "a disk with saved games" (floppy: PromptInsertDisk
//   and drive select), DrawLoadDialog, SetupFileDialogButtons(buttons, ..., 3), ScanSaveFiles(&count, 1) with
//   descriptions, DrawFileList + DrawFileDescription of the first, its line hilited. Load is the default (flags 1) when
//   there are files, Cancel otherwise; page buttons hidden for <= 12 files. Click in the list -> FileListClick (select,
//   description); Return = the default button. 2 Cancel: good = 0; 3 Load: reply->name = the selected entry's name,
//   good = 1. FreeFileList at the end. Caller: the load path, prompt at 0x3772E.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyFileList extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, cp = new PointerDataType(CharDataType.dataType, 4, dtm);
        DataType rectP = new PointerDataType(findType("Rect"), 4, dtm), button = findType("Button");
        DataType sfeP = new PointerDataType(findType("SaveFileEntry"), 4, dtm), sfePP = new PointerDataType(sfeP, 4, dtm);
        DataType replyP = new PointerDataType(findType("SaveReply"), 4, dtm), v = VoidDataType.dataType;

        sig(0x259BCL, "FileExists", sh, "Fsetdta(local DTA) + Fsfirst(name, 0): 1 if the file exists, else 0.", "name", cp);
        sig(0x25710L, "ReadSaveFileInfo", sfeP, "Opens the DTA's file (dta + 0x1E); needs tag 'mPir'. New 0x74-byte node with the name and,\n"
            + "if withInfo, the description (word length + text: line1 up to CR, line2 the rest; no bounds). NULL if not a save.",
            "dta", cp, "withInfo", sh);
        sig(0x258BCL, "InsertFileSorted", v, "strcmp-sorted insert into the doubly linked list.", "head", sfePP, "node", sfeP);
        sig(0x25644L, "FileListPage", v, "dir 0 up / 1 down by 11 lines (top number clamped to 1 .. count - 11), dims Page Up / Page Down\n"
            + "at the ends, redraws the list from the new top, re-hilites selected, *top = the new top node.",
            "dir", sh, "listRect", rectP, "buttons", new PointerDataType(button, 4, dtm), "top", sfePP, "selected", sfeP,
            "count", sh, "first", sfeP);
        sig(0x259E8L, "LoadFileSelector", v, "Load dialog: list of save files with descriptions (DrawFileDescription, FileListClick), Page\n"
            + "Up / Down, Cancel, Load (default when there are files). Load: reply->name = selected name, good = 1; Cancel: 0.",
            "prompt", cp, "reply", replyP);
        frameVar(getFunctionAt(toAddr(0x259E8L)), -0x9C, "buttons", new ArrayDataType(button, 4, button.getLength(), dtm));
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
        for (int o = off; o < off + t.getLength(); o++) { Variable var = fr.getVariableContaining(o); if (var != null) fr.clearVariable(var.getStackOffset()); }
        fr.createVariable(name, off, t, SourceType.USER_DEFINED);
    }

    void sig(long at, String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = getFunctionAt(toAddr(at));
        if (!f.getName().equals(name)) throw new Exception("expected " + name + ", found " + f.getName());
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        f.setComment(comment);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
