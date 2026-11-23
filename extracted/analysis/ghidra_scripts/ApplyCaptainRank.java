// CaptainId (1 byte, gPrisoners[8], gMissionPirate, villain ids, FormatCaptainName) with enum-typed bit fields.
//   rank:3 (bits 0-2) is NOT a Rank: FormatCaptainName shows CSt#4[(id & 7) + 2], so captain rank 0 = "Captain" ..
//   7 = "Duke" = Rank - 2. New enum CaptainRank: CRANK_CAPTAIN 0, CRANK_MAJOR 1, CRANK_COLONEL 2, CRANK_ADMIRAL 3,
//   CRANK_BARON 4, CRANK_COUNT 5, CRANK_MARQUIS 6, CRANK_DUKE 7 (ransom (rank + 1) * 50 * (1..3); reputation
//   reward rank / 2 + 1 in DeliverPirates).
//   The bit fields themselves stay byte (rank's and nation's comments name CaptainRank / Nation8): a prisoner slot is
//   free when the whole byte is 0, and the decompiler shows the slot clears and empty checks per field, which with
//   enum bases read as "rank = CRANK_CAPTAIN" / "nation != NATION_SPAIN".
// The struct is rebuilt with the same bit positions (checked) and replaces the old one.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import java.util.*;

public class ApplyCaptainRank extends GhidraScript {
    static final String[] NAMES = {"CRANK_CAPTAIN", "CRANK_MAJOR", "CRANK_COLONEL", "CRANK_ADMIRAL", "CRANK_BARON", "CRANK_COUNT",
        "CRANK_MARQUIS", "CRANK_DUKE"};

    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        EnumDataType e = new EnumDataType(cat, "CaptainRank", 1, dtm);
        for (int i = 0; i < NAMES.length; i++) e.add(NAMES[i], i, "CSt#4[" + (i + 2) + "] = RANK_" + NAMES[i].substring(6));
        e.setDescription("CaptainId.rank: CSt#4 title index - 2 (0 = Captain) - ApplyCaptainRank.java");
        DataType crank = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);

        Structure old = (Structure) dtm.getDataType(cat, "CaptainId");
        if (old == null) throw new Exception("CaptainId missing");
        Map<String, int[]> pos = new HashMap<>();
        Map<String, String> cmt = new HashMap<>();
        for (DataTypeComponent c : old.getDefinedComponents()) {
            BitFieldDataType b = (BitFieldDataType) c.getDataType();
            pos.put(c.getFieldName(), new int[]{b.getBitOffset(), b.getBitSize()});
            cmt.put(c.getFieldName(), c.getComment());
        }
        StructureDataType s = new StructureDataType(cat, "CaptainId", 0, dtm);
        s.setPackingEnabled(false);
        s.setDescription(old.getDescription());
        // insertBitFieldAt takes the same LSB-based bit offset that getBitOffset reports
        for (String f : new String[]{"pirate", "nation", "name", "rank"}) {
            int[] p = pos.get(f);
            // All four bit fields stay byte: a prisoner slot is free when the whole byte is 0, and the decompiler
            // splits the slot clears / empty checks into per-field writes, which with enum bases read as
            // "rank = CRANK_CAPTAIN" / "nation != NATION_SPAIN". CaptainRank / Nation8 are named in the comments.
            String c = cmt.get(f);
            if (f.equals("rank") && !c.contains("CaptainRank")) c += "; values: enum CaptainRank";
            if (f.equals("nation") && !c.contains("Nation8")) c += "; values: Nation8";
            s.insertBitFieldAt(0, 1, p[0], ByteDataType.dataType, p[1], f, c);
        }
        for (DataTypeComponent c : s.getDefinedComponents()) {
            BitFieldDataType b = (BitFieldDataType) c.getDataType();
            int[] p = pos.get(c.getFieldName());
            if (b.getBitOffset() != p[0] || b.getBitSize() != p[1])
                throw new Exception(c.getFieldName() + ": bit offset " + b.getBitOffset() + " expected " + p[0]);
            println("  " + c.getFieldName() + ":" + b.getBitSize() + " @bit " + b.getBitOffset() + " " + b.getBaseDataType().getName());
        }
        if (s.getLength() != 1) throw new Exception("length " + s.getLength());
        dtm.replaceDataType(old, s, true);
        println("CaptainId rebuilt");
    }
}
