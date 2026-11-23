// Leftover clean-ups after the local-naming rounds.
// 1. Named variables still typed undefined*: DrawPictureEx height (short, 121, written but unused) and
//    LoadResource / LoadPreloadResource length (Size: the 4-byte length read in front of the resource data) get real
//    types. DrawSeaSparkles sparkleH / sparkleV / sparkleH2 / sparkleV2 (sp->h / sp->v pushed for MoveTo in phase 6),
//    savedTop / savedRight / savedRowBytes / savedLeft (portBits words copied with move.l pairs), ShowPersonalStatus
//    wealth (gPersonalGold10 pushed early for ShowCStrWindowFormatted) and ExpeditionReport fortyLo (low word of the
//    double 40.0) are 2-byte pieces the decompiler joins with a neighbour: it rejects any type on them ("Unable to use
//    type for symbol"), so they keep undefined2 and only get a name.
//    DecryptOpenResFile takes its key in D6 (OpenResFile: move.w D0w,D6w; bsr): signature void (short key /D6w/).
// 2. Plate comments for ShowMSprCentered, main, FixupMSprBaseAddr, BlockMove, trampoline_to_diskcheck,
//    GetHandleSize, NewPtr and the MidiSend3 thunk at 0x2CB94.
// 3. The 33 TOS trap stubs (XBIOS 0xF00000, GEMDOS 0xF00100, BIOS 0xF00300; ApplyXbiosStubs / ApplyGemdosBiosStubs)
//    lived in uninitialized fake blocks, so decompiling a stub hit "bad instruction data". The blocks are converted
//    to initialized (zero) memory and each stub gets one RTS (0x4E75). Prototypes, custom storage, purge -4, the
//    no-return flag of Pterm and the CALLOTHER_OVERRIDE_CALL references at the trap sites are left unchanged.
// 4. "Unknown calling convention": functions whose convention name is "unknown" get "__stdcall" with
//    Function.setCallingConvention, which keeps custom storage (the MWC float helpers' D0:D1 doubles, the register
//    routines). The callers' decompile is unchanged apart from the warning (checked on all 102 callers).
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.mem.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyLeftoverFixes extends GhidraScript {
    DataTypeManager dtm;

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType sh = ShortDataType.dataType, us = UnsignedShortDataType.dataType;
        DataType size = findType("Size"), ptr = findType("Ptr");

        // ---- 1. undefined-typed named variables
        Function f = fn("DrawPictureEx");
        set(f.getStackFrame(), -0x8, "height", sh, "121: picture height (frame.bottom uses the constant; never read)");
        f = fn("LoadResource");
        set(f.getStackFrame(), -0x8, "length", size, "4-byte data length read before the data; only the low word is used for read()");
        f = fn("LoadPreloadResource");
        set(f.getStackFrame(), -0x8, "length", size, "4-byte data length read before the data; only the low word is used for read()");

        ren(fn("DrawSeaSparkles"),
            "h:20ee2:sparkleH:undef2", "v:20ee2:sparkleV:undef2", "h_00:20f64:sparkleH2:undef2", "v_00:20f64:sparkleV2:undef2",
            "pBVar1:20da6:offscreen", "sVar7:20dce:savedBottom", "uVar2:20dd0:savedTop:undef2", "uVar5:20dd0:savedRight:undef2",
            "uVar3:20dd2:savedRowBytes:undef2", "uVar6:20dd2:savedLeft:undef2", "pcVar4:20dd4:savedBaseAddr",
            "sVar9:20ddc:savedFgColor", "iVar11:20dea:i");
        ren(fn("ShowPersonalStatus"), "wealth:14064:wealth:undef2");
        ren(fn("ExpeditionReport"), "fortyLo:16dfc:fortyLo:undef2");

        // DecryptOpenResFile(short key /D6w/)
        f = fn("DecryptOpenResFile");
        if (f.getParameterCount() == 0) {
            Parameter p = new ParameterImpl("key", sh,
                new VariableStorage(currentProgram, currentProgram.getRegister("D6w")), currentProgram);
            f.updateFunction(f.getCallingConventionName(), f.getReturn(), FunctionUpdateType.CUSTOM_STORAGE, true,
                SourceType.USER_DEFINED, p);
            f.getParameter(0).setComment("disk-check key (DiskProtectionCheck result, low word), passed in D6");
        }

        // ---- 2. plate comments
        plate("ShowMSprCentered", "Draws MSpr resource id centred on the screen: GetResource (LoadResource if purged),\n"
            + "FixupMSprBaseAddr, image = the header bitmap, mask = the same bitmap at baseAddr + height * rowBytes (the mask\n"
            + "plane follows the image). Destination left = 160 - right / 2 + left, top = 100 - height / 2 + top; clip\n"
            + "(0,0)-(319,199), DrawSpriteMasked with the cursor hidden. Does nothing if the resource is missing.");
        plate("main", "C main, called by _start. VerifyLoaderVectors_A, then the tamper check CRC16_Args(DiskProtectionCheck,\n"
            + "267 words, init 0x1234, poly 0x4321) must be 0xC613 or Pterm(2). InitSystem, then loop: TitleMenu (first pass\n"
            + "and whenever Retire returned < 0), PlayCareer, Retire; ends when Retire returns >= 1, then QuitToDesktop.");
        plate("FixupMSprBaseAddr", "Points the MSpr header bitmap at its pixel data: (*h)->header.baseAddr = (*h)->pixels.\n"
            + "Needed after every (re)load because the handle's block can move.");
        plate("BlockMove", "Memory Manager BlockMove(src, dst, count), overlap-safe (memmove). Addresses are masked to 24 bits.\n"
            + "If dst lies inside (src, src + count) it copies backwards, else forwards. Long words when src and dst are\n"
            + "both even (backwards: the count & 3 odd bytes first), single bytes otherwise and for the rest.");
        plate("trampoline_to_diskcheck", "Not a real function: a lone BRA.W 0x2869C. OpenResFile's self-patched word at\n"
            + "0x28682 (0xAF7D + CRC 0xB083 = 0x6000, BRA.W) jumps here, and from here back into OpenResFile's disk-check\n"
            + "path: DiskProtectionCheck / key-disk prompt, DecryptOpenResFile(key), wipe, backup-disk prompt, check B, open\n"
            + "and map read. The decompile follows that code and reads OpenResFile's frame through A6 (unaff_A6).");
        plate("GetHandleSize", "Memory Manager GetHandleSize(h): 0 for a nil or purged handle, else the block size from the\n"
            + "8-byte HeapBlock header in front of *h: (sizeFlags & 0xFFFFFF) - pad (low nibble of the flags byte) - 8.");
        plate("NewPtr", "Memory Manager NewPtr(byteCount): MaxMem(byteCount) (compact / purge), FindFreeBlock (first fit);\n"
            + "marks the block as a pointer block (flags bit 0x40) and returns the address after the 8-byte header, or nil.");
        Function thunk = getFunctionAt(toAddr(0x2CB94L));
        if (thunk != null) thunk.setComment("Thunk: JMP 0x2E47A MidiSend3 (msg in A0). Called (JSR) by SoundUpdateChannel;\n"
            + "the RTS after it at 0x2CB9A is never reached.");

        // ---- 3. TOS trap stubs: initialized fake blocks + one RTS each
        Memory mem = currentProgram.getMemory();
        for (long base : new long[] {0xF00000L, 0xF00100L, 0xF00300L}) {
            MemoryBlock b = mem.getBlock(toAddr(base));
            if (b != null && !b.isInitialized()) {
                b = mem.convertToInitialized(b, (byte) 0);
                b.setComment(b.getComment() + "; zero-filled, one RTS per stub (ApplyLeftoverFixes.java)");
            }
        }
        int stubs = 0;
        for (Function s : currentProgram.getFunctionManager().getFunctions(toAddr(0xF00000L), true)) {
            Address a = s.getEntryPoint();
            if (a.getOffset() >= 0xF00400L) break;
            int purge = s.getStackPurgeSize(); boolean noRet = s.hasNoReturn();
            if (getInstructionAt(a) == null) {
                clearListing(a, a.add(1));
                mem.setShort(a, (short) 0x4E75);
                new DisassembleCommand(a, new AddressSet(a, a.add(1)), false).applyTo(currentProgram, monitor);
            }
            s.setBody(new AddressSet(a, a.add(1)));
            s.setStackPurgeSize(purge); s.setNoReturn(noRet);
            stubs++;
        }
        println(stubs + " trap stubs with an RTS body");

        // ---- 4. "unknown" calling convention -> __stdcall, storage kept
        int cc = 0;
        for (Function g : currentProgram.getFunctionManager().getFunctions(true)) {
            String n = g.getCallingConventionName();
            if (n != null && !n.equals("unknown")) continue;
            String before = storages(g);
            g.setCallingConvention("__stdcall");
            if (!before.equals(storages(g))) println("WARNING storage changed: " + g.getName() + " " + before + " -> " + storages(g));
            cc++;
        }
        println(cc + " functions set from unknown to __stdcall");
    }

    String storages(Function f) {
        StringBuilder sb = new StringBuilder(f.getReturn().getVariableStorage().toString());
        for (Parameter p : f.getParameters()) sb.append(",").append(p.getVariableStorage());
        return sb.toString();
    }

    void plate(String name, String text) throws Exception {
        for (Function f : getGlobalFunctions(name)) f.setComment(text);
    }

    // spec "currentName:firstUsePc:newName[:type]", all resolved from ONE decompile of f
    void ren(Function f, String... specs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        if (hf == null) { println(f.getName() + ": no decompile"); return; }
        java.util.Map<String, HighSymbol> byName = new java.util.HashMap<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); byName.put(h.getName(), h); }
        java.util.Map<HighSymbol, String[]> todo = new java.util.LinkedHashMap<>();
        for (String sp : specs) {
            String[] a = sp.split(":");
            HighSymbol h = byName.get(a[0]);
            long pc = Long.parseLong(a[1], 16);
            boolean wantType = a.length > 3;
            DataType t = wantType ? prim(a[3]) : null;
            if (h == null || h.getPCAddress() == null || h.getPCAddress().getOffset() != pc) {
                h = byName.get(a[2]);                 // re-run: already renamed
                if (h == null) { println(f.getName() + ": " + sp + " not found"); continue; }
                if (!wantType) continue;          // re-apply the type: a rejected type is not visible on the HighSymbol
            } else if (!a[0].equals(a[2]) && byName.containsKey(a[2])) {
                println(f.getName() + ": " + a[2] + " already used"); continue;
            }
            todo.put(h, a);
        }
        for (java.util.Map.Entry<HighSymbol, String[]> e : todo.entrySet()) {
            String[] a = e.getValue();
            HighFunctionDBUtil.updateDBVariable(e.getKey(), a[2], a.length > 3 ? prim(a[3]) : null, SourceType.USER_DEFINED);
        }
    }

    DataType prim(String n) {
        switch (n) {
            case "short": return ShortDataType.dataType;
            case "ushort": return UnsignedShortDataType.dataType;
            case "undef2": return Undefined2DataType.dataType;   // halves of a 4- / 8-byte load: the decompiler rejects a real type
            default: throw new IllegalArgumentException(n);
        }
    }

    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception(name + ": offset " + off + " inside " + v.getName());
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }

    Function fn(String n) throws Exception {
        java.util.List<Function> l = getGlobalFunctions(n);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
}
