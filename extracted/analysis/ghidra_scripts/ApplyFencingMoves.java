// gFencingMoves 0x3A078: the copy of 'Data' 1 (1024 bytes, BlockMove in LoadMapData), the fencing move table of the
// melee engine (MeleeStep reads it A5-relative through MeleeBlock.moveTableOfs = 0x235C). Layout from open_data.md §2
// and land_and_melee.md A.2, checked against resources/APIRATES/Data/0001.bin:
//   +0x000 joyToCommand[16]   inverted joystick bits (8 right, 4 left, 2 down, 1 up) -> command 1..9 (5 = none):
//                             05 05 05 05 05 07 01 04 05 09 03 06 05 08 02 05
//   +0x010 states[39]         FencerState, 24 bytes each
//   +0x3B8 unused[72]         padding / garbage in the resource
// FencerState: partFrame[3] (sprite frames of the 3 body parts; + 0x80 player bank, + 0xA0 opponent bank), partDx[3],
//   partDy[3] (signed offsets), pose (the state shown; 35..38 alias other poses), next[9] (next state for command
//   1..9; bit 7 = conditional: with the button the alternative altNext is taken), altNext, step (x per frame,
//   sign-magnitude: bit 7 = backwards), attack (FenceLines: line 1/2/4, 8 = double hit; & 7 also shortens the reach),
//   guard (FenceLines the state covers), code (move code for the AI move history: command | 0x80 with the button).
// FencerStateId names the 39 states after their role (land_and_melee.md A.2); 4, 6 and 35 are never a next state.
// FS_INDEX_MASK (0x3F) and FS_CONDITIONAL (0x80) are the masks the engine applies to next[] (without them the
// decompiler printed '& (FS_FALLING_1|FS_SLASH_LOW)').
// The W variants are the same enums in 2 bytes (MeleeBlock fields).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.util.*;

public class ApplyFencingMoves extends GhidraScript {
    static final String[] STATES = {
        "FS_HIGH_GUARD", "FS_THRUST_HIGH_1", "FS_SLASH_HIGH_1", "FS_SLASH_HIGH_2", "FS_UNUSED_4", "FS_SLASH_HIGH",
        "FS_UNUSED_6", "FS_EN_GARDE_A", "FS_SLASH_MID_1", "FS_SLASH_MID_2", "FS_SLASH_MID_3", "FS_THRUST_MID_1",
        "FS_THRUST_MID", "FS_EN_GARDE_B", "FS_SLASH_LOW_1", "FS_SLASH_LOW_2", "FS_SLASH_LOW_3", "FS_THRUST_LOW_1",
        "FS_THRUST_LOW", "FS_THRUST_HIGH_2", "FS_THRUST_HIGH", "FS_LOW_GUARD", "FS_BACK_HIGH", "FS_BACK_HIGH_MID",
        "FS_BACK_MID_LOW", "FS_BACK_LOW", "FS_PARRIED_THRUST", "FS_PARRIED_LOW_THRUST", "FS_PARRIED_SLASH",
        "FS_PARRIED_LOW_SLASH", "FS_SLASH_MID", "FS_SLASH_LOW", "FS_FALLING_1", "FS_FALLING_2", "FS_DOWN",
        "FS_UNUSED_35", "FS_RECOIL_HIGH", "FS_RECOIL_LOW", "FS_DISARMED"};
    static final String[] NOTES = {
        "guard high", "up-forward: thrust high, frame 1", "up-forward + fire: slash high, wind-up 1", "slash high, wind-up 2",
        "never a next state", "slash high, the blow (attack 9)", "never a next state (leads to FS_SLASH_MID)",
        "en garde, middle (toggles with FS_EN_GARDE_B)", "forward + fire: slash middle, wind-up 1", "slash middle, wind-up 2",
        "slash middle, wind-up 3", "forward: thrust middle, frame 1", "thrust middle, the blow (attack 2)",
        "en garde, middle (toggles with FS_EN_GARDE_A)", "down-forward + fire: slash low, wind-up 1", "slash low, wind-up 2",
        "slash low, wind-up 3", "down-forward: thrust low, frame 1", "thrust low, the blow (attack 4)", "thrust high, frame 2",
        "thrust high, the blow (attack 1)", "guard low", "back, guard high", "back, guard high + middle",
        "back, guard middle + low", "back, guard low", "0x1A + 0: a parried thrust (high / middle)", "0x1A + 1: a parried low thrust",
        "0x1A + 2: a parried slash (high / middle)", "0x1A + 3: a parried low slash", "slash middle, the blow (attack 0x0A)",
        "slash low, the blow (attack 0x0C)", "falling (after FS_DISARMED)", "falling", "down: ends the duel",
        "never a next state (pose 27)", "recoil after a parry, steps back", "recoil after a parry, steps back", "disarmed (set by the code)"};

    DataTypeManager dtm;
    CategoryPath cat = new CategoryPath("/Pirates");

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType by = ByteDataType.dataType, sb = SignedByteDataType.dataType;
        DataType st = stateEnum("FencerStateId", 1), stW = stateEnum("FencerStateIdW", 2);
        DataType ln = linesEnum("FenceLines", 1), lnW = linesEnum("FenceLinesW", 2);

        StructureDataType s = new StructureDataType(cat, "FencerState", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(by, 3, 1, dtm), 3, "partFrame", "sprite frame per body part (+ 0x80 player, + 0xA0 opponent bank)");
        s.add(new ArrayDataType(sb, 3, 1, dtm), 3, "partDx", "x offset per body part");
        s.add(new ArrayDataType(sb, 3, 1, dtm), 3, "partDy", "y offset per body part");
        s.add(st, 1, "pose", "the pose shown (35..38 alias other poses)");
        s.add(new ArrayDataType(by, 9, 1, dtm), 9, "next", "next state for command 1..9; bit 7 = take altNext when the button is held");
        s.add(st, 1, "altNext", "alternative next state (button)");
        s.add(by, 1, "step", "x per frame, sign-magnitude: bit 7 set = backwards");
        s.add(ln, 1, "attack", "attack lines (0 = none); & 7 shortens the reach, 8 = double hit");
        s.add(ln, 1, "guard", "lines this state covers");
        s.add(by, 1, "code", "move-history code: command | 0x80 with the button (the AI replays it)");
        s.setDescription("fencing move-table state (24 bytes) - ApplyFencingMoves.java");
        DataType state = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (state.getLength() != 24) throw new Exception("FencerState is " + state.getLength());

        StructureDataType t = new StructureDataType(cat, "FencingMoveTable", 0, dtm);
        t.setPackingEnabled(false);
        t.add(new ArrayDataType(by, 16, 1, dtm), 16, "joyToCommand", "inverted joystick bits (8 right, 4 left, 2 down, 1 up) -> command 1..9, 5 = none");
        t.add(new ArrayDataType(state, 39, 24, dtm), 39 * 24, "states", "indexed by FencerStateId");
        t.add(new ArrayDataType(by, 72, 1, dtm), 72, "unused", "padding / garbage in the resource");
        t.setDescription("'Data' 1: the fencing move table (1024 bytes) - ApplyFencingMoves.java");
        DataType table = dtm.addDataType(t, DataTypeConflictHandler.REPLACE_HANDLER);
        if (table.getLength() != 1024) throw new Exception("FencingMoveTable is " + table.getLength());

        List<Symbol> l = currentProgram.getSymbolTable().getGlobalSymbols("gFencingMoves");
        if (l.size() != 1) throw new Exception("gFencingMoves: " + l.size());
        Address a = l.get(0).getAddress(), end = a.add(1023);
        for (Symbol x : currentProgram.getSymbolTable().getSymbols(new AddressSet(a.add(1), end), SymbolType.LABEL, true))
            if (x.getSource() != SourceType.DEFAULT) throw new Exception("gFencingMoves would cover " + x.getName());
        currentProgram.getListing().clearCodeUnits(a, end, false);
        createData(a, table);
        setEOLComment(a, "'Data' 1 copy (LoadMapData): fencing move table; MeleeStep reads it A5-relative (MeleeBlock.moveTableOfs)");
        println("gFencingMoves -> FencingMoveTable");

        Structure mb = (Structure) findType("MeleeBlock");
        field(mb, "playerPose", stW); field(mb, "playerState", stW); field(mb, "oppPose", stW); field(mb, "oppState", stW);
        field(mb, "guardP", lnW); field(mb, "guardE", lnW);
    }

    DataType stateEnum(String name, int size) {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        for (int i = 0; i < STATES.length; i++) e.add(STATES[i], i, NOTES[i]);
        e.add("FS_INDEX_MASK", 0x3F, "next = state.next[cmd] & 0x3F (bit 7 = conditional); not a state");
        e.add("FS_CONDITIONAL", 0x80, "next[] bit 7: take altNext when the button is held; not a state");
        e.setDescription("fencing move-table state - ApplyFencingMoves.java");
        return dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    DataType linesEnum(String name, int size) {
        EnumDataType e = new EnumDataType(cat, name, size, dtm);
        e.add("FL_NONE", 0, null);
        e.add("FL_HIGH", 1, "high line");
        e.add("FL_MIDDLE", 2, "middle line");
        e.add("FL_LOW", 4, "low line");
        e.add("FL_DOUBLE", 8, "attack: double hit (slashes)");
        e.setDescription("fencing attack / guard lines (bit flags) - ApplyFencingMoves.java");
        return dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    void field(Structure s, String name, DataType t) throws Exception {
        for (DataTypeComponent c : s.getDefinedComponents()) {
            if (!name.equals(c.getFieldName())) continue;
            if (c.getLength() != t.getLength()) throw new Exception(s.getName() + "." + name + " is " + c.getLength() + " bytes");
            s.replaceAtOffset(c.getOffset(), t, t.getLength(), name, c.getComment());
            println("  " + s.getName() + "." + name + " -> " + t.getName());
            return;
        }
        throw new Exception(s.getName() + "." + name + " not found");
    }

    DataType findType(String n) throws Exception {
        List<DataType> l = new ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType t : l) if (t.getName().equals(n)) return t;
        throw new Exception("type " + n + " not found");
    }
}
