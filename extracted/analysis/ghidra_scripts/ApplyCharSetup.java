// 'Char' resource = starting setup (82 bytes, ids 1-22 = CharId; ApplyStartingSetup 0x1BBDE, ChooseFamousExpedition).
// Checked against resources/APIRATES/Char/0001.bin (English Seahawk) and 0017.bin (John Hawkins: day 3241 = 1569).
//   +0x00 name[20]
//   +0x14 .. +0x20  the Party fields crew .. shipCount (ApplyStartingSetup copies these 13 bytes to &gParty.crew):
//         crew, cannon, nation (Nation8), gold10, foodTons, goodsTons, cargo2Tons, unused1D (Party.unused0b),
//         foodFrac, fleetPoints, shipCount
//   +0x21 ships[8] (Ship) -> gParty.ships;  +0x29 pad
//   +0x2A reputation[5] -> gReputation (pirates entry overwritten with -1);  +0x2F rank[5] (Rank) -> gRank
//   +0x34 nationMatrix[4][4] -> gNationMatrix
//   +0x44 startPos[4] (MapPoint x, y): one is picked at random (XbiosRandom & 3) -> gParty.x / y, nearest town
//   +0x4C era, +0x4E day (-> gDay), +0x50 discontent (-> gDiscontent): read by ChooseFamousExpedition only
// Typed: ApplyStartingSetup(CharSetup **setup), ChooseStartingSetup returns CharSetup **.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyCharSetup extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType by = ByteDataType.dataType, us = UnsignedShortDataType.dataType, sh = ShortDataType.dataType;
        DataType nation = need(dtm, cat, "Nation8"), ship = need(dtm, cat, "Ship"), rank = need(dtm, cat, "Rank");

        StructureDataType mp = new StructureDataType(cat, "MapPoint", 0, dtm);
        mp.setPackingEnabled(false);
        mp.add(by, 1, "x", "map point x (0..159)");
        mp.add(by, 1, "y", "map point y (0..199)");
        mp.setDescription("map point (x, y) - ApplyCharSetup.java");
        DataType mapPoint = dtm.addDataType(mp, DataTypeConflictHandler.REPLACE_HANDLER);

        StructureDataType s = new StructureDataType(cat, "CharSetup", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(CharDataType.dataType, 20, 1, dtm), 20, "name", "\"English Seahawk\" .. \"De Pointis\"");
        s.add(us, 2, "crew", "-> gParty.crew (the 13 bytes crew .. shipCount are copied as one block)");
        s.add(by, 1, "cannon", null);
        s.add(nation, 1, "nation", "flag the party sails under");
        s.add(us, 2, "gold10", "gold / 10");
        s.add(by, 1, "foodTons", null);
        s.add(by, 1, "goodsTons", null);
        s.add(by, 1, "cargo2Tons", "hides / tobacco / sugar by era");
        s.add(by, 1, "unused1D", "-> Party.unused0b (0 in all setups)");
        s.add(by, 1, "foodFrac", null);
        s.add(by, 1, "fleetPoints", "sum over ships of (type & 7) * 2 + 2");
        s.add(by, 1, "shipCount", null);
        s.add(new ArrayDataType(ship, 8, 1, dtm), 8, "ships", "-> gParty.ships");
        s.add(by, 1, "pad29", null);
        s.add(new ArrayDataType(SignedByteDataType.dataType, 5, 1, dtm), 5, "reputation", "-> gReputation [Nation8]; the pirates entry is then set to -1");
        s.add(new ArrayDataType(rank, 5, 1, dtm), 5, "rank", "-> gRank [Nation8]");
        s.add(new ArrayDataType(new ArrayDataType(by, 4, 1, dtm), 4, 4, dtm), 16, "nationMatrix", "-> gNationMatrix");
        s.add(new ArrayDataType(mapPoint, 4, 2, dtm), 8, "startPos", "one picked at random (XbiosRandom & 3) -> gParty.x / y");
        s.add(sh, 2, "era", "City / Main id (famous expeditions; ChooseFamousExpedition)");
        s.add(sh, 2, "day", "-> gDay: start day within the era (360-day years); Hawkins 3241 = 1569");
        s.add(sh, 2, "discontent", "-> gDiscontent (famous expeditions)");
        s.setDescription("'Char' resource: starting setup (82 bytes) - ApplyCharSetup.java");
        DataType cs = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (cs.getLength() != 82) throw new Exception("CharSetup is " + cs.getLength() + " bytes");
        DataType handle = new PointerDataType(new PointerDataType(cs, 4, dtm), 4, dtm);

        Function apply = getGlobalFunctions("ApplyStartingSetup").get(0);
        apply.getParameter(0).setDataType(handle, SourceType.USER_DEFINED);
        Function choose = getGlobalFunctions("ChooseStartingSetup").get(0);
        choose.setReturnType(handle, SourceType.USER_DEFINED);
        println("CharSetup (82 bytes); ApplyStartingSetup(CharSetup **), ChooseStartingSetup returns CharSetup **");
    }

    DataType need(DataTypeManager dtm, CategoryPath cat, String n) throws Exception {
        DataType t = dtm.getDataType(cat, n);
        if (t == null) throw new Exception(n + " missing");
        return t;
    }
}
