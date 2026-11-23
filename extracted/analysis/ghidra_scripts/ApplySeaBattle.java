// short SeaBattle(EngineBlock *block, short fort, short wind, short level)   0x1e424 (block +8, fort +12, wind +14, level +16)
//   Sets up the sea (fort 0: open water tiles 0x58) or the coast (fort 1: SetupCoastalBattle(block, 1)),
//   InitBattleStruct(block, 3 gunnery, level), block +0x10 wind direction (gVoyageState.windDir), +0x1A wind strength,
//   +0x44 fort, +0x46 town (A5 ofs), +0x98 enemy ship gEncounterShip (A5 ofs), +0x9C 0xF8D2 table, +0x4A tile map.
//   Loads 'MSpr' 17, 22-25, 29-32, 36 and 'CSt#' 138, 11, 23, 21; runs SeaBattleStep until SeaBattleStatusMessage
//   returns an outcome:
//     5 close contact (at sea: Boarding -> CaptureShip; failed / avoided -> time at sea +16, fame -2)
//     6 out of range (a slow ship of the fleet is lost: CStr 299; else CStr 322/323/324)
//     8 sunset / ran aground (CStr 294 at sea, 300 at a fort)
//     9 enemy strikes its colours (CStr 295; at sea -> CaptureShip)
//    -1 own flagship sunk (CStr 292, RemoveShip, wounds +1)   -2 enemy sunk (CStr 293, town prosperity -10)
//   At sea the result is logged (AddLogEntry). Returns 1 after outcome 5 or 9, else 0.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplySeaBattle extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType eng = dtm.getDataType(new CategoryPath("/Pirates"), "EngineBlock");
        if (eng == null) throw new Exception("EngineBlock missing - run ApplyMeleeBlock.java");
        Function f = getFunctionAt(toAddr(0x1E424L));
        if (f == null || !f.getName().equals("SeaBattle")) throw new Exception("SeaBattle not found");
        FunctionDefinitionDataType d = new FunctionDefinitionDataType("SeaBattle", dtm);
        d.setReturnType(shortT);
        d.setArguments(new ParameterDefinition[]{
            new ParameterDefinitionImpl("block", new PointerDataType(eng, 4, dtm), null),
            new ParameterDefinitionImpl("fort", shortT, "0 at sea, 1 against a fort (coastal battle, no boarding)"),
            new ParameterDefinitionImpl("wind", shortT, "wind strength 0..2 (CSt#21)"),
            new ParameterDefinitionImpl("level", shortT, "enemy level, passed to InitBattleStruct")});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(cmd.getStatusMsg());
        String c = "Sea battle at sea (fort 0) or against a fort (fort 1). Sets up the block (InitBattleStruct(block, 3 gunnery, "
            + "level); +0x10 wind direction, +0x1A wind strength, +0x44 fort, +0x46 town, +0x98 enemy ship, +0x9C table 0xF8D2), "
            + "runs SeaBattleStep until SeaBattleStatusMessage gives an outcome: 5 close contact (boarding at sea), "
            + "6 out of range, 8 sunset / aground, 9 enemy strikes (capture at sea), -1 own flagship sunk, -2 enemy sunk. "
            + "Returns 1 after outcome 5 or 9, else 0.";
        String old = f.getComment();
        if (old == null || !old.contains("Sea battle at sea")) f.setComment(c + (old == null ? "" : "\n" + old));
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
