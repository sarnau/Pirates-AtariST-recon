// Types for small UI / resource helpers and the Button record.
//   Button (0x20): +0 Rect rect, +8 short id (returned by the button-list hit test), +0xA short flags
//   (1 default = double frame, 2 dimmed, 4 hidden), +0xC char title[20]. Button lists are arrays stepped by 0x20
//   (0x37e70 = list pointer, 0x37b74 = count). gSingleButton 0x37e50 is the one-button dialog's record.
//   short GetNextEventHotkeys(short mask, EventRecord *ev)   0x275b4 - returns GetNextEvent's result (D6)
//   void  LoadResourceNoPurge(ResType type, short id)        0x27718
//   void  ReleaseResourceById(ResType type, short id)        0x2775c
//   void  FrameRoundRect(Rect *r)                            0x27792
//   void  ShowSingleButton(Rect *r, short titleCStr)         0x2783a
//   void  DrawButton(Button *b) 0x2791c, short ButtonHit(Button *b, Point pt) 0x27a22,
//   short TrackButton(Button *b, Point pt) 0x27a60
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyButtonsMisc extends GhidraScript {
    DataTypeManager dtm;

    DataType findType(String name) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(name, l);
        if (l.isEmpty()) throw new Exception("type " + name + " missing");
        return l.get(0);
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm), voidT = VoidDataType.dataType;
        DataType rect = findType("Rect"), resType = findType("ResType"), point = findType("Point"), ev = findType("EventRecord");

        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "Button", 0, dtm);
        s.setPackingEnabled(false);
        s.add(rect, rect.getLength(), "rect", "button rectangle");
        s.add(shortT, 2, "id", "returned by the button-list hit test (0x27b50)");
        s.add(shortT, 2, "flags", "1 default (double frame), 2 dimmed, 4 hidden");
        s.add(new ArrayDataType(CharDataType.dataType, 20, 1, dtm), 20, "title", "centred C string");
        s.setDescription("Dialog button (0x20 bytes); button lists are arrays of these");
        DataType btn = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (btn.getLength() != 0x20) throw new Exception("Button is " + btn.getLength());
        DataType btnP = new PointerDataType(btn, 4, dtm), rectP = new PointerDataType(rect, 4, dtm);
        DataType evP = new PointerDataType(ev, 4, dtm);

        clearListing(toAddr(0x37E50L), toAddr(0x37E6FL));
        createData(toAddr(0x37E50L), btn);
        createLabel(toAddr(0x37E50L), "gSingleButton", true, SourceType.USER_DEFINED);

        sig(0x275B4L, "GetNextEventHotkeys", shortT, "mask", shortT, "ev", evP);
        sig(0x27718L, "LoadResourceNoPurge", voidT, "type", resType, "id", shortT);
        sig(0x2775CL, "ReleaseResourceById", voidT, "type", resType, "id", shortT);
        sig(0x27792L, "FrameRoundRect", voidT, "r", rectP);
        sig(0x2783AL, "ShowSingleButton", voidT, "r", rectP, "titleCStr", shortT);
        sig(0x2791CL, "DrawButton", voidT, "b", btnP);
        sig(0x27A22L, "ButtonHit", shortT, "b", btnP, "pt", point);
        sig(0x27A60L, "TrackButton", shortT, "b", btnP, "pt", point);
    }

    void sig(long addr, String name, DataType ret, Object... params) throws Exception {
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
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
