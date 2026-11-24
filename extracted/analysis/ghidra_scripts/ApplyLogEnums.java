// Ship's log entry types and pages as enums, the same names and values as source/dat/src/pirates.h
// (enum LogType, enum LogPage). LogType (2 bytes) is for parameters, LogType8 (1 byte) for LogEntry.type,
// whose bits 6-7 carry extra data for LOG_MISSION_PIRATE / LOG_PIRATE_CAUGHT. Applies them to
// LogEntry.type, AddLogEntry(type, param) and ShowShipsLog(mode). Also checks that SoundId / TuneGroup
// have every name the source uses. TavernTellExploits' exploit is typed LogType; ShowShipsLog's idx is not,
// because the decompiler reuses its register for a nation index. Re-runnable.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyLogEnums extends GhidraScript {
    static final Object[][] LOG = {
        {"LOG_VISIT", 1, "\"Visited %s.\"  param: town"},
        {"LOG_PROMOTED", 2, "\"Titled as %s %s.\"  nation << 6 | rank"},
        {"LOG_PLUNDERED", 3, "\"Plundered %s.\"  town"},
        {"LOG_SHIP_CAPTURED", 4, "\"Captured %s %s.\"  ship type | nation << 4"},
        {"LOG_SHIP_SUNK", 5, "\"Sank %s %s.\"  ship type | nation << 4"},
        {"LOG_SHIP_ENGAGED", 6, "\"Engaged %s %s.\"  ship type | nation << 4"},
        {"LOG_INCA_TREASURE", 7, "\"Found the lost Inca treasure!\""},
        {"LOG_BURIED_TREASURE", 8, "\"Found buried treasure!\""},
        {"LOG_VILLAIN", 9, "\"%s in %s.\"  villain << 6 | town"},
        {"LOG_AMNESTY", 10, "\"%s offers pirate amnesty!\"  nation (10..19 are news)"},
        {"LOG_INDIAN_ATTACK", 11, "\"Indians attack %s.\"  town (TownEvent: garrison halved)"},
        {"LOG_GOLD_MINE", 12, "\"New gold mine at %s.\"  town (prosperity up)"},
        {"LOG_MALARIA", 13, "\"Malaria strikes %s.\"  town (epidemic)"},
        {"LOG_NEW_GOVERNOR", 14, "\"New governor in %s.\"  town"},
        {"LOG_PIRATES_PLUNDER", 15, "\"Pirates plunder %s.\"  town (treasury lost)"},
        {"LOG_WAR", 16, "\"%s at war with %s.\"  nation a | nation b << 2"},
        {"LOG_PEACE", 17, "\"%s and %s make peace.\"  as LOG_WAR; LOG_RELATION + the new relation (-1..1)"},
        {"LOG_ALLIANCE", 18, "\"%s allies with %s.\"  as LOG_WAR"},
        {"LOG_TOWN_CONQUERED", 19, "\"%s captures %s.\"  nation | town << 2"},
        {"LOG_TREASURE_FLEET", 20, "\"Treasure fleet in %s.\"  town"},
        {"LOG_SILVER_TRAIN", 21, "\"Silver train in %s.\"  town"},
        {"LOG_TOWN_CAPTURED", 22, "\"Captured %s for %s.\"  town << 2 | nation"},
        {"LOG_ATTACK_REPULSED", 23, "\"Failed to capture %s.\"  town"},
        {"LOG_FLEET_CAPTURED", 24, "\"Captured the treasure fleet!\""},
        {"LOG_TRAIN_CAPTURED", 25, "\"Captured the silver train!\""},
        {"LOG_RELATIVE_FOUND", 26, "\"Rescued my %s.\"  relative (CSt#33)"},
        {"LOG_SAVED", 27, "no text: the game was saved (also LOG_MISSION_ACCEPTED + mission type 1-4)"},
        {"LOG_ACCEPT_LETTER", 28, "\"Accepted letter for %s.\"  town"},
        {"LOG_ACCEPT_PAPERS", 29, "\"Accepted papers for %s.\"  town"},
        {"LOG_MISSION_PIRATE", 30, "\"Pirate %n off %s.\"  nation << 6 | town; type bits 6-7 too"},
        {"LOG_ACCEPT_RESCUE", 31, "\"Accepted rescue mission to %s.\"  town (also LOG_MISSION_DONE + mission type 1-4)"},
        {"LOG_DELIVER_LETTER", 32, "\"Delivered letter to %s.\"  town"},
        {"LOG_DELIVER_PAPERS", 33, "\"Delivered papers to %s.\"  town"},
        {"LOG_PIRATE_CAUGHT", 34, "\"Captured the pirate %n.\"  nation << 6 | town"},
        {"LOG_PRISONER_RESCUED", 35, "\"Rescued prisoner from %s.\"  town"},
        {"LOG_MISSION_FAILED", 36, "\"Governor displeased by failure.\""},
    };
    static final Object[][] PAGE = {
        {"LOG_PAGE_LOG", 0, "\"Ship's log:\" (the travel menu)"},
        {"LOG_PAGE_TAVERN", 1, "\"Tavern news:\""},
        {"LOG_PAGE_NEWS", 2, "\"Ship's news:\" (sea battle)"},
        {"LOG_PAGE_EMPTY", 3, "\"  (no entries)\""},
    };
    static final String[] SOUND_NAMES = {"SND_CANNON_ENEMY", "SND_CANNON", "SND_SHIP_HIT", "SND_SHOT_MISS",
        "SND_SWING", "SND_BLOW_PLAYER", "SND_BLOW_OPPONENT", "SND_PARRY", "SND_NOISE_BURST", "SND_STOP_ALL",
        "SND_OFF", "SND_ON", "SND_TUNE_TITLE", "SND_TUNE_13", "SND_TUNE_14", "SND_TUNE_15", "SND_TUNE_16",
        "SND_TUNE_FANFARE", "SND_TUNE_18", "SND_TUNE_19", "SND_TUNE_20", "SND_TUNE_21",
        "SND_VOLLEY_DEFENDERS", "SND_VOLLEY_PIRATES", "SND_NONE"};

    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/Pirates");

    ghidra.program.model.data.Enum make(String name, int size, Object[][] members, String desc) {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        for (Object[] m : members) e.add((String) m[0], ((Integer) m[1]).longValue(), (String) m[2]);
        e.setDescription(desc);
        return (ghidra.program.model.data.Enum) dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        String d = "Ship's log entry type (AddLogEntry): bits 0-5 of LogEntry.type, the CSt#128 text number; "
            + "same names as source/dat/src/pirates.h enum LogType";
        DataType logType = make("LogType", 2, LOG, d);
        DataType logType8 = make("LogType8", 1, LOG, d + " (1-byte form for LogEntry.type)");
        // the mask of the type bits, so that 'type & 0x3F' does not read as an OR of two members
        ((ghidra.program.model.data.Enum) logType8).add("LOG_TYPE_MASK", 0x3F, "bits 0-5: the type; bits 6-7 extra data");
        DataType logPage = make("LogPage", 2, PAGE, "ShowShipsLog page: the CSt#30 header");

        Structure le = (Structure) dtm.getDataType(cat, "LogEntry");
        if (le == null) throw new Exception("LogEntry missing");
        DataTypeComponent c = le.getComponentAt(2);
        le.replaceAtOffset(2, logType8, 1, "type",
            "bits 0-5: LogType (the CSt#128 entry); bits 6-7 carry extra data for LOG_MISSION_PIRATE / LOG_PIRATE_CAUGHT");

        Function add = getGlobalFunctions("AddLogEntry").get(0);
        add.getParameter(0).setDataType(logType, SourceType.USER_DEFINED);
        Function show = getGlobalFunctions("ShowShipsLog").get(0);
        Function tav = getGlobalFunctions("TavernTellExploits").get(0);
        for (Variable v : tav.getLocalVariables())
            if (v.getName().equals("exploit")) v.setDataType(logType, SourceType.USER_DEFINED);
        show.getParameter(0).setDataType(logPage, SourceType.USER_DEFINED);

        // SoundId / TuneGroup: report names the source uses that Ghidra lacks
        for (String en : new String[]{"SoundId", "SoundId8"}) {
            ghidra.program.model.data.Enum e = (ghidra.program.model.data.Enum) dtm.getDataType(cat, en);
            for (String n : SOUND_NAMES)
                if (!e.contains(n)) println(en + " lacks " + n);
        }
        println("LogType, LogType8, LogPage applied to LogEntry.type, AddLogEntry, ShowShipsLog");
    }
}
