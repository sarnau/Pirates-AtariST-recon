// PIRATES.DAT 0x3741A was named gArgv, but crt0 (_start) fills it with the environment vector first: envp strings from
// basepage+0x2C, a NULL, then argv (_cmdname + the command tail, or the ARGV= strings). main gets it as its envp.
// Renamed gEnvp (MWC's _argvbase, as in PIRATES.PRG 0x10724). The loader starts PIRATES.DAT with an empty
// environment, so crt0 never sets D3 and always takes the command-tail path.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.symbol.*;
public class RenameDatEnvp extends GhidraScript {
    @Override public void run() throws Exception {
        Symbol s = getSymbolAt(toAddr(0x3741AL));
        if (s == null) throw new Exception("no symbol at 0x3741A");
        if (!s.getName().equals("gEnvp")) s.setName("gEnvp", SourceType.USER_DEFINED);
        setEOLComment(toAddr(0x3741AL), "MWC _argvbase: envp vector (environment strings, NULL), argv follows; set by crt0 _start, passed to main as envp");
        println("0x3741A -> gEnvp");
    }
}
