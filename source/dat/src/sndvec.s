/ sndvec.s - the glue of sound.c and mididigi.c that C cannot express (C_CODE 1).
/
/ The two MFP Timer A entries (they end in rte and clear the in-service bit
/ after the registers are back, as sound.s / mididigi.s do) and two helpers
/ for the status register. Everything else of modules 41 and 42 is C.
/ The entries save d0-d2/a0-a2, the registers a C function may change.
/ The names differ from sound.s / mididigi.s (SoundTimerAInterrupt,
/ DigiSampleInterrupt), so that a check build can link this file beside them.
/
/ Assembler conventions: see sound.s.

	.shri

/ ----------------------------------------------------------------------
/ void SndTimerAIntr(void)
/
/ The 60 Hz sound tick (SoundTimerAInterrupt, 0x2CD42): SoundUpdateAll
/ (sound.c), then the Timer A in-service bit cleared.
	.globl	SndTimerAIntr_
SndTimerAIntr_:
	movem.l	$0xe0e0, -(a7)	/ d0-d2/a0-a2
	jsr	SoundUpdateAll_	/ sound.c
	movem.l	(a7)+, $0x707	/ d0-d2/a0-a2
	.word	0x08B8, 0x0005, 0xFA0F	/ bclr $5, 0xfa0f.w: Timer A in service done
	rte

/ ----------------------------------------------------------------------
/ void SndDigiIntr(void)
/
/ Timer A while a sample plays (DigiSampleInterrupt, 0x2E518):
/ DigiSampleTick (mididigi.c), then the Timer A in-service bit cleared.
	.globl	SndDigiIntr_
SndDigiIntr_:
	movem.l	$0xe0e0, -(a7)	/ d0-d2/a0-a2
	jsr	DigiSampleTick_	/ mididigi.c
	movem.l	(a7)+, $0x707	/ d0-d2/a0-a2
	.word	0x08B8, 0x0005, 0xFA0F	/ bclr $5, 0xfa0f.w: Timer A in service done
	rte

/ ----------------------------------------------------------------------
/ int SndIntsOff(void)
/
/ Supervisor only: returns SR and raises the interrupt mask to 7, the
/ 'move sr,-(a7); ori $0x700,sr' of YMWriteReg and StartDigiTimerA.
	.globl	SndIntsOff_
SndIntsOff_:
	move	sr, d0		/ the result: the old SR
	ori	$1792, sr	/ IPL 7
	rts

/ ----------------------------------------------------------------------
/ void SndSetSR(int sr)
/
/ Supervisor only: SR = sr (restores SndIntsOff's result, or sets 0x2700 /
/ 0x2300 as SoundInstallTimerA and SoundRemoveTimerA do).
	.globl	SndSetSR_
SndSetSR_:
	move	4(a7), sr	/ the argument word
	rts
