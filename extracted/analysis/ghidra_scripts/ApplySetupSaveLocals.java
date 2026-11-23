// Locals / parameters of the career setup, intro script, ship's log, Hall of Fame and save / load dialog functions.
// Frame offsets below are Ghidra's (fp offset - 4).
// RunIntroScript:    textCount (texts shown: 1st plays good news 1, 2nd good news 2), year (1560 + 20 * gEra),
//                    playerName, cityName (&city->name), fleetWord (CStr treasure fleet / silver train), result
//                    (0xFFFF = running; 0 at script end, 1 = "start over" picked), op (|rawOp|), rawOp (< 0 = clear
//                    the screen first), city (gCityData.cities[setup & 0x3F]); ip = the script pointer
// CheckQuizAnswer:   slot (schedule index walked down while the city equals the previous one), correct
//                    ((slot & 0xF) - 2 * (era & 1) + (slot & 0x10 ? 6 : 18), compared mod 24 with gSetupId - 6)
// ChooseEraAndStart: era (5 = no special period; menu pick + 1 otherwise, 0 stays 0)
// ChooseStartingSetup: menu (CStr + one line per setup), setups[4] (Char resource handles or NULL)
// AskMonth:          h, firstChoice, lineCount (WordWrapText), str (month name), box (8, 88, 258, 165)
// SelectMonthFromGrid: event, hitRect (0, 16, 239, 63 local), cellRect, where, result (-2 = none yet),
//                    hilited (the cell drawn hilited; count + 1 = none), cell (-1 = outside)
// TitleMenu:         again (1 = show the title menu again; RunIntroScript's result), setup
// InitNewCareerRandomState: slot (Random % 29, +2 when > 13 -> 0..13, 16..30)
// LoadMainTables:    otherEra (loop 0..6), res
// main:              retireResult (Retire: < 0 title menu, 0 play on, > 0 quit)
// ShowShipsLog:      text (the whole window), dated (date + entry format), line (final entry), word[8] (header,
//                    month, nation word, captain name), entryText[24] (CSt# 0x80 entry), name[32], format[32]
// ReadHallOfFame:    fd
// WriteHallOfFame:   changed, rowY (44 + 8 * row), box (6, 16, 313, 128), jobName[256], seekPos, tableSize (0xA0)
// BuildSaveDescription: difficulty[32] (capitalised CSt#7 word), desc
// LoadGameDialog / SaveGameDialog: reply, err, retry, fd, created, pt (GlobalToLocal result, unused)
// LoadFileSelector:  cursorHidden, savedFg, selected, top, first, count, choice (-1 none, 0/1 page, 2 cancel,
//                    3 load), infoRect, listRect, dialogRect
// ReadSaveFileInfo:  desc[120], tag ('mPir'), descLen, fh, sfe
// ReadSaveHeader:    desc[256], tag[4], descLen;  WriteSaveHeader: descLen (strlen + 1), tag[4]
// ScanSaveFiles:     head;  DrawFileDescription / DrawFileList: box (rect inset 1);  HiliteFileListItem: rowRect
// DrawLoadDialog / DrawSaveDialog: dirPath[100];  SetupFileDialogButtons: id;  DrawCheckBox: glyph (0xCA / 0xCB)
// OpenResFileWithDiskPrompt: msg[256], fileName, fileNo (fileIndex, 2 -> 0), drive
// PromptInsertDisk(what, drive);  FileErrorAlert(err, fileName)
// Forwarded slots: the decompiler reads some typed slots through register copies, which get their own names:
//   AskMonth text (h), TitleMenu introSetup (setup), LoadMainTables mainRes (res), LoadGameDialog file (fd),
//   SaveGameDialog file / isCreated (fd / created), LoadFileSelector fgColor / cursorLevel (savedFg / cursorHidden),
//   OpenResFileWithDiskPrompt resNo / diskDrive / resName (fileNo / drive / fileName).
// Register variables must not be committed on D0 at a GEMDOS trap: that replaced the CALLOTHER_OVERRIDE_CALL
// reference (Dgetdrv at 0x25A58 and 0x26702); restoreTrap puts it back.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplySetupSaveLocals extends GhidraScript {
    DataTypeManager dtm;
    DataType S = ShortDataType.dataType, US = UnsignedShortDataType.dataType, C = CharDataType.dataType,
             B = ByteDataType.dataType, L = LongDataType.dataType;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType handle = findType("Handle"), point = findType("Point"), rect = findType("Rect");
        DataType city = findType("City"), ev = findType("EventRecord"), reply = findType("SaveReply");
        DataType sfe = findType("SaveFileEntry"), charSetup = findType("CharSetup");
        DataType charp = ptr(C), sfep = ptr(sfe);
        Function f;

        f = fn("RunIntroScript");
        set(f, -0x2e, "textCount", S, "texts shown so far: the 1st plays good news 1, the 2nd good news 2");
        set(f, -0x20, "year", S, "1560 + 20 * gEra (%u)");
        set(f, -0x1e, "playerName", charp, "gPlayerName (%s)");
        set(f, -0x1a, "cityName", charp, "&city->name (%s)");
        set(f, -0x16, "fleetWord", handle, "CStr treasure fleet / silver train (setup & 0x40) (%h)");
        set(f, -0x0e, "result", US, "0xFFFF while running; 0 at a 0 opcode, 1 = 'start over' picked (CStr unpromising menu 0)");
        set(f, -0x0c, "op", C, "|rawOp|: 'a' melee, '2'..'7' picture ('4' -> 22), ')' month, '*' half + check, 6 start-over menu, else CStr text");
        set(f, -0x0a, "rawOp", C, "script byte; < 0 clears the screen before a picture; 0 ends");
        set(f, -0x08, "city", ptr(city), "gCityData.cities[setup & 0x3F]: the quiz town");
        renames(f, "psVar4", "ip", "uVar3", "script");

        f = fn("CheckQuizAnswer");
        set(f, -0x08, "correct", S, "(slot & 0xF) - 2 * (gEra & 1) + (slot & 0x10 ? 6 : 18); right if == (gSetupId - 6) mod 24");
        set(f, -0x06, "slot", US, "gQuizIndex walked down while the route city equals the previous byte");

        f = fn("ChooseEraAndStart");
        set(f, -0x0a, "era", S, "5 (no special period) or the CStr period pick, + 1 unless 0");

        f = fn("ChooseStartingSetup");
        set(f, -0x18, "menu", handle, "CStr nationality question + one line per setup");
        set(f, -0x14, "setups", new ArrayDataType(ptr(ptr(charSetup)), 4, 4), "Char resource handles, NULL for CHAR_NONE");
        renames(f, "iVar3", "i", "sVar2", "choice", "ppCVar1", "res");

        f = fn("AskMonth");
        set(f, -0x54, "h", handle, "CStr 'carefully consult'");
        set(f, -0x50, "firstChoice", S, "WordWrapText");
        set(f, -0x4e, "lineCount", S, "WordWrapText");
        set(f, -0x0c, "box", rect, "(8, 88, 258, 165), then inset (4, 7) for the grid");
        renames(f, "h_00", "text");   // the decompiler keeps h in a register (a frame name collides with HLock's h)

        f = fn("SelectMonthFromGrid");
        set(f, -0x2e, "event", ev, "GetNextEventHotkeys");
        set(f, -0x1e, "hitRect", rect, "(0, 16, 239, 63) in grid-local coordinates");
        set(f, -0x16, "cellRect", rect, "GetMonthCellRect");
        set(f, -0x0e, "where", point, "event.where, LocalToGlobal");
        set(f, -0x0a, "result", S, "-2 until a click on a cell, then the month 0..11");
        set(f, -0x08, "hilited", S, "the cell drawn hilited; count + 1 = none");
        set(f, -0x06, "cell", S, "(where.h / 120) * 6 + where.v / 8 - 2, -1 outside hitRect");

        f = fn("TitleMenu");
        set(f, -0x08, "again", S, "1 = show the title menu again; 0 after a load; RunIntroScript's result");
        set(f, -0x06, "setup", US, "InitNewCareerRandomState: quiz town | 0x40 silver train");
        renames(f, "setup_00", "introSetup");

        f = fn("InitNewCareerRandomState");
        set(f, -0x06, "slot", US, "Random % 29, + 2 when > 13 (0..13, 16..30) -> gQuizIndex");
        renames(f, "iVar3", "i", "pCVar3", "city");

        f = fn("LoadMainTables");
        set(f, -0x0a, "otherEra", S, "0..6 except 1 and era: purged");
        set(f, -0x08, "res", handle, "Main resource");
        renames(f, "ppcVar1", "mainRes");

        f = fn("main");
        set(f, -0x06, "retireResult", S, "Retire: < 0 title menu, 0 play on, > 0 quit");
        renames(f, "uVar2", "crc");

        f = fn("ShowShipsLog");
        set(f, -0x70, "text", handle, "window text: header + entries");
        set(f, -0x6c, "dated", handle, "format with month, day and the entry text");
        set(f, -0x68, "line", handle, "the entry with its arguments (== dated for kinds without)");
        set(f, -0x64, "word", chars(8), "header, month, nation / relative word, captain name (longer ones run into entryText)");
        set(f, -0x5c, "entryText", chars(24), "CSt# 0x80 entry text");
        set(f, -0x44, "name", chars(32), "rank title, ship type (lower-cased), nation name");
        set(f, -0x24, "format", chars(32), "CSt# 0x80 item 0: the date format");
        renames(f, "iVar9", "shown", "iVar6", "i", "bVar2", "notNews", "pLVar7", "e", "iVar8", "dayOfMonth", "uVar5", "idx", "CVar6", "list", "uVar4", "crc");

        f = fn("ReadHallOfFame");
        set(f, -0x06, "fd", S, "HALL_O_F.AME, opened or created");

        f = fn("WriteHallOfFame");
        set(f, -0x1b4, "changed", S, "1 when the player was inserted -> written back");
        set(f, -0x1b2, "rowY", S, "44 + 8 * row");
        set(f, -0x1b0, "box", rect, "(6, 16, 313, 128)");
        set(f, -0x1a8, "jobName", chars(256), "CSt#262[title]");
        set(f, -0x08, "seekPos", S, "lseek result, unused");
        set(f, -0x06, "tableSize", S, "0xA0 = 10 * 16");
        renames(f, "lVar4", "newPos", "local_D7_52", "i", "bVar1", "inserted", "pHVar4", "p", "pHVar5", "src");

        f = fn("BuildSaveDescription");
        set(f, -0x28, "difficulty", chars(32), "CSt#7 difficulty word, capitalised");
        set(f, -0x08, "desc", handle, "the formatted CStr 0x5A");
        renames(f, "iVar4", "year");

        f = fn("LoadGameDialog");
        set(f, -0x20, "reply", reply, "LoadFileSelector");
        set(f, -0x0e, "err", S, "-1 open failed, else ReadSaveHeader / ReadSaveGame");
        set(f, -0x0c, "retry", S, "FileErrorAlert: 1 = Try again");
        set(f, -0x0a, "fd", S, "open(reply.name, 0)");
        set(f, -0x08, "pt", point, "(10, 10) GlobalToLocal, unused");
        renames(f, "fd_00", "file");

        f = fn("SaveGameDialog");
        set(f, -0x14, "fd", S, "creat(reply.name, 1)");
        set(f, -0x12, "created", S, "1 once creat succeeded: an error then closes and unlinks the file");
        set(f, -0x0c, "pt", point, "(50, 50) GlobalToLocal, unused");
        renames(f, "iVar2", "file", "bVar1", "isCreated");   // file: strlen(gSaveFileName), then the creat handle

        f = fn("LoadFileSelector");
        set(f, -0xb0, "cursorHidden", S, "GetCursorLevel() < 0: shown for the dialog, hidden again after");
        set(f, -0xae, "savedFg", S, "gThePort->fgColor, restored");
        set(f, -0xac, "selected", sfep, "the selected entry (FileListClick)");
        set(f, -0xa8, "top", sfep, "the first entry shown (FileListPage)");
        set(f, -0xa4, "first", sfep, "ScanSaveFiles list head (FreeFileList)");
        set(f, -0xa0, "count", S, "ScanSaveFiles");
        set(f, -0x9e, "choice", S, "-1 none, 0 / 1 page, 2 Cancel, 3 Load");
        set(f, -0x1c, "infoRect", rect, "DrawLoadDialog 'Game Information' box");
        set(f, -0x14, "listRect", rect, "DrawLoadDialog file list");
        set(f, -0x0c, "dialogRect", rect, "DrawLoadDialog");
        dropRegVar(f, "wantDrive"); dropRegVar(f, "curDrive");   // a committed D0 variable hides the GEMDOS trap result
        restoreTrap(0x25a58L, 0xf00164L);
        renames(f, "sVar1", "fgColor", "sVar3", "cursorLevel");   // lVar2 / lVar5 (Dgetdrv D0 / D3) stay unnamed

        f = fn("ReadSaveFileInfo");
        set(f, -0x88, "desc", chars(120), "description read with descLen, unbounded");
        set(f, -0x10, "tag", L, "must be 'mPir'");
        set(f, -0x0c, "descLen", S, "word from the file (incl. NUL)");
        renames(f, "pcVar3", "dst", "bVar5", "ok");
        renames(f, "pcVar3", "src", "bVar4", "ok", "pSVar2", "p");

        f = fn("ReadSaveHeader");
        set(f, -0x10a, "desc", chars(256), "description, skipped (descLen unbounded)");
        set(f, -0x0a, "tag", chars(4), "'mPir', not checked");
        set(f, -0x06, "descLen", S, "word from the file");

        f = fn("WriteSaveHeader");
        set(f, -0x0a, "descLen", S, "strlen(description) + 1");
        set(f, -0x08, "tag", chars(4), "'mPir'");

        f = fn("ScanSaveFiles");
        set(f, -0x08, "head", sfep, "sorted list head");
        renames(f, "pSVar2", "node", "iVar2", "n");

        f = fn("DrawFileDescription");
        set(f, -0x0c, "box", rect, "infoRect inset 1");
        renames(f, "sVar1", "savedFg");
        renames(f, "sVar1", "top");

        f = fn("DrawFileList");
        set(f, -0x0c, "box", rect, "listRect inset 1");
        renames(f, "iVar1", "rows");

        f = fn("HiliteFileListItem");
        set(f, -0x0c, "rowRect", rect, "listRect.left + 1 .. right - 1, top + 8 * row + 2 .. + 8");
        renames(f, "iVar1", "row");

        for (String n : new String[] {"DrawLoadDialog", "DrawSaveDialog"}) {
            f = fn(n);
            set(f, -0x68, "dirPath", chars(100), "GetCurrentDirPath");
            renames(f, "iVar1", "left");
        }

        f = fn("SetupFileDialogButtons");
        set(f, -0x06, "id", S, "button ids 0..3");
        renames(f, "iVar1", "coord");

        f = fn("DrawCheckBox");
        set(f, -0x06, "glyph", new ArrayDataType(B, 2, 1), "0xCB checked, 0xCA not");

        f = fn("OpenResFileWithDiskPrompt");
        set(f, -0x10c, "msg", chars(256), "hard-disk alert text");
        set(f, -0x0c, "fileName", charp, "gResFileNames[fileNo]");
        set(f, -0x08, "fileNo", S, "fileIndex, 2 -> 0; also the drive with two floppies");
        set(f, -0x06, "drive", S, "0 with one floppy, else fileNo");
        renames(f, "sVar2", "found");
        dropRegVar(f, "wantDrive"); dropRegVar(f, "curDrive");
        restoreTrap(0x26702L, 0xf00164L);
        renames(f, "drive_00", "resNo", "drive_01", "diskDrive", "name", "resName", "sVar2", "found");

        f = fn("PromptInsertDisk");
        param(f, 0, "what", charp, "disk description, e.g. 'a disk with saved games'");
        param(f, 1, "drive", charp, "gDriveNames[d]");

        f = fn("FileErrorAlert");
        param(f, 0, "err", S, "-4 write, -3 create, -2 read, -1 open, else 'Disk Error'");
        param(f, 1, "fileName", charp, "appended to the message");
        renames(f, "sVar1", "button");
        println("setup / save locals typed");
    }

    Function fn(String n) { return getGlobalFunctions(n).get(0); }
    DataType chars(int n) { return new ArrayDataType(C, n, 1); }
    DataType ptr(DataType t) { return new PointerDataType(t, 4, dtm); }
    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getCategoryPath().getPath().startsWith("/Pirates")) return t;
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    void dropRegVar(Function f, String name) throws Exception {
        for (Variable o : f.getLocalVariables())
            if (o.getName().equals(name) && !o.isStackVariable()) f.removeVariable(o);
    }
    void param(Function f, int i, String name, DataType t, String cmt) throws Exception {
        Parameter p = f.getParameter(i);
        if (!p.getName().equals(name)) p.setName(name, SourceType.USER_DEFINED);
        p.setDataType(t, SourceType.USER_DEFINED);
        p.setComment(cmt);
    }
    // All register renames of one function from ONE decompile (each decompile renumbers the generated names).
    // A pair whose target name already exists is skipped, so a re-run cannot hit a renumbered variable.
    void renames(Function f, String... pairs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Map<String, HighSymbol> byName = new java.util.HashMap<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); byName.put(h.getName(), h); }
        for (int i = 0; i < pairs.length; i += 2) {
            String from = pairs[i], to = pairs[i + 1];
            if (byName.containsKey(to) || !byName.containsKey(from)) continue;
            try { HighFunctionDBUtil.updateDBVariable(byName.get(from), to, null, SourceType.USER_DEFINED); }
            catch (Exception e) { println(f.getName() + ": " + from + " -> " + to + " failed: " + e.getMessage()); }
        }
    }
    // An earlier run committed D0 variables at two Dgetdrv traps, which replaced their override references.
    void restoreTrap(long site, long stub) throws Exception {
        ghidra.program.model.symbol.ReferenceManager rm = currentProgram.getReferenceManager();
        ghidra.program.model.address.Address a = toAddr(site);
        for (ghidra.program.model.symbol.Reference r : rm.getReferencesFrom(a))
            if (r.getReferenceType() == ghidra.program.model.symbol.RefType.CALLOTHER_OVERRIDE_CALL) return;
        for (ghidra.program.model.symbol.Reference r : rm.getReferencesFrom(a)) rm.delete(r);
        ghidra.program.model.symbol.Reference r = rm.addMemoryReference(a, toAddr(stub),
            ghidra.program.model.symbol.RefType.CALLOTHER_OVERRIDE_CALL, SourceType.USER_DEFINED, -1);
        rm.setPrimary(r, true);
        println("restored the Dgetdrv override at " + a);
    }
    void set(Function f, int off, String name, DataType t, String cmt) throws Exception {
        StackFrame fr = f.getStackFrame();
        // an older register / hash variable with this name (e.g. SaveGameDialog fd on D0w) gives way to the stack slot
        for (Variable o : f.getLocalVariables())
            if (o.getName().equals(name) && !o.isStackVariable()) { println(f.getName() + ": removed " + o.getVariableStorage() + " " + name); f.removeVariable(o); }
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception(f.getName() + " " + name + ": offset " + off + " inside " + v.getName());
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); if (!v.getName().equals(name)) v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }
}
