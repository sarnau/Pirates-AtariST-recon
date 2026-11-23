/ trace.s - module 34, part 6 of 6 (0x28D78-0x28D87): ClearTraceVector.
/
/ Called (bsr) from AfterDiskCheck_WipeProtection in resprot.s. See
/ resprot.s for the module's files and the assembler conventions.

	.shri

/ ----------------------------------------------------------------------
/ void ClearTraceVector(void)
/
/ Supervisor: trace vector ($24) = 0. Only called from AfterDiskCheck_WipeProtection.
	.globl	ClearTraceVector_
ClearTraceVector_:
	jsr	SupexecRestOfCaller_
	.word	0x21FC, 0x0000, 0x0000, 0x0024	/ move.l $0, 0x24.w
	rts
