// Writes "address<TAB>name<TAB>kind" for each address in the input list (args[0] = file of FUN_xxxxxxxx / DAT_xxxxxxxx
// tokens, args[1] = output file): the function containing the address, or the symbol / data label at it.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.nio.file.*;
import java.util.*;
public class ExportNamesForAddresses extends GhidraScript {
    @Override public void run() throws Exception {
        String[] a = getScriptArgs();
        List<String> out = new ArrayList<>();
        for (String tok : Files.readAllLines(Paths.get(a[0]))) {
            tok = tok.trim(); if (tok.isEmpty()) continue;
            Address ad = toAddr(Long.parseLong(tok.substring(4), 16));
            String name = "?", kind = "?";
            Function f = getFunctionAt(ad);
            if (f != null) { name = f.getName(); kind = "function"; }
            else {
                Symbol s = getSymbolAt(ad);
                Function in = getFunctionContaining(ad);
                if (s != null && !s.getName().startsWith("DAT_") && !s.getName().startsWith("LAB_")) { name = s.getName(); kind = "symbol"; }
                else if (in != null) { name = in.getName() + "+0x" + Long.toHexString(ad.subtract(in.getEntryPoint())); kind = "inside"; }
                else { Data d = getDataContaining(ad);
                    if (d != null && d.getLabel() != null) { name = d.getLabel() + "+0x" + Long.toHexString(ad.subtract(d.getAddress())); kind = "indata"; } }
            }
            out.add(tok + "\t" + name + "\t" + kind);
        }
        Files.write(Paths.get(a[1]), out);
        println("wrote " + out.size());
    }
}
