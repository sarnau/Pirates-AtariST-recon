/ asmutil.s - module 39 (0x2C7AE-0x2C9D8): small assembly helpers used by C
/ and the engines: sine / cosine scaling, IntToPString, BlockMoveBackward,
/ padded number drawing, RandomMod, SDiv, WaitTicks, XbiosRandom and the map
/ tile string blitter DrawTileString.
/
/ Shared data: gPowersOf10W (IntToPString) and gSineTable (SinMul). Their
/ order is the reverse of their users' order, so they are one module.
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
/ short SinMulThunk(short angle,short r)
/
/ SinMul(angle, r) with stack arguments.
	.globl	SinMulThunk_
SinMulThunk_:
	move	4(a7), d0
	move	6(a7), d1
	bra.s	SinMul_

/ ----------------------------------------------------------------------
/ short CosMul(short angle,short r)
/
/ CosMulReg(angle, r) with stack arguments (falls into it).
	.globl	CosMul_
CosMul_:
	move	4(a7), d0
	move	6(a7), d1

/ ----------------------------------------------------------------------
/ short CosMulReg(short angle,short r)
/
/ r * cos(angle) / 256: angle + 0x40, falls into SinMul.
	.globl	CosMulReg_
CosMulReg_:
	add	$64, d0

/ ----------------------------------------------------------------------
/ short SinMul(short angle,short r)
/
/ r * sin(angle) / 256, angle 0..255 a full turn (gSineTable, second half negates r).
	.globl	SinMul_
SinMul_:
	and	$255, d0
	tst.b	d0
	bpl.s	SinLookup
	neg	d1
	bclr	$7, d0
SinLookup:		/ 0x2c7d2
	lea	gSineTable_, a0
	adda	d0, a0
	move.b	(a0), d0
	muls	d1, d0
	asr.l	$8, d0
	rts

/ ----------------------------------------------------------------------
/ void IntToPString(short value,char *buf)
/
/ Pascal string of value (length byte, '-', digits) via gPowersOf10W.
	.globl	IntToPString_
IntToPString_:
	and.l	$0xFFFF, d0
	movea.l	a0, a1
	addq	$1, a1
	cmp	$0, d0
	beq.s	ItoaZero
	bpl.s	ItoaNonZero
	move.b	$45, (a1)+
	neg	d0
ItoaNonZero:		/ 0x2c7fa
	lea	gPowersOf10W_, a2
	move	$12, d1
ItoaFindPower:		/ 0x2c804
	subq	$2, d1
	cmp	0(a2,d1), d0
	bmi.s	ItoaFindPower
ItoaDigitLoop:		/ 0x2c80c
	divu	0(a2,d1), d0
	add.b	$48, d0
	move.b	d0, (a1)+
	swap	d0
	ext.l	d0
	subq	$2, d1
	bne.s	ItoaDigitLoop
	bra.s	ItoaSetLength
ItoaZero:		/ 0x2c820
	move.b	$48, (a1)+
ItoaSetLength:		/ 0x2c824
	move.l	a1, d0
	sub.l	a0, d0
	subq	$1, d0
	move.b	d0, (a0)
	rts

/ ----------------------------------------------------------------------
/ void BlockMoveBackward(void *src,void *dst,short count)
/
/ Copies count bytes from src to dst starting at the end (overlap-safe).
	.globl	BlockMoveBackward_
BlockMoveBackward_:
	adda	d0, a0
	adda	d0, a1
	bra.s	BackCopyCount
BackCopyByte:		/ 0x2c834
	move.b	-(a0), -(a1)
BackCopyCount:		/ 0x2c836
	dbf	d0, BackCopyByte
	rts

/ ----------------------------------------------------------------------
/ void DrawNumberPadded(short value,short width)
/
/ DrawNumberPaddedReg(value, width) with stack arguments (falls into it).
	.globl	DrawNumberPadded_
DrawNumberPadded_:
	move	4(a7), d0
	move	6(a7), d1

/ ----------------------------------------------------------------------
/ void DrawNumberPaddedReg(short value,short width)
/
/ Draws value right-aligned to |width| characters, padded with the blank glyph 0xCA
/ (width > 0) or '0' (width < 0), through gTextPort.
/ (Ghidra name DrawNumberPaddedReg, renamed: 16-character symbol limit)
	.globl	DrawNumPadReg_
DrawNumPadReg_:
	link	a6, $-258
	move	d1, -258(a6)
	lea	-256(a6), a0
	ext.l	d0
	jsr	IntToPString_
	move.b	-257(a6), d0
	bpl.s	PadAbsWidth
	neg.b	d0
PadAbsWidth:		/ 0x2c860
	sub.b	(a0), d0
	ble.s	PadDrawText
	ext	d0
	move	d0, -(a7)
	move.b	(a0)+, d0
	movea.l	a0, a1
	adda	(a7), a1
	jsr	BlockMoveBackward_
	move	(a7)+, d0
	lea	-256(a6), a0
	add.b	d0, (a0)+
	move	$202, d1
	tst	-258(a6)
	bpl.s	PadFillCount
	moveq	$48, d1
	bra.s	PadFillCount
PadFillLoop:		/ 0x2c88a
	move.b	d1, (a0)+
PadFillCount:		/ 0x2c88c
	dbf	d0, PadFillLoop
PadDrawText:		/ 0x2c890
	lea	-256(a6), a0
	move.b	(a0)+, d0
	ext	d0
	move	d0, -(a7)
	move.l	a0, -(a7)
	move.l	gThePort_, -(a7)
	jsr	DrawText_
	adda.l	$10, a7
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ short RandomMod(short n)
/
/ XbiosRandom() % |n|, 0 for n == 0.
/ Game rules, see analysis/game_rules.md
	.globl	RandomMod_
RandomMod_:
	tst	d0
	beq.s	RandDone
	bpl.s	RandAbsN
	neg	d0
RandAbsN:		/ 0x2c8ba
	move	d0, -(a7)
	jsr	XbiosRandom_
	divu	(a7)+, d0
	swap	d0
RandDone:		/ 0x2c8c6
	rts

/ ----------------------------------------------------------------------
/ short SDiv(short divisor,short dividend)
/
/ dividend / divisor (signed words), 0 for divisor 0.
/ Game rules, see analysis/game_rules.md
	.globl	SDiv_
SDiv_:
	tst	d0
	beq.s	DivDone
	ext.l	d1
	divs	d0, d1
	move.l	d1, d0
DivDone:		/ 0x2c8d2
	rts

/ ----------------------------------------------------------------------
/ void WaitTicks(long ticks)
/
/ Busy-waits ticks VBLs (gVblCount).
/ Named: busy-waits n VBL ticks (0x3820c)
	.globl	WaitTicks_
WaitTicks_:
	move.l	4(a7), d0

/ ----------------------------------------------------------------------
/ void WaitTicksReg(long ticks)
/
/ WaitTicks with the tick count in D0: busy-waits until gVblCount reaches start + ticks.
	.globl	WaitTicksReg_
WaitTicksReg_:
	move.l	d7, -(a7)
	move.l	d0, d7
	add.l	gVblCount_, d7
WaitVblLoop:		/ 0x2c8e2
	move.l	gVblCount_, d0
	cmp.l	d7, d0
	bcs.s	WaitVblLoop
	move.l	(a7)+, d7
	rts

/ ----------------------------------------------------------------------
/ ulong XbiosRandom(void)
/
/ XBIOS Random() >> 8: 16 random bits.
	.globl	XbiosRandom_
XbiosRandom_:
	move	$17, -(a7)
	trap	$14	/ XBIOS Random
	addq	$2, a7
	lsr.l	$8, d0
	rts

/ ----------------------------------------------------------------------
/ void DrawTileString(char *tiles,void *screen,short x,short y,short count,short transparent)
/
/ Draws count 8x8 tiles (char 'P' = tile 0 of gMapTiles, 32 bytes, 4 planes) at pixel x, line y of
/ screen
/ with MOVEP, transparent: tile pixels of colour 15 leave the screen as it is.
	.globl	DrawTileString_
DrawTileString_:
	link	a6, $0
	movem.l	$0xf18, -(a7)	/ d4-d7/a3-a4
	move	22(a6), d5
	lea	gMapTiles_, a4
	lea	gScreenRowOffset_, a0
	move	18(a6), d0
	add	d0, d0
	move	0(a0,d0), d6
	move	16(a6), d0
	and.l	$-8, d0
	lsr	$1, d0
	bclr	$2, d0
	beq.s	TileAddScreen
	addq	$1, d0
TileAddScreen:		/ 0x2c932
	add.l	d0, d6
	add.l	12(a6), d6
	movea.l	8(a6), a3
	move	20(a6), d7
	bra.s	TileCount
TileLoop:		/ 0x2c942
	movea.l	d6, a0
	clr.l	d0
	movea.l	a4, a1
	move.b	(a3)+, d0
	tst	d5
	bne.s	TileMasked
	sub	$80, d0
	lsl	$5, d0
	adda.l	d0, a1
	move.l	(a1)+, d0
	movep.l	d0, 0(a0)
	move.l	(a1)+, d0
	movep.l	d0, 160(a0)
	move.l	(a1)+, d0
	movep.l	d0, 320(a0)
	move.l	(a1)+, d0
	movep.l	d0, 480(a0)
	move.l	(a1)+, d0
	movep.l	d0, 640(a0)
	move.l	(a1)+, d0
	movep.l	d0, 800(a0)
	move.l	(a1)+, d0
	movep.l	d0, 960(a0)
	move.l	(a1)+, d0
	movep.l	d0, 1120(a0)
TileNextColumn:		/ 0x2c986
	bset	$0, d6
	beq.s	TileCount
	addq.l	$7, d6
TileCount:		/ 0x2c98e
	dbf	d7, TileLoop
	movem.l	(a7)+, $0x18f0	/ d4-d7/a3-a4
	unlk	a6
	rts
TileMasked:		/ 0x2c99a
	moveq	$7, d4
	sub	$80, d0
	lsl	$5, d0
	adda.l	d0, a1
TileMaskedRow:		/ 0x2c9a4
	move.l	(a1)+, d0
	move.l	d0, d1
	swap	d1
	and	d0, d1
	move.b	d1, d2
	lsr	$8, d1
	and.b	d1, d2
	not	d2
	move.b	d2, d1
	lsl	$8, d1
	move.b	d2, d1
	move	d1, d2
	swap	d1
	move	d2, d1
	.word	0x0548, 0x0000	/ movep.l 0(a0), d2
	eor.l	d2, d0
	and.l	d1, d0
	eor.l	d2, d0
	movep.l	d0, 0(a0)
	adda	$160, a0
	dbf	d4, TileMaskedRow
	bra.s	TileNextColumn

	.shrd
gPowersOf10W_:
	.word	0, 1, 10, 100, 1000, 10000	/ word powers of ten for IntToPString
gSineTable_:
	.byte	0, 6, 13, 19, 25, 31, 37, 44, 50, 56, 62, 68, 74, 80, 86, 92
	.byte	98, 103, 109, 115, 120, 126, 131, 136, 142, 147, 152, 157, 162, 167, 171, 176
	.byte	180, 185, 189, 193, 197, 201, 205, 208, 212, 215, 219, 222, 225, 228, 231, 233
	.byte	236, 238, 240, 242, 244, 246, 247, 249, 250, 251, 252, 253, 254, 254, 255, 255
	.byte	255, 255, 255, 254, 254, 253, 252, 251, 250, 249, 247, 246, 244, 242, 240, 238
	.byte	236, 233, 231, 228, 225, 222, 219, 215, 212, 208, 205, 201, 197, 193, 189, 185
	.byte	180, 176, 171, 167, 162, 157, 152, 147, 142, 136, 131, 126, 120, 115, 109, 103
	.byte	98, 92, 86, 80, 74, 68, 62, 56, 50, 44, 37, 31, 25, 19, 13, 6	/ sin for angles 0..127 (256 per turn), * 255 (SinMul shifts the product right by 8)
