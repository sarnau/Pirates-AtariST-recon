// VisitMerchant 0x10602 locals (game_rules.md 1.1 / 1.3), from the stack accesses:
//   fp-0x6A amounts[5]  ushort: TradeScreen amounts - 0 merchant gold10 (stock * 15, max 2500, or gMerchantGold),
//                       1 food, 2 goods, 3 cargo2, 4 cannon (always 0: the town sells no cannon). Ghidra had split off [4].
//   fp-0x60 prices[8]   ushort: first ShipPriceList's per-ship sale / repair prices (up to 8 ships), then the 5 trade
//                       prices (0 = 1, food c/50 + 3, goods / cargo2 c/50 + 2, halved + 1 when cheap, doubled when dear,
//                       4 = 5 per cannon pair).
//   fp-0x50 message[64] the shipwright's "sold" / "repaired" text (CStL#0x88 5 / 6)
//   fp-0x10 damagedShips, fp-0xE choice (1-based menu pick, 0 = done), fp-0xC menu (ShipPriceList handle),
//   fp-0x6C goldBefore  gold10 before TradeScreen (|change| > 20 -> prosperity * 19 / 20 + 12, max 255)
//   fp-0x8  priceBase   double: prosperity * (6 + |6 - gMonth|) / 6
// ShipPriceList(short mode, long) 0x10B3C: the second parameter is that ushort *prices it fills.
// The remaining undefined2 temporaries are halves of doubles pushed between the MWC float helper calls (a decompiler
// artifact of the stack-passed doubles; switching the helpers to __stdcall made it worse), not variables.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import ghidra.app.decompiler.*;
import ghidra.program.model.pcode.*;

public class ApplyVisitMerchantLocals extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        Function f = getGlobalFunctions("VisitMerchant").get(0);
        StackFrame fr = f.getStackFrame();
        // Ghidra stack offsets are fp offsets - 4 (local_6e = fp-0x6A)
        Variable v66 = fr.getVariableContaining(-0x66);
        if (v66 != null && v66.getStackOffset() == -0x66) fr.clearVariable(-0x66);
        set(fr, -0x6e, "amounts", new ArrayDataType(UnsignedShortDataType.dataType, 5, 2), "TradeScreen amounts: 0 merchant gold10, 1 food, 2 goods, 3 cargo2, 4 cannon (0)");
        set(fr, -0x64, "prices", new ArrayDataType(UnsignedShortDataType.dataType, 8, 2), "ShipPriceList per-ship prices, then the 5 trade prices");
        set(fr, -0x54, "message", new ArrayDataType(CharDataType.dataType, 64, 1), "shipwright sold / repaired text");
        set(fr, -0x14, "damagedShips", ShortDataType.dataType, null);
        set(fr, -0x12, "choice", ShortDataType.dataType, "1-based menu pick, 0 = done");
        set(fr, -0x10, "menu", dtm.getDataType("/Pirates/Handle") != null ? dtm.getDataType("/Pirates/Handle") : findHandle(dtm), "ShipPriceList menu text");
        for (int o : new int[]{-8, -4}) {   // stale undefined4 halves of the double
            Variable u = fr.getVariableContaining(o);
            if (u != null && u.getStackOffset() == o && u.getDataType() instanceof Undefined) fr.clearVariable(o);
        }
        Variable gb = fr.getVariableContaining(-0x70);   // the decompiler reads gold10 from the register copy (named below)
        if (gb != null && gb.getStackOffset() == -0x70) fr.clearVariable(-0x70);
        set(fr, -0x0c, "priceBase", DoubleDataType.dataType, "prosperity * (6 + |6 - gMonth|) / 6");

        // The decompiler keeps its own names for the double (dStack_c) and the register copy of gold10 (uVar1):
        // name them through the high function.
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        java.util.List<HighSymbol> syms = new java.util.ArrayList<>(); while (it.hasNext()) syms.add(it.next());
        for (HighSymbol h : syms) {
            if (h.getName().equals("dStack_c"))
                HighFunctionDBUtil.updateDBVariable(h, "priceBase", DoubleDataType.dataType, SourceType.USER_DEFINED);
            else if (h.getName().equals("uVar1") && h.getDataType().getLength() == 2)
                HighFunctionDBUtil.updateDBVariable(h, "goldBefore", UnsignedShortDataType.dataType, SourceType.USER_DEFINED);
        }
        Function sp = getGlobalFunctions("ShipPriceList").get(0);
        Parameter p = sp.getParameter(1);
        p.setDataType(new PointerDataType(UnsignedShortDataType.dataType), SourceType.USER_DEFINED);
        p.setName("prices", SourceType.USER_DEFINED);
        p.setComment("filled per ship: sale (10 - damage) * (type + 1) * 5 or repair damage * (type + 1) * 5, gold10");
        println("VisitMerchant locals typed; ShipPriceList(short mode, ushort *prices)");
    }
    DataType findHandle(DataTypeManager dtm) {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes("Handle", l);
        return l.isEmpty() ? new PointerDataType() : l.get(0);
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception("offset " + off + " inside " + v.getName());
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        if (cmt != null) v.setComment(cmt);
    }
}
