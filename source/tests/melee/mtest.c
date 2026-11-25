/*
 * mtest.c - differential test: MeleeStep (meleeeng.s) against cMeleeStep (meleeeng.c,
 * compiled with C_CHECK 1 and the cchk.h of linkdat.py). Linked with mtstub.s.
 * Writes c:\obj\mtest.txt (with -DBENCH=n: the speed, c:\obj\mbench.txt).
 * Built and run by source/tests/run.py melee.
 */
#include <stdio.h>
#include <osbind.h>

extern char gArenaLo[], gParty[], gArena[];
#define EBASE	(gParty - 0x2F4)
#define OFS(p)	((int)((long)(p) - (long)EBASE))

int gSpriteX[8], gSpriteY[8];
unsigned char gSpriteAttr[8];
unsigned char gFirePressed;
char gSamplePlaying;
unsigned long gVblCount;

extern MeleeStep(), cMeleeStep();

#include "mmoves.h"	/* realMoves[1024]: the fencing moves table (run.py writes it from APIRATES.REZ) */

int blk[80];
#define W(off)	blk[(off) / 2]

long rngState, inState, gState;
int curX, curY, curF;
int frames, cap, timing;
long lastVbl;
int deltas[2][16];
int nDelta;

#define LOGMAX	60000
char logbuf[LOGMAX];
unsigned logn, logEnd;
int cmpMode, failed, overflow, nolog;
long entries, compared;
int trial;
FILE *out;
int entryNo;
char tagNow;

/* the coverage of the reference run */
long cntSound[32], cntEvent[16], cntCalls, cntFrames, cntExh[4], cntHitP, cntHitE;

put(p, n)
register char *p;
register int n;
{
	register int i;

	if (nolog)
		return;
	if (!cmpMode) {
		if (logn + n > LOGMAX) {
			overflow = 1;
			return;
		}
		for (i = 0; i < n; i++)
			logbuf[logn++] = p[i];
		return;
	}
	if (failed || logn + n > logEnd) {
		logn += n;
		return;
	}
	for (i = 0; i < n; i++, logn++) {
		compared++;
		if (logbuf[logn] != p[i]) {
			failed = 1;
			fprintf(out, "MISMATCH trial %d entry %d tag %c byte %d: asm %02x c %02x\n",
			    trial, entryNo, tagNow, i, logbuf[logn] & 0xFF, p[i] & 0xFF);
			dumpEntry(p, n);
			logn += n - i;
			return;
		}
	}
}

dumpEntry(p, n)
char *p;
int n;
{
	int i;
	unsigned st;

	st = logn - (unsigned)(p == 0 ? 0 : 0);
	fprintf(out, " c  :");
	for (i = 0; i < n; i++)
		fprintf(out, "%s%02x", i % 32 ? " " : "\n  ", p[i] & 0xFF);
	fprintf(out, "\n");
}

entry(tag)
int tag;
{
	char t;

	t = tag;
	tagNow = t;
	entryNo++;
	entries++;
	put(&t, 1);
}

snap(tag)
int tag;
{
	entry(tag);
	put((char *)blk, 160);
	put((char *)gSpriteX, 16);
	put((char *)gSpriteY, 16);
	put((char *)gSpriteAttr, 8);
	put(EBASE + (long)W(0x84), 8);
	put(EBASE + (long)W(0x86), 16);
	put(EBASE + (long)W(0x8A), 1);
	put((char *)&gFirePressed, 1);
}

long
rnd(s)
long *s;
{
	*s = *s * 1103515245L + 12345L;
	return (*s >> 16) & 0x7FFFL;
}

long
XbiosRandom()
{
	rngState = rngState * 3141592621L + 1;
	return ((rngState >> 8) & 0xFFFFFFL) >> 8;
}

long
GetSteeringInput(mode)
int mode;
{
	long r;

	if (mode != -1)
		fprintf(out, "GetSteeringInput mode %d\n", mode);
	r = rnd(&inState);
	if ((r & 3) == 0) {		/* a new input, a quarter of the frames */
		r = rnd(&inState);
		curX = (int)(r % 3) - 1;
		curY = (int)(r / 3 % 3) - 1;
		r = rnd(&inState);
		curF = (r & 3) == 0;
		if ((r & 0x3F) == 0x3F)
			curX *= 2;
		if ((r & 0xFC0) == 0xFC0)
			curY *= 300;
		if ((r & 0x7000) == 0x7000)
			curF = (r & 0x100) ? 0x80 : 0xFF;
	}
	gFirePressed = curF;
	return ((long)curX << 16) | ((long)curY & 0xFFFFL);
}

AnimateSprites()
{
	if (timing) {
		if (nDelta < 16)
			deltas[cmpMode][nDelta++] = (int)(gVblCount - lastVbl);
		lastVbl = gVblCount;
	}
	snap('A');
	if (!cmpMode)
		cntFrames++;
	if (++frames >= cap)
		W(0x34) = 9;
}

PlaySound(id)
int id;
{
	entry('P');
	put((char *)&id, 2);
	if (!cmpMode)
		cntSound[id & 31]++;
}

MoveTo(h, v)
int h, v;
{
	entry('M');
	put((char *)&h, 2);
	put((char *)&v, 2);
}

DrawNumberPadded(v, w)
int v, w;
{
	entry('D');
	put((char *)&v, 2);
	put((char *)&w, 2);
}

vblfn()
{
	gVblCount++;
}

int vblSlot = -1;

long
vblInstall()
{
	register int i, n;
	register long *q;

	n = *(int *)0x454L;
	q = *(long **)0x456L;
	for (i = 0; i < n; i++)
		if (q[i] == 0) {
			q[i] = (long)vblfn;
			vblSlot = i;
			break;
		}
	return 0L;
}

long
vblRemove()
{
	register long *q;

	q = *(long **)0x456L;
	if (vblSlot >= 0)
		q[vblSlot] = 0;
	return 0L;
}

/* the state saved between the two runs */
int sBlk[80];
int sX[8], sY[8];
unsigned char sAttr[8], sFire;
char sLo[1024 + 32];
char sAr[12288];
char eLo[1024 + 32];
char eAr[12288];
int eBlk[80];

copy(d, s, n)
register char *d, *s;
register unsigned n;
{
	while (n--)
		*d++ = *s++;
}

setup(t)
int t;
{
	register int i;
	register unsigned n;
	long r;
	int kind, st;

	gState = (long)t * 7919L + 17;
	for (i = 0; i < 1024 + 32; i++)
		gArenaLo[i] = rnd(&gState);
	for (n = 0; n < 12288; n++)
		gArena[n] = rnd(&gState);
	kind = t < 200 ? 0 : t < 400 ? 1 : 2;	/* real moves / mutated / random */
	if (kind < 2)
		for (i = 0; i < 1024; i++)
			gArena[i] = realMoves[i];
	/* poses past 34 would read past the sprite tables (static in the C, other memory follows) */
	for (n = kind == 2 ? 16 + 9 : 16 + 39 * 24 + 9; n < 16 + 256 * 24; n += 24)
		gArena[n] = (gArena[n] & 0xFF) % 35;
	if (kind == 1)
		for (i = (int)(rnd(&gState) % 12) + 1; i; i--) {
			n = 16 + (unsigned)(rnd(&gState) % (39 * 24));
			r = rnd(&gState);
			if ((n - 16) % 24 == 9)
				gArena[n] = (int)(r % 35);
			else if ((n - 16) % 24 >= 10 && (n - 16) % 24 <= 19)
				gArena[n] = (int)(r % 39) | (int)(r & 0x80);
			else
				gArena[n] = r;
		}
	for (i = 0; i < 80; i++)
		blk[i] = rnd(&gState) & (t & 1 ? 0xFFFF : 0x00FF);
	for (i = 0; i < 8; i++) {
		gSpriteX[i] = rnd(&gState);
		gSpriteY[i] = rnd(&gState);
		gSpriteAttr[i] = rnd(&gState);
	}
	gFirePressed = rnd(&gState) & 1;
	W(0x9C) = OFS(gArena);
	W(0x84) = OFS(gArena + 0x2000 + (int)(rnd(&gState) % 0x700));
	W(0x86) = OFS(gArena + 0x2800 + (int)(rnd(&gState) % 0x700));
	W(0x8A) = OFS(gArena + 0x1F00 + (int)(rnd(&gState) % 0x100));
	if (rnd(&gState) & 1)
		for (i = 0; i < 16; i++)
			(EBASE + (long)W(0x86))[i] = 5;
	W(0x50) = 96;
	W(0x52) = 192;
	W(0x54) = 172;
	r = rnd(&gState);
	W(0x2E) = (int)(r % 3) - 1;				/* mode */
	W(0x92) = (int)(rnd(&gState) % 5);			/* skill */
	if ((r & 0x70) == 0x70)
		W(0x92) = (int)(rnd(&gState) % 12) - 3;
	W(0x06) = (int)(rnd(&gState) % 3);
	W(0x7E) = (int)(rnd(&gState) % 3);
	if ((r & 0x380) == 0x380) {
		W(0x06) = (int)(rnd(&gState) % 8) - 1;
		W(0x7E) = (int)(rnd(&gState) % 8) - 1;
	}
	W(0x08) = (int)(rnd(&gState) % 300) + 1;
	W(0x70) = (int)(rnd(&gState) % 300) + 1;
	if ((r & 0x1C00) == 0x1C00) {
		W(0x08) = (int)rnd(&gState) - 0x4000;
		W(0x70) = (int)rnd(&gState) * 2;
	}
	if ((r & 0x6000) == 0x6000) {
		W(0x08) = 1;
		W(0x70) = 1;
	}
	W(0x0A) = (int)(rnd(&gState) % 48);
	W(0x72) = 47 - W(0x0A);
	if (rnd(&gState) % 8 == 0)
		W(0x0A) = (int)(rnd(&gState) % 6);
	if (rnd(&gState) % 8 == 0)
		W(0x72) = (int)(rnd(&gState) % 6);
	W(0x36) = 0;
	if (rnd(&gState) % 8 == 0)
		W(0x36) = (int)(rnd(&gState) % 4);
	W(0x28) = 0;					/* frameCounter: a new fight */
	if (t % 4 == 3) {
		/* in the middle of a fight */
		W(0x28) = (int)rnd(&gState) * 2 + (int)(rnd(&gState) & 1);
		W(0x0C) = W(0x9C) + 16;
		st = (int)(rnd(&gState) % 39);
		W(0x12) = st;
		W(0x16) = W(0x0C) + st * 24;
		st = (int)(rnd(&gState) % 39);
		W(0x74) = st;
		W(0x76) = W(0x0C) + st * 24;
		W(0x02) = (int)(rnd(&gState) % 400) - 50;
		W(0x68) = (int)(rnd(&gState) % 400) - 50;
		W(0x04) = W(0x6C) = 182;
		W(0x26) = (int)(rnd(&gState) % 400) - 50;
		W(0x7C) = (int)(rnd(&gState) % 400) - 50;
		W(0x3C) = (int)(rnd(&gState) % 4) - 2;
		W(0x0E) = (int)(rnd(&gState) & 3);
		W(0x3E) = 255;
		W(0x40) = (int)(rnd(&gState) % 3) == 0 ? 6 : 0;
		W(0x42) = (int)(rnd(&gState) % 3) == 0 ? 5 : 0;
		W(0x38) = (int)(rnd(&gState) & 7);
		W(0x3A) = (int)(rnd(&gState) & 7);
	}
	gSamplePlaying = 1;
	cap = 100;
	timing = 0;
	if (t >= 580) {		/* the frame delay, with a real VBL count */
		gSamplePlaying = 0;
		timing = 1;
		cap = 6;
		W(0x92) = (t - 580) % 6;
		W(0x2E) = (t - 580) / 6 % 3 - 1;
		if (W(0x2E) && W(0x92) == 5)
			W(0x92) = 4;
	}
	rngState = (long)t * 31L + 5;
	inState = (long)t * 131L + 7;
	curX = curY = curF = 0;
	/* keep the start state */
	copy((char *)sBlk, (char *)blk, 160);
	copy((char *)sX, (char *)gSpriteX, 16);
	copy((char *)sY, (char *)gSpriteY, 16);
	copy((char *)sAttr, (char *)gSpriteAttr, 8);
	sFire = gFirePressed;
	copy(sLo, gArenaLo, 1024 + 32);
	copy(sAr, gArena, 12288);
}

restore(t)
int t;
{
	copy((char *)blk, (char *)sBlk, 160);
	copy((char *)gSpriteX, (char *)sX, 16);
	copy((char *)gSpriteY, (char *)sY, 16);
	copy((char *)gSpriteAttr, (char *)sAttr, 8);
	gFirePressed = sFire;
	copy(gArenaLo, sLo, 1024 + 32);
	copy(gArena, sAr, 12288);
	rngState = (long)t * 31L + 5;
	inState = (long)t * 131L + 7;
	curX = curY = curF = 0;
}

run(f)
int (*f)();
{
	int calls;

	frames = 0;
	entryNo = 0;
	nDelta = 0;
	lastVbl = gVblCount;
	for (calls = 0; frames < cap && calls < 30000; calls++) {
		(*f)(blk);
		snap('R');
		if (!cmpMode) {
			cntCalls++;
			cntEvent[(EBASE + (long)W(0x8A))[0] & 15]++;
			if (W(0x36) >= 0 && W(0x36) < 4)
				cntExh[W(0x36)]++;
		}
	}
}

#ifdef BENCH
/* the speed: VBLs for BENCH frames of each version, real moves, no logging, no frame delay */
main()
{
	int rep, t;
	long v0, va, vc;

	out = fopen("c:\\obj\\mbench.txt", "w");
	Supexec(vblInstall);
	nolog = 1;
	va = vc = 0;
	for (rep = 0; rep < 6; rep++) {
		t = rep * 4;		/* real moves, a new fight */
		setup(t);
		cap = BENCH;
		v0 = gVblCount;
		run(MeleeStep);
		va += gVblCount - v0;
		restore(t);
		v0 = gVblCount;
		run(cMeleeStep);
		vc += gVblCount - v0;
		fprintf(out, "rep %d: asm %ld c %ld VBLs\n", rep, va, vc);
	}
	Supexec(vblRemove);
	fprintf(out, "total VBLs for %d frames x 6: asm %ld, c %ld\nDONE\n", BENCH, va, vc);
	fclose(out);
	return 0;
}
#else
main()
{
	int t, i, bad, ntr, nfail, novf;
	long tdiff;

	out = fopen("c:\\obj\\mtest.txt", "w");
	Supexec(vblInstall);
#ifdef NTR
	ntr = NTR;
#else
	ntr = 580 + 36;
#endif
	nfail = novf = 0;
	tdiff = 0;
	for (t = 0; t < ntr; t++) {
		trial = t;
		if (t < 3) { fprintf(out, "trial %d\n", t); fflush(out); }
		setup(t);
		cmpMode = 0;
		logn = 0;
		overflow = 0;
		failed = 0;
		run(MeleeStep);
		logEnd = logn;
		copy((char *)eBlk, (char *)blk, 160);
		copy(eLo, gArenaLo, 1024 + 32);
		copy(eAr, gArena, 12288);
		restore(t);
		cmpMode = 1;
		logn = 0;
		run(cMeleeStep);
		if (!failed && logn != logEnd) {
			fprintf(out, "MISMATCH trial %d: log length asm %u c %u\n", t, logEnd, logn);
			failed = 1;
		}
		bad = 0;
		for (i = 0; i < 1024 + 32; i++)
			if (eLo[i] != gArenaLo[i])
				bad = 1;
		for (i = 0; i < 12288; i++)
			if (eAr[i] != gArena[i])
				bad = 1;
		for (i = 0; i < 80; i++)
			if (eBlk[i] != blk[i])
				bad = 1;
		if (bad && !failed) {
			fprintf(out, "MISMATCH trial %d: end state of the arena / block\n", t);
			failed = 1;
		}
		if (timing) {
			fprintf(out, "timing trial %d skill %d mode %d: asm/c VBLs per frame", t, W(0x92), W(0x2E));
			for (i = 1; i < nDelta; i++) {
				fprintf(out, " %d/%d", deltas[0][i], deltas[1][i]);
				tdiff += deltas[0][i] - deltas[1][i];
			}
			fprintf(out, "\n");
		}
		if (failed)
			nfail++;
		if (overflow)
			novf++;
		if (t % 50 == 0) {
			fprintf(out, "progress %d failed %d\n", t, nfail);
			fflush(out);
		}
		if (nfail > 20)
			break;
	}
	Supexec(vblRemove);
	fprintf(out, "trials %d, failed %d, log overflows %d, entries %ld, bytes compared %ld\n",
	    t, nfail, novf, entries, compared);
	fprintf(out, "reference run: calls %ld, frames %ld, timing asm-c sum %ld\n", cntCalls, cntFrames, tdiff);
	fprintf(out, "events:");
	for (i = 0; i < 16; i++)
		if (cntEvent[i])
			fprintf(out, " %d:%ld", i, cntEvent[i]);
	fprintf(out, "\nsounds:");
	for (i = 0; i < 32; i++)
		if (cntSound[i])
			fprintf(out, " %d:%ld", i, cntSound[i]);
	fprintf(out, "\nexhausted (after a call):");
	for (i = 0; i < 4; i++)
		fprintf(out, " %d:%ld", i, cntExh[i]);
	fprintf(out, "\nDONE\n");
	fclose(out);
	return 0;
}
#endif
