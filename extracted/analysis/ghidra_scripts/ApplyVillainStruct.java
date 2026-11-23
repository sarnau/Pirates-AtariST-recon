// Defines the 8-byte "evil Spaniard" record and applies it: Villain gVillains[4] at 0x3AFA6.
// Created by 0x12c0c (governor tells you), moved by MoveVillains 0x12332 (was MovePirates), confronted in 0x10dd0, reported by
// informants (InquireAboutVillains), wiped when a relative is rescued. See analysis/open_data.md.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;

public class ApplyVillainStruct extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        Address at = toAddr(0x3AFA6L);
        Data before = getDataAt(at);
        println("before: " + getSymbolAt(at) + " / " + (before == null ? "-" : before.getDataType().getName()));

        StructureDataType s = new StructureDataType(cat, "Villain", 0, dtm);
        s.setPackingEnabled(false);
        s.add(ByteDataType.dataType, 1, "nationPlus1", "active: nation + 1 (always 1 = Spain); 0 = free slot");
        s.add(ByteDataType.dataType, 1, "id", "villain id = group*8 + rand(8), group 0-3 unique; builds the name %n (FormatCaptainName)");
        s.add(ByteDataType.dataType, 1, "unused2", "set to 6 on creation (0x12d84), never used; only read by an off-by-one in InquireAboutVillains (0x190a6) and discarded");
        s.add(ByteDataType.dataType, 1, "town", "current town index (bits 0-5); empty = gTownCount + 1. The trail loops treat it as trail[-1]");
        s.add(new ArrayDataType(ByteDataType.dataType, 4, 1), 4, "trail",
              "the 4 previous towns, newest first: MoveVillains shifts trail[3..0] = trail[2..-1] (town -> trail[0], the oldest "
              + "drops out). Bits 0-5 town index, empty = gTownCount + 1. Bit 7 is set by InquireAboutVillains on the entry an "
              + "informant reported, but every reader masks with & 0x3F, so it has no effect");
        s.setDescription("Evil Spaniard who knows where a lost relative is (8 bytes)");
        DataType v = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (v.getLength() != 8) throw new Exception("Villain is " + v.getLength() + " bytes");

        clearListing(at, at.add(4 * 8 - 1));
        createData(at, new ArrayDataType(v, 4, 8));
        Symbol sym = getSymbolAt(at);
        if (sym != null && sym.getSource() != SourceType.DEFAULT) sym.setName("gVillains", SourceType.USER_DEFINED);
        else createLabel(at, "gVillains", true, SourceType.USER_DEFINED);
        setPlateComment(at, "gVillains: 4 evil Spaniards who know where a lost relative is (Villain, 8 bytes each). Saved in the save game; all wiped when a relative is rescued.");
        Data d = getDataAt(at);
        println("after: " + getSymbolAt(at) + " / " + d.getDataType().getName() + " (" + d.getLength() + ")");
    }
}
