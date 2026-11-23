// DivideParty and RejoinParty (TravelMenu choice 7 at sea: location kind 2 / 3).
//
// short DivideParty(void) 0x147E4 - leave ships behind as a second party (gOtherParties, first free slot):
//   SelectShipsToLeave(0) returns a ship bit mask (0 = cancel -> returns 0). The chosen ships move to the new party
//   (x, y = gParty's; fleetPoints += (type & 7) * 2 + 2 each). The new party gets 8 crew per ship; if the ships
//   that sail on cannot hold the rest (sum of ((type & 0xF) + 2) * 32), the excess goes to the land party too.
//   Gold10 is split by crew (gold10 * party crew / total crew), the party gets (crew * 7 >> 8) + 1 tons of food,
//   then TradeScreen(TRADE_PARTY, amounts[7], prices[7]) shares goods / cargo2 / cannon / food; it repeats with
//   CStr 0xA6 while prices[6] (the player's free hold) < 0. Sets gVoyageState.encounterParty = slot + 1 and
//   returns it.
//   amounts: 0 gold10, 1 crew, 2 goods, 3 cargo2, 4 cannon pairs, 5 food, 6 the party's hold (fleetPoints * 10).
//   BUG: gParty.crew -= 8 * ships (0x14912, sub.w) is unchecked. With fewer crew than that it wraps to ~65000, the
//   capacity test (unsigned) then moves "the excess" to the land party: it gets ~65536 + crew - capacity men while
//   the parties are apart (RejoinParty's word add wraps the total back to the original crew).
//   BUG: gParty.foodTons -= party food (0x14A64, sub.b) is unchecked as well and wraps with too little food.
// Locals renamed with rename_variables: DivideParty shipMask, amounts, prices, shipList, i, j, k, n, result;
//   RejoinParty slot, merged, total, k, i, drop, amounts, prices.
//
// void RejoinParty(void) 0x14AEA - merge gOtherParties[encounterParty - 1] back: crew and gold10 added; up to 8 ships
//   are appended (fleetPoints added); with more than 8 the ships go to a temporary Party and CStr 0xA7 asks which to
//   abandon until 8 are left (fleetPoints recomputed). Food / goods / cargo2 / cannon pairs are offered with
//   TradeScreen(TRADE_LEAVE, amounts[5], prices[5]) (gold 0, prices 0); if the hold is then over capacity
//   (fleetPoints * 10 < cargo2 + goods + food + cannon / 2) both arrays are cleared (the loop runs over prices[0..9],
//   which also covers amounts[0..4]) and TradeScreen(TRADE_OVERBOARD). The slot is freed (crew, shipCount 0), its map
//   sprite hidden (gSpriteFrame[9 - 2 * slot] = 0xFF), encounterParty = 0, ComputeMorale.
//   The party's foodFrac is dropped.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyDivideRejoin extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType;

        Function d = getFunctionAt(toAddr(0x147E4L));
        d.updateFunction("__stdcall", new ReturnParameterImpl(sh, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED);
        d.setComment("Leaves the ships chosen in SelectShipsToLeave as a second party in the first free gOtherParties slot: 8 crew\n"
            + "per ship plus whatever the remaining ships cannot hold, gold split by crew, (crew * 7 >> 8) + 1 tons of food,\n"
            + "then TradeScreen(TRADE_PARTY) for goods / cargo2 / cannon / food (repeated with CStr 0xA6 while prices[6] < 0).\n"
            + "Returns encounterParty (slot + 1), 0 if cancelled.\n"
            + "BUG: gParty.crew -= 8 * ships is unchecked; with too few crew it wraps and the land party gets ~65000 men\n"
            + "while the parties are apart. gParty.foodTons -= party food (byte) is unchecked too.");
        retype(d, -0x20, "amounts", new ArrayDataType(us, 7, 2, dtm));
        retype(d, -0x12, "prices", new ArrayDataType(sh, 7, 2, dtm));
        retype(d, -0x22, "shipMask", us);
        setPreComment(toAddr(0x14912L), "BUG: unchecked sub.w - fewer than 8 crew per departing ship wraps gParty.crew to ~65000");
        setPreComment(toAddr(0x14A64L), "BUG: unchecked sub.b - too little food wraps gParty.foodTons");

        Function r = getFunctionAt(toAddr(0x14AEAL));
        r.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED);
        String rc = r.getComment();
        String keep = rc != null && rc.contains("Note:") ? "\n" + rc.substring(rc.indexOf("Note:")) : "";
        r.setComment("Merges gOtherParties[encounterParty - 1] back: crew and gold10, ships (CStr 0xA7 picks ships to abandon over 8),\n"
            + "then TradeScreen(TRADE_LEAVE) for its food / goods / cargo2 / cannon and, if the hold overflows,\n"
            + "TradeScreen(TRADE_OVERBOARD). Frees the slot, hides its map sprite, encounterParty = 0, ComputeMorale." + keep);
        retype(r, -0x18, "prices", new ArrayDataType(sh, 5, 2, dtm));
        retype(r, -0xE, "amounts", new ArrayDataType(us, 5, 2, dtm));

        for (Function f : new Function[]{d, r}) println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void retype(Function f, int off, String name, DataType t) throws Exception {
        StackFrame fr = f.getStackFrame();
        for (int o = off; o < off + t.getLength(); o++) {
            Variable v = fr.getVariableContaining(o);
            if (v != null) fr.clearVariable(v.getStackOffset());
        }
        fr.createVariable(name, off, t, SourceType.USER_DEFINED);
    }
}
