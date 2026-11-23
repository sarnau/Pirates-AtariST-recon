// 0x2D312 (was ResetSoundLoopCounters): self-modifying sound data. The words at 0x2DABE, 0x2DB36 and 0x2DB9A are
// the last word of tune 17's three channels (gTune17_ch0..2) and hold FFC0 = "restart from the beginning".
// Writing 0 there turns them into "end of channel", so afterwards tune 17 plays once instead of looping.
//   InitSystem calls it once, as its last sound action (after StopCurrentSound). Until then tune 17, which the
//   resource preloader starts with PlaySelectedSound(4, 1) while nothing plays, loops; afterwards it is a
//   one-shot fanfare (Promote uses SelectSound(4, 1)). Nothing restores the FFC0 words.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyTune17Once extends GhidraScript {
    @Override public void run() throws Exception {
        long[] ends = {0x2DABEL, 0x2DB36L, 0x2DB9AL};
        for (int i = 0; i < ends.length; i++) {
            Address a = toAddr(ends[i]);
            currentProgram.getListing().clearCodeUnits(a, a.add(1), false);
            createData(a, UnsignedShortDataType.dataType);
            String name = "gTune17_ch" + i + "_end";
            Symbol s = getSymbolAt(a);
            if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(name, SourceType.USER_DEFINED);
            else createLabel(a, name, true, SourceType.USER_DEFINED);
            setEOLComment(a, "[SMC] FFC0 (restart: tune 17 loops); MakeTune17PlayOnce writes 0 (end of channel)");
        }
        Function f = getFunctionAt(toAddr(0x2D312L));
        f.setName("MakeTune17PlayOnce", SourceType.USER_DEFINED);
        f.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
            FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED);
        f.setComment("Replaces the final FFC0 (restart) opcode of tune 17's three channels with 0 (end), so tune 17 plays\n"
            + "once from now on. Called once at the end of InitSystem: during start-up the resource preloader loops tune 17\n"
            + "(PlaySelectedSound(4, 1)); afterwards it is the one-shot promotion fanfare. Never undone.");
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
