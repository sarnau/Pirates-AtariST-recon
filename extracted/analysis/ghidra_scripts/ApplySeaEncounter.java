// Sea encounters and the sea-battle entry point, plus gReputation.
//   short SeaEncounter(short *level)  0x1d93a - "Sail ho!" dialog chain; picks gEncounterShip / gEncounterCaptain,
//        writes the enemy captain's level (0..2, 1 for the mission target) to *level; returns 1 to fight, 0 otherwise
//        (ignored, sailed away, peaceful hail -> ShowShipsLog; VoyageEvent then adds 16 to the time at sea).
//   short StartSeaBattle(EngineBlock *block, short fort, short level)  0x1f23e - lets the player choose the flagship
//        (CStr 159, when more than one ship), picks wind strength rnd(3), runs SeaBattle(block or a local 0xA0 block,
//        fort, wind, level); fort 1 = against a fort (no boarding), 0 = at sea. Returns SeaBattle's result (signed byte).
//   signed char gReputation[5]  0x3E4B2 - standing with Spain, England, France, Holland, pirates (save block, +0x2A..+0x2E
//        of player state); indexed by nation.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplySeaEncounter extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType eng = dtm.getDataType(new CategoryPath("/Pirates"), "EngineBlock");
        if (eng == null) throw new Exception("EngineBlock missing - run ApplyMeleeBlock.java");

        sig(0x1D93AL, "SeaEncounter", shortT, "Sail ho! dialogs (CStr 154/155 sighting, 156 ship type, 157 captain, "
            + "158 action menu): picks gEncounterShip (nation table by voyage time, crew and town attitude; random ship 40%; "
            + "mission target; treasure galleon near gTreasureFleetTown) and gEncounterCaptain. *level = enemy captain level "
            + "(0..2; 1 for the mission target). Returns 1 to fight, 0 if the player ignores / evades / hails peacefully.",
            "level", new PointerDataType(shortT, 4, dtm));
        sig(0x1F23EL, "StartSeaBattle", shortT, "Sea-battle entry: with more than one ship the player picks the flagship "
            + "(CStr 159, swapped into ships[0]); wind strength = rnd(3); returns SeaBattle(block, fort, wind, level) "
            + "(block NULL -> a local 0xA0 block). fort: 0 at sea (boarding possible), 1 against a fort.",
            "block", new PointerDataType(eng, 4, dtm), "fort", shortT, "level", shortT);

        ArrayDataType rep = new ArrayDataType(SignedCharDataType.dataType, 5, 1, dtm);
        clearListing(toAddr(0x3E4B2L), toAddr(0x3E4B6L));
        createData(toAddr(0x3E4B2L), rep);
        createLabel(toAddr(0x3E4B2L), "gReputation", true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(0x3E4B2L), "signed standing per nation: 0 Spain, 1 England, 2 France, 3 Holland, 4 pirates");
        println("gReputation @ 0x3e4b2: " + getDataAt(toAddr(0x3E4B2L)).getDataType().getName());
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
        String old = f.getComment();
        if (old == null || !old.contains(comment.substring(0, 25))) f.setComment(comment + (old == null ? "" : "\n" + old));
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
