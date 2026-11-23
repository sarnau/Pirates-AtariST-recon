// The two in-town villain functions, plus the captain name-list selector they switch.
//
// short CheckEvilSpaniardInTown(void) 0x10DD0 - called by VisitGovernor, SackTown and VisitTavern (every loop pass).
//   For each active villain whose town (& 0x3F) is gCurrentCityIndex: CStr 0x100 "You spot the evil Spaniard %n";
//   the villain's town = Random() % gTownCount (any town, any nation, possibly this one again; the trail is not
//   shifted); Duel(100, id, -1, 0). Won (== 1): the villain is removed (nationPlus1 = 0), Anim 28 + CStr 0x101 with
//   CSt#13 [gLostRelative], AddTreasureMapPiece(1). Returns 1 if any villain was here.
//   BUG: villainPresent of this town is not cleared (only MoveVillains, for the town it leaves, and
//   InitNewCareerRandomState do), so the town keeps +128 defenders in land fights and no villain can move there.
//
// short InquireAboutVillains(short source, short town) 0x18ECC - "have you heard of ...": source = CSt#28 entry naming
//   who tells you: 0 the sacked town (AttackTown), 1 the tavern (VisitTavern), 2 the information seller
//   (TavernInfoSeller, town = the town bought), 3 the crew of a captured ship (CaptureShip).
//   Lists the villains whose town or trail (indices -1..3, & 0x3F) contains town (CStr 0x117 menu; the last item
//   leaves). For a chosen villain it searches entries 3..-1 for town (the last, i.e. newest, match wins): entry -1
//   (current town) -> CStr 0x8F "is now in %s" (town); else CStr 0x8E "left for %s" with the next newer entry
//   (index - 1). Marks the matched entry with bit 7 (never tested) and logs event 9 (town | villain << 6).
//   Returns 1 if the menu was shown, else 0. For index -1 the "newer" read is +2 (Villain.unused2); that value is
//   discarded (see open_data.md).
//
// gNameListSel (0x3E4C7, was DAT_0003e4c7): byte 0..3, random per game (InitSchedules). FormatCaptainName takes
//   surnames from STR# gNameListSel and (bit 7 ids) names from STR# gNameListSel + 1. Both villain functions set it
//   to (sel + 3) & 3 on entry and (sel + 1) & 3 on exit, so the evil Spaniards' names come from the list before
//   the one used for other captains. A few other functions shift it the same way around their name output.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyVillainTown extends GhidraScript {
    @Override public void run() throws Exception {
        DataType sh = ShortDataType.dataType;
        Function c = getFunctionAt(toAddr(0x10DD0L));
        c.setName("CheckEvilSpaniardInTown", SourceType.USER_DEFINED);
        c.updateFunction("__stdcall", new ReturnParameterImpl(sh, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        c.setComment("Each active villain in this town (town & 0x3F == gCurrentCityIndex): CStr 0x100 'You spot the evil Spaniard',\n"
            + "he moves to Random() % gTownCount (any town; trail not shifted), Duel(100, id, -1, 0). Won: villain removed,\n"
            + "Anim 28 + CStr 0x101 (where the relative is, CSt#13 [gLostRelative]), AddTreasureMapPiece(1).\n"
            + "Returns 1 if a villain was here. Names via gNameListSel - 1 while it runs.\n"
            + "BUG: villainPresent of this town stays set (+128 defenders, no villain can move here) until a new career.");

        Function q = getFunctionAt(toAddr(0x18ECCL));
        q.setName("InquireAboutVillains", SourceType.USER_DEFINED);
        q.updateFunction("__stdcall", new ReturnParameterImpl(sh, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED,
            new ParameterImpl("source", sh, currentProgram), new ParameterImpl("town", sh, currentProgram));
        q.setComment("source = CSt#28 informant: 0 sacked town, 1 tavern, 2 information seller, 3 captured crew.\n"
            + "Menu (CStr 0x117) of the villains whose town or trail holds town; for each pick: current town -> CStr 0x8F\n"
            + "'is now in %s', else CStr 0x8E 'left for %s' with the next newer trail entry; sets bit 7 on that entry (never\n"
            + "tested) and logs event 9 (town | villain << 6). Returns 1 if the menu was shown. source is reused for the\n"
            + "CStr id. Names via gNameListSel - 1 while it runs.");

        Address n = toAddr(0x3E4C7L);
        currentProgram.getListing().clearCodeUnits(n, n, false);
        createData(n, ByteDataType.dataType);
        Symbol s = getSymbolAt(n);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName("gNameListSel", SourceType.USER_DEFINED);
        else createLabel(n, "gNameListSel", true, SourceType.USER_DEFINED);
        setEOLComment(n, "0..3, random per game: FormatCaptainName surnames from STR# sel (bit-7 ids: sel + 1); villain code uses sel - 1");

        for (Function f : new Function[]{c, q}) println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
