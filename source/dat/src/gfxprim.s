/ gfxprim.s - module 43 (0x2E686-0x2F082): the low-level QuickDraw primitives:
/ lines, pixels, rectangle fill / invert, text and CopyBitsLow.
/
/ DrawLineLow and SetPixel patch their own code from the opcode tables
/ gPixelPlotOps / gLinePlotRegOps (in blit.s's text) for the pen colour.
/ The fonts, edge masks and row offsets they use are blit.s's shared data.
/
/ Source conventions (all assembly modules of PIRATES.DAT):
/ * Mark Williams C 3.0.5 'as': '/' comments, '$' immediates, C names + '_'.
/ * Local labels are named after what the code does there, and the comment on
/   each gives its Ghidra address ('/ 0x2e75a'), so the file reads next to the
/   listing (extracted/analysis/decompiled/PIRATES_DAT.lst).
/ * The 3.0.5 assembler has no absolute-short addressing and mis-encodes a few
/   forms (movep from memory, movep.w, bsr.s 128 bytes back). Those
/   instructions are written as .word with the instruction in the comment
/   ('0x24.w' = absolute short), relocated longs in them as .long. It stores
/   a negative byte immediate as 0xFFxx, so byte immediates are unsigned.
/ * Functions get the Ghidra name; the header above each one is the decompile's
/   comment. Most take their arguments in registers, as the header says.
/ * Converted with source/tools/dis2mwc.py from the listing, the relocation
/   table and names_dat.tsv, then edited by hand; it assembles to the shipped
/   bytes (trymodule.py prints MATCH).

	.shri

/ ----------------------------------------------------------------------
/ void DrawLineLow(GrafPort *port,short h,short v)
/
/ Registers (saves D3-D7/A5, clobbers D0-D2/A0-A2): A5 port, D0/D1 pen h/v, D2/D3 target, then D2 =
/ dx, D3 = |dy|, D7 = +-160 line step, A0 screen word, D0 bit (PixelBitIndex). Flat lines: D6
/ steps, D5 error, D1..D4 the 4 plane words of the chunk, fp-2 |dy|, fp-4 dx. Steep lines: D4
/ steps, D5 error, pixels set in memory. A1/A2 table / patch target while patching.
/ 4-plane Bresenham line from port->pnLoc to (h, v) (screen coordinates) in port->fgColor (XOR when
/ mode bit 1 is set: opcode set colour + 16), patches its own plot opcodes (SMC), leaves the pen at
/ (h, v). Same point -> SetPixel, same row -> FillRectLow, otherwise flat (|dy| < dx,
/ gLinePlotRegOps) or steep (gPixelPlotOps).
	.globl	DrawLineLow_
DrawLineLow_:
	link	a6, $-4
	movem.l	$0x1f04, -(a7)	/ d3-d7/a5
	movea.l	8(a6), a5
/ D0/D1 = pen (h, v), D2/D3 = target (h, v), sorted copies for the bounding box
	movem	14(a5), $0x3	/ d0-d1
	movem	12(a6), $0xc	/ d2-d3
	cmp	d0, d2
	bpl	BoxHSorted
	exg	d0, d2
BoxHSorted:		/ 0x2e6a6
	cmp	d1, d3
	bpl	BoxVSorted
	exg	d1, d3
BoxVSorted:		/ 0x2e6ae
/ same row: same point -> SetPixel (A5/D0/D1), otherwise FillRectLow on (D0, D1, D2, D3) and pen := target
	cmp	d1, d3
	bne.s	SlopedLine
	cmp	d0, d2
	bne.s	HorizLine
	bsr	SetPixel_
	bra	ExitLine
HorizLine:		/ 0x2e6be
	movem	$0xf000, -(a7)	/ d0-d3
	move.l	a5, -(a7)
	jsr	FillRectLow_
	lea	12(a7), a7
	move.l	12(a6), 14(a5)
	bra	ExitLine
SlopedLine:		/ 0x2e6d8
/ ShieldCursor on the bounding box (A0 = sp)
	movem	$0xf000, -(a7)	/ d0-d3
	movea.l	a7, a0
	jsr	ShieldCursor_
	addq	$8, a7
	movem	14(a5), $0x3	/ d0-d1
	movem	12(a6), $0xc	/ d2-d3
/ pen := target, then swap endpoints so the line runs left to right
	movem	$0xc, 14(a5)	/ d2-d3
	cmp	d0, d2
	bpl.s	LeftToRight
	exg	d0, d2
	exg	d1, d3
LeftToRight:		/ 0x2e700
/ D7 = +160 (down) or -160 (up) per row, D2 = dx, D3 = |dy|
	move	$160, d7
	sub	d0, d2
	sub	d1, d3
	bpl.s	RowStepSet
	neg	d7
	neg	d3
RowStepSet:		/ 0x2e70e
/ PixelBitIndex: A0 = plane-0 word of the start chunk, D0 = bit 15 - (h & 15)
	bsr	PixelBitIndex_
	cmp	d2, d3
	bpl	SteepLine
/ flat line (|dy| < dx): D6 = dx steps, D5 = error -(dx + 1) / 2, fp-2 = |dy|, fp-4 = dx
	move	d2, d6
	move	d2, d5
	addq	$1, d5
	asr	$1, d5
	neg	d5
	move	d3, -2(a6)
	move	d2, -4(a6)
	move	18(a5), d1
	btst	$1, 23(a5)
	beq	FlatOpsIndex
	add	$16, d1
FlatOpsIndex:		/ 0x2e73c
	asl	$3, d1
	lea	gLinePlotRegOps_, a1
	adda	d1, a1
	lea	FlatPlotOps, a2
	move.l	(a1)+, (a2)+	/ [SMC] copies 4 BSET/BCLR/BCHG/NOP opcodes for the colour from 0x302a0 into 0x2e75a
	move.l	(a1)+, (a2)+
FlatLoadChunk:		/ 0x2e750
/ load the chunk's 4 plane words into D1..D4 (written back when the row or chunk changes)
	move	(a0)+, d1
	move	(a0)+, d2
	move	(a0)+, d3
	move	(a0)+, d4
	subq	$8, a0
FlatPlotOps:		/ 0x2e75a
/ SMC target: per-plane pixel ops patched per colour (from table 0x302a0)
	bset	d0, d1
	bset	d0, d2
	bset	d0, d3
	bset	d0, d4
	subq	$1, d6
	bmi.s	FlatDone
	add	-2(a6), d5
	bmi.s	FlatNextBit
	move	d1, (a0)+
	move	d2, (a0)+
	move	d3, (a0)+
	move	d4, (a0)+
	sub	-4(a6), d5
	adda	d7, a0
	subq	$1, d0
	bmi.s	FlatNextChunk
	subq	$8, a0
	bra.s	FlatLoadChunk
FlatNextBit:		/ 0x2e782
	subq	$1, d0
	bpl.s	FlatPlotOps
	move	d1, (a0)+
	move	d2, (a0)+
	move	d3, (a0)+
	move	d4, (a0)+
FlatNextChunk:		/ 0x2e78e
	moveq	$15, d0
	bra.s	FlatLoadChunk
FlatDone:		/ 0x2e792
	move	d1, (a0)+
	move	d2, (a0)+
	move	d3, (a0)+
	move	d4, (a0)+
	bra	UnshieldLine
SteepLine:		/ 0x2e79e
/ steep line (|dy| >= dx): D4 = |dy| steps, D5 = error -(|dy| + 1) / 2
	move	d3, d4
	move	d3, d5
	addq	$1, d5
	asr	$1, d5
	neg	d5
	move	18(a5), d1
	btst	$1, 23(a5)
	beq	SteepOpsIndex
	add	$16, d1
SteepOpsIndex:		/ 0x2e7ba
	asl	$4, d1
	lea	gPixelPlotOps_, a1
	adda	d1, a1
	lea	SteepPlotOps, a2
	move	(a1)+, (a2)+	/ [SMC] copies 7 words of BSET/BCLR/BCHG/NOP for the colour from 0x300a0 into 0x2e7de
	move.l	(a1)+, (a2)+
	move.l	(a1)+, (a2)+
	move.l	(a1)+, (a2)+
/ byte addressing: A0 + 1 while the bit is in the low byte (D0 < 8)
	btst	$3, d0
	bne.s	SteepPlotOps
	addq	$1, a0
	bra.s	SteepPlotOps
SteepNextRow:		/ 0x2e7dc
	adda	d7, a0
SteepPlotOps:		/ 0x2e7de
/ SMC target: per-plane pixel ops patched per colour (from table 0x300a0)
	bset	d0, (a0)
	bset	d0, 2(a0)
	bset	d0, 4(a0)
	bset	d0, 6(a0)
	subq	$1, d4
	bmi.s	UnshieldLine
	add	d2, d5
	bmi.s	SteepNextRow
	sub	d3, d5
	subq	$1, d0
	bmi.s	SteepNextChunk
	cmpi	$7, d0
	bne.s	SteepNextRow
	addq	$1, a0
	bra.s	SteepNextRow
SteepNextChunk:		/ 0x2e804
	addq	$7, a0
	moveq	$15, d0
	bra.s	SteepNextRow
UnshieldLine:		/ 0x2e80a
/ UnshieldCursor
	jsr	UnshieldCursor_
ExitLine:		/ 0x2e810
	movem.l	(a7)+, $0x20f8	/ d3-d7/a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void PlotPixel(GrafPort *port,short h,short v)
/
/ C entry for SetPixel: plots one pixel at screen (h, v) on port in port->fgColor (XOR if mode bit
/ 1). Loads A5/D0/D1 and calls SetPixel. Unused in this game (no caller, no pointer).
	.globl	PlotPixel_
PlotPixel_:
	link	a6, $0
	move.l	a5, -(a7)
	movea.l	8(a6), a5
	move	12(a6), d0
	move	14(a6), d1
	jsr	SetPixel_
	movea.l	(a7)+, a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void SetPixel(GrafPort *port,short h,short v)
/
/ Registers (no frame, saves nothing, keeps A5 and D3-D7, clobbers D0-D2/A0-A2 through itself and
/ the cursor routines): in A5 port, D0.w h, D1.w v (screen coordinates). Shields the cursor with
/ the rect (h, v, h, v) passed in A0, PixelBitIndex gives A0 (chunk word) and D0 (bit), A0 + 1 if
/ the bit is in the low byte (byte-wide BSET/BCLR, bit mod 8), D1 = (fgColor, + 16 in XOR mode) *
/ 16, then pea UnshieldCursor / pea gPixelPlotOps + D1 / rts runs the colour's entry in place,
/ whose RTS goes to UnshieldCursor, which returns to the caller. Called by DrawLineLow for a
/ zero-length line and by PlotPixel.
	.globl	SetPixel_
SetPixel_:
/ push (h, v) twice = Rect (h, v, h, v), A0 = sp for ShieldCursor
	movem	$0xc000, -(a7)	/ d0-d1
	move.l	(a7), -(a7)
	movea.l	a7, a0
	jsr	ShieldCursor_
	addq	$4, a7
/ restore D0/D1 = h/v (ShieldCursor clobbers D0-D2)
	movem	(a7)+, $0x3	/ d0-d1
/ PixelBitIndex: A0 = chunk word, D0 = bit 0..15
	bsr	PixelBitIndex_
/ bit < 8: A0 + 1 - memory BSET/BCLR work on one byte with the bit number mod 8
	btst	$3, d0
	bne.s	PixColour
	addq	$1, a0
PixColour:		/ 0x2e856
/ D1 = (fgColor, + 16 in XOR mode) * 16: offset of the colour's gPixelPlotOps entry
	moveq	$0, d1
	move	18(a5), d1
	btst	$1, 23(a5)
	beq	PixOpsIndex
	add	$16, d1
PixOpsIndex:		/ 0x2e86a
	asl	$4, d1
/ push UnshieldCursor, then gPixelPlotOps + D1, RTS jumps into the entry, whose RTS runs UnshieldCursor
	pea	UnshieldCursor_
	pea	gPixelPlotOps_
	add.l	d1, (a7)
	rts

/ ----------------------------------------------------------------------
/ uint PixelBitIndex(GrafPort *port,short h,short v)
/
/ Registers (leaf, no frame, saves nothing, clobbers D1): in A5 port, D0.w h, D1.w v (screen
/ coordinates), out A0 = port->portBits.baseAddr + gScreenRowOffset[v] + ((h >> 1) & ~7), the
/ plane-0 word of h's 16-pixel chunk, and D0 = (15 - h) & 15, the bit of h in that word. Ghidra
/ models only the D0 result. No clipping, assumes 160-byte lines. Called (BSR) by DrawLineLow and
/ SetPixel.
	.globl	PixelBitIndex_
PixelBitIndex_:
/ D1 = gScreenRowOffset[v]: byte offset of line v
	lea	gScreenRowOffset_, a0
	add	d1, d1
	move	0(a0,d1), d1
/ A0 = port->portBits.baseAddr + line offset
	movea.l	(a5), a0
	adda	d1, a0
/ A0 += (h >> 1) & ~7: 8 bytes (4 plane words) per 16-pixel chunk
	move	d0, d1
	asr	$1, d1
	andi	$-8, d1
	adda	d1, a0
/ D0 = (15 - h) & 15: bit number of h in the plane word (MSB = leftmost pixel)
	neg	d0
	addi	$15, d0
	andi	$15, d0
	rts

/ ----------------------------------------------------------------------
/ void FillRectLow(GrafPort *port,short left,short top,short right,short bottom)
/
/ Registers (saves D3-D7/A5, clobbers D0-D2/A0-A2): A5 port, A0 gColourPlanes[fgColor], A1 edge
/ masks, A2 screen pointer, D0 first chunk, D6 chunks - 1, D5 line skip, D7 rows - 1, D2 mask, D3
/ middle count, D0/D1 merge (old ^ ((old ^ pattern) & mask)), fp-2 right mask, fp-4 left mask.
/ Inclusive edges, left/right swapped if reversed but not top/bottom (bottom < top fills the wrong
/ rows). Assumes 160-byte lines (gScreenRowOffset).
/ Fills the screen rectangle (left, top)-(right, bottom) of port's bitmap with port->fgColor
/ (4-plane edge masks 0x371A0 / 0x371C0).
	.globl	FillRectLow_
FillRectLow_:
	link	a6, $-4
	movem.l	$0x1f04, -(a7)	/ d3-d7/a5
/ A0 = &(left, top, right, bottom) arguments: ShieldCursor takes this Rect in A0
	lea	12(a6), a0
	jsr	ShieldCursor_
	movea.l	8(a6), a5
/ A0 = gColourPlanes[fgColor]: the 4 plane words of the pen colour
	lea	gColourPlanes_, a0
	move	18(a5), d0
	asl	$3, d0
	adda	d0, a0
	move	12(a6), d0
	move	16(a6), d6
	cmp	d0, d6
	bpl	FillLRSorted
	exg	d0, d6
FillLRSorted:		/ 0x2e8d6
/ fp-2 = gRightEdgeMask[right & 15] (A1 + 0x20), fp-4 = gLeftEdgeMask[left & 15]
	lea	gLeftEdgeMask_, a1
	move	d6, d2
	andi	$15, d2
	add	d2, d2
	move	32(a1,d2), -2(a6)
	move	d0, d2
	andi	$15, d2
	add	d2, d2
	move	0(a1,d2), -4(a6)
	lea	gScreenRowOffset_, a2
	move	14(a6), d1
	add	d1, d1
	move	0(a2,d1), d1
	movea.l	(a5), a2
	adda	d1, a2
	andi	$-16, d0
	lsr	$1, d0
	adda	d0, a2
	lsr	$3, d0
	andi	$-16, d6
	lsr	$4, d6
	sub	d0, d6
/ D5 = (19 - chunks) * 8: bytes to the next 160-byte line, D7 = |bottom - top| rows - 1 (starts at top, never swapped)
	moveq	$19, d5
	sub	d6, d5
	asl	$3, d5
	move	14(a6), d7
	sub	18(a6), d7
	bpl	FillRowLoop
	neg	d7
FillRowLoop:		/ 0x2e932
	move	-4(a6), d2
	tst	d6
	beq	FillRightEdge
/ merge each plane: new = old ^ ((old ^ colour) & mask)
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	subq	$8, a0
	move	d6, d3
	subq	$2, d3
	bmi	FillMidDone
	move	(a0)+, d0
	swap	d0
	move	(a0)+, d0
	move	(a0)+, d1
	swap	d1
	move	(a0)+, d1
FillMidLoop:		/ 0x2e982
	move.l	d0, (a2)+
	move.l	d1, (a2)+
	dbf	d3, FillMidLoop
	subq	$8, a0
FillMidDone:		/ 0x2e98c
	moveq	$-1, d2
FillRightEdge:		/ 0x2e98e
	and	-2(a6), d2
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	move	(a2), d0
	move	(a0)+, d1
	eor	d0, d1
	and	d2, d1
	eor	d0, d1
	move	d1, (a2)+
	subq	$8, a0
	adda	d5, a2
	dbf	d7, FillRowLoop
	jsr	UnshieldCursor_
	movem.l	(a7)+, $0x20f8	/ d3-d7/a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void InvertRectLow(GrafPort *port,short left,short top,short right,short bottom)
/
/ Registers (saves D3-D7/A5, clobbers D0-D2/A1-A2, A0 unused): A5 port, A1 edge masks, A2 screen
/ pointer, D0 first chunk, D6 chunks - 1, D5 line skip, D7 rows - 1, D2 mask, D3 middle count, fp-2
/ right mask, fp-4 left mask. XORs each plane with the mask (middle chunks NOT.L), so colour c -> c
/ ^ 15. HideCursor/ShowCursor round it. Inclusive edges, top/bottom not swapped, assumes 160-byte
/ lines.
/ XOR-inverts the screen rectangle (left, top)-(right, bottom) on all 4 planes of port's bitmap.
	.globl	InvertRectLow_
InvertRectLow_:
	link	a6, $-4
	movem.l	$0x1f04, -(a7)	/ d3-d7/a5
/ HideCursor: the whole cursor is hidden while inverting (no ShieldCursor)
	jsr	HideCursor_
	movea.l	8(a6), a5
	move	12(a6), d0
	move	16(a6), d6
	cmp	d0, d6
	bpl	InvLRSorted
	exg	d0, d6
InvLRSorted:		/ 0x2e9fa
	lea	gLeftEdgeMask_, a1
	move	d6, d2
	andi	$15, d2
	add	d2, d2
	move	32(a1,d2), -2(a6)
	move	d0, d2
	andi	$15, d2
	add	d2, d2
	move	0(a1,d2), -4(a6)
	lea	gScreenRowOffset_, a2
	move	14(a6), d1
	add	d1, d1
	move	0(a2,d1), d1
	movea.l	(a5), a2
	adda	d1, a2
	andi	$-16, d0
	lsr	$1, d0
	adda	d0, a2
	lsr	$3, d0
	andi	$-16, d6
	lsr	$4, d6
	sub	d0, d6
/ D5 = (19 - chunks) * 8: bytes to the next 160-byte line, D7 = |bottom - top| rows - 1 (starts at top, never swapped)
	moveq	$19, d5
	sub	d6, d5
	asl	$3, d5
	move	14(a6), d7
	sub	18(a6), d7
	bpl	InvRowLoop
	neg	d7
InvRowLoop:		/ 0x2ea56
	move	-4(a6), d2
	tst	d6
	beq	InvRightEdge
/ edge chunk: each plane ^= mask (colour c -> c ^ 15 inside the mask)
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	move	d6, d3
	subq	$2, d3
	bmi	InvMidDone
InvMidLoop:		/ 0x2ea80
/ middle chunks: NOT.L x 2 inverts all 4 planes of 16 pixels
	not.l	(a2)+
	not.l	(a2)+
	dbf	d3, InvMidLoop
InvMidDone:		/ 0x2ea88
	moveq	$-1, d2
InvRightEdge:		/ 0x2ea8a
	and	-2(a6), d2
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	move	(a2), d0
	eor	d2, d0
	move	d0, (a2)+
	adda	d5, a2
	dbf	d7, InvRowLoop
	jsr	ShowCursor_
	movem.l	(a7)+, $0x20f8	/ d3-d7/a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void DrawText(GrafPort *port,char *text,short len)
/
/ Draws len characters of text (len < 0: up to the NUL) in the 8-pixel proportional font (widths
/ 0x368A0, glyphs 0x369A0) at port->pnLoc in port->fgColor, advancing the pen, mode bit 0 paints
/ bkColor behind the glyphs. Unlike the Mac's DrawText it takes the port explicitly.
	.globl	DrawText_
DrawText_:
	link	a6, $0
	movem.l	$0x1f1c, -(a7)	/ d3-d7/a3-a5
	movea.l	8(a6), a5
	movea.l	12(a6), a4
	move	16(a6), d6
	clr	d7
	jsr	HideCursor_
	tst	d6
	bpl.s	TxtSetup
	move	$0x7FFF, d6
TxtSetup:		/ 0x2eade
	subq	$1, d6
	bmi	TxtDone
	move	18(a5), d0
	asl	$3, d0
	lea	gColourPlanes_, a3
	movea.l	a3, a2
	adda	d0, a3
	btst	$0, 23(a5)
	beq.s	TxtCharLoop
	move	20(a5), d0
	asl	$3, d0
	adda	d0, a2
TxtCharLoop:		/ 0x2eb04
	clr	d0
	move.b	(a4)+, d0
	beq	TxtDone
	lea	gFontWidths_, a0
	adda	d0, a0
	move.b	(a0), d7
	beq	TxtAdvance
	addq	$1, d7
	lea	gFontGlyphs_, a0
	adda	d0, a0
	moveq	$7, d4
	lea	gScreenRowOffset_, a1
	move	16(a5), d0
	subq	$6, d0
	bpl.s	TxtTopClipped
	add	d0, d4
	clr	d0
TxtTopClipped:		/ 0x2eb38
	add	d0, d0
	move	0(a1,d0), d0
	movea.l	(a5), a1
	adda	d0, a1
	move	14(a5), d1
	asr	$1, d1
	and	$-8, d1
	adda	d1, a1
	btst	$0, 23(a5)
	bne.s	TxtBackSet
	movea.l	a1, a2
TxtBackSet:		/ 0x2eb58
	move	14(a5), d3
	and	$15, d3
	cmp	$8, d7
	ble.s	TxtNarrow
	move.l	$0xFFFF, d5
	lsl	d7, d5
	not	d5
	move	d7, d0
	subq	$8, d0
	add	d0, d3
	bra.s	TxtMaskSet
TxtNarrow:		/ 0x2eb78
	clr	d0
	move.l	$255, d5
TxtMaskSet:		/ 0x2eb80
	subq	$8, d3
	neg	d3
	bpl	TxtOneChunk
	add	$16, d3
	lsl.l	d3, d5
	add	d0, d3
TxtSplitRow:		/ 0x2eb90
	clr	d0
	move.b	(a0), d0
	lsl.l	d3, d0
	swap	d0
	swap	d5
	move	(a3), d2
	move	(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	2(a3), d2
	move	2(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	4(a3), d2
	move	4(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	6(a3), d2
	move	6(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	swap	d0
	swap	d5
	btst	$0, 23(a5)
	bne.s	TxtSplitRight
	addq	$8, a2
TxtSplitRight:		/ 0x2ec04
	move	(a3), d2
	move	(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	2(a3), d2
	move	2(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	4(a3), d2
	move	4(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	6(a3), d2
	move	6(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	lea	256(a0), a0
	lea	144(a1), a1
	btst	$0, 23(a5)
	bne.s	TxtSplitNext
	lea	152(a2), a2
TxtSplitNext:		/ 0x2ec74
	dbf	d4, TxtSplitRow
	bra	TxtAdvance
TxtOneChunk:		/ 0x2ec7c
	lsl	d3, d5
	add	d0, d3
TxtOneRow:		/ 0x2ec80
	clr	d0
	move.b	(a0), d0
	lsl	d3, d0
	move	(a3), d2
	move	(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	2(a3), d2
	move	2(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	4(a3), d2
	move	4(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	move	6(a3), d2
	move	6(a2), d1
	eor	d1, d2
	and	d0, d2
	eor	d1, d2
	move	(a1), d1
	eor	d1, d2
	and	d5, d2
	eor	d1, d2
	move	d2, (a1)+
	lea	256(a0), a0
	lea	152(a1), a1
	btst	$0, 23(a5)
	bne.s	TxtOneNext
	lea	160(a2), a2
TxtOneNext:		/ 0x2ecf6
	dbf	d4, TxtOneRow
TxtAdvance:		/ 0x2ecfa
	move	14(a5), d0
	add	d7, d0
	cmpi	$320, d0
	bmi.s	TxtNoWrap
	subi	$320, d0
	addq	$8, 16(a5)
TxtNoWrap:		/ 0x2ed0e
	move	d0, 14(a5)
	dbf	d6, TxtCharLoop
TxtDone:		/ 0x2ed16
	jsr	ShowCursor_
	movem.l	(a7)+, $0x38f8	/ d3-d7/a3-a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ short CharWidth(short c)
/
/ Width of character c in the font width table (0x368A0) + 1, 0 if the character is undefined.
	.globl	CharWidth_
CharWidth_:
	lea	gFontWidths_, a0
	adda	4(a7), a0
	clr	d0
	move.b	(a0), d0
	beq.s	WidthDone
	addq	$1, d0
WidthDone:		/ 0x2ed36
	rts

/ ----------------------------------------------------------------------
/ short TextWidth(char *text,short firstByte,short byteCount)
/
/ Named: pixel width of len characters starting at offset
	.globl	TextWidth_
TextWidth_:
	link	a6, $0
	movea.l	8(a6), a0
	adda	12(a6), a0
	lea	gFontWidths_, a1
	move	14(a6), d2
	clr	d0
	clr	d1
	bra.s	SumWidthNext
SumWidthLoop:		/ 0x2ed54
	move.b	(a0)+, d1
	move.b	0(a1,d1), d1
	beq.s	SumWidthNext
	addq	$1, d1
	add	d1, d0
SumWidthNext:		/ 0x2ed60
	dbf	d2, SumWidthLoop
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void CopyBitsLow(BitMap *src,short srcH,short srcV,BitMap *dst,short dstH,short dstV,short width,
/
/ Registers (saves D3-D7/A3-A4, clobbers D0-D2/A0-A2): A3 src, A4 dst, A0/A1 source/destination
/ pointers, A2 edge masks, D1 bit shift src->dst, D2 mask, D3 old dst word / middle count, D4/D5
/ source/destination row skip, D6 chunks - 1, D7 height - 1, fp-2 left mask, fp-4 right mask. Uses
/ each bitmap's rowBytes, width/height are counts.
/ Copies a width x height rectangle between two 4-plane bitmaps, shifting for the bit offset
/ between srcH and dstH, with the cursor shielded (ShieldCursor ... UnshieldCursor).
	.globl	CopyBitsLow_
CopyBitsLow_:
	link	a6, $-4
	movem.l	$0x1f18, -(a7)	/ d3-d7/a3-a4
	movem	12(a6), $0x3	/ d0-d1
	move.l	8(a6), d2
/ BUG (original): compares the low word of src (BitMap *) with the high word of gCursorScreen (pixel address) - never equal, so the destination rect is always used for ShieldCursor
	cmp	gCursorScreen_, d2
	beq	CBShield
	movem	20(a6), $0x3	/ d0-d1
CBShield:		/ 0x2ed8a
	movem	24(a6), $0xc	/ d2-d3
	add	d0, d2
	add	d1, d3
	movem	$0xf000, -(a7)	/ d0-d3
	movea.l	a7, a0
	jsr	ShieldCursor_
	addq	$8, a7
/ A3 = src BitMap, A0 = src->baseAddr + srcV * rowBytes + (srcH >> 1 & ~7)
	movea.l	8(a6), a3
	movea.l	(a3), a0
	move	14(a6), d0
	mulu	4(a3), d0
	adda	d0, a0
	move	12(a6), d0
	and	$-16, d0
	asr	$1, d0
	adda	d0, a0
/ A4 = dst BitMap, A1 = dst->baseAddr + dstV * rowBytes + (dstH >> 1 & ~7)
	movea.l	16(a6), a4
	movea.l	(a4), a1
	move	22(a6), d0
	mulu	4(a4), d0
	adda	d0, a1
	move	20(a6), d0
	and	$-16, d0
	asr	$1, d0
	adda	d0, a1
	move	20(a6), d3
	move	24(a6), d6
	lea	gLeftEdgeMask_, a2
	move	d3, d0
	andi	$15, d0
	add	d0, d0
	move	0(a2,d0), -2(a6)
	move	d3, d1
	add	d6, d1
	subq	$1, d1
	andi	$15, d1
	add	d1, d1
	move	32(a2,d1), -4(a6)
	add	d3, d6
	subq	$1, d6
	lsr	$4, d3
	lsr	$4, d6
	sub	d3, d6
	move	d6, d0
	asl	$3, d0
/ D5 / D4 = destination / source row skip = rowBytes - 8 - chunks * 8, D7 = height - 1
	move	4(a4), d5
	sub	$8, d5
	sub	d0, d5
	move	4(a3), d4
	sub	$8, d4
	sub	d0, d4
	move	26(a6), d7
	subq	$1, d7
/ D1 = (dstH & 15) - (srcH & 15): bit shift between source and destination
	move	20(a6), d1
	andi	$15, d1
	move	12(a6), d0
	andi	$15, d0
	sub	d0, d1
	bmi	CBShiftLeft
	cmp	$8, d1
	bmi	CBRightRow
	sub	$16, d1
	neg	d1
	subq	$8, a0
	bra	CBLeftRow
CBRightRow:		/ 0x2ee5a
	move	-2(a6), d2
	tst	d6
	beq	CBRightEdge
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	d6, d3
	subq	$2, d3
	bmi	CBRightMidEnd
CBRightMid:		/ 0x2eebc
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	move	d0, (a1)+
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	move	d0, (a1)+
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	move	d0, (a1)+
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	move	d0, (a1)+
	dbf	d3, CBRightMid
CBRightMidEnd:		/ 0x2eef0
	moveq	$-1, d2
CBRightEdge:		/ 0x2eef2
	and	-4(a6), d2
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	-8(a0), d0
	swap	d0
	move	(a0)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	adda	d4, a0
	adda	d5, a1
	dbf	d7, CBRightRow
	bra	CBDone
CBShiftLeft:		/ 0x2ef52
	neg	d1
	cmp	$8, d1
	bmi	CBLeftRow
	sub	$16, d1
	neg	d1
	addq	$8, a0
	bra	CBRightRow
CBLeftRow:		/ 0x2ef68
	move	-2(a6), d2
	tst	d6
	beq	CBLeftEdge
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	d6, d3
	subq	$2, d3
	bmi	CBLeftMidEnd
CBLeftMid:		/ 0x2efd2
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	move	d0, (a1)+
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	move	d0, (a1)+
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	move	d0, (a1)+
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	move	d0, (a1)+
	dbf	d3, CBLeftMid
CBLeftMidEnd:		/ 0x2f00e
	moveq	$-1, d2
CBLeftEdge:		/ 0x2f010
	and	-4(a6), d2
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	move	(a1), d3
	move	(a0)+, d0
	swap	d0
	move	6(a0), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a1)+
	adda	d4, a0
	adda	d5, a1
	dbf	d7, CBLeftRow
CBDone:			/ 0x2f074
	jsr	UnshieldCursor_
	movem.l	(a7)+, $0x18f8	/ d3-d7/a3-a4
	unlk	a6
	rts
