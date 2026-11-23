// 1. Engine A5 base: the labels A5_001 .. A5_017 (0x37D1D .. 0x37D33, created by ApplyGlobals.java) are only the engine
//    base plus a displacement, not globals; the decompile showed e.g. (&A5_014)[battle->partyOfs] for gParty byte +0x13.
//    They are deleted and gEngineA5Base 0x37D1C is typed byte[0x1C] (up to the end of gMerchantPictureVariants 0x37D37),
//    so the accesses read gEngineA5Base[battle->resultOfs], *(short *)(gEngineA5Base + battle->panelOfs + 8), ...
//    The comments of ApplyEngineOffsetComments.java say which global each offset reaches.
// 2. gEngineResult 0x3E9BC (was undefined1; 0x3E9BD .. 0x3E9C3 are unused): union EngineResult
//      code     byte  the engine's exit code (sea battle event, land battle 2 won / 3 lost, melee 4 = again, voyage event)
//      mapView  Point MapVoyageEngine stores viewX * 2 / viewY * 2 here (A5 + resultOfs, 4 bytes) for BuildMapView
// Re-run after ApplyGlobals.java (which re-creates the A5_ labels).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyEngineBaseAndResult extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        SymbolTable st = currentProgram.getSymbolTable();
        int del = 0;
        for (long a = 0x37D1DL; a <= 0x37D37L; a++)
            for (Symbol s : st.getSymbols(toAddr(a))) if (s.getName().startsWith("A5_")) { s.delete(); del++; }
        Address base = toAddr(0x37D1CL);
        Data d = getDataAt(base);
        if (d == null || d.getLength() != 0x1C) {
            clearListing(base, toAddr(0x37D37L));
            createData(base, new ArrayDataType(ByteDataType.dataType, 0x1C, 1));
        }
        Symbol s = getSymbolAt(base);
        if (s == null || !"gEngineA5Base".equals(s.getName())) createLabel(base, "gEngineA5Base", true, SourceType.USER_DEFINED);
        setEOLComment(base, "A5 of MapVoyageEngine / SeaBattleStep / MeleeStep (and their helpers' a5Base): engine data is reached as "
            + "gEngineA5Base[block->xxxOfs + k]; typed byte[0x1C] only to the end of gMerchantPictureVariants (whose last 14 towns' "
            + "bytes these are) - ApplyEngineBaseAndResult.java");

        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes("Point", l);
        DataType point = null; for (DataType t : l) if (t.getLength() == 4 && t instanceof Structure) point = t;
        if (point == null) throw new Exception("Point missing");
        UnionDataType u = new UnionDataType(new CategoryPath("/Pirates"), "EngineResult", dtm);
        u.add(ByteDataType.dataType, "code", "engine exit code: sea battle event, land battle 2 won / 3 lost, melee 4 = fight again, voyage event code");
        u.add(point, "mapView", "MapVoyageEngine only: viewX * 2 / viewY * 2 for BuildMapView (written through A5 + resultOfs)");
        u.setDescription("gEngineResult 0x3E9BC - ApplyEngineBaseAndResult.java");
        DataType ut = dtm.addDataType(u, DataTypeConflictHandler.REPLACE_HANDLER);
        Address r = toAddr(0x3E9BCL);
        clearListing(r, r.add(3));
        createData(r, ut);
        Symbol rs = getSymbolAt(r);
        if (rs == null || !"gEngineResult".equals(rs.getName())) createLabel(r, "gEngineResult", true, SourceType.USER_DEFINED);
        println("deleted " + del + " A5_ labels; gEngineA5Base byte[0x1C]; gEngineResult -> EngineResult");
    }
}
