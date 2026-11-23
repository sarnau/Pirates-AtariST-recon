// Locals of the two functions the group scripts missed (their signatures span lines in the dump).
// SeaBattleStatusMessage 0x1EFB2 (event, battle, windPos, msgPos, textPos):
//   fp-0x10A clearRect   Rect cleared in the background colour before the label: left msgPos.h, top msgPos.v - 6,
//                        right 160, bottom msgPos.v + 2 (event 12, enemy sails: left x, right x + 130)
//   fp-0x102 label[256]  the CSTL_SEA_BATTLE_LABELS line
//   fp-0x2   result      returned: 0, the event itself for codes without a label, or DrawShipDamage's result (event 7)
// DrawMaskedBitmap 0x2FBDC: fp-0x4 leftMask / fp-0x2 rightMask - the edge masks of the clipped first / last word column
//   (0xFFFF = unclipped; gLeftEdgeMask / gRightEdgeMask entries).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyMissedLocals extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes("Rect", l);
        DataType rect = null; for (DataType t : l) if (t.getLength() == 8) rect = t;
        if (rect == null) throw new Exception("Rect missing");
        StackFrame fr = getGlobalFunctions("SeaBattleStatusMessage").get(0).getStackFrame();
        set(fr, -0x10e, "clearRect", rect, "label background: msgPos.h, msgPos.v - 6 .. 160, msgPos.v + 2");
        set(fr, -0x106, "label", new ArrayDataType(CharDataType.dataType, 256, 1), "CSTL_SEA_BATTLE_LABELS line");
        set(fr, -0x6, "result", ShortDataType.dataType, "0, the unhandled event, or DrawShipDamage's result");
        fr = getGlobalFunctions("DrawMaskedBitmap").get(0).getStackFrame();
        set(fr, -0x8, "leftMask", UnsignedShortDataType.dataType, "first word column edge mask (0xFFFF = unclipped)");
        set(fr, -0x6, "rightMask", UnsignedShortDataType.dataType, "last word column edge mask (0xFFFF = unclipped)");
        println("SeaBattleStatusMessage / DrawMaskedBitmap locals typed");
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) fr.clearVariable(v.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }
}
