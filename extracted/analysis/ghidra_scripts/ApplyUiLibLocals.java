// UI library, text formatting, heap / resource helpers, loader vector checks and MWC libc / libm locals.
// Ghidra stack offsets (= fp offset - 4). Register temporaries only where they hold one value.
// UI:
//   DrawBorderQuadrant      sideTile (0x8E / 0x93 base of the inner column), rowX / rowY (0 / 176, 88 / 104),
//                           oneTile[2], rowTiles[18]; rowTile (0x84 / 0x89), i
//   DrawHorizontalBorderTiles bottomRow[40] (0x82, 0x89 + rnd 5 .., 0x83), topRow[40] (0x80, 0x84 + rnd 5 .., 0x81), i
//   DrawVerticalBorderTiles tile[2], row
//   DrawWindowFrameEx       box (the notch / outline rect), savedColor; n = notch depth, then the loop counter
//   DrawNumberPadded(Reg)   widthHi / absWidth (the width word at fp-0x102), digits (Pascal string from IntToPString, padded in place),
//                           padCount, p
//   DrawTradeScreen         button (the CStr 67 button rect), gold (16-bit gold10 + plundered; its 65535 cap is dead),
//                           row (3..6), text[64] (CSt line buffer), priceColumn (prices[0] != 0; register copy hasPrices)
//   DissolveCopy            left / top / right / bottom (area), lfsr (17-bit: low byte = dy, bits 8.. = dx),
//                           pass (0: seed 1, 1: seed 0x12000, 2: pixel (0,0), done), srcWord / dstWord
//   ShowMSprCentered        dstRect (left / top = screen position; right / bottom computed, unused), mask / image
//                           (BitMaps of the MSpr), mspr (register copy of the res slot), spr
//   ShowCStrMenu            choice
//   ShowCStrMenuFormatted   copy (HandToHand of the CStr, expanded), choice
//   ShowCStrWindowFormatted copy
//   ShowCenteredMessage     box
//   ShowTextMenu(DoubleRows) content (DrawTextWindow's content rect), firstChoice, choice
//   TrackMenuChoice         hilite (row rect, 4 px inset), mouse, rowHeight (rowLines * 8), row / lastRow, choice
//   WaitClickToContinue     savePtr (-> saved, for DrawTextWindow / RestoreScreenBits), saved, deadline
//                           (gVblCount + 420, forwarded as start + 420), text (CStr 255; register copy clickText)
//   PauseGame               centre (160, 100), savedMouse, cursorLevel (register copy level), ev
//   TEEraseFromCaret        area
// Text formatting:
//   FormatCString / FormatHandle  result (the new expanded handle)
//   ExpandFormatArgs(Handle dst, char *format, void *args): pos (Munger offset in dst), num (%d / %u value),
//                           str (%s), hArg (%h), buf[256] (NumToString / FormatCaptainName text), conv, fc
// Heap / resources:
//   HSetRBit / HClrRBit h; CRC16_Args data / nWords / init / poly
//   FindFreeBlock           pad (odd-size pad + slack < 12 bytes), heapEnd, rest (split-off free block)
//   FindResRefByHandle      refOffset, map, type, ref, t, i
//   GetHandleSize / GetPtrSize pad (low nibble of the header byte)
//   ResizeHeapBlock         pad, oldFlags, need, nextFree
// VerifyLoaderVectors_A / _B vecs[13] / vecs[14]: copies of the vectors fed to CRC16_Words
// MWC libc / libm (only stack locals; the rest is register juggling):
//   _pol sum (shown as the halves uStack_c / uStack_8), xn, i;  _two ipart, r, q, xp;  log10 exp, z, r;  modf(d, ip) exp, ipOut;  pow r, negate;  sqrt exp, r;
//   ddiv sign, divisorLo, digitStack;  read jb, nread;  write jb
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;

public class ApplyUiLibLocals extends GhidraScript {
    DataType S = ShortDataType.dataType, US = UnsignedShortDataType.dataType, B = ByteDataType.dataType,
             C = CharDataType.dataType, L = LongDataType.dataType, UL = UnsignedLongDataType.dataType,
             D = DoubleDataType.dataType;

    @Override public void run() throws Exception {
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        DataType handle = findType(dtm, "Handle"), rect = findType(dtm, "Rect"), point = findType(dtm, "Point"),
                 bitmap = findType(dtm, "BitMap"), event = findType(dtm, "EventRecord");
        DataType voidp = new PointerDataType(VoidDataType.dataType);
        Function f; StackFrame fr;

        // ---------------- UI ----------------
        f = fn("DrawBorderQuadrant"); fr = f.getStackFrame();
        set(fr, -0x1e, "sideTile", C, "inner column tile base: 0x8E (left half) / 0x93 (right half), + rnd 5");
        set(fr, -0x1c, "rowY", S, "y of the 18-tile row: 88 (top half) / 104 (bottom half)");
        set(fr, -0x1a, "rowX", S, "x of the 18-tile row: 0 (left half) / 176 (right half)");
        set(fr, -0x18, "oneTile", chars(2), "one-tile string for the column");
        set(fr, -0x16, "rowTiles", chars(18), "random row tiles");
        ren(f, "cVar2", "rowTile", "iVar2", "i");

        f = fn("DrawHorizontalBorderTiles"); fr = f.getStackFrame();
        set(fr, -0x54, "bottomRow", chars(40), "y 192: 0x82, 0x89 + rnd 5 .., 0x83");
        set(fr, -0x2c, "topRow", chars(40), "y 0: 0x80, 0x84 + rnd 5 .., 0x81");
        ren(f, "iVar2", "i");

        f = fn("DrawVerticalBorderTiles"); fr = f.getStackFrame();
        set(fr, -0x6, "tile", chars(2), "one-tile string");
        ren(f, "iVar2", "row");

        f = fn("DrawWindowFrameEx"); fr = f.getStackFrame();
        set(fr, -0xc, "box", rect, "corner notch rects, then the nested outlines");
        ren(f, "sVar1", "savedColor", "iVar1", "n");

        for (String nm : new String[]{"DrawNumberPadded", "DrawNumberPaddedReg"}) {
            f = fn(nm); fr = f.getStackFrame();
            set(fr, -0x106, "widthHi", C, "high byte of the width word stored at fp-0x102 (D1)");
            set(fr, -0x105, "absWidth", C, "low byte of the stored width, negated when < 0: |width|");
            set(fr, -0x104, "digits", chars(256), "Pascal string: IntToPString, then padded in place to |width|");
            ren(f, "iVar1", "padCount", "pcVar2", "p");
        }

        f = fn("DrawTradeScreen"); fr = f.getStackFrame();
        set(fr, -0x54, "button", rect, "single button: right 296 (party 280), width 76; top 52 / 58 (free gold) / 79 (party), height 14");
        set(fr, -0x4c, "gold", UL, "gParty.gold10 + amounts[0] summed with add.w, then zero-extended: the > 65535 cap never fires (bug)");
        set(fr, -0x48, "row", S, "arrow rows 3..6");
        set(fr, -0x46, "text", chars(64), "CSt line buffer");
        set(fr, -0x6, "priceColumn", C, "1 when prices[0] != 0 (Price column)");
        ren(f, "bVar2", "hasPrices");  // the decompiler forwards priceColumn through a register

        f = fn("DissolveCopy");
        // first run renamed by shifting generated names; put the three mixed-up ones right (guarded)
        ren(f, "right", "offset");
        ren(f, "top", "right");
        ren(f, "temp_5f0d3ba5bf", "top");
        ren(f, "iVar1", "bottom", "uVar5", "lfsr", "lVar8", "pass", "puVar6", "srcWord", "puVar7", "dstWord");

        f = fn("ShowMSprCentered"); fr = f.getStackFrame();
        set(fr, -0x2c, "dstRect", rect, "left / top = hotspot + (160 - width / 2, 100 - height / 2); right / bottom computed but DrawSpriteMasked reads only the Point");
        set(fr, -0x24, "mask", bitmap, "the mask after the pixels: baseAddr + height * rowBytes");
        set(fr, -0x16, "image", bitmap, "copy of the MSpr header");
        ren(f, "h", "mspr", "pMVar1", "spr");

        f = fn("ShowCStrMenu"); fr = f.getStackFrame();
        set(fr, -0xa, "choice", S, "chosen line, -1 if the CStr is missing");

        f = fn("ShowCStrMenuFormatted"); fr = f.getStackFrame();
        set(fr, -0x8, "copy", handle, "HandToHand copy of the CStr, expanded by ExpandFormatArgs");
        ren(f, "sVar1", "choice");

        f = fn("ShowCStrWindowFormatted"); fr = f.getStackFrame();
        set(fr, -0x8, "copy", handle, "HandToHand copy of the CStr, expanded by ExpandFormatArgs");

        f = fn("ShowCenteredMessage"); fr = f.getStackFrame();
        set(fr, -0xc, "box", rect, "y 80..102, width = text + 20, centred on x 158");

        for (String nm : new String[]{"ShowTextMenu", "ShowTextMenuDoubleRows"}) {
            f = fn(nm); fr = f.getStackFrame();
            set(fr, -0x10, "content", rect, "DrawTextWindow's content rect");
            set(fr, -0x6, "firstChoice", S, "first choice line from DrawTextWindow");
            ren(f, "sVar1", "choice");
        }

        f = fn("TrackMenuChoice"); fr = f.getStackFrame();
        set(fr, -0x10, "hilite", rect, "row rect, 4 px inset from rect left / right");
        set(fr, -0x8, "mouse", point, "GetMouse");
        ren(f, "iVar1", "rowHeight", "uVar2", "row", "uVar4", "lastRow", "iVar6", "choice");

        f = fn("WaitClickToContinue"); fr = f.getStackFrame();
        set(fr, -0x1e, "savePtr", new PointerDataType(bitmap), "-> saved: DrawTextWindow save bits, RestoreScreenBits(&savePtr)");
        set(fr, -0x1a, "saved", bitmap, "screen bits under the 'Click to continue' window");
        set(fr, -0xc, "deadline", UL, "gVblCount + 420");
        set(fr, -0x8, "text", handle, "CStr 255 'Click to continue...'");
        ren(f, "h_00", "clickText", "lVar1", "start");  // clickText: register copy of text; deadline is forwarded as start + 420

        f = fn("PauseGame"); fr = f.getStackFrame();
        set(fr, -0x1e, "centre", point, "mouse parked at (160, 100)");
        set(fr, -0x1a, "savedMouse", point, "mouse position, restored at the end");
        set(fr, -0x16, "cursorLevel", S, "GetCursorLevel; < 0 -> hide the cursor again");
        set(fr, -0x14, "ev", event, "waits for a key event with ' '");
        ren(f, "sVar1", "level");  // register copy of cursorLevel

        f = fn("TEEraseFromCaret"); fr = f.getStackFrame();
        set(fr, -0xc, "area", rect, "(selRect.left, viewRect.top) .. viewRect.right / bottom");

        // ---------------- Text formatting ----------------
        for (String nm : new String[]{"FormatCString", "FormatHandle"}) {
            f = fn(nm); fr = f.getStackFrame();
            set(fr, -0x8, "result", handle, "new handle with the expanded text");
        }

        f = fn("ExpandFormatArgs"); fr = f.getStackFrame();
        param(f, 0, "dst", handle, "copy of the format text; each %x is replaced in place (Munger)");
        param(f, 1, "format", new PointerDataType(C), "the original format text, scanned for '%'");
        param(f, 2, "args", voidp, "the caller's varargs: 2-byte (%d %u %c %n) or 4-byte (%s %l %h) slots");
        set(fr, -0x8, "pos", L, "Munger offset in dst after the last replacement");
        set(fr, -0xc, "num", L, "%d / %u value");
        set(fr, -0x10, "str", new PointerDataType(C), "%s argument");
        set(fr, -0x14, "hArg", handle, "%h argument");
        set(fr, -0x114, "buf", chars(256), "NumToString / FormatCaptainName text");
        set(fr, -0x116, "conv", C, "conversion character after '%'");
        ren(f, "pFVar2", "fc");

        // ---------------- Handles, heap, resources ----------------
        for (String nm : new String[]{"HSetRBit", "HClrRBit"}) {
            f = fn(nm);
            param(f, 0, "h", handle, "flag bit 0x20 lives in the master pointer's high byte");
        }
        f = fn("CRC16_Args");
        param(f, 0, "data", new PointerDataType(US), "words to checksum");
        param(f, 1, "nWords", US, "number of words");
        param(f, 2, "init", US, "initial CRC");
        param(f, 3, "poly", US, "polynomial");

        f = fn("FindFreeBlock"); fr = f.getStackFrame();
        set(fr, -0x6, "pad", B, "size & 1, plus the leftover when it is < 12 bytes; stored in the header byte");
        ren(f, "pHVar1", "heapEnd", "puVar2", "rest");

        f = fn("FindResRefByHandle"); fr = f.getStackFrame();
        set(fr, -0x20, "refOffset", UL, "type's refListOffset (from the type list - 2)");
        ren(f, "ref", "type");
        ren(f, "pRVar1", "ref", "pRVar3", "map", "pRVar5", "type", "pRVar4", "ref", "uVar2", "t", "iVar1", "i");

        f = fn("GetHandleSize"); fr = f.getStackFrame();
        set(fr, -0x14, "pad", UL, "low nibble of the block header byte");
        f = fn("GetPtrSize"); fr = f.getStackFrame();
        set(fr, -0x10, "pad", UL, "low nibble of the block header byte");

        f = fn("ResizeHeapBlock"); fr = f.getStackFrame();
        set(fr, -0x8, "pad", B, "size & 1, plus the leftover when it is < 12 bytes");
        ren(f, "need", "len");
        ren(f, "bVar1", "oldFlags", "uVar4", "need", "bVar2", "nextFree", "unaff_D5", "freeSize");

        // ---------------- Loader vector checks ----------------
        f = fn("VerifyLoaderVectors_A"); fr = f.getStackFrame();
        set(fr, -0x38, "vecs", new ArrayDataType(voidp, 13, 4), "$10, $80, $8C..$B0, $BC (26 words)");
        f = fn("VerifyLoaderVectors_B"); fr = f.getStackFrame();
        set(fr, -0x3c, "vecs", new ArrayDataType(voidp, 14, 4), "$10, $24, $80, $8C..$B0, $BC (28 words)");

        // ---------------- MWC libc / libm ----------------
        f = fn("_pol"); fr = f.getStackFrame();
        set(fr, -0xc, "sum", D, "c[0] + c[1] x + .. + c[n-1] x^(n-1)");
        set(fr, -0x14, "xn", D, "x^i");
        renT(f, D, "dStack_14", "xn");
        // sum is copied from c[0] and returned as two longs, so the decompiler keeps it as the halves
        // uStack_c / uStack_8 (left unnamed); re-set the frame variable to its full 8 bytes
        set(fr, -0xc, "sum", D, "c[0] + c[1] x + .. + c[n-1] x^(n-1)");
        ren(f, "iVar2", "i");

        f = fn("_two"); fr = f.getStackFrame();
        set(fr, -0x24, "ipart", D, "integer part of x (modf)");
        set(fr, -0x1c, "r", D, "x^2, then the result");
        set(fr, -0x14, "q", D, "Q(x^2)");
        set(fr, -0xc, "xp", D, "x * P(x^2)");
        renT(f, D, "auStack_24", "ipart", "uStack_1c", "r", "dStack_1c", "r", "dStack_14", "q", "dStack_c", "xp");

        f = fn("log10"); fr = f.getStackFrame();
        set(fr, -0x16, "exp", S, "frexp exponent");
        set(fr, -0x14, "z", D, "(m - 1) / (m + 1), m = mantissa * sqrt2 constant");
        set(fr, -0xc, "r", D, "z^2, then the result");
        renT(f, D, "dStack_14", "z", "uStack_c", "r", "dStack_c", "r");

        f = fn("modf"); fr = f.getStackFrame();
        set(fr, -0x6, "exp", S, "frexp exponent: > 55 all integer, < 1 all fraction");
        param(f, 1, "ip", new PointerDataType(D), "receives the integer part");
        ren(f, "dp_00", "ipOut");  // register copy of ip

        f = fn("pow"); fr = f.getStackFrame();
        set(fr, -0xc, "r", D, "frac(y) (modf's integer part is written here too and dropped), then the result");
        renT(f, D, "uStack_c", "r", "dStack_c", "r");
        ren(f, "bVar1", "negate");

        f = fn("sqrt"); fr = f.getStackFrame();
        set(fr, -0xe, "exp", S, "frexp exponent");
        set(fr, -0xc, "r", D, "guess ldexp(1, exp / 2), then 6 rounds of r = (x / r + r) / 2");
        renT(f, D, "uStack_c", "r", "dStack_c", "r");

        f = fn("ddiv"); fr = f.getStackFrame();
        set(fr, -0x6, "sign", US, "pushed: sign bit of the quotient");
        set(fr, -0xc, "divisorLo", UL, "pushed: divisor mantissa low long, shifted left 8");
        set(fr, -0x10, "digitStack", new ArrayDataType(S, 2, 2), "[1] = loop counter 4; 16-bit quotient digits pushed below");

        DataType jb = new ArrayDataType(L, 11, 4);
        f = fn("read"); fr = f.getStackFrame();
        set(fr, -0x30, "jb", jb, "jmp_buf for _etv_term_jbp (etv_term during the read -> errno 0x20, -1)");
        ren(f, "iVar5", "nread");
        f = fn("write"); fr = f.getStackFrame();
        set(fr, -0x30, "jb", jb, "jmp_buf for _etv_term_jbp");

        println("ApplyUiLibLocals done");
    }

    Function fn(String n) throws Exception {
        java.util.List<Function> l = getGlobalFunctions(n);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    void param(Function f, int i, String name, DataType t, String cmt) throws Exception {
        Parameter p = f.getParameter(i);
        if (!p.getDataType().isEquivalent(t)) p.setDataType(t, SourceType.USER_DEFINED);
        if (!p.getName().equals(name)) p.setName(name, SourceType.USER_DEFINED);
        p.setComment(cmt);
    }
    DataType chars(int n) { return new ArrayDataType(CharDataType.dataType, n, 1); }
    DataType findType(DataTypeManager dtm, String n) throws Exception {
        java.util.List<DataType> l = new java.util.ArrayList<>(); dtm.findDataTypes(n, l);
        if (l.isEmpty()) throw new Exception(n + " missing"); return l.get(0);
    }
    void ren(Function f, String... pairs) throws Exception { renT(f, null, pairs); }
    // One decompile, then all renames (generated names shift after each commit). Guarded: a rename is skipped when
    // the decompiler already shows the target name, so re-runs change nothing.
    void renT(Function f, DataType t, String... pairs) throws Exception {
        DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
        HighFunction hf = di.decompileFunction(f, 60, monitor).getHighFunction(); di.dispose();
        java.util.Map<String, HighSymbol> byName = new java.util.HashMap<>();
        java.util.Iterator<HighSymbol> it = hf.getLocalSymbolMap().getSymbols();
        while (it.hasNext()) { HighSymbol h = it.next(); byName.put(h.getName(), h); }
        java.util.Set<String> names = new java.util.HashSet<>(byName.keySet());
        // only decompiler names: an address-taken double shows a dStack / uStack name although its frame
        // variable already has the target name, and committing it under that name is what fixes the display
        for (int k = 0; k < pairs.length; k += 2) {
            String from = pairs[k], to = pairs[k + 1];
            if (names.contains(to)) continue;
            HighSymbol h = byName.get(from);
            if (h == null) { println(f.getName() + ": no " + from + " for " + to); continue; }
            HighFunctionDBUtil.updateDBVariable(h, to, t, SourceType.USER_DEFINED);
            names.add(to); names.remove(from);
        }
    }
    void set(StackFrame fr, int off, String name, DataType t, String cmt) throws Exception {
        Variable v = fr.getVariableContaining(off);
        if (v != null && v.getStackOffset() != off) throw new Exception(name + ": offset " + off + " inside " + v.getName());
        for (Variable o : fr.getStackVariables())
            if (o.getStackOffset() > off && o.getStackOffset() < off + t.getLength()) fr.clearVariable(o.getStackOffset());
        v = fr.getVariableContaining(off);
        if (v != null && v.getVariableStorage().size() != t.getLength()) { fr.clearVariable(off); v = null; }  // e.g. 4-byte storage left by a high commit
        if (v == null) v = fr.createVariable(name, off, t, SourceType.USER_DEFINED);
        else { v.setDataType(t, true, true, SourceType.USER_DEFINED); v.setName(name, SourceType.USER_DEFINED); }
        v.setComment(cmt);
    }
}
