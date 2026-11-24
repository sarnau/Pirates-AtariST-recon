/ diskchk.s - module 17 (0x1F360-0x1F5A8): the key-disk check.
/
/ Hand-written. Reads track 79 of the key disk (Disk A) with Floprd and folds
/ the sectors into a CRC-16 key; checks that the junk exception vectors that
/ PIRATES.PRG installed are still in place (VerifyVectorsA/B). The key
/ (0x3E0F on the original disk) decrypts OpenResFile (resprot.s).
/
/ Self-checking and self-modifying:
/ * the code 0x1F37A-0x1F59F is itself CRC-checked (by main, InitSystem and
/   OpenResFile), so these bytes must not change;
/ * DiskProtectionCheck returns 16 bytes past its call site (addi.l $16,(a7));
/ * SaveTraceVector writes vector 0x24 into saved_trace_vector in this text;
/ * after a passed check AfterDiskCheck (resprot.s) overwrites
/   DiskProtectionCheck with $4ED0 (jmp (a0)).
/ There is no data or BSS: the constants live in the text.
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
/ ushort CRC16_Args(ushort *data,ushort nWords,ushort init,ushort poly)
/
/ CRC16_Args(ptr, nWords, init, poly): stack wrapper around CRC16_Words (0x1f51a).
	.globl	CRC16_Args_
CRC16_Args_:
	lea	4(a7), a1
	movem.l	$0x1c00, -(a7)	/ d3-d5
	movea.l	(a1)+, a0
	move	(a1)+, d5
	move	(a1)+, d0
	move	(a1)+, d3
	bsr	CRC16_Words_
	movem.l	(a7)+, $0x38	/ d3-d5
	rts

/ ----------------------------------------------------------------------
/ long DiskProtectionCheck(void)
/
/ Key-disk check on track 79, side 0, drive A.
/ 1. Malloc 0x1200, write 'HLS ' into the last long of each of 9 sector slots.
/ 2. Floprd sectors 1-9. Fails (-16) if any sector holds $A1A1 + $FE/$FB (raw address
/ marks) or a slot still ends in 'HLS ' (sector not read).
/ 3. Floprd sector 247 -> buf+0, 245 -> buf+0x400, 246 -> buf+0x600, each must be OK or
/ E_CRC (-4). 247 is a sector-in-sector holding sector 9's ID and data, 246 wraps past
/ the index hole. Both read with CRC errors on the original.
/ 4. Copy sector 9 to buf+0x200. key = CRC16(1f37a..1f59f, init=trace.hi, poly=trace.lo),
/ result = CRC16(buf, 841 words, init=trace.lo, poly=key). 0x3E0F with the original disk
/ and the loader's trace vector 's! S'.
/ Returns the result to (return address + 16), so 16 bytes after the call are a decoy.
	.globl	DiskProtectionCheck_
DiskProtectionCheck_:
/ SMC target: overwritten with $4ED0 by 0x28806 after the disk check
	movem.l	$0x7f7e, -(a7)	/ d1-d7/a1-a6
	move.l	$0x1200, -(a7)
	move	$72, -(a7)
	trap	$1	/ GEMDOS Malloc
	addq	$6, a7
	tst.l	d0
	beq	MallocFailed
	movea.l	d0, a5
	moveq	$0, d4
	bsr	FillSectorSentinels_
	moveq	$1, d2
	moveq	$9, d3
	movea.l	a5, a0
	bsr	Floprd_Track79_
	bne	ReadFailed
	movea.l	a5, a0
	moveq	$8, d2
	move	$0xA1A1, d0
SectorScan:		/ 0x1f3b0
	move	$255, d1
FindMark:		/ 0x1f3b4
	cmp	(a0)+, d0
	dbeq	d1, FindMark
	bne.s	SectorEnd
	move.b	1(a0), d3
	cmp.b	(a0), d0
	beq.s	CheckMarkByte
	move.b	(a0), d3
	cmp.b	-3(a1), d0
	bne.s	FindMark
CheckMarkByte:		/ 0x1f3cc
	cmp.b	$254, d3
	beq	FailNoKey
	cmp.b	$251, d3
	beq	FailNoKey
	subq	$1, d1
	bpl.s	FindMark
SectorEnd:		/ 0x1f3e0
	cmpi.l	$0x484C5320, -4(a0)
	dbeq	d2, SectorScan
	beq.s	FailNoKey
	lea	diskcheck_extra_sectors_(pc), a3
	moveq	$2, d7
ExtraLoop:		/ 0x1f3f4
	move	(a3)+, d0
	move	(a3)+, d2
	lea	0(a5,d0), a0
	moveq	$1, d3
	bsr	Floprd_Track79_
	beq.s	ExtraNext
	cmp	$-4, d0
ExtraNext:		/ 0x1f408
	dbne	d7, ExtraLoop
	bne.s	ReadFailed
	lea	4096(a5), a0
	lea	512(a5), a1
	move	$127, d0
CopySector9:		/ 0x1f41a
	move.l	(a0)+, (a1)+
	dbf	d0, CopySector9
	bsr.s	SaveTraceVector_
	moveq	$0, d0
	moveq	$0, d3
	move	saved_trace_vector_(pc), d0
	move	TraceVectorLo(pc), d3
	move	protect_code_words_(pc), d5
	lea	DiskProtectionCheck_(pc), a0
	bsr	CRC16_Words_
	exg	d0, d3
	move	$841, d5
	movea.l	a5, a0
	bsr	CRC16_Words_
FreeBuffer:		/ 0x1f446
	move.l	d0, -(a7)
	move.l	a5, -(a7)
	move	$73, -(a7)
	trap	$1	/ GEMDOS Mfree
	addq.l	$6, a7
	move.l	(a7)+, d0
ReturnPast16:		/ 0x1f454
	movem.l	(a7)+, $0x7efe	/ d1-d7/a1-a6
	addi.l	$16, (a7)
	rts
MallocFailed:		/ 0x1f460
	move.l	$-263, d0
	bra.s	ReturnPast16
FailNoKey:		/ 0x1f468
	moveq	$-16, d0
	bra.s	FreeBuffer
ReadFailed:		/ 0x1f46c
	bra.s	FreeBuffer
diskcheck_extra_sectors_:	/ {buffer offset, sector} x 3, read from track 79
	.word	0x0000, 247
	.word	0x0400, 245
	.word	0x0600, 246

/ ----------------------------------------------------------------------
/ void SaveTraceVector(void)
/
/ Supervisor (SupexecRestOfCaller): saves vector 0x24 (trace) into the code area.
	.globl	SaveTraceVector_
SaveTraceVector_:
	bsr	SupexecRestOfCaller_
	lea	saved_trace_vector_(pc), a0
	.word	0x30F8, 0x0024	/ move 0x24.w, (a0)+, [SMC] stores vector $24 into code at 0x1f5a4 (saved_trace_vector)
	.word	0x30B8, 0x0026	/ move 0x26.w, (a0)
	rts

/ ----------------------------------------------------------------------
/ void FillSectorSentinels(void *buf)
/
/ Writes 'HLS ' at buf + 0x1FC + n * 0x200, n = 0..8.
	.globl	FillSectorSentinels_
FillSectorSentinels_:
	movea.l	a5, a0
	moveq	$8, d1
	move.l	$0x484C5320, d0
SentinelLoop:		/ 0x1f496
	adda	$508, a0
	move.l	d0, (a0)+
	dbf	d1, SentinelLoop
	rts

/ ----------------------------------------------------------------------
/ long Floprd_Track79(void *buf,short sector,short count,short dev)
/
/ XBIOS Floprd(buf, 0, dev, sector, 79, 0, count), result in D0 (flags set).
	.globl	Floprd_Track79_
Floprd_Track79_:
	moveq	$79, d0
	moveq	$0, d1
	move	d3, -(a7)
	move	d1, -(a7)
	move	d0, -(a7)
	move	d2, -(a7)
	move	d4, -(a7)
	clr.l	-(a7)
	move.l	a0, -(a7)
	move	$8, -(a7)
	trap	$14	/ XBIOS Floprd
	adda	$20, a7
	tst.l	d0
	rts

/ ----------------------------------------------------------------------
/ void VerifyLoaderVectors_A(void)
/
/ Supervisor. CRC-16 over 13 vectors ($10,$80,$8C..$B0,$BC) with init/poly = hi/lo word of the
/ TRACE vector ($24). Expect $64A5 -- matches only the junk values set by PIRATES.PRG
/ (trace = 's! S'|1 = $73212053). Mismatch: fill RAM from $800 with $4ED0 (JMP (A0)) forever.
/ (Ghidra name VerifyLoaderVectors_A, renamed: 16-character symbol limit)
	.globl	VerifyVectorsA_
VerifyVectorsA_:
	bsr	SupexecRestOfCaller_
	link	a6, $-52
	movem.l	$0x1c00, -(a7)	/ d3-d5
	lea	-52(a6), a0
	.word	0x20F8, 0x0010	/ move.l 0x10.w, (a0)+
	.word	0x20F8, 0x0080	/ move.l 0x80.w, (a0)+
	movea.l	$140, a1
	moveq	$9, d0
CopyVecsA:		/ 0x1f4e2
	move.l	(a1)+, (a0)+
	dbf	d0, CopyVecsA
	.word	0x20B8, 0x00BC	/ move.l 0xbc.w, (a0)
	lea	-52(a6), a0
	.word	0x3038, 0x0024	/ move 0x24.w, d0
	.word	0x3638, 0x0026	/ move 0x26.w, d3
	moveq	$26, d5
	bsr	CRC16_Words_
	sub	$0x64A5, d0
	beq.s	VecsAOk
	move	$0x4ED0, d0
	movea.l	$2048, a0
WipeLoopA:		/ 0x1f50e
	move	d0, (a0)+	/ [SMC] vector check A failed: fills RAM from $800 with $4ED0 forever (destroys all code)
	bra.s	WipeLoopA
VecsAOk:		/ 0x1f512
	movem.l	(a7)+, $0x38	/ d3-d5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ ushort CRC16_Words(ushort *words,short count,ushort init,ushort poly)
/
/ CRC-16, MSB first, over count words.
	.globl	CRC16_Words_
CRC16_Words_:
	subq	$1, d5
CrcWordLoop:		/ 0x1f51c
	move	(a0)+, d1
	moveq	$15, d4
CrcBitLoop:		/ 0x1f520
	moveq	$0, d2
	lsl	$1, d1
	roxr	$1, d2
	eor	d2, d0
	lsl	$1, d0
	bcc.s	CrcNoXor
	eor	d3, d0
CrcNoXor:		/ 0x1f52e
	dbf	d4, CrcBitLoop
	dbf	d5, CrcWordLoop
	rts

/ ----------------------------------------------------------------------
/ void VerifyLoaderVectors_B(void)
/
/ Supervisor. CRC-16 over all 14 junk vectors (incl. trace), init $0110 poly $0064, expect $B52C.
/ Only matches after ClearTraceVector has zeroed $24 (i.e. after the disk check passed).
/ Mismatch: fill RAM from $800 with $4ED0 forever.
/ (Ghidra name VerifyLoaderVectors_B, renamed: 16-character symbol limit)
	.globl	VerifyVectorsB_
VerifyVectorsB_:
	bsr	SupexecRestOfCaller_
	link	a6, $-56
	movem.l	$0x1c00, -(a7)	/ d3-d5
	lea	-56(a6), a0
	.word	0x20F8, 0x0010	/ move.l 0x10.w, (a0)+
	.word	0x20F8, 0x0024	/ move.l 0x24.w, (a0)+
	.word	0x20F8, 0x0080	/ move.l 0x80.w, (a0)+
	movea.l	$140, a1
	moveq	$9, d0
CopyVecsB:		/ 0x1f55c
	move.l	(a1)+, (a0)+
	dbf	d0, CopyVecsB
	.word	0x20B8, 0x00BC	/ move.l 0xbc.w, (a0)
	lea	-56(a6), a0
	move	$272, d0
	move	$100, d3
	moveq	$28, d5
	bsr.s	CRC16_Words_
	sub	$0xB52C, d0
	beq.s	VecsBOk
	move	$0x4ED0, d0
	movea.l	$2048, a0
WipeLoopB:		/ 0x1f586
	move	d0, (a0)+	/ [SMC] vector check B failed: fills RAM from $800 with $4ED0 forever (destroys all code)
	bra.s	WipeLoopB
VecsBOk:		/ 0x1f58a
	movem.l	(a7)+, $0x38	/ d3-d5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void SupexecRestOfCaller(void)
/
/ BSR here = the rest of the caller runs in supervisor mode (XBIOS Supexec of the return
/ address).
	.globl	SupexecRestOfCaller_
SupexecRestOfCaller_:
	move	$38, -(a7)
	trap	$14	/ XBIOS Supexec
	addq.l	$6, a7
	rts
	.globl	crc_code_words_
crc_code_words_:
	.word	66	/ words CRCed from CRC16_Words_ (0x1F51A-0x1F59D)
	.globl	protect_code_words_
protect_code_words_:
	.word	275	/ words CRCed from DiskProtectionCheck_ (0x1F37A-0x1F59F)
	.word	0x00FF, 0xFF00
saved_trace_vector_:	/ vector 0x24 copied here, high word: the CRC init (the low word, TraceVectorLo, is the poly)
	.word	0x0000
TraceVectorLo:		/ 0x1f5a6
	.word	0x0000
