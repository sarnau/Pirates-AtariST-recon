// ArriveAtTown 0x11294 (game_rules.md 3.9) and DividePlunder 0x10296 (game_rules.md 2.2) locals.
// ArriveAtTown:
//   fp-0x5A welcome      double: (attitude + gReputation[gCityNation] - crew / 100) * (Random() / 65536);
//                        > -0.5 or no fort -> welcome; else the fort fires, and at <= -1 arriving by sea a random ship sinks
//   fp-0x52 word[8]      CStL lines: the fort line, the "town" / "port" word, finally the leave-menu line (4 by sea, 5 on foot)
//   fp-0x4A fortLine[8]  the multi-fort line (CStL line 1 / 9) while word holds the number word
//   fp-0x42 nationAdj[48] gCityNation adjective (CSTL_NATION_ADJ)
//   fp-0x12 choice       the "What will you do?" menu pick (0 sail in, 1 attack, 2 sneak in, 3 leave)
//   fp-0x10 result       0xFF = show the menu again (also after the fort only fires), then returned: 1 enter the town
//                        (welcomed / sneaked in), 0 done (a ship sunk, after AttackTown, a duel, leave)
//   fp-0xE  overland     CITY_OVERLAND town: the inland text lines (6 / 8 / 9) and the other picture
//   fp-0xC  fleetText    Handle: treasure fleet / silver train lines (CStL 2 / 3), or NULL
//   fp-0x8  fortText     Handle: "a fort" / "N forts" line, or NULL without forts
//   fp-0x4  message      Handle: the arrival text (CSTR_ARRIVED_LOVELY)
// The decompiler forwards overland / message / choice through registers: coastal (= !overland), text, sVar5.
// DividePlunder:
//   fp-0x38 word[32]     the mood word (CSTL_ATTITUDE), difficulty names (CSTL_DIFFICULTY)
//   fp-0x18 part         Handle: the "advance a level" line appended to menu
//   fp-0x14 menu         Handle: CSTR_CREW_SWAGGERS_OFF_SQUANDER menu (copied with HandToHand)
//   fp-0x10 choice       menu pick: 1 retire (ConfirmAction END_GAME -> return 0xFF), 2 next difficulty level
//   fp-0xE  mood         min(int(sqrt(share) / 2.3), 3): CSt#10 angry .. happy
//   fp-0xC  amount       first the crew's share int(0.8 * gold10 / crew + 0.5), then the captain's gold10 * (difficulty + 1) / 20
//   fp-0xA  rootShare    double sqrt(share); gFame = (gFame + int(rootShare) + 1) / 2
//   fp-0x2  unused6      set to 1, never read
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyArriveDivideLocals extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType handle = findType(dtm, "Handle");
        Function a = getGlobalFunctions("ArriveAtTown").get(0);
        StackFrame fr = a.getStackFrame();
        set(fr, -0x5e, "welcome", DoubleDataType.dataType, "(attitude + rep - crew/100) * R/65536: > -0.5 welcome, <= -1 by sea a ship sinks");
        set(fr, -0x56, "word", chars(8), "CStL line text; finally the leave-menu line");
        set(fr, -0x4e, "fortLine", chars(8), "multi-fort line");
        set(fr, -0x46, "nationAdj", chars(48), "gCityNation adjective");
        set(fr, -0x16, "choice", ShortDataType.dataType, "0 sail in, 1 attack, 2 sneak in, 3 leave");
        set(fr, -0x14, "result", ByteDataType.dataType, "0xFF = menu again (also after the fort only fires); returned: 1 enter the town (welcome / sneaked in), 0 done (ship sunk, attack, duel, leave)");
        set(fr, -0x12, "overland", CharDataType.dataType, "CITY_OVERLAND town");
        set(fr, -0x10, "fleetText", handle, "treasure fleet / silver train lines, or NULL");
        set(fr, -0x0c, "fortText", handle, "fort line, or NULL");
        set(fr, -0x08, "message", handle, "arrival text");
        renameHigh(a, "dStack_5e", "welcome");
        // The decompiler reads overland through its inverse in a register, and keeps the arrival text in one too
        renameHigh(a, "bVar8", "coastal");
        renameHigh(a, "ppcVar3", "text");

        Function d = getGlobalFunctions("DividePlunder").get(0);
        fr = d.getStackFrame();
        set(fr, -0x3c, "word", chars(32), "mood word, difficulty names");
        set(fr, -0x1c, "part", handle, "advance-a-level line");
        set(fr, -0x18, "menu", handle, "retire / new expedition / advance menu");
        set(fr, -0x14, "choice", ShortDataType.dataType, "1 retire, 2 next difficulty level");
        set(fr, -0x12, "mood", ShortDataType.dataType, "min(int(sqrt(share) / 2.3), 3): CSt#10");
        set(fr, -0x10, "amount", ShortDataType.dataType, "crew share per man, then the captain's share (gold10)");
        set(fr, -0x0e, "rootShare", DoubleDataType.dataType, "sqrt(share)");
        set(fr, -0x06, "unused6", ByteDataType.dataType, "set to 1, never read");
        renameHigh(d, "dStack_e", "rootShare");
        println("ArriveAtTown / DividePlunder locals typed");
    }
    DataType chars(int n) { return new ArrayDataType(CharDataType.dataType, n, 1); }
    DataType findType(DataTypeManager dtm, String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    void renameHigh(Function f, String from, String to) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) {
            HighSymbol h = it.next();
            if (h.getName().equals(from)) { HighFunctionDBUtil.updateDBVariable(h, to, null, SourceType.USER_DEFINED); return; }
        }
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception(name + ": offset " + off + " inside " + v.getName());
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }
}
