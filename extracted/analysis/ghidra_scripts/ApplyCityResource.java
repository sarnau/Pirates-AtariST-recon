// 'City' resource (one per era, ids 0, 2..6) -> gCityData 0x39BB2 (LoadCities copies 0x4BA = 1210 bytes, the size of
// the largest table: 34-byte header + 42 records; smaller eras leave the rest as it was).
//   +0x00 treasureFleetRoute[16]   town indices of the treasure fleet's schedule (InitSchedules, AdvanceTreasureRoute)
//   +0x10 silverTrainRoute[16]     the same for the silver train
//   +0x20 cityCount                City records incl. the 2 Florida Channel waypoints; gTownCount = cityCount - 2
//   +0x22 cities[42]               City (28 bytes, ApplyCityStruct.java)
// Resource sizes fit exactly: 930 = 34 + 32 * 28 (1560, 1600), 1098 = 34 + 38 * 28 (1620), 1182 = 34 + 41 * 28 (1640..1680).
// The struct covers the old labels gCityHeader, gSilverTrainRoute, gCityCount and gCities (kept as labels); the code
// reads gCityData.<field>. ApplyCityStruct.java and ApplyGlobals.java leave the block alone once it is typed.
// Run after ApplyCityStruct.java (City) and ApplyGlobals.java.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyCityResource extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType city = null;
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes("City", l);
        for (DataType t : l) if (t.getName().equals("City") && t instanceof Structure) city = t;
        if (city == null || city.getLength() != 28) throw new Exception("City (28 bytes) missing");
        DataType by = ByteDataType.dataType;

        StructureDataType s = new StructureDataType(cat, "CityResource", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(by, 16, 1, dtm), 16, "treasureFleetRoute", "town indices of the treasure fleet's schedule");
        s.add(new ArrayDataType(by, 16, 1, dtm), 16, "silverTrainRoute", "town indices of the silver train's schedule");
        s.add(ShortDataType.dataType, 2, "cityCount", "records incl. the 2 Florida Channel waypoints; gTownCount = cityCount - 2");
        s.add(new ArrayDataType(city, 42, 28, dtm), 42 * 28, "cities", "cityCount used (32 / 38 / 41 by era)");
        s.setDescription("'City' resource: era header + town records (LoadCities copies 1210 bytes) - ApplyCityResource.java");
        DataType res = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (res.getLength() != 0x4BA) throw new Exception("CityResource is " + res.getLength());

        Address a = toAddr(0x39BB2L);
        Symbol old = getSymbolAt(a);
        currentProgram.getListing().clearCodeUnits(a, a.add(0x4BA - 1), false);
        createData(a, res);
        if (old == null || !old.getName().equals("gCityData")) createLabel(a, "gCityData", true, SourceType.USER_DEFINED);
        setEOLComment(a, "'City' copy for the current era (LoadCities, 0x4BA bytes)");
        println("gCityData -> CityResource at " + a);
    }
}
