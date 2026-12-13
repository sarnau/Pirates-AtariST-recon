// Compares every `enum Name { ... };` in source/dat/src/pirates.h with the Ghidra enum of the same name
// in /Pirates (and its 1-byte twin Name8, if there is one): reports members missing on either side and
// values that differ. A source member whose value an earlier member already has is an alias (LOG_RELATION,
// LOG_MISSION_ACCEPTED ...): Ghidra keeps one name per value so the decompile is unambiguous, so aliases
// are not required there. Read-only. Argument: the path of pirates.h (default: the project's).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import java.nio.file.*;
import java.util.*;
import java.util.regex.*;

public class CheckSourceEnums extends GhidraScript {
    @Override public void run() throws Exception {
        String path = getScriptArgs().length > 0 ? getScriptArgs()[0]
            : "/Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/src/pirates.h";
        String src = new String(Files.readAllBytes(Paths.get(path)));
        src = src.replaceAll("(?s)/\\*.*?\\*/", "");                       // drop comments
        Matcher m = Pattern.compile("enum\\s+(\\w+)\\s*\\{([^}]*)\\}").matcher(src);
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        int problems = 0;
        while (m.find()) {
            String name = m.group(1);
            LinkedHashMap<String, Long> members = new LinkedHashMap<>();
            Set<String> aliases = new HashSet<>();
            long next = 0;
            for (String item : m.group(2).split(",")) {
                item = item.trim();
                if (item.isEmpty()) continue;
                String[] kv = item.split("=");
                String k = kv[0].trim();
                long v;
                if (kv.length > 1) {
                    String e = kv[1].trim();
                    v = members.containsKey(e) ? members.get(e) : Long.decode(e);
                } else v = next;
                if (members.containsValue(v)) aliases.add(k);
                members.put(k, v);
                next = v + 1;
            }
            for (String gname : new String[]{name, name + "8"}) {
                DataType dt = dtm.getDataType(new CategoryPath("/Pirates"), gname);
                if (!(dt instanceof ghidra.program.model.data.Enum)) {
                    if (gname.equals(name)) { println(name + ": no Ghidra enum of that name"); problems++; }
                    continue;
                }
                ghidra.program.model.data.Enum e = (ghidra.program.model.data.Enum) dt;
                long mask = e.getLength() >= 8 ? -1L : (1L << (8 * e.getLength())) - 1;
                for (Map.Entry<String, Long> me : members.entrySet()) {
                    if (!e.contains(me.getKey())) {
                        if (!aliases.contains(me.getKey())) { println(gname + ": Ghidra lacks " + me.getKey()); problems++; }
                    }
                    else if ((e.getValue(me.getKey()) & mask) != (me.getValue() & mask)) {
                        println(gname + ": " + me.getKey() + " is " + e.getValue(me.getKey()) + " in Ghidra, " + me.getValue() + " in the source");
                        problems++;
                    }
                }
                for (String n : e.getNames())
                    if (!members.containsKey(n) && !n.equals("LOG_TYPE_MASK")) { println(gname + ": source lacks " + n); problems++; }
            }
            println(name + ": " + members.size() + " members checked");
        }
        println(problems == 0 ? "all source enums agree with Ghidra" : problems + " differences");
    }
}
