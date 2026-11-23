// Digitised-sample player (0x2E518..0x2E685): the five sample starters PlaySound reaches through its Supexec table,
// the shared start code, the Timer A setup and the interrupt, plus their globals and the sample data.
//   PlaySound(id) (0x2CBD2) calls Supexec(table[id]) with table at 0x2CBFA; ids 0, 1, 2, 5 and 6 are samples:
//     id 0 0x2E5CC  cannon sample at 7314 Hz  (enemy broadside, sea battle)
//     id 1 0x2E5C0  cannon sample at 9600 Hz  (player broadside, sea battle; title picture)
//     id 2 0x2E5AE  ship hit: 0x9EF-byte crash, then the cannon sample, 9600 Hz (a broadside hits, either side)
//     id 5 0x2E5FC  9035 Hz   (melee: the player's blow lands)
//     id 6 0x2E5E4  15360 Hz  (melee: the opponent's blow lands)
//   Each starter stores the Timer A setting (high byte TACR prescaler, low byte TADR count; MFP clock 2.4576 MHz) and
//   start/end pointers in A0/A1, then joins PlayDigiSample. The end pointer is the last byte played (inclusive).
//   Samples are 8-bit indices into gDigiVolumeTable: 256 x 3 bytes = PSG volume registers 8, 9, 10 (channels A-C).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;
import ghidra.program.model.mem.*;

public class ApplyDigiSamples extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType u8 = ByteDataType.dataType, u8p = new PointerDataType(u8, 4, dtm);
        DataType codeP = new PointerDataType(VoidDataType.dataType, 4, dtm);

        // --- hardware: small volatile blocks so register writes are kept and named
        ioBlock("PSG", 0xFFFF8800L, 0x100, "YM2149 sound chip (ApplyDigiSamples.java)");
        ioBlock("MFP", 0xFFFFFA00L, 0x40, "MC68901 MFP (ApplyDigiSamples.java)");
        label(0xFFFF8800L, "PSG_RegSelect", "write: register number; read: register data");
        label(0xFFFF8802L, "PSG_RegWrite", "data for the selected register");
        label(0xFFFF8804L, "PSG_RegSelect2", "mirror of PSG_RegSelect (movep writes every other byte)");
        label(0xFFFF8806L, "PSG_RegWrite2", "mirror of PSG_RegWrite");
        label(0xFFFFFA0FL, "MFP_ISRA", "interrupt in-service A (bit 5 Timer A)");
        label(0xFFFFFA19L, "MFP_TACR", "Timer A control (prescaler: 1 = /4, 7 = /200, 0 stop)");
        label(0xFFFFFA1FL, "MFP_TADR", "Timer A data (count)");

        // --- globals
        global(0x3817CL, "gDigiOldTimerA", codeP, "Timer A vector (0x134) saved by StartDigiTimerA, restored when the sample ends");
        global(0x38180L, "gDigiPtr", u8p, "next sample byte; PlayDigiSample sets it to gDigiEnd to cut a playing sample short");
        global(0x38184L, "gDigiEnd", u8p, "last sample byte (inclusive)");
        global(0x381B2L, "gDigiTimerA", UnsignedShortDataType.dataType,
            "Timer A setting for the sample: high byte TACR (1 = /4), low byte TADR; rate = 2457600 / 4 / TADR");
        global(0x381B4L, "gSamplePlaying", BooleanDataType.dataType, "0xFF while a digitised sample plays");
        ArrayDataType triple = new ArrayDataType(u8, 3, 1, dtm);
        global(0x322B0L, "gDigiVolumeTable", new ArrayDataType(triple, 256, 3, dtm),
            "sample byte -> PSG volumes for registers 8, 9, 10 (channels A, B, C)");
        global(0x325B0L, "gSampleBlowPlayer", new ArrayDataType(u8, 0x32F77 - 0x325B0, 1, dtm), "sound 5, 0x325B0..0x32F76");
        global(0x32F78L, "gSampleBlowOpponent", new ArrayDataType(u8, 0x33835 - 0x32F78, 1, dtm), "sound 6, 0x32F78..0x33834");
        global(0x33836L, "gSampleShipHit", new ArrayDataType(u8, 0x34225 - 0x33836, 1, dtm),
            "sound 2 plays 0x33836..0x363C9: this crash, then straight on into gSampleCannon");
        global(0x34225L, "gSampleCannon", new ArrayDataType(u8, 0x363CA - 0x34225, 1, dtm), "sounds 0 and 1, 0x34225..0x363C9");
        for (long v : new long[]{0x38180L, 0x38184L, 0x381B4L})   // shared with the interrupt
            MutabilitySettingsDefinition.DEF.setChoice(getDataAt(toAddr(v)), MutabilitySettingsDefinition.VOLATILE);
        // the PlaySound Supexec table
        global(0x2CBFAL, "gSoundStartTable", new ArrayDataType(codeP, 24, 4, dtm),
            "PlaySound(id): Supexec(gSoundStartTable[id]) for id 0..0x17");

        // --- functions
        Function play = func(0x2E610L, 0x2E645L, "PlayDigiSample",
            "Starts a digitised sample: A0 first byte, A1 last byte (inclusive), Timer A setting in gDigiTimerA.\n"
            + "Runs in supervisor mode (called from the Supexec'd starters). If a sample is already playing it sets\n"
            + "gDigiPtr = gDigiEnd and waits until the interrupt has stopped it. Then gSamplePlaying = 0xFF, gDigiPtr/gDigiEnd\n"
            + "= A0/A1, and Supexec(StartDigiTimerA) (already in supervisor mode: XBIOS just calls it).");
        Parameter ps = new ParameterImpl("start", u8p, currentProgram.getRegister("A0"), currentProgram);
        Parameter pe = new ParameterImpl("end", u8p, currentProgram.getRegister("A1"), currentProgram);
        play.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, ps, pe);

        starter(0x2E5CCL, 0x2E5E3L, "PlayCannonSampleLow", 0, 0x154, "gSampleCannon at 7314 Hz (TADR 84): the enemy's broadside");
        starter(0x2E5C0L, 0x2E5CBL, "PlayCannonSample", 1, 0x140,
            "gSampleCannon at 9600 Hz (TADR 64): the player's broadside; also played by ShowTitlePicture.\n"
            + "Jumps into PlayCannonSampleLow's lea A0/A1 tail");
        starter(0x2E5AEL, 0x2E5BFL, "PlayShipHitSample", 2, 0x140,
            "gSampleShipHit + gSampleCannon (0x33836..0x363C9) at 9600 Hz: a broadside hits (either ship).\n"
            + "Jumps into PlayCannonSampleLow's lea A1 tail");
        starter(0x2E5FCL, 0x2E60FL, "PlayBlowPlayerSample", 5, 0x144, "gSampleBlowPlayer at 9035 Hz (TADR 68): melee, the player's blow lands. Falls through into PlayDigiSample");
        starter(0x2E5E4L, 0x2E5FBL, "PlayBlowOpponentSample", 6, 0x128, "gSampleBlowOpponent at 15360 Hz (TADR 40): melee, the opponent's blow lands");

        Function st = func(0x2E646L, 0x2E685L, "StartDigiTimerA",
            "Supexec callback: with interrupts off saves the Timer A vector (0x134) in gDigiOldTimerA and installs\n"
            + "DigiSampleInterrupt, stops Timer A (TACR 0), clears its in-service bit, loads TADR/TACR from gDigiTimerA, and\n"
            + "calls StopAllSounds so the PSG volume registers are free for the sample.");
        voidSig(st);
        Function stop = func(0x2CA80L, -1, "StopAllSounds",
            "Patches the sound interrupt switch at 0x2CD80 to rts (off), stops all three sound channels (0x2CB70) and\n"
            + "zeroes the PSG registers except the mixer (0x2CA9E), then patches it back to nop (on).");
        voidSig(stop);
        Function irq = getFunctionAt(toAddr(0x2E518L));
        voidSig(irq);
        irq.setComment("MFP Timer A interrupt (vector 0x134) while a sample plays: if gDigiPtr <= gDigiEnd, takes the next\n"
            + "byte and writes its gDigiVolumeTable triple to PSG registers 8, 9, 10 (movep to 0xFF8800, IPL 7 around it).\n"
            + "Past the end: restores gDigiOldTimerA, stops Timer A, reloads TADR 0xCC / TACR 7 (/200: the ~60 Hz sound\n"
            + "driver tick), clears gSamplePlaying. Always clears the Timer A in-service bit and returns with rte.");

        setPreComment(toAddr(0x2E566L), "movep.l d1,(0,a1): 0xFF8800 = 8, 0xFF8802 = vol A, 0xFF8804 = 9, 0xFF8806 = vol B;\n"
            + "then movep.w: 0xFF8800 = 10, 0xFF8802 = vol C (0xFF8804/6 mirror the select/write registers).");
        println("done");
        for (long a : new long[]{0x2E5AEL, 0x2E5C0L, 0x2E5CCL, 0x2E5E4L, 0x2E5FCL, 0x2E610L, 0x2E646L, 0x2CA80L, 0x2E518L}) {
            Function f = getFunctionAt(toAddr(a));
            println(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " body=" + f.getBody());
        }
    }

    void starter(long entry, long last, String name, int id, int timer, String what) throws Exception {
        Function f = func(entry, last, name, "PlaySound(" + id + ") via Supexec: gDigiTimerA = 0x" + Integer.toHexString(timer)
            + ", " + what + ".");
        voidSig(f);
    }

    void voidSig(Function f) throws Exception {
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
    }

    Function func(long entry, long last, String name, String comment) throws Exception {
        Address a = toAddr(entry);
        Function f = getFunctionAt(a);
        if (f == null) {
            AddressSet body = new AddressSet(a, toAddr(last));
            f = currentProgram.getFunctionManager().createFunction(name, a, body, SourceType.USER_DEFINED);
        } else if (last > 0) {
            f.setBody(new AddressSet(a, toAddr(last)));
        }
        f.setName(name, SourceType.USER_DEFINED);
        f.setComment(comment);
        return f;
    }

    void ioBlock(String name, long at, int len, String comment) throws Exception {
        Address a = toAddr(at);
        MemoryBlock b = currentProgram.getMemory().getBlock(a);
        if (b == null) {
            b = currentProgram.getMemory().createUninitializedBlock(name, a, len, false);
            b.setRead(true); b.setWrite(true); b.setExecute(false);
            b.setComment(comment);
        }
        b.setVolatile(true);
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
