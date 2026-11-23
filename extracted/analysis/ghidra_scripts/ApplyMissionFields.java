// Mission (5 bytes, gMission 0x3D5A4; the save game writes 8 bytes from it, the 3 after it included): fields from every
// user - Missions (offer / reward, in VisitGovernor), MissionReached, VisitTavern, SeaEncounter, SackTown,
// ShowPartyStatus, TownConquest / TownEvent, ClearGameState.
//   type  MissionType. Offer: rnd(5) + 1, offered only if type <= gReputation[nation] / 4, type != 5 (so 5 never
//         happens) and town attitude >= 0. Target town (10 tries): 1 letter -> neutral town (relation 0), 2 documents
//         and 4 son -> enemy town (< 0), 3 pirate -> friendly or own town, not overland. Reached (MissionReached: CStr
//         330 + type, log): 1 / 2 in the target town's tavern, 3 meeting the pirate's ship there, 4 sacking it; then
//         type = -type. Back in fromTown: done -> reputation + 1 and fromTown attitude += type - type is negative now, so
//         the attitude DROPS by 1..4 (looks like a sign bug); not done -> "disappointed": reputation - 1, attitude - 1,
//         the mission is cancelled. Either way type = 0.
//   fromTown   the governor's town; TownConquest / TownEvent leave it alone while a mission runs
//   targetTown the town to reach
//   nation     the governor's nation (reward reputation; pirate missions pick ships from nationShips[nation])
//   pirate     type 3: 0x80 | nation << 5 | rnd(4) << 3 (CaptainId: pirate, nation, name); gEncounterCaptain at the target;
//              listed among the prisoners while type == MISSION_PIRATE_CAUGHT
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplyMissionFields extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        EnumDataType e = new EnumDataType(cat, "MissionType", 1, dtm);
        e.add("MISSION_NONE", 0, null);
        e.add("MISSION_LETTER", 1, "deliver a letter to the governor's cousin (neutral town; reached in its tavern)");
        e.add("MISSION_DOCUMENTS", 2, "deliver secret documents to his half-brother (enemy town; reached in its tavern)");
        e.add("MISSION_PIRATE", 3, "catch the pirate off a friendly town (reached by meeting his ship there)");
        e.add("MISSION_RESCUE_SON", 4, "free the governor's son (enemy town; reached by sacking it)");
        e.add("MISSION_LETTER_DONE", 0xFF, "-1: done, report back");
        e.add("MISSION_DOCUMENTS_DONE", 0xFE, "-2: done, report back");
        e.add("MISSION_PIRATE_CAUGHT", 0xFD, "-3: the pirate is a prisoner (ShowPartyStatus lists him)");
        e.add("MISSION_SON_RESCUED", 0xFC, "-4: done, report back");
        e.setDescription("gMission.type: 1..4 active, -1..-4 done (MissionReached negates), 0 none - ApplyMissionFields.java");
        DataType mt = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);

        Structure s = (Structure) dtm.getDataType(cat, "Mission");
        if (s == null || s.getLength() != 5) throw new Exception("Mission (5 bytes) missing");
        DataTypeComponent t = s.getComponentAt(0);
        if (t == null || !"type".equals(t.getFieldName())) throw new Exception("Mission.type not at +0");
        s.replaceAtOffset(0, mt, 1, "type", "MissionType: offered 1..4 (type <= reputation / 4; 5 never), negated when reached; "
            + "back at the governor done -> reputation + 1 but fromTown attitude += type (negative: drops 1..4, sign bug?), "
            + "not done -> failed (reputation - 1, attitude - 1); then 0");
        String[][] f = {
            {"fromTown", "the governor's town; TownConquest / TownEvent leave it alone while a mission runs"},
            {"targetTown", "town to reach: neutral (letter), enemy (documents, son) or friendly / own, not overland (pirate)"},
            {"nation", "the governor's nation: reward reputation; the pirate's ship comes from nationShips[nation]"},
            {"pirate", "MISSION_PIRATE: 0x80 | nation << 5 | rnd(4) << 3 (pirate, nation, name); gEncounterCaptain at the target"}};
        for (String[] x : f)
            for (DataTypeComponent c : s.getDefinedComponents())
                if (x[0].equals(c.getFieldName())) c.setComment(x[1]);
        s.setDescription("Governor's mission (gMission; the save game writes 8 bytes from it) - ApplyGlobals.java / ApplyMissionFields.java");
        println("Mission: type -> MissionType; comments");
    }
}
