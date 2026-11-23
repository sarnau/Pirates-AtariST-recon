// Retire 0x16AE0 and RetirementReport 0x16EC8 locals (game_rules.md 4.7).
// Retire:
//   fp-0x10 happiness double: (1 + gMarried / 8 - gWounds / 6 + gLostRelative / 8) * (25 - years) / 20; below -1 it is
//                     set to -1 (Ghidra prints the MWC double as -512.0); a famous expedition sets it to 2 (shown 131072.0)
//   fp-0x8  job       CSt#262 index from PiratePointsAndJob
//   fp-0x6  points    pirate points (PiratePointsAndJob); < 0 -> no Hall of Fame offer
//   fp-0x4  years     career years = gYearsInEra - gYearsElapsed (age 25 + years)
//   fp-0x2  ranks     sum of gRank[0..3]
//   register i        D7: the gRank loop index, reused for the ilcmp result
// RetirementReport(short ranks, short years, double happiness): the third parameter is that happiness, not a score.
//   fp-0x11E level    the CStL index of the current line: rank (min(ranks * 5 / 2 + 4, 11)), wealth (sqrt(...) max 6),
//                     fame (gFame / 4 + 1, 0..6), mood (3 * happiness, 0..5)
//   fp-0x118 part     Handle of one formatted piece, appended to text and disposed
//   fp-0x114 text     Handle of the window text being built (rank titles first, then the age / bride / relatives / wounds / mood text)
//   fp-0x110 rankFmt[16]   CStL "retire rank" format (2 first title, 3 following ones)
//   fp-0x100 word[32]      format strings, nation adjective, number words (first letter lower-cased)
//   fp-0xE0  rankTitle[96] the title for one nation (CSTL_RANK_TITLES)
//   fp-0x80  phrase[128]   the level phrase (rank / wealth / fame / bride / mood)
//   register nation   0..3
// The remaining undefined2 temporaries are pointer halves passed to the variadic FormatCString / FormatHandle (16-bit
// int varargs), and double halves between float helper calls - decompiler artifacts, not variables.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyRetireLocals extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType handle = findType(dtm, "Handle");
        Function r = getGlobalFunctions("Retire").get(0);
        StackFrame fr = r.getStackFrame();
        set(fr, -0x14, "happiness", DoubleDataType.dataType, "(1 + married/8 - wounds/6 + rescued/8) * (25 - years)/20, min -1; 2 after a famous expedition");
        set(fr, -0x0c, "job", ShortDataType.dataType, "CSt#262 job index (PiratePointsAndJob)");
        set(fr, -0x0a, "points", ShortDataType.dataType, "pirate points; < 0 -> no Hall of Fame");
        set(fr, -0x08, "years", ShortDataType.dataType, "career years gYearsInEra - gYearsElapsed (age 25 + years)");
        set(fr, -0x06, "ranks", ShortDataType.dataType, "sum of gRank[0..3]");
        // D7 is both the gRank loop index and the ilcmp result, so a neutral name
        if (!renameRegister(r, "iVar3", "i")) renameRegister(r, "nation", "i");
        renameRegister(r, "dStack_14", "happiness");   // the decompiler keeps its own name for the double

        Function rr = getGlobalFunctions("RetirementReport").get(0);
        Parameter p = rr.getParameter(2);
        p.setName("happiness", SourceType.USER_DEFINED);
        p.setComment("Retire's happiness: mood line CSt#260[clamp(int(3 * happiness), 0, 5) + 1]");
        fr = rr.getStackFrame();
        set(fr, -0x122, "level", ShortDataType.dataType, "CStL index of the current line (rank, wealth, fame, mood)");
        set(fr, -0x11c, "part", handle, "one formatted piece, appended to text");
        set(fr, -0x118, "text", handle, "window text being built");
        set(fr, -0x114, "rankFmt", new ArrayDataType(CharDataType.dataType, 16, 1), "retire-rank format (2 first title, 3 next)");
        set(fr, -0x104, "word", new ArrayDataType(CharDataType.dataType, 32, 1), "formats, nation adjective, number words");
        set(fr, -0xe4, "rankTitle", new ArrayDataType(CharDataType.dataType, 96, 1), "rank title for one nation");
        set(fr, -0x84, "phrase", new ArrayDataType(CharDataType.dataType, 128, 1), "level phrase");
        renameRegister(rr, "lVar5", "nation");
        println("Retire / RetirementReport locals typed");
    }
    DataType findType(DataTypeManager dtm, String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    boolean renameRegister(Function f, String from, String to) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) {
            HighSymbol h = it.next();
            if (h.getName().equals(from)) { HighFunctionDBUtil.updateDBVariable(h, to, null, SourceType.USER_DEFINED); return true; }
        }
        return false;
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception(name + ": offset " + off + " inside " + v.getName());
        // clear stale pieces the new type would cover
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }
}
