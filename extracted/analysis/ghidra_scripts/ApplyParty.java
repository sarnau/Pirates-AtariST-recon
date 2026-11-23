// Declares the 28-byte party block and applies it: Party gParty at 0x38010 (the player's fleet) and
// Party gOtherParties[3] at 0x3802C (land parties left behind by DivideParty, drawn by
// MapPlaceOtherParties). Needs Ship (ApplyShips.java) and Nation8 (ApplyCityStruct.java).
// Offsets +0x0B, +0x0F, +0x11, +0x12 are never accessed (absolute or through a party pointer).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;

public class ApplyParty extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType ship = dtm.getDataType(cat, "Ship");
        DataType nation = dtm.getDataType(cat, "Nation8");
        if (ship == null || nation == null) throw new Exception("run ApplyShips.java and ApplyCityStruct.java first");

        StructureDataType s = new StructureDataType(cat, "Party", 0, dtm);
        s.setPackingEnabled(false);
        s.add(ByteDataType.dataType, 1, "x", "map point x (0..159)");
        s.add(ByteDataType.dataType, 1, "y", "map point y (0..199)");
        s.add(UnsignedShortDataType.dataType, 2, "crew", "men");
        s.add(ByteDataType.dataType, 1, "cannon", "guns");
        s.add(nation, 1, "nation", "flag the party sails under");
        s.add(UnsignedShortDataType.dataType, 2, "gold10", "gold / 10");
        s.add(ByteDataType.dataType, 1, "foodTons", "food, whole tons; food = foodTons << 8 | foodFrac");
        s.add(ByteDataType.dataType, 1, "goodsTons", "goods (tons)");
        s.add(ByteDataType.dataType, 1, "cargo2Tons", "second cargo: hides / tobacco / sugar by era (tons)");
        s.add(ByteDataType.dataType, 1, "unused0b", "never accessed");
        s.add(ByteDataType.dataType, 1, "foodFrac", "food, fraction of a ton eaten day by day (low byte of the 16-bit food value)");
        s.add(ByteDataType.dataType, 1, "fleetPoints", "sum over ships of (type & 7)*2 + 2 (hold capacity)");
        s.add(ByteDataType.dataType, 1, "shipCount", "ships in use in ships[]; 0 = party slot free");
        s.add(ByteDataType.dataType, 1, "unused0f", "never accessed");
        s.add(ByteDataType.dataType, 1, "morale", "crew morale");
        s.add(ByteDataType.dataType, 1, "unused11", "never accessed");
        s.add(ByteDataType.dataType, 1, "unused12", "never accessed");
        s.add(new ArrayDataType(ship, 8, 1), 8, "ships", "ships[0] is the flagship");
        s.add(ship, 1, "spareShip", "9th slot: a ship captured with a full fleet waits here while you choose one to let go (CaptureShip 0x1de5a)");
        s.setDescription("Party / fleet block, 28 bytes (saved as is in the save game)");
        DataType party = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (party.getLength() != 0x1C) throw new Exception("Party is " + party.getLength() + " bytes");

        Address p = toAddr(0x38010L);
        clearListing(p, p.add(0x1C * 4 - 1));
        createData(p, party);
        name(p, "gParty");
        setPlateComment(p, "gParty: the player's fleet (Party, 28 bytes). The old field labels (gCrew, gGold10, gShips, ...) stay as labels inside it.");
        Address o = toAddr(0x3802CL);
        createData(o, new ArrayDataType(party, 3, 0x1C));
        name(o, "gOtherParties");
        setPlateComment(o, "gOtherParties: up to 3 land parties split off by DivideParty (Party, shipCount 0 = free slot).");
        for (Address a : new Address[]{p, o}) {
            Data d = getDataAt(a);
            println(getSymbolAt(a) + " / " + d.getDataType().getName() + " (" + d.getLength() + ")");
        }
    }

    void name(Address a, String n) throws Exception {
        Symbol s = getSymbolAt(a);
        if (s != null && s.getName().equals(n)) { s.setPrimary(); return; }
        createLabel(a, n, true, SourceType.USER_DEFINED);
    }
}
