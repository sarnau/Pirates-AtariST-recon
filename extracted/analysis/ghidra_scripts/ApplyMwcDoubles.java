// Creates the MWCDouble struct (Mark Williams C / DEC VAX D-float layout) and applies it
// to the static doubles listed in the file given as first argument (lines "addr ...").
// Each one is named dv_<value> ('.' -> '_', '-' -> 'm'; later duplicates get _2, _3 ...)
// and gets an EOL comment with its value. Safe to run more than once.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.math.BigDecimal;
import java.nio.file.*;
import java.util.*;

public class ApplyMwcDoubles extends GhidraScript {

    static double decode(byte[] b) {
        long v = 0;
        for (byte x : b) v = (v << 8) | (x & 0xff);
        int sign = (int) (v >>> 63), exp = (int) ((v >>> 55) & 0xff);
        if (exp == 0) return 0.0;
        long m = (1L << 55) | (v & ((1L << 55) - 1));          // 0.1fff... with the hidden bit
        double d = Math.scalb((double) m, exp - 128 - 56);
        return sign == 1 ? -d : d;
    }

    static String valueName(double d) {
        String s = new BigDecimal(Double.toString(d)).stripTrailingZeros().toPlainString();
        return "dv_" + s.replace("-", "m").replace(".", "_");
    }

    DataType makeStruct() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        CategoryPath cp = new CategoryPath("/Pirates");
        StructureDataType s = new StructureDataType(cp, "MWCDouble", 0, dtm);
        s.setPackingEnabled(true);
        // big-endian: bitfields are allocated from the most significant bit of the first word
        s.addBitField(UnsignedLongDataType.dataType, 1, "sign", "1 = negative");
        s.addBitField(UnsignedLongDataType.dataType, 8, "exponent", "excess 128; 0 means the value is 0.0");
        s.addBitField(UnsignedLongDataType.dataType, 23, "mantissa_hi", "top 23 fraction bits (hidden leading 1)");
        s.add(UnsignedLongDataType.dataType, "mantissa_lo", "low 32 fraction bits");
        s.setDescription("Mark Williams C double, DEC VAX D-float layout (not IEEE): "
            + "value = (-1)^sign * 0.1mantissa(binary) * 2^(exponent-128); 55-bit fraction with a hidden 1.");
        return dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    @Override public void run() throws Exception {
        DataType T = makeStruct();
        println("MWCDouble length " + T.getLength());
        if (T instanceof Structure) {
            for (DataTypeComponent c : ((Structure) T).getComponents())
                println(String.format("  %-12s offset %d %s", c.getFieldName(), c.getOffset(),
                    c.isBitFieldComponent() ? "bits " + ((BitFieldDataType) c.getDataType()).getBitOffset()
                                              + "+" + ((BitFieldDataType) c.getDataType()).getBitSize() : ""));
        }
        SymbolTable st = currentProgram.getSymbolTable();
        Map<String, Integer> used = new HashMap<>();
        StringBuilder out = new StringBuilder();
        for (String l : Files.readAllLines(Paths.get(getScriptArgs()[0]))) {
            l = l.trim();
            if (l.isEmpty()) continue;
            Address a = toAddr(Long.parseLong(l.split(" ")[0], 16));
            byte[] b = getBytes(a, 8);
            double v = decode(b);
            String base = valueName(v);
            int n = used.merge(base, 1, Integer::sum);
            String name = n == 1 ? base : base + "_" + n;
            clearListing(a, a.add(7));
            createData(a, T);
            for (Symbol s : st.getSymbols(a))
                if (s.getSource() == SourceType.DEFAULT || s.getName().startsWith("DAT_")) s.delete();
            Symbol s = st.createLabel(a, name, SourceType.USER_DEFINED);
            s.setPrimary();
            String val = new BigDecimal(Double.toString(v)).stripTrailingZeros().toPlainString();
            setEOLComment(a, "MWC double = " + val + "  (" + l.substring(l.indexOf(' ') + 1) + ")");
            out.append(String.format("%s %-12s %s%n", a, name, val));
        }
        println(out.toString());
    }
}
