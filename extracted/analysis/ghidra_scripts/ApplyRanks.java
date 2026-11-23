// gRank[5] 0x3E4B7 (per Nation8, like gReputation) holds the player's rank with each nation, the index into the
// CSt#4 titles (FormatIndString(..., CSTL_RANK_TITLES, gRank[nation])). Promote raises it by 1; the score and the
// governor's offers use it as a number (sum, * 2, * 25), which the enum does not change.
//   Rank (1 byte): RANK_NONE 0 "Mr.", RANK_ENSIGN 1, RANK_CAPTAIN 2, RANK_MAJOR 3, RANK_COLONEL 4, RANK_ADMIRAL 5,
//                  RANK_BARON 6, RANK_COUNT 7, RANK_MARQUIS 8, RANK_DUKE 9.
// ApplyGlobals.java uses Rank for gRank when the type exists; ApplyNations.java labels the elements by nation.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyRanks extends GhidraScript {
    static final String[][] RANKS = {
        {"RANK_NONE", "Mr."}, {"RANK_ENSIGN", "Ensign"}, {"RANK_CAPTAIN", "Captain"}, {"RANK_MAJOR", "Major"},
        {"RANK_COLONEL", "Colonel"}, {"RANK_ADMIRAL", "Admiral"}, {"RANK_BARON", "Baron"}, {"RANK_COUNT", "Count"},
        {"RANK_MARQUIS", "Marquis"}, {"RANK_DUKE", "Duke"}};

    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        EnumDataType e = new EnumDataType(new CategoryPath("/Pirates"), "Rank", 1, dtm);
        for (int i = 0; i < RANKS.length; i++) e.add(RANKS[i][0], i, "CSt#4[" + i + "] \"" + RANKS[i][1] + "\"");
        e.setDescription("rank with a nation = CSt#4 title index - ApplyRanks.java");
        DataType rank = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);

        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols("gRank");
        if (l.size() != 1) throw new Exception("gRank: " + l.size());
        Address a = l.get(0).getAddress();
        Data d = getDataAt(a);
        if (d == null || d.getLength() != 5) throw new Exception("gRank is not 5 bytes");
        currentProgram.getListing().clearCodeUnits(a, a.add(4), false);   // keeps the per-nation EOL comments
        createData(a, new ArrayDataType(rank, 5, 1, dtm));
        println("gRank -> Rank[5]");
    }
}
