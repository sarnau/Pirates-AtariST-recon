// SUPERSEDED by ApplyLoaderPRG.java - do not re-run: it restores old library names and the broken Line-A function at 0x10474.
// Names and documents PIRATES.PRG (AUTO loader), relocated to base 0x10000.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.util.parser.FunctionSignatureParser;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.FunctionDefinitionDataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;

public class LoaderAnnot extends GhidraScript {
    void fn(long off, String name, String proto, String plate) throws Exception {
        Address a = toAddr(off);
        Function f = getFunctionAt(a);
        if (f == null) { disassemble(a); f = createFunction(a, name); }
        if (f == null) { createLabel(a, name, true); }
        else {
            f.setName(name, SourceType.USER_DEFINED);
            if (proto != null) {
                FunctionSignatureParser p = new FunctionSignatureParser(currentProgram.getDataTypeManager(), null);
                FunctionDefinitionDataType sig = p.parse(f.getSignature(), proto);
                new ApplyFunctionSignatureCmd(a, sig, SourceType.USER_DEFINED).applyTo(currentProgram, monitor);
            }
        }
        if (plate != null) setPlateComment(a, plate);
    }
    void lbl(long off, String name, String eol) throws Exception {
        createLabel(toAddr(off), name, true);
        if (eol != null) setEOLComment(toAddr(off), eol);
    }

    @Override public void run() throws Exception {
        fn(0x10000, "_start", null,
            "Mark Williams C crt0. Builds argv (ARGV= environment or the basepage command tail),\n"
          + "sets SP = argv end + _stksize (0x280), Mshrink, remaps handles (fd4=dup(2), fd2=dup(0))\n"
          + "when ARGV= was not used, then main() and exit().");
        fn(0x10122, "main", "int main(void)",
            "Line-A init + hide mouse; save and black the palette; save rez and switch to low rez.\n"
          + "Malloc(0x4800). On a floppy: Dsetdrv(0) unless already A:, Dsetpath(\"\\\").\n"
          + "Load the 32-byte palette (offset 4) and the 192x192 logo from XPIRATES.REZ, copy it to\n"
          + "Physbase at x=64, Mfree, FadeInPalette. InstallJunkVectors, Pexec(0,\"PIRATES.DAT\",\"\",\"\"),\n"
          + "RestoreVectors, restore palette and rez, return the game's exit code. Errors -> Pterm(1).");
        fn(0x10328, "FadeInPalette", "void FadeInPalette(short* target)",
            "Levels 7..1: every component >= level is raised by one; Setpalette; delay level*100.");
        fn(0x10474, "LineA_InitHideMouse", null, "$A000 (Line-A init), $A00A (hide mouse).");
        lbl(0x1047a, "LineA_ShowMouse", "$A009 show mouse (unused)");
        fn(0x1047e, "SupexecRestOfCaller", null,
            "Called with BSR at the top of a routine: pushes opcode $26 over its own return address and\n"
          + "calls XBIOS Supexec, so the rest of the caller runs in supervisor mode.");
        fn(0x10488, "InstallJunkVectors", "void InstallJunkVectors(void)",
            "Supervisor. Saves 14 vectors to saved_vectors and fills them with longs from the copyright\n"
          + "string, each OR'd with 1 (odd -> address error): $10 'Pira', $24 's! S', $80 'T co',\n"
          + "$8C..$B0 'pyri'..'oftw', $BC 'are/'. PIRATES.DAT CRCs these (checks A and B).");
        fn(0x104f0, "RestoreVectors", "void RestoreVectors(void)", "Supervisor. Restores the 14 saved vectors.");
        fn(0x10518, "exit", "void exit(int status)", null);
        fn(0x10532, "_cleanup", "void _cleanup(void)", "Empty stdio cleanup hook.");
        fn(0x1053a, "_exit", "void _exit(int status)", "GEMDOS Pterm.");
        fn(0x1054e, "dup", "int dup(int fd)", "Fdup plus copy of the _iovector device letter.");
        fn(0x1059c, "dup2", "int dup2(int fd, int fd2)", "Fforce.");
        fn(0x105f4, "_iovec_get", "int _iovec_get(int fd)", "Device letter of a handle: -1 'C', -2 'A', -3 'P', else _iovector[fd].");
        fn(0x1064c, "_iovec_set", "void _iovec_set(int fd, int c)", null);
        fn(0x10680, "_devopen", null, "Unused.");
        fn(0x106e8, "_seterr", "int _seterr(long err)", "Stores a negative GEMDOS result in errno, returns -1.");

        lbl(0x1070a, "switch_table_1", null);
        lbl(0x10716, "switch_table_2", null);
        lbl(0x10722, "errno", null);
        lbl(0x10724, "_argvbase", null);
        lbl(0x10728, "_stksize", "0x280");
        lbl(0x1072c, "copyright_and_vector_junk", "source of the junk vector values");
        lbl(0x1079e, "s_root", "\"\\\"");
        lbl(0x107a0, "s_XPIRATES_REZ", null);
        lbl(0x107ad, "s_PIRATES_DAT", null);
        lbl(0x107b9, "pexec_cmdline", "empty command tail");
        lbl(0x107ba, "pexec_env", "empty environment");
        lbl(0x107bc, "_iovector", "-> iovector_default (or ARGV= string)");
        lbl(0x107c0, "iovector_default", "\"CCAP????...\": handle 0-1 console, 2 aux, 3 printer");
        lbl(0x107de, "s_empty", "argv[0]");
        lbl(0x107e0, "saved_vectors", "14 longs");
        println("Loader annotations applied.");
    }
}
