// The two-column exchange screen (game_rules.md 1.2): TradeScreen 0x2214e, DrawTradeScreen 0x22312, TradeLoop 0x22964.
//   amounts[5] / prices[5]: gold10, food, goods, cargo2, cannon. Title words from CSt#29.
//   TradeMode: -1 divide / join party (DivideParty), 0 merchant (VisitMerchant), 1 overboard (CheckCrewAndHold,
//   RejoinParty), 2 leave behind / captured ship (CaptureShip, RejoinParty), 3 plunder (SackTown).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyTradeScreen extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        EnumDataType e = new EnumDataType(cat, "TradeMode", 2);
        e.add("TRADE_PARTY", 0xFFFF, "-1: divide / join party (two parties, extra crew row)");
        e.add("TRADE_MERCHANT", 0, "buy / sell at a merchant");
        e.add("TRADE_OVERBOARD", 1, "throw cargo overboard");
        e.add("TRADE_LEAVE", 2, "leave behind / take from a captured ship");
        e.add("TRADE_PLUNDER", 3, "loot of a sacked town (prices 0)");
        e.setDescription("TradeScreen mode; CSt#29[mode] is the right-hand column title");
        DataType mode = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
        DataType amP = new PointerDataType(UnsignedShortDataType.dataType, 4, dtm);
        DataType prP = new PointerDataType(ShortDataType.dataType, 4, dtm);
        DataType voidT = VoidDataType.dataType;

        sig(0x2214EL, "TradeScreen", "Exchange screen: window (4,0)-(315,86) (107 high in party mode, 80 when there is no "
            + "free gold line), framed, then draws in a copy of gThePort with the origin at the window's inner corner: "
            + "DrawTradeScreen(mode, amounts, prices), TradeLoop(amounts, prices). Free gold (prices[0] == 0, "
            + "amounts[0] != 0, not party mode) is paid out at once ('N gold pieces plundered!', gold10 meant to cap at 65535 but the 16-bit add wraps).",
            "mode", mode, "amounts", amP, "prices", prP);
        sig(0x22312L, "DrawTradeScreen", null, "mode", mode, "amounts", amP, "prices", prP);
        sig(0x22964L, "TradeLoop", null, "amounts", amP, "prices", prP);

        Function f = getFunctionAt(toAddr(0x2214EL));
        StackFrame fr = f.getStackFrame();
        DataType gp = null;
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes("GrafPort", l);
        for (DataType d : l) if (!(d instanceof Pointer)) gp = d;
        if (gp == null || gp.getLength() != 0x20) throw new Exception("GrafPort missing");
        for (int o = -0x30; o < -0x30 + 0x20; o++) {
            Variable w = fr.getVariableContaining(o);
            if (w != null) fr.clearVariable(w.getStackOffset());
        }
        Variable v = fr.createVariable("port", -0x30, gp, SourceType.USER_DEFINED);
        println("TradeScreen local " + v.getName() + " " + v.getDataType().getName() + " @ " + v.getStackOffset());

        setPreComment(toAddr(0x221E6L), "savedPort = gThePort; port = *gThePort (8 longs copied backwards with dbf); "
            + "gThePort = &port: the screen draws in a private copy of the port.");
        glob(0x3A48CL, "gTradePartyMode", "TradeScreen mode == -1 (divide / join party)");
        glob(0x37E3EL, "gTradeNoFreeGold", "1 unless the screen pays out free gold (prices[0] == 0, amounts[0] != 0, not party mode)");
    }

    void glob(long a, String name, String c) throws Exception {
        clearListing(toAddr(a), toAddr(a));
        createData(toAddr(a), UnsignedCharDataType.dataType);
        createLabel(toAddr(a), name, true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(a), c);
        println(Long.toHexString(a) + " " + name);
    }

    void sig(long addr, String name, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(VoidDataType.dataType);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        if (comment != null) {
            String old = f.getComment();
            if (old == null || !old.contains(comment.substring(0, 25))) f.setComment(comment + (old == null ? "" : "\n" + old));
        }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
