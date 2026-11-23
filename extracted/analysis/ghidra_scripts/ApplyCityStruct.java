// Defines the 28-byte town record (City resource / gCities 0x39BD4, 42 records after the 34-byte era
// header at 0x39BB2) and applies it: City gCities[42], City *gCurrentCity (0x3E9C4).
// Field meanings: analysis/game_data.md "City records" and analysis/open_data.md.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;

public class ApplyCityStruct extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        for (long a : new long[]{0x39BB2L, 0x39BD2L, 0x39BD4L, 0x3E9C4L}) {
            Data d = getDataAt(toAddr(a));
            println("before " + Long.toHexString(a) + ": " + getSymbolAt(toAddr(a)) + " / " + (d == null ? "-" : d.getDataType().getName()));
        }

        DataType nation = null;
        for (String n : new String[]{"Nation", "NATION", "eNation"}) {
            nation = dtm.getDataType(cat, n);
            if (nation == null) nation = findAny(dtm, n);
            if (nation != null) break;
        }
        if (nation == null || nation.getLength() != 1) {
            EnumDataType e = new EnumDataType(cat, "Nation8", 1);
            e.add("NATION_SPAIN", 0); e.add("NATION_ENGLAND", 1); e.add("NATION_FRANCE", 2);
            e.add("NATION_HOLLAND", 3); e.add("NATION_PIRATES", 4);
            e.setDescription("Nation as a byte: 0 Spain, 1 England, 2 France, 3 Holland, 4 pirates");
            nation = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
        }
        println("nation type: " + nation.getPathName());

        EnumDataType fl = new EnumDataType(cat, "CityFlags", 1);
        fl.add("CITY_NONE", 0x00, "no flags");
        fl.add("CITY_CARGO2_CHEAP", 0x01, "second cargo (hides/tobacco/sugar) at half price");
        fl.add("CITY_GOODS_CHEAP", 0x02, "goods at half price");
        fl.add("CITY_FOOD_CHEAP", 0x04, "food at half price");
        fl.add("CITY_CARGO2_DEAR", 0x08, "second cargo at double price");
        fl.add("CITY_GOODS_DEAR", 0x10, "goods at double price");
        fl.add("CITY_FOOD_DEAR", 0x20, "food at double price - no effect: the price loop skips rows 0-1 (0x10a46)");
        fl.add("CITY_OVERLAND", 0x40, "approached overland");
        fl.add("CITY_KNOWN", 0x80, "visited / info known (else '(no info)')");
        fl.setDescription("City record +0, bit flags");
        DataType flags = dtm.addDataType(fl, DataTypeConflictHandler.REPLACE_HANDLER);

        StructureDataType s = new StructureDataType(cat, "City", 0, dtm);
        s.setPackingEnabled(false);
        s.add(flags, 1, "flags", "CityFlags: trade modifiers, overland, known");
        s.add(ByteDataType.dataType, 1, "x", "map point x (0..159)");
        s.add(ByteDataType.dataType, 1, "y", "map point y (0..199)");
        s.add(nation, 1, "nation", "owner");
        s.add(ByteDataType.dataType, 1, "forts", "0 none, 1 one fort, n forts");
        s.add(ByteDataType.dataType, 1, "soldiers10", "soldiers / 10");
        s.add(ByteDataType.dataType, 1, "citizens100", "citizens / 100");
        s.add(ByteDataType.dataType, 1, "gold1000", "treasury / 1000");
        s.add(ByteDataType.dataType, 1, "prosperity", "0..255; >>6 = struggling/surviving/prospering/wealthy (CSt#14)");
        s.add(SignedByteDataType.dataType, 1, "attitude", "town's attitude to the player (signed; fort, land grants, ships met nearby)");
        s.add(ByteDataType.dataType, 1, "villainPresent", "1 while an evil Spaniard (gVillains) is in town; +128 defenders in a land fight");
        s.add(ByteDataType.dataType, 1, "daughter", "bits 2-3 picture (DAUGHT1-4), 0x40 married to the player, 0x80 informant");
        s.add(new ArrayDataType(CharDataType.dataType, 16, 1), 16, "name", "Mac Roman, NUL-terminated");
        s.setDescription("Town record, 28 bytes (City resource; ShowCityInfo 0x11A72). The last two records of an era are the Florida Channel waypoints.");
        DataType city = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (city.getLength() != 28) throw new Exception("City is " + city.getLength() + " bytes");

        Address at = toAddr(0x39BD4L);
        Data block = getDataContaining(at);
        if (block != null && block.getDataType().getName().equals("CityResource")) {
            println("gCities is part of gCityData (ApplyCityResource.java); not re-typed");   // City type above still updated
        } else {
        ArrayDataType arr = new ArrayDataType(city, 42, 28);
        clearListing(at, at.add(42 * 28 - 1));
        createData(at, arr);
        }
        rename(at, "gCities");
        setPlateComment(at, "gCities: 42 town records of the current era (City table read from the City resource after its 34-byte header at 0x39BB2: 16 treasure-fleet + 16 silver-train town indices, word count at 0x39BD2). gTownCount = count - 2.");

        Address cur = toAddr(0x3E9C4L);
        clearListing(cur, cur.add(3));
        createData(cur, new PointerDataType(city, 4, dtm));
        rename(cur, "gCurrentCity");

        for (long a : new long[]{0x39BD4L, 0x3E9C4L}) {
            Data d = getDataAt(toAddr(a));
            println("after " + Long.toHexString(a) + ": " + getSymbolAt(toAddr(a)) + " / " + d.getDataType().getName() + " (" + d.getLength() + ")");
        }
    }

    DataType findAny(DataTypeManager dtm, String name) {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(name, l);
        return l.isEmpty() ? null : l.get(0);
    }

    void rename(Address a, String n) throws Exception {
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(n, SourceType.USER_DEFINED);
        else createLabel(a, n, true, SourceType.USER_DEFINED);
    }
}
