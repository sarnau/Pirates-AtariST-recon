// gPartyLocation (0x3E9BA, was DAT_0003e9ba): where the party is after a voyage, two bit flags.
//   bit 0 = on foot: SailVoyage copies VoyageState.onLand into it when MapVoyageEngine returns.
//   bit 1 = in a town: VoyageEvent ORs 2 for VOYAGE_END (the ship or the party reached a town).
//   RestoreStateAfterLoad sets 0 (at sea) if (gGameFlags & 3) == 1, else 2 (in port).
// Readers: TravelMenu (neither bit -> encounter menu), LeaveTown (bit 1: prisoner news), ArriveAtTown (bit 0 clear ->
// arrived by ship; == 2 needed for one branch), AttackTown (== 2: attacking from the sea, a fort battle first if the town has forts),
// VisitMerchant (!= 3: ships are only sold / repaired when you came by ship), AdvanceDays (== 0: at-sea morale /
// mutiny check; bit 1 clear -> DAT_0003e524 = 0), CheckCrewAndHold (RemoveShip(0, 0, bit 1)), CheckCareerOver.
// Also VoyageState +0x54 arrivedByShip (in ApplyVoyageState.java).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyPartyLocation extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        EnumDataType e = new EnumDataType(new CategoryPath("/Pirates"), "PartyLocation", 1, dtm);
        e.add("LOC_AT_SEA", 0, "on board, at sea");
        e.add("LOC_ON_FOOT", 1, "bit 0: the party is ashore, the ship moored elsewhere");
        e.add("LOC_IN_PORT", 2, "bit 1: in a town, arrived by ship");
        e.add("LOC_IN_TOWN_ON_FOOT", 3, "in a town, arrived on foot (no ship sales or repairs)");
        e.setDescription("gPartyLocation bit flags (ApplyPartyLocation.java)");
        DataType t = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);

        Address a = toAddr(0x3E9BAL);
        currentProgram.getListing().clearCodeUnits(a, a, false);
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName("gPartyLocation", SourceType.USER_DEFINED);
        else createLabel(a, "gPartyLocation", true, SourceType.USER_DEFINED);
        setEOLComment(a, "bit 0 on foot (VoyageState.onLand), bit 1 in a town (VoyageEvent VOYAGE_END)");

        // the function comments that still say DAT_0003e9ba
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            String c = f.getComment();
            if (c != null && c.contains("DAT_0003e9ba")) { f.setComment(c.replace("DAT_0003e9ba", "gPartyLocation")); println("comment " + f.getName()); }
        }
        println("ok " + getDataAt(a));
    }
}
