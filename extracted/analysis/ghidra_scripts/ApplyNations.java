// Nation-indexed state. gReputation[5] holds signed reputation scores (the code adds +-1, +3, +-0x10, clamps to
// -100..100 and compares with -3 / 2), so its values stay schar; what is an enum is the index: every access is
// gReputation[gCityNation], [gMission.nation], [nation], ... The script
//   - adds NationW, the 2-byte form of Nation8 (NATION_SPAIN 0, ENGLAND 1, FRANCE 2, HOLLAND 3, PIRATES 4), plus
//     NATION_NONE = -1 (Duel with a villain);
//   - types the nation holders: gCityNation (NationW), Mission.nation, ShipRecord.nation, MeleeRecord.nation (Nation8),
//     Duel.nation (NationW); ChooseStartingSetup's parameter is renamed era (short): it is the era, not a nation;
//   - Nation8 / NationW get NATION_UNKNOWN 5 and NATION_NONE -1;
//   - labels the elements of gReputation[5] and gRank[5] with their nation (EOL comments).
// City.nation and Party.nation were already Nation8.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyNations extends GhidraScript {
    static final String[] NAMES = {"NATION_SPAIN", "NATION_ENGLAND", "NATION_FRANCE", "NATION_HOLLAND", "NATION_PIRATES"};
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        ghidra.program.model.data.Enum n8 = (ghidra.program.model.data.Enum) dtm.getDataType(cat, "Nation8");
        if (n8 == null) throw new Exception("Nation8 not found");
        // Nation8 also gets NATION_UNKNOWN 5 (CSt#9 "unknown") and NATION_NONE 0xFF (MeleeRecord.nation of a duel);
        // without them 5 printed as NATION_PIRATES|NATION_ENGLAND and -1 as ~NATION_SPAIN
        EnumDataType e8 = (EnumDataType) n8.copy(dtm);
        if (!e8.contains("NATION_UNKNOWN")) e8.add("NATION_UNKNOWN", 5, "CSt#9 'unknown' (Duel / encounter without a flag)");
        if (!e8.contains("NATION_NONE")) e8.add("NATION_NONE", 0xFF, "-1: no nation (duel with a villain)");
        n8 = (ghidra.program.model.data.Enum) dtm.replaceDataType(n8, e8, true);
        EnumDataType w = new EnumDataType(cat, "NationW", 2, dtm);
        for (String n : n8.getNames()) w.add(n, n8.getValue(n), n8.getComment(n));
        w.remove("NATION_NONE");
        w.add("NATION_NONE", 0xFFFF, "-1: no nation (Duel with a villain); printed as ~NATION_SPAIN without this member");
        w.setDescription("Nation8 in 2 bytes - ApplyNations.java");
        DataType nW = dtm.addDataType(w, DataTypeConflictHandler.REPLACE_HANDLER);

        retypeGlobal("gCityNation", nW);
        field("Mission", "nation", n8);
        field("ShipRecord", "nation", n8);
        field("MeleeRecord", "nation", n8);
        param("Duel", "nation", nW);
        // ChooseStartingSetup's parameter is the era (ChooseEraAndStart passes the chosen period; gSetupChoices[era]),
        // not a nation as an earlier name said
        Function css = getGlobalFunctions("ChooseStartingSetup").get(0);
        Parameter cp = css.getParameter(0);
        cp.setName("era", SourceType.USER_DEFINED);
        cp.setDataType(ShortDataType.dataType, SourceType.USER_DEFINED);
        css.setComment("Offers up to 4 Char setups from gSetupChoices[era] (CStr 'Which nationality will you choose?': one setup\n"
            + "per nationality), returns the chosen one's handle; gSetupId = the choice.");
        println("  ChooseStartingSetup(short era)");

        label("gReputation", "reputation, signed (-100..100)");
        label("gRank", "rank (CSt#4 title index)");
    }

    void retypeGlobal(String name, DataType t) throws Exception {
        Address a = sym(name);
        Data d = getDataAt(a);
        if (d != null && d.getLength() != t.getLength()) throw new Exception(name + " is " + d.getLength() + " bytes");
        String c = getEOLComment(a);
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        if (c != null) setEOLComment(a, c);
        println("  " + name + " -> " + t.getName());
    }

    void field(String struct, String name, DataType t) throws Exception {
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes(struct, l);
        Structure s = null;
        for (DataType x : l) if (x.getName().equals(struct) && x instanceof Structure) s = (Structure) x;
        if (s == null) throw new Exception(struct + " not found");
        for (DataTypeComponent c : s.getDefinedComponents()) {
            if (!name.equals(c.getFieldName())) continue;
            if (c.getLength() != t.getLength()) throw new Exception(struct + "." + name + " is " + c.getLength() + " bytes");
            s.replaceAtOffset(c.getOffset(), t, t.getLength(), name, c.getComment());
            println("  " + struct + "." + name + " -> " + t.getName());
            return;
        }
        throw new Exception(struct + "." + name + " not found");
    }

    void param(String fn, String name, DataType t) throws Exception {
        Function f = getGlobalFunctions(fn).get(0);
        for (Parameter p : f.getParameters())
            if (p.getName().equals(name)) {
                if (p.getLength() != t.getLength()) throw new Exception(fn + "." + name + " is " + p.getLength() + " bytes");
                p.setDataType(t, SourceType.USER_DEFINED);
                println("  " + fn + "." + name + " -> " + t.getName());
                return;
            }
        throw new Exception(fn + "." + name + " not found");
    }

    void label(String name, String what) throws Exception {
        Address a = sym(name);
        String base = getEOLComment(a);
        String tag = "[" + NAMES[0] + "] ";
        if (base == null || !base.contains("[NATION_")) setEOLComment(a, (base == null ? "" : base + "; ") + "by Nation8: " + what);
        for (int i = 1; i < NAMES.length; i++) setEOLComment(a.add(i), "[" + NAMES[i] + "]");
        println("  " + name + ": elements labelled by nation");
    }

    Address sym(String name) throws Exception {
        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols(name);
        if (l.size() != 1) throw new Exception(name + ": " + l.size());
        return l.get(0).getAddress();
    }
}
