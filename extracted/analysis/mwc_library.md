# Mark Williams C library functions in Pirates!

Both programs were linked with **Mark Williams C 3.0.x**. The C library is 3.0.x (3.0.0, 3.0.5 and 3.0.9 are byte-identical for every module used). The math library and start-up code match **2.1.7**, whose versions differ from 3.0's.

**Method:** `mwc_match.py` parses each `.A` archive (Coherent `ar`, magic 0xFF5D) and `CRTS0.O` (MWC `l.out`). It then searches each module's code in the program, ignoring the bytes covered by relocations. Names of library data come from the relocated references in matched code.

Results are in `mwc_symbols.json` and `mwc_symbols_{PRG,DAT}.txt`, and `ghidra_scripts/ApplyMwcSymbols.java` applies them (tag `MWC_LIB`, plate comment with version and module).

## PIRATES.PRG: library 0x10518–0x10709 (complete, contiguous)

| | |
|---|---|
| Start-up code | `_start` 0x10000 (crt0, 2.1.7) |
| Library functions | `exit`, `_finish`, `_exit`, `dup`, `dup2`, `_getfhtype`, `_setfhtype`, `_aliasfh`, `_seterrno` |
| Data | `errno` 0x10722, `_argvbase` 0x10724 (envp vector, argv follows), `_stksize` 0x10728, `_iovector` 0x107BC, `_cmdname` 0x107DE |

## PIRATES.DAT: library 0x304D4–0x31BCF (complete, contiguous) + crt0

| Module group | Functions |
|---|---|
| math (libm 2.1.7) | `pow`, `sqrt`, `_two`, `log10`, `_pol` |
| C library | `srand`, `rand`, `setjmp`, `longjmp`, `strcat`, `strcmp`, `strcpy`, `strlen`, `strncpy`, `toupper`, `strchr`, `peekw` |
| system calls | `exit`, `_finish`, `_exit`, `close`, `creat`, `dup`, `dup2`, `lseek`, `open`, `read`, `unlink`, `write`, `_getfhtype`, `_setfhtype`, `_aliasfh`, `_seterrno` |
| software floating point | `dadd`, `dsub`, `dmul`, `ddiv`, `dl*`, `dr*`, `ddl*`, `ddr*`, `dicvt`, `ducvt`, `dlcvt`, `dvcvt`, `idcvt`, `udcvt`, `vdcvt`, `ldcvt`, `frexp`, `ldexp`, `modf`, `modfs`, `ircmp`, `ilcmp` |
| 32-bit integer helpers | `llmul`, `lrmul`, `vlmul`, `vrmul`, `vmul`, `lldiv`, `lrdiv`, `vldiv`, `vrdiv`, `llrem`, `lrrem`, `vlrem`, `vrrem`, `vdiv` |
| Data | `errno` 0x37418, `_stksize` 0x374C0, `_ctype` 0x37C36, `_iovector` 0x37CBC, `_etv_term_jbp` 0x37CDE, `_cmdname` 0x37CE2 |

`main` is at 0x19AF6 (PIRATES.DAT) and 0x10122 (PIRATES.PRG), from crt0's call.

**Not library:**
- No stdio (`printf`, `fopen`…) or `malloc` is linked. The game uses its own allocator and resource manager.
- Single matches inside game code (`getc` at 0x20C72; the 8-byte `_finish` stub at 0x201E2, 0x278C8 and 0x27E86) are coincidences and were not applied.

## Mac Toolbox types (Memory / Resource Manager port)

The game's support library is a C port of the Macintosh Memory and Resource Managers. Ghidra has the
classic types in `/MacTypes` (`ghidra_scripts/ApplyMacMemoryTypes.java`): `typedef char *Ptr`,
`typedef Ptr *Handle`, `typedef long Size`, `typedef short OSErr`, `typedef unsigned long ResType`,
and the Inside Macintosh prototypes on `NewHandle`, `DisposeHandle`, `SetHandleSize`, `ReallocHandle`,
`EmptyHandle`, `HLock`/`HUnlock`/`HPurge`/`HNoPurge`, `NewPtr`, `DisposePtr`, `GetPtrSize`,
`HandToHand`, `PtrToHand`, `PtrAndHand`, `HandAndHand`, `BlockMove`, `GetResource`, `LoadResource`,
`ReleaseResource` and `Munger`. Every argument is a 4-byte stack slot except `GetResource`'s
2-byte id, as checked in the listing.

The game's own handle routines carry `Handle` prototypes too (`ghidra_scripts/ApplyHandleFunctions.java`):
`Handle GetCStr(short id)`, `Handle FormatCString(char *format, ...)`, `Handle FormatHandle(Handle format, ...)`,
`Handle BuildShipListText(Party *party, short mode)`, `Handle ShipPriceList(short mode, long)`,
`Handle NewBitmap(short width, short height)`, `Handle TENew(Rect *rect)`, `Handle TEGetText(Handle hTE)`,
`AppendCStringToHandle(Handle, char *)`, `AppendHandleToString(Handle dst, Handle src)`,
`short ShowMenuHandle(short x, short y, Handle items)`, `ShowTextWindowHandle(short x, short y, Handle text)`.
0x292FE, formerly named `GetResourceSize`, is the Memory Manager's `Size GetHandleSize(Handle h)`: it
reads the block header of `*h` exactly as `GetPtrSize` does for a pointer.

Event Manager (`ghidra_scripts/ApplyEventQueue.java`): `EventQElem gEventQueue[20]` at 0x37E74, 0x14 bytes each =
`qLink` + a Macintosh `EventRecord` (`what`, `message`, `when` = VBL count, `where` (`Point`, mouse position), `modifiers`);
unlike the Mac's `EvQEl` there is no `qType`. `InitEventQueue` links the 20 elements into a ring;
`gEventQHead` (0x37B9E) is the next to read, `gEventQTail` (0x37BA2) the next free one, empty when equal.
Prototypes: `short PostEvent(short eventNum, long eventMsg)` (returns nonzero if the event type is enabled and
queued, the opposite sense of the Mac's OSErr), `short GetOSEvent(EventRecord *)`,
`short GetNextEvent(short eventMask, EventRecord *)`, `short EventAvail(short eventMask, EventRecord *)`,
`void GetMouse(Point *)`. The system event mask at 0x37BA6 is `gSysEvtMask` (Mac `SysEvtMask`, word, read only by `PostEvent`, never written): 0xFFEF, every event but keyUp — the Mac default.

Mouse (`ghidra_scripts/ApplyMousePosition.java`): `gMouseX` 0x381E6 (0–319) and `gMouseY` 0x381E8 (0–199), updated by
the VBL/IKBD mouse handler (0x2F2D8) from the accumulated packet deltas at 0x381E2/0x381E4 and clamped to the screen.
Unlike the Macintosh, this port stores x first: `Point` is `{h, v}` and `Rect` is `{left, top, right, bottom}`
(`PostEvent` writes `gMouseX` at `where+0`; `DrawScreenTiles` builds `{x, y, x+0x8F, y+0x57}`).

Input state (`ghidra_scripts/ApplyInputState.java`): `gMouseDX`/`gMouseDY` (0x381E2/0x381E4) collect mouse movement
since the last VBL — the IKBD packet bytes plus arrow-key mouse emulation (±1, or ±2/3 without Shift) — and are
applied to `gMouseX/Y` and cleared by the VBL handler. `gModifiers` (0x381C6, enum `EventModifiers`) is the
modifiers word copied into every event: Control 0x0100, either Shift 0x0200, Caps Lock 0x0400, Alternate 0x0800,
left/right Shift 0x4000/0x8000 (key bits at the Mac's positions), and 0x0080 = left button *down* (the Mac's
btnState bit is set when the button is up). `gMouseButtons` (0x38204) holds the raw IKBD button bits;
`Button()` returns `gMouseButtons & 2` (left).

Text menus (`ghidra_scripts/ApplyCStrMenu.java`): `short ShowCStrMenuFormatted(short x, short y, short cstrId, ...)`
formats a CStr with printf-style arguments and returns the chosen line (-1 if the CStr is missing);
`short ShowTextMenu(short x, short y, char *text)`.
Text windows (`ghidra_scripts/ApplyCStrWindow.java`): `void ShowCStrWindowFormatted(short x, short y, short cstrId, ...)`
(no real result: −1 in D0 only if the CStr is missing, unused by all callers) and `short ShowTextWindow(short x, short y, char *text)`
(returns `DrawTextWindow`'s first choice line as a signed byte).
`short DrawTextWindow(short x, short y, char *text, Rect *contentRect, BitMap *saveBits)` (`ghidra_scripts/ApplyDrawTextWindow.java`):
word-wraps, places the box (x = −1 centres, clamped to 320×200), optionally saves the background into `saveBits`,
fills, frames and draws; `contentRect`, if given, receives the text area (box inset 5, 7); returns the first choice line.
`BitMap` (`/MacTypes`, 14 bytes) is the QuickDraw `{Ptr baseAddr; short rowBytes; Rect bounds}`, the same header
`NewBitmap` puts in front of its pixels.

Text layout (`ghidra_scripts/ApplyWordWrap.java`): `short WordWrapText(char *text, short *lineCount, short *firstChoice)`
measures the CR-separated lines (at most 24) and, if one is wider than 190 px, re-wraps **in place** (spaces → CR):
all text at `gWrapWidth` (0x3755A, reset to 270 after every call; callers set 208/240/256 first) when there are no
choices, otherwise only the lines above the choices, at 1.5 × the widest choice line (116–190). Choice lines are the
ones that start with a space; `*firstChoice` is the first of them (−1 if none). Returns the widest line.
`void DrawWrappedLines(Rect *box, char *text, short lineCount, short firstChoice)` draws line i at (10, 14 + 8i) inside
`box`; `$n` sets the pen colour to n (`$3` → 0, `$0` → 9 = normal), and choice lines whose bit is set in
`gDisabledChoices` (0x3D798, 32 bits) are greyed (colour 7).
**Original bug:** the calls at 0x1B8FC (`AskFamilyName`) and 0x26416 (`AlertBox`) pass only `box, text, lineCount`;
`firstChoice` is read from the caller's stack. Harmless in practice only if that stray word makes no choice line disabled.

Text drawing and the graphics port (`ghidra_scripts/ApplyTextDrawing.java`): `GrafPort` (`/MacTypes`, 0x20 bytes; not the
Mac layout) = `portBits` (`BitMap`) +0x00, `pnLoc` (`Point`) +0x0E, `fgColor` +0x12 (9 = normal text), `bkColor` +0x14,
`mode` +0x16 (bit 0 opaque text, bit 1 XOR lines), `portRect` (`Rect`) +0x18.
`gThePort` (0x375D2) is the current port, set by `OpenPort(GrafPort *)`; `SetPortBits(BitMap *)` retargets it.
`void DrawText(GrafPort *port, char *text, short len)` draws in the 8-pixel proportional font (widths 0x368A0,
glyphs 0x369A0) at the pen, len < 0 meaning up to the NUL — unlike the Mac's `DrawText` it takes the port.
`short TextWidth(char *text, short firstByte, short byteCount)` has the Mac shape; `TextWidthNoCodes` is the same but
skips `$n` colour codes.

Origin (`ghidra_scripts/ApplyOrigin.java`): `gOriginH`/`gOriginV` (0x3A074/0x3A076), one origin for all ports.
`void SetOrigin(short h, short v)` sets them with the Mac meaning — (h, v) becomes the local coordinate of the screen's
top-left, so `SetOrigin(-r.left, -r.top)` puts local (0, 0) at the corner of r. Drawing subtracts the origin
(`void MoveTo(short h, short v)`: `pnLoc = (h - gOriginH, v - gOriginV)`); `GetMouse` adds it.

Rectangles (`ghidra_scripts/ApplyRectFill.java`): `void FillRectColor(Rect *r, short colour)` and `void InvertRect(Rect *r)`
take local coordinates, subtract the origin and call `void FillRectLow(GrafPort *, short left, short top, short right, short bottom)`
(fills with `port->fgColor`; `FillRectColor` swaps the colour in and back) or
`void InvertRectLow(GrafPort *, short left, short top, short right, short bottom)` (XOR on all 4 planes) on `gThePort`.
`void FrameRect(Rect *r)` outlines r with `MoveTo`/`LineTo` and restores the pen (the right and bottom edges are drawn,
unlike the Mac); `void InsetRect(Rect *r, short dh, short dv)` is the Mac's; `void LineTo(short h, short v)` draws from the
pen to local (h, v) via `DrawLineLow`, which leaves the pen at the end point (`ghidra_scripts/ApplyRectFrame.java`).

Window frames (`ghidra_scripts/ApplyWindowFrame.java`): `void DrawWindowFrame(Rect *r, short colour)` =
`DrawWindowFrameEx(r, colour, 0)`; `void DrawWindowFrameEx(Rect *r, short colour, short narrow)` draws corner notches
(4 px, or 3 if narrow) and three nested outlines (or a narrower two-step frame); `short RandomFrameStyle(void)` picks
colour 1–5 (3 → 1). `void StopAnimsInRect(Rect *r)` stops every running scene animation whose box overlaps r before a
window is drawn over it. (The call at 0x17692 pushes `narrow = 1` before calling `RandomFrameStyle` — C's right-to-left
argument order, not an extra argument.)

Screen save/restore and lines (`ghidra_scripts/ApplyScreenBits.java`): `void SaveScreenBits(BitMap **bits, short h, short v)` /
`void RestoreScreenBits(BitMap **bits, short h, short v)` copy between the screen at (h, v) and `*bits` (sized by its bounds,
cursor hidden); callers pass the address of a `BitMap *`.
`void CopyBits(BitMap *src, short srcH, short srcV, BitMap *dst, short dstH, short dstV, short width, short height)` copies a
rectangle via `CopyBitsLow` (same arguments; shifts and copies the 4 planes with the cursor shielded) unless the size is empty.
Neither returns a value (D0 is left over). A `GrafPort *` serves as either bitmap since `portBits` comes first.
`void DrawLineLow(GrafPort *port, short h, short v)` is the self-modifying 4-plane Bresenham line from the pen to (h, v).

Cursor (`ghidra_scripts/ApplyCursorShield.java`): `void ShieldCursor(Rect *r)` takes a **screen-coordinate Rect in A0**
(callers push left, top, right, bottom and pass sp; `FillRectLow` points A0 at its own coordinate arguments). If the
cursor is visible (`gCursorHideLevel` 0x38200 == 0) and its area — 16-pixel chunks from (`gCursorLeft` & ~15) − 16 to
+48, `gCursorTop` − 16 to +36 — overlaps r, it hides it and sets `gCursorShielded` (0x38202). `void UnshieldCursor(void)`
shows it again if that flag is set. `gCursorLeft`/`gCursorTop` (0x381EA/0x381EC) are the cursor image's top-left
(mouse − hotspot), set by `SaveUnderCursor`; `HideCursor`/`ShowCursor` nest through `gCursorHideLevel`.
`void HideCursor(void)` increments `gCursorHideLevel` and erases the cursor on the first hide (`RestoreUnderCursor`);
`void ShowCursor(void)` decrements it (not below 0) and, at 0, calls `SaveUnderCursor(gMouseX, gMouseY)` and
`DrawMouseCursor(gMouseX, gMouseY)` — both take **x, y in D1/D2** and subtract the hotspot from the cursor record
(`*0x381DE`, +200/+202) (`ghidra_scripts/ApplyCursorShowHide.java`).

Cursor records (`ghidra_scripts/ApplyCursorRecord.java`): `struct Cursor` (204 bytes) = `image[20][4]` (16×20, 4 interleaved
planes) +0x00, `mask[20]` +0xA0 (1 = draw), `hotH`/`hotV` +0xC8/+0xCA. `Cursor gCursors[6]` at 0x363D8: 0 cutlass (standard,
`InitCursor`), 1 blue cutlass (treasure map), 2/3 and 4/5 two hourglasses, each a 2-frame animation flipped by the VBL while
`gCursorAnimate` (0x38212) is set (`images/cursors/cursors.png`). `gCursor` (0x381DE) is the current one, `gCursorScreen`
(0x381DA) the screen base it is drawn into; `void SetCursor(Cursor *)`, `void InitCursor(void)`,
`void InitMouseDriver(Ptr screen, Cursor *c)`.
`gCursorSaveBuf` (0x38218, 320 bytes) holds the background under the cursor: `SaveUnderCursor` copies the screen there and
`RestoreUnderCursor` (`void(void)`) copies it back, at (`gCursorLeft` & ~15, `gCursorTop`) — 2 × 16-pixel chunks × 4 planes =
16 bytes per row, only 1 chunk (8 bytes) at the screen's left/right edge, up to 20 rows clipped to the screen, rows packed.
`gScreenRowOffset` (0x37260, `short[200]`) = y × 160, the byte offset of each 320×200 screen line
(`ghidra_scripts/ApplyCursorSaveBuffer.java`).

Font and colour tables (`ghidra_scripts/ApplyFontTables.java`, contiguous 0x368A0–0x37260): `gFontWidths` `byte[256]`
(pixel width per Mac Roman character, 0 = not drawn; 115 printable incl. á ã ç é í, £, small digits),
`gFontGlyphs` `byte[8][256]` stored row-major across characters (`gFontGlyphs[row][char]`, MSB = left pixel; rendered in
`images/font/font_8px.png`), `gLeftEdgeMask`/`gRightEdgeMask` `ushort[16]` (`0xFFFF >> n` / `0xFFFF << (15 − n)`), and
`gColourPlanes` `ushort[16][4]` (colour → 4 plane words, indexed with `fgColor << 3` by `DrawText` and `FillRectLow`).

Line plot opcodes (`ghidra_scripts/ApplyLinePlotOps.java`, self-modifying): index = `fgColor`, or `fgColor + 16` in XOR mode
(`GrafPort.mode` bit 1). Entries 0–15 use BSET/BCLR per plane (bit p of the colour), 16–31 BCHG/NOP. `gLinePlotRegOps`
(0x302A0, 32 × 4 one-word instructions, never executed in place) holds the register forms `bxxx d0,D1..D4`, copied over 0x2E75A for flat lines;
`gPixelPlotOps` (0x300A0, 32 × 16 bytes of code: four `bxxx d0,n(a0)` + `rts`, labelled `PlotOps_Set<c>`/`PlotOps_Xor<c>`)
is copied over 0x2E7DE for steep lines and also executed in place by the single-pixel routine at 0x2E836
(`pea 0x2FAFA; pea entry; rts`).
Single pixels (`ghidra_scripts/ApplyPlotPixel.java`): `void PlotPixel(GrafPort *port, short h, short v)` (0x2E818, formerly
`PlotPixelThunk`) is the C entry — it loads A5/D0/D1 and calls `SetPixel` — and is never called in this game.
`SetPixel` (0x2E836; port A5, h D0, v D1) shields the cursor, takes the address and bit from `PixelBitIndex` (0x2E87C; returns
the bit 15 − (h & 15) in D0 and the chunk's plane-0 address in A0), then `pea UnshieldCursor; pea gPixelPlotOps + i·16; rts`
runs the colour's opcode entry in place. `DrawLineLow` uses it for a zero-length line.

Blitter registers (`ghidra_scripts/ApplyBlitRegisters.java`; each saves the registers named and clobbers D0–D2/A0–A2):
* `FillRectLow` (saves D3–D7/A5): A5 port, A0 `gColourPlanes[fgColor]`, A1 edge masks, A2 screen pointer, D0 first chunk,
  D6 chunks − 1, D5 line skip ((19 − chunks) × 8), D7 rows − 1, D2 mask, D3 middle count; merge
  `old ^ ((old ^ pattern) & mask)`. Edges are inclusive; left/right are swapped if reversed but top/bottom are not, so
  bottom < top fills the wrong rows; it assumes 160-byte lines (`gScreenRowOffset`) whatever the bitmap's `rowBytes`.
* `CopyBitsLow` (saves D3–D7/A3–A4): A3/A4 source/destination `BitMap`, A0/A1 their pointers, A2 edge masks, D1 bit shift
  between them, D2 mask, D3 old word / middle count, D4/D5 row skips (`rowBytes − 8 − chunks × 8`), D6 chunks − 1,
  D7 height − 1. It uses each bitmap's `rowBytes`, and width/height are counts.
  **Original bug** at 0x2ED7A: to shield the cursor around the source when copying from the screen it compares the low
  word of `src` (a `BitMap *`) with the high word of `gCursorScreen` (a pixel address); they never match, so the
  destination rectangle is always shielded. `SaveScreenBits` hides the cursor itself, so nothing shows.
* `InvertRectLow` (saves D3–D7/A5): `FillRectLow`'s layout without a colour — A5 port, A1 edge masks, A2 screen pointer,
  D0 first chunk, D6 chunks − 1, D5 line skip, D7 rows − 1, D2 mask, D3 middle count; A0 unused. It XORs each plane word
  with the mask (middle chunks `NOT.L` × 2), turning colour c into c ^ 15, and hides the whole cursor
  (`HideCursor`/`ShowCursor`) instead of shielding. Same quirks: inclusive edges, top/bottom not swapped, 160-byte lines.
* `DrawLineLow` (saves D3–D7/A5): A5 port; D0/D1 pen, D2/D3 target, then D2 = dx, D3 = |dy|; D7 = ±160 per row;
  A0 screen word and D0 bit from `PixelBitIndex`. Same point → `SetPixel`; same row → `FillRectLow` (inclusive), pen :=
  target. Otherwise `ShieldCursor` on the bounding box and a left-to-right Bresenham: **flat** (|dy| < dx: D6 steps,
  D5 error, D1–D4 the chunk's 4 plane words written back on a row or chunk change, fp−2 |dy|, fp−4 dx; opcodes from
  `gLinePlotRegOps` patched over 0x2E75A) or **steep** (D4 steps, D5 error, pixels set in memory byte-wise; opcodes from
  `gPixelPlotOps` patched over 0x2E7DE). Ends with `UnshieldCursor`.
* `PixelBitIndex` (0x2E87C; leaf, no frame, saves nothing, clobbers D1): in A5 port, D0.w h, D1.w v; out
  A0 = `port->portBits.baseAddr + gScreenRowOffset[v] + ((h >> 1) & ~7)` (plane-0 word of h's 16-pixel chunk) and
  D0 = `(15 − h) & 15` (bit of h in that word). No clipping, 160-byte lines; reached by BSR from `DrawLineLow` and `SetPixel`.
* `SetPixel` (0x2E836; no frame, saves nothing; keeps A5/D3–D7, clobbers D0–D2/A0–A2 with the cursor routines): in A5 port,
  D0.w h, D1.w v. Pushes the rect (h, v, h, v) and passes it in A0 to `ShieldCursor`, restores D0/D1, takes A0/D0 from
  `PixelBitIndex`, adds 1 to A0 when the bit is in the low byte (memory BSET/BCLR are byte operations), sets
  D1 = (fgColor, + 16 in XOR mode) × 16, then `pea UnshieldCursor; pea gPixelPlotOps + D1; rts`: the colour's entry runs
  in place, its RTS enters `UnshieldCursor`, and that RTS returns to `SetPixel`'s caller.
* `ShieldCursor` (0x2FA8E; no frame, saves nothing; clobbers D0–D2, and A0–A2 when it hides): in A0 = `Rect *` (screen
  coordinates). Does nothing if `gCursorHideLevel` ≠ 0. D2 = 16 margin; D0/D1 = the cursor's area, x (`gCursorLeft` & ~15)
  − 16 … + 48 and y `gCursorTop` − 16 … + 36 — the 32 × 20 saved area plus about 16 pixels all round — each clipped to r;
  on overlap (touching counts) `HideCursor` and `gCursorShielded` = 0xFF. All callers reload D0–D2/A0 afterwards.
* `UnshieldCursor` (0x2FAFA; no inputs, no frame, saves nothing): returns with only the condition codes changed if
  `gCursorShielded` is 0; otherwise clears it and `BRA ShowCursor` (tail call — `ShowCursor` returns to the caller), which
  changes D0 and, when the hide level reaches 0, redraws the cursor and clobbers D0–D2/A0–A2. Reached by JSR at the end of
  `DrawLineLow`, `FillRectLow` and `CopyBitsLow`, and as the return address pushed by `SetPixel`.
* `ShowCursor` (0x2F966; no inputs, empty frame; changes only D0 unless it redraws, then D0–D2/A0–A2): D0 =
  `gCursorHideLevel` − 1, clamped to 0 if negative; at 0 it passes `gMouseX/Y` in D1/D2 to `SaveUnderCursor` (pushed
  and popped around it, since it subtracts the hotspot) and `DrawMouseCursor`. The new level is stored only after the
  redraw, so the VBL mouse handler — which moves the cursor only at level 0 — never draws over a half-drawn cursor.

Picture buffer (`ghidra_scripts/ApplyAnimBuffer.java`): `void InitAnimBuffer(void)` allocates 24,400 bytes once
(`NewPtr(0x5F50)` → `gAnimBufBase` 0x3D7AA) and resets `gAnimBufFree` (0x3B086) to 0x5F50 and `gAnimBufNext`
(0x3A47A) to the start, freeing every block at once. `Ptr AllocAnimBuffer(Size size)` is a bump allocator without an
overflow check. `BitMap *AllocBitmap(short width, short height)` takes `14 + height × rowBytes` from it and fills the
14-byte `BitMap` header in front of the pixels (`baseAddr = header + 14`, `rowBytes = ((width + 15) & ~15) / 2`,
bounds {0, 0, width, height}) — the same layout `NewBitmap` builds in a handle. `gScreenBits` (0x3D79C) is the screen
`BitMap` that `OpenPort` copies into a port; the `lea 0x3D7AA` at 0x1D3D0 and 0x27E3A is its end address (a backwards copy),
not `gAnimBufBase`.

Scene animation groups (`ghidra_scripts/ApplyAnimGroups.java`):
* `AnimGroupHeader` (12 bytes, in the decompressed Anim resource): frameCount, width, height, x, y, speed — followed by
  the Pascal script (padded to even) and frameCount offset words to the PackBits frame bitmaps.
* `AnimGroup` (0x13C bytes), `AnimGroup gAnimGroups[30]` at 0x3B08A (scenes use up to 10): x/y/width/height (box in the
  picture), `running` (+8, cleared by `StopAnimsInRect`), `scrollH`/`scrollV` (+0x0A/+0x0C, wrap-around offset changed by
  `> <` / `_ ^`), `speed` (+0x0E, added to `accum` +0x10 every 5 VBLs; a step runs when it passes 255), `firstFrame`
  (+0x12, index into `gAnimFrames`), an unused word (+0x14), `level` (+0x16) with the two per-level stacks `repeat[20]`
  (+0x18) and `pos[20]` (+0x2C), and `script[252]` (+0x40, NUL-terminated). `(` picks a random alternative weighted
  with `:N`; `)`/`|` repeat or move on; the end restarts the script. A script over 251 characters would overflow by up to 4 bytes
  into the next group's x / y (the data's longest is 42).
* `short ParseAnimGroupHeader(uchar *src, AnimGroup *group, ushort *frameOffsets)`, `void RunAnimScript(AnimGroup *)`,
  `void DrawAnimFrame(AnimGroup *, short frame)`. Globals: `gAnimFrames` (`BitMap *[128]`, [0] = background),
  `gAnimGroupCount`, `gAnimFrameCount`, `gScenePosH/V`, `gSceneWidth/Height`, `gAnimsRunning`, `gAnimLastTick`.
* `void AnimateScenes(void)` runs at most every 6th VBL (`gVblCount > gAnimLastTick + 5`) while `gAnimsRunning`; it is called from the wait / input loops so scenes keep moving behind dialogs: adds each running group's `speed` to `accum` and runs
  a `RunAnimScript` step per 256. `void LoadAnimPicture(short id, short twoPanels, short variantA, short variantB, Rect *frame)`
  loads scene `id`: LZW-decompresses the Anim resource, sets `gScenePosH/V` to the frame corner + 5 and `gAnimsRunning`,
  copies the 0x2E-byte `AnimResourceHeader` (magic 'CA', width, height, backgroundOffset, palette[16], field_28 — always 4,
  `planeCount` — always 4, the bit planes —, `maxGroupFrames` (the largest group's frameCount, see below), groupCount; group offset words follow), applies the PalC colour
  variants, decodes the background into `gAnimFrames[0]` and every group's frames after it, then fills and frames
  `*frame` and copies the background in (a second time 144 px to the right when `twoPanels`). No bounds checks (30 groups,
  127 frames); the data uses at most 10 groups. Its one caller, `DrawPictureEx`, ignores the (unreliable) D0.

Scene pictures (`ghidra_scripts/ApplyPictures.java`): `short DrawPictureEx(short x, short y, short id, short variantA, short variantB)`
builds the frame `{x, y, x + 0x99, y + 121}` — 0x129 wide for the two-panel pictures 100 ALLEY, 101 FORT and 103 DECK (x capped
at 31) — moves it up to y 77 if it would pass line 199, and calls `LoadAnimPicture`; id 0x5A (90 TOWN2) forces variant A 1 and
0x5B is TOWN2 with variant A 2. It returns 1, which no caller uses. `short DrawPicture(short x, short y, short id)` =
`DrawPictureEx(x, y, id, 0, 0)` (random variants). `void LoadPalC(short id, short variantA, short variantB)` applies the
two `PalCGroup`s of resource `PalC` id (each `short count` + `count` × `PalCEntry {short index; ushort colours[5]}`) with
`short ApplyPalCVariant(PalCGroup *, short variant)` (formerly `MaybeChooseAnimVariant`: 0 → random 1–5, then XBIOS 7
`Setcolor(index, colours[variant − 1])` per entry) and stores the variants used in `gLastVariantA/B` (0x376C8/0x376CA), which
`void GetLastPictureVariants(uchar *, uchar *)` hands back so each town keeps its look.

Decoders (`ghidra_scripts/ApplyDecoders.java`): `short LZW_Decompress(uchar *src, uchar *dst, long srcLen)` (0x303A0, MPS Labs LZW;
`tools/mpslzw.py` is a port) returns 0, or −1 for a corrupt stream; its dictionary is `gLzwPrefix` (`ushort[2048]`, 0xFFFF =
none) at 0x3835A and `gLzwSuffix` (`uchar[2048]`) at 0x3935A, entries 0–255 being the literals.
`BitMap *DecodePackBitsPlanarBitmap(uchar *src, short width, short height)` (0x23CCA) takes a bitmap from `AllocBitmap`
and, row by row, unpacks 4 PackBits plane rows (`UnpackBitsRow`) through a 256-byte sliding window on the stack into
`planeRows[160]` (4 × 40 bytes), then interleaves them into the bitmap; NULL when the picture buffer is full or a row is
corrupt. The window cursor starts at its own address (`in = &in`), which is the window's end, so the first row refills it.
`short UnpackBitsRow(uchar **src, uchar **dst, short srcAvail, short dstLen)` (0x2431C) is the Mac's `UnpackBits` plus a
source bound: header n 0–127 copies n + 1 literal bytes, −1…−127 repeats the next byte 1 − n times, −128 is skipped; it writes
exactly `dstLen` bytes, advances `*src`/`*dst`, and returns 0 for a complete row or 1 when `srcAvail` runs out or a run would
pass `dstLen` (checked before copying, so it never overruns).

Resource Manager (`ghidra_scripts/ApplyResourceManager.java`): `Handle GetResource(ResType, short)` walks `gResFileList`
(`ResMap` chain via `next`), each map's `ResTypeEntry` list and its `ResRefEntry` list (offsets count from map+28) and returns
`LoadPreloadResource(ref, map)` — which, despite the name, serves every resource: it returns `ref->handle`, first reading the
resource if needed (reopen the file if closed, seek to `header.dataOffset` + the 24-bit offset, 4-byte length, `NewHandle`,
read, `HSetRBit`, `HPurge` / `MaybeMoveHHi` + `HLock` per `ResAttributes`: 0x20 purgeable, 0x10 locked, 0x04 preload, ...).
`void LoadResource(Handle)` re-reads a purged resource into its own handle (`ReallocHandle`). Both pass only the low 16 bits
of the length to `read()`, which sign-extends it (0x310C0), so resources must stay under 32 KB: a low word ≥ 0x8000 reads to
the end of the file and overruns the handle (the largest is 15,451 bytes).
`ResRefEntry *FindResRefByHandle(Handle, ResMap **mapOut)`, `void ReleaseResourceRef(ResRefEntry *)`,
`void ReopenResFile(ResMap *)` (disk prompt for A/B, new GEMDOS handle in `fileRef`) and `void MaybeMoveHHi(Handle)` complete it.
`short OpenResFile(short fileIndex)` (0 APIRATES.REZ, 1 BPIRATES.REZ; the first call also runs the copy protection, see
`disk_protection.md`) reads the 16-byte `ResHeader` and the map (`NewPtr(mapLength)`, low 16 bits of the length, sign-extended by `read()`), fills its
header copy / `fileRef` / `fileIndex`, pushes it on `gResFileList` and loads every `resPreload` resource — for file 0 it starts
sound effect 4 (a 0.6 s tone) once if nothing is playing, reusing `fileIndex` as the flag. Returns 1, or 0 if `open` or `NewPtr`
fails; both callers ignore it. `void ReleaseResource(Handle)` disposes a resource's handle and clears its `ResRefEntry.handle`
so the next `GetResource` reads it again; non-resource handles are left alone.
`void PurgeResources(void)` empties (`EmptyHandle`) every loaded resource handle whose master pointer flags say unlocked
(0x80 clear) and purgeable (0x40 set) — the Memory Manager handle flags that `HLock`/`HPurge` set, not `ResAttributes`.
`void CloseResFiles(void)` → `void CloseResFileHandles(void)`: only when playing from floppies (`gDriveMode` 0x37816 < 2;
0 one floppy drive, 1 two, 2 hard disk) it closes every open resource file and sets `fileRef = -1`, so `ReopenResFile`
reopens it — with a disk prompt — when a resource is next loaded. On a hard disk the files stay open.
`void DetectDriveMode(void)` (0x265E0) sets `gDriveMode` once at startup: `nflops = peekw(0x4A6)` (TOS `_nflops`) and
`drive = Dgetdrv()` (GEMDOS 0x19); drive > 1 → 2 (hard disk), else nflops == 2 → 1 (two floppy drives), else it stays at its
initial 0 (one floppy drive). Ghidra assumes `trap #1` leaves D0 = 25 (the function number) and so decompiles it as an
unconditional `gDriveMode = 2`; the listing and the comments give the real logic. `short IsFloppyMode(void)` returns 1 when
`gDriveMode` < 2. `LoadFileSelector`/`SaveFileSelector` do `if (Dgetdrv() != gDriveMode) Dsetdrv(gDriveMode)` in floppy mode,
so `gDriveMode` doubles as the save-disk drive (A: with one floppy drive, B: with two); the same trap artifact makes that
decompile as `gDriveMode != 0x19` (comments at 0x25A54 / 0x25D1E).

### Engine block structs (ApplyMeleeBlock.java)

- `EngineBlock` (0xA0): generic view of any engine block. Only the shared tail that `InitBattleStruct` fills is named:
  +0x80 `mainOfs`, +0x84 `spriteFrameOfs`, +0x86 `moveHistoryOfs`, +0x8A `resultOfs`, +0x90 `citiesOfs`,
  +0x92 `skill`, +0x94 `partyOfs`, +0x96 `hiddenSitesOfs`. The `...Ofs` fields are offsets from the engine base A5 = 0x37D1C.
- `MeleeBlock` (0xA0): the sword-fight block (land_and_melee.md A.1) with all known fields plus the tail and
  +0x9C `moveTableOfs` (0x235C → gFencingMoves). All fields are words.
- `void InitBattleStruct(EngineBlock *block, long specialSkill, long level)` 0x17AAC. `block == NULL` only resets input and the mouse.
- `void MeleeStep(MeleeBlock *block)` 0x2BC96. MeleeSetup's local at fp−0xA0 is typed `MeleeBlock block`.
- The bsr helpers `MeleeInitPositions`, `MaybeMeleeShiftToPlayer`, `MaybeMeleeShiftToEnemy` and `MeleePlayPendingSound` take
  `MeleeBlock *block` in A3 (custom storage). The first three also take the soft stack `ushort *exprSp @A4` (see
  "Decompile clean-up, round 2").

### Buttons and small helpers (ApplyButtonsMisc.java)

- `Button` (0x20): +0 `Rect rect`, +8 `id` (returned by the button-list hit test 0x27B50), +0xA `flags` (1 default =
  double frame, 2 dimmed, 4 hidden), +0xC `char title[20]`. Button lists are arrays of these (pointer 0x37E70, count 0x37B74).
  `gSingleButton` 0x37E50 is the record of the one-button dialog.
- `short GetNextEventHotkeys(short mask, EventRecord *ev)` 0x275B4. It returns GetNextEvent's result.
- `void LoadResourceNoPurge(ResType type, short id)` 0x27718, `void ReleaseResourceById(ResType type, short id)` 0x2775C.
- `void FrameRoundRect(Rect *r)` 0x27792, `void ShowSingleButton(Rect *r, short titleCStr)` 0x2783A.
- `void DrawButton(Button *b)`, `short ButtonHit(Button *b, Point pt)`, `short TrackButton(Button *b, Point pt)`.
- `short PtInRect(Point pt, Rect *r)` 0x280D8 returns 1 if pt lies in r (all four edges inclusive).
  `short PtInSingleButton(Point pt)` 0x27894 = `PtInRect(pt, &gSingleButton.rect)`;
  `short TrackSingleButton(Point pt)` 0x278AE = `TrackButton(&gSingleButton, pt)` (1 if released inside). (ApplySingleButton.java)

### gVoyageState, SailVoyage and MapVoyageEngine (ApplyVoyageState.java, ApplyMapVoyage.java)

- `VoyageState gVoyageState` 0x3D5B2 (0xA0 bytes, all words) is the map-sailing engine block. SailVoyage sets it up,
  MapVoyageEngine runs on it, and it is saved as block 11. Named fields: +0x02/+0x04 `fineX`/`fineY` (map x*256+0x80,
  y*128+0x40; both 0 → new voyage), +0x06 `heading`, +0x08 `townAlert` (formerly `timeAtSea`), +0x0A `onLand` (formerly `exitCode`), +0x0C `maxShipType`,
  +0x10 `windDir`, +0x16 `foodDays`, +0x18 `windStrength`, +0x1A/+0x1C `mapX`/`mapY`, +0x24 `initState` (0 new,
  1 resumed, 2 running), +0x28 `frames`, +0x2C `townCount`, +0x2E `cityOfs`, +0x30/+0x32 `viewX`/`viewY` (fine/8
  units), +0x4E `encounterParty` (gOtherParties index + 1), +0x52 `tileMapOfs`, +0x9E `mainOfs2`, plus the shared
  engine tail +0x80..+0x96.
- Fields named since then are in the sections below: nearestTownDist, unused64/66, arrivedByShip, noiseLevel, storms,
  speed and so on.
- `void SailVoyage(void)` 0x1C91C is the voyage loop. It calls `InitBattleStruct(&gVoyageState, 2, 0)` (2 = navigation),
  sets up a new or resumed voyage, loads 'MSpr' 37–40, 43, 46 and 47, runs `MapVoyageEngine(&gVoyageState)` and copies
  onLand, cityOfs and townAlert back. It then calls `AdvanceDays(frames / 64 + 1)` and repeats until
  `VoyageEvent(gEngineResult)` returns non-zero.
- `void MapVoyageEngine(VoyageState *block)` 0x2ADBC: block at fp@8 → A3, A5 = 0x37D1C, A4 = soft stack at fp−4;
  leaves through MapVoyageEngineExit. Its bsr helpers `MapEngineInitPosition`, `MapEngineNearestTown`,
  `MapToScreenCoords`, `MapFindPartyAtPosition` and `MapPlaceOtherParties` take `VoyageState *block` in A3; they also
  take the soft stack `ushort *exprSp @A4` and / or the engine base `byte *a5Base @A5` as register parameters (see
  "Decompile clean-up, round 2", ApplyEngineA5Context.java).
- `short VoyageEvent(VoyageEventCode event)` 0x1C732 (ApplyVoyageEvent.java) handles the engine's exit code in
  gEngineResult. The enum `VoyageEventCode` (word) has six values:
  0 `VOYAGE_MENU` (TravelMenu), 1 `VOYAGE_SAIL_HO` (SeaEncounter → StartSeaBattle, or gTownAlert +16 if avoided),
  2 `VOYAGE_FOOD` (capped at 20 days; at 0: CStr 307, food = 5 tons, a third of the crew leaves; otherwise CStr 161),
  3 `VOYAGE_REEF` (CStr 308, flagship removed, crew capped at sum((type & 15) + 2) × 32), 4 `VOYAGE_END`
  (gPartyLocation |= 2, returns 1 and ends SailVoyage's loop), 5 `VOYAGE_NONE`. All other events return 0.

### Sea encounters and gReputation (ApplySeaEncounter.java)

- `short SeaEncounter(short *level)` 0x1D93A runs the "Sail ho!" dialogs (CStr 154/155 sighting, 156 ship type,
  157 captain, 158 action menu). It sets gEncounterShip, gEncounterCaptain and the encounter nation (gCityNation),
  and writes the enemy captain's level (0–2; 1 for the mission target) to `*level`. Returns 1 to fight, 0 otherwise.
- `short StartSeaBattle(SeaBattleBlock *battle, short fort, short level)` 0x1F23E: with more than one ship the player picks
  the flagship (CStr 159). It then sets wind strength = rnd(3) and returns `SeaBattle(block, fort, wind, level)`.
  A NULL `block` uses a local 0xA0 block. `fort` is 0 at sea (boarding possible) and 1 against a fort (the town attack
  at 0x11146). VoyageEvent calls `StartSeaBattle(NULL, 0, level)`.
- `signed char gReputation[5]` 0x3E4B2: signed standing with 0 Spain, 1 England, 2 France, 3 Holland, 4 pirates,
  indexed by nation; copied as 5 bytes with the player state.
- `short SeaBattle(SeaBattleBlock *battle, short fort, short wind, short level)` 0x1E424 (ApplySeaBattle.java). It sets up
  open sea (fort 0) or the coast (fort 1, SetupCoastalBattle), then calls `InitBattleStruct(block, 3, level)`
  (3 = gunnery). It sets block +0x10 wind direction, +0x1A wind strength, +0x44 fort, +0x46 town, +0x98 enemy ship and
  +0x9C table 0xF8D2, then runs SeaBattleStep until SeaBattleStatusMessage reports an outcome:
  - 5 close contact (boarding at sea)
  - 6 out of range
  - 8 sunset / ran aground
  - 9 enemy strikes its colours (capture at sea)
  - −1 own flagship sunk
  - −2 enemy sunk

  It returns 1 after outcome 5 or 9, else 0.

### Sprites (ApplySprites.java)

- `Sprite` (0x4E bytes): +0x00 `SpriteFlags flags` (1 `SPR_LOADED`, 2 `SPR_VISIBLE`, 4 `SPR_DRAWN`, 8 `SPR_DIRTY`,
  0x10 `SPR_XOR`, 0x20 `SPR_FRAME`), +0x02 `BitMap image`, +0x10 `BitMap mask`, +0x1E `BitMap save`,
  +0x2C `Handle res`, +0x30 `Rect dest` (clipped), +0x38 `Rect dirty`, +0x40 `Point hotspot`,
  +0x44 `Rect drawRect` (unclipped), +0x4C `char tint` / +0x4D `char tintTo` (RecolorRect).
- 'MSpr' resources are a 14-byte BitMap header followed by the 4-plane image and then the 1-plane mask. The header
  bounds' top-left becomes the hotspot.
- `Sprite gSprites[16]` 0x3DFAE: slots 0–7 (0x48-byte save buffer) are the attachments (flag, weapon, wake) of the
  actor in slot i + 8, and slot 7 doubles as the wind indicator. Slots 8–15 (0x200-byte buffer) are the 8 actors.
  DrawSprites draws from slot 15 down to slot 0.
- Actor inputs, all indexed 0–7 and read by AnimateSprites each frame:
  - `uchar gSpriteFrame[8]` 0x3E48E: MSpr id (0xFF = none)
  - `short gSpriteX[8]` 0x3D776 / `short gSpriteY[8]` 0x3D786: position, drawn at x − 24, y − 50; 0 hides the actor
  - `uchar gSpriteAttr[8]` 0x3A48E: bits 1 XOR, 8 frame, 0x30 attachment kind, 0x40/0x80 tint; cleared after use
  - `short gSpriteLoadedFrame[8]` 0x3D592: the id currently loaded
- Other globals:
  - `BitMap **gSpriteOffscreen` 0x3D772: 320×200 composing bitmap
  - `short gSpritesAllocated` 0x37612
  - `Rect gSpriteClip` 0x3760A
  - `short gSceneMode` 0x37614: 0 sea battle, 1 melee, 3 map / default, 4 sun sight; selects the tint colours
  - `short gSpriteFullCopy` 0x3D5A2
  - `uchar gSteerDir` 0x3D5B0: 1 left, 2 right, 4 up, 8 down
  - `uchar gMouseHeading` 0x3D652
  - `Point gAttachOffsets[16]` 0x37616 and `Point gWindIndicatorPos[16]` 0x37656
- Water glitter: `uchar gSparklesOn` 0x37696, `Sparkle gSparkles[12]` 0x37D9E (`{h, v, phase}`),
  `short gSparkleRows` 0x37DE6, `short gSparkleCount` 0x37DE8.
- Signatures:
  - `void CopyBitsClipped(BitMap *src, BitMap *dst, Rect *srcRect, Rect *dstRect, short mode, long maskRgn)`:
    mode and maskRgn are ignored
  - `void DrawSpriteMasked(BitMap *image, BitMap *mask, BitMap *dst, Point *where, short xorMode)`
  - `void InitSprites / CopyScreenToOffscreen / EraseSprites / DrawSprites / AnimateSprites / ResetSprites / ShutdownSprites (void)`
  - `short SpriteSetImage(Sprite *s, short id)`, `void SpriteRelease(Sprite *s)`, `void SpriteSetPosition(Sprite *s, short h, short v)`
  - `void SetSceneMode(short)`, `short GetSceneMode(void)`
  - `void SetSpriteClipRect(short left, short top, short right, short bottom)`
  - `void SpriteUpdateAttachment(Sprite *owner, short kind)`, `void DrawWindIndicator(short dir)`
  - `void FixupMSprBaseAddr(BitMap **h)`, `void DisposeBitmap(BitMap **h)`
  - `void InitSeaSparkles(short rows)`, `void StopSeaSparkles(void)`, `void PlaceSparkle(Sparkle *sp)`, `void DrawSeaSparkles(void)`

### SeaBattleBlock (ApplySeaBattleBlock.java)

- `SeaBattleBlock` (0xA0 bytes, all words) is the sea-battle engine block: SeaBattle sets it up and SeaBattleStep
  runs on it (block in A3). World units: the screen shows x >> 5 and y >> 6.
  - Player ship: +0x02/+0x04 `playerX`/`playerY`, +0x06 `playerHeading`, +0x08 `playerGuns`, +0x0A `playerCrew`,
    +0x0C `playerType`, +0x0E `playerQuality` (morale / 2 + 4; reload = 0x90 − 8 × quality), +0x12 `playerDamage`,
    +0x14 `playerSails` (+1 full, −1 battle), +0x16 `sailChange` (1..64), +0x18 `playerTurnRate`.
  - Player broadside: +0x2A `playerShotTimer` (−48 when fired), +0x2C/+0x2E position, +0x34 direction,
    +0x36 range (19999), +0x3C `playerReload`, +0x54 `playerShotHit`.
  - Battle: +0x10 `windDir`, +0x1A `windStrength`, +0x20/+0x22 `dx`/`dy` (scratch), +0x24 `bearing` (player → enemy),
    +0x26 `speed`, +0x28 `frames`, +0x30/+0x32 `viewX`/`viewY`, +0x38 `range` (start 2000 + rnd, 4000 against a fort),
    +0x3A `event` (2 guns ready, 5 contact, 6 out of range, 7 panel, 8 sunset, 9 enemy strikes, 10/11 sails changing /
    set, 12 enemy sails), +0x3E `idleFrames` (> 1500 → sunset), +0x40/+0x42 `crewElsewhere`/`gunsElsewhere`,
    +0x44 `fort`, +0x46 `cityOfs`, +0x48 `aiStance` (Main+0x80[s]), +0x4A `tileMapOfs`, +0x58 `queuedSound`.
  - Enemy ship: +0x5E `enemyTurnRate`, +0x60/+0x62 `enemyX`/`enemyY`, +0x64 `enemyHeading`,
    +0x66 `enemyTargetHeading`, +0x72 `enemyDamage`, +0x74 `enemyGuns`, +0x76 `enemyCrew`, +0x78 `enemyType`,
    +0x7A `enemyReload`, +0x7C `enemyQuality`, +0x7E `enemySails`.
  - Enemy broadside: +0x68 `enemyShotTimer`, +0x6A/+0x6C position, +0x6E direction, +0x70 range, +0x56 `enemyShotHit`.
  - Shared engine tail +0x80..+0x96 (+0x92 `skill` = battle difficulty D), +0x98 `enemyShipOfs` (gEncounterShip),
    +0x9C `panelOfs` (0xF8D2).
- Signatures:
  - `short SeaBattle(SeaBattleBlock *block, short fort, short wind, short level)`
  - `short StartSeaBattle(SeaBattleBlock *, short fort, short level)`
  - `void SeaBattleStep(SeaBattleBlock *block)`
  - `short Boarding(SeaBattleBlock *block)`
  - `short SeaBattleStatusMessage(short event, SeaBattleBlock *block, Point windPos, Point msgPos, Point textPos)`
- The bsr helpers `SeaBattlePlayPendingSound`, `SeaBattleRecenterOrEscape`, `SeaBattleDrawStatusNumbers` and
  `InitBattleShips` take `SeaBattleBlock *block` in A3. SetupCoastalBattle keeps `EngineBlock *`: it uses the block
  as scratch before InitBattleStruct clears it.
- `BitMap **NewBitmap(short width, short height)` 0x20BEE (ApplyNewBitmap.java) returns a handle whose data starts with
  a 14-byte BitMap header (baseAddr = data + 14, rowBytes = ((width + 15) & ~15) / 2, bounds 0,0,w,h), followed by the
  4-plane pixels. This is the same layout as an 'MSpr' resource.

### SetupCoastalBattle and LandBattleBlock (ApplyLandBattleBlock.java)

- `LandUnit` (16 bytes): +0 `x`, +2 `y`, +4 `men`, +6 `flags` (bits 0–2 type, 4–6 merge target, 7 visible), +8 `muskets`
  (1/16 factor), +0xA `morale`, +0xC/+0xE `targetX`/`targetY`. These are the units gLandUnits[1..7] at 0x3E52A + 16·i
  (land_and_melee.md B.2).
- `LandBattleBlock` (0xA0) holds the land-engine fields of land_and_melee.md B.2 and `LandUnit unit` at +0x68 (the work
  copy), plus the shared tail (+0x86 is `unitsOfs` here). The setup reuses a few fields, so those are named for both
  uses: `selectedUnit_crewLeft` (+0x04), `explosion_approachDx` / `fireButton_approachDy` (+0x34/+0x36) and
  `lastTileSel_mode` (+0x42). Setup-only fields: +0x06 `defendersLeft`, +0x08 `fortsLeft`, +0x20..+0x26
  `cx`/`cy`/`spread`/`tileBase`.
- `void SetupCoastalBattle(LandBattleBlock *block, short mode)` 0x1CC2A builds the coastal battlefield (B.1).
  mode 1 (the fort sea battle, called from SeaBattle with its SeaBattleBlock) stops after DrawScreenTiles.
  mode 0 (AttackTown) also places player units 1–3 and defenders 7..4.
- `short LandBattle(LandBattleBlock *block)` 0x152B4 (0 = failed), `void LandBattleStep(LandBattleBlock *)` 0x15CC8,
  `void PlaceRandomTerrainTile(LandBattleBlock *)` 0x1D240, `void GetUnitTileEffect(LandBattleBlock *)` 0x1D302.
- `short LandBattle(LandBattleBlock *block)` 0x152B4 draws the panel and loads 'MSpr' `gLandBattleSprites[6]` (0x37450:
  16, 26, 27, 46, 47, 36) and 29–34. It then runs LandBattleStep and handles gEngineResult:
  - 1 / 4 redraw the player / enemy morale (CSt#25[morale / 16])
  - 5 redraws the terrain (CSt#141)
  - 2 victory returns 1; 3 defeat returns 0 (CStr 317 unless the crew is gone)

  In both cases gTownAlert grows by frames / 99.
- `void LandBattleStep(LandBattleBlock *block)` 0x15CC8 runs frames (VBL + 15) until `block->event` is set:
  - Every 16 frames it totals the units: no defenders → 2 victory; player men < 2 → 3 defeat. Every 64 frames
    `aggressive` is updated, and 1000 frames without a shot → 3 defeat.
  - The fire button cycles the selected unit.
  - Each unit moves (joystick for the selected unit, otherwise towards its target), gets its terrain effect (+0x06)
    and speed (+0x08), and fires at the nearest enemy within 128.
  - The AI attacks, holds or falls back to the garrison.
  - On 2 / 3 it writes `gParty.crew` and the town's `soldiers10` back.

  Engine meanings of the shared fields: +0x06 `tileEffect_defendersLeft`, +0x08 `speed_fortsLeft`, +0x2C
  `queuedSound`, +0x60..+0x66 `visPlayers_x` / `enemies_y` / `playerMen_firepower` / `strength` (totals every
  16 frames, then attacker / target values).
- `LandBattleInitSelection`, `UpdateLandBattlePanel` take `LandBattleBlock *`.
  `DrawLandBattlePanel(short *musketsX)` takes `&block->musketsXP`.
- `void LandBattleInitSelection(LandBattleBlock *block)` 0x16AA0 runs on LandBattleStep's first frame. It selects player
  unit 1 and enemy unit 4 (`targetUnit`) and takes unit 4's position (gLandUnits[4], 0x3E56A) as `garrisonX/Y`.
- `void UpdateLandBattlePanel(LandBattleBlock *block)` 0x168EA runs every frame. It draws men and muskets
  (men × muskets / 16) of the selected unit (x 8 / musketsXP, y 176) and of `targetUnit` (x 168 / musketsXE), and keeps
  the panel morale and terrain-effect fields current. It sets event 4 when the enemy morale changes its /16 step and
  event 5 when the tile char under either unit changes. +0x06 temporarily holds the tile char.
- `void DrawLandBattlePanel(short *musketsX)` 0x1564C draws the panel (0,155)–(319,199) with a window frame and the
  CSt#141 labels:
  - y 168: "Pirate party" at x 72, "Defenders" at x 168
  - y 176: "   men,    muskets" at x 8 and x 168
  - y 184: "Morale:" with CSt#25[4] "Strong" for both sides
  - y 192: "Terrain:"

  It stores the musket-number x positions: `musketsX[0]` = width of "   men, " + 8 for the player, and
  `musketsX[1]` = `musketsX[0]` + 160 for the defenders. LandBattle passes `&block->musketsXP`.

### SackTown and TradeScreen (ApplySackTown.java)

- `void SackTown(void)` 0x15830 runs after a won town assault (game_rules.md 3.7). Its locals
  `ushort loot[5]` (fp−40: gold10, food, goods, cargo2, cannon) and `short prices[5]` (fp−30, all 0) go to
  `TradeScreen(3, loot, prices)`. Ghidra had split them into separate locals. The function comment lists the whole
  sequence: prosperity −20 twice, hidden gold message, loot formula, treasure fleet / silver train bonus,
  reputation / fame / attitude changes, and the optional new governor nation.
- `void TradeScreen(short mode, ushort *amounts, short *prices)` 0x2214E takes 5 amounts and 5 prices. Modes seen
  at the call sites: −1, 0, 1, 2, and 3 for a sacked town.
- `void TradeScreen(TradeMode mode, ushort *amounts, short *prices)` 0x2214E (ApplyTradeScreen.java). It draws a framed
  window (4,0)–(315,86): 107 high in party mode, 80 when there is no free-gold line. It then draws in a private copy
  of gThePort (local `GrafPort port`, origin at the inner corner) and runs `DrawTradeScreen(mode, amounts, prices)`
  0x22312 and `TradeLoop(amounts, prices)` 0x22964.
  - amounts / prices: 5 entries (gold10, food, goods, cargo2, cannon).
  - `TradeMode` enum: −1 `TRADE_PARTY` (DivideParty), 0 `TRADE_MERCHANT` (VisitMerchant), 1 `TRADE_OVERBOARD`
    (CheckCrewAndHold, RejoinParty), 2 `TRADE_LEAVE` (CaptureShip, RejoinParty), 3 `TRADE_PLUNDER` (SackTown).
  - Globals: `uchar gTradePartyMode` 0x3A48C (mode == −1) and `uchar gTradeNoFreeGold` 0x37E3E. The latter is 0 when
    free gold (prices[0] == 0, amounts[0] != 0) is paid out at once: "N gold pieces plundered!". The intended cap at 65535 never works: gold10 + amount is added with a 16-bit `add.w` and only then zero-extended, so the sum wraps (BUG, 0x2247A; see the UI section below).
- Trade rows (ApplyTradeLoop.java): index 0 gold10, 1 food tons (crew in party mode), 2 goods, 3 cargo2, 4 cannon
  pairs (shown ×2), 5 food (party mode only). `amounts[]` is the other side, `prices[]` the unit price.
  Party mode also uses amounts[6] (the other party's free hold) and returns the player's free hold in prices[6].
- `void TradeLoop(ushort *amounts, short *prices)` 0x22964: locals `ushort have[6]`, `otherGold` and
  `holdFree` (= fleetPoints × 10 − goods − cargo2 − cannon / 2 − food).
  - Mouse on a row's arrows (TradeHitTest): the left arrow takes a unit (needs price ≤ gold10, stock and hold space;
    party food not below its start); the right arrow gives one back (needs the other side's gold; in party mode the
    other party's hold).
  - Holding repeats, with the delay falling from 20 VBLs; a single click moves the maximum.
  - The single button ends it: food / goods / cargo2 / cannon are stored, capped at 255, and amounts[0] = the
    other side's gold.
- `void DrawTradeScreen(TradeMode mode, ushort *amounts, short *prices)` 0x22312 draws the screen:
  - column titles `gPlayerName` / CSt#29[mode], and the "Price" column when prices[0] != 0
  - the free-gold line ("N gold pieces plundered!"; gold added, amounts[0] = 0)
  - CSt#18 rows, "Space in hold:", the arrows and the single button (CStr 67)
- Helpers:
  - `short TradeHitTest(short *row, short *dir)` 0x23054 (dir −1 take / +1 give)
  - `void DrawTradeGold(ushort playerGold, ushort otherGold)` 0x2310A
  - `void DrawTradeRowValues(short line, short have, short other, short *prices)` 0x23194
  - `void DrawTradeAllValues(ushort *have, ushort *amounts, short *prices, short holdFree)` 0x23284
  - `void DrawTradeRowLabel(short line, char *label, short priceColumn, short units)` 0x22898
  - `void DrawTradeArrows(short line, short arrow, short lastLine)` 0x2227C
- Globals: `EventRecord gEvent` 0x3E496 (the shared event record of the menu / trade loops), `Handle gCargo2Name`
  0x3A47E (CStr 75 Hides / 76 Tobacco / 77 Sugar by era), `gPlayerName` 0x3E4FA.
- `short TradeHitTest(short *row, short *dir)` 0x23054 tests the arrow column x 138..151 for rows 1..4 (same line
  layout as DrawTradeRowValues). In party mode row is +1 (2 goods .. 5 food), so the crew row can't be traded there.
  `*dir` = −1 for the left 8 pixels (take), +1 for the right (give). Returns *dir, or 0 when nothing is hit.
- `void DrawTradeAllValues(ushort *have, ushort *amounts, short *prices, short holdFree)` 0x23284 redraws rows 1..4
  (party mode 1..5); cannon pairs are doubled for the display and halved again. Party mode adds line 5 (food in days,
  food × 256 / crew, for both parties) and the other party's free hold amounts[6]. holdFree goes on the
  "Space in hold:" line.
- `DrawTradeRowValues(line, have, other, prices)` draws one row's numbers on y = (line + 2) × 8 + 9: have at x 62 and
  other at x 156. When prices != NULL and prices[0] != 0 it also draws prices[line + 1] × 10 (gold10 → gold) at x 222.
  The price index is only right without the free-gold line, but the two never appear together.
- `DrawTradeRowLabel(line, label, priceColumn, units)` draws the row name at x 6, y = line × 8 + 9. With `units` it
  adds CSt#18[9] "tons" after both columns (x 96, 190); DrawTradeScreen passes 0 for cannon and for the party-mode men
  row. With `priceColumn` it adds CSt#18[8] "pieces" at x 256.
- `DrawTradeGold(ushort playerGold, ushort otherGold)` 0x2310A draws both gold amounts as 6 characters
  (FormatUnsigned6 appends a fixed "0", so gold10 shows as gold): player at x 46, other at x 140, y 25
  (17 without the free-gold line).
- `DrawTradeArrows(line, arrow, lastLine)` 0x2227C draws a row's arrow box in colour 1 at x 137:
  `gTradeArrowGlyphs` 0x376BE (font chars 0xFC 0xFD, boxed left / right arrow; arrow is always 0). With lastLine it also
  draws the box's bottom edge `gTradeArrowEdge` 0x376C0 (chars 0xFE 0xFF) on the next line.
- `void FormatUnsigned6(ushort value, char *buf)` 0x233EE writes exactly 6 characters with no terminator. buf[5] is
  always "0", so a gold10 value reads as gold. The digits go right-aligned into buf[0..4] and the rest is 0xCA
  (blank glyph).
- `void FormatSigned4(short value, char *buf)` 0x2344A writes exactly 4 characters with no terminator: right-aligned
  digits, "-" before negatives, 0xCA in front. Clamps to 9999 / −999. Both are used only by the trade-screen
  drawing helpers, together with DrawText(gThePort, buf, n).

### RunAnimScript (ApplyAnimScript.java)

`void RunAnimScript(AnimGroup *group)` 0x2354E runs one animation step: it interprets `group->script` until one frame is
drawn. Character classes come from `_ctype` (0x37C36, indexed +1: 1 upper, 2 lower, 8 digit).

| Script | Meaning |
|---|---|
| digits N | repeat count for the next command: `repeat[level] = N − 1` (a frame shows N steps, a group runs N times) |
| letter | draw frame `(c & 0x1F) − 1` ('a'/'A' = frame 0) with DrawAnimFrame; ends the step |
| `(` alt `\|` alt `)` | pick one alternative at random; weight 1 each, or N with `:N` inside it; `pos[level]` = the `(`, level + 1 |
| `\|` or `)` | end of the chosen alternative: level − 1; while `repeat[level]` the group is chosen again, else continue after the matching `)` (`short SkipAnimParens(char *script, short pos)` 0x239EA) |
| `:N` | weight; skipped when executed |
| `>` `<` | scrollH − 1 / + 1 (wrapping in the box width) |
| `_` `^` | scrollV − 1 / + 1 (wrapping in the box height) |
| NUL | restart at 0, level 0 |
| other | ignored |

Dispatch tables of `AnimCmd {short ch; void *handler}`: `gAnimCmdTable[10]` 0x31F38 (last entry = default), and for `(`
`gAnimWeightTable[4]` 0x31F08 (sum the weights) and `gAnimPickTable[4]` 0x31F20 (walk to the pick). Ghidra cannot follow
the `jmp`, so the handlers are labelled `AnimCmd_End/Open/Close/Weight/ScrollLeft/ScrollRight/ScrollUp/ScrollDown` with
pre-comments.

### AlertBox and the button list (ApplyAlertBox.java)

- `short AlertBox(short h, short v, char *text, char *button0, char *button1)` 0x262CE is a modal box at (h, v),
  max(text width, 160) + 20 wide and lines × 8 + 38 high; the screen under it is saved in the sprite offscreen bitmap.
  Its local `Button buttons[2]`:
  - [0] id 0, bottom left, title button0; hidden when button0 is NULL
  - [1] id 1, bottom right, title button1; the default

  It waits for a button (a click outside the box beeps) or Return (= 1) and returns the button id. Animations are
  paused, the arrow cursor is shown, and the caller's button list is saved and restored. Callers: "Try again"/"Cancel",
  "Yes"/"No", "Continue", "Quit".
- Button list:
  - `Button *gButtonList` 0x37E70, `short gButtonCount` 0x37B74
  - `short GetButtonList(Button **list)`, `void SetButtonList(Button *list, short count)`, `void ClearButtonList(void)`,
    `void DrawButtonList(void)`
  - `short FindAndTrackButton(Point pt)`: id of the button released on, or −1
- `void LocalToGlobal(Point *pt)` 0x2812C / `void GlobalToLocal(Point *pt)` 0x2814E add / subtract gOriginH/V.
- `void DrawAnimFrame(AnimGroup *group, short frame)` 0x23898 draws `gAnimFrames[group->firstFrame + frame]` ('a' = 0;
  not range-checked) into gThePort at the group's box (x + gScenePosH, y + gScenePosV). Unscrolled it is one CopyBits.
  Scrolled by (scrollH, scrollV), the frame is shown rotated with wrap-around in four CopyBits calls:
  - source (scrollH, scrollV)…(width, height) → the box's top-left
  - source x 0…scrollH → the right strip
  - source y 0…scrollV → the bottom strip
  - source (0,0), scrollH × scrollV → the bottom-right corner
- `LoadAnimPicture` (0x23A26) details:
  - It sets the 16 hardware colours from `hdr.palette` with XBIOS 7 `Setcolor(i, palette[i] & 0x777)` (the loop at
    0x23AE4; a Setcolor call through the XBIOS stubs, see below). Then it applies the PalC variants. The `auStackY`
    arrays in its decompile are a separate Ghidra artefact (they did not change with the stubs).
  - `hdr.field_2a` goes to `ushort gAnimHeaderField2a` 0x3A6A4, which is never read.
  - Any failure (no resource, LZW error, a decode or group failing) returns early and leaves the globals half set.
- `short ParseAnimGroupHeader(uchar *src, AnimGroup *group, ushort *frameOffsets)` 0x23E3E details:
  - `repeat[0] = 1` (with pos[0] = 0) makes the first RunAnimScript step run position 0 instead of 1.
  - The script is the Pascal string at src + 12. Its length is not checked against the 252-byte `script` buffer: it
    copies len + 1 bytes when len is even and writes the NUL at script[len], so len 254 / 255 spills up to 4 bytes into
    the next group's x / y (0x23ECC–0x23EFE).
  - The frame offset words start after the string, padded to an even address (src + 13 + len, + 1 when len is even).
  - Returns frameCount; 0 makes LoadAnimPicture stop.
- `void InitAnimBuffer(void)` 0x23F28 resets the picture buffer. On the first call (`short gAnimBufAllocated` 0x376C6
  == 0) it allocates the 24,400-byte buffer with NewPtr; the result is not checked. Every call sets gAnimBufFree = 0x5F50
  and gAnimBufNext = gAnimBufBase, which frees every earlier AllocAnimBuffer / AllocBitmap block. Callers: InitSystem
  (start-up) and LoadAnimPicture (before each picture).
- `Ptr AllocAnimBuffer(Size size)` 0x23F68 is a bump allocator with no overflow check. `gAnimBufFree` is only ever
  written, never read, so blocks beyond the 24,400 bytes overrun the NewPtr block. Nothing is freed individually.
  Only caller: AllocBitmap.
- `BitMap *AllocBitmap(short width, short height)` 0x23F96 allocates header + pixels and fills the header. Its NULL check
  can only trigger on the first block if InitAnimBuffer's NewPtr failed. The size is cut to a signed word (`muls.w` +
  `ext.l`, 0x23FB0), so a bitmap over 32,767 bytes would get a negative size. Only caller: DecodePackBitsPlanarBitmap.
- `DecodePackBitsPlanarBitmap` 0x23CCA details:
  - The window is refilled when fewer than planeBytes + ceil(planeBytes / 128) bytes (the worst-case packed row) remain.
  - Its `planeRows[4][40]` buffer limits pictures to 320 pixels wide, unchecked.
  - It returns NULL only after a failed NewPtr (a full picture buffer is not detected) or on a corrupt row. A corrupt
    picture's block stays allocated until the next InitAnimBuffer.
  - Callers: LoadAnimPicture only.
- `LZW_Decompress` 0x303A0 details (analysis/tools/mpslzw.py is a direct port):
  - The low byte of the first big-endian word (src[1]) is the maximum code width (11); its high byte (src[0]) is
    already the first 8 code bits.
  - No clear code: past the maximum width the dictionary resets to the 256 literals. An odd final byte gives 8 more bits.
  - The first code after a start adds an entry with the uninitialised previous code (−4(A6), 0x30438) as prefix; after
    a restart it is the previous round's last code.
  - The output is unbounded, and the maximum code width is not checked against the 2048-entry tables: over 11, prefix
    (0x3835A) writes into suffix and suffix past 0x39B5A (the MWC console-read buffer).
  - Returns 0 when the input runs out, −1 on a code above nextCode. Callers: LoadAnimPicture and ShowTitlePicture.
- `UnpackBitsRow` 0x2431C: only caller DecodePackBitsPlanarBitmap (once per plane row).

### ShowTitlePicture (ApplyTitlePicture.java)

- `void ShowTitlePicture(void)` 0x1D630, called by InitSystem at start-up. It reads XPIRATES.REZ: a long offset
  (0x4824), then 30,372 bytes of LZW data, which decode to 38,836 bytes in a 39,000-byte NewPtr block:
  - `short palette[16]`, set with XBIOS 6 Setpalette
  - the picture's BitMap header (0,0..319,199, rowBytes 160) and pixels, copied to the sprite offscreen bitmap
  - an overlay BitMap header (144,123..319,199, rowBytes 88) and its rows, copied right-aligned into the picture

  Sequence: tune 12 (`PlaySelectedSound(TUNE_GROUP_TITLE, 0)`), palette, DissolveCopy of the picture to the screen, 45 ticks, VerifyLoaderVectors_A, overlay,
  then `gTitleVersion` 0x375CA ("732.02" in the small-digit glyphs 0xB0–0xB5) at (290, 197) in colour 7, then a
  DissolveCopy of the overlay rect.
- **Not a bug (corrected):** the decompile shows the overlay loop counting with `overlay.bounds.top` itself, but the
  assembly counts in D7 (0x1D838 / 0x1D852) and never writes the field. The final DissolveCopy gets 144,123..319,199
  and the overlay and "732.02" are shown (verified in Hatari). Comments at 0x1D838 and 0x1D8E4, `FixTitleOverlayRow.java`.
- `void DissolveCopy(Ptr src, Ptr dst, Rect *area)` 0x2FB0E copies a rect between screen-layout buffers pixel by pixel
  in LFSR order. `void DrawCString(char *s)` 0x26FCE is now typed, which fixed 12 split call sites (e.g. gPlayerName).

### KeyMap and the steering keys (ApplyKeyMap.java)

- `KeyMap` (/MacTypes, typedef `ulong[4]`, 16 bytes) as on the Mac. `KeyMap gKeyMap` 0x381B6 is kept by the IKBD
  handler (IkbdSysHandler, installed by InstallKeyboardHandler): on make / break it sets / clears bit (k & 7) of byte
  k >> 3 for ST scan code k, the Mac bit order.
- `void GetKeys(KeyMap *keys)` 0x2F082 copies gKeyMap.
- `char IsKeyInMap(KeyMap *keys, short key)` 0x2F096 returns −1 if bit 7 − (key & 7) of byte key >> 3 is set. That is
  the mirrored bit, so callers flip the low 3 bits of a scan code first.
- `SteerKey gSteerKeys[13]` 0x37466 `{uchar scanCode, uchar steerDir, short dx, short dy}`: keypad 4 6 8 2 7 9 1 3 5,
  then the arrows 0x4B 0x4D 0x48 0x50. steerDir bits: 1 left, 2 right, 4 up, 8 down; keypad 5 = 0.
- `short ReadSteeringKeys(EventRecord *ev, Point *delta)` 0x1807E finds the first held table key, sets gSteerDir and
  *delta = (dx, dy) and returns 1 (0 if none). `uchar gFirePressed` 0x3A49E = 1 when that key has no direction
  (keypad 5), when `IsKeyInMap(keys, 0x6C)` is set, or with Shift (MOD_SHIFT). The 0x6C call is not flipped, so it
  actually tests scan code 0x6B, keypad 5 again (keypad 6 would be 0x6C).

### IKBD keyboard / mouse handlers (ApplyKeyboardHandler.java)

- `KBDVECS` (36 bytes, TOS Kbdvbase()): midivec … mousevec (+16) … ikbdsys (+32).
- `void InstallKeyboardHandler(KBDVECS *kv /A0/)` 0x2F222 does the following (its decompile fails in Ghidra:
  "memory range beyond end of address space"):
  - saves kv->ikbdsys in `gOldIkbdSys` 0x381C8 and installs IkbdSysHandler
  - clears gModifiers, gKeyMap and `gIkbdSkip` 0x381CC
  - stores the TOS key tables from XBIOS 16 Keytbl(−1,−1,−1) in `gKeytblNormal/Shift/Caps` 0x381CE/0x381D2/0x381D6

  `void RemoveKeyboardHandler(KBDVECS *kv /A0/)` 0x2F278 restores the old vector.
- `void IkbdSysHandler(void)` 0x2F0B4 (was IkbdSysHandler) calls the old TOS handler and uses the byte it leaves in D0
  (undocumented TOS behaviour).
  - IKBD packet bytes are skipped: `gIkbdPacketLen` 0x363CA gives the sizes for headers 0xF6..0xFF (8 6 3 3 3 3 7 3 2 2).
  - Control 0x1D / Alt 0x38 toggle their gModifiers bits on make and break, Caps Lock 0x3A on make.
  - Left/Right Shift toggle 0x4000/0x8000 and keep 0x0200 set while either is down.
  - Insert 0x52 / ClrHome 0x47 feed `gFakeButtonPackets` 0x363D4 to HandleMousePacket: the left / right mouse button.
  - Any other key sets / clears its gKeyMap bit and posts keyDown 3 / keyUp 4 with scan << 8 | ascii. The ascii is the
    TOS handler's code from D0's upper word, or, when 0 or Control is down, from the Shift / Caps / normal key table.
- `void HandleMousePacket(uchar *packet /A0/)` 0x2F786 (was HandleMousePacket; kv->mousevec, the old vector in `gOldMouseVec`
  0x381F8):
  - a relative packet adds to gMouseDX/DY
  - the left button posts mouseDown 1 / mouseUp 2 (MOD_BUTTON_DOWN)
  - the right button posts events 12 / 13, which is the event 12 TradeLoop accepts
- `InstallKeyboardHandler` now decompiles. The m68k model's `trap` pcode leaves D0 unchanged, so the decompiler
  folded `moveq #-1,d0 … trap #14 (Keytbl) … movea.l d0,a0` into reads at 0xFFFFFFFF and failed. Fix
  (ApplyXbiosStubs.java): an uninitialized block `XBIOS` at 0xF00000 (fake, not ST memory) holds a stub
  `KEYTAB *Keytbl(void)`, and the trap at 0x2F25A has a primary CALLOTHER_OVERRIDE_CALL reference to it. An override to
  an external function is ignored by the decompiler. The bogus READ reference to address 7 at 0x2F26E is removed.
  `KEYTAB {char *unshift, *shift, *capslock}`. The same stub technique would work for the other trap #14 calls
  (Setcolor, Setpalette, ...).

### XBIOS stubs for all trap #14 calls (ApplyXbiosStubs.java)

All 42 `trap #14` calls now decompile as calls. Each has a primary CALLOTHER_OVERRIDE_CALL reference to a stub in the
fake uninitialized block `XBIOS` (0xF00000):

| Stub | Address | XBIOS | Calls |
|---|---|---|---|
| `KEYTAB *Keytbl(void)` | 0xF00000 | 16 | 1 |
| `void *Physbase(void)` | 0xF00004 | 2 | 1 |
| `void Setpalette(short *palette)` | 0xF00008 | 6 | 6 |
| `short Setcolor(short colorNum, short color)` | 0xF0000C | 7 | 15 |
| `short Floprd(void *buf, long filler, short dev, short sector, short track, short side, short count)` | 0xF00010 | 8 | 1 |
| `long Random(void)` | 0xF00014 | 17 | 5 |
| `KBDVECS *Kbdvbase(void)` | 0xF00018 | 34 | 2 |
| `long Supexec(void *func)` | 0xF0001C | 38 | 11 |

Modelling details:
- The opcode word is at Stack[0x0] (an override has no return address), so the stub arguments use custom storage from
  Stack[0x2] and the opcode is not shown.
- Stack purge −4 keeps the caller's stack tracking right.
- Overrides to external functions are ignored by the decompiler.
- Checked: no failed decompiles, the `auStackY` artefacts are unchanged (9), and e.g. LandBattle reads
  `Setcolor(3, colour[gCurrentCity->nation])` with all later calls intact.
- The trap at 0x2E640 is in `PlayDigiSample` (since ApplyDigiSamples.java) and now shows as `Supexec(StartDigiTimerA)`.

### Mouse / keyboard / joystick driver and steering (ApplyInputDriver.java)

- **Driver:**
  - `void InitMouseDriver(Ptr screen, Cursor *c)` 0x2F840 does this:
    - `kv = Kbdvbase()`
    - joyvec → `HandleJoystickPacket` (old in `gOldJoyVec` 0x381F4)
    - mousevec → HandleMousePacket (old in gOldMouseVec)
    - `InstallKeyboardHandler(kv)`, kv kept in `KBDVECS *gKbdVecs` 0x381FC
    - clears the mouse state, hide level 1
    - `Supexec(InstallVblHandler)`

    `void RemoveMouseDriver(void)` 0x2F908 undoes it, restoring kv->joyvec / mousevec through the A0 left by
    RemoveKeyboardHandler.
  - `void InstallVblHandler(void)` 0x2F8E4 (was InstallVblHandler, supervisor) puts VblMouseHandler into the first empty
    slot of the TOS VBL queue (`_vblqueue` 0x456, `nvbls` 0x454) and keeps the slot in `gVblSlot` 0x38208.
    `void RemoveVblHandler(void)` 0x2F93E (was RemoveVblHandler) clears it.
  - `void VblMouseHandler(void)` 0x2F28C (was VblMouseHandler) runs every VBL:
    - gVblCount++
    - arrow keys move the mouse when `short gMouseKeysEnabled` 0x38210 (MoveCursorByKeys: 3 / 2 px, 1 px with Shift)
    - a position queued by `void SetMousePosition(Point *pt)` (`Point gMouseSetPos` 0x381EE, `short gMouseSetPending`
      0x381F2, set with `st` on its high byte) wins; otherwise gMouseX/Y += gMouseDX/DY, clamped to the screen
    - animated cursors swap gCursors[2]/[3] or [4]/[5] every 4 VBLs (`long gCursorAnimNext` 0x38214)
    - redraws the cursor unless hidden
  - `void HandleJoystickPacket(uchar *packet /A0/)` 0x2F824 (was HandleJoystickPacket, kv->joyvec): `short gJoystick`
    0x38206 = packet[2], then PostEvent(14, state).
- **Toolbox-style:**
  - `short Button(void)` (gMouseButtons & 2)
  - `short StillDown(void)` (no callers)
  - `short WaitMouseUp(void)`: removes a queued mouseUp and returns 0, else Button()
  - `void InitEventQueue(void)`, `short GetCursorLevel(void)`
  - `void WaitTicks(long ticks)` and `void WaitTicksReg(long ticks /D0/)`
  - `short WaitClickToContinue(short h, short v)`: waits up to 420 VBLs for a click; otherwise shows CStr 255 and
    returns 1
- **Steering** (`Point` results: -1/0/+1 per axis; gSteerDir bits):
  - `Point GetSteeringInput(short mode, short heading)` 0x17E5C: modes −1/3 zone, 0/1 movement, 2 heading. Only the
    mode 2 callers (the sea battle and map engines) pass a heading; the others push only the mode.
    - mouseDown/Up set gFirePressed, Space → `void PauseGame(void)`
    - a right click (event 12) in mode 2 during the sea battle gives (0,−1) and on the next call (0,+1)
      (`short gRightClickPulse` 0x37464)
    - steering keys beat the mouse; in mode 2 a key turns gMouseHeading by 16 and moves the mouse there
  - `Point MouseMoveDirection(Point where, short mode)` 0x17C2A: movement since `Point gMouseRef` 0x3A06E, (−1,−1) = none
  - `Point MouseZoneDirection(Point where)` 0x17D0E: screen thirds
  - `Point MouseHeadingTurn(Point where, short heading)` 0x17D9E: turn −1/0/+1 towards the mouse heading
  - `char IsFireButton(void)` returns gFirePressed
- InstallKeyboardHandler was left as it is (`KBDVECS *InstallKeyboardHandler(KBDVECS *a0)`, edited in Ghidra).

### Digitised samples (ApplyDigiSamples.java)

`PlaySound(id)` 0x2CBD2 runs `Supexec(gSoundStartTable[id])` (table at 0x2CBFA, ids 0–0x17). Five entries start
digitised samples; the rest are sound-driver commands and effects.

| id | Starter | Sample | Timer A | Rate | Played for |
|---|---|---|---|---|---|
| 0 | `PlayCannonSampleLow` 0x2E5CC | `gSampleCannon` 0x34225..0x363C9 | 0x154 | 7314 Hz | enemy broadside |
| 1 | `PlayCannonSample` 0x2E5C0 | `gSampleCannon` | 0x140 | 9600 Hz | player broadside, title picture |
| 2 | `PlayShipHitSample` 0x2E5AE | `gSampleShipHit` 0x33836, then on into `gSampleCannon` (..0x363C9) | 0x140 | 9600 Hz | a broadside hits |
| 5 | `PlayBlowPlayerSample` 0x2E5FC | `gSampleBlowPlayer` 0x325B0..0x32F76 | 0x144 | 9035 Hz | melee: player's blow lands |
| 6 | `PlayBlowOpponentSample` 0x2E5E4 | `gSampleBlowOpponent` 0x32F78..0x33834 | 0x128 | 15360 Hz | melee: opponent's blow lands |

- **Timer A setting** (`gDigiTimerA` 0x381B2): high byte TACR (1 = ÷4), low byte TADR, so the rate is
  2 457 600 / 4 / TADR.
- **Starters:** each one sets `gDigiTimerA`, loads A0 = first byte and A1 = last byte (inclusive), then joins
  `void PlayDigiSample(byte *start /A0/, byte *end /A1/)` 0x2E610. They share tails:
  - `PlayCannonSample` jumps into `PlayCannonSampleLow`'s `lea` A0/A1 code.
  - `PlayShipHitSample` jumps into its `lea` A1 code.
  - `PlayBlowPlayerSample` falls through into `PlayDigiSample`, so the decompiler inlines it there.
- **`PlayDigiSample`:**
  - If a sample is playing, it sets `gDigiPtr = gDigiEnd` and waits for `gSamplePlaying` to clear.
  - Then it sets `gSamplePlaying` = 0xFF, stores `gDigiPtr`/`gDigiEnd`, and calls `Supexec(StartDigiTimerA)`.
- **`StartDigiTimerA`** 0x2E646, with interrupts off:
  - saves vector 0x134 in `gDigiOldTimerA` 0x3817C and installs `DigiSampleInterrupt`;
  - stops Timer A, clears its in-service bit and loads TADR/TACR;
  - calls `StopAllSounds` 0x2CA80. That turns the sound interrupt off through the 0x2CD80 patch, stops the
    3 channels, zeroes the PSG registers except the mixer, and turns the interrupt back on.
- **`DigiSampleInterrupt`** 0x2E518, the Timer A interrupt:
  - Each byte indexes `gDigiVolumeTable` 0x322B0 (`byte[256][3]`). The 3 entries are PSG volumes for registers
    8, 9 and 10, written with `movep.l` and `movep.w` to 0xFF8800.
  - Past the end it restores the vector, reloads TADR 0xCC / TACR 7 (÷200, the about 60 Hz sound-driver tick),
    clears `gSamplePlaying` and returns with `rte`.
- **Modelling:**
  - New volatile memory blocks `PSG` (0xFFFF8800, 0x100 bytes) and `MFP` (0xFFFFFA00, 0x40 bytes), with labels
    PSG_RegSelect/PSG_RegWrite (and the mirrors at +4/+6), MFP_ISRA, MFP_TACR and MFP_TADR.
  - `gDigiPtr`, `gDigiEnd` and `gSamplePlaying` are marked volatile. Without that, the decompiler drops the
    wait loop's `gDigiPtr = gDigiEnd`.

### MIDI output driver (ApplyMidi.java)

A 30-byte transmit ring for the MIDI port. The sound driver writes into it, and the MIDI ACIA interrupt sends it out.
Received MIDI bytes are read and discarded.

- **Hardware:** the MIDI ACIA (MC6850) has control/status at 0xFFFC04 and data at 0xFFFC06. The new volatile block
  `ACIA` (0xFFFFFC00, 8 bytes) labels them `IKBD_AciaCtrl/Data` and `MIDI_AciaCtrl/Data`.
  - Control 0x03 is master reset.
  - Control 0x95 means 31250 baud 8N1 (÷16), RX interrupt on, TX interrupt off. 0xB5 is the same with TX on.
- **`void MidiSysHandler(void)`** 0x2E430, newly created. It is the KBDVECS `midisys` handler.
  - It returns unless status bit 7 (IRQ) is set.
  - With TDRE clear, it reads the data register and drops the byte.
  - With TDRE set, it sends `gMidiQueue[gMidiQueueHead]` and advances head mod 30. If the ring is empty, it
    writes 0x95 to switch the TX interrupt off.
- **`void MidiSend3(byte *msg /A0/)`** 0x2E47A, also reached through the thunk at 0x2CB94.
  - It copies 3 bytes to `gMidiQueue` at `gMidiQueueTail` (mod 30), then writes 0xB5. The tail is never compared with
    the head: nothing is written outside the ring, but with more than 29 bytes pending the tail overtakes the head
    (head == tail means empty) and queued messages are lost.
  - It saves all registers, but callers show `extraout_A0` afterwards because the decompiler doesn't know that.
  - Callers pass a sound-channel record. 0x2CF82 builds (status, note, 0x40), a note on. 0x2CDC2 clears byte 2
    first, giving velocity 0, a note off.
- **`void MidiAciaReset(void)`** 0x2E4B0, renamed from `MidiAciaReset`. It is a Supexec callback that writes 0x03,
  then 0x95.
- **`void MidiInstall(void)`** 0x2E4BE, called from the sound driver at 0x2CC82:
  - empties the ring and runs `Supexec(MidiAciaReset)`;
  - stores `gMidiKbdVecs = Kbdvbase()`;
  - saves `midisys` in `gOldMidiSys` and installs `MidiSysHandler`.
- **`void MidiRemove(void)`** 0x2E4FA, jumped to from 0x2CD1A: runs `Supexec(MidiAciaReset)` and restores `midisys`.
- **Globals:**
  - `gMidiKbdVecs` 0x38188 (`KBDVECS *`) and `gOldMidiSys` 0x3818C.
  - `gMidiQueueHead` 0x38190 and `gMidiQueueTail` 0x38192 (`short`, volatile).
  - `gMidiQueue` 0x38194 (`byte[30]`, up to `gDigiTimerA` at 0x381B2).

### PSG / MIDI sound driver (ApplySoundDriver.java)

**Command table.** `void PlaySound(short id)` 0x2CBD2 ignores ids above 0x17. Otherwise it runs
`Supexec(gSoundStartTable[id])` with D1–D3/A0–A3 saved.

| id | Starter | What |
|---|---|---|
| 0, 1, 2, 5, 6 | `PlayCannonSampleLow` … (ApplyDigiSamples.java) | digitised samples |
| 3 | `PlayShotMissSound` 0x2D232 | `gSndShotMiss` 0x2D27C on the first free channel (sea battle: shot misses) |
| 4 | `PlaySwingSound` 0x2D246 | `gSndSwing` 0x2D264, channel 0 (melee) |
| 7 | `PlayParrySound` 0x2D23C | `gSndParry` 0x2D294, channel 1 (melee) |
| 8 | `ReplayNoiseBurst` 0x2CEE6 | the three `gSndNoiseBurst` records again |
| 9 | `StopAllSounds` 0x2CA80 | reset |
| 10 / 11 | `SoundOff` 0x2CB32 / `SoundOn` 0x2CB9C | mute / unmute |
| 12–21 | `PlayTune12` … `PlayTune21` 0x2D110–0x2D214 | three-channel tunes (`gTuneNN_ch0..2`); tune 14 uses two channels |
| 22 / 23 | `PlayVolleyDefendersSound` 0x2D250 / `PlayVolleyPiratesSound` 0x2D25A | `gSndVolleyDefenders` 0x2D2E2 / `gSndVolleyPirates` 0x2D2FA, channel 2 |

**Front end:**
- `SelectSound(short group, short index)` sets `gSelectedSound` 0x38080 from the table at 0x37BB6.
- `PlaySelectedSound(short group, short index)` skips the select when group is −1, then plays.
- `short IsSoundPlaying(void)` returns D0.
- `PlayNoiseBurst(ushort level)` 0x2CE88 is called directly, not via Supexec; MapVoyageEngine uses it.
  - It calls `StartNoiseBurst(ulong level /D0/)` 0x2CE9C (formerly `PlayChordSound` / `StartChordSound`).
  - That sets the noise period of the three records (their FFBF arguments; the ticks stay 0x1E) to
    max(5, level >> 3) and patches the three FFE0 volumes in `gSndNoiseBurst` 0x2D2AC/BE/D0
    with `gDigiVolumeTable[level]`.
  - It then falls into `ReplayNoiseBurst`, which starts them on channels 2, 1, 0 (noise period 0x1F).

**Install and shutdown:**
- `SoundInit` 0x2CC5A runs once (`gSoundInstalled` 0x321BE):
  - `Supexec(SoundSaveConterm)`: saves conterm 0x484 in `gSavedConterm`, then key click off, key repeat off,
    bell on;
  - ClearSoundChannels and MidiInstall;
  - PlaySound(9);
  - `Supexec(SoundInstallTimerA)`: vector 0x134 (old one in `gSoundOldTimerA` 0x38178) → `SoundTimerAInterrupt`,
    IERA/IMRA bit 5, TADR 0xCC, TACR 7, giving 2 457 600 / 200 / 204 = 60.2 Hz.
- `SoundShutdown` 0x2CCDE undoes this through `SoundRemoveTimerA`, `SoundRestoreConterm` and MidiRemove.

**Tick:**
- `SoundTimerAInterrupt` 0x2CD42 calls `SoundUpdateChannels` 0x2CD7E. That starts with two patchable words:
  - 0x2CD7E becomes rts while `StartSoundOnChannel0/1/2` (0x2CF00/0C/18) or `StartSoundOnFreeChannel` 0x2CE62
    start a sound;
  - 0x2CD80 `SoundOffSwitch` becomes rts while the sound is off (SoundOff/SoundOn/StopAllSounds).
- `SoundUpdateChannel(SoundChannel *ch /A0/, short channel /D3/)` runs per channel:
  - it counts `ticksLeft` down and sends the MIDI note off at `midiOffTime`;
  - it applies the pitch slide (tone period += pitchSlide), the noise step (reg 6) and the volume step;
  - at 0 it reads the next note.
- `SoundOff` saves PSG volumes 8–10 in `gSavedVolumes` 0x38083, zeroes them and falls into
  `AllChannelsMidiNoteOff` → `ChannelMidiNoteOff(A0)` → MidiSend3.
- `ResetSoundChip` (StopAllSounds) clears the channels, zeroes registers 13..0 except 7, and sets mixer |= 0x3F.

**`SoundChannel`** (0x50 bytes; `gSoundChannels[3]` 0x38086 = PSG A, B, C):

| Offset | Field | Meaning |
|---|---|---|
| +0x00 | `midiNote` | status << 8 \| key |
| +0x02 | `midiVelocity` | 0x4000 / 0 |
| +0x04 | `pitchSlide` | |
| +0x06–0x0C | `volStep`, `volStepPerNote`, `volStepCount`, `volStepPeriod` | |
| +0x0E–0x12 | `noiseStep`, `noiseStepCount`, `noiseStepPeriod` | |
| +0x14 | `loopCount` | |
| +0x16 / +0x1A / +0x1E | `loopStart` / `dataPtr` / `dataStart` | |
| +0x22 | `volume` | |
| +0x24 | `midiOffTime` | |
| +0x26 | `ticksLeft` | 0 = idle |
| +0x28 | (unused) | 40 bytes |

**Sound data.** Each channel reads a stream of 16-bit words.
- A note is the pair (ticks, note):
  - note −1 is a rest;
  - with bit 15 set, the note is a MIDI word, always sent with MidiSend3 at velocity 0x40. It is also played on
    the PSG with `gNotePeriods[key − 0x18]` (0x321C0, 96 periods C1 = 0xEEE … B8; see below), but only when `gMusicOn`
    0x321BC is −1. Alt+M toggles it, in the GetNextEvent wrapper.
  - Otherwise the note is a raw 12-bit PSG period.
- A note word 0, or an unknown opcode above 0xF000, ends the channel.
- `ushort *ParseSoundCommands(ch /A0/, data /A2/, channel /D3/)` 0x2CFDA runs the opcodes and returns A2.

| Opcode | Arguments | Effect |
|---|---|---|
| FFFF / FFFE | s / – | pitch slide s / off |
| FFFD / FFFC | p d / – | volume step d every p ticks / off |
| FFFB / FFFA | p d / – | noise-period step / off |
| FFF9 | n | 0 = loop start, else repeat n times |
| FFF8 | t | MIDI off time |
| FFE0 | v | volume |
| FFDE | p s | hardware envelope period and shape; volume 16 |
| FFDF | m | mute the channel, then mixer &= m rol channel |
| FFC0 | – | restart |
| FFBF | n | noise period |

**Register helpers** (YM2149 at 0xFF8800, all at IPL 7):
- `YMWriteReg(reg /D0/, value /D1/)` and `byte YMReadReg(reg /D0/)` → D1.b.
- `YMWriteReg16` and `ushort YMReadReg16(reg /D0/)` for period pairs (D0 ends as reg+1).
- `YMMixerSetBits(D2)`, `YMMixerClearBits(D2)` and `SoundChannelMixerOff(channel /D3/)`.

**Calling conventions.** These assembler helpers preserve most registers. The script therefore adds prototype models
to the program as a compiler-spec extension (Edit → Options → Specification Extensions).

| Convention | Clobbers | Used by |
|---|---|---|
| `__saveall` | nothing | MidiSend3, ChannelMidiNoteOff, StartChannelSound |
| `__killA3` | A3 | YMWriteReg |
| `__killD1A3` | D1, A3 | YMReadReg |
| `__killD012A3` | D0, D1, D2, A3 | YMReadReg16, YMWriteReg16, the mixer helpers |
| `__killD012A2A3` | D0, D1, D2, A2, A3 | ParseSoundCommands |

Without them, callers showed `extraout_*` copies of A0/D0/D1 after every call. Three artefacts remain on purpose:
YMReadReg only sets D1.b, so ResetSoundChip, YMMixerSetBits and SoundOn show the unchanged high byte of D1
(`extraout_var` / `in_D1w`).

### Tune selection (ApplySoundSelect.java)

- **`void SelectSound(short group, short index)`** 0x2C9F4:
  - calls `StopCurrentSound` if `gSelectedSound` is set;
  - sets `gSelectedSound = gTuneSelectTable[(group − 1) * 4 + index]`, with no range check;
  - doesn't play anything.
- **`void PlaySelectedSound(short group, short index)`** 0x2CA32 selects first unless group is −1, then calls
  `PlaySound(gSelectedSound)`. `PlaySelectedSound(-1, -1)` plays the tune chosen earlier.
- **`void StopCurrentSound(void)`** 0x2C9D8 sends PlaySound(9) if `gSelectedSound` != 0. That stops every sound,
  samples included. `gSelectedSound` is never cleared, so after the first selection it always stops.
- **`byte gTuneSelectTable[16]`** 0x37BB6 holds tune ids for PlaySound 12–21, nominally 4 groups of 4:

| Entries | Group | Tunes | Callers |
|---|---|---|---|
| 0–3 | 1 | 12 12 12 12 | ShowTitlePicture (1,0), PiratePointsAndJob (1,0) |
| 4–7 | 2 | 13 16 18 19 | DividePlunder, SackTown, CaptureShip with (2, Random() & 7); RunIntroScript (2,1), (2,2) |
| 8–11 | 3 | 14 18 20 21 | SearchForTreasure (3, gLostRelative); also reached by group 2 with index 4–7 |
| 12–15 | 4 | 15 17 15 17 | Promote (4,1), GovernorsDaughter wedding (4, Random() & 1), resource preloading (4,1) when nothing plays |

Group 2's index of 0–7 goes past its 4 entries into group 3. So random good news picks from 13, 16, 18, 19, 14,
18, 20 and 21, and tune 18 is twice as likely as the others.

### MakeTune17PlayOnce (ApplyTune17Once.java)

- **`void MakeTune17PlayOnce(void)`** 0x2D312, formerly `ResetSoundLoopCounters`. It sits in the middle of the
  sound-data block.
- **What it patches:** it writes 0 to `gTune17_ch0_end` 0x2DABE, `gTune17_ch1_end` 0x2DB36 and
  `gTune17_ch2_end` 0x2DB9A. These are the final words of tune 17's three channels.
  - On disk they hold FFC0 (restart), so the tune loops.
  - Once they're 0 (end of channel), it plays once.
- **When:** `InitSystem` calls it once, as its last sound action after `StopCurrentSound`. During start-up the
  resource preloader starts tune 17 with `PlaySelectedSound(4, 1)` whenever nothing plays, so it loops through
  the loading. Afterwards tune 17 is a one-shot, for `Promote` (`SelectSound(4, 1)`). Nothing restores the words.

### gNotePeriods and its users (ApplyNotePeriods.java)

- **`ushort gNotePeriods[96]`** 0x321C0 holds PSG tone periods for MIDI keys 0x18–0x77 (C1–B8).
  - Each value is 125 000 / f: the YM2149 clock of 2 MHz divided by 16.
  - The values are truncated, so they are often 1 below the rounded period. Key 0x18 is 0xEEE (32.70 Hz).
- **`gNotePeriodsTail`** 0x32280 is 24 more words (up to `gDigiVolumeTable` 0x322B0).
  - They aren't part of the scale: they restart at entry 84's value, 0x1D.
  - Nothing references them. ApplySoundDriver.java first typed the table as 120 entries; it now uses 96 + 24.
- **The only code user** is `SoundUpdateChannel`, on its note path at 0x2CF96–0x2CFAE:
  - a note word with bit 15 set is always sent over MIDI;
  - if `gMusicOn` is set, the PSG also plays `gNotePeriods[(note & 0xFF) − 0x18] & 0xFFF`;
  - otherwise the PSG channel rests (volume 0).
  - There's no range check: a key below 0x18 would read `gMusicOn`, `gSoundInstalled` or earlier data.
- **Neighbouring flags:**
  - `gMusicOn` 0x321BC is toggled by Alt+M in `GetNextEventHotkeys`.
  - `gSoundInstalled` 0x321BE is used by `SoundInit` and `SoundShutdown`.
- **What the tunes use:** all of the tune data uses status 0x90 (note on, MIDI channel 1) with keys 0x24–0x65
  (C2–F7), well inside the table.

### gDigiVolumeTable and its users (ApplyDigiVolumeTable.java)

- **`byte gDigiVolumeTable[256][3]`** 0x322B0 maps an 8-bit level to the three PSG channel volumes (registers
  8, 9 and 10, each 0–15).
  - The chip mixes its channels, so the three volumes add up to one output level, in finer steps than a single
    4-bit register.
  - It is ordered loudest first: entry 0 is E D C and entry 255 is 0 0 0.
- **Only two users:**
  - `DigiSampleInterrupt` 0x2E53C..0x2E570: each sample byte b selects `table[b]`. For samples the ordering just
    flips the waveform's polarity.
  - `StartNoiseBurst` 0x2CEBE..0x2CEE0: `table[level]` becomes the FFE0 volumes of the three `gSndNoiseBurst`
    records, so a low level is loud. The noise period becomes max(5, level >> 3) (up to 31), so quieter bursts are also lower; the length stays 0x1E ticks.
- **Sea noise:** `MapVoyageEngine` calls `PlayNoiseBurst(block->noiseLevel)` every frame. That field is the new
  VoyageState +0x5A `noiseLevel`, also added to ApplyVoyageState.java.
  - It starts at 0xFC (silent).
  - Each frame it moves at most 6 towards `nearestStormDist >> 2`, clamped to 0..0xFC.
  - While the party is ashore (`onLand`), it rises by 4 per frame towards 0xF8.
  - The result is a continuous noise-channel rumble while sailing.

### Storms on the voyage map (ApplyVoyageState.java)

`MapVoyageEngine` moves `windStrength + 1` storms each frame. That's 1–4 storms: SailVoyage sets windStrength = (|gMonth − 5| + 1)/2, so 3 in December and January and 0 in June. They are records
1.. of the 0x18-byte table at `moveHistoryOfs`, with fine x/y at record +0/+2.

- **Per storm**, the record is copied to `stormX`/`stormY` (+0x68/+0x6A, 0x18 bytes to +0x7F):
  - It moves in `windDir` at speed i * 4 + 6. `scratch` holds (i * 4 + 6) * 2 for SinMul/CosMulReg, and the result
    is halved.
  - It is drawn as sprite i.
  - `stormDx`/`stormDy` (+0x20/+0x22) = |fineX − stormX| and |fineY − stormY|.
  - `stormDist` (+0x38) = max(dx, dy) + min(dx, dy) / 2, an octagonal distance approximation.
  - A storm that leaves the screen re-enters at the upwind edge, on bearing `stormRespawnAngle` (+0x14) =
    windDir − Random(0x40) + 0x20.
  - The record is copied back through `stormRecOfs` (+0x2A).
- **`nearestStormDist`** (+0x12, formerly `unk12`) is set to 9999 before the loop, and to 999 at engine init. It
  keeps the minimum `stormDist`. Its effects:
  - **< 700 fine units** (about 5.5 map tiles): the target `speed` is doubled, from tailwind term × 3 to × 6.
  - **< skill × 64:** every other frame the heading is pulled 0x10 towards `windDir`, the target speed is halved,
    and every 32 frames `scratch` = 6. That last one is a dead store (see below). At skill 0 the ship is never
    inside a storm.
  - **Sea noise:** `noiseLevel` follows `nearestStormDist >> 2`, so the rumble gets louder as a storm comes closer.

### Voyage speed and the storm "scratch = 6" (ApplyVoyageState.java)

- **`speed`** (VoyageState +0x26, formerly `unk26`) is the ship's speed.
  - **Movement:** each frame `fineX += SinMul(heading & 0xF0, speed / 2)` and `fineY −= CosMulReg(…)`.
  - **Target:** t = (sail byte + (5 − skill) / 2) × 3, where the sail byte is the signed byte at
    `mainOfs2 + maxShipType * 16 + ((heading + 8 − windDir) >> 4 & 15)`. It is ×6 instead of ×3 when
    `nearestStormDist` < 700, and halved inside a storm (< skill × 64).
  - **Easing:** `speed` moves 2 towards t per frame.
  - **Resets:** SailVoyage sets it to 0 for a new voyage. Running aground (moved < 0x82 since the last frame) also
    zeroes it: the heading is turned away (+0x60/+0x62) and +0x50 = 6 frames lock out steering.
- **The storm "scratch = 6"** (0x2AF24) is a dead store. Every path from it reaches `scratch = 0` at 0x2B09E
  first, nothing in between reads +0x1E, and the only call in between (`SetCursorFromHeading`) doesn't use A3.
  The storm's real effects are the heading pull (0x10 towards `windDir` every other frame) and the halved speed.

### Going ashore and re-boarding (ApplyVoyageState.java)

- **`onLand`** (+0x0A, formerly `exitCode`) is set every frame to `(GetTerrain(mapX, mapY) & 1) ^ 1`: 1 ashore,
  0 at sea.
  - **On land:** steering is `GetSteeringInput(3)` and moves fineX/Y by `walkDx`/`walkDy` × 2. The party shows the
    walking sprite (frames 0x2E/0x2F), the ship stays drawn at `shipFineX`/`shipFineY`, and the sea noise fades out.
  - **Afterwards:** SailVoyage copies it to `gPartyLocation`. On resume a non-zero value re-centres the mouse.
- **`prevFineX`/`prevFineY`** (+0x3C/+0x3E) hold the position at the start of the frame.
- **`shipFineX`/`shipFineY`** (+0x44/+0x46) record where the ship is. At sea they're copied from fineX/Y every
  frame; when landing in a town they get the previous position.
- **Sea → land:** the walking sprite (0x3C) appears and the mouse moves to (0xA0, 100).
- **Land → sea:**
  - If |fineX − shipFineX| + |fineY − shipFineY| < 0x82, the party re-boards. The heading becomes
    `walkDy * 0x40 + 0x40`, negated if `walkDx` < 0 (north, east/west or south), `speed` = 0, and
    `steerLockFrames` = 6.
  - Otherwise the step is undone (`prevFineX/Y`) and the party stays ashore.
- **`steerLockFrames`** (+0x50): while it's non-zero the steering input is ignored and it counts down, so the ship
  coasts on the heading it was given.
- **`walkDx`/`walkDy`** (+0x60/+0x62) hold the last on-land step from `GetSteeringInput(3)`.

### gPartyLocation and arrivedByShip (ApplyPartyLocation.java, ApplyVoyageState.java)

**`PartyLocation gPartyLocation`** 0x3E9BA (formerly `gPartyLocation`) is a 1-byte enum made of two bit flags.

| Value | Name | Meaning |
|---|---|---|
| 0 | `LOC_AT_SEA` | on board, at sea |
| 1 | `LOC_ON_FOOT` | bit 0: ashore |
| 2 | `LOC_IN_PORT` | bit 1: in a town, arrived by ship |
| 3 | `LOC_IN_TOWN_ON_FOOT` | in a town, arrived on foot |

The decompiler shows the bit 1 test as `& LOC_IN_PORT`, meaning "in a town".

- **Writers:**
  - **SailVoyage** sets it to `VoyageState.onLand` after `MapVoyageEngine` returns.
  - **VoyageEvent** ORs in 2 for `VOYAGE_END`.
  - **RestoreStateAfterLoad** sets 0 if `(gGameFlags & 3) == 1`, else 2.
- **Readers:**
  - **TravelMenu:** neither bit set → the encounter / sail-ho branch.
  - **LeaveTown:** bit 1 → news of a prisoner.
  - **ArriveAtTown:** branches on bit 0 and on == 2.
  - **AttackTown:** == 2 means attacking from the sea, which starts with a fort battle if the town has forts.
  - **VisitMerchant:** != 3, so ships are sold and repaired only if you came by ship.
  - **AdvanceDays:** == 0 → the monthly at-sea morale check; bit 1 clear → `gVisitFlags` = 0.
  - **CheckCrewAndHold:** `RemoveShip(0, 0, bit 1)`.
  - **CheckCareerOver:** saves bit 1 in `gCareerEndInPort`.

**`arrivedByShip`** (VoyageState +0x54) is set to 1 when the ship sails into a town. The ship stays moored at
`shipFineX/Y`, its last sea position. On the next `MapVoyageEngine` start, a value > 0 makes `onLand` = 1 and
clears the field. So the party leaves the town on foot and has to walk back to the ship; re-boarding works within
0x82 of the ship.

### eventCode and leftTownTile (ApplyVoyageState.java)

- **`VoyageEventCode eventCode`** (VoyageState +0x3A) is reset to 0 at the start of every `MapVoyageEngine` frame,
  then set as follows:

  | Code | When |
  |---|---|
  | `VOYAGE_SAIL_HO` (1) | a random roll |
  | `VOYAGE_FOOD` (2) | food days < 21 and every 4th day value |
  | `VOYAGE_REEF` (3) | tile 0x5E/0x5F with ship type > 1 |
  | `VOYAGE_END` (4) | a town tile is reached while `leftTownTile` is set |
  | `VOYAGE_NONE` (5) | crew < 8 × ships: a plain exit, so SailVoyage's crew checks run |

  - At the end of the frame, a non-zero code, or the fire button (`IsFireButton`), ends the engine.
  - The code is written to `gEngineResult` (through `resultOfs`), and `VoyageEvent` handles it.
  - Fire leaves 0, which is `VOYAGE_MENU`. The decompiler loses IsFireButton's flag result and shows
    `bVar20 = true`.
- **`leftTownTile`** (+0x0E) becomes 1 whenever `GetTerrain` is non-zero, meaning not a town tile. A town tile
  (terrain 0) only ends the voyage while it is set, so the town you start in doesn't count. It is then cleared.
  When arriving at sea, `arrivedByShip` = 1 and the ship position becomes the previous position.

### nearestTownDist, gNearestTownDist and unused64/66 (ApplyVoyageState.java)

- **`nearestTownDist`** (VoyageState +0x34, formerly `unk34`) is |town x − mapX| + |town y − mapY|, in map tiles,
  to the town that `MapEngineNearestTown` picks.
  - It's updated every 128 frames at sea. When it's below 8, `townAlert` += 8 − dist.
  - SailVoyage copies it to **`ushort gNearestTownDist`** 0x3A496 (formerly `gNearestTownDist`) after the voyage.
- **Readers of `gNearestTownDist`:**
  - **SeaEncounter, ship nation:** on easy levels (gDifficulty < 2), ≤ 12 tiles means ships of the nearest town's
    nation and further means nation 5. On any level, > 12, or a 40 % roll, picks a random ship type and nation.
  - **SeaEncounter, attacks:** attacking within 7 tiles lowers the town's attitude by 1.
  - **CaptureShip:** < its first argument + 5 costs the town 10 prosperity.
  - **SeaBattle:** < 12 adds 24 − 2 × dist to `gTownAlert`.
- **`unused64` / `unused66`** (+0x64/+0x66, formerly `unk64` / `unk66`) are set to −44 / −88 by SailVoyage on a new
  voyage. They're saved with the game but never read: there are no register-relative, A5-relative or absolute reads.

### gTownAlert (ApplyVoyageState.java)

**`short gTownAlert`** 0x3A4A0, formerly `gTownAlert` (and VoyageState +0x08 `townAlert`, formerly `timeAtSea`), is
how alert the nearest town is to you. It isn't a time: nothing advances it per day.

- **Raised by:**
  - **MapVoyageEngine:** + (8 − nearestTownDist) every 128 frames within 8 tiles of the town. It's reset to 0 when
    the nearest town changes.
  - **VoyageEvent:** +16 for an avoided sail-ho.
  - **SeaBattle:** +16 when it ends without a successful boarding, and + (24 − 2 × gNearestTownDist) within
    12 tiles.
  - **LandBattle:** + frames / 99.
- **Read by:**
  - **SackTown:** from 12 up, the gold was hidden (CStr 321 with CSt#26 index min((alert − 12) / 15, 2):
    Some / Much / Most). Loot gold = gold1000 × 1500 / (alert + 15).
  - **SeaEncounter:** ship strength index = alert / 6 + crew / 50 − town attitude. In the treasure-fleet town the
    galleon only appears if alert < Random() % 24.
  - **SailVoyage:** before the engine, alert > 15 sets `gNationAlertTown[nation]` = current town.

### gNationAlertTown (ApplyNationAlertTown.java)

**`byte gNationAlertTown[4]`** 0x3E4E6, formerly `gNationAlertTown`, sits right before `gNationMatrix`. For each nation
it holds the town index of that nation's last town put on high alert.

- **Writer:** SailVoyage, before each MapVoyageEngine run: if `gTownAlert` > 15,
  `gNationAlertTown[gCurrentCity->nation] = gCurrentCityIndex`. Towns only have nations 0–3, so the index never
  reaches `gNationMatrix`.
- **Reader:** MoveVillains (formerly MovePirates) 0x12474, as `(&gNationAlertTownBy1)[villain->nationPlus1]`, the same entry addressed through
  nation + 1. For each active villain (an "evil Spaniard", `gVillains`):
  - It considers the towns of its nation without a villain, within (Random() % (gDifficulty + 5))² (|dx| + |dy|) of
    its current town.
  - It moves to the best one by score = dist(town, gNationAlertTown[nation]) + 4 × attitude
    − (gold1000 − soldiers10) / 8 − 255. If it moves, its trail shifts and `villainPresent` follows it.
  - So villains move away from where you raised the alarm, preferring friendly, poorer, well-garrisoned towns.
  - Villains are always Spanish, so in practice only entry 0 matters.

### MoveVillains and the villain trail (ApplyMoveVillains.java, ApplyVillainStruct.java)

**`void MoveVillains(void)`** 0x12332, formerly `MovePirates`, is called only by `MonthlyUpdate`. It moves each
active `gVillains` entry (`nationPlus1` != 0).

- **Candidates:** towns of the villain's nation with `villainPresent` == 0, where |dy| + |dx| from the villain's
  town (City x/y) < r². r = Random() % (gDifficulty + 5) and is drawn again for every candidate. The
  `gDifficulty == −5` branch only guards against RandomMod(0).
- **Score:** dist(town, `gNationAlertTown[nation]`) + 4 × attitude − (gold1000 − soldiers10) / 8 − 255. The best
  candidate wins (start value −999), so villains move away from the alarm, towards friendly towns whose garrison
  is large for their gold.
  - **BUG:** at 0x12464 the gold − soldiers term is `lsr.w`. With soldiers10 > gold1000 it wraps to about 8000, the
    score drops below −999, and that town can never be chosen.
- **On a move:** `trail[3..0] = trail[2..−1]`, `town` = best, and `villainPresent` is cleared on the old town and
  set on the new one. A villain with no candidate stays put.
- **Locals** named with rename_variables: villain, city, townIndex, bestTown, bestScore, radius, dx, dy.

**Villain trail.** Bytes +3..+7 work as one list of 5 towns, newest first:

| Bytes | Field | Meaning |
|---|---|---|
| +3 | `town` | the current town |
| +4..+7 | `trail[0..3]` | the four previous towns |

- Every loop indexes it as `trail[−1..3]`: the MoveVillains shift, InquireAboutVillains (`0x3AFAA + d`, d = −1..3)
  and CheckEvilSpaniardInTown.
- Each byte holds the town index in bits 0–5; `gTownCount + 1` means empty, as set at creation and by the wipe in
  SearchForTreasure.
- `InquireAboutVillains` sets bit 7 on the entry an informant reported ("left for %s" / "is now in %s"); for "is now
  in" that is `town` (+3) itself. The trail readers mask with `& 0x3F`, but MoveVillains 0x1235C takes `town` unmasked
  as its default best town while 0x1250E compares `town & 0x3F` with it. A month without a candidate then becomes a
  "move" to the same town (trail shift with a duplicate, villainPresent cleared and set on it) until a real move
  (reasoning from the code, not run).

### CheckEvilSpaniardInTown, InquireAboutVillains and gNameListSel (ApplyVillainTown.java)

**`short CheckEvilSpaniardInTown(void)`** 0x10DD0 is called by VisitGovernor, by SackTown, and on every pass of
VisitTavern's loop. For each active villain whose `town & 0x3F` == `gCurrentCityIndex`:

1. It shows CStr 0x100 ("You spot the evil Spaniard %n").
2. The villain's `town` becomes `Random() % gTownCount`, before the duel and whatever its result. That can be any
   town of any nation, even this one, and the trail is not shifted.
3. It runs `Duel(100, id, −1, 0)`. If you win (== 1), the villain is removed (`nationPlus1` = 0), and Anim 28 +
   CStr 0x101 tell you where the relative is (CSt#13 [gLostRelative]), followed by `AddTreasureMapPiece(1)`.

It returns 1 if a villain was here. Locals: villain, i, found, fleeTown, won, relativeName.

- **BUG:** `villainPresent` is not updated: the old town is not cleared and the flee town is not set. Only
  MoveVillains sets it (the town entered) and clears it (the town left), and InitNewCareerRandomState clears it. If the
  villain had moved into this town through MoveVillains, it keeps +128 defenders in land fights and is no MoveVillains
  target until a villain that got there another way (created there, or fled there, neither of which checks the flag)
  leaves it through MoveVillains, or until a new career. The fled villain's next move clears his unflagged flee town,
  which can remove a second villain's flag there.

**`short InquireAboutVillains(short source, short town)`** 0x18ECC is the informant dialogue. `source` is the
CSt#28 entry for who tells you:

| source | Informant | Caller |
|---|---|---|
| 0 | the sacked town | AttackTown, which returns its result |
| 1 | the tavern | VisitTavern |
| 2 | the information seller | TavernInfoSeller; `town` = the town you paid for |
| 3 | the captured crew | CaptureShip |

- **Menu:** it collects the villains whose `town` or trail (entries −1..3, `& 0x3F`) contains `town`, and shows
  them in a CStr 0x117 menu. The last item leaves, and with a single villain the menu runs once.
- **For a chosen villain:**
  - It searches entries 3..−1; the last match, the newest, wins.
  - Entry −1, the current town, gives CStr 0x8F "is now in %s" with `town`.
  - Any other entry gives CStr 0x8E "left for %s" with the next newer entry (index − 1).
  - It sets bit 7 on the matched entry (for entry −1, `town` itself; see the villain trail) and logs event 9
    (town | villain << 6).
- **Return value:** 1 if the menu was shown, else 0. `source` is reused for the CStr id.
- **Locals:** count, matches, v, slot, nextTown, choice, villainOfs, names, menuText, buf, logParam. The slot
  register D6 still shows as `unaff_D6w`: the function saves it with `movem.l …,(SP)` after `link`.

**`byte gNameListSel`** 0x3E4C7, formerly `gNameListSel`, holds 0–3 and is chosen at random per game by
InitSchedules.
- `FormatCaptainName` takes surnames from STR# `gNameListSel`, and the names of bit-7 ids from STR#
  `gNameListSel + 1`.
- Both villain functions set it to (sel + 3) & 3 on entry and (sel + 1) & 3 on exit. So the evil Spaniards' names
  come from the list just before the one used for other captains. A few other functions shift it the same way.

### Duel, AddTreasureMapPiece and HiddenSite (ApplyDuelMapPiece.java)

**`short Duel(short anim, short opponent, short nation, short skill)`** 0x21254 builds a `MeleeRecord` on its frame:
men 1/1, morale 9/9, opponent, nation, skill, `MELEE_DUEL`. It returns `Melee(anim, &rec)`: 1 won, 0 fled,
−1 lost. Ghidra had typed it `void`. All arguments are pushed as words.

| Caller | Call | Result |
|---|---|---|
| CheckEvilSpaniardInTown | `Duel(100, villain->id, -1, 0)` | 1 → villain removed |
| GovernorsDaughter | `Duel(100, rival, -1, 0)` | 1 → married |
| ArriveAtTown | `Duel(100, 0, town nation, 1)` after CStr 0x120 | ignored |
| AdvanceDays | `Duel(0x67, 2, 5, 1)`, the mutiny leader after CStr 0x108 | ignored |

**`HiddenSite gHiddenSites[3]`** 0x3AFC6, 8 bytes each:

| Offset | Field | Meaning |
|---|---|---|
| +0 | `pieces` | bits; 0 = not created, 0x1F = complete |
| +1 / +2 | `x` / `y` | map position |
| +3 | `town` | nearest town; ShowTreasureMap prints its name |
| +4 | `unknown4[4]` | |

- **Site 0**, the pirate treasure, comes from the tavern's map seller and has 5 pieces (bits 0x10..0x01).
- **Site 1**, the lost relative, comes from beating a villain, with 4 pieces (0x08..0x01).
- **Site 2**, the Inca treasure, gets one piece per rescued relative (SearchForTreasure, CStr 0x13A); 4 pieces.
- SearchForTreasure matches the party's x/y against a site and clears `pieces` once it has been dug up.

**`void AddTreasureMapPiece(short site)`** 0x192B8:
- **Creating an empty site:** it picks random points from 'Data' 2 (112 land points). The point's `NearestTown`
  must not be the current town, nor the town of any site; `town` = that town.
- **Adding a piece:** it adds one missing piece bit at random.
  - Site 0 on difficulty 0 becomes 0x1F straight away.
  - Sites 1 and 2 become 0x1F once all 4 bits are set; bit 4 marks them complete.
- It then calls `ShowTreasureMap(site)`.
- **Locals:** rec, points, pointOfs, town, piece, have, complete.
- **BUG (latent):** at 0x1939E, when site 0 already has all 5 pieces, the loop is skipped and `pieces |= D6`,
  which was never set (the caller's D6). TavernMapSeller only offers a piece while `pieces != 0x1F`, so the bug
  can't trigger.

### ShowTreasureMap and SearchForTreasure (ApplyTreasureMap.java)

The three hidden sites:

| Site | What | Map title | Pieces | Reward |
|---|---|---|---|---|
| 0 | pirate treasure | CSt#0x8C[0] "Pirate treasure map" | 5, from the map seller | (5..13) × 100 gold10 |
| 1 | lost relative | CSt#0x8C[1] "Map to lost %s" | 4, from villains | the relative and an Inca piece |
| 2 | Inca treasure | CSt#0x8C[2] | 4, one per rescued relative | 10000 gold10 |

**`void ShowTreasureMap(short site)`** 0x145D4 is called by TravelMenu (view maps) and by AddTreasureMapPiece. It
does nothing if `pieces` == 0.
- **Map:** it draws the treasure-map tiles (tile table 0x3EA) around (x − 4, y − 6). `DrawScreenTiles(pieces &
  0x1F)` reveals the pieces found.
- **Text:** MSpr 0x14 (relative) or 0x15 (treasures) and the title. Once bit 4 is set it adds CSt#0x8C[4]
  "Somewhere near %s" with the site's town. For site 0 bit 4 is one of its five random pieces; for sites 1 and 2
  it is only set when the map is complete (0x1F).
- **Exit:** it waits for a click (event 2), then restores tile table 0x3E9, the palette and the cursor.
- **Locals:** rec, title, buf, text, nearText.

**`short SearchForTreasure(void)`** 0x140E2 is TravelMenu's "search" case (0x13CB8, part of TravelMenu since
ApplyTravelMenuSwitch.java).
- **Searching:** it calls `AdvanceDays(3, 0x60, 0x50)`. Then each site with pieces != 0 exactly at `gParty.x/y`
  is dug up; any number of pieces is enough.
  - **Site 0:** Anim 0x21 and CStr 0x135; gold10 += (Random() % 9 + 5) × 100; log 8.
  - **Site 1:** CStr 0x136, then CStr 0x13A and `AddTreasureMapPiece(2)`; log 0x1A, `gLostRelative`++, and all
    four villains are wiped (nationPlus1 0, town and trail = gTownCount + 1).
  - **Site 2:** Anim 0x21 and CStr 0x137; gold10 += 10000; log 7.
- **Afterwards:** the site is cleared (pieces = 0), so the next piece creates a new site elsewhere.
- **Nothing found:** CStr 0x13B. It returns 1 if something was found, otherwise `WaitClickToContinue`'s result.
- **Locals:** found, gold10, site, v, j, variant, relativeName, logType.

### TravelMenu's second switch (ApplyTravelMenuSwitch.java)

**`short TravelMenu(void)`** 0x13AD2 loops on the CStr 0x8A menu (with the date) until choice 0 (continue
travelling), then returns 0. Choices 1–7 jump through the table at 0x31C5C via `jmp (A0)` at 0x13C1E:

| Choice | Action |
|---|---|
| 1 | ShowPartyStatus |
| 2 | ShowPersonalStatus |
| 3 | ShowShipsLog(0) |
| 4 | ShowTreasureMap for sites 0–2 |
| 5 | CityInformationScreen |
| 6 | TakeSunSight |
| 7 | depends on the location kind, see below |

**Location kind** (local −0x4): 0 on foot (gPartyLocation bit 0), 1 in town (bit 1), 2 at sea, 3 at sea with
another party met (`gVoyageState.encounterParty`). Choice 7's text is CSt#0x21[kind], and it indexes the second
table **`gTravelMenuKindCases`** 0x31C4C, branching back to the same `jmp`:

| Kind | Target | Action |
|---|---|---|
| 0 on foot | 0x13CB8 | SearchForTreasure |
| 1 in town | 0x13C94 | `gSavedCityIndex` = gCurrentCityIndex; SaveGameDialog; SetCursor(gCursors) |
| 2 at sea | 0x13CC2 | DivideParty |
| 3 party met | 0x13CCC | RejoinParty |

- **The fix:** Ghidra had only followed the first table, so these four blocks were outside the function. The
  script adds COMPUTED_JUMP references from 0x13C1E, rebuilds the body (now up to 0x13CD9), and writes a
  jump-table override with all 12 destinations. The decompiler then shows one `switch` keyed by target address
  ("Switch is manually overridden").
- **Disabled items:** `gDisabledChoices` = 0x10 disables Maps unless some site has pieces. 0x80 disables choice 7
  at sea when `gOtherParties[2]` is in use or there's only one ship.

### DivideParty and RejoinParty (ApplyDivideRejoin.java)

These are TravelMenu choice 7 at sea: location kind 2 (divide) and kind 3, after meeting the other party (rejoin).

**`short DivideParty(void)`** 0x147E4 returns `encounterParty` (slot + 1), or 0 if cancelled.
1. **Ships:** `SelectShipsToLeave(0)` returns a ship bit mask. Those ships move to the first free `gOtherParties`
   slot, at gParty's x/y, with fleetPoints += (type & 7) × 2 + 2 each. The mask is shifted as the fleet list closes
   up.
2. **Crew:** the new party gets 8 crew per ship. If the ships that sail on can't hold the rest
   (Σ ((type & 0xF) + 2) × 32), the excess goes to the new party (the ships left behind at sea) as well.
3. **Gold and food:** gold10 is split by crew, and the party gets (crew × 7 >> 8) + 1 tons of food.
4. **Trade screen:** `TradeScreen(TRADE_PARTY, amounts[7], prices[7])`, where amounts are 0 gold10, 1 crew,
   2 goods, 3 cargo2, 4 cannon pairs, 5 food, 6 the party's hold (fleetPoints × 10). It repeats with CStr 0xA6
   while `prices[6]` (the player's free hold) < 0.

- **Locals:** shipMask, amounts, prices, shipList, i, j, k, n, result.
- **BUG (0x14912):** `gParty.crew −= 8 × ships` is an unchecked `sub.w`. With fewer crew it wraps to about 65 000.
  The unsigned capacity test then moves "the excess" to the party left behind, which gets about 65 536 + crew −
  capacity men while the parties are apart; the player's party keeps the full capacity, and the gold split by the
  16-bit crew sum hands it a wrapped gold value. RejoinParty's word adds wrap both back (original_game_bugs.md 1.6,
  reproduced).
- **BUG (0x14A64):** `gParty.foodTons −= party food` is an unchecked `sub.b` and wraps if there isn't enough food.
- **Display artefact:** `(&party[-0x2002].foodFrac) / 0x1c` is the decompiler's rendering of
  `party − gOtherParties`.

**`void RejoinParty(void)`** 0x14AEA merges `gOtherParties[encounterParty − 1]` back.
1. **Crew, gold and ships:** crew and gold10 are added. Up to 8 ships are appended. With more, they go into a
   temporary `Party merged`, and CStr 0xA7 asks which to abandon until 8 are left.
2. **Cargo:** its food / goods / cargo2 / cannon pairs are offered with `TradeScreen(TRADE_LEAVE, amounts[5],
   prices[5])`.
3. **Overflow:** if the hold is then over capacity, both arrays are cleared and `TradeScreen(TRADE_OVERBOARD)`
   runs.
4. **Cleanup:** the slot is freed and its map sprite hidden (`gSpriteFrame[9 − 2 × slot]` = 0xFF),
   `encounterParty` = 0, and ComputeMorale runs.

- **Locals:** slot, merged, total, k, i, drop, amounts, prices.
- The party's `foodFrac` is dropped.

### Ship lists: BuildShipListText, SelectShipsToLeave and the check list (ApplyShipList.java)

**`Handle BuildShipListText(Party *party, short headerCStr)`** 0x18504 builds a text handle:
- CStr `headerCStr` first (0 = empty);
- then per ship `sListIndent` "  " + CSt#11[type] (+ CSt#11[10] "(damaged)" if damage != 0) + `sListNewline`
  "\r";
- type 5 is shown with name 8 while gEra < 4.

It's called with these headers:

| Header | Caller | Use |
|---|---|---|
| 0x50 | ShowPartyStatus | fleet list |
| 0xA5 | SelectShipsToLeave | ships to leave behind |
| 0x94 | CheckCrewAndHold | |
| 0xA7 | RejoinParty, CaptureShip | pick a ship to abandon |
| 0 | DivideParty, StartSeaBattle | plain lists |

Locals: text, nameIndex, ship, i, buf, s.

**`ushort SelectShipsToLeave(ushort mask)`** 0x14D88 is DivideParty's check list (DivideParty passes 0).
- It shows CStr 0xA5 + gParty's ships with DrawTextWindow (gDisabledChoices = 0) in XOR mode.
- `TrackCheckListRow` returns the clicked row. Row 0, the CStr's choice line, ends the list.
- Row n toggles ship n − 1 and redraws its box (`DrawCheckBox`), unless that would select every ship, since one
  has to stay.
- It returns the mask: bit i = ship i stays behind.
- Locals: text, firstLine, listRect, row, bit, newMask, shipCount.

**`short TrackCheckListRow(short firstLine, Rect *rect)`** 0x14E92 handles 8-pixel rows from line `firstLine` of
the content rect.
- It highlights the row under the mouse with RecolorRect 4 ↔ 9 in the `Rect hilite`, which was formerly
  `local_12`..`local_c`.
- It skips rows disabled in `gDisabledChoices` and returns the row clicked (event 2), 0-based.

**`void DrawCheckBox(short row, short firstLine, Rect *rect, short checked)`** 0x15024 draws glyph 0xCB (checked)
or 0xCA at (left + 4, top + (row + firstLine) × 8 + 7) in colour 1. SelectShipsToLeave pushes three more words
that it doesn't use.

### DrawTextWindow, ShowPartyStatus, gNextFrameStyle, gMissionPirate (ApplyPartyStatus.java)

**`short DrawTextWindow(short x, short y, char *text, Rect *contentRect, BitMap *saveBits)`** 0x1A446 has 6
callers.
1. **Layout:** WordWrapText returns the width, lineCount and firstChoice. The box is width + 20 wide and
   lineCount × 8 + 14 high. x == −1 centres it (159 − (width + 20) / 2), and the box is pushed back inside 320 × 200.
2. **saveBits (optional):** its bounds and rowBytes are set to the box, baseAddr = the sprite offscreen, then
   `SaveScreenBits(&saveBits, x, y)` saves the screen under the box. `&saveBits` serves as a one-level handle to
   the caller's BitMap.
3. **Drawing:** StopAnimsInRect, a fill with bkColor, then `DrawWindowFrame(box, gNextFrameStyle)`, or
   RandomFrameStyle() when it's −1. It sets gNextFrameStyle back to −1 and draws the lines in colour 9.
4. **Result:** contentRect (optional) = the box inset by (5, 7). It returns the first choice line.

- **Locals:** box, lineCount, firstChoice, bottomEdge, widthThenStyle. The last is one register used first for the
  width and then for the frame style.

**`short gNextFrameStyle`** 0x37536, formerly `gNextFrameStyle`, is the frame style for the next DrawTextWindow
(−1 = random). ShowPartyStatus, ShowPersonalStatus, ShowCityInfo, RunIntroScript and SailingMasterAdvice set it,
and DrawTextWindow resets it after each window.

**`void ShowPartyStatus(void)`** 0x13CDA is TravelMenu choice 1.
- **Status window:** after ComputeMorale it shows CStr 0x8B at (8, 8) with frame style 0xF: gPlayerName, crew,
  cannon, gold10, food days = (foodTons << 8 | foodFrac) / crew, the CSt#10[clamp(morale / 4 + 1, 0, 3)] morale
  word, and goods / gCargo2Name / cargo2. Food days divides by crew without a zero check.
- **Prisoners window** at (8, 0x70): the CSt#0x82[0] header, then one line per gPrisoners entry ([1] captain or
  [2] pirate, id & 0x7F). While gMission == −3 it adds `gMissionPirate`, captured but not yet delivered.
- **Fleet:** `BuildShipListText(&gParty, 0x50)` at (0xA8, 0x10), then it waits for a click.
- **Locals:** buf, prisoners, text, i, captive, food256, cargoText, kind, s, size.

**`CaptainId gMissionPirate`** 0x3D5A8, formerly `gMissionPirate`, is the pirate for mission 3. Missions sets it to
0x80 | nation << 5 | rnd(4) << 3. SeaEncounter meets him as gEncounterCaptain, and gMission becomes −3 once he's
captured.

### ShowPersonalStatus, ShowCityInfo, HealthLevel, FameWord (ApplyPersonalCityStatus.java)

**`void ShowPersonalStatus(void)`** 0x13F48 is TravelMenu choice 2.
- **Standings:** one line per nation, in the order England, France, Holland, Spain (i = 1..4, nation = i & 3).
  Each is CStr 0x4E "  %s %s" = CSt#9[nation] + a title:
  - `gRank[nation]` != 0 → CSt#4[rank] (Ensign .. Duke);
  - otherwise by gReputation: ≥ 2 CSt#0x81[0] "Letter of Marque", 0..1 "(no title)", −3..−1 "wary",
    < −3 "hostile".
- **Status window:** CStr 0x8C (frame style 3): "Personal status: %h / %h Age: %u, %s health / Wealth: %u0 gold
  pieces / Land: %u acres / Reputation: %s %s". The arguments are:
  - CStr 0x4F "(married)" or none;
  - the standings;
  - gYearsInEra + 25;
  - CSt#8[HealthLevel()];
  - gPersonalGold10;
  - gLand50Acres × 50;
  - FameWord, then CSt#7[gDifficulty].
- **Locals:** standings, line, i, nation, rep, titleIndex, titleBuf, fameBuf, buf, health, fame, cstr.
- **Decompiler note:** those arguments are pushed around the helper calls. Since `FormatIndString` is prototyped (see
  below), the decompile shows them correctly on ShowCStrWindowFormatted. Some locals are one register used for two
  values: listThenHealth, nationThenFame, titleThenLevel.

**`short HealthLevel(void)`** 0x184AA takes no arguments (before, it appeared to take two). It computes
(gWounds + gYearsInEra − gYearsElapsed) / (3 + (gSpecialSkill == 5)), capped at 3, as an index into CSt#8:
fine / good / fair / poor. Special skill 5 slows the decline. "Poor" health forces retirement in CheckCareerOver.

**`char *FameWord(char *buf)`** 0x14478 returns `FormatIndString(buf, 6, clamp(gFame / 4 + 1, 0, 5))`, the word from
"cowardly" up to "infamous"; D0 = buf.

**`void ShowCityInfo(City *city, short x, short y)`** 0x11A72 shows its text with ShowTextWindow(x, y) and frame
style 1.
- **Unknown town** (no `CITY_KNOWN`): CSt#0x83[1] "%s (no info)".
- **Known town:** CSt#0x83[0] "%c %s (%s) %h %d soldiers %d citizens %h %s" with:
  - colour nation + 0x10, the name, CSt#9[nation];
  - the forts line: CSt#0x83[2] "%s fort%s" with CSt#15[forts] and "s" for more than one, or none;
  - soldiers10 × 10, citizens100 × 100;
  - the gold line: CSt#0x83[3] "%u,000 gold", or none;
  - CSt#14[prosperity >> 6], struggling .. wealthy.
- **Formatting:** FormatIndString only copies the strings; FormatCString formats them with the arguments pushed
  earlier, which the decompile now shows on FormatCString.
- **Callers:** CityInformationScreen (0x98, 2), TavernInfoSeller (0xB0, 2), ShowTownArrival (0xB0, 2).
- **Locals:** text, fortsLine, goldLine, tmpBuf, pluralBuf, prosperityBuf, buf, s.

### FormatIndString prototype (ApplyFormatIndString.java)

**`char *FormatIndString(char *buf, short listId, short index)`** 0x26F46 has 190 call sites.
- **Behaviour:** it calls GetResource('CSt#', listId), loading the list if it was purged. If 0 ≤ index < count it
  copies string `index` into buf and returns buf; otherwise it sets buf = "" and returns NULL.
- **It doesn't format.** The old comment ("printf-formatted, args…") was wrong. Any words a caller pushes before
  calling it are arguments for the formatter it calls next: FormatCString, FormatHandle, ShowCStrWindowFormatted
  or ShowCStrMenuFormatted, which are all varargs.
- **Before the fix:** the prototype wasn't locked, so the decompiler attached those words to FormatIndString. 50 of
  the 191 decompiled calls had more than three arguments. A call-site prototype override at 0x16E7C
  (ExpeditionReport, from an earlier pass) forced five arguments on one more call; the script removes it.
- **After the fix:** every call has three arguments, the formatters get their real arguments, and nothing fails to
  decompile.

### ExpeditionReport and the compiler's double format (ApplyExpeditionReport.java)

**`void ExpeditionReport(void)`** 0x16DEA ends a famous expedition. Retire calls it instead of RetirementReport when
`gGameFlags` bit 0 is set (ChooseFamousExpedition sets `gGameFlags` = 1).
- **Formula:** level = min(int(pow(gPersonalGold10, 0.7) / 40), 6). Level 6 needs about 2500 gold10, i.e.
  25,000 gold.
- **Text:** `FormatCString(CSt#258[1], gPersonalGold10, CSt#258[level + 2])` reads "Your share of the expedition's
  plunder is %u0 gold pieces. Your performance in this voyage leaves you with a reputation as %s captain."
  CSt#258[2..8] runs from "a cautious and cowardly" to "a brave, bold, and fearless".
- **Display:** ShowTextWindowHandle(0x10, 0x68), then WaitClickToContinue.
- **Locals:** level, s, text, phraseBuf, formatBuf, gold10, fortyLo (the low word of the 40.0 divisor).

**Double format.** The compiler's doubles are DEC-style, not IEEE:
- sign in bit 15 of the high word;
- an 8-bit exponent with bias 128 in bits 14..7;
- a mantissa with a hidden leading ".1".

`dicvt` (0x3149C) turns 1 into 0x4080000000000000. The constant pushed at 0x16DFE/0x16E04, 0x40333333_33333333,
is therefore 0.7, as game_rules.md says; IEEE would read 19.2.

Ghidra prints double literals as IEEE, so they're wrong. The decompiled file has three:

| Function | Ghidra shows | Actual value |
|---|---|---|
| Retire | −512.0 | −1.0, matching the `dv_m1` compare next to it |
| Retire | 131072.0 | 2.0 |
| pow (0x304D4) | 512.0 | 1.0 |

Constants built from immediate words (like this 0.7) show as raw CONCATs.

### The text-edit field: TERec and the TE functions (ApplyTextEdit.java)

**Verdict.** `TENew` allocates 0x2A bytes, so this isn't Apple's `TERec` (about 104 bytes, with `hText` at +62 and
`selStart` at +32). It's a cut-down TextEdit that keeps the Mac function names and roughly the Mac field order,
only for a one-line field of up to 40 characters. It's used by AskFamilyName (capped at 11 characters) and
SaveFileSelector (8 characters, a file name, upper-cased).

**`TERec`** (0x2A bytes; `TEHandle` = `TERec **`):

| Offset | Field | Meaning |
|---|---|---|
| +0x00 | Rect `viewRect` | the field (TENew's rect) |
| +0x08 | Rect `selRect` | top/bottom = the field; left = caret / selection start x; right = selection end x |
| +0x10 | `unused10[4]` | |
| +0x14 / +0x16 | `selStart` / `selEnd` | |
| +0x18 | `unused18[4]` | |
| +0x1C | long `caretTime` | gVblCount of the next blink (every 30 VBLs) |
| +0x20 | `caretState` | 1 while the caret is drawn |
| +0x22 | `caretMode` | 1 insertion point, 0 selected range |
| +0x24 | `teLength` | |
| +0x26 | Handle `hText` | 0x29 bytes |

**Functions.** Arguments are MWC words where Apple uses longs (`TESetSelect`). TEUpdate's `rUpdate` and TEClick's
`extend` aren't used.

| Function | Address |
|---|---|
| `TEHandle TENew(Rect *rect)` | 0x26A0C |
| `void TESetText(char *text, long length, TEHandle)` (≤ 40, strncpy) | 0x26A90 |
| `void TEUpdate(Rect *rUpdate, TEHandle)` | 0x26AEA |
| `void TEActivate(TEHandle)` / `TEDeactivate(TEHandle)` | 0x26B28 / 0x26ED4 |
| `void TESetSelect(short selStart, short selEnd, TEHandle)` (selEnd ≤ teLength + 1) | 0x26B3E |
| `void TEIdle(TEHandle)` (caret blink) | 0x26B7C |
| `short TEKey(short key, TEHandle)` | 0x26D32 |
| `void TEClick(Point pt, short extend, TEHandle)` (caret at TEPixelToChar(pt.h)) | 0x26E76 |
| `Handle TEGetText(TEHandle)` | 0x26EC2 |
| `void TEDispose(TEHandle)` | 0x26EEA |

`TEKey` accepts `_ctype & 0x0B`, backspace (8), '_' and ' ', and returns 1 if it handled the key. It has no length
check; the callers enforce one.

Internal helpers take the record pointer: TEHideCaret, TEShowCaret, TEShowSelection, TEHideSelection,
TECalcSelection, TEDeleteSelection, `TEInsertChar(short ch, TERec *)`, TEEraseFromCaret, TEDrawFromCaret, and
`short TEPixelToChar(short x, TERec *)`.

### AskFamilyName, SaveFileSelector, SaveReply (ApplyNameDialogs.java)

**`void AskFamilyName(char *name)`** 0x1B85C is called with gPlayerName.
- **Layout:** CStr 0x85 "What is your family name (Smith, Jones, etc.)?" in a frame at (0x28, 0x50), a Continue
  button (CStr 0x43), and a framed TE field preset to CStr 0x42 "Incognito", fully selected.
- **Keys:** Return or Enter (3) ends it. Once the name has 11 characters, printable keys are refused with SysBeep,
  unless a range is selected; everything else goes to TEKey.
- **Clicks:** the button ends it; a click in the field goes to TEClick.
- **Result:** the text is copied to name and terminated.
- **BUG (existing pre-comment):** DrawWrappedLines gets only 3 of its 4 arguments.
- **Locals:** ev, text, box, buttonRect, fieldRect, lineCount, firstChoice, textWidth, boxWidth, boxHeight, key,
  len, hit.

**`void SaveFileSelector(char *prompt, char *defaultName, SaveReply *reply)`** 0x25CB2 is SaveGameDialog's dialog:
"Enter a name for the saved game", with gSaveFileName as the default.
- **Setup:** in floppy mode it first prompts for the disk and selects the drive. Then
  `DrawSaveDialog(title, dialogRect, listRect, fieldRect)` draws the frame, title, current directory, list frame,
  "Save File Name :" and the ".PIR" suffix, and `SetupFileDialogButtons(buttons, …, 4)` places
  **`Button buttons[4]`**: page up, page down, Cancel, Save.
- **Name field:** it gets defaultName up to its '.'. The '.' is overwritten with 0 in the caller's buffer.
- **File list:** ScanSaveFiles provides it. The page buttons are hidden when there are at most 12 files.
- **Default button:** Save (flags 1) when there is a name; otherwise Save is dimmed (2) and Cancel is the default.
- **Keys:** Return presses the default button, a space is ignored, lower case becomes upper case, and more than 8
  characters → SysBeep.
- **Results:** 0/1 page the list; 2 is Cancel (`good` = 0); 3 is Save: `name` = text + ".PIR", `good` = 1. If the
  file exists, AlertBox "Replace existing NAME?" (Yes / No) appears, and No goes back to the dialog.

**`SaveReply`** (18 bytes, like the Mac SFReply's good / fName) is `short good` followed by `char name[16]`.
SaveGameDialog keeps it as the local `reply`.

**`short SaveGameDialog(void)`** 0x243AA returns 1 if the game was saved.

**`char gSaveFileName[16]`** 0x37E40, formerly `gSaveFileName`, holds the last save name, "SaveGame.PIR" by
default.

### File dialogs, disk prompts, critical-error handler (ApplyFileDialogs.java)

**`SaveFileEntry`** (0x74 bytes) is allocated by ReadSaveFileInfo with NewPtr. ScanSaveFiles keeps the entries in a
sorted, doubly linked list.

| Offset | Field | Content |
|---|---|---|
| 0x00 | `name[15]` | the DTA file name |
| 0x0F | `line1[45]` | the description up to the first CR |
| 0x3C | `line2[46]` | the rest of the description |
| 0x6A / 0x6E | `prev` / `next` | list links |
| 0x72 | `number` | 1-based position in the list |

**BUG (latent):** ReadSaveFileInfo reads as many description bytes as the file's length word says into a 120-byte
stack buffer (not "up to 120"; MWC `read` sign-extends the count, so ≥ 0x8000 reads the rest of the file). A
description without a CR, or of length 0, leaves the line-1 counter at −1 (decrement before the test, 0x25820), the CR
skip makes it −2, so the 16-bit line-2 loop runs 65534 bytes. ReadSaveHeader has the same unchecked length with its
256-byte buffer. A foreign .PIR file can overwrite `line2`, the links (which InsertFileSorted does not always rewrite)
and the heap after the node; a length over 120 / 256 overwrites the stack frame, including descLen itself.

- **`void DrawFileList(Rect *listRect, SaveFileEntry *first)`** 0x2539C clears the list and draws up to 12 names,
  8 pixels apart.
- **`void SetupFileDialogButtons(Button *buttons, Rect *dialogRect, Rect *listRect, short mode)`** 0x25272 places
  Page Up, Page Down, Cancel and Load (mode 3) or Save, then calls SetButtonList(buttons, 4).
- **`void DrawLoadDialog(char *title, Rect *dialogRect, Rect *listRect, Rect *infoRect)`** 0x24EF6 is the load
  counterpart of DrawSaveDialog: "Saved games in this directory" plus a "Game Information" box.
- **`void ShowCenteredMessage(char *msg)`** 0x26782 shows "Saving game..." or "Loading game..." in a one-line box.
- **`long DiskErrorAlert(short err, short drive)`** 0x26830 is the TOS **etv_critic** handler. InitSystem installs
  it with BIOS Setexc(0x101); the old vector goes to `gOldCriticHandler` 0x37D9A.
  - err −13 gives "write protected"; any other error gives "not responding". It returns 0x10000 = retry.
  - `gGemdosKeyPoll` 0x37BA8 is cleared around the alert, because GEMDOS is not re-entrant.
- **`short OpenResFileWithDiskPrompt(short fileIndex)`** 0x26636 waits until `gResFileNames[fileIndex]` exists.
  - Hard-disk mode: an alert, then Quit.
  - Floppy modes: drive selection, then PromptInsertDisk(`gDiskNames[i]`, `gDriveNames[d]`).
  - The name tables are at 0x377FE, 0x377F2 and 0x377EA.

### Save-file list and load selector (ApplyFileList.java)

- **`short FileExists(char *name)`** 0x259BC calls Fsetdta(&dta) with a local `DTA dta` and then Fsfirst(name, 0).
  It returns 1 if the file is found.
- **`SaveFileEntry *ReadSaveFileInfo(DTA *dta, short withInfo)`** 0x25710 opens `dta->d_fname` and requires the
  tag 'mPir'. With `withInfo`, it also reads the description into line1 and line2.
- **`void InsertFileSorted(SaveFileEntry **head, SaveFileEntry *node)`** 0x258BC inserts with strcmp order.
- **`void ScanSaveFiles(short *count, short withInfo)`** runs Fsfirst/Fsnext over "*.PIR" with a local DTA.
- **`void FreeFileList(...)`** releases the list.
- **`void FileListPage(short dir, Rect *listRect, Button *buttons, SaveFileEntry **top, SaveFileEntry *selected,
  short count, SaveFileEntry *first)`** 0x25644 pages by 11 lines, within 1 .. count − 11, and dims Page Up or Page
  Down at either end.
- **`void LoadFileSelector(char *prompt, SaveReply *reply)`** 0x259E8 is the load dialog. It uses `Button
  buttons[4]` and works like SaveFileSelector, with FileListClick for the list. Load sets `reply->name` to the
  selected entry and `good` to 1.

### GEMDOS / BIOS trap stubs and the DTA (ApplyGemdosBiosStubs.java, ApplyDTA.java)

These stubs work the same way as the XBIOS stubs. The m68k trap pcode leaves D0 unchanged, so results were lost
before; for example, FileExists showed "return 0".

- **Fake blocks:** GEMDOS at 0xF00100 + 4·fn, BIOS at 0xF00300 + 4·fn.
- **Trap sites:** each one gets a CALLOTHER_OVERRIDE_CALL reference to its stub. The function number is taken from
  the word pushed just before the trap.
  - 48 sites are overridden.
  - 0x28698, in the zeroed protection code of OpenResFile, is skipped.
- **Stub storage:** arguments start at Stack[0x2], the stack purge is −4, and every result is a `long`.
- **GEMDOS stubs:** Cnecin, Cconrs, Cconis, Dsetdrv, Dgetdrv, `Fsetdta(DTA *)`, Super, Fcreate, Fopen, Fclose,
  Fread, Fwrite, Fdelete, Fseek, Fdup, Fforce, Dgetpath, Malloc, Mfree, Mshrink, Pterm (no-return), Fsfirst and
  Fsnext.
- **BIOS stubs:** Bconout and Setexc.

**`DTA`** (44 bytes):

| Offset | Field |
|---|---|
| +0 | `d_reserved[21]` |
| +21 | `d_attrib` |
| +22 | `d_time` |
| +24 | `d_date` |
| +26 | `d_length` |
| +30 | `d_fname[14]` |

It is used by Fsetdta, ReadSaveFileInfo and the local DTAs of FileExists (−0x32) and ScanSaveFiles (−0x36).

### Remaining untyped functions (ApplyUtilBatch1, ApplyRegHelpers, ApplyHeap, ApplySaveFiles, ApplyMapGraphics, ApplyGameBatch)

All 620 functions now have a signature, and none fails to decompile. Each script header lists every signature
with its evidence. The main points:

- **ApplyUtilBatch1.java:** 26 QuickDraw-style and game utilities.
  - Line, SetPt, SubPt, UnionRect, RecolorRect.
  - NumToString is correct only for |n| < 100000; it uses `gPowersOf10` 0x37BAA.
  - Sign; `Atan2(dx, dy)` with 0x200 per turn; NearestTown (|dx| + |dy|).
  - ShipTypeName shows a Frigate as Fast galleon before era 4.
  - SelectTileTable, which picks `gTileTableMap` 0x3755C or `gTileTableTreasure` 0x3757C into `gTileTable`.
  - FillScreenColor and CopyScreen.
- **ApplyRegHelpers.java:** link-less helpers that take register arguments (custom storage).
  - Disk protection: Floprd_Track79 and CRC16_Words.
  - Trig: `SinMul` and `CosMulReg` (D0 angle 0..255, D1 r), using `gSineTable` 0x3213C.
  - `RandomMod`, `SDiv`, `XbiosRandom`, `IntToPString` (`gPowersOf10W` 0x32130), `BlockMoveBackward` and
    `DrawNumberPaddedReg`.
  - MapVoyageEngineExit and MeleeStepExit are no-return: they unwind the engine frame.
- **ApplyHeap.java:** the Mac-style memory manager below the Handle level.
  - `HeapBlock` is an 8-byte header {sizeFlags = flags << 24 | size, master}. The flags are 0x80 handle block and
    0x40 pointer block; the low nibble holds the padding.
  - Functions: MergeFreeBlocks, FindFreeBlock (first fit), FreeBlock, NewMasterPointer, AllocHeapBlock,
    ResizeHeapBlock, CompactHeap, PurgeHeap and MaxMem.
  - MaxMem returns `needed` when the first compaction was enough, which differs from Apple's version.
  - Globals: `gHeap` 0x38004, `gFreeMasters` 0x3800C, and `gMemSizeClass` 0x3D796 (0 < 512 KB, 1 < 1 MB, 2 more).
- **ApplySaveFiles.java:** save files and the Hall of Fame.
  - WriteSaveHeader and ReadSaveHeader handle 'mPir', the word length and the description. WriteSaveGame and
    ReadSaveGame handle the 12 blocks.
  - BuildSaveDescription builds "%s in %s (%u) / %s; %u0 gold pieces.".
  - HallOfFame, ReadHallOfFame (HALL_O_F.AME, `gHallOfFameFile` 0x376F0) and WriteHallOfFame, with a local
    `HallOfFameEntry table[10]` {char name[12]; short title; short score}.
  - DrawFileDescription, HiliteFileListItem and `FileListClick(Point where, …)`.
- **ApplyMapGraphics.java:** map and tile drawing.
  - DrawTileString with MOVEP; colour 15 is transparent.
  - ReplaceColorInRect; DrawScreenTiles(pieces), where 0xFFFF draws the normal map and anything else draws the
    treasure-map quadrants.
  - The border-tile functions, TrackMenuChoice, DrawCaptionBox, CycleWaterColors and LoadMapData.
  - Globals: `gCoastAbove[16]` and `gCoastLeft`, `gWaterColorsA/B`, `gWaterIndexA/B`, `gWaterFrame` and
    `gMapDataLoaded`.
- **ApplyGameBatch.java:** table-driven signatures for the last 77 game-logic functions, among them `_start(basepage)`,
  `AdvanceTreasureRoute(pos, town, route, step)`, `RemoveShip(index, keepCargo, inPort)` and `CheckQuizAnswer(bonus)`.
  It keeps the existing "Game rules" comments.

### The remaining globals (ApplyGlobals.java)

This script names and types the last 198 DAT_ / PTR_ / SHORT_ symbols. After it, the dump contains no DAT_, PTR_,
SHORT_ or FUN_ names at all, and all 653 functions in the program (the trap stubs included) still decompile.

**Bogus references deleted.** These came from immediates and from register values that Ghidra guessed:

| Target | Source |
|---|---|
| 0x7A9 | `move.w #0x7a9` in Melee |
| 0xBFA, 0xBFE | in _start |
| 0x48, 0x4C, 0xFFD974 | InitMemoryManager, based on *gHeap |
| 0x802 | the next step of the VerifyLoaderVectors loop |
| 0x3A34E..55 | the init loop of LZW_Decompress |

**New types:**

| Type | Size | Layout |
|---|---|---|
| `M68kVectors` (`gVectors`, 0) | 1 KB | 68000 vector names (trace, lineA, trap0..15, …) plus Atari ST MFP names from 0x100 (mfp_timerA 0x134, …) |
| `ShipRecord` | 7 bytes | type, nation (4 = pirate), crew, guns, quality, gold, cargo |
| `LogEntry` | 4 bytes | short day (gDay + 360·gYearsInEra), `LogType8` type (bits 0–5; bits 6–7 extra for LOG_MISSION_PIRATE / LOG_PIRATE_CAUGHT), byte param. The enums `LogType` / `LogType8` / `LogPage` (`ApplyLogEnums.java`) have the same names as `source/dat/src/pirates.h` |
| `Mission` | 5 bytes | type, fromTown, targetTown, nation, CaptainId pirate |
| `ConsoleLine` | 84 bytes | the Cconrs buffer: maxLen 0x51, len, text |
| `FormatCase` | 6 bytes | short conv, void *handler |
| enum `GameFlags` | 1 byte | GF_FAMOUS_EXPEDITION 1, GF_LOADED_GAME 2 (cleared by the first TownMenu), GF_CONTINUE_CAREER 4 (Retire → continue) |
| typedef `DecDouble` | 8 bytes | byte[8]; a MWC/DEC double, so the listing does not show wrong IEEE values. The value is in the EOL comment. |

**Soft-float constants:**

| Group | Constants |
|---|---|
| pow | kPowZero, kPow16384, kPowLog2of10 |
| sqrt | kSqrtZero, kSqrtTwo |
| `_two` | kTwo127, kTwoHalf, kTwoSqrt2, plus the polynomials `gTwoPolyP[3]` / `gTwoPolyQ[3]` (0x37BC6 / 0x37BDE) |
| log10 | kLog10Zero, kLog10One, kLog10Sqrt2, kLog10Half, kLog10Log10of2, plus `gLog10PolyP[4]` / `gLog10PolyQ[4]` (0x37BF6 / 0x37C16) |
| modf | kModfZero, kModfOne |

**Disk protection:**
- `diskcheck_extra_sectors` 0x1F46E is short[3][2] {buffer offset, sector}: {0, 247}, {0x400, 245}, {0x600, 246}.
  0x1F476 had been disassembled as a bogus `addi.b`.
- `saved_trace_vector` is ushort[2], the CRC init and poly.
- `gKeyDiskRetried` 0x32016: after a failed first check, OpenResFile also asks for the backup of Disk A.
- `gKeyDiskPrompt`, `gBackupDiskPrompt` and `gKeyDiskPromptArgs` are at 0x37806 / 0x3780A / 0x3780E.

**Tables:**
- `gSndNoiseBurst` 0x2D2AC: ushort[3][9], with [1] = volume and [5] = ticks.
- `gFormatCases[9]` 0x31FDC: % c d h l n s u, then the default.
- The jump tables `gTravelMenuJumpTable`, `gShowShipsLogJumpTable(2)`, `gLoadFileSelectorJumpTable` and
  `gSaveFileSelectorJumpTable`.
- `gMeleePlayerSpriteOfs` / `gMeleeOpponentSpriteOfs` (0x32018 / 0x320A4): char[35][4] per pose {dx A, dx B, dy A,
  dy B}.
- `gMeleeWeaponColors[3]`.
- `gCityListColumnX[4]` and `gCityListNationColors[5]`.
- `gTravelMenuPalette` 0x37430 and `gStandardPalette` 0x37538.
- `gLandBattleNationColors[4]`, which ends before `gRightClickPulse` 0x37464.
- `gNationFlagColors[5]` 0x375E4.
- `gSeaPanelLayout` 0x375EE: the status-panel coordinates (struct `SeaPanelLayout`, see below).
- `gSetupChoices[7][4]`.
- `gSilverTrainRoute[16]` 0x39BC2. The treasure-fleet route is at the start of `gCityHeader` 0x39BB2.

**Engine A5 base:** `gEngineA5Base` 0x37D1C is the A5 of MapVoyageEngine, SeaBattleStep and MeleeStep.
- Their (d8,A5,Dn) accesses show as `A5_xxx` labels, e.g. `(&A5_003)[block->scratch]`.
- The base lies inside `gMerchantPictureVariants` 0x37CE4 ([town][2], 84 bytes). That table is therefore typed only
  as byte[2].

**Ports and buffers:**
- `gScreenPort` 0x37D7A is the GrafPort that gThePort points to. It absorbs the old gScreenPort..d99 fields:
  baseAddr, pnLoc, fgColor, bkColor, mode and portRect.
- `gTownPortraitVariants` 0x37D38 is the pointer &gPortraitVariants[town]. `gPortraitVariants` 0x3AFDE is
  byte[42][4].
- `gCareerJmpBuf` 0x37D3C is long[11]: GameMainLoop calls setjmp, CheckCareerOver longjmps with 0xFF.
- `gTavernPictureVariants[42][2]` 0x37DEA.
- `gMasterBlocks` 0x38008 is the list kept by MoreMasters.
- `gSoundStateStart` 0x38082 marks where ClearSoundChannels starts clearing.
- `gLzwPrefix` 0x3835A / `gLzwSuffix` 0x3935A are the LZW tables.
- `gConsoleLine` 0x39B5A is the buffer for read() on the console.
- `gEnvp` 0x3741A (was `gArgv`; MWC `_argvbase`) is the envp vector built by _start: the environment strings, a NULL, then argv. main gets it as envp (RenameDatEnvp.java).

**Game state:**
- **Encounters and the Main tables:**
  - `gCityNation` 0x3A49C (short).
  - `gVoyageResume` 0x3A4A2 for SailVoyage: 0 new voyage, 1 restart at the stored position, 2 running.
  - `gNationShipTable[4][5]`, `gTreasureGalleon` and `gFortShip` (Main+0x193, filled by AttackTown) as ShipRecord.
  - `gEncounterShip` as `ShipRecord *`.
  - `gTileEffect[16]`, `gCoastStartPos[16][2]` and `gMapTiles[72][32]`.
- **Mission, log and player:**
  - `gMission` 0x3D5A4.
  - `gLog[64]` 0x3D656. When it is full, AddLogEntry moves entries 32..63 down.
  - `gQuizIndex` 0x3E4AB.
  - `gFame` 0x3E4AE (signed).
  - `gRank[5]`.
  - `gGameFlags` 0x3E4BC.
  - `gInformants` and `gWounds`.
  - `gStartDifficulty` and `gSavedCityIndex`.
- **Routes, nations and the last visit:**
  - `gTreasureFleetRoutePos` / `gSilverTrainRoutePos`.
  - `gNationAlertTownBy1` 0x3E4E5 = gNationAlertTown − 1, indexed by nationPlus1.
  - `gNationMatrix[4][4]`.
  - `gLastVisitedCity`, `gMerchantGold` (0xFFFF = new), `gVisitFlags` (enum `VisitFlags`, see below) and
    `gLastEncounterDay`.
- **Screen and battle arrays:**
  - `gMoveHistory_gLandUnits` is LandUnit[8]; the fencing engine reuses its first 16 bytes.
  - `gScreenTiles[25][40]`.

The script finishes with a pass over all comments that replaces `DAT_xxxxxxxx` with the name now at that address
(for example `gVoyageState.encounterParty` for gVoyageState.encounterParty). The scripts that had written those comments were
updated in the same way.

### Sea-battle panel layout and the visit flags (ApplyGlobals.java)

Coordinates in this section are decimal (pixels on the 320 × 200 screen).

**`SeaPanelLayout gSeaPanelLayout`** 0x375EE holds the sea-battle status panel coordinates.
- SeaBattle stores `&gSeaPanelLayout − A5` in `SeaBattleBlock.panelOfs` (+0x9C).
- The engine reads the table as `(n,A5,panelOfs)` and calls `MoveTo(x, y)` followed by
  `DrawNumberPaddedReg(value, width)`.
- DrawSeaBattlePanel draws the panel frame from (0, 147) to (319, 199). It draws the "   guns,     men" lines
  (CSt#0x8A[10]) at x 14 and 166, y 176. It then sets the crew x from the width of the text up to ", ", and the
  speed x from `CharWidth('0')`.

| Offset | Field | Value | Drawn there |
|---|---|---|---|
| +0 | `playerGunsX` | 14 | playerGuns, 2 digits (SeaBattleDrawStatusNumbers) |
| +2 | `playerCrewX` | 14 + text width | playerCrew, 3 digits |
| +4 | `enemyGunsX` | 166 | enemyGuns, 2 digits |
| +6 | `enemyCrewX` | 166 + text width | enemyCrew, 3 digits |
| +8 | `playerSpeedX` | 130 − 2·CharWidth('0') | speed / 4, 2 digits, right-aligned to x 130 (SeaBattleStep, player step) |
| +10 | `enemySpeedX` | 282 − 2·CharWidth('0') | speed / 4 (SeaBattleStep, enemy step) |
| +12 | `numbersY` | 176 | the guns / men line |
| +14 | `speedY` | 168 | the ship-type line |
| +16 | `unusedX1` | −1 | never read |
| +18 | `unusedX2` | −1 | never read |
| +20 | `unusedY1` | 150 | never read (3 pixels below the panel top) |
| +22 | `unusedY2` | 142 | never read (above the panel, in the sea view) |

**The four unused entries.** Nothing in PIRATES.DAT reaches +16..+23:
- No instruction has an immediate value or absolute address in that range.
- No data word holds a pointer into it.
- No A5-relative access reaches it.
- `panelOfs` is set only by SeaBattle and is followed only by the displacements +0..+14.

The entries follow the table's pattern: two x values that keep their unset file value −1 (the run-time x fields
are 0 in the file), then two y values. Neither y matches any drawing on the panel or in the sea view: the wind display is
at (160, 160) and the messages at (14, 192) / (166, 192). They are most likely left over from an earlier panel
layout. Their original purpose cannot be recovered from the code.

**`VisitFlags gVisitFlags`** 0x3E524 is a 4-byte enum. TownMenu disables its menu items with
`gDisabledChoices = gVisitFlags & (VF_NO_DIVIDE | VF_GOVERNOR_DONE)`, which covers items 0 and 3 of CStr 141.

| Bit | Name | Set by | Effect |
|---|---|---|---|
| 0 (1) | `VF_GOVERNOR_DONE` | VisitGovernor; TownMenu when the town has fewer than 600 citizens | "Visit the governor" is disabled |
| 1 (2) | `VF_TAVERN_DONE` | VisitTavern; sneaking into town | TavernRecruit offers no more men |
| 3 (8) | `VF_NO_DIVIDE` | ArriveAtTown "Sneak into town" (sets 2 \| 8) | "Divide up the plunder" is disabled: the crew is outside the town |

How the flags are cleared:
- ArriveAtTown keeps bits 0–1 on each arrival and clears everything in a new town (`gLastVisitedCity`).
- AdvanceDays at sea, SeaBattle and ResetParty clear all flags.
- **Quirk:** GovernorsDaughter clears VF_NO_DIVIDE when the daughter agrees to gather information (CStr 271,
  `andi.l #0xF7` at 0x13566). So after sneaking in, winning her as an informant makes the plunder division
  available again. The long AND also clears bits 8–31, but those bits are never used.

### Decimal coordinates (ApplyDecimalCoords.java)

The decompiler shows screen and map coordinates in decimal, for example `MoveTo(14,176)`, `local_c.top = 147`,
`if (where.h < 107)` and `gSeaPanelLayout.playerCrewX = sVar2 + 14`.

The script decompiles every function and puts a decimal equate on each hex constant in a coordinate position,
the same way Ghidra's *Convert → Signed Decimal* does:
- When the constant is an instruction operand, the equate goes on that operand, so the listing shows it in decimal
  too (133 constants).
- Otherwise it goes on the constant's dynamic hash, which affects the decompiler only (about 650 constants).

**Coordinate positions:**

| Rule | Where | Example |
|---|---|---|
| A | arguments of calls whose parameter is named x, y, h, v, left, top, right, bottom, width, height, dh, dv, dx, dy, boxX/Y, centerX, srcH/V, dstH/V, x64, y32, firstLine or rowLines | `ShowCStrWindow(16,80,0x56)`: the CStr id stays hex |
| B | the right-hand side of an assignment to a coordinate field or global | Rect and Point fields, `…X` / `…Y` / `…Dx` / `…Dy` / `…Height` / `…Width` fields, `gWrapWidth`, `gOriginH` |
| B | the right-hand side of an assignment to a non-pointer local or parameter named like a coordinate parameter, unless that side reads a non-coordinate field | `x = 159 - (…)`, but not MoveVillains' score in `dy` |
| C | a constant compared with such a field or variable, in statements and in if/while conditions | `319 < box.right` |

**Left in hex:**
- array indices;
- masks and shift counts, i.e. constants next to `& | ^ << >> ~`;
- the arguments of calls nested inside a coordinate argument, such as `CharWidth(0x30)`;
- values −9..9, and values below −999. The latter are stack garbage over a Rect in SetPixel and CopyBitsLow.

**Re-running:** the script first removes the numeric equates of its previous run. Dynamic hashes depend on the
decompiled p-code, so run it again (last) after any change to signatures or types.

### Resource types and resource ids (ApplyResourceEnums.java)

**`ResType`** (/MacTypes) is now a 4-byte enum, replacing the typedef. Every function that took a ResType follows
automatically.

| Member | Value |
|---|---|
| RT_ANIM | 'Anim' |
| RT_CHAR | 'Char' |
| RT_CITY | 'City' |
| RT_CSTL | 'CSt#' |
| RT_CSTR | 'CStr' |
| RT_DATA | 'Data' |
| RT_FONT | 'Font' |
| RT_MAIN | 'Main' |
| RT_MSPR | 'MSpr' |
| RT_PALC | 'PalC' |

**Id enums** (2 bytes, /Pirates). The names come from the resource files and the extracted texts. Each member's
comment gives the resource name and the .REZ file, or the start of the text.

| Enum | Members | Source of the names | Examples |
|---|---|---|---|
| `AnimId` | 65 | Anim names in APIRATES and BPIRATES; 'PalC' palettes use the same ids | ANIM_SPANIARD 28, ANIM_WEDDING 36, ANIM_ALLEY 100 (Duel / Melee background), ANIM_TAV 50 |
| `MSprId` | 143 | MSpr names | MSPR_BARQ00.., MSPR_GALL00.., MSPR_YOU00 128.., MSPR_HIM00 160.., MSPR_COMPASS 256, MSPR_WIND 1100 |
| `CStrId` | 196 | `CSTR_` + the first four significant words of text/CStr.txt; format strings named by hand | CSTR_BUSTLING_ACTIVITY_WHAT_WILL 141, CSTR_SAVE_DESCRIPTION 90, CSTR_FMT_DATE 138 |
| `CStListId` | 56 | named by hand from text/CSt_lists.txt | CSTL_SHIP_TYPES 11, CSTL_DIFFICULTY 7, CSTL_FAME_WORDS 6, CSTL_SEA_BATTLE_LABELS 138, CSTL_RETIRE_JOBS 262 |
| `DataId` | 5 | the 'Data' tables | DATA_INTRO_SCRIPTS 0, DATA_FENCING_MOVES 1, DATA_HIDDEN_SITE_POINTS 2 (BPIRATES), DATA_MAP_BLOCKS 3, DATA_MAP_BLOCK_GRID 4 |
| `FontId` | 1 | | FONT_MAP_TILES 16 |

**Typed parameters:**

| Enum | Parameters |
|---|---|
| AnimId | DrawPicture.id, DrawPictureEx.id, LoadAnimPicture.id, LoadPalC.id, Duel.anim, Melee.anim |
| MSprId | SpriteSetImage.id, ShowMSprCentered.id |
| CStrId | GetCStr.id, the cstrId of ShowCStrMenu / ShowCStrWindow and their Formatted variants, ShowSingleButton.titleCStr, BuildShipListText.headerCStr, ConfirmAction.cstrId (found by propagation) |
| CStListId | FormatIndString.listId |

Propagation gives a caller's parameter the callee's enum when the caller passes that parameter straight into an
enum-typed parameter.
- It skips InquireAboutVillains.source, the CSt#28 index 0..3. The function reuses that parameter's stack slot for
  a CStr id later.

**Generic calls:** GetResource, PreloadResource, LoadResourceNoPurge and ReleaseResourceById with a constant type
get an enum equate on a constant id. There are 45 such ids, for example `PreloadResource(RT_ANIM,ANIM_WEDDING)` and
`GetResource(RT_DATA,DATA_FENCING_MOVES)`.

**Two more enums:**
- **`CharId`** (1 byte, 23 members) names the 'Char' starting setups after the name in each resource: CHAR_ENGLISH_SEAHAWK 1 … CHAR_SPANISH_COSTA_GARDA 16, then the famous expeditions CHAR_JOHN_HAWKINS 17 … CHAR_DE_POINTIS 22. CHAR_NONE is 0. The two "Dutch Adventurer" setups are CHAR_DUTCH_ADVENTURER 11 and CHAR_DUTCH_ADVENTURER_14.
- **`MSprId8`** is the 1-byte form of MSprId (ids below 256). Both have MSPR_NONE = 0xFF.

**Tables typed with the enums:**

| Global | Type | Content |
|---|---|---|
| `gLandBattleSprites` 0x37450 | MSprId[6] | land-battle unit sprites |
| `gSpriteFrame` 0x3E48E | MSprId8[8] | sprite per actor slot, MSPR_NONE = none |
| `gSpriteLoadedFrame` 0x3D592 | MSprId[8] | the sprite each slot has loaded |
| `gSetupChoices` 0x375A6 | CharId[7][4] | the setups ChooseStartingSetup offers |
| `gSetupId` 0x3E4AA | CharId | the chosen setup |

The decompile now reads, for example, `gSpriteFrame[1] = MSPR_POLE` (TakeSunSight), `gSetupId = (char)sVar2 + CHAR_JOHN_HAWKINS`
(ChooseFamousExpedition) and `if (gSetupChoices[nation][iVar3] == CHAR_NONE)`.

**Fields:** no struct field holds an Anim, MSpr, CStr or Char id.
- The `…Sound` fields of the battle blocks are sound numbers, not resources.
- `ResRefEntry.id` is the generic id inside the resource map.
- Ghidra already passes the enum types on to the locals that carry ids.

**Not covered:** 'Main' and 'City' (one per era) are only loaded with variable ids, so they have no id enum.

**After running:** run ApplyDecimalCoords.java again afterwards.

The decompiled C now uses 160 CSTR_, 200 CSTL_, 51 ANIM_, 25 MSPR_, 5 DATA_, 1 FONT_ and 71 RT_ names. No resource
call with a constant id shows a bare number any more.

### Sound ids (ApplySoundEnums.java)

The same names, values and comments are `enum SoundId` and `enum TuneGroup` in `source/dat/src/pirates.h`; `CheckSourceEnums.java` compares every enum of pirates.h with Ghidra (`SceneMode`, from `ApplySceneModeEnum.java`, and the log enums from `ApplyLogEnums.java` too). Ghidra keeps one name per value, so the source's aliases (`LOG_RELATION`, `LOG_MISSION_ACCEPTED`, `LOG_MISSION_DONE`) are not in it.

**`SoundId`** (2 bytes) holds the PlaySound command numbers (`gSoundStartTable`):

| Ids | Members |
|---|---|
| 0–2 | SND_CANNON_ENEMY, SND_CANNON, SND_SHIP_HIT (samples) |
| 3, 4, 7 | SND_SHOT_MISS, SND_SWING, SND_PARRY (PSG effects) |
| 5, 6 | SND_BLOW_PLAYER, SND_BLOW_OPPONENT (samples) |
| 8 | SND_NOISE_BURST |
| 9–11 | SND_STOP_ALL, SND_OFF, SND_ON |
| 12 | SND_TUNE_TITLE |
| 13–16, 18–21 | SND_TUNE_13 … SND_TUNE_21 |
| 17 | SND_TUNE_FANFARE |
| 22 / 23 | SND_VOLLEY_DEFENDERS / SND_VOLLEY_PIRATES |
| 0xFF | SND_NONE, "no sound queued" in the battle blocks |

**`SoundId8`** is the same enum in 1 byte. **`TuneGroup`** is the group of SelectSound / PlaySelectedSound:

| Member | Value | Tunes |
|---|---|---|
| TUNE_GROUP_KEEP | −1 | play the tune selected earlier |
| TUNE_GROUP_TITLE | 1 | |
| TUNE_GROUP_GOOD_NEWS | 2 | index 4..7 runs on into group 3 |
| TUNE_GROUP_TREASURE | 3 | |
| TUNE_GROUP_HONOURS | 4 | promotion, wedding |

**Where they apply:**
- **Parameters:** PlaySound.id, SelectSound.group and PlaySelectedSound.group.
- **Globals:** `gSelectedSound` (SoundId) and `gTuneSelectTable` (SoundId8[16]).
- **Fields:** LandBattleBlock.queuedSound, MeleeBlock.queuedSound / delayedSound1 / delayedSound2 and
  SeaBattleBlock.queuedSound.

The decompile now reads, for example, `PlaySelectedSound(TUNE_GROUP_GOOD_NEWS, Random() & 7)` and
`block->queuedSound = SND_NONE`.

### The source's #define groups (ApplySourceConstants.java, CheckSourceConstants.java)

`ApplySourceConstants.java` turns the numeric `#define` groups of `source/dat/src` into /Pirates enums with the same names and values. They are 2 bytes; a 1-byte twin `<Name>8` exists where a byte holds the value. `CheckSourceConstants.java` (read-only) compares them with the source. It reports a define whose name is in a Ghidra enum with another value, a group member that one side lacks or names differently, and a missing equate. Both scripts can be re-run; run `ApplyDecimalCoords.java` again after the apply script.

**Groups synced:**
- **pirates.h / qdraw.h / event.h / strbtn.h:** Difficulty(8), Relation(8), Era(8), Skill(8), SteerMode, SteerDir(8), PortMode (GrafPort.mode), ColorIndex, YesNo (MENU_YES / MENU_NO), FightResult, RetireResult, DriveMode, ResFileId, OpenMode, SeekMode, HiddenSiteId (SITE_), VoyageResume(8), CoastMode, DaughterFlags(8), OpponentKind, EventCode, ButtonFlags.
- **Module-local groups:**
  - town.c: TownChoice, ArriveChoice, PlunderChoice, ShipwrightLine, ArrivalLine.
  - travel.c: TravelChoice, LocationKind(8) (KIND_), StatusLine, Standing, TreasureMapTitle.
  - seabtl.c: SeaBattleLabel, SeaEvent, CaptainInfoChoice.
  - landbtl.c: LandBattleLabel, LandEvent, TileEffect.
  - melee.c: Weapon, MeleeLabel.
  - Other modules: WarNewsLine, CityInfoTitle, CityInfoLine, CitySelect, TitleChoice, Direction, TradeLabel, SaveError, MemSizeClass, FileDialogMode, AlertButton, MusicSwitch, InformantGroup, SpriteAttr(8), AttachKind, SparklePhase.
- **Added to existing enums:** ANIM_TOWN2_B 91 (AnimId), MSPR_BIG_WAKE 512 (MSprId).
- **Already in Ghidra:** the check also covers the groups the older scripts created: NATION_, SHIP_, CITY_, MISSION_, LOC_, GF_, VF_, TRADE_, TERRAIN_, MELEE_, VOYAGE_, LU_, RT_, DATA_, CSTL_, CSTR_, ANIM_, MSPR_, TILE_, ResAttributes and EventModifiers.

**Where they apply:**
- **Fields:** GrafPort.mode, fgColor and bkColor; City.daughter; EventRecord.what; Button.flags; VoyageState.initState; LandBattleBlock.event, tileEffectSel and tileEffectEnemy; MeleeBlock.playerWeapon and enemyWeapon; Sparkle.phase; SteerKey.steerDir.
- **Globals:** gDifficulty, gStartDifficulty, gEra, gSpecialSkill, gNationMatrix (Relation8[4][4]), gVoyageResume, gDriveMode, gMemSizeClass, gMusicOn, gSteerDir and gSpriteAttr.
- **Parameters, return types and stack locals:** for example GetSteeringInput.mode, open / Fopen / lseek / Fseek, AddTreasureMapPiece.site, the results of Duel / Melee / MeleeSetup, SeaBattle.outcome and main.retireResult.

**Menu results:** a ShowCStrMenu(Formatted) result in a register that the decompiler reuses is split out at the call as a new local of the menu's enum. These are TownMenu `choice`, ArriveAtTown `menuChoice`, TitleMenu `choice`, CaptureShip `info`, Retire `record` / `playAgain`, ConfirmAction `choice` and TavernInfoSeller `choice`. The switch then reads `case TOWN_GOVERNOR:` and the compares read `== MENU_YES`.

**Equates, where no type can carry the name:**
- the CSt# entry index of `FormatIndString(buf, CSTL_x, index)`, by list (LABEL_RELOADING, ARRIVAL_FLEET, WAR_NEWS_AND …);
- the constant arguments of Duel (OpponentKind), InquireAboutVillains (InformantGroup), InitBattleStruct (Skill), OpenResFile(WithDiskPrompt) (ResFileId), PostEvent (EventCode) and Setcolor (ColorIndex);
- TravelMenu's compares (TravelChoice);
- named equates for the choices that the source names with a single define: RANSOM_TAKE, DAUGHTER_PROPOSE, HEART_FIGHT_DUEL, MISSION_DECLINE, LURE_RETURN, PERIOD_YES, CHOICE_SIGN_UP, CHOICE_BUY_MAP, MENU_IGNORE, MENU_SAIL_AWAY, MENU_HAIL, MENU_EVADE, NUMBER_WORDS_PLURAL, MORALE_STRONG, SHIP_NAME_DAMAGED and DD_MAIN_PARTY.

**Rules:**
- Each Ghidra enum keeps **one name per value**. The decompiler shows any one of several names for a value, so source aliases stay out. Examples: ARRIVE_UNDECIDED (ArriveAtTown's result, not a menu choice), FLAG_COLOR, DEFENDER_COLOR, SHIP_TYPES_DAMAGED, MSPR_SMALL_WAKE and TILE_SEA_FIRST / TILE_SEA_LAST. The check accepts them.
- Bit flags (SteerDir, DaughterFlags, ButtonFlags, SpriteAttr) are plain enums.
- A register that the decompiler reuses for other values is not typed. The following are left as plain numbers, because an enum type spread from them to unrelated values: SeaBattleBlock.event (the engine's expression stack), OpenResFile's fileIndex, Setcolor's colorNum (loop counters), PostEvent's event number (event 14 read as `RIGHT_DOWN|MOUSE_UP`), and TravelMenu's choice, AlertBox's result and SelectCityFromList's result (each starts at −1 or holds a city index). Their constants get equates instead.
- An enum with negative members but no 0 shows 0 as `~X`. So SeaEvent has SEA_NONE 0, and SaveError has ERR_NONE 0. SeaEvent also has SEA_NOT_SHOWN 3, which would otherwise read `SEA_GUNS_LOADED|SEA_FIRED`. None of the three is in the source yet, and the check lists them as notes.

### World map blocks, terrain and tile characters (ApplyMapTiles.java)

**`gMapBlocks`** 0x3D7AE is `byte[256][8]`, the copy of 'Data' 3 that LoadMapData makes with BlockMove. It is
indexed `[block][y & 7]`.
- It holds 256 blocks of 8 row bytes. A block covers 4 × 8 map points.
- A row byte holds 4 points with 2 bits each; x & 3 == 0 is in the high bits.

**`gMapBlockGrid`** 0x3EBC8 is `byte[25][40]`, the copy of 'Data' 4: one block number per block, indexed
`[y >> 3][x >> 2]`.
- The resource has 1024 bytes and LoadMapData copies all of them. The 24 bytes past the 1000 used are
  `gMapBlockGridPad` 0x3EFB0 (byte[24]), which nothing reads.

The code computes `block * 8 + row` and `(y >> 3) * 40 + (x >> 2)` as single indexes, and the decompiler cannot
split them over the dimensions.
- Both tables are 2D all the same, so both show as `[0][…]`. GetTerrain reads:

```
return gMapBlocks[0][gMapBlockGrid[0][(y >> 3) * 0x28 + (x >> 2)] * 8 + (y & 7)] >> ((x & 0x3) * -2 + 6 & 0x3f) & TERRAIN_SEA;
```

**`Terrain`** (2 bytes) has TERRAIN_TOWN 0, TERRAIN_SHOALS 1, TERRAIN_LAND 2 and TERRAIN_SEA 3.
- **`Terrain GetTerrain(x, y)`** returns D0.w, a short; it was typed as byte before. Its callers lost the
  `CONCAT11(extraout_var, …)` noise and now read like `GetTerrain(x,y) == TERRAIN_SEA &&
  GetTerrain(x,y - 1) == TERRAIN_LAND`.
- **Known quirk:** the final `& 3` mask in GetTerrain itself prints as `& TERRAIN_SEA`. Ghidra gives a constant
  combined with an enum-typed value the enum's name, and hex equates on the `andi` operands and on the constant's
  hash don't override that.

**`MapTile`** (1 byte) holds the tile characters in `gScreenTiles` (now `MapTile[25][40]`) and DrawTileString. Tile n
of `gMapTiles` is the character 0x50 + n.

| Characters | Members | Meaning |
|---|---|---|
| 0x50–0x5F | `TILE_<class>_<v>` | interior: 0x50 \| class << 2 \| variant; class TOWN 0, LAND 1, SEA 2, SHOAL 3 (`TileClass`, see below); variant = rand() % 4 |
| 0x60–0x6F | `…_TOP` | coast edge on the top row of a point (DrawMapCell ^ 0x30) |
| 0x70–0x7F | `…_LEFT` | coast edge in the left column (\| 0x31, or \| 0x30 on a top-edge row) |
| 0x80–0x83 | TILE_BORDER_TL / TR / BL / BR | treasure-map border corners |
| 0x84–0x97 | TILE_BORDER_TOP_0..4, BOTTOM_0..4, LEFT_0..4, RIGHT_0..4 | treasure-map border sides |

Water classes (sea and shoal) have bit 3 set, and `gTileEffect` is indexed by char & 15.

**`TileClass gTerrainTileBase[4]`** 0x375A0 is indexed by `Terrain`: [TERRAIN_TOWN] TILE_CLASS_TOWN 0x00,
[TERRAIN_SHOALS] TILE_CLASS_SHOAL 0x0C, [TERRAIN_LAND] TILE_CLASS_LAND 0x04, [TERRAIN_SEA] TILE_CLASS_SEA 0x08.
- `TileClass` (1 byte) is the class << 2, i.e. bits 2–3 of a tile char. Bit 3 set means water.
- In DrawMapCell, a GetTerrain result indexes the table: `gTerrainTileBase[GetTerrain(x, y)] | 0x50` is the first
  tile char of the point.
- BuildMapView uses `& 8` for the water test.
- The listing marks each entry with its Terrain index.

**`CoastEdge gCoastAbove[16]`** 0x37D68 (per x & 15) and **`CoastEdgeW gCoastLeft`** 0x37D78 hold the coast state
of BuildMapView / DrawMapCell.
- Each holds `(class & 8) ^ 8` of the point above or to the left, i.e. the water bit with which the next point starts
  a coast edge:

| Member | Value | Previous point | Starts a coast edge |
|---|---|---|---|
| COAST_EDGE_IF_LAND | 0 | water | a land point |
| COAST_EDGE_IF_WATER | 8 | land / town | a water point |

- **Top row:** DrawMapCell uses `^ 0x30` for the edge tiles when `(class & 8) == gCoastAbove[x & 15]`.
- **Left column:** it uses `| 0x31` when the class bit equals `gCoastLeft`.
- **Seeding:** BuildMapView seeds both from the row above and the column to the left of the view.
- ApplyMapGraphics.java uses the enums when they exist.

**`MapTileW`** is the 2-byte form, for LandBattleBlock.tileBase and lastTileEnemy. For example, the land battle sets
`block->tileBase = TILE_LAND_2`, and SeaBattle fills the screen with `TILE_SEA_0`. ApplyGlobals.java now uses MapTile
for `gScreenTiles` too.

### The fencing move table (ApplyFencingMoves.java)

**`FencingMoveTable gFencingMoves`** 0x3A078 is the 1024-byte copy of 'Data' 1 that LoadMapData makes.
- MeleeStep reads it A5-relative through `MeleeBlock.moveTableOfs` (0x235C).
- Its `(&A5_xxx)[…]` expressions therefore stay as they are; the type documents the data.
- The layout was checked against resources/APIRATES/Data/0001.bin.

| Offset | Field | Content |
|---|---|---|
| +0x000 | `joyToCommand[16]` | inverted joystick bits (8 right, 4 left, 2 down, 1 up) → command 1..9, 5 = none |
| +0x010 | `states[39]` | `FencerState`, indexed by FencerStateId |
| +0x3B8 | `unused[72]` | padding / garbage in the resource |

**`FencerState`** (24 bytes):

| Offset | Field | Content |
|---|---|---|
| +0 | `partFrame[3]` | sprite frame per body part; +0x80 player bank, +0xA0 opponent bank |
| +3 / +6 | `partDx[3]` / `partDy[3]` | signed offsets per body part |
| +9 | `pose` | FencerStateId; states 35..38 show other poses |
| +10 | `next[9]` | next state for command 1..9; bit 7 = with the button held, take altNext |
| +19 | `altNext` | the button's next state |
| +20 | `step` | x per frame, sign-magnitude: bit 7 = backwards |
| +21 | `attack` | FenceLines; & 7 also shortens the reach |
| +22 | `guard` | FenceLines the state covers |
| +23 | `code` | move-history code: command \| 0x80 with the button; the AI replays it |

**`FencerStateId`** (1 byte) and **`FencerStateIdW`** (2 bytes) name the 39 states after their role (land_and_melee.md A.2):

| Group | States |
|---|---|
| guards | FS_HIGH_GUARD 0, FS_EN_GARDE_A 7 / FS_EN_GARDE_B 13 (they toggle), FS_LOW_GUARD 21 |
| thrusts | FS_THRUST_MID_1 11 → FS_THRUST_MID 12; FS_THRUST_HIGH_1 1 → _2 19 → FS_THRUST_HIGH 20; FS_THRUST_LOW_1 17 → FS_THRUST_LOW 18 |
| slashes | FS_SLASH_MID_1..3 8–10 → FS_SLASH_MID 30; FS_SLASH_HIGH_1/2 2–3 → FS_SLASH_HIGH 5; FS_SLASH_LOW_1..3 14–16 → FS_SLASH_LOW 31 |
| retreat | FS_BACK_HIGH, FS_BACK_HIGH_MID, FS_BACK_MID_LOW, FS_BACK_LOW (22–25) |
| parries | FS_PARRIED_THRUST, _LOW_THRUST, _SLASH, _LOW_SLASH (26–29 = 0x1A + ((attack & 0x0C) >> 2)) → FS_RECOIL_HIGH 36 / FS_RECOIL_LOW 37 |
| end of the duel | FS_DISARMED 38 → FS_FALLING_1 32 → FS_FALLING_2 33 → FS_DOWN 34, which ends the duel |
| never a next state | FS_UNUSED_4, FS_UNUSED_6, FS_UNUSED_35 |

The enum also has two masks that are not states:
- **FS_INDEX_MASK (0x3F):** the mask the engine applies to `next[]`. Without it, the decompiler printed
  `& (FS_FALLING_1|FS_SLASH_LOW)`.
- **FS_CONDITIONAL (0x80):** the button bit of `next[]`.

The code sets FS_DISARMED through the state offset (`stateBase + 0x390`), so that name doesn't appear in the C.

**`FenceLines`** (1 byte) and **`FenceLinesW`** (2 bytes) are bit flags: FL_HIGH 1, FL_MIDDLE 2, FL_LOW 4 and
FL_DOUBLE 8 (slashes). An attack lands when `(opponentGuard & attack) == FL_NONE`.

**Typed MeleeBlock fields:** playerPose, playerState, oppPose and oppState (FencerStateIdW), and guardP and guardE
(FenceLinesW). MeleeStep now reads, for example:

```
block->playerState = bVar8 & FS_INDEX_MASK;
block->guardP = FL_LOW|FL_MIDDLE|FL_HIGH;
block->playerState = ((block->attack & 0xc) >> 2) + FS_PARRIED_THRUST;
if (block->playerState == FS_DOWN) …
```

### The map tile bitmaps (ApplyMapTileBitmaps.java)

**`MapTileBitmap gMapTiles[72]`** 0x3A6A6 is the copy of 'Font' 16 "mapfont" that LoadMapData makes. The
resource is exactly 2304 bytes = 72 × 32, with no header.
- Tile n is drawn for the tile character 0x50 + n (`MapTile`), so a character c uses `gMapTiles[c − 0x50]`.
- Tiles 0..47 are the map tiles: interior, `_TOP` and `_LEFT`. Tiles 48..71 are the treasure-map border, 0x80..0x97.

**`MapTileBitmap`** (32 bytes) is `ulong rows[8]`, one long per pixel line.
- Each long holds the 4 bit planes of 8 pixels. Plane 0 is the high byte, and bit 7 is the leftmost pixel.
- **Opaque drawing:** DrawTileString reads one long per row and writes its bytes with MOVEP to the plane words of a
  low-resolution screen line (+0, +2, +4, +6; the next line is +160). The code computes the tile's address as a byte
  offset, `(c − 0x50) * 0x20`, so this path still shows `gMapTiles[0].rows + offset`.
- **Transparent drawing:** pixels with all four planes set (colour 15) keep the screen. This loop now walks the rows
  as `ulong *`.

ApplyGlobals.java uses MapTileBitmap for gMapTiles when the type exists.

### Nations (ApplyNations.java)

**`gReputation[5]`** 0x3E4B2 keeps signed reputation scores (schar). The code adds ±1, +3 and ±0x10, clamps the
result to −100..100, compares it with −3 and 2, and spreads changes through `gNationMatrix`. The values are therefore
not an enum.

The index is a nation, though: `gReputation[gCityNation]`, `[gMission.nation]`, `[nation]`. So the nation holders
are now typed:

| Holder | Type |
|---|---|
| `Nation8` (existing; already on City.nation and Party.nation) | NATION_SPAIN 0, NATION_ENGLAND 1, NATION_FRANCE 2, NATION_HOLLAND 3, NATION_PIRATES 4, plus the new NATION_UNKNOWN 5 (CSt#9 "unknown") and NATION_NONE 0xFF |
| `NationW` (new) | the same in 2 bytes; NATION_NONE = 0xFFFF |
| `gCityNation` | NationW |
| Mission.nation, ShipRecord.nation, MeleeRecord.nation | Nation8 |
| Duel.nation | NationW |

`gReputation[]` and `gRank[]` keep their value types. Their elements are labelled with the nation in the listing.

**Without the two new members** the decompiler printed:
- `5` as `NATION_PIRATES|NATION_ENGLAND`;
- `−1` as `~NATION_SPAIN`.

**Now** it reads, for example:
- `Duel(ANIM_ALLEY, id, NATION_NONE, 0)` for a villain duel;
- `index = NATION_UNKNOWN` in SeaEncounter, for a ship too far away to show a flag;
- `rec->nation != NATION_UNKNOWN && rec->nation != NATION_NONE` in Melee.

**Correction:** `ChooseStartingSetup`'s parameter is the **era**, not a nation. ChooseEraAndStart passes the chosen
time period, or 5 by default, and the function reads `gSetupChoices[era]`. It is now `Handle ChooseStartingSetup(short era)`.
- Its comment and the `gSetupChoices` comment now say `[era][4]`.
- The CStr it shows ("Which nationality will you choose?") offers one setup per nationality.
- ApplyGlobals.java uses Nation8 / NationW for ShipRecord, Mission and gCityNation when they exist.

### Ranks (ApplyRanks.java)

**`Rank gRank[5]`** 0x3E4B7 holds the player's rank with each nation. It is indexed by Nation8 like gReputation,
and the element labels come from ApplyNations.java. The value is the CSt#4 title index:

| Value | Member | Title |
|---|---|---|
| 0 | RANK_NONE | "Mr." |
| 1 | RANK_ENSIGN | |
| 2 | RANK_CAPTAIN | |
| 3 | RANK_MAJOR | |
| 4 | RANK_COLONEL | |
| 5 | RANK_ADMIRAL | |
| 6 | RANK_BARON | |
| 7 | RANK_COUNT | |
| 8 | RANK_MARQUIS | |
| 9 | RANK_DUKE | |

- **Users:** FormatIndString(…, CSTL_RANK_TITLES, gRank[nation]) shows the title, and Promote stores
  `gRank[gCityNation] = (Rank)(rank + 1)`. The retirement report lists only nations with `gRank[n] != RANK_NONE`.
- **Used as a number:** the Spanish embargo test (`gRank[0] * 25`), the governor's offer (`* 2`) and the score (the
  sum over all nations).
- **Typing:** the starting setup copies all 5 ranks from Char +0x2F. ApplyGlobals.java uses Rank for gRank when the
  type exists.

### Captain ranks (ApplyCaptainRank.java)

`CaptainId.rank` (bits 0–2 of a captain id: gPrisoners[8], gMissionPirate, villain ids) is **not** a `Rank`.
FormatCaptainName shows `CSt#4[(id & 7) + 2]`, so captain rank 0 is "Captain" and 7 is "Duke": the value is Rank − 2.

**`CaptainRank`** (1 byte) documents the scale. Its comments give the Rank of each member.

| Value | Member | Value | Member |
|---|---|---|---|
| 0 | CRANK_CAPTAIN | 4 | CRANK_BARON |
| 1 | CRANK_MAJOR | 5 | CRANK_COUNT |
| 2 | CRANK_COLONEL | 6 | CRANK_MARQUIS |
| 3 | CRANK_ADMIRAL | 7 | CRANK_DUKE |

The captain rank sets the ransom, `(rank + 1) * 50 * (1..3)` in OfferRansom, and the reputation reward,
`rank / 2 + 1` in DeliverPirates.

**The bit fields stay `byte`.** I tried `CaptainRank` on rank:3 and `Nation8` on nation:2.
- A prisoner slot is free when the whole byte is 0. The decompiler splits the slot clears and the empty-slot checks
  into per-field operations.
- With enum bases those printed `prisoner->rank = CRANK_CAPTAIN` and `nation != NATION_SPAIN` in 5 places. That
  reads as "make him a captain".
- Value 0 is both "Captain" and "empty", so no member name fixes it.

The field comments name CaptainRank and Nation8 instead. The script rebuilds CaptainId with the same bit positions,
which it checks. Run it after ApplyPrisonerList.java.

### The 'Char' resource (ApplyCharSetup.java)

**`CharSetup`** (82 bytes) is the starting setup, ids 1–22 (`CharId`). It was checked against Char 1 (English
Seahawk: frigate + pinnace, 1000 gold, Captain with England) and Char 17 (John Hawkins: 6 ships, fleet points 34,
day 3241 = 1569).

| Offset | Field | Destination |
|---|---|---|
| +0x00 | `name[20]` | |
| +0x14 | `crew` | gParty.crew; the 13 bytes from crew to shipCount are copied as one block |
| +0x16 | `cannon` | |
| +0x17 | `nation` | Nation8 |
| +0x18 | `gold10` | |
| +0x1A | `foodTons` | |
| +0x1B | `goodsTons` | |
| +0x1C | `cargo2Tons` | |
| +0x1D | `unused1D` | Party.unused0b, 0 in all setups |
| +0x1E | `foodFrac` | |
| +0x1F | `fleetPoints` | |
| +0x20 | `shipCount` | |
| +0x21 | `ships[8]` | Ship → gParty.ships |
| +0x29 | `pad29` | |
| +0x2A | `reputation[5]` | gReputation; the pirates entry is then set to −1 |
| +0x2F | `rank[5]` | Rank → gRank |
| +0x34 | `nationMatrix[4][4]` | gNationMatrix |
| +0x44 | `startPos[4]` | `MapPoint {x, y}`; one picked at random → gParty.x / y |
| +0x4C | `era` | City / Main id |
| +0x4E | `day` | gDay |
| +0x50 | `discontent` | gDiscontent |

The last three are read by ChooseFamousExpedition only.

**Typed:** `ApplyStartingSetup(CharSetup **setup)` and `CharSetup **ChooseStartingSetup(short era)`; Ghidra carries
the type into ChooseFamousExpedition's GetResource result. ApplyStartingSetup now reads:

```
sp = *setup;
BlockMove(&sp->crew,&gParty.crew,0xd);
BlockMove(sp->ships,gParty.ships,8);
BlockMove(sp->reputation,gReputation,5);
BlockMove(sp->rank,gRank,5);
BlockMove(sp->nationMatrix,gNationMatrix,0x10);
gParty.x = sp->startPos[(int)uVar1].x;
gParty.y = sp->startPos[(int)uVar1].y;
```

### The 'Main' resource (ApplyMainTables.java)

**`MainTables gMainTables`** 0x3A4A4 is the 512-byte copy of the current era's 'Main' resource (LoadMainTables; ids 0
and 2..6 = era). The layout is from open_data.md §3, checked against Main 0 (1560).

| Offset | Field | Content |
|---|---|---|
| +0x000 | `speed[8][16]` | signed: [ship type][point of sail ((heading + 8 − wind) >> 4) & 15]; −1 = cannot sail |
| +0x080 | `aiManoeuvre[4][3][3][3]` | battle AI [range][crew][guns][hull] → steering mode 0..2. Range 3 (+0x0D1) is reached only through the unsigned-distance overflow and holds garbage |
| +0x0EC | `unusedEC[12]` | |
| +0x0F8 | `diplomacyVolatility` | 150 in 1560 |
| +0x0F9 | `spanishEmbargo` | 105 in 1560 |
| +0x0FA | `unusedFA[6]` | |
| +0x100 | `nationShips[4][5]` | ShipRecord per Nation8 0..3 |
| +0x18C | `treasureGalleon` | ShipRecord |
| +0x193 | `fortShip` | ShipRecord, filled by AttackTown |
| +0x19A | `tileEffect[16]` | |
| +0x1AA | `coastStartPos[16]` | MapPoint |
| +0x1CA | `unused1CA[54]` | |

**Replaced globals:** the struct replaces the separately typed gNationShipTable, gTreasureGalleon, gFortShip,
gTileEffect, gCoastStartPos, gDiplomacyVolatility and gSpanishEmbargo.
- Their labels remain in the listing, but the code reads the fields: `gMainTables.fortShip.type = 8` (AttackTown),
  `gMainTables.nationShips[gCityNation] + i` (SeaEncounter), `gMainTables.treasureGalleon.gold * 0x14` (SackTown),
  `gMainTables.coastStartPos[i].x` (SetupCoastalBattle), `gMainTables.spanishEmbargo + gRank[0] * 0x19`
  (VisitMerchant).
- ApplyGlobals.java skips those globals once gMainTables is a MainTables.

The engines read Main A5-relative (EngineBlock.mainOfs), so the speed and AI table reads there are unchanged.

### The 'City' resource (ApplyCityResource.java)

**`CityResource gCityData`** 0x39BB2 is the current era's 'City' resource (ids 0 and 2..6 = era). LoadCities copies
0x4BA = 1210 bytes, the size of the largest table.

| Offset | Field | Content |
|---|---|---|
| +0x00 | `treasureFleetRoute[16]` | town indices of the treasure fleet's schedule (InitSchedules, AdvanceTreasureRoute) |
| +0x10 | `silverTrainRoute[16]` | the same for the silver train |
| +0x20 | `cityCount` | records including the 2 Florida Channel waypoints; gTownCount = cityCount − 2 |
| +0x22 | `cities[42]` | `City`, 28 bytes each (ApplyCityStruct.java) |

The resource sizes fit exactly:
- 930 = 34 + 32 · 28 (1560, 1600)
- 1098 = 34 + 38 · 28 (1620)
- 1182 = 34 + 41 · 28 (1640..1680)

Smaller eras leave the rest of the 42 records as they were.

The struct replaces the separate labels gCityHeader, gSilverTrainRoute, gCityCount and gCities. Those stay as
labels, and the code reads the fields:
- `gCityData.cities[i].nation` (TownConquest) and `ShowCityInfo(gCityData.cities + i, …)`;
- `gTownCount = gCityData.cityCount + -2`;
- `gTreasureFleetTown = gCityData.treasureFleetRoute[i]` (InitSchedules).

ApplyCityStruct.java (which still defines `City`) and ApplyGlobals.java leave the block alone once it is a
CityResource.

### The 'PalC' resource (ApplyPalC.java)

A 'PalC' resource holds the colour variants of an Anim picture with the same id (AnimId). It is two `PalCGroup`s back to
back, `{ short count; PalCEntry entries[count]; }`, where `PalCEntry { short index; ushort colours[5]; }` (12 bytes) is a
palette index and its 5 alternative ST colours.
- **Group A** is applied with variantA and **group B** with variantB, by `ApplyPalCVariant` (variant 0 = random 1..5,
  then XBIOS Setcolor).
- **Group B** starts at `&groupA.entries[groupA.count]`. It can be empty: count 0 in map, the two reunions, Spaniard
  and town2.
- **Checked:** the two groups consume each of the 17 files (APIRATES 3, BPIRATES 14) exactly, 16..88 bytes.

**`PalCResource`** models the fixed start: `groupA` is a PalCGroup, whose `entries[1]` stands for the variable list.
Ghidra cannot place groupB at a variable offset; the struct's comment gives its address.

LoadPalC's resource handle is now `PalCResource **res`, so the function reads
`res = (PalCResource **)GetResource(RT_PALC,id); … group = &(*res)->groupA;`. The code computes group B's address
itself, as `group + (count * 6 + 1)` words, and the existing comment explains that.

### Structs for every used resource type (ApplyResourceStructs.java + earlier scripts)

Every resource type the game loads now has a struct. Sizes and layouts were checked against the extracted files in
resources/.

| Resource | Struct | Layout | In memory / typed handle |
|---|---|---|---|
| 'Anim' | `AnimResource` | MPS Labs LZW stream; LZW_Decompress → `AnimPicture` = `AnimResourceHeader` (0x2E) + `groupOffsets[groupCount]` + background + groups | LoadAnimPicture `res` |
| 'MSpr' | `MSprResource` | `BitMap header` (bounds left/top = hotspot, right/bottom = size), `pixels`: height · rowBytes (4 planes), then the mask, height · rowBytes / 4; file size = 14 + 1.25 · rowBytes · height | ShowMSprCentered `res`, FixupMSprBaseAddr(h), `Sprite.res` |
| 'PalC' | `PalCResource` | groupA, then groupB at `&groupA.entries[groupA.count]` | LoadPalC `res` (ApplyPalC.java) |
| 'CStr' | `CStrResource` | one NUL-terminated string | GetCStr `res` |
| 'CSt#' | `CStListResource` | `short count` + count NUL-terminated strings | FormatIndString `res` |
| 'Char' | `CharSetup` | 82 bytes | ApplyStartingSetup / ChooseStartingSetup (ApplyCharSetup.java) |
| 'City' | `CityResource` | routes, cityCount, City[42]; 1210 bytes copied | `gCityData` (ApplyCityResource.java) |
| 'Main' | `MainTables` | 512 bytes | `gMainTables` (ApplyMainTables.java) |
| 'Data' 0 | `IntroScriptResource` | `schar code[268]`: 17 scripts, each ended by 0xFF | RunIntroScript `res` |
| 'Data' 1 | `FencingMoveTable` | 1024 bytes | `gFencingMoves` (ApplyFencingMoves.java) |
| 'Data' 2 | `HiddenSitePointsResource` | `MapPoint points[112]` (224 bytes, BPIRATES.REZ) | AddTreasureMapPiece `res` |
| 'Data' 3 | `MapBlocksResource` | `blocks[256][8]` (2048 bytes) | copied to `gMapBlocks` |
| 'Data' 4 | `MapBlockGridResource` | `grid[25][40]` + 24 unused (1024 bytes) | copied to `gMapBlockGrid` |
| 'Font' 16 | `MapFontResource` | `MapTileBitmap tiles[72]` (2304 bytes) | copied to `gMapTiles` |

**Variable-length types:** the variable parts (CStr, CSt#, MSpr, Anim, the PalC groups) are modelled as a fixed
start plus a 1-element array, which stands for the variable data.

**Types without a typed handle:** LoadMapData loads Font 16 and Data 1, 4 and 3 through one shared local, so it keeps
`Handle`. Their resource structs (MapFontResource, MapBlockGridResource, MapBlocksResource) document the files, and
the destination globals carry the matching array types.

**What changed in the decompile:**
- FormatIndString: `index < (*res)->count`, `s2 = (*res)->strings`.
- SpriteSetImage: `(s->image).baseAddr = (*s->res)->pixels`, `rowBytes = (*s->res)->header.rowBytes`.
- FixupMSprBaseAddr: `(*h)->header.baseAddr = (*h)->pixels`.
- AddTreasureMapPiece still indexes the points as bytes, `(&(*res)->points[0].x)[ofs]`, because the code computes a
  byte offset.

### AnimResourceHeader fields (ApplyAnimHeaderFields.java)

The two unnamed fields of `AnimResourceHeader` were checked on all 65 decompressed Anim resources (APIRATES 7,
BPIRATES 58), using tools/mpslzw.py.

| Offset | Field | Was | Content |
|---|---|---|---|
| +0x28 | `planeCount` | field_28 | 4 in every file. That is the number of bit planes DecodePackBitsPlanarBitmap always decodes. The code never reads it, so the name rests on the data. |
| +0x2A | `maxGroupFrames` | field_2a | equal to the `frameCount` of the largest AnimGroupHeader in 65 of 65 files: 1 for the portraits and single-frame scenes, 7 for TOWN3 (one group of 7), 8 for TAV and CREW. LoadAnimPicture copies it to `gAnimMaxGroupFrames` 0x3A6A4 (was gAnimHeaderField2a), which nothing reads. |

Full header: magic 'CA', width (144), height (112; 111 for CREW), backgroundOffset, palette[16], planeCount,
maxGroupFrames, groupCount. ApplyAnimGroups.java defines the same names. The rename is a separate script, because
re-running ApplyAnimGroups would reset LoadAnimPicture's later signature (AnimId, the typed resource handle).
ApplyAnimGroups.java also had a broken string literal at line 111 (a sentence spliced after the closing `");`), so it
did not compile; that is fixed.

### AnimGroupHeader and the group record (ApplyAnimGroupHeader.java)

The animation group record at `AnimPicture + groupOffsets[i]` was checked on all 65 Anim resources.

| Offset | Field | Content |
|---|---|---|
| +0 | `frameCount` | 1..8 frames; 0 makes LoadAnimPicture stop |
| +2 / +4 | `width` / `height` | the frame bitmap size in pixels (3..144 × 1..59) |
| +6 / +8 | `x` / `y` | position of the frames inside the 144 × 112 picture (x 0..136, y 0..105) |
| +10 | `speed` | 10..250, added to `AnimGroup.accum` on each animation tick (AnimateScenes runs at most every 6th VBL); a script step runs each time accum passes 255 |
| +12 | `scriptLen` | Pascal length of the animation script |
| +13 | `script` | scriptLen characters, plus a pad byte when scriptLen is even, so the offsets start on an even address |
| then | `frameOffsets[frameCount]` | ushort offsets of the PackBits frame bitmaps from the start of the decompressed picture (`DecodePackBitsPlanarBitmap(data + frameOffsets[i], width, height)`) |

**The script language (RunAnimScript):**
- a letter draws frame `(c & 0x1F) − 1` and ends the step;
- digits N make the next command run N times;
- `( … | … :N )` picks a weighted random alternative;
- `> < _ ^` scroll the group;
- NUL restarts the script.

For example, TAV's first group has 5 frames of 29 × 24 at (102, 6), speed 250, and the script `10a5cd15e5e90e60ed30a5b10c`.

**Types:**
- `AnimGroupHeader` stays 12 bytes, because ParseAnimGroupHeader copies exactly 12 bytes into a local. Its fields now
  carry these comments.
- **`AnimGroupData`** (header + scriptLen + script) models the whole record, with the variable parts as 1-element
  arrays.
- The older field comments in ApplyAnimGroups.java now say "every 6th VBL" instead of "every 5 VBLs".

### AnimGroup fields (ApplyAnimGroupFields.java)

All 15 fields of `AnimGroup` (0x13C bytes, `gAnimGroups[30]`) were checked against every user: ParseAnimGroupHeader,
AnimateScenes, RunAnimScript, DrawAnimFrame, StopAnimsInRect, and the command handlers. The handlers are the cases
of a compiled switch (anim.c) whose table `gAnimCmdTable` (0x2365C..0x2388B) Ghidra cannot follow, so I read them in the listing.

| Offset | Field | Behaviour |
|---|---|---|
| +0x00..+0x06 | `x`, `y`, `width`, `height` | the frames' box: position inside the picture (DrawAnimFrame draws at gScenePosH/V + x/y) and size |
| +0x08 | `running` | 1 = animated; AnimateScenes steps only these. StopAnimsInRect sets 0 when a rect overlaps the box |
| +0x0A | `scrollH` | wrap-around offset 0..width − 1: `>` subtracts 1 (wrapping to width − 1), `<` adds 1 (wrapping to 0) |
| +0x0C | `scrollV` | the same with height: `_` −1, `^` +1. While either scroll offset is non-zero, DrawAnimFrame draws the frame rotated in 4 CopyBits pieces |
| +0x0E / +0x10 | `speed` / `accum` | AnimateScenes (every 6th VBL): accum += speed; above 255, accum −= 256 and one RunAnimScript step runs (at most one per tick) |
| +0x12 | `firstFrame` | frame n = `gAnimFrames[firstFrame + n]`; [0] is the background |
| +0x14 | `unused14` | cleared by ParseAnimGroupHeader; no reader, not even in the assembly handlers |
| +0x16 | `level` | `(` nesting depth, 0..19 and not checked: `(` +1, `)` / `|` −1, NUL → 0. RunAnimScript keeps it in D4 and stores it back after each step |
| +0x18 | `repeat[20]` | per level, the remaining repeats. Digits N store N − 1. A step re-runs `pos[level]` while repeat > 0, decrementing it; `)` jumps back to the `(` while repeat > 0, else skips past the matching `)`. ParseAnimGroupHeader sets repeat[0] = 1, so the first step runs position 0 |
| +0x2C | `pos[20]` | per level, the script position: the frame letter last drawn (the next step resumes after it), or for an outer level the `(` that opened the inner one |
| +0x40 | `script[252]` | the NUL-terminated script, copied without a length check |

**The `(` handler:** it records the position of the `(`, sums the `:N` weights of the alternatives (1 each without a
weight), takes `Random() % sum`, and continues at the chosen alternative. NUL resets level, `pos[0]` and `repeat[0]`
to 0 and restarts the script. Only comments changed, so the decompiled C is the same.

### Sprite fields (ApplySpriteFields.java)

All 11 fields of `Sprite` (0x4E bytes, `gSprites[16]`: slots 0–7 are attachments, 8–15 are actors) and the 6
`SpriteFlags` members were checked against InitSprites, EraseSprites, SpriteSetImage, SpriteRelease,
SpriteSetPosition, DrawSprites, AnimateSprites, ShutdownSprites and SpriteUpdateAttachment.

| Offset | Field | Behaviour |
|---|---|---|
| +0x00 | `flags` | SpriteFlags, see below |
| +0x02 | `image` | BitMap into the MSpr pixels: rowBytes from the resource, bounds 0, 0, width, height |
| +0x10 | `mask` | the 1-plane mask after the image. Its rowBytes is set to the image's, although the mask rows are rowBytes / 4 wide; harmless, because DrawMaskedBitmap takes only the base address |
| +0x1E | `save` | background save buffer, NewPtr(0x48) for slots 0–7 and NewPtr(0x200) for 8–15. rowBytes and bounds come from image; the sprite size is not checked against the buffer |
| +0x2C | `res` | the locked 'MSpr' handle. SpriteRelease only clears the flags, so the resource stays locked and loaded |
| +0x30 | `dest` | screen rect: position + hotspot, plus size, clipped to gSpriteClip. DrawSprites saves the offscreen there into `save`, EraseSprites copies it back; tint and frame use it |
| +0x38 | `dirty` | rect copied to the screen: SpriteSetPosition unions the new dest into it, so it also covers the old dest. DrawSprites copies it (unless gSpriteFullCopy) and resets it to dest |
| +0x40 | `hotspot` | the MSpr bounds' top-left |
| +0x44 | `drawRect` | the unclipped screen rect. DrawSprites passes it as a `Point *`. This port's Rect starts left, top and its Point is h, v, so that gives the draw position. The SPR_FRAME box starts here and is 24 pixels wide |
| +0x4C / +0x4D | `tint` / `tintTo` | after drawing, `RecolorRect(dest, tint − 1, tintTo)`; tint 0 = none |

**How AnimateSprites sets the tint from `gSpriteAttr`:**

| Scene mode | Bit 0x40 | Bit 0x80 | Neither bit |
|---|---|---|---|
| 0 | colour 3 → 0 | colour 0 → 13 | keeps the previous tint |
| 1 | 6 → 4 | 10 → 4 | clears the tint |
| 2 | 3 → 0 | – | clears the tint |

**SpriteFlags:**

| Flag | Meaning |
|---|---|
| SPR_LOADED | an MSpr is loaded |
| SPR_VISIBLE | draw it. SpriteSetImage sets it; AnimateSprites clears it while the actor's x or y is 0 |
| SPR_DRAWN | drawn into the offscreen with its background in save; EraseSprites restores the background and clears it |
| SPR_DIRTY | `dirty` must still go to the screen |
| SPR_XOR | gSpriteAttr 0x01, the xorMode of DrawMaskedBitmap |
| SPR_FRAME | gSpriteAttr 0x08: a colour-15 box, 24 pixels wide |

Only comments changed, so the decompiled C is the same.

### SoundChannel fields (ApplySoundChannelFields.java)

All 18 fields of `SoundChannel` (0x50 bytes, `gSoundChannels[3]` = PSG channels A, B, C) were checked against
StartChannelSound, SoundUpdateChannel (called every 60 Hz tick), ParseSoundCommands, ChannelMidiNoteOff, MidiSend3
and ClearSoundChannels.

| Offset | Field | Behaviour |
|---|---|---|
| +0x00 / +0x02 | `midiNote` / `midiVelocity` | bytes 0..2 are the MIDI message MidiSend3 sends: status, key, velocity. A note word with bit 15 set is stored here with velocity 0x4000 (note on). It is sent again with velocity 0 at `midiOffTime` and by ChannelMidiNoteOff (SoundOff); a new note sends no note-off for the previous one. ChannelMidiNoteOff acts only while bit 15 is set and does not clear it |
| +0x04 | `pitchSlide` | FFFF s / FFFE: added to the tone period on every tick except the one that starts the next note |
| +0x06..+0x0C | `volStep`, `volStepPerNote`, `volStepCount`, `volStepPeriod` | FFFD p d: every p ticks (Count counts down and reloads from Period), volume += volStep, masked to 4 bits, so it wraps. volStep is reset to volStepPerNote at each note. FFFC clears volStep only. FFC0 clears volStep but not volStepPerNote, so the step returns at the next note |
| +0x0E..+0x12 | `noiseStep`, `noiseStepCount`, `noiseStepPeriod` | FFFB p d / FFFA: the same for the noise period, register 6 & 0x1F |
| +0x14 / +0x16 | `loopCount` / `loopStart` | FFF9 n: n = 0 marks loopStart. Otherwise the section from loopStart plays n + 1 times: the first FFF9 sets loopCount = n and jumps back, later ones count down. Then loopStart moves past the FFF9. StartChannelSound and FFC0 also set loopStart |
| +0x1A / +0x1E | `dataPtr` / `dataStart` | the next data word / the start of the data; FFC0 restarts at dataStart |
| +0x22 | `volume` | FFE0 v: written to register 8 + channel at each note; FFDE (hardware envelope) sets it to 16 |
| +0x24 | `midiOffTime` | FFF8 t: the MIDI note off goes out when ticksLeft reaches t |
| +0x26 | `ticksLeft` | ticks left in the current note; 0 = idle. StartChannelSound sets 1, so the next tick reads the data |
| +0x28 | `unused[40]` | only ever cleared: at the end of a channel (all 40 words) and by ClearSoundChannels |

Only comments changed, so the decompiled C is the same.

### VoyageState: the remaining bytes (ApplyVoyageStateFields.java)

ApplyVoyageState.java had left 52 bytes of `VoyageState` (0xA0, `gVoyageState` 0x3D5B2) undefined. Two searches
checked them:
- every `(d,An)` displacement in MapVoyageEngine, MapEngine*, MapFind*, MapToScreen*, SailVoyage and the functions
  taking a `VoyageState *`;
- every absolute or A5-relative reference to 0x3D5B2 + offset.

The only other users are whole-block operations: ClearGameState's clear, and the block copies in SailVoyage,
WriteSaveGame and ReadSaveGame.

**Result: one real field.** `+0x78 Point mouseCenter`
- MapVoyageEngine sets it to (h 160, v 100), then calls GlobalToLocal and SetMousePosition when it resumes with the
  party ashore. That is the same screen centre InitBattleStruct uses.
- It sits inside the 0x18-byte storm-record copy (+0x68..+0x7F). Past stormX / stormY, the code never reads those
  bytes.
- The decompile now reads `block->mouseCenter.h = 160; block->mouseCenter.v = 100;` instead of `field_0x78`.

**Unused, now named as such:**

| Offset | Field |
|---|---|
| +0x00 | `unused00` |
| +0x36 | `unused36` |
| +0x40 | `unused40[4]` |
| +0x48 | `unused48[6]` |
| +0x56 | `unused56[4]` |
| +0x5C | `unused5C[4]` |
| +0x6C | `stormRecRest[12]` |
| +0x7C | `stormRecRest2[4]` |
| +0x82, +0x88, +0x8C, +0x98 | the engine-block tail slots the voyage engine never sets or reads (ship record / move table in the other engines) |

**Note on Point and Rect:** this port's `Point` is `{h, v}` and its `Rect` is `{left, top, right, bottom}`, x first in
both. The Sprite comment about `(Point *)&drawRect` was reworded to match; the behaviour it describes was right.

### EngineBlock (ApplyEngineBlockFields.java)

`EngineBlock` (0xA0 bytes) is the common view of the four engine blocks that InitBattleStruct prepares: VoyageState
(gVoyageState), SeaBattleBlock, LandBattleBlock and MeleeBlock.
- InitBattleStruct clears all 0x28 longs, except for gVoyageState, and fills the shared tail.
- Each engine then reaches its data A5-relative through these offsets.

**The slots** were checked with a scan of every `(d,An)` access in the engine functions (SeaBattle*, InitBattleShips,
LandBattle*, Melee*, MapVoyageEngine, MapEngine*, SailVoyage, SetupCoastalBattle …).

| Offset | Field | Use |
|---|---|---|
| +0x00 | `engineData[0x20]` | the engine-specific part (0x80 bytes, typed as longs because InitBattleStruct clears it one long at a time; a byte array made the decompiler split each clear into 4 byte stores); see the four block structs |
| +0x80..+0x96 | mainOfs, spriteFrameOfs, moveHistoryOfs, resultOfs, citiesOfs, skill, partyOfs, hiddenSitesOfs | the shared tail InitBattleStruct sets (defined before) |
| +0x98 | `engineOfs98` | sea battle only: enemyShipOfs (gEncounterShip − A5). SeaBattle writes it, InitBattleShips reads it |
| +0x9C | `engineOfs9C` | sea battle: panelOfs (&gSeaPanelLayout − A5); melee: moveTableOfs (&gFencingMoves − A5) |
| +0x9E | `engineOfs9E` | voyage: mainOfs2 (Main − A5). SailVoyage sets it, MapVoyageEngine reads it |
| +0x82, +0x88, +0x8C..+0x8F, +0x9A | `unused…` | not used by any engine |

The per-engine structs already name +0x98 / +0x9C / +0x9E for their own engine. EngineBlock names them neutrally,
because their meaning depends on the engine.

### SeaBattleBlock: the remaining bytes (ApplySeaBattleBlockFields.java)

The bytes of `SeaBattleBlock` (0xA0) that were still undefined were checked in three ways:
- every `(d,An)` displacement (A0..A5) in SeaBattle*, SeaBattleStep (the engine), InitBattleShips and StartSeaBattle;
- every `(A3)` / `(A3)+` / `-(A3)` / `movem` in those functions;
- the callers' stack blocks (`SStack_b6` in AttackTown and the encounter path).

The only hits at these offsets were `ShipRecord.nation` reads (`+1` of gEncounterShip through A0), not the block.
AttackTown reuses the same stack block as a `LandBattleBlock` for the land assault.

**All unused, now named as such:**

| Offset | Field |
|---|---|
| +0x00 | `unused00` |
| +0x1C | `unused1C` |
| +0x4C | `unused4C[8]` |
| +0x5C | `unused5C` |
| +0x82, +0x88, +0x8C, +0x9A | the tail slots no engine uses |
| +0x9E | `unused9E`: the voyage engine's mainOfs2, not used by the sea battle |

**Comments added to four named fields:**
- `playerShotY`, `enemyShotX` and `enemyShotY`: broadside positions.
- `enemyShotDir` = `enemyHeading ± 64`, while `playerShotDir` = `((playerHeading + 8) & 0xF0) ± 64`. The player's
  heading is rounded to a multiple of 16 first and the enemy's is not, as the code at 0x29C86 and 0x2A4FE shows.

### LandBattleBlock: the remaining bytes (ApplyLandBattleBlockFields.java)

The bytes of `LandBattleBlock` (0xA0) that were still undefined were checked against two sets of accesses:
- every `(d,An)` displacement (A0..A5) and every `(A3)` / `(A3)+` / `-(A3)` in LandBattle*, LandBattleStep,
  LandBattleInitSelection, SetupCoastalBattle (which keeps the block in A5), DrawLandBattlePanel and
  UpdateLandBattlePanel;
- the callers' stack blocks.

**The hits at these offsets all belong to other pointers:**
- `gThePort->fgColor` (+0x12, A0 = gThePort in LandBattle);
- `gCurrentCity->nation` / `y` (+3 / +2);
- DrawLandBattlePanel's parameter, which is `&block->musketsXP`; its `+2` is musketsXE = musketsXP + 160.

AttackTown uses one stack block for both phases: as a SeaBattleBlock for the approach, then as a LandBattleBlock for
the assault.

**All unused, now named as such:**

| Offset | Field |
|---|---|
| +0x02 | `unused02` |
| +0x10 | `unused10[4]` |
| +0x1A | `unused1A[4]` |
| +0x38 | `unused38[6]` |
| +0x4C | `unused4C[10]` |
| +0x58 | `unused58` |
| +0x78 | `unused78[8]`, after the 16-byte `unit` copy |
| +0x82, +0x88, +0x8C | tail slots no engine uses |
| +0x98 | `unused98[8]`: the sea battle's / voyage's tail slots, not used here |

`garrisonY` got a comment: the town / garrison position y (setup: town map y, then centre tile << 5).

### MeleeBlock: the remaining bytes (ApplyMeleeBlockFields.java)

The bytes of `MeleeBlock` (0xA0) that were still undefined were checked against two sets of accesses:
- every `(d,An)` displacement (A0..A5) and every `(A3)` / `(A3)+` / `-(A3)` in Melee*, MeleeStep (the engine),
  MeleeSetup, MeleeInitPositions and Duel;
- Melee's stack block (`MeleeBlock block`), which the code uses through named fields only.

The only hit at these offsets, `pea (0x1,A0)` in Melee, is a computed string pointer, not the block. Every named field
already had a comment.

**All unused, now named as such:**

| Offset | Field |
|---|---|
| +0x00 | `unused00` |
| +0x1C | `unused1C` |
| +0x30 | `unused30[4]` |
| +0x44 | `unused44[12]` |
| +0x56 | `unused56[18]` |
| +0x6E | `unused6E` |
| +0x7A | `unused7A` |
| +0x82, +0x88, +0x8C | tail slots no engine uses |
| +0x98 | `unused98[4]`: the sea battle's enemyShipOfs and a free slot |
| +0x9E | `unused9E`: the voyage engine's mainOfs2 |

All four engine blocks (VoyageState, SeaBattleBlock, LandBattleBlock, MeleeBlock) and the common EngineBlock view are
now defined byte for byte.

### Party fields (ApplyPartyFields.java)

`Party` (28 bytes; `gParty` 0x38010 and `gOtherParties[3]`) already had all 19 fields named and commented. This pass
verified them and made one change.

**`morale` (+0x10) is now `sbyte` (signed).** ComputeMorale sets it monthly to
`int(2 · √(gold10 / crew)) − gDiscontent + 4 − gDifficulty`, and every reader treats it as signed:
- AdvanceDays, monthly at sea: below −3 a **mutiny** (a third of the crew leaves, a duel on deck, fame − 4), below 0
  the sailing master's warning;
- LeaveTown: `(3 − morale) · crew / 15` men desert;
- the status word: `CSt#10[clamp(morale / 4 + 1, 0, 3)]`;
- the melee: `moraleP = rnd(3) + morale / 2 + 3`.

**`unused0b`, `unused0f`, `unused11` and `unused12` stay unused.** These accesses were checked:
- absolute references to gParty / gOtherParties[n] + offset;
- A5-relative accesses (&gParty = A5 + 0x2F4);
- accesses through `partyOfs` (0x2F3 = &gParty − 1 − A5).

The apparent hits resolve to other fields:
- VisitMerchant's `andi.b #0xF` at `0x38022 + n` is `ships[n − 1]` with a 1-based n. That is the repair, which
  clears the damage nibble.
- MapEngineInitPosition reads `+0xF` (= shipCount) and `+0x13 + i` (= ships[i − 1]) through partyOfs.
- RejoinParty's `(0x13,A5,D6)` is `ships[i]` off a gOtherParties base.

### City fields (ApplyCityFields.java)

`City` (28 bytes) already had all 13 fields named, and the `CityFlags` enum is complete. Checking the users of each
field refined three comments.

**`daughter`:**
- **Randomising:** NewGovernor (unless she is married to the player), SackTown and InitNewCareerRandomState set the
  low nibble to `XbiosRandom() & 0xF`.
- **Bits 2–3 are her class 0..3** (`(d & 0xC) >> 2` in GovernorsDaughter). The class sets:
  - the picture: `ANIM_DAUGHT1 + class`;
  - the courtship chance: its divisor is `class + 1`;
  - the suitor's captain id for the duel: `class · 2 + 1 + nation · 0x20 + (town & 3) · 8`;
  - `gMarried = class + 1`.
- **Bits 0–1** are randomised but never read.
- **0x40 married to the player and 0x80 informant** are both set by GovernorsDaughter.
- **A visit happens only when `(d & 0xE0) == 0`.** Bit 0x20 is part of that test, but nothing ever sets it.

**`forts`:** 0 none, 1 "One fort", n "%s forts". AttackTown's fort ship gets `(forts & 7) · 12` guns.

**`villainPresent`:** 0 / 1, set by MoveVillains on the town an evil Spaniard moves into and cleared on the town he
leaves (creation and a flee from CheckEvilSpaniardInTown do not update it). A land fight adds `villainPresent · 128`
defenders.

The script must run after ApplyCityStruct.java, which rebuilds the `City` type. Only comments changed, so the
decompiled C is the same.

### Villain fields (ApplyVillainFields.java)

`Villain` (8 bytes, `gVillains[4]`) was already fully named. Its users were re-checked: LostRelativeNews (creation),
MoveVillains, CheckEvilSpaniardInTown, InquireAboutVillains, the ship's log (event 9: `town | villain << 6`),
SearchForTreasure (reset), ClearGameState and the save game.

**Lifecycle:**
- **Creation:** LostRelativeNews makes a villain only while slot 3 is free, so there are at most 4. It sets
  nationPlus1 = 1, town = a random Spanish town, an empty trail (gTownCount + 1), `id = free group · 8 + rnd(8)` and
  unused2 = 6.
- **Reset:** a duel won in CheckEvilSpaniardInTown frees that villain (`nationPlus1 = 0`). A rescued relative
  (SearchForTreasure) frees all four and empties their town and trail.

**Quirk:** creation does not set the start town's `City.villainPresent`; only MoveVillains does, when the villain
moves. Until his first move, that town does not get the +128 land-fight defenders. CheckEvilSpaniardInTown still finds
him through `town`. This adds to the earlier BUG, where villainPresent of a town stays set.

The comments on nationPlus1, id and town now include this. Only comments changed, so the decompiled C is the same.

### ShipRecord fields (ApplyShipRecordFields.java)

`ShipRecord` (7 bytes) is used in `MainTables.nationShips[4][5]`, `treasureGalleon`, `fortShip` and as
`gEncounterShip`. Its fields were checked against every user: SeaEncounter, AttackTown, InitBattleShips (the engine,
through SeaBattleBlock.enemyShipOfs), CaptureShip, SackTown, the melee setup and the sea-battle panel.

| Field | Use |
|---|---|
| `type` | ship type 0..7, the speed-table row (SeaBattleBlock.enemyType); ShipTypeName gives the CSt#11 name. 8 = the fort (AttackTown, named CSt#11[9]). It stays `byte`, because the `ShipType` enum's 8 is the display index SHIP_FAST_GALLEON |
| `nation` | Nation8, 4 = pirate; becomes gCityNation in SeaEncounter |
| `crew` | battle crew `((|town attitude| & ~1) + crew / 4) · 4` (InitBattleShips). After a capture: food loot `crew + rnd(crew)` and the men who may join, `rnd((fame + 5) · crew / 10)`. Fort: `(soldiers10 + 1) / 2` |
| `guns` | battle guns `(|town attitude| & ~1) + guns`. Fort: `(forts & 7) · 12` |
| `quality` | 3..9, becomes enemyQuality (reload `0x90 − 8 · quality`). Above 5, a hunter or warship: it attacks if your reputation with its nation is below 0, and beating it gives +1 extra morale. Melee `moraleE = quality − damage / 16`. Fort 0 |
| `gold` | capture gold loot `rnd % (((prosperity + 64) >> 4) · gold)`. SackTown adds `treasureGalleon.gold · 20` when it takes the treasure fleet **or the silver train**, so the silver train reuses the galleon's value; either one also ends its route (position 16) |
| `cargo` | capture loot of goods and second cargo: `(rnd16 · rnd16 >> 16) · cargo >> 16` each, skewed low |

Run this after ApplyGlobals.java, which defines ShipRecord. Only comments changed, so the decompiled C is the same.

### Mission fields (ApplyMissionFields.java)

`Mission` (5 bytes, `gMission` 0x3D5A4) was checked against every user: Missions (offer and reward, in
VisitGovernor), MissionReached, VisitTavern, SeaEncounter, SackTown, ShowPartyStatus, TownConquest / TownEvent and
ClearGameState. The save game writes 8 bytes from it, including the 3 bytes after it.

**`MissionType type`** (new 1-byte enum):

| Value | Member | Mission |
|---|---|---|
| 0 | MISSION_NONE | |
| 1 | MISSION_LETTER | a letter to the cousin, in a neutral town |
| 2 | MISSION_DOCUMENTS | secret documents to the half-brother, in an enemy town |
| 3 | MISSION_PIRATE | catch the pirate off a friendly or own town, not an overland one |
| 4 | MISSION_RESCUE_SON | free the governor's son from an enemy town |
| −1, −2, −4 | MISSION_LETTER_DONE / DOCUMENTS_DONE / SON_RESCUED | done, report back |
| −3 | MISSION_PIRATE_CAUGHT | the pirate is a prisoner; ShowPartyStatus lists him |

**The mission's lifecycle:**
- **Offer:** `type = rnd(5) + 1`, offered only when `type ≤ gReputation[nation] / 4`, `type ≠ 5` and the town's
  attitude is ≥ 0. So 5 never comes up (that visit offers nothing), and higher missions need more reputation. The
  target town is picked by its relation to the governor's nation (10 tries).
- **Reached:** 1 and 2 in the target town's tavern, 3 when meeting the pirate's ship there (a pirate-flagged ship from
  `nationShips[nation]`), 4 by sacking the town. MissionReached shows CStr 330 + type and logs it; then `type = −type`.
- **Report back to `fromTown`:**
  - done: reputation + 1, and `fromTown.attitude += type`;
  - not done: "I am disappointed", reputation − 1, attitude − 1, and the mission is cancelled.
  - Either way, type becomes 0.
- **BUG:** when you report a completed mission, type is already negative, so the governor town's attitude
  **drops** by 1..4 instead of rising. The effect is confirmed: `Missions` 0x1366E does `fromTown.attitude += gMission.type`
  in the `type < 1` branch, after `MissionReached` 0x19A22 has set `type = −type`. That it is unintended is inferred:
  the same branch says "I am greatly pleased" and gives reputation + 1, and a failure costs only 1.

**The other fields:**
- `fromTown`: the governor's town; TownConquest / TownEvent leave it alone while a mission runs.
- `targetTown`: the town to reach.
- `nation`: the governor's nation.
- `pirate`: `0x80 | nation << 5 | rnd(4) << 3`, a CaptainId with the pirate flag, the nation and a name; it becomes
  gEncounterCaptain at the target.

The decompile now reads, e.g., `gMission.type == MISSION_PIRATE_CAUGHT` and `(gMission.type == MISSION_LETTER) ||
(gMission.type == MISSION_DOCUMENTS)`.

### LandUnit flags (ApplyLandUnitFields.java)

`LandUnit` (16 bytes, `gLandUnits[8]`, with LandBattleBlock.unit as the work copy) already had all 8 fields named and
commented, matching land_and_melee.md's unit-record table. This pass gives `flags` a type: the new 2-byte enum
**`LandUnitFlags`**.

| Member | Value | Meaning |
|---|---|---|
| LU_NONE | 0 | dead / empty slot |
| LU_PIRATES | 1 | the player's men (units 1–3), musket factor 10..15 |
| LU_INFANTRY | 2 | defending infantry, musket factor (gDifficulty + 1) · 2 + rnd(6) |
| LU_FORT | 3 | the fort garrison: FORT sprite, always visible, never dies, damage against it / 4 |
| LU_CAVALRY | 4 | unit 4: no muskets, strength × 4, +4 speed on clear ground |
| LU_TYPE_MASK | 7 | bits 0–2 |
| LU_MERGE_MASK | 0x70 | bits 4–6: the unit to merge into on arrival (`garrisonUnit << 4`) |
| LU_VISIBLE | 0x80 | bit 7 |

LandBattleStep and SetupCoastalBattle now read, for example, `((block->unit).flags & LU_TYPE_MASK) == LU_FORT`,
`flags | LU_VISIBLE`, `flags & LU_MERGE_MASK`, and `flags = LU_PIRATES` / `LU_INFANTRY` / `LU_CAVALRY` / `LU_FORT`.

Where the code tests bit 2 directly, the decompile shows `flags & LU_CAVALRY`. That is accurate, because cavalry is
the only type with bit 2 set. The masked merge-target store `flags & 0x8F` stays hex, because bit 3 is not a member.

### MeleeRecord fields (ApplyMeleeRecordFields.java)

`MeleeRecord` (12 bytes) was already fully named and has the `MeleeMode` enum. Its comments were refined from every
builder (AttackTown, Boarding, Duel, and CheckQuizAnswer for the intro fight; the mutiny duel goes through Duel) and
from the consumers Melee and MeleeSetup.

**The morale fields are per-man strength factors.** MeleeSetup splits a fixed 47 balance points:

```
playerPoints = 8 + 31 · menP·moraleP / (menP·moraleP + menE·moraleE)
enemyPoints  = 47 − playerPoints
```

| Builder | menP / moraleP | menE / moraleE | opponent / nation / skill / mode |
|---|---|---|---|
| AttackTown | crew − crewElsewhere (only the flagship after a fort battle) / rnd(3) + morale/2 + 3 | soldiers10·10 + 5 / forts + 5 | 4 / gCityNation / 0 / crew; afterwards soldiers10 = (menE + 9) / 10 |
| Boarding | crew on the flagship / 7 − playerDamage/16 | enemyCrew / quality − enemyDamage/16 | named captain: its CaptainId / NATION_NONE / (id & 7)/3, or 1 for a pirate; otherwise 4 / the ship's nation / 0 — crew |
| Duel | 1 / 9 | 1 / 9 | from the caller / duel |
| Intro (quiz) | 100 / 32 right, 10 / 16 wrong | 20 / 16 right, 200 / 32 wrong | 3 / 5 (unknown) / 0 / intro |

**Afterwards, Melee:**
- A crew fight writes the losses back: `gParty.crew −= menBefore − menP`.
- A lost crew fight leads to CapturedByEnemy.
- A lost duel leaves you "disgraced", with gFame = −1.

**Naming the opponent:** with `nation == NATION_NONE`, the opponent is a named captain (FormatCaptainName). His rank
word is dropped unless he is a pirate.

**`skill`** becomes InitBattleStruct's level: `MeleeBlock.skill = clamp(skill + gDifficulty − (fencing special), 0, 4)`.

Only comments changed, so the decompiled C is the same.

### VisitMerchant locals (ApplyVisitMerchantLocals.java)

`void VisitMerchant(void)` 0x10602 (game_rules.md 1.1 and 1.3). Its stack locals are now typed:

| fp offset | Local | Use |
|---|---|---|
| −0x6A | `ushort amounts[5]` | TradeScreen amounts: 0 merchant gold10 (stock × 15, at most 2500, or gMerchantGold), 1 food, 2 goods, 3 cargo2, 4 cannon (always 0, so the town sells none). Ghidra had split off [4] as its own local. |
| −0x60 | `ushort prices[8]` | First ShipPriceList's per-ship sale or repair prices (up to 8 ships), then the 5 trade prices |
| −0x50 | `char message[64]` | The shipwright's "sold" / "repaired" text (CStL 0x88, entries 5 and 6) |
| −0x10 / −0xE / −0xC | `damagedShips`, `choice`, `menu` | Repair count, the 1-based menu pick, the ShipPriceList handle |
| −0x8 | `double priceBase` | prosperity × (6 + \|6 − gMonth\|) / 6 |
| register | `ushort goldBefore` | gold10 before TradeScreen. A change of more than 20 sets prosperity = min(255, prosperity × 19 / 20 + 12). |

- `ShipPriceList(short mode, long)` is now `Handle ShipPriceList(short mode, ushort *prices)`, so the calls read `ShipPriceList(0, prices)`.
- **The remaining `undefined2` uVar9..16** are halves of doubles that are pushed on the stack and then consumed after another MWC float helper call (dicvt / ducvt / dl* / dr*), for example `drdiv(x, (double)CONCAT62(...))`. They are a decompiler artifact, not variables. A test that switched the helpers to plain `__stdcall` (since rolled back) made it worse: `extraout_D0` / `D1` pieces everywhere. So the helpers keep their custom D0:D1 storage.

### EngineBlockU (ApplyEngineBlockUnion.java)

`union EngineBlockU` (0xA0 bytes) has five members: `common` (EngineBlock), `voyage` (VoyageState), `sea` (SeaBattleBlock),
`land` (LandBattleBlock) and `melee` (MeleeBlock).

- **Where it is used:** only AttackTown 0x10FC0 shares one buffer between engines. Its local `block` (fp−0xB2) is the
  fort's sea battle when you come by ship, and the land battle when you come on foot. The code now reads
  `StartSeaBattle(&block.sea, 1, 0)`, `block.sea.enemyCrew`, `SetupCoastalBattle(&block.land, 0)` and
  `LandBattle(&block.land)`, with no casts.
- **Everywhere else** each function sees only its own engine and keeps the specific type:
  - Melee has a `MeleeBlock` local.
  - SeaBattle calls `SetupCoastalBattle((LandBattleBlock *)block, 1)` on its own block, only to draw the coast.
  - gVoyageState is a global.
- **AttackTown's other locals:**
  - `crewElsewhere`: the fort battle's `block.sea.crewElsewhere`, the crew not on the flagship. The flagship holds at
    most (type + 2) × 32.
  - `soldiers10`: the garrison, + 10 each for the silver train and the treasure fleet, capped at 255.
  - `message` (CStrId) and `picture` (AnimId): what is shown before the melee.
  - `unused12`: set to 0 and never read.
- **Correction:** the town melee's `menP = crew − crewElsewhere`, not "crew − losses at sea". After a fort battle only
  the flagship's men storm the town. By land, or against a town without forts, crewElsewhere is 0 and all your men
  fight. The MeleeRecord.menP comment (ApplyMeleeRecordFields.java) and game_rules.md are fixed.

### Retire and RetirementReport locals (ApplyRetireLocals.java)

Both functions are covered in game_rules.md 4.7. Their stack locals are now typed.

**`long Retire(void)` 0x16AE0**

| Local | Use |
|---|---|
| `double happiness` | (1 + gMarried/8 − gWounds/6 + gLostRelative/8) × (25 − years)/20. If it is below −1 it is set to −1, which Ghidra shows as the MWC double −512.0. A famous expedition sets it to 2 (shown as 131072.0). |
| `short job` | the CSt#262 job index (from PiratePointsAndJob) |
| `short points` | pirate points; below 0, no Hall of Fame entry is offered |
| `short years` | career years: gYearsInEra − gYearsElapsed (age = 25 + years) |
| `short ranks` | Σ gRank[0..3] |
| `int i` | register D7: the gRank loop index, reused for the `ilcmp` result |

**`void RetirementReport(short ranks, short years, double happiness)` 0x16EC8**

The third parameter is Retire's happiness. Its old name `score` was wrong: it drives the mood line, CSt#260[clamp(int(3 × happiness), 0, 5) + 1].

| Local | Use |
|---|---|
| `short level` | the CStL index of the current line (rank, wealth, fame, mood) |
| `Handle part` | one formatted piece, appended to `text` and then disposed |
| `Handle text` | the window text being built |
| `char rankFmt[16]` | the retire-rank format (2 for the first title, 3 for the following ones) |
| `char word[32]` | format strings, the nation adjective, number words (first letter lower-cased) |
| `char rankTitle[96]` | one nation's rank title (CSTL_RANK_TITLES) |
| `char phrase[128]` | the level phrase |
| `long nation` | the gRank loop index, 0..3 |

**Not typed:** the remaining `undefined2` temporaries are decompiler artifacts, not variables. Most are pointer halves passed to the variadic FormatCString / FormatHandle (16-bit int varargs). The others are double halves between float-helper calls, as in VisitMerchant.

**Doubles the decompiler names itself:** it gives a double whose address is taken (Retire's `ddrmul(&happiness, …)`, VisitMerchant's `priceBase`) its own name, `dStack_NN`. The stack-frame name is ignored, so the scripts also rename the high symbol.

### ArriveAtTown and DividePlunder locals (ApplyArriveDivideLocals.java)

**`short ArriveAtTown(void)` 0x11294** (game_rules.md 3.9)

| Local | Use |
|---|---|
| `double welcome` | (attitude + gReputation[gCityNation] − crew/100) × Random()/65536. Above −0.5, or a town with no fort → welcome. Otherwise the fort fires; at ≤ −1, when arriving by sea, a random ship sinks. |
| `char word[8]`, `fortLine[8]`, `nationAdj[48]` | CStL text for the arrival lines, the multi-fort line, and the town nation's adjective. `word` ends up holding the leave-menu line (4 by sea, 5 on foot). |
| `short choice` | the menu pick: 0 sail in, 1 attack, 2 sneak in, 3 leave |
| `byte result` | 0xFF shows the menu again (also after the fort only fires a warning). The return value is 1 to enter the town (welcomed or sneaked in), or 0 when done (a ship was sunk, after AttackTown, a duel, or leave). |
| `char overland` | a CITY_OVERLAND town: the inland text lines and the other picture |
| `Handle fleetText`, `fortText`, `message` | the treasure fleet / silver train lines, the fort line, and the arrival text (CSTR_ARRIVED_LOVELY) |

The decompiler doesn't read three of these from the stack. It works on register copies instead: `bool coastal` (= !overland), `Handle text` (message) and `sVar5` (choice, which also holds the line indices). The stack names are kept for the frame slots.

**`short DividePlunder(void)` 0x10296** (game_rules.md 2.2)

| Local | Use |
|---|---|
| `char word[32]` | the mood word (CSTL_ATTITUDE) and the difficulty names |
| `Handle part`, `menu` | the "advance a level" line, and the retire / new-expedition menu it is appended to |
| `short choice` | 1 retire (after ConfirmAction END_GAME it returns 0xFF), 2 move up a difficulty level |
| `short mood` | min(int(sqrt(share) / 2.3), 3) → CSt#10 |
| `short amount` | first the crew's share per man, int(0.8 × gold10 / crew + 0.5); then reused for the captain's share, gold10 × (difficulty + 1) / 20 |
| `double rootShare` | sqrt(share); gFame = (gFame + int(rootShare) + 1) / 2 |
| `byte unused6` | set to 1, never read |

**A type gotcha:** a one-byte flag typed `bool` makes the decompiler drop the stack store, so `overland` is a plain `char`.

### ShowCityInfo and ExpeditionReport registers (ApplyShowCityInfoRegs.java)

Both functions' stack locals were already typed (ApplyPersonalCityStatus.java and the ExpeditionReport pass; see above).

**ShowCityInfo** still had unnamed register values for the arguments to CSt#0x83[0] "%c %s (%s) %h %d soldiers %d citizens %h %s". They are now named:
- `colour` = nation + 0x10, the %c text colour
- `soldiers` = soldiers10 × 10
- `citizens` = citizens100 × 100
- `gold1000` = city->gold1000, for the gold line "%u,000 gold"

The remaining `undefined2` are pointer and handle halves pushed as 16-bit varargs.

**ExpeditionReport** has nothing left to type. Its `undefined2` values, `fortyLo` among them, are halves of the 0.7 and 40.0 doubles pushed for `pow` / `drdiv`.

## Remaining locals, parameters and struct fields (2026-11-23)

Every function now has its stack locals and parameters named and typed: the dump has no `local_`, `xStack_` or `param_` left. Every /Pirates struct has every field commented.

**Re-run order:** run the group scripts below after any of the scripts that rebuild their structs or functions. ApplyRemainingStructFields.java must be re-run after ApplyGlobals, ApplyResourceManager, ApplyTextEdit or ApplyCharSetup, because those rebuild their structs with REPLACE. Then run ApplyDecimalCoords.java last.

**What is deliberately left unnamed:**
- `undefined2` pointer and double halves (varargs and float-helper pushes);
- registers the decompiler reuses for unrelated values;
- `extraout_*` and `unaff_*`;
- the first variadic slot `uStack00000008` in FormatCString, FormatHandle and the ShowCStr*Formatted functions.

**Ghidra gotchas found along the way:**
- **Register renames one at a time:** renaming register high symbols one decompile at a time renumbers the generated names, so later renames can land on the wrong variable. Do all of a function's renames from one decompile, or match by first-use address and storage (ApplyLandVoyageLocals.java).
- **Trap results:** naming a register variable on a GEMDOS trap result replaces the trap's CALLOTHER override reference, and the decompile shows `__m68k_trap(1)`. ApplySetupSaveLocals.java removes such variables and restores the `Dgetdrv` overrides.
- **Forwarded stack locals:** typed stack locals are often forwarded into registers. The register copy then needs its own name, because Ghidra appends `_00` when it collides with the frame name.
- **Storage size:** a double committed on 4-byte storage keeps the wrong size. ApplyUiLibLocals.java re-creates such variables.
- **Missed functions:** SeaBattleStatusMessage and DrawMaskedBitmap were missed by the per-group lists, because their signatures wrap onto several lines. ApplyMissedLocals.java covers them.
- **Plunder cap:** FixPlunderCapComments.java corrects the old "capped 65535" comments: DrawTradeScreen's cap never works.

### Sea battle, encounter and capture locals (ApplySeaLocals.java)

All offsets are fp (A6) offsets. Several typed stack locals are forwarded into registers by the decompiler. Their
stores then disappear from the C, and the register copy gets the name (noted as "reg"). Registers that are reused
are left unnamed: menu results, XbiosRandom values, FormatCString vararg halves and double halves.

| Function | Local | Meaning |
|---|---|---|
| Boarding | −0x40 `char captainName[64]` | FormatCaptainName, or CStL 0x8A #7 without a captain |
| | reg `opponent`, `won` | `rec.opponent` (the captain id, or 4 for a plain crew); the Melee result |
| CaptureShip | −0x5C `ulong tmp32` | first the gold range `((prosperity + 64) >> 4) * gold`, then a 16-bit random factor |
| | −0x58 `short prices[5]` | all 0 |
| | −0x4E `ushort amounts[5]` | TRADE_LEAVE: gold10, food, goods, cargo2, cannon pairs (guns / 2). Ghidra had split off `[4]` |
| | −0x44 `char shipWord[64]` | lower-cased ship type name |
| | −0x4 `Handle text` | captain "name and" line, later the ship list for the "which to abandon" menu |
| | reg `newShip`, `savedSpare`, `prisoner`, `capacity` | the new Ship byte; gParty.spareShip saved around the 9-ship menu; the gPrisoners slot; Σ (type + 2) * 32 |
| SeaBattle | −0x36 `char shipWord[32]` | the lost ship's type (outcome 6) |
| | −0x16 / −0xE / −0x12 `Point windPos / enemyPos / msgPos` | DrawSeaBattlePanel's playerPos / enemyPos / msgPos. windPos is the DrawWindInfo centre |
| | −0xA `byte logType` | AddLogEntry type: 6, or 4 after a capture |
| | −0x8 `byte enemyName` (reg `shipName`) | ShipTypeName(enemy type). Logged as `name + nation * 16` |
| | −0x6 `short outcome` | SeaBattleStatusMessage result (5 / 6 / 8 / 9 / −1 / −2) |
| | −0x4 `CStrId shipOrMsg` | outcome 6: first the lost ship index (0xFFFF = none), then the message CStrId |
| | −0x2 `short result` | 1 after a won boarding or a capture |
| SeaBattleStep | −0x4 `byte *savedSp` | SP at entry, for SeaBattleStepExit |
| | −0x6 / −0x8 `exprTop / exprNext` | the two A4 soft-stack slots (A4 = fp−4) that the engine code pushes and pops |
| StartSeaBattle | −0xB2 `SeaBattleBlock localBlock` | used when `battle == NULL` |
| | −0x12 `char windWord[8]` | wind strength word |
| | −0xA `cannonReady` (reg `cannonCount`) | min(cannon, men / 4) |
| | −0x8 `men` (reg `menReady`) | crew − 8 * (shipCount − 1): the flagship's men |
| | −0x6 `windStrength` | rnd(3) |
| | −0x4 `oldFlagship` | ships[0] before the swap; never read |
| | −0x2 `flagship` (reg `picked`) | the menu pick, swapped into ships[0] |
| SeaEncounter | −0x48 `ushort captain` | captain id: gMission.pirate, or nation * 32 + rnd(32) (≠ 0) |
| | −0x46 `ushort pick` | first the ship row 0..4, then the CStr 156 menu pick (set to 0 once a captain is shown) |
| | −0x44 `char word[64]`, −0x4 `Handle text` | nation, ship and fame words; the warning line, later the "Hunter" word (or NULL) |
| | reg `missionTarget`, `menuPick` | the mission's pirate ship; CStr 154 / 158 menu results |
| DrawShipDamage | −0x2A `Rect rect`, −0x22 `char text[32]` | line background; CSt# 0x17 line |
| | −0x2 `level` (reg `damageLevel`) | damage / 16 − 1, shown as line min(level, 2) |
| DrawWindInfo | −0x88 `Rect rect`, −0x80 `char word[16]`, −0x70 `char fmt[112]` | background x 20..300; strength / direction word; CStL 0x8A #8 / #9 |
| | reg `strengthText`, `directionText`, `width1`, `width2` | the two formatted halves and their TextWidths |
| GetSteeringInput | −0x8 `Point mousePos`, −0x4 `Point dir` | where the mouse is put; the result |
| | reg `none`, `up`, `down` | the (0, 0) / (0, −1) / (0, +1) returns |
| MouseMoveDirection | −0x4 `Point dir` | −1 / 0 / +1 per axis |
| SetCursorFromHeading | −0x4 `Point pos`, reg `offset` | (160 + SinMul, 100 + CosMul) |
| InitBattleStruct | −0x4 `Point center` | (160, 100) |
| RemoveShip | −0x4C `char word[64]` | difficulty article |
| | −0xC `double share` | shipPoints / fleetPoints |
| | −0x4 `ushort food` | foodTons:foodFrac as one word |
| | −0x2 `ushort shipPoints` | type * 2 + 2 |
| CheckCrewAndHold | −0x16 `short prices[5]`, −0xC `ushort amounts[5]` | both cleared for TRADE_OVERBOARD |
| | −0x2 `freeTons` | fleetPoints * 10 − cargo2 − goods − food − cannon / 2. The decompiler shares its register with the loop index |
| | reg `cursorLevel` | GetCursorLevel at entry |
| ShipPriceList | −0x6C `byte type`, −0x6A `short factor` | type & 7 (5 → 8 before era 4); the damage nibble, or 10 − damage when selling (mode 0) |
| | −0x64 `Handle list`, −0x60 `fmt[32]`, −0x40 `word[32]`, −0x20 `damagedWord[32]` | menu text; CStL 0x88 #3 / #4 line; header / type name; CSt#11 #10 or "" |
| | reg `i`, `ship`, `price` | the price is `factor * (type + 1) * 5` |
| ShipTypeName | −0x2 `byte nameIndex` | |
| SpriteUpdateAttachment | −0x2 `MSprId image`, reg `baseV`, `xorFlag` | 0x100 / 0x200 + gSteerDir; the centred v before the offsets; SPR_XOR on fire |
| DrawSprites | −0x2 `short savedRight`, reg `savedPort` | dest.right while the SPR_FRAME box is drawn; gThePort around OpenPort |
| DrawMouseCursor | −0x4 `leftMask`, −0x2 `rightMask` | edge clip masks (gLeftEdgeMask / gRightEdgeMask, else 0xFFFF) |
| | reg `screen`, `rowsLeft` | screen word pointer; row counter (19 rows, clipped at the top and bottom) |

Notes:
- **RemoveShip** shifts `ships[index + 1]` down for `index < 8`, so it reads `ships[8]`, one past the array. That byte is
  `gParty.spareShip` (Party +0x1B, right after `ships[8]` at +0x13), the 9th slot that CaptureShip uses temporarily, so this is by design.
- **CaptureShip quirk:** after storing the new ship in slot k (the old shipCount, or the slot picked to be replaced),
  `if (crew < 8 * k) crew = 8 * k` tops the crew up for free.
- **CaptureShip** reduces only items 1..3 (food, goods, cargo2) in turn until `cannon / 2 + food + goods + cargo2` fits
  `type * 20 + 20`. The cannon entry (guns / 2) adds half its value to that sum and is never reduced.
- **StartSeaBattle:** `oldFlagship` (fp−4) is stored and never read.

### Land battle, melee, voyage, sun sight and calendar locals (ApplyLandVoyageLocals.java)

Offsets are Ghidra stack offsets (fp − 4). Values the decompiler forwards through registers are named by
first-use address + storage (`ren(...)`), so a later renumbering of `iVarN` names cannot misdirect them.

| Function | Locals |
|---|---|
| LandBattle | `result` (−1 while running, then 1 victory / 0 defeat), `i` sprite loop, `playerMoraleRect` (72,178)-(167,186), `enemyMoraleRect` (168,178)-(304,186), `terrainRect` (72,186)-(304,194), `text[32]`; reg `morale` |
| LandBattleStep | `nextVbl` (gVblCount + 15 pacing; shown as `startVbl + 15`), `unitPtr` / reg `slot` (&gLandUnits[unitIdx], 16-byte unit slot), `steer` (GetSteeringInput(3)), `lastEnemy` / reg `enemyEnd` (first opposing index \| 3), `savedSpriteAttr[8]` (gSpriteAttr kept around the 4 explosion frames); reg `unitIdx` (1..7, bit 2 = defender), `input` |
| DrawLandBattlePanel | `label[32]`; reg `menWidth` |
| Melee | `labelFmt[64]` (CSTL_MELEE_LABELS[0]); reg `crc` (tamper CRC16) |
| MeleeSetup | `text[32]`, `moraleRect` (96,174)-(256,181); reg `i` |
| MeleeStep | `tmp` (reused: joystick bits, far flag, x step, AI command), `aiDelay` = RandomMod(15 − 3·skill), & 1 when exhaustedSide == 3: the opponent replays the player's move-history slot `(frame/2 − aiDelay) & 15` |
| MapVoyageEngine | `tmp`, `tmp2`: reused scratch words (speed step, scroll offsets, onLand, heading delta, storm dx / dy → stormDist = max + min/2). `unaff_A4` etc. left alone |
| SailVoyage | `mousePt` (160,100); reg `done` |
| VoyageEvent | `level` (SeaEncounter out → StartSeaBattle), `savedMouse`, `centre` (160,80); regs `capacity` = Σ (type + 2)·32, `i` |
| SunSightLoop | `sunX0` = 142 + rand%30, `horizonY` = 70 + rand%12, `gaugeX` 140 (110..238), `gaugeY` 130 (116..137), `frame` 0..1024, `latBase` = (1482 − 4·gParty.y)/49, `sunPhase` = frame − 511, `cloudX[8]` (slots 2..6), `steer`; regs `sunRand`, `horizonRand`, `horizon`, `partyY`, `cloudStep` (1 for slots 2..4, 2 for 5..6), `input` |
| TakeSunSight | `latHandle`/reg `lat`, `latText`/reg `latStr`, `lonHandle`, `lonText`, `lonLen`, `lonWidth` (0 above difficulty 0), `boxHeight` 28 / 36, `box`; regs `latLen`, `maxWidth` |
| NearestTown | `best`; regs `bestDist`, `i`, `cityAddr`, `dx`, `dy` |
| PlacePartyNextToTown | param `town` (City *), returns short; `result`, `seaX`, `seaY`; regs `townX`, `townY`, `terrain` |
| AdvanceDays | `message` (CStrId); regs `month`, `cursorLevel` |
| AdvanceTreasureRoute | `townIdx` (route[stop], −1 at end); regs `stop`, `cityIdx` |
| MonthlyUpdate | `monthName[16]`, `caption` (forwarded into reg `h`, also the format handle); regs `startVbl`, `step` |
| InitSchedules | `routePos` (fleet, then train), `logDay`; regs `dayStep` = (day of year)/6, `n` (year start, then nation A), `natB`, `entry` |
| ShowSilverTrain / ShowTreasureFleet | `fmt[64]` (CSTL_TREASURE_LOCATION[0]), `endName[16]` ([2] / [1]), `text` (forwarded into reg `h`); reg `place` |
| DrawMapCell | `tile` (was mistyped CoastEdgeW; now ushort); regs `waterEdge`, `terrain`, `tileRow`, `tileCol`, `rowOfs` |
| DrawScreenTiles | `title[32]`, `savedPort`, `port` (offscreen GrafPort), `quadRect`; reg `titleWidth` |

Formulas / quirks:
- SunSightLoop: reading = max(0, latBase + horizonY − gaugeY + 47); sun x = sunX0 + sunPhase/8, sun y = horizonY + 128 − CosMul(sunPhase/16, 128); ends after 1025 frames or fire.
- PlacePartyNextToTown (bug): y and x are changed cumulatively, so it tries (x, y−1), (x, y+1), (x−1, y+2), (x+1, y+2). The two side candidates are two rows below the town instead of beside it. Returns 1 and leaves gParty untouched if all four are land.
- NearestTown: `best` is uninitialised when count == 0.
- MeleeStep: the opponent's command is the player's own recorded move from `aiDelay` history slots earlier (bit 7 forced by aiButtonMode); higher skill means a shorter lag.
- Many typed stack locals (LandBattleStep, SunSightLoop, TakeSunSight, MonthlyUpdate, ShowX) are forwarded through registers by the decompiler; the stack slots remain in the binary.

### Town, governor, tavern and retirement locals (ApplyTownLocals.java)

The decompiler forwards most of the typed locals through registers. The script also names those register copies, in
a second `renameHighs` pass that does one decompile per function and skips any name that is already applied. Generated
names are left on reused temporaries (pcVarN / uVarN vararg pieces, abs() temporaries, `extraout_*`). In
LostRelativeNews, `asStackY_10090[32755]` is a decompiler artifact of the `villain - gVillains` pointer arithmetic,
not a local.

**GovernorWarNews**
| local | meaning |
|---|---|
| buf[32] | rank title, then the allies / enemies format line, then the closing line |
| fmt[32] | CSt GOVERNOR_WAR_NEWS line 0 |
| adj1 / adj2 / adj3 | nation adjectives of the 1st / 2nd / 3rd listed nation |
| conj[8] | line 7, put before the enemies line when there are allies (else "") |
| part / text (regs partText / newsText) | one line / the whole news Handle |
| enemies[3], allies[3], enemyCount, allyCount | nations with gNationMatrix −1 / +1 |
| i (reg closing) | nation loop; the closing line is 6 (at war and rep ≥ 2), else 8 |
| lineNo, len | line `count + 2`, strlen(buf) |

**GovernorsDaughter**: daughter (City.daughter, reg daughterByte), daughterClass (reg cls) `(d & 0xC) >> 2`,
affection `(difficulty + gold10/499 + 2*rank) / (class+1)`, halved and then doubled by special skill 4, nameId (reg
opponent) `nation*32 + (town&3)*8 + class*2 + 1` (her name in the menu, also the Duel rival), choice, buf[16],
fmt[240], news (reg informText).
- If she courts (choice 1): affection < 4 → CStr WELL_WHAT_CHEEK + affection/2. Otherwise the proposal; on accept,
  Duel → wedding.
- If not: rnd(affection) > 2 → informant (0x80).
- gNameListSel += 2 twice, so the name list ends where it began.

**VisitGovernor**: rep (reg repReg), price (long) `20 * (4 − rep³)` for rep > −4. price < 10 (rep ≥ 2) →
GovernorsDaughter; else SellLetterOfMarque((ushort)price): rep 1 → 60, 0 → 80, −1 → 100, −2 → 240, −3 → 620.

**Missions**: type `rnd(5) + 1` (reg typeIndex = type − 1), tries (10 random towns per type), targetIndex, target
(City *), relation (reg rel) = gNationMatrix[gCityNation][target nation].
- **Quirk:** an offer needs `type ≤ rep >> 2`, `type != 5` and attitude ≥ 0, so type 5 is rolled and then dropped.

**Promote**: newRank `gRank + 1` (≤ 9), surplus (reg surplusThenAcres) `rep − (newRank² + 2)` must be ≥ 0.
- The reputation is set back to exactly the threshold.
- surplus + attitude, if > 0, is granted as land in 50-acre units (`×50` shown).
- Buffers: title[96], nationAdj[32].

**SellLetterOfMarque**(price): msgId (offended / dinner CStr), choice (0 = buy), paid, nationAdj[16]; on payment
attitude 0 and rep += 2 (max 2).

**LostRelativeNews**:
| local | meaning |
|---|---|
| freeNations[4] | first 1 per nation with no villain, then compacted into the list of free nations |
| freeCount | number of free nations |
| relative[128] | CSt RELATIVES[gLostRelative] |
| i | loop |
| townOrId (reg townThenId) | random Spanish town, then the nation picked from the list, then the villain id `nation*8 + rnd(8)` |
| villain | the first free gVillains slot |

**TavernRecruit**: fame[16] (FameWord), rankTitle[16], men (reg).
```
men = (citizens100 + rnd(citizens100)) * (gFame + 7 − difficulty) / 9
if crew < (4−difficulty)*24: men = max(men, (4−difficulty)*6)
men = min(men, (fleetPoints + 2*shipCount)*16 − crew)
offered when men ≥ 3 and not VF_TAVERN_DONE; returns 1 even when declined
```

**TavernTellExploits**: entry (LogEntry *, reg entryReg), the last notable log entry; exploit = `type & 0x3F` (0
none); format / text Handles (regs formatReg); buf[32], word[32] (rank title / lower-cased ship type), nation (reg,
`param >> 6` / `>> 4`).

**SackTown**:
- defenders (reg garrison) = citizens100·10; the player picks the governor when crew ≥ defenders + rnd(defenders).
- quantity[16] (CSt QUANTITY).
- tmp: the hidden-gold level, then gold taken (loot/50), then the new nation. The register nationThenParam holds the
  nation, then the log parameter.
- **Quirk:** loot[4] gets a rnd(prosperity) roll that `forts * 6` then overwrites.

**LeaveTown**: n = deserters `min((3 − morale) * crew / 15, crew − 1)` (shown if > 1); slot `rnd & 7`, prisoner
(CaptainId *): an occupied slot escapes when in port.

**TownMenu**: again (byte; 1 = menu again, also DividePlunder's result), days (3 per action; 0 after a loaded game
or TravelMenu).

**TravelMenu**: kind (0 on foot, 1 in town, 2 at sea, 3 another party met), choice, i, kindItem[32], month[32],
dayOfMonth `gDay % 30 + 1`, year `gEra*20 + gYearsInEra + 1560`.

**CityInformationScreen**: frame / listRect / buttonRect (Rect), title[64], done (reg doneFlag), saveBits (BitMap,
offscreen save area 152,2) and savePtr, regs i / city / sel.

**SelectCityFromList**(listRect, count): event, pt (global mouse), itemRect, item (reg hovered) `column + (v − 47)/9
* 3` (count+1 = outside), previous (inverted item), result (−2 tracking, −1 Continue, else the city).

**SailingMasterAdvice**: curX / curY (regs cityX / cityY), dist `|dx|+|dy|`, bestDist[4] / nearest[4] (nearest
town per nation, −1 none), dx / dy, dirNS[16] (CSt DIRECTIONS 0/1) / dirEW[16] (3/2), buf[128], text (reg advice) /
line / distWord Handles, nation, size.
- A minor axis below half of the major one is zeroed (pure N/S/E/W).
- "a few" when `|dx|+|dy| < 31` *after* that zeroing. **Quirk:** the word therefore uses the reduced distance.
- The nearest search uses the Manhattan distance and includes the own nation, whose line is then skipped.

**CapturedByEnemy**: away (char, reg awayReg bool) = `!(town nation == gCityNation && gCurrentCityIndex <= gTownCount)`
→ the place becomes CSt MELEE_LABELS[4] and no PlacePartyNextToTown; buf[32]. **Quirk:** the test is `<=`, not `<`.

**PiratePointsAndJob**(ranks, years, job): score (long), points, jobIndex (then ANIM_ADVISOR + job), noble,
panel (186..319 x 0..199), buf / jobName[32], fmt[192], text (reg jobText).
- regs gold10 / land50 / married / rescued / wounds hold the globals.
- reg fameThenPoints is gFame, then the points.
- Formulas as in game_rules.md 4.7 (confirmed): `points = int(score/330 * (25−years)/20)`, the job rule, and
  `noble = min((points−100)/20, 4)`.
- The points text goes at x = 14 for points 0..9, else x = 11.

**HealthLevel**: level. **FameWord**(buf): index `clamp(gFame/4 + 1, 0, 5)`.

### Career setup, intro, log, Hall of Fame and save / load locals (ApplySetupSaveLocals.java)

Stack locals and parameters of 31 functions are now named and typed. Some typed slots are read by the decompiler through
register copies. Those copies get their own names, and the frame variable is still declared but unused (see the end).

**Career start**

| Function | Locals |
|---|---|
| RunIntroScript | `City *city` = gCityData.cities[setup & 0x3F] (the quiz town); `cityName` = city->name; `year` = 1560 + 20·gEra; `playerName`; `fleetWord` (Handle, CStr treasure fleet / silver train by setup & 0x40); `rawOp` (script byte, < 0 = clear the screen before a picture, 0 = end); `op` = \|rawOp\|; `result` (0xFFFF while running, 0 at the end, 1 = "start over" picked); `textCount` (the 1st text plays good news 1, the 2nd good news 2); registers `ip` (script pointer), `script` (skip counter) |
| CheckQuizAnswer | `slot` (gQuizIndex walked down while the route city equals the previous byte); `correct` = (slot & 0xF) − 2·(gEra & 1) + (slot & 0x10 ? 6 : 18), right if (gSetupId − 6) == correct mod 24 |
| ChooseEraAndStart | `era`: 5 without a special period, else the menu pick + 1 (pick 0 stays 0) |
| ChooseStartingSetup | `menu` (Handle); `CharSetup **setups[4]` (NULL for CHAR_NONE); `i`, `choice`, `res` |
| AskMonth | `box` (8, 88, 258, 165), inset (4, 7) for the grid; `lineCount`, `firstChoice` (WordWrapText); `str[64]`; register `text` |
| SelectMonthFromGrid | `event`; `hitRect` (0, 16, 239, 63) grid-local; `cellRect`; `where`; `cell` = (h / 120)·6 + v / 8 − 2, −1 outside; `hilited` (count + 1 = none); `result` (−2 until a click) |
| TitleMenu | `again` (1 = title menu again; 0 after a load; RunIntroScript's result); register `introSetup` |
| InitNewCareerRandomState | `slot` = Random % 29, + 2 when > 13 (0..13, 16..30), → gQuizIndex; returns route[slot] + 0x40 for the silver train (slot ≥ 16); `i`, `city` |
| LoadMainTables | `otherEra` (0..6 apart from 1 and era are purged); register `mainRes` |
| main | `retireResult`: Retire < 0 → TitleMenu, 0 → play on, > 0 → quit; `crc` |

**Ship's log and Hall of Fame**

| Function | Locals |
|---|---|
| ShowShipsLog | `text` (window Handle); `dated` (date format + entry text); `line` (with arguments; == dated for kinds without); `word[8]`, `entryText[24]`, `name[32]`, `format[32]` (CSt# 0x80 item 0); registers `i`, `e` (LogEntry *), `shown`, `idx` (the entry kind, then a list index), `dayOfMonth` = day % 30 + 1, `list`, `crc`, `notNews` (kind outside 10..19) |
| ReadHallOfFame | `fd` |
| WriteHallOfFame | `changed`; `rowY` = 44 + 8·row; `box` (6, 16, 313, 128); `jobName[256]`; `seekPos` (unused); `tableSize` 0xA0; registers `newPos` (−1 = none), `i`, `p`, `src`, `inserted` |

Display filter: mode ≠ 0 (tavern / ship's news) shows only kinds 10..19 (after 0x16 → 0x13 and 3 → 0xF). Kinds 10..19
appear in any mode only when day ≤ gLastEncounterDay.

**Save / load**

| Function | Locals |
|---|---|
| BuildSaveDescription | `difficulty[32]` (capitalised CSt#7 word); `desc`; `year` = 1560 + 20·gEra + gYearsInEra |
| LoadGameDialog | `reply`, `err` (−1 open failed), `retry`, `pt` (unused); register `file` |
| SaveGameDialog | `pt` (unused); registers `file` (strlen of gSaveFileName, then the creat handle), `isCreated` |
| LoadFileSelector | `cursorHidden`, `savedFg`, `selected`, `top`, `first` (list head), `count`, `choice` (−1 none, 0/1 page, 2 Cancel, 3 Load), `infoRect`, `listRect`, `dialogRect`; registers `fgColor`, `cursorLevel` |
| ReadSaveFileInfo | `desc[120]`, `long tag` ('mPir'), `descLen`; registers `dst`, `src`, `ok`, `p` |
| ReadSaveHeader | `desc[256]`, `tag[4]` (not checked), `descLen` |
| WriteSaveHeader | `tag[4]` = "mPir", `descLen` = strlen + 1 |
| ScanSaveFiles | `head`; `node`, `n` |
| DrawFileDescription / DrawFileList | `box` (rect inset 1); `savedFg`, `top` / `rows` |
| HiliteFileListItem | `rowRect` = (left + 1, top + 8·row + 2, right − 1, top + 8·row + 8); `row` |
| DrawLoadDialog / DrawSaveDialog | `dirPath[100]`; `left` |
| SetupFileDialogButtons | `id`; `coord` |
| DrawCheckBox | `glyph[2]` (0xCB checked / 0xCA) |
| OpenResFileWithDiskPrompt | `msg[256]`; registers `resNo` (fileIndex, 2 → 0; also the drive with two floppies), `diskDrive` (0 with one floppy), `resName`, `found` |
| PromptInsertDisk | parameters `what`, `drive` |
| FileErrorAlert | parameters `err` (−4 write, −3 create, −2 read, −1 open, else "Disk Error"), `fileName`; `button` |

**Unused frame copies:** these frame variables are declared but unused: AskMonth `h`, TitleMenu `setup`, LoadMainTables `res`, LoadGameDialog
`fd`, SaveGameDialog `fd` / `created`, LoadFileSelector `savedFg` / `cursorHidden`, OpenResFileWithDiskPrompt `fileName` /
`fileNo` / `drive`. The register copies listed above carry the values.

**Gotcha (Ghidra):** renaming the Dgetdrv result (D0) commits a register variable at the trap. This replaced the
CALLOTHER_OVERRIDE_CALL reference at 0x25A58 (LoadFileSelector) and 0x26702 (OpenResFileWithDiskPrompt), and the
decompile showed `__m68k_trap(1)`. The script restores both overrides (stub 0xF00164) and leaves those D0 / D3 values
unnamed (`lVarN`).

**Quirks / bugs:**
- **BUG (latent), ReadSaveFileInfo:** a description without CR (or of length 0) leaves the line-1 counter at −1,
  because it is decremented before the test (0x25820); the CR skip makes it −2, and the 16-bit line-2 loop copies
  65534 bytes (the decompile's `descLen − 1 ≠ 0` is a rewrite of this). Also, `read(fh, desc, descLen)` takes the length word
  from the file unchecked, into a 120-byte stack buffer. **Correction to the existing note:** it is not "up to 120 bytes";
  any length is read. ReadSaveHeader has the same problem with its 256-byte buffer.
- **ShowShipsLog:** `word` is only 8 bytes. The header line and captain names run into `entryText`. This is harmless,
  because entryText is dead at those points (the header is copied at once, and the captain name comes after `dated` is built).
- **SaveGameDialog:** it calls AddLogEntry(0x1B) before WriteSaveGame and does `gLogCount--` afterwards. The "game
  saved" entry therefore exists only in the file. Both dialogs call GlobalToLocal on a Point (10,10 / 50,50) that is never used.
- **OpenResFileWithDiskPrompt:** the disk prompt uses `gDiskNames[fileIndex]` (2 = the boot disk), but it looks for
  `gResFileNames[2 → 0]`.
- **RunIntroScript:** it calls HUnlock twice on the script resource before HPurge (harmless).

### UI library, formatting, heap and libc locals (ApplyUiLibLocals.java)

Offsets are Ghidra stack offsets (fp − 4). Register copies are named only where they hold a single value.

**Border tiles and frames**
- `DrawBorderQuadrant(quadrant, screen)`:
  - `rowTiles[18]` is the row at (`rowX`, `rowY`): x 0 / 176 and y 88 / 104, with tiles `rowTile` 0x84 (top half) or 0x89 (bottom half), plus rnd 5.
  - `oneTile[2]` holds the 11-tile column at x 144 / 168, from y 0 / 112, with tiles `sideTile` 0x8E / 0x93, plus rnd 5.
- `DrawHorizontalBorderTiles`: `topRow[40]` is 0x80, then 0x84 + rnd 5 …, then 0x81, at y 0. `bottomRow[40]` is 0x82, then 0x89 + rnd 5 …, then 0x83, at y 192.
- `DrawVerticalBorderTiles`: `tile[2]` and `row`. The left edge is 0x8E + rnd 5 at x 0, the right edge 0x93 + rnd 5 at x 312, for y 8..184.
- `DrawWindowFrameEx`: `box` is the notch / outline rect and `savedColor` is fgColor. `n` holds the notch depth (4, or 3 when narrow) and is then reused as the loop counter.

**Numbers and the trade screen**
- `DrawNumberPadded` / `DrawNumberPaddedReg`:
  - `widthHi` / `absWidth` are the bytes of the width word stored at fp−0x102. Only the low byte is used, so |width| ≤ 127.
  - `digits[256]` is the Pascal string from IntToPString. It is padded in place with 0xCA, or '0' when width < 0.
  - `padCount` and `p` are registers.
- `DrawTradeScreen`:
  - `button`: right 296 (party 280), width 76; top 58 / 52 (free gold) / 79 (party), height 14.
  - `row` 3..6 (arrows), `text[64]`.
  - `priceColumn` is forwarded by the decompiler as `hasPrices`.
  - `gold` is the plundered-gold sum.
  - **BUG (original):** gold10 + amounts[0] is added with `add.w`, then zero-extended into the long `gold`. The `> 0xFFFF` cap at 0x2248A can never fire, so plundered gold wraps at 65536 gold10 instead of capping. Ghidra now drops the cap as unreachable. The old comment "capped 65535" is wrong.

**Sprites and dissolve**
- `DissolveCopy(src, dst, area)`:
  - `left` / `top` / `right` / `bottom` come from area. `offset` is the screen-row offset + x/16·8. `srcWord` / `dstWord` are the four plane words.
  - `lfsr` is 17 bits: dy = lfsr & 0xFF, dx = lfsr >> 8. Each step shifts right and XORs in 0x12000 when the bit shifted out was 1. Pixels outside the area are skipped.
  - `pass` 0 plots (0, 1) from seed 1, then restarts at 0x12000. Pass 1 runs the full cycle. Pass 2 plots (0, 0), and then the copy ends.
- `ShowMSprCentered`:
  - `image` / `mask` are BitMaps of the MSpr. The mask base is pixels + height · rowBytes.
  - `dstRect` left / top = hotspot + (160 − width / 2, 100 − height / 2). Right / bottom are computed, but DrawSpriteMasked reads only the Point.
  - `mspr` is the register copy of the `res` slot. `spr` is `*mspr`.

**Menus and text windows**
- `ShowCStrMenu` `choice`. `ShowCStrMenuFormatted` / `ShowCStrWindowFormatted`: `copy` is the HandToHand copy that is expanded, and `choice`.
- `ShowCenteredMessage`: `box` spans y 80..102 and is text width + 20 wide, centred on x 158.
- `ShowTextMenu` / `ShowTextMenuDoubleRows`: `content` is DrawTextWindow's rect, plus `firstChoice` and `choice`.
- `TrackMenuChoice`:
  - `hilite` is the row rect, inset 4 px. `mouse` is the mouse position.
  - `rowHeight` = rowLines · 8. `row` / `lastRow` are −1 when outside. `choice` is returned.
  - The int copies `iVar2` / `iVar3` of row / lastRow are left unnamed.
- `WaitClickToContinue`:
  - `start` = gVblCount. The `deadline` = start + 420 is forwarded and not shown.
  - `savePtr` → `saved` (the BitMap under the window). `text` is CStr 255, shown in its register copy `clickText`.
- `PauseGame`: `centre` (160, 100), `savedMouse`, `ev`. `cursorLevel` is shown as `level`. `sVar2` holds the scene mode and then the event result, so it is left unnamed. `uVar3` is half of the cursor pointer 0x36708 / 0x36570.
- `TEEraseFromCaret`: `area` = (selRect.left, viewRect.top) .. viewRect.right / bottom.

**Format expansion**
- `FormatCString` / `FormatHandle`: `result`.
- `void ExpandFormatArgs(Handle dst, char *format, void *args)` 0x271C0. `args` points at the caller's varargs.
- Frame:
  - `pos`: the Munger offset into dst
  - `num`: the %d / %u value
  - `str`: the %s argument
  - `hArg`: the %h argument
  - `buf[256]`: NumToString / FormatCaptainName text
  - `conv`: the character after '%'
  - `fc`: the gFormatCases entry
- These locals are used only by the handler code behind the unrecovered `jmp (A0)`, so the decompile doesn't show them.
- Each handler calls `Munger(dst, pos, "%x", 2, text, len)`:
  - %s, %l, %h take 4-byte slots; %d, %u, %c, %n take 2-byte slots.
  - %n is FormatCaptainName(word).
  - "%%" (table entry 0) is replaced with one '%'. The default entry (0x271D4) skips an unknown `%x` without a
    Munger call, so it stays in dst.
  - **Latent hang:** Munger 0x28272 never advances after a partial match (0x28310–0x2831E branches back to 0x282BE
    with A3 unchanged). Since `pos` is past each inserted text, the only '%' a search can meet first is a skipped
    unknown `%x`, so a format with an unknown `%x` followed by any known conversion loops for ever.
- **Quirk:** %d / %u with value 0, followed by a literal '0' in the format, deletes the spec. A NULL %s or %h argument also deletes it. So "%d0" (gold10 shown as gold) prints "0" rather than "00".
- Left unnamed: `uStack00000008` / `uStack0000000a` in FormatCString / FormatHandle / ShowCStr*Formatted. They are the first variadic slot (the address passed as args), not locals.

**Heap and resources**
- `HSetRBit` / `HClrRBit(Handle h)`: bit 0x20 of the master pointer's high byte.
- `CRC16_Args(ushort *data, ushort nWords, ushort init, ushort poly)`.
- `FindFreeBlock`:
  - `heapEnd` = *gHeap.
  - `pad` = size & 1, plus the leftover when it is < 12 bytes. It goes into the header byte.
  - `rest` is the free block that is split off.
- `FindResRefByHandle`: `map`, `type`, `ref`, `t`, `i`, and `refOffset` (the type's refListOffset, relative to types − 2).
- `GetHandleSize` / `GetPtrSize`: `pad` is the low nibble of the header byte. size = (header & 0xFFFFFF) − pad − 8.
- `ResizeHeapBlock`:
  - `oldFlags` is the old header byte, whose high nibble is kept.
  - `len` is the current block length, then the leftover. `need` = size + pad + 8.
  - `nextFree` is set when the next block is free, and `freeSize` is its merged size.
  - `pHVar2` is left unnamed: it holds the next block, then the result.

**Loader vector checks**
- `VerifyLoaderVectors_A`: `vecs[13]` = $10, $80, $8C..$B0, $BC (26 words).
- `VerifyLoaderVectors_B`: `vecs[14]` adds $24 (28 words).

**MWC libc / libm**
Only the stack locals are named; the rest is register juggling. Doubles print in IEEE form but are MWC (DEC-style) values, so "512.0" is 1.0 and 0xC0800000 is −1.0.
- `_pol(x, c, n)`: `xn` = x^i, `i`. `sum` = c[0] + Σ c[i]·x^i is shown as the halves `uStack_c` / `uStack_8`, because it is copied and returned as two longs.
- `_two(x)` (2^x):
  - `ipart` = int(x) from modf. Fractions > 0.5 are reduced by 0.5 and later multiplied by √2.
  - `r` = x², then the result.
  - `xp` = x·P(x²) and `q` = Q(x²). result = ldexp((q + xp) / (q − xp), ipart).
  - Overflow (x > 127) sets errno 0x1E.
- `log10(x)`: `exp` is the frexp exponent. `z` = (m − 1) / (m + 1). `r` = z², then z·P(z²)/Q(z²) + (exp − k)·log10(2), where k is the constant at 0x30B9A. x ≤ 0 sets errno 0x1F.
- `modf(double d, double *ip)`: `exp` is the frexp exponent (> 55: all integer, < 1: all fraction). `ipOut` is the register copy of ip.
- `pow(x, y)`:
  - `negate` applies for x < 0 with odd integer y. A non-integer y with x < 0 gives errno 0x1F.
  - `r` first holds frac(y). modf also writes the integer part into r, which is then overwritten.
  - Then r = x^|y| by repeated squaring (integer y ≤ 16384), else _two(log10(x)·y·log2(10)). It becomes 1/r when y < 0.
- `sqrt(x)`: `exp`, and `r` = ldexp(1, exp / 2), followed by 6 rounds of r = (x / r + r) / 2.
- `ddiv`: hand-written with pushes and no link frame. The pushed slots named are `sign` (the quotient sign), `divisorLo` (the divisor mantissa low long, shifted left 8) and `digitStack` ([1] is the loop counter 4; the quotient words are pushed below it). The unnamed pushed exponent word sits at −8. The ~20 uVar registers are left.
- `read` / `write`: `jb` is the long[11] jmp_buf hooked into `_etv_term_jbp`; an etv_term longjmp gives errno 0x20 and returns −1. `read`'s `nread` is the count, or `_seterrno` of the Fread result.

### Remaining struct fields (ApplyRemainingStructFields.java)

The script names and comments the last uncommented fields of the /Pirates structures. After it runs, ListStructStatus shows
0 uncommented fields in every struct. It doesn't change any size or layout. It can be re-run: each field is matched by
offset and by its old or new name.

**Game structs**

| Struct | Field | Meaning |
|---|---|---|
| CharSetup | cannon, foodTons, goodsTons, foodFrac, shipCount | copied to the gParty fields of the same name (Seahawk: 20 guns); foodFrac and unused1D are 0 in all setups |
| CharSetup | pad29 (+0x29) | 0 in all 22 Char resources and never read: ships[] (8 bytes) and reputation[] are copied separately |
| HallOfFameEntry | name | strcpy of gPlayerName; name[0] == 0 is an empty slot and ends the table |
| HallOfFameEntry | title / score | title is the retirement job (index into CSTL_RETIRE_JOBS); score is the PiratePointsAndJob points. The table is kept sorted by descending score, and the score is drawn with 3 digits |
| SaveFileEntry | prev / next | links of the strcmp-sorted doubly linked list (InsertFileSorted) |
| LogEntry | type | bits 0-5 are the CSTL_LOG_ENTRIES index (1 arrival in town, 2 promotion, 9 villain news, 0x1B game saved, ...); bits 6-7 hold extra data for kinds 0x1E / 0x22 |
| LogEntry | param | depends on the kind: town index, rank \| nation << 6, ship type \| nation << 4, town << 2 \| nation, villain town \| villain << 6, nation, relative |
| ConsoleLine | len, text | the GEMDOS Cconrs buffer. text isn't NUL-terminated; read() adds '\n' after len characters |
| AnimGroupData | header | AnimGroupHeader (frameCount, width, height, x, y, speed) |
| FormatCase | handler | ExpandFormatArgs reaches it with a jmp, not a call. Table at 0x31FDC: % 0x2742E, c 0x2740C, d 0x27260, h 0x27358, l 0x27322, n 0x273D6, s 0x2720A, u 0x272C0, then the default 0x271D4 |

**Quirk (ConsoleLine):** between read() calls, the MWC read() reuses the buffer header. `maxLen` holds the read position
+ 2 (it is computed as the low byte of the pointer + 0xA6) and `len` holds the number of characters still unread. Cconrs is
only called again, with maxLen = 0x51, when len runs out.

**Resource Manager** (Mac resource-fork layout, checked against APIRATES.REZ)
- ResHeader:
  - dataOffset is 0x100; ResRefEntry offsets count from it;
  - mapOffset, dataLength, mapLength: OpenResFile allocates mapLength but passes only its low 16 bits to read(), which sign-extends them.
- ResMap:
  - typeListOffset is always 0x1C; the code uses +0x1C directly and never reads it;
  - nameListOffset (0x11EA in A) is never read;
  - fileIndex sits where the Mac keeps its map attributes.
- ResTypeEntry: countMinus1 is the resource count − 1.
- ResRefEntry:
  - id;
  - nameOffset is −1 (no name) for every resource and is never read;
  - dataOffset24 is the 24-bit offset from header.dataOffset to the resource (a 4-byte length, then the data).

**TOS / OS structs**
- EventQElem.event is the queued EventRecord.
- KBDVECS (Kbdvbase) has the standard TOS layout:
  - midivec, vkbderr, vmiderr, statvec, mousevec, clockvec, joyvec, midisys, ikbdsys;
  - the game replaces mousevec (HandleMousePacket), joyvec (HandleJoystickPacket), midisys (MidiSysHandler) and
    ikbdsys (IkbdSysHandler).
- KEYTAB (Keytbl): unshift / shift / capslock are 128-byte tables mapping scan codes to ASCII. They are stored in
  gKeytblNormal, gKeytblShift and gKeytblCaps.
- TERec:
  - unused10 and unused18 are never accessed (unused10 is where Apple keeps lineHeight / fontAscent);
  - selStart and selEnd (exclusive, at most teLength + 1);
  - teLength (the callers cap it at 11 or 8).

**M68kVectors** (`gVectors` at 0): all 256 vectors have comments.
- Renames:
  - initialPC → resetPC;
  - vec0C..0E, vec10..17 and vec30..3F → reservedNN;
  - trap2 → trap2_aesVdi;
  - autovector7 → nmi_autovector7;
  - vec50..vecFF → userNN.
- Autovectors: level 2 is HBL and level 4 is VBL. Level 6 is unused because the MFP supplies vectors 0x40..0x4F itself.
- The MFP vectors 0x100.. carry their channel and GPIP numbers.
- Uses in the game:
  - trace: SaveTraceVector, ClearTraceVector, VerifyLoaderVectors;
  - illegalInstruction, trap0, trap3..12 and trap15: covered by the VerifyLoaderVectors CRC;
  - mfp_timerA: the sound driver and the digitized samples.

**Caveat:** if ApplyGlobals.java, ApplyResourceManager.java, ApplyTextEdit.java or ApplyCharSetup.java is re-run, it
rebuilds its struct with REPLACE and drops these names and comments. Run this script again after any of them.


## Decompile clean-up, round 2 (2026-11-23)

After this round the dump of all 653 functions has:
- 0 failures, 0 `__m68k_trap`, 0 generated names;
- 0 `unaff_A4` / `unaff_A5` outside setjmp;
- 0 untyped pointer arithmetic;
- 0 functions without a header comment.

**The only warnings left are accurate:**
- 8 "Subroutine does not return": exit / Pterm paths;
- 5 "Switch is manually overridden": the recovered tables;
- 5 "Removing unreachable block": dead code, e.g. DrawTradeScreen's gold cap, which can never fire.

**Re-run order** for the scripts below:
1. Run ApplyEngineA5Context.java, ApplyPointerAndSwitchFixes.java and ApplyLeftoverFixes.java after the older per-area scripts.
2. Run FixMergedGlobals.java and FixMergedGlobalComments.java after any script that still creates the old mouse labels: ApplyMousePosition, ApplyInputDriver, ApplyInputState, ApplyCursor*, ApplyEventQueue, ApplyKeyboardHandler, ApplyBlitRegisters.
3. ApplyAnimScript.java restores the old "Ghidra can't follow the table" pre-comment at 0x2363A, so re-run ApplyPointerAndSwitchFixes.java after it.
4. Run ApplyDecimalCoords.java last, as always.

### Engine registers A4 / A5 (ApplyEngineA5Context.java)

The three engine loops `SeaBattleStep`, `MapVoyageEngine` and `MeleeStep` set A3 = block, A5 = 0x37D1C
(`gEngineA5Base`) and A4 = fp−4 themselves, so Ghidra already resolves A5 and A4 inside them. Their bsr helpers
inherit A3 / A4 / A5 without saving them, written like hand-written assembly. That is why they showed
`unaff_A4` / `unaff_A5`. Both registers are now custom-storage parameters that come after `block @ A3`:

- `ushort *exprSp @ A4`: the soft expression stack. A push is `-(A4)` and a pop is `(A4)+`. The loop's slots
  are fp−4 `savedSp` (A4 at entry), fp−6 `exprTop` = `exprSp[-1]` and fp−8 `exprNext` = `exprSp[-2]`.
  A4 is not a constant: it is the caller's frame address, and its depth depends on the path taken. So a
  register value cannot model it, but a parameter can. The loops now pass `&savedSp`, `&exprTop` or
  `&exprNext` (SeaBattleStep keeps the live A4 in the register variable `exprSp`).
- `byte *a5Base @ A5`: every A5 access in the helpers is indexed by a runtime offset from the block (partyOfs,
  cityOfs, enemyShipOfs, panelOfs, spriteFrameOfs, resultOfs, moveHistoryOfs). The loops pass `&gEngineA5Base`.
  - A program-context value A5 = 0x37D1C over the helper bodies was tried first. It works, but the decompiler
    then folds the small displacements into the unrelated labels `A5_002`…`A5_017` at 0x37D1E…0x37D33.
    For example, party byte +0x14 became `(&A5_014)[battle->partyOfs]`. The script removes that context value
    again.

| Helper | Registers |
|---|---|
| SeaBattleRecenterOrEscape, InitBattleShips | A3 battle, A4 exprSp, A5 a5Base |
| SeaBattleDrawStatusNumbers | A3 battle, A5 a5Base (`a5Base + panelOfs + 0/2/4/6/12`: the panel x positions and y) |
| MapEngineInitPosition, MapPlaceOtherParties | A3 block, A4 exprSp, A5 a5Base. MapPlaceOtherParties: reg `coordSp` = exprSp − 2 (A4 after pushing x and y) |
| MapFindPartyAtPosition | A3 block, A5 a5Base |
| MapToScreenCoords | A3 block, A4 exprSp. In: exprSp[0] = fineY, exprSp[1] = fineX. Out: exprSp[0] = screenX = clamp(fineX / 8 − viewX + 16, 0..360) (0 if > 360), exprSp[1] = screenY = clamp(fineY / 8 − viewY + 44, 0..255) (0 if > 255). A4 is unchanged |
| MaybeMeleeShiftToPlayer / ToEnemy, MeleeInitPositions | A3 block, A4 exprSp |
| SeaBattlePlayPendingSound, MapEngineNearestTown, MeleePlayPendingSound, SetCursorFromHeading | do not use A4 / A5, so they are unchanged |

Loop frame (`link A6,-0x4C`, then `movem.l {D6 D7 A3 A4 A5},-(SP)`, `move.l SP,(-4,A6)`, `lea (-4,A6),A4`).
The A4 soft stack grows down from fp−4. Names follow SeaBattleStep:

| fp offset | SeaBattleStep | MapVoyageEngine | MeleeStep |
|---|---|---|---|
| −0x4 `byte *` | savedSp | savedSp (was local_8) | savedSp (was local_8) |
| −0x6 `ushort` | exprTop = exprSp[−1] | exprTop (was tmp) | exprTop (was tmp) |
| −0x8 `ushort` | exprNext = exprSp[−2] | exprNext (was tmp2) | exprNext (was local_c) |
| −0xA `ushort` | expr3 (was local_e), third push | expr3 (was local_e) | aiDelay (name kept; it is the third push slot) |
| −0xC `ushort` | expr4 (was local_10), fourth push | not used | expr4 (was local_10) |
| −0x62 / −0x64 | local_66 / local_68 removed | local_68 (4 bytes) removed | local_66 / local_68 removed |

- savedSp is the SP at entry, which the Exit stubs restore.
- The old "reused scratch" comments are kept after the new ones.
- No instruction addresses fp−0xA / fp−0xC directly. They are reached only through `move.w D0,-(A4)` at depth 3 / 4.
  The decompiler goes through the `exprSp` register and never names them, so it only declares them.
- −0x62 / −0x64 are not locals. They lie below the 20-byte movem save area (SP after the prologue = fp−0x60).
  Ghidra made frame variables of the outgoing call-argument pushes (`move.w …,-(SP)` before jsr, `cmp.w (SP),D7`).
  Named and typed, they made the decompiler map the argument area: "Variable defined which should be unmapped",
  `savedSp = register_SP − 100`, and a spurious `callArgs = …` before BuildMapView. The script therefore
  removes them.
- `abStackY_e8` in `savedSp = abStackY_e8 + 0x84` is the decompiler's own SP placeholder, not a frame variable.

**Correction:** without the A4 parameter, the caller could not see that the values go through the soft stack.
The old MapVoyageEngine decompile therefore showed the inputs as the results: `gSpriteX[4] = fineY`,
`gSpriteY[4] = fineX`. It now reads `exprTop = fineX; exprNext = fineY; MapToScreenCoords(block, &exprNext);
gSpriteX[4] = exprNext; gSpriteY[4] = exprTop`, which matches the assembly.

**Left as computed:** the 30 `(&gEngineA5Base)[block->xxxOfs …]` accesses in the three loops (spriteFrameOfs,
tileMapOfs, resultOfs, moveHistoryOfs, partyOfs, mainOfs + type * 16, moveTableOfs). The block holds the
offsets as 16-bit words that InitBattleStruct fills at run time, so Ghidra cannot type them as pointers.
Their targets are the ones the EngineBlock section lists; for example, partyOfs is &gParty − A5.

**Doc note for mwc_library.md line 342** (do not apply it here): the bsr helpers no longer take only `block` in
A3. The signatures are now:
- `SeaBattleRecenterOrEscape(battle @A3, exprSp @A4, a5Base @A5)`
- `InitBattleShips(battle @A3, exprSp @A4, a5Base @A5)`
- `SeaBattleDrawStatusNumbers(battle @A3, a5Base @A5)`
- `MapEngineInitPosition(block @A3, exprSp @A4, a5Base @A5)`
- `MapPlaceOtherParties(block @A3, exprSp @A4, a5Base @A5)`
- `MapFindPartyAtPosition(block @A3, a5Base @A5)`
- `MapToScreenCoords(block @A3, exprSp @A4)`
- `MaybeMeleeShiftToPlayer / MaybeMeleeShiftToEnemy / MeleeInitPositions(block @A3, exprSp @A4)`

`MapEngineNearestTown`, `SeaBattlePlayPendingSound` and `MeleePlayPendingSound` keep `block @A3` only. The same
correction applies to the ApplyMeleeBlock line in that file ("take `MeleeBlock *block` in A3").

### Pointer types and indirect jumps (ApplyPointerAndSwitchFixes.java)

**Part A: city pointers.** All three functions walked `gCityData.cities` (0x39BD4 = gCityData + 0x22, stride 0x1C) through a `long`. Typing the A5 register local as `City *` removes every `*(T *)(x + n)` cast. Only locals changed; no global or struct was touched.

| Function | Local | Meaning |
|---|---|---|
| MoveVillains 0x12332 | `city` (A5) | `gCityData.cities[townIndex]`, the candidate town |
| NearestTown 0x1788E | `cityAddr` (A5) | `gCityData.cities[i]`. The name is kept from ApplyLandVoyageLocals |
| AdvanceTreasureRoute 0x12574 | `city` (A5) | `&gCityData.cities[route[stop]]` |

- AdvanceTreasureRoute: prosperity < 0xF5 gets + 10, anything higher is set to 0xFF, so it is capped at 255. For the treasure fleet, gold1000 /= 4.
- NearestTown: `best` is never initialised. With count ≤ 0 (signed test) it returns stack garbage.

**Part B: MWC switch idiom.** RunAnimScript and ExpandFormatArgs dispatch with this sequence:

```
movea.l #table,A0; move.w #N,D1; bra L2
L1: addq.w #4,A0
L2: cmp.w (A0)+,D0; dbeq D1,L1; movea.l (A0),A0; jmp (A0)
```

- It is a linear search over N + 1 `{short value; code *handler}` pairs.
- If nothing matches, it falls through to the last pair, which is the default. That pair's value is a dummy copy of an earlier entry.
- The decompiler can't follow the dbeq search, so each `jmp` gets COMPUTED_JUMP refs plus a `JumpTable(..., override)`, and then the function body is fixed up.
- The decompile now shows `switch (entry->handler)`, with the handler addresses as case values.
- The `bra` right after each `jmp` is dead code and stays outside the body.

| jmp | Table | Cases | Default |
|---|---|---|---|
| 0x23656 | gAnimCmdTable 0x31F38 [10] | NUL ( ) : < > ^ _ \| (`\|` shares AnimCmd_Close with `)`) | 0x23584, next command |
| 0x23736 | gAnimWeightTable 0x31F08 [4] | `(` SkipAnimParens, `:N` total += N - 1, `\|` total + 1 | 0x23702, next char |
| 0x237E8 | gAnimPickTable 0x31F20 [4] | `(` SkipAnimParens, `:N` r -= N - 1, `\|` r - 1 | 0x237B8 |
| 0x27206 | gFormatCases 0x31FDC [9] | % c d h l n s u | 0x271D4, unknown conversions are left in the text |

**New names in RunAnimScript, needed once the cases became visible:**
- `n` (D1w): the dbeq counter, also the `:N` digit accumulator. The old name `level` was wrong.
- `level` (D4w).
- `scan` (D5w): scan position inside a `(...)` group.
- `cmdPos`: the byte position of the current command.
- `drawn`: restored after its hash changed.
- `entry` (A0): `AnimCmd *`.
- `total` (fp-0x4, short): starts as the `(` weight sum, then holds r = Random % total.

**New names in ExpandFormatArgs:**
- `nextArg` (A4).
- `p` (A5 copy): first the conversion char, then the text pointer.
- `n` (D1w): dbeq counter / strlen.

**ExpandFormatArgs quirk:** when `%d` or `%u` has the value 0 and the next format char is `'0'`, the conversion is deleted (Munger with length 0). With a format like `%d0` (tens), 0 therefore prints "0", not "00".

**Not switches: MWC register-linkage helpers.** vdiv, vmul, vlmul, vrmul and MaybeDoubleToIntCore all end with `jmp (A0)`, and that jump is a return:
- The caller does `lea cont(PC),A0; bra helper`.
- vlmul and vrmul instead do `movea.l (SP)+,A0` and fall into vmul.

Each `jmp (A0)` at 0x3183E, 0x31858, 0x318AE and 0x3194E now has FlowOverride.RETURN, and the helpers decompile cleanly:
- vdiv returns the quotient. It returns 0 for den == 0. The remainder in D1 is not visible.
- vmul, vlmul and vrmul show the 16x16 partial-product formula.

**MaybeDoubleToIntCore** is now `ulong MaybeDoubleToIntCore(ushort signExp, ulong mantHi)`:
- The MWC double is DEC-style: sign, 8-bit exponent with bias 0x80, mantissa 0.1mmm with a hidden bit.
- Returns 0 when the exponent is <= 0x80 (|x| < 1).
- Otherwise D0 = 0x80000000 | (signExp & 0x7F) << 24 | mantHi >> 8, and D1 = exponent - 0x80 with the sign in bit 31.
- The continuation shifts D0 right by 32 - D1.

**Callers of the helpers.** The callers' `lea cont(PC),A0; bra helper` used to carry a CALL_RETURN override, which orphaned the continuation code. Those overrides are now CALL:

| bra | Caller | Continuation |
|---|---|---|
| 0x317B8 | lrdiv | 0x317BC |
| 0x317E6 | vldiv | 0x317EA |
| 0x31808 | lrrem | 0x3180C |
| 0x3182E | vlrem | 0x31832 |
| 0x3187C | lrmul | 0x3187E |
| 0x318B4 | idcvt | 0x318B6 |
| 0x318D6 | udcvt | 0x318D8 |
| 0x318E8 | vdcvt | 0x318EA |
| 0x318FC | ldcvt | 0x318FE |

- The script checks that each lea target equals the bra's fall-through and that the continuation is back in the caller's body (the bodies are fixed up).
- vdiv, vmul and MaybeDoubleToIntCore get stack purge -4, i.e. extrapop 0, because the bra pushes no return address. Without it the decompiler shifts SP by 4 after the call, and lrrem read the sign of den instead of num.
- Shared tails stay in their first owner's body: udcvt reuses idcvt's 0x318BC..0x318CA, udcvt / vdcvt use vdcvt's 0x3190C, and lldiv / llrem / llmul jump into lrdiv / lrrem / lrmul. The decompiler follows that flow anyway.

**What the callers now show:**
- lrrem / llrem / vlrem / vrrem: they return the remainder (`extraout_D1`). For the signed versions it is negated when num < 0 (C remainder sign = sign of the dividend).
- lrdiv / lldiv: they negate the quotient when sign(num) != sign(den). The den sign is read through A1 = &den, which vdiv does not touch; the decompile shows `*extraout_A1` (pre-comment at 0x317BC).
- lrmul / llmul: sign fix-up = sign(l1) xor sign(l2), kept in A2.
- idcvt / ldcvt: the result is D0 >> (32 - e), negated for negative x, and saturated to 0x8000 / 0x80000000 when e >= 16 / 32.
- udcvt / vdcvt: negative x gives 0. The decompile shows `in_NF`, the N flag from MaybeDoubleToIntCore's `tst.l D1` (pre-comments at 0x318D8 / 0x318EA). They saturate to 0xFFFF / 0xFFFFFFFF.
- For |x| < 1, MaybeDoubleToIntCore's own `rts` returns 0 straight to the converter's caller, skipping the continuation. The decompiler models this as a return of 0 that then flows through the continuation, and the result is still 0.

**Spot-checks:** NumToString (lrmul / lrdiv / lrrem) and rand (lrmul) decompile unchanged. Those callers depend only on the callee prototypes, which did not change.

### Leftover fixes (ApplyLeftoverFixes.java)

**Named variables that were still `undefined*`**

| Function | Variable | Now |
|---|---|---|
| DrawPictureEx | `height` | `short`, 121. It is written but never read, because `frame.bottom` uses the constant directly |
| LoadResource, LoadPreloadResource | `length` | `Size`, the 4-byte length stored in front of the resource data. `read()` gets only `length._2_2_` (the low word) and sign-extends it, so data of 32,768..65,535 bytes would overrun the handle (Fread to the end of the file) and data over 65,535 bytes would be cut short or overrun (an original quirk) |
| DrawSeaSparkles | `sparkleH` / `sparkleV`, `sparkleH2` / `sparkleV2` | `sp->h` / `sp->v` pushed for MoveTo in phase 6 (screen pass, then offscreen pass) |
| DrawSeaSparkles | `savedBottom`, `savedTop`, `savedRight`, `savedRowBytes`, `savedLeft`, `savedBaseAddr`, `savedFgColor` | gThePort's portBits and fgColor, saved before the loop. Each pass switches portBits to `offscreen` (*gSpriteOffscreen) and back. `i` is the sparkle loop index (D7) |
| ShowPersonalStatus | `wealth` | gPersonalGold10, pushed early for ShowCStrWindowFormatted |
| ExpeditionReport | `fortyLo` | the low word of the double 40.0 (dicvt(40)) |

The 2-byte pieces (sparkleH/V and sparkleH2/V2, savedTop/Right/RowBytes/Left, wealth, fortyLo) have to stay `undefined2`. The decompiler joins each of them with a neighbouring word into a 4- or 8-byte value, and any type set on them is rejected with "WARNING: Unable to use type for symbol". So they get a name only.

**Register argument**
- `void DecryptOpenResFile(short key /D6w/)`: OpenResFile passes the key with `move.w D0w,D6w; bsr`. The caller now reads `DecryptOpenResFile((short)checkResult)`, and the body uses `key` instead of `unaff_D6w`.
- The other `in_D0` / `unaff_D3` / `unaff_D6` / `in_stack_` cases are not register arguments, so they are left alone:
  - **Garbage upper bits from partial writes:** `DrawTileString` in_D0 / unaff_D6, `LostRelativeNews` in_D0, `PixelBitIndex` in_D0u.
  - **Uninitialised on some path:** `AddTreasureMapPiece` unaff_D6b, `InquireAboutVillains` unaff_D6w.
  - **Stack tricks:** `SupexecRestOfCaller`, whose argument is its own return address, and `MaybeDoubleToIntCore`, the MWC internal that reads the double above its return address.
  - **Original bug already documented:** `AskFamilyName` in_stack (DrawWrappedLines).
  - **`GetSteeringInput(short mode, short heading)`:** `heading` is pushed only for mode 2 (SeaBattleStep, MapVoyageEngine). The callers that pass one argument (LandBattleStep ×2, MapVoyageEngine mode 3, MeleeStep, SunSightLoop) show `(short)(unaff_Dn >> 16)` as the second argument. Making the function varargs would turn `heading` in its body into `in_stack_`, so the signature is kept.

**Plate comments added:** ShowMSprCentered, main, FixupMSprBaseAddr, BlockMove, trampoline_to_diskcheck, GetHandleSize, NewPtr, and the MidiSend3 thunk at 0x2CB94 (`JMP 0x2E47A`, called by SoundUpdateChannel).
- **ShowMSprCentered:** the mask bitmap is the image bitmap at `baseAddr + height × rowBytes`. Destination = (160 − right / 2 + left, 100 − height / 2 + top), clip (0,0)-(319,199).
- **BlockMove:** overlap-safe. Addresses are masked to 24 bits. It copies backwards when dst lies inside (src, src + n), and copies long words only when src and dst are both even.
- **trampoline_to_diskcheck (0x2857C):** not a function, only `BRA.W 0x2869C`. It is the target of OpenResFile's self-patched BRA at 0x28682 and jumps back into OpenResFile's disk-check code. Its decompile therefore reads OpenResFile's frame through `unaff_A6`.

**TOS trap stubs ("bad instruction"):** the 33 XBIOS / GEMDOS / BIOS stubs (Keytbl … Setexc at 0xF00000 / 0xF00100 / 0xF00300) were in *uninitialized* fake blocks, so the decompiler had no bytes to decode at the entry.
- **Fix:** the three blocks are converted to zero-filled initialized memory, and each stub gets one `RTS` (0x4E75) with a 2-byte body. A stub now decompiles as `return in_D0;` (or `return;`).
- **Kept as they were:** prototypes, custom storage, purge −4, Pterm's no-return flag and the trap-site CALLOTHER_OVERRIDE_CALL references.
- **Check:** across all 120 callers there is no `__m68k_trap`, and the callers are unchanged (including LoadFileSelector, OpenResFileWithDiskPrompt and ReadSaveHeader).

**"Unknown calling convention" (44 functions):**
- **Fix:** `Function.setCallingConvention("__stdcall")` changes only the convention name and keeps custom storage. The float helpers keep their D0:D1 double returns and stack parameters, and the register routines (SetPixel, PixelBitIndex, the cursor and keyboard routines, vdiv, dmul) keep their register storage.
- **Check:** all 102 callers were decompiled before and after. The only difference is the removed warnings, so VisitMerchant, Retire and DividePlunder are identical.
- **Why the earlier test went wrong:** it presumably went through `updateFunction` with dynamic storage, which recomputes the parameter locations.
- **Side effect:** none on the 96 `(undefined)` casts, which are still there.

### Merged globals (FixMergedGlobals.java, FixMergedGlobalComments.java)

The decompiler warning "Globals starting with '_' overlap smaller symbols at the same address" came from one `clr.l` / `clr.w`
spanning two smaller globals. The decompiler then invented a merged name (`_gMouseDX`, `_errno`, …). The pairs are really
Points, so they are now typed as such:

| Address | Was | Now |
|---|---|---|
| 0x381E2 | `gMouseDX`, `gMouseDY` | `Point gMouseDelta`: motion accumulated by the IKBD packet handler (h = dx, v = dy) |
| 0x381E6 | `gMouseX`, `gMouseY` | `Point gMousePos`: mouse position, clamped to 0..319 / 0..199 |
| 0x381EA | `gCursorLeft`, `gCursorTop` | `Point gCursorTopLeft`: top-left of the drawn cursor (position − hot spot) |
| 0x37418 | `errno` (no data type) | `short errno` (every write is `move.w`) |
| 0x38202 | `byte gCursorShielded` | `CursorShield gCursorShielded {byte shielded; byte pad;}`: ShieldCursor sets `.shielded = 0xFF` (st); InitMouseDriver clears both bytes (clr.w) |

- FixMergedGlobalComments.java rewrote the 14 comments that used the old names. Read `gMouseX` in the older sections of this file as `gMousePos.h`, and so on.
- It also added the missing AskMonth header. AskMonth is the intro quiz's first question ("When will the treasure fleet arrive?"): 12 month names in two columns at x 14 / 134, y 30..70. It returns the month 0..11, which RunIntroScript turns into gSetupId = (month + 2) × 2 before the early / late question and CheckQuizAnswer.

## Decompile clean-up, round 3 (2026-11-23)

### Engine A5 offset fields (ApplyEngineOffsetComments.java)

The three engine loops (SeaBattleStep, MapVoyageEngine, MeleeStep) load A5 = 0x37D1C (`gEngineA5Base`) and reach globals as `A5[block->xxxOfs + k]`. Each offset is stored at run time as `&global - 0x37D1C`. The script puts a pre-comment on every A5-indexed instruction in the loops (67 sites: SeaBattleStep 21, MapVoyageEngine 21, MeleeStep 25), naming the global and field it reaches. It also appends an "A5 offset fields" table to each loop's function comment. The script can be re-run: it overwrites the comments and replaces the table.

**Offset values.** All are constants except the city / enemy-ship offsets.

| Field (block offset) | Set by | Value | Global reached |
|---|---|---|---|
| mainOfs +0x80 | InitBattleStruct | 0x2788 | `gMainTables` 0x3A4A4 (`speed[type][sector]` = +type·16 + sector; `aiManoeuvre` = +0x80) |
| spriteFrameOfs +0x84 | InitBattleStruct | 0x6772 | `gSpriteFrame` 0x3E48E (MSprId8[8]) |
| moveHistoryOfs +0x86 | InitBattleStruct | 0x680E | `gMoveHistory_gLandUnits` 0x3E52A |
| resultOfs +0x8A | InitBattleStruct | 0x6CA0 | `gEngineResult` 0x3E9BC |
| citiesOfs +0x90 | InitBattleStruct | 0x1EB8 | `gCities` 0x39BD4 (City[] inside `gCityData`) |
| partyOfs +0x94 | InitBattleStruct | 0x02F3 | 0x3800F = **`gParty` − 1** |
| hiddenSitesOfs +0x96 | InitBattleStruct | 0x32AA | `gHiddenSites` 0x3AFC6 (constant; none of the loops reads it) |
| Sea cityOfs +0x46 | SeaBattle | `gCurrentCity` − A5 | the current City (changes per call) |
| Sea enemyShipOfs +0x98 | SeaBattle | `gEncounterShip` − A5 | the encounter ShipRecord (changes per call) |
| Sea panelOfs +0x9C | SeaBattle | −0x72E | `gSeaPanelLayout` 0x375EE |
| Sea / Voyage tileMapOfs +0x4A / +0x52 | SeaBattle / SailVoyage | 0x688E | `gScreenTiles` 0x3E5AA (`+row·40 + col`) |
| Voyage cityOfs +0x2E | SailVoyage, MapEngineNearestTown | `gCurrentCity` − A5, then the nearest `gCities[n]` | City (+1 x, +2 y) |
| Voyage mainOfs2 +0x9E | SailVoyage | 0x2788 | `gMainTables` (same value as mainOfs) |
| Melee moveTableOfs +0x9C | MeleeSetup | 0x235C | `gFencingMoves` 0x3A078 |

**Derived offsets.**
- MeleeStep: `stateBaseOfs = moveTableOfs + 0x10` points at `gFencingMoves.states`, and `stateBaseOfs − 0x10 + bits` reads `joyToCommand`. `playerStateOfs`, `oppStateOfs`, `playerPoseOfs` and `oppPoseOfs` are `stateBaseOfs + id·0x18`, i.e. `states[id]`. The fields at k are: +0 partFrame, +3 partDx, +6 partDy, +9 pose, +9+cmd `next[cmd−1]`, +0x13 altNext, +0x14 step, +0x15 attack, +0x16 guard, +0x17 code.
- MapVoyageEngine: `stormRecOfs = moveHistoryOfs + (i+1)·0x18` is storm record i. These are 24-byte records in the `gMoveHistory_gLandUnits` buffer, copied to and from `block->stormX..`.

**Per-engine uses**
- **SeaBattleStep:**
  - `gSpriteFrame` slots: 1 player ship, 3 enemy ship, 4/5 shot splash, 2/0 hit sprites; slots 4–7 are initialised to 0x11/0x11/0x16/0x16.
  - `gSeaPanelLayout`: playerSpeedX / enemySpeedX and speedY, for the speed digits.
  - At the end it writes `gEngineResult` = event and the `gParty` fields crew, cannon and `ships[0]` (= type + (damage & 0xF0)).
  - It then writes `gMoveHistory_gLandUnits` byte 0: −1, or the other ship with the highest type (only when fort = 0, aiStance bit 1 is clear and enemyDamage < 16).
- **MapVoyageEngine:**
  - `gEngineResult` is used as a 4-byte Point: words +0 / +2 = viewX·2 / viewY·2, read back as a long for BuildMapView. At exit, byte 0 = eventCode.
  - The party loop: `partyOfs + i·0x1C` for i 3..0 reaches `gParty` (i = 0) and `gOtherParties[i−1]` 0x3802C. It reads shipCount, crew, and food as `foodTons:foodFrac`, a 16-bit value made from bytes +8 and +0xC.
  - It writes `gParty.x/.y` = mapX/mapY.
  - On a reef, `gMoveHistory_gLandUnits` byte 0 = the last ship with type > 1.
- **MeleeStep:**
  - `gSpriteFrame` slots 3..5 = player parts (+0x80) and 0..2 = opponent parts (+0xA0).
  - `gMoveHistory_gLandUnits` is a 16-byte ring of move codes, written at `(frame>>1)&0xF` and replayed by the AI at `((frame>>1) − aiDelay)&0xF`.

**Quirks / doc corrections**
- `partyOfs` is `gParty − 1` (0x3800F, the last byte of `gFreeMasters`). So `partyOfs + k` is Party byte k−1: +1 x, +2 y, +3 crew, +5 cannon, +0xF shipCount, +0x11 morale, +0x14 ships[0]. The `A5_00F` / `A5_014` labels in the loops are only 0x37D1C + displacement, not real globals.
- open_data.md's "+0x98 ship record, +0x9C table (Data 1 / 0xF8D2)" mixes up the engines. In SeaBattleBlock, +0x98 = enemyShipOfs and +0x9C = panelOfs (−0x72E → `gSeaPanelLayout`, not Data 1). In MeleeBlock, +0x9C = moveTableOfs (→ `gFencingMoves`, the 'Data' 1 copy). In VoyageState, +0x9E = mainOfs2.
- `gEngineResult` is typed as 1 byte, but MapVoyageEngine uses 0x3E9BC..0x3E9BF as a Point.

**Typed alternative:** not done. The offsets are loaded from the block at run time, and the decompiler already folds A5 to the constant, so a typed pointer local would not replace the indexing cleanly. The comments are the deliverable.

### Engine base, engine result, DrawShipDamage (ApplyEngineBaseAndResult.java, ApplyDrawShipDamageReturn.java)

- **The `A5_001` … `A5_017` labels are deleted.** ApplyGlobals.java had put them at 0x37D1D … 0x37D33, but they are only the engine base plus a displacement, not globals. The decompile showed things like `(&A5_014)[battle->partyOfs]`.
  - `gEngineA5Base` 0x37D1C is now `byte[0x1C]`, up to the end of gMerchantPictureVariants, whose last 14 towns' bytes these are.
  - The accesses now read `gEngineA5Base[battle->resultOfs]` and `*(short *)(gEngineA5Base + battle->panelOfs + 8)`.
  - The comments of ApplyEngineOffsetComments.java say which global each offset reaches.
  - Re-run this script after ApplyGlobals.java.
- **`gEngineResult` 0x3E9BC** was `undefined1`, and 0x3E9BD … 0x3E9C3 are unused. It is now `union EngineResult`:
  - `code`: the exit code (sea battle event, land battle 2 won / 3 lost, melee 4 = again, voyage event);
  - `mapView` (Point): where MapVoyageEngine stores viewX·2 / viewY·2 for BuildMapView (through A5 + resultOfs).

  All direct users read `gEngineResult.code`.
- **`short DrawShipDamage(...)` 0x1ECB8** returns a value the old `void` prototype dropped. With level = damage / 16 − 1, it returns:
  - −1 if the player's level is ≥ 4 (sunk);
  - else −2 if the enemy's level is ≥ 4;
  - else 0.

  SeaBattleStatusMessage now reads `result = DrawShipDamage(...)` instead of an `extraout` value.
- **The 16-bit (sign-extended) resource length** in LoadResource / LoadPreloadResource never triggers: the largest of the 373 + 144 resources in APIRATES.REZ / BPIRATES.REZ is 15,451 bytes.

### PIRATES.PRG, the AUTO loader (ApplyLoaderPRG.java)

Program `PIRATES_PRG_base10000.bin`. `ghidra_scripts/ApplyLoaderPRG.java` is re-runnable and replaces LoaderAnnot.java, which should not be re-run: it would bring back the old library names and the function at 0x10474. The dump is in `decompiled/PIRATES_PRG.c` (36 functions, of which 23 are stubs). It has no failures, no `__m68k_trap` and no generated names. The only warnings are 8 × "Subroutine does not return", on the Pterm / exit paths.

**What the loader does** (`main` 0x10122, called by the MWC crt0 `_start`):
1. Line-A init ($A000) and hide the mouse ($A00A). The mouse is never shown again; the $A009 at 0x1047A is dead code.
2. Read and save the 16 colours with `Setcolor(i, 0)`, which also sets each one to black. Save `Getrez`, then `Setscreen(-1, -1, 0)` switches to low resolution.
3. `Malloc(0x4800)`.
4. If the current drive is a floppy (`Dgetdrv() < 2`): `Dsetdrv(0)` unless it is already A:, then `Dsetpath("\")`. On a hard disk the current drive and directory are kept.
5. Open `XPIRATES.REZ` and `Fseek` to offset 4. Read the 32-byte logo palette, then 0x4800 (18432) bytes of logo: 192 × 192 pixels, 4 interleaved planes, 96 bytes a row. Close the file.
6. Copy the logo to `Physbase` + 32 bytes, i.e. x = 64, y = 0. Each row is 96 bytes followed by a 64-byte skip, so 160 bytes a screen row. Then `Mfree`.
7. `FadeInPalette(logoPalette)`, then `Setpalette(logoPalette)`.
8. `InstallJunkVectors`, then `Pexec(0, "PIRATES.DAT", "", "")`. The command tail and the environment are both empty. The logo stays on screen while the game loads.
9. `RestoreVectors`, restore the palette and the resolution, and return the Pexec result. Only its low word is kept, and that becomes the exit code.

Any failure in steps 3–5 ends in `Pterm(1)` without restoring the palette or the resolution.

**FadeInPalette(ushort *target)** 0x10328 fades from black to the target palette.
- `cur[16]` starts at 0.
- For `level` 7..1 and each colour `i`, every R / G / B component whose target is ≥ level goes up by one. A component of value t therefore reaches t at level 1.
- After each colour it calls `Setpalette(cur)` and busy-waits `level * 100` counts.
- Setpalette and the delay run once per colour, not once per level.

| Function | Locals |
|---|---|
| main | `savedPalette`, `savedRez`, `logoPalette`, `logoBuf`, `handle` (also holds the Pexec result), `unused` (cleared at entry, never read); registers `i` (colour), `row`, `x` (byte in the row), `src`, `dst`, `fd`, `screen`, `oldColor`, `result` |
| FadeInPalette | `cur`, `level`, `i`, `component`, `delay`, `delayEnd` (level · 100), `curp`, `targetp` |
| InstallJunkVectors / RestoreVectors | `n` (dbf count 9), `src` / `srcNext` (junk longs), `vec` (vector pointer), `save` / `saveNext` (saved_vectors) |
| _start | `entry` (current environment string), `s` / `p` (string scan), `c`, `vec` / `vecNext` (pointer-vector slots), `argv`, `stackTop`, `result` |
| dup / dup2 / _getfhtype / _setfhtype / _aliasfh | `rc` (GEMDOS result), `newFd`, `type` (handle letter), `err` (_seterrno), `p`, `c`, `letter` |

The decompiler keeps two values in registers instead of their frame slots: `rez` instead of savedRez, and `buf` instead of logoBuf. The frame slots are still named.

**Anti-debug vectors** (`InstallJunkVectors` 0x10488, which runs in supervisor mode through SupexecRestOfCaller):
- It saves 14 vectors in `saved_vectors` (0x107E0).
- Each vector gets 4 bytes of the copyright string at 0x1072C, OR 1. Bytes 4–5 ("te") are skipped.
- The odd value makes any use of the vector end in an address error. That covers a debugger's ILLEGAL breakpoint, the trace exception (single step) and the unused TRAPs.
- TRAP #1, #2, #13 and #14 (GEMDOS, AES/VDI, BIOS, XBIOS) are left alone.

| Vector | Address | Value |
|---|---|---|
| illegalInstruction | 0x10 | 'Pira' 0x50697261 |
| trace | 0x24 | 's! S' 0x73212053 |
| trap0 | 0x80 | 'T co' 0x5420636F |
| trap3..trap12 | 0x8C..0xB0 | 'pyri', 'ght!' (0x67687421), '1989', ' MPS', ' Lac' (0x204C6163), 's /!' (0x73202F21), 'Mics' (0x4D696373), 'opro', 'se S', 'oftw' |
| trap15 | 0xBC | 'are/' 0x6172652F |

`RestoreVectors` 0x104F0 puts all 14 back after PIRATES.DAT has returned.

**What PIRATES.DAT checks against.** I recomputed all three values below with the DAT's CRC16_Words (MSB first, over big-endian words):
- **VerifyLoaderVectors_A:** CRC-16 over the 13 vectors without the trace vector (26 words). The init / poly is the trace vector's high / low word (0x7321 / 0x2053). The result is 0x64A5, which only the loader's values give.
- **DiskProtectionCheck:** uses the same trace words (init 0x7321, poly 0x2053) for its code CRC (key 0xD14F).
- **VerifyLoaderVectors_B:** CRC-16 over all 14 vectors, init 0x0110, poly 0x0064. It gives 0xB52C only with trace = 0, i.e. after ClearTraceVector. With the loader's trace value it gives 0x7038.
- So the game cannot run without PIRATES.PRG having installed exactly these values first.

**SupexecRestOfCaller** 0x1047E:
- It is called with BSR as the first instruction of a routine.
- It calls `Supexec`(BSR return address), so the rest of the caller runs in supervisor mode and its RTS returns into Supexec.
- Then `ADDQ #6, SP` drops the opcode word and the BSR return address, and the RTS returns to the caller's caller.
- The decompile shows `Supexec(in_stack_00000000)`, as in the DAT.

**crt0 (`_start` 0x10000, `void _start(BASEPAGE *basepage)`):**
- Pointer vectors are built after the BSS (`_argvbase`): first envp from the environment strings, up to an `ARGV` entry. `ARGV=xxx` sets `_iovector = xxx`.
- Then argv comes from the strings after that entry. Without ARGV, argv = {`_cmdname` "", the words of the command tail}.
- SP = argv end + `_stksize` (640). `p_hitpa` = SP, then `Mshrink`.
- `_stksize` is then overwritten with the argv end.
- Without ARGV, crt0 makes handle 4 = dup(2) and handle 2 = dup(0).
- Then A6 = 0 and `exit(main(argc, argv, envp))`.
- Library functions: `exit`, `_finish`, `_exit`, `dup`, `dup2`, `_getfhtype`, `_setfhtype`, `_aliasfh` (never called; returns −35 / −37), `_seterrno`. They are typed with 16-bit int (`short`).

**Decompiler fixes:**
- **TOS trap stubs:** these are initialized fake blocks with one RTS per stub, as in the DAT:
  - XBIOS at 0xF00000 + 4·fn: Physbase, Getrez, Setscreen, Setpalette, Setcolor, Supexec. The layout differs from the DAT's, where the stubs are packed.
  - GEMDOS at 0xF00100 + 4·fn: Dsetdrv, Dgetdrv, Dsetpath, Fopen, Fclose, Fread, Fseek, Fdup, Fforce, Malloc, Mfree, Mshrink, Pexec, Pterm (no-return).
  - All 31 trap sites have override references.
- **Line-A:** Ghidra's 68000 SLEIGH has no line-A opcodes.
  - The words at 0x10474 / 0x10476 / 0x1047A are now data (`LineA_InitHideMouse_code`, `LineA_ShowMouse`).
  - The function is a stub `LineA_InitHideMouse` in the fake block LINEA at 0xF00400.
  - main's JSR at 0x1012E has a CALL_OVERRIDE_UNCONDITIONAL reference to that stub. No program bytes were changed.
- **Removed and restored code:**
  - Bogus constant-propagation references from main were deleted: the screen writes at 0x22.. and the buffer reads at 0x48.. / 0x7A00042. They came from when the trap results were unknown.
  - Once exit became no-return, Ghidra cleared the crt0 tail (`move.w #0x4c / trap #1` at 0x1011C). It is disassembled again and labelled `_start_after_exit`.
- **New types:** `/TOS/BASEPAGE` and `/Pirates/M68kVectors` (the same field names as in the DAT), typed as `gVectors` at 0.
- **Calling conventions:** every "unknown" convention is now `__stdcall`.

**Quirks:**
- **Uninitialised D3 in crt0:** D3 records whether ARGV was found. With an empty environment, crt0 jumps straight to the command-tail parsing and never sets D3. The handle remapping then depends on whatever D3 holds at start-up (the decompile shows this as `unaff_D3`).
  - The loader passes an empty environment to PIRATES.DAT, and the DAT uses the same crt0. So the game always takes this path.
- **Pexec errors are not checked:** a missing PIRATES.DAT just returns the (negative) error as the exit code, after the palette and the resolution are restored.
- **Junk value for 0xA0:** it is 's / ' OR 1 = 's /!' — the space (0x20) becomes '!' (0x21). The CRC values above include this.

**Corrections to the existing docs (not applied):**
- README.md, `ghidra_input/` row: the PRG image also includes its zeroed BSS: 2,072 bytes = TEXT 0x70A + DATA 0xD6 + BSS 0x38 (`saved_vectors`). Only the DAT is mentioned.
- mwc_library.md, PIRATES.PRG data row:
  - add `_argvbase` 0x10724. It is the envp vector, not argv; argv follows it.
  - the same applies to the DAT's `gArgv` 0x3741A, which crt0 sets to the envp array (A0), not argv. Unverified in the DAT beyond crt0.
- disk_protection.md and self_modifying_code.md: no errors found.
  - "PIRATES.PRG: none" (no SMC) is right; the loader writes only its BSS and the exception vectors.
  - The check A / B values (0x64A5, 0xB52C) and the trace value 0x73212053 are confirmed.
  - disk_protection.md could add that check B over the loader's values (before ClearTraceVector) gives 0x7038.
- LoaderAnnot.java's names are superseded: `_cleanup` → `_finish`, `_iovec_get` / `_iovec_set` → `_getfhtype` / `_setfhtype`, `_devopen` → `_aliasfh`, `_seterr` → `_seterrno`, `s_empty` → `_cmdname`. Its main plate says "Load the 32-byte palette (offset 4)"; that is correct, the file is read after an Fseek to 4.
