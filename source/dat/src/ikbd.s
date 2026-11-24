/ ikbd.s - module 44 (0x2F082-0x2FB0E): keyboard, mouse, joystick and the
/ mouse cursor.
/
/ Replaces KBDVECS.ikbdsys / mousevec / joyvec and puts VblMouseHandler in the
/ VBL queue; keeps gKeyMap (Mac GetKeys bit map) and gModifiers; draws the
/ cursor with save-under (gCursorSaveBuf).
/
/ Shared data: gIkbdPacketLen (lengths of IKBD packets 0xF6..0xFF),
/ gFakeButtonPackets and gCursors[6] (Cursor: 4-plane image 80 words, mask 20
/ words, hot spot; 4 words per row).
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
/ void GetKeys(KeyMap *keys)
/
/ Mac GetKeys: copies gKeyMap (16 bytes) to *keys.
/ Named: copies the 128-bit key-down map 0x381b6 (Mac GetKeys)
	.globl	GetKeys_
GetKeys_:
	movea.l	4(a7), a0
	lea	gKeyMap_, a1
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	move.l	(a1), (a0)
	rts

/ ----------------------------------------------------------------------
/ short IsKeyInMap(KeyMap *keys,short key)
/
/ Returns -1 if bit 7 - (key & 7) of byte key >> 3 of *keys is set, else 0. The IKBD handler stores
/ scan code k in bit (k & 7) (Mac order), so this tests the mirrored bit: callers flip the low 3
/ bits of a scan code first.
/ Named: tests one scan-code bit in a key map
	.globl	IsKeyInMap_
IsKeyInMap_:
	movea.l	4(a7), a0
	move	8(a7), d2
	clr	d0
	move	d2, d1
	and	$7, d2
	subq	$7, d2
	neg	d2
	lsr	$3, d1
	btst	d2, 0(a0,d1)
	sne	d0
	rts

/ ----------------------------------------------------------------------
/ void IkbdSysHandler(void)
/
/ Replacement kv->ikbdsys: calls the old TOS handler (gOldIkbdSys) and uses the byte it leaves in
/ D0. Skips IKBD packet bytes (gIkbdSkip, lengths from gIkbdPacketLen for headers 0xF6..0xFF).
/ Keys, bit 7 = break: Control 0x1D / Alt 0x38 toggle their gModifiers bits on make and break, Caps
/ Lock 0x3A on make, Left / Right Shift 0x2A / 0x36 toggle 0x4000 / 0x8000 and keep 0x0200 set
/ while either is down, Insert 0x52 / ClrHome 0x47 send gFakeButtonPackets to HandleMousePacket
/ (left / right button). Other keys set / clear their gKeyMap bit and post keyDown (3) / keyUp (4)
/ with message scan << 8 | ascii. ascii is the code the TOS handler left in D0's upper word, when
/ it is 0 or Control is down it comes from gKeytblShift / gKeytblCaps / gKeytblNormal (by
/ gModifiers Shift / Caps Lock) instead.
	.globl	IkbdSysHandler_
IkbdSysHandler_:
	clr.l	d0
	movea.l	gOldIkbdSys_, a0
	jsr	(a0)	/ old TOS ikbdsys handler, the received byte is expected in D0 afterwards (undocumented TOS behaviour)
	tst.b	gIkbdSkip_
	bne.s	KbdSkipByte
	cmp.b	$246, d0
	bcs.s	KbdKeyByte
	sub.b	$246, d0
	and	$255, d0
	lea	gIkbdPacketLen_, a0
	move.b	0(a0,d0), gIkbdSkip_
KbdSkipByte:		/ 0x2f0e2
	subq.b	$1, gIkbdSkip_
	rts
KbdKeyByte:		/ 0x2f0ea
	clr	d2
	cmp.l	$0xFFFF, d0
	bls.s	KbdMakeBreak
	swap	d0
KbdMakeBreak:		/ 0x2f0f6
	bclr	$7, d0
	seq	d2
	cmp.b	$56, d0
	bne.s	KbdNotAlt
	move	$3, d1
	bra.s	KbdToggleMod
KbdNotAlt:		/ 0x2f108
	cmp.b	$29, d0
	bne.s	KbdNotControl
	move	$0, d1
KbdToggleMod:		/ 0x2f112
	bchg	d1, gModifiers_
	bra	KbdDone
KbdNotControl:		/ 0x2f11c
	cmp.b	$58, d0
	bne.s	KbdNotCaps
	tst	d2
	beq	KbdDone
	bchg	$2, gModifiers_
	bra	KbdDone
KbdNotCaps:		/ 0x2f134
	cmp.b	$42, d0
	bne.s	KbdNotLShift
	move	$6, d1
	bra.s	KbdShiftKey
KbdNotLShift:		/ 0x2f140
	cmp.b	$54, d0
	bne.s	KbdNotRShift
	move	$7, d1
KbdShiftKey:		/ 0x2f14a
	move.b	gModifiers_, d0
	bchg	d1, d0
	move	d0, d1
	and	$192, d0
	beq.s	KbdNoShift
	bset	$1, d1
	move.b	d1, gModifiers_
	bra	KbdDone
KbdNoShift:		/ 0x2f168
	bclr	$1, d1
	move.b	d1, gModifiers_
	bra	KbdDone
KbdNotRShift:		/ 0x2f176
	cmp.b	$71, d0
	bne.s	KbdNotHome
	tst	d2
	beq.s	KbdHomeBreak
	lea	gFakeButtonPackets_+2, a0
	bra.s	KbdFakeButton
KbdHomeBreak:		/ 0x2f188
	lea	gFakeButtonPackets_+3, a0
	bra.s	KbdFakeButton
KbdNotHome:		/ 0x2f190
	cmp.b	$82, d0
	bne.s	KbdOtherKey
	tst	d2
	beq.s	KbdInsertBreak
	lea	gFakeButtonPackets_, a0
	bra.s	KbdFakeButton
KbdInsertBreak:		/ 0x2f1a2
	lea	gFakeButtonPackets_+1, a0
KbdFakeButton:		/ 0x2f1a8
	jmp	HandleMousePacket_
KbdOtherKey:		/ 0x2f1ae
	lea	gKeyMap_, a0
	and	$255, d0
	move	d0, d1
	lsr	$3, d1
	tst	d2
	bne.s	KbdSetKeyBit
	bclr	d0, 0(a0,d1)
	bra.s	KbdGetAscii
KbdSetKeyBit:		/ 0x2f1c6
	bset	d0, 0(a0,d1)
KbdGetAscii:		/ 0x2f1ca
	move.l	d0, d1
	swap	d1
	btst	$0, gModifiers_
	bne.s	KbdUseTable
	tst.b	d1
	bne.s	KbdMakeMessage
KbdUseTable:		/ 0x2f1dc
	move.b	gModifiers_, d1
	btst	$1, d1
	beq.s	KbdNotShifted
	movea.l	gKeytblShift_, a0
	bra.s	KbdLookup
KbdNotShifted:		/ 0x2f1f0
	btst	$2, d1
	beq.s	KbdNormalTable
	movea.l	gKeytblCaps_, a0
	bra.s	KbdLookup
KbdNormalTable:		/ 0x2f1fe
	movea.l	gKeytblNormal_, a0
KbdLookup:		/ 0x2f204
	move.b	0(a0,d0), d1
KbdMakeMessage:		/ 0x2f208
	lsl	$8, d0
	move.b	d1, d0
	move.l	d0, -(a7)
	move	$3, -(a7)
	tst	d2
	bne.s	KbdPostEvent
	addq	$1, (a7)
KbdPostEvent:		/ 0x2f218
	jsr	PostEvent_
	addq	$6, a7
KbdDone:		/ 0x2f220
	rts

/ ----------------------------------------------------------------------
/ KBDVECS * InstallKeyboardHandler(KBDVECS *a0)
/
/ kv (A0) = Kbdvbase(): gOldIkbdSys = kv->ikbdsys, kv->ikbdsys = IkbdSysHandler, clears gModifiers,
/ gKeyMap and gIkbdSkip, Keytbl(-1, -1, -1) (XBIOS 16) -> gKeytblNormal / gKeytblShift /
/ gKeytblCaps.
	.globl	InstallKeyboardHandler_
InstallKeyboardHandler_:
	lea	IkbdSysHandler_(pc), a1
	move.l	32(a0), gOldIkbdSys_
	move.l	a1, 32(a0)
	clr	gModifiers_
	lea	gKeyMap_, a1
	clr.l	(a1)+
	clr.l	(a1)+
	clr.l	(a1)+
	clr.l	(a1)
	clr.b	gIkbdSkip_
	move.l	a0, -(a7)
	moveq	$-1, d0
	move.l	d0, -(a7)
	move.l	d0, -(a7)
	move.l	d0, -(a7)
	move	$16, -(a7)
	trap	$14	/ XBIOS Keytbl
	adda	$14, a7
	movea.l	d0, a0
	move.l	(a0)+, gKeytblNormal_
	move.l	(a0)+, gKeytblShift_
	move.l	(a0), gKeytblCaps_
	movea.l	(a7)+, a0
	rts

/ ----------------------------------------------------------------------
/ KBDVECS * RemoveKeyboardHandler(KBDVECS *kv)
/
/ kv (A0): kv->ikbdsys = gOldIkbdSys.
	.globl	RemoveKeyboardHandler_
RemoveKeyboardHandler_:
	move.l	gOldIkbdSys_, 32(a0)
	rts

/ Unreferenced: Line-A init + hide mouse, Line-A show mouse (the same two
/ routines as in PIRATES.PRG's vectors.s).
	.word	0xA000	/ Line-A $A000: init
	.word	0xA00A	/ Line-A $A00A: hide mouse
	rts
	.word	0xA009	/ Line-A $A009: show mouse
	rts

/ ----------------------------------------------------------------------
/ void VblMouseHandler(void)
/
/ VBL queue routine (installed by InstallVblHandler): gVblCount++, when gMouseKeysEnabled the arrow
/ keys move the mouse (MoveCursorByKeys). If SetMousePosition queued a position (gMouseSetPending)
/ it becomes gMousePos, else gMousePos += gMouseDelta clamped to 0..319 / 0..199 (only when
/ something moved or the cursor animates). Animated cursors (gCursorAnimate) swap gCursors[2] <->
/ [3] / [4] <-> [5] every 4 VBLs (gCursorAnimNext). Clears gMouseDelta and, unless the cursor is
/ hidden, redraws it (RestoreUnderCursor, SaveUnderCursor, DrawMouseCursor).
	.globl	VblMouseHandler_
VblMouseHandler_:
	addq.l	$1, gVblCount_
	tst	gMouseKeysEnabled_
	beq.s	VblCheckSetPos
	jsr	MoveCursorByKeys_
VblCheckSetPos:		/ 0x2f2a0
	tst	gMouseSetPending_
	beq.s	VblNoSetPos
	move.l	gMouseSetPos_, d1
	move.l	d1, gMousePos_
	move	d1, d2
	swap	d1
	clr.l	gMouseDelta_
	clr	gMouseSetPending_
	bra	VblRedraw
VblNoSetPos:		/ 0x2f2c8
	tst	gCursorAnimate_
	bne.s	VblAnimCursor
	tst.l	gMouseDelta_
	beq.s	VblDone
VblApplyDelta:		/ 0x2f2d8
	move	gMousePos_, d1
	move	gMousePos_+2, d2
	add	gMouseDelta_, d1
	bpl.s	VblClampXMax
	clr	d1
VblClampXMax:		/ 0x2f2ee
	cmp	$320, d1
	bmi.s	VblStoreX
	move	$319, d1
VblStoreX:		/ 0x2f2f8
	move	d1, gMousePos_
	add	gMouseDelta_+2, d2
	bpl.s	VblClampYMax
	clr	d2
VblClampYMax:		/ 0x2f308
	cmp	$200, d2
	bmi.s	VblStoreY
	move	$199, d2
VblStoreY:		/ 0x2f312
	move	d2, gMousePos_+2
	clr.l	gMouseDelta_
VblRedraw:		/ 0x2f31e
	tst	gCursorHideLevel_
	bne.s	VblDone
	movem	$0x6000, -(a7)	/ d1-d2
	jsr	RestoreUnderCursor_
	movem	(a7), $0x6	/ d1-d2
	jsr	SaveUnderCursor_
	movem	(a7)+, $0x6	/ d1-d2
	jsr	DrawMouseCursor_
VblDone:		/ 0x2f344
	rts
VblAnimCursor:		/ 0x2f346
	move.l	gCursorAnimNext_, d0
	cmp.l	gVblCount_, d0
	bhi.s	VblAnimMove
	cmpi.l	$gCursors_+816, gCursor_
	bne.s	VblNotFrame4
	move.l	$gCursors_+1020, gCursor_
	bra.s	VblNextFrameAt
VblNotFrame4:		/ 0x2f36c
	cmpi.l	$gCursors_+1020, gCursor_
	bne.s	VblNotFrame5
	move.l	$gCursors_+816, gCursor_
	bra.s	VblNextFrameAt
VblNotFrame5:		/ 0x2f384
	cmpi.l	$gCursors_+408, gCursor_
	bne.s	VblNotFrame2
	move.l	$gCursors_+612, gCursor_
	bra.s	VblNextFrameAt
VblNotFrame2:		/ 0x2f39c
	move.l	$gCursors_+408, gCursor_
VblNextFrameAt:		/ 0x2f3a6
	move.l	gVblCount_, gCursorAnimNext_
	addq.l	$4, gCursorAnimNext_
VblAnimMove:		/ 0x2f3b6
	bra	VblApplyDelta

/ ----------------------------------------------------------------------
/ void MoveCursorByKeys(void)
/
/ Arrow keys (gKeyMap scan codes 0x48 up, 0x4B left, 0x4D right, 0x50 down) add to gMouseDelta: 3
/ px horizontally / 2 px vertically per VBL, 1 px with Shift.
/ Named: moves the mouse with the cursor keys by adding to gMouseDelta (0x381e2/e4); slower while
/ Shift is held (gModifiers 0x0200: bit 1 of its high byte)
	.globl	MoveCursorByKeys_
MoveCursorByKeys_:
	lea	gKeyMap_+9, a0
	move.b	(a0)+, d0
	btst	$1, gModifiers_
	bne.s	KeysSlow
	btst	$0, d0
	beq.s	KeysLeft
	subq	$2, gMouseDelta_+2
KeysLeft:		/ 0x2f3d8
	btst	$3, d0
	beq.s	KeysRight
	subq	$3, gMouseDelta_
KeysRight:		/ 0x2f3e4
	btst	$5, d0
	beq.s	KeysDown
	addq	$3, gMouseDelta_
KeysDown:		/ 0x2f3f0
	move.b	(a0), d0
	btst	$0, d0
	beq.s	KeysDone
	addq	$2, gMouseDelta_+2
	bra.s	KeysDone
KeysSlow:		/ 0x2f400
	btst	$0, d0
	beq.s	KeysSlowLeft
	subq	$1, gMouseDelta_+2
KeysSlowLeft:		/ 0x2f40c
	btst	$3, d0
	beq.s	KeysSlowRight
	subq	$1, gMouseDelta_
KeysSlowRight:		/ 0x2f418
	btst	$5, d0
	beq.s	KeysSlowDown
	addq	$1, gMouseDelta_
KeysSlowDown:		/ 0x2f424
	move.b	(a0), d0
	btst	$0, d0
	beq.s	KeysDone
	addq	$1, gMouseDelta_+2
KeysDone:		/ 0x2f432
	rts
	movem.l	4(a7), $0x300	/ a0-a1
	movem	12(a7), $0x6	/ d1-d2
	bra.s	DrawCursorBody

/ ----------------------------------------------------------------------
/ void DrawMouseCursor(short x,short y)
/
/ Draws the mouse cursor image with its hotspot at (x, y), x, y in D1, D2.
	.globl	DrawMouseCursor_
DrawMouseCursor_:
	movea.l	gCursor_, a1
	movea.l	gCursorScreen_, a0
DrawCursorBody:		/ 0x2f44e
	link	a6, $-8
	move.l	a0, -8(a6)
	movem.l	$0x1f00, -(a7)	/ d3-d7
	lea	160(a1), a2
	sub	200(a1), d1
	sub	202(a1), d2
	moveq	$19, d7
	move	d2, d0
	bpl.s	CurClipBottom
	neg	d0
	sub	d0, d7
	add	d0, d0
	adda	d0, a2
	add	d0, d0
	add	d0, d0
	adda	d0, a1
	clr	d2
	bra.s	CurEdgeMasks
CurClipBottom:		/ 0x2f47e
	move	d2, d0
	sub	$180, d0
	bmi.s	CurEdgeMasks
	sub	d0, d7
CurEdgeMasks:		/ 0x2f488
	moveq	$-1, d0
	move.l	d0, -4(a6)
	move	d1, d0
	bpl.s	CurRightEdge
	neg	d0
	add	d0, d0
	lea	gLeftEdgeMask_, a0
	adda	d0, a0
	move	(a0), -4(a6)
	bra.s	CurScreenAddr
CurRightEdge:		/ 0x2f4a4
	cmp	$304, d0
	bmi.s	CurScreenAddr
	sub	$319, d0
	neg	d0
	add	d0, d0
	lea	gRightEdgeMask_, a0
	adda	d0, a0
	move	(a0), -2(a6)
CurScreenAddr:		/ 0x2f4be
	lea	gScreenRowOffset_, a0
	add	d2, d2
	move	0(a0,d2), d2
	movea.l	-8(a6), a0
	adda	d2, a0
	move	d1, d0
	and	$-16, d0
	asr	$1, d0
	adda	d0, a0
	moveq	$15, d6
	move	d1, d0
	add	d0, d6
	asr	$4, d6
	asr	$4, d0
	sub	d0, d6
	moveq	$19, d5
	sub	d6, d5
	asl	$3, d5
	and	$15, d1
	cmp	$8, d1
	bmi	CurRsRow
	sub	$16, d1
	neg	d1
	subq	$8, a1
CurLsRow:		/ 0x2f500
	move	d6, d4
	moveq	$0, d2
	move	-4(a6), d2
	and	(a2), d2
	tst	d4
	bne.s	CurLsShift
	and	-2(a6), d2
	bra.s	CurLsShift
CurLsNextChunk:		/ 0x2f514
	move	(a2)+, d2
	tst	d4
	beq.s	CurLsLastChunk
	swap	d2
	move	(a2), d2
CurLsShift:		/ 0x2f51e
	lsl.l	d1, d2
	swap	d2
	bra.s	CurLsTestMask
CurLsLastChunk:		/ 0x2f524
	and	-2(a6), d2
	lsl	d1, d2
CurLsTestMask:		/ 0x2f52a
	tst	d2
	bne.s	CurLsPlanes
	addq	$8, a0
	addq	$8, a1
	bra.s	CurLsChunkEnd
CurLsPlanes:		/ 0x2f534
	move	(a0), d3
	move	(a1)+, d0
	swap	d0
	move	6(a1), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
	move	(a0), d3
	move	(a1)+, d0
	swap	d0
	move	6(a1), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
	move	(a0), d3
	move	(a1)+, d0
	swap	d0
	move	6(a1), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
	move	(a0), d3
	move	(a1)+, d0
	swap	d0
	move	6(a1), d0
	lsl.l	d1, d0
	swap	d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
CurLsChunkEnd:		/ 0x2f58c
	dbf	d4, CurLsNextChunk
	adda	d5, a0
	subq	$8, a1
	dbf	d7, CurLsRow
	bra	CurDone
CurRsRow:		/ 0x2f59c
	move	d6, d4
	moveq	$0, d2
	move	(a2)+, d2
	and	-4(a6), d2
	tst	d4
	bne.s	CurRsShift
	and	-2(a6), d2
	bra.s	CurRsShift
CurRsNextChunk:		/ 0x2f5b0
	move	-2(a2), d2
	swap	d2
	move	(a2)+, d2
	tst	d4
	bne.s	CurRsShift
	and.l	-2(a6), d2
	clr	d2
CurRsShift:		/ 0x2f5c2
	lsr.l	d1, d2
	tst	d2
	bne.s	CurRsPlanes
	addq	$8, a0
	addq	$8, a1
	bra.s	CurRsChunkEnd
CurRsPlanes:		/ 0x2f5ce
	move	(a0), d3
	move	-8(a1), d0
	swap	d0
	move	(a1)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
	move	(a0), d3
	move	-8(a1), d0
	swap	d0
	move	(a1)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
	move	(a0), d3
	move	-8(a1), d0
	swap	d0
	move	(a1)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
	move	(a0), d3
	move	-8(a1), d0
	swap	d0
	move	(a1)+, d0
	lsr.l	d1, d0
	eor	d3, d0
	and	d2, d0
	eor	d3, d0
	move	d0, (a0)+
CurRsChunkEnd:		/ 0x2f61e
	dbf	d4, CurRsNextChunk
	adda	d5, a0
	tst	d1
	beq.s	CurRsRowEnd
	subq	$8, a1
	subq	$2, a2
CurRsRowEnd:		/ 0x2f62c
	dbf	d7, CurRsRow
CurDone:		/ 0x2f630
	movem.l	(a7)+, $0xf8	/ d3-d7
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void SaveUnderCursor(short x,short y)
/
/ Sets gCursorTopLeft = (x, y) - hotspot and copies the screen there into gCursorSaveBuf: 2 x
/ 16-pixel chunks (16 bytes) per row, 1 chunk at the left/right edge, up to 20 rows clipped to the
/ screen, x, y in D1, D2.
	.globl	SaveUnderCursor_
SaveUnderCursor_:
	link	a6, $0
	move.l	d7, -(a7)
	movea.l	gCursor_, a0
	sub	200(a0), d1
	move	d1, gCursorTopLeft_
	sub	202(a0), d2
	move	d2, gCursorTopLeft_+2
	moveq	$20, d7
	move	d2, d0
	bpl.s	SaveClipBottom
	add	d0, d7
	clr	d2
	bra.s	SaveAddr
SaveClipBottom:		/ 0x2f664
	sub	$180, d0
	bmi.s	SaveAddr
	sub	d0, d7
SaveAddr:		/ 0x2f66c
	lea	gCursorSaveBuf_, a0
	movea.l	gCursorScreen_, a1
	lea	gScreenRowOffset_, a2
	move	d2, d0
	add	d0, d0
	adda	0(a2,d0), a1
	move	d1, d0
	bpl.s	SaveChunkAddr
	addq	$8, a1
SaveChunkAddr:		/ 0x2f68c
	asr	$1, d0
	and	$-8, d0
	adda	d0, a1
	tst	d1
	bmi.s	SaveEdge
	cmp	$304, d1
	bpl.s	SaveEdge
	asr	$1, d7
	bcc.s	SaveRowCount
	bra.s	SaveOddRow
SaveTwoRows:		/ 0x2f6a4
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	lea	144(a1), a1
SaveOddRow:		/ 0x2f6b0
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	lea	144(a1), a1
SaveRowCount:		/ 0x2f6bc
	dbf	d7, SaveTwoRows
	move.l	(a7)+, d7
	unlk	a6
	rts
SaveEdge:		/ 0x2f6c6
	asr	$1, d7
	bcc.s	SaveEdgeCount
	bra.s	SaveEdgeOdd
SaveEdgeTwo:		/ 0x2f6cc
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	lea	152(a1), a1
SaveEdgeOdd:		/ 0x2f6d4
	move.l	(a1)+, (a0)+
	move.l	(a1)+, (a0)+
	lea	152(a1), a1
SaveEdgeCount:		/ 0x2f6dc
	dbf	d7, SaveEdgeTwo
	move.l	(a7)+, d7
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void RestoreUnderCursor(void)
/
/ Copies gCursorSaveBuf back to the screen at (gCursorTopLeft.h & ~15, gCursorTopLeft.v): 2 chunks
/ (16 bytes) per row, 1 chunk at the left/right edge, up to 20 rows clipped to the screen - the
/ reverse of SaveUnderCursor.
	.globl	RestoreUnderCursor_
RestoreUnderCursor_:
	link	a6, $0
	move.l	d7, -(a7)
	move	gCursorTopLeft_+2, d2
	move	gCursorTopLeft_, d1
	moveq	$20, d7
	move	d2, d0
	bpl.s	RestClipBottom
	add	d0, d7
	clr	d2
	bra.s	RestAddr
RestClipBottom:		/ 0x2f704
	sub	$180, d0
	bmi.s	RestAddr
	sub	d0, d7
RestAddr:		/ 0x2f70c
	lea	gCursorSaveBuf_, a0
	movea.l	gCursorScreen_, a1
	lea	gScreenRowOffset_, a2
	move	d2, d0
	add	d0, d0
	adda	0(a2,d0), a1
	move	d1, d0
	bpl.s	RestChunkAddr
	addq	$8, a1
RestChunkAddr:		/ 0x2f72c
	asr	$1, d0
	and	$-8, d0
	adda	d0, a1
	tst	d1
	bmi.s	RestEdge
	cmp	$304, d1
	bpl.s	RestEdge
	asr	$1, d7
	bcc.s	RestRowCount
	bra.s	RestOddRow
RestTwoRows:		/ 0x2f744
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	lea	144(a1), a1
RestOddRow:		/ 0x2f750
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	lea	144(a1), a1
RestRowCount:		/ 0x2f75c
	dbf	d7, RestTwoRows
	move.l	(a7)+, d7
	unlk	a6
	rts
RestEdge:		/ 0x2f766
	asr	$1, d7
	bcc.s	RestEdgeCount
	bra.s	RestEdgeOdd
RestEdgeTwo:		/ 0x2f76c
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	lea	152(a1), a1
RestEdgeOdd:		/ 0x2f774
	move.l	(a0)+, (a1)+
	move.l	(a0)+, (a1)+
	lea	152(a1), a1
RestEdgeCount:		/ 0x2f77c
	dbf	d7, RestEdgeTwo
	move.l	(a7)+, d7
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void HandleMousePacket(uchar *packet)
/
/ kv->mousevec (installed at 0x2f85e) and the target of Insert / ClrHome. packet[0] with bit 7 set:
/ a relative mouse packet, packet[1] / packet[2] added to gMouseDelta.h / gMouseDelta.v. The button
/ bits (or a fake packet: 0x0A left down, 0x02 left up, 0x09 right down, 0x01 right up) update
/ gMouseButtons, a left change posts mouseDown (1) / mouseUp (2) and sets / clears MOD_BUTTON_DOWN,
/ a right change posts event 12 / 13.
	.globl	HandleMousePacket_
HandleMousePacket_:
	move.b	(a0)+, d1
	btst	$7, d1
	bne.s	MpRelative
	move	gMouseButtons_, d0
	btst	$3, d1
	beq.s	MpFakeUp
	btst	$0, d1
	beq.s	MpFakeLeftDown
	bset	$0, d0
	bra.s	MpFakeDone
MpFakeLeftDown:		/ 0x2f7a6
	bset	$1, d0
	bra.s	MpFakeDone
MpFakeUp:		/ 0x2f7ac
	btst	$0, d1
	beq.s	MpFakeLeftUp
	bclr	$0, d0
	bra.s	MpFakeDone
MpFakeLeftUp:		/ 0x2f7b8
	bclr	$1, d0
MpFakeDone:		/ 0x2f7bc
	move	d0, d1
	bra.s	MpButtons
MpRelative:		/ 0x2f7c0
	move.b	(a0)+, d0
	ext	d0
	add	d0, gMouseDelta_
	move.b	(a0)+, d0
	ext	d0
	add	d0, gMouseDelta_+2
MpButtons:		/ 0x2f7d4
	and	$3, d1
	move	gMouseButtons_, d0
	eor	d1, d0
	beq.s	MpDone
	move	d1, gMouseButtons_
	clr.l	-(a7)
	btst	$0, d0
	beq.s	MpLeftChanged
	move	$12, -(a7)
	btst	$0, d1
	bne.s	MpPostEvent
	addq	$1, (a7)
	bra.s	MpPostEvent
MpLeftChanged:		/ 0x2f7fe
	ori	$128, gModifiers_
	move	$1, -(a7)
	btst	$1, d1
	bne.s	MpPostEvent
	andi	$-129, gModifiers_
	addq	$1, (a7)
MpPostEvent:		/ 0x2f81a
	jsr	PostEvent_
	addq	$6, a7
MpDone:			/ 0x2f822
	rts

/ ----------------------------------------------------------------------
/ void HandleJoystickPacket(uchar *packet)
/
/ kv->joyvec: gJoystick = packet[2] (joystick 1: bits 0-3 directions, bit 7 fire) and PostEvent(14,
/ state).
	.globl	HandleJoystickPacket_
HandleJoystickPacket_:
	clr.l	d0
	move.b	2(a0), d0
	move	d0, gJoystick_
	move.l	d0, -(a7)
	move	$14, -(a7)
	jsr	PostEvent_
	addq	$6, a7
	rts

/ ----------------------------------------------------------------------
/ void InitMouseDriver(Ptr screen,Cursor *c)
/
/ kv = Kbdvbase(): joyvec -> HandleJoystickPacket (old in gOldJoyVec), mousevec ->
/ HandleMousePacket (old in gOldMouseVec), InstallKeyboardHandler(kv) (kv kept in gKbdVecs),
/ gCursorScreen = screen, gCursor = c, clears the counters and mouse state, hide level 1,
/ Supexec(InstallVblHandler).
/ Named: hooks joyvec/mousevec, installs the keyboard handler, sets screen + cursor, clears mouse
/ state and VBL counter
	.globl	InitMouseDriver_
InitMouseDriver_:
	link	a6, $0
	move	$34, -(a7)
	trap	$14	/ XBIOS Kbdvbase
	addq	$2, a7
	movea.l	d0, a0
	lea	HandleJoystickPacket_(pc), a1
	move.l	24(a0), gOldJoyVec_
	move.l	a1, 24(a0)
	lea	HandleMousePacket_(pc), a1
	move.l	16(a0), gOldMouseVec_
	move.l	a1, 16(a0)
	jsr	InstallKeyboardHandler_
	move.l	a0, gKbdVecs_
	move.l	8(a6), gCursorScreen_
	move.l	12(a6), gCursor_
	clr.l	gVblCount_
	clr.l	gMouseDelta_
	clr.l	gMousePos_
	clr.l	gCursorTopLeft_
	clr	gMouseButtons_
	clr	gJoystick_
	clr	gMouseSetPending_
	clr	gMouseKeysEnabled_
	clr	gCursorAnimate_
	clr	gCursorShielded_
	clr.l	gCursorAnimNext_
	move	$1, gCursorHideLevel_
	pea	InstallVblHandler_(pc)
	move	$38, -(a7)
	trap	$14	/ XBIOS Supexec
	addq	$6, a7
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void InstallVblHandler(void)
/
/ Supervisor (Supexec): puts VblMouseHandler into the first empty slot of the TOS VBL queue
/ (_vblqueue, nvbls slots) and remembers it in gVblSlot.
	.globl	InstallVblHandler_
InstallVblHandler_:
	.word	0x3038, 0x0454	/ move 0x454.w, d0
	.word	0x2078, 0x0456	/ movea.l 0x456.w, a0
VblSlotLoop:		/ 0x2f8ec
	tst.l	(a0)
	beq.s	VblSlotFound
	addq	$4, a0
	dbf	d0, VblSlotLoop
	rts
VblSlotFound:		/ 0x2f8f8
	lea	VblMouseHandler_, a1
	move.l	a1, (a0)
	move.l	a0, gVblSlot_
	rts

/ ----------------------------------------------------------------------
/ void RemoveMouseDriver(void)
/
/ Supexec(RemoveVblHandler), HideCursor, RemoveKeyboardHandler(gKbdVecs), restores kv->joyvec /
/ kv->mousevec (kv still in A0 from RemoveKeyboardHandler).
/ Named: hides the cursor and restores the keyboard/mouse/joystick vectors
	.globl	RemoveMouseDriver_
RemoveMouseDriver_:
	link	a6, $0
	pea	RemoveVblHandler_(pc)
	move	$38, -(a7)
	trap	$14	/ XBIOS Supexec
	addq	$6, a7
	jsr	HideCursor_
	movea.l	gKbdVecs_, a0
	jsr	RemoveKeyboardHandler_
	move.l	gOldJoyVec_, 24(a0)
	move.l	gOldMouseVec_, 16(a0)
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void RemoveVblHandler(void)
/
/ Supervisor (Supexec): *gVblSlot = 0.
	.globl	RemoveVblHandler_
RemoveVblHandler_:
	movea.l	gVblSlot_, a0
	clr.l	(a0)
	rts

/ ----------------------------------------------------------------------
/ void HideCursor(void)
/
/ Increments gCursorHideLevel, the first hide (0 -> 1) erases the cursor (RestoreUnderCursor).
	.globl	HideCursor_
HideCursor_:
	link	a6, $0
	move	gCursorHideLevel_, d0
	addq	$1, gCursorHideLevel_
	tst	d0
	bne.s	HideDone
	jsr	RestoreUnderCursor_
HideDone:		/ 0x2f962
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void ShowCursor(void)
/
/ Registers (no inputs, empty frame, saves nothing, changes only D0 unless it redraws, then
/ clobbers D0-D2/A0-A2): D0 = gCursorHideLevel - 1, below 0 it is clamped to 0 (an unbalanced
/ ShowCursor is harmless), at 0 it redraws - D1/D2 = gMousePos into SaveUnderCursor (pushed and
/ popped, since it subtracts the hotspot) and DrawMouseCursor. The new level is stored only after
/ the redraw, so the VBL mouse handler (which moves the cursor only at level 0) never draws over a
/ half-drawn cursor.
	.globl	ShowCursor_
ShowCursor_:
	link	a6, $0
/ D0 = gCursorHideLevel - 1 (kept in the register until the end)
	move	gCursorHideLevel_, d0
	subq	$1, d0
/ below 0: unbalanced ShowCursor - clamp the level to 0
	bmi.s	ShowLevelZero
	bne.s	ShowStoreLevel
/ level 0: D1/D2 = gMousePos, saved across SaveUnderCursor (which subtracts the hotspot from them)
	move	gMousePos_, d1
	move	gMousePos_+2, d2
	movem	$0x6000, -(a7)	/ d1-d2
	jsr	SaveUnderCursor_
	movem	(a7)+, $0x6	/ d1-d2
/ DrawMouseCursor(D1 = gMousePos.h, D2 = gMousePos.v)
	jsr	DrawMouseCursor_
ShowLevelZero:		/ 0x2f996
	clr	d0
ShowStoreLevel:		/ 0x2f998
/ store the level only now: the VBL handler moves the cursor only at level 0, never during the redraw
	move	d0, gCursorHideLevel_
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ short GetCursorLevel(void)
/
/ -gCursorHideLevel: 0 shown, < 0 hidden.
/ Named: returns -(hide level)
	.globl	GetCursorLevel_
GetCursorLevel_:
	move	gCursorHideLevel_, d0
	neg	d0
	rts

/ ----------------------------------------------------------------------
/ void SetCursor(Cursor *c)
/
/ Sets gCursor (redrawing it if visible), sets gCursorAnimate for the animated hourglasses.
	.globl	SetCursor_
SetCursor_:
	link	a6, $0
	tst	gCursorHideLevel_
	bne.s	SetCurHidden
	addq	$1, gCursorHideLevel_
	jsr	RestoreUnderCursor_
	move.l	8(a6), gCursor_
	move	gMousePos_, d1
	move	gMousePos_+2, d2
	movem	$0x6000, -(a7)	/ d1-d2
	jsr	SaveUnderCursor_
	movem	(a7)+, $0x6	/ d1-d2
	jsr	DrawMouseCursor_
	clr	gCursorHideLevel_
	bra.s	SetCurAnimFlag
SetCurHidden:		/ 0x2f9f4
	move.l	8(a6), gCursor_
SetCurAnimFlag:		/ 0x2f9fc
	cmpi.l	$gCursors_+816, gCursor_
	seq	gCursorAnimate_
	beq.s	SetCurDone
	cmpi.l	$gCursors_+408, gCursor_
	seq	gCursorAnimate_
SetCurDone:		/ 0x2fa1e
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void InitCursor(void)
/
/ Selects the standard cutlass cursor gCursors[0] and redraws it.
	.globl	InitCursor_
InitCursor_:
	clr	gCursorAnimate_
	tst	gCursorHideLevel_
	bne.s	InitCurSelect
	lea	gCursor_, a0
	cmpi.l	$gCursors_, (a0)
	beq.s	InitCurDone
	addq	$1, gCursorHideLevel_
	jsr	RestoreUnderCursor_
InitCurSelect:		/ 0x2fa4a
	move.l	$gCursors_, gCursor_
	move	gMousePos_, d1
	move	gMousePos_+2, d2
	movem	$0x6000, -(a7)	/ d1-d2
	jsr	SaveUnderCursor_
	movem	(a7)+, $0x6	/ d1-d2
	jsr	DrawMouseCursor_
	clr	gCursorHideLevel_
InitCurDone:		/ 0x2fa7a
	rts

/ ----------------------------------------------------------------------
/ void SetMousePosition(Point *pt)
/
/ Queues *pt as the new mouse position (gMouseSetPos, gMouseSetPending), VblMouseHandler applies
/ it.
/ Named: requests a new mouse position (applied by the VBL handler)
	.globl	SetMousePosition_
SetMousePosition_:
	movea.l	4(a7), a0
	move.l	(a0), gMouseSetPos_
	st	gMouseSetPending_
	rts

/ ----------------------------------------------------------------------
/ void ShieldCursor(Rect *r)
/
/ Registers (no frame, saves nothing, clobbers D0-D2, and A0-A2 when it hides the cursor): in A0 =
/ Rect * in screen coordinates. Does nothing if the cursor is already hidden. D2 = 16 margin, D0/D1
/ = the cursor's area, x (gCursorTopLeft.h & ~15) - 16 .. + 48 and y gCursorTopLeft.v - 16 .. + 36
/ (the 32 x 20 saved area plus about 16 pixels all round), each clipped to r, if they overlap
/ (touching counts) HideCursor and gCursorShielded = 0xFF. Pair with UnshieldCursor. Callers
/ (DrawLineLow, SetPixel, FillRectLow, CopyBitsLow) reload D0-D2/A0 afterwards.
	.globl	ShieldCursor_
ShieldCursor_:
/ cursor already hidden: nothing to do
	tst	gCursorHideLevel_
	bne.s	ShldDone
/ D0/D1 = cursor chunk x (gCursorTopLeft.h & ~15) .. + 32, widened by D2 = 16 to -16 .. +48
	move	gCursorTopLeft_, d0
	and	$-16, d0
	move	d0, d1
	add	$16, d1
	add	$16, d1
	move	$16, d2
	sub	d2, d0
	add	d2, d1
/ clip to r->left / r->right, D1 < D0 -> no horizontal overlap
	cmp	(a0), d0
	bge.s	ShldClipRight
	move	(a0), d0
ShldClipRight:		/ 0x2fab8
	cmp	4(a0), d1
	ble.s	ShldTestH
	move	4(a0), d1
ShldTestH:		/ 0x2fac2
	cmp	d0, d1
	blt.s	ShldDone
/ D0/D1 = gCursorTopLeft.v .. + 20, widened by 16 to -16 .. +36, clip to r->top / r->bottom
	move	gCursorTopLeft_+2, d0
	move	d0, d1
	add	$20, d1
	sub	d2, d0
	add	d2, d1
	cmp	2(a0), d0
	bge.s	ShldClipBottom
	move	2(a0), d0
ShldClipBottom:		/ 0x2fae0
	cmp	6(a0), d1
	ble.s	ShldTestV
	move	6(a0), d1
ShldTestV:		/ 0x2faea
	cmp	d0, d1
	blt.s	ShldDone
/ overlap: HideCursor (clobbers A0-A2) and gCursorShielded = 0xFF
	bsr	HideCursor_
	st	gCursorShielded_
ShldDone:		/ 0x2faf8
	rts

/ ----------------------------------------------------------------------
/ void UnshieldCursor(void)
/
/ Registers (no inputs, no frame, saves nothing): if gCursorShielded is 0 only the condition codes
/ change. Otherwise clears it and BRA ShowCursor (tail call - ShowCursor returns to our caller),
/ which changes D0 and, when the hide level reaches 0, redraws the cursor and clobbers D0-D2/A0-A2.
/ Reached by JSR at the end of DrawLineLow, FillRectLow and CopyBitsLow, and as the return address
/ pushed by SetPixel.
	.globl	UnshieldCursor_
UnshieldCursor_:
/ not shielded: return with only the condition codes changed
	tst.b	gCursorShielded_
	beq.s	UnshDone
/ clear the flag and tail-call ShowCursor: its RTS returns to our caller
	clr.b	gCursorShielded_
	bra	ShowCursor_
UnshDone:		/ 0x2fb0c
	rts

	.shrd
gIkbdPacketLen_:
	.byte	8, 6, 3, 3, 3, 3, 7, 3, 2, 2	/ bytes per IKBD packet for headers 0xF6..0xFF: 8 6 3 3 3 3 7 3 2 2
gFakeButtonPackets_:
	.word	0x0A02, 0x0901	/ Insert make / break 0x0A 0x02 (left button), ClrHome make / break 0x09 0x01 (right)
/ gCursors[6]: 0 cutlass (standard), 1 blue cutlass (treasure map), 2/3 hourglass with orange sand (animation frames), 4/5 hourglass with white/blue sand (animation frames). Rendered: images/cursors/cursors.png
	.globl	gCursors_
gCursors_:
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0x0C00, 0x0000, 0x0380, 0x0C00
	.word	0x0000, 0x0000, 0x0F80, 0x0000
	.word	0x0000, 0x0000, 0x0C40, 0x0000
	.word	0x0000, 0x0000, 0x0B00, 0x0000
	.word	0x0000, 0x0000, 0x0B00, 0x0000
	.word	0x0000, 0x0000, 0x0180, 0x0000
	.word	0x0000, 0x0000, 0x0180, 0x0000
	.word	0x4000, 0x4000, 0xE000, 0xE000
	.word	0xE000, 0xF000, 0x7000, 0x7000
	.word	0x7800, 0x3800, 0x3C00, 0x1C00
	.word	0x1C00, 0x0F80, 0x0F80, 0x0C40
	.word	0x0B00, 0x0B00, 0x0180, 0x0180
	.word	0x0001, 0x0002, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0380, 0x0000, 0x0000, 0x0000
	.word	0x0F80, 0x0000, 0x0000, 0x0000
	.word	0x0C40, 0x0000, 0x0000, 0x0000
	.word	0x0B00, 0x0000, 0x0000, 0x0000
	.word	0x0B00, 0x0000, 0x0000, 0x0000
	.word	0x0180, 0x0000, 0x0000, 0x0000
	.word	0x0180, 0x0000, 0x4000, 0x4000
	.word	0xE000, 0xE000, 0xE000, 0xF000
	.word	0x7000, 0x7000, 0x7800, 0x3800
	.word	0x3C00, 0x1C00, 0x1C00, 0x0F80
	.word	0x0F80, 0x0C40, 0x0B00, 0x0B00
	.word	0x0180, 0x0180, 0x0001, 0x0002
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0
	.word	0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0
	.word	0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0
	.word	0x0FE0, 0x0100, 0x0100, 0x0100
	.word	0x0FE0, 0x0000, 0x0000, 0x0000
	.word	0x07C0, 0x0000, 0x0000, 0x0000
	.word	0x0380, 0x0000, 0x0000, 0x0000
	.word	0x0100, 0x0000, 0x0000, 0x0000
	.word	0x0380, 0x0280, 0x0280, 0x0280
	.word	0x07C0, 0x07C0, 0x07C0, 0x07C0
	.word	0x0FE0, 0x0EE0, 0x0EE0, 0x0EE0
	.word	0x0FE0, 0x0FE0, 0x0FE0, 0x0FE0
	.word	0x1FF0, 0x1C70, 0x1C70, 0x1C70
	.word	0x1FF0, 0x0000, 0x0000, 0x0000
	.word	0x1FF0, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0xFFFE, 0x7FFC, 0x7FFC, 0x7FFC
	.word	0x7FFC, 0x5FF4, 0x5FF4, 0x4FE4
	.word	0x47C4, 0x4384, 0x47C4, 0x4FE4
	.word	0x5FF4, 0x5FF4, 0x7FFC, 0x7FFC
	.word	0x7FFC, 0x7FFC, 0xFFFE, 0x0000
	.word	0x0007, 0x0009, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x1FF0, 0x1FF0
	.word	0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0
	.word	0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0
	.word	0x1FF0, 0x1FF0, 0x0FE0, 0x0380
	.word	0x0380, 0x0380, 0x0FE0, 0x0000
	.word	0x0000, 0x0000, 0x07C0, 0x0000
	.word	0x0000, 0x0000, 0x0380, 0x0000
	.word	0x0000, 0x0000, 0x0100, 0x0000
	.word	0x0000, 0x0000, 0x0380, 0x0380
	.word	0x0380, 0x0380, 0x07C0, 0x06C0
	.word	0x06C0, 0x06C0, 0x0FE0, 0x0FE0
	.word	0x0FE0, 0x0FE0, 0x0FE0, 0x0EE0
	.word	0x0EE0, 0x0EE0, 0x1FF0, 0x1EF0
	.word	0x1EF0, 0x1EF0, 0x1FF0, 0x0000
	.word	0x0000, 0x0000, 0x1FF0, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0xFFFE, 0x7FFC
	.word	0x7FFC, 0x7FFC, 0x7FFC, 0x5FF4
	.word	0x5FF4, 0x4FE4, 0x47C4, 0x4384
	.word	0x47C4, 0x4FE4, 0x5FF4, 0x5FF4
	.word	0x7FFC, 0x7FFC, 0x7FFC, 0x7FFC
	.word	0xFFFE, 0x0000, 0x0007, 0x0009
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xE00F, 0x1FF0, 0x1FF0, 0xE00F
	.word	0xE00F, 0x1FF0, 0x1FF0, 0xE00F
	.word	0xE00F, 0x1FF0, 0x1FF0, 0xE00F
	.word	0xFEFF, 0x0100, 0x0100, 0xF01F
	.word	0xFFFF, 0x0000, 0x0000, 0xF01F
	.word	0xFFEF, 0x0000, 0x0000, 0xF82F
	.word	0xF7CF, 0x0000, 0x0000, 0xF44F
	.word	0xF38F, 0x0000, 0x0000, 0xF28F
	.word	0xF54F, 0x0280, 0x0280, 0xF44F
	.word	0xF82F, 0x07C0, 0x07C0, 0xF82F
	.word	0xF11F, 0x0EE0, 0x0EE0, 0xF01F
	.word	0xF01F, 0x0FE0, 0x0FE0, 0xF01F
	.word	0xE38F, 0x1C70, 0x1C70, 0xE00F
	.word	0xFFFF, 0x0000, 0x0000, 0xE00F
	.word	0xFFFF, 0x0000, 0x0000, 0xE00F
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0xFFFF, 0x0000, 0x0000, 0xFFFF
	.word	0x0000, 0x0000, 0x0000, 0x0000
	.word	0xFFFE, 0x7FFC, 0x7FFC, 0x7FFC
	.word	0x7FFC, 0x5FF4, 0x5FF4, 0x4FE4
	.word	0x47C4, 0x4384, 0x47C4, 0x4FE4
	.word	0x5FF4, 0x5FF4, 0x7FFC, 0x7FFC
	.word	0x7FFC, 0x7FFC, 0xFFFE, 0x0000
	.word	0x0007, 0x0009, 0xFFFF, 0x0000
	.word	0x0000, 0xFFFF, 0xFFFF, 0x0000
	.word	0x0000, 0xFFFF, 0xE00F, 0x1FF0
	.word	0x1FF0, 0xE00F, 0xE00F, 0x1FF0
	.word	0x1FF0, 0xE00F, 0xE00F, 0x1FF0
	.word	0x1FF0, 0xE00F, 0xFC7F, 0x0380
	.word	0x0380, 0xF01F, 0xFFFF, 0x0000
	.word	0x0000, 0xF01F, 0xFFEF, 0x0000
	.word	0x0000, 0xF82F, 0xF7CF, 0x0000
	.word	0x0000, 0xF44F, 0xF38F, 0x0000
	.word	0x0000, 0xF28F, 0xF44F, 0x0380
	.word	0x0380, 0xF44F, 0xF92F, 0x06C0
	.word	0x06C0, 0xF82F, 0xF01F, 0x0FE0
	.word	0x0FE0, 0xF01F, 0xF11F, 0x0EE0
	.word	0x0EE0, 0xF01F, 0xE10F, 0x1EF0
	.word	0x1EF0, 0xE00F, 0xFFFF, 0x0000
	.word	0x0000, 0xE00F, 0xFFFF, 0x0000
	.word	0x0000, 0xE00F, 0xFFFF, 0x0000
	.word	0x0000, 0xFFFF, 0xFFFF, 0x0000
	.word	0x0000, 0xFFFF, 0x0000, 0x0000
	.word	0x0000, 0x0000, 0xFFFE, 0x7FFC
	.word	0x7FFC, 0x7FFC, 0x7FFC, 0x5FF4
	.word	0x5FF4, 0x4FE4, 0x47C4, 0x4384
	.word	0x47C4, 0x4FE4, 0x5FF4, 0x5FF4
	.word	0x7FFC, 0x7FFC, 0x7FFC, 0x7FFC
	.word	0xFFFE, 0x0000, 0x0007, 0x0009	/ 20 rows x 4 interleaved bit-plane words

	.bssd
gKeyMap_:
	.blkb	16	/ keys held down, set / cleared by the IKBD handler (Mac bit order)
	.globl	gModifiers_
gModifiers_:
	.blkb	2	/ EventModifiers: key bits from IKBD scan codes, button bit from mouse packets, copied into EventRecord.modifiers
gOldIkbdSys_:
	.blkb	4	/ TOS ikbdsys handler saved by InstallKeyboardHandler, called first by IkbdSysHandler
gIkbdSkip_:
	.blkb	2	/ IKBD packet bytes still to skip
gKeytblNormal_:
	.blkb	4	/ TOS key table (Keytbl): scan code -> ASCII, unshifted
gKeytblShift_:
	.blkb	4	/ TOS key table, Shift
gKeytblCaps_:
	.blkb	4	/ TOS key table, Caps Lock
	.globl	gCursorScreen_
gCursorScreen_:
	.blkb	4	/ screen base the cursor is drawn into (InitMouseDriver)
gCursor_:
	.blkb	4	/ current cursor (SetCursor / InitCursor)
/ gMouseDelta: mouse motion accumulated by the IKBD packet handler (h = dx, v = dy) (was gMouseDelta.h / gMouseDelta.v) - FixMergedGlobals.java
gMouseDelta_:
	.blkb	4	/ mouse movement since the last VBL, h then v (IKBD packets + arrow-key emulation), applied and cleared at 0x2f2d8
/ gMousePos: mouse position in screen pixels (h = x 0..319, v = y 0..199) (was gMousePos.h / gMousePos.v) - FixMergedGlobals.java
	.globl	gMousePos_
gMousePos_:
	.blkb	4	/ mouse x, 0..319 (clamped in the mouse handler at 0x2f2ee)
/ gCursorTopLeft: top-left of the drawn cursor sprite (position - hot spot) (was gCursorTopLeft.h / gCursorTopLeft.v) - FixMergedGlobals.java
gCursorTopLeft_:
	.blkb	4	/ screen x of the cursor image's left edge (mouse x - hotspot), set by SaveUnderCursor
gMouseSetPos_:
	.blkb	4	/ position queued by SetMousePosition
gMouseSetPending_:
	.blkb	2	/ 0xFF00 (st on the high byte) while gMouseSetPos waits for VblMouseHandler
gOldJoyVec_:
	.blkb	4	/ TOS joyvec saved by InitMouseDriver
gOldMouseVec_:
	.blkb	4	/ TOS mousevec saved when HandleMousePacket is installed (0x2f85e)
gKbdVecs_:
	.blkb	4	/ Kbdvbase() table kept by InitMouseDriver for RemoveMouseDriver
gCursorHideLevel_:
	.blkb	2	/ HideCursor increments, ShowCursor decrements, the cursor is drawn at 0
gCursorShielded_:
	.blkb	2	/ CursorShield: .shielded = 0xFF while drawing over the cursor, cleared by InitMouseDriver (clr.w)
	.globl	gMouseButtons_
gMouseButtons_:
	.blkb	2	/ IKBD mouse button bits: 2 = left, 1 = right, Button() returns gMouseButtons & 2
gJoystick_:
	.blkb	2	/ last joystick 1 state byte (HandleJoystickPacket)
gVblSlot_:
	.blkb	4	/ VBL queue slot holding VblMouseHandler
	.globl	gVblCount_
gVblCount_:
	.blkb	4	/ incremented every VBL
	.globl	gMouseKeysEnabled_
gMouseKeysEnabled_:
	.blkb	2	/ non-zero: the arrow keys move the mouse (off during the battle engines)
gCursorAnimate_:
	.blkb	2	/ non-zero: the VBL flips the hourglass frames (gCursors 2<->3, 4<->5)
gCursorAnimNext_:
	.blkb	4	/ gVblCount of the next animated-cursor frame
/ gCursorSaveBuf: Background under the mouse cursor (320 bytes): up to 20 rows of 2 x 16-pixel chunks x 4 planes (16 bytes), or 1 chunk (8 bytes) at the screen edge, filled by SaveUnderCursor, put back by RestoreUnderCursor.
gCursorSaveBuf_:
	.blkb	322
