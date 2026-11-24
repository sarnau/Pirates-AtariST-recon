/ ccheckv.s - the assembly of the check build (C_CHECK 1, see ccheck.c): what
/ C cannot do there. Test build only; not part of the game.
/ * ChkTrap14: the trap #14 (XBIOS) handler that answers Random() from
/   ccheck.c's seed and passes every other call on to the old handler.
/ * ChkIplOff / ChkIplSet: mask the interrupts (supervisor mode only).
/ * ChkCopy / ChkCmp: fast copy and compare of the saved memory.
/ The MWC 3.0.5 assembler conventions are those of the game's .s files.

	.shri

/ ----------------------------------------------------------------------
/ The trap #14 handler. The function number is the first word of the
/ caller's arguments: on the user stack, or after the 6-byte exception
/ frame (SR, PC) when the caller was in supervisor mode.
	.globl	ChkTrap14_
ChkTrap14_:
	btst	$5, (a7)		/ the caller's SR: supervisor bit
	bne.s	T14Super
	.word	0x4E68			/ move.l usp, a0
	bra.s	T14Test
T14Super:
	lea	6(a7), a0
T14Test:
	cmpi	$17, (a0)		/ XBIOS 17: Random()
	bne.s	T14Old
	jsr	ChkRandom_		/ d0 = the number (d1-d2/a0-a2 may change, as for any XBIOS call)
	.word	0x4E73			/ rte
T14Old:
	move.l	gChkOldTrap14_, -(a7)	/ on to the old handler, the frame as it was
	rts

/ ----------------------------------------------------------------------
/ int ChkIplOff(void): masks all interrupts, returns the old SR. Supervisor.
	.globl	ChkIplOff_
ChkIplOff_:
	.word	0x40C0			/ move sr, d0
	.word	0x007C, 0x0700		/ ori $0x0700, sr
	rts

/ void ChkIplSet(int sr): sets SR (the value ChkIplOff returned). Supervisor.
	.globl	ChkIplSet_
ChkIplSet_:
	.word	0x46EF, 0x0004		/ move 4(a7), sr
	rts

/ ----------------------------------------------------------------------
/ void ChkCopy(char *dst, char *src, long len): copies len bytes (even
/ addresses, even length), 48 bytes per movem.
	.globl	ChkCopy_
ChkCopy_:
	movem.l	$0x1f3e, -(a7)		/ d3-d7/a2-a6 (40 bytes)
	movea.l	44(a7), a1		/ dst
	movea.l	48(a7), a0		/ src
	move.l	52(a7), d0		/ len
	sub.l	$48, d0
	bcs.s	CpyTail
CpyBlock:
	movem.l	(a0)+, $0x7cfe		/ d1-d7/a2-a6: 48 bytes
	movem.l	$0x7cfe, (a1)
	lea	48(a1), a1
	sub.l	$48, d0
	bcc.s	CpyBlock
CpyTail:
	add.l	$48, d0			/ 0..46 bytes left
	lsr	$1, d0			/ words
	bra.s	CpyWordTest
CpyWord:
	move	(a0)+, (a1)+
CpyWordTest:
	subq	$1, d0
	bpl.s	CpyWord
	movem.l	(a7)+, $0x7cf8		/ d3-d7/a2-a6
	rts

/ ----------------------------------------------------------------------
/ long ChkCmp(char *a, char *b, long len): the offset of the first byte in
/ which a and b differ, or -1 (even addresses, even length).
	.globl	ChkCmp_
ChkCmp_:
	movea.l	4(a7), a0
	movea.l	8(a7), a1
	move.l	12(a7), d1
	move.l	a0, d2			/ the start, for the offset
	lsr.l	$2, d1			/ longs
	bra.s	CmpLongTest
CmpLong:
	.word	0xB189			/ cmpm.l (a1)+, (a0)+
	bne.s	CmpDiffLong
CmpLongTest:
	subq.l	$1, d1
	bcc.s	CmpLong
	btst	$1, 15(a7)		/ a word left (len & 2)?
	beq.s	CmpSame
	.word	0xB149			/ cmpm.w (a1)+, (a0)+
	bne.s	CmpDiffWord
CmpSame:
	move.l	$-1, d0
	rts
CmpDiffLong:
	subq.l	$2, a0
	subq.l	$2, a1
CmpDiffWord:
	subq.l	$2, a0
	subq.l	$2, a1
CmpByte:
	.word	0xB109			/ cmpm.b (a1)+, (a0)+
	beq.s	CmpByte
	subq.l	$1, a0
	move.l	a0, d0
	sub.l	d2, d0
	rts

/ ----------------------------------------------------------------------
/ void kShieldRect(Rect *r): ShieldCursor for C callers in a check build
/ without ikbd.c (ikbd.s's ShieldCursor takes the Rect in A0); see
/ CHECK_REG_STUBS in tools/linkdat.py.
	.globl	kShieldRect_
kShieldRect_:
	movea.l	4(a7), a0
	jmp	ShieldCursor_
