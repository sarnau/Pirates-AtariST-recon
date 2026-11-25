/*
 * tblit.c - differential test of blit.c (C_CODE) against blit.s.
 * Linked with blit.s (DissolveCopy, ...) and blit.c compiled with C_CHECK 1
 * and cchk.h renaming its functions to c... ; writes c:\obj\result.txt, or the file
 * named by its argument. Built and run by source/tests/run.py blit.
 */
#include <stdio.h>
#include <osbind.h>

typedef struct { int left, top, right, bottom; } Rect;

extern DissolveCopy(), DrawMaskedBitmap(), ReplaceColorInRect(), CopyScreen(), FillScreenColor();
extern cDissolveCopy(), cDrawMaskedBmp(), cReplaceColor(), cCopyScreen(), cFillScreen();

#define GUARD	8192L
#define BUFSZ	(32000L + 2 * GUARD)
char *srcBuf, *dstA, *dstC, *img, *msk;
FILE *out;
long fails, tests;
unsigned long seed = 12345L;

unsigned rnd()
{
	seed = seed * 1103515245L + 12345L;
	return (unsigned)(seed >> 16);
}
int rndr(lo, hi)	/* lo .. hi inclusive */
int lo, hi;
{
	return lo + (int)(rnd() % (unsigned)(hi - lo + 1));
}

fillrnd(p, n, kind)
register char *p;
long n;
int kind;
{
	register long i;
	register unsigned *w;
	w = (unsigned *)p;
	for (i = 0; i < n / 2; i++) {
		switch (kind) {
		case 0: *w++ = rnd(); break;
		case 1: { unsigned r = rnd() & 3; *w++ = r == 0 ? 0 : r == 1 ? 0xFFFF : rnd(); } break;
		default: *w++ = (rnd() & 1) ? 0xFFFF : 0; break;
		}
	}
}

copybuf(d, s, n)
register long *d, *s;
long n;
{
	register long i;
	for (i = n / 4; i > 0; i--)
		*d++ = *s++;
}

long diffbuf(a, b, n)	/* the first differing byte offset or -1 */
register long *a, *b;
long n;
{
	register long i;
	for (i = 0; i < n / 4; i++)
		if (a[i] != b[i]) {
			register char *x = (char *)(a + i), *y = (char *)(b + i);
			int k;
			for (k = 0; k < 4; k++)
				if (x[k] != y[k])
					return i * 4 + k;
		}
	return -1L;
}

check(what)
char *what;
{
	long d;
	tests++;
	d = diffbuf((long *)dstA, (long *)dstC, BUFSZ);
	if (d >= 0) {
		fails++;
		if (fails < 40)
			fprintf(out, "FAIL %s: first diff at screen offset %ld (asm %02x c %02x)\n", what, d - GUARD,
			    dstA[d] & 0xFF, dstC[d] & 0xFF);
		return 0;
	}
	return 1;
}

long gTicks;
readTicks() { gTicks = *(long *)0x4BAL; }
long ticks() { Supexec(readTicks); return gTicks; }

testDissolve(n)
int n;
{
	int i;
	Rect r;
	char what[80];
	for (i = 0; i < n; i++) {
		switch (i % 6) {
		case 0: r.left = 0; r.top = 0; r.right = 319; r.bottom = 199; break;
		case 1: r.left = rndr(0, 319); r.right = rndr(r.left, 319); r.top = rndr(0, 199); r.bottom = rndr(r.top, 199); break;
		case 2: r.left = rndr(0, 319); r.right = r.left - rndr(1, 5); r.top = rndr(0, 199); r.bottom = rndr(r.top, 199); if (r.right < -1) r.right = -1; break;	/* empty */
		case 3: r.left = rndr(0, 319); r.right = 319; r.top = rndr(0, 199); r.bottom = 199; break;	/* touching the borders */
		case 4: r.left = rndr(0, 319); r.right = rndr(r.left, 319); r.top = rndr(0, 199); r.bottom = r.top - 1; break;	/* empty */
		default: r.left = rndr(0, 319); r.right = r.left; r.top = rndr(0, 199); r.bottom = r.top; break;	/* one pixel */
		}
		fillrnd(srcBuf, BUFSZ, 0);
		fillrnd(dstA, BUFSZ, 0);
		copybuf(dstC, dstA, BUFSZ);
		DissolveCopy(srcBuf + GUARD, dstA + GUARD, &r);
		cDissolveCopy(srcBuf + GUARD, dstC + GUARD, &r);
		sprintf(what, "DissolveCopy (%d,%d)-(%d,%d)", r.left, r.top, r.right, r.bottom);
		check(what);
	}
}

/* would the assembly's dbf counters start negative (65536 rows or chunks)? */
unsafeSprite(x, y, w, h, clip)
int x, y, w, h;
Rect *clip;
{
	int rows = h - 1, d;
	if (y < clip->top) {
		d = clip->top - y;
		if ((rows -= d) < 0) return 0;
		y = clip->top;
	}
	if ((d = y + h - clip->bottom) >= 0 && (rows -= d) < 0) return 0;
	if (x < clip->left) {
		d = clip->left - x;
		if (d >= w) return 0;
		while (d >= 16) { d -= 16; x += 16; w -= 16; }
	}
	if (x >= clip->right) return 0;
	if ((d = x + w) > clip->right) {
		d -= clip->right;
		while (d >= 16) { d -= 16; w -= 16; }
	}
	if (rows < 0) return 1;
	if (((x + w - 1) >> 4) - (x >> 4) < 0) return 1;
	return 0;
}

testSprites(n)
int n;
{
	int i, x, y, w, h, xm, skipped = 0;
	Rect clip;
	char what[120];
	char *planes, *mask;
	fillrnd(dstA, BUFSZ, 1);
	copybuf(dstC, dstA, BUFSZ);
	for (i = 0; i < n; i++) {
		switch (i % 5) {
		case 0: clip.left = 0; clip.top = 0; clip.right = 320; clip.bottom = 200; break;
		case 1: clip.left = rndr(0, 200); clip.right = rndr(clip.left + 1, 320); clip.top = rndr(0, 150); clip.bottom = rndr(clip.top + 1, 200); break;
		case 2: clip.left = 16 * rndr(0, 10); clip.right = 16 * rndr(clip.left / 16 + 1, 20); clip.top = rndr(0, 100); clip.bottom = rndr(clip.top + 1, 200); break;
		case 3: clip.left = 0; clip.top = 8; clip.right = 320; clip.bottom = 168; break;
		default: clip.left = rndr(0, 319); clip.right = clip.left + rndr(0, 3); if (clip.right > 320) clip.right = 320; clip.top = rndr(0, 199); clip.bottom = clip.top + rndr(0, 3); if (clip.bottom > 200) clip.bottom = 200; break;
		}
		switch (rnd() % 6) {
		case 0: w = 16; break;
		case 1: w = 32; break;
		case 2: w = 16 * rndr(1, 6); break;
		case 3: w = rndr(1, 100); break;
		case 4: w = rndr(0, 3); break;
		default: w = 48; break;
		}
		h = (rnd() % 8) ? rndr(1, 40) : rndr(0, 2);
		x = rndr(-120, 400);
		y = rndr(-50, 230);
		if (rnd() % 3 == 0) x = clip.left - rndr(0, 40);
		if (rnd() % 3 == 0) x = clip.right - rndr(0, 40);
		if (rnd() % 4 == 0) y = clip.top - rndr(0, 20);
		if (rnd() % 4 == 0) y = clip.bottom - rndr(0, 20);
		xm = rnd() % 3 ? 0 : rndr(1, 3);
		if (unsafeSprite(x, y, w, h, &clip)) { skipped++; continue; }
		fillrnd(img, 16384L, 0);
		fillrnd(msk, 4096L, rnd() % 3);
		planes = img + 4096;
		mask = msk + 1024;
		DrawMaskedBitmap(dstA + GUARD, x, y, planes, w, h, mask, &clip, xm);
		cDrawMaskedBmp(dstC + GUARD, x, y, planes, w, h, mask, &clip, xm);
		sprintf(what, "DrawMaskedBitmap x %d y %d w %d h %d clip (%d,%d)-(%d,%d) xor %d",
		    x, y, w, h, clip.left, clip.top, clip.right, clip.bottom, xm);
		if (!check(what))
			copybuf(dstC, dstA, BUFSZ);	/* resynchronise */
	}
	fprintf(out, "sprites: %d skipped (the assembly would loop 65536 times)\n", skipped);
}

struct { char *baseAddr; } port;

testReplace(n)
int n;
{
	int i, l, t, r, b, from, to;
	char what[100];
	fillrnd(dstA, BUFSZ, 2);
	copybuf(dstC, dstA, BUFSZ);
	for (i = 0; i < n; i++) {
		switch (i % 4) {
		case 0: l = 0; t = 0; r = 319; b = 199; break;
		case 1: l = rndr(0, 319); r = rndr(l, 319); t = rndr(0, 199); b = rndr(t, 199); break;
		case 2: l = rndr(0, 319); r = rndr(l & ~15, (l & ~15) + 15); if (r > 319) r = 319; t = rndr(0, 199); b = rndr(t, 199); break;
		default: l = 16 * rndr(0, 19); r = l + 16 * rndr(0, 3) + 15; if (r > 319) r = 319; t = rndr(0, 199); b = t + rndr(0, 3); if (b > 199) b = 199; break;
		}
		from = rnd() & 15;
		to = (rnd() % 10) ? rnd() & 15 : rndr(16, 40);
		if (i % 20 == 0)
			fillrnd(dstA, BUFSZ, 2), copybuf(dstC, dstA, BUFSZ);
		port.baseAddr = dstA + GUARD;
		ReplaceColorInRect(&port, l, t, r, b, from, to);
		port.baseAddr = dstC + GUARD;
		cReplaceColor(&port, l, t, r, b, from, to);
		sprintf(what, "ReplaceColorInRect (%d,%d)-(%d,%d) %d -> %d", l, t, r, b, from, to);
		if (!check(what))
			copybuf(dstC, dstA, BUFSZ);
	}
}

testCopyFill(n)
int n;
{
	int i, c;
	char what[60];
	for (i = 0; i < n; i++) {
		fillrnd(srcBuf, BUFSZ, 0);
		fillrnd(dstA, BUFSZ, 0);
		copybuf(dstC, dstA, BUFSZ);
		CopyScreen(srcBuf + GUARD, dstA + GUARD);
		cCopyScreen(srcBuf + GUARD, dstC + GUARD);
		check("CopyScreen");
		c = i < 16 ? i : rndr(16, 60);
		FillScreenColor(dstA + GUARD + (i & 1) * 160, c);
		cFillScreen(dstC + GUARD + (i & 1) * 160, c);
		sprintf(what, "FillScreenColor %d", c);
		check(what);
	}
}

/* ---------------------------------------------------------------- timing */
timeSprite(fn, w, h, xm, name)
int (*fn)();
int w, h, xm;
char *name;
{
	long t0, t1;
	int k, x;
	Rect clip;
	clip.left = 0; clip.top = 0; clip.right = 320; clip.bottom = 200;
	t0 = ticks();
	for (k = 0; k < 20; k++)
		for (x = 100; x < 116; x++)
			(*fn)(dstA + GUARD, x, 50 + k, img + 4096, w, h, msk + 1024, &clip, xm);
	t1 = ticks();
	fprintf(out, "  %-22s %dx%d xor %d: 320 calls %ld ticks (5 ms)\n", name, w, h, xm, t1 - t0);
}

timing()
{
	long t0, t1;
	int k;
	Rect r;
	fprintf(out, "timing (200 Hz ticks):\n");
	r.left = 0; r.top = 0; r.right = 319; r.bottom = 199;
	t0 = ticks(); DissolveCopy(srcBuf + GUARD, dstA + GUARD, &r); t1 = ticks();
	fprintf(out, "  DissolveCopy full screen asm %ld\n", t1 - t0);
	t0 = ticks(); cDissolveCopy(srcBuf + GUARD, dstA + GUARD, &r); t1 = ticks();
	fprintf(out, "  DissolveCopy full screen C   %ld\n", t1 - t0);
	r.left = 100; r.top = 50; r.right = 131; r.bottom = 81;
	t0 = ticks(); DissolveCopy(srcBuf + GUARD, dstA + GUARD, &r); t1 = ticks();
	fprintf(out, "  DissolveCopy 32x32 asm %ld\n", t1 - t0);
	t0 = ticks(); cDissolveCopy(srcBuf + GUARD, dstA + GUARD, &r); t1 = ticks();
	fprintf(out, "  DissolveCopy 32x32 C   %ld\n", t1 - t0);
	fillrnd(img, 16384L, 0);
	fillrnd(msk, 4096L, 1);
	timeSprite(DrawMaskedBitmap, 32, 32, 0, "DrawMaskedBitmap asm");
	timeSprite(cDrawMaskedBmp, 32, 32, 0, "DrawMaskedBitmap C");
	timeSprite(DrawMaskedBitmap, 16, 16, 0, "DrawMaskedBitmap asm");
	timeSprite(cDrawMaskedBmp, 16, 16, 0, "DrawMaskedBitmap C");
	timeSprite(DrawMaskedBitmap, 32, 32, 1, "DrawMaskedBitmap asm");
	timeSprite(cDrawMaskedBmp, 32, 32, 1, "DrawMaskedBitmap C");
	fillrnd(msk, 4096L, 2);
	timeSprite(DrawMaskedBitmap, 64, 40, 0, "DrawMaskedBitmap asm");
	timeSprite(cDrawMaskedBmp, 64, 40, 0, "DrawMaskedBitmap C");
	t0 = ticks(); for (k = 0; k < 100; k++) CopyScreen(srcBuf + GUARD, dstA + GUARD); t1 = ticks();
	fprintf(out, "  CopyScreen x100 asm %ld\n", t1 - t0);
	t0 = ticks(); for (k = 0; k < 100; k++) cCopyScreen(srcBuf + GUARD, dstA + GUARD); t1 = ticks();
	fprintf(out, "  CopyScreen x100 C   %ld\n", t1 - t0);
	t0 = ticks(); for (k = 0; k < 100; k++) FillScreenColor(dstA + GUARD, k & 15); t1 = ticks();
	fprintf(out, "  FillScreenColor x100 asm %ld\n", t1 - t0);
	t0 = ticks(); for (k = 0; k < 100; k++) cFillScreen(dstA + GUARD, k & 15); t1 = ticks();
	fprintf(out, "  FillScreenColor x100 C   %ld\n", t1 - t0);
	port.baseAddr = dstA + GUARD;
	t0 = ticks(); for (k = 0; k < 10; k++) ReplaceColorInRect(&port, 0, 0, 319, 199, k & 15, 3); t1 = ticks();
	fprintf(out, "  ReplaceColorInRect full x10 asm %ld\n", t1 - t0);
	t0 = ticks(); for (k = 0; k < 10; k++) cReplaceColor(&port, 0, 0, 319, 199, k & 15, 3); t1 = ticks();
	fprintf(out, "  ReplaceColorInRect full x10 C   %ld\n", t1 - t0);
}

extern char *malloc();

main(argc, argv)
int argc;
char **argv;
{
	int nd = 18, ns = 1500, nr = 400, nc = 20;
	out = fopen(argc > 1 ? argv[1] : "c:\\obj\\result.txt", "w");
	srcBuf = malloc((unsigned)BUFSZ);
	dstA = malloc((unsigned)BUFSZ);
	dstC = malloc((unsigned)BUFSZ);
	img = malloc(16384);
	msk = malloc(4096);
	if (!srcBuf || !dstA || !dstC || !img || !msk) {
		fprintf(out, "no memory\n");
		fclose(out);
		return 1;
	}
	testCopyFill(nc);
	fprintf(out, "copy/fill done: %ld tests, %ld failed\n", tests, fails); fflush(out);
	testReplace(nr);
	fprintf(out, "replace done: %ld tests, %ld failed\n", tests, fails); fflush(out);
	testSprites(ns);
	fprintf(out, "sprites done: %ld tests, %ld failed\n", tests, fails); fflush(out);
	testDissolve(nd);
	fprintf(out, "dissolve done: %ld tests, %ld failed\n", tests, fails); fflush(out);
	timing();
	fprintf(out, "END %ld tests, %ld failed\n", tests, fails);
	fclose(out);
	return 0;
}
