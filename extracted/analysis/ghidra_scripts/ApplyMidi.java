// MIDI output driver (0x2E430..0x2E517): a 30-byte transmit ring fed by MidiSend3 and drained by the ACIA interrupt
// through the KBDVECS midisys vector. Received MIDI bytes are read and discarded.
//   MIDI ACIA (MC6850) at 0xFFFC04 (control/status) and 0xFFFC06 (data).
//     control 0x03 master reset; 0x95 = rx IRQ on, tx IRQ off, 8N1, /16 (31250 baud); 0xB5 = same with tx IRQ on.
//     status bit 0 RDRF, bit 1 TDRE, bit 7 IRQ.
//   The sound driver calls MidiSend3 (through the thunk at 0x2CB94) with A0 = a sound-channel record whose first
//   bytes it has set to a MIDI message: 0x2CF82 writes (status, note, 0x40) = note on, 0x2CDC2 clears byte 2 = note off.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;

public class ApplyMidi extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType u8 = ByteDataType.dataType, u8p = new PointerDataType(u8, 4, dtm);
        DataType codeP = new PointerDataType(VoidDataType.dataType, 4, dtm);
        DataType kv = dtm.getDataType(new CategoryPath("/Pirates"), "KBDVECS");
        if (kv == null) throw new Exception("KBDVECS missing: run ApplyKeyboardHandler.java first");

        // --- hardware
        Address io = toAddr(0xFFFFFC00L);
        MemoryBlock b = currentProgram.getMemory().getBlock(io);
        if (b == null) {
            b = currentProgram.getMemory().createUninitializedBlock("ACIA", io, 8, false);
            b.setRead(true); b.setWrite(true); b.setExecute(false);
            b.setComment("MC6850 keyboard and MIDI ACIAs (ApplyMidi.java)");
        }
        b.setVolatile(true);
        label(0xFFFFFC00L, "IKBD_AciaCtrl", "keyboard ACIA control/status");
        label(0xFFFFFC02L, "IKBD_AciaData", "keyboard ACIA data");
        label(0xFFFFFC04L, "MIDI_AciaCtrl", "MIDI ACIA control (write) / status (read: bit0 RDRF, bit1 TDRE, bit7 IRQ)");
        label(0xFFFFFC06L, "MIDI_AciaData", "MIDI ACIA data");

        // --- globals
        global(0x38188L, "gMidiKbdVecs", new PointerDataType(kv, 4, dtm), "Kbdvbase() result, for MidiRemove");
        global(0x3818CL, "gOldMidiSys", codeP, "original KBDVECS.midisys, restored by MidiRemove");
        global(0x38190L, "gMidiQueueHead", ShortDataType.dataType, "next byte to send (0..29), advanced by MidiSysHandler");
        global(0x38192L, "gMidiQueueTail", ShortDataType.dataType, "next free slot (0..29), advanced by MidiSend3");
        global(0x38194L, "gMidiQueue", new ArrayDataType(u8, 30, 1, dtm), "MIDI transmit ring (no overflow check)");
        for (long v : new long[]{0x38190L, 0x38192L})
            MutabilitySettingsDefinition.DEF.setChoice(getDataAt(toAddr(v)), MutabilitySettingsDefinition.VOLATILE);

        // --- functions
        Function h = func(0x2E430L, 0x2E479L, "MidiSysHandler",
            "KBDVECS.midisys handler (called by the TOS ACIA interrupt): returns if the MIDI ACIA has no IRQ.\n"
            + "Receive (TDRE clear): reads MIDI_AciaData and drops it. Transmit (TDRE set): sends gMidiQueue[head]\n"
            + "and advances head mod 30; if the ring is empty writes control 0x95, turning the TX interrupt off.");
        voidSig(h);
        Function s = func(0x2E47AL, -1, "MidiSend3",
            "Queues the 3 bytes at msg (A0) into gMidiQueue at gMidiQueueTail (mod 30, no overflow check) and\n"
            + "writes control 0xB5 to switch the TX interrupt on; MidiSysHandler then sends them. Saves all registers.");
        s.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED,
            new ParameterImpl("msg", u8p, currentProgram.getRegister("A0"), currentProgram));
        s.setReturn(VoidDataType.dataType, VariableStorage.VOID_STORAGE, SourceType.USER_DEFINED);
        s.setSignatureSource(SourceType.USER_DEFINED);
        Function r = func(0x2E4B0L, -1, "MidiAciaReset",
            "Supexec callback: MIDI ACIA master reset (0x03), then 0x95: 31250 baud 8N1, RX interrupt on, TX off.");
        voidSig(r);
        Function in = func(0x2E4BEL, -1, "MidiInstall",
            "Empties the ring (head = tail = 0), Supexec(MidiAciaReset), then gMidiKbdVecs = Kbdvbase(), saves\n"
            + "midisys in gOldMidiSys and installs MidiSysHandler. Called from the sound driver (0x2CC82).");
        voidSig(in);
        Function rm = func(0x2E4FAL, -1, "MidiRemove",
            "Supexec(MidiAciaReset) and restores gMidiKbdVecs->midisys = gOldMidiSys. Jumped to by the sound driver (0x2CD1A).");
        voidSig(rm);

        for (Function f : new Function[]{h, s, r, in, rm, getFunctionAt(toAddr(0x2CB94L))})
            println(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " body=" + f.getBody());
    }

    void voidSig(Function f) throws Exception {
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
    }

    Function func(long entry, long last, String name, String comment) throws Exception {
        Address a = toAddr(entry);
        Function f = getFunctionAt(a);
        if (f == null) {
            if (getInstructionAt(a) == null) disassemble(a);
            f = last > 0 ? currentProgram.getFunctionManager().createFunction(name, a, new AddressSet(a, toAddr(last)), SourceType.USER_DEFINED)
                         : createFunction(a, name);
        }
        f.setName(name, SourceType.USER_DEFINED);
        f.setComment(comment);
        return f;
    }

    void label(long at, String name, String comment) throws Exception {
        Address a = toAddr(at);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
        else createLabel(a, name, true, SourceType.USER_DEFINED);
        if (getDataAt(a) == null || !getDataAt(a).isDefined()) createData(a, ByteDataType.dataType);
        setEOLComment(a, comment);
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
