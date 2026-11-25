/*
 * PIRATES.PRG - the Line-A mouse calls in C (C_CODE 1): the C version of
 * linea.s.
 *
 * Line-A functions are called through the opcodes $A000-$A00F, which raise
 * the Line-A exception. C cannot produce such an opcode, and the 3.0.5
 * compiler has no inline assembly, so each routine keeps its opcodes in a
 * word array and the C calls the array as a function. The 68000 has no
 * instruction cache, so data can be run as code. The arrays hold exactly the
 * words of linea.s.
 *
 * The Line-A handlers change D0-D2 and A0-A2 (A000 returns its pointers
 * there), the registers the compiler does not keep across a call anyway.
 */

/* $A000 init (returns the Line-A variables), $A00A hide mouse, rts */
static int lineaInitHide[] = { 0xA000, 0xA00A, 0x4E75 };

/* $A009 show mouse, rts */
static int lineaShow[] = { 0xA009, 0x4E75 };

/* 0x10474: Line-A init, then hide the mouse (runs lineaInitHide). */
LineA_InitHideMouse()
{
	(*(int (*)())lineaInitHide)();
}

/* 0x1047A: Line-A show mouse (runs lineaShow). Not called by the loader. */
LineA_ShowMouse()
{
	(*(int (*)())lineaShow)();
}
