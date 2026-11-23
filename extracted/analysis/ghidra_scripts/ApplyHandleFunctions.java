// Prototypes for the game's own handle-returning and handle-taking routines (run after
// ApplyMacMemoryTypes.java and ApplyParty.java). Argument layouts checked in the listing:
//   FormatCString / FormatHandle: 4-byte format at +8, varargs from +12 (lea fp@(12))
//   BuildShipListText: Party* at +8, word at +12        ShipPriceList: word +8, long +10
//   NewBitmap: words +8 / +10                            TENew / TEGetText: long +8
//   ShowMenuHandle / ShowTextWindowHandle: words +8 / +10, Handle +12 (menu returns the item in D0.w)
//   AppendCStringToHandle / AppendHandleToString: Handle +8, pointer/Handle +12
// Also renames GetResourceSize (0x292fe) to GetHandleSize: it reads the Memory Manager block header
// of *h exactly like GetPtrSize does for p, and sits between DisposeHandle and SetHandleSize.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyHandleFunctions extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType handle = dtm.getDataType(mac, "Handle"), size = dtm.getDataType(mac, "Size");
        DataType party = dtm.getDataType(new CategoryPath("/Pirates"), "Party");
        if (handle == null || size == null || party == null) throw new Exception("run ApplyMacMemoryTypes.java and ApplyParty.java first");
        DataType shortT = ShortDataType.dataType.clone(dtm), longT = LongDataType.dataType.clone(dtm);
        DataType charp = new PointerDataType(CharDataType.dataType, 4, dtm);

        StructureDataType r = new StructureDataType(mac, "Rect", 0, dtm);
        r.setPackingEnabled(false);
        for (String f : new String[]{"left", "top", "right", "bottom"}) r.add(shortT, 2, f, null);
        r.setDescription("Rectangle as this port lays it out: {left, top, right, bottom} (x first, unlike the Mac)");
        DataType rect = dtm.addDataType(r, DataTypeConflictHandler.REPLACE_HANDLER);
        DataType rectp = new PointerDataType(rect, 4, dtm);

        Function ghs = fn("GetResourceSize");
        if (ghs != null) ghs.setName("GetHandleSize", SourceType.USER_DEFINED);
        sig("GetHandleSize", size, false, "h", handle);

        sig("GetCStr", handle, false, "id", shortT);
        sig("FormatCString", handle, true, "format", charp);
        sig("FormatHandle", handle, true, "format", handle);
        sig("BuildShipListText", handle, false, "party", new PointerDataType(party, 4, dtm), "mode", shortT);
        sig("ShipPriceList", handle, false, "mode", shortT, "param_2", longT);
        sig("NewBitmap", handle, false, "width", shortT, "height", shortT);
        sig("TENew", handle, false, "rect", rectp);
        sig("TEGetText", handle, false, "hTE", handle);
        sig("AppendCStringToHandle", VoidDataType.dataType, false, "h", handle, "s", charp);
        sig("AppendHandleToString", VoidDataType.dataType, false, "dst", handle, "src", handle);
        sig("ShowMenuHandle", shortT, false, "x", shortT, "y", shortT, "items", handle);
        sig("ShowTextWindowHandle", VoidDataType.dataType, false, "x", shortT, "y", shortT, "text", handle);
    }

    Function fn(String name) {
        for (Function g : currentProgram.getFunctionManager().getFunctions(true))
            if (g.getName().equals(name)) return g;
        return null;
    }

    void sig(String name, DataType ret, boolean varargs, Object... params) throws Exception {
        Function f = fn(name);
        if (f == null) { println("missing: " + name); return; }
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++)
            p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setVarArgs(varargs);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) { println("FAILED " + name + ": " + cmd.getStatusMsg()); return; }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter q : f.getParameters()) b.append(" ").append(q.getName()).append("@").append(q.getVariableStorage());
        println(b.toString());
    }
}
