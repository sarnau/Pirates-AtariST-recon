// 0x37BA6: the system event mask (Mac low-memory global SysEvtMask). Only read, as a word, by
// PostEvent (and.w 0x37ba6,D0 at 0x27c10): an event is queued only if bit 'what' is set. Never written;
// initial value 0xFFEF = everyEvent minus keyUpMask (bit 4, keyUpEvt), the classic Mac default.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.symbol.*;

public class ApplySysEvtMask extends GhidraScript {
    @Override public void run() throws Exception {
        Address a = toAddr(0x37BA6L);
        clearListing(a, a.add(1));
        createData(a, UnsignedShortDataType.dataType);
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName("gSysEvtMask", SourceType.USER_DEFINED);
        else createLabel(a, "gSysEvtMask", true, SourceType.USER_DEFINED);
        setEOLComment(a, "SysEvtMask: PostEvent queues event 'what' only if (gSysEvtMask & 1 << what); 0xFFEF = all but keyUp (bit 4)");
        println(getSymbolAt(a) + " / " + getDataAt(a).getDataType().getName() + " = " + getDataAt(a).getValue());
    }
}
