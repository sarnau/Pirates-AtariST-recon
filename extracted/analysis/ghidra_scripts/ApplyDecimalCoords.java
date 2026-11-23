// Screen / map coordinates in decimal: every hex constant the decompiler shows in a coordinate position gets a
// decimal equate (what Ghidra's "Convert -> Signed Decimal" does), so the listing and the decompiler print 176 instead
// of 0xb0. Coordinate positions:
//   A. arguments of calls whose parameter name is a coordinate (x, y, h, v, left, top, right, bottom, width, height,
//      dh, dv, dx, dy, boxX, centerX, srcH, dstV, x64, y32, firstLine, rowLines ...), whole argument expression,
//      but not the arguments of a call nested inside it;
//   B. the right-hand side of an assignment to a coordinate field (Rect left/top/right/bottom, Point h/v, ...X / ...Y
//      fields such as playerX, stormDy, numbersY) or a coordinate global (gOriginH, gSceneHeight ...);
//   C. a constant compared directly with such a field (where.v < 0x35).
// Not converted: array indices ([...]), masks and shift counts (next to & | ^ << >>), nested calls' arguments.
// Locals / parameters named x, y, h, v, ... count as coordinates like fields (not pointers; an assignment to a local
// counts only when its right-hand side reads no non-coordinate field). Values -9..9 and below -999 are left alone. The script first removes the
// decimal equates of an earlier run.
// The equate goes on the instruction operand when the constant is one; otherwise on the constant's dynamic hash (as
// the decompiler's Convert action does). Character literals and constants already shown in decimal are skipped.
// args: optional function name (test on one function), "dry" to only list.
//@category Pirates
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
import java.util.*;
import java.util.regex.Pattern;

public class ApplyDecimalCoords extends GhidraScript {
    static final Pattern PARAM = Pattern.compile(
        "^(x|y|h|v|h1|h2|v1|v2|x1|x2|y1|y2|dh|dv|dx|dy|left|top|right|bottom|width|height|boxX|boxY|centerX|centerY|"
        + "srcH|srcV|dstH|dstV|x64|y32|firstLine|rowLines)$");
    static final Pattern FIELD = Pattern.compile(
        "^(x|y|h|v|cx|cy|dx|dy|left|top|right|bottom|width|height|[a-z][A-Za-z]*(X|Y|H|V|Dx|Dy|Height|Width)|"
        + "[A-Za-z]+_(x|y)|textX(Player|Enemy))$");
    static final Pattern HEX = Pattern.compile("^-?0x[0-9a-fA-F]+$");
    static final Set<String> CMP = new HashSet<>(Arrays.asList("<", "<=", ">", ">=", "==", "!="));

    EquateTable et;
    int onOperand, onHash, skipped;
    boolean dry;
    Map<String, Integer> perFunc = new TreeMap<>();

    @Override public void run() throws Exception {
        String[] a = getScriptArgs();
        String only = null;
        for (String s : a) { if (s.equals("dry")) dry = true; else only = s; }
        et = currentProgram.getEquateTable();
        // re-runnable: drop the decimal equates of an earlier run (no other script creates numeric equates)
        if (!dry && only == null) {
            List<String> old = new ArrayList<>();
            for (Iterator<Equate> it = et.getEquates(); it.hasNext(); ) { Equate e = it.next(); if (e.getName().matches("^-?\\d+(_[0-9a-f]+)?$")) old.add(e.getName()); }
            for (String n : old) et.removeEquate(n);
            println("removed " + old.size() + " old decimal equates");
        }
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            if (only != null && !f.getName().equals(only)) continue;
            DecompileResults r = d.decompileFunction(f, 60, monitor);
            if (!r.decompileCompleted()) { println("FAIL " + f.getName()); continue; }
            Set<ClangToken> marked = new LinkedHashSet<>();
            walk(r.getCCodeMarkup(), marked);
            for (ClangToken t : marked) convert(f, t, r.getHighFunction());
        }
        println("equates on operands " + onOperand + ", on dynamic hashes " + onHash + ", skipped " + skipped);
        StringBuilder sb = new StringBuilder();
        for (Map.Entry<String, Integer> e : perFunc.entrySet()) sb.append(e.getKey()).append(' ').append(e.getValue()).append(", ");
        println(sb.toString());
    }

    void walk(ClangNode n, Set<ClangToken> marked) {
        if (n instanceof ClangStatement) {
            List<ClangToken> toks = new ArrayList<>();
            flatten(n, toks);
            statement(toks, marked);
            return;
        }
        // tokens outside statements (if / while / for conditions) are scanned run by run
        List<ClangToken> run = new ArrayList<>();
        for (int i = 0; i < n.numChildren(); i++) {
            ClangNode c = n.Child(i);
            if (c instanceof ClangToken) {
                ClangToken t = (ClangToken) c;
                if (!(t instanceof ClangBreak) && !(t instanceof ClangCommentToken) && !t.getText().trim().isEmpty()) run.add(t);
                continue;
            }
            if (c instanceof ClangStatement || c instanceof ClangFunction || c instanceof ClangReturnType || c instanceof ClangFuncProto) {
                statement(run, marked); run = new ArrayList<>();
                walk(c, marked);
                continue;
            }
            if (isExpressionGroup(c)) { flatten(c, run); continue; }
            statement(run, marked); run = new ArrayList<>();
            walk(c, marked);
        }
        statement(run, marked);
    }

    // a plain token group without statements inside belongs to the surrounding condition
    boolean isExpressionGroup(ClangNode c) {
        if (!(c instanceof ClangTokenGroup) || c instanceof ClangStatement) return false;
        for (int i = 0; i < c.numChildren(); i++) if (!(c.Child(i) instanceof ClangToken) && !isExpressionGroup(c.Child(i))) return false;
        return true;
    }

    void flatten(ClangNode n, List<ClangToken> out) {
        if (n instanceof ClangToken) {
            ClangToken t = (ClangToken) n;
            if (!(t instanceof ClangBreak) && !t.getText().trim().isEmpty() && !(t instanceof ClangCommentToken)) out.add(t);
            return;
        }
        for (int i = 0; i < n.numChildren(); i++) flatten(n.Child(i), out);
    }

    boolean isConst(ClangToken t) {
        if (!(t instanceof ClangVariableToken)) return false;
        Varnode vn = t.getVarnode();
        return vn != null && vn.isConstant() && HEX.matcher(t.getText()).matches();
    }

    void statement(List<ClangToken> t, Set<ClangToken> marked) {
        // A: calls
        for (int i = 0; i + 1 < t.size(); i++) {
            if (!(t.get(i) instanceof ClangFuncNameToken) || !t.get(i + 1).getText().equals("(")) continue;
            Function callee = callee((ClangFuncNameToken) t.get(i));
            int depth = 0, arg = 0, start = i + 2;
            for (int j = i + 1; j < t.size(); j++) {
                String s = t.get(j).getText();
                if (s.equals("(")) depth++;
                else if (s.equals(")")) { depth--; if (depth == 0) { markArg(callee, arg, t, start, j, marked); break; } }
                else if (s.equals(",") && depth == 1) { markArg(callee, arg, t, start, j, marked); arg++; start = j + 1; }
            }
        }
        // B: assignments
        for (int i = 1; i < t.size(); i++) {
            String s = t.get(i).getText();
            if (!(t.get(i) instanceof ClangOpToken) || !(s.equals("=") || s.equals("+=") || s.equals("-="))) continue;
            ClangToken lhs = t.get(i - 1);
            boolean local = lhs instanceof ClangVariableToken && !lhs.getText().startsWith("g");
            if (coordName(lhs) && !(local && readsOtherFields(t, i + 1))) markRange(t, i + 1, t.size(), marked);
            break;
        }
        // C: comparisons
        for (int i = 1; i + 1 < t.size(); i++) {
            if (!(t.get(i) instanceof ClangOpToken) || !CMP.contains(t.get(i).getText())) continue;
            if (coordName(t.get(i - 1)) && isConst(t.get(i + 1)) && !bitwise(t, i + 1)) marked.add(t.get(i + 1));
            if (isConst(t.get(i - 1)) && !bitwise(t, i - 1)) {                  // 0x13f < box.right: end of the member chain
                int j = i + 1;
                while (j + 2 < t.size() && (t.get(j + 1).getText().equals(".") || t.get(j + 1).getText().equals("->"))) j += 2;
                if (j < t.size() && coordName(t.get(j))) marked.add(t.get(i - 1));
            }
        }
    }

    boolean coordName(ClangToken t) {
        if (t instanceof ClangFieldToken) return FIELD.matcher(t.getText()).matches();
        if (t instanceof ClangVariableToken && !t.getText().startsWith("g") && PARAM.matcher(t.getText()).matches()) {
            Varnode vn = t.getVarnode();
            if (vn != null && vn.isConstant()) return false;
            HighVariable hv = t.getHighVariable();
            return hv == null || !(hv.getDataType() instanceof ghidra.program.model.data.Pointer);
        }
        if (t instanceof ClangVariableToken && t.getText().startsWith("g")) return FIELD.matcher(t.getText().substring(1).isEmpty() ? "" :
            Character.toLowerCase(t.getText().charAt(1)) + t.getText().substring(2)).matches();
        return false;
    }

    // a local named dy that is assigned from city->gold1000 ... is not a coordinate
    boolean readsOtherFields(List<ClangToken> t, int from) {
        for (int j = from; j < t.size(); j++) if (t.get(j) instanceof ClangFieldToken && !FIELD.matcher(t.get(j).getText()).matches()) return true;
        return false;
    }

    Function callee(ClangFuncNameToken ft) {
        PcodeOp op = ft.getPcodeOp();
        if (op == null || op.getOpcode() != PcodeOp.CALL) return null;
        return getFunctionAt(op.getInput(0).getAddress());
    }

    void markArg(Function callee, int arg, List<ClangToken> t, int from, int to, Set<ClangToken> marked) {
        if (callee == null) return;
        Parameter[] ps = callee.getParameters();
        if (arg >= ps.length || !PARAM.matcher(ps[arg].getName()).matches()) return;
        markRange(t, from, to, marked);
    }

    // constants in t[from, to), skipping the argument lists of nested calls
    void markRange(List<ClangToken> t, int from, int to, Set<ClangToken> marked) {
        for (int j = from; j < to; j++) {
            if (t.get(j) instanceof ClangFuncNameToken && j + 1 < to && t.get(j + 1).getText().equals("(")) {
                int depth = 0;
                for (j = j + 1; j < to; j++) {
                    String s = t.get(j).getText();
                    if (s.equals("(")) depth++;
                    else if (s.equals(")") && --depth == 0) break;
                }
                continue;
            }
            if (t.get(j).getText().equals("[")) {           // array index: not a coordinate
                int depth = 0;
                for (; j < to; j++) {
                    String s = t.get(j).getText();
                    if (s.equals("[")) depth++;
                    else if (s.equals("]") && --depth == 0) break;
                }
                continue;
            }
            if (isConst(t.get(j)) && !bitwise(t, j)) marked.add(t.get(j));
        }
    }

    static final Set<String> BIT = new HashSet<>(Arrays.asList("&", "|", "^", "<<", ">>", "&=", "|=", "^=", "<<=", ">>=", "~"));

    // masks and shift counts stay hex
    boolean bitwise(List<ClangToken> t, int j) {
        return (j > 0 && BIT.contains(t.get(j - 1).getText())) || (j + 1 < t.size() && BIT.contains(t.get(j + 1).getText()));
    }

    void convert(Function f, ClangToken t, HighFunction hf) throws Exception {
        Varnode vn = t.getVarnode();
        int size = vn.getSize();
        long raw = vn.getOffset();
        long signed = size >= 8 ? raw : (raw << (64 - 8 * size)) >> (64 - 8 * size);
        boolean neg = t.getText().startsWith("-");
        long value = neg ? -Long.decode(t.getText().substring(1)) : Long.decode(t.getText());
        String name = Long.toString(value);
        if (value > -10 && value < 10) { skipped++; return; }          // already decimal-looking; 0x0 is a NULL pointer
        if (value < -999) { skipped++; return; }                      // e.g. 0xE84E stack garbage over a Rect
        PcodeOp op = t.getPcodeOp();
        if (op == null) { skipped++; return; }
        Address at = op.getSeqnum().getTarget();
        Instruction ins = getInstructionAt(at);
        int opIndex = -1;
        if (ins != null) for (int o = 0; o < ins.getNumOperands() && opIndex < 0; o++)
            for (Object x : ins.getOpObjects(o))
                if (x instanceof Scalar && (((Scalar) x).getSignedValue() == signed || ((Scalar) x).getUnsignedValue() == raw)) { opIndex = o; break; }
        if (dry) { println(f.getName() + " " + at + " " + t.getText() + " -> " + name + (opIndex >= 0 ? " op" + opIndex : " hash")); return; }
        long eqValue = opIndex >= 0 ? scalarValue(ins, opIndex, signed, raw) : raw;
        Equate eq = equateFor(name, eqValue);
        if (eq == null) { skipped++; return; }
        if (opIndex >= 0) {
            Equate old = et.getEquate(at, opIndex, eqValue);
            if (old != null && !old.getName().equals(name)) old.removeReference(at, opIndex);
            eq.addReference(at, opIndex);
            onOperand++;
        } else {
            DynamicHash dh = new DynamicHash(vn, 0);
            eq.addReference(dh.getHash(), dh.getAddress());
            onHash++;
        }
        perFunc.merge(f.getName(), 1, Integer::sum);
    }

    long scalarValue(Instruction ins, int o, long signed, long raw) {
        for (Object x : ins.getOpObjects(o)) if (x instanceof Scalar) {
            Scalar s = (Scalar) x;
            if (s.getSignedValue() == signed) return s.getSignedValue();
            if (s.getUnsignedValue() == raw) return s.getUnsignedValue();
        }
        return raw;
    }

    // one equate per (name, value); a second value with the same name (e.g. -1 as 0xFFFF and 0xFFFFFFFF) gets none
    Equate equateFor(String name, long value) throws Exception {
        Equate e = et.getEquate(name);
        if (e == null) return et.createEquate(name, value);
        if (e.getValue() == value) return e;
        String alt = name + "_" + Long.toHexString(value);
        Equate e2 = et.getEquate(alt);
        return e2 != null ? (e2.getValue() == value ? e2 : null) : null;
    }
}
