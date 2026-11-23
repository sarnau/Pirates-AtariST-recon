// Sea group: locals and register values of the sea battle, encounter, capture and sprite/cursor helpers.
// Boarding:        fp-0x40 captainName[64] captain name or "the enemy" (CStL 0x8A #7); opponent = captain id or 4
// CaptureShip:     fp-0x5C tmp32 ulong: gold range (prosperity+64 >> 4) * gold, then a 16-bit random factor;
//                  fp-0x58 prices short[5] (all 0); fp-0x4E amounts ushort[5] TRADE_LEAVE: gold10, food, goods, cargo2,
//                  cannon pairs (guns/2); fp-0x44 shipWord[64] lower-cased ship type; fp-0x4 text Handle (captain
//                  "name and" line, then the ship list); newShip / savedSpare / slot / capacity / prisoner in registers
// SeaBattle:       fp-0x36 shipWord[32]; fp-0x16 windPos / fp-0xE enemyPos / fp-0x12 msgPos (DrawSeaBattlePanel);
//                  fp-0xA logType (AddLogEntry type: 6, 4 after a capture); fp-0x8 enemyName (CSt#11 index);
//                  fp-0x6 outcome (SeaBattleStatusMessage); fp-0x4 shipOrMsg (out of range: the lost ship index, else
//                  the CStrId); fp-0x2 result (1 after boarding won / capture)
// SeaBattleStep:   fp-0x4 savedSp (SP for SeaBattleStepExit); fp-0x6 / fp-0x8 exprTop / exprNext: the A4 soft-stack
//                  slots (A4 = fp-4) the engine code pushes and pops through
// StartSeaBattle:  fp-0xB2 localBlock (block when NULL); fp-0x12 windWord[8]; fp-0xA cannonReady min(cannon, men/4);
//                  fp-0x8 men = crew - 8*(ships-1); fp-0x6 windStrength rnd(3); fp-0x4 oldFlagship (never read);
//                  fp-0x2 flagship (menu pick swapped into ships[0])
// SeaEncounter:    fp-0x48 captain id; fp-0x46 pick (ship row 0..4, then CStr 156 menu pick, 0 after a captain);
//                  fp-0x44 word[64]; fp-0x4 text Handle (warning line, then "Hunter")
// DrawShipDamage:  fp-0x2A rect, fp-0x22 text[32], fp-0x2 level = damage/16 - 1
// DrawWindInfo:    fp-0x88 rect, fp-0x80 word[16], fp-0x70 fmt[112]
// GetSteeringInput:fp-0x8 mousePos, fp-0x4 dir
// MouseMoveDirection / SetCursorFromHeading / InitBattleStruct: fp-0x4 dir / pos / center Point
// RemoveShip:      fp-0x4C word[64]; fp-0xC share double shipPoints / fleetPoints; fp-0x4 food (foodTons:foodFrac);
//                  fp-0x2 shipPoints = type*2 + 2
// CheckCrewAndHold:fp-0x16 prices short[5], fp-0xC amounts ushort[5] (all 0, TRADE_OVERBOARD), fp-0x2 freeTons
// ShipPriceList:   fp-0x6C type (5 -> 8 before era 4), fp-0x6A factor (damage nibble, 10 - damage when selling),
//                  fp-0x64 list Handle, fp-0x60 fmt[32], fp-0x40 word[32], fp-0x20 damagedWord[32]
// ShipTypeName:    fp-0x2 nameIndex
// SpriteUpdateAttachment: fp-0x2 image MSprId
// DrawSprites:     fp-0x2 savedRight (dest.right while the frame is drawn)
// DrawMouseCursor: fp-0x4 leftMask, fp-0x2 rightMask (edge clip masks)
// Register names (renameAll): several typed stack locals are forwarded into registers by the decompiler, which then
// names the copy: StartSeaBattle menReady / cannonCount / picked, DrawShipDamage damageLevel, SeaBattle shipName / won.
// Reused registers (menu results, XbiosRandom values, FormatCString vararg halves, double halves) stay unnamed.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplySeaLocals extends GhidraScript {
    DataTypeManager dtm;
    DataType S = ShortDataType.dataType, US = UnsignedShortDataType.dataType, B = ByteDataType.dataType;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType handle = t("Handle"), point = t("Point"), rect = t("Rect"), cstr = t("CStrId"), mspr = t("MSprId");
        DataType block = t("SeaBattleBlock");
        Function f; StackFrame fr;
        // Register values: drop the ones this script named before, then rename them again from one decompile
        clean("Boarding", "opponent", "won");
        clean("CaptureShip", "newShip", "savedSpare", "capacity", "prisoner", "slot", "joiners");
        clean("SeaBattle", "i", "shipName", "won");
        clean("StartSeaBattle", "picked", "menReady", "cannonCount", "swap");
        clean("SeaEncounter", "missionTarget", "menuPick");
        clean("DrawShipDamage", "line", "damageLevel");
        clean("DrawWindInfo", "strengthText", "directionText", "width1", "width2");
        clean("GetSteeringInput", "none", "up", "down");
        clean("SetCursorFromHeading", "offset");
        clean("CheckCrewAndHold", "cursorLevel", "i");
        clean("ShipPriceList", "i", "ship", "price");
        clean("SpriteUpdateAttachment", "baseV", "xorFlag");
        clean("DrawSprites", "savedPort");
        clean("DrawMouseCursor", "screen", "rowsLeft");

        f = fn("Boarding"); fr = f.getStackFrame();
        set(fr, -0x44, "captainName", chars(64), "captain name, or CStL 0x8A #7");

        f = fn("CaptureShip"); fr = f.getStackFrame();
        set(fr, -0x60, "tmp32", UnsignedLongDataType.dataType, "gold range ((prosperity+64)>>4)*gold, then a 16-bit random factor");
        set(fr, -0x5c, "prices", arr(S, 5), "TradeScreen prices, all 0");
        set(fr, -0x52, "amounts", arr(US, 5), "TRADE_LEAVE amounts: gold10, food, goods, cargo2, cannon pairs");
        set(fr, -0x48, "shipWord", chars(64), "lower-cased ship type name");
        set(fr, -0x08, "text", handle, "captain 'name and' line, then the ship list");

        f = fn("SeaBattle"); fr = f.getStackFrame();
        set(fr, -0x3a, "shipWord", chars(32), "lost ship's type, lower-cased");
        set(fr, -0x1a, "windPos", point, "DrawSeaBattlePanel playerPos: wind info centre");
        set(fr, -0x16, "msgPos", point, "DrawSeaBattlePanel msgPos");
        set(fr, -0x12, "enemyPos", point, "DrawSeaBattlePanel enemyPos");
        set(fr, -0x0e, "logType", B, "AddLogEntry type: 6, 4 after a capture");
        set(fr, -0x0c, "enemyName", B, "ShipTypeName of the enemy");
        set(fr, -0x0a, "outcome", S, "SeaBattleStatusMessage: 5 contact, 6 range, 8 sunset, 9 strikes, -1 / -2 sunk");
        set(fr, -0x08, "shipOrMsg", cstr, "out of range: the lost ship index (0xFFFF none), else the CStrId");
        set(fr, -0x06, "result", S, "1 after a won boarding / capture");

        f = fn("SeaBattleStep"); fr = f.getStackFrame();
        set(fr, -0x08, "savedSp", new PointerDataType(B), "SP at entry, for SeaBattleStepExit");
        set(fr, -0x0a, "exprTop", US, "A4 soft-stack slot fp-6 (first push)");
        set(fr, -0x0c, "exprNext", US, "A4 soft-stack slot fp-8 (second push)");

        f = fn("StartSeaBattle"); fr = f.getStackFrame();
        set(fr, -0xb6, "localBlock", block, "used when battle == NULL");
        set(fr, -0x16, "windWord", chars(8), "CSt wind strength word");
        set(fr, -0x0e, "cannonReady", US, "min(cannon, men / 4)");
        set(fr, -0x0c, "men", S, "crew - 8 * (shipCount - 1)");
        set(fr, -0x0a, "windStrength", S, "rnd(3)");
        set(fr, -0x08, "oldFlagship", S, "ships[0] before the swap, never read");
        set(fr, -0x06, "flagship", S, "menu pick, swapped into ships[0]");

        f = fn("SeaEncounter"); fr = f.getStackFrame();
        set(fr, -0x4c, "captain", US, "gEncounterCaptain candidate");
        set(fr, -0x4a, "pick", US, "ship row 0..4, then the CStr 156 menu pick (0 after a captain)");
        set(fr, -0x48, "word", chars(64), "nation / ship / fame words");
        set(fr, -0x08, "text", handle, "warning line, then the 'Hunter' word (or NULL)");

        f = fn("DrawShipDamage"); fr = f.getStackFrame();
        set(fr, -0x2e, "rect", rect, "line background");
        set(fr, -0x26, "text", chars(32), "CSt# 0x17 damage line");
        set(fr, -0x06, "level", S, "damage / 16 - 1 (line min(level, 2))");

        f = fn("DrawWindInfo"); fr = f.getStackFrame();
        set(fr, -0x8c, "rect", rect, "line background, x 20..300");
        set(fr, -0x84, "word", chars(16), "strength word (capitalised), then direction");
        set(fr, -0x74, "fmt", chars(112), "CStL 0x8A #8 / #9 format");

        f = fn("GetSteeringInput"); fr = f.getStackFrame();
        set(fr, -0x0c, "mousePos", point, "where the mouse is put");
        set(fr, -0x08, "dir", point, "steering result");

        f = fn("MouseMoveDirection"); fr = f.getStackFrame();
        set(fr, -0x08, "dir", point, "-1/0/+1 per axis");
        f = fn("SetCursorFromHeading"); fr = f.getStackFrame();
        set(fr, -0x08, "pos", point, "(160 + SinMul, 100 + CosMul)");
        f = fn("InitBattleStruct"); fr = f.getStackFrame();
        set(fr, -0x08, "center", point, "(160, 100)");

        f = fn("RemoveShip"); fr = f.getStackFrame();
        set(fr, -0x50, "word", chars(64), "difficulty article");
        set(fr, -0x10, "share", DoubleDataType.dataType, "shipPoints / fleetPoints");
        set(fr, -0x08, "food", US, "foodTons:foodFrac");
        set(fr, -0x06, "shipPoints", US, "type * 2 + 2");

        f = fn("CheckCrewAndHold"); fr = f.getStackFrame();
        set(fr, -0x1a, "prices", arr(S, 5), "all 0");
        set(fr, -0x10, "amounts", arr(US, 5), "all 0, TRADE_OVERBOARD");
        set(fr, -0x06, "freeTons", S, "fleetPoints*10 - cargo2 - goods - food - cannon/2");

        f = fn("ShipPriceList"); fr = f.getStackFrame();
        set(fr, -0x70, "type", B, "ship type & 7; 5 shown as 8 before era 4");
        set(fr, -0x6e, "factor", S, "damage nibble; 10 - damage when selling (mode 0)");
        set(fr, -0x68, "list", handle, "the menu text");
        set(fr, -0x64, "fmt", chars(32), "CStL 0x88 #3 / #4 line format");
        set(fr, -0x44, "word", chars(32), "header lines, ship type name");
        set(fr, -0x24, "damagedWord", chars(32), "CSt#11 #10 or empty");

        f = fn("ShipTypeName"); fr = f.getStackFrame();
        set(fr, -0x06, "nameIndex", B, "type & 7; 5 -> 8 before era 4");

        f = fn("SpriteUpdateAttachment"); fr = f.getStackFrame();
        set(fr, -0x06, "image", mspr, "0x100/0x200 + gSteerDir, or 0x100");

        f = fn("DrawSprites"); fr = f.getStackFrame();
        set(fr, -0x06, "savedRight", S, "dest.right while the frame is drawn");

        f = fn("DrawMouseCursor"); fr = f.getStackFrame();
        set(fr, -0x08, "leftMask", US, "left-edge clip mask (gLeftEdgeMask) or 0xFFFF");
        set(fr, -0x06, "rightMask", US, "right-edge clip mask (gRightEdgeMask) or 0xFFFF");
        // Register values, all names from one decompile per function (stack locals the decompiler forwards too)
        renameAll(fn("Boarding"), "uVar1", "opponent", "sVar2", "won");
        renameAll(fn("CaptureShip"), "SVar4", "newShip", "SVar5", "savedSpare", "pCVar12", "prisoner",
                  "uVar10", "capacity");
        renameAll(fn("SeaBattle"), "iVar3", "i", "uVar1", "shipName", "sVar2", "won");
        renameAll(fn("StartSeaBattle"), "iVar1", "menReady", "uVar5", "cannonCount", "sVar6", "picked", "SVar2", "swap");
        renameAll(fn("SeaEncounter"), "bVar2", "missionTarget", "sVar6", "menuPick");
        renameAll(fn("DrawShipDamage"), "iVar1", "damageLevel");
        renameAll(fn("DrawWindInfo"), "h", "strengthText", "h_00", "directionText", "sVar3", "width1", "sVar4", "width2");
        renameAll(fn("GetSteeringInput"), "PVar1", "none", "PVar2", "up", "PVar3", "down");
        renameAll(fn("SetCursorFromHeading"), "sVar1", "offset");
        renameAll(fn("CheckCrewAndHold"), "sVar1", "cursorLevel");
        renameAll(fn("ShipPriceList"), "uVar5", "i", "pSVar6", "ship", "uVar4", "price");
        renameAll(fn("SpriteUpdateAttachment"), "uVar1", "baseV", "iVar3", "xorFlag");
        renameAll(fn("DrawSprites"), "pGVar4", "savedPort");
        renameAll(fn("DrawMouseCursor"), "puVar9", "screen", "iVar8", "rowsLeft");
        println("Sea locals typed");
    }
    void clean(String fname, String... names) throws Exception {
        Function f = fn(fname);
        for (Variable v : f.getLocalVariables())
            if (!v.isStackVariable() && java.util.Arrays.asList(names).contains(v.getName())) f.removeVariable(v);
    }
    /** pairs: generated name, new name; all looked up in one decompile so the numbering cannot shift */
    void renameAll(Function f, String... pairs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Map<String, HighSymbol> m = new java.util.HashMap<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); m.put(h.getName(), h); }
        for (int i = 0; i < pairs.length; i += 2) {
            HighSymbol h = m.get(pairs[i]);
            if (h == null) { if (!m.containsKey(pairs[i + 1])) println(f.getName() + ": " + pairs[i] + " not found"); continue; }
            HighFunctionDBUtil.updateDBVariable(h, pairs[i + 1], null, SourceType.USER_DEFINED);
        }
    }
    Function fn(String n) { return getGlobalFunctions(n).get(0); }
    DataType chars(int n) { return new ArrayDataType(CharDataType.dataType, n, 1); }
    DataType arr(DataType e, int n) { return new ArrayDataType(e, n, e.getLength()); }
    DataType t(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        for (DataType d : l) if (d.getCategoryPath().getPath().startsWith("/Pirates")) return d;
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    void renameHigh(Function f, String from, String to) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) {
            HighSymbol h = it.next();
            if (h.getName().equals(from)) { HighFunctionDBUtil.updateDBVariable(h, to, null, SourceType.USER_DEFINED); return; }
        }
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception(name + ": offset " + off + " inside " + v.getName());
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }
}
