// void SackTown(void) 0x15830 - after a won town assault (AttackTown); see game_rules.md 3.7.
//   loot[5] (fp-40) = {gold10, food, goods, cargo2, cannon}, prices[5] (fp-30) = 0 (all free), shown by
//   TradeScreen(3, loot, prices). Also types TradeScreen(short mode, ushort *amounts, short *prices) 0x2214e
//   (modes seen: -1, 0, 1, 2, 3 = loot of a sacked town).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplySackTown extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType, ushortT = UnsignedShortDataType.dataType;

        Function tr = getFunctionAt(toAddr(0x2214EL));
        if (tr == null || !tr.getName().equals("TradeScreen")) throw new Exception("TradeScreen not found");
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("TradeScreen", dtm);
        d.setReturnType(VoidDataType.dataType);
        d.setArguments(new ParameterDefinition[]{
            new ParameterDefinitionImpl("mode", shortT, "-1, 0, 1, 2; 3 = loot of a sacked town"),
            new ParameterDefinitionImpl("amounts", new PointerDataType(ushortT, 4, dtm), "5 entries: gold10, food, goods, cargo2, cannon"),
            new ParameterDefinitionImpl("prices", new PointerDataType(shortT, 4, dtm), "5 prices (0 = free)")});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(tr.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(cmd.getStatusMsg());
        println(tr.getEntryPoint() + " " + tr.getPrototypeString(false, false));

        Function f = getFunctionAt(toAddr(0x15830L));
        if (f == null || !f.getName().equals("SackTown")) throw new Exception("SackTown not found");
        FunctionDefinitionDataType sd = new FunctionDefinitionDataType("SackTown", dtm);
        sd.setReturnType(VoidDataType.dataType);
        sd.setArguments(new ParameterDefinition[0]);
        sd.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd sc = new ApplyFunctionSignatureCmd(f.getEntryPoint(), sd, SourceType.USER_DEFINED);
        if (!sc.applyTo(currentProgram, monitor)) throw new Exception(sc.getStatusMsg());
        StackFrame fr = f.getStackFrame();
        local(fr, -0x2C, "loot", new ArrayDataType(ushortT, 5, 2, dtm));
        local(fr, -0x22, "prices", new ArrayDataType(shortT, 5, 2, dtm));

        String c = "Sack of the town after a won assault: prosperity -20, town marked known, picture Anim 10 + CStr 319; "
            + "mission 4 target -> MissionReached. gold hidden (CStr 321, CSt#26 Some / Much / Most) when gTownAlert >= 12. "
            + "loot = {gold10 = town gold1000 * 1500 / (gTownAlert + 15), food / goods / cargo2 = rnd(prosperity), "
            + "cannon = forts * 6}; treasure fleet (CStr 312) / silver train (CStr 313) in town add FleetGold * 20 and are "
            + "logged. Town gold -= loot / 50, prosperity -20 again, ApplyRepChange(-1) (-2 more and fame +2 when loot >= 100), "
            + "attitude -3. If gParty.crew >= c + rnd(c) (c = citizens100 * 10) the player picks the new governor's nation "
            + "(CStr 320; attitude 2, new daughter, reputation +3 with it) and log 0x16, else log 3. Then "
            + "TradeScreen(3, loot, prices) with all prices 0.";
        String old = f.getComment();
        if (old == null || !old.contains("Sack of the town")) f.setComment(c + (old == null ? "" : "\n" + old));
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void local(StackFrame fr, int off, String name, DataType t) throws Exception {
        for (int o = off; o < off + t.getLength(); o++) {
            Variable w = fr.getVariableContaining(o);
            if (w != null) fr.clearVariable(w.getStackOffset());
        }
        Variable v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        println("local " + v.getName() + " " + v.getDataType().getName() + " @ " + v.getStackOffset());
    }
}
