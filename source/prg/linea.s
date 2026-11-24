/ PIRATES.PRG - hand-written assembly: the Line-A mouse calls.
/ The 3.0.5 assembler has no absolute-short mode, so Line-A opcodes are
/ written as .word.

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
