/ resprot.s - module 34, part 4 of 6 (0x285C6-0x28981): the copy protection
/ in the Resource Manager, and the module's data.
/
/ Module 34 of the map is the Resource Manager with the protection in its
/ middle. The rebuild keeps it as six files, linked in this order:
/ reopen.c (ReopenResFile), tramp.s (trampoline_to_diskcheck),
/ closeres.c (CloseResFileHandles), resprot.s, resource.c (CloseResFiles ...
/ EnsureResFileOpen) and trace.s (ClearTraceVector). The C parts have no data
/ of their own, so the split gives the bytes of one module.
/
/ This file is MWC output edited by hand into the protection, and is kept in
/ that form: OpenResFile with movem -(sp), bsr, 'ori.b $0, d0' fillers (four
/ zero bytes each) and encrypted words, DecryptOpenResFile and
/ AfterDiskCheck_WipeProtection. The module's two variables, gResFileList and
/ gKeyDiskRetried, are here in .shrd, where C would use .prvd.
/
/ Encryption: the words below marked 'encrypted' are stored as they are on
/ disk, because that is what the shipped binary holds. At run time
/ * 0x28682 += CRC16(0x1F37A, 275 words) = 0xB083, giving 0x6000 (bra.w), and
/ * DecryptOpenResFile adds / subtracts the disk key 0x3E0F to the rest
/   (0x28836, 0x28876-0x2887F, 0x288BC, 0x288D6-0x288F7),
/ then wipes itself. Each such word's comment gives the decrypted instruction.
/ (See analysis/disk_protection.md and analysis/diskchk.py.)
/
/ Branches into the other files of the module (EnsureResFileOpen in
/ resource.c, ClearTraceVector in trace.s) are written as .word with their
/ fixed displacement: the assembler resolves a branch only within its file.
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
/ short OpenResFile(short fileIndex)
/
/ short OpenResFile(short fileIndex): open APIRATES.REZ (0) or BPIRATES.REZ (1) from gResFileNames.
/ Reads the 16-byte resource header, allocates mapLength, reads the map (only the low 16 bits of
/ mapLength, 0x288B6, sign-extended by read), fills the map's
/ header copy / next / fileRef / fileIndex, pushes it on gResFileList, then loads every
/ resource with the resPreload attribute (0x04). Returns 1, or 0 on error.
/ First call (fileIndex 0): code-CRC self-patch at 0x28682, vector check A, track-79 disk
/ check, DecryptOpenResFile(key), wipe, backup-disk prompt, check B. The bytes marked
/ 'decrypted' were patched into this database by DecryptOpenResFile.java, on disk they are
/ encrypted (stored value in each EOL comment).
	.globl	OpenResFile_
OpenResFile_:
	link	a6, $-40
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	movem.l	$0x1f1c, -(a7)	/ d3-d7/a3-a5
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	move	8(a6), d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	bne	CheckBAndOpen
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	DiskProtectionCheck_, a0
	move	protect_code_words_, d5
	move	$-1, d0
	ori.b	$0, d0
	ori.b	$0, d0
	move	$0x8005, d3
/ CRC16(0x1f37a, 275 words, init 0xFFFF, poly 0x8005) = 0xB083 is added to the word at 0x28682.
	jsr	CRC16_Words_
	lea	PatchedBra(pc), a0
	add	d0, (a0)	/ [SMC] adds CRC 0xB083 to 0x28682 -> BRA.W
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
PatchedBra:		/ 0x28682
/ Self-patched: 0xAF7D + 0xB083 = 0x6000 -> BRA.W 0x2857c -> BRA.W 0x2869c.
/ Tampered protection code leaves a Line-A opcode here instead.
/ SMC target: 0xAF7D + 0xB083 = 0x6000 (by 0x28670)
	.word	0xAF7D, 0xFEF8	/ decrypts to: bra trampoline_to_diskcheck_, decrypted: stored AF7D, +0xB083 code CRC (0x28670)
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	move.l	d0, -(a7)
	trap	$1	/ GEMDOS (opcode not found)
	addq	$4, a7
diskcheck_retry_:
	jsr	VerifyVectorsA_
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	jsr	DiskProtectionCheck_	/ returns to 0x286d8 (ret+16), fall-through overridden
/ Decoy: DiskProtectionCheck returns to 0x286d8, so this addq/jsr/cmp #6969 never runs.
	addq	$4, a7
	jsr	VerifyVectorsB_
	cmp	$0x1B39, d0
	.word	0x6F00, 0x0654	/ ble EnsureResFileOpen_ (0x28D2A, resource.c)
/ Real return point. Result <= 0 -> prompt for the key disk and retry, else D6 = key.
	move.l	d0, d0
	ble	PromptKeyDisk
	move	d0, d6
	bsr	DecryptOpenResFile_
	bra	AfterDiskCheck_WipeProtection_

/ ----------------------------------------------------------------------
/ void DecryptOpenResFile(short key)
/
/ key passed in D6 (disk-check result)
	.globl	DecryptOpenResFile_
DecryptOpenResFile_:
/ SMC target: zeroed after use by 0x287ae
	jsr	SupexecRestOfCaller_
	ori.b	$0, d0
	ori.b	$0, d0
	move	d6, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	EncShift(pc), a0
	sub	d0, (a0)	/ [SMC] decrypt: 0x28836 -= key
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	EncPushMap(pc), a0
	ori.b	$0, d0
	sub	d0, (a0)	/ [SMC] decrypt: 0x288bc -= key
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	EncReadHdr(pc), a0
	lea	EncReadHdrLast(pc), a1
DecAddLoop:		/ 0x2875c
	add	d0, (a0)+	/ [SMC] decrypt: 0x28876..0x2887e += key
	cmpa.l	a1, a0
	bls.s	DecAddLoop
	lea	EncFillHdr(pc), a0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	EncFillLast(pc), a1
DecSubLoop:		/ 0x28772
	sub	d0, (a0)+	/ [SMC] decrypt: 0x288d6..0x288f6 -= key
	ori.b	$0, d0
	cmpa.l	a1, a0
	bls.s	DecSubLoop
DecryptorEnd:		/ 0x2877c
	ori.b	$0, d0
	ori.b	$0, d0
	rts
PromptKeyDisk:		/ 0x28786
	move	$1, gKeyDiskRetried_
	move.l	gKeyDiskPromptArgs_, -(a7)
	move.l	gKeyDiskPrompt_, -(a7)
	jsr	PromptInsertDisk_
	addq	$8, a7
	bra	diskcheck_retry_

/ ----------------------------------------------------------------------
/ ulong AfterDiskCheck_WipeProtection(void)
/
/ Retries DiskProtectionCheck, then overwrites the protection code $1F37A..$1F516 with $4ED0
/ (JMP (A0)), clears the trace vector and runs VerifyLoaderVectors_B.
	.globl	AfterDiskCheck_WipeProtection_
AfterDiskCheck_WipeProtection_:
/ Wipe the decryptor, then if the key disk was prompted for, ask for the backup copy
/ of Disk A and loop until the disk check fails (key disk removed).
/ Then fill DiskProtectionCheck with $4ED0, clear the trace vector, run check B.
	lea	DecryptOpenResFile_(pc), a0
	lea	DecryptorEnd(pc), a1
WipeDecryptor:		/ 0x287ae
	clr	(a0)+	/ [SMC] zeroes the decryptor 0x286e8..0x2877b
	cmpa.l	a1, a0
	bcs.s	WipeDecryptor
	jsr	IsFloppyMode_
	move	d0, d0
	beq.s	WipeDiskCheck
	tst	gKeyDiskRetried_
	beq.s	WipeDiskCheck
BackupPrompt:		/ 0x287c6
	move.l	gKeyDiskPromptArgs_, -(a7)
	move.l	gBackupDiskPrompt_, -(a7)
	jsr	PromptInsertDisk_
	addq	$8, a7
	jsr	DiskProtectionCheck_
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	move.l	d0, d0
	bgt.s	BackupPrompt
WipeDiskCheck:		/ 0x287f4
	lea	DiskProtectionCheck_, a0
	lea	CRC16_Words_, a1
	subq	$4, a1
	move	$0x4ED0, d0
WipeLoop:		/ 0x28806
	move	d0, (a0)+	/ [SMC] fills DiskProtectionCheck 0x1f37a..0x1f515 with $4ED0 (JMP (A0))
	cmpa.l	a1, a0
	bcs.s	WipeLoop
	.word	0x6100, 0x056A	/ bsr ClearTraceVector_ (0x28D78, trace.s)
CheckBAndOpen:		/ 0x28810
	jsr	VerifyVectorsB_
	move	8(a6), -(a7)
	jsr	OpenResFileWithDiskPrompt_
	addq	$2, a7
	clr	-(a7)
	move	8(a6), d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ext.l	d0
EncShift:		/ 0x28836
/ SMC target: decrypted by DecryptOpenResFile (key 0x3E0F)
	.word	0x2397	/ decrypts to: lsl.l $2, d0, decrypted: stored 2397, -key (0x2872c)
	lea	gResFileNames_, a0
	adda.l	d0, a0
	move.l	(a0), -(a7)
	jsr	open_
	addq	$6, a7
	move	d0, d5
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	cmpi	$-1, d0
	bne.s	ReadHeader
ReturnFail:		/ 0x2886a
	clr	d0
	bra	ExitOpen
ReadHeader:		/ 0x28870
	jsr	PurgeResources_
EncReadHdr:		/ 0x28876
/ SMC target: decrypted by DecryptOpenResFile (key 0x3E0F)
	.word	0x3201	/ decrypts to: moveq $16, d0, decrypted: stored 3201, +key (0x2875c)
	.word	0x00F1	/ decrypts to: move d0, -(a7), decrypted: stored 00F1, +key (0x2875c)
	.word	0x0A5F, 0xC1E1	/ decrypts to: pea -16(a6), decrypted: stored 0A5F, +key (0x2875c)
EncReadHdrLast:		/ 0x2887e
	.word	0x00F6	/ decrypts to: move d5, -(a7), decrypted: stored 00F6, +key (0x2875c)
	jsr	read_
	addq	$8, a7
	move.l	-4(a6), -(a7)
	jsr	NewPtr_
	addq	$4, a7
	movea.l	d0, a3
	move.l	a3, d0
	bne.s	ReadMap
	move	d5, -(a7)
	jsr	close_
	addq	$2, a7
	bra.s	ReturnFail
ReadMap:		/ 0x288a6
	clr	-(a7)
	move.l	-12(a6), -(a7)
	move	d5, -(a7)
	jsr	lseek_
	addq	$8, a7
	move	-2(a6), d0
	move	d0, -(a7)
EncPushMap:		/ 0x288bc
/ SMC target: decrypted by DecryptOpenResFile (key 0x3E0F)
	.word	0x6D1A	/ decrypts to: move.l a3, -(a7), decrypted: stored 6D1A, -key (0x28746)
	move	d5, -(a7)
	jsr	read_
	addq	$8, a7
	move.l	gResFileList_, 16(a3)
	move.l	a3, gResFileList_
EncFillHdr:		/ 0x288d6
/ SMC target: decrypted by DecryptOpenResFile (key 0x3E0F)
	.word	0x64BD, 0x3DFF	/ decrypts to: move.l -16(a6), (a3), decrypted: stored 64BD, -key (0x28772)
	.word	0x657D, 0x3E03, 0x3E13	/ decrypts to: move.l -12(a6), 4(a3), decrypted: stored 657D, -key (0x28772)
	.word	0x657D, 0x3E07, 0x3E17	/ decrypts to: move.l -8(a6), 8(a3), decrypted: stored 657D, -key (0x28772)
	.word	0x657D, 0x3E0B, 0x3E1B	/ decrypts to: move.l -4(a6), 12(a3), decrypted: stored 657D, -key (0x28772)
	.word	0x7554, 0x3E23	/ decrypts to: move d5, 20(a3), decrypted: stored 7554, -key (0x28772)
	.word	0x757D, 0x3E17, 0x3E25	/ decrypts to: move 8(a6), 22(a3), decrypted: stored 757D, -key (0x28772)
EncFillLast:		/ 0x288f6
	.word	0xBC0F	/ decrypts to: moveq $0, d7, decrypted: stored BC0F, -key (0x28772)
	lea	30(a3), a5
TypeLoop:		/ 0x288fc
	cmp	28(a3), d7
	bhi.s	ReturnOk
	moveq	$0, d6
	move.l	a3, d0
	addi.l	$28, d0
	move	6(a5), -(a7)
	clr	-(a7)
	add.l	(a7)+, d0
	movea.l	d0, a4
ResLoop:		/ 0x28916
	cmp	4(a5), d6
	bgt.s	NextType
	btst	$2, 4(a4)
	beq.s	NextRes
	move	8(a6), d0
	bne.s	PreloadRes
	jsr	IsSoundPlaying_
	move	d0, d0
	bne.s	PreloadRes
	moveq	$-1, d0
	move	d0, 8(a6)
	moveq	$1, d0
	move	d0, -(a7)
	moveq	$4, d0
	move	d0, -(a7)
	jsr	PlaySelectedSound_
	addq	$4, a7
PreloadRes:		/ 0x2894a
	move.l	a3, -(a7)
	move.l	a4, -(a7)
	jsr	LoadPreloadResource_
	addq	$8, a7
NextRes:		/ 0x28956
	addq	$1, d6
	adda	$12, a4
	bra.s	ResLoop
NextType:		/ 0x2895e
	addq	$1, d7
	addq.l	$8, a5
	bra.s	TypeLoop
ReturnOk:		/ 0x28964
	moveq	$1, d0
ExitOpen:		/ 0x28966
	movem.l	(a7)+, $0x38f8	/ d3-d7/a3-a5
	unlk	a6
	rts
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0

	.shrd
	.globl	gResFileList_
gResFileList_:
	.long	0x00000000
gKeyDiskRetried_:
	.word	0x0000	/ set when the first key-disk check failed, OpenResFile then asks for the backup of Disk A too
