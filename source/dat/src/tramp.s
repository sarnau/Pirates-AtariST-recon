/ tramp.s - module 34, part 2 of 6 (0x2857C-0x2857F): trampoline_to_diskcheck.
/
/ A lone bra.w into OpenResFile's disk-check path (resprot.s), between
/ ReopenResFile (reopen.c) and CloseResFileHandles (closeres.c). The
/ assembler resolves a branch only within its file, so the bra is written as
/ .word with its fixed displacement. See resprot.s for the module's files and
/ the assembler conventions.

	.shri

/ ----------------------------------------------------------------------
/ ulong trampoline_to_diskcheck(void)
/
/ Not a real function: a lone BRA.W 0x2869C. OpenResFile's self-patched word at
/ 0x28682 (0xAF7D + CRC 0xB083 = 0x6000, BRA.W) jumps here, and from here back into OpenResFile's
/ disk-check
/ path: DiskProtectionCheck / key-disk prompt, DecryptOpenResFile(key), wipe, backup-disk prompt,
/ check B, open
/ and map read. The decompile follows that code and reads OpenResFile's frame through A6
/ (unaff_A6).
	.globl	trampoline_to_diskcheck_
trampoline_to_diskcheck_:
	.word	0x6000, 0x011E	/ bra diskcheck_retry_ (0x2869C, in OpenResFile, resprot.s)
