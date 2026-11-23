// void ExpeditionReport(void) 0x16DEA - end of a famous expedition. Retire calls it when gGameFlags bit 0 is set
// (ChooseFamousExpedition sets gGameFlags = 1), instead of RetirementReport.
//   level = min(idcvt(pow(ducvt(gPersonalGold10), 0.7) / dicvt(40)), 6)
//   text  = FormatCString(CSt#258[1] "Your share of the expedition's plunder is %u0 gold pieces. Your performance in
//           this voyage leaves you with a reputation as %s captain.", gPersonalGold10, CSt#258[level + 2])
//           (CSt#258[2..8]: "a cautious and cowardly" .. "a brave, bold, and fearless")
//   ShowTextWindowHandle(0x10, 0x68, text), WaitClickToContinue(0x60, 0xB0).
//   level 6 needs gPersonalGold10^0.7 >= 240, i.e. about 2500 gold10 (25,000 gold).
//
// Floating point: the compiler's doubles are DEC-style, not IEEE: sign bit 15, 8-bit exponent bias 128 in bits 14..7 of
//   the high word, mantissa with a hidden leading ".1" (dicvt 0x3149C: 1 -> 0x4080000000000000). The constant pushed
//   at 0x16DFE/0x16E04 is 0x40333333_33333333 = 0.7 (IEEE would read 19.2). Ghidra prints double literals as IEEE, so
//   they are wrong throughout this program (e.g. Retire's "-512.0" is -1.0 and "131072.0" is 2.0).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyExpeditionReport extends GhidraScript {
    @Override public void run() throws Exception {
        Function f = getFunctionAt(toAddr(0x16DEAL));
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        f.setComment("End of a famous expedition (Retire, gGameFlags bit 0): level = min(int(gPersonalGold10^0.7 / 40), 6);\n"
            + "CSt#258[1] 'Your share of the expedition's plunder is %u0 gold pieces ... reputation as %s captain.' with\n"
            + "gPersonalGold10 and CSt#258[level + 2] ('a cautious and cowardly' .. 'a brave, bold, and fearless').\n"
            + "Game rules, see analysis/game_rules.md");
        setPreComment(toAddr(0x16DFEL), "0x40333333_33333333 = 0.7 in the compiler's DEC-style double format (bias 128, hidden .1);\n"
            + "Ghidra's IEEE reading (19.2) is wrong. pow(gold10, 0.7) / 40.0");
        setPreComment(toAddr(0x16E44L), "level = min(level, 6) -> CSt#258[level + 2]");
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
