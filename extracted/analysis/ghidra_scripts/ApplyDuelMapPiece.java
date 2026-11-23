// Duel, AddTreasureMapPiece and the HiddenSite records.
//
// short Duel(short anim, short opponent, short nation, short skill) 0x21254: a one-to-one sword fight. Builds a
//   MeleeRecord on its frame (menP = menE = 1, moraleP = moraleE = 9, opponent, nation, skill, mode MELEE_DUEL)
//   and returns Melee(anim, &rec): 1 won, 0 fled, -1 lost. All four arguments are pushed as words (the record
//   keeps the low bytes). Callers:
//     CheckEvilSpaniardInTown  Duel(100, villain->id, -1, 0)
//     GovernorsDaughter        Duel(100, rival id, -1, 0)          a rival suitor; won -> married
//     ArriveAtTown             Duel(100, 0, town nation, 1)        after CStr 0x120 (result ignored)
//     AdvanceDays              Duel(0x67, 2, 5, 1)                 the mutiny leader, after CStr 0x108 (result ignored)
//
// void AddTreasureMapPiece(short site) 0x192B8, site = gHiddenSites index:
//     0 pirate treasure  - TavernMapSeller (PayGold(0x32) in gold10 units, only while pieces != 0x1F); 5 pieces (bits 0x10..0x01)
//     1 lost relative    - CheckEvilSpaniardInTown, after beating a villain; 4 pieces (bits 0x08..0x01)
//     2 Inca treasure    - SearchForTreasure, one piece per rescued relative (CStr 0x13A); 4 pieces
//   If the site is empty (pieces == 0) it is created: a random point from 'Data' 2 (112 land points) whose
//   NearestTown is neither the current town nor the town of any of the three sites; town = that nearest town.
//   Then one missing piece bit is added at random. Site 0: on difficulty 0 one piece completes the map (0x1F).
//   Sites 1, 2: four pieces -> 0x1F (bit 4 marks them complete). Finally ShowTreasureMap(site).
//   BUG (latent): for site 0 with all 5 pieces the random loop is skipped and pieces |= D6, which was never set
//   (the caller's D6). TavernMapSeller never calls it in that state.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyDuelMapPiece extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, u8 = ByteDataType.dataType;

        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "HiddenSite", 0, dtm);
        s.setPackingEnabled(false);
        s.add(u8, 1, "pieces", "map pieces found (bits); 0 = site not created yet; 0x1F = complete");
        s.add(u8, 1, "x", "map x (from 'Data' 2)");
        s.add(u8, 1, "y", "map y");
        s.add(u8, 1, "town", "nearest town (NearestTown) when the site was created");
        s.add(new ArrayDataType(u8, 4, 1, dtm), 4, "unknown4", "not referenced by AddTreasureMapPiece");
        s.setDescription("gHiddenSites record: 0 pirate treasure, 1 lost relative, 2 Inca treasure (ApplyDuelMapPiece.java)");
        DataType hs = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        Address a = toAddr(0x3AFC6L);
        currentProgram.getListing().clearCodeUnits(a, a.add(23), false);
        createData(a, new ArrayDataType(hs, 3, 8, dtm));
        Symbol sym = getSymbolAt(a);
        if (sym != null && sym.getSource() != SourceType.DEFAULT) sym.setName("gHiddenSites", SourceType.USER_DEFINED);
        else createLabel(a, "gHiddenSites", true, SourceType.USER_DEFINED);
        setEOLComment(a, "HiddenSite[3]: 0 pirate treasure (5 pieces), 1 lost relative, 2 Inca treasure (4 pieces each)");

        Function d = getFunctionAt(toAddr(0x21254L));
        d.updateFunction("__stdcall", new ReturnParameterImpl(sh, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, new ParameterImpl("anim", sh, currentProgram), new ParameterImpl("opponent", sh, currentProgram),
            new ParameterImpl("nation", sh, currentProgram), new ParameterImpl("skill", sh, currentProgram));
        d.setComment("One-to-one sword fight: MeleeRecord {men 1/1, morale 9/9, opponent, nation, skill, MELEE_DUEL};\n"
            + "returns Melee(anim, &rec): 1 won, 0 fled, -1 lost. Used for villains, rival suitors, a town challenge\n"
            + "(ArriveAtTown) and mutiny leaders (AdvanceDays).\nGame rules, see analysis/game_rules.md");

        Function m = getFunctionAt(toAddr(0x192B8L));
        m.setName("AddTreasureMapPiece", SourceType.USER_DEFINED);
        m.updateFunction("__stdcall", new ReturnParameterImpl(VoidDataType.dataType, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, new ParameterImpl("site", sh, currentProgram));
        m.setComment("site 0 pirate treasure (5 pieces), 1 lost relative, 2 Inca treasure (4 pieces). Creates the site if empty: a random\n"
            + "'Data' 2 point whose nearest town is not the current town nor any site's town. Adds one random missing piece;\n"
            + "site 0 on difficulty 0 and sites 1/2 with 4 pieces become 0x1F (complete). Then ShowTreasureMap(site).\n"
            + "BUG (latent): site 0 already complete -> pieces |= uninitialised D6.");
        setPreComment(toAddr(0x1939EL), "BUG: all 5 pieces -> skips the loop, D6 (never set here) is ORed into pieces");

        for (Function f : new Function[]{d, m}) println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }
}
