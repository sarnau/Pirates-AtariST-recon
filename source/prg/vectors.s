/ PIRATES.PRG - hand-written assembly: Line-A mouse calls and the
/ junk exception vectors installed while PIRATES.DAT runs.
/ The 3.0.5 assembler has no absolute-short mode, so those instructions
/ are written as .word with the mnemonic in the comment.

	.shri

	.globl	LineA_InitHideMouse_
LineA_InitHideMouse_:
	.word	0xA000
	.word	0xA00A
	rts

	.globl	LineA_ShowMouse_
LineA_ShowMouse_:
	.word	0xA009
	rts

/ Runs the rest of the caller in supervisor mode: the caller's return
/ address on the stack becomes the Supexec argument.
SupexecRestOfCaller:
	move	$38, -(a7)
	trap	$14
	addq	$6, a7
	rts

/ Saves the bus/trace/trap vectors and replaces them with odd
/ addresses taken from the copyright string.
	.globl	InstallJunkVectors_
InstallJunkVectors_:
	bsr.s	SupexecRestOfCaller
	lea	copyright_, a0
	lea	savedVectors, a2
	.word	0x24F8, 0x0010	/ move.l 0x10.w, (a2)+
	.word	0x21D8, 0x0010	/ move.l (a0)+, 0x10.w
	.word	0x00B8, 0x0000, 0x0001, 0x0010	/ ori.l $1, 0x10.w
	addq.l	$2, a0
	.word	0x24F8, 0x0024	/ move.l 0x24.w, (a2)+
	.word	0x21D8, 0x0024	/ move.l (a0)+, 0x24.w
	.word	0x00B8, 0x0000, 0x0001, 0x0024	/ ori.l $1, 0x24.w
	.word	0x24F8, 0x0080	/ move.l 0x80.w, (a2)+
	.word	0x21D8, 0x0080	/ move.l (a0)+, 0x80.w
	.word	0x00B8, 0x0000, 0x0001, 0x0080	/ ori.l $1, 0x80.w
	movea.l	$0x8C, a1
	moveq	$9, d0
L1:	move.l	(a1), (a2)+
	move.l	(a0)+, (a1)
	ori.l	$1, (a1)+
	dbf	d0, L1
	.word	0x24B8, 0x00BC	/ move.l 0xBC.w, (a2)
	.word	0x21D0, 0x00BC	/ move.l (a0), 0xBC.w
	.word	0x00B8, 0x0000, 0x0001, 0x00BC	/ ori.l $1, 0xBC.w
	rts

	.globl	RestoreVectors_
RestoreVectors_:
	bsr.s	SupexecRestOfCaller
	lea	savedVectors, a0
	.word	0x21D8, 0x0010	/ move.l (a0)+, 0x10.w
	.word	0x21D8, 0x0024	/ move.l (a0)+, 0x24.w
	.word	0x21D8, 0x0080	/ move.l (a0)+, 0x80.w
	movea.l	$0x8C, a1
	moveq	$9, d0
L2:	move.l	(a0)+, (a1)+
	dbf	d0, L2
	.word	0x21D0, 0x00BC	/ move.l (a0), 0xBC.w
	rts

	.bssd
savedVectors:
	.blkl	14
