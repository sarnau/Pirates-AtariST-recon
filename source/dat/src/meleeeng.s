/ meleeeng.s - module 38 (0x2BC96-0x2C7AE): the sword-fight engine.
/
/ MeleeStep runs one step of the duel on a MeleeBlock (A3), engine base A5 =
/ gEngineA5Base (0x37D1C), soft stack A4 (see seaeng.s).
/
/ Shared data: the sprite part offsets of the two fighters,
/ char [35][4] per pose (dx A, dx B, dy A, dy B), signed.
/
/ Source conventions (all assembly modules of PIRATES.DAT):
/ * Mark Williams C 3.0.5 'as': '/' comments, '$' immediates, C names + '_'.
/ * Labels L<hex> are the Ghidra addresses of the original, so the file reads
/   next to the listing (extracted/analysis/decompiled/PIRATES_DAT.lst).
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
/ void MeleeStep(MeleeBlock *block)
/
/ One step of the sword fight on block (kept in A3, A5 = 0x37D1C engine base).
/ Game rules, see analysis/game_rules.md
/ A5 offset fields (A5 = gEngineA5Base 0x37D1C, ofs = &global - A5):
/ moveTableOfs +0x9C (0x235C, MeleeSetup) -> gFencingMoves, stateBaseOfs = +0x10 -> .states, -
/ 0x10 -> .joyToCommand
/ playerStateOfs / oppStateOfs / playerPoseOfs / oppPoseOfs = stateBaseOfs + id * 0x18 ->
/ gFencingMoves.states[id]:
/ +0 partFrame[3], +3 partDx[3], +6 partDy[3], +9 pose, +0xA next[9], +0x13 altNext, +0x14
/ step, +0x15 attack, +0x16 guard, +0x17 code
/ spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 0..2 opponent parts, 3..5 player parts
/ moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits as byte[16] move history (the AI
/ replays it with aiDelay)
/ resultOfs +0x8A (0x6CA0) -> gEngineResult (event)
	.globl	MeleeStep_
MeleeStep_:
	link	a6, $-76
	movem.l	$0x31c, -(a7)	/ d6-d7/a3-a5
	movea.l	8(a6), a3
	move.l	a7, -4(a6)
	lea	gParty_-0x2F4, a5	/ = 0x37D1C, gEngineA5Base (inside the town.c static table)
L2bcac:
	lea	-4(a6), a4
	moveq	$0, d0
	move	d0, 52(a3)
	move	$255, d0
	move	d0, 62(a3)
	move	40(a3), d0
	bne.s	L2bcda
	bsr	MeleeInitPositions_
	clr	64(a3)
	clr	66(a3)
	moveq	$1, d0
	move	d0, 40(a3)
	bra	L2c5ec
L2bcda:
	move	40(a3), d0
	add	$1, d0
	move	d0, 40(a3)
	move	38(a3), d0
	move	d0, -(a4)
	move	124(a3), d0
	add	$24, d0
	sub	d0, (a4)
	move	(a4)+, 34(a3)
	move	$-1, -(a7)
	jsr	GetSteeringInput_
	addq	$2, a7
	move	d0, -(a4)
	swap	d0
	move	d0, 44(a3)
	move	(a4)+, 42(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	44(a3), d0
	ble.s	L2bd20
	addi	$8, (a4)
L2bd20:
	move	44(a3), d0
	bge.s	L2bd2a
	addi	$4, (a4)
L2bd2a:
	move	42(a3), d0
	ble.s	L2bd34
	addi	$2, (a4)
L2bd34:
	move	42(a3), d0
	bge.s	L2bd3e
	addi	$1, (a4)
L2bd3e:
	moveq	$0, d0
	jsr	IsFireButton_
	ble.s	L2bd4c
	addi	$16, (a4)
L2bd4c:
	move	(a4)+, d0
	eori	$31, d0
	add	$96, d0
	move	d0, -(a4)
	move	d0, 24(a3)
	move	(a4)+, d0
	and	$15, d0
	move	d0, -(a4)
	move	12(a3), d0
	move	d0, -(a4)
	moveq	$16, d0
	sub	d0, (a4)
	move	(a4)+, d0
	add	(a4)+, d0
/ A5[stateBaseOfs - 0x10 + bits] = gFencingMoves.joyToCommand[bits & 0xF] (stateBaseOfs = moveTableOfs + 0x10 = gFencingMoves.states - A5)
	move.b	0(a5,d0), d0
	and	$255, d0
	move	d0, 26(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$48, d0
	cmp	(a4)+, d0
	bge.s	L2bdaa
	move	24(a3), d0
	and	$4, d0
	bne.s	L2bdaa
	addi	$1, (a4)
	move	26(a3), d0
	move	d0, -(a4)
	moveq	$2, d0
	sub	d0, (a4)
	move	(a4)+, 26(a3)
L2bdaa:
	move	(a4)+, 36(a3)
	move	22(a3), d0
	move	d0, -(a4)
	move	26(a3), d0
	add	(a4)+, d0
/ A5[playerStateOfs + command + 9] = gFencingMoves.states[playerState].next[command - 1]
	move.b	9(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	and	$63, d0
	move	d0, 18(a3)
	move	(a4)+, d0
	and	$128, d0
	ble.s	L2bdee
	move	24(a3), d0
	and	$16, d0
	bne.s	L2bdee
	move	22(a3), d0
/ A5[playerStateOfs + 0x13] = gFencingMoves.states[playerState].altNext
	move.b	19(a5,d0), d0
	and	$255, d0
	move	d0, 18(a3)
L2bdee:
	move	18(a3), d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	(a4)+, d0
	move	d0, 22(a3)
	move	22(a3), d0
/ A5[playerStateOfs + 0x16] = gFencingMoves.states[playerState].guard
	move.b	22(a5,d0), d0
	and	$255, d0
	move	d0, 56(a3)
	move	22(a3), d0
/ A5[playerStateOfs + 0x15] = gFencingMoves.states[playerState].attack
	move.b	21(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	d0, 32(a3)
	tst	(a4)+
	ble	L2bf38
	moveq	$0, d0
	move	d0, 56(a3)
	moveq	$4, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	(a4)+, 62(a3)
	move	58(a3), d0
	move	d0, -(a4)
	move	32(a3), d0
	and	(a4)+, d0
	bne	L2beec
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$36, d0
	move	d0, -(a4)
	move	6(a3), d0
	asl	$2, d0
	sub	d0, (a4)
	move	32(a3), d0
	and	$7, d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	(a4)+, d0
	ble.s	L2beea
	move	14(a3), d0
	or	$2, d0
	move	d0, 14(a3)
	moveq	$5, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	(a4)+, 62(a3)
	moveq	$7, d0
	move	d0, 56(a3)
	move	104(a3), d0
	move	d0, -(a4)
	moveq	$4, d0
	sub	d0, (a4)
	move	(a4)+, 104(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	6(a3), d0
	add	$1, d0
	move	d0, -(a7)
	move	(a4)+, d7
	bra.s	L2bec4
L2beae:
	bsr	ShiftToPlayer_
	move	32(a3), d0
	and	$8, d0
	ble.s	L2bec0
	bsr	ShiftToPlayer_
L2bec0:
	add	$1, d7
L2bec4:
	cmp	(a7), d7
	ble.s	L2beae
	addq	$2, a7
	move	54(a3), d0
	move	d0, -(a4)
	moveq	$1, d0
	cmp	(a4)+, d0
	bne.s	L2beea
	moveq	$38, d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	(a4)+, d0
	move	d0, 118(a3)
L2beea:
	bra.s	L2bf34
L2beec:
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$36, d0
	cmp	(a4)+, d0
	ble.s	L2bf34
	moveq	$7, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	(a4)+, 62(a3)
	moveq	$26, d0
	move	d0, -(a4)
	move	32(a3), d0
	and	$12, d0
	asr	$2, d0
	add	(a4)+, d0
	move	d0, 18(a3)
	move	12(a3), d0
	move	d0, -(a4)
	move	18(a3), d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, 22(a3)
	moveq	$0, d0
	move	d0, 32(a3)
L2bf34:
	bsr	MeleePlayPendingSound_
L2bf38:
	move	22(a3), d0
/ A5[playerStateOfs + 9] = gFencingMoves.states[playerState].pose
	move.b	9(a5,d0), d0
	and	$255, d0
	move	d0, 16(a3)
	move	16(a3), d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	(a4)+, d0
	move	d0, 20(a3)
	moveq	$3, d7
	lea	gMeleePlayerSpriteOfs_, a2
	move	16(a3), d2
	asl	$2, d2
	adda	d2, a2
	move.b	$32, gSpriteAttr_+5
	bra	L2c064
L2bf7a:
	move	20(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move	d0, -(a4)
	moveq	$3, d0
	sub	d0, (a4)
	move	(a4)+, 30(a3)
	move	30(a3), d0
/ A5[scratch] = gFencingMoves.states[playerPose].partFrame[i - 3] (scratch = playerPoseOfs + i - 3, i 3..5)
	move.b	0(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	2(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
/ A5[scratch + 3] = gFencingMoves.states[playerPose].partDx[i - 3]
	move.b	3(a5,d0), d0
	and	$255, d0
	ext	d0
	sub	d0, (a4)
	move	d7, d0
	move	d0, -(a4)
	moveq	$4, d0
	cmp	(a4)+, d0
	beq.s	L2bfdc
	move	(a4), d0
	move	d0, 38(a3)
	move	14(a3), d0
	and	$1, d0
	ble.s	L2bfdc
	move.b	$96, gSpriteAttr_+5
	move.b	$64, gSpriteAttr_+3
L2bfdc:
	move	30(a3), d0
/ A5[scratch + 6] = gFencingMoves.states[playerPose].partDy[i - 3]
	move.b	6(a5,d0), d0
	and	$255, d0
	ext	d0
	move	d0, -(a4)
	move	4(a3), d0
	add	(a4)+, d0
	cmp	$4, d7
	beq.s	L2c00a
	clr	d2
	cmp	$3, d7
	beq.s	L2c002
	addq	$1, d2
L2c002:
	move.b	2(a2,d2), d1
	ext	d1
	add	d1, d0
L2c00a:
	move	d7, d1
	add	d1, d1
	lea	gSpriteY_, a0
	move	d0, 0(a0,d1)
	move	(a4)+, d0
	cmp	$4, d7
	beq.s	L2c028
	move.b	0(a2,d2), d1
	ext	d1
	add	d1, d0
L2c028:
	move	d7, d1
	add	d1, d1
	lea	gSpriteX_, a0
	move	d0, 0(a0,d1)
	move	132(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move	(a4)+, d1
	add	$128, d1
/ A5[spriteFrameOfs + i] = gSpriteFrame[i] = partFrame + 0x80 (player bank, slots 3..5)
	move.b	d1, 0(a5,d0)
	cmp.b	$147, d1
	blt.s	L2c060
	cmp.b	$151, d1
	bgt	L2c060
	move	d7, d1
	add	d1, d1
	clr	0(a0,d1)
L2c060:
	add	$1, d7
L2c064:
	cmp	$5, d7
	ble	L2bf7a
	move	14(a3), d0
	and	$254, d0
	move	d0, 14(a3)
	move	22(a3), d0
/ A5[playerStateOfs + 0x14] = gFencingMoves.states[playerState].step
	move.b	20(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	and	$128, d0
	ble.s	L2c096
	move	(a4)+, d0
	and	$127, d0
	move	d0, -(a4)
	bra.s	L2c098
L2c096:
	neg	(a4)
L2c098:
	move	36(a3), d0
	ble.s	L2c0a2
	moveq	$8, d0
	sub	d0, (a4)
L2c0a2:
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$17, d0
	cmp	(a4)+, d0
	ble.s	L2c0ba
	move	(a4), d0
	bge.s	L2c0ba
	move	(a4)+, d0
	and	$0, d0
	move	d0, -(a4)
L2c0ba:
	move	2(a3), d0
	add	(a4)+, d0
	move	d0, 2(a3)
	move	2(a3), d0
	move	d0, -(a4)
	move	$296, d0
	cmp	(a4)+, d0
	bge.s	L2c0d8
	moveq	$2, d0
	move	d0, 52(a3)
L2c0d8:
	move	22(a3), d0
/ A5[playerStateOfs + 0x17] = gFencingMoves.states[playerState].code
	move.b	23(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	134(a3), d0
	move	d0, -(a4)
	move	40(a3), d0
	lsr	$1, d0
	and	$15, d0
	add	(a4)+, d0
	move	(a4)+, d1
/ A5[moveHistoryOfs + ((frameCounter >> 1) & 0xF)] = gMoveHistory_gLandUnits byte n (16-byte move history) = code
	move.b	d1, 0(a5,d0)
	move	38(a3), d0
	move	d0, -(a4)
	move	124(a3), d0
	add	$24, d0
	sub	d0, (a4)
	move	(a4)+, 34(a3)
	move	134(a3), d0
	move	d0, -(a4)
	move	40(a3), d0
	lsr	$1, d0
	move	d0, -(a4)
	moveq	$15, d0
	move	d0, -(a4)
	move	146(a3), d0
	move	d0, -(a4)
	moveq	$3, d0
	muls	(a4)+, d0
	sub	d0, (a4)
	move	(a4)+, d0
	jsr	RandomMod_
	move	d0, -(a4)
	move	54(a3), d0
	move	d0, -(a4)
	moveq	$3, d0
	cmp	(a4)+, d0
	bne.s	L2c14e
	move	(a4)+, d0
	and	$1, d0
	move	d0, -(a4)
L2c14e:
	move	(a4)+, d0
	sub	d0, (a4)
	move	(a4)+, d0
	and	$15, d0
	add	(a4)+, d0
/ A5[moveHistoryOfs + (((frameCounter >> 1) - aiDelay) & 0xF)] = gMoveHistory_gLandUnits byte n (AI replays the player's move)
	move.b	0(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	60(a3), d0
	bne.s	L2c172
	move	(a4)+, d0
	and	$127, d0
	move	d0, -(a4)
L2c172:
	move	60(a3), d0
	ble.s	L2c180
	move	(a4)+, d0
	or	$128, d0
	move	d0, -(a4)
L2c180:
	move	(a4)+, 26(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$48, d0
	cmp	(a4)+, d0
	bge.s	L2c19e
	moveq	$4, d0
	move	d0, 26(a3)
	addi	$1, (a4)
L2c19e:
	move	(a4)+, 36(a3)
	move	118(a3), d0
	move	d0, -(a4)
	move	26(a3), d0
	and	$15, d0
	add	(a4)+, d0
/ A5[oppStateOfs + (command & 0xF) + 9] = gFencingMoves.states[oppState].next[command - 1]
	move.b	9(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	and	$63, d0
	move	d0, 116(a3)
	move	(a4)+, d0
	and	$128, d0
	ble.s	L2c1e6
	move	26(a3), d0
	and	$128, d0
	ble.s	L2c1e6
	move	118(a3), d0
/ A5[oppStateOfs + 0x13] = gFencingMoves.states[oppState].altNext
	move.b	19(a5,d0), d0
	and	$255, d0
	move	d0, 116(a3)
L2c1e6:
	move	116(a3), d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	(a4)+, d0
	move	d0, 118(a3)
	move	118(a3), d0
/ A5[oppStateOfs + 0x16] = gFencingMoves.states[oppState].guard
	move.b	22(a5,d0), d0
	and	$255, d0
	move	d0, 58(a3)
	move	118(a3), d0
/ A5[oppStateOfs + 0x15] = gFencingMoves.states[oppState].attack
	move.b	21(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	d0, 32(a3)
	tst	(a4)+
	ble	L2c340
	moveq	$0, d0
	move	d0, 58(a3)
	moveq	$4, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	(a4)+, 62(a3)
	move	56(a3), d0
	move	d0, -(a4)
	move	32(a3), d0
	and	(a4)+, d0
	bne	L2c2f4
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$28, d0
	move	d0, -(a4)
	move	146(a3), d0
	sne	d0
	ble.s	L2c25a
	neg.b	d0
L2c25a:
	ext	d0
	asl	$3, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	126(a3), d0
	asl	$2, d0
	sub	d0, (a4)
	move	32(a3), d0
	and	$7, d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	(a4)+, d0
	ble.s	L2c2f2
	move	14(a3), d0
	or	$1, d0
	move	d0, 14(a3)
	moveq	$7, d0
	move	d0, 58(a3)
	moveq	$6, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	(a4)+, 62(a3)
	move	2(a3), d0
	add	$4, d0
	move	d0, 2(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	126(a3), d0
	add	$1, d0
	move	d0, -(a7)
	move	(a4)+, d7
	bra.s	L2c2cc
L2c2b6:
	bsr	ShiftToEnemy_
	move	32(a3), d0
	and	$8, d0
	ble.s	L2c2c8
	bsr	ShiftToEnemy_
L2c2c8:
	add	$1, d7
L2c2cc:
	cmp	(a7), d7
	ble.s	L2c2b6
	addq	$2, a7
	move	54(a3), d0
	move	d0, -(a4)
	moveq	$3, d0
	cmp	(a4)+, d0
	bne.s	L2c2f2
	moveq	$38, d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	(a4)+, d0
	move	d0, 22(a3)
L2c2f2:
	bra.s	L2c33c
L2c2f4:
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$36, d0
	cmp	(a4)+, d0
	ble.s	L2c33c
	moveq	$7, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	(a4)+, 62(a3)
	moveq	$26, d0
	move	d0, -(a4)
	move	32(a3), d0
	and	$12, d0
	asr	$2, d0
	add	(a4)+, d0
	move	d0, 116(a3)
	move	12(a3), d0
	move	d0, -(a4)
	move	116(a3), d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, 118(a3)
	moveq	$0, d0
	move	d0, 32(a3)
L2c33c:
	bsr	MeleePlayPendingSound_
L2c340:
	move	118(a3), d0
/ A5[oppStateOfs + 9] = gFencingMoves.states[oppState].pose
	move.b	9(a5,d0), d0
	and	$255, d0
	move	d0, 106(a3)
	move	106(a3), d0
	move	d0, -(a4)
	moveq	$24, d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	(a4)+, d0
	move	d0, 120(a3)
	moveq	$0, d7
	lea	gMeleeOpponentSpriteOfs_, a2
	move	106(a3), d2
	asl	$2, d2
	adda	d2, a2
	bra	L2c462
L2c37a:
	move	120(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move	d0, 30(a3)
	move	30(a3), d0
/ A5[scratch] = gFencingMoves.states[oppPose].partFrame[i] (scratch = oppPoseOfs + i, i 0..2)
	move.b	0(a5,d0), d0
	and	$255, d0
	add	$32, d0
	move	d0, -(a4)
	move	30(a3), d0
/ A5[scratch + 3] = gFencingMoves.states[oppPose].partDx[i]
	move.b	3(a5,d0), d0
	and	$255, d0
	ext	d0
	move	d0, -(a4)
	move	104(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	d7, d0
	move	d0, -(a4)
	moveq	$1, d0
	cmp	(a4)+, d0
	beq.s	L2c3dc
	move	(a4), d0
	move	d0, 124(a3)
	move	14(a3), d0
	and	$2, d0
	ble.s	L2c3dc
	move.b	$128, gSpriteAttr_+2
	move.b	$128, gSpriteAttr_
L2c3dc:
	move	30(a3), d0
/ A5[scratch + 6] = gFencingMoves.states[oppPose].partDy[i]
	move.b	6(a5,d0), d0
	and	$255, d0
	ext	d0
	move	d0, -(a4)
	move	108(a3), d0
	add	(a4)+, d0
	cmp	$1, d7
	beq.s	L2c40a
	clr	d2
	cmp	$0, d7
	beq.s	L2c402
	addq	$1, d2
L2c402:
	move.b	2(a2,d2), d1
	ext	d1
	add	d1, d0
L2c40a:
	move	d7, d1
	add	d1, d1
	lea	gSpriteY_, a0
	move	d0, 0(a0,d1)
	move	(a4)+, d0
	cmp	$1, d7
	beq.s	L2c428
	move.b	0(a2,d2), d1
	ext	d1
	add	d1, d0
L2c428:
	move	d7, d1
	add	d1, d1
	lea	gSpriteX_, a0
	move	d0, 0(a0,d1)
	move	132(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move	(a4)+, d1
	add	$128, d1
/ A5[spriteFrameOfs + i] = gSpriteFrame[i] = partFrame + 0x20 + 0x80 (opponent bank, slots 0..2)
	move.b	d1, 0(a5,d0)
	cmp.b	$179, d1
	bcs.s	L2c45e
	cmp.b	$183, d1
	bhi.s	L2c45e
	move	d7, d1
	add	d1, d1
	clr	0(a0,d1)
L2c45e:
	add	$1, d7
L2c462:
	cmp	$2, d7
	ble	L2c37a
	move	14(a3), d0
	and	$253, d0
	move	d0, 14(a3)
	move	106(a3), d0
	cmp	$32, d0
	bge.s	L2c4d0
	move	118(a3), d0
/ A5[oppStateOfs + 0x14] = gFencingMoves.states[oppState].step
	move.b	20(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	and	$128, d0
	ble.s	L2c49e
	move	(a4)+, d0
	and	$127, d0
	neg	d0
	move	d0, -(a4)
L2c49e:
	move	104(a3), d0
	move	d0, -(a4)
	moveq	$80, d0
	cmp	(a4)+, d0
	ble.s	L2c4bc
	move	(a4)+, d0
	cmp	$99, d0
	ble.s	L2c4b4
	moveq	$99, d0
L2c4b4:
	tst	d0
	bge.s	L2c4ba
	moveq	$0, d0
L2c4ba:
	move	d0, -(a4)
L2c4bc:
	move	36(a3), d0
	ble.s	L2c4c6
	addi	$8, (a4)
L2c4c6:
	move	104(a3), d0
	add	(a4)+, d0
	move	d0, 104(a3)
L2c4d0:
	move	104(a3), d0
	move	d0, -(a4)
	moveq	$50, d0
	cmp	(a4)+, d0
	ble.s	L2c4e2
	moveq	$1, d0
	move	d0, 52(a3)
L2c4e2:
	jsr	AnimateSprites_
	tst	66(a3)
	beq.s	L2c4fa
	move	66(a3), -(a7)
	jsr	PlaySound_
	addq	$2, a7
L2c4fa:
	move	64(a3), 66(a3)
	clr	64(a3)
	move	40(a3), d0
	and	$15, d0
	bne	L2c62a
	move	46(a3), d0
	bne	L2c5ec
	move	10(a3), d0
	move	d0, -(a4)
	move	8(a3), d0
	add	$8, d0
	lsr	$2, d0
	muls	(a4)+, d0
	jsr	RandomMod_
	move	d0, -(a4)
	move	114(a3), d0
	move	d0, -(a4)
	move	112(a3), d0
	add	$8, d0
	lsr	$2, d0
	muls	(a4)+, d0
	jsr	RandomMod_
	move	d0, -(a4)
	move	$255, d0
	move	d0, 62(a3)
	move	(a4)+, d0
	cmp	(a4)+, d0
	bge.s	L2c5a2
	moveq	$23, d0
	move	d0, 62(a3)
	move	112(a3), d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	8(a3), d0
	add	(a4)+, d0
	lsr	$6, d0
	sub	d0, (a4)
	subi	$1, (a4)
	move	(a4)+, d0
	cmp	$0x270F, d0
	ble.s	L2c582
	move	$0x270F, d0
L2c582:
	cmp	$1, d0
	bge.s	L2c58a
	moveq	$1, d0
L2c58a:
	move	d0, -(a4)
	move	d0, 112(a3)
	moveq	$1, d0
	cmp	(a4)+, d0
	bne.s	L2c59c
	moveq	$1, d0
	move	d0, 54(a3)
L2c59c:
	bsr	ShiftToPlayer_
	bra.s	L2c5e8
L2c5a2:
	moveq	$22, d0
	move	d0, 62(a3)
	move	8(a3), d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	112(a3), d0
	add	(a4)+, d0
	lsr	$6, d0
	sub	d0, (a4)
	subi	$1, (a4)
	move	(a4)+, d0
	cmp	$0x270F, d0
	ble.s	L2c5ca
	move	$0x270F, d0
L2c5ca:
	cmp	$1, d0
	bge.s	L2c5d2
	moveq	$1, d0
L2c5d2:
	move	d0, -(a4)
	move	d0, 8(a3)
	moveq	$1, d0
	cmp	(a4)+, d0
	bne.s	L2c5e4
	moveq	$3, d0
	move	d0, 54(a3)
L2c5e4:
	bsr	ShiftToEnemy_
L2c5e8:
	bsr	MeleePlayPendingSound_
L2c5ec:
	tst	46(a3)
	bmi.s	L2c62a
	move	84(a3), -(a7)
	move	82(a3), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	8(a3), d0
	moveq	$3, d1
	jsr	DrawNumPadReg_
	move	84(a3), -(a7)
	move	80(a3), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	112(a3), d0
	moveq	$3, d1
	jsr	DrawNumPadReg_
L2c62a:
	move	40(a3), d0
	and	$31, d0
	bne.s	L2c658
	move	18(a3), d0
	move	d0, -(a4)
	moveq	$34, d0
	cmp	(a4)+, d0
	bne.s	L2c646
	moveq	$3, d0
	move	d0, 52(a3)
L2c646:
	move	116(a3), d0
	move	d0, -(a4)
	moveq	$34, d0
	cmp	(a4)+, d0
	bne.s	L2c658
	moveq	$1, d0
	move	d0, 52(a3)
L2c658:
	tst.b	gSamplePlaying_
	bne.s	L2c680
	moveq	$6, d0
	sub	146(a3), d0
	tst	46(a3)
	beq.s	L2c66e
	subq	$1, d0
L2c66e:
	mulu	$3, d0
	add.l	gVblCount_, d0
L2c678:
	cmp.l	gVblCount_, d0
	bhi.s	L2c678
L2c680:
	move	52(a3), d0
	bne.s	L2c68a
	bra	L2bcac
L2c68a:
	move	52(a3), d0
	move	d0, -(a4)
	move	138(a3), d0
	move	(a4)+, d1
/ A5[resultOfs] = gEngineResult = event
	move.b	d1, 0(a5,d0)
	bra	MeleeStepExit_

/ ----------------------------------------------------------------------
/ void MaybeMeleeShiftToPlayer(MeleeBlock *block,ushort *exprSp)
/
/ bsr helper of MeleeStep: block in A3, soft stack in A4 (exprSp), neither on the stack.
/ Named: fencing/melee: moves one point from the enemy (+0x72) to the player (+0xa), enemy at 0 ->
/ result 1
/ (Ghidra name MaybeMeleeShiftToPlayer, renamed: 16-character symbol limit)
	.globl	ShiftToPlayer_
ShiftToPlayer_:
	move	114(a3), d0
	ble.s	L2c6da
	move	10(a3), d0
	add	$1, d0
	move	d0, 10(a3)
	move	10(a3), d0
	and	$7, d0
	bne.s	L2c6c0
	moveq	$4, d0
	move	d0, 52(a3)
L2c6c0:
	move	114(a3), d0
	sub	$1, d0
	move	d0, -(a4)
	move	d0, 114(a3)
	moveq	$1, d0
	cmp	(a4)+, d0
	ble.s	L2c6da
	moveq	$1, d0
	move	d0, 54(a3)
L2c6da:
	rts

/ ----------------------------------------------------------------------
/ void MaybeMeleeShiftToEnemy(MeleeBlock *block,ushort *exprSp)
/
/ bsr helper of MeleeStep: block in A3, soft stack in A4 (exprSp), neither on the stack.
/ Named: inverse: moves one point from the player (+0xa) to the enemy (+0x72), player at 0 ->
/ result 3
/ (Ghidra name MaybeMeleeShiftToEnemy, renamed: 16-character symbol limit)
	.globl	ShiftToEnemy_
ShiftToEnemy_:
	move	10(a3), d0
	ble.s	L2c718
	move	114(a3), d0
	add	$1, d0
	move	d0, 114(a3)
	move	114(a3), d0
	and	$7, d0
	bne.s	L2c6fe
	moveq	$4, d0
	move	d0, 52(a3)
L2c6fe:
	move	10(a3), d0
	sub	$1, d0
	move	d0, -(a4)
	move	d0, 10(a3)
	moveq	$1, d0
	cmp	(a4)+, d0
	ble.s	L2c718
	moveq	$3, d0
	move	d0, 54(a3)
L2c718:
	rts

/ ----------------------------------------------------------------------
/ void MeleeInitPositions(MeleeBlock *block,ushort *exprSp)
/
/ bsr helper of MeleeStep: block in A3, soft stack in A4 (exprSp), neither on the stack.
/ Named: sets the start positions of both fencers and a random first move
	.globl	MeleeInitPositions_
MeleeInitPositions_:
	move	$200, d0
	move	d0, 2(a3)
	move	$141, d0
	move	d0, 104(a3)
	move	$182, d0
	move	d0, -(a4)
	move	d0, 4(a3)
	move	(a4)+, 108(a3)
	move	156(a3), d0
	add	$16, d0
	move	d0, 12(a3)
	move	12(a3), d0
	move	d0, 22(a3)
	moveq	$1, d0
	move	d0, -(a4)
	moveq	$4, d0
	jsr	RandomMod_
	sub	d0, (a4)
	move	(a4)+, 60(a3)
	move	12(a3), d0
	move	d0, 118(a3)
	moveq	$4, d0
	move	d0, 52(a3)
	rts

/ ----------------------------------------------------------------------
/ void MeleePlayPendingSound(MeleeBlock *block)
/
/ bsr helper of MeleeStep: block in A3 (not on the stack).
/ Named: plays the queued sound (+0x3e) or flags the special clash sounds 5/6
	.globl	MeleePlayPendingSound_
MeleePlayPendingSound_:
	move	62(a3), d0
	cmp	$255, d0
	beq.s	L2c7a0
	cmp	$6, d0
	bne.s	L2c784
	move	d0, 64(a3)
	bra.s	L2c79a
L2c784:
	cmp	$5, d0
	bne.s	L2c790
	move	d0, 66(a3)
	bra.s	L2c79a
L2c790:
	move	d0, -(a7)
	jsr	PlaySound_
	addq	$2, a7
L2c79a:
	move	$255, 62(a3)
L2c7a0:
	rts

/ ----------------------------------------------------------------------
/ void MeleeStepExit(void)
/
/ Shared exit of MeleeStep: SP from the engine frame, pops d6-d7/a3-a5, returns from
/ the engine (never to the caller).
	.globl	MeleeStepExit_
MeleeStepExit_:
	movea.l	-4(a6), a7
	movem.l	(a7)+, $0x38c0	/ d6-d7/a3-a5
	unlk	a6
	rts

	.shrd
gMeleePlayerSpriteOfs_:
	.byte	-5, -2, -4, -3, 0, -2, -5, -3
	.byte	-3, -3, -4, -2, -2, 0, -3, -3
	.byte	-2, 2, -4, -4, -13, -1, -6, -5
	.byte	-3, 2, -4, -4, -5, -2, -3, -3
	.byte	-3, 1, 0, -3, -7, -3, -8, -2
	.byte	-6, 0, -1, -3, -5, 0, -2, -3
	.byte	-1, 2, -5, -5, -4, -1, -3, -3
	.byte	5, 1, -3, -3, -5, -3, -2, -2
	.byte	4, 0, -3, -3, -7, 0, -2, -3
	.byte	-1, 2, -5, -5, -4, 0, -2, -3
	.byte	-8, 2, -7, -5, -6, -2, -4, -3
	.byte	-8, -6, -3, -2, -9, -6, -2, -2
	.byte	-9, -6, -2, -2, -9, -5, -3, -2
	.byte	5, 2, -7, -5, -1, 2, -4, -5
	.byte	3, -1, -7, -5, -4, -1, -5, -5
	.byte	-5, -1, -4, -5, -3, -1, -6, -5
	.byte	-6, 1, -2, -3, 4, 1, -2, -3
	.byte	0, -3, 0, -1	/ MeleeStep: per player pose {dx sprite A, dx sprite B, dy A, dy B}
gMeleeOpponentSpriteOfs_:
	.byte	7, 6, -4, -3, 5, 6, -6, -3
	.byte	-2, 0, -5, -2, 1, 0, -4, -3
	.byte	7, -1, -9, -4, 4, 2, -5, -5
	.byte	6, -1, -3, -4, 10, 6, -3, -3
	.byte	8, 3, -2, -3, 5, 0, -8, -2
	.byte	7, 0, -3, -3, 8, 0, -2, -3
	.byte	3, 1, -5, -5, 8, 5, -3, -3
	.byte	4, 3, -2, -3, 0, 0, -2, -2
	.byte	1, 0, -2, -3, 8, -1, -3, -3
	.byte	3, 1, -5, -5, 7, -1, -9, -3
	.byte	2, 1, -5, -5, 9, 6, -4, -3
	.byte	3, 2, -3, -2, 6, 2, -2, -2
	.byte	5, 2, -2, -2, 5, 1, -3, -2
	.byte	0, 1, -7, -5, 4, 1, -5, -5
	.byte	1, 2, -7, -5, 7, 2, -5, -5
	.byte	4, 2, -4, -5, 4, 2, -5, -5
	.byte	10, 0, -3, -3, 2, 1, 0, -3
	.byte	0, 3, 0, -1	/ MeleeStep: per opponent pose {dx sprite A, dx sprite B, dy A, dy B}
