// Untyped pointer arithmetic and unrecovered indirect jumps.
// Part A (pointer types):
//   MoveVillains 0x12332        city (A5)     City *: walks gCityData.cities[0 .. gTownCount - 1] (0x39BD4, stride 0x1C)
//   NearestTown 0x1788E         cityAddr (A5) City *: same walk over gCityData.cities[0 .. count - 1]
//   AdvanceTreasureRoute 0x12574 city (A5)    City *: &gCityData.cities[route[stop]]
// Part B (indirect jumps):
//   RunAnimScript 0x2354E and ExpandFormatArgs 0x271C0 dispatch with the MWC switch idiom
//     movea.l #table,A0; move.w #N,D1; bra L2; L1: addq.w #4,A0; L2: cmp.w (A0)+,D0; dbeq D1,L1; movea.l (A0),A0; jmp (A0)
//   i.e. a linear search of N + 1 {short value; code *handler} pairs; the last pair is the default (its value is
//   a dummy copy of an earlier one, never reached first). The decompiler cannot follow the dbeq search, so each
//   jmp gets a JumpTable override with the handler addresses (the case labels then show as table indices).
//     0x23656 gAnimCmdTable   0x31F38, 9 cases + default 0x23584 (next command)
//     0x23736 gAnimWeightTable 0x31F08, 3 cases + default 0x23702 (next character)  ( : | inside a "(...)" group
//     0x237E8 gAnimPickTable  0x31F20, 3 cases + default 0x237B8
//     0x27206 gFormatCases    0x31FDC, 8 cases + default 0x271D4 (unknown conversion: skip, left in the text)
//   vdiv / vmul / vlmul / vrmul / MaybeDoubleToIntCore are not switches: they are MWC register-linkage helpers.
//   The caller does "lea ret(PC),A0; bra helper" (or vlmul / vrmul pop the return address into A0 and fall into
//   vmul), and the helper ends with "jmp (A0)", which is a return. Those jmps get FlowOverride.RETURN.
//   The callers' bras (lrdiv vldiv lrrem vlrem lrmul idcvt udcvt vdcvt ldcvt) had CALL_RETURN, which orphaned the
//   continuation (remainder, sign fix-up, int shift); they get CALL, the bodies are fixed up, and vdiv / vmul /
//   MaybeDoubleToIntCore get stack purge -4 (extrapop 0: no return address is pushed).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.decompiler.DecompInterface;
import ghidra.program.model.pcode.HighFunction;
import ghidra.program.model.pcode.HighFunctionDBUtil;
import ghidra.program.model.pcode.HighSymbol;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.JumpTable;
import ghidra.program.model.symbol.*;

import java.util.*;

public class ApplyPointerAndSwitchFixes extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType city = dtm.getDataType("/Pirates/City");
        if (city == null) throw new Exception("no /Pirates/City");
        DataType cityPtr = dtm.getPointer(city);

        // ---- Part A
        typeLocal("MoveVillains", "city", cityPtr, "gCityData.cities[townIndex]");
        renameLocal("NearestTown", "city", "cityAddr");   // keep ApplyLandVoyageLocals' name (a first run renamed it)
        typeLocal("NearestTown", "cityAddr", cityPtr, "gCityData.cities[i]");
        typeLocal("AdvanceTreasureRoute", "city", cityPtr, "&gCityData.cities[townIdx]");

        // ---- Part B: MWC switch idiom
        switchTable("RunAnimScript", 0x23656, 0x31f38, 10);
        switchTable("RunAnimScript", 0x23736, 0x31f08, 4);
        switchTable("RunAnimScript", 0x237e8, 0x31f20, 4);
        switchTable("ExpandFormatArgs", 0x27206, 0x31fdc, 9);

        setPreComment(toAddr(0x2363a), "Not a digit or letter: look the character up in gAnimCmdTable (10 entries, the last "
            + "is the default 'ignore') and jmp to its handler (AnimCmd_*); the switch cases are the handler addresses "
            + "(JumpTable override, ApplyPointerAndSwitchFixes.java).");
        setPreComment(toAddr(0x2371a), "gAnimWeightTable: '(' skip a nested group, ':N' weight N - 1 more, '|' one more alternative, default next char");
        setPreComment(toAddr(0x237cc), "gAnimPickTable: '(' skip a nested group, ':N' r -= N - 1, '|' r -= 1, default next char");

        // register symbols (first-use address : storage : size : name); D1w is the dbeq counter, D4w the level
        Function ra = fn("RunAnimScript");
        ren(ra, "23646:D1w:2:n");
        ren(ra, "23582:D4w:2:level", "23752:D5w:2:scan", "23584:HASH:1:drawn", "2360e:HASH:1:cmdPos", "23640:A0:4:entry");
        StackFrame fr = ra.getStackFrame();
        Variable tv = fr.getVariableContaining(-0x8);
        if (tv == null || !tv.getName().equals("total")) {
            if (tv != null) fr.clearVariable(tv.getStackOffset());
            fr.createVariable("total", -0x8, ShortDataType.dataType, SourceType.USER_DEFINED)
                .setComment("fp-0x4: '(' weight sum, then r = Random % total counted down over the alternatives");
        }
        Function ef = fn("ExpandFormatArgs");
        ren(ef, "27228:A4:4:nextArg", "271e2:A5:4:p", "271f6:D1w:2:n");

        // ---- Part B: register-linkage returns
        for (long a : new long[] {0x3183e, 0x31858, 0x318ae, 0x3194e}) {
            Instruction in = getInstructionAt(toAddr(a));
            if (in == null || !in.toString().startsWith("jmp")) throw new Exception("no jmp at " + Long.toHexString(a));
            if (in.getFlowOverride() != FlowOverride.RETURN) in.setFlowOverride(FlowOverride.RETURN);
            println("RETURN override " + in.getAddress() + " " + in);
        }
        // Callers: "lea cont(PC),A0; bra helper" with cont = the bra's fall-through. CALL (not CALL_RETURN) so the
        // continuation is part of the caller again; the helpers push nothing, so extrapop 0 (purge -4).
        long[] bras = {0x317b8 /*lrdiv*/, 0x317e6 /*vldiv*/, 0x31808 /*lrrem*/, 0x3182e /*vlrem*/, 0x3187c /*lrmul*/,
                       0x318b4 /*idcvt*/, 0x318d6 /*udcvt*/, 0x318e8 /*vdcvt*/, 0x318fc /*ldcvt*/};
        for (long a : bras) {
            Instruction in = getInstructionAt(toAddr(a));
            Instruction lea = in == null ? null : in.getPrevious();
            if (in == null || !in.toString().startsWith("bra") || lea == null || !lea.toString().startsWith("lea"))
                throw new Exception("no lea/bra at " + Long.toHexString(a));
            long disp = -1;
            for (Object o : lea.getOpObjects(0))
                if (o instanceof ghidra.program.model.scalar.Scalar) disp = ((ghidra.program.model.scalar.Scalar) o).getValue();
            if (disp < 0) throw new Exception("no displacement in " + lea);
            Address cont = lea.getAddress().add(2 + disp);
            Address ft = in.getAddress().add(in.getLength());
            if (!cont.equals(ft)) throw new Exception("continuation " + cont + " != fall-through " + ft);
            if (in.getFlowOverride() != FlowOverride.CALL) in.setFlowOverride(FlowOverride.CALL);
            Function c = getFunctionContaining(in.getAddress());
            CreateFunctionCmd.fixupFunctionBody(currentProgram, c, monitor);
            if (!c.getBody().contains(ft)) throw new Exception(c.getName() + ": continuation " + ft + " not in body");
            println("CALL override " + in.getAddress() + " " + c.getName() + " continuation " + ft + " body " + c.getBody());
        }
        for (String h : new String[] {"vdiv", "vmul", "MaybeDoubleToIntCore"}) fn(h).setStackPurgeSize(-4);
        comment(0x317bc, "A1 = &den, which vdiv leaves alone (the decompiler shows *extraout_A1): quotient sign = sign(num) xor sign(den)");
        comment(0x318d8, "N flag = sign of d (tst.l D1 in MaybeDoubleToIntCore; in_NF in the decompile): negative -> 0");
        comment(0x318ea, "N flag = sign of d (tst.l D1 in MaybeDoubleToIntCore; in_NF in the decompile): negative -> 0");

        // MaybeDoubleToIntCore: the double's first word (sign + 8-bit exponent bias 0x80 + 7 mantissa bits) at 4(SP)
        // and the next long at 6(SP); returns D0 = the top 32 mantissa bits with the hidden bit at bit 31
        // (0 when |x| < 1), and in D1 the exponent - 0x80 with the sign in bit 31 (not visible in C).
        Function m = fn("MaybeDoubleToIntCore");
        if (m.getParameterCount() != 2) {
            m.updateFunction(null, new ReturnParameterImpl(UnsignedLongDataType.dataType, currentProgram),
                Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED,
                new ParameterImpl("signExp", UnsignedShortDataType.dataType, currentProgram),
                new ParameterImpl("mantHi", UnsignedLongDataType.dataType, currentProgram));
        }
        m.getParameter(0).setComment("first word of the MWC double: sign, exponent (bias 0x80), 7 mantissa bits");
        m.getParameter(1).setComment("next 32 mantissa bits");
        m.setComment("MWC soft-float internal (idcvt / udcvt / vdcvt / ldcvt do lea cont(PC),A0; bra here): unpacks the "
            + "double on the stack (DEC-style: sign, 8-bit exponent bias 0x80, mantissa 0.1mmm with hidden bit). "
            + "Returns 0 when exponent <= 0x80 (|x| < 1); else D0 = 0x80000000 | (signExp & 0x7F) << 24 | mantHi >> 8 and "
            + "D1 = exponent - 0x80 (the integer bit count) with the sign in bit 31, and jmp (A0) to the continuation, "
            + "which shifts D0 right by 32 - D1 (RETURN override on the jmp, ApplyPointerAndSwitchFixes.java).");
        println("MaybeDoubleToIntCore " + m.getPrototypeString(false, false));
    }

    void ren(Function f, String... specs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        if (hf == null) { println(f.getName() + ": no decompile"); return; }
        List<HighSymbol> syms = new ArrayList<>();
        Set<String> names = new HashSet<>();
        Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); syms.add(h); names.add(h.getName()); }
        Map<HighSymbol, String> todo = new LinkedHashMap<>();
        for (String sp : specs) {
            String[] a = sp.split(":");
            long pc = Long.parseLong(a[0], 16); String st = a[1]; int size = Integer.parseInt(a[2]); String to = a[3];
            HighSymbol hit = null;
            for (HighSymbol h : syms) {
                if (h.getPCAddress() == null || h.getPCAddress().getOffset() != pc || h.getSize() != size) continue;
                String stor = h.getStorage().toString();
                if (st.equals("HASH") ? stor.startsWith("HASH") : stor.startsWith(st + ":")) hit = h;
            }
            if (hit == null) { if (!names.contains(to)) println(f.getName() + ": " + sp + " not found"); continue; }
            if (hit.getName().equals(to)) continue;
            if (names.contains(to)) { println(f.getName() + ": " + to + " already used by another symbol"); continue; }
            todo.put(hit, to); names.add(to);
        }
        for (Map.Entry<HighSymbol, String> e : todo.entrySet())   // a stale DB local (old hash) holding the name
            for (Variable v : f.getLocalVariables())
                if (v.getName().equals(e.getValue()) && v.getVariableStorage().isHashStorage()) f.removeVariable(v);
        for (Map.Entry<HighSymbol, String> e : todo.entrySet())
            HighFunctionDBUtil.updateDBVariable(e.getKey(), e.getValue(), null, SourceType.USER_DEFINED);
    }

    void comment(long a, String c) {
        String old = getPreComment(toAddr(a));
        if (old == null || old.equals(c)) setPreComment(toAddr(a), c);
        else println("pre-comment at " + Long.toHexString(a) + " kept: " + old);
    }

    Function fn(String name) throws Exception {
        List<Function> l = getGlobalFunctions(name);
        if (l.size() != 1) throw new Exception("function " + name + " not unique");
        return l.get(0);
    }

    void typeLocal(String fname, String var, DataType t, String cmt) throws Exception {
        Function f = fn(fname);
        for (Variable v : f.getAllVariables()) {
            if (v.getName().equals(var)) {
                v.setDataType(t, SourceType.USER_DEFINED);
                v.setComment(cmt);
                println(fname + "." + v.getName() + " -> " + t.getName());
                return;
            }
        }
        throw new Exception(fname + ": no variable " + var);
    }

    void renameLocal(String fname, String from, String to) throws Exception {
        Function f = fn(fname);
        for (Variable v : f.getAllVariables())
            if (v.getName().equals(from)) { v.setName(to, SourceType.USER_DEFINED); return; }
    }

    // table: n {short value; long handler} pairs, the last one the default
    void switchTable(String fname, long jmp, long table, int n) throws Exception {
        Function f = fn(fname);
        Address ja = toAddr(jmp);
        Instruction in = getInstructionAt(ja);
        if (in == null || !in.toString().startsWith("jmp")) throw new Exception("no jmp at " + ja);
        ArrayList<Address> dests = new ArrayList<>();
        for (int i = 0; i < n; i++) {
            Address d = toAddr(getInt(toAddr(table + 6 * i + 2)) & 0xffffffffL);
            if (!dests.contains(d)) dests.add(d);
        }
        ReferenceManager rm = currentProgram.getReferenceManager();
        Set<Address> have = new HashSet<>();
        for (Reference r : in.getReferencesFrom())
            if (r.getReferenceType().isFlow()) have.add(r.getToAddress());
        for (Address d : dests) {
            if (getInstructionAt(d) == null) disassemble(d);
            if (!have.contains(d)) rm.addMemoryReference(ja, d, RefType.COMPUTED_JUMP, SourceType.USER_DEFINED, 0);
        }
        new JumpTable(ja, dests, true, 0).writeOverride(f);
        CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor);
        println(fname + " jmp " + ja + " -> " + dests + " body " + f.getBody());
    }
}
