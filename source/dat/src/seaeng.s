/ seaeng.s - module 36 (0x298BE-0x2ADBC): the sea-battle engine.
/
/ SeaBattleStep runs one sea battle on a SeaBattleBlock (A3). A5 holds the
/ engine base gEngineA5Base (0x37D1C) and the block's offset fields reach the
/ globals as A5 + offset (see mwc_library.md, "Engine A5 offset fields"); A4 is
/ a soft expression stack in the frame at fp-4. The bsr helpers inherit
/ A3/A4/A5. SeaBattleStepExit restores SP from fp-4 and returns from
/ SeaBattleStep, from any depth.
/
/ gEngineA5Base_ is referenced by address only (it lies inside town.c's
/ static merchant-picture table); the link needs a global symbol there.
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
/ void SeaBattleStep(SeaBattleBlock *battle)
/
/ One sea battle on block (kept in A3, A5 = 0x37D1C engine base, A4 = soft stack at fp-4). Moves
/ both ships and broadsides until block->event is set, leaves via SeaBattleStepExit.
/ Game rules, see analysis/game_rules.md
/ A5 offset fields (A5 = gEngineA5Base 0x37D1C, ofs = &global - A5):
/ mainOfs +0x80 (0x2788) -> gMainTables: speed[type][sector] (+type*16), aiManoeuvre (+0x80)
/ spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 1 player ship, 3 enemy ship, 4/5 shot splash,
/ 2/0 hits
/ moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits byte 0 (best other ship index, -1 =
/ none)
/ resultOfs +0x8A (0x6CA0) -> gEngineResult (event)
/ partyOfs +0x94 (0x2F3) -> gParty - 1: +3 crew, +5 cannon, +0xF shipCount, +0x14 ships[]
/ panelOfs +0x9C (-0x72E, SeaBattle) -> gSeaPanelLayout: +8/+0xA speed x, +0xE speedY
/ tileMapOfs +0x4A (0x688E, SeaBattle) -> gScreenTiles[25][40]
/ (helpers: cityOfs +0x46 = gCurrentCity, enemyShipOfs +0x98 = gEncounterShip, per call)
	.globl	SeaBattleStep_
SeaBattleStep_:
	link	a6, $-76
	movem.l	$0x31c, -(a7)	/ d6-d7/a3-a5
	movea.l	8(a6), a3
	move.l	a7, -4(a6)
	lea	gParty_-0x2F4, a5	/ = 0x37D1C, gEngineA5Base (inside the town.c static table)
FrameLoop:		/ 0x298d4
	lea	-4(a6), a4
	moveq	$0, d0
	move	d0, 58(a3)
	move	$255, d0
	move	d0, 88(a3)
	move	40(a3), d0
	bne.s	NotFirstFrame
	bsr	InitBattleShips_
	bsr	SeaBattleDrawStatusNumbers_
NotFirstFrame:		/ 0x298f4
	move	40(a3), d0
	add	$-2, d0
	bne.s	CountFrame
	moveq	$5, d0
	movea.l	d0, a0
	jsr	WaitTicksReg_
CountFrame:		/ 0x29908
	move	40(a3), d0
	add	$1, d0
	move	d0, 40(a3)
	move	62(a3), d0
	add	$1, d0
	move	d0, -(a4)
	move	d0, 62(a3)
	move	$1500, d0
	cmp	(a4)+, d0
	bge.s	NotSunset
	moveq	$8, d0
	move	d0, 58(a3)
NotSunset:		/ 0x29930
	moveq	$4, d7
	bra.s	SlotFrameTest
SlotFrameLoop:		/ 0x29934
	moveq	$17, d0
	cmp	$5, d7
	ble.s	SlotFrameSet
	moveq	$22, d0
SlotFrameSet:		/ 0x2993e
	move	d0, -(a4)
	move	132(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + i] = gSpriteFrame[i], i 4..7 (0x11 for 4/5, 0x16 for 6/7)
	move.b	d1, 0(a5,d0)
	addq	$1, d7
SlotFrameTest:		/ 0x29952
	cmp	$7, d7
	ble.s	SlotFrameLoop
	moveq	$4, d6
	add.l	gVblCount_, d6
	move	6(a3), -(a7)
	move	$2, -(a7)
	jsr	GetSteeringInput_
	addq	$4, a7
	move	d0, -(a4)
	swap	d0
	move	d0, -(a4)
	move	d0, d7
	move	40(a3), d0
	and	$1, d0
	bne.s	SkipTurn
	move	24(a3), d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	6(a3), d0
	add	(a4)+, d0
	and	$255, d0
	move	d0, 6(a3)
SkipTurn:		/ 0x29998
	neg	(a4)
	move	(a4)+, 30(a3)
	move	30(a3), d0
	bpl.s	SailInput
	neg	d0
SailInput:		/ 0x299a6
	ble.s	SailChanging
	move	d7, d0
	bne.s	SailChanging
	move	30(a3), d0
	move	d0, -(a4)
	move	20(a3), d0
	cmp	(a4)+, d0
	beq.s	SailChanging
	move	22(a3), d0
	bne.s	SailChanging
	moveq	$10, d0
	move	d0, 58(a3)
	moveq	$1, d0
	move	d0, 22(a3)
SailChanging:		/ 0x299cc
	move	22(a3), d0
	ble.s	ReloadCount
	move	22(a3), d0
	add	$1, d0
	move	d0, -(a4)
	move	d0, 22(a3)
	moveq	$63, d0
	cmp	(a4)+, d0
	bge.s	SailChgEnd
	move	20(a3), d0
	neg	d0
	move	d0, 20(a3)
	moveq	$0, d0
	move	d0, 22(a3)
	moveq	$11, d0
	move	d0, 58(a3)
SailChgEnd:		/ 0x299fc
	bra.s	PlayerSpeed
ReloadCount:		/ 0x299fe
	move	60(a3), d0
	ble.s	PlayerSpeed
	move	60(a3), d0
	sub	$1, d0
	move	d0, -(a4)
	move	d0, 60(a3)
	tst	(a4)+
	bne.s	PlayerSpeed
	move	42(a3), d0
	bne.s	HoldReload
	moveq	$2, d0
	move	d0, 58(a3)
	bra.s	PlayerSpeed
HoldReload:		/ 0x29a24
	moveq	$1, d0
	move	d0, 60(a3)
PlayerSpeed:		/ 0x29a2a
	move	6(a3), d0
	add	$8, d0
	move	d0, -(a4)
	move	16(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	lsr	$4, d0
	and	$15, d0
	move	d0, -(a4)
	move	128(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	asl	$4, d0
	add	(a4)+, d0
/ A5[mainOfs + playerType * 16 + sector] = gMainTables.speed[playerType][sector], sector = ((heading + 8 - windDir) >> 4) & 0xF
	move.b	0(a5,d0), d0
	and	$255, d0
	ext	d0
	asl	$2, d0
	move	d0, -(a4)
	move	18(a3), d0
	asr	$2, d0
	sub	d0, (a4)
	move	20(a3), d0
	ble.s	PSpeedWind
	move	(a4), d0
	asr	$1, d0
	add	(a4)+, d0
	move	d0, -(a4)
PSpeedWind:		/ 0x29a78
	move	(a4)+, d0
	asl	$3, d0
	move	d0, -(a4)
	moveq	$8, d0
	move	d0, -(a4)
	move	26(a3), d0
	move	d0, -(a4)
	moveq	$3, d0
	move	d0, -(a4)
	move	24(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	muls	(a4)+, d0
	sub	d0, (a4)
	move	(a4)+, d0
	move	(a4)+, d1
	jsr	SDiv_
	cmp	$80, d0
	ble.s	PSpeedClampLo
	moveq	$80, d0
PSpeedClampLo:		/ 0x29aaa
	cmp	$-24, d0
	bge.s	PSpeedClamped
	moveq	$-24, d0
PSpeedClamped:		/ 0x29ab2
	move	d0, 38(a3)
	move	156(a3), d0
/ A5[panelOfs + 0xE] = gSeaPanelLayout.speedY
	move	14(a5,d0), -(a7)
/ A5[panelOfs + 8] = gSeaPanelLayout.playerSpeedX
	move	8(a5,d0), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	38(a3), d0
	asr	$2, d0
	moveq	$2, d1
	jsr	DrawNumPadReg_
	move	6(a3), d0
	move	d0, 30(a3)
	move	38(a3), d0
	bge.s	MovePlayer
	move	38(a3), d0
	bpl.s	PDriftSpeed
	neg	d0
PDriftSpeed:		/ 0x29aee
	move	d0, 38(a3)
	move	16(a3), d0
	move	d0, 30(a3)
MovePlayer:		/ 0x29afa
	move	2(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	add	(a4)+, d0
	move	d0, 2(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	sub	d0, (a4)
	move	(a4)+, 4(a3)
	move	2(a3), d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$5, d0
	move	d0, -(a4)
	move	d0, 32(a3)
	move	(a4), d0
	cmp	$312, d0
	ble.s	PViewXLo
	moveq	$0, d0
PViewXLo:		/ 0x29b56
	cmp	$32, d0
	bge.s	PViewXTest
	moveq	$0, d0
PViewXTest:		/ 0x29b5e
	tst	d0
	bne.s	PViewXOk
	bsr	SeaBattleRecenterOrEscape_
PViewXOk:		/ 0x29b66
	move	(a4)+, d0
	move	d0, gSpriteX_+2
	move	4(a3), d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$6, d0
	move	d0, -(a4)
	move	d0, 34(a3)
	move	(a4), d0
	cmp	$178, d0
	ble.s	PViewYLo
	moveq	$0, d0
PViewYLo:		/ 0x29b8e
	cmp	$52, d0
	bge.s	PViewYTest
	moveq	$0, d0
PViewYTest:		/ 0x29b96
	tst	d0
	bne.s	PViewYOk
	bsr	SeaBattleRecenterOrEscape_
PViewYOk:		/ 0x29b9e
	move	(a4)+, d0
	move	d0, gSpriteY_+2
	move	6(a3), d0
	add	$8, d0
	lsr	$4, d0
	and	$15, d0
	cmpi	$2, 12(a3)
	ble.s	PSpriteSet
	add	$48, d0
PSpriteSet:		/ 0x29bc0
	move	d0, -(a4)
	move	132(a3), d0
	addq	$1, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + 1] = gSpriteFrame[1] (player ship)
	move.b	d1, 0(a5,d0)
	move	68(a3), d0
	ble.s	PlayerShot
	move	32(a3), d0
	move	d0, -(a4)
	moveq	$16, d0
	sub	d0, (a4)
	move	(a4)+, d0
	lsr	$3, d0
	move	d0, -(a4)
	move	34(a3), d0
	move	d0, -(a4)
	moveq	$44, d0
	sub	d0, (a4)
	move	(a4)+, d0
	lsr	$3, d0
	move	d0, -(a4)
	moveq	$40, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	74(a3), d0
	add	(a4)+, d0
/ A5[tileMapOfs + row * 40 + col] = gScreenTiles[row][col]
	move.b	0(a5,d0), d0
	and	$255, d0
	and	$8, d0
	move	d0, -(a4)
	moveq	$8, d0
	cmp	(a4)+, d0
	beq.s	PlayerShot
	moveq	$8, d0
	move	d0, 58(a3)
	move	56(a3), d0
	move	d0, -(a4)
	move	$2000, d0
	cmp	(a4)+, d0
	ble.s	PlayerShot
	moveq	$5, d0
	move	d0, 58(a3)
PlayerShot:		/ 0x29c30
	move	42(a3), d0
	bne	PShotActive
	moveq	$0, d0
	move	d0, gSpriteX_+8
	move	d0, gSpriteX_+12
	move	d0, gSpriteX_+4
	move	d0, 84(a3)
	jsr	IsFireButton_
	ble.s	PNoFire
	move	60(a3), d0
	bne.s	PNoFire
	move	8(a3), d0
	ble.s	PNoFire
	moveq	$-48, d0
	move	d0, 42(a3)
	move	6(a3), d0
	move	d0, -(a4)
	move	36(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	sne	d0
	ble.s	PFireSide
	neg.b	d0
PFireSide:		/ 0x29c80
	ext	d0
	asl	$6, d0
	move	d0, -(a4)
	move	6(a3), d0
	add	$8, d0
	and	$240, d0
	add	(a4)+, d0
	move	d0, 52(a3)
	move	2(a3), d0
	move	d0, 44(a3)
	move	4(a3), d0
	move	d0, 46(a3)
	move	$0x4E1F, d0
	move	d0, 54(a3)
	move	$144, d0
	move	d0, -(a4)
	move	14(a3), d0
	asl	$3, d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	PReloadSet
	neg	d0
PReloadSet:		/ 0x29cc4
	move	d0, 60(a3)
	moveq	$1, d0
	move	d0, 88(a3)
	moveq	$1, d0
	move	d0, 58(a3)
PNoFire:		/ 0x29cd4
	bra	EReloadStep
PShotActive:		/ 0x29cd8
	move	42(a3), d0
	add	$24, d0
	bpl.s	PShotArcAbs
	neg	d0
PShotArcAbs:		/ 0x29ce4
	move	d0, -(a4)
	moveq	$24, d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	PShotArcHt
	neg	d0
PShotArcHt:		/ 0x29cf0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	54(a3), d0
	lsr	$7, d0
	cmp	(a4)+, d0
	bge.s	PShotArcCap
	move	54(a3), d0
	lsr	$7, d0
	move	d0, 30(a3)
PShotArcCap:		/ 0x29d0a
	move	44(a3), d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$5, d0
	tst	84(a3)
	bne.s	PShotHitSpr
	move	d0, gSpriteX_+12
	move	d0, gSpriteX_+8
	bra.s	PShotSprY
PShotHitSpr:		/ 0x29d2e
	move	gSpriteX_+6, gSpriteX_+4
	move	gSpriteY_+6, gSpriteY_+4
	moveq	$0, d0
	move	d0, gSpriteX_+8
	move	d0, gSpriteX_+12
PShotSprY:		/ 0x29d50
	move	46(a3), d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$6, d0
	cmp	$201, d0
	ble.s	PShotYLo
	moveq	$0, d0
PShotYLo:		/ 0x29d68
	cmp	$50, d0
	bge.s	PShotYSet
	moveq	$0, d0
PShotYSet:		/ 0x29d70
	move	d0, -(a4)
	move	d0, gSpriteY_+12
	move	30(a3), d0
	sub	d0, (a4)
	move	(a4)+, gSpriteY_+8
	move	42(a3), d0
	ble.s	PShotFlight
	add	$1, d0
	and	$15, d0
	move	d0, 42(a3)
	beq.s	PSplashDone
	lsr	$2, d0
	tst	84(a3)
	bne.s	PHitFrame
	add	$22, d0
	moveq	$4, d1
	move	$0, gSpriteX_+12
	bra.s	PSplashSet
PHitFrame:		/ 0x29db0
	add	$29, d0
	moveq	$2, d1
PSplashSet:		/ 0x29db6
	move	d0, -(a4)
	move	132(a3), d0
	add	d1, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + slot] = gSpriteFrame[slot]: 4 = player shot splash, 2 = hit on the enemy
	move.b	d1, 0(a5,d0)
PSplashDone:		/ 0x29dc4
	bra	EReloadStep
PShotFlight:		/ 0x29dc8
	move	42(a3), d0
	add	$1, d0
	move	d0, 42(a3)
	move	44(a3), d0
	move	d0, -(a4)
	move	$128, d0
	move	d0, -(a4)
	move	52(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	add	(a4)+, d0
	move	d0, 44(a3)
	move	46(a3), d0
	move	d0, -(a4)
	move	$128, d0
	move	d0, -(a4)
	move	52(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	sub	d0, (a4)
	move	(a4)+, 46(a3)
	move	44(a3), d0
	move	d0, -(a4)
	move	96(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	PBallDxAbs
	neg	d0
PBallDxAbs:		/ 0x29e22
	move	d0, -(a4)
	move	d0, 30(a3)
	move	46(a3), d0
	move	d0, -(a4)
	move	98(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	PBallDyAbs
	neg	d0
PBallDyAbs:		/ 0x29e3a
	move	d0, -(a4)
	move	d0, -(a4)
	move	30(a3), d0
	cmp	(a4)+, d0
	bge.s	PBallDist
	move	2(a4), d0
	move	(a4)+, (a4)
	move	d0, -(a4)
PBallDist:		/ 0x29e4e
	move	(a4)+, d0
	lsr	$1, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	54(a3), d0
	cmp	(a4)+, d0
	bge	PBallCloser
	moveq	$1, d0
	move	d0, 42(a3)
	move	54(a3), d0
	move	d0, -(a4)
	move	$500, d0
	move	d0, -(a4)
	move	146(a3), d0
	move	d0, -(a4)
	moveq	$75, d0
	muls	(a4)+, d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	(a4)+, d0
	ble	PBallMiss
	move	68(a3), d0
	bne.s	PHitCrew
	move	114(a3), d0
	move	d0, -(a4)
	move	8(a3), d0
	asl	$2, d0
	move	d0, -(a4)
	move	120(a3), d0
	add	$2, d0
	move	(a4)+, d1
	jsr	SDiv_
	move	d0, -(a4)
	move	126(a3), d0
	bne.s	PHitAddDmg
	move	(a4)+, d0
	lsr	$1, d0
	move	d0, -(a4)
PHitAddDmg:		/ 0x29ebc
	move	(a4)+, d0
	add	(a4)+, d0
	move	d0, 114(a3)
PHitCrew:		/ 0x29ec4
	moveq	$0, d0
	move	d0, 62(a3)
	move	16(a3), d0
	move	d0, 102(a3)
	move	118(a3), d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	8(a3), d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	120(a3), d0
	add	$3, d0
	move	(a4)+, d1
	jsr	SDiv_
	asl	$2, d0
	move	d0, -(a4)
	moveq	$64, d0
	jsr	RandomMod_
	add	(a4)+, d0
	lsr	$6, d0
	sub	d0, (a4)
	move	(a4)+, 118(a3)
	move	116(a3), d0
	move	d0, -(a4)
	asl	$2, d0
	move	d0, -(a4)
	move	8(a3), d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	120(a3), d0
	add	$3, d0
	move	(a4)+, d1
	jsr	SDiv_
	move	d0, -(a4)
	moveq	$64, d0
	jsr	RandomMod_
	add	(a4)+, d0
	lsr	$6, d0
	sub	d0, (a4)
	move	(a4)+, 116(a3)
	bsr	SeaBattleDrawStatusNumbers_
	moveq	$2, d0
	move	d0, 88(a3)
	moveq	$1, d0
	move	d0, 84(a3)
	bra.s	PBallEnd
PBallMiss:		/ 0x29f50
	moveq	$3, d0
	move	d0, 88(a3)
PBallEnd:		/ 0x29f56
	moveq	$0, d0
	move	d0, 54(a3)
	bra.s	EReloadStep
PBallCloser:		/ 0x29f5e
	move	30(a3), d0
	move	d0, 54(a3)
EReloadStep:		/ 0x29f66
	move	122(a3), d0
	move	d0, -(a4)
	sne	d0
	ble.s	EReloadSign
	neg.b	d0
EReloadSign:		/ 0x29f72
	ext	d0
	sub	d0, (a4)
	move	(a4)+, 122(a3)
	move	56(a3), d0
	lsr	$7, d0
	move	d0, -(a4)
	move	38(a3), d0
	muls	(a4)+, d0
	move	d0, 38(a3)
	move	2(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	move	d0, -(a4)
	move	6(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	add	(a4)+, d0
	move	d0, -(a4)
	move	96(a3), d0
	sub	d0, (a4)
	move	(a4)+, 32(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	move	d0, -(a4)
	move	6(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	sub	d0, (a4)
	move	98(a3), d0
	sub	d0, (a4)
	move	(a4)+, 34(a3)
	move	32(a3), d0
	move	d0, -(a4)
	move	34(a3), d0
	neg	d0
	move	d0, -(a7)
	move	(a4)+, d0
	move	d0, -(a7)
	jsr	Atan2_
	addq	$4, a7
	asr	$1, d0
	move	d0, 36(a3)
	move	32(a3), d0
	bpl.s	RangeDxAbs
	neg	d0
RangeDxAbs:		/ 0x29ffe
	move	d0, -(a4)
	move	d0, 30(a3)
	move	34(a3), d0
	bpl.s	RangeDyAbs
	neg	d0
RangeDyAbs:		/ 0x2a00c
	move	d0, -(a4)
	move	d0, -(a4)
	move	30(a3), d0
	cmp	(a4)+, d0
	bge.s	RangeDist
	move	2(a4), d0
	move	(a4)+, (a4)
	move	d0, -(a4)
RangeDist:		/ 0x2a020
	move	(a4)+, d0
	lsr	$1, d0
	add	(a4)+, d0
	move	d0, 56(a3)
	move	56(a3), d0
	move	d0, -(a4)
	move	$500, d0
	move	d0, -(a4)
	move	68(a3), d0
	moveq	$9, d1
	asl	d1, d0
	add	(a4)+, d0
	cmp	(a4)+, d0
	ble.s	WindChange
	moveq	$5, d0
	move	d0, 58(a3)
WindChange:		/ 0x2a04a
	move	40(a3), d0
	move	d0, -(a4)
	move	$1023, d0
	and	(a4)+, d0
	bne.s	CheckEscape
	move	16(a3), d0
	move	d0, -(a4)
	moveq	$3, d0
	jsr	RandomMod_
	sub	$1, d0
	asl	$4, d0
	add	(a4)+, d0
	and	$255, d0
	move	d0, 30(a3)
	move	16(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
	cmp	(a4)+, d0
	beq.s	CheckEscape
	move	30(a3), d0
	move	d0, 16(a3)
	move	26(a3), d0
	move	d0, -(a4)
	moveq	$4, d0
	jsr	RandomMod_
	sub	$1, d0
	asr	$1, d0
	add	(a4)+, d0
	cmp	$2, d0
	ble.s	WindStrLo
	moveq	$2, d0
WindStrLo:		/ 0x2a0aa
	tst	d0
	bge.s	WindStrSet
	moveq	$0, d0
WindStrSet:		/ 0x2a0b0
	move	d0, 26(a3)
	moveq	$4, d0
	move	d0, 58(a3)
CheckEscape:		/ 0x2a0ba
	move	56(a3), d0
	move	d0, -(a4)
	move	$0x1F40, d0
	cmp	(a4)+, d0
	bge.s	EnemyAi
	moveq	$6, d0
	move	d0, 58(a3)
EnemyAi:		/ 0x2a0ce
	move	68(a3), d0
	bne	EnemyView
	move	40(a3), d0
	and	$63, d0
	bne	EnemyTurn
	move	56(a3), d0
	move	d0, -(a4)
	move	40(a3), d0
	and	$127, d0
	asl	$3, d0
	sub	d0, (a4)
	move	(a4), d0
	lsr	$2, d0
	add	(a4)+, d0
	moveq	$12, d1
	lsr	d1, d0
	move	d0, -(a4)
	moveq	$27, d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	18(a3), d0
	lsr	$1, d0
	add	$1, d0
	move	d0, -(a4)
	move	114(a3), d0
	cmp	(a4)+, d0
	bge.s	AiDamage2x
	addi	$9, (a4)
AiDamage2x:		/ 0x2a11e
	move	18(a3), d0
	asl	$1, d0
	move	d0, -(a4)
	move	114(a3), d0
	cmp	(a4)+, d0
	bge.s	AiGunsHalf
	addi	$9, (a4)
AiGunsHalf:		/ 0x2a132
	move	8(a3), d0
	lsr	$1, d0
	add	$1, d0
	move	d0, -(a4)
	move	116(a3), d0
	cmp	(a4)+, d0
	ble.s	AiGuns2x
	addi	$3, (a4)
AiGuns2x:		/ 0x2a14a
	move	8(a3), d0
	asl	$1, d0
	move	d0, -(a4)
	move	116(a3), d0
	cmp	(a4)+, d0
	ble.s	AiCrewHalf
	addi	$3, (a4)
AiCrewHalf:		/ 0x2a15e
	move	118(a3), d0
	move	d0, -(a4)
	move	124(a3), d0
	muls	(a4)+, d0
	lsr	$3, d0
	move	d0, 30(a3)
	move	10(a3), d0
	lsr	$1, d0
	add	$1, d0
	move	d0, -(a4)
	move	30(a3), d0
	cmp	(a4)+, d0
	ble.s	AiCrew2x
	addi	$1, (a4)
AiCrew2x:		/ 0x2a188
	move	10(a3), d0
	asl	$1, d0
	move	d0, -(a4)
	move	30(a3), d0
	cmp	(a4)+, d0
	ble.s	AiStrikeTest
	addi	$1, (a4)
AiStrikeTest:		/ 0x2a19c
	move	(a4), d0
	bne.s	AiLookStance
	move	56(a3), d0
	move	d0, -(a4)
	move	$1024, d0
	cmp	(a4)+, d0
	ble.s	AiLookStance
	moveq	$9, d0
	move	d0, 58(a3)
AiLookStance:		/ 0x2a1b4
	move	128(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	$128, d0
	add	(a4)+, d0
/ A5[mainOfs + 0x80 + idx] = gMainTables.aiManoeuvre (flat byte index idx)
	move.b	0(a5,d0), d0
	and	$255, d0
	move	d0, 72(a3)
	move	58(a3), d0
	bne.s	AiTarget
	move	72(a3), d0
	and	$1, d0
	eori	$1, d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	126(a3), d0
	cmp	(a4)+, d0
	beq.s	AiStoreSails
	moveq	$12, d0
	move	d0, 58(a3)
AiStoreSails:		/ 0x2a1f2
	move	(a4)+, 126(a3)
AiTarget:		/ 0x2a1f6
	move	36(a3), d0
	move	d0, -(a4)
	move	72(a3), d0
	asl	$6, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	72(a3), d0
	move	d0, -(a4)
	moveq	$1, d0
	cmp	(a4)+, d0
	beq.s	AiBroadside
	move	16(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	add	$80, d0
	cmp	$160, d0
	ble.s	AiClampLo
	move	$160, d0
AiClampLo:		/ 0x2a22a
	tst	d0
	bge.s	AiClamped
	moveq	$0, d0
AiClamped:		/ 0x2a230
	move	d0, -(a4)
	moveq	$80, d0
	sub	d0, (a4)
	move	16(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	bra.s	AiSetTarget
AiBroadside:		/ 0x2a240
	move	(a4), d0
	move	d0, -(a4)
	move	100(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	bpl.s	AiBeamAbs
	neg	d0
AiBeamAbs:		/ 0x2a252
	move	d0, -(a4)
	moveq	$64, d0
	cmp	(a4)+, d0
	bge.s	AiWindDiff
	addi	$128, (a4)
AiWindDiff:		/ 0x2a25e
	move	(a4), d0
	move	d0, -(a4)
	move	16(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	bpl.s	AiWindAbs
	neg	d0
AiWindAbs:		/ 0x2a270
	move	d0, -(a4)
	moveq	$95, d0
	cmp	(a4)+, d0
	bge.s	AiSetTarget
	addi	$128, (a4)
AiSetTarget:		/ 0x2a27c
	move	(a4)+, d0
	and	$240, d0
	move	d0, 102(a3)
EnemyTurn:		/ 0x2a286
	move	40(a3), d0
	and	$1, d0
	bne.s	EnemySpeed
	move	102(a3), d0
	move	d0, -(a4)
	move	100(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	sne	d0
	ble.s	ETurnSign
	neg.b	d0
ETurnSign:		/ 0x2a2a6
	ext	d0
	move	d0, -(a4)
	move	94(a3), d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	100(a3), d0
	add	(a4)+, d0
	move	d0, 100(a3)
EnemySpeed:		/ 0x2a2bc
	move	100(a3), d0
	add	$8, d0
	move	d0, -(a4)
	move	16(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	lsr	$4, d0
	and	$15, d0
	move	d0, -(a4)
	move	128(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	120(a3), d0
	asl	$4, d0
	add	(a4)+, d0
/ A5[mainOfs + enemyType * 16 + sector] = gMainTables.speed[enemyType][sector]
	move.b	0(a5,d0), d0
	and	$255, d0
	ext	d0
	move	d0, -(a4)
	move	146(a3), d0
	bne.s	ESpeedDamage
	subi	$1, (a4)
ESpeedDamage:		/ 0x2a2fc
	move	(a4)+, d0
	asl	$2, d0
	move	d0, -(a4)
	move	114(a3), d0
	asr	$2, d0
	sub	d0, (a4)
	move	126(a3), d0
	ble.s	ESpeedWind
	move	(a4), d0
	asr	$1, d0
	add	(a4)+, d0
	move	d0, -(a4)
ESpeedWind:		/ 0x2a318
	move	(a4)+, d0
	asl	$3, d0
	move	d0, -(a4)
	moveq	$8, d0
	move	d0, -(a4)
	move	26(a3), d0
	move	d0, -(a4)
	moveq	$3, d0
	move	d0, -(a4)
	move	94(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	muls	(a4)+, d0
	sub	d0, (a4)
	move	(a4)+, d0
	move	(a4)+, d1
	jsr	SDiv_
	cmp	$80, d0
	ble.s	ESpeedClampLo
	moveq	$80, d0
ESpeedClampLo:		/ 0x2a34a
	cmp	$-24, d0
	bge.s	ESpeedClamped
	moveq	$-24, d0
ESpeedClamped:		/ 0x2a352
	move	d0, 38(a3)
	move	156(a3), d0
/ A5[panelOfs + 0xE] = gSeaPanelLayout.speedY
	move	14(a5,d0), -(a7)
/ A5[panelOfs + 0xA] = gSeaPanelLayout.enemySpeedX
	move	10(a5,d0), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	38(a3), d0
	asr	$2, d0
	moveq	$2, d1
	jsr	DrawNumPadReg_
	move	100(a3), d0
	move	d0, 30(a3)
	move	38(a3), d0
	bge.s	MoveEnemy
	move	38(a3), d0
	bpl.s	EDriftSpeed
	neg	d0
EDriftSpeed:		/ 0x2a38e
	move	d0, 38(a3)
	move	16(a3), d0
	move	d0, 30(a3)
MoveEnemy:		/ 0x2a39a
	move	96(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	add	(a4)+, d0
	move	d0, 96(a3)
	move	98(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	sub	d0, (a4)
	move	(a4)+, 98(a3)
	move	100(a3), d0
	add	$8, d0
	lsr	$4, d0
	and	$15, d0
	cmpi	$2, 120(a3)
	ble.s	ESpriteSet
	add	$48, d0
ESpriteSet:		/ 0x2a3f0
	move	d0, -(a4)
	move	132(a3), d0
	add	$3, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + 3] = gSpriteFrame[3] (enemy ship)
	move.b	d1, 0(a5,d0)
EnemyView:		/ 0x2a400
	move	96(a3), d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$5, d0
	move	d0, -(a4)
	cmp	$312, d0
	ble.s	EViewXLo
	moveq	$0, d0
EViewXLo:		/ 0x2a41a
	cmp	$32, d0
	bge.s	EViewXTest
	moveq	$0, d0
EViewXTest:		/ 0x2a422
	tst	d0
	bne.s	EViewXOk
	bsr	SeaBattleRecenterOrEscape_
EViewXOk:		/ 0x2a42a
	move	(a4)+, d0
	move	d0, gSpriteX_+6
	move	98(a3), d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$6, d0
	move	d0, -(a4)
	cmp	$172, d0
	ble.s	EViewYLo
	moveq	$0, d0
EViewYLo:		/ 0x2a44c
	cmp	$48, d0
	bge.s	EViewYTest
	moveq	$0, d0
EViewYTest:		/ 0x2a454
	tst	d0
	bne.s	EViewYOk
	bsr	SeaBattleRecenterOrEscape_
EViewYOk:		/ 0x2a45c
	move	(a4)+, d0
	move	d0, gSpriteY_+6
	move	104(a3), d0
	bne	EShotActive
	move	116(a3), d0
	ble	ENoFire
	moveq	$0, d0
	move	d0, gSpriteX_+10
	move	d0, gSpriteX_+14
	move	d0, gSpriteX_
	move	d0, 86(a3)
	move	68(a3), d0
	ble.s	EAimTest
	move	36(a3), d0
	add	$60, d0
	move	d0, -(a4)
	moveq	$8, d0
	jsr	RandomMod_
	add	(a4)+, d0
	and	$255, d0
	move	d0, 100(a3)
EAimTest:		/ 0x2a4ae
	move	36(a3), d0
	move	d0, -(a4)
	move	100(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	bpl.s	EBeamAbs
	neg	d0
EBeamAbs:		/ 0x2a4c2
	move	d0, -(a4)
	moveq	$64, d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	EBeamOff
	neg	d0
EBeamOff:		/ 0x2a4ce
	move	d0, -(a4)
	moveq	$6, d0
	cmp	(a4)+, d0
	ble.s	ENoFire
	move	122(a3), d0
	bne.s	ENoFire
	moveq	$-48, d0
	move	d0, 104(a3)
	move	36(a3), d0
	move	d0, -(a4)
	move	100(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	sne	d0
	ble.s	EFireSide
	neg.b	d0
EFireSide:		/ 0x2a4f8
	ext	d0
	asl	$6, d0
	move	d0, -(a4)
	move	100(a3), d0
	add	(a4)+, d0
	move	d0, 110(a3)
	move	96(a3), d0
	move	d0, 106(a3)
	move	98(a3), d0
	move	d0, 108(a3)
	move	$0x4E1F, d0
	move	d0, 112(a3)
	move	$144, d0
	move	d0, -(a4)
	move	124(a3), d0
	asl	$3, d0
	sub	d0, (a4)
	move	(a4)+, 122(a3)
	moveq	$0, d0
	move	d0, 88(a3)
ENoFire:		/ 0x2a538
	bra	DrawFrame
EShotActive:		/ 0x2a53c
	move	104(a3), d0
	add	$24, d0
	bpl.s	EShotArcAbs
	neg	d0
EShotArcAbs:		/ 0x2a548
	move	d0, -(a4)
	moveq	$24, d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	EShotArcHt
	neg	d0
EShotArcHt:		/ 0x2a554
	move	d0, -(a4)
	move	d0, 30(a3)
	move	112(a3), d0
	lsr	$7, d0
	cmp	(a4)+, d0
	bge.s	EShotArcCap
	move	112(a3), d0
	lsr	$7, d0
	move	d0, 30(a3)
EShotArcCap:		/ 0x2a56e
	move	106(a3), d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$5, d0
	tst	86(a3)
	bne.s	EShotHitSpr
	move	d0, gSpriteX_+10
	move	d0, gSpriteX_+14
	bra.s	EShotSprY
EShotHitSpr:		/ 0x2a592
	move	gSpriteX_+2, gSpriteX_
	move	gSpriteY_+2, gSpriteY_
	moveq	$0, d0
	move	d0, gSpriteX_+14
	move	d0, gSpriteX_+10
EShotSprY:		/ 0x2a5b4
	move	108(a3), d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	asr	$6, d0
	cmp	$201, d0
	ble.s	EShotYLo
	moveq	$0, d0
EShotYLo:		/ 0x2a5cc
	cmp	$50, d0
	bge.s	EShotYSet
	moveq	$0, d0
EShotYSet:		/ 0x2a5d4
	move	d0, -(a4)
	move	d0, 90(a3)
	move	(a4)+, d0
	move	d0, -(a4)
	move	d0, gSpriteY_+14
	move	30(a3), d0
	sub	d0, (a4)
	move	(a4)+, gSpriteY_+10
	move	104(a3), d0
	ble.s	EShotFlight
	add	$1, d0
	and	$15, d0
	move	d0, 104(a3)
	beq.s	ESplashDone
	lsr	$2, d0
	tst	86(a3)
	bne.s	EHitFrame
	add	$22, d0
	moveq	$5, d1
	move	$0, gSpriteX_+14
	bra.s	ESplashSet
EHitFrame:		/ 0x2a61c
	add	$29, d0
	moveq	$0, d1
ESplashSet:		/ 0x2a622
	move	d0, -(a4)
	move	132(a3), d0
	add	d1, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + slot] = gSpriteFrame[slot]: 5 = enemy shot splash, 0 = hit on the player
	move.b	d1, 0(a5,d0)
ESplashDone:		/ 0x2a630
	bra	DrawFrame
EShotFlight:		/ 0x2a634
	move	104(a3), d0
	add	$1, d0
	move	d0, 104(a3)
	move	106(a3), d0
	move	d0, -(a4)
	move	$128, d0
	move	d0, -(a4)
	move	110(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	add	(a4)+, d0
	move	d0, 106(a3)
	move	108(a3), d0
	move	d0, -(a4)
	move	$128, d0
	move	d0, -(a4)
	move	110(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	sub	d0, (a4)
	move	(a4)+, 108(a3)
	move	106(a3), d0
	move	d0, -(a4)
	move	2(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	EBallDxAbs
	neg	d0
EBallDxAbs:		/ 0x2a68e
	move	d0, -(a4)
	move	d0, 30(a3)
	move	108(a3), d0
	move	d0, -(a4)
	move	4(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	EBallDyAbs
	neg	d0
EBallDyAbs:		/ 0x2a6a6
	move	d0, -(a4)
	move	d0, -(a4)
	move	30(a3), d0
	cmp	(a4)+, d0
	bge.s	EBallDist
	move	2(a4), d0
	move	(a4)+, (a4)
	move	d0, -(a4)
EBallDist:		/ 0x2a6ba
	move	(a4)+, d0
	lsr	$1, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	112(a3), d0
	cmp	(a4)+, d0
	bge	EBallCloser
	moveq	$1, d0
	move	d0, 104(a3)
	move	112(a3), d0
	move	d0, -(a4)
	moveq	$64, d0
	move	d0, -(a4)
	move	146(a3), d0
	asl	$6, d0
	add	(a4)+, d0
	cmp	(a4)+, d0
	ble	EBallMiss
	moveq	$0, d0
	move	d0, 62(a3)
	move	18(a3), d0
	move	d0, -(a4)
	move	116(a3), d0
	asl	$2, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	$2, d0
	move	(a4)+, d1
	jsr	SDiv_
	move	d0, -(a4)
	move	20(a3), d0
	bge.s	EHitAddDmg
	move	(a4)+, d0
	lsr	$1, d0
	move	d0, -(a4)
EHitAddDmg:		/ 0x2a720
	move	(a4)+, d0
	add	(a4)+, d0
	move	d0, 18(a3)
	move	10(a3), d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	116(a3), d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	$3, d0
	move	(a4)+, d1
	jsr	SDiv_
	asl	$2, d0
	move	d0, -(a4)
	moveq	$64, d0
	jsr	RandomMod_
	add	(a4)+, d0
	lsr	$6, d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$999, d0
	ble.s	ECrewClampLo
	move	$999, d0
ECrewClampLo:		/ 0x2a766
	cmp	$1, d0
	bge.s	ECrewSet
	moveq	$1, d0
ECrewSet:		/ 0x2a76e
	move	d0, 10(a3)
	move	8(a3), d0
	move	d0, -(a4)
	asl	$2, d0
	move	d0, -(a4)
	move	116(a3), d0
	muls	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	$3, d0
	move	(a4)+, d1
	jsr	SDiv_
	move	d0, -(a4)
	moveq	$64, d0
	jsr	RandomMod_
	add	(a4)+, d0
	lsr	$6, d0
	sub	d0, (a4)
	move	(a4)+, 8(a3)
	bsr	SeaBattleDrawStatusNumbers_
	moveq	$2, d0
	move	d0, 88(a3)
	moveq	$1, d0
	move	d0, 86(a3)
	bra.s	EBallEnd
EBallMiss:		/ 0x2a7ba
	moveq	$3, d0
	move	d0, 88(a3)
EBallEnd:		/ 0x2a7c0
	moveq	$0, d0
	move	d0, 112(a3)
	bra.s	DrawFrame
EBallCloser:		/ 0x2a7c8
	move	30(a3), d0
	move	d0, 112(a3)
DrawFrame:		/ 0x2a7d0
	move.b	$112, gSpriteAttr_+1
	move.b	$128, gSpriteAttr_+3
	jsr	AnimateSprites_
	bsr	SeaBattlePlayPendingSound_
	move	40(a3), d0
	move	d0, -(a4)
	moveq	$4, d0
	cmp	(a4)+, d0
	bne.s	FrameWait
	moveq	$4, d0
	move	d0, 58(a3)
	moveq	$-1, d0
	move	d0, 20(a3)
FrameWait:		/ 0x2a802
	tst.b	gSamplePlaying_
	bne.s	CheckEvent
WaitVbl:		/ 0x2a80a
	cmp.l	gVblCount_, d6
	bhi.s	WaitVbl
CheckEvent:		/ 0x2a812
	move	58(a3), d0
	bne.s	WriteBack
	bra	FrameLoop
	bra	LeaveStep
WriteBack:		/ 0x2a820
	move	58(a3), d0
	move	d0, -(a4)
	move	138(a3), d0
	move	(a4)+, d1
/ A5[resultOfs] = gEngineResult = event
	move.b	d1, 0(a5,d0)
	move	10(a3), d0
	move	d0, -(a4)
	move	64(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	148(a3), d0
	add	$3, d0
/ A5[partyOfs + 3] = gParty.crew (word) = playerCrew + crewElsewhere (partyOfs = gParty - 1)
	move	(a4)+, 0(a5,d0)
	move	8(a3), d0
	move	d0, -(a4)
	move	66(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	148(a3), d0
	add	$5, d0
	move	(a4)+, d1
/ A5[partyOfs + 5] = gParty.cannon = playerGuns + gunsElsewhere (partyOfs = gParty - 1)
	move.b	d1, 0(a5,d0)
	move	18(a3), d0
	and	$240, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	148(a3), d0
	add	$20, d0
	move	(a4)+, d1
/ A5[partyOfs + 0x14] = gParty.ships[0] = playerType + (playerDamage & 0xF0) (partyOfs = gParty - 1)
	move.b	d1, 0(a5,d0)
	moveq	$-1, d0
	move	d0, -(a4)
	move	d0, 32(a3)
	move	134(a3), d0
	move	(a4)+, d1
/ A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = -1 (default: no other ship picked)
	move.b	d1, 0(a5,d0)
	move	68(a3), d0
	move	d0, -(a4)
	move	72(a3), d0
	and	$2, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	114(a3), d0
	and	$240, d0
	add	(a4)+, d0
	bne.s	LeaveStep
	moveq	$1, d0
	move	d0, -(a4)
	move	148(a3), d0
/ A5[partyOfs + 0xF] = gParty.shipCount (partyOfs = gParty - 1)
	move.b	15(a5,d0), d0
	and	$255, d0
	sub	$1, d0
	move	d0, -(a4)
	ble.s	LeaveStep
	move	(a4)+, -(a7)
	move	(a4)+, d7
	bra.s	FleeShipTest
FleeShipLoop:		/ 0x2a8d4
	move	148(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
/ A5[partyOfs + i + 0x14] = gParty.ships[i] (partyOfs = gParty - 1)
	move.b	20(a5,d0), d0
	and	$255, d0
	and	$7, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	32(a3), d0
	cmp	(a4)+, d0
	bge.s	FleeShipNext
	move	30(a3), d0
	move	d0, 32(a3)
	move	d7, d0
	move	d0, -(a4)
	move	134(a3), d0
	move	(a4)+, d1
/ A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = i: the other ship (1..shipCount-1) with the highest type (ships[i] & 7), only when fort == 0, aiStance bit 1 clear, enemyDamage < 16
	move.b	d1, 0(a5,d0)
FleeShipNext:		/ 0x2a90e
	add	$1, d7
FleeShipTest:		/ 0x2a912
	cmp	(a7), d7
	ble.s	FleeShipLoop
	addq	$2, a7
LeaveStep:		/ 0x2a918
	bra	SeaBattleStepExit_

/ ----------------------------------------------------------------------
/ void SeaBattlePlayPendingSound(SeaBattleBlock *battle)
/
/ bsr helper of SeaBattleStep: block in A3 (not on the stack).
/ Named: plays the sound queued in block +0x58 unless 0xff
	.globl	SeaBattlePlayPendingSound_
SeaBattlePlayPendingSound_:
	move	88(a3), d0
	cmp	$255, d0
	beq.s	SoundDone
	move	d0, -(a7)
	jsr	PlaySound_
	addq	$2, a7
SoundDone:		/ 0x2a930
	rts

/ ----------------------------------------------------------------------
/ void SeaBattleRecenterOrEscape(SeaBattleBlock *battle,ushort *exprSp,byte *a5Base)
/
/ bsr helper of SeaBattleStep: block in A3, soft stack in A4 (exprSp), engine base in A5 (a5Base),
/ none on the stack.
/ Named: a ship left the view: either re-centres all coordinates on 16000 or (when distance large)
/ ends the battle (state 6), writing back the event, crew, cannon, flagship and gMoveHistory (WriteBack)
	.globl	SeaBattleRecenterOrEscape_
SeaBattleRecenterOrEscape_:
	move	68(a3), d0
	ble.s	Recenter
	move	40(a3), d0
	move	d0, -(a4)
	moveq	$16, d0
	cmp	(a4)+, d0
	bge.s	Recenter
	moveq	$6, d0
	move	d0, 58(a3)
	bra	WriteBack
Recenter:		/ 0x2a94e
	move	$0x3E80, d0
	move	d0, 30(a3)
	move	96(a3), d0
	move	d0, -(a4)
	move	2(a3), d0
	sub	d0, (a4)
	move	30(a3), d0
	add	(a4)+, d0
	move	d0, 96(a3)
	move	44(a3), d0
	move	d0, -(a4)
	move	2(a3), d0
	sub	d0, (a4)
	move	30(a3), d0
	add	(a4)+, d0
	move	d0, 44(a3)
	move	106(a3), d0
	move	d0, -(a4)
	move	2(a3), d0
	sub	d0, (a4)
	move	30(a3), d0
	add	(a4)+, d0
	move	d0, 106(a3)
	move	30(a3), d0
	move	d0, 2(a3)
	move	2(a3), d0
	move	d0, -(a4)
	move	96(a3), d0
	add	(a4)+, d0
	lsr	$1, d0
	move	d0, -(a4)
	move	$180, d0
	asl	$5, d0
	sub	d0, (a4)
	move	(a4)+, 48(a3)
	move	98(a3), d0
	move	d0, -(a4)
	move	4(a3), d0
	sub	d0, (a4)
	move	30(a3), d0
	add	(a4)+, d0
	move	d0, 98(a3)
	move	46(a3), d0
	move	d0, -(a4)
	move	4(a3), d0
	sub	d0, (a4)
	move	30(a3), d0
	add	(a4)+, d0
	move	d0, 46(a3)
	move	108(a3), d0
	move	d0, -(a4)
	move	4(a3), d0
	sub	d0, (a4)
	move	30(a3), d0
	add	(a4)+, d0
	move	d0, 108(a3)
	move	30(a3), d0
	move	d0, 4(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	98(a3), d0
	add	(a4)+, d0
	lsr	$1, d0
	move	d0, -(a4)
	moveq	$122, d0
	asl	$6, d0
	sub	d0, (a4)
	move	(a4)+, 50(a3)
	move	40(a3), d0
	or	$3, d0
	move	d0, 40(a3)
	rts

/ ----------------------------------------------------------------------
/ void SeaBattleDrawStatusNumbers(SeaBattleBlock *battle,byte *a5Base)
/
/ bsr helper of SeaBattleStep: block in A3, engine base in A5 (a5Base), neither on the stack.
/ Named: draws the four crew/cannon numbers of the status panel, sets state 7
	.globl	SeaBattleDrawStatusNumbers_
SeaBattleDrawStatusNumbers_:
	move	156(a3), d0
	move	12(a5,d0), -(a7)
	move	0(a5,d0), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	8(a3), d0
	moveq	$2, d1
	jsr	DrawNumPadReg_
	move	156(a3), d0
	move	12(a5,d0), -(a7)
	move	2(a5,d0), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	10(a3), d0
	moveq	$3, d1
	jsr	DrawNumPadReg_
	move	156(a3), d0
	move	12(a5,d0), -(a7)
	move	4(a5,d0), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	116(a3), d0
	moveq	$2, d1
	jsr	DrawNumPadReg_
	move	156(a3), d0
	move	12(a5,d0), -(a7)
	move	6(a5,d0), -(a7)
	jsr	MoveTo_
	addq	$4, a7
	move	118(a3), d0
	moveq	$3, d1
	jsr	DrawNumPadReg_
	moveq	$7, d0
	move	d0, 58(a3)
	rts

/ ----------------------------------------------------------------------
/ void InitBattleShips(SeaBattleBlock *battle,ushort *exprSp,byte *a5Base)
/
/ bsr helper of SeaBattleStep: block in A3, soft stack in A4 (exprSp), engine base in A5 (a5Base),
/ none on the stack.
/ Game rules, see analysis/game_rules.md
	.globl	InitBattleShips_
InitBattleShips_:
	moveq	$0, d0
	move	d0, 6(a3)
	move	d0, -(a7)
	jsr	SetCursorFromHeading_
	addq	$2, a7
	move	148(a3), d0
	move.b	20(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	and	$7, d0
	move	d0, 12(a3)
	move	(a4)+, d0
	and	$248, d0
	move	d0, 18(a3)
	move	148(a3), d0
	add	$3, d0
	move	0(a5,d0), d0
	add	$8, d0
	move	d0, -(a4)
	move	148(a3), d0
	move.b	15(a5,d0), d0
	and	$255, d0
	asl	$3, d0
	sub	d0, (a4)
	move	(a4)+, 10(a3)
	move	12(a3), d0
	add	$2, d0
	asl	$5, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	10(a3), d0
	cmp	(a4)+, d0
	ble.s	CrewCapped
	move	30(a3), d0
	move	d0, 10(a3)
CrewCapped:		/ 0x2ab2c
	move	148(a3), d0
	add	$3, d0
	move	0(a5,d0), d0
	move	d0, -(a4)
	move	10(a3), d0
	sub	d0, (a4)
	move	(a4)+, 64(a3)
	move	148(a3), d0
	move.b	5(a5,d0), d0
	and	$255, d0
	move	d0, 8(a3)
	move	10(a3), d0
	lsr	$2, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	8(a3), d0
	cmp	(a4)+, d0
	ble.s	GunsCapCrew
	move	30(a3), d0
	move	d0, 8(a3)
GunsCapCrew:		/ 0x2ab70
	move	12(a3), d0
	add	$2, d0
	asl	$2, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	8(a3), d0
	cmp	(a4)+, d0
	ble.s	GunsCapped
	move	30(a3), d0
	move	d0, 8(a3)
GunsCapped:		/ 0x2ab90
	move	148(a3), d0
	move.b	5(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	8(a3), d0
	sub	d0, (a4)
	move	(a4)+, 66(a3)
	move	148(a3), d0
	move.b	17(a5,d0), d0
	and	$255, d0
	ext	d0
	asr	$1, d0
	add	$4, d0
	cmp	$16, d0
	ble.s	QualClampLo
	moveq	$16, d0
QualClampLo:		/ 0x2abc4
	tst	d0
	bge.s	QualSet
	moveq	$0, d0
QualSet:		/ 0x2abca
	move	d0, 14(a3)
	move	70(a3), d0
	move.b	9(a5,d0), d0
	and	$255, d0
	ext	d0
	bpl.s	TownAttAbs
	neg	d0
TownAttAbs:		/ 0x2abe0
	and	$254, d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	152(a3), d0
	move.b	3(a5,d0), d0
	and	$255, d0
	add	(a4)+, d0
	move	d0, 116(a3)
	move	152(a3), d0
	move.b	2(a5,d0), d0
	and	$255, d0
	add	(a4)+, d0
	asl	$2, d0
	move	d0, 118(a3)
	move	152(a3), d0
	move.b	0(a5,d0), d0
	and	$255, d0
	move	d0, 120(a3)
	move	152(a3), d0
	move.b	4(a5,d0), d0
	and	$255, d0
	move	d0, 124(a3)
	moveq	$3, d0
	move	d0, -(a4)
	move	12(a3), d0
	add	$2, d0
	lsr	$2, d0
	sub	d0, (a4)
	move	(a4)+, 24(a3)
	moveq	$3, d0
	move	d0, -(a4)
	move	120(a3), d0
	add	$2, d0
	lsr	$2, d0
	sub	d0, (a4)
	move	(a4)+, 94(a3)
	moveq	$-1, d0
	move	d0, 20(a3)
	move	148(a3), d0
	add	$1, d0
	move	d0, -(a4)
	move.b	0(a5,d0), d0
	and	$255, d0
	asl	$8, d0
	move	d0, 2(a3)
	addi	$1, (a4)
	move	(a4)+, d0
	move.b	0(a5,d0), d0
	and	$255, d0
	asl	$7, d0
	move	d0, 4(a3)
	move	70(a3), d0
	add	$1, d0
	move	d0, -(a4)
	move.b	0(a5,d0), d0
	and	$255, d0
	asl	$8, d0
	move	d0, 96(a3)
	addi	$1, (a4)
	move	(a4)+, d0
	move.b	0(a5,d0), d0
	and	$255, d0
	asl	$7, d0
	move	d0, 98(a3)
	move	96(a3), d0
	move	d0, -(a4)
	move	2(a3), d0
	sub	d0, (a4)
	move	4(a3), d0
	move	d0, -(a4)
	move	98(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	move	d0, -(a7)
	move	(a4)+, d0
	move	d0, -(a7)
	jsr	Atan2_
	addq	$4, a7
	asr	$1, d0
	move	d0, 36(a3)
	move	$0x3E80, d0
	move	d0, -(a4)
	move	d0, 2(a3)
	move	(a4)+, 4(a3)
	move	$3000, d0
	jsr	RandomMod_
	move	d0, -(a4)
	move	$2000, d0
	add	(a4)+, d0
	move	d0, 56(a3)
	move	68(a3), d0
	ble.s	PlaceEnemy
	move	$4000, d0
	move	d0, 56(a3)
	moveq	$36, d0
	move	d0, -(a4)
	move	132(a3), d0
	add	$3, d0
	move	(a4)+, d1
	move.b	d1, 0(a5,d0)
PlaceEnemy:		/ 0x2ad26
	move	2(a3), d0
	move	d0, -(a4)
	move	56(a3), d0
	move	d0, -(a4)
	move	36(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	add	(a4)+, d0
	move	d0, 96(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	56(a3), d0
	move	d0, -(a4)
	move	36(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	sub	d0, (a4)
	move	(a4)+, 98(a3)
	move	36(a3), d0
	and	$240, d0
	move	d0, -(a4)
	move	d0, 6(a3)
	addi	$128, (a4)
	move	(a4), d0
	move	d0, 102(a3)
	move	(a4)+, 100(a3)
	move	2(a3), d0
	move	d0, -(a4)
	move	$160, d0
	asl	$5, d0
	sub	d0, (a4)
	move	(a4)+, 48(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	$152, d0
	asl	$6, d0
	sub	d0, (a4)
	move	(a4)+, 50(a3)
	move	6(a3), -(a7)
	jsr	SetCursorFromHeading_
	addq	$2, a7
	rts

/ ----------------------------------------------------------------------
/ void SeaBattleStepExit(void)
/
/ Shared exit of SeaBattleStep (0x298BE): restores SP from the engine frame (fp-4), pops
/ d6-d7/a3-a5 and returns from it. Nested code jumps (bra) or calls (jsr) here to abort the current
/ step, like a longjmp.
	.globl	SeaBattleStepExit_
SeaBattleStepExit_:
	movea.l	-4(a6), a7
	movem.l	(a7)+, $0x38c0	/ d6-d7/a3-a5
	unlk	a6
	rts
