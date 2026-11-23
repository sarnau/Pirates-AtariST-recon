// Names Mark Williams C library functions and data found by mwc_match.py.
// args: path to mwc_symbols_<PRG|DAT>.txt  (lines: "F addr name module lib" / "D addr name")
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.util.parser.FunctionSignatureParser;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.FunctionDefinitionDataType;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.*;
import java.util.*;

public class ApplyMwcSymbols extends GhidraScript {
    static final Map<String, String> PROTO = new HashMap<>();
    static {
        String[] p = {
            "exit", "void exit(int status)", "_exit", "void _exit(int status)", "_finish", "void _finish(void)",
            "dup", "int dup(int fd)", "dup2", "int dup2(int fd, int fd2)",
            "open", "int open(char* name, int mode)", "creat", "int creat(char* name, int mode)",
            "read", "int read(int fd, void* buf, int count)", "write", "int write(int fd, void* buf, int count)",
            "close", "int close(int fd)", "lseek", "long lseek(int fd, long offset, int whence)",
            "unlink", "int unlink(char* name)",
            "strcat", "char* strcat(char* dst, char* src)", "strcmp", "int strcmp(char* a, char* b)",
            "strcpy", "char* strcpy(char* dst, char* src)", "strlen", "int strlen(char* s)",
            "strncpy", "char* strncpy(char* dst, char* src, int n)", "strchr", "char* strchr(char* s, int c)",
            "toupper", "int toupper(int c)", "rand", "int rand(void)", "srand", "void srand(int seed)",
            "setjmp", "int setjmp(int* env)", "longjmp", "void longjmp(int* env, int val)",
            "peekw", "int peekw(int* addr)",
            "pow", "double pow(double x, double y)", "sqrt", "double sqrt(double x)", "log10", "double log10(double x)",
            "frexp", "double frexp(double x, int* exp)", "ldexp", "double ldexp(double x, int exp)",
            "modf", "double modf(double x, double* ip)",
            "_getfhtype", "int _getfhtype(int fd)", "_setfhtype", "void _setfhtype(int fd, int type)",
            "_seterrno", "long _seterrno(long err)", "main", "int main(int argc, char** argv, char** envp)",
        };
        for (int i = 0; i < p.length; i += 2) PROTO.put(p[i], p[i+1]);
    }

    @Override public void run() throws Exception {
        List<String> lines = Files.readAllLines(Paths.get(getScriptArgs()[0]));
        int nf = 0, nd = 0, renamed = 0;
        StringBuilder log = new StringBuilder();
        for (String l : lines) {
            String[] t = l.trim().split(" ");
            if (t.length < 3) continue;
            Address a = toAddr(Long.parseLong(t[1], 16));
            String name = t[2];
            if (t[0].equals("D")) {
                createLabel(a, name, true);
                setEOLComment(a, "MWC library data");
                nd++;
                continue;
            }
            Function f = getFunctionAt(a);
            if (f == null) {
                if (getInstructionAt(a) == null) disassemble(a);
                f = createFunction(a, name);
            }
            if (f == null) { log.append("could not create ").append(name).append(" at ").append(a).append('\n'); continue; }
            String old = f.getName();
            if (!old.equals(name)) {
                if (!old.startsWith("FUN_")) log.append(String.format("  %s: %s -> %s%n", a, old, name));
                f.setName(name, SourceType.IMPORTED);
                renamed++;
            }
            String lib = t.length > 4 ? t[4].replace('_', ' ') : "";
            if (!name.equals("main")) {
                f.addTag("MWC_LIB");
                String plate = "Mark Williams C " + lib + ": " + t[3];
                String cur = getPlateComment(a);
                if (cur == null || !cur.startsWith("Mark Williams C"))
                    setPlateComment(a, cur == null ? plate : plate + "\n" + cur);
            }
            String sig = PROTO.get(name);
            if (sig != null) {
                FunctionDefinitionDataType d = new FunctionSignatureParser(currentProgram.getDataTypeManager(), null).parse(f.getSignature(), sig);
                new ApplyFunctionSignatureCmd(a, d, SourceType.IMPORTED).applyTo(currentProgram, monitor);
            }
            nf++;
        }
        println(nf + " functions (" + renamed + " renamed), " + nd + " data labels\n" + log);
    }
}
