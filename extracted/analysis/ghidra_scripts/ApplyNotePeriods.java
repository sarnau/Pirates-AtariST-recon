// gNotePeriods (0x321C0) and its only user, SoundUpdateChannel (0x2CDA2, note path at 0x2CF96..0x2CFAE):
//   for a MIDI note word (bit 15 set) with gMusicOn != 0 the PSG period is gNotePeriods[key - 0x18] & 0xFFF.
//   Entries 0..95 = keys 0x18..0x77 (C1..B8) = 125000 / f (YM2149 clock 2 MHz / 16), truncated (often 1 below the
//   rounded value; key 0x18 = 0xEEE = 32.70 Hz). The 24 words after them (0x32280..0x322AF) restart at entry 84's
//   value and are never referenced. No range check: a key below 0x18 would read gMusicOn/gSoundInstalled or earlier.
//   The tune data uses only status 0x90 (note on, MIDI channel 1) and keys 0x24..0x65 (C2..F5).
// Same typing as in ApplySoundDriver.java (kept in step); this script only re-applies it and the comment.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyNotePeriods extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType us = UnsignedShortDataType.dataType;
        global(0x321C0L, "gNotePeriods", new ArrayDataType(us, 96, 2, dtm),
            "PSG tone period for MIDI keys 0x18..0x77 (C1..B8): 125000 / f, truncated; only user SoundUpdateChannel");
        global(0x32280L, "gNotePeriodsTail", new ArrayDataType(us, 24, 2, dtm),
            "unreferenced: not a continuation of the scale (restarts at the entry-84 value 0x1D)");
        setPlateComment(toAddr(0x321C0L), "gNotePeriods[key - 0x18]: equal-temperament YM2149 periods, C1 (0xEEE) .. B8 (0xF).\n"
            + "Tunes use keys 0x24..0x65 only. No range check in SoundUpdateChannel.");
        setPreComment(toAddr(0x2CF96L), "MIDI note: sent above; if gMusicOn the PSG plays it too, period gNotePeriods[key - 0x18]\n"
            + "(no range check), else the PSG channel rests (volume 0).");
        println("ok");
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
