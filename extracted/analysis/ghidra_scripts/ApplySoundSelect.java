// Tune selection: SelectSound(group, index) picks a tune id from gTuneSelectTable (0x37BB6), PlaySelectedSound plays it,
// StopCurrentSound stops it. The table is 16 bytes, nominally 4 groups x 4, read as [(group - 1) * 4 + index]:
//   entry  0..3   group 1: 12 12 12 12   title picture (1,0), PiratePointsAndJob screen (1,0)
//   entry  4..7   group 2: 13 16 18 19   random good news: group 2 is called with Random() & 7 (DividePlunder,
//   entry  8..11  group 3: 14 18 20 21     SackTown, CaptureShip), so it reaches into group 3 as well; RunIntroScript
//                                          uses (2,1) and (2,2). Group 3 itself: SearchForTreasure (3, gLostRelative)
//   entry 12..15  group 4: 15 17 15 17   Promote (4,1), GovernorsDaughter wedding (4, Random() & 1), resource
//                                          preloading in trampoline_to_diskcheck (4,1) while nothing plays
//   No range check: index 0..7 with group 2 is the largest use (entry 11).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplySoundSelect extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        Address t = toAddr(0x37BB6L);
        DataType arr = new ArrayDataType(ByteDataType.dataType, 16, 1, dtm);
        currentProgram.getListing().clearCodeUnits(t, t.add(15), false);
        createData(t, arr);
        Symbol s = getSymbolAt(t);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName("gTuneSelectTable", SourceType.USER_DEFINED);
        else createLabel(t, "gTuneSelectTable", true, SourceType.USER_DEFINED);
        setEOLComment(t, "tune ids (PlaySound 12..21) by [(group - 1) * 4 + index]: "
            + "g1 12 12 12 12, g2 13 16 18 19, g3 14 18 20 21, g4 15 17 15 17");
        setPlateComment(t, "gTuneSelectTable: 4 groups x 4 tune ids for SelectSound (ApplySoundSelect.java).\n"
            + "Group 2 is called with index 0..7 (Random() & 7), so it also picks from group 3.");

        Function stop = getFunctionAt(toAddr(0x2C9D8L));
        stop.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        stop.setComment("If a tune was ever selected (gSelectedSound != 0; it is never cleared) sends PlaySound(9),\n"
            + "which stops all sounds, samples included.");

        Function sel = getFunctionAt(toAddr(0x2C9F4L));
        sel.setComment("StopCurrentSound if gSelectedSound != 0, then gSelectedSound = gTuneSelectTable[(group - 1) * 4 + index]\n"
            + "(no range check). Groups: 1 title / pirate points, 2 random good news (index 0..7, reaching into group 3),\n"
            + "3 lost-relative news (index gLostRelative), 4 promotion, wedding, loading. Does not play: see PlaySelectedSound.");
        Function play = getFunctionAt(toAddr(0x2CA32L));
        play.setComment("If group != -1: SelectSound(group, index). Then PlaySound(gSelectedSound).\n"
            + "PlaySelectedSound(-1, -1) plays the tune chosen earlier by SelectSound.");

        for (Function f : new Function[]{stop, sel, play}) println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
