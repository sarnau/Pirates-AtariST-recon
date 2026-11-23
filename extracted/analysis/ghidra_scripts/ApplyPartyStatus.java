// DrawTextWindow, ShowPartyStatus and two globals they use.
//
// short DrawTextWindow(short x, short y, char *text, Rect *contentRect, BitMap *saveBits) 0x1A446 (6 callers):
//   WordWrapText -> width, lineCount, firstChoice. Box = width + 20 by lineCount * 8 + 14 at (x, y); x == -1 centres
//   (159 - (width + 20) / 2); pushed back inside 320 x 200. saveBits (optional): its bounds / rowBytes are set to the
//   box, baseAddr = the sprite offscreen, and SaveScreenBits(&saveBits, x, y) saves the screen under the box (&saveBits
//   is a one-level "handle" to the caller's BitMap). StopAnimsInRect, fill with bkColor, DrawWindowFrame(box,
//   gNextFrameStyle or RandomFrameStyle() if -1), gNextFrameStyle = -1, colour 9, DrawWrappedLines. contentRect
//   (optional) = box inset by (5, 7). Returns the first choice line (for menus / check lists).
//
// gNextFrameStyle (0x37536, was DAT_00037536): frame style for the next DrawTextWindow, -1 = random; set by
//   ShowPartyStatus (0xF), ShowPersonalStatus (3), ShowCityInfo (1), RunIntroScript, SailingMasterAdvice; reset after use.
//
// void ShowPartyStatus(void) 0x13CDA - TravelMenu choice 1: ComputeMorale, then CStr 0x8B at (8, 8): gPlayerName,
//   crew, cannon, gold10, food days = (foodTons << 8 | foodFrac) / crew, CSt#10[clamp(morale / 4 + 1, 0, 3)]
//   with goods, gCargo2Name, cargo2 (frame style 0xF). Prisoners window at (8, 0x70): CSt#0x82[0] header, one line per
//   gPrisoners[i] != 0 (CSt#0x82[1] captain / [2] pirate, & 0x7F), plus gMissionPirate while gMission == -3 (captured,
//   not yet delivered). Fleet: BuildShipListText(&gParty, 0x50) at (0xA8, 0x10). WaitClickToContinue.
//   Note: food days divides by gParty.crew without a zero check.
//
// gMissionPirate (0x3D5A8, was DAT_0003d5a8): CaptainId of the pirate for mission 3 (Missions: 0x80 | nation << 5 |
//   Random() & 3 << 3); SeaEncounter meets him (gEncounterCaptain), gMission -3 once he is captured.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyPartyStatus extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes("CaptainId", l);
        DataType cap = l.isEmpty() ? ByteDataType.dataType : l.get(0);

        Function w = getFunctionAt(toAddr(0x1A446L));
        w.setComment("Word-wraps text into a box at (x, y) (x = -1 centres; kept inside 320x200). saveBits (optional) gets the box's\n"
            + "bounds and the sprite offscreen and saves the screen under it (SaveScreenBits(&saveBits): a one-level handle).\n"
            + "Fills, frames with gNextFrameStyle (-1: RandomFrameStyle; reset to -1 afterwards), draws the lines in colour 9.\n"
            + "contentRect (optional) = the box inset by (5, 7). Returns the first choice line.");

        Function p = getFunctionAt(toAddr(0x13CDAL));
        p.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        p.setComment("TravelMenu choice 1. CStr 0x8B: name, crew, cannon, gold10, food days ((foodTons << 8 | foodFrac) / crew,\n"
            + "no zero check), morale CSt#10[clamp(morale / 4 + 1, 0, 3)], goods, cargo2. Prisoners window (CSt#0x82: header,\n"
            + "[1] captain / [2] pirate per gPrisoners entry, plus gMissionPirate while gMission == -3). Fleet list\n"
            + "(BuildShipListText 0x50) at (0xA8, 0x10). Waits for a click.");

        global(0x37536L, "gNextFrameStyle", ShortDataType.dataType,
            "frame style for the next DrawTextWindow; -1 = random (RandomFrameStyle); reset to -1 after each window");
        global(0x3D5A8L, "gMissionPirate", cap,
            "CaptainId of the mission-3 pirate (0x80 | nation << 5 | rnd(4) << 3); gMission -3 once captured");
        println(w.getPrototypeString(false, false) + " / " + p.getPrototypeString(false, false));
    }

    void global(long at, String name, DataType t, String comment) throws Exception {
        Address a = toAddr(at);
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        setEOLComment(a, comment);
    }
}
