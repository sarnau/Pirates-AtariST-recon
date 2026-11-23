// The one-button dialog helpers around gSingleButton (0x37e50, a Button - see ApplyButtonsMisc.java) and PtInRect.
//   short PtInRect(Point pt, Rect *r)         0x280d8 - 1 if left <= h <= right and top <= v <= bottom (edges inclusive)
//   short PtInSingleButton(Point pt)          0x27894 - PtInRect(pt, &gSingleButton.rect)
//   short TrackSingleButton(Point pt)         0x278ae - TrackButton(&gSingleButton, pt): 1 if released inside
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class ApplySingleButton extends GhidraScript {
    DataTypeManager dtm;

    DataType findType(String name) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(name, l);
        if (l.isEmpty()) throw new Exception("type " + name + " missing");
        return l.get(0);
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        DataType point = findType("Point"), rectP = new PointerDataType(findType("Rect"), 4, dtm);

        sig(0x280D8L, "PtInRect", shortT, "1 if pt lies in r (all four edges inclusive), else 0.", "pt", point, "r", rectP);
        sig(0x27894L, "PtInSingleButton", shortT, "PtInRect(pt, &gSingleButton.rect): 1 if pt is on the one-button dialog's button.", "pt", point);
        sig(0x278AEL, "TrackSingleButton", shortT, "TrackButton(&gSingleButton, pt): tracks the mouse on the one-button dialog's button, "
            + "1 if released inside.", "pt", point);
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
        if (old == null || !old.contains(comment.substring(0, 20))) f.setComment(comment + (old == null ? "" : "\n" + old));
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
