// Batch 6: the remaining game-logic functions (town, governor, tavern, voyage events, career, setup, intro, sea-battle
// panels). Parameter lists come from their frame accesses ((0x8+k,A6), word vs long, pointer use); return types are
// short only where the function returns a value that its caller uses, else void. Existing comments are kept (most say
// "Game rules, see analysis/game_rules.md"); a few get a short comment where the analysis added something.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyGameBatch extends GhidraScript {
    DataTypeManager dtm;
    DataType sh, us, lg, v, vp, cp, rectP, pointP, handle, dbl, bp, shp;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        sh = ShortDataType.dataType; us = UnsignedShortDataType.dataType; lg = LongDataType.dataType; v = VoidDataType.dataType;
        vp = new PointerDataType(v, 4, dtm); cp = new PointerDataType(CharDataType.dataType, 4, dtm);
        rectP = new PointerDataType(findType("Rect"), 4, dtm); pointP = new PointerDataType(findType("Point"), 4, dtm);
        handle = findType("Handle"); dbl = DoubleDataType.dataType; bp = new PointerDataType(ByteDataType.dataType, 4, dtm);
        shp = new PointerDataType(sh, 4, dtm);

        s("_start", v, "Mark Williams C crt0 2.1.7 (CRTS0.O): the TOS entry; basepage at 4(SP).", "basepage", vp);
        k("ShowTownArrival", v); k("LeaveTown", v);
        k("DividePlunder", sh); k("NewExpedition", v); k("VisitMerchant", v);
        k("AttackTown", sh); k("ArriveAtTown", sh); k("CityInformationScreen", v);
        k("SelectCityFromList", sh, "listRect", rectP, "count", sh);
        k("GetCityListItemRect", v, "r", rectP, "index", sh);
        k("CityListColumnFromX", sh, "x", sh);
        k("TownGrowth", v); k("TownConquest", v); k("DiplomacyEvent", sh); k("TownEvent", v);
        s("AdvanceTreasureRoute", v, "Moves the treasure fleet / silver train: next stop = step + 1 or + 2 (random) along route\n"
            + "(town indices, up to 15), skipping non-Spanish towns; that town gains 10 prosperity, and for the treasure fleet\n"
            + "(pos == 0x3E4C5) its gold1000 is quartered. *pos = the stop, *town = the town or -1 at the end.\n"
            + "Game rules, see analysis/game_rules.md", "pos", bp, "town", bp, "route", cp, "step", sh);
        k("MonthlyUpdate", v, "boxX", sh, "boxY", sh);
        k("GovernorWarNews", v); k("LostRelativeNews", sh); k("DeliverPirates", v); k("Promote", sh); k("OfferRansom", sh);
        k("GovernorsDaughter", sh); k("SellLetterOfMarque", sh, "price", us); k("VisitGovernor", v);
        k("PlaceCastawayOnIsland", v);
        k("Retire", lg);
        k("RetirementReport", v, "ranks", sh, "years", sh, "score", dbl);
        k("PiratePointsAndJob", sh, "ranks", sh, "years", sh, "job", shp);
        k("PlayCareer", v); k("RestoreStateAfterLoad", v);
        k("GameMainLoop", sh, "state", sh);
        k("ComputeMorale", v);
        k("AdvanceDays", v, "days", sh, "boxX", sh, "boxY", sh);
        k("ShowShipsLog", v, "mode", sh);
        k("AddLogEntry", v, "type", sh, "param", sh);
        k("ShowTreasureFleet", v); k("ShowSilverTrain", v);
        k("ApplyRepChange", v, "delta", sh);
        k("ResetParty", v, "gold10", us);
        k("CrewLeaves", v, "count", us);
        k("CheckCareerOver", v);
        s("RemoveShip", sh, "Removes gParty.ships[index]. The last ship: castaway (inPort 0: PlaceCastawayOnIsland) or put ashore\n"
            + "next to the town, then Imprisoned. Otherwise keepCargo 0 loses the ship's share (its fleet points / the fleet's)\n"
            + "of gold and cargo.\nGame rules, see analysis/game_rules.md", "index", sh, "keepCargo", sh, "inPort", sh);
        k("CheckCrewAndHold", sh); k("Imprisoned", v); k("MissionReached", v);
        k("TitleMenu", v); k("ClearGameState", v); k("InitLoadedEra", v);
        k("LoadCities", v, "era", sh); k("LoadMainTables", v, "era", sh);
        k("ChooseEraAndStart", v); k("ChooseFamousExpedition", v);
        k("ChooseStartingSetup", handle, "nation", sh);
        k("InitSchedules", v);
        k("ApplyStartingSetup", v, "setup", handle);
        k("RunIntroScript", sh, "setup", us);
        k("SailingMasterAdvice", v);
        k("SelectMonthFromGrid", sh, "grid", rectP, "count", sh);
        k("GetMonthCellRect", v, "r", rectP, "month", sh);
        k("InitSystem", v);
        k("CaptureShip", v, "type", sh, "damage", sh, "guns", sh);
        k("DrawSeaBattlePanel", v, "playerPos", pointP, "enemyPos", pointP, "msgPos", pointP, "fort", sh);
        k("DrawShipDamage", v, "playerDamage", sh, "enemyDamage", sh, "h1", sh, "v1", sh, "h2", sh, "v2", sh);
        k("DrawWindInfo", v, "centerX", sh, "y", sh, "strength", sh, "direction", sh);
        k("InitNewCareerRandomState", sh);
        s("CheckQuizAnswer", v, "Intro quiz result: right (the setup matches the answer derived from the schedule): reputations +16\n"
            + "unless gGameFlags & GF_LOADED_GAME, bonus {100, 0x20, 0x14, 0x10}; wrong: gDifficulty = 4, no cannon, 80 gold,\n"
            + "gWounds = 8, bonus {10, 0x10, 200, 0x20}; then bytes {3, 5, 0, 0xFF} at bonus + 8.", "bonus", shp);
        k("TakeSunSight", v);
        k("SunSightLoop", v, "x", sh, "y", sh);
        k("CapturedByEnemy", v); k("TavernTellExploits", v); k("TavernRecruit", sh);
        k("TavernInfoSeller", sh, "town", sh, "price", us);
        k("TavernMapSeller", sh); k("VisitTavern", v);
        k("DrawMaskedBitmap", v, "screen", vp, "x", sh, "y", sh, "planes", new PointerDataType(us, 4, dtm), "width", sh,
            "height", sh, "mask", new PointerDataType(us, 4, dtm), "clip", rectP, "xorMode", sh);
        println("ok");
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }

    Function apply(String name, DataType ret, Object... ps) throws Exception {
        java.util.List<Function> l = getGlobalFunctions(name);
        if (l.size() != 1) throw new Exception(name + ": " + l.size());
        Function f = l.get(0);
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
        return f;
    }

    void k(String name, DataType ret, Object... ps) throws Exception { apply(name, ret, ps); }   // keeps the comment

    void s(String name, DataType ret, String comment, Object... ps) throws Exception { apply(name, ret, ps).setComment(comment); }
}
