// gDigiVolumeTable (0x322B0, byte[256][3]) and its two users:
//   DigiSampleInterrupt (0x2E518): each sample byte b -> PSG volume registers 8, 9, 10 = table[b][0..2] (0x2E542..0x2E570).
//   StartNoiseBurst (0x2CE9C): level -> the FFE0 volumes of the three gSndNoiseBurst records (0x2CEC4..0x2CEE0).
// The table is ordered loudest first: entry 0 = E D C, entry 255 = 0 0 0 (all values 0..15). The three channel volumes
// add up to one output level (the PSG mixes its channels), giving finer steps than one 4-bit register. For samples
// the order only flips the waveform's polarity; for the noise burst a low level is loud.
//   MapVoyageEngine calls PlayNoiseBurst(VoyageState.noiseLevel) every frame: target unk12 >> 2 (clamped 0..0xFC),
//   moved at most 6 per frame towards it; when the engine exits it rises towards 0xF8 (silence). Initial 0xFC.
//   StartNoiseBurst ticks = max(5, level >> 3), so quieter bursts last longer (up to 31 ticks at 60 Hz).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;

public class ApplyDigiVolumeTable extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        Address t = toAddr(0x322B0L);
        setEOLComment(t, "sample byte / noise level -> PSG volumes 8, 9, 10; entry 0 loudest (E D C), 255 silent (0 0 0)");
        setPlateComment(t, "gDigiVolumeTable[256][3]: 8-bit level -> three PSG channel volumes whose sum is the output level.\n"
            + "Ordered loudest first. Users: DigiSampleInterrupt (sample bytes), StartNoiseBurst (sea-noise level).");
        setPreComment(toAddr(0x2E53CL), "D0 = b * 3: &gDigiVolumeTable[b]; the three bytes go to PSG registers 8, 9, 10");
        setPreComment(toAddr(0x2CEBEL), "D0 = level * 3: gDigiVolumeTable[level] -> FFE0 volumes of the 3 gSndNoiseBurst records");

        Function nb = getFunctionAt(toAddr(0x2CE9CL));
        nb.setComment("level 0 (loud) .. 255 (silent): ticks = max(5, level >> 3) (quieter bursts last longer) and the three\n"
            + "FFE0 volumes = gDigiVolumeTable[level], patched into gSndNoiseBurst; falls into ReplayNoiseBurst\n"
            + "(noise period 0x1F on channels 2, 1, 0).");
        Function pnb = getFunctionAt(toAddr(0x2CE88L));
        pnb.setComment("StartNoiseBurst(level) with D1-D3/A0-A3 saved (not via Supexec). MapVoyageEngine calls it every frame\n"
            + "with VoyageState.noiseLevel: the sea noise while sailing (0 loud .. 0xFC silent).");

        // VoyageState +0x5A
        Structure vs = (Structure) dtm.getDataType(new CategoryPath("/Pirates"), "VoyageState");
        DataTypeComponent c = vs.getComponentAt(0x5A);
        if (c == null || c.getFieldName() == null || c.getFieldName().equals("noiseLevel") || c.getDataType() == DataType.DEFAULT) {
            vs.replaceAtOffset(0x5A, ShortDataType.dataType, 2, "noiseLevel",
                "sea-noise level for PlayNoiseBurst, 0 loud .. 0xFC silent (ApplyDigiVolumeTable.java)");
        } else throw new Exception("VoyageState +0x5A already used: " + c.getFieldName());
        println("ok " + vs.getComponentAt(0x5A).getFieldName() + " len=" + vs.getLength());
    }
}
