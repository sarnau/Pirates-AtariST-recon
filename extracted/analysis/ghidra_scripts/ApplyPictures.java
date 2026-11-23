// Scene pictures and their colour variants (offsets checked in the listing).
//   short DrawPictureEx(short x, short y, short id, short variantA, short variantB)  0x24034 - builds the frame Rect
//         {x, y, x + w, y + 121} (w = 0x99; 0x129 for the two-panel pictures 100 ALLEY, 101 FORT, 103 DECK, with x capped
//         at 31) moved up to y 77 if it would pass line 199, and calls LoadAnimPicture. id 0x5A (90 TOWN2) forces
//         variantA 1; id 0x5B is TOWN2 with variantA 2. Returns 1 (callers ignore it).
//   short DrawPicture(short x, short y, short id)  0x24012 - DrawPictureEx(x, y, id, 0, 0): random variants.
//   void  LoadPalC(short id, short variantA, short variantB)  0x24206 - GetResource('PalC', id): two PalCGroups back to
//         back; ApplyPalCVariant on each, the chosen variants go to gLastVariantA/B.
//   short ApplyPalCVariant(PalCGroup *group, short variant)  0x24298 (was MaybeChooseAnimVariant) - variant 0 -> random
//         1..5; then XBIOS 7 Setcolor(entry.index, entry.colours[variant - 1]) for every entry; returns the variant used.
//   void  GetLastPictureVariants(uchar *variantA, uchar *variantB)  0x242f8 - the variants of the last picture (callers
//         store them per town so the town keeps its look).
// PalC resource = PalCGroup A, PalCGroup B; PalCGroup = short count + count x PalCEntry {short index; ushort colours[5]}
// (12 bytes; ST 0RGB colours). See data/PalC_decoded.txt.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyPictures extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath cat = new CategoryPath("/Pirates");
        DataType shortT = ShortDataType.dataType.clone(dtm), ushortT = UnsignedShortDataType.dataType.clone(dtm);
        DataType rect = dtm.getDataType(new CategoryPath("/MacTypes"), "Rect");
        if (rect == null) throw new Exception("run ApplyHandleFunctions.java first");

        StructureDataType e = new StructureDataType(cat, "PalCEntry", 0, dtm);
        e.setPackingEnabled(false);
        e.add(shortT, 2, "index", "palette colour index to replace");
        e.add(new ArrayDataType(ushortT, 5, 2), 10, "colours", "the 5 alternatives (ST 0RGB), chosen by variant 1..5");
        e.setDescription("One recolourable palette entry of a PalC group (12 bytes)");
        DataType ent = dtm.addDataType(e, DataTypeConflictHandler.REPLACE_HANDLER);
        StructureDataType g = new StructureDataType(cat, "PalCGroup", 0, dtm);
        g.setPackingEnabled(false);
        g.add(shortT, 2, "count", "number of entries");
        g.add(new ArrayDataType(ent, 1, 12), 12, "entries", "count entries (variable length; at least one shown)");
        g.setDescription("A PalC colour-variant group: count + count PalCEntry; a PalC resource holds two groups back to back");
        DataType grp = dtm.addDataType(g, DataTypeConflictHandler.REPLACE_HANDLER);
        DataType grpp = new PointerDataType(grp, 4, dtm);

        for (Object[] x : new Object[][]{{0x376C8L, "gLastVariantA", "variant (1..5) used for PalC group A by the last picture"},
                                         {0x376CAL, "gLastVariantB", "variant (1..5) used for PalC group B by the last picture"}}) {
            Address a = toAddr((Long) x[0]);
            clearListing(a, a);
            createData(a, ByteDataType.dataType);
            Symbol s = getSymbolAt(a);
            if (s != null && s.getSource() != SourceType.DEFAULT) s.setName((String) x[1], SourceType.USER_DEFINED);
            else createLabel(a, (String) x[1], true, SourceType.USER_DEFINED);
            setEOLComment(a, (String) x[2]);
        }

        Function ap = getFunctionAt(toAddr(0x24298L));
        if (ap != null && ap.getName().equals("MaybeChooseAnimVariant")) ap.setName("ApplyPalCVariant", SourceType.USER_DEFINED);
        setPreComment(toAddr(0x242D6L), "XBIOS 7 Setcolor(entry->index, entry->colours[variant - 1]); entry += 12 bytes");
        setPreComment(toAddr(0x24262L), "group B = group A + (count * 6 + 1) words, right after group A's entries");
        sig(0x24298L, "ApplyPalCVariant", shortT, "Variant 0 picks a random 1..5; then sets every entry's palette colour with XBIOS 7 "
            + "Setcolor(entry.index, entry.colours[variant - 1]). Returns the variant used.", "group", grpp, "variant", shortT);
        sig(0x24206L, "LoadPalC", VoidDataType.dataType, "Applies the colour variants of picture id: GetResource('PalC', id) holds two "
            + "PalCGroups back to back; ApplyPalCVariant(groupA, variantA) and (groupB, variantB); the variants used go to "
            + "gLastVariantA/B. No PalC resource: nothing changes.", "id", shortT, "variantA", shortT, "variantB", shortT);
        sig(0x24034L, "DrawPictureEx", shortT, "Shows scene picture id at (x, y) with colour variants A/B (0 = random): frame "
            + "{x, y, x + 0x99, y + 121}, or 0x129 wide for the two-panel pictures 100 ALLEY / 101 FORT / 103 DECK (x capped at 31); "
            + "moved up to y 77 if it would pass line 199. 0x5A (TOWN2) forces variant A 1, 0x5B is TOWN2 with variant A 2. "
            + "Calls LoadAnimPicture; returns 1.", "x", shortT, "y", shortT, "id", shortT, "variantA", shortT, "variantB", shortT);
        sig(0x24012L, "DrawPicture", shortT, "DrawPictureEx(x, y, id, 0, 0): picture with random colour variants.",
            "x", shortT, "y", shortT, "id", shortT);
        sig(0x242F8L, "GetLastPictureVariants", VoidDataType.dataType, "Returns gLastVariantA/B, the variants of the last picture "
            + "(callers keep them per town and pass them back to DrawPictureEx).",
            "variantA", new PointerDataType(UnsignedCharDataType.dataType, 4, dtm),
            "variantB", new PointerDataType(UnsignedCharDataType.dataType, 4, dtm));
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
        f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
