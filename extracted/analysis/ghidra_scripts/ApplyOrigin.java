// Local-coordinate origin (one for all ports): gOriginH 0x3A074, gOriginV 0x3A076 (words).
//   SetOrigin(h, v) (0x28114) stores them - Mac meaning: (h, v) becomes the local coordinate of the screen's
//   top-left, so SetOrigin(-r.left, -r.top) makes (0, 0) the corner of r.
//   Drawing converts local -> screen by subtracting them (MoveTo, InvertRect, ReplaceColorInRect ...);
//   GetMouse converts screen -> local by adding them.
//   MoveTo(h, v) (0x281a8): gThePort->pnLoc = (h - gOriginH, v - gOriginV).
// Both take two words at +8 / +10 and return nothing.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyOrigin extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType.clone(dtm);
        Object[][] g = {{0x3A074L, "gOriginH", "local h of the screen's left edge (SetOrigin); screen x = local h - gOriginH"},
                        {0x3A076L, "gOriginV", "local v of the screen's top edge (SetOrigin); screen y = local v - gOriginV"}};
        for (Object[] x : g) {
            Address a = toAddr((Long) x[0]);
            clearListing(a, a.add(1));
            createData(a, shortT);
            Symbol s = getSymbolAt(a);
            if (s != null && s.getSource() != SourceType.DEFAULT) s.setName((String) x[1], SourceType.USER_DEFINED);
            else createLabel(a, (String) x[1], true, SourceType.USER_DEFINED);
            setEOLComment(a, (String) x[2]);
        }
        sig(0x281A8L, "MoveTo", "h", "v", "Sets the pen of gThePort to local (h, v): pnLoc = (h - gOriginH, v - gOriginV).");
        sig(0x28114L, "SetOrigin", "h", "v", "Makes (h, v) the local coordinate of the screen's top-left (gOriginH/V), as on the Mac; "
            + "SetOrigin(-r.left, -r.top) puts local (0, 0) at the corner of r. One origin for all ports.");
    }

    void sig(long addr, String name, String p1, String p2, String comment) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        DataType shortT = ShortDataType.dataType.clone(dtm);
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(VoidDataType.dataType);
        d.setArguments(new ParameterDefinition[]{new ParameterDefinitionImpl(p1, shortT, null), new ParameterDefinitionImpl(p2, shortT, null)});
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        f.setComment(comment);
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
