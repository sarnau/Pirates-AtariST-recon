// Register maps of the two blitters (both C-callable with stack arguments; they save the registers listed and
// clobber D0-D2/A0-A2 - Mark Williams C treats A2 as scratch here).
//
// FillRectLow(GrafPort *port, short left, short top, short right, short bottom)   0x2e8a2, saves D3-D7/A5
//   A5 port   A0 gColourPlanes[fgColor] (4 plane words)   A1 edge mask tables   A2 screen write pointer
//   D0 left -> first chunk   D6 right -> chunks spanned - 1   D5 bytes to skip to the next line ((19 - chunks) * 8)
//   D7 rows - 1 (|bottom - top|, DBF)   D2 current mask (left mask, then 0xFFFF, then & right mask)   D3 middle chunks
//   D0/D1 merge scratch: new = old ^ ((old ^ pattern) & mask)   fp-2 right mask, fp-4 left mask
//   Inclusive edges (pixel right and row bottom are filled). left/right are swapped if reversed, top/bottom are not:
//   it always starts at top, so bottom < top fills the wrong rows. Uses gScreenRowOffset (160-byte lines), so it
//   is only correct for screen-format bitmaps whatever port->portBits.rowBytes says.
//
// CopyBitsLow(BitMap *src, srcH, srcV, BitMap *dst, dstH, dstV, width, height)   0x2ed68, saves D3-D7/A3-A4
//   A3 src BitMap   A4 dst BitMap   A0 source pointer   A1 destination pointer   A2 edge mask tables
//   D1 bit shift between source and destination (LSR.L across a word pair)   D2 current mask   D3 old dst word /
//   middle-chunk counter   D4 source row skip (src rowBytes - 8 - chunks * 8)   D5 destination row skip
//   D6 chunks spanned - 1   D7 height - 1 (DBF)   D0 scratch   fp-2 left mask, fp-4 right mask
//   Uses each bitmap's rowBytes (mulu), so it works on any bitmap; width/height are counts, not edges.
//   BUG (original) at 0x2ed7a: "cmp.w gCursorScreen,d2" compares the LOW word of src (a BitMap *) with the HIGH word
//   of the screen pixel address - never equal - so it always shields the destination rectangle, even when copying
//   from the screen; harmless because SaveScreenBits hides the cursor itself.
//
// InvertRectLow(GrafPort *port, short left, short top, short right, short bottom)   0x2e9d8, saves D3-D7/A5
//   Same layout as FillRectLow without a colour: A5 port, A1 edge masks, A2 screen pointer, D0 first chunk, D6 chunks - 1,
//   D5 line skip, D7 rows - 1, D2 mask, D3 middle count, D0 scratch; fp-2 right mask, fp-4 left mask; A0 unused.
//   XORs every plane word with the mask (EOR.W) and the middle chunks with NOT.L x 2, so colour c becomes c ^ 15.
//   Hides the cursor completely (HideCursor ... ShowCursor) rather than ShieldCursor. Same quirks: inclusive edges,
//   top/bottom not swapped, 160-byte lines assumed.
//
// DrawLineLow(GrafPort *port, short h, short v)   0x2e686, saves D3-D7/A5 - line from port->pnLoc to (h, v), screen coords
//   A5 port. Entry: D0/D1 = pen (h, v), D2/D3 = target. Shortcuts: same point -> SetPixel (A5/D0/D1); same row ->
//   FillRectLow on the sorted endpoints (inclusive), pen := target. Otherwise ShieldCursor on the bounding box (A0 = sp),
//   pen := target, endpoints swapped so D0 <= D2 (left to right), D7 = +160 / -160 (line step up or down),
//   D2 = dx, D3 = |dy|; PixelBitIndex -> A0 = plane-0 word of the start chunk, D0 = bit (15 - (h & 15)).
//   Flat (|dy| < dx): D6 = dx steps, D5 = error (-(dx + 1) / 2, += |dy|), fp-2 = |dy|, fp-4 = dx; copies
//     gLinePlotRegOps[colour] over 0x2e75a (A1 table, A2 patch target); D1..D4 hold the 4 plane words of the current
//     chunk, written back to (A0)+ when the line changes row (A0 += D7) or chunk (D0 wraps 0 -> 15).
//   Steep (|dy| >= dx): D4 = |dy| steps, D5 = error (-(|dy| + 1) / 2, += dx); copies gPixelPlotOps[colour] over 0x2e7de
//     and sets each pixel straight in memory (byte form: A0 + 1 while the bit is in the low byte, D0 < 8);
//     A0 += D7 every step, one pixel right when the error crosses 0 (D0 7 -> A0 + 1, D0 -1 -> A0 + 7, D0 = 15).
//   Ends with UnshieldCursor.
//
// PixelBitIndex 0x2e87c - leaf, no frame, nothing saved, reached by BSR from DrawLineLow and SetPixel only
//   in:  A5 port, D0.w h, D1.w v (screen coordinates)
//   out: A0 = port->portBits.baseAddr + gScreenRowOffset[v] + ((h >> 1) & ~7) - plane-0 word of h's 16-pixel chunk
//        D0 = (15 - h) & 15 - the bit of h inside that word
//   clobbers D1 (row offset, then chunk offset); A1-A2 and D2-D7 untouched. No clipping; 160-byte lines assumed.
//
// SetPixel 0x2e836 - no frame, nothing saved; in A5 port, D0.w h, D1.w v (screen coordinates)
//   pushes the rect (h, v, h, v) and passes it in A0 to ShieldCursor; restores D0/D1 (ShieldCursor clobbers D0-D2);
//   PixelBitIndex -> A0 chunk word, D0 bit 0..15; A0 + 1 if the bit is in the low byte (memory BSET/BCLR are byte
//   operations, bit number mod 8); D1 = (fgColor + 16 if XOR) * 16; then "pea UnshieldCursor; pea gPixelPlotOps + D1;
//   rts" jumps into the colour's entry, whose RTS lands in UnshieldCursor, whose RTS returns to SetPixel's caller.
//   Keeps A5 and D3-D7; clobbers D0-D2/A0-A2 (itself and the cursor routines it runs).
//
// ShieldCursor 0x2fa8e - no frame, nothing saved; in A0 = Rect * (screen coordinates, left/top/right/bottom)
//   exits at once if gCursorHideLevel != 0. D2 = 16 (margin); D0/D1 = cursor area x (gCursorLeft & ~15) - 16 ..
//   + 48, clipped to [r->left, r->right]; if D1 < D0 no overlap. Then y gCursorTop - 16 .. + 36 clipped to
//   [r->top, r->bottom]. On overlap (touching counts) BSR HideCursor and gCursorShielded = 0xFF.
//   The saved cursor area is 32 x 20 pixels; the test adds about 16 pixels all round (room for the mouse to move).
//   Always clobbers D0-D2; when it hides, also A0-A2 (RestoreUnderCursor). Every caller reloads them afterwards.
//
// UnshieldCursor 0x2fafa - no inputs, no frame, nothing saved
//   TST.B gCursorShielded; 0 -> RTS (only the condition codes change). Otherwise CLR.B gCursorShielded and BRA ShowCursor
//   (tail call: ShowCursor's RTS returns to UnshieldCursor's caller). ShowCursor changes D0 (hide level); when the level
//   reaches 0 it redraws the cursor (D1/D2 = mouse x/y, SaveUnderCursor, DrawMouseCursor) and clobbers D0-D2/A0-A2.
//   Reached by JSR at the end of DrawLineLow, FillRectLow and CopyBitsLow (each then restores its registers and returns)
//   and as the pushed return address of SetPixel's jump into gPixelPlotOps.
//
// ShowCursor 0x2f966 - no inputs, empty frame (LINK #0), nothing saved
//   D0 = gCursorHideLevel - 1. < 0 (unbalanced ShowCursor): clamp to 0. > 0: just store it. = 0: D1/D2 = gMouseX/Y,
//   pushed, SaveUnderCursor (D1/D2 in; subtracts the hotspot from them), popped, DrawMouseCursor (D1/D2 in).
//   The new level is stored only AFTER the redraw: the VBL mouse handler moves the cursor only while the level is 0
//   (TST.W gCursorHideLevel at 0x2f31e), so it cannot draw over a half-drawn cursor.
//   Changes only D0 when it does not redraw; on a redraw clobbers D0-D2/A0-A2 (SaveUnderCursor saves D7 only,
//   DrawMouseCursor D3-D7). 34 calls, plus UnshieldCursor's tail call.
//@category Pirates
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;

public class ApplyBlitRegisters extends GhidraScript {
    @Override public void run() throws Exception {
        Function fr = getFunctionAt(toAddr(0x2E8A2L)), cb = getFunctionAt(toAddr(0x2ED68L)), iv = getFunctionAt(toAddr(0x2E9D8L));
        if (iv == null || !iv.getName().equals("InvertRectLow")) throw new Exception("InvertRectLow not at 0x2e9d8");
        Function pb = getFunctionAt(toAddr(0x2E87CL));
        if (pb == null || !pb.getName().equals("PixelBitIndex")) throw new Exception("PixelBitIndex not at 0x2e87c");
        pb.setComment("Registers (leaf, no frame, saves nothing; clobbers D1): in A5 port, D0.w h, D1.w v (screen coordinates); "
            + "out A0 = port->portBits.baseAddr + gScreenRowOffset[v] + ((h >> 1) & ~7), the plane-0 word of h's 16-pixel chunk, "
            + "and D0 = (15 - h) & 15, the bit of h in that word. Ghidra models only the D0 result. No clipping; assumes 160-byte "
            + "lines. Called (BSR) by DrawLineLow and SetPixel.");
        Function sp = getFunctionAt(toAddr(0x2E836L));
        if (sp == null || !sp.getName().equals("SetPixel")) throw new Exception("SetPixel not at 0x2e836");
        sp.setComment("Registers (no frame, saves nothing; keeps A5 and D3-D7, clobbers D0-D2/A0-A2 through itself and the cursor "
            + "routines): in A5 port, D0.w h, D1.w v (screen coordinates). Shields the cursor with the rect (h, v, h, v) passed in "
            + "A0; PixelBitIndex gives A0 (chunk word) and D0 (bit); A0 + 1 if the bit is in the low byte (byte-wide BSET/BCLR, "
            + "bit mod 8); D1 = (fgColor, + 16 in XOR mode) * 16; then pea UnshieldCursor / pea gPixelPlotOps + D1 / rts runs the "
            + "colour's entry in place, whose RTS goes to UnshieldCursor, which returns to the caller. Called by DrawLineLow for "
            + "a zero-length line and by PlotPixel.");
        Function sc = getFunctionAt(toAddr(0x2FA8EL));
        if (sc == null || !sc.getName().equals("ShieldCursor")) throw new Exception("ShieldCursor not at 0x2fa8e");
        sc.setComment("Registers (no frame, saves nothing; clobbers D0-D2, and A0-A2 when it hides the cursor): in A0 = Rect * "
            + "in screen coordinates. Does nothing if the cursor is already hidden. D2 = 16 margin; D0/D1 = the cursor's area, "
            + "x (gCursorLeft & ~15) - 16 .. + 48 and y gCursorTop - 16 .. + 36 (the 32 x 20 saved area plus about 16 pixels "
            + "all round), each clipped to r; if they overlap (touching counts) HideCursor and gCursorShielded = 0xFF. Pair with "
            + "UnshieldCursor. Callers (DrawLineLow, SetPixel, FillRectLow, CopyBitsLow) reload D0-D2/A0 afterwards.");
        Function us = getFunctionAt(toAddr(0x2FAFAL));
        if (us == null || !us.getName().equals("UnshieldCursor")) throw new Exception("UnshieldCursor not at 0x2fafa");
        us.setComment("Registers (no inputs, no frame, saves nothing): if gCursorShielded is 0 only the condition codes change. "
            + "Otherwise clears it and BRA ShowCursor (tail call - ShowCursor returns to our caller), which changes D0 and, "
            + "when the hide level reaches 0, redraws the cursor and clobbers D0-D2/A0-A2. Reached by JSR at the end of "
            + "DrawLineLow, FillRectLow and CopyBitsLow, and as the return address pushed by SetPixel.");
        Function sh = getFunctionAt(toAddr(0x2F966L));
        if (sh == null || !sh.getName().equals("ShowCursor")) throw new Exception("ShowCursor not at 0x2f966");
        sh.setComment("Registers (no inputs, empty frame, saves nothing; changes only D0 unless it redraws, then clobbers "
            + "D0-D2/A0-A2): D0 = gCursorHideLevel - 1; below 0 it is clamped to 0 (an unbalanced ShowCursor is harmless); "
            + "at 0 it redraws - D1/D2 = gMouseX/Y into SaveUnderCursor (pushed and popped, since it subtracts the hotspot) "
            + "and DrawMouseCursor. The new level is stored only after the redraw, so the VBL mouse handler (which moves the "
            + "cursor only at level 0) never draws over a half-drawn cursor.");
        Function dl = getFunctionAt(toAddr(0x2E686L));
        if (dl == null || !dl.getName().equals("DrawLineLow")) throw new Exception("DrawLineLow not at 0x2e686");
        dl.setComment("Registers (saves D3-D7/A5; clobbers D0-D2/A0-A2): A5 port; D0/D1 pen h/v, D2/D3 target, then D2 = dx, D3 = |dy|; "
            + "D7 = +-160 line step; A0 screen word, D0 bit (PixelBitIndex). Flat lines: D6 steps, D5 error, D1..D4 the 4 plane "
            + "words of the chunk, fp-2 |dy|, fp-4 dx. Steep lines: D4 steps, D5 error, pixels set in memory. A1/A2 table / patch "
            + "target while patching.\n"
            + "4-plane Bresenham line from port->pnLoc to (h, v) (screen coordinates) in port->fgColor (XOR when mode bit 1 is set: "
            + "opcode set colour + 16); patches its own plot opcodes (SMC); leaves the pen at (h, v). Same point -> SetPixel; "
            + "same row -> FillRectLow; otherwise flat (|dy| < dx, gLinePlotRegOps) or steep (gPixelPlotOps).");
        add(iv, "Registers (saves D3-D7/A5; clobbers D0-D2/A1-A2, A0 unused): A5 port, A1 edge masks, A2 screen pointer, D0 first "
            + "chunk, D6 chunks - 1, D5 line skip, D7 rows - 1, D2 mask, D3 middle count; fp-2 right mask, fp-4 left mask. XORs "
            + "each plane with the mask (middle chunks NOT.L), so colour c -> c ^ 15. HideCursor/ShowCursor round it. Inclusive "
            + "edges; top/bottom not swapped; assumes 160-byte lines.");
        if (fr == null || !fr.getName().equals("FillRectLow") || cb == null || !cb.getName().equals("CopyBitsLow"))
            throw new Exception("FillRectLow / CopyBitsLow not where expected");
        add(fr, "Registers (saves D3-D7/A5; clobbers D0-D2/A0-A2): A5 port, A0 gColourPlanes[fgColor], A1 edge masks, A2 screen "
            + "pointer, D0 first chunk, D6 chunks - 1, D5 line skip, D7 rows - 1, D2 mask, D3 middle count, D0/D1 merge "
            + "(old ^ ((old ^ pattern) & mask)); fp-2 right mask, fp-4 left mask. Inclusive edges; left/right swapped if "
            + "reversed but not top/bottom (bottom < top fills the wrong rows). Assumes 160-byte lines (gScreenRowOffset).");
        add(cb, "Registers (saves D3-D7/A3-A4; clobbers D0-D2/A0-A2): A3 src, A4 dst, A0/A1 source/destination pointers, A2 edge "
            + "masks, D1 bit shift src->dst, D2 mask, D3 old dst word / middle count, D4/D5 source/destination row skip, D6 "
            + "chunks - 1, D7 height - 1; fp-2 left mask, fp-4 right mask. Uses each bitmap's rowBytes; width/height are counts.");
        String[][] pre = {
            {"2e8aa", "A0 = &(left, top, right, bottom) arguments: ShieldCursor takes this Rect in A0"},
            {"2e8b8", "A0 = gColourPlanes[fgColor]: the 4 plane words of the pen colour"},
            {"2e8d6", "fp-2 = gRightEdgeMask[right & 15] (A1 + 0x20), fp-4 = gLeftEdgeMask[left & 15]"},
            {"2e91e", "D5 = (19 - chunks) * 8: bytes to the next 160-byte line; D7 = |bottom - top| rows - 1 (starts at top, never swapped)"},
            {"2e93c", "merge each plane: new = old ^ ((old ^ colour) & mask)"},
            {"2ed7a", "BUG (original): compares the low word of src (BitMap *) with the high word of gCursorScreen (pixel address) - "
                + "never equal, so the destination rect is always used for ShieldCursor"},
            {"2eda2", "A3 = src BitMap, A0 = src->baseAddr + srcV * rowBytes + (srcH >> 1 & ~7)"},
            {"2edbe", "A4 = dst BitMap, A1 = dst->baseAddr + dstV * rowBytes + (dstH >> 1 & ~7)"},
            {"2ee16", "D5 / D4 = destination / source row skip = rowBytes - 8 - chunks * 8; D7 = height - 1"},
            {"2ee30", "D1 = (dstH & 15) - (srcH & 15): bit shift between source and destination"},
            {"2e9e0", "HideCursor: the whole cursor is hidden while inverting (no ShieldCursor)"},
            {"2ea42", "D5 = (19 - chunks) * 8: bytes to the next 160-byte line; D7 = |bottom - top| rows - 1 (starts at top, never swapped)"},
            {"2ea60", "edge chunk: each plane ^= mask (colour c -> c ^ 15 inside the mask)"},
            {"2ea80", "middle chunks: NOT.L x 2 inverts all 4 planes of 16 pixels"},
            {"2e692", "D0/D1 = pen (h, v), D2/D3 = target (h, v); sorted copies for the bounding box"},
            {"2e6ae", "same row: same point -> SetPixel (A5/D0/D1), otherwise FillRectLow on (D0, D1, D2, D3) and pen := target"},
            {"2e6d8", "ShieldCursor on the bounding box (A0 = sp)"},
            {"2e6f2", "pen := target; then swap endpoints so the line runs left to right"},
            {"2e700", "D7 = +160 (down) or -160 (up) per row; D2 = dx, D3 = |dy|"},
            {"2e70e", "PixelBitIndex: A0 = plane-0 word of the start chunk, D0 = bit 15 - (h & 15)"},
            {"2e718", "flat line (|dy| < dx): D6 = dx steps, D5 = error -(dx + 1) / 2, fp-2 = |dy|, fp-4 = dx"},
            {"2e750", "load the chunk's 4 plane words into D1..D4 (written back when the row or chunk changes)"},
            {"2e79e", "steep line (|dy| >= dx): D4 = |dy| steps, D5 = error -(|dy| + 1) / 2"},
            {"2e7d2", "byte addressing: A0 + 1 while the bit is in the low byte (D0 < 8)"},
            {"2e80a", "UnshieldCursor"},
            {"2e87c", "D1 = gScreenRowOffset[v]: byte offset of line v"},
            {"2e888", "A0 = port->portBits.baseAddr + line offset"},
            {"2e88c", "A0 += (h >> 1) & ~7: 8 bytes (4 plane words) per 16-pixel chunk"},
            {"2e896", "D0 = (15 - h) & 15: bit number of h in the plane word (MSB = leftmost pixel)"},
            {"2e836", "push (h, v) twice = Rect (h, v, h, v); A0 = sp for ShieldCursor"},
            {"2e846", "restore D0/D1 = h/v (ShieldCursor clobbers D0-D2)"},
            {"2e84a", "PixelBitIndex: A0 = chunk word, D0 = bit 0..15"},
            {"2e84e", "bit < 8: A0 + 1 - memory BSET/BCLR work on one byte with the bit number mod 8"},
            {"2e856", "D1 = (fgColor, + 16 in XOR mode) * 16: offset of the colour's gPixelPlotOps entry"},
            {"2e86c", "push UnshieldCursor, then gPixelPlotOps + D1; RTS jumps into the entry, whose RTS runs UnshieldCursor"},
            {"2fa8e", "cursor already hidden: nothing to do"},
            {"2fa96", "D0/D1 = cursor chunk x (gCursorLeft & ~15) .. + 32, widened by D2 = 16 to -16 .. +48"},
            {"2fab2", "clip to r->left / r->right; D1 < D0 -> no horizontal overlap"},
            {"2fac6", "D0/D1 = gCursorTop .. + 20, widened by 16 to -16 .. +36; clip to r->top / r->bottom"},
            {"2faee", "overlap: HideCursor (clobbers A0-A2) and gCursorShielded = 0xFF"},
            {"2fafa", "not shielded: return with only the condition codes changed"},
            {"2fb02", "clear the flag and tail-call ShowCursor: its RTS returns to our caller"},
            {"2f96a", "D0 = gCursorHideLevel - 1 (kept in the register until the end)"},
            {"2f972", "below 0: unbalanced ShowCursor - clamp the level to 0"},
            {"2f976", "level 0: D1/D2 = gMouseX/Y, saved across SaveUnderCursor (which subtracts the hotspot from them)"},
            {"2f990", "DrawMouseCursor(D1 = gMouseX, D2 = gMouseY)"},
            {"2f998", "store the level only now: the VBL handler moves the cursor only at level 0, never during the redraw"}};
        for (String[] p : pre) {
            String old = getPreComment(toAddr(Long.parseLong(p[0], 16)));
            if (old == null || !old.contains(p[1].substring(0, Math.min(20, p[1].length())))) setPreComment(toAddr(Long.parseLong(p[0], 16)), old == null ? p[1] : old + "\n" + p[1]);
        }
        println("comments set on FillRectLow and CopyBitsLow");
    }

    void add(Function f, String regs) {
        String old = f.getComment();
        if (old == null || !old.startsWith("Registers")) f.setComment(regs + (old == null ? "" : "\n" + old));
    }
}
