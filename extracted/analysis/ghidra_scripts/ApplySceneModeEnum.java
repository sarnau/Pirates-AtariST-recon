// The sprite library's scene mode as an enum, the same names and values as enum SceneMode in
// source/dat/src/pirates.h, applied to gSceneMode (0x37614), SetSceneMode's parameter and
// GetSceneMode's result. Re-runnable.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.Address;
import ghidra.program.model.symbol.SourceType;

public class ApplySceneModeEnum extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        EnumDataType e = new EnumDataType(new CategoryPath("/Pirates"), "SceneMode", 2, dtm);
        e.add("SCENE_SEA_BATTLE", 0, "sea battle: the game can be paused with the right button");
        e.add("SCENE_MELEE", 1, "sword fight");
        e.add("SCENE_SAILING", 3, "map and towns: the default");
        e.add("SCENE_SUNSIGHT", 4, "taking a sun sight");
        e.setDescription("Sprite library scene mode (SetSceneMode / GetSceneMode): chooses the sprite tint colours "
            + "and the pause cursor; 2 is never used. = enum SceneMode in source/dat/src/pirates.h");
        DataType sm = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
        Address a = toAddr(0x37614);
        clearListing(a, a.add(1));
        createData(a, sm);
        Function set = getGlobalFunctions("SetSceneMode").get(0);
        set.getParameter(0).setDataType(sm, SourceType.USER_DEFINED);
        Function get = getGlobalFunctions("GetSceneMode").get(0);
        get.setReturnType(sm, SourceType.USER_DEFINED);
        println("SceneMode applied to gSceneMode, SetSceneMode, GetSceneMode");
    }
}
