/ lzw.s - module 46 (0x303A0-0x304D4): MPS Labs LZW decompression.
/
/ BSS: the dictionary, gLzwPrefix (2048 words) and gLzwSuffix (2048 bytes).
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
/ short LZW_Decompress(uchar *src,uchar *dst,long srcLen)
/
/ MPS Labs LZW (analysis/tools/mpslzw.py is a direct port). Big-endian 16-bit words, codes taken
/ least-significant bit first, the low byte of the first word (src[1]) is the maximum code width
/ (11 in Pirates!) and its high byte (src[0]) already holds the first 8 code bits. Codes start at 9
/ bits and widen when nextCode reaches the limit, no clear code - past the maximum width the
/ dictionary (gLzwPrefix / gLzwSuffix, 2048 entries) is reset to the 256 literals. An odd final
/ byte is read as 8 more bits. KwKwK (code == nextCode) handled, the first code after a start also
/ adds an entry with the previous code as prefix (prevCode is not initialised, after a restart it
/ is the previous round's last code). Output is not bounded, and the maximum code width is not
/ checked against the 2048-entry tables (over 11, prefix runs into suffix and suffix past 0x39B5A).
/ Returns 0 when the input runs out, -1 on a code above nextCode. Callers: LoadAnimPicture ('Anim'
/ resources) and ShowTitlePicture.
	.globl	LZW_Decompress_
LZW_Decompress_:
	link	a6, $-10
	movem.l	$0x1f1c, -(a7)	/ d3-d7/a3-a5
	movea.l	8(a6), a1
	movea.l	a1, a2
	move.l	16(a6), d0
	bclr	$0, d0
	sne	-1(a6)
	adda.l	d0, a2
	movea.l	12(a6), a0
	lea	gLzwPrefix_, a3
	lea	gLzwSuffix_, a4
	movea.l	a7, a5
	move	(a1)+, d6
	move.b	d6, -2(a6)
	moveq	$8, d7
	bra	ResetDict
ReadCode:		/ 0x303da
	moveq	$16, d0
	sub	d7, d0
	move	d6, d3
	lsr	d0, d3
FillBits:		/ 0x303e2
	cmp	d4, d7
	bge.s	HaveCode
	cmpa.l	a1, a2
	bls	InputEnd
	move	(a1)+, d6
	move	d6, d0
	lsl	d7, d0
	or	d0, d3
	add	$16, d7
	bra.s	FillBits
HaveCode:		/ 0x303fa
	sub	d4, d7
	and	-8(a6), d3
	move	d3, -6(a6)
	cmp	d5, d3
	bgt.s	BadCode
	bne.s	DecodeCode
	move.b	d2, -(a7)
	move	-4(a6), d3
DecodeCode:		/ 0x30410
	moveq	$-1, d1
	move	d3, d0
ChainLoop:		/ 0x30414
	add	d0, d0
	move	0(a3,d0), d0
	cmp	d1, d0
	beq.s	ChainEnd
	move.b	0(a4,d3), -(a7)
	move	d0, d3
	bra.s	ChainLoop
ChainEnd:		/ 0x30426
	move.b	0(a4,d3), d2
	move.b	d2, (a0)+
FlushStack:		/ 0x3042c
	cmpa.l	a7, a5
	beq.s	AddEntry
	move.b	(a7)+, (a0)+
	bra.s	FlushStack
AddEntry:		/ 0x30434
	move	d5, d0
	add	d0, d0
	move	-4(a6), 0(a3,d0)
	move.b	d2, 0(a4,d5)
	move	-6(a6), -4(a6)
	addq	$1, d5
	cmp	-10(a6), d5
	blt.s	ReadCode
	addq	$1, d4
	move	-10(a6), d0
	lsl	$1, d0
	move	d0, -10(a6)
	subq	$1, d0
	move	d0, -8(a6)
	cmp.b	-2(a6), d4
	ble	ReadCode
	bra.s	ResetDict
BadCode:		/ 0x3046c
	moveq	$-1, d0
	bra.s	ExitLzw
InputEnd:		/ 0x30470
	tst.b	-1(a6)
	beq.s	ReturnZero
	clr.b	-1(a6)
	clr	d6
	move.b	(a1)+, d6
	move	d6, d0
	lsl	d7, d0
	or	d0, d3
	addq	$8, d7
	bra	FillBits
ReturnZero:		/ 0x3048a
	moveq	$0, d0
ExitLzw:		/ 0x3048c
	movea.l	a5, a7
	movem.l	(a7)+, $0x38f8	/ d3-d7/a3-a5
	unlk	a6
	rts
ResetDict:		/ 0x30496
	adda.l	$0x1000, a3
	adda.l	$2048, a4
	moveq	$-1, d0
	clr	d1
	move	$1791, d4
ClearEntries:		/ 0x304aa
	move	d0, -(a3)
	move.b	d1, -(a4)
	dbf	d4, ClearEntries
	move	$255, d1
InitLiterals:		/ 0x304b6
	move	d0, -(a3)
	move.b	d1, -(a4)
	dbf	d1, InitLiterals
	moveq	$9, d4
	move	$256, d5
	move	$511, -8(a6)
	move	$512, -10(a6)
	bra	ReadCode

	.bssd
/ gLzwPrefix: LZW dictionary: prefix code of each entry, 0xFFFF = none (entries 0..255 are the literals)
gLzwPrefix_:
	.blkb	4096	/ LZW_Decompress table (A3)
/ gLzwSuffix: LZW dictionary: last byte of each entry (entry i < 256 is byte i)
gLzwSuffix_:
	.blkb	2048	/ LZW_Decompress table (A4)
