// Town / governor / tavern / retirement helpers: stack locals, parameters and single-purpose registers.
// (Ghidra frame offset = fp offset - 4; the fp offsets are given here.)
// GovernorWarNews: fp-0x9A buf[32] rank title, then the allies / enemies format line and the closing line;
//   fp-0x7A fmt[32] CSt GOVERNOR_WAR_NEWS line 0; fp-0x5A/-0x4A/-0x3A adj1/adj2/adj3 nation adjectives of the
//   1st/2nd/3rd nation; fp-0x22 conj[8] line 7, put before the enemies line when there are allies (else "");
//   fp-0x1A part Handle (one line), fp-0x16 text Handle (whole news); fp-0x12 enemies[3] (matrix -1 war),
//   fp-0xC allies[3] (matrix +1); fp-6 enemyCount, fp-4 allyCount, fp-2 i (also the closing line 6 / 8).
// GovernorsDaughter: fp-0x10A buf[16], fp-0xFA fmt[240] informant news; fp-0x10E news Handle; fp-0xA nameId
//   (nation*32 + (town&3)*8 + class*2 + 1: her name, and the rival in the duel); fp-8 choice; fp-6 affection
//   ((difficulty + gold10/499 + 2*rank) / (class+1), halved, doubled by special skill 4); fp-4 class
//   ((daughter & 0xC) >> 2); fp-2 daughter (the City.daughter byte).
// VisitGovernor: fp-6 price long 20 * (4 - rep^3); fp-2 rep (gReputation[gCityNation]).
// Missions: fp-0xA target City *; fp-6 relation (gNationMatrix[gCityNation][target nation]); fp-4 targetIndex;
//   fp-2 type (1..5 = rnd(5)+1). Registers: tries (10 picks per type), typeIndex (= type - 1).
// Promote: fp-0x84 nationAdj[32], fp-0x64 title[96]; fp-4 surplus rep - (newRank^2 + 2), then + attitude =
//   the land grant in 50-acre units; fp-2 newRank.
// SellLetterOfMarque: fp-0x14 msgId CStrId, fp-0x12 choice, fp-0x10 nationAdj[16]; param price.
// LostRelativeNews: fp-0x8E freeCount, fp-0x8C freeNations[4] (1 = no villain of that nation, then compacted to
//   the list of free nations), fp-0x84 relative[128] (CSt RELATIVES name); fp-4 i; fp-2 townOrId (random Spanish
//   town, then the villain id nation*8 + rnd(8)). Registers: villain (the free gVillains slot), nation.
// TavernRecruit: fp-0x20 fame[16] (FameWord), fp-0x10 rankTitle[16]. Register men.
// TavernTellExploits: fp-0x4E entry LogEntry * (the last notable log entry), fp-0x4A exploit (CSt TAVERN_EXPLOITS
//   index = entry type & 0x3F, 0 = none), fp-0x48 format Handle (CStr with the exploit word), fp-0x44 text
//   Handle (the final text), fp-0x40 buf[32], fp-0x20 word[32].
// SackTown: fp-0x2A defenders (citizens100*10, then + rnd(citizens100*10)); fp-0x14 quantity[16] (CSt QUANTITY);
//   fp-4 tmp (hidden level min((alert-12)/15, 2), then loot/50 gold taken, then the new governor's nation);
//   fp-2 i. loot / prices were already named.
// LeaveTown: fp-2 n (deserters (3 - morale) * crew / 15, then the random prisoner slot). Registers slot, prisoner.
// TownMenu: fp-4 again (1 = show the town menu again, 0 leave; DividePlunder's result); fp-2 days (3 per action).
// TravelMenu: fp-0x46 i; fp-0x44 kindItem[32] (CSt PARTY_MENU[kind]), fp-0x24 month[32]; fp-4 kind (0 on foot,
//   1 in town, 2 at sea, 3 another party met); fp-2 choice. Registers dayOfMonth, year.
// CityInformationScreen: fp-0x6C savePtr BitMap * (-> saveBits), fp-0x68 saveBits BitMap (the save area for
//   ShowCityInfo), fp-0x5A done, fp-0x58 title[64], fp-0x18 buttonRect (Continue), fp-0x10 listRect (the city
//   list), fp-8 frame (the screen window). Registers i, city, sel.
// SelectCityFromList: fp-0x22 event, fp-0x12 itemRect (the inverted item), fp-0xA pt (global mouse position),
//   fp-6 result (-2 = still tracking, -1 Continue, else the city), fp-4 previous (highlighted item), fp-2 item.
// SailingMasterAdvice: fp-0xC6 dirNS[16], fp-0xB6 dirEW[16], fp-0xA6 buf[128]; fp-0x26 line Handle,
//   fp-0x22 text Handle, fp-0x1E distWord Handle ("a few" / "many"); fp-0x1A dy, fp-0x18 dx, fp-0x16 dist
//   (|dx|+|dy|), fp-0x14 curY, fp-0x12 curX, fp-0x10 bestDist[4], fp-8 nearest[4] (town per nation, -1 none).
//   Registers nation, size.
// CapturedByEnemy: fp-0x22 away (char: not the own-nation town: CSt MELEE_LABELS[4] for the place and no
//   PlacePartyNextToTown), fp-0x20 buf[32].
// PiratePointsAndJob: fp-0x116 panel Rect, fp-0x10E text Handle, fp-0x10A buf[32], fp-0xEA jobName[32],
//   fp-0xCA fmt[192]; fp-0xA noble (min((points-100)/20, 4)), fp-8 jobIndex (CSt RETIRE_JOBS, then
//   ANIM_ADVISOR + job), fp-6 points, fp-4 score (long).
// HealthLevel: fp-2 level. FameWord: fp-2 index.
// Most typed locals are forwarded through registers by the decompiler; the second renameHighs pass names those
// copies (newsText / partText, daughterByte / cls, surplusThenAcres, townThenId, garrison, cityX / cityY / advice,
// gold10 / land50 / married / rescued / wounds / fameThenPoints, ...). Reused temporaries stay generated.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyTownLocals extends GhidraScript {
    DataTypeManager dtm;
    DataType S = ShortDataType.dataType, US = UnsignedShortDataType.dataType, C = CharDataType.dataType,
             B = ByteDataType.dataType, L = LongDataType.dataType;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType handle = t("Handle"), rect = t("Rect"), point = t("Point"), cstrId = t("CStrId");
        DataType cityP = ptr(t("City")), logP = ptr(t("LogEntry")), bitmap = t("BitMap"), event = t("EventRecord");
        Function f; StackFrame fr;

        f = fn("GovernorWarNews"); fr = f.getStackFrame();
        set(fr, -0x9e, "buf", chars(32), "rank title, then the allies / enemies format line, then the closing line");
        set(fr, -0x7e, "fmt", chars(32), "CSt GOVERNOR_WAR_NEWS line 0");
        set(fr, -0x5e, "adj1", chars(16), "first nation's adjective");
        set(fr, -0x4e, "adj2", chars(16), "second nation's adjective");
        set(fr, -0x3e, "adj3", chars(24), "third nation's adjective");
        set(fr, -0x26, "conj", chars(8), "CSt GOVERNOR_WAR_NEWS line 7 before the enemies line when there are allies, else empty");
        set(fr, -0x1e, "part", handle, "one formatted line");
        set(fr, -0x1a, "text", handle, "the whole news text");
        set(fr, -0x16, "enemies", arr(S, 3), "nations at war (matrix -1)");
        set(fr, -0x10, "allies", arr(S, 3), "allied nations (matrix +1)");
        set(fr, -0x0a, "enemyCount", S, null);
        set(fr, -0x08, "allyCount", S, null);
        set(fr, -0x06, "i", S, "nation loop, then the closing line (6 war and rep >= 2, else 8)");
        renameHighs(f, "iVar3", "len");
        renameHighs(f, "iVar8", "line");

        f = fn("GovernorsDaughter"); fr = f.getStackFrame();
        set(fr, -0x112, "news", handle, "informant news text");
        set(fr, -0x10e, "buf", chars(16), "difficulty / rank title / informant line");
        set(fr, -0xfe, "fmt", chars(240), "CSt INFORMANT_NEWS line 0");
        set(fr, -0x0e, "nameId", S, "nation*32 + (town&3)*8 + class*2 + 1: her name and the duel rival");
        set(fr, -0x0c, "choice", S, "1 = court her");
        set(fr, -0x0a, "affection", US, "(difficulty + gold10/499 + 2*rank) / (class+1), halved, doubled by skill 4");
        set(fr, -0x08, "daughterClass", S, "(daughter & 0xC) >> 2");
        set(fr, -0x06, "daughter", US, "City.daughter byte");

        f = fn("VisitGovernor"); fr = f.getStackFrame();
        set(fr, -0x0a, "price", L, "20 * (4 - rep^3); < 10 -> daughter, else letter of marque at this price");
        set(fr, -0x06, "rep", S, "gReputation[gCityNation]");
        renameHighs(f, "iVar2", "repReg");

        f = fn("Missions"); fr = f.getStackFrame();
        set(fr, -0x0e, "target", cityP, "mission target town");
        set(fr, -0x0a, "relation", C, "gNationMatrix[gCityNation][target nation]");
        set(fr, -0x08, "targetIndex", S, null);
        set(fr, -0x06, "type", S, "mission type rnd(5) + 1");
        renameHighs(f, "iVar6", "tries");
        renameHighs(f, "iVar3", "typeIndex");

        f = fn("Promote"); fr = f.getStackFrame();
        set(fr, -0x88, "nationAdj", chars(32), null);
        set(fr, -0x68, "title", chars(96), "new rank title");
        set(fr, -0x08, "surplus", S, "rep - (newRank^2 + 2); then + attitude = land grant (50 acres each)");
        set(fr, -0x06, "newRank", US, "gRank + 1");

        f = fn("SellLetterOfMarque"); fr = f.getStackFrame();
        set(fr, -0x18, "msgId", cstrId, "offended / dinner offer text");
        set(fr, -0x16, "choice", S, "0 = buy");
        set(fr, -0x14, "nationAdj", chars(16), null);

        f = fn("LostRelativeNews"); fr = f.getStackFrame();
        set(fr, -0x92, "freeCount", US, null);
        set(fr, -0x90, "freeNations", arr(S, 4), "1 = no villain of that nation; then the list of free nations");
        set(fr, -0x88, "relative", chars(128), "CSt RELATIVES[gLostRelative]");
        set(fr, -0x08, "i", S, null);
        set(fr, -0x06, "townOrId", S, "random Spanish town, then the villain id nation*8 + rnd(8)");
        renameHighs(f, "pVVar4", "villain");
        renameHighs(f, "iVar1", "nation");

        f = fn("TavernRecruit"); fr = f.getStackFrame();
        set(fr, -0x24, "fame", chars(16), "FameWord");
        set(fr, -0x14, "rankTitle", chars(16), null);
        renameHighs(f, "iVar3", "men");

        f = fn("TavernTellExploits"); fr = f.getStackFrame();
        set(fr, -0x52, "entry", logP, "last notable log entry");
        set(fr, -0x4e, "exploit", S, "CSt TAVERN_EXPLOITS index (entry type & 0x3F), 0 none");
        set(fr, -0x4c, "format", handle, "CStr with the exploit word");
        set(fr, -0x48, "text", handle, "final text");
        set(fr, -0x44, "buf", chars(32), null);
        set(fr, -0x24, "word", chars(32), "rank title / ship type");
        renameHighs(f, "pLVar6", "entryReg");
        renameHighs(f, "ppcVar4", "formatReg");
        renameHighs(f, "bVar1", "nation");

        f = fn("SackTown"); fr = f.getStackFrame();
        set(fr, -0x2e, "defenders", US, "citizens100*10, then + rnd(citizens100*10)");
        set(fr, -0x18, "quantity", chars(16), "CSt QUANTITY");
        set(fr, -0x08, "tmp", S, "hidden level, then gold taken loot/50, then the new governor's nation");

        f = fn("LeaveTown"); fr = f.getStackFrame();
        set(fr, -0x06, "n", US, "deserters (3 - morale) * crew / 15, then the random prisoner slot");
        renameHighs(f, "uVar1", "slot");
        renameHighs(f, "pCVar3", "prisoner");

        f = fn("TownMenu"); fr = f.getStackFrame();
        set(fr, -0x08, "again", B, "1 = show the menu again; DividePlunder result");
        set(fr, -0x06, "days", S, "days to pass before the menu (3, 0 after load / TravelMenu)");

        f = fn("TravelMenu"); fr = f.getStackFrame();
        set(fr, -0x4a, "i", S, null);
        set(fr, -0x48, "kindItem", chars(32), "CSt PARTY_MENU[kind]");
        set(fr, -0x28, "month", chars(32), null);
        set(fr, -0x08, "kind", B, "0 on foot, 1 in town, 2 at sea, 3 another party met");
        set(fr, -0x06, "choice", US, "menu pick, 0 continue travels");
        renameHighs(f, "iVar3", "dayOfMonth");
        renameHighs(f, "iVar4", "year");

        f = fn("CityInformationScreen"); fr = f.getStackFrame();
        set(fr, -0x70, "savePtr", ptr(bitmap), "-> saveBits");
        set(fr, -0x6c, "saveBits", bitmap, "ShowCityInfo save area");
        set(fr, -0x5e, "done", S, null);
        set(fr, -0x5c, "title", chars(64), "CSt CITY_INFO_TITLES lines");
        set(fr, -0x1c, "buttonRect", rect, "Continue button");
        set(fr, -0x14, "listRect", rect, "the city list");
        set(fr, -0x0c, "frame", rect, "the window");
        renameHighs(f, "iVar2", "i");
        renameHighs(f, "pCVar3", "city");
        renameHighs(f, "sVar1", "sel");

        f = fn("SelectCityFromList"); fr = f.getStackFrame();
        set(fr, -0x26, "event", event, null);
        set(fr, -0x16, "itemRect", rect, "inverted item");
        set(fr, -0x0e, "pt", point, "global mouse position");
        set(fr, -0x0a, "result", S, "-2 tracking, -1 Continue, else the city");
        set(fr, -0x08, "previous", S, "highlighted item (count+1 = none)");
        set(fr, -0x06, "item", S, "item under the mouse (count+1 = none)");

        f = fn("SailingMasterAdvice"); fr = f.getStackFrame();
        set(fr, -0xca, "dirNS", chars(16), "CSt DIRECTIONS 0 / 1, or empty");
        set(fr, -0xba, "dirEW", chars(16), "CSt DIRECTIONS 3 / 2, or empty");
        set(fr, -0xaa, "buf", chars(128), null);
        set(fr, -0x2a, "line", handle, "one city line");
        set(fr, -0x26, "text", handle, "whole advice");
        set(fr, -0x22, "distWord", handle, "CStr a few / many");
        set(fr, -0x1e, "dy", S, null);
        set(fr, -0x1c, "dx", S, null);
        set(fr, -0x1a, "dist", S, "|dx| + |dy|");
        set(fr, -0x18, "curY", US, null);
        set(fr, -0x16, "curX", US, null);
        set(fr, -0x14, "bestDist", arr(S, 4), "per nation");
        set(fr, -0x0c, "nearest", arr(S, 4), "nearest town per nation, -1 none");
        renameHighs(f, "index", "nation");
        renameHighs(f, "SVar4", "size");

        f = fn("CapturedByEnemy"); fr = f.getStackFrame();
        set(fr, -0x26, "away", C, "not in an own-nation town: place = CSt MELEE_LABELS[4], no PlacePartyNextToTown");
        set(fr, -0x24, "buf", chars(32), "place name, then the difficulty");
        renameHighs(f, "bVar1", "awayReg");

        f = fn("PiratePointsAndJob"); fr = f.getStackFrame();
        set(fr, -0x11a, "panel", rect, "right panel 186..319 x 0..199");
        set(fr, -0x112, "text", handle, null);
        set(fr, -0x10e, "buf", chars(32), null);
        set(fr, -0xee, "jobName", chars(32), null);
        set(fr, -0xce, "fmt", chars(192), "CSt RETIRE_NOBILITY line 0");
        set(fr, -0x0e, "noble", S, "min((points-100)/20, 4); >= 0 -> CSt RETIRE_NOBILITY[noble+1]");
        set(fr, -0x0c, "jobIndex", S, "CSt RETIRE_JOBS index, then ANIM_ADVISOR + job");
        set(fr, -0x0a, "points", S, "int(score/330 * (25-years)/20)");
        set(fr, -0x08, "score", L, null);

        f = fn("HealthLevel"); fr = f.getStackFrame();
        set(fr, -0x06, "level", US, null);
        f = fn("FameWord"); fr = f.getStackFrame();
        set(fr, -0x06, "index", S, null);
        // Second pass: the register copies the decompiler forwards the typed locals into (names as they are
        // after the typing above; one decompile per function, so the numbering cannot shift in between)
        renameHighs(fn("GovernorWarNews"), "dst", "newsText", "ppcVar2", "partText", "iVar7", "lineNo", "index", "closing");
        renameHighs(fn("GovernorsDaughter"), "bVar1", "daughterByte", "iVar2", "cls", "h", "informText");
        renameHighs(fn("Missions"), "bVar1", "rel");
        renameHighs(fn("Promote"), "iVar1", "surplusThenAcres", "grant", "surplusThenAcres");
        renameHighs(fn("SellLetterOfMarque"), "sVar2", "paid");
        renameHighs(fn("LostRelativeNews"), "iVar3", "townThenId");
        renameHighs(fn("SackTown"), "uVar6", "garrison", "NVar7", "nationThenParam");
        renameHighs(fn("LeaveTown"), "pCVar2", "prisoner");
        renameHighs(fn("TravelMenu"), "iVar3", "year");
        renameHighs(fn("CityInformationScreen"), "bVar1", "doneFlag", "sVar2", "sel", "iVar3", "i", "pCVar4", "city");
        renameHighs(fn("SelectCityFromList"), "index", "hovered");
        renameHighs(fn("SailingMasterAdvice"), "uVar6", "cityX", "uVar7", "cityY", "ppcVar2", "advice", "SVar5", "size");
        renameHighs(fn("PiratePointsAndJob"), "uVar1", "gold10", "uVar3", "land50", "iVar4", "fameThenPoints",
                    "uVar5", "married", "uVar6", "rescued", "uVar7", "wounds", "text_00", "jobText");
        println("ApplyTownLocals done");
    }
    Function fn(String n) { return getGlobalFunctions(n).get(0); }
    DataType chars(int n) { return new ArrayDataType(CharDataType.dataType, n, 1); }
    DataType arr(DataType t, int n) { return new ArrayDataType(t, n, t.getLength()); }
    DataType ptr(DataType t) { return new PointerDataType(t, 4, dtm); }
    DataType t(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    // Renames several high symbols from one decompile; skips a pair whose target name already exists (re-runs).
    void renameHighs(Function f, String... pairs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Map<String, HighSymbol> m = new java.util.HashMap<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); m.put(h.getName(), h); }
        for (int i = 0; i < pairs.length; i += 2) {
            HighSymbol h = m.get(pairs[i]);
            if (h == null || m.containsKey(pairs[i + 1])) continue;
            HighFunctionDBUtil.updateDBVariable(h, pairs[i + 1], null, SourceType.USER_DEFINED);
        }
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception(name + ": offset " + off + " inside " + v.getName());
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        if (cmt != null) v.setComment(cmt);
    }
}
