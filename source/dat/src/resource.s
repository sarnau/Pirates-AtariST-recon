/ resource.s - module 34 (0x28528-0x28D88): the Resource Manager and the
/ encrypted OpenResFile.
/
/ This module is cc output edited by hand, and is kept in that form:
/ ReopenResFile, GetResource ... EnsureResFileOpen are plain MWC code (link /
/ movem save into the frame / jsr), while OpenResFile was edited into the copy
/ protection: movem -(sp), bsr, 'ori.b $0, d0' fillers (four zero bytes
/ each), a bra.w trampoline at 0x2857C, and
/ CloseResFileHandles' 'tst 20(a5); nop' in place of a 6-byte
/ 'cmpi $0, 20(a5)'. Its two variables are in .shrd, where C would use .prvd.
/
/ Encryption: the words below marked 'encrypted' are stored as they are on
/ disk, because that is what the shipped binary holds. At run time
/ * 0x28682 += CRC16(0x1F37A, 275 words) = 0xB083, giving 0x6000 (bra.w), and
/ * DecryptOpenResFile adds / subtracts the disk key 0x3E0F to the rest
/   (0x28836, 0x28876-0x2887F, 0x288BC, 0x288D6-0x288F7),
/ then wipes itself. Each such word's comment gives the decrypted instruction.
/ (See analysis/disk_protection.md and analysis/diskchk.py.)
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
/ void ReopenResFile(ResMap *map)
/
/ Re-opens a closed resource file after a disk swap: asks for disk A or B (map->fileIndex & 1,
/ OpenResFileWithDiskPrompt), opens gResFileNames[...] and stores the GEMDOS handle in map->fileRef
/ (-1 if it fails). Callers ignore any result.
	.globl	ReopenResFile_
ReopenResFile_:
	link	a6, $-6
	move.l	a5, -(a7)
	movea.l	8(a6), a5
	move	22(a5), d0
	andi	$1, d0
	move	d0, -2(a6)
	move	-2(a6), -(a7)
	jsr	OpenResFileWithDiskPrompt_
	addq	$2, a7
	clr	-(a7)
	move	-2(a6), d0
	ext.l	d0
	lsl.l	$2, d0
	lea	gResFileNames_, a0
	adda.l	d0, a0
	move.l	(a0), -(a7)
	jsr	open_
	addq	$6, a7
	move	d0, 20(a5)
	cmpi	$-1, d0
	bne.s	L28574
	clr	d0
	bra.s	L28576
L28574:
	moveq	$1, d0
L28576:
	movea.l	(a7)+, a5
	unlk	a6
	rts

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
	bra	diskcheck_retry_	/ trampoline: BRA.W diskcheck_retry (part of OpenResFile)

/ ----------------------------------------------------------------------
/ void CloseResFileHandles(void)
/
/ If gDriveMode < 2 (floppies): close every open resource file and set its fileRef to -1,
/ ReopenResFile reopens it (with a disk prompt) when a resource is next loaded. On a hard disk the
/ files stay open.
	.globl	CloseResFileHandles_
CloseResFileHandles_:
	link	a6, $-8
	move.l	a5, -(a7)
	movea.l	gResFileList_, a5
	cmpi	$1, gDriveMode_
	bgt.s	L285c0
L28596:
	move.l	a5, -4(a6)
	move.l	-4(a6), d0
	beq.s	L285c0
	tst	20(a5)
	nop
	ble.s	L285ba
	move	20(a5), -(a7)
	jsr	close_
	addq	$2, a7
	moveq	$-1, d0
	move	d0, 20(a5)
L285ba:
	movea.l	16(a5), a5
	bra.s	L28596
L285c0:
	movea.l	(a7)+, a5
	unlk	a6
	rts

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
	bne	L28810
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
	lea	L28682(pc), a0
	add	d0, (a0)	/ [SMC] adds CRC 0xB083 to 0x28682 -> BRA.W
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
L28682:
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
	ble	EnsureResFileOpen_
/ Real return point. Result <= 0 -> prompt for the key disk and retry, else D6 = key.
	move.l	d0, d0
	ble	L28786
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
	lea	L28836(pc), a0
	sub	d0, (a0)	/ [SMC] decrypt: 0x28836 -= key
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	L288bc(pc), a0
	ori.b	$0, d0
	sub	d0, (a0)	/ [SMC] decrypt: 0x288bc -= key
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	L28876(pc), a0
	lea	L2887e(pc), a1
L2875c:
	add	d0, (a0)+	/ [SMC] decrypt: 0x28876..0x2887e += key
	cmpa.l	a1, a0
	bls.s	L2875c
	lea	L288d6(pc), a0
	ori.b	$0, d0
	ori.b	$0, d0
	lea	L288f6(pc), a1
L28772:
	sub	d0, (a0)+	/ [SMC] decrypt: 0x288d6..0x288f6 -= key
	ori.b	$0, d0
	cmpa.l	a1, a0
	bls.s	L28772
L2877c:
	ori.b	$0, d0
	ori.b	$0, d0
	rts
L28786:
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
	lea	L2877c(pc), a1
L287ae:
	clr	(a0)+	/ [SMC] zeroes the decryptor 0x286e8..0x2877b
	cmpa.l	a1, a0
	bcs.s	L287ae
	jsr	IsFloppyMode_
	move	d0, d0
	beq.s	L287f4
	tst	gKeyDiskRetried_
	beq.s	L287f4
L287c6:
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
	bgt.s	L287c6
L287f4:
	lea	DiskProtectionCheck_, a0
	lea	CRC16_Words_, a1
	subq	$4, a1
	move	$0x4ED0, d0
L28806:
	move	d0, (a0)+	/ [SMC] fills DiskProtectionCheck 0x1f37a..0x1f515 with $4ED0 (JMP (A0))
	cmpa.l	a1, a0
	bcs.s	L28806
	bsr	ClearTraceVector_
L28810:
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
L28836:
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
	bne.s	L28870
L2886a:
	clr	d0
	bra	L28966
L28870:
	jsr	PurgeResources_
L28876:
/ SMC target: decrypted by DecryptOpenResFile (key 0x3E0F)
	.word	0x3201	/ decrypts to: moveq $16, d0, decrypted: stored 3201, +key (0x2875c)
	.word	0x00F1	/ decrypts to: move d0, -(a7), decrypted: stored 00F1, +key (0x2875c)
	.word	0x0A5F, 0xC1E1	/ decrypts to: pea -16(a6), decrypted: stored 0A5F, +key (0x2875c)
L2887e:
	.word	0x00F6	/ decrypts to: move d5, -(a7), decrypted: stored 00F6, +key (0x2875c)
	jsr	read_
	addq	$8, a7
	move.l	-4(a6), -(a7)
	jsr	NewPtr_
	addq	$4, a7
	movea.l	d0, a3
	move.l	a3, d0
	bne.s	L288a6
	move	d5, -(a7)
	jsr	close_
	addq	$2, a7
	bra.s	L2886a
L288a6:
	clr	-(a7)
	move.l	-12(a6), -(a7)
	move	d5, -(a7)
	jsr	lseek_
	addq	$8, a7
	move	-2(a6), d0
	move	d0, -(a7)
L288bc:
/ SMC target: decrypted by DecryptOpenResFile (key 0x3E0F)
	.word	0x6D1A	/ decrypts to: move.l a3, -(a7), decrypted: stored 6D1A, -key (0x28746)
	move	d5, -(a7)
	jsr	read_
	addq	$8, a7
	move.l	gResFileList_, 16(a3)
	move.l	a3, gResFileList_
L288d6:
/ SMC target: decrypted by DecryptOpenResFile (key 0x3E0F)
	.word	0x64BD, 0x3DFF	/ decrypts to: move.l -16(a6), (a3), decrypted: stored 64BD, -key (0x28772)
	.word	0x657D, 0x3E03, 0x3E13	/ decrypts to: move.l -12(a6), 4(a3), decrypted: stored 657D, -key (0x28772)
	.word	0x657D, 0x3E07, 0x3E17	/ decrypts to: move.l -8(a6), 8(a3), decrypted: stored 657D, -key (0x28772)
	.word	0x657D, 0x3E0B, 0x3E1B	/ decrypts to: move.l -4(a6), 12(a3), decrypted: stored 657D, -key (0x28772)
	.word	0x7554, 0x3E23	/ decrypts to: move d5, 20(a3), decrypted: stored 7554, -key (0x28772)
	.word	0x757D, 0x3E17, 0x3E25	/ decrypts to: move 8(a6), 22(a3), decrypted: stored 757D, -key (0x28772)
L288f6:
	.word	0xBC0F	/ decrypts to: moveq $0, d7, decrypted: stored BC0F, -key (0x28772)
	lea	30(a3), a5
L288fc:
	cmp	28(a3), d7
	bhi.s	L28964
	moveq	$0, d6
	move.l	a3, d0
	addi.l	$28, d0
	move	6(a5), -(a7)
	clr	-(a7)
	add.l	(a7)+, d0
	movea.l	d0, a4
L28916:
	cmp	4(a5), d6
	bgt.s	L2895e
	btst	$2, 4(a4)
	beq.s	L28956
	move	8(a6), d0
	bne.s	L2894a
	jsr	IsSoundPlaying_
	move	d0, d0
	bne.s	L2894a
	moveq	$-1, d0
	move	d0, 8(a6)
	moveq	$1, d0
	move	d0, -(a7)
	moveq	$4, d0
	move	d0, -(a7)
	jsr	PlaySelectedSound_
	addq	$4, a7
L2894a:
	move.l	a3, -(a7)
	move.l	a4, -(a7)
	jsr	LoadPreloadResource_
	addq	$8, a7
L28956:
	addq	$1, d6
	adda	$12, a4
	bra.s	L28916
L2895e:
	addq	$1, d7
	addq.l	$8, a5
	bra.s	L288fc
L28964:
	moveq	$1, d0
L28966:
	movem.l	(a7)+, $0x38f8	/ d3-d7/a3-a5
	unlk	a6
	rts
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0
	ori.b	$0, d0

/ ----------------------------------------------------------------------
/ void CloseResFiles(void)
/
/ Closes the resource files when playing from floppies: CloseResFileHandles.
	.globl	CloseResFiles_
CloseResFiles_:
	link	a6, $0
	jsr	CloseResFileHandles_
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ Handle GetResource(ResType theType,short theID)
/
/ Looks theType/theID up in every open resource file (gResFileList, newest first) and returns its
/ handle via LoadPreloadResource (loading it if needed), NULL if there is no such resource.
	.globl	GetResource_
GetResource_:
	link	a6, $-24
	movem.l	$0x38c0, (a7)	/ d6-d7/a3-a5
	movea.l	gResFileList_, a3
L2899e:
	move.l	a3, -4(a6)
	move.l	-4(a6), d0
	beq.s	L28a00
	moveq	$0, d7
	lea	30(a3), a5
L289ae:
	cmp	28(a3), d7
	bhi.s	L289fa
	move.l	(a5), d0
	cmp.l	8(a6), d0
	bne.s	L289f4
	moveq	$0, d6
	move.l	a3, d0
	addi.l	$28, d0
	move	6(a5), -(a7)
	clr	-(a7)
	add.l	(a7)+, d0
	movea.l	d0, a4
L289d0:
	cmp	4(a5), d6
	bgt.s	L289f4
	move	(a4), d0
	cmp	12(a6), d0
	bne.s	L289ec
	move.l	a3, -(a7)
	move.l	a4, -(a7)
	jsr	LoadPreloadResource_
	addq	$8, a7
	bra.s	L28a02
L289ec:
	addq	$1, d6
	adda	$12, a4
	bra.s	L289d0
L289f4:
	addq	$1, d7
	addq.l	$8, a5
	bra.s	L289ae
L289fa:
	movea.l	16(a3), a3
	bra.s	L2899e
L28a00:
	clr.l	d0
L28a02:
	movem.l	(a7), $0x38c0	/ d6-d7/a3-a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void LoadResource(Handle theResource)
/
/ Re-reads a purged resource into its existing handle (ReallocHandle), the same way
/ LoadPreloadResource reads it, does nothing if the handle still holds data or is not a resource.
	.globl	LoadResource_
LoadResource_:
	link	a6, $-16
	move.l	a5, -(a7)
	pea	-8(a6)
	move.l	8(a6), -(a7)
	jsr	FindResRefByHandle_
	addq	$8, a7
	movea.l	d0, a5
	move.l	a5, -12(a6)
	move.l	-12(a6), d0
	beq	L28b00
	movea.l	8(a5), a0
	move.l	(a0), d0
	bne	L28b00
	movea.l	-8(a6), a0
	cmpi	$-1, 20(a0)
	bne.s	L28a50
	move.l	-8(a6), -(a7)
	jsr	ReopenResFile_
	addq	$4, a7
L28a50:
	clr	-(a7)
	movea.l	-8(a6), a0
	move.l	4(a5), d0
	andi.l	$0xFFFFFF, d0
	add.l	(a0), d0
	move.l	d0, -(a7)
	movea.l	-8(a6), a0
	move	20(a0), -(a7)
	jsr	lseek_
	addq	$8, a7
	moveq	$4, d0
	move	d0, -(a7)
	pea	-4(a6)
	movea.l	-8(a6), a0
	move	20(a0), -(a7)
	jsr	read_
	addq	$8, a7
	move.l	-4(a6), -(a7)
	move.l	8(a5), -(a7)
	jsr	ReallocHandle_
	addq	$8, a7
	movea.l	8(a5), a0
	move.l	(a0), d0
	beq.s	L28b00
	move	-2(a6), d0
	move	d0, -(a7)
	movea.l	8(a5), a0
	move.l	(a0), -(a7)
	movea.l	-8(a6), a0
	move	20(a0), -(a7)
	jsr	read_
	addq	$8, a7
	move.l	8(a5), -(a7)
	jsr	HSetRBit_
	addq	$4, a7
	btst	$5, 4(a5)
	beq.s	L28ae0
	move.l	8(a5), -(a7)
	jsr	HPurge_
	addq	$4, a7
L28ae0:
	btst	$4, 4(a5)
	beq.s	L28b00
	move.l	8(a5), -(a7)
	jsr	MaybeMoveHHi_
	addq	$4, a7
	move.l	8(a5), -(a7)
	jsr	HLock_
	addq	$4, a7
L28b00:
	movea.l	(a7)+, a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void ReleaseResource(Handle theResource)
/
/ Finds the resource entry holding theResource, if there is one, disposes the handle and clears
/ ref->handle so the next GetResource reads it again. Non-resource handles are left alone.
	.globl	ReleaseResource_
ReleaseResource_:
	link	a6, $-4
	move.l	a5, -(a7)
	clr.l	-(a7)
	move.l	8(a6), -(a7)
	jsr	FindResRefByHandle_
	addq	$8, a7
	movea.l	d0, a5
	move.l	a5, d0
	beq.s	L28b30
	move.l	8(a6), -(a7)
	jsr	DisposeHandle_
	addq	$4, a7
	clr.l	8(a5)
L28b30:
	movea.l	(a7)+, a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ Handle LoadPreloadResource(ResRefEntry *ref,ResMap *map)
/
/ Returns ref->handle, reading the resource first if it is not loaded: reopens the file if closed,
/ seeks to header.dataOffset + the 24-bit offset, reads the 4-byte length, NewHandle, reads the
/ data (only the low 16 bits of the length, 0x28BA2, and MWC read sign-extends them: a low word >=
/ 0x8000 reads to the end of the file and overruns the handle), HSetRBit, then HPurge / MoveHHi +
/ HLock per the attributes. Used by GetResource for every resource, not only preloaded ones.
	.globl	LoadPreloadResource_
LoadPreloadResource_:
	link	a6, $-12
	movem.l	$0x3000, (a7)	/ a4-a5
	movea.l	8(a6), a5
	movea.l	12(a6), a4
	move.l	8(a5), d0
	bne	L28bfa
	cmpi	$-1, 20(a4)
	bne.s	L28b60
	move.l	a4, -(a7)
	jsr	ReopenResFile_
	addq	$4, a7
L28b60:
	clr	-(a7)
	move.l	4(a5), d0
	andi.l	$0xFFFFFF, d0
	add.l	(a4), d0
	move.l	d0, -(a7)
	move	20(a4), -(a7)
	jsr	lseek_
	addq	$8, a7
	moveq	$4, d0
	move	d0, -(a7)
	pea	-4(a6)
	move	20(a4), -(a7)
	jsr	read_
	addq	$8, a7
	move.l	-4(a6), -(a7)
	jsr	NewHandle_
	addq	$4, a7
	move.l	d0, 8(a5)
	beq.s	L28bfa
	move	-2(a6), d0
	move	d0, -(a7)
	movea.l	8(a5), a0
	move.l	(a0), -(a7)
	move	20(a4), -(a7)
	jsr	read_
	addq	$8, a7
	move.l	8(a5), -(a7)
	jsr	HSetRBit_
	addq	$4, a7
	btst	$5, 4(a5)
	beq.s	L28bda
	move.l	8(a5), -(a7)
	jsr	HPurge_
	addq	$4, a7
L28bda:
	btst	$4, 4(a5)
	beq.s	L28bfa
	move.l	8(a5), -(a7)
	jsr	MaybeMoveHHi_
	addq	$4, a7
	move.l	8(a5), -(a7)
	jsr	HLock_
	addq	$4, a7
L28bfa:
	move.l	8(a5), d0
	movem.l	(a7), $0x3000	/ a4-a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void ReleaseResourceRef(ResRefEntry *ref)
/
/ Disposes ref->handle (if any) and clears it.
	.globl	ReleaseResourceRef_
ReleaseResourceRef_:
	link	a6, $-4
	move.l	a5, -(a7)
	movea.l	8(a6), a5
	move.l	8(a5), d0
	beq.s	L28c26
	move.l	8(a5), -(a7)
	jsr	DisposeHandle_
	addq	$4, a7
	clr.l	8(a5)
L28c26:
	movea.l	(a7)+, a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ ResRefEntry * FindResRefByHandle(Handle h,ResMap **mapOut)
/
/ Searches every open resource file's references for the one holding h, stores its map in *mapOut
/ if mapOut is not NULL. Returns the entry, or NULL.
	.globl	FindResRefByHandle_
FindResRefByHandle_:
	link	a6, $-24
	movem.l	$0x38c0, (a7)	/ d6-d7/a3-a5
	movea.l	gResFileList_, a3
L28c3a:
	move.l	a3, -4(a6)
	move.l	-4(a6), d0
	beq.s	L28c98
	moveq	$0, d7
	lea	30(a3), a5
L28c4a:
	cmp	28(a3), d7
	bhi.s	L28c92
	moveq	$0, d6
	move.l	a3, d0
	addi.l	$28, d0
	move	6(a5), -(a7)
	clr	-(a7)
	add.l	(a7)+, d0
	movea.l	d0, a4
L28c64:
	cmp	4(a5), d6
	bgt.s	L28c8c
	movea.l	8(a4), a0
	cmpa.l	8(a6), a0
	bne.s	L28c84
	move.l	12(a6), d0
	beq.s	L28c80
	movea.l	12(a6), a0
	move.l	a3, (a0)
L28c80:
	move.l	a4, d0
	bra.s	L28c9a
L28c84:
	addq	$1, d6
	adda	$12, a4
	bra.s	L28c64
L28c8c:
	addq	$1, d7
	addq.l	$8, a5
	bra.s	L28c4a
L28c92:
	movea.l	16(a3), a3
	bra.s	L28c3a
L28c98:
	clr.l	d0
L28c9a:
	movem.l	(a7), $0x38c0	/ d6-d7/a3-a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void PurgeResources(void)
/
/ Empties (EmptyHandle) every loaded resource handle that is unlocked and purgeable according to
/ its master pointer flags (0x80 locked clear, 0x40 purgeable set - the handle flags HLock/HPurge
/ set, not ResAttributes). Leaves 0 in D0, callers ignore it.
	.globl	PurgeResources_
PurgeResources_:
	link	a6, $-24
	movem.l	$0x38c0, (a7)	/ d6-d7/a3-a5
	movea.l	gResFileList_, a3
L28cb0:
	move.l	a3, -4(a6)
	move.l	-4(a6), d0
	beq.s	L28d22
	moveq	$0, d7
	lea	30(a3), a5
L28cc0:
	cmp	28(a3), d7
	bhi.s	L28d1c
	moveq	$0, d6
	move.l	a3, d0
	addi.l	$28, d0
	move	6(a5), -(a7)
	clr	-(a7)
	add.l	(a7)+, d0
	movea.l	d0, a4
L28cda:
	cmp	4(a5), d6
	bgt.s	L28d16
	move.l	8(a4), d0
	beq.s	L28d0e
	movea.l	8(a4), a0
	move.l	(a0), d0
	beq.s	L28d0e
	movea.l	8(a4), a0
	btst	$7, (a0)
	bne.s	L28d0e
	movea.l	8(a4), a0
	btst	$6, (a0)
	beq.s	L28d0e
	move.l	8(a4), -(a7)
	jsr	EmptyHandle_
	addq	$4, a7
L28d0e:
	addq	$1, d6
	adda	$12, a4
	bra.s	L28cda
L28d16:
	addq	$1, d7
	addq.l	$8, a5
	bra.s	L28cc0
L28d1c:
	movea.l	16(a3), a3
	bra.s	L28cb0
L28d22:
	movem.l	(a7), $0x38c0	/ d6-d7/a3-a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void EnsureResFileOpen(void)
/
/ Named: makes sure the odd-indexed (disk B) resource file is open, re-opening or prompting for it
	.globl	EnsureResFileOpen_
EnsureResFileOpen_:
	link	a6, $-8
	move.l	a5, -(a7)
	movea.l	gResFileList_, a5
L28d36:
	move.l	a5, -4(a6)
	move.l	-4(a6), d0
	beq.s	L28d5a
	move	22(a5), d0
	andi	$1, d0
	beq.s	L28d54
	cmpi	$-1, 20(a5)
	beq.s	L28d68
	bra.s	L28d72
L28d54:
	movea.l	16(a5), a5
	bra.s	L28d36
L28d5a:
	moveq	$1, d0
	move	d0, -(a7)
	jsr	OpenResFileWithDiskPrompt_
	addq	$2, a7
	bra.s	L28d72
L28d68:
	move.l	a5, -(a7)
	jsr	ReopenResFile_
	addq	$4, a7
L28d72:
	movea.l	(a7)+, a5
	unlk	a6
	rts

/ ----------------------------------------------------------------------
/ void ClearTraceVector(void)
/
/ Supervisor: trace vector ($24) = 0. Only called from AfterDiskCheck_WipeProtection.
	.globl	ClearTraceVector_
ClearTraceVector_:
	jsr	SupexecRestOfCaller_
	.word	0x21FC, 0x0000, 0x0000, 0x0024	/ move.l $0, 0x24.w
	rts

	.shrd
gResFileList_:
	.long	0x00000000
gKeyDiskRetried_:
	.word	0x0000	/ set when the first key-disk check failed, OpenResFile then asks for the backup of Disk A too
