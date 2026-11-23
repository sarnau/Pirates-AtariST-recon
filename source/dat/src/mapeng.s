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
L2add2:
	lea	-4(a6), a4
	move	36(a3), d0
	and	$254, d0
	bne.s	L2ae08
	move	$252, 90(a3)
	move	40(a3), d0
	or	$63, d0
	move	d0, 40(a3)
	bsr	MapEngineInitPosition_
	move	84(a3), d0
	ble.s	L2ae02
	moveq	$1, d0
	move	d0, 10(a3)
L2ae02:
	moveq	$0, d0
	move	d0, 84(a3)
L2ae08:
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
	bne	L2afd4
	move	2(a3), d0
	move	d0, 68(a3)
	move	4(a3), d0
	move	d0, 70(a3)
	move	80(a3), d0
	bne.s	L2ae96
	move	6(a3), -(a7)
	move	$2, -(a7)
	jsr	GetSteeringInput_
	addq	$4, a7
	move	d0, -(a4)
	swap	d0
	asl	$4, d0
	move	d0, -(a4)
	move	146(a3), d0
	bne.s	L2ae74
	move	(a4)+, d0
	asr	$1, d0
	move	d0, -(a4)
L2ae74:
	move	40(a3), d0
	and	$1, d0
	ble.s	L2ae84
	addq	$2, a4
	moveq	$0, d0
	move	d0, -(a4)
L2ae84:
	move	6(a3), d0
	add	(a4)+, d0
	and	$255, d0
	move	d0, 6(a3)
	addq	$2, a4
	bra.s	L2aea2
L2ae96:
	move	80(a3), d0
	sub	$1, d0
	move	d0, 80(a3)
L2aea2:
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
	ble.s	L2af04
	move	(a4)+, d0
	asl	$1, d0
	move	d0, -(a4)
L2af04:
	move	18(a3), d0
	move	d0, -(a4)
	move	146(a3), d0
	asl	$5, d0
	asl	$1, d0
	cmp	(a4)+, d0
	ble.s	L2af6c
/ Inside a storm (nearestStormDist < skill * 64): every 32 frames scratch = 6 - a dead store,
/ scratch is set to 0 at 0x2B09E before anything reads it. Every other frame heading += 0x10 towards windDir.
	move	40(a3), d0
	add	$12, d0
	and	$31, d0
	bne.s	L2af2a
	moveq	$6, d0
	move	d0, 30(a3)
L2af2a:
	move	40(a3), d0
	and	$1, d0
	bne.s	L2af66
	move	16(a3), d0
	move	d0, -(a4)
	move	6(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	ext	d0
	sne	d0
	ble.s	L2af4a
	neg.b	d0
L2af4a:
	ext	d0
	asl	$4, d0
	move	d0, -(a4)
	move	6(a3), d0
	add	(a4)+, d0
	move	d0, 6(a3)
	move	6(a3), -(a7)
	jsr	SetCursorFromHeading_
	addq	$2, a7
L2af66:
	move	(a4)+, d0
	asr	$1, d0
	move	d0, -(a4)
L2af6c:
	move	38(a3), d0
	sub	d0, (a4)
	tst	(a4)+
	sne	d0
	ble.s	L2af7a
	neg.b	d0
L2af7a:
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
	bra.s	L2b02e
L2afd4:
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
L2b02e:
	move	2(a3), d0
	and	$1, d0
	move	d0, -(a4)
	move	2(a3), d0
	lsr	$1, d0
	cmp	$0x4F2C, d0
	ble.s	L2b048
	move	$0x4F2C, d0
L2b048:
	cmp	$194, d0
	bge.s	L2b052
	move	$194, d0
L2b052:
	asl	$1, d0
	add	(a4)+, d0
	move	d0, 2(a3)
	move	4(a3), d0
	cmp	$0x6318, d0
	ble.s	L2b068
	move	$0x6318, d0
L2b068:
	cmp	$210, d0
	bge.s	L2b072
	move	$210, d0
L2b072:
	move	d0, 4(a3)
	move	6(a3), d0
	lsr	$4, d0
	and	$15, d0
	cmpi	$2, 12(a3)
	ble.s	L2b08c
	add	$48, d0
L2b08c:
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
	ble.s	L2b0ba
	moveq	$0, d0
L2b0ba:
	cmp	$48, d0
	bge.s	L2b0c2
	moveq	$0, d0
L2b0c2:
	tst	d0
	bne.s	L2b0cc
	moveq	$1, d0
	move	d0, 30(a3)
L2b0cc:
	move	4(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$173, d0
	ble.s	L2b0e4
	moveq	$0, d0
L2b0e4:
	cmp	$26, d0
	bge.s	L2b0ec
	moveq	$0, d0
L2b0ec:
	tst	d0
	bne.s	L2b0f6
	moveq	$1, d0
	move	d0, 30(a3)
L2b0f6:
	move	30(a3), d0
	ble	L2b218
	move	2(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	$160, d0
	sub	d0, (a4)
	move	6(a3), d0
	ext	d0
	move	d0, -(a4)
	bpl.s	L2b118
	neg	d0
L2b118:
	cmp	$96, d0
	ble.s	L2b120
	moveq	$0, d0
L2b120:
	cmp	$32, d0
	bge.s	L2b128
	moveq	$0, d0
L2b128:
	tst	d0
	ble.s	L2b142
	tst	(a4)+
	sne	d0
	ble.s	L2b134
	neg.b	d0
L2b134:
	ext	d0
	move	d0, -(a4)
	moveq	$48, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, -(a4)
	bra.s	L2b144
L2b142:
	addq	$2, a4
L2b144:
	move	(a4)+, d0
	asr	$5, d0
	cmp	$150, d0
	ble.s	L2b152
	move	$150, d0
L2b152:
	tst	d0
	bge.s	L2b158
	moveq	$0, d0
L2b158:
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
	bpl.s	L2b18a
	neg	d0
L2b18a:
	cmp	$96, d0
	ble.s	L2b192
	moveq	$0, d0
L2b192:
	cmp	$32, d0
	bge.s	L2b19a
	moveq	$0, d0
L2b19a:
	tst	d0
	ble.s	L2b1b4
	tst	(a4)+
	sne	d0
	ble.s	L2b1a6
	neg.b	d0
L2b1a6:
	ext	d0
	move	d0, -(a4)
	moveq	$32, d0
	muls	(a4)+, d0
	add	(a4)+, d0
	move	d0, -(a4)
	bra.s	L2b1b6
L2b1b4:
	addq	$2, a4
L2b1b6:
	move	(a4)+, d0
	asr	$4, d0
	cmp	$188, d0
	ble.s	L2b1c4
	move	$188, d0
L2b1c4:
	tst	d0
	bge.s	L2b1ca
	moveq	$0, d0
L2b1ca:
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
L2b218:
	move	10(a3), d0
	ble.s	L2b268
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
	bra.s	L2b294
L2b268:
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
L2b294:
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
	bne.s	L2b2fe
	move	14(a3), d0
	ble.s	L2b2fc
	moveq	$4, d0
	move	d0, 58(a3)
	moveq	$0, d0
	move	d0, 14(a3)
	move	10(a3), d0
	bne.s	L2b2f4
	moveq	$1, d0
	move	d0, 84(a3)
	move	60(a3), d0
	move	d0, 68(a3)
	move	62(a3), d0
	move	d0, 70(a3)
L2b2f4:
	bsr	MapEngineNearestTown_
	bra	L2ba18
L2b2fc:
	bra.s	L2b304
L2b2fe:
	moveq	$1, d0
	move	d0, 14(a3)
L2b304:
	move	30(a3), d0
	and	$1, d0
	eori	$1, d0
	move	d0, -(a4)
	move	d0, -(a4)
	move	10(a3), d0
	cmp	(a4)+, d0
	beq	L2b3fa
	move	40(a3), d0
	or	$31, d0
	move	d0, 40(a3)
	move	10(a3), d0
	bne.s	L2b370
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
	bra	L2b3fa
L2b370:
	move	2(a3), d0
	move	d0, -(a4)
	move	68(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	L2b382
	neg	d0
L2b382:
	move	d0, -(a4)
	move	4(a3), d0
	move	d0, -(a4)
	move	70(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	L2b396
	neg	d0
L2b396:
	add	(a4)+, d0
	move	d0, -(a4)
	move	$130, d0
	cmp	(a4)+, d0
	ble.s	L2b3e2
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
	bge.s	L2b3c4
	neg	(a4)
L2b3c4:
	move	(a4)+, 6(a3)
	move	6(a3), -(a7)
	jsr	SetCursorFromHeading_
	addq	$2, a7
	moveq	$0, d0
	move	d0, 38(a3)
	moveq	$6, d0
	move	d0, 80(a3)
	bra.s	L2b3fa
L2b3e2:
	move	60(a3), d0
	move	d0, 2(a3)
	move	62(a3), d0
	move	d0, 4(a3)
	move	(a4)+, d0
	or	$1, d0
	move	d0, -(a4)
L2b3fa:
	move	(a4)+, 10(a3)
	move	10(a3), d0
	bne.s	L2b430
	move	$256, d0
	jsr	RandomMod_
	move	d0, -(a4)
	move	30(a3), d0
	asl	$3, d0
	or	$7, d0
	and	(a4)+, d0
	bne.s	L2b42e
	moveq	$5, d0
	move	d0, -(a4)
	move	30(a3), d0
	lsr	$1, d0
	sub	d0, (a4)
	move	(a4)+, 30(a3)
L2b42e:
	nop
L2b430:
	move	40(a3), d0
	and	$127, d0
	bne.s	L2b46a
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
L2b46a:
	move	40(a3), d0
	add	$4, d0
	and	$127, d0
	bne	L2b542
	move	46(a3), d0
	move	d0, -(a4)
	bsr	MapEngineNearestTown_
	move	46(a3), d0
	cmp	(a4)+, d0
	beq.s	L2b492
	moveq	$0, d0
	move	d0, 8(a3)
L2b492:
	move	10(a3), d0
	bne	L2b542
	move	46(a3), d0
/ A5[cityOfs + 1] = gCities[n].x (nearest town, cityOfs = &gCities[n] - A5)
	move.b	1(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	26(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	L2b4b4
	neg	d0
L2b4b4:
	move	d0, -(a4)
	move	46(a3), d0
/ A5[cityOfs + 2] = gCities[n].y (nearest town)
	move.b	2(a5,d0), d0
	and	$255, d0
	move	d0, -(a4)
	move	28(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	L2b4d0
	neg	d0
L2b4d0:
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
	ble.s	L2b502
	move	8(a3), d0
	add	$8, d0
	move	d0, -(a4)
	move	52(a3), d0
	sub	d0, (a4)
	move	(a4)+, 8(a3)
L2b502:
	moveq	$4, d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	L2b50c
	neg	d0
L2b50c:
	jsr	RandomMod_
	tst	d0
	bne.s	L2b51c
	moveq	$1, d0
	move	d0, 58(a3)
L2b51c:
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
	ble.s	L2b542
	moveq	$5, d0
	move	d0, 58(a3)
L2b542:
	move	40(a3), d0
	add	$2, d0
	and	$63, d0
	bne	L2b5d8
	move	$3, d7
	blt	L2b5d8
L2b55a:
	move	d7, d0
	mulu	$28, d0
	add	148(a3), d0
/ A0 = A5 + partyOfs + i * 0x1C = (party i) - 1: i 0 = gParty, 1..3 = gOtherParties[i - 1], (0xF,A0) shipCount, (3,A0) crew, (9,A0):(0xD,A0) = foodTons:foodFrac
	lea	0(a5,d0), a0
	tst.b	15(a0)
	beq.s	L2b5d4
	tst	3(a0)
	beq.s	L2b5d4
	move.b	9(a0), d0
	lsl	$8, d0
	move.b	13(a0), d0
	sub	3(a0), d0
	bcc.s	L2b586
	clr	d0
L2b586:
	moveq	$0, d1
	move	d0, d1
	move.b	d0, 13(a0)
	lsr	$8, d0
	move.b	d0, 9(a0)
	move	3(a0), d0
	divu	d0, d1
	tst	d7
	bne.s	L2b5b6
	move	d1, 22(a3)
	cmpi	$20, d1
	bhi.s	L2b5b4
	and	$3, d1
	bne.s	L2b5b4
	move	$2, 58(a3)
L2b5b4:
	bra.s	L2b5d4
L2b5b6:
	tst	d1
	bne.s	L2b5d4
	clr.b	15(a0)
	clr	3(a0)
	moveq	$9, d1
	sub	d7, d1
	sub	d7, d1
	add	d1, d1
	lea	gSpriteX_, a1
	clr	0(a1,d1)
L2b5d4:
	dbf	d7, L2b55a
L2b5d8:
	move	10(a3), d0
	bne	L2b6b8
	move	40(a3), d0
	add	$1, d0
	and	$15, d0
	bne	L2b6b8
	move	2(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	48(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$360, d0
	ble.s	L2b608
	moveq	$0, d0
L2b608:
	tst	d0
	bge.s	L2b60e
	moveq	$0, d0
L2b60e:
	lsr	$3, d0
	move	d0, -(a4)
	move	4(a3), d0
	lsr	$3, d0
	move	d0, -(a4)
	move	50(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	cmp	$255, d0
	ble.s	L2b62a
	moveq	$0, d0
L2b62a:
	tst	d0
	bge.s	L2b630
	moveq	$0, d0
L2b630:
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
	bne.s	L2b6b8
	move	12(a3), d0
	move	d0, -(a4)
	moveq	$1, d0
	cmp	(a4)+, d0
	bge.s	L2b6b8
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
	bra.s	L2b6b2
L2b682:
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
	bge.s	L2b6ae
	move	d7, d0
	move	d0, -(a4)
	move	134(a3), d0
	move	(a4)+, d1
/ A5[moveHistoryOfs] = first byte of gMoveHistory_gLandUnits = i: the last ship with type (ships[i] & 7) > 1 (VOYAGE_REEF)
	move.b	d1, 0(a5,d0)
L2b6ae:
	add	$1, d7
L2b6b2:
	cmp	(a7), d7
	ble.s	L2b682
	addq	$2, a7
L2b6b8:
	move	$0x270F, d0
	move	d0, 18(a3)
	moveq	$0, d0
	move	d0, -(a4)
	move	24(a3), d0
	move	d0, -(a7)
	move	(a4)+, d7
	bra	L2b934
L2b6d0:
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
L2b6f8:
	move.l	(a0)+, (a1)+
	dbf	d0, L2b6f8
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
	ble.s	L2b770
	moveq	$0, d0
L2b770:
	tst	d0
	bge.s	L2b776
	moveq	$0, d0
L2b776:
	tst	d0
	bne.s	L2b780
	moveq	$1, d0
	move	d0, 30(a3)
L2b780:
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
	ble.s	L2b7ac
	moveq	$0, d0
L2b7ac:
	tst	d0
	bge.s	L2b7b2
	moveq	$0, d0
L2b7b2:
	tst	d0
	bne.s	L2b7d4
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
L2b7d4:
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
	bpl.s	L2b7f6
	neg	d0
L2b7f6:
	move	d0, 32(a3)
	move	4(a3), d0
	move	d0, -(a4)
	move	106(a3), d0
	sub	d0, (a4)
	move	(a4)+, d0
	bpl.s	L2b80c
	neg	d0
L2b80c:
	move	d0, 34(a3)
	move	32(a3), d0
	move	d0, -(a4)
	move	34(a3), d0
	move	d0, -(a4)
	move	32(a3), d0
	move	d0, -(a4)
	move	34(a3), d0
	cmp	(a4)+, d0
	ble.s	L2b832
	move	2(a4), d0
	move	(a4)+, (a4)
	move	d0, -(a4)
L2b832:
	move	(a4)+, d0
	lsr	$1, d0
	add	(a4)+, d0
	move	d0, 56(a3)
	move	30(a3), d0
	ble	L2b906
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
	ble.s	L2b89e
	move	$348, d0
L2b89e:
	cmp	$2, d0
	bge.s	L2b8a6
	moveq	$2, d0
L2b8a6:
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
	ble.s	L2b8e6
	move	$253, d0
L2b8e6:
	cmp	$2, d0
	bge.s	L2b8ee
	moveq	$2, d0
L2b8ee:
	move	d0, -(a4)
	move	$134, d0
	sub	d0, (a4)
	move	50(a3), d0
	add	$100, d0
	add	(a4)+, d0
	asl	$3, d0
	move	d0, 106(a3)
L2b906:
	move	56(a3), d0
	move	d0, -(a4)
	move	18(a3), d0
	cmp	(a4)+, d0
	ble.s	L2b91c
	move	56(a3), d0
	move	d0, 18(a3)
L2b91c:
	move	42(a3), d0
/ A0 = A5 + stormRecOfs: storm record in the gMoveHistory_gLandUnits buffer (written back from block->stormX..)
	movea.l	a5, a0
	adda	d0, a0
	lea	104(a3), a1
	moveq	$5, d0
L2b92a:
	move.l	(a1)+, (a0)+
	dbf	d0, L2b92a
	add	$1, d7
L2b934:
	cmp	(a7), d7
	ble	L2b6d0
	addq	$2, a7
	move	18(a3), d0
	lsr	$2, d0
	cmp	$252, d0
	ble.s	L2b94c
	move	$252, d0
L2b94c:
	tst	10(a3)
	bne.s	L2b972
	move	90(a3), d1
	cmp	d1, d0
	bge.s	L2b966
	sub	$6, d1
	cmp	d1, d0
	bge.s	L2b98a
	move	d1, d0
	bra.s	L2b98a
L2b966:
	add	$6, d1
	cmp	d1, d0
	ble.s	L2b98a
	move	d1, d0
	bra.s	L2b98a
L2b972:
	move	90(a3), d1
	cmp	$248, d1
	bge.s	L2b980
	addq	$4, d1
	bra.s	L2b984
L2b980:
	move	$248, d1
L2b984:
	cmp	d1, d0
	bge.s	L2b98a
	move	d1, d0
L2b98a:
	cmp	$252, d0
	ble.s	L2b994
	move	$252, d0
L2b994:
	tst	d0
	bge.s	L2b99a
	clr	d0
L2b99a:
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
	beq.s	L2b9fc
	tst	10(a3)
	ble.s	L2b9ea
	ori.b	$16, gSpriteAttr_+6
	bra.s	L2b9f2
L2b9ea:
	ori.b	$48, gSpriteAttr_+4
L2b9f2:
	bsr	MapPlaceOtherParties_
	jsr	AnimateSprites_
L2b9fc:
	moveq	$0, d0
	jsr	IsFireButton_
	bne.s	L2ba18
	move	58(a3), d0
	bne.s	L2ba18
L2ba0c:
	cmp.l	gVblCount_, d6
	bhi.s	L2ba0c
	bra	L2add2
L2ba18:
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
	bne.s	L2ba76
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
L2ba76:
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
	bra.s	L2bace
L2ba9e:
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
	bge.s	L2baca
	move	30(a3), d0
	move	d0, 12(a3)
L2baca:
	add	$1, d7
L2bace:
	cmp	(a7), d7
	ble.s	L2ba9e
	addq	$2, a7
	moveq	$0, d7
	bra.s	L2baf6
L2bad8:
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
L2baf6:
	cmp	$3, d7
	ble.s	L2bad8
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
	ble.s	L2bb5c
	moveq	$0, d0
L2bb5c:
	tst	d0
	bge.s	L2bb62
	moveq	$0, d0
L2bb62:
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
	ble.s	L2bb80
	moveq	$0, d0
L2bb80:
	tst	d0
	bge.s	L2bb86
	moveq	$0, d0
L2bb86:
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
	bra.s	L2bbc8
L2bb9c:
	move	d2, d1
	mulu	$28, d1
	tst.b	15(a0,d1)
	beq.s	L2bbc4
	moveq	$0, d0
	move.b	1(a0,d1), d0
	cmp	26(a3), d0
	bne.s	L2bbc4
	move.b	2(a0,d1), d0
	cmp	28(a3), d0
	bne.s	L2bbc4
	move	d2, 78(a3)
	bra.s	L2bbce
L2bbc4:
	add	$1, d2
L2bbc8:
	cmp	$3, d2
	ble.s	L2bb9c
L2bbce:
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
	bra.s	L2bc30
L2bbd6:
	move	148(a3), d0
	lea	0(a5,d0), a0
	move	d2, d1
	mulu	$28, d1
	tst.b	15(a0,d1)
	beq.s	L2bc2c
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
L2bc2c:
	add	$1, d2
L2bc30:
	cmp	$3, d2
	ble.s	L2bbd6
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
