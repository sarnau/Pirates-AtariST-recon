// Sound enums (see ApplyDigiSamples / ApplySoundDriver / ApplySoundSelect.java for the driver).
//   SoundId   PlaySound command numbers 0..23 (gSoundStartTable): samples, PSG effects, driver commands, tunes 12..21,
//             volleys; SND_NONE = 0xFF (the battle blocks' "no queued sound").
//   SoundId8  the same in a byte (gTuneSelectTable).
//   TuneGroup SelectSound / PlaySelectedSound group: gTuneSelectTable[(group - 1) * 4 + index]; -1 = keep the tune
//             selected earlier.
// Typed: PlaySound.id, SelectSound.group, PlaySelectedSound.group, gSelectedSound, gTuneSelectTable, and the sound
// fields of the battle blocks (queuedSound, delayedSound1/2). Callers' parameters passed straight on get the type too.
// Run ApplyDecimalCoords.java again afterwards.
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplySoundEnums extends GhidraScript {
    static final Object[] SOUND = {
        0, "SND_CANNON_ENEMY", "sample gSampleCannon at 7314 Hz: enemy broadside",
        1, "SND_CANNON", "sample gSampleCannon at 9600 Hz: player broadside, title picture",
        2, "SND_SHIP_HIT", "sample gSampleShipHit: a broadside hits",
        3, "SND_SHOT_MISS", "PSG gSndShotMiss: a shot misses",
        4, "SND_SWING", "PSG gSndSwing: melee swing",
        5, "SND_BLOW_PLAYER", "sample: the player's blow lands",
        6, "SND_BLOW_OPPONENT", "sample: the opponent's blow lands",
        7, "SND_PARRY", "PSG gSndParry: melee parry",
        8, "SND_NOISE_BURST", "replays the gSndNoiseBurst records (sea noise)",
        9, "SND_STOP_ALL", "StopAllSounds: reset the driver",
        10, "SND_OFF", "SoundOff: mute",
        11, "SND_ON", "SoundOn: unmute",
        12, "SND_TUNE_TITLE", "tune 12: title / retirement (group 1)",
        13, "SND_TUNE_13", "tune 13: good news (group 2)",
        14, "SND_TUNE_14", "tune 14 (two channels): treasure / relative found (group 3)",
        15, "SND_TUNE_15", "tune 15: wedding (group 4)",
        16, "SND_TUNE_16", "tune 16: good news (group 2)",
        17, "SND_TUNE_FANFARE", "tune 17: promotion fanfare, wedding, loops while loading (group 4)",
        18, "SND_TUNE_18", "tune 18: good news / treasure (groups 2, 3)",
        19, "SND_TUNE_19", "tune 19: good news (group 2)",
        20, "SND_TUNE_20", "tune 20: treasure / good news (group 3)",
        21, "SND_TUNE_21", "tune 21: treasure / good news (group 3)",
        22, "SND_VOLLEY_DEFENDERS", "PSG gSndVolleyDefenders: land battle, defenders fire",
        23, "SND_VOLLEY_PIRATES", "PSG gSndVolleyPirates: land battle, your men fire",
        255, "SND_NONE", "no sound queued (battle blocks); PlaySound ignores ids above 23",
    };
    static final Object[] GROUP = {
        -1, "TUNE_GROUP_KEEP", "PlaySelectedSound: keep the tune selected earlier",
        1, "TUNE_GROUP_TITLE", "tunes 12 12 12 12",
        2, "TUNE_GROUP_GOOD_NEWS", "tunes 13 16 18 19; index 4..7 runs on into group 3",
        3, "TUNE_GROUP_TREASURE", "tunes 14 18 20 21 (SearchForTreasure by gLostRelative)",
        4, "TUNE_GROUP_HONOURS", "tunes 15 17 15 17 (promotion, wedding)",
    };
    static final String[][] FIELDS = {
        {"LandBattleBlock", "queuedSound"}, {"MeleeBlock", "queuedSound"}, {"MeleeBlock", "delayedSound1"},
        {"MeleeBlock", "delayedSound2"}, {"SeaBattleBlock", "queuedSound"}};

    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/Pirates");

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType snd = enumType("SoundId", SOUND, 2, "PlaySound command numbers (gSoundStartTable)");
        DataType snd8 = enumType("SoundId8", SOUND, 1, "PlaySound command numbers in a byte");
        DataType grp = enumType("TuneGroup", GROUP, 2, "SelectSound / PlaySelectedSound tune groups");

        Map<Function, Map<Integer, DataType>> typed = new HashMap<>();
        param("PlaySound", "id", snd, typed);
        param("SelectSound", "group", grp, typed);
        param("PlaySelectedSound", "group", grp, typed);

        for (String[] f : FIELDS) {
            Structure s = (Structure) findType(f[0]);
            boolean done = false;
            for (DataTypeComponent c : s.getDefinedComponents()) {
                if (!f[1].equals(c.getFieldName())) continue;
                if (c.getLength() != 2) throw new Exception(f[0] + "." + f[1] + " is " + c.getLength() + " bytes");
                s.replaceAtOffset(c.getOffset(), snd, 2, c.getFieldName(), c.getComment());
                done = true;
                println("  " + f[0] + "." + f[1] + " -> SoundId");
            }
            if (!done) throw new Exception(f[0] + "." + f[1] + " not found");
        }
        global("gSelectedSound", snd, null);
        global("gTuneSelectTable", new ArrayDataType(snd8, 16, 1, dtm), "SelectSound: [(group - 1) * 4 + index]");

        // propagation into callers' parameters
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        for (int round = 1; round <= 6; round++) {
            int added = 0;
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                DecompileResults r = d.decompileFunction(f, 60, monitor);
                if (!r.decompileCompleted()) continue;
                for (Iterator<PcodeOpAST> it = r.getHighFunction().getPcodeOps(); it.hasNext(); ) {
                    PcodeOp op = it.next();
                    if (op.getOpcode() != PcodeOp.CALL) continue;
                    Function callee = getFunctionAt(op.getInput(0).getAddress());
                    if (callee == null || !typed.containsKey(callee)) continue;
                    for (Map.Entry<Integer, DataType> e : typed.get(callee).entrySet()) {
                        int in = e.getKey() + 1;
                        if (in >= op.getNumInputs()) continue;
                        HighVariable hv = op.getInput(in).getHigh();
                        if (!(hv instanceof HighParam)) continue;
                        int p = ((HighParam) hv).getSlot();
                        if (p >= f.getParameterCount() || f.getParameter(p) == null) continue;
                        DataType cur = f.getParameter(p).getDataType();
                        if (cur.isEquivalent(e.getValue()) || cur instanceof ghidra.program.model.data.Enum
                            || cur instanceof Pointer || cur.getLength() != 2) continue;
                        f.getParameter(p).setDataType(e.getValue(), SourceType.USER_DEFINED);
                        typed.computeIfAbsent(f, k -> new HashMap<>()).put(p, e.getValue());
                        added++;
                        println("  " + f.getName() + "." + f.getParameter(p).getName() + " -> " + e.getValue().getName() + " (via " + callee.getName() + ")");
                    }
                }
            }
            println("round " + round + ": " + added + " parameters");
            if (added == 0) break;
        }
    }

    DataType enumType(String name, Object[] t, int size, String desc) {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        for (int i = 0; i < t.length; i += 3) {
            long v = ((Number) t[i]).longValue();
            if (v < 0) v &= size == 1 ? 0xFFL : 0xFFFFL;
            e.add((String) t[i + 1], v, (String) t[i + 2]);
        }
        e.setDescription(desc + " - ApplySoundEnums.java");
        return dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    void param(String fn, String name, DataType t, Map<Function, Map<Integer, DataType>> typed) throws Exception {
        List<Function> l = getGlobalFunctions(fn);
        if (l.size() != 1) throw new Exception(fn + ": " + l.size());
        Function f = l.get(0);
        for (int i = 0; i < f.getParameterCount(); i++)
            if (f.getParameter(i).getName().equals(name)) {
                f.getParameter(i).setDataType(t, SourceType.USER_DEFINED);
                typed.computeIfAbsent(f, k -> new HashMap<>()).put(i, t);
                println("  " + fn + "." + name + " -> " + t.getName());
                return;
            }
        throw new Exception(fn + "." + name + " not found");
    }

    void global(String name, DataType t, String comment) throws Exception {
        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols(name);
        if (l.size() != 1) throw new Exception(name + ": " + l.size());
        Address a = l.get(0).getAddress();
        Data old = getDataAt(a);
        if (old != null && old.getLength() != t.getLength()) throw new Exception(name + ": length " + old.getLength() + " vs " + t.getLength());
        currentProgram.getListing().clearCodeUnits(a, a.add(t.getLength() - 1), false);
        createData(a, t);
        if (comment != null) setEOLComment(a, comment);
        println("  " + name + " -> " + t.getName());
    }

    DataType findType(String n) throws Exception {
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }
}
