// Batch 2: link-less helpers with register or stack arguments (custom storage where registers are used).
//   Disk protection (see disk_protection.md): SaveTraceVector, FillSectorSentinels(A5 buf),
//     Floprd_Track79(A0 buf, D2 sector, D3 count, D4 dev) -> D0 (XBIOS Floprd track 79 side 0),
//     CRC16_Words(A0 words, D5 count, D0 init, D3 poly) -> D0.w, SupexecRestOfCaller (the rest of the caller runs in
//     supervisor mode).
//   MapVoyageEngineExit / MeleeStepExit: restore SP from the engine frame (fp - 4) and return from the engine - they
//     never return to their caller (no-return).
//   Trig, angle 0..255 = a full turn, sine table gSineTable (0x3213C, 128 signed bytes for 0..127; the second half
//     negates r): SinMul(D0 angle, D1 r) and CosMulReg(D0 angle, D1 r) (angle + 0x40, falls into SinMul) -> D0.w =
//     r * sin / 256; SinMulThunk(angle, r) / CosMul(angle, r) are the stack versions.
//   IntToPString(D0 value, A0 buf): Pascal string (length byte + '-' + digits) via gPowersOf10W (0x32130).
//   BlockMoveBackward(A0 src, A1 dst, D0 count): byte copy from the end (overlap-safe).
//   DrawNumberPaddedReg(D0 value, D1 width) / DrawNumberPadded(value, width): right-aligned to |width| characters,
//     padded with the blank glyph 0xCA (width > 0) or '0' (width < 0), DrawText through gTextPort (0x375D2).
//   RandomMod(D0 n) -> D0.w = Random() % |n| (0 for n == 0); SDiv(D0 divisor, D1 dividend) -> D0.w = dividend / divisor
//     (0 for divisor 0); XbiosRandom() -> D0 = XBIOS Random() >> 8 (16 random bits).
//   CharWidth(c) -> width of character c in the font table (0x368A0) + 1, 0 if undefined.
//   MaybeDoubleToIntCore: MWC soft-float internal (double on the stack, continuation in A0) - left as void(void).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyRegHelpers extends GhidraScript {
    DataTypeManager dtm;
    DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType, lg = LongDataType.dataType, v = VoidDataType.dataType;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType vp = new PointerDataType(v, 4, dtm), cp = new PointerDataType(CharDataType.dataType, 4, dtm);
        DataType usp = new PointerDataType(us, 4, dtm);

        reg("SaveTraceVector", null, null, "Supervisor (SupexecRestOfCaller): saves vector 0x24 (trace) into the code area.");
        reg("FillSectorSentinels", null, null, "Writes 'HLS ' at buf + 0x1FC + n * 0x200, n = 0..8.", "buf", vp, "A5");
        reg("Floprd_Track79", lg, "D0", "XBIOS Floprd(buf, 0, dev, sector, 79, 0, count); result in D0 (flags set).",
            "buf", vp, "A0", "sector", sh, "D2w", "count", sh, "D3w", "dev", sh, "D4w");
        reg("CRC16_Words", us, "D0w", "CRC-16, MSB first, over count words.", "words", usp, "A0", "count", sh, "D5w",
            "init", us, "D0w", "poly", us, "D3w");
        reg("SupexecRestOfCaller", null, null, "BSR here = the rest of the caller runs in supervisor mode (XBIOS Supexec of the return\n"
            + "address).");
        Function e1 = reg("MapVoyageEngineExit", null, null, "Shared exit of MapVoyageEngine: SP = fp - 4 frame, pops d6-d7/a3-a5, returns\n"
            + "from the engine (never to the caller).");
        e1.setNoReturn(true);
        Function e2 = reg("MeleeStepExit", null, null, "Shared exit of MeleeStep: SP from the engine frame, pops d6-d7/a3-a5, returns from\n"
            + "the engine (never to the caller).");
        e2.setNoReturn(true);
        reg("SinMul", sh, "D0w", "r * sin(angle) / 256, angle 0..255 a full turn (gSineTable, second half negates r).",
            "angle", sh, "D0w", "r", sh, "D1w");
        reg("CosMulReg", sh, "D0w", "r * cos(angle) / 256: angle + 0x40, falls into SinMul.", "angle", sh, "D0w", "r", sh, "D1w");
        stack("SinMulThunk", sh, "SinMul(angle, r) with stack arguments.", "angle", sh, "r", sh);
        stack("CosMul", sh, "CosMulReg(angle, r) with stack arguments (falls into it).", "angle", sh, "r", sh);
        reg("IntToPString", null, null, "Pascal string of value (length byte, '-', digits) via gPowersOf10W.",
            "value", sh, "D0w", "buf", cp, "A0");
        reg("BlockMoveBackward", null, null, "Copies count bytes from src to dst starting at the end (overlap-safe).",
            "src", vp, "A0", "dst", vp, "A1", "count", sh, "D0w");
        reg("DrawNumberPaddedReg", null, null, "Draws value right-aligned to |width| characters, padded with the blank glyph 0xCA\n"
            + "(width > 0) or '0' (width < 0), through gTextPort.", "value", sh, "D0w", "width", sh, "D1w");
        stack("DrawNumberPadded", v, "DrawNumberPaddedReg(value, width) with stack arguments (falls into it).", "value", sh, "width", sh);
        reg("RandomMod", sh, "D0w", "XbiosRandom() % |n|; 0 for n == 0.\nGame rules, see analysis/game_rules.md", "n", sh, "D0w");
        reg("SDiv", sh, "D0w", "dividend / divisor (signed words); 0 for divisor 0.\nGame rules, see analysis/game_rules.md",
            "divisor", sh, "D0w", "dividend", sh, "D1w");
        reg("XbiosRandom", UnsignedLongDataType.dataType, "D0", "XBIOS Random() >> 8: 16 random bits.");
        stack("CharWidth", sh, "Width of character c in the font width table (0x368A0) + 1; 0 if the character is undefined.", "c", sh);
        reg("MaybeDoubleToIntCore", null, null, "MWC soft-float internal: unpacks the double on the stack and jumps to the continuation\n"
            + "in A0 (idcvt / udcvt / vdcvt / ldcvt).");

        global(0x3213CL, "gSineTable", new ArrayDataType(ByteDataType.dataType, 128, 1, dtm), "sin for angles 0..127 (256 per turn), * 127");
        global(0x32130L, "gPowersOf10W", new ArrayDataType(us, 6, 2, dtm), "word powers of ten for IntToPString");
        println("ok");
    }

    Function fn(String name) throws Exception {
        java.util.List<Function> l = getGlobalFunctions(name);
        if (l.size() != 1) throw new Exception(name + ": " + l.size());
        return l.get(0);
    }

    Function reg(String name, DataType ret, String retReg, String comment, Object... ps) throws Exception {
        Function f = fn(name);
        Parameter[] p = new Parameter[ps.length / 3];
        for (int i = 0; i < p.length; i++)
            p[i] = new ParameterImpl((String) ps[3 * i], (DataType) ps[3 * i + 1], currentProgram.getRegister((String) ps[3 * i + 2]), currentProgram);
        ReturnParameterImpl rp = ret == null ? new ReturnParameterImpl(v, VariableStorage.VOID_STORAGE, currentProgram)
            : new ReturnParameterImpl(ret, new VariableStorage(currentProgram, currentProgram.getRegister(retReg)), currentProgram);
        f.updateFunction("__stdcall", rp, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, p);
        keepRules(f, comment);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
        return f;
    }

    void stack(String name, DataType ret, String comment, Object... ps) throws Exception {
        Function f = fn(name);
        Parameter[] p = new Parameter[ps.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterImpl((String) ps[2 * i], (DataType) ps[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, p);
        keepRules(f, comment);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void keepRules(Function f, String comment) { f.setComment(comment); }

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
