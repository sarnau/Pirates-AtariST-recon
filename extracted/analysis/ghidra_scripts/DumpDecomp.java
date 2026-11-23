// Headless helper: decompile the functions given as hex addresses (args after the
// output path) and write their C to the output file. Read-only.
// analyzeHeadless <proj dir> Pirates -process PIRATES_DAT_base10000.bin -noanalysis -readOnly \
//     -scriptPath <dir> -postScript DumpDecomp.java <out.c> 1f66e 1b19c ...
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.io.PrintWriter;

public class DumpDecomp extends GhidraScript {
    @Override public void run() throws Exception {
        String[] a = getScriptArgs();
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        try (PrintWriter pw = new PrintWriter(a[0])) {
            for (int i = 1; i < a.length; i++) {
                Function f = getFunctionContaining(toAddr(Long.parseLong(a[i], 16)));
                if (f == null) { pw.println("// no function at " + a[i]); continue; }
                DecompileResults r = di.decompileFunction(f, 120, monitor);
                pw.println("// ===== " + f.getName() + " @ " + f.getEntryPoint());
                pw.println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "// failed: " + r.getErrorMessage());
            }
        }
        di.dispose();
    }
}
