// TradeLoop 0x22964, DrawTradeScreen 0x22312 and the trade-screen helpers (run ApplyTradeScreen.java first).
// Row index i of amounts[] / prices[] / have[]: 0 gold10, 1 food tons (crew in party mode), 2 goods, 3 cargo2
// (gCargo2Name), 4 cannon pairs (shown x2), 5 food (party mode only). amounts[] = the other side (town stock,
// captured ship, loot, other party); prices[] per unit (gold10). Party mode also uses amounts[6] (the other party's
// free hold) and returns the player's free hold in prices[6].
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyTradeLoop extends GhidraScript {
    DataTypeManager dtm;

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType d : l) if (!(d instanceof Pointer)) return d;
        throw new Exception(n + " missing");
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType, ushortT = UnsignedShortDataType.dataType, voidT = VoidDataType.dataType;
        DataType shortP = new PointerDataType(shortT, 4, dtm), ushortP = new PointerDataType(ushortT, 4, dtm);
        DataType mode = findType("TradeMode"), ev = findType("EventRecord"), handle = findType("Handle"), pt = findType("Point");
        DataType charP = new PointerDataType(CharDataType.dataType, 4, dtm);

        sig(0x22964L, "TradeLoop", voidT, "Exchange loop. have[] = the player's side (gParty food / crew, goods, cargo2, "
            + "cannon / 2); holdFree = fleetPoints * 10 - goods - cargo2 - cannon / 2 - food. Mouse on a row's arrows "
            + "(TradeHitTest): left arrow takes one unit from the other side (needs price <= gold10, stock, holdFree > 0; "
            + "party mode: food not below its start), right arrow gives one back (needs the other side's gold, and in "
            + "party mode amounts[6] free hold); holding repeats with a delay falling from 20 VBLs, a single click moves "
            + "the maximum. Gold moves with the price. The single button ends it: gParty food / goods / cargo2 / cannon "
            + "are stored (capped 255) and amounts[0] = the other side's gold (party mode: prices[6] = holdFree).",
            "amounts", ushortP, "prices", shortP);
        sig(0x22312L, "DrawTradeScreen", voidT, "Draws the exchange screen: column titles gPlayerName / CSt#29[mode] "
            + "(party mode: CSt#29[4] 'Main party' and [2]), 'Price' column when prices[0] != 0; with free gold "
            + "(gTradeNoFreeGold == 0) the line 'N gold pieces plundered!' is drawn, the gold added to gParty.gold10 "
            + "(meant to cap at 65535, but the 16-bit add wraps) and amounts[0] cleared. Rows (CSt#18): Gold, Food (party: Men), Goods, cargo2 name, Cannon, "
            + "(party: Food in days); 'Space in hold:'; arrows; the single button (CStr 67).",
            "mode", mode, "amounts", ushortP, "prices", shortP);
        sig(0x23054L, "TradeHitTest", shortT, "Hit test of the arrow column x 138..151 for rows 1..4 (y = (r + 2) * 8 + 5, "
            + "or (r + 1) * 8 + 5 when there is no free-gold line and not party mode, matching DrawTradeRowValues). "
            + "*row = the row (party mode +1: 2 goods .. 5 food, so the crew row cannot be traded), *dir = -1 on the "
            + "left 8 pixels (take from the other side), +1 on the right (give). Returns *dir, or 0 when no row is hit "
            + "(*row = *dir = 0).", "row", shortP, "dir", shortP);
        sig(0x2310AL, "DrawTradeGold", voidT, "Draws both gold amounts, 6 characters each (FormatUnsigned6 puts a "
            + "fixed '0' in the last place, so gold10 shows as gold): playerGold at x 46, otherGold at x 140, y 25 (17 "
            + "without the free-gold line).", "playerGold", ushortT, "otherGold", ushortT);
        sig(0x23194L, "DrawTradeRowValues", voidT, "Draws one row's numbers on y = (line + 2) * 8 + 9 (4 digits, "
            + "FormatSigned4): have at x 62, other at x 156 and, when prices != NULL and prices[0] != 0, the price "
            + "prices[line + 1] * 10 (gold10 -> gold) at x 222. prices[line + 1] is only the right row without the "
            + "free-gold line, which never coexists with prices (free gold needs prices[0] == 0).", "line", shortT, "have", shortT, "other", shortT, "prices", shortP);
        sig(0x23284L, "DrawTradeAllValues", voidT, "Redraws the numbers: rows 1..4 (party mode 1..5) via DrawTradeRowValues "
            + "(cannon pairs doubled for the display and halved again), on line row - 1 unless the free-gold line is "
            + "shown. Party mode adds line 5 = food in days, food * 256 / crew for both parties (amounts[1] = the other "
            + "party's crew), and the other party's free hold amounts[6] at x 180. holdFree is drawn at x 104 on the "
            + "'Space in hold:' line (y 72, 64 without the free-gold line, 76 in party mode).",
            "have", ushortP, "amounts", ushortP, "prices", shortP, "holdFree", shortT);
        sig(0x22898L, "DrawTradeRowLabel", voidT, "Draws a row's name at x 6, y = line * 8 + 9; with units the word "
            + "CSt#18[9] 'tons' after both columns (x 96 and 190; DrawTradeScreen passes 0 for cannon and for the men row "
            + "in party mode); with priceColumn CSt#18[8] 'pieces' at x 256 (gold pieces per unit).", "line", shortT, "label", charP, "priceColumn", shortT, "units", shortT);
        sig(0x2227CL, "DrawTradeArrows", voidT, "Draws the 2-character arrow box of one row in colour 1 at x 137, "
            + "y = line * 8 + 9: gTradeArrowGlyphs[arrow] (font chars 0xFC 0xFD, boxed left / right arrow; DrawTradeScreen "
            + "always passes arrow 0). With lastLine the box's bottom edge (gTradeArrowEdge, chars 0xFE 0xFF) goes on the "
            + "next line. Restores colour 9.", "line", shortT, "arrow", shortT, "lastLine", shortT);

        sig(0x233EEL, "FormatUnsigned6", voidT, "Writes value into buf as exactly 6 characters, no terminator: buf[5] is "
            + "always '0' (so a gold10 value reads as gold), the digits of value go right-aligned into buf[0..4], the rest "
            + "is filled with 0xCA (blank glyph). value 0 gives '     0'.", "value", ushortT, "buf", charP);
        sig(0x2344AL, "FormatSigned4", voidT, "Writes value into buf as exactly 4 characters, no terminator: right-aligned "
            + "digits, '-' before negative numbers, blanks (0xCA) in front. Values above 9999 show as 9999, below -999 "
            + "as -999.", "value", shortT, "buf", charP);
        Function tl = getFunctionAt(toAddr(0x22964L));
        StackFrame fr = tl.getStackFrame();
        local(fr, -0x12, "have", new ArrayDataType(ushortT, 6, 2, dtm));
        local(fr, -0x14, "otherGold", ushortT);
        local(fr, -0x06, "holdFree", shortT);
        local(fr, -0x16, "row", shortT);
        local(fr, -0x18, "dir", shortT);
        local(fr, -0x1A, "repeatDelay", shortT);
        local(fr, -0x1C, "changed", shortT);
        local(fr, -0x20, "until", UnsignedLongDataType.dataType);
        local(fr, -0x24, "where", pt);

        rename(0x23054L, new String[][]{{"local_10", "arrowRect"}, {"local_8", "mouse"}});
        rename(0x23284L, new String[][]{{"acStack_c", "text"}, {"v", "y"}});
        rename(0x23194L, new String[][]{{"acStack_c", "text"}});
        rename(0x22898L, new String[][]{{"auStack_14", "word"}});
        glob(0x376BEL, "gTradeArrowGlyphs", new ArrayDataType(CharDataType.dataType, 2, 1, dtm), "font chars 0xFC 0xFD: boxed left / right arrow");
        glob(0x376C0L, "gTradeArrowEdge", new ArrayDataType(CharDataType.dataType, 2, 1, dtm), "font chars 0xFE 0xFF: bottom edge of the arrow box");
        glob(0x3E496L, "gEvent", ev, "event record filled by GetNextEventHotkeys(-1, &gEvent) in the menu / trade loops");
        glob(0x3A47EL, "gCargo2Name", handle, "CStr handle of the second cargo: 75 Hides (era < 2), 76 Tobacco (2-3), 77 Sugar (>= 4)");
        Symbol s = getSymbolAt(toAddr(0x3E4FAL));
        if (s == null || s.getName().startsWith("DAT_")) createLabel(toAddr(0x3E4FAL), "gPlayerName", true, SourceType.USER_DEFINED);
        println("0x3e4fa: " + getSymbolAt(toAddr(0x3E4FAL)).getName());
    }

    void rename(long addr, String[][] names) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        for (Variable v : f.getLocalVariables())
            for (String[] n : names)
                if (v.getName().equals(n[0])) { v.setName(n[1], SourceType.USER_DEFINED); println(f.getName() + ": " + n[0] + " -> " + n[1]); }
    }

    void local(StackFrame fr, int off, String name, DataType t) throws Exception {
        for (int o = off; o < off + t.getLength(); o++) {
            Variable w = fr.getVariableContaining(o);
            if (w != null) fr.clearVariable(w.getStackOffset());
        }
        Variable v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        println("TradeLoop local " + v.getName() + " " + v.getDataType().getName() + " @ " + v.getStackOffset());
    }

    void glob(long a, String name, DataType t, String c) throws Exception {
        clearListing(toAddr(a), toAddr(a + t.getLength() - 1));
        createData(toAddr(a), t);
        createLabel(toAddr(a), name, true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(a), c);
        println(Long.toHexString(a) + " " + name + " : " + t.getName());
    }

    void sig(long addr, String name, DataType ret, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        if (comment != null) {
            // keep only the older "Named:" / "Game rules" lines, replace any earlier comment of this script
            StringBuilder keep = new StringBuilder();
            String old = f.getComment();
            if (old != null) {
                boolean on = false;
                for (String line : old.split("\n")) {
                    if (line.startsWith("Named:") || line.startsWith("Game rules")) on = true;
                    if (on) keep.append("\n").append(line);
                }
            }
            f.setComment(comment + keep);
        }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
