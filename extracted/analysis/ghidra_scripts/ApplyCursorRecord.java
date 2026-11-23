// Mouse cursor records (from DrawMouseCursor 0x2f442 / SaveUnderCursor 0x2f638):
//   struct Cursor (0xCC = 204 bytes)
//     +0x00 image[20][4]  ushort  20 rows x 4 interleaved bit-plane words (the pointer advances 8 bytes per row)
//     +0xA0 mask[20]      ushort  1 = draw the image pixel, 0 = keep the screen (lea a1@(160),a2; 2 bytes per row)
//     +0xC8 hotH, +0xCA hotV short subtracted from the mouse position (subw a1@(200)/(202))
//   Cursor gCursors[6] at 0x363D8 (ends at 0x368A0, where the font width table starts):
//     0 cutlass, black blade - standard (InitCursor)      1 cutlass, blue blade - ShowTreasureMap
//     2/3 hourglass, orange sand - 2-frame animation (PauseGame)
//     4/5 hourglass, white/blue sand - 2-frame animation (SaveGameDialog, PauseGame modes 1 and 4)
//   The VBL handler (0x2f346..) flips 2 <-> 3 and 4 <-> 5 on a timer while gCursorAnimate is set.
// Globals: gCursor 0x381DE (Cursor *, current), gCursorScreen 0x381DA (Ptr, screen base it is drawn into),
//   gCursorAnimate 0x38212 (word, set by SetCursor when the cursor is 2 or 4).
// Prototypes: SetCursor(Cursor *c) 0x2f9ac, InitCursor(void) 0x2fa22, InitMouseDriver(Ptr screen, Cursor *c) 0x2f840.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.*;

public class ApplyCursorRecord extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType ushortT = UnsignedShortDataType.dataType.clone(dtm), shortT = ShortDataType.dataType.clone(dtm);
        DataType ptr = dtm.getDataType(new CategoryPath("/MacTypes"), "Ptr");
        if (ptr == null) throw new Exception("run ApplyMacMemoryTypes.java first");

        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "Cursor", 0, dtm);
        s.setPackingEnabled(false);
        s.add(new ArrayDataType(new ArrayDataType(ushortT, 4, 2), 20, 8), 160, "image", "20 rows x 4 interleaved bit-plane words");
        s.add(new ArrayDataType(ushortT, 20, 2), 40, "mask", "per row: 1 = draw the image pixel, 0 = keep the screen");
        s.add(shortT, 2, "hotH", "hotspot x, subtracted from the mouse x");
        s.add(shortT, 2, "hotV", "hotspot y, subtracted from the mouse y");
        s.setDescription("Mouse cursor: 16x20, 4 planes + mask + hotspot (204 bytes)");
        DataType cur = dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
        if (cur.getLength() != 0xCC) throw new Exception("Cursor is " + cur.getLength());
        DataType curp = new PointerDataType(cur, 4, dtm);

        Address a = toAddr(0x363D8L);
        clearListing(a, a.add(6 * 0xCC - 1));
        createData(a, new ArrayDataType(cur, 6, 0xCC));
        label(a, "gCursors");
        setPlateComment(a, "gCursors[6]: 0 cutlass (standard), 1 blue cutlass (treasure map), 2/3 hourglass with orange sand "
            + "(animation frames), 4/5 hourglass with white/blue sand (animation frames). Rendered: images/cursors/cursors.png");

        Object[][] g = {{0x381DEL, "gCursor", curp, "current cursor (SetCursor / InitCursor)"},
                        {0x381DAL, "gCursorScreen", ptr, "screen base the cursor is drawn into (InitMouseDriver)"},
                        {0x38212L, "gCursorAnimate", ushortT, "non-zero: the VBL flips the hourglass frames (gCursors 2<->3, 4<->5)"}};
        for (Object[] x : g) {
            Address ga = toAddr((Long) x[0]);
            DataType t = (DataType) x[2];
            clearListing(ga, ga.add(t.getLength() - 1));
            createData(ga, t);
            label(ga, (String) x[1]);
            setEOLComment(ga, (String) x[3]);
        }

        sig(0x2F9ACL, "SetCursor", "Sets gCursor (redrawing it if visible); sets gCursorAnimate for the animated hourglasses.", "c", curp);
        sig(0x2FA22L, "InitCursor", "Selects the standard cutlass cursor gCursors[0] and redraws it.");
        sig(0x2F840L, "InitMouseDriver", "Hooks the IKBD joystick/mouse vectors, installs the keyboard handler, sets gCursorScreen "
            + "and gCursor, clears the mouse state and the VBL counter.", "screen", ptr, "c", curp);
    }

    void label(Address a, String n) throws Exception {
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(n, SourceType.USER_DEFINED);
        else createLabel(a, n, true, SourceType.USER_DEFINED);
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
        f.setComment(old != null && old.contains("joyvec") ? old : comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
