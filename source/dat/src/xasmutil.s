/ xasmutil.s - the bridge of asmutil.c for mixed builds (linkdat.py --c-code=asmutil,...):
/ the register entries of asmutil.s that the engines (seaeng.s, mapeng.s, meleeeng.s) still
/ call, mapped onto the C functions. Linked only when asmutil.c replaces asmutil.s while other
/ assembly stays; a full C build has no register callers left.
/
/ The C functions follow MWC's convention: they may change d0-d2/a0-a2 and keep d3-d7/a3-a6.
/ Where the assembly entry leaves d1, d2 or a0-a2 alone, the bridge saves them too.
/ The engines read only the word result in d0 (the call sites use word instructions on it).
/ MWC 'as': movem.l to -(a7) takes the mask reversed (bit 15 = d0).

	.shri

/ short CosMulReg(d0 = angle, d1 = r) -> d0: r * cos(angle) / 256
/ (the assembly changes d0, a0 and, for the second half-turn, d1)
	.globl	CosMulReg_
CosMulReg_:
	movem.l	$0x2060, -(a7)	/ save d2/a1/a2
	move	d1, -(a7)	/ r
	move	d0, -(a7)	/ angle
	jsr	CosMul_
	addq.l	$4, a7	/ drop the arguments
	movem.l	(a7)+, $0x0604	/ restore d2/a1/a2
	rts

/ short SinMul(d0 = angle, d1 = r) -> d0: r * sin(angle) / 256
	.globl	SinMul_
SinMul_:
	movem.l	$0x2060, -(a7)	/ save d2/a1/a2
	move	d1, -(a7)	/ r
	move	d0, -(a7)	/ angle
	jsr	SinMulThunk_
	addq.l	$4, a7	/ drop the arguments
	movem.l	(a7)+, $0x0604	/ restore d2/a1/a2
	rts

/ void DrawNumberPaddedReg(d0 = value, d1 = width): the assembly calls DrawText (C) itself,
/ so it keeps no more than the C convention
	.globl	DrawNumPadReg_
DrawNumPadReg_:
	move	d1, -(a7)	/ width
	move	d0, -(a7)	/ value
	jsr	DrawNumberPadded_
	addq.l	$4, a7	/ drop the arguments
	rts

/ void WaitTicksReg(d0.l = ticks): the assembly changes d0 only
	.globl	WaitTicksReg_
WaitTicksReg_:
	movem.l	$0x60E0, -(a7)	/ save d1/d2/a0/a1/a2
	move.l	d0, -(a7)	/ ticks
	jsr	WaitTicks_
	addq.l	$4, a7	/ drop the argument
	movem.l	(a7)+, $0x0706	/ restore d1/d2/a0/a1/a2
	rts

/ short RandomMod(d0 = n) -> d0: XbiosRandom() % |n|; the assembly's XBIOS trap may change
/ d0-d2/a0-a2, so it keeps no more than the C convention
	.globl	RandomMod_
RandomMod_:
	move	d0, -(a7)	/ n
	jsr	RandomModThunk_
	addq.l	$2, a7	/ drop the argument
	rts

/ short SDiv(d0 = divisor, d1 = dividend) -> d0: dividend / divisor
/ (the assembly changes d0 and d1, which the callers do not read)
	.globl	SDiv_
SDiv_:
	movem.l	$0x20E0, -(a7)	/ save d2/a0/a1/a2
	move	d1, -(a7)	/ dividend
	move	d0, -(a7)	/ divisor
	jsr	SDivThunk_
	addq.l	$4, a7	/ drop the arguments
	movem.l	(a7)+, $0x0704	/ restore d2/a0/a1/a2
	rts
