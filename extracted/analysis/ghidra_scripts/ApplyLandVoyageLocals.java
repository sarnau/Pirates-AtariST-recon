// Locals of the land battle, melee, map voyage, sun sight, calendar and map-drawing functions.
// Offsets below are Ghidra stack offsets (fp offset - 4). Typed stack locals are often forwarded through
// registers by the decompiler; those single-purpose copies are named with ren() (first-use address + storage):
// e.g. LandBattleStep startVbl / slot / unitIdx / enemyEnd, SunSightLoop sunRand / horizonRand / horizon / partyY,
// TakeSunSight lat / latStr, MonthlyUpdate / ShowSilverTrain / ShowTreasureFleet h (text handle, reused).
// LandBattle:    result (-1 = keep running, then 1 victory / 0 defeat), i (sprite loop), playerMoraleRect
//                (72,178)-(167,186), enemyMoraleRect (168,178)-(304,186), terrainRect (72,186)-(304,194), text[32]
// LandBattleStep: nextVbl (gVblCount + 15 frame pacing), unitPtr (&gLandUnits[unitIdx] for the write-back),
//                steer (GetSteeringInput(3)), lastEnemy (last index of the opposing side, first | 3),
//                savedSpriteAttr[8] (gSpriteAttr saved around the explosion frames)
// DrawLandBattlePanel: label[32] (CSt#141 / CSt#25 line)
// Melee:         labelFmt[64] (CSt#MELEE_LABELS[0] title format); crc (tamper-check CRC16)
// MeleeSetup:    moraleRect (96,174)-(256,181), text[32]
// MeleeStep:     tmp (reused: joystick bits, far flag, x step, AI command), aiDelay (RandomMod(15 - 3 * skill):
//                how many history slots back the opponent copies the player's moves)
// MapVoyageEngine: tmp / tmp2 (reused scratch words: heading delta, scroll offsets, onLand, storm distance)
// SailVoyage:    mousePt (160,100) recentring point
// VoyageEvent:   centre (160,80), savedMouse, level (SeaEncounter out -> StartSeaBattle)
// SunSightLoop:  sunX0 (142 + rand % 30), horizonY (70 + rand % 12), gaugeX (140, 110..238),
//                gaugeY (130, 116..137), frame (0..1024), latBase ((1482 - 4 * gParty.y) / 49),
//                sunPhase (frame - 511), cloudX[8] (slots 2..6 used), steer (GetSteeringInput h / v)
// TakeSunSight:  boxHeight (28, 36 with the longitude line), lonLen, lonWidth, box, lonText, latText,
//                lonHandle, latHandle
// NearestTown:   best (index returned; uninitialised when count == 0)
// PlacePartyNextToTown: town (param), result (1 = no sea point), seaX, seaY
// AdvanceDays:   message (CStr warning id)
// AdvanceTreasureRoute: townIdx (route[stop], -1 at the end)
// MonthlyUpdate: monthName[16], caption (Handle)
// InitSchedules: routePos (fleet, then train route position), logDay (day of the next log entry)
// ShowSilverTrain / ShowTreasureFleet: endName[16] (CSt#TREASURE_LOCATION[2] / [1]), fmt[64] ([0]), text (Handle)
// DrawMapCell:   tile (current tile char)
// DrawScreenTiles: title[32], savedPort, port (offscreen GrafPort), quadRect
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyLandVoyageLocals extends GhidraScript {
    DataTypeManager dtm;
    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType handle = findType("Handle");
        DataType point = findType("Point");
        DataType rect = findType("Rect");
        DataType port = findType("GrafPort");
        DataType cstr = findType("CStrId");
        DataType city = findType("City");
        DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType;
        DataType charp = new PointerDataType(CharDataType.dataType);

        Function f = fn("LandBattle"); StackFrame fr = f.getStackFrame();
        set(fr, -0x06, "result", sh, "-1 while running; 1 victory, 0 defeat (returned)");
        set(fr, -0x08, "i", sh, "sprite resource loop index");
        set(fr, -0x28, "text", chars(32), "morale / terrain word");
        set(fr, -0x30, "playerMoraleRect", rect, "(72,178)-(167,186)");
        set(fr, -0x38, "enemyMoraleRect", rect, "(168,178)-(304,186)");
        set(fr, -0x40, "terrainRect", rect, "(72,186)-(304,194)");
        ren(f, "15468:D0w:2:morale");

        f = fn("LandBattleStep"); fr = f.getStackFrame();
        set(fr, -0x06, "lastEnemy", us, "last unit index of the opposing side (first | 3)");
        set(fr, -0x0a, "steer", point, "GetSteeringInput(3)");
        set(fr, -0x0e, "unitPtr", new PointerDataType(VoidDataType.dataType), "&gLandUnits[unitIdx], for the write-back");
        set(fr, -0x12, "nextVbl", UnsignedLongDataType.dataType, "gVblCount + 15: frame pacing");
        set(fr, -0x1a, "savedSpriteAttr", bytes(8), "gSpriteAttr saved around the explosion frames");
        ren(f, "15e04:D5w:2:unitIdx", "15cd4:HASH:4:startVbl", "160e4:HASH:4:slot", "16308:HASH:2:enemyEnd", "15f56:D0:4:input");

        f = fn("DrawLandBattlePanel"); fr = f.getStackFrame();
        set(fr, -0x2c, "label", chars(32), "CSt#141 / CSt#25 text");
        ren(f, "1575c:D0w:2:menWidth");

        f = fn("Melee"); fr = f.getStackFrame();
        set(fr, -0x4e, "labelFmt", chars(64), "CSTL_MELEE_LABELS[0]: title format");
        ren(f, "212d0:D0w:2:crc");

        f = fn("MeleeSetup"); fr = f.getStackFrame();
        set(fr, -0xc4, "text", chars(32), "label / weapon / morale word");
        set(fr, -0xcc, "moraleRect", rect, "(96,174)-(256,181): morale words cleared each event 4");
        ren(f, "219f4:D7w:2:i");

        f = fn("MeleeStep"); fr = f.getStackFrame();
        set(fr, -0x0a, "tmp", sh, "reused: joystick bits, far flag, x step, AI command");
        set(fr, -0x0e, "aiDelay", us, "RandomMod(15 - 3 * skill) (& 1 when exhaustedSide == 3): history slots the opponent lags behind");

        f = fn("MapVoyageEngine"); fr = f.getStackFrame();
        set(fr, -0x0a, "tmp", sh, "reused scratch: speed step, scroll offsets, onLand, storm sprite x, storm dx");
        set(fr, -0x0c, "tmp2", sh, "reused scratch: heading delta, walk heading, storm dy");

        f = fn("SailVoyage"); fr = f.getStackFrame();
        set(fr, -0x08, "mousePt", point, "(160,100): mouse recentred when resuming on land");
        ren(f, "1cc10:D0w:2:done");

        f = fn("VoyageEvent"); fr = f.getStackFrame();
        set(fr, -0x06, "level", sh, "SeaEncounter out -> StartSeaBattle level");
        set(fr, -0x0a, "savedMouse", point, "mouse position restored afterwards");
        set(fr, -0x0e, "centre", point, "(160,80)");
        ren(f, "1c8a4:D6w:2:capacity", "1c8a4:D7w:2:i");

        f = fn("SunSightLoop"); fr = f.getStackFrame();
        set(fr, -0x06, "sunX0", sh, "142 + rand % 30");
        set(fr, -0x08, "horizonY", sh, "70 + rand % 12: sun base y, also the cloud band");
        set(fr, -0x0a, "gaugeX", sh, "start 140, 110..238");
        set(fr, -0x0c, "gaugeY", sh, "start 130, 116..137");
        set(fr, -0x0e, "frame", sh, "0..1024 (loop ends after 1025 frames or fire)");
        set(fr, -0x10, "latBase", us, "(1482 - 4 * gParty.y) / 49; reading = latBase + horizonY - gaugeY + 47");
        set(fr, -0x12, "sunPhase", sh, "frame - 511: sun x = sunX0 + phase / 8, y = horizonY + 128 - CosMul(phase / 16, 128)");
        set(fr, -0x22, "cloudX", new ArrayDataType(sh, 8, 2), "cloud sprite x, indexed by sprite slot 2..6");
        set(fr, -0x26, "steer", point, "GetSteeringInput(0)");
        ren(f, "1fdc2:D0:4:sunRand", "1feba:D0:4:input", "1fdee:HASH:2:horizon", "1ff90:D0w:2:cloudStep", "1fdee:D0w:2:horizonRand", "1fe08:D1w:2:partyY");

        f = fn("TakeSunSight"); fr = f.getStackFrame();
        set(fr, -0x08, "latHandle", handle, "CSTR_LATITUDE_N");
        set(fr, -0x0c, "lonHandle", handle, "CSTR_DEAD_RECKONING_LONGITUDE_W (difficulty 0 only)");
        set(fr, -0x10, "latText", charp, "*latHandle");
        set(fr, -0x14, "lonText", charp, "*lonHandle");
        set(fr, -0x1c, "box", rect, "text box: centred at x 159, top 158, height boxHeight");
        set(fr, -0x22, "lonWidth", sh, "longitude line width, 0 without it");
        set(fr, -0x26, "lonLen", sh, "strlen(lonText)");
        set(fr, -0x2a, "boxHeight", sh, "28, or 36 with the longitude line");
        ren(f, "1fa74:D0w:2:latLen", "1fb60:D0w:2:maxWidth", "1fa50:D0:4:lat", "1fa6c:HASH:4:latStr");

        f = fn("NearestTown"); fr = f.getStackFrame();
        set(fr, -0x06, "best", sh, "index of the nearest town; uninitialised if count == 0");
        ren(f, "178a2:D5w:2:bestDist", "178a2:D7w:2:i", "1789a:A5:4:cityAddr", "178cc:D1w:2:dy", "178f0:D0w:2:dx");

        f = fn("PlacePartyNextToTown");
        Parameter p = f.getParameter(0);
        if (p != null) { p.setName("town", SourceType.USER_DEFINED); p.setDataType(new PointerDataType(city), SourceType.USER_DEFINED); p.setComment("the town"); }
        f.setReturnType(sh, SourceType.USER_DEFINED);
        fr = f.getStackFrame();
        set(fr, -0x06, "result", sh, "1 = no sea point found (returned), 0 placed");
        set(fr, -0x08, "seaX", us, "candidate x: town x, x - 1, x + 1");
        set(fr, -0x0a, "seaY", us, "candidate y: y - 1, y + 1, y + 2 (cumulative)");
        ren(f, "1520c:D0w:2:townX", "1521a:D0w:2:townY", "1522c:D0w:2:terrain");

        f = fn("AdvanceDays"); fr = f.getStackFrame();
        set(fr, -0x08, "message", cstr, "sailing master warning: men / we've");
        ren(f, "18626:D0w:2:month", "1869a:D0w:2:cursorLevel");

        f = fn("AdvanceTreasureRoute"); fr = f.getStackFrame();
        set(fr, -0x08, "townIdx", sh, "route[stop], -1 at the end");
        ren(f, "12588:HASH:2:stop", "125bc:HASH:4:cityIdx");

        f = fn("MonthlyUpdate"); fr = f.getStackFrame();
        set(fr, -0x08, "caption", handle, "month / year caption");
        set(fr, -0x18, "monthName", chars(16), "CSTL_MONTHS_SHORT[gMonth % 12]");
        ren(f, "127d4:D0w:2:step", "12692:D0:4:h", "12630:HASH:4:startVbl");

        f = fn("InitSchedules"); fr = f.getStackFrame();
        set(fr, -0x0e, "logDay", sh, "day of the next log entry");
        set(fr, -0x10, "routePos", sh, "treasure fleet, then silver train route position");
        ren(f, "1b76e:D0w:2:dayStep", "1b790:D7w:2:n", "1b79a:D6w:2:natB", "1b65a:A5:4:entry");

        for (String n : new String[] {"ShowSilverTrain", "ShowTreasureFleet"}) {
            f = fn(n); fr = f.getStackFrame();
            set(fr, -0x08, "text", handle, "formatted message");
            set(fr, -0x48, "fmt", chars(64), "CSTL_TREASURE_LOCATION[0]: format line");
            set(fr, -0x58, "endName", chars(16), "CSTL_TREASURE_LOCATION[2] / [1]: end-of-route name");
            ren(f, n.equals("ShowSilverTrain") ? new String[] {"18da0:D0:4:place", "18dc8:D0:4:h"} : new String[] {"18cea:D0:4:place", "18d12:D0:4:h"});
        }

        f = fn("DrawMapCell"); fr = f.getStackFrame();
        set(fr, -0x06, "tile", us, "tile char: 'P' | gTerrainTileBase[t], coast bits");
        ren(f, "19ed6:HASH:2:waterEdge", "19eb6:D0w:2:terrain", "19f3e:D7:4:tileRow", "19f74:D6:4:tileCol", "19f58:D0:4:rowOfs");

        f = fn("DrawScreenTiles"); fr = f.getStackFrame();
        set(fr, -0x0c, "quadRect", rect, "blanked quadrant: left 0 / 176, top 0 / 112, 144 x 88");
        set(fr, -0x2c, "port", port, "offscreen port on gSpriteOffscreen");
        set(fr, -0x30, "savedPort", new PointerDataType(port), "gThePort before");
        set(fr, -0x50, "title", chars(32), "CSTL_TREASURE_MAP_TITLES[3]");
        ren(f, "19cc2:D0w:2:titleWidth");
        println("ApplyLandVoyageLocals done");
    }
    Function fn(String n) throws Exception {
        java.util.List<Function> l = getGlobalFunctions(n);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    DataType chars(int n) { return new ArrayDataType(CharDataType.dataType, n, 1); }
    DataType bytes(int n) { return new ArrayDataType(ByteDataType.dataType, n, 1); }
    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    // Register / forwarded values, keyed by first-use address + storage (+ size), so that renumbering of the
    // decompiler's generated names cannot misdirect a rename. HASH matches an already committed symbol.
    // All specs of one function are resolved from ONE decompile, then renamed; names already applied are skipped.
    void ren(Function f, String... specs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        if (hf == null) { println(f.getName() + ": no decompile"); return; }
        java.util.List<HighSymbol> syms = new java.util.ArrayList<>();
        java.util.Set<String> names = new java.util.HashSet<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); syms.add(h); names.add(h.getName()); }
        java.util.Map<HighSymbol, String> todo = new java.util.LinkedHashMap<>();
        for (String sp : specs) {
            String[] a = sp.split(":");
            long pc = Long.parseLong(a[0], 16); String st = a[1]; int size = Integer.parseInt(a[2]); String to = a[3];
            HighSymbol hit = null;
            for (HighSymbol h : syms) {
                if (h.getPCAddress() == null || h.getPCAddress().getOffset() != pc || h.getSize() != size) continue;
                String stor = h.getStorage().toString();
                if (st.equals("HASH") ? stor.startsWith("HASH") : stor.startsWith(st + ":")) hit = h;
            }
            if (hit == null) { if (!names.contains(to)) println(f.getName() + ": " + sp + " not found"); continue; }
            if (hit.getName().equals(to)) continue;                 // already applied (re-run)
            if (names.contains(to)) { println(f.getName() + ": " + to + " already used by another symbol"); continue; }
            todo.put(hit, to); names.add(to);
        }
        for (java.util.Map.Entry<HighSymbol, String> e : todo.entrySet())
            HighFunctionDBUtil.updateDBVariable(e.getKey(), e.getValue(), null, SourceType.USER_DEFINED);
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
