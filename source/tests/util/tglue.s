/ tglue.s - assembly glue of utest.c (the differential test of asmutil / lzw)

	.shri

/ long tCallReg(func, d0, d1, a0, a1, long regs[14]): calls the register entry func with
/ d0, d1, a0, a1 set and sentinels in d2-d7 / a2-a5, stores d0-d7 / a0-a5 after the call.
	.globl	tCallReg_
tCallReg_:
	movem.l	$0x3F3E, -(a7)	/ save d2-d7/a2-a6 (44 bytes)
	move.l	68(a7), -(a7)	/ regs
	movea.l	52(a7), a6	/ func
	move.l	56(a7), d0
	move.l	60(a7), d1
	movea.l	64(a7), a0
	movea.l	68(a7), a1
	move.l	$0x22222222, d2
	move.l	$0x33333333, d3
	move.l	$0x44444444, d4
	move.l	$0x55555555, d5
	move.l	$0x66666666, d6
	move.l	$0x77777777, d7
	movea.l	$0xA2A2A2A2, a2
	movea.l	$0xA3A3A3A3, a3
	movea.l	$0xA4A4A4A4, a4
	movea.l	$0xA5A5A5A5, a5
	jsr	(a6)
	movea.l	(a7)+, a6	/ regs
	movem.l	$0x3FFF, (a6)	/ d0-d7/a0-a5
	movem.l	(a7)+, $0x7CFC	/ restore d2-d7/a2-a6
	rts

/ Supexec routines: hook / unhook trap #14 so that Random (opcode 17) returns gFixedRand
	.globl	tHook_
tHook_:
	move.l	0xB8, oldTrap14
	move.l	$newTrap14, 0xB8
	rts
	.globl	tUnhook_
tUnhook_:
	move.l	oldTrap14, 0xB8
	rts
newTrap14:
	move.l	a0, -(a7)
	btst	$5, 4(a7)	/ S bit of the caller's SR
	bne.s	fromSuper
	move.l	usp, a0
	bra.s	haveArgs
fromSuper:
	lea	10(a7), a0	/ past a0, SR, PC
haveArgs:
	cmpi	$17, (a0)
	movea.l	(a7)+, a0
	bne.s	toOld
	move.l	gFixedRand_, d0
	rte
toOld:
	move.l	oldTrap14, -(a7)
	rts

/ tDrawTiles(tiles, screen, x, y, count, transparent): DrawTileString with the upper words of
/ d0 and d6 cleared, as at the game's call sites (the assembly adds them to the screen address)
	.globl	tDrawTiles_
tDrawTiles_:
	move.l	d6, -(a7)
	move.l	20(a7), -(a7)	/ the four argument longs, last first
	move.l	20(a7), -(a7)
	move.l	20(a7), -(a7)
	move.l	20(a7), -(a7)
	moveq	$0, d6
	moveq	$0, d0
	jsr	DrawTileString_
	lea	16(a7), a7
	move.l	(a7)+, d6
	rts

/ Supexec routine: the 200 Hz timer
	.globl	tTicks_
tTicks_:
	move.l	0x4BA, d0
	rts

	.bssd
oldTrap14:
	.blkb	4
lzwPad:
	.blkb	8192	/ room for lzw.s's table overflow (maximum code width 12)
	.globl	gMapTiles_
gMapTiles_:
	.blkb	73728	/ the tiles DrawTileString reads, 64 KB + 'P'..255
