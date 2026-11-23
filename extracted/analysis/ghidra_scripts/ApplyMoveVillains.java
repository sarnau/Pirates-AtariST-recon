// MoveVillains (0x12332, was MovePirates): monthly move of the four "evil Spaniards" (gVillains), called only by
// MonthlyUpdate. For each active villain (nationPlus1 != 0), with home = its town (& 0x3F):
//   candidates: towns of the villain's nation with no villain present (villainPresent == 0) and
//     |dy| + |dx| (City x/y, from home) < r * r, r = Random() % (gDifficulty + 5) (the gDifficulty == -5 branch is only a
//     guard against RandomMod(0); r = 0 leaves no candidate)
//   score = |dx| + |dy| from gNationAlertTown[nation] + 4 * attitude - (gold1000 - soldiers10) / 8 - 255;
//     the highest score wins (any candidate beats the start value -999)
//   on a move: trail[3..0] = trail[2..-1] (trail[-1] is town: the old town becomes trail[0]), town = best,
//     villainPresent cleared on the old town and set on the new one.
// A villain with no candidate stays. r is drawn again for every candidate town.
// BUG: (gold1000 - soldiers10) >> 3 is lsr.w on a word (0x12464): with more soldiers10 than gold1000 it wraps to ~8000,
//   the score drops below -999 and that town can never be chosen.
// Locals renamed with the decompiler (rename_variables): villain, city, townIndex, bestTown, bestScore, radius, dx, dy.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyMoveVillains extends GhidraScript {
    @Override public void run() throws Exception {
        Function f = getFunctionAt(toAddr(0x12332L));
        f.setName("MoveVillains", SourceType.USER_DEFINED);
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        f.setComment("Monthly (MonthlyUpdate): each active villain (gVillains) moves to the best town of its nation that has no\n"
            + "villain, within |dx| + |dy| < r * r of its town, r = Random() % (gDifficulty + 5).\n"
            + "Score = dist(town, gNationAlertTown[nation]) + 4 * attitude - (gold1000 - soldiers10) / 8 - 255: villains move away\n"
            + "from where you raised the alarm, towards friendly towns whose garrison is large for their gold (r is drawn\n"
            + "per candidate). BUG: the gold - soldiers term is an unsigned word shift, so a town with soldiers10 > gold1000\n"
            + "scores about -8400 and is never chosen. On a move the trail shifts\n"
            + "(trail[-1] = town becomes trail[0]) and villainPresent follows. A villain with no candidate stays.\n"
            + "Game rules, see analysis/game_rules.md");
        setPreComment(toAddr(0x12524L), "trail shift i = 3..0: trail[i] = trail[i - 1]; trail[-1] is town (+3), so the old town -> trail[0]");
        setPreComment(toAddr(0x12464L), "BUG: lsr.w - soldiers10 > gold1000 wraps to ~8000 and the town can never win");
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
