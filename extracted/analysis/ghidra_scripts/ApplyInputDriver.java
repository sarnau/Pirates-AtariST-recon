// Mouse / keyboard / joystick input: the low-level driver (VBL routine, IKBD vectors) and the steering helpers.
// Run after ApplyKeyMap.java, ApplyKeyboardHandler.java, ApplyXbiosStubs.java. InstallKeyboardHandler is left as it is.
//
// Driver (InitMouseDriver 0x2f840, RemoveMouseDriver 0x2f908):
//   kv = Kbdvbase(); kv->joyvec = HandleJoystickPacket (old in gOldJoyVec), kv->mousevec = HandleMousePacket (old in
//   gOldMouseVec), InstallKeyboardHandler(kv) (kv kept in gKbdVecs); Supexec(InstallVblHandler) puts VblMouseHandler into
//   the first free slot of the TOS VBL queue (_vblqueue / nvbls), slot remembered in gVblSlot.
//   void VblMouseHandler(void) 0x2f28c: gVblCount++; arrow keys move the mouse when gMouseKeysEnabled; a position set by
//   SetMousePosition (gMouseSetPending / gMouseSetPos) wins, else gMouseX/Y += gMouseDX/DY clamped to 0..319 / 0..199;
//   animated cursors (gCursorAnimate: gCursors[2] <-> [3], [4] <-> [5] every 4 VBLs, gCursorAnimNext); redraws the
//   cursor unless hidden.
//   void HandleJoystickPacket(uchar *packet /A0/) 0x2f824: gJoystick = packet[2]; PostEvent(14, state).
// Steering (scene modes, see GetSteeringInput):
//   Point MouseMoveDirection(Point where, short mode) 0x17c2a, Point MouseZoneDirection(Point where) 0x17d0e,
//   Point MouseHeadingTurn(Point where, short heading) 0x17d9e, Point GetSteeringInput(short mode, short heading) 0x17e5c.
//@category Pirates
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.symbol.SourceType;

public class ApplyInputDriver extends GhidraScript {
    DataTypeManager dtm;

    DataType findType(String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>();
        dtm.findDataTypes(n, l);
        for (DataType d : l) if (!(d instanceof Pointer)) return d;
        throw new Exception(n + " missing");
    }

    @Override public void run() throws Exception {
        dtm = currentProgram.getDataTypeManager();
        DataType shortT = ShortDataType.dataType, longT = LongDataType.dataType, voidT = VoidDataType.dataType;
        DataType point = findType("Point"), pointP = new PointerDataType(point, 4, dtm);
        DataType kvP = new PointerDataType(findType("KBDVECS"), 4, dtm);
        DataType codeP = new PointerDataType(voidT, 4, dtm);

        // ---- driver ----
        Function vbl = named(0x2F28CL, "VblMouseHandler");
        regSig(vbl, null, null, null);
        vbl.setComment("VBL queue routine (installed by InstallVblHandler): gVblCount++; when gMouseKeysEnabled the arrow keys "
            + "move the mouse (MoveCursorByKeys). If SetMousePosition queued a position (gMouseSetPending) it becomes "
            + "gMouseX/Y, else gMouseX/Y += gMouseDX/DY clamped to 0..319 / 0..199 (only when something moved or the cursor "
            + "animates). Animated cursors (gCursorAnimate) swap gCursors[2] <-> [3] / [4] <-> [5] every 4 VBLs "
            + "(gCursorAnimNext). Clears gMouseDX/DY and, unless the cursor is hidden, redraws it (RestoreUnderCursor, "
            + "SaveUnderCursor, DrawMouseCursor).");
        Function joy = named(0x2F824L, "HandleJoystickPacket");
        regSig(joy, "packet", new PointerDataType(UnsignedCharDataType.dataType, 4, dtm), "A0");
        joy.setComment("kv->joyvec: gJoystick = packet[2] (joystick 1: bits 0-3 directions, bit 7 fire) and "
            + "PostEvent(14, state).");
        Function ivbl = named(0x2F8E4L, "InstallVblHandler");
        regSig(ivbl, null, null, null);
        ivbl.setComment("Supervisor (Supexec): puts VblMouseHandler into the first empty slot of the TOS VBL queue "
            + "(_vblqueue, nvbls slots) and remembers it in gVblSlot.");
        Function rvbl = named(0x2F93EL, "RemoveVblHandler");
        regSig(rvbl, null, null, null);
        rvbl.setComment("Supervisor (Supexec): *gVblSlot = 0.");

        sig(0x2F840L, "InitMouseDriver", voidT, "kv = Kbdvbase(): joyvec -> HandleJoystickPacket (old in gOldJoyVec), "
            + "mousevec -> HandleMousePacket (old in gOldMouseVec), InstallKeyboardHandler(kv) (kv kept in gKbdVecs); "
            + "gCursorScreen = screen, gCursor = c; clears the counters and mouse state, hide level 1; "
            + "Supexec(InstallVblHandler).", "screen", findType("Ptr"), "c", new PointerDataType(findType("Cursor"), 4, dtm));
        sig(0x2F908L, "RemoveMouseDriver", voidT, "Supexec(RemoveVblHandler), HideCursor, RemoveKeyboardHandler(gKbdVecs); "
            + "restores kv->joyvec / kv->mousevec (kv still in A0 from RemoveKeyboardHandler).");
        sig(0x2F3BAL, "MoveCursorByKeys", voidT, "Arrow keys (gKeyMap scan codes 0x48 up, 0x4B left, 0x4D right, 0x50 down) "
            + "add to gMouseDX/DY: 3 px horizontally / 2 px vertically per VBL, 1 px with Shift.");
        sig(0x2F9A2L, "GetCursorLevel", shortT, "-gCursorHideLevel: 0 shown, < 0 hidden.");
        sig(0x2FA7CL, "SetMousePosition", voidT, "Queues *pt as the new mouse position (gMouseSetPos, gMouseSetPending); "
            + "VblMouseHandler applies it.", "pt", pointP);

        // ---- Toolbox-style ----
        sig(0x27BA6L, "InitEventQueue", voidT, null);
        sig(0x27D72L, "Button", shortT, "gMouseButtons & 2: left button down (non-zero).");
        sig(0x27DB2L, "StillDown", shortT, "1 while the left button is down and no mouseUp is queued (no callers).");
        sig(0x27DF2L, "WaitMouseUp", shortT, "Removes a queued mouseUp and returns 0; otherwise returns Button().");
        sig(0x1AE1CL, "WaitClickToContinue", shortT, "Flushes events and waits up to 420 VBLs (gVblCount) for a click (then "
            + "until release, animating). Without a click it shows CStr 255 ('Click to continue...') at (h, v), waits for "
            + "mouseUp, restores the screen and returns 1; else 0.", "h", shortT, "v", shortT);
        Function wr = getFunctionAt(toAddr(0x2C8D8L));
        regSig(wr, "ticks", longT, "D0");
        wr.setComment("WaitTicks with the tick count in D0: busy-waits until gVblCount reaches start + ticks.");
        sig(0x2C8D4L, "WaitTicks", voidT, "Busy-waits ticks VBLs (gVblCount).", "ticks", longT);

        // ---- steering ----
        sig(0x17C2AL, "MouseMoveDirection", point, "Mode 0/1: (dx, dy) signs of the mouse movement since gMouseRef "
            + "(-1/0/+1, gSteerDir bits set); without movement the mouse is re-centred at (160, 100). mode 0 returns the "
            + "(re-centred) position instead of the signs.", "where", point, "mode", shortT);
        sig(0x17D0EL, "MouseZoneDirection", point, "Modes -1/3: (dx, dy) from the screen third the mouse is in (x < 107 / "
            + "< 214, y < 66 / < 133), gSteerDir bits set.", "where", point);
        sig(0x17D9EL, "MouseHeadingTurn", point, "Mode 2: gMouseHeading = heading from the screen centre (160, 100) to the "
            + "mouse (multiple of 16); returns (turn, 0), turn -1 / 0 / +1 towards it from heading (gSteerDir 1 / 0 / 2).",
            "where", point, "heading", shortT);
        sig(0x17E5CL, "GetSteeringInput", point, "Steering input for the scene modes (mode -1/3 zone, 0/1 movement, 2 "
            + "heading). Events: mouseDown / mouseUp set gFirePressed, Space pauses (PauseGame), a right click (event 12) "
            + "in mode 2 during the sea battle gives (0, -1) and on the next call (0, +1) (gRightClickPulse). Steering keys "
            + "(ReadSteeringKeys) win over the mouse; in mode 2 a key turns gMouseHeading by 16 and moves the mouse there.",
            "mode", shortT, "heading", shortT);
        sig(0x18122L, "PauseGame", voidT, "Space: sound 10, mouse to the centre, pause cursor, waits for Space again, "
            + "restores cursor, mouse and sound (11).");
        sig(0x18208L, "IsFireButton", CharDataType.dataType, "Returns gFirePressed.");

        // ---- globals ----
        glob(0x3A06EL, "gMouseRef", point, "reference mouse position for MouseMoveDirection; (-1, -1) = none");
        glob(0x37464L, "gRightClickPulse", shortT, "GetSteeringInput: 1 after a right click (gave (0,-1)), next call gives (0,+1)");
        glob(0x381EEL, "gMouseSetPos", point, "position queued by SetMousePosition");
        glob(0x381F2L, "gMouseSetPending", shortT, "0xFF00 (st on the high byte) while gMouseSetPos waits for VblMouseHandler");
        glob(0x381F4L, "gOldJoyVec", codeP, "TOS joyvec saved by InitMouseDriver");
        glob(0x381FCL, "gKbdVecs", kvP, "Kbdvbase() table kept by InitMouseDriver for RemoveMouseDriver");
        glob(0x38206L, "gJoystick", shortT, "last joystick 1 state byte (HandleJoystickPacket)");
        glob(0x38208L, "gVblSlot", new PointerDataType(codeP, 4, dtm), "VBL queue slot holding VblMouseHandler");
        glob(0x38210L, "gMouseKeysEnabled", shortT, "non-zero: the arrow keys move the mouse (off during the battle engines)");
        glob(0x38214L, "gCursorAnimNext", longT, "gVblCount of the next animated-cursor frame");
        try {
            glob(0x454L, "nvbls", shortT, "TOS system variable: number of VBL queue slots");
            glob(0x456L, "_vblqueue", new PointerDataType(codeP, 4, dtm), "TOS system variable: VBL queue");
        } catch (Exception e) { println("TOS system variables not typed: " + e.getMessage()); }
    }

    Function named(long a, String name) throws Exception {
        Function f = getFunctionAt(toAddr(a));
        if (f == null) throw new Exception("no function at " + Long.toHexString(a));
        if (!f.getName().equals(name)) f.setName(name, SourceType.USER_DEFINED);
        return f;
    }

    void regSig(Function f, String pname, DataType ptype, String reg) throws Exception {
        Parameter[] ps = pname == null ? new Parameter[0]
            : new Parameter[]{new ParameterImpl(pname, ptype, currentProgram.getRegister(reg), currentProgram)};
        f.updateFunction("__stdcall", null, FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, ps);
        f.setReturnType(VoidDataType.dataType, SourceType.USER_DEFINED);
        println(f.getEntryPoint() + " " + f.getPrototypeString(false, false));
    }

    void glob(long a, String name, DataType t, String c) throws Exception {
        clearListing(toAddr(a), toAddr(a + t.getLength() - 1));
        createData(toAddr(a), t);
        createLabel(toAddr(a), name, true, SourceType.USER_DEFINED);
        setEOLComment(toAddr(a), c);
        println(Long.toHexString(a) + " " + name + " : " + t.getName());
    }

    void sig(long addr, String name, DataType ret, String comment, Object... params) throws Exception {
        Function f = getFunctionAt(toAddr(addr));
        if (f == null || !f.getName().equals(name)) throw new Exception(name + " not at " + Long.toHexString(addr));
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(name, dtm);
        d.setReturnType(ret);
        ParameterDefinition[] p = new ParameterDefinition[params.length / 2];
        for (int i = 0; i < p.length; i++) p[i] = new ParameterDefinitionImpl((String) params[2 * i], (DataType) params[2 * i + 1], null);
        d.setArguments(p);
        d.setCallingConvention("__stdcall");
        ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(f.getEntryPoint(), d, SourceType.USER_DEFINED);
        if (!cmd.applyTo(currentProgram, monitor)) throw new Exception(name + ": " + cmd.getStatusMsg());
        if (comment != null) {
            StringBuilder keep = new StringBuilder();
            String old = f.getComment();
            if (old != null) for (String line : old.split("\n")) if (line.startsWith("Named:")) keep.append("\n").append(line);
            f.setComment(comment + keep);
        }
        StringBuilder b = new StringBuilder(f.getEntryPoint() + " " + f.getPrototypeString(false, false) + " |");
        for (Parameter x : f.getParameters()) b.append(" ").append(x.getName()).append("@").append(x.getVariableStorage());
        println(b.toString());
    }
}
