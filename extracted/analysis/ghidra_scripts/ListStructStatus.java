// Lists /Pirates structures: size, defined fields, fields without a comment, undefined bytes.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
public class ListStructStatus extends GhidraScript {
    @Override public void run() throws Exception {
        java.util.Iterator<Structure> it = currentProgram.getDataTypeManager().getAllStructures();
        while (it.hasNext()) {
            Structure s = it.next();
            if (!s.getCategoryPath().getPath().startsWith("/Pirates")) continue;
            int def = 0, unc = 0, undef = 0;
            for (DataTypeComponent c : s.getComponents()) {
                if (c.getDataType() == DataType.DEFAULT) { undef += c.getLength(); continue; }
                def++;
                if (c.getComment() == null || c.getComment().isEmpty()) unc++;
            }
            println(String.format("%-28s %5d fields %3d uncommented %3d undef %d", s.getName(), s.getLength(), def, unc, undef));
        }
    }
}
