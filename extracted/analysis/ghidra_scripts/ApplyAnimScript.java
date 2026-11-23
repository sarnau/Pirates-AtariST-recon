// The animation script interpreter RunAnimScript 0x2354e (run ApplyAnimGroups.java first).
// One call = one animation step: it interprets AnimGroup.script from the current position until it has drawn one frame.
//   digits N       repeat count for the next command: repeat[level] = N - 1 (a frame is shown N steps, a group runs N times)
//   letter         draw frame (c & 0x1F) - 1 ('a' / 'A' = frame 0) with DrawAnimFrame; ends the step
//   ( alt | alt )  pick one alternative at random; each alternative weighs 1, or N when it contains ':N';
//                  pos[level] = the '(' and level + 1
//   | or )         end of the chosen alternative: level - 1; if repeat[level] the group is chosen again, else
//                  continue after the matching ')' (SkipAnimParens)
//   :N             weight (skipped when executed)
//   > <            scrollH - 1 / + 1 (wrapping in 0..width - 1)      _ ^   scrollV - 1 / + 1 (0..height - 1)
//   NUL            end of script: restart at 0, level 0
//   other          ignored
// Character classes come from the C library's _ctype table (0x37C36; indexed _ctype + 1 + c: 1 upper, 2 lower, 8 digit).
// Commands dispatch through gAnimCmdTable (10 x {char, handler}; the last entry is the default). '(' uses
// gAnimWeightTable and gAnimPickTable (4 entries each, last = default) to sum the weights and to find the pick.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyAnimScript extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        StructureDataType s = new StructureDataType(cat, "AnimCmd", 0, dtm);
        s.setPackingEnabled(false);
        s.add(ShortDataType.dataType, 2, "ch", "script character (word compare)");
        s.add(new PointerDataType(VoidDataType.dataType, 4, dtm), 4, "handler", "code inside RunAnimScript (jmp)");
        s.setDescription("Animation script dispatch entry (6 bytes)");
        DataType cmd = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);

        table(0x31F38L, 10, "gAnimCmdTable", cmd, "RunAnimScript commands: NUL ( ) : < > ^ _ | and the default (ignore)");
        table(0x31F08L, 4, "gAnimWeightTable", cmd, "'(' pass 1 (sum weights): ( skip nested, :N add N-1, | add 1, default");
        table(0x31F20L, 4, "gAnimPickTable", cmd, "'(' pass 2 (find the pick): ( skip nested, :N subtract N-1, | subtract 1, default");

        Object[][] h = {
            {0x2387CL, "AnimCmd_End", "NUL: end of script - level 0, pos[0] = 0, repeat[0] = 0, restart at 0"},
            {0x236EAL, "AnimCmd_Open", "'(': pos[level] = this '(' and level + 1; weights: total = 1 + per '|' 1 + per ':N' N - 1 "
                + "(nested groups skipped); r = XbiosRandom % total; then walk the alternatives subtracting the same amounts "
                + "until r <= 0 and continue there"},
            {0x2384EL, "AnimCmd_Close", "')' or '|': level - 1; repeat[level] == 0 -> continue after the matching ')' "
                + "(SkipAnimParens from pos[level] + 1); else repeat - 1 and back to pos[level] (the '('), choosing again"},
            {0x2365CL, "AnimCmd_Weight", "':N': skip the digits (the weight is only read by '(')"},
            {0x2367EL, "AnimCmd_ScrollLeft", "'>': scrollH - 1, wrapping to width - 1"},
            {0x2369CL, "AnimCmd_ScrollRight", "'<': scrollH + 1, wrapping to 0 at width"},
            {0x236B4L, "AnimCmd_ScrollUp", "'_': scrollV - 1, wrapping to height - 1"},
            {0x236D2L, "AnimCmd_ScrollDown", "'^': scrollV + 1, wrapping to 0 at height"},
        };
        for (Object[] e : h) {
            createLabel(toAddr((Long) e[0]), (String) e[1], true, SourceType.USER_DEFINED);
            setPreComment(toAddr((Long) e[0]), (String) e[2]);
        }
        setPreComment(toAddr(0x2363AL), "Not a digit or letter: look the character up in gAnimCmdTable (10 entries, the last "
            + "is the default 'ignore') and jmp to its handler; the handlers below (AnimCmd_*) all branch back to the loop. "
            + "Ghidra cannot follow this jump table, so they are not part of the decompiled C.");

        Function sk = getFunctionAt(toAddr(0x239EAL));
        if (sk == null || !sk.getName().equals("SkipAnimParens")) throw new Exception("SkipAnimParens not found");
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("SkipAnimParens", dtm);
        d.setReturnType(ShortDataType.dataType);
        d.setArguments(new ParameterDefinition[]{
            new ParameterDefinitionImpl("script", new PointerDataType(CharDataType.dataType, 4, dtm), null),
            new ParameterDefinitionImpl("pos", ShortDataType.dataType, "just after a '('")});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd c = new ApplyFunctionSignatureCmd(sk.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!c.applyTo(currentProgram, monitor)) throw new Exception(c.getStatusMsg());
        println(sk.getEntryPoint() + " " + sk.getPrototypeString(false, false));

        Function f = getFunctionAt(toAddr(0x2354EL));
        if (f == null || !f.getName().equals("RunAnimScript")) throw new Exception("RunAnimScript not found");
        f.setComment("One animation step of group: interprets group->script from the current position until one frame is "
            + "drawn. A pending repeat (repeat[level] > 0) re-runs the command at pos[level], else it continues at pos[level] "
            + "+ 1. Digits N set repeat[level] = N - 1 for the next command; a letter draws frame (c & 0x1F) - 1 "
            + "(DrawAnimFrame) and ends the step; other characters go through gAnimCmdTable: '(' picks a weighted random "
            + "alternative ('|' separated, ':N' weights), '|' / ')' close it (repeating the group while repeat[level] > 0), "
            + "'>' '<' scroll H, '_' '^' scroll V, NUL restarts the script, anything else is ignored. "
            + "See ApplyAnimScript.java and the AnimCmd_* labels.");
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void table(long a, int n, String name, DataType cmd, String c) throws Exception {
        clearListing(toAddr(a), toAddr(a + 6L * n - 1));
        createData(toAddr(a), new ArrayDataType(cmd, n, 6, dtm));
        createLabel(toAddr(a), name, true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(a), c);
        println(Long.toHexString(a) + " " + name + " AnimCmd[" + n + "]");
    }
}
