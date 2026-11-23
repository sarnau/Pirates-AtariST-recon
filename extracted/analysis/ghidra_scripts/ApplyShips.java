// Declares the player's fleet: Ship gShips[8] at 0x38023 (party block gParty 0x38010 + 0x13;
// count in gShipCount 0x3801E). One byte per ship: low nibble ShipType (CSt#11), high nibble damage.
// All accesses are byte-wide (move.b / andi.b). The flagship is gShips[0].
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;

public class ApplyShips extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        Address at = toAddr(0x38023L);
        Data before = getDataAt(at);
        println("before: " + getSymbolAt(at) + " / " + (before == null ? "-" : before.getDataType().getName()));

        EnumDataType t = new EnumDataType(cat, "ShipType", 1);
        String[] n = {"SHIP_PINNACE", "SHIP_SLOOP", "SHIP_BARQUE", "SHIP_FLUYT", "SHIP_MERCHANTMAN",
                      "SHIP_FRIGATE", "SHIP_WAR_GALLEON", "SHIP_GALLEON", "SHIP_FAST_GALLEON"};
        for (int i = 0; i < n.length; i++) t.add(n[i], i);
        t.setDescription("Ship type (CSt#11); row of the Main speed table; types > 2 use the GALL sprites");
        DataType st = dtm.addDataType(t, DataTypeConflictHandler.REPLACE_HANDLER);

        StructureDataType s = new StructureDataType(cat, "Ship", 1, dtm);
        s.setPackingEnabled(false);
        s.insertBitFieldAt(0, 1, 0, st, 4, "type", "ShipType; fleet points += (type & 7)*2 + 2");
        s.insertBitFieldAt(0, 1, 4, ByteDataType.dataType, 4, "damage", "damage 0..15 (stored back after a battle as (damage & 0xF0) + type)");
        s.setDescription("One ship of a party: type:4 damage:4 (LSB first)");
        DataType ship = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (ship.getLength() != 1) throw new Exception("Ship is " + ship.getLength() + " bytes");

        clearListing(at, at.add(7));
        createData(at, new ArrayDataType(ship, 8, 1));
        Symbol sym = getSymbolAt(at);
        if (sym != null && sym.getSource() != SourceType.DEFAULT) sym.setName("gShips", SourceType.USER_DEFINED);
        else createLabel(at, "gShips", true, SourceType.USER_DEFINED);
        setPlateComment(at, "gShips: the player's ships (gParty + 0x13), gShipCount entries used; gShips[0] is the flagship. Other parties (0x3802C, 28 bytes each) keep theirs at the same offset.");
        Data d = getDataAt(at);
        println("after: " + getSymbolAt(at) + " / " + d.getDataType().getName() + " (" + d.getLength() + ")");
    }
}
