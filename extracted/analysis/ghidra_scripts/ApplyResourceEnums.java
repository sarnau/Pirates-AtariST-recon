// Resource enums: ResType (the four-character resource types as an enum, replacing the ResType typedef) and one id enum
// per resource type, with the names from the resource files (APIRATES.REZ / BPIRATES.REZ, extracted to
// resources/*/<Type>/<id>_<NAME>.bin) and, for strings, from text/CStr.txt and text/CSt_lists.txt.
//   AnimId    'Anim' pictures and their 'PalC' palettes (same ids); also the Duel / Melee background (100 ALLEY,
//             101 FORT, 103 DECK)
//   MSprId    'MSpr' sprites
//   CStrId    'CStr' strings: CSTR_ + the first four significant words of the text (a few hand-named format strings)
//   CStListId 'CSt#' string lists, hand-named from their contents
//   DataId    'Data' tables, FontId 'Font'
// Parameters: seeds below, then propagated: a caller parameter passed straight into an enum-typed parameter gets the
// same enum (repeated until nothing changes). Generic calls (GetResource, PreloadResource, LoadResourceNoPurge,
// ReleaseResourceById) with a constant type get an enum equate on a constant id, so the decompiler shows e.g.
// PreloadResource(RT_ANIM, ANIM_SPANIARD).
//   CharId    'Char' starting setups (1 byte, as gSetupId / gSetupChoices store them), named after the setup
//   MSprId8   byte version of MSprId (gSpriteFrame); both have MSPR_NONE = 0xFF
// Tables: gLandBattleSprites, gSpriteFrame, gSpriteLoadedFrame, gSetupChoices, gSetupId.
// 'Main' and 'City' (one per era) are only loaded with variable ids and get no id enum.
// Run ApplyDecimalCoords.java again afterwards (its equates depend on the decompiled p-code).
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.database.symbol.EquateManager;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyResourceEnums extends GhidraScript {
    static final Object[] ANIM = {
        0, "ANIM_AWARD", "AWARD BPIRATES.REZ",
        1, "ANIM_BOARDING", "BOARDING BPIRATES.REZ",
        2, "ANIM_DAUGHT1", "DAUGHT1 BPIRATES.REZ",
        3, "ANIM_DAUGHT2", "DAUGHT2 BPIRATES.REZ",
        4, "ANIM_DAUGHT3", "DAUGHT3 BPIRATES.REZ",
        5, "ANIM_DAUGHT4", "DAUGHT4 BPIRATES.REZ",
        7, "ANIM_CREW", "CREW BPIRATES.REZ",
        10, "ANIM_HAPPY", "HAPPY BPIRATES.REZ",
        12, "ANIM_MAP", "MAP BPIRATES.REZ",
        13, "ANIM_MERCH", "MERCH BPIRATES.REZ",
        14, "ANIM_PLUNDER", "PLUNDER BPIRATES.REZ",
        15, "ANIM_PRISON", "PRISON BPIRATES.REZ",
        16, "ANIM_REUNIONF", "REUNIONF BPIRATES.REZ",
        17, "ANIM_REUNIONM", "REUNIONM BPIRATES.REZ",
        18, "ANIM_PINNACE2", "PINNACE2 BPIRATES.REZ",
        19, "ANIM_SLOOP", "SLOOP BPIRATES.REZ",
        20, "ANIM_BARQUE", "BARQUE BPIRATES.REZ",
        21, "ANIM_FLUYT", "FLUYT BPIRATES.REZ",
        22, "ANIM_MERCHMAN", "MERCHMAN APIRATES.REZ",
        23, "ANIM_FRIGATE", "FRIGATE BPIRATES.REZ",
        24, "ANIM_WAR", "WAR BPIRATES.REZ",
        25, "ANIM_GALLEON", "GALLEON BPIRATES.REZ",
        26, "ANIM_FAST", "FAST BPIRATES.REZ",
        27, "ANIM_SINKING", "SINKING BPIRATES.REZ",
        28, "ANIM_SPANIARD", "SPANIARD BPIRATES.REZ",
        30, "ANIM_SUNSIGHT", "SUNSIGHT BPIRATES.REZ",
        32, "ANIM_INFORMAN", "INFORMAN BPIRATES.REZ",
        33, "ANIM_CHEST", "CHEST BPIRATES.REZ",
        36, "ANIM_WEDDING", "WEDDING BPIRATES.REZ",
        38, "ANIM_CAST", "CAST BPIRATES.REZ",
        50, "ANIM_TAV", "TAV APIRATES.REZ",
        51, "ANIM_GOVERNOR", "GOVERNOR APIRATES.REZ",
        53, "ANIM_QUESTION", "QUESTION APIRATES.REZ",
        54, "ANIM_BODY", "BODY APIRATES.REZ",
        55, "ANIM_HEAD", "HEAD APIRATES.REZ",
        56, "ANIM_ADVISOR", "ADVISOR BPIRATES.REZ",
        57, "ANIM_GOV", "GOV BPIRATES.REZ",
        58, "ANIM_LTGOV", "LTGOV BPIRATES.REZ",
        59, "ANIM_ADMIRAL", "ADMIRAL BPIRATES.REZ",
        60, "ANIM_BANKER", "BANKER BPIRATES.REZ",
        61, "ANIM_PLANTN", "PLANTN BPIRATES.REZ",
        62, "ANIM_WMERCH", "WMERCH BPIRATES.REZ",
        63, "ANIM_GENERAL", "GENERAL BPIRATES.REZ",
        64, "ANIM_SUGER", "SUGER BPIRATES.REZ",
        65, "ANIM_CAPTAIN", "CAPTAIN BPIRATES.REZ",
        66, "ANIM_COUNCIL", "COUNCIL BPIRATES.REZ",
        67, "ANIM_COLONEL", "COLONEL BPIRATES.REZ",
        68, "ANIM_SHOP", "SHOP BPIRATES.REZ",
        69, "ANIM_MAJOR", "MAJOR BPIRATES.REZ",
        70, "ANIM_TAVKEEP", "TAVKEEP BPIRATES.REZ",
        71, "ANIM_SAILING", "SAILING BPIRATES.REZ",
        72, "ANIM_SERGEANT", "SERGEANT BPIRATES.REZ",
        73, "ANIM_BARTEND", "BARTEND BPIRATES.REZ",
        74, "ANIM_SEAMAN", "SEAMAN BPIRATES.REZ",
        75, "ANIM_FARMHAND", "FARMHAND BPIRATES.REZ",
        76, "ANIM_ROGUE", "ROGUE BPIRATES.REZ",
        77, "ANIM_SCOUNDRL", "SCOUNDRL BPIRATES.REZ",
        78, "ANIM_PAUPER", "PAUPER BPIRATES.REZ",
        79, "ANIM_BEGGER", "BEGGER BPIRATES.REZ",
        90, "ANIM_TOWN2", "TOWN2 BPIRATES.REZ",
        92, "ANIM_TOWN1", "TOWN1 BPIRATES.REZ",
        93, "ANIM_TOWN3", "TOWN3 BPIRATES.REZ",
        100, "ANIM_ALLEY", "ALLEY BPIRATES.REZ",
        101, "ANIM_FORT", "FORT BPIRATES.REZ",
        103, "ANIM_DECK", "DECK APIRATES.REZ",
    };
    static final Object[] MSPR = {
        255, "MSPR_NONE", "no sprite (gSpriteFrame 0xFF)",
        0, "MSPR_BARQ00", "BARQ00 BPIRATES.REZ",
        1, "MSPR_BARQ01", "BARQ01 BPIRATES.REZ",
        2, "MSPR_BARQ02", "BARQ02 BPIRATES.REZ",
        3, "MSPR_BARQ03", "BARQ03 BPIRATES.REZ",
        4, "MSPR_BARQ04", "BARQ04 BPIRATES.REZ",
        5, "MSPR_BARQ05", "BARQ05 BPIRATES.REZ",
        6, "MSPR_BARQ06", "BARQ06 BPIRATES.REZ",
        7, "MSPR_BARQ07", "BARQ07 BPIRATES.REZ",
        8, "MSPR_BARQ08", "BARQ08 BPIRATES.REZ",
        9, "MSPR_BARQ09", "BARQ09 BPIRATES.REZ",
        10, "MSPR_BARQ0A", "BARQ0A BPIRATES.REZ",
        11, "MSPR_BARQ0B", "BARQ0B BPIRATES.REZ",
        12, "MSPR_BARQ0C", "BARQ0C BPIRATES.REZ",
        13, "MSPR_BARQ0D", "BARQ0D BPIRATES.REZ",
        14, "MSPR_BARQ0E", "BARQ0E BPIRATES.REZ",
        15, "MSPR_BARQ0F", "BARQ0F BPIRATES.REZ",
        16, "MSPR_BOAT", "BOAT BPIRATES.REZ",
        17, "MSPR_CANNON", "CANNON BPIRATES.REZ",
        18, "MSPR_GAUGE", "GAUGE BPIRATES.REZ",
        19, "MSPR_POLE", "POLE BPIRATES.REZ",
        20, "MSPR_PERSON", "PERSON BPIRATES.REZ",
        21, "MSPR_CHEST", "CHEST BPIRATES.REZ",
        22, "MSPR_CANNON_SHADOW", "CANNON_SHADOW BPIRATES.REZ",
        23, "MSPR_SPLASH0", "SPLASH0 BPIRATES.REZ",
        24, "MSPR_SPLASH1", "SPLASH1 BPIRATES.REZ",
        25, "MSPR_SPLASH2", "SPLASH2 BPIRATES.REZ",
        26, "MSPR_MEN26", "MEN26 BPIRATES.REZ",
        27, "MSPR_MEN27", "MEN27 BPIRATES.REZ",
        28, "MSPR_SUN", "SUN BPIRATES.REZ",
        29, "MSPR_EXPLODE0", "EXPLODE0 BPIRATES.REZ",
        30, "MSPR_EXPLODE1", "EXPLODE1 BPIRATES.REZ",
        31, "MSPR_EXPLODE2", "EXPLODE2 BPIRATES.REZ",
        32, "MSPR_EXPLODE3", "EXPLODE3 BPIRATES.REZ",
        33, "MSPR_CAVALRY0", "CAVALRY0 BPIRATES.REZ",
        34, "MSPR_CAVALRY1", "CAVALRY1 BPIRATES.REZ",
        36, "MSPR_FORT", "FORT BPIRATES.REZ",
        37, "MSPR_CLD1", "cld1 BPIRATES.REZ",
        38, "MSPR_CLD2", "cld2 BPIRATES.REZ",
        39, "MSPR_CLD3", "cld3 BPIRATES.REZ",
        40, "MSPR_STORMCLD", "stormcld BPIRATES.REZ",
        43, "MSPR_PTYBOAT", "PTYBOAT BPIRATES.REZ",
        44, "MSPR_CLOUD0", "CLOUD0 BPIRATES.REZ",
        45, "MSPR_CLOUD1", "CLOUD1 BPIRATES.REZ",
        46, "MSPR_MEN46", "MEN46 BPIRATES.REZ",
        47, "MSPR_MEN47", "MEN47 BPIRATES.REZ",
        48, "MSPR_GALL00", "GALL00 BPIRATES.REZ",
        49, "MSPR_GALL01", "GALL01 BPIRATES.REZ",
        50, "MSPR_GALL02", "GALL02 BPIRATES.REZ",
        51, "MSPR_GALL03", "GALL03 BPIRATES.REZ",
        52, "MSPR_GALL04", "GALL04 BPIRATES.REZ",
        53, "MSPR_GALL05", "GALL05 BPIRATES.REZ",
        54, "MSPR_GALL06", "GALL06 BPIRATES.REZ",
        55, "MSPR_GALL07", "GALL07 BPIRATES.REZ",
        56, "MSPR_GALL08", "GALL08 BPIRATES.REZ",
        57, "MSPR_GALL09", "GALL09 BPIRATES.REZ",
        58, "MSPR_GALL0A", "GALL0A BPIRATES.REZ",
        59, "MSPR_GALL0B", "GALL0B BPIRATES.REZ",
        60, "MSPR_GALL0C", "GALL0C BPIRATES.REZ",
        61, "MSPR_GALL0D", "GALL0d BPIRATES.REZ",
        62, "MSPR_GALL0E", "GALL0E BPIRATES.REZ",
        63, "MSPR_GALL0F", "GALL0F BPIRATES.REZ",
        128, "MSPR_YOU00", "YOU00 APIRATES.REZ",
        129, "MSPR_YOU01", "YOU01 APIRATES.REZ",
        130, "MSPR_YOU02", "YOU02 APIRATES.REZ",
        131, "MSPR_YOU03", "YOU03 APIRATES.REZ",
        132, "MSPR_YOU04", "YOU04 APIRATES.REZ",
        133, "MSPR_YOU05", "YOU05 APIRATES.REZ",
        134, "MSPR_YOU06", "YOU06 APIRATES.REZ",
        135, "MSPR_YOU07", "YOU07 APIRATES.REZ",
        136, "MSPR_YOU08", "YOU08 APIRATES.REZ",
        137, "MSPR_YOU09", "YOU09 APIRATES.REZ",
        138, "MSPR_YOU0A", "YOU0A APIRATES.REZ",
        139, "MSPR_YOU0B", "YOU0B APIRATES.REZ",
        140, "MSPR_YOU0C", "YOU0C APIRATES.REZ",
        141, "MSPR_YOU0D", "YOU0D APIRATES.REZ",
        142, "MSPR_YOU0E", "YOU0E APIRATES.REZ",
        143, "MSPR_YOU0F", "YOU0f APIRATES.REZ",
        144, "MSPR_YOU10", "YOU10 APIRATES.REZ",
        145, "MSPR_YOU11", "YOU11 APIRATES.REZ",
        146, "MSPR_YOU12", "YOU12 APIRATES.REZ",
        147, "MSPR_YOU13", "YOU13 APIRATES.REZ",
        148, "MSPR_YOU14", "YOU14 APIRATES.REZ",
        149, "MSPR_YOU15", "YOU15 APIRATES.REZ",
        150, "MSPR_YOU16", "YOU16 APIRATES.REZ",
        151, "MSPR_YOU17", "YOU17 APIRATES.REZ",
        152, "MSPR_YOU18", "YOU18 APIRATES.REZ",
        153, "MSPR_YOU19", "YOU19 APIRATES.REZ",
        154, "MSPR_YOU1A", "YOU1A APIRATES.REZ",
        155, "MSPR_YOU1B", "YOU1B APIRATES.REZ",
        156, "MSPR_YOU1C", "YOU1C APIRATES.REZ",
        157, "MSPR_YOU1D", "YOU1d APIRATES.REZ",
        158, "MSPR_YOU1E", "YOU1E APIRATES.REZ",
        159, "MSPR_YOU1F", "YOU1f APIRATES.REZ",
        160, "MSPR_HIM00", "HIM00 APIRATES.REZ",
        161, "MSPR_HIM01", "HIM01 APIRATES.REZ",
        162, "MSPR_HIM02", "HIM02 APIRATES.REZ",
        163, "MSPR_HIM03", "HIM03 APIRATES.REZ",
        164, "MSPR_HIM04", "HIM04 APIRATES.REZ",
        165, "MSPR_HIM05", "HIM05 APIRATES.REZ",
        166, "MSPR_HIM06", "HIM06 APIRATES.REZ",
        167, "MSPR_HIM07", "HIM07 APIRATES.REZ",
        168, "MSPR_HIM08", "HIM08 APIRATES.REZ",
        169, "MSPR_HIM09", "HIM09 APIRATES.REZ",
        170, "MSPR_HIM0A", "HIM0A APIRATES.REZ",
        171, "MSPR_HIM0B", "HIM0B APIRATES.REZ",
        172, "MSPR_HIM0C", "HIM0C APIRATES.REZ",
        173, "MSPR_HIM0D", "HIM0D APIRATES.REZ",
        174, "MSPR_HIM0E", "HIM0E APIRATES.REZ",
        175, "MSPR_HIM0F", "HIM0F APIRATES.REZ",
        176, "MSPR_HIM10", "HIM10 APIRATES.REZ",
        177, "MSPR_HIM11", "HIM11 APIRATES.REZ",
        178, "MSPR_HIM12", "HIM12 APIRATES.REZ",
        179, "MSPR_HIM13", "HIM13 APIRATES.REZ",
        180, "MSPR_HIM14", "HIM14 APIRATES.REZ",
        181, "MSPR_HIM15", "HIM15 APIRATES.REZ",
        182, "MSPR_HIM1F", "HIM1f APIRATES.REZ",
        183, "MSPR_HIM17", "HIM17 APIRATES.REZ",
        184, "MSPR_HIM18", "HIM18 APIRATES.REZ",
        185, "MSPR_HIM19", "HIM19 APIRATES.REZ",
        186, "MSPR_HIM1A", "HIM1A APIRATES.REZ",
        187, "MSPR_HIM1B", "HIM1B APIRATES.REZ",
        188, "MSPR_HIM1C", "HIM1C APIRATES.REZ",
        189, "MSPR_HIM1D", "HIM1D APIRATES.REZ",
        190, "MSPR_HIM1E", "HIM1E APIRATES.REZ",
        191, "MSPR_HIM1F_191", "HIM1F APIRATES.REZ",
        256, "MSPR_COMPASS", "compass BPIRATES.REZ",
        257, "MSPR_SM_W", "sm_w BPIRATES.REZ",
        258, "MSPR_SM_E", "sm_e BPIRATES.REZ",
        260, "MSPR_SM_N", "sm_n BPIRATES.REZ",
        261, "MSPR_SM_NW", "sm_nw BPIRATES.REZ",
        262, "MSPR_SM_NE", "sm_ne BPIRATES.REZ",
        264, "MSPR_SM_S", "sm_s BPIRATES.REZ",
        265, "MSPR_SM_SW", "sm_sw BPIRATES.REZ",
        266, "MSPR_SM_SE", "sm_se BPIRATES.REZ",
        513, "MSPR_BIG_W", "big_w APIRATES.REZ",
        514, "MSPR_BIG_E", "big_e APIRATES.REZ",
        516, "MSPR_BIG_N", "big_n APIRATES.REZ",
        517, "MSPR_BIG_NW", "big_nw APIRATES.REZ",
        518, "MSPR_BIG_NE", "big_ne APIRATES.REZ",
        520, "MSPR_BIG_S", "big_s APIRATES.REZ",
        521, "MSPR_BIG_SW", "big_sw APIRATES.REZ",
        522, "MSPR_BIG_SE", "big_se APIRATES.REZ",
        1100, "MSPR_WIND", "wind BPIRATES.REZ",
    };
    static final Object[] CSTR = {
        1, "CSTR_THROUGH_LONG_HARD_WORK", "Through long, hard work, you become a merchant captain. Full of amb...",
        2, "CSTR_MY_LOYAL_CAPTAIN_SAYS", "“My loyal Captain,” says your patron, “I can finance this voyage. H...",
        3, "CSTR_VAST_KNOWLEDGE_ENCOURAGES_PATRON", "Your vast knowledge encourages your patron. In a few months you are...",
        4, "CSTR_DISCOURAGED_ERROR_PATRONS_SUPPORT", "Discouraged by the error, your patron’s support is minimal. At sea,...",
        5, "CSTR_DEFEATED_FEW_SUPPORTERS_PUT", "Defeated, you and a few supporters are put in a small, leaky boat. ...",
        6, "CSTR_GOTTEN_OFF_RATHER_UNPROMISING", "You have gotten off to a rather unpromising start in your career. P...",
        7, "CSTR_ONE_NIGHT_PLAYING_CARDS", "One night, playing cards in a tavern, you overhear an old sea capta...",
        8, "CSTR_INSPIRED_TALE_SEEK_SUPPORT", "Inspired by the tale, you seek support for a voyage from aristocrat...",
        9, "CSTR_CORRECT_ANSWER_WINS_POWERFUL", "Your correct answer wins powerful support. Soon you have a royal ch...",
        10, "CSTR_VICTORIOUS_FRIENDS_PUT_MALCONTENTS", "Victorious, you and your friends put the malcontents ashore. Now it...",
        11, "CSTR_DISMAYED_IGNORANCE_SUPPORTERS_WITHDRAW", "Dismayed by your ignorance, your supporters withdraw. Still, the lu...",
        12, "CSTR_DISCOVER_CAPTAIN_EVIL_PIRATE", "You discover the captain is an evil pirate! Finally, his torture of...",
        13, "CSTR_YEARS_AGO_FAMILY_WAS", "Years ago your family was poor and starving. Your future lay in the...",
        14, "CSTR_INDENTURED_HARD_LABOR_SUGAR", "You are indentured to hard labor on a sugar plantation. One day you...",
        15, "CSTR_IMPRESSED_KNOWLEDGE_SMUGGLERS_ELECT", "Impressed by your knowledge, the smugglers elect you Captain on the...",
        16, "CSTR_SMUGGLERS_SNEER_IGNORANCE_BUT", "The smugglers sneer at your ignorance, but need a strong back to ha...",
        17, "CSTR_SAIL_FRIENDLY_PORT_NEARBY", "You sail to a friendly port nearby. A family friend introduces you ...",
        18, "CSTR_YOUNG_POOR_SEEK_FORTUNE", "Young and poor, you seek your fortune in the New World. To purchase...",
        19, "CSTR_DECIDE_ESCAPE_LIFE_DEBT", "You decide to escape this life of debt slavery. You ask some local ...",
        20, "CSTR_SEAMEN_REALLY_BUCCANEERS_NEED", "The seamen are really buccaneers! In need of knowledge, they invite...",
        21, "CSTR_HAPPY_LIVING_HONEST_SEAMEN", "You are happy living as an honest seamen, but your uncle gambles aw...",
        22, "CSTR_AFTER_MONTHS_WAITING_FOUL", "After months waiting in a foul prison, the Judge hears your case. “...",
        23, "CSTR_STURDY_BAND_SAIL_FRIENDLY", "You and your sturdy band sail to a friendly port. There you arm and...",
        24, "CSTR_GOVERNOR_SAN_JUAN_POCKETS", "The governor of San Juan pockets your gold and smiles. “It gives me...",
        25, "CSTR_COURSE_GOVERNOR_CONTINUES_OBLIGED", "“Of course,” the governor continues, “you are obliged to protect ou...",
        26, "CSTR_FIRST_VOYAGE_SMALL_CONVOY", "On your first voyage a small convoy of enemy ships falls to your sq...",
        27, "CSTR_VICTORIOUS_TAKE_SHIP_FRIENDLY", "Victorious, you take the ship to a friendly port, where you repair,...",
        28, "CSTR_ANSWER_WRONG_DISTRUSTFUL_COMMANDER", "Your answer is wrong! Distrustful of you, your commander assigns yo...",
        29, "CSTR_DEFEATED_SERIOUSLY_WOUNDED_PUT", "Defeated and seriously wounded, you are put ashore to recover. From...",
        31, "CSTR_PROTESTANT_SEA_CAPTAIN_CATHOLIC", "As a Protestant sea captain in Catholic France, you and your family...",
        32, "CSTR_YEARS_AGO_FAMILY_SETTLED", "Years ago your family settled in the New World. Then a rich, graspi...",
        33, "CSTR_FINALLY_ENCOUNTER_SAILORS_PORTSIDE", "Finally, you encounter sailors in a portside tavern, down to their ...",
        34, "CSTR_SKILL_MERCHANT_CAPTAIN_FAMOUS", "Your skill as a merchant captain is famous throughout Europe. The b...",
        35, "CSTR_FEW_MONTHS_LATER_STURDY", "A few months later your sturdy ship and crew are in the West Indies...",
        36, "CSTR_BORN_INTO_FAMILY_SAILORS", "Born into a family of sailors, you too wish to seek your fortune at...",
        37, "CSTR_DECIDE_SEEK_LIFE_ADVENTURE", "You decide to seek a life of adventure. In a seaside tavern you mee...",
        38, "CSTR_YOUNG_MAN_FLED_FAMILYS", "As a young man you fled your family’s debt slavery on a sugar plant...",
        39, "CSTR_BORN_INTO_MERCHANT_SAILOR", "You are born into a merchant sailor family, inheriting a ship. Alas...",
        40, "CSTR_EVE_GREAT_EXPEDITION_LEADER", "On the eve of a great expedition, the leader falls ill! You claim k...",
        41, "CSTR_CAREFULLY_CONSULT", "You carefully consult your",
        42, "CSTR_MORE_PRECISE_WILL_ARRIVE", "“To be more precise, it will arrive...",
        43, "CSTR_GRASP_SPANISH_AFFAIRS_PLEASES", "Your grasp of Spanish affairs pleases your patron. Soon you are com...",
        44, "CSTR_FEW_DAYS_LATER_ENCOUNTER", "A few days later you encounter a Spanish ship. You hail them, only ...",
        64, "CSTR_SILVER_TRAIN", "Silver Train",
        65, "CSTR_TREASURE_FLEET", "Treasure Fleet",
        66, "CSTR_INCOGNITO", "Incognito",
        67, "CSTR_CONTINUE", "Continue",
        71, "CSTR_A_FEW", "a few",
        72, "CSTR_MANY", "many",
        75, "CSTR_HIDES", "Hides",
        76, "CSTR_TOBACCO", "Tobacco",
        77, "CSTR_SUGAR", "Sugar",
        78, "CSTR_FMT_INDENT_NAME_PAIR", "%s %s",
        79, "CSTR_MARRIED", "(married)",
        80, "CSTR_SHIPS", "Ships:",
        85, "CSTR_FMT_INDENT_NAME_NUMBER", "%s %d",
        86, "CSTR_NOT_ENOUGH_GOLD", "Not enough gold!",
        87, "CSTR_DIVIDE_PLUNDER", "divide the plunder",
        88, "CSTR_END_GAME", "end the game",
        89, "CSTR_ADVANCE_LEVEL", "advance to %s level?",
        90, "CSTR_SAVE_DESCRIPTION", "%s in %s (%u)",
        94, "CSTR_FMT_NAME_AND", "%n and",
        95, "CSTR_LATITUDE_N", "Latitude: 00°N",
        96, "CSTR_DEAD_RECKONING_LONGITUDE_W", "Dead reckoning longitude: %u°W",
        104, "CSTR_HUNTER", "-hunter",
        128, "CSTR_WELCOME_PIRATES_RETURN_US", "Welcome to Pirates!™ Return with us to the golden age of buccaneeri...",
        129, "CSTR_SELECT_EXPEDITION", "Select an expedition:",
        130, "CSTR_DO_WISH_SELECT_SPECIAL", "Do you wish to select a special historical period?",
        131, "CSTR_SELECT_TIME_PERIOD", "Select a time period:",
        133, "CSTR_WHAT_FAMILY_NAME", "What is your family name",
        134, "CSTR_MR_WHICH_DIFFICULTY_LEVEL", "Mr. %s, which difficulty level will you choose?",
        135, "CSTR_WHICH_SPECIAL_ABILITY_DO", "Which special ability do you have?",
        136, "CSTR_SAILING_MASTER_TAKES_ASIDE", "The sailing master takes you aside. “Here in %s, you’ll probably be...",
        137, "CSTR_CLOSEST_CITY_WHICH_LIES", "“The closest %s$0 city is %s, which lies %h days to the %s%s.",
        138, "CSTR_FMT_DATE", "%s %u, %u",
        139, "CSTR_PARTY_OF", "%s’s party",
        140, "CSTR_PERSONAL_STATUS", "Personal status:  %h",
        141, "CSTR_BUSTLING_ACTIVITY_WHAT_WILL", "%s is bustling with activity. What will you do?",
        142, "CSTR_LEFT_FOR_MONTHS_AGO", "%n left for %s a few months ago.",
        143, "CSTR_NOW_IN", "%n is now in %s.",
        144, "CSTR_SURE_WANT", "Are you sure you want to %h?",
        145, "CSTR_ROLL_CALL_REVEALS_CREW", "Roll call reveals that %d crew members have deserted.",
        146, "CSTR_JUMPS_OVERBOARD_ESCAPES", "%n jumps overboard and escapes!",
        147, "CSTR_WE_DO_NOT_TRADE", "“We do not trade with pirates!”",
        148, "CSTR_CREW_TOO_SMALL_MAN", "Your crew is too small to man all your ships! Which one will you ab...",
        149, "CSTR_MORE_CARGO_THAN_WILL", "You have more cargo than will fit in your hold! You must throw some...",
        150, "CSTR_ARRIVED_LOVELY", "You have arrived at the lovely",
        151, "CSTR_WHAT_WILL_DO", "What will you do?",
        152, "CSTR_APPROACH_TOWN_FORT_OPENS", "As you approach the town, the fort opens fire!",
        153, "CSTR_ONE_SHIPS_SUNK", "One of your ships is sunk!",
        154, "CSTR_SAIL_HO_LOOKOUT_REPORTS", "“Sail ho!” The lookout reports a sail on the horizon. %hShall we...",
        155, "CSTR_WERE_WATERS_MASTER_REMINDS", "“We’re in %s waters,” the master reminds you.",
        156, "CSTR_SHE_LOOKS_LIKE_CAPTAIN", "She looks like %s, captain.  Shall we...",
        157, "CSTR_ARRGH_ITS_PIRATE_HES", "“Arrgh! It’s the %s pirate%h, %n! He’s chasing us, captain!”",
        158, "CSTR_SHES_FLYING_COLORS_CAPTAIN", "She’s flying %s colors, Captain. Shall we...",
        159, "CSTR_WE_MEN_CANNON_READY", "We have %d men and %d cannon ready for battle. Winds are %s. Which ...",
        160, "CSTR_WHICH_WEAPON_WILL_USE", "Which weapon will you use?",
        161, "CSTR_CAPTAIN_WE_ONLY_DAYS", "Captain, we have only %d days food left!",
        162, "CSTR_TAVERNKEEPER_LISTENS_INTEREST_DESCRIBE", "The tavernkeeper listens with interest as you describe %s.",
        163, "CSTR_HES_OVERTAKING_US_CAPTAIN", "“He’s overtaking us, captain!  We’ll have to fight!”",
        164, "CSTR_DO_NOT_ENOUGH_CREWMEN", "You do not have enough crewmen to man your last ship, so regretfull...",
        165, "CSTR_SELECT_SHIPS_WANT_LEAVE", "Select the ships you want to leave behind:",
        166, "CSTR_WE_DONT_ENOUGH_ROOM", "“We don’t have enough room in our main holds now,” says the sailing...",
        167, "CSTR_DO_NOT_ENOUGH_LIEUTENANTS", "You do not have enough lieutenants to command all of your ships! Wh...",
        192, "CSTR_LURE_SEA_STRONG_MAY", "The lure of the sea is strong, and you may still have a few good ye...",
        193, "CSTR_DO_WISH_EXPLOITS_RECORDED", "Do you wish to have your exploits recorded in the Pirate Hall of Fame?",
        194, "CSTR_FURTHER_ADVENTURES", "The Further Adventures",
        195, "CSTR_MAKING_MEMBER_COMMUNITY", "%s%h, making you %s member of your community.",
        196, "CSTR_RETIRED_FROM_PRIVATEERING_AGE", "You retired from privateering at the age of %d.",
        197, "CSTR_SUCCEEDED_RESCUING_MEMBER_FAMILY", "You succeeded in rescuing %s member%s of your family.",
        198, "CSTR_WERE_WOUNDED", "You were wounded %h.",
        199, "CSTR_PIRATE_POINTS", "Pirate points: %d/100",
        200, "CSTR_DO_WISH_PLAY_ANOTHER", "Do you wish to play another game of Pirates?",
        201, "CSTR_THANK_GOODBYE", "Thank you and goodbye.",
        254, "CSTR_WHICH_NATIONALITY_WILL_CHOOSE", "Which nationality will you choose?",
        255, "CSTR_CLICK_CONTINUE", "Click to continue...",
        256, "CSTR_SPOT_EVIL_SPANIARD_SNEAKING", "You spot the evil Spaniard %n sneaking out a back entrance. He draw...",
        257, "CSTR_SKILLED_ABLE_SWORDSMAN_I", "“You are a skilled and able swordsman. I will tell you what I know....",
        258, "CSTR_SO_BROUGHT_ME_DESPICABLE", "“So you have brought me that despicable pirate, %n,” the governor o...",
        259, "CSTR_GOVERNOR_PRESENTS_ELABORATELY_WRITTEN", "The governor presents you with an elaborately written proclamation....",
        260, "CSTR_I_SHALL_ALSO_GRANT", "“I shall also grant you %u acres of land in recognition of your nob...",
        261, "CSTR_S_FAMILY_WILL_PAY", "“%n’s family will pay a ransom of %u0 gold pieces for his safe retu...",
        262, "CSTR_I_RECENTLY_HAD_NEWS", "“I have recently had news of your long-lost %s,” the governor says....",
        263, "CSTR_HE_WAS_LAST_SEEN", "“He was last seen in the city of %s,” the governor adds.",
        264, "CSTR_LIEUTENANT_CONFRONTS_QUARTERDECK_CAPTAIN", "Your lieutenant confronts you on the quarterdeck. “Captain, ye’re a...",
        265, "CSTR_SAILING_MASTER_WARNS_MEN", "The sailing master warns you, “The men be growin’ restless, Cap’n. ...",
        266, "CSTR_GOVERNOR_INTRODUCES_HIS_YOUNG", "The governor introduces you to his young daughter. She is presently...",
        267, "CSTR_WELL_WHAT_CHEEK_HRMMMPH", "“Well! What cheek! Hrmmmph! Just what kind of a lady do you take me...",
        268, "CSTR_OH_THATS_SO_VERY", "“Oh! That’s so very nice,” she replies, “but my suitor is a wealthy...",
        269, "CSTR_CAPTURED_MY_HEART_WOULD", "“You have captured my heart, %s %s. Would that I could be your brid...",
        270, "CSTR_AMID_MERRIMENT_CELEBRATION_LOVELY", "Amid merriment and celebration you and your lovely bride are married.",
        271, "CSTR_GOVERNORS_DAUGHTER_OVERWHELMED_CHARM", "The governor’s daughter is overwhelmed by your charm and wit. She a...",
        272, "CSTR_OVER_DELICIOUS_DINNER_GOVERNOR", "Over a delicious dinner, the governor offers you %s$0 Letter of Mar...",
        273, "CSTR_THOUGH_OFFENDED_CROWN_WE", "“Though you have offended the %s$0 crown, we may forgive your pirat...",
        274, "CSTR_CONVERSE_GOVERNOR_ABOUT_VARIOUS", "You converse with the governor about various issues.",
        275, "CSTR_NOTHING_HAPPENS_TAVERN", "Nothing happens at the tavern.",
        276, "CSTR_LOOK_ITS_SEA_DOG", "“Look! It’s that %s sea-dog: %s %s!” A rowdy group of %d men asks t...",
        277, "CSTR_TRAVELLER_FROM_OFFERS_SELL", "A traveller from %s offers to sell you information for %u0 gold pie...",
        278, "CSTR_DARK_CORNER_TAVERN_SCRUFFY", "In a dark corner of the tavern, a scruffy pirate offers to sell you...",
        279, "CSTR_QUITE_FAMILIAR_RECENT_COMINGS", "The %s are quite familiar with recent comings and goings of promine...",
        280, "CSTR_AMID_GREAT_ANTICIPATION_PLUNDER", "Amid great anticipation, the plunder is counted and divided. Each c...",
        281, "CSTR_CAPTAIN_PARTY_RECEIVE_OFFICERS", "As captain (%s) of the the party, you receive %d officer’s portions...",
        282, "CSTR_CREW_SWAGGERS_OFF_SQUANDER", "The crew swaggers off to squander their hard-won gold. The local ta...",
        283, "CSTR_SHIP_CAREENED_REFITTED_PROVISIONS", "Your ship is careened and refitted; provisions are collected and st...",
        284, "CSTR_CREW_RUSHES_OFF_SQUANDER", "The crew rushes off to squander their hard-won gold. The local tave...",
        285, "CSTR_CREW_SCATTERS_WINDS_ADVANCING", "Your crew scatters to the winds. Advancing age and old battle wound...",
        286, "CSTR_LAST_SHIP_GONE_WASHED", "With your last ship gone, you are washed ashore on an uncharted isl...",
        287, "CSTR_ONE_DAY_SMALL_SHIP", "One day, a small ship arrives at the island to resupply. You recogn...",
        288, "CSTR_SNEAK_INTO_TOWN_RECOGNIZED", "As you sneak into town, you are recognized by one of the governor’s...",
        289, "CSTR_CAPTAIN_WEVE_CAPTURED_GUN", "Captain, we’ve captured %ha %d gun %s of %d tons. We have space for...",
        290, "CSTR_I_INFORMATION_WHICH_MAY", "“I have information which may be of value to you,” %n says. Do you...",
        291, "CSTR_CAPTAIN_SAILORS_WISH_JOIN", "Captain, %d sailors wish to join our crew.",
        292, "CSTR_SHIP_HOLED_DOZEN_PLACES", "Your ship is holed in a dozen places, and gradually sinks beneath t...",
        293, "CSTR_ENEMY_SHIP_CATCHES_FIRE", "The enemy ship catches fire, and is destroyed as the flames reach t...",
        294, "CSTR_AFTER_LONG_CHASE_SUN", "After a long chase, the sun sets, ending the battle.",
        295, "CSTR_APPROACH_ENEMY_SHIP_WHITE", "As you approach the enemy ship, a white banner shoots to the top of...",
        298, "CSTR_TWO_SHIPS_CRASH_TOGETHER", "The two ships crash together. Through the smoke, you spot %s approa...",
        299, "CSTR_FLEE_BATTLE_UNDAMAGED_ENEMY", "As you flee the battle, the undamaged enemy ship overtakes a slow s...",
        300, "CSTR_BEACH_SHIP_FAR_FROM", "You beach your ship far from the fort; your men refuse to march, an...",
        301, "CSTR_DISGRACED_YOURSELF_PERSONAL_COMBAT", "You have disgraced yourself in personal combat! Your reputation is ...",
        302, "CSTR_MEN_FLEE_PANIC_TIDE", "Your men flee in panic as the tide of battle turns against them. Yo...",
        303, "CSTR_MONTHS_PASS_QUICKLY_SEARCH", "The months pass quickly as you search for a way out of your predica...",
        304, "CSTR_PASSING_MONTHS_TAKE_THEIR", "The passing months take their toll on your spirits and vitality. Th...",
        305, "CSTR_MONTHS_PASS_SLOWLY_FREQUENT", "The months pass slowly, with frequent periods of discouragement and...",
        306, "CSTR_EACH_MONTH_SEEMS_ETERNITY", "Each month seems an eternity; advancing age and old battle wounds c...",
        307, "CSTR_CREW_STARVING_SURLY_GROUP", "The crew is starving! A surly group steals a boat and deserts, taki...",
        308, "CSTR_JARRING_CRASH_ONE_SHIPS", "With a jarring crash, one of your ships grinds onto a shallow reef ...",
        309, "CSTR_DIGGING_UNCOVERS_CHEST_SOLID", "Your digging uncovers a chest of solid oak! Opening the box, you fi...",
        310, "CSTR_RESCUED_AFTER_YEARS_SEARCHING", "Your %s is rescued! After years of searching, you are reunited at l...",
        311, "CSTR_FOUND_LOST_INCA_TREASURE", "You have found the lost Inca treasure! Riches beyond your wildest d...",
        312, "CSTR_CAPTURED_ROYAL_SPANISH_TREASURE", "You have captured the royal Spanish treasure fleet! A flood of gold...",
        313, "CSTR_CAPTURED_SILVER_TRAIN_BEARING", "You have captured the silver train, bearing a fortune in silver fro...",
        314, "CSTR_MANY_YEARS_AGO_SPANISH", "“Many years ago, the Spanish plundered the ancient Inca capital. Wh...",
        315, "CSTR_AFTER_THREE_DAYS_FRUITLESS", "After three days of fruitless digging, the search is called off. Th...",
        316, "CSTR_FORMER_COMRADES_TAKE_PITY", "Your former comrades take pity on you, and trade you for a nobleman...",
        317, "CSTR_MEN_SCATTERED_EXHAUSTED_ATTACK", "Your men are scattered and exhausted. The attack on %s has failed.",
        318, "CSTR_MEN_SCALE_WALLS_FORT", "Your men scale the walls of the fort. As the battle rages, the fort...",
        319, "CSTR_ONCE_PROUD_TOWN_MERCY", "The once-proud town of %s is at your mercy as the remainder of the ...",
        320, "CSTR_LOCAL_GOVERNOR_FLEES_SIGHT", "The local governor flees at the sight of your victorious mob. You m...",
        321, "CSTR_TOWN_HAD_WARNING_PARTYS", "The town has had warning of your party’s approach. %s of their gold...",
        322, "CSTR_ACCURATE_SALVO_CANNON_FIRE", "An accurate salvo of cannon fire from the fort drives you back to t...",
        323, "CSTR_SHIP_SAILS_OUT_RANGE", "Your ship sails out of range of the enemy; the battle is over.",
        324, "CSTR_USING_FULL_SAILS_SKILLFUL", "Using full sails and skillful seamanship, the enemy vessel pulls ou...",
        325, "CSTR_I_AM_DISAPPOINTED_FAILED", "“I am disappointed that you have failed to complete the mission I g...",
        326, "CSTR_I_URGENT_MISSION_GOVERNOR", "“I have an urgent mission for you,” the governor says. Do you...",
        327, "CSTR_MUST_DELIVER_LETTER_MY", "“You must deliver this letter to my cousin who lives in the city of...",
        328, "CSTR_MUST_DELIVER_THESE_SECRET", "“You must deliver these secret documents to my half-brother, who is...",
        329, "CSTR_PIRATE_AGAIN_ROAMING_SEAS", "“The pirate %n is again roaming the seas off the coast of %s.  You ...",
        330, "CSTR_MY_SON_HELD_CAPTIVE", "“My son is held captive by our king’s enemies in the city of %s.  I...",
        331, "CSTR_COUSIN_GOVERNOR_ACCEPTS_LETTER", "The cousin of the governor of %s accepts the letter you have brough...",
        332, "CSTR_HALF_BROTHER_GOVERNOR_QUIETLY", "The half-brother of the governor of %s quietly accepts the secret d...",
        333, "CSTR_GOVERNOR_WILL_GREATLY_PLEASED", "The governor of %s will be greatly pleased by your capture of the e...",
        334, "CSTR_SON_GOVERNOR_FREED_FROM", "The son of the governor of %s is freed from his dark prison cell.  ...",
        335, "CSTR_I_AM_GREATLY_PLEASED", "“I am greatly pleased that you have fulfilled the mission I gave yo...",
        336, "CSTR_SAILING_MASTER_WARNS_WEVE", "The sailing master warns you, “We’ve been sailin’ for many a month,...",
        337, "CSTR_MEN_ENTER_TOWN_ENCOUNTER", "As you and your men enter the town, you encounter an armed band of ...",
    };
    static final Object[] CSTL = {
        0, "CSTL_NAMES_0", "16 strings: Montalban, Delgado, Vasquez",
        1, "CSTL_NAMES_1", "16 strings: de Silva, Almagro, Delgado",
        2, "CSTL_NAMES_2", "16 strings: de Loyola, de Nieva, Alvarado",
        3, "CSTL_NAMES_3", "16 strings: de Toledo, Valdez, Mendoza",
        4, "CSTL_RANK_TITLES", "10 strings: Mr., Ensign, Captain",
        5, "CSTL_MONTHS_SHORT", "12 strings: Jan, Feb, Mar",
        6, "CSTL_FAME_WORDS", "6 strings: cowardly, promising, well known",
        7, "CSTL_DIFFICULTY", "5 strings: apprentice, journeyman, adventurer",
        8, "CSTL_HEALTH", "4 strings: fine, good, fair",
        9, "CSTL_NATION_ADJ", "6 strings: Spanish, English, French",
        10, "CSTL_ATTITUDE", "4 strings: angry, unhappy, pleased",
        11, "CSTL_SHIP_TYPES", "11 strings: Pinnace, Sloop, Barque",
        12, "CSTL_NATION_NAMES", "4 strings: Spain, England, France",
        13, "CSTL_RELATIVES", "4 strings: sister, father, mother",
        14, "CSTL_PROSPERITY", "4 strings: struggling, surviving, prospering",
        15, "CSTL_NUMBER_WORDS", "6 strings: s, One, Two",
        16, "CSTL_NATION_ADJ_ARTICLE", "5 strings: a Spanish, an English, a French",
        17, "CSTL_DIFFICULTY_ARTICLE", "5 strings: an apprentice, a journeyman, an adventurer",
        18, "CSTL_TRADE_LABELS", "12 strings: Price, Gold, Food",
        19, "CSTL_SHIP_TYPES_ARTICLE", "9 strings: a pinnace, a sloop, a barque",
        20, "CSTL_TIMES", "3 strings: once, twice, %s times",
        21, "CSTL_WIND_STRENGTH", "3 strings: light, medium, strong",
        22, "CSTL_COMPASS_POINTS", "16 strings: S, SSW, SW",
        23, "CSTL_SHIP_DAMAGE", "3 strings: Sail damage, Lost a mast, Hull leaking",
        24, "CSTL_OPPONENT_KINDS", "5 strings: Guard, Suitor, Mutineer",
        25, "CSTL_MORALE", "6 strings: Panic, Shaken, Angry",
        26, "CSTL_QUANTITY", "3 strings: Some, Much, Most",
        27, "CSTL_DIRECTIONS", "4 strings: north, south, east",
        28, "CSTL_INFORMANT_GROUPS", "4 strings: citizens, patrons, travellers",
        29, "CSTL_DIVIDE_DESTINATIONS", "5 strings: Merchant, Overboard, Leave behind",
        30, "CSTL_LOG_HEADERS", "4 strings: Ship’s log: /, Tavern news: /, Ship’s news: /",
        31, "CSTL_MONTHS_QUOTED", "12 strings: “January”, “February”, “March”",
        32, "CSTL_WEAPONS", "3 strings: Rapier, Longsword, Cutlass",
        33, "CSTL_PARTY_MENU", "4 strings: Search, Save game, Divide party",
        128, "CSTL_LOG_ENTRIES", "37 strings: %s %d:  %s /, Visited %s., Titled as %s %s.",
        129, "CSTL_GOVERNOR_STATUS", "4 strings: Letter of Marque, (no title), wary",
        130, "CSTL_STATUS_LISTS", "4 strings: Prisoners: /, %n (hunter) /, %n (pirate) /",
        131, "CSTL_CITY_INFO_LINES", "4 strings: %c %s /   (%s) / %h  %d soldiers /   %d citizens / %h  %s /,",
        132, "CSTL_CITY_INFO_TITLES", "3 strings: City Information, Select a city:, ",
        133, "CSTL_GOVERNOR_WAR_NEWS", "9 strings: “My dear %s %s, , we are allied with the, , %swe are at war ",
        134, "CSTL_INFORMANT_NEWS", "3 strings: After dinner, you visit your %s. “I’ve made note of the late",
        135, "CSTL_TREASURE_LOCATION", "3 strings: The %h is in %s., Spain, Peru",
        136, "CSTL_SHIPWRIGHT", "7 strings: Would you care to sell any ships? /, Would you like any ship",
        137, "CSTL_TOWN_ARRIVAL_LINES", "10 strings: One fort guards the harbor entrance. /, %s forts guard the h",
        138, "CSTL_SEA_BATTLE_LABELS", "11 strings: Reloading, Guns loaded, Battle sails",
        139, "CSTL_MELEE_LABELS", "6 strings: %s vs. %s%s, Force:, Morale:",
        140, "CSTL_TREASURE_MAP_TITLES", "5 strings: Pirate treasure map, Map to lost %s, Map to lost Inca treasu",
        141, "CSTL_LAND_BATTLE_LABELS", "10 strings: clear, cover, swamp",
        142, "CSTL_TAVERN_EXPLOITS", "27 strings: your promising plans, your recent visit to %s, your pride at",
        256, "CSTL_RETIRE_RANK", "12 strings: You failed to achieve a rank, You achieved the title of, %s ",
        257, "CSTL_RETIRE_WEALTH", "9 strings: You accumulated the sum of %u0 gold pieces %hduring your car",
        258, "CSTL_RETIRE_REPUTATION", "9 strings: Your exploits on the high seas leave you with a reputation a",
        259, "CSTL_RETIRE_BRIDE", "6 strings: You were unable to find a bride. /, Your bride is %s. /, a s",
        260, "CSTL_RETIRE_MOOD", "7 strings: In the course of your travels, you become %s. /, sad and bit",
        261, "CSTL_RETIRE_NOBILITY", "6 strings: Your pirating days are at an end. As a result of your seafar",
        262, "CSTL_RETIRE_JOBS", "24 strings: King’s advisor, Governor, Lt. governor",
    };
    static final Object[] CHAR = {
        0, "CHAR_NONE", "no setup",
        1, "CHAR_ENGLISH_SEAHAWK", "English Seahawk",
        2, "CHAR_FRENCH_CORSAIR", "French Corsair",
        3, "CHAR_DUTCH_PRIVATEER", "Dutch Privateer",
        4, "CHAR_ENGLISH_EXPLORER", "English Explorer",
        5, "CHAR_FRENCH_ADVENTURER", "French Adventurer",
        6, "CHAR_DUTCH_TRADER", "Dutch Trader",
        7, "CHAR_SPANISH_RENEGADE", "Spanish Renegade",
        8, "CHAR_ENGLISH_ADVENTURER", "English Adventurer",
        9, "CHAR_FRENCH_HUGUENOT", "French Huguenot",
        10, "CHAR_FRENCH_PRIVATEER", "French Privateer",
        11, "CHAR_DUTCH_ADVENTURER", "Dutch Adventurer",
        12, "CHAR_ENGLISH_BUCCANEER", "English Buccaneer",
        13, "CHAR_FRENCH_BUCCANEER", "French Buccaneer",
        14, "CHAR_DUTCH_ADVENTURER_14", "Dutch Adventurer",
        15, "CHAR_ENGLISH_PIRATE", "English Pirate",
        16, "CHAR_SPANISH_COSTA_GARDA", "Spanish Costa Garda",
        17, "CHAR_JOHN_HAWKINS", "John Hawkins (famous expedition)",
        18, "CHAR_FRANCIS_DRAKE", "Francis Drake (famous expedition)",
        19, "CHAR_PIET_HEYN", "Piet Heyn (famous expedition)",
        20, "CHAR_OLLONAIS", "Ollonais (famous expedition)",
        21, "CHAR_HENRY_MORGAN", "Henry Morgan (famous expedition)",
        22, "CHAR_DE_POINTIS", "De Pointis (famous expedition)",
    };
    static final Object[] DATA = {
        0, "DATA_INTRO_SCRIPTS", "intro / quiz scripts",
        1, "DATA_FENCING_MOVES", "fencing move table -> gFencingMoves",
        2, "DATA_HIDDEN_SITE_POINTS", "112 land points for hidden sites (BPIRATES.REZ)",
        3, "DATA_MAP_BLOCKS", "256 map blocks x 8 rows -> gMapBlocks",
        4, "DATA_MAP_BLOCK_GRID", "40 x 25 block numbers -> gMapBlockGrid",
    };
    static final Object[] FONT = { 16, "FONT_MAP_TILES", "mapfont: 8x8 map tiles -> gMapTiles" };
    static final String[][] RESTYPES = {
        {"Anim", "RT_ANIM"}, {"Char", "RT_CHAR"}, {"City", "RT_CITY"}, {"CSt#", "RT_CSTL"}, {"CStr", "RT_CSTR"},
        {"Data", "RT_DATA"}, {"Font", "RT_FONT"}, {"Main", "RT_MAIN"}, {"MSpr", "RT_MSPR"}, {"PalC", "RT_PALC"}};
    // seeds: function, parameter name, enum
    static final String[][] SEEDS = {
        {"DrawPicture", "id", "AnimId"}, {"DrawPictureEx", "id", "AnimId"}, {"LoadAnimPicture", "id", "AnimId"},
        {"LoadPalC", "id", "AnimId"}, {"Duel", "anim", "AnimId"}, {"Melee", "anim", "AnimId"},
        {"SpriteSetImage", "id", "MSprId"}, {"ShowMSprCentered", "id", "MSprId"},
        {"GetCStr", "id", "CStrId"}, {"ShowCStrMenu", "cstrId", "CStrId"}, {"ShowCStrWindow", "cstrId", "CStrId"},
        {"ShowCStrMenuFormatted", "cstrId", "CStrId"}, {"ShowCStrWindowFormatted", "cstrId", "CStrId"},
        {"ShowSingleButton", "titleCStr", "CStrId"}, {"BuildShipListText", "headerCStr", "CStrId"},
        {"FormatIndString", "listId", "CStListId"}};
    // propagation exceptions: InquireAboutVillains reuses the slot of its 'source' parameter (CSt#28 index 0..3) for a
    // CStr id later, so the parameter itself is not a CStrId
    static final String[][] NO_PROPAGATE = {{"InquireAboutVillains", "source"}};
    static final String[] GENERIC = {"GetResource", "PreloadResource", "LoadResourceNoPurge", "ReleaseResourceById"};

    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/Pirates");
    Map<String, EnumDataType> byName = new HashMap<>();
    Map<Long, DataType> idEnumByType = new HashMap<>();

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        // ResType enum in place of the typedef (same name and category, so every use follows)
        DataType oldRt = findType("ResType");
        CategoryPath rtCat = oldRt != null ? oldRt.getCategoryPath() : new CategoryPath("/MacTypes");
        EnumDataType rt = new EnumDataType(rtCat, "ResType", 4, dtm);
        for (String[] r : RESTYPES) rt.add(r[1], fourcc(r[0]), "'" + r[0] + "'");
        rt.setDescription("Resource type (four characters) - ApplyResourceEnums.java");
        DataType rtT = oldRt != null ? dtm.replaceDataType(oldRt, rt, true) : dtm.addDataType(rt, DataTypeConflictHandler.REPLACE_HANDLER);
        println("ResType: " + rtT.getPathName() + " (" + (oldRt == null ? "new" : "was " + oldRt.getClass().getSimpleName()) + ")");

        DataType anim = idEnum("AnimId", ANIM, "'Anim' picture ids (also their 'PalC' palettes)");
        DataType mspr = idEnum("MSprId", MSPR, "'MSpr' sprite ids");
        DataType cstr = idEnum("CStrId", CSTR, "'CStr' string ids");
        DataType cstl = idEnum("CStListId", CSTL, "'CSt#' string list ids");
        DataType data = idEnum("DataId", DATA, "'Data' table ids");
        DataType font = idEnum("FontId", FONT, "'Font' ids");
        DataType charId = idEnum("CharId", CHAR, "'Char' starting-setup ids (1-16 ordinary, 17-22 famous expeditions)", 1);
        DataType mspr8 = idEnum("MSprId8", MSPR, "'MSpr' sprite ids in a byte (ids below 256)", 1);

        // tables and globals that hold ids
        retype("gLandBattleSprites", new ArrayDataType(mspr, 6, 2, dtm), "MSpr ids of the land-battle units (LandBattle loads / releases them)");
        retype("gSpriteFrame", new ArrayDataType(mspr8, 8, 1, dtm), "per actor slot: MSpr id, MSPR_NONE = none (AnimateSprites)");
        retype("gSpriteLoadedFrame", new ArrayDataType(mspr, 8, 2, dtm), "per actor slot: the MSpr id whose image is loaded (AnimateSprites)");
        retype("gSetupChoices", new ArrayDataType(new ArrayDataType(charId, 4, 1, dtm), 7, 4, dtm), "Char setups offered by ChooseStartingSetup, [era][4]; CHAR_NONE = none");
        retype("gSetupId", charId, "the chosen starting setup");
        idEnumByType.put(fourcc("Char"), charId);
        idEnumByType.put(fourcc("Anim"), anim); idEnumByType.put(fourcc("PalC"), anim); idEnumByType.put(fourcc("MSpr"), mspr);
        idEnumByType.put(fourcc("CStr"), cstr); idEnumByType.put(fourcc("CSt#"), cstl); idEnumByType.put(fourcc("Data"), data);
        idEnumByType.put(fourcc("Font"), font);

        // parameter types: seeds, then propagation
        Map<Function, Map<Integer, DataType>> typed = new HashMap<>();
        for (String[] s : SEEDS) {
            Function f = fn(s[0]);
            int i = paramIndex(f, s[1]);
            if (i < 0) throw new Exception(s[0] + "." + s[1]);
            setParam(f, i, (DataType) dtm.getDataType(cat, s[2]), typed);
        }
        // undo an earlier run's propagation into the exceptions; name ConfirmAction's parameter
        for (String[] x : NO_PROPAGATE) {
            Function f = fn(x[0]);
            int i = paramIndex(f, x[1]);
            if (i >= 0 && f.getParameter(i).getDataType() instanceof ghidra.program.model.data.Enum)
                f.getParameter(i).setDataType(ShortDataType.dataType, SourceType.USER_DEFINED);
        }
        Function ca = fn("ConfirmAction");
        if (ca.getParameterCount() > 0 && ca.getParameter(0).getName().startsWith("param_")) ca.getParameter(0).setName("cstrId", SourceType.USER_DEFINED);
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        for (int round = 1; round <= 6; round++) {
            int added = 0;
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                HighFunction hf = decompile(d, f);
                if (hf == null) continue;
                for (Iterator<PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
                    PcodeOp op = it.next();
                    if (op.getOpcode() != PcodeOp.CALL) continue;
                    Function callee = getFunctionAt(op.getInput(0).getAddress());
                    if (callee == null || !typed.containsKey(callee)) continue;
                    for (Map.Entry<Integer, DataType> e : typed.get(callee).entrySet()) {
                        int in = e.getKey() + 1;
                        if (in >= op.getNumInputs()) continue;
                        HighVariable hv = op.getInput(in).getHigh();
                        if (!(hv instanceof HighParam)) continue;
                        int p = ((HighParam) hv).getSlot();
                        if (p >= f.getParameterCount() || excluded(f, p)) continue;
                        DataType cur = f.getParameter(p).getDataType();
                        if (cur.isEquivalent(e.getValue())) continue;
                        if (cur instanceof ghidra.program.model.data.Enum || cur instanceof Pointer || cur.getLength() != 2) continue;
                        if (setParam(f, p, e.getValue(), typed)) { added++; println("  " + f.getName() + "." + f.getParameter(p).getName() + " -> " + e.getValue().getName() + " (via " + callee.getName() + ")"); }
                    }
                }
            }
            println("round " + round + ": " + added + " parameters");
            if (added == 0) break;
        }

        // enum equates on constant ids of the generic resource calls
        Set<Function> generic = new HashSet<>();
        for (String g : GENERIC) generic.add(fn(g));
        int eqs = 0, unknown = 0;
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            HighFunction hf = decompile(d, f);
            if (hf == null) continue;
            for (Iterator<PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
                PcodeOp op = it.next();
                if (op.getOpcode() != PcodeOp.CALL || op.getNumInputs() < 3) continue;
                Function callee = getFunctionAt(op.getInput(0).getAddress());
                if (callee == null || !generic.contains(callee)) continue;
                Varnode tv = op.getInput(1), iv = op.getInput(2);
                if (!tv.isConstant() || !iv.isConstant()) continue;
                DataType en = idEnumByType.get(tv.getOffset());
                if (en == null) continue;
                long id = iv.getOffset() & 0xFFFF;
                if (((ghidra.program.model.data.Enum) en).getName(id) == null) { unknown++; println("  no " + en.getName() + " member " + id + " at " + op.getSeqnum().getTarget()); continue; }
                enumEquate(en, id, iv, op);
                eqs++;
            }
        }
        println("enum equates: " + eqs + ", ids without a member: " + unknown);
    }

    boolean excluded(Function f, int p) {
        for (String[] x : NO_PROPAGATE) if (f.getName().equals(x[0]) && f.getParameter(p).getName().equals(x[1])) return true;
        return false;
    }

    void retype(String name, DataType t, String comment) throws Exception {
        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols(name);
        if (l.size() != 1) throw new Exception(name + ": " + l.size());
        Address a = l.get(0).getAddress();
        Data old = getDataAt(a);
        if (old != null && old.getLength() != t.getLength()) throw new Exception(name + ": length " + old.getLength() + " vs " + t.getLength());
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        if (comment != null) setEOLComment(a, comment);
        println("  " + name + " -> " + t.getName());
    }

    long fourcc(String s) { return ((long) s.charAt(0) << 24) | (s.charAt(1) << 16) | (s.charAt(2) << 8) | s.charAt(3); }

    DataType idEnum(String name, Object[] t, String desc) { return idEnum(name, t, desc, 2); }

    DataType idEnum(String name, Object[] t, String desc, int size) {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        for (int i = 0; i < t.length; i += 3) {
            long v = ((Number) t[i]).longValue();
            if (size == 1 && v > 255) continue;
            e.add((String) t[i + 1], v, (String) t[i + 2]);
        }
        e.setDescription(desc + " - ApplyResourceEnums.java");
        return dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    DataType findType(String n) {
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        return null;
    }

    Function fn(String n) throws Exception {
        List<Function> l = getGlobalFunctions(n);
        if (l.size() != 1) throw new Exception(n + ": " + l.size());
        return l.get(0);
    }

    int paramIndex(Function f, String n) {
        Parameter[] ps = f.getParameters();
        for (int i = 0; i < ps.length; i++) if (ps[i].getName().equals(n)) return i;
        return -1;
    }

    boolean setParam(Function f, int i, DataType t, Map<Function, Map<Integer, DataType>> typed) throws Exception {
        Parameter p = f.getParameter(i);
        boolean changed = !p.getDataType().isEquivalent(t);
        if (changed) p.setDataType(t, SourceType.USER_DEFINED);
        typed.computeIfAbsent(f, k -> new HashMap<>()).put(i, t);
        return changed;
    }

    HighFunction decompile(DecompInterface d, Function f) {
        DecompileResults r = d.decompileFunction(f, 60, monitor);
        return r.decompileCompleted() ? r.getHighFunction() : null;
    }

    void enumEquate(DataType en, long value, Varnode vn, PcodeOp op) throws Exception {
        EquateTable et = currentProgram.getEquateTable();
        String name = EquateManager.formatNameForEquate(en.getUniversalID(), value);
        Equate eq = et.getEquate(name);
        if (eq == null) eq = et.createEquate(name, value);
        Address at = op.getSeqnum().getTarget();
        Instruction ins = getInstructionAt(at);
        if (ins != null) for (int o = 0; o < ins.getNumOperands(); o++)
            for (Object x : ins.getOpObjects(o))
                if (x instanceof Scalar && ((Scalar) x).getUnsignedValue() == value) { eq.addReference(at, o); return; }
        DynamicHash dh = new DynamicHash(vn, 0);
        eq.addReference(dh.getHash(), dh.getAddress());
    }
}
