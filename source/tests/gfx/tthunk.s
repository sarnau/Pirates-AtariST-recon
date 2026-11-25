/ tthunk.s - test thunks for the gfx / ikbd differential test
	.shri
/ long callA0(fn, a0val): fn with A0 = a0val; saves d3-d7/a3-a6; gA0Out = A0 after
	.globl	callA0_
callA0_:
	movem.l	$0x1f1e, -(a7)
	movea.l	40(a7), a1
	movea.l	44(a7), a0
	jsr	(a1)
	move.l	a0, gA0Out_
	movem.l	(a7)+, $0x78f8
	rts
/ long callD1D2(fn, d1, d2): fn with D1.w / D2.w
	.globl	callD1D2_
callD1D2_:
	movem.l	$0x1f1e, -(a7)
	movea.l	40(a7), a1
	move	44(a7), d1
	move	46(a7), d2
	jsr	(a1)
	movem.l	(a7)+, $0x78f8
	rts
/ the fake TOS ikbdsys handler: D0 = gFakeD0, and trashes nothing else
	.globl	fakeOld_
fakeOld_:
	move.l	gFakeD0_, d0
	rts
/ long readHz200(): supervisor only
	.globl	readHz_
readHz_:
	move.l	$0x4ba, d0
	movea.l	d0, a0
	move.l	(a0), d0
	rts
