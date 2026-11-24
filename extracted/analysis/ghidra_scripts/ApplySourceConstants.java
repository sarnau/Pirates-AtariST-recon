// Brings Ghidra in line with the named constants of the rebuilt source (source/dat/src): the #define groups of
// pirates.h, qdraw.h, event.h, strbtn.h and the module-local groups at the top of the .c files become /Pirates
// enums with the same names and values (2 bytes; a 1-byte twin <Name>8 where a field or global is a byte), and
// are applied where the use is unambiguous:
//   - struct fields, globals, parameters, return types and single-purpose stack locals;
//   - menu results: the register that holds a ShowCStrMenu(Formatted) result is split out at the call as a new
//     local of the menu's enum (TownMenu, ArriveAtTown, TitleMenu, CaptureShip, Retire, ConfirmAction,
//     TavernInfoSeller), so the switch / compare reads TOWN_GOVERNOR, ARRIVE_SNEAK, MENU_YES ...;
//   - equates where no type can carry the name: the CSt# entry index of FormatIndString(buf, CSTL_x, index)
//     (LABEL_RELOADING, ARRIVAL_FLEET, WAR_NEWS_AND ...), the constant opponent of Duel, the informant group of
//     InquireAboutVillains, the special skill of InitBattleStruct, and the compare constants of the menus whose
//     choice the source names with a single define (RANSOM_TAKE, LURE_RETURN, MENU_HAIL ...).
// Ghidra keeps one name per value in each enum: source aliases (ARRIVE_UNDECIDED, FLAG_COLOR, SHIP_TYPES_DAMAGED
// ...) stay out. Bit flags are plain enums. CheckSourceConstants.java compares the groups with the source.
// Group L2 added CareerState, TradeRow, the retirement CSt# lines (256..261), COLOR_GREEN and HOF_SHOW_ONLY.
// Run ApplyDecimalCoords.java again afterwards (its equates depend on the decompiled p-code). Re-runnable.
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.database.symbol.EquateManager;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplySourceConstants extends GhidraScript {
    DataTypeManager dtm;
    final CategoryPath cat = new CategoryPath("/Pirates");
    final Map<String, DataType> E = new HashMap<>();
    int applied = 0, skipped = 0, equates = 0, splits = 0;

    // ---- enum definitions: {name, value, comment} ----------------------------------------------------------
    static Object[] m(String n, long v, String c) { return new Object[]{n, v, c}; }

    void defineEnums() throws Exception {
        // pirates.h, group X
        mk("Difficulty", true, "gDifficulty: CSt#7 (CSTL_DIFFICULTY)",
            m("DIFFICULTY_APPRENTICE", 0, ""), m("DIFFICULTY_JOURNEYMAN", 1, ""), m("DIFFICULTY_ADVENTURER", 2, ""),
            m("DIFFICULTY_SWASHBUCKLER", 3, ""), m("DIFFICULTY_DUELIST", 4, "the hardest level (a wrong quiz answer)"));
        mk("Relation", true, "gNationMatrix: relation between two nations (< 0 war)",
            m("RELATION_WAR", -1, ""), m("RELATION_PEACE", 0, ""), m("RELATION_ALLIANCE", 1, ""));
        mk("RetireResult", false, "Retire's result, main's loop",
            m("RETIRE_NEW_GAME", -1, "the title menu and a new career"), m("RETIRE_PLAY_ON", 0, "return to the pirate life"),
            m("RETIRE_QUIT", 1, "back to the desktop"));
        mk("SteerMode", false, "GetSteeringInput's mode",
            m("STEER_MODE_ZONE_KEYS", -1, "as STEER_MODE_ZONE; a steering key re-centres the mouse"),
            m("STEER_MODE_MOUSE_POS", 0, "mouse movement; returns the re-centred position"),
            m("STEER_MODE_MOUSE_MOVE", 1, "mouse movement; returns its signs"),
            m("STEER_MODE_HEADING", 2, "a turn towards the mouse's heading from the centre"),
            m("STEER_MODE_ZONE", 3, "the screen third the mouse is in"));
        mk("ColorIndex", false, "palette entry: GrafPort.fgColor / bkColor, FillRectColor, Setcolor",
            m("COLOR_BLACK", 0, ""), m("COLOR_BLUE", 1, ""), m("COLOR_GREEN", 2, "food in the trade screen; the melee panel's frame"), m("COLOR_ENEMY_FLAG", 3, "set to the enemy's / defenders' nation colour (seabtl.c, landbtl.c)"),
            m("COLOR_HILITE", 4, "the menu choice under the mouse"), m("COLOR_WATER_A", 5, ""),
            m("COLOR_BACKGROUND", 6, "the default bkColor"), m("COLOR_DIM", 7, "dimmed buttons and menu choices"),
            m("COLOR_TEXT", 9, "normal text"), m("COLOR_WEAPON", 10, "the opponent's weapon (melee.c)"),
            m("COLOR_WATER_B", 11, ""), m("COLOR_FLAG", 13, "the flag in ANIM_TOWN2 / the intro pictures"), m("COLOR_WHITE", 15, ""));
        mk("YesNo", false, "a Yes / No menu (ShowCStrMenu result)", m("MENU_YES", 0, ""), m("MENU_NO", 1, ""));
        mk("FightResult", false, "Duel / Melee / MeleeSetup result",
            m("FIGHT_LOST", -1, ""), m("FIGHT_FLED", 0, ""), m("FIGHT_WON", 1, ""));
        // pirates.h, group Z
        mk("DriveMode", false, "gDriveMode (filesel.c)",
            m("ONE_FLOPPY", 0, ""), m("TWO_FLOPPIES", 1, ""), m("HARD_DISK", 2, ""));
        mk("ResFileId", false, "resource file index (OpenResFile, gResFileNames)",
            m("RES_FILE_A", 0, "APIRATES.REZ, disk A"), m("RES_FILE_B", 1, "BPIRATES.REZ, disk B"),
            m("RES_FILE_BOOT", 2, "OpenResFileWithDiskPrompt: file A, on the boot disk"));
        mk("OpenMode", false, "open / Fopen mode", m("OPEN_READ", 0, ""), m("OPEN_WRITE", 1, ""), m("OPEN_RDWR", 2, ""));
        mk("SeekMode", false, "lseek / Fseek mode", m("SEEK_START", 0, "from the start of the file"));
        // pirates.h, group Y
        mk("Era", true, "gEra: the starting period, year 1560 + 20 * era",
            m("ERA_1560", 0, "The Silver Empire"), m("ERA_1580", 1, "no starting setups"),
            m("ERA_1600", 2, "Merchants and Smugglers: tobacco from here on"), m("ERA_1620", 3, "The New Colonists"),
            m("ERA_1640", 4, "War for Profit: sugar, and the frigate's name"), m("ERA_1660", 5, "The Buccaneer Heroes: the default"),
            m("ERA_1680", 6, "Pirates' Sunset"));
        mk("HiddenSiteId", false, "gHiddenSites index",
            m("SITE_TREASURE", 0, "a pirate treasure: 5 pieces"), m("SITE_RELATIVE", 1, "a lost relative"),
            m("SITE_INCA", 2, "the lost Inca treasure: 4 pieces"));
        mk("VoyageResume", true, "gVoyageResume, VoyageState.initState",
            m("RESUME_NEW", 0, "a new voyage"), m("RESUME_SAVED", 1, "resume the voyage state (a loaded game)"),
            m("RESUME_UNDER_WAY", 2, "the engine block is set up"));
        mk("CoastMode", false, "SetupCoastalBattle's mode",
            m("COAST_TOWN_ATTACK", 0, "the land battle of a town attack"), m("COAST_FORT_BATTLE", 1, "the sea battle against a town's fort"));
        mk("SteerDir", true, "gSteerDir / SteerKey.steerDir bits",
            m("STEER_LEFT", 1, ""), m("STEER_RIGHT", 2, ""), m("STEER_UP", 4, ""), m("STEER_DOWN", 8, ""));
        mk("DaughterFlags", true, "City.daughter bits (the low nibble is random)",
            m("DAUGHTER_CLASS", 0x0C, "bits 2-3: her picture, ANIM_DAUGHT1 + class"),
            m("DAUGHTER_MARRIED", 0x40, "she married the player"), m("DAUGHTER_INFORMANT", 0x80, "she became the player's informant"));
        // pirates.h, group L2
        mk("CareerState", false, "GameMainLoop's state; ArriveAtTown / TownMenu / DividePlunder return one",
            m("CAREER_AT_SEA", 0, "sailing: ArriveAtTown 0, TownMenu leaving"), m("CAREER_IN_TOWN", 1, "the town menu"),
            m("CAREER_OVER", 255, "ends the career (also CheckCareerOver's longjmp value)"));
        mk("TradeRow", false, "TradeScreen's amounts[] / prices[] rows (ROW_MEN = ROW_FOOD in party mode)",
            m("ROW_GOLD", 0, ""), m("ROW_FOOD", 1, "party mode: the men"), m("ROW_GOODS", 2, ""), m("ROW_CARGO2", 3, ""),
            m("ROW_CANNON", 4, "in pairs"), m("ROW_PARTY_FOOD", 5, "party mode only (trade.c)"),
            m("ROW_HOLD", 6, "party mode: the other party's free hold (trade.c)"));
        // retire.c: the CSt# lists of the retirement texts
        mk("RetireRankLine", false, "CSt#256 (CSTL_RETIRE_RANK)",
            m("RR_NO_RANK", 0, "You failed to achieve a rank"), m("RR_TITLE", 1, "You achieved the title of "),
            m("RR_FIRST_RANK", 2, "%s$0 %s"), m("RR_NEXT_RANK", 3, " and %s$0 %s"),
            m("RR_LEVEL", 4, ".. 11: an undistinguished .. an extremely important"), m("RR_LEVEL_MAX", 11, ""));
        mk("RetireWealthLine", false, "CSt#257 (CSTL_RETIRE_WEALTH)",
            m("RW_SENTENCE", 0, "You accumulated the sum of %u0 gold pieces ..."), m("RW_LAND", 1, "and %u acres of land "),
            m("RW_LEVEL", 2, ".. 8: a penniless pauper .. an extremely wealthy man"));
        mk("RetireReputationLine", false, "CSt#258 (CSTL_RETIRE_REPUTATION)",
            m("RREP_CAREER", 0, "Your exploits on the high seas ..."), m("RREP_EXPEDITION", 1, "Your share of the expedition's plunder ..."),
            m("RREP_LEVEL", 2, ".. 8: a cautious and cowardly .. a brave, bold, and fearless"));
        mk("RetireBrideLine", false, "CSt#259 (CSTL_RETIRE_BRIDE)",
            m("RB_NO_BRIDE", 0, "You were unable to find a bride."), m("RB_BRIDE", 1, "Your bride is %s.; + gMarried: her description"));
        mk("RetireMoodLine", false, "CSt#260 (CSTL_RETIRE_MOOD)",
            m("RM_SENTENCE", 0, "In the course of your travels, you become %s."), m("RM_LEVEL", 1, ".. 6: sad and bitter .. happy and fun-loving"));
        mk("RetireNobilityLine", false, "CSt#261 (CSTL_RETIRE_NOBILITY)",
            m("RN_SENTENCE", 0, "Your pirating days are at an end ..."), m("RN_TITLE", 1, ".. 5: (baron) .. (prince)"));
        // pirates.h, older blocks
        mk("Skill", true, "gSpecialSkill: the special ability",
            m("SKILL_FENCING", 1, ""), m("SKILL_NAVIGATION", 2, ""), m("SKILL_GUNNERY", 3, ""),
            m("SKILL_CHARM", 4, ""), m("SKILL_MEDICINE", 5, ""));
        mk("OpponentKind", false, "MeleeRecord.opponent / Duel's opponent when not a CaptainId: CSt#24 (CSTL_OPPONENT_KINDS)",
            m("OPP_GUARD", 0, ""), m("OPP_SUITOR", 1, ""), m("OPP_MUTINEER", 2, ""), m("OPP_ENEMY_CAPTAIN", 3, ""), m("OPP_CAPTAIN", 4, ""));
        // qdraw.h, event.h, strbtn.h
        mk("PortMode", false, "GrafPort.mode",
            m("MODE_NORMAL", 0, ""), m("MODE_OPAQUE", 1, "text drawn on bkColor"), m("MODE_XOR", 2, "lines XORed"));
        mk("EventCode", false, "EventRecord.what (also the bit in the event mask)",
            m("NULL_EVENT", 0, ""), m("MOUSE_DOWN", 1, ""), m("MOUSE_UP", 2, ""), m("KEY_DOWN", 3, ""), m("KEY_UP", 4, ""),
            m("RIGHT_DOWN", 12, "the right mouse button (posted by ikbd.s)"), m("RIGHT_UP", 13, ""));
        mk("ButtonFlags", false, "Button.flags",
            m("BTN_DEFAULT", 1, "drawn with a double frame"), m("BTN_DIMMED", 2, ""), m("BTN_HIDDEN", 4, ""));
        // town.c
        mk("TownChoice", false, "TownMenu (CStr 141)",
            m("TOWN_GOVERNOR", 0, ""), m("TOWN_TAVERN", 1, ""), m("TOWN_MERCHANT", 2, ""), m("TOWN_DIVIDE", 3, ""),
            m("TOWN_INFORMATION", 4, "the travel menu"), m("TOWN_LEAVE", 5, ""));
        mk("ArriveChoice", false, "ArriveAtTown's menu (CStr 151)",
            m("ARRIVE_ENTER", 0, "sail into the harbor / march into town"), m("ARRIVE_ATTACK", 1, ""),
            m("ARRIVE_SNEAK", 2, ""), m("ARRIVE_LEAVE", 3, ""));
        mk("PlunderChoice", false, "DividePlunder's menu",
            m("PLUNDER_EXPEDITION", 0, "plan another expedition"), m("PLUNDER_RETIRE", 1, ""),
            m("PLUNDER_ADVANCE", 2, "advance to the next difficulty level"));
        mk("ShipwrightLine", false, "CSt#136 (CSTL_SHIPWRIGHT); ShipPriceList's mode",
            m("SHIPWRIGHT_SELL", 0, "Would you care to sell any ships?"), m("SHIPWRIGHT_REPAIR", 1, "Would you like any ships repaired?"),
            m("SHIPWRIGHT_NO_THANKS", 2, ""), m("SHIPWRIGHT_PRICE", 3, "%s%s: %u0 gold pieces"),
            m("SHIPWRIGHT_NO_DAMAGE", 4, "%s (no damage)"), m("SHIPWRIGHT_SOLD", 5, ""), m("SHIPWRIGHT_REPAIRED", 6, ""));
        mk("ArrivalLine", false, "CSt#137 (CSTL_TOWN_ARRIVAL_LINES)",
            m("ARRIVAL_ONE_FORT", 0, ""), m("ARRIVAL_FORTS", 1, ""), m("ARRIVAL_FLEET", 2, ""), m("ARRIVAL_TRAIN", 3, ""),
            m("ARRIVAL_SAIL_IN", 4, ""), m("ARRIVAL_MARCH_IN", 5, ""), m("ARRIVAL_INLAND", 6, ""), m("ARRIVAL_SEASIDE", 7, ""),
            m("ARRIVAL_ONE_FORT_LAND", 8, ""), m("ARRIVAL_FORTS_LAND", 9, ""));
        // travel.c
        mk("TravelChoice", false, "TravelMenu (CStr 138)",
            m("TRAVEL_CONTINUE", 0, ""), m("TRAVEL_PARTY", 1, ""), m("TRAVEL_PERSONAL", 2, ""), m("TRAVEL_LOG", 3, ""),
            m("TRAVEL_MAPS", 4, ""), m("TRAVEL_CITIES", 5, ""), m("TRAVEL_SUN_SIGHT", 6, ""),
            m("TRAVEL_LOCATION", 7, "the item of the location (CSt#33)"));
        mk("LocationKind", true, "TravelMenu's kind: CSt#33 (CSTL_PARTY_MENU)",
            m("KIND_ON_FOOT", 0, ""), m("KIND_IN_PORT", 1, ""), m("KIND_AT_SEA", 2, ""), m("KIND_MET_PARTY", 3, ""));
        mk("StatusLine", false, "CSt#130 (CSTL_STATUS_LISTS)",
            m("STATUS_PRISONERS", 0, ""), m("STATUS_HUNTER", 1, ""), m("STATUS_PIRATE", 2, ""));
        mk("Standing", false, "CSt#129 (CSTL_GOVERNOR_STATUS)",
            m("STANDING_MARQUE", 0, "Letter of Marque"), m("STANDING_NONE", 1, "(no title)"),
            m("STANDING_WARY", 2, ""), m("STANDING_HOSTILE", 3, ""));
        mk("TreasureMapTitle", false, "CSt#140 (CSTL_TREASURE_MAP_TITLES) after the three sites",
            m("TITLE_MISSING", 3, "(missing) (mapview.c)"), m("MAP_TITLE_NEAR_TOWN", 4, " / Somewhere near %s (travel.c)"));
        // seabtl.c
        mk("SeaBattleLabel", false, "CSt#138 (CSTL_SEA_BATTLE_LABELS)",
            m("LABEL_RELOADING", 0, ""), m("LABEL_GUNS_LOADED", 1, ""), m("LABEL_BATTLE_SAILS", 2, ""), m("LABEL_FULL_SAILS", 3, ""),
            m("LABEL_RAISING_SAIL", 4, ""), m("LABEL_LOWERING_SAIL", 5, ""), m("LABEL_NO_DAMAGE", 6, ""),
            m("LABEL_ENEMY_CAPTAIN", 7, ""), m("LABEL_WINDS", 8, "%s winds"), m("LABEL_FROM", 9, "from the %s"),
            m("LABEL_GUNS_MEN", 10, "   guns,   men"));
        mk("SeaEvent", false, "sea battle: the engine's status events and SeaBattleStatusMessage's outcomes",
            m("SEA_ENEMY_SUNK", -2, ""), m("SEA_PLAYER_SUNK", -1, ""),
            m("SEA_NONE", 0, "no outcome yet (not in the source: else Ghidra shows 0 as ~SEA_PLAYER_SUNK)"), m("SEA_FIRED", 1, "Reloading"), m("SEA_GUNS_LOADED", 2, ""),
            m("SEA_NOT_SHOWN", 3, "an event SeaBattleStatusMessage ignores (not named in the source: else Ghidra shows SEA_GUNS_LOADED|SEA_FIRED)"),
            m("SEA_WIND", 4, "the wind changed"), m("SEA_CONTACT", 5, ""), m("SEA_OUT_OF_RANGE", 6, ""),
            m("SEA_NUMBERS", 7, "redraw the damage (after a hit)"), m("SEA_SUNSET", 8, ""), m("SEA_STRIKES", 9, ""),
            m("SEA_SAILS_CHANGING", 10, "the player's sails start changing"), m("SEA_SAILS_SET", 11, ""),
            m("SEA_ENEMY_SAILS", 12, "the enemy changed sails"));
        mk("CaptainInfoChoice", false, "CaptureShip: the captain's information menu (CStr 290)",
            m("MENU_ASK_FLEET", 0, ""), m("MENU_ASK_TRAIN", 1, ""), m("MENU_RANSOM", 2, ""));
        // landbtl.c
        mk("LandBattleLabel", false, "CSt#141 (CSTL_LAND_BATTLE_LABELS)",
            m("LABEL_MEN_MUSKETS", 5, "men, muskets"), m("LABEL_PIRATES", 6, ""), m("LABEL_DEFENDERS", 7, ""),
            m("LABEL_TERRAIN", 8, ""), m("LABEL_MORALE", 9, ""));
        mk("LandEvent", false, "LandBattleBlock.event",
            m("EVENT_PLAYER_MORALE", 1, ""), m("EVENT_VICTORY", 2, ""), m("EVENT_DEFEAT", 3, ""),
            m("EVENT_ENEMY_MORALE", 4, ""), m("EVENT_TERRAIN", 5, ""));
        mk("TileEffect", false, "land battle: the terrain effect under a unit",
            m("EFFECT_CLEAR", 0, ""), m("EFFECT_COVER", 1, ""), m("EFFECT_WATER", 3, ""));
        // melee.c
        mk("Weapon", false, "CSt#32 (CSTL_WEAPONS); MeleeBlock.playerWeapon / enemyWeapon",
            m("WEAPON_RAPIER", 0, ""), m("WEAPON_LONGSWORD", 1, ""), m("WEAPON_CUTLASS", 2, ""));
        mk("MeleeLabel", false, "CSt#139 (CSTL_MELEE_LABELS)",
            m("ML_TITLE", 0, "%s vs. %s%s"), m("ML_FORCE", 1, "Force:"), m("ML_MORALE", 2, "Morale:"),
            m("ML_MEN", 3, "     men"), m("ML_THE_SHIP", 4, "the ship"), m("ML_WEAPON", 5, "Weapon:"));
        // governor.c
        mk("WarNewsLine", false, "CSt#133 (CSTL_GOVERNOR_WAR_NEWS)",
            m("WAR_NEWS_GREETING", 0, "My dear %s %s"), m("WAR_NEWS_ALLIED", 1, ", we are allied with the "),
            m("WAR_NEWS_AT_WAR", 2, ", %swe are at war with the "), m("WAR_NEWS_NATIONS", 3, ".. 5: one, two or three nation names"),
            m("WAR_NEWS_DESTROY", 6, ". I charge you to seek out and destroy ..."), m("WAR_NEWS_AND", 7, "and "), m("WAR_NEWS_END", 8, ""));
        // cityinfo.c
        mk("CityInfoTitle", false, "CSt#132 (CSTL_CITY_INFO_TITLES)",
            m("TITLE_CITY_INFORMATION", 0, ""), m("TITLE_SELECT_CITY", 1, ""));
        mk("CityInfoLine", false, "CSt#131 (CSTL_CITY_INFO_LINES)",
            m("INFO_KNOWN", 0, "the details"), m("INFO_UNKNOWN", 1, "%s / (no info)"), m("INFO_FORTS", 2, "  %s fort%s"),
            m("INFO_GOLD", 3, "  %u,000 gold"));
        mk("CitySelect", false, "SelectCityFromList: else the city",
            m("SELECT_PENDING", -2, "nothing chosen yet"), m("SELECT_CONTINUE", -1, "the Continue button"));
        // newgame.c
        mk("TitleChoice", false, "TitleMenu (CStr 128)",
            m("TITLE_NEW_CAREER", 0, ""), m("TITLE_LOAD_GAME", 1, ""), m("TITLE_EXPEDITION", 2, ""), m("TITLE_HALL_OF_FAME", 3, ""));
        mk("Direction", false, "CSt#27 (CSTL_DIRECTIONS)",
            m("DIR_NORTH", 0, ""), m("DIR_SOUTH", 1, ""), m("DIR_EAST", 2, ""), m("DIR_WEST", 3, ""));
        // trade.c
        mk("TradeLabel", false, "CSt#18 (CSTL_TRADE_LABELS)",
            m("TL_PRICE", 0, ""), m("TL_GOLD", 1, ""), m("TL_FOOD", 2, ""), m("TL_GOODS", 3, ""), m("TL_CANNON", 4, ""),
            m("TL_HOLD", 5, "Space in hold: "), m("TL_PLUNDERED", 6, " gold pieces plundered!"), m("TL_PIECES", 8, ""),
            m("TL_TONS", 9, ""), m("TL_DAYS", 10, ""), m("TL_MEN", 11, ""));
        // savegame.c, memory.c, filesel.c, strbtn.c, tavern.c, sprite.c, sparkle.c
        mk("SaveError", false, "save / load result (0 = ok)",
            m("ERR_WRITE", -4, ""), m("ERR_CREATE", -3, ""), m("ERR_READ", -2, ""), m("ERR_OPEN", -1, ""),
            m("ERR_NONE", 0, "no error (not in the source: else Ghidra shows 0 as ~ERR_OPEN)"));
        mk("MemSizeClass", false, "gMemSizeClass", m("MEM_SMALL", 0, "below 512 KB"), m("MEM_MEDIUM", 1, "below 1 MB"), m("MEM_LARGE", 2, ""));
        mk("FileDialogMode", false, "SetupFileDialogButtons' mode", m("DIALOG_LOAD", 3, ""), m("DIALOG_SAVE", 4, ""));
        mk("AlertButton", false, "AlertBox's result / button index", m("ALERT_LEFT", 0, "button0"), m("ALERT_RIGHT", 1, "button1: the default"));
        mk("MusicSwitch", false, "gMusicOn", m("MUSIC_ON", -1, ""), m("MUSIC_OFF", 0, ""));
        mk("InformantGroup", false, "CSt#28 (CSTL_INFORMANT_GROUPS): InquireAboutVillains' source",
            m("INFORMANT_PATRONS", 1, ""), m("INFORMANT_TRAVELLERS", 2, ""), m("INFORMANT_CREWMEN", 3, ""));
        mk("SpriteAttr", true, "gSpriteAttr bits",
            m("ATTR_XOR", 0x01, ""), m("ATTR_FRAME", 0x08, ""), m("ATTR_ATTACH", 0x30, "kind of attachment: AttachKind"),
            m("ATTR_TINT1", 0x40, ""), m("ATTR_TINT2", 0x80, ""));
        mk("AttachKind", false, "gSpriteAttr & ATTR_ATTACH: SpriteUpdateAttachment's kind",
            m("ATTACH_WAKE", 16, ""), m("ATTACH_SPLASH", 32, ""), m("ATTACH_FLAG", 48, ""));
        mk("SparklePhase", false, "Sparkle.phase: 0..19 the animation",
            m("PHASE_START", 19, ""), m("PHASE_PLACE", 20, "not placed: try again"));

        // existing enums: the source names Ghidra lacked
        addMember("AnimId", "ANIM_TOWN2_B", 91, "ANIM_TOWN2 in its second colour variant (overland)");
        addMember("MSprId", "MSPR_BIG_WAKE", 512, "+ steering bits: big_w .. big_se (the splash)");
    }

    // ---- application ----------------------------------------------------------------------------------------
    void applyTypes() throws Exception {
        field("GrafPort", "mode", "PortMode");
        field("GrafPort", "fgColor", "ColorIndex");
        field("GrafPort", "bkColor", "ColorIndex");
        field("City", "daughter", "DaughterFlags8");
        field("EventRecord", "what", "EventCode");
        field("Button", "flags", "ButtonFlags");
        field("VoyageState", "initState", "VoyageResume");
        field("LandBattleBlock", "event", "LandEvent");
        field("LandBattleBlock", "tileEffectSel", "TileEffect");
        field("LandBattleBlock", "tileEffectEnemy", "TileEffect");
        field("MeleeBlock", "playerWeapon", "Weapon");
        field("MeleeBlock", "enemyWeapon", "Weapon");
        field("Sparkle", "phase", "SparklePhase");
        field("SteerKey", "steerDir", "SteerDir8");

        global("gDifficulty", E.get("Difficulty8"));
        global("gStartDifficulty", E.get("Difficulty8"));
        global("gEra", E.get("Era8"));
        global("gSpecialSkill", E.get("Skill8"));
        global("gNationMatrix", new ArrayDataType(new ArrayDataType(E.get("Relation8"), 4, 1), 4, 4));
        global("gVoyageResume", E.get("VoyageResume8"));
        global("gDriveMode", E.get("DriveMode"));
        global("gMemSizeClass", E.get("MemSizeClass"));
        global("gMusicOn", E.get("MusicSwitch"));
        global("gSteerDir", E.get("SteerDir8"));
        global("gSpriteAttr", new ArrayDataType(E.get("SpriteAttr8"), 8, 1));

        param("GetSteeringInput", "mode", "SteerMode");
        param("open", "mode", "OpenMode");
        param("Fopen", "mode", "OpenMode");
        param("lseek", "whence", "SeekMode");
        param("Fseek", "mode", "SeekMode");
        param("AddTreasureMapPiece", "site", "HiddenSiteId");
        param("ShowTreasureMap", "site", "HiddenSiteId");
        param("SetupCoastalBattle", "mode", "CoastMode");
        param("SetButtonHilite", "flags", "ButtonFlags");
        param("ShipPriceList", "mode", "ShipwrightLine");
        param("MeleeSetup", "weapon", "Weapon");
        param("SeaBattleStatusMessage", "event", "SeaEvent");
        param("FileErrorAlert", "err", "SaveError");
        param("SetupFileDialogButtons", "mode", "FileDialogMode");
        param("SpriteUpdateAttachment", "kind", "AttachKind");
        param("FillRectColor", "colour", "ColorIndex");
        param("GameMainLoop", "state", "CareerState");

        ret("Duel", "FightResult");
        ret("Melee", "FightResult");
        ret("MeleeSetup", "FightResult");
        ret("SeaBattleStatusMessage", "SeaEvent");
        ret("DrawShipDamage", "SeaEvent");
        ret("WriteSaveHeader", "SaveError");
        ret("WriteSaveGame", "SaveError");
        ret("ReadSaveHeader", "SaveError");
        ret("ReadSaveGame", "SaveError");
        ret("AlertBox", "AlertButton");
        ret("ArriveAtTown", "CareerState");
        ret("TownMenu", "CareerState");
        ret("DividePlunder", "CareerState");

        local("main", "retireResult", "RetireResult");
        local("Melee", "weapon", "Weapon");
        local("Melee", "result", "FightResult");
        local("SeaBattle", "outcome", "SeaEvent");
        local("SeaBattleStatusMessage", "result", "SeaEvent");
        local("TravelMenu", "kind", "LocationKind8");
        local("DividePlunder", "choice", "PlunderChoice");
        local("ArriveAtTown", "choice", "ArriveChoice");
        local("SellLetterOfMarque", "choice", "YesNo");

        // left as plain numbers (an earlier version typed them): the decompiler carried the enum into other
        // values. SeaBattleBlock.event: the engine's expression stack; OpenResFile's fileIndex: -1 and masks;
        // Setcolor's colorNum: loop counters; PostEvent: event 14; TravelMenu's choice and AlertBox's result
        // start at -1 (~TRAVEL_CONTINUE); SelectCityFromList's result is a city index. Their constants get
        // equates instead (applyEquates).
        plainField("SeaBattleBlock", "event", ShortDataType.dataType);
        plainParam("OpenResFile", "fileIndex", ShortDataType.dataType);
        plainParam("OpenResFileWithDiskPrompt", "fileIndex", ShortDataType.dataType);
        plainParam("PostEvent", "eventNum", ShortDataType.dataType);
        plainParam("Setcolor", "colorNum", ShortDataType.dataType);
        plainLocal("TravelMenu", "choice", UnsignedShortDataType.dataType);
        plainLocal("AlertBox", "result", ShortDataType.dataType);
        plainLocal("SelectCityFromList", "result", ShortDataType.dataType);
        if (fn("SelectCityFromList").getReturnType() instanceof ghidra.program.model.data.Enum)
            fn("SelectCityFromList").setReturnType(ShortDataType.dataType, SourceType.USER_DEFINED);
        local("LoadGameDialog", "err", "SaveError");
    }

    // menu results held in a register that the decompiler reuses: split out at the call
    void applySplits(DecompInterface d) throws Exception {
        split(d, "TownMenu", "ShowCStrMenuFormatted", 141, "choice", "TownChoice");
        split(d, "ArriveAtTown", "ShowCStrMenuFormatted", 151, "menuChoice", "ArriveChoice");
        split(d, "TitleMenu", "ShowCStrMenu", 128, "choice", "TitleChoice");
        split(d, "CaptureShip", "ShowCStrMenuFormatted", 290, "info", "CaptainInfoChoice");
        split(d, "Retire", "ShowCStrMenu", 193, "record", "YesNo");
        split(d, "Retire", "ShowCStrMenu", 200, "playAgain", "YesNo");
        split(d, "ConfirmAction", "ShowCStrMenuFormatted", 144, "choice", "YesNo");
        split(d, "TavernInfoSeller", "ShowCStrMenuFormatted", 277, "choice", "YesNo");
    }

    void applyEquates(DecompInterface d) throws Exception {
        // FormatIndString(buf, list, index): the entry index by list
        Map<Long, DataType> listEnum = new HashMap<>();
        listEnum.put(136L, E.get("ShipwrightLine"));
        listEnum.put(137L, E.get("ArrivalLine"));
        listEnum.put(130L, E.get("StatusLine"));
        listEnum.put(129L, E.get("Standing"));
        listEnum.put(138L, E.get("SeaBattleLabel"));
        listEnum.put(141L, E.get("LandBattleLabel"));
        listEnum.put(139L, E.get("MeleeLabel"));
        listEnum.put(133L, E.get("WarNewsLine"));
        listEnum.put(132L, E.get("CityInfoTitle"));
        listEnum.put(131L, E.get("CityInfoLine"));
        listEnum.put(140L, E.get("TreasureMapTitle"));
        listEnum.put(27L, E.get("Direction"));
        listEnum.put(18L, E.get("TradeLabel"));
        listEnum.put(28L, E.get("InformantGroup"));
        listEnum.put(24L, E.get("OpponentKind"));
        listEnum.put(32L, E.get("Weapon"));
        listEnum.put(33L, E.get("LocationKind"));
        listEnum.put(7L, E.get("Difficulty"));
        listEnum.put(17L, E.get("Difficulty"));
        listEnum.put(30L, findType("LogPage"));
        listEnum.put(9L, findType("NationW"));
        listEnum.put(12L, findType("NationW"));
        listEnum.put(16L, findType("NationW"));
        listEnum.put(256L, E.get("RetireRankLine"));
        listEnum.put(257L, E.get("RetireWealthLine"));
        listEnum.put(258L, E.get("RetireReputationLine"));
        listEnum.put(259L, E.get("RetireBrideLine"));
        listEnum.put(260L, E.get("RetireMoodLine"));
        listEnum.put(261L, E.get("RetireNobilityLine"));
        Map<Long, Map<Long, String>> listNamed = new HashMap<>();
        listNamed.put(15L, Map.of(0L, "NUMBER_WORDS_PLURAL"));
        listNamed.put(25L, Map.of(4L, "MORALE_STRONG"));
        listNamed.put(11L, Map.of(10L, "SHIP_NAME_DAMAGED"));
        listNamed.put(29L, Map.of(4L, "DD_MAIN_PARTY"));
        Function fis = fn("FormatIndString");
        for (Function f : callers(fis)) {
            HighFunction hf = decompile(d, f);
            if (hf == null) continue;
            for (Iterator<PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
                PcodeOp op = it.next();
                if (!isCall(op, fis) || op.getNumInputs() < 4 || !op.getInput(2).isConstant()) continue;
                long list = op.getInput(2).getOffset() & 0xFFFF;
                DataType en = listEnum.get(list);
                Map<Long, String> named = listNamed.get(list);
                if (en == null && named == null) continue;
                for (Object[] leaf : constLeaves(op.getInput(3), op)) {
                    Varnode c = (Varnode) leaf[0];
                    long v = signed16(c.getOffset());
                    if (en != null && ((ghidra.program.model.data.Enum) en).getName(v & mask(en)) != null) enumEquate(en, v & mask(en), c, (PcodeOp) leaf[1]);
                    else if (named != null && named.containsKey(v)) namedEquate(named.get(v), v, c, (PcodeOp) leaf[1]);
                }
            }
        }
        // constant arguments of calls whose parameter is shared with other uses
        callArgEquates(d, "Duel", 1, E.get("OpponentKind"));
        callArgEquates(d, "InquireAboutVillains", 0, E.get("InformantGroup"));
        callArgEquates(d, "InitBattleStruct", 1, E.get("Skill"));
        callArgEquates(d, "OpenResFile", 0, E.get("ResFileId"));
        callArgEquates(d, "OpenResFileWithDiskPrompt", 0, E.get("ResFileId"));
        callArgEquates(d, "PostEvent", 0, E.get("EventCode"));
        callArgEquates(d, "Setcolor", 0, E.get("ColorIndex"));
        // HallOfFame(HOF_SHOW_ONLY, HOF_SHOW_ONLY): the title menu only shows the table
        callArgNamed(d, "HallOfFame", 0, Map.of(-99L, "HOF_SHOW_ONLY"));
        callArgNamed(d, "HallOfFame", 1, Map.of(-99L, "HOF_SHOW_ONLY"));
        // TravelMenu's choice (CStr 138), held in a variable that starts at -1
        menuEnumEquates(d, "TravelMenu", 138, E.get("TravelChoice"));
        // menus with a single named choice: the compare constants after the call
        menuEquates(d, "OfferRansom", 261, Map.of(0L, "RANSOM_TAKE"));
        menuEquates(d, "GovernorsDaughter", 266, Map.of(1L, "DAUGHTER_PROPOSE"));
        menuEquates(d, "GovernorsDaughter", 269, Map.of(0L, "HEART_FIGHT_DUEL"));
        menuEquates(d, "Missions", 326, Map.of(1L, "MISSION_DECLINE"));
        menuEquates(d, "Retire", 192, Map.of(1L, "LURE_RETURN"));
        menuEquates(d, "ChooseEraAndStart", 130, Map.of(1L, "PERIOD_YES"));
        menuEquates(d, "TavernRecruit", 276, Map.of(0L, "CHOICE_SIGN_UP"));
        menuEquates(d, "TavernMapSeller", 278, Map.of(0L, "CHOICE_BUY_MAP"));
        menuEquates(d, "SeaEncounter", 154, Map.of(1L, "MENU_IGNORE"));
        menuEquates(d, "SeaEncounter", 156, Map.of(1L, "MENU_SAIL_AWAY"));
        menuEquates(d, "SeaEncounter", 158, Map.of(1L, "MENU_HAIL", 2L, "MENU_EVADE"));
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        defineEnums();
        applyTypes();
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        applySplits(d);
        applyEquates(d);
        d.dispose();
        println("enums " + E.size() + ", types applied " + applied + ", skipped " + skipped + ", menu splits " + splits + ", equates " + equates);
    }

    // ---- helpers --------------------------------------------------------------------------------------------
    void mk(String name, boolean twin8, String desc, Object[]... members) throws Exception {
        E.put(name, mkOne(name, 2, desc, members));
        if (twin8) E.put(name + "8", mkOne(name + "8", 1, desc + " (1-byte form)", members));
    }

    DataType mkOne(String name, int size, String desc, Object[][] members) throws Exception {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        Set<Long> seen = new HashSet<>();
        long mk = (1L << (8 * size)) - 1;
        for (Object[] x : members) {
            long v = ((Number) x[1]).longValue() & mk;
            if (!seen.add(v)) throw new Exception(name + ": two names for " + v);
            e.add((String) x[0], v, (String) x[2]);
        }
        e.setDescription(desc + "; = the #defines of source/dat/src (ApplySourceConstants.java)");
        return dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    void addMember(String en, String name, long v, String comment) throws Exception {
        ghidra.program.model.data.Enum e = (ghidra.program.model.data.Enum) findType(en);
        if (e == null) throw new Exception(en + " missing");
        if (e.contains(name)) return;
        if (e.getName(v) != null) { println("  " + en + ": " + v + " is already " + e.getName(v) + ", " + name + " not added"); return; }
        e.add(name, v, comment);
        println("  " + en + " += " + name + " " + v);
    }

    DataType findType(String n) {
        DataType t = dtm.getDataType(cat, n);
        if (t != null) return t;
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType x : l) if (x.getName().equals(n)) return x;
        return null;
    }

    Structure struct(String n) {
        Structure found = null;
        for (Iterator<Structure> it = dtm.getAllStructures(); it.hasNext(); ) {
            Structure s = it.next();
            if (s.getName().equals(n)) found = s;
        }
        return found;
    }

    long mask(DataType t) { return t.getLength() >= 8 ? -1L : (1L << (8 * t.getLength())) - 1; }
    static long signed16(long v) { v &= 0xFFFF; return v >= 0x8000 ? v - 0x10000 : v; }

    void field(String sn, String fn, String tn) throws Exception {
        Structure s = struct(sn);
        DataType t = E.get(tn);
        if (s == null) { println("  no struct " + sn); skipped++; return; }
        for (DataTypeComponent c : s.getDefinedComponents()) {
            if (!fn.equals(c.getFieldName())) continue;
            if (c.getLength() != t.getLength()) { println("  " + sn + "." + fn + ": length " + c.getLength()); skipped++; return; }
            if (!c.getDataType().isEquivalent(t)) s.replace(c.getOrdinal(), t, t.getLength(), c.getFieldName(), c.getComment());
            applied++;
            return;
        }
        println("  no field " + sn + "." + fn); skipped++;
    }

    void global(String name, DataType t) throws Exception {
        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols(name);
        if (l.size() != 1) { println("  global " + name + ": " + l.size() + " symbols"); skipped++; return; }
        Address a = l.get(0).getAddress();
        Data old = getDataAt(a);
        if (old != null && old.getLength() != t.getLength()) { println("  " + name + ": length " + old.getLength() + " vs " + t.getLength()); skipped++; return; }
        if (old == null || !old.getDataType().isEquivalent(t)) {
            currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
            createData(a, t);
        }
        applied++;
    }

    Function fn(String n) throws Exception {
        List<Function> l = getGlobalFunctions(n);
        if (l.size() != 1) throw new Exception(n + ": " + l.size() + " functions");
        return l.get(0);
    }

    void param(String f, String p, String tn) throws Exception {
        DataType t = E.get(tn);
        for (Parameter x : fn(f).getParameters()) {
            if (!x.getName().equals(p)) continue;
            if (x.getLength() != t.getLength()) { println("  " + f + "." + p + ": length " + x.getLength()); skipped++; return; }
            if (!x.getDataType().isEquivalent(t)) x.setDataType(t, SourceType.USER_DEFINED);
            applied++;
            return;
        }
        println("  no parameter " + f + "." + p); skipped++;
    }

    void ret(String f, String tn) throws Exception {
        Function g = fn(f);
        DataType t = E.get(tn);
        if (g.getReturnType().getLength() != t.getLength()) { println("  " + f + " returns " + g.getReturnType().getName()); skipped++; return; }
        if (!g.getReturnType().isEquivalent(t)) g.setReturnType(t, SourceType.USER_DEFINED);
        applied++;
    }

    void local(String f, String v, String tn) throws Exception {
        DataType t = E.get(tn);
        for (Variable x : fn(f).getLocalVariables()) {
            if (!x.getName().equals(v)) continue;
            if (x.getLength() != t.getLength()) { println("  " + f + "." + v + ": length " + x.getLength()); skipped++; return; }
            if (!x.getDataType().isEquivalent(t)) x.setDataType(t, SourceType.USER_DEFINED);
            applied++;
            return;
        }
        println("  no local " + f + "." + v); skipped++;
    }

    void plainField(String sn, String fn, DataType t) throws Exception {
        Structure s = struct(sn);
        for (DataTypeComponent c : s.getDefinedComponents())
            if (fn.equals(c.getFieldName()) && c.getDataType() instanceof ghidra.program.model.data.Enum)
                s.replace(c.getOrdinal(), t, t.getLength(), c.getFieldName(), c.getComment());
    }

    void plainParam(String f, String p, DataType t) throws Exception {
        for (Parameter x : fn(f).getParameters())
            if (x.getName().equals(p) && x.getDataType() instanceof ghidra.program.model.data.Enum) x.setDataType(t, SourceType.USER_DEFINED);
    }

    void plainLocal(String f, String v, DataType t) throws Exception {
        for (Variable x : fn(f).getLocalVariables())
            if (x.getName().equals(v) && x.getDataType() instanceof ghidra.program.model.data.Enum) x.setDataType(t, SourceType.USER_DEFINED);
    }

    boolean isCall(PcodeOp op, Function callee) {
        return op.getOpcode() == PcodeOp.CALL && op.getInput(0).getAddress().equals(callee.getEntryPoint());
    }

    Set<Function> callers(Function callee) { return callee.getCallingFunctions(monitor); }

    HighFunction decompile(DecompInterface d, Function f) {
        DecompileResults r = d.decompileFunction(f, 60, monitor);
        return r.decompileCompleted() ? r.getHighFunction() : null;
    }

    // the CALL ops of f to callee whose CStrId argument (input 3) is the constant cstr
    List<PcodeOp> menuCalls(HighFunction hf, Function callee, long cstr) {
        List<PcodeOp> r = new ArrayList<>();
        for (Iterator<PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
            PcodeOp op = it.next();
            if (isCall(op, callee) && op.getNumInputs() > 3 && op.getInput(3).isConstant()
                && (op.getInput(3).getOffset() & 0xFFFF) == cstr && op.getOutput() != null) r.add(op);
        }
        return r;
    }

    void split(DecompInterface d, String fname, String callee, long cstr, String name, String tn) throws Exception {
        Function f = fn(fname);
        Function c = fn(callee);
        DataType t = E.get(tn);
        HighFunction hf = decompile(d, f);
        if (hf == null) { println("  " + fname + ": no decompile"); skipped++; return; }
        List<PcodeOp> calls = menuCalls(hf, c, cstr);
        if (calls.size() != 1) { println("  " + fname + ": " + calls.size() + " calls with CStr " + cstr); skipped++; return; }
        Varnode out = calls.get(0).getOutput();
        Register reg = currentProgram.getRegister(out.getAddress(), out.getSize());
        if (reg == null || out.getSize() != t.getLength()) { println("  " + fname + ": result " + out); skipped++; return; }
        int first = (int) (calls.get(0).getSeqnum().getTarget().getOffset() - f.getEntryPoint().getOffset());
        for (Variable v : f.getLocalVariables()) {          // re-run: replace the earlier split
            if (v.isRegisterVariable() && v.getRegister().equals(reg) && v.getFirstUseOffset() == first) f.removeVariable(v);
        }
        f.addLocalVariable(new LocalVariableImpl(name, first, t, reg, currentProgram), SourceType.USER_DEFINED);
        splits++;
    }

    // constants that alone make up v (through COPY / extensions / MULTIEQUAL); empty if any leaf is not a constant
    List<Object[]> constLeaves(Varnode v, PcodeOp user) {
        List<Object[]> r = new ArrayList<>();
        return leaves(v, user, r, 0, new HashSet<>()) ? r : Collections.emptyList();
    }

    boolean leaves(Varnode v, PcodeOp user, List<Object[]> r, int depth, Set<Varnode> seen) {
        if (v.isConstant()) { r.add(new Object[]{v, user}); return true; }
        if (depth > 6 || !seen.add(v)) return depth > 6 ? false : true;
        PcodeOp def = v.getDef();
        if (def == null) return false;
        switch (def.getOpcode()) {
            case PcodeOp.COPY: case PcodeOp.INT_ZEXT: case PcodeOp.INT_SEXT: case PcodeOp.SUBPIECE:
                return leaves(def.getInput(0), def, r, depth + 1, seen);
            case PcodeOp.MULTIEQUAL:
                for (Varnode in : def.getInputs()) if (!leaves(in, def, r, depth + 1, seen)) return false;
                return true;
            default:
                return false;
        }
    }

    void callArgEquates(DecompInterface d, String callee, int arg, DataType en) throws Exception {
        Function c = fn(callee);
        for (Function f : callers(c)) {
            HighFunction hf = decompile(d, f);
            if (hf == null) continue;
            for (Iterator<PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
                PcodeOp op = it.next();
                if (!isCall(op, c) || op.getNumInputs() <= arg + 1) continue;
                for (Object[] leaf : constLeaves(op.getInput(arg + 1), op)) {
                    Varnode k = (Varnode) leaf[0];
                    long v = k.getOffset() & mask(en);
                    if (((ghidra.program.model.data.Enum) en).getName(v) != null) enumEquate(en, v, k, (PcodeOp) leaf[1]);
                }
            }
        }
    }

    // constant arguments of a call that a single define names (followed like callArgEquates)
    void callArgNamed(DecompInterface d, String callee, int arg, Map<Long, String> names) throws Exception {
        Function c = fn(callee);
        for (Function f : callers(c)) {
            HighFunction hf = decompile(d, f);
            if (hf == null) continue;
            for (Iterator<PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
                PcodeOp op = it.next();
                if (!isCall(op, c) || op.getNumInputs() <= arg + 1) continue;
                for (Object[] leaf : constLeaves(op.getInput(arg + 1), op)) {
                    Varnode k = (Varnode) leaf[0];
                    long v = signed16(k.getOffset());
                    if (names.containsKey(v)) namedEquate(names.get(v), v, k, (PcodeOp) leaf[1]);
                }
            }
        }
    }

    // the constants compared with the menu result (followed through COPY / extensions / MULTIEQUAL)
    void menuEnumEquates(DecompInterface d, String fname, long cstr, DataType en) throws Exception {
        Map<Long, String> names = new HashMap<>();
        ghidra.program.model.data.Enum e = (ghidra.program.model.data.Enum) en;
        for (String n : e.getNames()) names.put(signed16(e.getValue(n)), n);
        compareEquates(d, fname, cstr, names, en);
    }

    void menuEquates(DecompInterface d, String fname, long cstr, Map<Long, String> names) throws Exception {
        compareEquates(d, fname, cstr, names, null);
    }

    void compareEquates(DecompInterface d, String fname, long cstr, Map<Long, String> names, DataType en) throws Exception {
        Function f = fn(fname);
        HighFunction hf = decompile(d, f);
        if (hf == null) return;
        int found = 0;
        for (String callee : new String[]{"ShowCStrMenu", "ShowCStrMenuFormatted"}) {
            for (PcodeOp call : menuCalls(hf, fn(callee), cstr)) {
                Deque<Varnode> work = new ArrayDeque<>();
                Set<Varnode> seen = new HashSet<>();
                work.add(call.getOutput());
                while (!work.isEmpty()) {
                    Varnode v = work.poll();
                    if (!seen.add(v) || seen.size() > 40) continue;
                    for (Iterator<PcodeOp> it = v.getDescendants(); it.hasNext(); ) {
                        PcodeOp u = it.next();
                        switch (u.getOpcode()) {
                            case PcodeOp.COPY: case PcodeOp.INT_ZEXT: case PcodeOp.INT_SEXT: case PcodeOp.MULTIEQUAL:
                                if (u.getOutput() != null) work.add(u.getOutput());
                                break;
                            case PcodeOp.INT_EQUAL: case PcodeOp.INT_NOTEQUAL: case PcodeOp.INT_LESS: case PcodeOp.INT_SLESS:
                            case PcodeOp.INT_LESSEQUAL: case PcodeOp.INT_SLESSEQUAL:
                                for (Varnode in : u.getInputs()) {
                                    if (!in.isConstant()) continue;
                                    long k = signed16(in.getOffset());
                                    if (!names.containsKey(k)) continue;
                                    if (en != null) enumEquate(en, k & mask(en), in, u);
                                    else namedEquate(names.get(k), k, in, u);
                                    found++;
                                }
                                break;
                            default:
                        }
                    }
                }
            }
        }
        if (found == 0) println("  " + fname + " CStr " + cstr + ": no compare found for " + names.values());
    }

    void enumEquate(DataType en, long value, Varnode vn, PcodeOp op) throws Exception {
        putEquate(EquateManager.formatNameForEquate(en.getUniversalID(), value), value, vn, op);
    }

    void namedEquate(String name, long value, Varnode vn, PcodeOp op) throws Exception {
        putEquate(name, value, vn, op);
    }

    void putEquate(String name, long value, Varnode vn, PcodeOp op) throws Exception {
        EquateTable et = currentProgram.getEquateTable();
        long raw = vn.getOffset();
        Equate eq = et.getEquate(name);
        if (eq == null) eq = et.createEquate(name, raw);
        Address at = op.getSeqnum().getTarget();
        Instruction ins = getInstructionAt(at);
        int opIndex = -1;
        if (ins != null) for (int o = 0; o < ins.getNumOperands() && opIndex < 0; o++)
            if (ins.getDefaultOperandRepresentation(o).startsWith("#")) for (Object x : ins.getOpObjects(o))
                if (x instanceof Scalar && (((Scalar) x).getUnsignedValue() & mask(vn.getSize())) == (raw & mask(vn.getSize()))) { opIndex = o; break; }
        DynamicHash dh = opIndex < 0 ? new DynamicHash(vn, 0) : null;
        // another equate on the same constant (an earlier run's, or a decimal one) would compete with this one
        for (Equate other : et.getEquates(at)) {
            if (other.getName().equals(name)) continue;
            for (EquateReference r : other.getReferences(at)) {
                if (dh != null && r.getDynamicHashValue() == dh.getHash()) other.removeReference(dh.getHash(), at);
                else if (dh == null && r.getOpIndex() == opIndex && other.getValue() == eq.getValue()) other.removeReference(at, opIndex);
            }
        }
        for (EquateReference r : eq.getReferences(at)) {
            if (dh != null ? r.getDynamicHashValue() == dh.getHash() : r.getOpIndex() == opIndex) return;   // already set
        }
        if (dh != null) eq.addReference(dh.getHash(), dh.getAddress());
        else eq.addReference(at, opIndex);
        equates++;
    }

    long mask(int size) { return size >= 8 ? -1L : (1L << (8 * size)) - 1; }
}
