// 'PalC' resource: colour variants of an Anim picture (same id, AnimId), read by LoadPalC 0x24206.
//   Two PalCGroups back to back, each { short count; PalCEntry entries[count] } with
//   PalCEntry { short index; ushort colours[5] } (12 bytes): palette index and its 5 alternative ST colours.
//   Group A is applied with variantA, group B with variantB (ApplyPalCVariant: variant 0 = random 1..5).
//   Group B starts at &groupA.entries[groupA.count] and may be empty (count 0: map, reunions, Spaniard, town).
// Checked against all 17 PalC files (APIRATES 3, BPIRATES 14): the two groups consume each file exactly
// (16 .. 88 bytes).
// PalCResource models the fixed start: groupA (PalCGroup, its entries[1] stands for the variable list); Ghidra cannot
// place groupB at a variable offset. LoadPalC's resource handle is typed PalCResource **.
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyPalC extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType group = dtm.getDataType(cat, "PalCGroup");
        if (group == null) throw new Exception("PalCGroup missing");

        StructureDataType s = new StructureDataType(cat, "PalCResource", 0, dtm);
        s.setPackingEnabled(false);
        s.add(group, group.getLength(), "groupA",
            "applied with variantA; groupB { short count; PalCEntry entries[count] } follows at &groupA.entries[groupA.count]");
        s.setDescription("'PalC' resource (id = AnimId): two PalCGroups back to back, 16..88 bytes - ApplyPalC.java");
        DataType res = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        DataType handle = new PointerDataType(new PointerDataType(res, 4, dtm), 4, dtm);

        Function f = getGlobalFunctions("LoadPalC").get(0);
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        HighFunction hf = d.decompileFunction(f, 60, monitor).getHighFunction();
        boolean done = false;
        for (Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols(); it.hasNext(); ) {
            HighSymbol hs = it.next();
            if (!hs.getName().equals("theResource") && !hs.getName().equals("res")) continue;   // "res" on a re-run
            HighFunctionDBUtil.updateDBVariable(hs, "res", handle, SourceType.USER_DEFINED);
            done = true;
        }
        d.dispose();
        if (!done) throw new Exception("LoadPalC: local theResource not found");
        println("PalCResource; LoadPalC: PalCResource **res");
    }
}
