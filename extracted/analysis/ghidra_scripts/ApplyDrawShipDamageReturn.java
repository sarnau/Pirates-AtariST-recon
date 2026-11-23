// DrawShipDamage 0x1ECB8 returns a value the old prototype dropped (it was void): level = damage / 16 - 1 per ship;
// returns -1 if the player's level >= 4 (player's ship sinks), else -2 if the enemy's level >= 4 (enemy sinks), else 0.
// SeaBattleStatusMessage (event 7) returns it as the battle outcome.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.lang.Register;
public class ApplyDrawShipDamageReturn extends GhidraScript {
    @Override public void run() throws Exception {
        Function f = getGlobalFunctions("DrawShipDamage").get(0);
        if (f.hasCustomVariableStorage()) {
            Register d0w = currentProgram.getRegister("D0w");
            f.setReturn(ShortDataType.dataType, new VariableStorage(currentProgram, d0w), SourceType.USER_DEFINED);
        } else f.setReturnType(ShortDataType.dataType, SourceType.USER_DEFINED);
        String c = f.getComment() == null ? "" : f.getComment();
        String add = "Returns -1 if the player's damage level (damage / 16 - 1) is >= 4 (sunk), else -2 if the enemy's is, else 0 "
            + "(SeaBattleStatusMessage event 7 passes it on as the outcome).";
        if (!c.contains("Returns -1 if the player")) f.setComment(c.isEmpty() ? add : c + "\n" + add);
        println("DrawShipDamage returns short");
    }
}
