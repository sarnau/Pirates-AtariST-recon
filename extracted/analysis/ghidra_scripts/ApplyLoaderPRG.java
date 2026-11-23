// PIRATES.PRG (AUTO loader, PIRATES_PRG_base10000.bin): full clean-up, the same treatment as PIRATES.DAT.
// Re-runnable; supersedes LoaderAnnot.java (same names, except the MWC library names from mwc_library.md).
// 1. Types: BASEPAGE (/TOS, the GEMDOS basepage) and M68kVectors (/Pirates, the same field names as in the DAT);
//    gVectors at 0 (VECTORS block) so the vector accesses read gVectors.trace etc.
// 2. TOS trap stubs, as in the DAT (ApplyXbiosStubs / ApplyGemdosBiosStubs / ApplyLeftoverFixes): initialized fake
//    blocks XBIOS 0xF00000 + 4 * fn and GEMDOS 0xF00100 + 4 * fn, one RTS per stub, custom storage from Stack[0x2],
//    purge -4, result in D0; every trap #1 / #14 gets a primary CALLOTHER_OVERRIDE_CALL reference to its stub.
//    (The XBIOS layout differs from the DAT's: here it is 4 * fn.)
// 3. Line-A: Ghidra's 68000 SLEIGH has no line-A opcodes, so LineA_InitHideMouse at 0x10474 ($A000, $A00A, RTS)
//    decompiled as "bad instruction". The words there become data; the function is a stub in the fake block LINEA
//    0xF00400 (one RTS), and main's JSR at 0x1012E gets a primary CALL_OVERRIDE_UNCONDITIONAL reference to it.
// 4. Prototypes, header comments, no-return flags (Pterm, _exit, exit, _start), "unknown" convention -> __stdcall
//    (custom storage kept), globals, stack frames and register variables.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.mem.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;

public class ApplyLoaderPRG extends GhidraScript {
    DataTypeManager dtm;
    DataType sh, us, lg, ul, ch, v, vp, cp, shp, usp;
    java.util.Map<Long, Address> xbios = new java.util.HashMap<>(), gemdos = new java.util.HashMap<>();

    @Override public void run() throws Exception {
        if (!currentProgram.getName().startsWith("PIRATES_PRG")) throw new Exception("run on PIRATES_PRG_base10000.bin only");
        dtm = currentProgram.getDataTypeManager();
        sh = ShortDataType.dataType; us = UnsignedShortDataType.dataType; lg = LongDataType.dataType;
        ul = UnsignedLongDataType.dataType; ch = CharDataType.dataType; v = VoidDataType.dataType;
        vp = ptr(v); cp = ptr(ch); shp = ptr(sh); usp = ptr(us);

        DataType bp = basepage();
        DataType vecT = vectors();

        // ---- 2. TOS trap stubs
        block("XBIOS", 0xF00000L, 0x100);
        block("GEMDOS", 0xF00100L, 0x200);
        block("LINEA", 0xF00400L, 0x10);
        x(2, "Physbase", vp, "XBIOS 2: physical screen address");
        x(4, "Getrez", sh, "XBIOS 4: current resolution (0 low, 1 medium, 2 high)");
        x(5, "Setscreen", v, "XBIOS 5: set logical / physical screen (-1 keeps it) and resolution (-1 keeps it)",
            "logLoc", vp, "physLoc", vp, "rez", sh);
        x(6, "Setpalette", v, "XBIOS 6: load 16 colour words at the next VBL", "palette", usp);
        x(7, "Setcolor", us, "XBIOS 7: set colour colorNum (color -1 only reads it); returns the old colour",
            "colorNum", sh, "color", sh);
        x(38, "Supexec", lg, "XBIOS 38: call func in supervisor mode", "func", vp);
        g(0x0E, "Dsetdrv", lg, false, "GEMDOS 0x0E: set the current drive; returns the drive bit map", "drive", sh);
        g(0x19, "Dgetdrv", lg, false, "GEMDOS 0x19: current drive (0 = A:)");
        g(0x3B, "Dsetpath", lg, false, "GEMDOS 0x3B: set the current directory of the current drive", "path", cp);
        g(0x3D, "Fopen", lg, false, "GEMDOS 0x3D: open a file (mode 0 read); handle or negative error", "name", cp, "mode", sh);
        g(0x3E, "Fclose", lg, false, "GEMDOS 0x3E: close a file", "handle", sh);
        g(0x3F, "Fread", lg, false, "GEMDOS 0x3F: read count bytes; bytes read or error", "handle", sh, "count", lg, "buf", vp);
        g(0x42, "Fseek", lg, false, "GEMDOS 0x42: seek (mode 0 start, 1 current, 2 end); new position", "offset", lg, "handle", sh, "mode", sh);
        g(0x45, "Fdup", lg, false, "GEMDOS 0x45: duplicate a standard handle", "handle", sh);
        g(0x46, "Fforce", lg, false, "GEMDOS 0x46: redirect standard handle std to handle", "std", sh, "handle", sh);
        g(0x48, "Malloc", vp, false, "GEMDOS 0x48: allocate size bytes (-1: largest free block); 0 if none", "size", lg);
        g(0x49, "Mfree", lg, false, "GEMDOS 0x49: free a Malloc block", "block", vp);
        g(0x4A, "Mshrink", lg, false, "GEMDOS 0x4A: shrink a block (first word 0)", "zero", sh, "block", vp, "size", lg);
        g(0x4B, "Pexec", lg, false, "GEMDOS 0x4B: mode 0 = load and go; returns the child's exit code (or a negative error)",
            "mode", sh, "name", cp, "cmdline", cp, "env", cp);
        g(0x4C, "Pterm", v, true, "GEMDOS 0x4C: terminate with code (does not return)", "code", sh);
        overrideTraps();

        // ---- 3. Line-A
        Address la = toAddr(0x10474L);
        Function old = getFunctionAt(la);
        if (old != null) removeFunction(old);
        for (long a : new long[] {0x10474L, 0x10476L, 0x1047AL}) {
            if (!(getDataAt(toAddr(a)) != null && getDataAt(toAddr(a)).getDataType() instanceof WordDataType)) {
                clearListing(toAddr(a), toAddr(a + 1));
                createData(toAddr(a), WordDataType.dataType);
            }
        }
        label(0x10474L, "LineA_InitHideMouse_code", null);
        setEOLComment(toAddr(0x10474L), "$A000 Line-A init (A0 = D0 = Line-A variables, A1 = font headers, A2 = routine table)");
        setEOLComment(toAddr(0x10476L), "$A00A Line-A hide mouse");
        setEOLComment(toAddr(0x10478L), null);
        label(0x1047AL, "LineA_ShowMouse", null);
        setEOLComment(toAddr(0x1047AL), "$A009 Line-A show mouse; then RTS. Never called");
        setPlateComment(la, wrap("LineA_InitHideMouse: $A000 (Line-A init), $A00A (hide mouse), RTS. Ghidra's 68000 language has no\n"
            + "line-A opcodes, so the words are data here; the decompiler sees the stub LineA_InitHideMouse at 0xF00400\n"
            + "(main's JSR at 0x1012E has a call override to it). 0x1047A: $A009 (show mouse), RTS, never called."));
        Address laStub = toAddr(0xF00400L);
        rts(laStub);
        Function ls = getFunctionAt(laStub);
        if (ls == null) ls = createFunction(laStub, "LineA_InitHideMouse");
        ls.setName("LineA_InitHideMouse", SourceType.USER_DEFINED);
        ls.setBody(new AddressSet(laStub, laStub.add(1)));
        ls.updateFunction("__stdcall", new ReturnParameterImpl(v, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED);
        ls.setComment(wrap("Stand-in for the loader's 0x10474: $A000 Line-A init, $A00A hide the mouse (the GEM mouse stays\n"
            + "hidden while PIRATES.DAT runs; the game draws its own cursor). Stub for the decompiler (ApplyLoaderPRG.java)."));
        override(toAddr(0x1012EL), laStub, RefType.CALL_OVERRIDE_UNCONDITIONAL, 0);

        // bogus constant-propagation references in main (from when the trap results were unknown: Physbase = 2 gave
        // "screen" writes to 0x22.., the Malloc buffer reads at 0x48.. / 0x7A00042)
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (Address a = toAddr(0x10122L); a.getOffset() < 0x10328L; a = a.next())
            for (Reference r : rm.getReferencesFrom(a)) {
                long t = r.getToAddress().getOffset();
                if (r.getSource() == SourceType.ANALYSIS && !r.getReferenceType().isFlow() && (t < 0x400L || t > 0x10817L)) rm.delete(r);
            }
        for (Symbol s : currentProgram.getSymbolTable().getSymbols(la))
            if (s.getName().equals("LineA_InitHideMouse") && s.getSymbolType() == SymbolType.LABEL) s.delete();   // old function name

        // ---- 4. globals
        global(0x0L, "gVectors", vecT, "68000 exception vectors (supervisor RAM); InstallJunkVectors / RestoreVectors");
        global(0x1070AL, "switch_table_1", new ArrayDataType(vp, 3, 4, dtm), "_getfhtype: case table for fh = -3, -2, -1");
        global(0x10716L, "switch_table_2", new ArrayDataType(vp, 3, 4, dtm), "_aliasfh: case table for fh = -3, -2, -1");
        global(0x10722L, "errno", sh, "MWC errno: positive GEMDOS error number, set by _seterrno");
        global(0x10724L, "_argvbase", ptr(cp), "_start: start of the pointer vectors built after the BSS: the envp array (NULL-ended), "
            + "argv follows it. This is the array main gets as envp");
        global(0x10728L, "_stksize", lg, "MWC stack size, 0x280 (640) bytes above the argv vectors; _start then overwrites it "
            + "with the end of the argv vector (the bottom of the stack area)");
        global(0x1072CL, "copyright_and_vector_junk", new ArrayDataType(ch, 0x72, 1, dtm),
            "\"Pirates! ST copyright 1989 MPS Labs / Microprose Software.Portions of this code copyright Mark Williams Company.\": "
            + "InstallJunkVectors takes the vector values from bytes 0..3, 6..57 (each OR 1)");
        global(0x1079EL, "s_root", new ArrayDataType(ch, 2, 1, dtm), "\"\\\": Dsetpath on a floppy");
        global(0x107A0L, "s_XPIRATES_REZ", new ArrayDataType(ch, 13, 1, dtm), "\"XPIRATES.REZ\": logo palette + bitmap");
        global(0x107ADL, "s_PIRATES_DAT", new ArrayDataType(ch, 12, 1, dtm), "\"PIRATES.DAT\": the game, run with Pexec");
        global(0x107B9L, "pexec_cmdline", ch, "Pexec command tail: length byte 0 (empty)");
        global(0x107BAL, "pexec_env", new ArrayDataType(ch, 2, 1, dtm), "Pexec environment: empty (double NUL)");
        global(0x107BCL, "_iovector", cp, "MWC handle types, one letter per handle (C console, A aux, P printer, ? file); "
            + "-> iovector_default, or the ARGV= value from the environment");
        global(0x107C0L, "iovector_default", new ArrayDataType(ch, 29, 1, dtm), "\"CCAP????????????????????????\": handles 0-1 console, 2 aux, 3 printer");
        SymbolTable stb = currentProgram.getSymbolTable();
        for (Symbol s : stb.getSymbols(toAddr(0x107DEL))) if (s.getName().equals("s_empty")) s.delete();
        global(0x107DEL, "_cmdname", new ArrayDataType(ch, 2, 1, dtm), "argv[0] when the command tail is parsed: \"\"");
        global(0x107E0L, "saved_vectors", new ArrayDataType(ptr(v), 14, 4, dtm),
            "InstallJunkVectors' copy of the 14 vectors, in its order: 0x10, 0x24, 0x80, 0x8C..0xB0, 0xBC; RestoreVectors puts them back");

        // ---- 4. functions
        Function f;
        f = proto(0x10000L, "_start", v, true, "Mark Williams C crt0 (TOS entry; basepage at 4(SP)). Builds the pointer vectors after\n"
            + "the BSS (_argvbase): envp from the environment strings up to an \"ARGV\" entry (ARGV=xxx: _iovector = xxx), then\n"
            + "argv from the strings after it; without ARGV, argv = {_cmdname, the space-separated words of the basepage\n"
            + "command tail}. SP = the argv end + _stksize (640), p_hitpa = SP, Mshrink to that size. Without ARGV: handle 4 =\n"
            + "dup(2) (aux), handle 2 = dup(0) (console). A6 = 0, exit(main(argc, argv, envp)).\n"
            + "Quirk: an empty environment skips the code that clears D3, so the dup test reads D3 as TOS left it.",
            "basepage", ptr(bp));
        f = proto(0x10122L, "main", sh, false, "The loader. Line-A init + hide mouse; save the 16 colours while setting them to black\n"
            + "(Setcolor(i, 0)); save the resolution and switch to low. Malloc(0x4800) (Pterm(1) if it fails). If the current\n"
            + "drive is a floppy (Dgetdrv < 2): Dsetdrv(0) unless already A:, Dsetpath(\"\\\"). XPIRATES.REZ: Fseek 4, read the\n"
            + "32-byte palette and the 18432-byte (0x4800) logo, close; any error -> Pterm(1). Copy the logo (192 x 192, 96 bytes\n"
            + "a row) to Physbase at x = 64, y = 0 (160 bytes a row), Mfree, FadeInPalette(logo palette), Setpalette.\n"
            + "InstallJunkVectors, Pexec(0, \"PIRATES.DAT\", \"\", \"\"), RestoreVectors, restore palette and resolution;\n"
            + "returns the game's exit code. The logo stays on screen while PIRATES.DAT loads.",
            "argc", sh, "argv", ptr(cp), "envp", ptr(cp));
        f = proto(0x10328L, "FadeInPalette", v, false, "Fades the palette from black to target in 7 steps. cur starts all 0; for level\n"
            + "7..1, for each of the 16 colours: each RGB component whose target value is >= level is raised by one (so\n"
            + "every component reaches its target at level 1), then Setpalette(cur) and a busy loop of level * 100.\n"
            + "Setpalette and the delay run once per colour, not once per level.",
            "target", usp);
        f.getParameter(0).setComment("16 ST colour words (0x0RGB, 3 bits each): the logo palette");
        proto(0x1047EL, "SupexecRestOfCaller", v, false, "Called with BSR as the first instruction of a routine: Supexec(return address),\n"
            + "so the rest of the caller runs in supervisor mode. When it returns, ADDQ #6 drops the opcode and the BSR\n"
            + "return address and the RTS returns to the caller's caller.");
        proto(0x10488L, "InstallJunkVectors", v, false, "Anti-debug. Supervisor (SupexecRestOfCaller). Saves 14 vectors to saved_vectors and\n"
            + "loads each with 4 bytes of copyright_and_vector_junk, OR 1: illegalInstruction 0x10 'Pira' 0x50697261,\n"
            + "trace 0x24 's! S' 0x73212053, trap0 0x80 'T co' 0x5420636F, trap3..trap12 0x8C..0xB0 'pyri' .. 'oftw',\n"
            + "trap15 0xBC 'are.' | 1 = 0x6172652F. Bytes 4..5 ('te') are skipped. The values are odd, so a breakpoint\n"
            + "(ILLEGAL), single step (trace) or one of these traps ends in an address error. PIRATES.DAT checks them by\n"
            + "CRC (VerifyLoaderVectors_A / _B, the trace vector also seeds a code CRC).");
        proto(0x104F0L, "RestoreVectors", v, false, "Supervisor (SupexecRestOfCaller). Puts the 14 vectors from saved_vectors back after\n"
            + "PIRATES.DAT has returned.");
        proto(0x10518L, "exit", v, true, "Mark Williams C libc 3.0.9: exit.o. _finish(), then _exit(status).", "status", sh);
        proto(0x10532L, "_finish", v, false, "Mark Williams C libc 3.0.9: _finish.o. Empty clean-up hook (no stdio linked).");
        proto(0x1053AL, "_exit", v, true, "Mark Williams C libc 3.0.9: _exit.o. Pterm(status).", "status", sh);
        proto(0x1054EL, "dup", sh, false, "Mark Williams C libc 3.0.9: dup.o. Fdup(fd); on error _seterrno. Copies the handle type\n"
            + "letter of fd (_getfhtype) to the new handle. Returns the new handle or -1.", "fd", sh);
        proto(0x1059CL, "dup2", sh, false, "Mark Williams C libc 3.0.9: dup2.o. Fforce(fd2, fd): standard handle fd2 now refers to\n"
            + "fd; copies fd's type letter to fd2. Returns fd2, or -1 (_seterrno).", "fd", sh, "fd2", sh);
        proto(0x105F4L, "_getfhtype", sh, false, "Mark Williams C libc 3.0.9: _fhtype.o. Type letter of handle fh: -1 'C', -2 'A',\n"
            + "-3 'P', 0.. = _iovector[fh]; -1 when fh is past the end of _iovector.", "fh", sh);
        proto(0x1064CL, "_setfhtype", v, false, "Mark Williams C libc 3.0.9: _fhtype.o. _iovector[fh] = fc if fh is inside the string.",
            "fh", sh, "fc", sh);
        proto(0x10680L, "_aliasfh", sh, false, "Mark Williams C libc 3.0.9: _fhtype.o. Never called. For fh -1 / -2 / -3 (console, aux,\n"
            + "printer): dup() of the first handle whose _iovector letter is 'C' / 'A' / 'P'; -35 if none, -37 for another fh.",
            "fh", sh);
        proto(0x106E8L, "_seterrno", lg, false, "Mark Williams C libc 3.0.9: _seterrno.o. A negative GEMDOS result e: errno = -e,\n"
            + "returns -1; otherwise returns e.", "e", lg);

        // ---- 4. unknown calling conventions
        for (Function g : currentProgram.getFunctionManager().getFunctions(true)) {
            String c = g.getCallingConventionName();
            if (c == null || c.equals("unknown")) g.setCallingConvention("__stdcall");
        }

        frames();
        overrideTraps();
        println("ApplyLoaderPRG done");
    }

    // ---------------------------------------------------------------- frames / registers
    void frames() throws Exception {
        // stale analysis variables in the register save / outgoing argument areas (not used by the decompiler)
        for (Function g : currentProgram.getFunctionManager().getFunctions(true))
            for (Variable o : g.getLocalVariables())
                if (o.isStackVariable() && o.getName().startsWith("local_")) g.removeVariable(o);
        DataType pal = new ArrayDataType(us, 16, 2, dtm);
        Function f = getFunctionAt(toAddr(0x10122L));
        for (Variable o : f.getLocalVariables())
            if (!o.isStackVariable() && (o.getName().equals("rc") || o.getName().equals("result")) && !o.getDataType().getName().startsWith("undefined"))
                f.removeVariable(o);
        StackFrame fr = f.getStackFrame();
        set(fr, -0x24, "savedPalette", pal, "the 16 colours before the loader (Setcolor results), restored after the game");
        set(fr, -0x26, "savedRez", sh, "Getrez before the switch to low resolution, restored after the game");
        set(fr, -0x46, "logoPalette", pal, "XPIRATES.REZ bytes 4..35: the logo palette (FadeInPalette target)");
        set(fr, -0x4a, "logoBuf", cp, "Malloc(0x4800): the 192 x 192 logo, 4 interleaved planes, 96 bytes a row");
        set(fr, -0x4c, "handle", sh, "XPIRATES.REZ handle; then the Pexec result, which main returns");
        set(fr, -0x4e, "unused", sh, "cleared at entry, never read");
        // D7 is the colour index, then the logo row; without these the decompiler merges both with the handle copy
        local(f, "i", 0x10134L, "D7w", "colour 0..15 (Setcolor loop)");
        local(f, "row", 0x10288L, "D7w", "logo row 0..191");
        local(f, "x", 0x10296L, "D6w", "byte in the logo row 0..95");
        local(f, "fd", 0x101DEL, "D0w", "XPIRATES.REZ handle (Fopen result, low word)");
        ren(f, "1014e:D0w:2:oldColor", us, "1019e:D0:4:result", null, "1027e:D0:4:screen", vp,
            "10284:A4:4:dst", ptr(ByteDataType.dataType), "10296:A5:4:src", ptr(ByteDataType.dataType));
        regs(f);

        f = getFunctionAt(toAddr(0x10328L));
        fr = f.getStackFrame();
        set(fr, -0x24, "cur", pal, "the palette being faded in, from all black");
        set(fr, -0x26, "level", sh, "7..1: components whose target is >= level step up by one");
        set(fr, -0x28, "i", sh, "colour 0..15");
        set(fr, -0x2a, "component", sh, "the current component of cur[i], then + 1");
        set(fr, -0x2c, "delay", sh, "busy-wait counter");
        set(fr, -0x2e, "delayEnd", sh, "level * 100");
        set(fr, -0x32, "curp", usp, "-> cur[i]");
        set(fr, -0x36, "targetp", usp, "-> target[i]");

        f = getFunctionAt(toAddr(0x10000L));
        // _start (and main's D0 "result") are committed untyped: typed commits split the crt0 loops into new
        // generated pieces. Earlier typed commits are removed first.
        for (Variable o : f.getLocalVariables()) if (!o.isStackVariable() && !o.getDataType().getName().startsWith("undefined")) f.removeVariable(o);
        ren(f, "1001e:HASH:1:c", null, "10010:D0:4:argv", null, "100e2:D0w:2:result", null, "10056:A1:4:vecNext", null,
            "10064:A1:4:vec", null, "1009e:A1:4:stackTop", null, "1001a:A2:4:entry", null, "1001e:HASH:4:s", null,
            "1005a:HASH:4:p", null);
        f = getFunctionAt(toAddr(0x10488L));
        ren(f, "104da:D0w:2:n", sh, "104d0:A0:4:src", ptr(ul), "104d2:A0:4:srcNext", ptr(ul), "104d0:A1:4:vec", ptr(vp),
            "104d0:HASH:4:save:ppvVar5", ptr(vp), "104d0:HASH:4:saveNext:ppvVar6", ptr(vp));
        f = getFunctionAt(toAddr(0x104F0L));
        ren(f, "1050e:D0w:2:n", sh, "1050c:HASH:4:save:ppvVar2", ptr(vp), "1050c:HASH:4:saveNext:ppvVar3", ptr(vp),
            "1050c:HASH:4:vec:ppvVar4", ptr(vp));
        ren(getFunctionAt(toAddr(0x1054EL)), "1055c:D0:4:rc", lg, "10560:D0w:2:newFd", sh, "10578:D0w:2:type", sh);
        ren(getFunctionAt(toAddr(0x1059CL)), "105ae:D0:4:rc", lg, "105bc:D0w:2:type", sh);
        ren(getFunctionAt(toAddr(0x105F4L)), "10634:HASH:1:c", ch, "10644:D0w:2:type", sh, "10630:A5:4:p", cp);
        ren(getFunctionAt(toAddr(0x1064CL)), "10666:HASH:1:c", ch, "10662:A5:4:p", cp);
        ren(getFunctionAt(toAddr(0x10680L)), "106c8:D0w:2:newFd", sh, "106a4:D7b:1:letter", ch, "106ba:A5:4:p", cp);
        // second pass: the _seterrno results (fresh decompile)
        ren(getFunctionAt(toAddr(0x1054EL)), "1056a:HASH:4:err", lg);
        ren(getFunctionAt(toAddr(0x1059CL)), "105e6:HASH:4:err", lg);
        // exit is no-return, so Ghidra clears the crt0 tail after its JSR; disassemble it again (outside any function)
        if (getInstructionAt(toAddr(0x1011CL)) == null)
            new DisassembleCommand(toAddr(0x1011CL), new AddressSet(toAddr(0x1011CL), toAddr(0x10121L)), false).applyTo(currentProgram, monitor);
        label(0x1011CL, "_start_after_exit", "move.w #0x4c / trap #1: Pterm fallback after exit, never reached");
    }

    void local(Function f, String name, long firstUse, String reg, String cmt) throws Exception {
        int off = (int) (firstUse - f.getEntryPoint().getOffset());
        for (Variable o : f.getLocalVariables())
            if (o.getName().equals(name)) {
                if (o.getDataType().isEquivalent(sh)) return;
                f.removeVariable(o);                       // an earlier untyped commit
            }
        Variable lv = new LocalVariableImpl(name, off, sh, currentProgram.getRegister(reg), currentProgram);
        lv.setComment(cmt);
        f.addLocalVariable(lv, SourceType.USER_DEFINED);
    }

    void regs(Function f) throws Exception {
        for (Variable o : f.getLocalVariables()) if (!o.isStackVariable() && o.getName().startsWith("local_")) println("left " + o);
    }

    // ---------------------------------------------------------------- types
    DataType basepage() throws Exception {
        CategoryPath tos = new CategoryPath("/TOS");
        StructureDataType s = new StructureDataType(tos, "BASEPAGE", 0, dtm);
        s.setPackingEnabled(false);
        s.add(vp, 4, "p_lowtpa", "start of the TPA (this basepage)");
        s.add(vp, 4, "p_hitpa", "end of the TPA + 1; _start sets it to the new stack top");
        s.add(vp, 4, "p_tbase", "TEXT start");
        s.add(lg, 4, "p_tlen", "TEXT length");
        s.add(vp, 4, "p_dbase", "DATA start");
        s.add(lg, 4, "p_dlen", "DATA length");
        s.add(vp, 4, "p_bbase", "BSS start");
        s.add(lg, 4, "p_blen", "BSS length");
        s.add(vp, 4, "p_dta", "default DTA (-> p_cmdlin)");
        s.add(vp, 4, "p_parent", "parent's basepage");
        s.add(lg, 4, "p_reserved", null);
        s.add(cp, 4, "p_env", "environment strings (NUL-separated, double NUL at the end)");
        s.add(new ArrayDataType(ch, 0x50, 1, dtm), 0x50, "p_undef", null);
        s.add(ByteDataType.dataType, 1, "p_cmdlen", "command tail length");
        s.add(new ArrayDataType(ch, 0x7F, 1, dtm), 0x7F, "p_cmdlin", "command tail text");
        s.setDescription("GEMDOS basepage (256 bytes) - ApplyLoaderPRG.java");
        return dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    DataType vectors() throws Exception {
        StructureDataType s = new StructureDataType(new CategoryPath("/Pirates"), "M68kVectors", 0, dtm);
        s.setPackingEnabled(false);
        String[] n = new String[256], c = new String[256];
        String[] first = {"initialSSP", "resetPC", "busError", "addressError", "illegalInstruction", "zeroDivide", "chk",
            "trapv", "privilegeViolation", "trace", "lineA", "lineF"};
        System.arraycopy(first, 0, n, 0, first.length);
        for (int i = 0x0C; i <= 0x0E; i++) n[i] = String.format("reserved%02X", i);
        n[0x0F] = "uninitializedIrq";
        for (int i = 0x10; i <= 0x17; i++) n[i] = String.format("reserved%02X", i);
        n[0x18] = "spuriousIrq"; n[0x19] = "autovector1"; n[0x1A] = "hbl_autovector2"; n[0x1B] = "autovector3";
        n[0x1C] = "vbl_autovector4"; n[0x1D] = "autovector5"; n[0x1E] = "autovector6"; n[0x1F] = "nmi_autovector7";
        for (int t = 0; t < 16; t++) n[0x20 + t] = "trap" + t;
        n[0x21] = "trap1_gemdos"; n[0x22] = "trap2_aesVdi"; n[0x2D] = "trap13_bios"; n[0x2E] = "trap14_xbios";
        for (int i = 0x30; i <= 0x3F; i++) n[i] = String.format("reserved%02X", i);
        String[] mfp = {"centronicsBusy", "rs232Dcd", "rs232Cts", "blitter", "timerD", "timerC", "ikbdMidi", "fdcHdc",
            "timerB", "sendError", "sendEmpty", "receiveError", "receiveFull", "timerA", "rs232Ring", "monoDetect"};
        for (int i = 0; i < 16; i++) n[0x40 + i] = "mfp_" + mfp[i];
        for (int i = 0x50; i <= 0xFF; i++) n[i] = String.format("user%02X", i);
        String j = "InstallJunkVectors: ";
        c[4] = j + "'Pira' 0x50697261 (debugger breakpoints use ILLEGAL); VerifyLoaderVectors CRC";
        c[9] = j + "'s! S' 0x73212053 (single step); VerifyLoaderVectors_A uses it as CRC init / poly";
        c[10] = "line-A opcodes (0xAxxx): TOS line-A graphics; main calls $A000 / $A00A";
        c[0x20] = j + "'T co' 0x5420636F; VerifyLoaderVectors CRC";
        String[] tj = {"pyri", "ght ", "1989", " MPS", " Lab", "s / ", "Micr", "opro", "se S", "oftw"};
        for (int t = 3; t <= 12; t++) c[0x20 + t] = j + "'" + tj[t - 3] + "' | 1; VerifyLoaderVectors CRC";
        c[0x21] = "TRAP #1: GEMDOS"; c[0x22] = "TRAP #2: AES / VDI (GEM)"; c[0x2D] = "TRAP #13: BIOS"; c[0x2E] = "TRAP #14: XBIOS";
        c[0x2F] = j + "'are.' | 1 = 'are/' 0x6172652F; VerifyLoaderVectors CRC";
        for (int i = 0; i < 256; i++) s.add(vp, 4, n[i], c[i]);
        s.setDescription("68000 exception vectors with Atari ST MFP (0x100..) names - ApplyLoaderPRG.java (names as in the DAT)");
        return dtm.addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
    }

    // ---------------------------------------------------------------- stubs
    // Run again after the register renames: committing a D0 variable at a trap replaces its override reference.
    void overrideTraps() throws Exception {
        int n = 0;
        for (Instruction i : currentProgram.getListing().getInstructions(true)) {
            if (!i.getMnemonicString().equalsIgnoreCase("trap")) continue;
            long tv = ((Scalar) i.getOpObjects(0)[0]).getValue();
            long fn = functionNumber(i);
            java.util.Map<Long, Address> m = tv == 1 ? gemdos : tv == 14 ? xbios : null;
            if (m == null || !m.containsKey(fn)) throw new Exception("no stub for trap #" + tv + " fn " + fn + " at " + i.getAddress());
            override(i.getAddress(), m.get(fn), RefType.CALLOTHER_OVERRIDE_CALL, -1);
            n++;
        }
        println(n + " trap calls overridden");
    }

    void block(String name, long at, int len) throws Exception {
        Memory mem = currentProgram.getMemory();
        MemoryBlock b = mem.getBlock(toAddr(at));
        if (b == null) {
            b = mem.createInitializedBlock(name, toAddr(at), len, (byte) 0, monitor, false);
            b.setRead(true); b.setExecute(true); b.setWrite(false);
            b.setComment("Fake block for " + name + " stubs (ApplyLoaderPRG.java), zero-filled, one RTS per stub; not ST memory");
        }
    }

    void rts(Address a) throws Exception {
        if (getInstructionAt(a) != null) return;
        clearListing(a, a.add(1));
        currentProgram.getMemory().setShort(a, (short) 0x4E75);
        new DisassembleCommand(a, new AddressSet(a, a.add(1)), false).applyTo(currentProgram, monitor);
    }

    void x(long fn, String name, DataType ret, String comment, Object... ps) throws Exception {
        Address a = toAddr(0xF00000L + 4 * fn);
        stub(a, name, ret, comment, ps);
        xbios.put(fn, a);
    }

    void g(long fn, String name, DataType ret, boolean noReturn, String comment, Object... ps) throws Exception {
        Address a = toAddr(0xF00100L + 4 * fn);
        stub(a, name, ret, comment, ps).setNoReturn(noReturn);
        gemdos.put(fn, a);
    }

    Function stub(Address a, String name, DataType ret, String comment, Object... params) throws Exception {
        rts(a);
        Function f = getFunctionAt(a);
        if (f == null) f = currentProgram.getFunctionManager().createFunction(name, a, new AddressSet(a, a.add(1)), SourceType.USER_DEFINED);
        if (!f.getName().equals(name)) f.setName(name, SourceType.USER_DEFINED);
        f.setBody(new AddressSet(a, a.add(1)));
        Parameter[] ps = new Parameter[params.length / 2];
        int off = 2;                                   // function-number word at Stack[0x0]; no return address
        for (int i = 0; i < ps.length; i++) {
            DataType t = (DataType) params[2 * i + 1];
            ps[i] = new ParameterImpl((String) params[2 * i], t, off, currentProgram);
            off += t.getLength();
        }
        Register d0 = currentProgram.getRegister("D0");
        ReturnParameterImpl rp = ret instanceof VoidDataType
            ? new ReturnParameterImpl(VoidDataType.dataType, currentProgram)
            : new ReturnParameterImpl(ret, new VariableStorage(currentProgram, d0.getAddress().add(4 - ret.getLength()), ret.getLength()), currentProgram);
        f.updateFunction("__stdcall", rp, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, ps);
        f.setStackPurgeSize(-4);
        f.setComment(comment + " (stub for the decompiler)");
        return f;
    }

    long functionNumber(Instruction trap) {
        Instruction p = trap.getPrevious();
        if (p == null) return -1;
        String s = p.toString();
        if (s.startsWith("move.w #")) return Long.decode(s.substring(8, s.indexOf(',')));
        java.util.regex.Matcher m = java.util.regex.Pattern.compile("^move\\.w (D[0-7])w,-\\(SP\\)$").matcher(s);
        if (m.find()) {
            String reg = m.group(1);
            Instruction q = p.getPrevious();
            for (int k = 0; q != null && k < 3; k++, q = q.getPrevious()) {
                String t = q.toString();
                if (t.startsWith("moveq ") && t.endsWith("," + reg)) return Long.decode(t.substring(6, t.indexOf(',')));
            }
        }
        return -1;
    }

    void override(Address at, Address target, RefType type, int op) throws Exception {
        ReferenceManager rm = currentProgram.getReferenceManager();
        for (Reference r : rm.getReferencesFrom(at))
            if (r.getReferenceType() == type) rm.delete(r);
        Reference r = rm.addMemoryReference(at, target, type, SourceType.USER_DEFINED, op);
        rm.setPrimary(r, true);
    }

    // ---------------------------------------------------------------- helpers
    // reflow to lines of at most 95 characters, so the decompiler (which wraps at 100) keeps the lines intact
    String wrap(String t) {
        StringBuilder out = new StringBuilder(), line = new StringBuilder();
        for (String w : t.replace('\n', ' ').trim().split(" +")) {
            if (line.length() > 0 && line.length() + 1 + w.length() > 95) { out.append(line).append('\n'); line.setLength(0); }
            if (line.length() > 0) line.append(' ');
            line.append(w);
        }
        return out.append(line).toString();
    }

    DataType ptr(DataType t) { return new PointerDataType(t, 4, dtm); }

    Function proto(long at, String name, DataType ret, boolean noRet, String plate, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(at));
        if (f == null) throw new Exception("no function at " + Long.toHexString(at));
        if (!f.getName().equals(name)) f.setName(name, SourceType.USER_DEFINED);
        Parameter[] ps = new Parameter[params.length / 2];
        for (int i = 0; i < ps.length; i++)
            ps[i] = new ParameterImpl((String) params[2 * i], (DataType) params[2 * i + 1], currentProgram);
        f.updateFunction("__stdcall", new ReturnParameterImpl(ret, currentProgram), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
            true, SourceType.USER_DEFINED, ps);
        f.setNoReturn(noRet);
        f.setComment(wrap(plate));
        return f;
    }

    void global(long at, String name, DataType t, String cmt) throws Exception {
        Address a = toAddr(at);
        Data d = getDataAt(a);
        if (d == null || !d.getDataType().isEquivalent(t)) {
            clearListing(a, a.add(t.getLength() - 1));
            createData(a, t);
        }
        label(at, name, cmt);
    }

    void label(long at, String name, String cmt) throws Exception {
        Address a = toAddr(at);
        Symbol s = getSymbolAt(a);
        boolean found = false;
        for (Symbol o : currentProgram.getSymbolTable().getSymbols(a)) if (o.getName().equals(name)) { o.setPrimary(); found = true; }
        if (!found) { Symbol n = createLabel(a, name, true, SourceType.USER_DEFINED); n.setPrimary(); }
        if (cmt != null) setEOLComment(a, cmt);
    }

    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable vv = fr.getVariableContaining(off);
        if (vv != null && vv.getStackOffset() != off) throw new Exception(name + ": offset " + off + " inside " + vv.getName());
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        vv = fr.getVariableContaining(off);
        if (vv == null) vv = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { vv.setDataType(t, true, true, SourceType.USER_DEFINED); vv.setName(name, SourceType.USER_DEFINED); }
        vv.setComment(cmt);
    }

    // spec "pc:storage:size:newName", resolved from ONE decompile of f; types optional (same order as specs, null = keep)
    void ren(Function f, Object... specs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        if (hf == null) { println(f.getName() + ": no decompile"); return; }
        java.util.List<HighSymbol> syms = new java.util.ArrayList<>();
        java.util.Set<String> names = new java.util.HashSet<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); syms.add(h); names.add(h.getName()); }
        java.util.Map<HighSymbol, Object[]> todo = new java.util.LinkedHashMap<>();
        for (int k = 0; k < specs.length; k += 2) {
            String[] a = ((String) specs[k]).split(":");
            DataType t = (DataType) specs[k + 1];
            long pc = Long.parseLong(a[0], 16); String st = a[1]; int size = Integer.parseInt(a[2]); String to = a[3];
            String was = a.length > 4 ? a[4] : null;      // the generated name, when pc / storage / size are ambiguous
            HighSymbol hit = null;
            for (HighSymbol h : syms) {
                if (h.getPCAddress() == null || h.getPCAddress().getOffset() != pc || h.getSize() != size) continue;
                if (was != null && !h.getName().equals(was) && !h.getName().equals(to)) continue;
                String stor = h.getStorage().toString();
                if (st.equals("HASH") ? stor.startsWith("HASH") : stor.startsWith(st + ":")) hit = h;
            }
            if (hit == null) {
                if (!names.contains(to)) println(f.getName() + ": " + specs[k] + " not found");
                continue;
            }
            if (hit.getName().equals(to) && t == null) continue;
            if (!hit.getName().equals(to) && names.contains(to)) { println(f.getName() + ": " + to + " already used"); continue; }
            todo.put(hit, new Object[] {to, t}); names.add(to);
        }
        for (java.util.Map.Entry<HighSymbol, Object[]> e : todo.entrySet())
            HighFunctionDBUtil.updateDBVariable(e.getKey(), (String) e.getValue()[0], (DataType) e.getValue()[1], SourceType.USER_DEFINED);
    }
}
