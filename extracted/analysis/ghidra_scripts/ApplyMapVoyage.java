// SailVoyage and the map-sailing engine (run ApplyVoyageState.java first).
//   void SailVoyage(void)                      0x1c91c - voyage loop: InitBattleStruct(&gVoyageState, navigation, 0),
//        set up a new or resumed voyage, MapVoyageEngine(&gVoyageState), copy results back, AdvanceDays(frames/64 + 1),
//        VoyageEvent(gEngineResult) until it returns non-zero.
//   void MapVoyageEngine(VoyageState *block)   0x2adbc - block at fp@8 -> A3, A5 = 0x37D1C, A4 = soft stack (fp-4)
//   bsr helpers with the block in A3: MapEngineInitPosition, MapEngineNearestTown, MapToScreenCoords (also A4 stack),
//   MapFindPartyAtPosition, MapPlaceOtherParties.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;

public class ApplyMapVoyage extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType vs = dtm.getDataType(new CategoryPath("/Pirates"), "VoyageState");
        if (vs == null) throw new Exception("VoyageState missing - run ApplyVoyageState.java");
        DataType vsP = new PointerDataType(vs, 4, dtm);

        sig(0x1C91CL, "SailVoyage", "Voyage loop: InitBattleStruct(&gVoyageState, 2 navigation, 0); new voyage (initState 0) or "
            + "resume; loads Sprite resources 37-40, 43, 46, 47; MapVoyageEngine(&gVoyageState); copies onLand, cityOfs, "
            + "townAlert back; AdvanceDays(frames / 64 + 1); repeats until VoyageEvent(gEngineResult) returns non-zero.");
        sig(0x2ADBCL, "MapVoyageEngine", "Map-sailing engine on block (kept in A3; A5 = 0x37D1C engine base, A4 = soft stack "
            + "at fp-4). Runs until the voyage ends; leaves via MapVoyageEngineExit.", "block", vsP);

        for (Object[] h : new Object[][]{{0x2BA2CL, "MapEngineInitPosition"}, {0x2BB20L, "MapEngineNearestTown"},
                                         {0x2BB42L, "MapToScreenCoords"}, {0x2BB8AL, "MapFindPartyAtPosition"},
                                         {0x2BBD0L, "MapPlaceOtherParties"}}) {
            Function f = getFunctionAt(toAddr((Long) h[0]));
            if (f == null || !f.getName().equals(h[1])) throw new Exception(h[1] + " not found");
            ParameterImpl p = new ParameterImpl("block", vsP, currentProgram.getRegister("A3"), currentProgram);
            f.updateFunction("__stdcall", null, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, p);
            f.setReturnType(VoidDataType.dataType, SourceType.USER_DEFINED);
            String old = f.getComment();
            if (old == null || !old.contains("bsr helper"))
                f.setComment("bsr helper of MapVoyageEngine: block in A3 (not on the stack)." + (old == null ? "" : "\n" + old));
            println(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " | block@" + f.getParameter(0).getVariableStorage());
        }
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
        String old = f.getComment();
        if (old == null || !old.contains(comment.substring(0, 25))) f.setComment(comment + (old == null ? "" : "\n" + old));
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
