// Prototypes for every Mark Williams C library function found by mwc_match.py
// (names applied by ApplyMwcSymbols.java). Signatures follow the MWC 3.0.9 library
// source (SLIBC/SLIBM): int = 16 bit, doubles returned in D0:D1, helpers that take
// register arguments get custom storage. Works on whichever program is active.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.util.parser.FunctionSignatureParser;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;
import java.util.*;

public class ApplyMwcPrototypes extends GhidraScript {
    // name -> C prototype (stack arguments, MWC order)
    static final String[] STACK = {
        // start-up / exit
        "exit", "void exit(int status)", "_exit", "void _exit(int status)", "_finish", "void _finish(void)",
        "main", "int main(int argc, char** argv, char** envp)",
        // file handles
        "open", "int open(char* name, int mode)", "creat", "int creat(char* name, int mode)",
        "read", "int read(int fd, char* buf, int count)", "write", "int write(int fd, char* buf, int count)",
        "close", "int close(int fd)", "lseek", "long lseek(int fd, long offset, int whence)",
        "unlink", "int unlink(char* name)", "dup", "int dup(int fd)", "dup2", "int dup2(int fd, int fd2)",
        "_getfhtype", "int _getfhtype(int fh)", "_setfhtype", "void _setfhtype(int fh, int fc)",
        "_aliasfh", "int _aliasfh(int fh)", "_seterrno", "long _seterrno(long e)",
        // strings / misc
        "strcat", "char* strcat(char* s1, char* s2)", "strcmp", "int strcmp(char* s1, char* s2)",
        "strcpy", "char* strcpy(char* s1, char* s2)", "strlen", "int strlen(char* s)",
        "strncpy", "char* strncpy(char* s1, char* s2, int n)", "strchr", "char* strchr(char* s, int c)",
        "toupper", "int toupper(int c)", "srand", "void srand(uint n)", "rand", "int rand(void)",
        "setjmp", "int setjmp(long* env)", "longjmp", "void longjmp(long* env, int rval)",
        "peekw", "int peekw(int* p)",
        // math library
        "pow", "double pow(double x, double y)", "sqrt", "double sqrt(double x)",
        "log10", "double log10(double x)", "_two", "double _two(double x)",
        "_pol", "double _pol(double x, double* c, int n)",
        "frexp", "double frexp(double d, int* ep)", "ldexp", "double ldexp(double m, int e)",
        "modf", "double modf(double d, double* dp)", "modfs", "double modfs(double d, double* dp, int e)",
        // compiler floating-point support (stack calling sequences from the .s headers)
        "dladd", "double dladd(double left, double* right)", "dlsub", "double dlsub(double left, double* right)",
        "dlmul", "double dlmul(double left, double* right)", "dldiv", "double dldiv(double left, double* right)",
        "dradd", "double dradd(double left, double right)", "drsub", "double drsub(double left, double right)",
        "drmul", "double drmul(double left, double right)", "drdiv", "double drdiv(double left, double right)",
        "ddladd", "double ddladd(double* left, double* right)", "ddlsub", "double ddlsub(double* left, double* right)",
        "ddlmul", "double ddlmul(double* left, double* right)", "ddldiv", "double ddldiv(double* left, double* right)",
        "ddradd", "double ddradd(double* left, double right)", "ddrsub", "double ddrsub(double* left, double right)",
        "ddrmul", "double ddrmul(double* left, double right)", "ddrdiv", "double ddrdiv(double* left, double right)",
        "dicvt", "double dicvt(int i)", "ducvt", "double ducvt(uint u)",
        "dlcvt", "double dlcvt(long l)", "dvcvt", "double dvcvt(ulong u)",
        "idcvt", "int idcvt(double d)", "udcvt", "uint udcvt(double d)",
        "ldcvt", "long ldcvt(double d)", "vdcvt", "ulong vdcvt(double d)",
        "ircmp", "int ircmp(double left, double right)", "ilcmp", "int ilcmp(double left, double* right)",
        // 32-bit integer support ("l" = denominator/operand by address, "r" = by value)
        "llmul", "long llmul(long l1, long* lp2)", "lrmul", "long lrmul(long l1, long l2)",
        "vlmul", "ulong vlmul(ulong u1, ulong* up2)", "vrmul", "ulong vrmul(ulong u1, ulong u2)",
        "lldiv", "long lldiv(long num, long* den)", "lrdiv", "long lrdiv(long num, long den)",
        "vldiv", "ulong vldiv(ulong num, ulong* den)", "vrdiv", "ulong vrdiv(ulong num, ulong den)",
        "llrem", "long llrem(long num, long* den)", "lrrem", "long lrrem(long num, long den)",
        "vlrem", "ulong vlrem(ulong num, ulong* den)", "vrrem", "ulong vrrem(ulong num, ulong den)",
    };
    // register-argument helpers: name, return type, return regs, then (type name reg)*
    static final String[][] REGS = {
        {"dadd", "double", "D0,D1", "double*", "a", "A0", "double*", "b", "A1"},
        {"dsub", "double", "D0,D1", "double*", "a", "A0", "double*", "b", "A1"},
        {"dmul", "double", "D0,D1", "double*", "a", "A0", "double*", "b", "A1"},
        {"ddiv", "double", "D0,D1", "double*", "divisor", "A0", "double*", "dividend", "A1"},
        {"vmul", "ulong", "D0", "ulong", "u1", "D1", "ulong", "u2", "D2"},
        {"vdiv", "ulong", "D0", "ulong", "num", "D1", "ulong", "den", "D2"},
    };
    static final Map<String, String> NOTE = Map.of(
        "dadd", "*A1 + *A0 -> D0:D1 (dsub: *A1 - *A0). Uses D0-D7.",
        "dsub", "*A1 - *A0 -> D0:D1. Uses D0-D7.",
        "dmul", "*A0 * *A1 -> D0:D1. Uses D0-D7.",
        "ddiv", "*A1 / *A0 -> D0:D1. Uses D0-D7.",
        "vmul", "D1 * D2 -> D0 (unsigned). Returns by JMP (A0), not RTS.",
        "vdiv", "D1 / D2 -> quotient D0, remainder D1. Returns by JMP (A0), not RTS.");

    DataType parseType(String t) throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        boolean ptr = t.endsWith("*");
        String base = ptr ? t.substring(0, t.length() - 1) : t;
        DataType d;
        switch (base) {
            case "double": d = DoubleDataType.dataType; break;
            case "ulong": d = UnsignedLongDataType.dataType; break;
            case "long": d = LongDataType.dataType; break;
            default: d = IntegerDataType.dataType;
        }
        return ptr ? new PointerDataType(d, dtm) : d;
    }

    VariableStorage regs(String spec, int size) throws Exception {
        String[] rs = spec.split(",");
        Register[] r = new Register[rs.length];
        for (int i = 0; i < rs.length; i++) r[i] = currentProgram.getRegister(rs[i]);
        if (r.length == 1 && r[0].getMinimumByteSize() > size)
            return new VariableStorage(currentProgram, r[0].getAddress().add(r[0].getMinimumByteSize() - size), size);
        return new VariableStorage(currentProgram, r);
    }

    Function findFunc(String name) {
        for (Function f : currentProgram.getFunctionManager().getFunctions(true))
            if (f.getName().equals(name)) return f;
        return null;
    }

    @Override public void run() throws Exception {
        int ok = 0, fixedRet = 0;
        List<String> missing = new ArrayList<>(), failed = new ArrayList<>();
        Register d0 = currentProgram.getRegister("D0"), d1 = currentProgram.getRegister("D1");
        for (int i = 0; i < STACK.length; i += 2) {
            Function f = findFunc(STACK[i]);
            if (f == null) { missing.add(STACK[i]); continue; }
            try {
                FunctionDefinitionDataType sig = new FunctionSignatureParser(currentProgram.getDataTypeManager(), null)
                        .parse(f.getSignature(), STACK[i + 1]);
                List<ParameterImpl> ps = new ArrayList<>();
                for (ParameterDefinition pd : sig.getArguments())
                    ps.add(new ParameterImpl(pd.getName(), pd.getDataType(), currentProgram));
                DataType rt = sig.getReturnType();
                f.updateFunction(null, new ReturnParameterImpl(rt, currentProgram), ps,
                        FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.IMPORTED);
                // 8-byte returns (double) live in D0:D1
                if (rt.getLength() == 8) {
                    Parameter ret = f.getReturn();
                    if (!ret.getVariableStorage().toString().contains("D0") || !ret.getVariableStorage().toString().contains("D1")) {
                        List<Parameter> cur = Arrays.asList(f.getParameters());
                        f.setCustomVariableStorage(true);
                        f.getReturn().setDataType(rt, new VariableStorage(currentProgram, d0, d1), true, SourceType.IMPORTED);
                        fixedRet++;
                    }
                }
                f.setStackPurgeSize(0);
                ok++;
            } catch (Exception e) { failed.add(STACK[i] + ": " + e.getMessage()); }
        }
        for (String[] r : REGS) {
            Function f = findFunc(r[0]);
            if (f == null) { missing.add(r[0]); continue; }
            try {
                DataType rt = parseType(r[1]);
                List<ParameterImpl> ps = new ArrayList<>();
                for (int k = 3; k + 2 < r.length; k += 3) {
                    DataType t = parseType(r[k]);
                    ps.add(new ParameterImpl(r[k + 1], t, regs(r[k + 2], t.getLength()), currentProgram));
                }
                f.updateFunction(null, new ReturnParameterImpl(rt, regs(r[2], rt.getLength()), currentProgram), ps,
                        FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.IMPORTED);
                f.setStackPurgeSize(0);
                String c = f.getComment();
                if (c == null || !c.contains(NOTE.get(r[0]))) f.setComment(NOTE.get(r[0]));
                ok++;
            } catch (Exception e) { failed.add(r[0] + ": " + e.getMessage()); }
        }
        println(ok + " prototypes applied (" + fixedRet + " double returns moved to D0:D1)");
        if (!missing.isEmpty()) println("not in this program: " + missing);
        if (!failed.isEmpty()) println("FAILED: " + failed);
    }
}
