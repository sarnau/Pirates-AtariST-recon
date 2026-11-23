// ShowCityInfo 0x11A72: names the register values passed to FormatCString (CSt#0x83[0] "%c %s (%s) %h %d soldiers
// %d citizens %h %s"): colour = nation + 0x10 (%c text colour), soldiers = soldiers10 * 10, citizens = citizens100 * 100,
// gold1000 = city->gold1000 for the gold line "%u,000 gold". The stack locals were named by ApplyPersonalCityStatus.java.
// ExpeditionReport needs nothing more: its remaining undefined2 (and fortyLo) are halves of the 0.7 / 40.0 doubles.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyShowCityInfoRegs extends GhidraScript {
    @Override public void run() throws Exception {
        Function f = getGlobalFunctions("ShowCityInfo").get(0);
        String[][] ren = {{"iVar3", "citizens"}, {"iVar4", "soldiers"}, {"iVar5", "colour"}, {"uVar2", "gold1000"}};
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.List<HighSymbol> syms = new java.util.ArrayList<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols(); while (it.hasNext()) syms.add(it.next());
        int n = 0;
        for (String[] r : ren)
            for (HighSymbol h : syms)
                if (h.getName().equals(r[0])) { HighFunctionDBUtil.updateDBVariable(h, r[1], null, SourceType.USER_DEFINED); n++; }
        println("ShowCityInfo: " + n + " register values named");
    }
}
