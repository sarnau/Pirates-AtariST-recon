// Finds static (global) doubles in PIRATES.DAT by decompiling every function and
// collecting global addresses that are used as 8-byte values or passed to a
// double / double* parameter. Read-only: prints "addr kind function" lines and
// writes them to the file given as the first script argument.
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import java.io.PrintWriter;
import java.util.*;

public class FindMwcDoubles extends GhidraScript {
    long dataStart = 0x31bd0, dataEnd = 0x3efce;
    TreeMap<Long, TreeSet<String>> hits = new TreeMap<>();

    void hit(long a, String kind, Function f) {
        if (a < dataStart || a + 8 > dataEnd) return;
        hits.computeIfAbsent(a, k -> new TreeSet<>()).add(kind + "@" + f.getName());
    }

    // constant address carried by a varnode (COPY/PTRSUB/INT_ADD of constants)
    Long constAddr(Varnode v, int depth) {
        if (v == null || depth > 4) return null;
        if (v.isConstant()) return v.getOffset();
        PcodeOp d = v.getDef();
        if (d == null) return null;
        switch (d.getOpcode()) {
            case PcodeOp.COPY: case PcodeOp.CAST: return constAddr(d.getInput(0), depth + 1);
            case PcodeOp.PTRSUB: case PcodeOp.INT_ADD: case PcodeOp.PTRADD: {
                Long x = constAddr(d.getInput(0), depth + 1), y = constAddr(d.getInput(1), depth + 1);
                if (x != null && y != null) return x + y;
                return null;
            }
        }
        return null;
    }

    @Override public void run() throws Exception {
        DecompInterface di = new DecompInterface();
        di.toggleCCode(false);
        di.openProgram(currentProgram);
        FunctionManager fm = currentProgram.getFunctionManager();
        int n = 0;
        for (Function f : fm.getFunctions(true)) {
            if (monitor.isCancelled()) break;
            if (f.getTags().toString().contains("MWC_LIB")) continue;   // library internals
            DecompileResults r = di.decompileFunction(f, 60, monitor);
            HighFunction h = r.getHighFunction();
            if (h == null) continue;
            n++;
            Iterator<PcodeOpAST> it = h.getPcodeOps();
            while (it.hasNext()) {
                PcodeOpAST op = it.next();
                // 8-byte global varnodes read or written directly
                for (int i = 0; i < op.getNumInputs(); i++) {
                    Varnode v = op.getInput(i);
                    if (v != null && v.isAddress() && v.getSize() == 8) hit(v.getOffset(), "use8", f);
                }
                Varnode o = op.getOutput();
                if (o != null && o.isAddress() && o.getSize() == 8) hit(o.getOffset(), "def8", f);
                // 8-byte LOAD/STORE through a constant pointer
                if (op.getOpcode() == PcodeOp.LOAD && op.getOutput() != null && op.getOutput().getSize() == 8) {
                    Long a = constAddr(op.getInput(1), 0); if (a != null) hit(a, "load8", f);
                }
                if (op.getOpcode() == PcodeOp.STORE && op.getInput(2).getSize() == 8) {
                    Long a = constAddr(op.getInput(1), 0); if (a != null) hit(a, "store8", f);
                }
                // constant pointers passed to double* parameters
                if (op.getOpcode() == PcodeOp.CALL) {
                    Function callee = fm.getFunctionAt(op.getInput(0).getAddress());
                    if (callee == null) continue;
                    Parameter[] ps = callee.getParameters();
                    for (int i = 1; i < op.getNumInputs() && i - 1 < ps.length; i++) {
                        DataType t = ps[i - 1].getDataType();
                        boolean dptr = t instanceof Pointer && ((Pointer) t).getDataType() instanceof DoubleDataType;
                        boolean dval = t instanceof DoubleDataType;
                        Varnode v = op.getInput(i);
                        if (dptr) { Long a = constAddr(v, 0); if (a != null) hit(a, "ptr>" + callee.getName(), f); }
                        if (dval && v.isAddress()) hit(v.getOffset(), "val>" + callee.getName(), f);
                        if (dval) {
                            PcodeOp d = v.getDef();
                            if (d != null && d.getOpcode() == PcodeOp.LOAD) {
                                Long a = constAddr(d.getInput(1), 0); if (a != null) hit(a, "val>" + callee.getName(), f);
                            }
                        }
                    }
                }
            }
        }
        di.dispose();
        StringBuilder sb = new StringBuilder();
        for (Map.Entry<Long, TreeSet<String>> e : hits.entrySet())
            sb.append(String.format("%x %s%n", e.getKey(), String.join(",", e.getValue())));
        try (PrintWriter pw = new PrintWriter(getScriptArgs()[0])) { pw.print(sb); }
        println(n + " functions decompiled, " + hits.size() + " candidate addresses");
    }
}
