// Adds an EOL comment naming the GEMDOS/BIOS/XBIOS call at every TRAP #1/#13/#14.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.Memory;
import java.util.*;

public class AtariTrapComments extends GhidraScript {
    static final Map<Integer,String> GEMDOS = new HashMap<>(), BIOS = new HashMap<>(), XBIOS = new HashMap<>();
    static void p(Map<Integer,String> m, Object... kv) { for (int i = 0; i < kv.length; i += 2) m.put((Integer) kv[i], (String) kv[i+1]); }
    static {
        p(GEMDOS, 0x00,"Pterm0",0x01,"Cconin",0x02,"Cconout",0x06,"Crawio",0x07,"Crawcin",0x08,"Cnecin",0x09,"Cconws",
          0x0a,"Cconrs",0x0b,"Cconis",0x0e,"Dsetdrv",0x19,"Dgetdrv",0x1a,"Fsetdta",0x20,"Super",0x2a,"Tgetdate",
          0x2c,"Tgettime",0x2f,"Fgetdta",0x30,"Sversion",0x31,"Ptermres",0x36,"Dfree",0x39,"Dcreate",0x3a,"Ddelete",
          0x3b,"Dsetpath",0x3c,"Fcreate",0x3d,"Fopen",0x3e,"Fclose",0x3f,"Fread",0x40,"Fwrite",0x41,"Fdelete",
          0x42,"Fseek",0x43,"Fattrib",0x45,"Fdup",0x46,"Fforce",0x47,"Dgetpath",0x48,"Malloc",0x49,"Mfree",
          0x4a,"Mshrink",0x4b,"Pexec",0x4c,"Pterm",0x4e,"Fsfirst",0x4f,"Fsnext",0x56,"Frename",0x57,"Fdatime");
        p(BIOS, 0,"Getmpb",1,"Bconstat",2,"Bconin",3,"Bconout",4,"Rwabs",5,"Setexc",6,"Tickcal",7,"Getbpb",
          8,"Bcostat",9,"Mediach",10,"Drvmap",11,"Kbshift");
        p(XBIOS, 0,"Initmous",2,"Physbase",3,"Logbase",4,"Getrez",5,"Setscreen",6,"Setpalette",7,"Setcolor",
          8,"Floprd",9,"Flopwr",10,"Flopfmt",12,"Midiws",13,"Mfpint",14,"Iorec",15,"Rsconf",16,"Keytbl",17,"Random",
          18,"Protobt",19,"Flopver",20,"Scrdmp",21,"Cursconf",22,"Settime",23,"Gettime",24,"Bioskeys",25,"Ikbdws",
          26,"Jdisint",27,"Jenabint",28,"Giaccess",29,"Offgibit",30,"Ongibit",31,"Xbtimer",32,"Dosound",
          33,"Setprt",34,"Kbdvbase",35,"Kbrate",36,"Prtblk",37,"Vsync",38,"Supexec",39,"Puntaes",64,"Blitmode");
    }
    int w(Memory m, ghidra.program.model.address.Address a) throws Exception { return m.getShort(a) & 0xffff; }

    @Override public void run() throws Exception {
        Memory mem = currentProgram.getMemory();
        Listing lst = currentProgram.getListing();
        int n = 0, unk = 0;
        for (Instruction ins : lst.getInstructions(true)) {
            int op = w(mem, ins.getAddress());
            if ((op & 0xfff0) != 0x4e40) continue;
            int vec = op & 15;
            Map<Integer,String> tab = vec == 1 ? GEMDOS : vec == 13 ? BIOS : vec == 14 ? XBIOS : null;
            if (tab == null) continue;
            String sys = vec == 1 ? "GEMDOS" : vec == 13 ? "BIOS" : "XBIOS";
            Integer fn = null;
            Instruction prev = ins.getPrevious();
            if (prev != null) {
                int po = w(mem, prev.getAddress());
                if (po == 0x3f3c) fn = w(mem, prev.getAddress().add(2));
                else if ((po & 0xfff8) == 0x3f00) {       // move.w Dn,-(sp): find moveq / move.w #imm into Dn
                    int reg = po & 7;
                    Instruction q = prev.getPrevious();
                    for (int k = 0; q != null && k < 6 && fn == null; k++, q = q.getPrevious()) {
                        int qo = w(mem, q.getAddress());
                        if ((qo & 0xf100) == 0x7000 && ((qo >> 9) & 7) == reg) fn = (int) (byte) (qo & 0xff) & 0xffff;
                        else if (qo == (0x303c | (reg << 9))) fn = w(mem, q.getAddress().add(2));
                    }
                }
            }
            String c = fn == null ? sys + " (opcode not found)" : sys + " " + tab.getOrDefault(fn, String.format("#$%x", fn));
            if (fn == null) unk++;
            setEOLComment(ins.getAddress(), c);
            n++;
        }
        println("Commented " + n + " traps (" + unk + " with opcode not found).");
    }
}
