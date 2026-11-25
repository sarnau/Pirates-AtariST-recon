/ mtstub.s - the melee differential test: register-argument entries of other modules, the arena
	.shri
	.globl	IsFireButton_
IsFireButton_:
	clr	d0
	move.b	gFirePressed_, d0
	rts
	.globl	RandomMod_
RandomMod_:
	tst	d0
	beq.s	RandDone
	bpl.s	RandAbsN
	neg	d0
RandAbsN:
	move	d0, -(a7)
	jsr	XbiosRandom_
	divu	(a7)+, d0
	swap	d0
RandDone:
	rts
	.globl	DrawNumPadReg_
DrawNumPadReg_:
	move	d1, -(a7)
	move	d0, -(a7)
	jsr	DrawNumberPadded_
	addq	$4, a7
	rts
	.bssd
	.globl	gArenaLo_
gArenaLo_:
	.blkb	1024
	.globl	gParty_
gParty_:
	.blkb	32
	.globl	gArena_
gArena_:
	.blkb	12288
