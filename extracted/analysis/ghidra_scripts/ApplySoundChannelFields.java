// SoundChannel (0x50 bytes, gSoundChannels[3] = PSG channels A, B, C): field comments checked against every user -
// StartChannelSound, SoundUpdateChannel (per 60 Hz tick), ParseSoundCommands (the FFxx opcodes), ChannelMidiNoteOff,
// MidiSend3, ClearSoundChannels.
//   midiNote / midiVelocity  bytes 0..2 are the MIDI message MidiSend3 sends: status, key, velocity. A note word with
//             bit 15 set is stored here with velocity 0x4000 (note on); at midiOffTime and in ChannelMidiNoteOff (SoundOff)
//             it is sent again with velocity 0 - a new note sends no note off for the previous one. ChannelMidiNoteOff
//             only acts while bit 15 is set and does not clear it
//   pitchSlide  FFFF s / FFFE: added to the tone period on every tick of a note except the one that starts the next
//   volStep / volStepPerNote / volStepCount / volStepPeriod  FFFD p d: every p ticks (Count counts down, reloads from
//             Period) volume += volStep, masked to 4 bits (wraps); volStep is reset to volStepPerNote at each note;
//             FFFC clears volStep only; FFC0 clears volStep but not volStepPerNote, so the step returns at the next note
//   noiseStep / noiseStepCount / noiseStepPeriod  FFFB p d / FFFA: the same for the noise period (register 6, & 0x1F)
//   loopCount / loopStart  FFF9 n: n = 0 marks loopStart; else the section from loopStart plays n + 1 times (the first
//             FFF9 sets loopCount = n and jumps back, later ones count down), then loopStart moves past the FFF9
//   dataPtr     next word of sound data; dataStart: the start (StartChannelSound; FFC0 restarts there)
//   volume      FFE0 v: written to register 8 + channel at each note; FFDE (hardware envelope) sets 16
//   midiOffTime FFF8 t: the MIDI note off goes out when ticksLeft reaches t
//   ticksLeft   ticks left in the current note; 0 = idle. StartChannelSound sets 1 so the next tick reads the data
//   unused[40]  only ever cleared (end of channel: all 40 words; ClearSoundChannels)
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;

public class ApplySoundChannelFields extends GhidraScript {
    static final String[][] FIELDS = {
        {"midiNote", "MIDI status << 8 | key (bytes 0-1 of the message MidiSend3 sends); bit 15 set = a MIDI note sounds; ChannelMidiNoteOff does not clear it"},
        {"midiVelocity", "high byte = MIDI velocity (byte 2 of the message): 0x4000 note on, 0 note off"},
        {"pitchSlide", "FFFF s / FFFE: added to the tone period every tick except the one that starts the next note"},
        {"volStep", "added to the volume (& 0xF, wraps) every volStepPeriod ticks; reset to volStepPerNote at each note; FFFC / FFC0 clear it"},
        {"volStepPerNote", "FFFD p d: d; not cleared by FFC0, so the volume step returns at the next note"},
        {"volStepCount", "counts down from volStepPeriod; at 0 the step is applied and it reloads"},
        {"volStepPeriod", "FFFD p d: p ticks between volume steps (0 = off)"},
        {"noiseStep", "added to the noise period (register 6, & 0x1F) every noiseStepPeriod ticks; FFFA / FFC0 clear it"},
        {"noiseStepCount", "counts down from noiseStepPeriod; at 0 the step is applied and it reloads"},
        {"noiseStepPeriod", "FFFB p d: p ticks between noise steps (0 = off)"},
        {"loopCount", "FFF9 n: repeats left; the section plays n + 1 times"},
        {"loopStart", "start of the FFF9 section (set by FFF9 0, after a finished loop, by StartChannelSound and FFC0)"},
        {"dataPtr", "next word of sound data"},
        {"dataStart", "start of the sound data (StartChannelSound); FFC0 restarts here"},
        {"volume", "FFE0 v: register 8 + channel value written at each note; FFDE (hardware envelope) sets 16"},
        {"midiOffTime", "FFF8 t: send the MIDI note off when ticksLeft reaches t"},
        {"ticksLeft", "ticks left in the current note; 0 = idle; StartChannelSound sets 1 so the next tick reads the data"},
        {"unused", "never used; only cleared (end of channel, ClearSoundChannels)"}};

    @Override public void run() throws Exception {
        Structure s = (Structure) currentProgram.getDataTypeManager().getDataType(new CategoryPath("/Pirates"), "SoundChannel");
        if (s == null || s.getLength() != 0x50) throw new Exception("SoundChannel (0x50 bytes) missing");
        java.util.Map<String, String> m = new java.util.HashMap<>();
        for (String[] f : FIELDS) m.put(f[0], f[1]);
        int n = 0;
        for (DataTypeComponent c : s.getDefinedComponents())
            if (m.containsKey(c.getFieldName())) { c.setComment(m.get(c.getFieldName())); n++; }
        if (n != FIELDS.length) throw new Exception("matched " + n + " of " + FIELDS.length + " fields");
        s.setDescription("PSG / MIDI sound channel (0x50 bytes; gSoundChannels[3] = A, B, C) - ApplySoundDriver.java / ApplySoundChannelFields.java");
        println("SoundChannel: " + n + " field comments");
    }
}
