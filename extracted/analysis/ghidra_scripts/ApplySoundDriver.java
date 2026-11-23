// PSG/MIDI sound driver (0x2C9F4..0x2D25F): command dispatch, 3 channel sequencers on the ~60 Hz Timer A tick,
// sound-data interpreter, YM2149 register helpers and the per-command starters.
//   PlaySound(id) runs Supexec(gSoundStartTable[id]) (ApplyDigiSamples.java types the table):
//     0,1,2,5,6 digitised samples   3 shot misses   4 sword swing   7 parry   8 replay the last noise burst
//     9 StopAllSounds   10 SoundOff   11 SoundOn   12..21 three-channel tunes   22/23 volleys (defenders / pirates)
//   Channel record SoundChannel (0x50 bytes, 3 at gSoundChannels 0x38086). Sound data is a word stream:
//     a note is (ticks, note): note -1 = rest, bit 15 set = MIDI word (status << 8 | key) also played on the PSG via
//     gNotePeriods[key - 0x18] when gMusicOn, otherwise a raw 12-bit PSG period. A word 0 (where a note is expected)
//     or an unknown opcode > 0xF000 ends the channel. Opcodes (ParseSoundCommands), each followed by its words:
//       FFFF s       pitch slide s per tick        FFFE        slide off
//       FFFD p d     volume step d every p ticks   FFFC        volume step off
//       FFFB p d     noise period step d every p   FFFA        noise step off
//       FFF9 n       n = 0: loop start here; else repeat back to it n times
//       FFF8 t       MIDI note off when ticksLeft reaches t
//       FFE0 v       volume v                      FFDE p s    hardware envelope period p, shape s; volume 16
//       FFDF m       mute the channel, then mixer &= m rol channel (enable tone/noise)
//       FFC0         restart from the beginning    FFBF n      noise period n
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;
import ghidra.program.database.SpecExtension;

public class ApplySoundDriver extends GhidraScript {
    DataTypeManager dtm;
    DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType, u8 = ByteDataType.dataType;
    DataType chP, dataP;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        dataP = new PointerDataType(us, 4, dtm);
        // register-preserving prototypes for the assembler helpers (otherwise D0/D1/A0 look clobbered by every call)
        proto("__saveall", "");
        proto("__killA3", "A3");
        proto("__killD1A3", "D1 A3");
        proto("__killD012A3", "D0 D1 D2 A3");
        proto("__killD012A2A3", "D0 D1 D2 A2 A3");   // ParseSoundCommands: A2 is its result

        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "SoundChannel", 0, dtm);
        s.setPackingEnabled(false);
        s.add(us, 2, "midiNote", "status << 8 | key; bit 15 set while a MIDI note sounds (first 3 bytes = MIDI message)");
        s.add(us, 2, "midiVelocity", "velocity << 8: 0x4000 note on, 0 note off");
        s.add(sh, 2, "pitchSlide", "added to the tone period every tick (FFFF / FFFE)");
        s.add(sh, 2, "volStep", "added to the volume every volStepPeriod ticks");
        s.add(sh, 2, "volStepPerNote", "volStep is reset to this at each note (FFFD)");
        s.add(sh, 2, "volStepCount", null);
        s.add(sh, 2, "volStepPeriod", null);
        s.add(sh, 2, "noiseStep", "added to the noise period (reg 6) every noiseStepPeriod ticks (FFFB / FFFA)");
        s.add(sh, 2, "noiseStepCount", null);
        s.add(sh, 2, "noiseStepPeriod", null);
        s.add(sh, 2, "loopCount", "FFF9 repeats left");
        s.add(dataP, 4, "loopStart", null);
        s.add(dataP, 4, "dataPtr", "next word of sound data");
        s.add(dataP, 4, "dataStart", "for FFC0 restart");
        s.add(sh, 2, "volume", "volume register value at each note (FFE0; 16 = hardware envelope)");
        s.add(sh, 2, "midiOffTime", "send the MIDI note off when ticksLeft == this (FFF8)");
        s.add(sh, 2, "ticksLeft", "ticks left in the current note; 0 = channel idle");
        s.add(new ArrayDataType(u8, 0x28, 1, dtm), 0x28, "unused", null);
        s.setDescription("Sound driver channel record (ApplySoundDriver.java)");
        DataType ch = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        chP = new PointerDataType(ch, 4, dtm);
        DataType voidP = new PointerDataType(VoidDataType.dataType, 4, dtm);

        // --- globals
        global(0x38080L, "gSelectedSound", sh, "sound id chosen by SelectSound, played by PlaySelectedSound");
        global(0x38083L, "gSavedVolumes", new ArrayDataType(u8, 3, 1, dtm), "PSG volumes 8..10 saved by SoundOff, restored by SoundOn");
        global(0x38086L, "gSoundChannels", new ArrayDataType(ch, 3, 0x50, dtm), "channels 0..2 = PSG A..C");
        global(0x38176L, "gSavedConterm", u8, "conterm (0x484) saved by SoundSaveConterm");
        global(0x38178L, "gSoundOldTimerA", voidP, "Timer A vector before SoundInstallTimerA");
        global(0x321BCL, "gMusicOn", sh, "-1: tune notes also play on the PSG; 0: MIDI only. Alt+M toggles it");
        global(0x321BEL, "gSoundInstalled", sh, "-1 after SoundInit, 0 after SoundShutdown");
        global(0x321C0L, "gNotePeriods", new ArrayDataType(us, 96, 2, dtm),
            "PSG tone period for MIDI keys 0x18..0x77 (C1..B8): 125000 / f, truncated; only user SoundUpdateChannel");
        global(0x32280L, "gNotePeriodsTail", new ArrayDataType(us, 24, 2, dtm),
            "unreferenced: not a continuation of the scale (restarts at the entry-84 value 0x1D)");
        // sound data records (word streams, variable length)
        label(0x2D264L, "gSndSwing", "sound 4, channel 0");
        label(0x2D27CL, "gSndShotMiss", "sound 3, first free channel");
        label(0x2D294L, "gSndParry", "sound 7, channel 1");
        label(0x2D2ACL, "gSndNoiseBurst", "3 records of 0x12 bytes: 0x2D2AC ch0, 0x2D2BE ch1, 0x2D2D0 ch2; "
            + "StartNoiseBurst patches the FFE0 volume (+2) and the note ticks (+0xA)");
        label(0x2D2E2L, "gSndVolleyDefenders", "sound 22, channel 2");
        label(0x2D2FAL, "gSndVolleyPirates", "sound 23, channel 2");
        // hardware / TOS
        label(0xFFFFFA07L, "MFP_IERA", "interrupt enable A (bit 5 Timer A)");
        label(0xFFFFFA13L, "MFP_IMRA", "interrupt mask A (bit 5 Timer A)");
        label(0x484L, "conterm", "TOS: bit0 key click, bit1 key repeat, bit2 bell");

        // --- register helpers
        regSigC("__killA3", 0x2CAD0L, "YMWriteReg", null, null, "Writes D1 to YM2149 register D0 (IPL 7 around it). Clobbers A3.",
            p("reg", sh, "D0w"), p("value", sh, "D1w"));
        regSigC("__killD1A3", 0x2CAE4L, "YMReadReg", u8, "D1b", "Returns YM2149 register D0 in D1.b (upper D1 unchanged). Clobbers A3.",
            p("reg", sh, "D0w"));
        regSigC("__killD012A3", 0x2CB26L, "YMWriteReg16", null, null, "Writes value to registers reg (low byte) and reg+1 (high byte); D0 ends as reg+1.",
            p("reg", sh, "D0w"), p("value", us, "D1w"));
        regSigC("__killD012A3", 0x2CB10L, "YMReadReg16", us, "D1w", "Reads registers reg (low) and reg+1 (high) as one word; D0 ends as reg+1.",
            p("reg", sh, "D0w"));
        regSigC("__killD012A3", 0x2CAB8L, "YMMixerSetBits", null, null, "Mixer (reg 7) |= bits: turns tone/noise off.", p("bits", sh, "D2w"));
        regSigC("__killD012A3", 0x2CAC6L, "YMMixerClearBits", null, null, "Mixer (reg 7) &= mask: turns tone/noise on.", p("mask", sh, "D2w"));
        regSigC("__killD012A3", 0x2CE58L, "SoundChannelMixerOff", null, null, "Mixer |= 9 rol channel: tone and noise of that channel off.",
            p("channel", sh, "D3w"));

        // --- channel control
        voidFn(0x2CAF6L, "ClearSoundChannels", "Zeroes 0x38082..0x38175: gSavedVolumes and the 3 gSoundChannels.");
        voidFn(0x2CA9EL, "ResetSoundChip", "ClearSoundChannels, zeroes YM registers 13..0 except the mixer, then falls into\n"
            + "YMMixerSetBits(0x3F): all tone and noise off.");
        voidFn(0x2CB70L, "AllChannelsMidiNoteOff", "ChannelMidiNoteOff for channels 0, 1, 2 (the last one by falling through).");
        regSigC("__saveall", 0x2CB8AL, "ChannelMidiNoteOff", null, null, "If ch->midiNote has bit 15 set: velocity 0 and MidiSend3(ch) (falls into the thunk).",
            p("ch", chP, "A0"));
        voidFn(0x2CB32L, "SoundOff", "Sound command 10. Unless already off: patches 0x2CD80 to rts (the channel update stops),\n"
            + "saves PSG volumes 8..10 in gSavedVolumes and zeroes them, then falls into AllChannelsMidiNoteOff.");
        voidFn(0x2CB9CL, "SoundOn", "Sound command 11. Unless already on: patches 0x2CD80 back to nop and restores the volumes.");
        Function so = getFunctionAt(toAddr(0x2CB9CL));

        // --- dispatcher and setup
        stackSig(0x2CBD2L, "PlaySound", null, "Sound driver entry: ids above 0x17 are ignored; otherwise Supexec(gSoundStartTable[id])\n"
            + "with D1-D3/A0-A3 saved. See ApplySoundDriver.java for the id list.", "id", sh);
        stackSig(0x2C9F4L, "SelectSound", null, null, "group", sh, "index", sh);
        stackSig(0x2CA32L, "PlaySelectedSound", null, null, "group", sh, "index", sh);
        regSig(0x2CA60L, "IsSoundPlaying", sh, "D0w", "ORs the ticksLeft of the 3 channels: non-zero while any channel plays.");
        voidFn(0x2CC5AL, "SoundInit", "Once (gSoundInstalled): Supexec(SoundSaveConterm), ClearSoundChannels, MidiInstall,\n"
            + "PlaySound(9), Supexec(SoundInstallTimerA).");
        voidFn(0x2CCA2L, "SoundInstallTimerA", "Supexec callback: IPL 7; saves vector 0x134 in gSoundOldTimerA, installs\n"
            + "SoundTimerAInterrupt, enables and unmasks Timer A, TADR 0xCC, TACR 7 (/200: 2457600/200/204 = 60.2 Hz); IPL 3.");
        voidFn(0x2CCDEL, "SoundShutdown", "If installed: PlaySound(9), Supexec(SoundRemoveTimerA), Supexec(SoundRestoreConterm),\n"
            + "then jumps to MidiRemove.");
        voidFn(0x2CD20L, "SoundRemoveTimerA", "Supexec callback: restores vector 0x134, disables and masks Timer A.");
        voidFn(0x2CD58L, "SoundSaveConterm", "Supexec callback: saves conterm in gSavedConterm, then key click off, key repeat off,\n"
            + "bell on.");
        voidFn(0x2CD74L, "SoundRestoreConterm", "Supexec callback: conterm = gSavedConterm.");
        voidFn(0x2CD42L, "SoundTimerAInterrupt", "Timer A interrupt: saves all registers, SoundUpdateChannels, clears the in-service bit, rte.");
        voidFn(0x2CD7EL, "SoundUpdateChannels", "Two patchable words: 0x2CD7E (rts while a sound is being started) and 0x2CD80\n"
            + "(rts while the sound is off). Then SoundUpdateChannel for channels 0, 1 and 2 (falls through for 2).");
        regSig(0x2CDA2L, "SoundUpdateChannel", null, null,
            "One tick of a channel: if ticksLeft: --ticksLeft. At 0 the next note is read (ParseSoundCommands first; a 0 or\n"
            + "an unknown opcode mutes the channel, volume 0 and clears the record). ticksLeft == midiOffTime: MIDI note off.\n"
            + "Then pitch slide, noise step and volume step.",
            p("ch", chP, "A0"), p("channel", sh, "D3w"));
        regSigC("__killD012A2A3", 0x2CFDAL, "ParseSoundCommands", dataP, "A2", "Executes the FFxx opcodes at data (list in ApplySoundDriver.java)\n"
            + "and returns the position of the first non-opcode word (or of an unknown opcode).",
            p("ch", chP, "A0"), p("data", dataP, "A2"), p("channel", sh, "D3w"));

        // --- starters
        regSigC("__saveall", 0x2CF3AL, "StartChannelSound", null, null, "dataStart = loopStart = dataPtr = data, ticksLeft = 1 (starts next tick).",
            p("ch", chP, "A0"), p("data", dataP, "A2"));
        regSig(0x2CF00L, "StartSoundOnChannel0", null, null, "StartChannelSound(&gSoundChannels[0], data) with 0x2CD7E patched to rts\n"
            + "around it (shared tail at 0x2CF20).", p("data", dataP, "A2"));
        regSig(0x2CF0CL, "StartSoundOnChannel1", null, null, "As StartSoundOnChannel0 for channel 1.", p("data", dataP, "A2"));
        regSig(0x2CF18L, "StartSoundOnChannel2", null, null, "As StartSoundOnChannel0 for channel 2; holds the shared tail.", p("data", dataP, "A2"));
        regSig(0x2CE62L, "StartSoundOnFreeChannel", null, null, "Starts data on the first idle channel (0, 1, 2); does nothing if all play.",
            p("data", dataP, "A2"));
        // split the noise-burst code: 0x2CEE6 is also sound command 8
        Function nb = getFunctionAt(toAddr(0x2CE9CL));
        nb.setBody(new AddressSet(toAddr(0x2CE9CL), toAddr(0x2CEE5L)));
        regSig(0x2CE9CL, "StartNoiseBurst", null, null, "level 0..255: ticks = max(5, level >> 3) and the three FFE0 volumes =\n"
            + "gDigiVolumeTable[level] (the sample volume table), patched into gSndNoiseBurst; falls into ReplayNoiseBurst.",
            p("level", UnsignedLongDataType.dataType, "D0"));
        createFn(0x2CEE6L, 0x2CEFFL);
        voidFn(0x2CEE6L, "ReplayNoiseBurst", "Sound command 8: starts the three gSndNoiseBurst records on channels 2, 1, 0.");
        stackSig(0x2CE88L, "PlayNoiseBurst", null, "StartNoiseBurst(level) with D1-D3/A0-A3 saved (not via Supexec). Used by MapVoyageEngine.",
            "level", us);

        String[][] cmds = {
            {"2D110", "PlayTune12"}, {"2D12E", "PlayTune13"}, {"2D14C", "PlayTune14"}, {"2D160", "PlayTune15"},
            {"2D17E", "PlayTune16"}, {"2D19C", "PlayTune17"}, {"2D1BA", "PlayTune18"}, {"2D1D8", "PlayTune19"},
            {"2D1F6", "PlayTune20"}, {"2D214", "PlayTune21"},
            {"2D232", "PlayShotMissSound"}, {"2D23C", "PlayParrySound"}, {"2D246", "PlaySwingSound"},
            {"2D250", "PlayVolleyDefendersSound"}, {"2D25A", "PlayVolleyPiratesSound"}};
        String[] what = {"sound 12: tune on channels 0-2 (two channels for 14)", "sound 13", "sound 14 (channels 0 and 1)", "sound 15",
            "sound 16", "sound 17", "sound 18", "sound 19", "sound 20", "sound 21",
            "sound 3: gSndShotMiss on a free channel", "sound 7: gSndParry on channel 1", "sound 4: gSndSwing on channel 0",
            "sound 22: gSndVolleyDefenders on channel 2", "sound 23: gSndVolleyPirates on channel 2"};
        for (int i = 0; i < cmds.length; i++) {
            long a = Long.parseLong(cmds[i][0], 16);
            createFn(a, -1);
            voidFn(a, cmds[i][1], "Supexec'd by PlaySound: " + what[i] + ".");
            if (i < 10) {   // label the tune data
                Instruction ins = getInstructionAt(toAddr(a));
                int part = 0;
                while (ins != null && part < 3) {
                    if (ins.getMnemonicString().equalsIgnoreCase("lea")) {
                        for (Reference r : ins.getReferencesFrom())
                            if (r.getToAddress().getOffset() >= 0x2D300L && r.getToAddress().getOffset() < 0x2E430L)
                                label(r.getToAddress().getOffset(), "gTune" + (12 + i) + "_ch" + part, "sound " + (12 + i) + " data, channel " + part);
                        part++;
                    }
                    if (ins.getFlowType().isJump() || ins.getFlowType().isTerminal()) break;
                    ins = ins.getNext();
                }
            }
        }

        // MidiSend3 (ApplyMidi.java) saves all registers too
        Function ms = getFunctionAt(toAddr(0x2E47AL));
        ms.setCallingConvention("__saveall");
        label(0x2CD80L, "SoundOffSwitch", "nop / rts: patched by SoundOff, SoundOn, StopAllSounds");

        for (Function f : currentProgram.getFunctionManager().getFunctions(new AddressSet(toAddr(0x2C9F4L), toAddr(0x2D25FL)), true))
            println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    Parameter p(String n, DataType t, String reg) throws Exception {
        return new ParameterImpl(n, t, currentProgram.getRegister(reg), currentProgram);
    }

    Function createFn(long entry, long last) throws Exception {
        Address a = toAddr(entry);
        Function f = getFunctionAt(a);
        if (f != null) return f;
        if (getInstructionAt(a) == null) disassemble(a);
        f = last > 0 ? currentProgram.getFunctionManager().createFunction(null, a, new AddressSet(a, toAddr(last)), SourceType.USER_DEFINED)
                     : createFunction(a, null);
        if (f == null) throw new Exception("cannot create function at " + a);
        return f;
    }

    Function named(long entry, String name, String comment) throws Exception {
        Function f = createFn(entry, -1);
        f.setName(name, SourceType.USER_DEFINED);
        if (comment != null) f.setComment(comment);
        return f;
    }

    void voidFn(long entry, String name, String comment) throws Exception {
        Function f = named(entry, name, comment);
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
    }

    void stackSig(long entry, String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = named(entry, name, comment);
        Parameter[] params = new Parameter[ps.length / 2];
        for (int i = 0; i < params.length; i++) params[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret == null ? VoidDataType.dataType : ret, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED, params);
    }

    void regSig(long entry, String name, DataType ret, String retReg, String comment, Parameter... ps) throws Exception {
        regSigC("__stdcall", entry, name, ret, retReg, comment, ps);
    }

    void regSigC(String conv, long entry, String name, DataType ret, String retReg, String comment, Parameter... ps) throws Exception {
        Function f = named(entry, name, comment);
        ReturnParameterImpl rp = ret == null ? new ReturnParameterImpl(VoidDataType.dataType, VariableStorage.VOID_STORAGE, currentProgram)
            : new ReturnParameterImpl(ret, new VariableStorage(currentProgram, currentProgram.getRegister(retReg)), currentProgram);
        f.updateFunction(conv, rp, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, ps);
    }

    static final String[] ALL = {"D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7", "A0", "A1", "A2", "A3", "A4", "A5", "A6", "SP"};

    void proto(String name, String killed) throws Exception {
        java.util.Set<String> k = new java.util.HashSet<>(java.util.Arrays.asList(killed.trim().isEmpty() ? new String[0] : killed.trim().split(" ")));
        StringBuilder x = new StringBuilder("<prototype name=\"" + name + "\" extrapop=\"4\" stackshift=\"4\">\n"
            + "  <input><pentry minsize=\"1\" maxsize=\"500\" align=\"2\"><addr offset=\"4\" space=\"stack\"/></pentry></input>\n"
            + "  <output><pentry minsize=\"1\" maxsize=\"4\"><register name=\"D0\"/></pentry></output>\n  <unaffected>\n");
        for (String r : ALL) if (!k.contains(r)) x.append("    <register name=\"" + r + "\"/>\n");
        x.append("  </unaffected>\n");
        if (!k.isEmpty()) {
            x.append("  <killedbycall>\n");
            for (String r : k) x.append("    <register name=\"" + r + "\"/>\n");
            x.append("  </killedbycall>\n");
        }
        x.append("</prototype>\n");
        new SpecExtension(currentProgram).addReplaceCompilerSpecExtension(x.toString(), monitor);
    }

    void label(long at, String name, String comment) throws Exception {
        Address a = toAddr(at);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        if (at >= 0xFF000000L && (getDataAt(a) == null || !getDataAt(a).isDefined())) createData(a, ByteDataType.dataType);
        setEOLComment(a, comment);
    }

    void global(long at, String name, DataType t, String comment) throws Exception {
        Address a = toAddr(at);
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        label(at, name, comment);
    }
}
