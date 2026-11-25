/*
 * PIRATES.PRG - the junk exception vectors (C_CODE 1, copy protection): the
 * C version of vectors.s.
 *
 * While PIRATES.DAT runs, the loader points 14 exception vectors at odd
 * addresses made from the copyright string: bus error (0x10), trace (0x24),
 * trap #0 (0x80), traps #3 to #12 (0x8C-0xB0) and trap #15 (0xBC). An odd
 * vector would crash at once if the exception were taken, but the game never
 * raises them; it checks their CRC instead (VerifyLoaderVectors_A / _B in
 * source/dat/src/diskchk.s), and wipes memory if they are not the loader's.
 * The values are 4-byte pieces of copyright[] with bit 0 set, read from
 * offset 0, then (2 bytes skipped) from offset 6 on: "Pira" | 1 for the bus
 * error vector, "s! S" | 1 for trace, and so on.
 *
 * Form, compared with the assembly:
 * - The assembly runs the rest of each routine in supervisor mode by calling
 *   Supexec with its own return address (SupexecRestOfCaller). Here the work
 *   is a separate function that Supexec runs.
 * - The assembly writes each vector and then sets bit 0 in place; here the
 *   value is written with bit 0 already set. The vectors end up the same.
 */
#include <osbind.h>

#define VECTOR(a)	(*(long *)(a))
#define TRAP3		0x8CL		/* traps #3-#12: 10 vectors from here */

extern char copyright[];		/* main.c */

static long savedVectors[14];		/* 0x107E0: the vectors TOS had */

/*
 * 0x10488: the work of InstallJunkVectors, in supervisor mode: saves the 14
 * vectors and puts in the junk values.
 */
static InstallSuper()
{
	register char *src;
	register long *save, *vec;
	register int i;

	src = copyright;
	save = savedVectors;
	*save++ = VECTOR(0x10L);
	VECTOR(0x10L) = *(long *)src | 1;
	src += 4 + 2;
	*save++ = VECTOR(0x24L);
	VECTOR(0x24L) = *(long *)src | 1;
	src += 4;
	*save++ = VECTOR(0x80L);
	VECTOR(0x80L) = *(long *)src | 1;
	src += 4;
	for (i = 0, vec = (long *)TRAP3; i < 10; i++, vec++, src += 4) {
		*save++ = *vec;
		*vec = *(long *)src | 1;
	}
	*save = VECTOR(0xBCL);
	VECTOR(0xBCL) = *(long *)src | 1;
}

/*
 * 0x104F0: the work of RestoreVectors, in supervisor mode: puts back the 14
 * vectors InstallSuper saved.
 */
static RestoreSuper()
{
	register long *save, *vec;
	register int i;

	save = savedVectors;
	VECTOR(0x10L) = *save++;
	VECTOR(0x24L) = *save++;
	VECTOR(0x80L) = *save++;
	for (i = 0, vec = (long *)TRAP3; i < 10; i++)
		*vec++ = *save++;
	VECTOR(0xBCL) = *save;
}

InstallJunkVectors()
{
	Supexec(InstallSuper);
}

RestoreVectors()
{
	Supexec(RestoreSuper);
}
