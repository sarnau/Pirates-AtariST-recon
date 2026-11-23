// gNationAlertTown (0x3E4E6, was DAT_0003e4e6): byte[4], per nation the index of its last town that was put on high alert.
//   Writer: SailVoyage (0x1CA02..0x1CA26), before each MapVoyageEngine run: if gTownAlert > 15,
//     gNationAlertTown[gCurrentCity->nation] = gCurrentCityIndex.
//   Reader: MoveVillains (0x12474, as (&0x3E4E5)[villain->nationPlus1] = gNationAlertTown[nation]). Each "evil Spaniard"
//     moves to the best town of its nation within a random radius (Random() % (gDifficulty + 5))^2 of where it is:
//       score = dist(town, gNationAlertTown[nation]) + 4 * attitude - (gold1000 - soldiers10) / 8 - 255
//     so the villains move away from the town where you raised the alarm (and towards friendly, poorer, well-
//     garrisoned towns). Villains are always Spanish, so only entry 0 matters in practice.
//   Index = City.nation; towns only have nations 0..3, so the write cannot reach gNationMatrix (0x3E4EA) just after it.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyNationAlertTown extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        Address a = toAddr(0x3E4E6L);
        currentProgram.getListing().clearCodeUnits(a, a.add(3), false);
        createData(a, new ArrayDataType(ByteDataType.dataType, 4, 1, dtm));
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName("gNationAlertTown", SourceType.USER_DEFINED);
        else createLabel(a, "gNationAlertTown", true, SourceType.USER_DEFINED);
        setEOLComment(a, "per nation: town index of its last town with gTownAlert > 15 (SailVoyage); evil Spaniards move away from it (MoveVillains)");

        setPreComment(toAddr(0x1CA02L), "gTownAlert > 15: gNationAlertTown[gCurrentCity->nation] = gCurrentCityIndex");
        setPreComment(toAddr(0x12474L), "(&0x3E4E5)[nationPlus1] = gNationAlertTown[nation]. Score = dist(town, alert town) + 4 * attitude\n"
            + "- (gold1000 - soldiers10) / 8 - 255: villains prefer towns far from where you raised the alarm.");
        Function mp = getFunctionAt(toAddr(0x12332L));
        String c = mp.getComment();
        String add = "Each active villain (gVillains, nationPlus1 != 0) moves to the best town of its nation without a villain,\n"
            + "within (Random() % (gDifficulty + 5))^2 (|dx| + |dy|) of its town: max of dist(town, gNationAlertTown[nation])\n"
            + "+ 4 * attitude - (gold1000 - soldiers10) / 8 - 255. On a move the trail shifts and villainPresent follows.";
        if (c == null || !c.contains("gNationAlertTown")) mp.setComment(add + (c == null ? "" : "\n" + c));
        println("ok " + getDataAt(a));
    }
}
