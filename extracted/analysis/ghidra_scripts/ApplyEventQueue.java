// The ported Event Manager's queue: 20 records of 0x14 bytes at 0x37E74, linked into a ring by
// InitEventQueue (0x27ba6: records 0..18 point to the next, record 19 at 0x37FF0 back to the first).
// Each record is a link plus a Macintosh EventRecord; unlike the Mac's EvQEl there is no qType word.
//   +0x00 qLink  +0x04 what  +0x06 message  +0x0A when (VBL count)  +0x0E where (Point: x = gMouseX, then y)  +0x12 modifiers
// PostEvent writes those fields; GetOSEvent / EventAvail copy the 16 bytes from +4 to the caller.
// Head (read) pointer 0x37B9E, tail (write) pointer 0x37BA2; FlushEvents sets head = tail.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplyEventQueue extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        CategoryPath mac = new CategoryPath("/MacTypes");
        DataType shortT = ShortDataType.dataType.clone(dtm), longT = LongDataType.dataType.clone(dtm);
        DataType ulongT = UnsignedLongDataType.dataType.clone(dtm);

        StructureDataType pt = new StructureDataType(mac, "Point", 0, dtm);
        pt.setPackingEnabled(false);
        pt.add(shortT, 2, "h", "x (horizontal) - this port stores x first, unlike the Mac's {v, h}");
        pt.add(shortT, 2, "v", "y (vertical)");
        pt.setDescription("Point as this port lays it out: {h, v} (x first)");
        DataType point = dtm.addDataType(pt, DataTypeConflictHandler.REPLACE_HANDLER);

        StructureDataType er = new StructureDataType(mac, "EventRecord", 0, dtm);
        er.setPackingEnabled(false);
        er.add(shortT, 2, "what", "event code (0 null, 1 mouseDown, 2 mouseUp, 3 keyDown, ...); also the bit in the event mask");
        er.add(longT, 4, "message", "event-specific data (e.g. key code / character)");
        er.add(ulongT, 4, "when", "time posted: VBL count (gVblCount)");
        er.add(point, 4, "where", "mouse position (gMouseX, gMouseY)");
        er.add(shortT, 2, "modifiers", "button / modifier-key state (0x381C6)");
        er.setDescription("Macintosh EventRecord (16 bytes)");
        DataType evrec = dtm.addDataType(er, DataTypeConflictHandler.REPLACE_HANDLER);
        if (evrec.getLength() != 16) throw new Exception("EventRecord is " + evrec.getLength());

        StructureDataType q = new StructureDataType(new CategoryPath("/Pirates"), "EventQElem", 0, dtm);
        q.setPackingEnabled(false);
        DataType qp = new PointerDataType(q, 4, dtm);
        q.add(new PointerDataType(DataType.DEFAULT, 4, dtm), 4, "qLink", "next element of the ring");
        q.add(evrec, 16, "event", null);
        q.setDescription("Event queue element (0x14): link + EventRecord, no qType (differs from the Mac's EvQEl)");
        DataType qe = dtm.addDataType(q, DataTypeConflictHandler.REPLACE_HANDLER);
        // make qLink a self-referencing pointer now that the type exists
        Structure qs = (Structure) qe;
        qs.replaceAtOffset(0, new PointerDataType(qe, 4, dtm), 4, "qLink", "next element of the ring");
        if (qe.getLength() != 0x14) throw new Exception("EventQElem is " + qe.getLength());
        DataType qePtr = new PointerDataType(qe, 4, dtm);

        Address a = toAddr(0x37E74L);
        clearListing(a, a.add(20 * 0x14 - 1));
        createData(a, new ArrayDataType(qe, 20, 0x14));
        label(a, "gEventQueue");
        setPlateComment(a, "gEventQueue: 20 EventQElem linked into a ring by InitEventQueue; head 0x37B9E, tail 0x37BA2.");
        for (Object[] g : new Object[][]{{0x37B9EL, "gEventQHead", "next event to read (GetOSEvent / EventAvail)"},
                                         {0x37BA2L, "gEventQTail", "next free element (PostEvent); queue empty when head == tail"}}) {
            Address ga = toAddr((Long) g[0]);
            clearListing(ga, ga.add(3));
            createData(ga, qePtr);
            label(ga, (String) g[1]);
            setEOLComment(ga, (String) g[2]);
        }

        DataType erp = new PointerDataType(evrec, 4, dtm);
        sig("PostEvent", shortT, "eventNum", shortT, "eventMsg", longT);
        sig("GetOSEvent", shortT, "theEvent", erp);
        sig("GetNextEvent", shortT, "eventMask", shortT, "theEvent", erp);
        sig("EventAvail", shortT, "eventMask", shortT, "theEvent", erp);
        sig("GetMouse", VoidDataType.dataType, "mouseLoc", new PointerDataType(point, 4, dtm));
        Data d = getDataAt(a);
        println("gEventQueue / " + d.getDataType().getName() + " (" + d.getLength() + ")");
    }

    void label(Address a, String n) throws Exception {
        Symbol s = getSymbolAt(a);
        if (s != null && s.getSource() != SourceType.DEFAULT) s.setName(n, SourceType.USER_DEFINED);
        else createLabel(a, n, true, SourceType.USER_DEFINED);
    }

    void sig(String name, DataType ret, Object... params) throws Exception {
        Function f = null;
        for (Function g : currentProgram.getFunctionManager().getFunctions(true)) if (g.getName().equals(name)) { f = g; break; }
        if (f == null) { println("missing: " + name); return; }
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) { println("FAILED " + name + ": " + cmd.getStatusMsg()); return; }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
