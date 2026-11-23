// Batch 4: save-game files, the Hall of Fame and the rest of the load list.
//   WriteSaveHeader(fd, description): 'mPir', word length (incl. NUL), the description (BuildSaveDescription); 0 / -4.
//   ReadSaveHeader(fd): skips tag, length and description; 0 / -2.
//   WriteSaveGame(fd) / ReadSaveGame(fd): the 12 blocks listed in their comments; 0 / -4 resp. 0 / -2.
//   BuildSaveDescription(Handle *out): CStr 0x5A "%s in %s (%u) / %s; %u0 gold pieces." with gPlayerName, the town, the
//     year, the capitalised difficulty word (CSt#7) and gPersonalGold10.
//   HallOfFame(title, score): title -99 = only show it. ReadHallOfFame opens HALL_O_F.AME (read/write) or creates it,
//     gHallOfFameFile = the handle; WriteHallOfFame(fd, title, score) reads the 10 entries (zeroed if short), inserts
//     the player before the first lower score, draws "Pirates! Hall of Fame" (name, CSt#262[title], score; the new
//     entry in colour 4), waits for a click and writes the table back if it changed.
//   HallOfFameEntry (16 bytes): char name[12], short title, short score.
//   DrawFileDescription(infoRect, entry): clears the box and draws entry->line1 / line2 in colour 4 (nothing if NULL).
//   HiliteFileListItem(listRect, item, top, on): row = item->number - top->number; rows 0..11 are recoloured 9 <-> 4.
//   FileListClick(where, listRect, selected, top, count, infoRect): row = (where.v - listRect.top - 2) / 8 clamped to
//     0..11; the entry top->number + row (<= count) becomes *selected (hilite moved, description redrawn).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplySaveFiles extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, v = VoidDataType.dataType, cp = new PointerDataType(CharDataType.dataType, 4, dtm);
        DataType rectP = new PointerDataType(findType("Rect"), 4, dtm), point = findType("Point"), handle = findType("Handle");
        DataType sfeP = new PointerDataType(findType("SaveFileEntry"), 4, dtm), sfePP = new PointerDataType(sfeP, 4, dtm);

        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "HallOfFameEntry", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(CharDataType.dataType, 12, 1, dtm), 12, "name", null);
        s.add(sh, 2, "title", "CSt#262 index");
        s.add(sh, 2, "score", null);
        s.setDescription("HALL_O_F.AME entry (10 per file) - ApplySaveFiles.java");
        DataType hof = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);

        sig("WriteSaveHeader", sh, "Writes 'mPir', the word length (incl. NUL) and the description; 0, or -4 on a write error.",
            "fd", sh, "description", cp);
        sig("ReadSaveHeader", sh, "Reads and skips the tag, length and description; 0, or -2 on a read error.", "fd", sh);
        sigKeep("WriteSaveGame", sh, "fd", sh);
        sigKeep("ReadSaveGame", sh, "fd", sh);
        sig("BuildSaveDescription", v, "*out = CStr 0x5A '%s in %s (%u) / %s; %u0 gold pieces.' with gPlayerName, the town, the year,\n"
            + "the capitalised CSt#7 difficulty word and gPersonalGold10.", "out", new PointerDataType(handle, 4, dtm));
        sig("HallOfFame", v, "ReadHallOfFame, WriteHallOfFame(fd, title, score), close. title -99: only show the table.",
            "title", sh, "score", sh);
        sig("ReadHallOfFame", sh, "EnsureResFileOpen, then open HALL_O_F.AME for read/write, or create it; returns the handle.");
        sig("WriteHallOfFame", sh, "Reads the 10 entries (zeroed if the file is short), inserts the player before the first lower\n"
            + "score unless title == -99, draws 'Pirates! Hall of Fame' (name, CSt#262[title], score; the new entry in colour 4),\n"
            + "waits for a click and writes the table back when it changed.", "fd", sh, "title", sh, "score", sh);
        Function w = getGlobalFunctions("WriteHallOfFame").get(0);
        frameVar(w, -0xA8, "table", new ArrayDataType(hof, 10, 16, dtm));
        sig("DrawFileDescription", v, "Clears infoRect and draws entry->line1 / line2 in colour 4 (nothing more if entry is NULL).",
            "infoRect", rectP, "entry", sfeP);
        sig("HiliteFileListItem", v, "Row item->number - top->number (0..11) of the list recoloured 9 -> 4 (on) or 4 -> 9.",
            "listRect", rectP, "item", sfeP, "top", sfeP, "on", sh);
        sig("FileListClick", v, "Row (where.v - listRect.top - 2) / 8 (0..11) -> entry top->number + row (<= count) becomes *selected:\n"
            + "hilite moved, description redrawn in infoRect.", "where", point, "listRect", rectP, "selected", sfePP, "top", sfeP,
            "count", sh, "infoRect", rectP);

        Address a = toAddr(0x376F0L);
        currentProgram.getListing().clearCodeUnits(a, a.add(1), false);
        createData(a, sh);
        Symbol sym = getSymbolAt(a);
        if (sym != null && sym.getSource() != SourceType.DEFAULT) sym.setName("gHallOfFameFile", SourceType.USER_DEFINED);
        else createLabel(a, "gHallOfFameFile", true, SourceType.USER_DEFINED);
        setEOLComment(a, "HALL_O_F.AME handle while HallOfFame runs, -1 otherwise");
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

    void apply(Function f, DataType ret, Object... ps) throws Exception {
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void sig(String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = getGlobalFunctions(name).get(0);
        apply(f, ret, ps);
        f.setComment(comment);
    }

    void sigKeep(String name, DataType ret, Object... ps) throws Exception { apply(getGlobalFunctions(name).get(0), ret, ps); }
}
