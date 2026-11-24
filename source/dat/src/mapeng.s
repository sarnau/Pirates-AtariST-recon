/ mapeng.s - module 37 (0x2ADBC-0x2BC96): the map-voyage engine, and the
/ party blocks.
/
/ MapVoyageEngine sails the map on a VoyageState block (A3), with the same
/ A3/A4/A5 engine conventions as seaeng.s (A5 = gEngineA5Base 0x37D1C).
/ SetCursorFromHeading is a separate helper with register arguments.
/
/ BSS: gParty and gOtherParties[3] (0x38010-0x38080, 4 x 28 bytes). They are
/ used by 16 C modules but lie between memory.c's and soundsel.c's statics, so
/ an assembly module between those must define them; which of modules 36-39
/ did is not known (modules.md, open question 2). The Ghidra field labels
/ (gCrew, gGold10, gShips, ...) are kept as global labels inside gParty.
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
/ void MapVoyageEngine(VoyageState *block)
/
/ Map-sailing engine on block (kept in A3, A5 = 0x37D1C engine base, A4 = soft stack at fp-4). Runs
/ until the voyage ends, leaves via MapVoyageEngineExit.
/ Game rules, see analysis/game_rules.md
/ A5 offset fields (A5 = gEngineA5Base 0x37D1C, ofs = &global - A5):
/ mainOfs2 +0x9E (0x2788, SailVoyage) -> gMainTables.speed[maxShipType][sector] (+type*16)
/ spriteFrameOfs +0x84 (0x6772) -> gSpriteFrame[8]: 4 ship / walker, 6 marker (0x2E/0x2F, 0x3C)
/ moveHistoryOfs +0x86 (0x680E) -> gMoveHistory_gLandUnits: byte 0 ship index, +(i+1)*0x18 storm
/ records (stormRecOfs)
/ resultOfs +0x8A (0x6CA0) -> gEngineResult: byte = eventCode, words +0/+2 = view h/v * 2 for
/ BuildMapView
/ partyOfs +0x94 (0x2F3) -> gParty - 1: +1 x, +2 y, +3 crew, +0xF shipCount, +0x14 ships[], +
/ i*0x1C = gOtherParties[i-1]
/ cityOfs +0x2E (gCurrentCity - A5, then the nearest gCities record) -> City: +1 x, +2 y
/ tileMapOfs +0x52 (0x688E, SailVoyage) -> gScreenTiles[25][40]
	.globl	MapVoyageEngine_
MapVoyageEngine_:
	link	a6, $-76
	movem.l	$0x31c, -(a7)	/ d6-d7/a3-a5
	movea.l	8(a6), a3
	move.l	a7, -4(a6)
	lea	gParty_-0x2F4, a5	/ = 0x37D1C, gEngineA5Base (inside the town.c static table)
FrameLoop:		/ 0x2add2
	lea	-4(a6), a4
	move	36(a3), d0
	and	$254, d0
	bne.s	NextFrame
	move	$252, 90(a3)
	move	40(a3), d0
	or	$63, d0
	move	d0, 40(a3)
	bsr	MapEngineInitPosition_
	move	84(a3), d0
	ble.s	ClearArrived
	moveq	$1, d0
	move	d0, 10(a3)
ClearArrived:		/ 0x2ae02
	moveq	$0, d0
	move	d0, 84(a3)
NextFrame:		/ 0x2ae08
	move	40(a3), d0
	add	$1, d0
	move	d0, 40(a3)
	moveq	$0, d0
	move	d0, 58(a3)
	move	2(a3), d0
	move	d0, 60(a3)
	move	4(a3), d0
	move	d0, 62(a3)
	moveq	$3, d6
	add.l	gVblCount_, d6
	move	10(a3), d0
	bne	WalkAshore
	move	2(a3), d0
	move	d0, 68(a3)
	move	4(a3), d0
	move	d0, 70(a3)
	move	80(a3), d0
	bne.s	SteerLocked
	move	6(a3), -(a7)
	move	$2, -(a7)
	jsr	GetSteeringInput_
	addq	$4, a7
	move	d0, -(a4)
	swap	d0
	asl	$4, d0
	move	d0, -(a4)
	move	146(a3), d0
	bne.s	TurnOddFrames
	move	(a4)+, d0
	asr	$1, d0
	move	d0, -(a4)
TurnOddFrames:		/ 0x2ae74
	move	40(a3), d0
	and	$1, d0
	ble.s	ApplyTurn
	addq	$2, a4
	moveq	$0, d0
	move	d0, -(a4)
ApplyTurn:		/ 0x2ae84
	move	6(a3), d0
	add	(a4)+, d0
	and	$255, d0
	move	d0, 6(a3)
	addq	$2, a4
	bra.s	TargetSpeed
SteerLocked:		/ 0x2ae96
	move	80(a3), d0
	sub	$1, d0
	move	d0, 80(a3)
TargetSpeed:		/ 0x2aea2
	move	6(a3), d0
	add	$8, d0
	move	d0, -(a4)
	move	16(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	lsr	$4, d0
	and	$15, d0
	move	d0, -(a4)
	move	158(a3), d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	12(a3), d0
	asl	$4, d0
	add	(a4)+, d0
/ A5[mainOfs2 + maxShipType * 16 + sector] = gMainTables.speed[maxShipType][sector], sector = ((heading + 8 - windDir) >> 4) & 0xF
	move.b	0(a5,d0), d0
	and	$255, d0
	ext	d0
	move	d0, -(a4)
	moveq	$5, d0
	move	d0, -(a4)
	move	146(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	lsr	$1, d0
	add	(a4)+, d0
	move	d0, -(a4)
	asl	$1, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	18(a3), d0
	move	d0, -(a4)
	move	$700, d0
	cmp	(a4)+, d0
	ble.s	InStormTest
	move	(a4)+, d0
	asl	$1, d0
	move	d0, -(a4)
InStormTest:		/ 0x2af04
	move	18(a3), d0
	move	d0, -(a4)
	move	146(a3), d0
	asl	$5, d0
	asl	$1, d0
	cmp	(a4)+, d0
	ble.s	SpeedToTarget
/ Inside a storm (nearestStormDist < skill * 64): every 32 frames scratch = 6 - a dead store,
/ scratch is set to 0 at 0x2B09E before anything reads it. Every other frame heading += 0x10 towards windDir.
	move	40(a3), d0
	add	$12, d0
	and	$31, d0
	bne.s	StormPull
	moveq	$6, d0
	move	d0, 30(a3)
StormPull:		/ 0x2af2a
	move	40(a3), d0
	and	$1, d0
	bne.s	StormHalveSpd
	move	16(a3), d0
	move	d0, -(a4)
	move	6(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	sne	d0
	ble.s	StormTurnDir
	neg.b	d0
StormTurnDir:		/ 0x2af4a
	ext	d0
	asl	$4, d0
	move	d0, -(a4)
	move	6(a3), d0
	add	(a4)+, d0
	move	d0, 6(a3)
	move	6(a3), -(a7)
	jsr	SetCursorFromHeading_
	addq	$2, a7
StormHalveSpd:		/ 0x2af66
	move	(a4)+, d0
	asr	$1, d0
	move	d0, -(a4)
SpeedToTarget:		/ 0x2af6c
	move	38(a3), d0
	sub	d0, (a4)
	tst	(a4)+
	sne	d0
	ble.s	SpeedStep
	neg.b	d0
SpeedStep:		/ 0x2af7a
	ext	d0
	asl	$1, d0
	move	d0, -(a4)
	move	38(a3), d0
	add	(a4)+, d0
	move	d0, 38(a3)
	move	2(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	asr	$1, d0
	move	d0, -(a4)
	move	6(a3), d0
	and	$240, d0
	move	(a4)+, d1
	jsr	SinMul_
	add	(a4)+, d0
	move	d0, 2(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	38(a3), d0
	asr	$1, d0
	move	d0, -(a4)
	move	6(a3), d0
	and	$240, d0
	move	(a4)+, d1
	jsr	CosMulReg_
	sub	d0, (a4)
	move	(a4)+, 4(a3)
	bra.s	ClampFinePos
WalkAshore:		/ 0x2afd4
	move	$3, -(a7)
	jsr	GetSteeringInput_
	addq	$2, a7
	move	d0, -(a4)
	swap	d0
	move	d0, -(a4)
	move	d0, 96(a3)
	move	(a4)+, d0
	asl	$1, d0
	move	d0, -(a4)
	move	2(a3), d0
	add	(a4)+, d0
	move	d0, 2(a3)
	move	(a4), d0
	move	d0, 98(a3)
	move	(a4)+, d0
	asl	$1, d0
	move	d0, -(a4)
	move	4(a3), d0
	add	(a4)+, d0
	move	d0, 4(a3)
	move	40(a3), d0
	asr	$1, d0
	and	$1, d0
	add	$46, d0
	move	d0, -(a4)
	move	132(a3), d0
	add	$6, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + 6] = gSpriteFrame[6] = 0x2E / 0x2F (blinks with frames)
	move.b	d1, 0(a5,d0)
ClampFinePos:		/ 0x2b02e
	move	2(a3), d0
	and	$1, d0
	move	d0, -(a4)
	move	2(a3), d0
	lsr	$1, d0
	cmp	$0x4F2C, d0
	ble.s	ClampXLow
	move	$0x4F2C, d0
ClampXLow:		/ 0x2b048
	cmp	$194, d0
	bge.s	StoreFineX
	move	$194, d0
StoreFineX:		/ 0x2b052
	asl	$1, d0
	add	(a4)+, d0
	move	d0, 2(a3)
	move	4(a3), d0
	cmp	$0x6318, d0
	ble.s	ClampYLow
	move	$0x6318, d0
ClampYLow:		/ 0x2b068
	cmp	$210, d0
	bge.s	StoreFineY
	move	$210, d0
StoreFineY:		/ 0x2b072
	move	d0, 4(a3)
	move	6(a3), d0
	lsr	$4, d0
	and	$15, d0
	cmpi	$2, 12(a3)
	ble.s	SetShipFrame
	add	$48, d0
SetShipFrame:		/ 0x2b08c
	move	d0, -(a4)
	move	132(a3), d0
	add	$4, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + 4] = gSpriteFrame[4] (party sprite, +0x30 when maxShipType > 2)
	move.b	d1, 0(a5,d0)
	moveq	$0, d0
	move	d0, 30(a3)
	move	2(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$270, d0
	ble.s	EdgeXLow
	moveq	$0, d0
EdgeXLow:		/ 0x2b0ba
	cmp	$48, d0
	bge.s	EdgeXTest
	moveq	$0, d0
EdgeXTest:		/ 0x2b0c2
	tst	d0
	bne.s	EdgeYCheck
	moveq	$1, d0
	move	d0, 30(a3)
EdgeYCheck:		/ 0x2b0cc
	move	4(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$173, d0
	ble.s	EdgeYLow
	moveq	$0, d0
EdgeYLow:		/ 0x2b0e4
	cmp	$26, d0
	bge.s	EdgeYTest
	moveq	$0, d0
EdgeYTest:		/ 0x2b0ec
	tst	d0
	bne.s	ScrollTest
	moveq	$1, d0
	move	d0, 30(a3)
ScrollTest:		/ 0x2b0f6
	move	30(a3), d0
	ble	PlaceSprites
	move	2(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	$160, d0
	sub	d0, (a4)
	move	6(a3), d0
	ext	d0
	move	d0, -(a4)
	bpl.s	VXAbsHeading
	neg	d0
VXAbsHeading:		/ 0x2b118
	cmp	$96, d0
	ble.s	VXHeadLow
	moveq	$0, d0
VXHeadLow:		/ 0x2b120
	cmp	$32, d0
	bge.s	VXHeadTest
	moveq	$0, d0
VXHeadTest:		/ 0x2b128
	tst	d0
	ble.s	VXNoLead
	tst	(a4)+
	sne	d0
	ble.s	VXLeadSign
	neg.b	d0
VXLeadSign:		/ 0x2b134
	ext	d0
	move	d0, -(a4)
	moveq	$48, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, -(a4)
	bra.s	VXClamp
VXNoLead:		/ 0x2b142
	addq	$2, a4
VXClamp:		/ 0x2b144
	move	(a4)+, d0
	asr	$5, d0
	cmp	$150, d0
	ble.s	VXClampLow
	move	$150, d0
VXClampLow:		/ 0x2b152
	tst	d0
	bge.s	VXStore
	moveq	$0, d0
VXStore:		/ 0x2b158
	asl	$5, d0
	move	d0, -(a4)
	move	d0, 48(a3)
	move	(a4)+, d0
	asl	$1, d0
	move	d0, -(a4)
	move	138(a3), d0
/ A5[resultOfs] word = gEngineResult+0 = viewX * 2 (map view h, gEngineResult+0..3 used as a Point here)
	move	(a4)+, 0(a5,d0)
	move	4(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	moveq	$96, d0
	sub	d0, (a4)
	move	6(a3), d0
	add	$-64, d0
	ext	d0
	move	d0, -(a4)
	bpl.s	VYAbsHeading
	neg	d0
VYAbsHeading:		/ 0x2b18a
	cmp	$96, d0
	ble.s	VYHeadLow
	moveq	$0, d0
VYHeadLow:		/ 0x2b192
	cmp	$32, d0
	bge.s	VYHeadTest
	moveq	$0, d0
VYHeadTest:		/ 0x2b19a
	tst	d0
	ble.s	VYNoLead
	tst	(a4)+
	sne	d0
	ble.s	VYLeadSign
	neg.b	d0
VYLeadSign:		/ 0x2b1a6
	ext	d0
	move	d0, -(a4)
	moveq	$32, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, -(a4)
	bra.s	VYClamp
VYNoLead:		/ 0x2b1b4
	addq	$2, a4
VYClamp:		/ 0x2b1b6
	move	(a4)+, d0
	asr	$4, d0
	cmp	$188, d0
	ble.s	VYClampLow
	move	$188, d0
VYClampLow:		/ 0x2b1c4
	tst	d0
	bge.s	VYStore
	moveq	$0, d0
VYStore:		/ 0x2b1ca
	asl	$4, d0
	move	d0, -(a4)
	move	d0, 50(a3)
	move	(a4)+, d0
	asl	$1, d0
	move	d0, -(a4)
	move	138(a3), d0
	add	$2, d0
/ A5[resultOfs + 2] word = gEngineResult+2 = viewY * 2 (map view v)
	move	(a4)+, 0(a5,d0)
	jsr	EraseSprites_
	move	138(a3), d0
/ A5[resultOfs] long = gEngineResult+0..3 (Point view h, v) -> BuildMapView
	move.l	0(a5,d0), -(a7)
	jsr	BuildMapView_
	addq	$4, a7
	move	$-1, -(a7)
	jsr	DrawScreenTiles_
	addq	$2, a7
	jsr	CopyScreenToOffscreen_
	move	$24, -(a7)
	jsr	InitSeaSparkles_
	addq	$2, a7
PlaceSprites:		/ 0x2b218
	move	10(a3), d0
	ble.s	PlaceShipOnly
	move	68(a3), d0
	move	d0, -(a4)
	move	70(a3), d0
	move	d0, -(a4)
	bsr	MapToScreenCoords_
	move	(a4)+, gSpriteX_+8
	move	(a4)+, gSpriteY_+8
	move	2(a3), d0
	move	d0, -(a4)
	move	4(a3), d0
	move	d0, -(a4)
	bsr	MapToScreenCoords_
	move	(a4)+, gSpriteX_+12
	move	(a4)+, gSpriteY_+12
	move.b	$16, gSpriteAttr_+6
	move.b	$64, gSpriteAttr_+4
	bra.s	ReadTerrain
PlaceShipOnly:		/ 0x2b268
	move	2(a3), d0
	move	d0, -(a4)
	move	4(a3), d0
	move	d0, -(a4)
	bsr	MapToScreenCoords_
	move	(a4)+, gSpriteX_+8
	move	(a4)+, gSpriteY_+8
	moveq	$0, d0
	move	d0, gSpriteY_+12
	ori.b	$112, gSpriteAttr_+4
ReadTerrain:		/ 0x2b294
	move	2(a3), d0
	lsr	$8, d0
	move	d0, 26(a3)
	move	4(a3), d0
	lsr	$7, d0
	move	d0, 28(a3)
	move	28(a3), -(a7)
	move	26(a3), -(a7)
	jsr	GetTerrain_
	addq	$4, a7
	move	d0, 30(a3)
	bsr	MapFindPartyAtPosition_
	move	30(a3), d0
	bne.s	OffTownTile
	move	14(a3), d0
	ble.s	OnStartTown
	moveq	$4, d0
	move	d0, 58(a3)
	moveq	$0, d0
	move	d0, 14(a3)
	move	10(a3), d0
	bne.s	ArriveTown
	moveq	$1, d0
	move	d0, 84(a3)
	move	60(a3), d0
	move	d0, 68(a3)
	move	62(a3), d0
	move	d0, 70(a3)
ArriveTown:		/ 0x2b2f4
	bsr	MapEngineNearestTown_
	bra	ReturnEvent
OnStartTown:		/ 0x2b2fc
	bra.s	LandSeaCheck
OffTownTile:		/ 0x2b2fe
	moveq	$1, d0
	move	d0, 14(a3)
LandSeaCheck:		/ 0x2b304
	move	30(a3), d0
	and	$1, d0
	eori	$1, d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	10(a3), d0
	cmp	(a4)+, d0
	beq	SetOnLand
	move	40(a3), d0
	or	$31, d0
	move	d0, 40(a3)
	move	10(a3), d0
	bne.s	WalkToSea
	moveq	$60, d0
	move	d0, -(a4)
	move	132(a3), d0
	add	$6, d0
	move	(a4)+, d1
/ A5[spriteFrameOfs + 6] = gSpriteFrame[6] = 0x3C
	move.b	d1, 0(a5,d0)
	move	$160, 120(a3)
	move	$100, 122(a3)
	pea	120(a3)
	jsr	GlobalToLocal_
	addq	$4, a7
	pea	120(a3)
	jsr	SetMousePosition_
	addq	$4, a7
	clr.b	gSteerDir_
	bra	SetOnLand
WalkToSea:		/ 0x2b370
	move	2(a3), d0
	move	d0, -(a4)
	move	68(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	WalkAbsDy
	neg	d0
WalkAbsDy:		/ 0x2b382
	move	d0, -(a4)
	move	4(a3), d0
	move	d0, -(a4)
	move	70(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	WalkDist
	neg	d0
WalkDist:		/ 0x2b396
	add	(a4)+, d0
	move	d0, -(a4)
	move	$130, d0
	cmp	(a4)+, d0
	ble.s	WalkBlocked
	move	98(a3), d0
	move	d0, -(a4)
	move	96(a3), d0
	move	d0, d1
	move	(a4), d0
	move	d1, (a4)
	asl	$6, d0
	add	$64, d0
	move	d0, d1
	move	(a4), d0
	move	d1, (a4)
	tst	d0
	bge.s	BoardHeading
	neg	(a4)
BoardHeading:		/ 0x2b3c4
	move	(a4)+, 6(a3)
	move	6(a3), -(a7)
	jsr	SetCursorFromHeading_
	addq	$2, a7
	moveq	$0, d0
	move	d0, 38(a3)
	moveq	$6, d0
	move	d0, 80(a3)
	bra.s	SetOnLand
WalkBlocked:		/ 0x2b3e2
	move	60(a3), d0
	move	d0, 2(a3)
	move	62(a3), d0
	move	d0, 4(a3)
	move	(a4)+, d0
	or	$1, d0
	move	d0, -(a4)
SetOnLand:		/ 0x2b3fa
	move	(a4)+, 10(a3)
	move	10(a3), d0
	bne.s	WindDrift
	move	$256, d0
	jsr	RandomMod_
	move	d0, -(a4)
	move	30(a3), d0
	asl	$3, d0
	or	$7, d0
	and	(a4)+, d0
	bne.s	ScratchDone
	moveq	$5, d0
	move	d0, -(a4)
	move	30(a3), d0
	lsr	$1, d0
	sub	d0, (a4)
	move	(a4)+, 30(a3)
ScratchDone:		/ 0x2b42e
	nop
WindDrift:		/ 0x2b430
	move	40(a3), d0
	and	$127, d0
	bne.s	TownCheck
	move	16(a3), d0
	move	d0, -(a4)
	moveq	$7, d0
	jsr	RandomMod_
	add	$9, d0
	move	d0, -(a4)
	move	16(a3), d0
	lsr	$4, d0
	sub	d0, (a4)
	addi	$1, (a4)
	move	(a4)+, d0
	asr	$1, d0
	asl	$4, d0
	add	(a4)+, d0
	and	$255, d0
	move	d0, 16(a3)
TownCheck:		/ 0x2b46a
	move	40(a3), d0
	add	$4, d0
	and	$127, d0
	bne	EatFood
	move	46(a3), d0
	move	d0, -(a4)
	bsr	MapEngineNearestTown_
	move	46(a3), d0
	cmp	(a4)+, d0
	beq.s	SailHoChance
	moveq	$0, d0
	move	d0, 8(a3)
SailHoChance:		/ 0x2b492
	move	10(a3), d0
	bne	EatFood
	move	46(a3), d0
/ A5[cityOfs + 1] = gCities[n].x (nearest town, cityOfs = &gCities[n] - A5)
	move.b	1(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	26(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	TownAbsDy
	neg	d0
TownAbsDy:		/ 0x2b4b4
	move	d0, -(a4)
	move	46(a3), d0
/ A5[cityOfs + 2] = gCities[n].y (nearest town)
	move.b	2(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	28(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	TownDist
	neg	d0
TownDist:		/ 0x2b4d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	d0, 52(a3)
	move	8(a3), d0
	lsr	$2, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	52(a3), d0
	move	d0, -(a4)
	moveq	$8, d0
	cmp	(a4)+, d0
	ble.s	SailHoRoll
	move	8(a3), d0
	add	$8, d0
	move	d0, -(a4)
	move	52(a3), d0
	sub	d0, (a4)
	move	(a4)+, 8(a3)
SailHoRoll:		/ 0x2b502
	moveq	$4, d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	SailHoRandom
	neg	d0
SailHoRandom:		/ 0x2b50c
	jsr	RandomMod_
	tst	d0
	bne.s	CrewCheck
	moveq	$1, d0
	move	d0, 58(a3)
CrewCheck:		/ 0x2b51c
	move	148(a3), d0
	add	$3, d0
/ A5[partyOfs + 3] = gParty.crew (word) (partyOfs = gParty - 1)
	move	0(a5,d0), d0
	move	d0, -(a4)
	move	148(a3), d0
/ A5[partyOfs + 0xF] = gParty.shipCount (partyOfs = gParty - 1)
	move.b	15(a5,d0), d0
	and	$255, d0
	asl	$3, d0
	cmp	(a4)+, d0
	ble.s	EatFood
	moveq	$5, d0
	move	d0, 58(a3)
EatFood:		/ 0x2b542
	move	40(a3), d0
	add	$2, d0
	and	$63, d0
	bne	ReefCheck
	move	$3, d7
	blt	ReefCheck
EatPartyLoop:		/ 0x2b55a
	move	d7, d0
	mulu	$28, d0
	add	148(a3), d0
/ A0 = A5 + partyOfs + i * 0x1C = (party i) - 1: i 0 = gParty, 1..3 = gOtherParties[i - 1], (0xF,A0) shipCount, (3,A0) crew, (9,A0):(0xD,A0) = foodTons:foodFrac
	lea	0(a5,d0), a0
	tst.b	15(a0)
	beq.s	EatNextParty
	tst	3(a0)
	beq.s	EatNextParty
	move.b	9(a0), d0
	lsl	$8, d0
	move.b	13(a0), d0
	sub	3(a0), d0
	bcc.s	StoreFood
	clr	d0
StoreFood:		/ 0x2b586
	moveq	$0, d1
	move	d0, d1
	move.b	d0, 13(a0)
	lsr	$8, d0
	move.b	d0, 9(a0)
	move	3(a0), d0
	divu	d0, d1
	tst	d7
	bne.s	OtherStarved
	move	d1, 22(a3)
	cmpi	$20, d1
	bhi.s	FoodWarnDone
	and	$3, d1
	bne.s	FoodWarnDone
	move	$2, 58(a3)
FoodWarnDone:		/ 0x2b5b4
	bra.s	EatNextParty
OtherStarved:		/ 0x2b5b6
	tst	d1
	bne.s	EatNextParty
	clr.b	15(a0)
	clr	3(a0)
	moveq	$9, d1
	sub	d7, d1
	sub	d7, d1
	add	d1, d1
	lea	gSpriteX_, a1
	clr	0(a1,d1)
EatNextParty:		/ 0x2b5d4
	dbf	d7, EatPartyLoop
ReefCheck:		/ 0x2b5d8
	move	10(a3), d0
	bne	StormUpdate
	move	40(a3), d0
	add	$1, d0
	and	$15, d0
	bne	StormUpdate
	move	2(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$360, d0
	ble.s	ReefColLow
	moveq	$0, d0
ReefColLow:		/ 0x2b608
	tst	d0
	bge.s	ReefCol
	moveq	$0, d0
ReefCol:		/ 0x2b60e
	lsr	$3, d0
	move	d0, -(a4)
	move	4(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$255, d0
	ble.s	ReefRowLow
	moveq	$0, d0
ReefRowLow:		/ 0x2b62a
	tst	d0
	bge.s	ReefRow
	moveq	$0, d0
ReefRow:		/ 0x2b630
	lsr	$3, d0
	move	d0, -(a4)
	moveq	$40, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	82(a3), d0
	add	(a4)+, d0
/ A5[tileMapOfs + row * 40 + col] = gScreenTiles[row][col]
	move.b	0(a5,d0), d0
	and	$255, d0
	and	$254, d0
	move	d0, -(a4)
	moveq	$94, d0
	cmp	(a4)+, d0
	bne.s	StormUpdate
	move	12(a3), d0
	move	d0, -(a4)
	moveq	$1, d0
	cmp	(a4)+, d0
	bge.s	StormUpdate
	moveq	$3, d0
	move	d0, 58(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	148(a3), d0
/ A5[partyOfs + 0xF] = gParty.shipCount (partyOfs = gParty - 1)
	move.b	15(a5,d0), d0
	and	$255, d0
	sub	$1, d0
	move	d0, -(a7)
	move	(a4)+, d7
	bra.s	ReefShipTest
ReefShipLoop:		/ 0x2b682
	move	148(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
/ A5[partyOfs + i + 0x14] = gParty.ships[i] (partyOfs = gParty - 1)
	move.b	20(a5,d0), d0
	and	$255, d0
	and	$7, d0
	move	d0, -(a4)
	moveq	$1, d0
	cmp	(a4)+, d0
	bge.s	ReefNextShip
	move	d7, d0
	move	d0, -(a4)
	move	134(a3), d0
	move	(a4)+, d1
/ A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = i: the last ship with type (ships[i] & 7) > 1 (VOYAGE_REEF)
	move.b	d1, 0(a5,d0)
ReefNextShip:		/ 0x2b6ae
	add	$1, d7
ReefShipTest:		/ 0x2b6b2
	cmp	(a7), d7
	ble.s	ReefShipLoop
	addq	$2, a7
StormUpdate:		/ 0x2b6b8
	move	$0x270F, d0
	move	d0, 18(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	24(a3), d0
	move	d0, -(a7)
	move	(a4)+, d7
	bra	StormLoopTest
StormLoop:		/ 0x2b6d0
	move	134(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	$1, d0
	asl	$3, d0
	move	d0, -(a4)
	asl	$1, d0
	add	(a4)+, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	d0, 42(a3)
	move	(a4)+, d0
/ A0 = A5 + stormRecOfs, stormRecOfs = moveHistoryOfs + (i + 1) * 0x18: storm record i in the gMoveHistory_gLandUnits buffer (read into block->stormX..)
	movea.l	a5, a0
	adda	d0, a0
	lea	104(a3), a1
	moveq	$5, d0
StormLoadLoop:		/ 0x2b6f8
	move.l	(a0)+, (a1)+
	dbf	d0, StormLoadLoop
	moveq	$6, d0
	move	d0, -(a4)
	move	d7, d0
	asl	$2, d0
	add	(a4)+, d0
	asl	$1, d0
	move	d0, 30(a3)
	move	104(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
	move	d0, -(a4)
	move	16(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	asr	$1, d0
	add	(a4)+, d0
	move	d0, 104(a3)
	move	106(a3), d0
	move	d0, -(a4)
	move	30(a3), d0
	move	d0, -(a4)
	move	16(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	asr	$1, d0
	sub	d0, (a4)
	move	(a4)+, 106(a3)
	moveq	$0, d0
	move	d0, 30(a3)
	move	106(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	addi	$34, (a4)
	move	(a4), d0
	cmp	$255, d0
	ble.s	StormYLow
	moveq	$0, d0
StormYLow:		/ 0x2b770
	tst	d0
	bge.s	StormYTest
	moveq	$0, d0
StormYTest:		/ 0x2b776
	tst	d0
	bne.s	StormSetY
	moveq	$1, d0
	move	d0, 30(a3)
StormSetY:		/ 0x2b780
	move	(a4)+, d0
	move	d7, d1
	add	d1, d1
	lea	gSpriteY_, a0
	move	d0, 0(a0,d1)
	move	104(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	addi	$8, (a4)
	move	(a4), d0
	cmp	$350, d0
	ble.s	StormXLow
	moveq	$0, d0
StormXLow:		/ 0x2b7ac
	tst	d0
	bge.s	StormXTest
	moveq	$0, d0
StormXTest:		/ 0x2b7b2
	tst	d0
	bne.s	StormSetX
	moveq	$1, d0
	move	d0, 30(a3)
	moveq	$0, d0
	move	d7, d1
	add	d1, d1
	lea	gSpriteY_, a0
	move	d0, 0(a0,d1)
	addq	$2, a4
	move	$336, d0
	move	d0, -(a4)
StormSetX:		/ 0x2b7d4
	move	(a4)+, d0
	move	d7, d1
	add	d1, d1
	lea	gSpriteX_, a0
	move	d0, 0(a0,d1)
	move	2(a3), d0
	move	d0, -(a4)
	move	104(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	StormAbsDy
	neg	d0
StormAbsDy:		/ 0x2b7f6
	move	d0, 32(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	106(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	StormDist
	neg	d0
StormDist:		/ 0x2b80c
	move	d0, 34(a3)
	move	32(a3), d0
	move	d0, -(a4)
	move	34(a3), d0
	move	d0, -(a4)
	move	32(a3), d0
	move	d0, -(a4)
	move	34(a3), d0
	cmp	(a4)+, d0
	ble.s	StormDistSum
	move	2(a4), d0
	move	(a4)+, (a4)
	move	d0, -(a4)
StormDistSum:		/ 0x2b832
	move	(a4)+, d0
	lsr	$1, d0
	add	(a4)+, d0
	move	d0, 56(a3)
	move	30(a3), d0
	ble	StormNearest
	move	$336, d0
	move	d7, d1
	add	d1, d1
	lea	gSpriteX_, a0
	move	d0, 0(a0,d1)
	moveq	$0, d0
	move	d7, d1
	add	d1, d1
	lea	gSpriteY_, a0
	move	d0, 0(a0,d1)
	move	16(a3), d0
	move	d0, -(a4)
	moveq	$64, d0
	jsr	RandomMod_
	sub	d0, (a4)
	addi	$32, (a4)
	move	(a4)+, 20(a3)
	move	$230, d0
	move	d0, -(a4)
	move	20(a3), d0
	move	(a4)+, d1
	jsr	SinMul_
	add	$168, d0
	cmp	$348, d0
	ble.s	RespawnXLow
	move	$348, d0
RespawnXLow:		/ 0x2b89e
	cmp	$2, d0
	bge.s	RespawnX
	moveq	$2, d0
RespawnX:		/ 0x2b8a6
	move	d0, -(a4)
	move	$168, d0
	sub	d0, (a4)
	move	48(a3), d0
	add	$160, d0
	move	d0, d1
	move	(a4), d0
	move	d1, (a4)
	sub	d0, (a4)
	move	(a4)+, d0
	asl	$3, d0
	move	d0, 104(a3)
	move	$160, d0
	move	d0, -(a4)
	move	20(a3), d0
	move	(a4)+, d1
	jsr	CosMulReg_
	add	$134, d0
	cmp	$253, d0
	ble.s	RespawnYLow
	move	$253, d0
RespawnYLow:		/ 0x2b8e6
	cmp	$2, d0
	bge.s	RespawnY
	moveq	$2, d0
RespawnY:		/ 0x2b8ee
	move	d0, -(a4)
	move	$134, d0
	sub	d0, (a4)
	move	50(a3), d0
	add	$100, d0
	add	(a4)+, d0
	asl	$3, d0
	move	d0, 106(a3)
StormNearest:		/ 0x2b906
	move	56(a3), d0
	move	d0, -(a4)
	move	18(a3), d0
	cmp	(a4)+, d0
	ble.s	StormSave
	move	56(a3), d0
	move	d0, 18(a3)
StormSave:		/ 0x2b91c
	move	42(a3), d0
/ A0 = A5 + stormRecOfs: storm record in the gMoveHistory_gLandUnits buffer (written back from block->stormX..)
	movea.l	a5, a0
	adda	d0, a0
	lea	104(a3), a1
	moveq	$5, d0
StormSaveLoop:		/ 0x2b92a
	move.l	(a1)+, (a0)+
	dbf	d0, StormSaveLoop
	add	$1, d7
StormLoopTest:		/ 0x2b934
	cmp	(a7), d7
	ble	StormLoop
	addq	$2, a7
	move	18(a3), d0
	lsr	$2, d0
	cmp	$252, d0
	ble.s	SeaNoise
	move	$252, d0
SeaNoise:		/ 0x2b94c
	tst	10(a3)
	bne.s	NoiseAshore
	move	90(a3), d1
	cmp	d1, d0
	bge.s	NoiseQuieter
	sub	$6, d1
	cmp	d1, d0
	bge.s	NoiseClamp
	move	d1, d0
	bra.s	NoiseClamp
NoiseQuieter:		/ 0x2b966
	add	$6, d1
	cmp	d1, d0
	ble.s	NoiseClamp
	move	d1, d0
	bra.s	NoiseClamp
NoiseAshore:		/ 0x2b972
	move	90(a3), d1
	cmp	$248, d1
	bge.s	NoiseQuiet
	addq	$4, d1
	bra.s	NoiseAshoreMin
NoiseQuiet:		/ 0x2b980
	move	$248, d1
NoiseAshoreMin:		/ 0x2b984
	cmp	d1, d0
	bge.s	NoiseClamp
	move	d1, d0
NoiseClamp:		/ 0x2b98a
	cmp	$252, d0
	ble.s	NoiseClampLow
	move	$252, d0
NoiseClampLow:		/ 0x2b994
	tst	d0
	bge.s	NoiseStore
	clr	d0
NoiseStore:		/ 0x2b99a
	move	d0, 90(a3)
	move	d0, -(a7)
	jsr	PlayNoiseBurst_
	addq	$2, a7
	move	26(a3), d0
	move	d0, -(a4)
	move	148(a3), d0
	add	$1, d0
	move	(a4)+, d1
/ A5[partyOfs + 1] = gParty.x = mapX (partyOfs = gParty - 1)
	move.b	d1, 0(a5,d0)
	move	28(a3), d0
	move	d0, -(a4)
	move	148(a3), d0
	add	$2, d0
	move	(a4)+, d1
/ A5[partyOfs + 2] = gParty.y = mapY (partyOfs = gParty - 1)
	move.b	d1, 0(a5,d0)
	move	48(a3), d0
	or	50(a3), d0
	beq.s	CheckExit
	tst	10(a3)
	ble.s	ShipSpriteAttr
	ori.b	$16, gSpriteAttr_+6
	bra.s	DrawParties
ShipSpriteAttr:		/ 0x2b9ea
	ori.b	$48, gSpriteAttr_+4
DrawParties:		/ 0x2b9f2
	bsr	MapPlaceOtherParties_
	jsr	AnimateSprites_
CheckExit:		/ 0x2b9fc
	moveq	$0, d0
	jsr	IsFireButton_
	bne.s	ReturnEvent
	move	58(a3), d0
	bne.s	ReturnEvent
WaitVbl:		/ 0x2ba0c
	cmp.l	gVblCount_, d6
	bhi.s	WaitVbl
	bra	FrameLoop
ReturnEvent:		/ 0x2ba18
	move	58(a3), d0
	move	d0, -(a4)
	move	138(a3), d0
	move	(a4)+, d1
/ A5[resultOfs] = gEngineResult = eventCode
	move.b	d1, 0(a5,d0)
	bra	MapVoyageEngineExit_

/ ----------------------------------------------------------------------
/ void MapEngineInitPosition(VoyageState *block,ushort *exprSp,byte *a5Base)
/
/ bsr helper of MapVoyageEngine: block in A3, soft stack in A4 (exprSp), engine base in A5
/ (a5Base), none on the stack.
/ Named: map-sailing start: sets fine position from gParty x/y, cursor heading, clears other-party
/ sprites
	.globl	MapEngineInitPosition_
MapEngineInitPosition_:
	move	36(a3), d0
	bne.s	InitCommon
	move	148(a3), d0
	move.b	1(a5,d0), d0
	and	$255, d0
	asl	$8, d0
	add	$128, d0
	move	d0, 2(a3)
	move	148(a3), d0
	move.b	2(a5,d0), d0
	and	$255, d0
	asl	$7, d0
	add	$64, d0
	move	d0, 4(a3)
	moveq	$64, d0
	move	d0, 6(a3)
	move	d0, -(a7)
	jsr	SetCursorFromHeading_
	addq	$2, a7
	move	$192, d0
	move	d0, 16(a3)
InitCommon:		/ 0x2ba76
	move	40(a3), d0
	and	$63, d0
	move	d0, 40(a3)
	moveq	$0, d0
	move	d0, 12(a3)
	moveq	$1, d0
	move	d0, -(a4)
	move	148(a3), d0
	move.b	15(a5,d0), d0
	and	$255, d0
	move	d0, -(a7)
	move	(a4)+, d7
	bra.s	MaxTypeTest
MaxTypeLoop:		/ 0x2ba9e
	move	148(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move.b	19(a5,d0), d0
	and	$255, d0
	and	$7, d0
	move	d0, -(a4)
	move	d0, 30(a3)
	move	12(a3), d0
	cmp	(a4)+, d0
	bge.s	MaxTypeNext
	move	30(a3), d0
	move	d0, 12(a3)
MaxTypeNext:		/ 0x2baca
	add	$1, d7
MaxTypeTest:		/ 0x2bace
	cmp	(a7), d7
	ble.s	MaxTypeLoop
	addq	$2, a7
	moveq	$0, d7
	bra.s	InitFrameTest
InitFrameLoop:		/ 0x2bad8
	moveq	$37, d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move	d0, -(a4)
	move	132(a3), d0
	move	d0, -(a4)
	move	d7, d0
	add	(a4)+, d0
	move	(a4)+, d1
	move.b	d1, 0(a5,d0)
	add	$1, d7
InitFrameTest:		/ 0x2baf6
	cmp	$3, d7
	ble.s	InitFrameLoop
	moveq	$2, d0
	move	d0, 36(a3)
	move	$999, d0
	move	d0, 18(a3)
	lea	gSpriteX_, a0
	clr.l	(a0)+
	clr.l	(a0)+
	lea	gSpriteY_, a0
	clr.l	(a0)+
	clr.l	(a0)+
	rts

/ ----------------------------------------------------------------------
/ void MapEngineNearestTown(VoyageState *block)
/
/ bsr helper of MapVoyageEngine: block in A3 (not on the stack).
/ Named: NearestTown of the current fine position, stores the city pointer in +0x2e
	.globl	MapEngineNearestTown_
MapEngineNearestTown_:
	move	44(a3), -(a7)
	move	28(a3), -(a7)
	move	26(a3), -(a7)
	jsr	NearestTown_
	addq	$6, a7
	mulu	$28, d0
	add	144(a3), d0
	move	d0, 46(a3)
	rts

/ ----------------------------------------------------------------------
/ void MapToScreenCoords(VoyageState *block,ushort *exprSp)
/
/ bsr helper of MapVoyageEngine: block in A3, soft stack in A4 (exprSp), neither on the stack.
/ Named: converts map fine coordinates into screen coordinates relative to the view, clamped
	.globl	MapToScreenCoords_
MapToScreenCoords_:
	move	(a4)+, d0
	lsr	$3, d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	addi	$44, (a4)
	move	(a4)+, d0
	cmp	$255, d0
	ble.s	ScrYLow
	moveq	$0, d0
ScrYLow:		/ 0x2bb5c
	tst	d0
	bge.s	ScrYStore
	moveq	$0, d0
ScrYStore:		/ 0x2bb62
	move	d0, d1
	move	(a4), d0
	move	d1, (a4)
	lsr	$3, d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	addi	$16, (a4)
	move	(a4)+, d0
	cmp	$360, d0
	ble.s	ScrXLow
	moveq	$0, d0
ScrXLow:		/ 0x2bb80
	tst	d0
	bge.s	ScrXStore
	moveq	$0, d0
ScrXStore:		/ 0x2bb86
	move	d0, -(a4)
	rts

/ ----------------------------------------------------------------------
/ void MapFindPartyAtPosition(VoyageState *block,byte *a5Base)
/
/ bsr helper of MapVoyageEngine: block in A3, engine base in A5 (a5Base), neither on the stack.
/ Named: index (1..3) of another party standing on the current map point, else 0
	.globl	MapFindPartyAtPosition_
MapFindPartyAtPosition_:
	clr	78(a3)
	move	148(a3), d0
	lea	0(a5,d0), a0
	move	$1, d2
	bra.s	FindPartyTest
FindPartyLoop:		/ 0x2bb9c
	move	d2, d1
	mulu	$28, d1
	tst.b	15(a0,d1)
	beq.s	FindPartyNext
	moveq	$0, d0
	move.b	1(a0,d1), d0
	cmp	26(a3), d0
	bne.s	FindPartyNext
	move.b	2(a0,d1), d0
	cmp	28(a3), d0
	bne.s	FindPartyNext
	move	d2, 78(a3)
	bra.s	FindPartyDone
FindPartyNext:		/ 0x2bbc4
	add	$1, d2
FindPartyTest:		/ 0x2bbc8
	cmp	$3, d2
	ble.s	FindPartyLoop
FindPartyDone:		/ 0x2bbce
	rts

/ ----------------------------------------------------------------------
/ void MapPlaceOtherParties(VoyageState *block,ushort *exprSp,byte *a5Base)
/
/ bsr helper of MapVoyageEngine: block in A3, soft stack in A4 (exprSp), engine base in A5
/ (a5Base), none on the stack.
/ Named: places sprites for the other land parties (gOtherParties) on the screen
/ The base A5 + engine[+0x94] is &gParty - 1, so base + 28*i + 1 / + 2 / + 0xF are
/ gOtherParties[i-1].x / .y / .shipCount for i = 1..3.
	.globl	MapPlaceOtherParties_
MapPlaceOtherParties_:
	move	$1, d2
	bra.s	PlacePartyTest
PlacePartyLoop:		/ 0x2bbd6
	move	148(a3), d0
	lea	0(a5,d0), a0
	move	d2, d1
	mulu	$28, d1
	tst.b	15(a0,d1)
	beq.s	PlacePartyNext
	move.b	1(a0,d1), d0
	asl	$8, d0
	move	d0, -(a4)
	clr	d0
	move.b	2(a0,d1), d0
	asl	$7, d0
	move	d0, -(a4)
	bsr	MapToScreenCoords_
	moveq	$9, d1
	sub	d2, d1
	sub	d2, d1
	move	132(a3), d0
	add	d1, d0
	move.b	$43, 0(a5,d0)
	add	d1, d1
	lea	gSpriteX_, a0
	move	(a4)+, d0
	move	d0, 0(a0,d1)
	lea	gSpriteY_, a0
	move	(a4)+, d0
	move	d0, 0(a0,d1)
PlacePartyNext:		/ 0x2bc2c
	add	$1, d2
PlacePartyTest:		/ 0x2bc30
	cmp	$3, d2
	ble.s	PlacePartyLoop
	rts

/ ----------------------------------------------------------------------
/ void MapVoyageEngineExit(void)
/
/ Shared exit of MapVoyageEngine: SP = fp - 4 frame, pops d6-d7/a3-a5, returns
/ from the engine (never to the caller).
	.globl	MapVoyageEngineExit_
MapVoyageEngineExit_:
	movea.l	-4(a6), a7
	movem.l	(a7)+, $0x38c0	/ d6-d7/a3-a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void SetCursorFromHeading(short heading)
/
/ gMouseHeading = heading, puts the mouse at (160 + SinMul, 100 + CosMul), a circle of radius 100.
	.globl	SetCursorFromHeading_
SetCursorFromHeading_:
	link	a6, $-4
	move	8(a6), d0
	move.b	d0, gMouseHeading_
	move	$-100, d1
	jsr	CosMulReg_
	add	$100, d0
	move	d0, -2(a6)
	move	8(a6), d0
	move	$100, d1
	jsr	SinMul_
	add	$160, d0
	move	d0, -4(a6)
	pea	-4(a6)
	jsr	GlobalToLocal_
	addq	$4, a7
	pea	-4(a6)
	jsr	SetMousePosition_
	addq	$4, a7
	unlk	a6
	rts

	.bssd
/ gParty: the player's fleet (Party, 28 bytes). The old field labels (gCrew, gGold10, gShips, ...) stay as labels inside it.
	.globl	gParty_
gParty_:
	.blkb	1	/ party block, 28 bytes (saved): x, y, crew.w, cannon, nation, gold/10.w, ...
	.globl	gPartyY_
gPartyY_:
	.blkb	1
	.globl	gCrew_
gCrew_:
	.blkb	2
	.globl	gCannon_
gCannon_:
	.blkb	1
	.globl	gPlayerNation_
gPlayerNation_:
	.blkb	1
	.globl	gGold10_
gGold10_:
	.blkb	2
	.globl	gFoodHi_
gFoodHi_:
	.blkb	1
	.globl	gGoodsTons_
gGoodsTons_:
	.blkb	1
	.globl	gCargo2Tons_
gCargo2Tons_:
	.blkb	2
	.globl	gFoodLo_
gFoodLo_:
	.blkb	1
	.globl	gFleetPoints_
gFleetPoints_:
	.blkb	1
	.globl	gShipCount_
gShipCount_:
	.blkb	2
	.globl	gMorale_
gMorale_:
	.blkb	3
	.globl	gShips_
gShips_:
	.blkb	9
/ gOtherParties: up to 3 land parties split off by DivideParty (Party, shipCount 0 = free slot).
	.globl	gOtherParties_
gOtherParties_:
	.blkb	84	/ 3 more 28-byte party blocks (saved)
