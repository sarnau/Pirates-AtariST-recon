// KeyMap (Mac Toolbox: typedef UInt32 KeyMap[4], 16 bytes = 128 key bits) and the keyboard state functions.
//   gKeyMap 0x381B6: the IKBD handler (0x2f0b4, installed by InstallKeyboardHandler) sets / clears bit (k & 7) of byte
//   k >> 3 for ST scan code k on make / break - the Mac bit order (least significant bit first).
//   void GetKeys(KeyMap *keys) 0x2f082 copies it.
//   char IsKeyInMap(KeyMap *keys, short key) 0x2f096 returns -1 if bit 7 - (key & 7) of byte key >> 3 is set: it tests the
//   mirrored bit, so callers flip the low 3 bits of a scan code first (ReadSteeringKeys does it for its table). Its direct
//   IsKeyInMap(keys, 0x6C) is not flipped and therefore tests scan code 0x6B, keypad 5.
//   SteerKey gSteerKeys[13] 0x37466 {scanCode, steerDir, dx, dy}: keypad 4 6 8 2 7 9 1 3 5, then the arrow keys
//   (0x4B 0x4D 0x48 0x50); steerDir bits 1 left, 2 right, 4 up, 8 down (keypad 5: 0).
//   short ReadSteeringKeys(EventRecord *ev, Point *delta) 0x1807e: first table key held -> gSteerDir, *delta = (dx, dy),
//   returns 1; none -> 0. gFirePressed 0x3A49E = 1 when that key has no direction (keypad 5), the key tested as 0x6C is
//   down, or Shift (ev->modifiers & 0x200).
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyKeyMap extends GhidraScript {
    DataTypeManager dtm;

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType d : l) if (!(d instanceof Pointer)) return d;
        throw new Exception(n + " missing");
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType ulongT = UnsignedLongDataType.dataType, shortT = ShortDataType.dataType, ucharT = UnsignedCharDataType.dataType;

        TypedefDataType km = new TypedefDataType(mac, "KeyMap", new ArrayDataType(ulongT, 4, 4, dtm), dtm);
        DataType keyMap = dtm.addDataType(km, DataTypeConflictHandler.REPLACE_HANDLER);
        if (keyMap.getLength() != 16) throw new Exception("KeyMap is " + keyMap.getLength());
        DataType keyMapP = new PointerDataType(keyMap, 4, dtm);

        StructureDataType s = new StructureDataType(cat, "SteerKey", 0, dtm);
        s.setPackingEnabled(false);
        s.add(ucharT, 1, "scanCode", "ST scan code");
        s.add(ucharT, 1, "steerDir", "gSteerDir bits: 1 left, 2 right, 4 up, 8 down; 0 = keypad 5 (fire)");
        s.add(shortT, 2, "dx", "-1, 0, +1");
        s.add(shortT, 2, "dy", "-1, 0, +1");
        s.setDescription("Steering key table entry (6 bytes)");
        DataType sk = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);

        glob(0x381B6L, "gKeyMap", keyMap, "keys held down, set / cleared by the IKBD handler (Mac bit order)");
        glob(0x37466L, "gSteerKeys", new ArrayDataType(sk, 13, 6, dtm), "keypad 4 6 8 2 7 9 1 3 5, arrows left right up down");
        glob(0x3A49EL, "gFirePressed", ucharT, "set by ReadSteeringKeys: keypad 5 / key tested as 0x6C / Shift");

        sig(0x2F082L, "GetKeys", VoidDataType.dataType, "Mac GetKeys: copies gKeyMap (16 bytes) to *keys.", "keys", keyMapP);
        sig(0x2F096L, "IsKeyInMap", CharDataType.dataType, "Returns -1 if bit 7 - (key & 7) of byte key >> 3 of *keys is set, "
            + "else 0. The IKBD handler stores scan code k in bit (k & 7) (Mac order), so this tests the mirrored bit: callers "
            + "flip the low 3 bits of a scan code first.", "keys", keyMapP, "key", shortT);
        sig(0x1807EL, "ReadSteeringKeys", shortT, "Looks for the first held key of gSteerKeys (scan codes with the low 3 bits "
            + "flipped for IsKeyInMap): sets gSteerDir and *delta = (dx, dy) and returns 1; none held -> 0. gFirePressed = 1 "
            + "when that key has no direction (keypad 5), when IsKeyInMap(keys, 0x6C) - unflipped, so scan code 0x6B, keypad "
            + "5 again - or when Shift is down (ev->modifiers & 0x200).",
            "ev", new PointerDataType(findType("EventRecord"), 4, dtm), "delta", new PointerDataType(findType("Point"), 4, dtm));

        Function f = getFunctionAt(toAddr(0x1807EL));
        StackFrame fr = f.getStackFrame();
        for (int o = -0x14; o < -0x14 + 16; o++) {
            Variable w = fr.getVariableContaining(o);
            if (w != null) fr.clearVariable(w.getStackOffset());
        }
        Variable v = fr.createVariable("keys", -0x14, keyMap, SourceType.USER_DEFINED);
        println("ReadSteeringKeys local " + v.getName() + " " + v.getDataType().getName() + " @ " + v.getStackOffset());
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
        StringBuilder keep = new StringBuilder();
        String old = f.getComment();
        if (old != null) for (String line : old.split("\n")) if (line.startsWith("Named:")) keep.append("\n").append(line);
        f.setComment(comment + keep);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
