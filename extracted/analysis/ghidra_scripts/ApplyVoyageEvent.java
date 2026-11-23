// VoyageEvent 0x1c732: handles the map engine's exit code (gEngineResult) after each MapVoyageEngine run.
//   short VoyageEvent(VoyageEventCode event) - event at fp@8 (word); returns 1 to end SailVoyage's loop, else 0.
//   1 Sail ho: SeaEncounter(&ship) -> StartSeaBattle(0, 0, 0, ship), or avoided (time at sea +16)
//   2 food:    foodDays capped at 20; 0 -> CStr 307, food = 5 tons, a third of the crew leaves; else CStr 161 "%u days"
//   3 reef:    CStr 308, RemoveShip(flagship), crew capped at the fleet's capacity sum((type & 15) + 2) * 32
//   4 voyage ends (arrival): gPartyLocation |= 2, return 1
//   5 nothing (no mouse handling, no redraw)
//   other (0): TravelMenu after the mouse button is released
// For 1-3 and 0 the mouse is centred and shown while the event runs, then hidden, restored, and the screen cleared.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyVoyageEvent extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        EnumDataType e = new EnumDataType(new CategoryPath("/Pirates"), "VoyageEventCode", 2);
        e.add("VOYAGE_MENU", 0, "stopped by the player: TravelMenu");
        e.add("VOYAGE_SAIL_HO", 1, "ship sighted: SeaEncounter / StartSeaBattle");
        e.add("VOYAGE_FOOD", 2, "food warning (CStr 161) or out of food (CStr 307)");
        e.add("VOYAGE_REEF", 3, "ran onto a reef: flagship lost (CStr 308)");
        e.add("VOYAGE_END", 4, "voyage ends: VoyageEvent returns 1");
        e.add("VOYAGE_NONE", 5, "nothing to do");
        e.setDescription("MapVoyageEngine exit code in gEngineResult, handled by VoyageEvent");
        DataType ev = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);

        Function f = getFunctionAt(toAddr(0x1C732L));
        if (f == null || !f.getName().equals("VoyageEvent")) throw new Exception("VoyageEvent not found");
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("VoyageEvent", dtm);
        d.setReturnType(ShortDataType.dataType);
        d.setArguments(new ParameterDefinition[]{new ParameterDefinitionImpl("event", ev, null)});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(cmd.getStatusMsg());
        String c = "Handles the map engine's exit code: 1 sail ho (SeaEncounter / StartSeaBattle, avoided -> time at sea +16), "
            + "2 food (cap 20 days; none left -> CStr 307, 5 tons, a third of the crew leaves; else CStr 161), "
            + "3 reef (CStr 308, flagship lost, crew capped at fleet capacity), 4 voyage ends (gPartyLocation |= 2, returns 1), "
            + "5 nothing, other: TravelMenu. Returns 1 only for 4, which ends SailVoyage's loop.";
        String old = f.getComment();
        if (old == null || !old.contains("map engine's exit code")) f.setComment(c + (old == null ? "" : "\n" + old));
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " | event@" + f.getParameter(0).getVariableStorage());
    }
}
