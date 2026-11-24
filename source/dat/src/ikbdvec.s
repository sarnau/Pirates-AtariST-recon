/ ikbdvec.s - the glue of ikbd.c that C cannot express (C_CODE 1): the three
/ KBDVECS entries InitMouseDriver installs. Everything else of module 44 is
/ C (ikbd.c).
/
/ * kv->ikbdsys: TOS's ACIA interrupt calls it without arguments. As in
/   ikbd.s, it first runs the TOS handler (gOldIkbdSys) with D0 cleared and
/   the other registers as TOS left them, and uses the byte TOS leaves in D0.
/ * kv->mousevec / kv->joyvec: TOS passes the packet in A0.
/ Each entry keeps the scratch registers (D0-D2/A0-A2) that the assembly
/ handler left alone, because its C part may change them.
/ The entry names are not ikbd.s's, so a check build (C_CHECK) links this
/ file beside ikbd.s; there the calls below reach ikbd.s's HandleMousePacket
/ and HandleJoystickPacket (the C ones are renamed), but nothing installs
/ these entries: the game runs ikbd.s's InitMouseDriver.
/
/ Assembler conventions: see ikbd.s (movem takes the raw mask, reversed for
/ -(a7)).

	.shri

/ ----------------------------------------------------------------------
/ void IkbdSysVec(void)
/
/ kv->ikbdsys, ikbd.s's IkbdSysHandler (0x2F0B4): the TOS handler, then
/ IkbdSysByte(D0) (ikbd.c).
	.globl	IkbdSysVec_
IkbdSysVec_:
	clr.l	d0			/ the byte, if TOS leaves none
	movea.l	gOldIkbdSys_, a0	/ the TOS ikbdsys handler (ikbd.c)
	jsr	(a0)			/ leaves the received byte in D0 (undocumented)
	movem.l	$0x60, -(a7)		/ a1-a2
	move.l	d0, -(a7)		/ IkbdSysByte(long b)
	jsr	IkbdSysByte_
	addq.l	$4, a7
	movem.l	(a7)+, $0x600		/ a1-a2
	rts

/ ----------------------------------------------------------------------
/ void MousePacketVec(void)
/
/ kv->mousevec (0x2F786): HandleMousePacket(A0) (ikbd.c).
	.globl	MousePacketVec_
MousePacketVec_:
	movem.l	$0x2060, -(a7)		/ d2/a1-a2
	move.l	a0, -(a7)		/ HandleMousePacket(packet)
	jsr	HandleMousePacket_
	addq.l	$4, a7
	movem.l	(a7)+, $0x604		/ d2/a1-a2
	rts

/ ----------------------------------------------------------------------
/ void JoyPacketVec(void)
/
/ kv->joyvec (0x2F824): HandleJoystickPacket(A0) (ikbd.c).
	.globl	JoyPacketVec_
JoyPacketVec_:
	movem.l	$0x60e0, -(a7)		/ d1-d2/a0-a2
	move.l	a0, -(a7)		/ HandleJoystickPacket(packet)
	jsr	HandleJoystickPacket_
	addq.l	$4, a7
	movem.l	(a7)+, $0x706		/ d1-d2/a0-a2
	rts
