// Mouse position globals, kept by the VBL / IKBD mouse handler (0x2f2d8..0x2f312):
//   0x381E6 gMouseX = clamp(x + dx, 0, 319)     0x381E8 gMouseY = clamp(y + dy, 0, 199)
// (dx, dy accumulated from the IKBD packets at 0x381E2 / 0x381E4). Read by PostEvent, GetOSEvent,
// GetMouse and the cursor routines (SaveUnderCursor(x, y)).
// Also corrects /MacTypes Point and Rect: this port stores x first, unlike the Macintosh order.
//   PostEvent writes gMouseX at where+0 and gMouseY at where+2; GetMouse sets loc[0] = originX + gMouseX.
//   DrawScreenTiles builds rects as {x, y, x + 0x8f, y + 0x57} and centres text on words 0 and 2.
// So Point = {h, v} and Rect = {left, top, right, bottom} here.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;

public class ApplyMousePosition extends GhidraScript {
    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType shortT = ShortDataType.dataType.clone(dtm);

        Structure pt = (Structure) dtm.getDataType(mac, "Point");
        pt.replaceAtOffset(0, shortT, 2, "h", "x (horizontal) - this port stores x first, unlike the Mac's {v, h}");
        pt.replaceAtOffset(2, shortT, 2, "v", "y (vertical)");
        pt.setDescription("Point as this port lays it out: {h, v} (x first)");
        Structure r = (Structure) dtm.getDataType(mac, "Rect");
        String[] f = {"left", "top", "right", "bottom"};
        for (int i = 0; i < 4; i++) r.replaceAtOffset(2 * i, shortT, 2, f[i], i == 0 ? "x first, unlike the Mac's {top, left, bottom, right}" : null);
        r.setDescription("Rectangle as this port lays it out: {left, top, right, bottom}");

        for (Object[] g : new Object[][]{{0x381E6L, "gMouseX", "mouse x, 0..319 (clamped in the mouse handler at 0x2f2ee)"},
                                         {0x381E8L, "gMouseY", "mouse y, 0..199 (clamped in the mouse handler at 0x2f308)"}}) {
            Address a = toAddr((Long) g[0]);
            clearListing(a, a.add(1));
            createData(a, shortT);
            Symbol s = getSymbolAt(a);
            if (s != null && s.getSource() != SourceType.DEFAULT) s.setName((String) g[1], SourceType.USER_DEFINED);
            else createLabel(a, (String) g[1], true, SourceType.USER_DEFINED);
            setEOLComment(a, (String) g[2]);
            println(getSymbolAt(a) + " / " + getDataAt(a).getDataType().getName());
        }
    }
}
