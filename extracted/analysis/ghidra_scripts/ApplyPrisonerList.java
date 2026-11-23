// Defines CaptainId (1-byte packed captain identity) and applies it:
//   CaptainId gPrisoners[8] at 0x3A484 (0 = empty slot); ushort gEncounterCaptain at 0x3A478
//   (accessed as a word; its low byte is a CaptainId).
// Layout from FormatCaptainName (0x26ff8): bits 0-2 rank -> CSt#4[rank + 2] (Captain..Duke);
// bits 3-6 surname index (id >> 3; 4 names per nation, so bits 5-6 = nation); bit 7 pirate
// (name from the pirate list instead, no title). Status screen (CSt#130): "%n (hunter)" / "%n (pirate)".
// Uses: OfferRansom 0x130fe ransom = (rank+1)*50*(1..3); DeliverPirates 0x12e76 hands a pirate to a
// governor of nation bits 5-6 for +(rank/2 + 1) reputation; CaptureShip 0x1de5a adds the captain
// (bit 7 set when the ship was a pirate, nation 4); LeaveTown 0x101a6 may lose one (CStr 0x92).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;

public class ApplyPrisonerList extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        for (long a : new long[]{0x3A478L, 0x3A484L}) {
            Data d = getDataAt(toAddr(a));
            println("before " + Long.toHexString(a) + ": " + getSymbolAt(toAddr(a)) + " / " + (d == null ? "-" : d.getDataType().getName()));
        }
        StructureDataType s = new StructureDataType(cat, "CaptainId", 1, dtm);
        s.setPackingEnabled(false);
        s.insertBitFieldAt(0, 1, 0, ByteDataType.dataType, 3, "rank", "title CSt#4[rank + 2]: 0 Captain .. 7 Duke; ransom (rank+1)*50*(1..3)");
        s.insertBitFieldAt(0, 1, 3, ByteDataType.dataType, 2, "name", "surname within the nation's four");
        s.insertBitFieldAt(0, 1, 5, ByteDataType.dataType, 2, "nation", "0 Spain, 1 England, 2 France, 3 Holland (for a pirate: the nation that wants him)");
        s.insertBitFieldAt(0, 1, 7, ByteDataType.dataType, 1, "pirate", "1 pirate (pirate name list, no title), 0 hunter / naval captain");
        s.setDescription("Packed captain identity: rank:3 name:2 nation:2 pirate:1 (LSB first); 0 = none");
        DataType cid = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (cid.getLength() != 1) throw new Exception("CaptainId is " + cid.getLength() + " bytes");

        Address p = toAddr(0x3A484L);
        clearListing(p, p.add(7));
        createData(p, new ArrayDataType(cid, 8, 1));
        name(p, "gPrisoners");
        setPlateComment(p, "gPrisoners: 8 captured captains (CaptainId, 0 = empty). Ransomed in OfferRansom, pirates delivered to a governor in DeliverPirates, listed on the status screen (CSt#130).");

        // 0x3A478 is only ever accessed as a word (move.w / clr.w / or.w); the low byte holds the CaptainId
        Address e = toAddr(0x3A478L);
        clearListing(e, e.add(1));
        createData(e, UnsignedShortDataType.dataType);
        name(e, "gEncounterCaptain");
        setEOLComment(e, "captain of the ship met / mission pirate: word, low byte = CaptainId (rank:3 name:2 nation:2 pirate:1), 0 = none");
        String note = "Decompiler artifact: the reputation reward uses the prisoner's rank from the byte read BEFORE the slot is cleared (rank/2 + 1); Ghidra shows it as a read of gPrisoners[i].rank after the clear.";
        Function dp = getFunctionAt(toAddr(0x12E76L));
        String old = dp.getComment();
        if (old == null || !old.contains("Decompiler artifact")) dp.setComment((old == null ? "" : old + "\n") + note);
        for (long a : new long[]{0x3A478L, 0x3A484L}) {
            Data d = getDataAt(toAddr(a));
            println("after " + Long.toHexString(a) + ": " + getSymbolAt(toAddr(a)) + " / " + d.getDataType().getName() + " (" + d.getLength() + ")");
        }
    }

    void name(Address a, String n) throws Exception {
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(n, SourceType.USER_DEFINED);
        else createLabel(a, n, true, SourceType.USER_DEFINED);
    }
}
