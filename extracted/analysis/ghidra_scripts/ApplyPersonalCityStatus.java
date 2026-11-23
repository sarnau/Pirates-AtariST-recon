// ShowPersonalStatus and ShowCityInfo (+ the two helpers whose wrong signatures confused ShowPersonalStatus).
//
// void ShowPersonalStatus(void) 0x13F48 - TravelMenu choice 2. Standings, one line per nation in the order England,
//   France, Holland, Spain (i = 1..4, nation = i & 3), CStr 0x4E "  %s %s" = CSt#9[nation] + title:
//     gRank[nation] != 0 -> CSt#4[rank] (Ensign .. Duke); else by gReputation[nation]: >= 2 CSt#0x81[0] "Letter of
//     Marque", 0..1 [1] "(no title)", -3..-1 [2] "wary", < -3 [3] "hostile".
//   Then CStr 0x8C (frame style 3) "Personal status: %h / %h Age: %u, %s health / Wealth: %u0 gold pieces / Land: %u
//   acres / Reputation: %s %s" with: CStr 0x4F "(married)" if gMarried (else none), the standings, gYearsInEra + 25,
//   CSt#8[HealthLevel()], gPersonalGold10, gLand50Acres * 50, FameWord (CSt#6[fame]), CSt#7[gDifficulty].
//   The arguments are pushed around the helper calls; with HealthLevel, FameWord and FormatIndString typed
//   (ApplyFormatIndString.java) the decompiler attributes them to ShowCStrWindowFormatted.
//
// short HealthLevel(void) 0x184AA - (gWounds + gYearsInEra - gYearsElapsed) / (3 + (gSpecialSkill == 5)),
//   capped at 3: index into CSt#8 fine / good / fair / poor (special skill 5 slows it).
// char *FameWord(char *buf) 0x14478 - FormatIndString(buf, 6, clamp(gFame / 4 + 1, 0, 5)); D0 = buf.
//
// void ShowCityInfo(City *city, short x, short y) 0x11A72 - frame style 1, ShowTextWindow(x, y, ...):
//   unknown town (no CITY_KNOWN): CSt#0x83[1] "%s (no info)" with the name; else CSt#0x83[0]
//   "%c %s (%s) %h %d soldiers %d citizens %h %s": colour nation + 0x10, name, CSt#9[nation], forts line (CSt#0x83[2]
//   "%s fort%s" with CSt#15[forts] and "s" for more than one, or none), soldiers10 * 10, citizens100 * 100, gold line
//   (CSt#0x83[3] "%u,000 gold", or none), CSt#14[prosperity >> 6] struggling .. wealthy.
//   FormatIndString only copies the strings; FormatCString does the formatting with the arguments pushed earlier
//   (shown correctly since ApplyFormatIndString.java locked FormatIndString's prototype).
//   Callers: CityInformationScreen (0x98, 2), TavernInfoSeller (0xB0, 2), ShowTownArrival (0xB0, 2).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyPersonalCityStatus extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, cp = new PointerDataType(CharDataType.dataType, 4, dtm);
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes("City", l);
        DataType city = null;
        for (DataType t : l) if (t.getName().equals("City")) city = t;
        DataType cityP = new PointerDataType(city, 4, dtm);

        sig(0x184AAL, sh, "Health index for CSt#8 (fine, good, fair, poor): (gWounds + gYearsInEra - gYearsElapsed) /\n"
            + "(3 + (gSpecialSkill == 5)), capped at 3. No arguments.");
        sig(0x14478L, cp, "FormatIndString(buf, 6, clamp(gFame / 4 + 1, 0, 5)): the fame word (cowardly .. infamous); returns buf.",
            "buf", cp);
        sig(0x13F48L, VoidDataType.dataType, "TravelMenu choice 2. CStr 0x8C (frame 3): married, standings (CStr 0x4E per nation England,\n"
            + "France, Holland, Spain: CSt#9 + CSt#4[rank] or CSt#0x81 by reputation >= 2 / >= 0 / >= -3 / below),\n"
            + "age gYearsInEra + 25, CSt#8[HealthLevel()], wealth gPersonalGold10, land gLand50Acres * 50, FameWord +\n"
            + "CSt#7[gDifficulty]. Waits for a click.");
        sig(0x11A72L, VoidDataType.dataType, "City text at (x, y), frame style 1. Unknown town: CSt#0x83[1] '(no info)'. Known:\n"
            + "CSt#0x83[0] '%c %s (%s) %h %d soldiers %d citizens %h %s' = nation colour, name, CSt#9[nation], forts line,\n"
            + "soldiers10 * 10, citizens100 * 100, gold line, CSt#14[prosperity >> 6]; FormatCString formats them.",
            "city", cityP, "x", sh, "y", sh);
        println("ok");
    }

    void sig(long at, DataType ret, String comment, Object... ps) throws Exception {
        Function f = getFunctionAt(toAddr(at));
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        String c = f.getComment();
        String keep = c != null && c.contains("Game rules") ? "\nGame rules, see analysis/game_rules.md" : "";
        f.setComment(comment + keep);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
