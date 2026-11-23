// Models the engine registers A5 (engine base) and A4 (soft expression stack) for the bsr helpers of the three
// engine loops SeaBattleStep, MapVoyageEngine and MeleeStep. Re-runnable.
//
// The three engine loops load A5 = 0x37D1C (gEngineA5Base) and A4 = fp-4 themselves, so Ghidra already resolves
// them there. Their bsr helpers (hand-written-style code: A3 = block, A4, A5 inherited from the loop, never
// saved) showed unaff_A4 / unaff_A5. Both registers become custom-storage parameters after `block @ A3`:
//   A4: `ushort *exprSp @ A4` - the loop's fp-4, moved by -(A4) pushes and (A4)+ pops. Not a constant, so a
//       register value cannot model it. As a parameter the loops pass the address of their soft stack, so the
//       caller decompile sees the values passed / returned through it (MapToScreenCoords takes fineY / fineX in
//       exprSp[0] / exprSp[1] and returns screenX / screenY there).
//   A5: `byte *a5Base @ A5` - every A5 access in the helpers is indexed by a runtime offset held in the block
//       (partyOfs, cityOfs, enemyShipOfs, panelOfs, spriteFrameOfs, ...). A program-context value A5 = 0x37D1C
//       was tried first: it works, but the decompiler then folds the small displacements into the unrelated
//       labels A5_002 / A5_00F / A5_014 ... (e.g. `(&A5_014)[battle->partyOfs]` for party byte +0x14), which
//       misleads. The parameter keeps `a5Base[block->partyOfs + 0x14]`; the loops pass &gEngineA5Base.
//       Any A5 context value left by an earlier run of this script is removed.
// The loops' own soft-stack slots get the SeaBattleStep names (Ghidra offset = fp offset - 4):
//   MapVoyageEngine: fp-4 savedSp (SP at entry, for MapVoyageEngineExit), fp-6 exprTop (was tmp), fp-8 exprNext (was tmp2)
//   MeleeStep:       fp-4 savedSp (for MeleeStepExit), fp-6 exprTop (was tmp), fp-8 exprNext
//   all three: fp-10 expr3 (MeleeStep: aiDelay), fp-12 expr4 (not in MapVoyageEngine): deeper soft-stack slots;
//   fp-0x62 / fp-0x64 (local_66 / local_68): outgoing arguments pushed with -(SP) below the movem save area
//   (link -0x4C, 5 registers saved -> SP = fp-0x60). Not locals: the frame variables Ghidra made of the
//   pushes are removed (named, they made the decompiler map the argument area).
// MapPlaceOtherParties: the register copy exprSp - 2 (A4 after pushing x and y for MapToScreenCoords) is
// named coordSp (Ghidra had called it exprSp_00).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;
import java.math.BigInteger;
import ghidra.app.decompiler.*;
import ghidra.program.model.pcode.*;
import java.util.*;

public class ApplyEngineA5Context extends GhidraScript {
    // helpers that read A5 (engine base)
    static final String[] A5_USERS = {
        "SeaBattleRecenterOrEscape", "SeaBattleDrawStatusNumbers", "InitBattleShips",
        "MapEngineInitPosition", "MapFindPartyAtPosition", "MapPlaceOtherParties" };
    // helpers that use the A4 soft stack
    static final String[] A4_USERS = {
        "SeaBattleRecenterOrEscape", "InitBattleShips",
        "MapEngineInitPosition", "MapToScreenCoords", "MapPlaceOtherParties",
        "MaybeMeleeShiftToPlayer", "MaybeMeleeShiftToEnemy", "MeleeInitPositions" };

    Function fn(String n) {
        List<Function> l = getGlobalFunctions(n);
        if (l.isEmpty()) throw new RuntimeException("no function " + n);
        return l.get(0);
    }

    void slot(String fn, int ofs, String name, DataType dt, String comment) throws Exception {
        Function f = fn(fn);
        StackFrame fr = f.getStackFrame();
        Variable v = fr.getVariableContaining(ofs);
        if (v != null && v.getStackOffset() == ofs && v.getLength() == dt.getLength()) {
            if (!v.getName().equals(name)) v.setName(name, SourceType.USER_DEFINED);
            v.setDataType(dt, SourceType.USER_DEFINED);
        } else {
            if (v != null) fr.clearVariable(v.getStackOffset());
            v = fr.createVariable(name, ofs, dt, SourceType.USER_DEFINED);
        }
        String old = v.getComment();
        if (old == null || !old.contains(comment))
            v.setComment(old == null ? comment : comment + "; " + old);
        println(fn + " " + ofs + " " + v.getName() + " " + v.getDataType().getName() + " | " + v.getComment());
    }

    public void run() throws Exception {
        Register a5 = currentProgram.getRegister("A5");
        Register a4 = currentProgram.getRegister("A4");
        ProgramContext ctx = currentProgram.getProgramContext();
        for (String n : A4_USERS) {
            for (AddressRange r : fn(n).getBody()) ctx.remove(r.getMinAddress(), r.getMaxAddress(), a5);
        }
        for (String n : A5_USERS) {
            for (AddressRange r : fn(n).getBody()) ctx.remove(r.getMinAddress(), r.getMaxAddress(), a5);
        }
        DataType bp = new PointerDataType(ByteDataType.dataType, currentProgram.getDataTypeManager());
        DataType ush = UnsignedShortDataType.dataType;
        slot("MapVoyageEngine", -8, "savedSp", bp, "SP at entry, for MapVoyageEngineExit; A4 = &savedSp (fp-4)");
        slot("MapVoyageEngine", -10, "exprTop", ush, "A4 soft-stack slot fp-6 (first push)");
        slot("MapVoyageEngine", -12, "exprNext", ush, "A4 soft-stack slot fp-8 (second push)");
        slot("MeleeStep", -8, "savedSp", bp, "SP at entry, for MeleeStepExit; A4 = &savedSp (fp-4)");
        slot("MeleeStep", -10, "exprTop", ush, "A4 soft-stack slot fp-6 (first push)");
        slot("MeleeStep", -12, "exprNext", ush, "A4 soft-stack slot fp-8 (second push)");
        // deeper soft-stack slots (exprSp[-3] / [-4]) and the outgoing-argument words below the movem save area
        String e3 = "A4 soft-stack slot fp-10 (third push)";
        String e4 = "A4 soft-stack slot fp-12 (fourth push)";
        DataType sh = ShortDataType.dataType;
        for (String n : new String[] { "SeaBattleStep", "MeleeStep" }) slot(n, -16, "expr4", ush, e4);
        // outgoing-argument pushes: remove the frame variables Ghidra made of them (typing them as user
        // variables makes the decompiler map the argument area: "should be unmapped" warnings, register_SP)
        for (String n : new String[] { "SeaBattleStep", "MeleeStep", "MapVoyageEngine" }) {
            StackFrame fr = fn(n).getStackFrame();
            for (int ofs : new int[] { -104, -102 }) {
                Variable v = fr.getVariableContaining(ofs);
                if (v != null && v.getStackOffset() <= -100 && v.getStackOffset() >= -104) {
                    println(n + ": remove " + v.getName() + " @" + v.getStackOffset());
                    fr.clearVariable(v.getStackOffset());
                }
            }
        }
        slot("SeaBattleStep", -14, "expr3", ush, e3);
        slot("MeleeStep", -14, "aiDelay", ush, e3);
        slot("MapVoyageEngine", -14, "expr3", ush, e3);

        DataType us = currentProgram.getDataTypeManager().getDataType("/ushort");
        if (us == null) us = UnsignedShortDataType.dataType;
        DataType exprPtr = new PointerDataType(us, currentProgram.getDataTypeManager());
        DataType bytePtr = new PointerDataType(ByteDataType.dataType, currentProgram.getDataTypeManager());
        Set<String> a4s = new HashSet<>(Arrays.asList(A4_USERS));
        Set<String> all = new LinkedHashSet<>(Arrays.asList(A5_USERS));
        all.addAll(a4s);
        for (String n : all) {
            Function f = fn(n);
            Parameter blk = f.getParameter(0);
            List<ParameterImpl> ps = new ArrayList<>();
            ParameterImpl p0 = new ParameterImpl(blk.getName(), blk.getDataType(), blk.getVariableStorage(),
                currentProgram, blk.getSource());
            p0.setComment(blk.getComment());
            ps.add(p0);
            if (a4s.contains(n)) {
                ParameterImpl p = new ParameterImpl("exprSp", exprPtr, a4, currentProgram, SourceType.USER_DEFINED);
                p.setComment("A4: the engine loop's soft expression stack (loop fp-4); -(A4) pushes, (A4)+ pops; " +
                    "the loop's exprTop / exprNext are exprSp[-1] / exprSp[-2]");
                ps.add(p);
            }
            if (Arrays.asList(A5_USERS).contains(n)) {
                ParameterImpl p = new ParameterImpl("a5Base", bytePtr, a5, currentProgram, SourceType.USER_DEFINED);
                p.setComment("A5: engine base 0x37D1C (gEngineA5Base); indexed by the block's ...Ofs fields");
                ps.add(p);
            }
            f.updateFunction(f.getCallingConventionName(), null, ps, FunctionUpdateType.CUSTOM_STORAGE, true,
                SourceType.USER_DEFINED);
            StringBuilder sb = new StringBuilder();
            for (Parameter x : f.getParameters()) sb.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
            println(n + ": " + f.getPrototypeString(false, false) + " |" + sb);
        }
        // helper plate comments
        for (String n : all) {
            Function f = fn(n);
            String c = f.getComment();
            if (c != null && c.contains("block in A3 (not on the stack).")) {
                String regs = a4s.contains(n) && Arrays.asList(A5_USERS).contains(n)
                    ? "block in A3, soft stack in A4 (exprSp), engine base in A5 (a5Base); none on the stack."
                    : a4s.contains(n) ? "block in A3, soft stack in A4 (exprSp); neither on the stack."
                    : "block in A3, engine base in A5 (a5Base); neither on the stack.";
                f.setComment(c.replace("block in A3 (not on the stack).", regs));
            }
        }

        // MapPlaceOtherParties: name the A4 copy exprSp - 2
        Function mp = fn("MapPlaceOtherParties");
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        DecompileResults dr = di.decompileFunction(mp, 60, monitor);
        HighFunction hf = dr.getHighFunction();
        Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) {
            HighSymbol hs = it.next();
            if (hs.getName().equals("exprSp_00")) {
                HighFunctionDBUtil.updateDBVariable(hs, "coordSp", null, SourceType.USER_DEFINED);
                println("MapPlaceOtherParties: exprSp_00 -> coordSp");
            }
        }
        di.dispose();
    }
}
