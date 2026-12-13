// Compares the numeric #defines of source/dat/src (pirates.h, qdraw.h, event.h, strbtn.h and the module-local
// ones at the top of the .c files) with the Ghidra enums and equates (ApplySourceConstants.java and the older
// Apply*Enums scripts). The sibling of CheckSourceEnums.java, which checks the `enum`s of pirates.h. Reports:
//   - a define whose name is a member of a Ghidra enum with a different value;
//   - for each mapped group (a prefix in some files <-> a Ghidra enum): a source member that Ghidra lacks or names
//     differently (the value is there under another name: one of the two should be renamed), and, for groups
//     marked full, a Ghidra member the source lacks;
//   - a single-define choice that ApplySourceConstants sets as an equate but Ghidra does not have.
// Ghidra keeps one name per value in each enum, so a source alias (a second name for a value, listed per group)
// is not required there. Members that one side has by design (CITY_NONE, SEA_NONE, ARRIVE_UNDECIDED ...) are
// printed as notes and not counted. Read-only. Argument: the source directory (default: the project's).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;
import java.io.File;
import java.nio.file.*;
import java.util.*;
import java.util.regex.*;

public class CheckSourceConstants extends GhidraScript {
    // {Ghidra enum, files ("*" = all), name regex, "full" or "subset", source aliases, Ghidra-only by design, source-only by design}
    static final String[][] GROUPS = {
        // pirates.h, qdraw.h, event.h, strbtn.h
        {"Difficulty", "pirates.h", "DIFFICULTY_\\w+", "full", "", "", ""},
        {"Relation", "pirates.h", "RELATION_\\w+", "full", "", "", ""},
        {"RetireResult", "pirates.h", "RETIRE_(NEW_GAME|PLAY_ON|QUIT)", "full", "", "", ""},
        {"SteerMode", "pirates.h", "STEER_MODE_\\w+", "full", "", "", ""},
        {"ColorIndex", "pirates.h,qdraw.h,melee.c,seabtl.c", "COLOR_\\w+", "full", "COLOR_RED", "", ""},
        {"YesNo", "pirates.h", "MENU_(YES|NO)", "full", "", "", ""},
        {"FightResult", "pirates.h", "FIGHT_\\w+", "full", "", "", ""},
        {"DriveMode", "pirates.h", "ONE_FLOPPY|TWO_FLOPPIES|HARD_DISK", "full", "", "", ""},
        {"ResFileId", "pirates.h", "RES_FILE_\\w+", "full", "", "", ""},
        {"OpenMode", "pirates.h", "OPEN_\\w+", "full", "", "", ""},
        {"SeekMode", "pirates.h", "SEEK_\\w+", "full", "", "", ""},
        {"Era", "pirates.h", "ERA_1\\d+", "full", "", "", ""},
        {"HiddenSiteId", "pirates.h", "SITE_\\w+", "full", "", "", ""},
        {"VoyageResume", "pirates.h", "RESUME_\\w+", "full", "", "", ""},
        {"CoastMode", "pirates.h", "COAST_(TOWN_ATTACK|FORT_BATTLE)", "full", "", "", ""},
        {"SteerDir", "pirates.h", "STEER_(LEFT|RIGHT|UP|DOWN)", "full", "", "", ""},
        {"DaughterFlags", "pirates.h", "DAUGHTER_(CLASS|MARRIED|INFORMANT)", "full", "", "", ""},
        {"Skill", "pirates.h", "SKILL_\\w+", "full", "", "", ""},
        {"OpponentKind", "pirates.h", "OPP_\\w+", "full", "", "", ""},
        {"PortMode", "qdraw.h", "MODE_\\w+", "full", "", "", ""},
        {"EventCode", "event.h", "NULL_EVENT|MOUSE_DOWN|MOUSE_UP|KEY_DOWN|KEY_UP|RIGHT_DOWN|RIGHT_UP", "full", "", "", ""},
        {"EventModifiers", "event.h", "BUTTON_DOWN|CONTROL_KEY|SHIFT_KEY|CAPS_LOCK|ALTERNATE_KEY", "subset", "", "", ""},
        {"ButtonFlags", "strbtn.h", "BTN_\\w+", "full", "", "", ""},
        // pirates.h, group L2
        {"CareerState", "pirates.h", "CAREER_\\w+", "full", "", "", ""},
        {"TradeRow", "pirates.h,trade.c", "ROW_\\w+", "full", "ROW_MEN", "", ""},
        // groups synced by the older scripts
        {"Nation8", "pirates.h", "NATION_\\w+", "full", "", "", ""},
        {"ShipType", "pirates.h", "SHIP_(?!RECORD)\\w+", "full", "SHIP_FORT", "", ""},
        {"CityFlags", "pirates.h", "CITY_\\w+", "full", "", "CITY_NONE", ""},
        {"MissionType", "pirates.h", "MISSION_\\w+", "full", "", "MISSION_SON_RESCUED,MISSION_DOCUMENTS_DONE,MISSION_LETTER_DONE", ""},
        {"PartyLocation", "pirates.h", "LOC_\\w+", "full", "", "", ""},
        {"GameFlags", "pirates.h", "GF_\\w+", "full", "", "GF_NONE", ""},
        {"VisitFlags", "pirates.h", "VF_\\w+", "full", "", "VF_NONE", ""},
        {"TradeMode", "pirates.h", "TRADE_\\w+", "full", "", "", ""},
        {"Terrain", "pirates.h", "TERRAIN_\\w+", "full", "", "", ""},
        {"MeleeMode", "pirates.h", "MELEE_\\w+", "full", "", "", ""},
        {"VoyageEventCode", "pirates.h", "VOYAGE_\\w+", "full", "", "", ""},
        {"LandUnitFlags", "pirates.h", "LU_\\w+", "full", "", "", ""},
        {"ResType", "pirates.h", "RT_\\w+", "full", "", "", ""},
        {"DataId", "pirates.h", "DATA_\\w+", "full", "", "", ""},
        {"FontId", "pirates.h", "FONT_\\w+", "full", "", "", ""},
        {"CStListId", "pirates.h", "CSTL_\\w+", "subset", "", "", ""},
        {"CStrId", "*", "CSTR_\\w+", "subset", "CSTR_MISSION_REACHED", "", ""},
        {"AnimId", "pirates.h,newgame.c", "ANIM_(?!LEVELS|BUF_SIZE)\\w+", "subset", "", "", ""},
        {"MSprId", "*", "MSPR_\\w+", "subset", "MSPR_SMALL_WAKE", "", ""},
        {"MapTile", "pirates.h,mapview.c,sparkle.c", "TILE_(?!CLASS_)\\w+", "subset", "TILE_SEA_FIRST,TILE_SEA_LAST", "", ""},
        {"TileClass", "mapview.c", "TILE_CLASS_\\w+", "full", "", "", ""},
        {"CoastEdge", "mapview.c", "COAST_EDGE_\\w+", "subset", "", "", ""},
        {"ResAttributes", "pirates.h", "RES_(PRELOAD|LOCKED|PURGEABLE)", "subset", "", "", ""},
        {"CharId", "newgame.c", "CHAR_\\w+", "subset", "", "", ""},
        {"Rank", "pirates.h", "RANK_\\w+", "subset", "", "", ""},
        // module-local groups
        {"TownChoice", "town.c", "TOWN_\\w+", "full", "", "", ""},
        {"ArriveChoice", "town.c", "ARRIVE_\\w+", "full", "", "", "ARRIVE_UNDECIDED"},
        {"PlunderChoice", "town.c", "PLUNDER_\\w+", "full", "", "", ""},
        {"ShipwrightLine", "town.c", "SHIPWRIGHT_\\w+", "full", "", "", ""},
        {"ArrivalLine", "town.c", "ARRIVAL_\\w+", "full", "", "", ""},
        {"TravelChoice", "travel.c", "TRAVEL_\\w+", "full", "", "", ""},
        {"LocationKind", "travel.c", "KIND_\\w+", "full", "", "", ""},
        {"StatusLine", "travel.c", "STATUS_\\w+", "full", "", "", ""},
        {"Standing", "travel.c", "STANDING_\\w+", "full", "", "", ""},
        {"TreasureMapTitle", "mapview.c,travel.c", "TITLE_MISSING|MAP_TITLE_NEAR_TOWN", "full", "", "", ""},
        {"SeaBattleLabel", "seabtl.c", "LABEL_\\w+", "full", "", "", ""},
        {"SeaEvent", "seabtl.c", "SEA_\\w+", "full", "", "", ""},
        {"CaptainInfoChoice", "seabtl.c", "MENU_(ASK_FLEET|ASK_TRAIN|RANSOM)", "full", "", "", ""},
        {"LandBattleLabel", "landbtl.c", "LABEL_\\w+", "full", "", "", ""},
        {"LandEvent", "landbtl.c", "EVENT_\\w+", "full", "", "", ""},
        {"TileEffect", "landbtl.c", "EFFECT_\\w+", "full", "", "", ""},
        {"Weapon", "melee.c", "WEAPON_\\w+", "full", "", "", ""},
        {"MeleeLabel", "melee.c", "ML_\\w+", "full", "", "", ""},
        {"WarNewsLine", "governor.c", "WAR_NEWS_\\w+", "full", "", "", ""},
        {"CityInfoTitle", "cityinfo.c", "TITLE_\\w+", "full", "", "", ""},
        {"CityInfoLine", "cityinfo.c", "INFO_(KNOWN|UNKNOWN|FORTS|GOLD)", "full", "", "", ""},
        {"CitySelect", "cityinfo.c", "SELECT_\\w+", "full", "", "", ""},
        {"TitleChoice", "newgame.c", "TITLE_\\w+", "full", "", "", ""},
        {"Direction", "newgame.c", "DIR_\\w+", "full", "", "", ""},
        {"TradeLabel", "trade.c", "TL_\\w+", "full", "", "", ""},
        {"SaveError", "savegame.c", "ERR_\\w+", "full", "", "", ""},
        {"MemSizeClass", "memory.c", "MEM_(SMALL|MEDIUM|LARGE)", "full", "", "", ""},
        {"FileDialogMode", "filesel.c", "DIALOG_\\w+", "full", "", "", ""},
        {"AlertButton", "filesel.c", "ALERT_(LEFT|RIGHT)", "full", "", "", ""},
        {"MusicSwitch", "strbtn.c", "MUSIC_\\w+", "full", "", "", ""},
        {"InformantGroup", "tavern.c,seabtl.c", "INFORMANT_\\w+", "full", "", "", ""},
        {"SpriteAttr", "sprite.c", "ATTR_\\w+", "full", "", "", ""},
        {"AttachKind", "sprite.c", "ATTACH_\\w+", "full", "", "", ""},
        {"SparklePhase", "sparkle.c", "PHASE_\\w+", "full", "", "", ""},
        {"RetireRankLine", "retire.c", "RR_\\w+", "full", "", "", ""},
        {"RetireWealthLine", "retire.c", "RW_\\w+", "full", "", "", ""},
        {"RetireReputationLine", "retire.c", "RREP_\\w+", "full", "", "", ""},
        {"RetireBrideLine", "retire.c", "RB_\\w+", "full", "", "", ""},
        {"RetireMoodLine", "retire.c", "RM_\\w+", "full", "", "", ""},
        {"RetireNobilityLine", "retire.c", "RN_\\w+", "full", "", "", ""},
    };
    // single-define choices and CSt# entries: Ghidra equates of the same name and value
    static final String[] EQUATES = {"NUMBER_WORDS_PLURAL", "MORALE_STRONG", "SHIP_NAME_DAMAGED",
        "DD_MAIN_PARTY", "RANSOM_TAKE", "DAUGHTER_PROPOSE", "HEART_FIGHT_DUEL", "MISSION_DECLINE", "LURE_RETURN",
        "PERIOD_YES", "CHOICE_SIGN_UP", "CHOICE_BUY_MAP", "MENU_IGNORE", "MENU_SAIL_AWAY", "MENU_HAIL", "MENU_EVADE", "HOF_SHOW_ONLY"};
    // the Ghidra-only members by design, added by ApplySourceConstants (a source name for them is recommended)
    static final Set<String> GHIDRA_ONLY = new HashSet<>(Arrays.asList("SEA_NONE", "SEA_NOT_SHOWN", "ERR_NONE"));

    static class Def { String name, file; long value; Def(String n, String f, long v) { name = n; file = f; value = v; } }

    final List<Def> defs = new ArrayList<>();
    DataTypeManager dtm;
    int problems = 0, notes = 0;

    @Override public void run() throws Exception {
        String dir = getScriptArgs().length > 0 ? getScriptArgs()[0] : "/Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/src";
        List<String> files = new ArrayList<>(Arrays.asList("pirates.h", "qdraw.h", "event.h", "strbtn.h"));
        String[] cs = new File(dir).list((d, n) -> n.endsWith(".c"));
        Arrays.sort(cs);
        files.addAll(Arrays.asList(cs));
        Pattern dp = Pattern.compile("^\\s*#define\\s+([A-Za-z_]\\w*)\\s+([^\\n]*)$", Pattern.MULTILINE);
        Map<String, Long> known = new HashMap<>();
        for (String f : files) {
            String src = new String(Files.readAllBytes(Paths.get(dir, f)));
            Matcher m = dp.matcher(src);
            while (m.find()) {
                String v = m.group(2).replaceAll("/\\*.*", "").trim();
                Long val = parse(v, known);
                if (val == null) continue;
                known.put(m.group(1), val);
                defs.add(new Def(m.group(1), f, val));
            }
        }
        dtm = currentProgram.getDataTypeManager();

        // 1. a define whose name is a member of a Ghidra enum with another value
        Map<String, List<ghidra.program.model.data.Enum>> byMember = new HashMap<>();
        for (Iterator<DataType> it = dtm.getAllDataTypes(); it.hasNext(); ) {
            DataType t = it.next();
            if (!(t instanceof ghidra.program.model.data.Enum)) continue;
            String c = t.getCategoryPath().getPath();
            if (!c.equals("/Pirates") && !c.equals("/MacTypes")) continue;
            for (String n : ((ghidra.program.model.data.Enum) t).getNames())
                byMember.computeIfAbsent(n, k -> new ArrayList<>()).add((ghidra.program.model.data.Enum) t);
        }
        int checked = 0;
        for (Def d : defs) {
            List<ghidra.program.model.data.Enum> l = byMember.get(d.name);
            if (l == null) continue;
            for (ghidra.program.model.data.Enum e : l) {
                checked++;
                if (!same(e, e.getValue(d.name), d.value)) {
                    println(d.name + " (" + d.file + ") is " + d.value + " in the source, " + e.getValue(d.name) + " in " + e.getName());
                    problems++;
                }
            }
        }
        println(checked + " defines found in Ghidra enums by name");

        // 2. the mapped groups
        for (String[] g : GROUPS) checkGroup(g);

        // 3. equates
        EquateTable et = currentProgram.getEquateTable();
        for (String n : EQUATES) {
            Def d = findDef(n);
            Equate q = et.getEquate(n);
            if (d == null) { println("equate " + n + ": no such define in the source"); problems++; }
            else if (q == null) { println("equate " + n + ": not in Ghidra"); problems++; }
            else if ((q.getValue() & 0xFFFF) != (d.value & 0xFFFF)) { println("equate " + n + ": " + q.getValue() + " in Ghidra, " + d.value + " in the source"); problems++; }
            else if (q.getReferenceCount() == 0) { println("equate " + n + ": no references"); problems++; }
        }
        println(EQUATES.length + " equates checked");
        println(problems == 0 ? "all source constants agree with Ghidra" + (notes > 0 ? " (" + notes + " notes)" : "")
            : problems + " differences, " + notes + " notes");
    }

    void checkGroup(String[] g) {
        DataType t = dtm.getDataType(new CategoryPath("/Pirates"), g[0]);
        if (t == null) t = dtm.getDataType(new CategoryPath("/MacTypes"), g[0]);
        if (!(t instanceof ghidra.program.model.data.Enum)) { println(g[0] + ": no Ghidra enum"); problems++; return; }
        ghidra.program.model.data.Enum e = (ghidra.program.model.data.Enum) t;
        Set<String> fileSet = g[1].equals("*") ? null : new HashSet<>(Arrays.asList(g[1].split(",")));
        Pattern p = Pattern.compile(g[2]);
        Set<String> aliases = set(g[4]), ghidraOnly = set(g[5]), sourceOnly = set(g[6]);
        Set<String> names = new HashSet<>();
        int n = 0;
        for (Def d : defs) {
            if (fileSet != null && !fileSet.contains(d.file)) continue;
            if (!p.matcher(d.name).matches()) continue;
            n++;
            names.add(d.name);
            if (e.contains(d.name)) continue;                     // value already compared in step 1
            String other = nameFor(e, d.value);
            if (sourceOnly.contains(d.name)) { println("  note " + g[0] + ": " + d.name + " is source-only by design"); notes++; }
            else if (aliases.contains(d.name)) { /* an alias: Ghidra keeps one name per value */ }
            else if (other != null) { println(g[0] + ": " + d.name + " (" + d.file + ") = " + d.value + " is " + other + " in Ghidra"); problems++; }
            else { println(g[0] + ": Ghidra lacks " + d.name + " = " + d.value + " (" + d.file + ")"); problems++; }
        }
        if (g[3].equals("full")) {
            for (String m : e.getNames()) {
                if (names.contains(m)) continue;
                boolean byValue = false;                          // named differently: already reported
                for (Def d : defs)
                    if (names.contains(d.name) && same(e, e.getValue(m), d.value) && (fileSet == null || fileSet.contains(d.file))) byValue = true;
                if (byValue) continue;
                if (ghidraOnly.contains(m) || GHIDRA_ONLY.contains(m)) { println("  note " + g[0] + ": " + m + " is Ghidra-only" + (GHIDRA_ONLY.contains(m) ? " (a source name is recommended)" : "")); notes++; }
                else { println(g[0] + ": source lacks " + m + " = " + e.getValue(m)); problems++; }
            }
        }
        println(g[0] + ": " + n + " source names checked");
    }

    // equal values at the enum's size; a byte define also matches a sign-extended word (NATION_NONE 0xFF)
    boolean same(ghidra.program.model.data.Enum e, long gv, long sv) {
        long mask = e.getLength() >= 8 ? -1L : (1L << (8 * e.getLength())) - 1;
        if ((gv & mask) == (sv & mask)) return true;
        return sv >= 0x80 && sv <= 0xFF && (gv & mask) == ((sv - 0x100) & mask);
    }

    String nameFor(ghidra.program.model.data.Enum e, long v) {
        for (String n : e.getNames()) if (same(e, e.getValue(n), v)) return n;
        return null;
    }

    Def findDef(String n) { for (Def d : defs) if (d.name.equals(n)) return d; return null; }

    static Set<String> set(String s) { return s.isEmpty() ? Collections.emptySet() : new HashSet<>(Arrays.asList(s.split(","))); }

    static Long parse(String v, Map<String, Long> known) {
        Matcher m = Pattern.compile("\\(?\\s*(-?)\\s*(0[xX][0-9A-Fa-f]+|\\d+)[lL]?\\s*\\)?").matcher(v);
        if (m.matches()) {
            long x = Long.decode(m.group(2));
            return m.group(1).isEmpty() ? x : -x;
        }
        if (v.matches("'.'")) return (long) v.charAt(1);
        if (known.containsKey(v)) return known.get(v);
        return null;
    }
}
