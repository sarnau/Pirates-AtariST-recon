// File-dialog helpers, the disk prompts and the critical-error handler.
//
// SaveFileEntry (0x74, NewPtr in ReadSaveFileInfo; sorted doubly linked list from ScanSaveFiles):
//   +0x00 name[15] (DTA file name), +0x0F line1[45] (description up to CR), +0x3C line2[46] (the rest),
//   +0x6A prev, +0x6E next, +0x72 short number (1-based). ReadSaveFileInfo does not bound the description (<= 120
//   bytes read): a foreign .PIR with long lines would overwrite line2 and the links.
//
// void DrawFileList(Rect *listRect, SaveFileEntry *first) 0x2539C - clears listRect inset by 1 and draws up to 12 names
//   from first, 8 pixels apart (x = left + 3, y = top + 7). (D0 = 0 on return; callers ignore it.)
// void SetupFileDialogButtons(Button *buttons, Rect *dialogRect, Rect *listRect, short mode) 0x25272 - titles "Page Up",
//   "Page Down", "Cancel", mode 3 "Load" / else "Save"; buttons 0, 1 and 3 at x = list.right + 6 .. + 0x54, page up at
//   the list top, page down at its bottom, Load/Save and Cancel (0x4E wide, left of it) 16 high above dialog.bottom;
//   SetButtonList(buttons, 4), ids 0..3. Callers: LoadFileSelector (3), SaveFileSelector (4).
// void DrawLoadDialog(char *title, Rect *dialogRect, Rect *listRect, Rect *infoRect) 0x24EF6 - the load counterpart of
//   DrawSaveDialog: frame (0xF,2)-(0x130,0xC5), title, current directory, "Saved games in this directory" list
//   (h, 0x2B)-(left + 0x7C, 0x8D), "Game Information" box (h, 0x9A)-(right - 4, 0xAC).
// void ShowCenteredMessage(char *msg) 0x26782 - one-line box centred at x 0x9E, y 0x50..0x66, random frame:
//   "Saving game..." (SaveGameDialog), "Loading game..." (load).
// long DiskErrorAlert(short err, short drive) 0x26830 - the TOS critical-error handler (etv_critic 0x101, installed by
//   InitSystem with BIOS Setexc; old vector in gOldCriticHandler). err -13 (write protected) -> "This disk is write
//   protected...", anything else -> "This drive is not responding...", AlertBox with "Continue", then returns 0x10000
//   = retry. gGemdosKeyPoll is cleared around the alert: GetOSEvent must not call GEMDOS inside the handler (GEMDOS
//   is not re-entrant).
// short OpenResFileWithDiskPrompt(short fileIndex) 0x26636 - waits until gResFileNames[fileIndex] (index 2 -> file 0)
//   exists (FileExists). Hard-disk mode (gDriveMode 2): AlertBox "Can't open the resource file NAME on the hard disk.
//   Copy it ... PIRATES.PRG" / Quit -> QuitToDesktop, exit(1). Floppy modes: select the drive (mode 1, two drives:
//   disk B in B:) and PromptInsertDisk(gDiskNames[fileIndex], gDriveNames[drive]) (Dgetdrv / Dsetdrv via the GEMDOS
//   stubs of ApplyGemdosBiosStubs.java).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyFileDialogs extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, lg = LongDataType.dataType, ch = CharDataType.dataType;
        DataType cp = new PointerDataType(ch, 4, dtm), rectP = new PointerDataType(findType("Rect"), 4, dtm);
        DataType buttonP = new PointerDataType(findType("Button"), 4, dtm), v = VoidDataType.dataType;

        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "SaveFileEntry", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(ch, 15, 1, dtm), 15, "name", "file name (DTA)");
        s.add(new ArrayDataType(ch, 45, 1, dtm), 45, "line1", "description up to the first CR");
        s.add(new ArrayDataType(ch, 46, 1, dtm), 46, "line2", "rest of the description");
        DataType sfeP0 = new PointerDataType(s, 4, dtm);
        s.add(sfeP0, 4, "prev", null);
        s.add(sfeP0, 4, "next", null);
        s.add(sh, 2, "number", "1-based position in the list");
        s.setDescription("Save-file list node (0x74 bytes, ReadSaveFileInfo / ScanSaveFiles) - ApplyFileDialogs.java");
        DataType sfe = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (sfe.getLength() != 0x74) throw new Exception("SaveFileEntry is " + sfe.getLength());
        DataType sfeP = new PointerDataType(sfe, 4, dtm);

        sig(0x2539CL, "DrawFileList", v, "Clears listRect (inset 1) and draws up to 12 file names from first, 8 pixels apart.",
            "listRect", rectP, "first", sfeP);
        sig(0x25272L, "SetupFileDialogButtons", v, "Titles Page Up / Page Down / Cancel / Load (mode 3) or Save, places them right of the\n"
            + "list and above the dialog bottom, SetButtonList(buttons, 4), ids 0..3.",
            "buttons", buttonP, "dialogRect", rectP, "listRect", rectP, "mode", sh);
        sig(0x24EF6L, "DrawLoadDialog", v, "Load selector: frame, title, current directory, saved-games list box and 'Game Information' box.",
            "title", cp, "dialogRect", rectP, "listRect", rectP, "infoRect", rectP);
        sig(0x26782L, "ShowCenteredMessage", v, "One-line framed box centred at x 0x9E, y 0x50..0x66 ('Saving game...', 'Loading game...').",
            "msg", cp);
        sig(0x26830L, "DiskErrorAlert", lg, "TOS critical-error handler (etv_critic, BIOS Setexc 0x101 in InitSystem): err -13 'This disk is\n"
            + "write protected...', else 'This drive is not responding...'; AlertBox 'Continue'; returns 0x10000 = retry.\n"
            + "gGemdosKeyPoll is 0 meanwhile (GEMDOS is not re-entrant).", "err", sh, "drive", sh);
        sig(0x26636L, "OpenResFileWithDiskPrompt", sh, "Waits until gResFileNames[fileIndex] exists (2 = file 0, asking for the boot disk).\n"
            + "Hard disk: 'Can't open the resource file ...' and quit. Floppy: drive select and PromptInsertDisk(gDiskNames[i],\n"
            + "gDriveNames[drive]). Returns FileExists's result.", "fileIndex", sh);
        sig(0x25932L, "ScanSaveFiles", sfeP, "Fsfirst/Fsnext over *.PIR: ReadSaveFileInfo + InsertFileSorted for each, numbers the nodes,\n"
            + "*count = their number; returns the first node.", "count", new PointerDataType(sh, 4, dtm), "withInfo", sh);
        sig(0x2588CL, "FreeFileList", v, "DisposePtr on every node.", "first", sfeP);

        array(0x377EAL, "gDriveNames", cp, 2, "\"A:\", \"B:\" (PromptInsertDisk)");
        array(0x377F2L, "gDiskNames", cp, 3, "game disk A, game disk B, the disk that you booted from");
        array(0x377FEL, "gResFileNames", cp, 2, "\"APIRATES.REZ\", \"BPIRATES.REZ\"");
        global(0x37BA8L, "gGemdosKeyPoll", sh, "GetOSEvent polls the keyboard via GEMDOS when its queue is empty; 0 inside DiskErrorAlert");
        global(0x37D9AL, "gOldCriticHandler", new PointerDataType(v, 4, dtm), "etv_critic before InitSystem's Setexc(0x101, DiskErrorAlert)");
        setPreComment(toAddr(0x1D45EL), "Setexc(0x101 etv_critic, DiskErrorAlert) (BIOS 5); the old vector -> gOldCriticHandler.\n"
            + "Shown as Setexc(...) through the BIOS stub (ApplyGemdosBiosStubs.java).");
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
        if (!f.getName().equals(name)) throw new Exception("expected " + name + ", found " + f.getName());
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        f.setComment(comment);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void array(long at, String name, DataType el, int n, String comment) throws Exception {
        global(at, name, new ArrayDataType(el, n, el.getLength(), dtm), comment);
    }

    void global(long at, String name, DataType t, String comment) throws Exception {
        Address a = toAddr(at);
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setEOLComment(a, comment);
    }
}
