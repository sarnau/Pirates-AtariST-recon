/*
 * utest.c - differential test of asmutil.c / lzw.c against asmutil.s / lzw.s.
 * Links the assembly (its own names), the C (renamed c... by casmutil.c / clzw.c)
 * and the bridge (xasmutil.s renamed b..., as bxasmut.s). Reads c:\src\lzwdata.bin and
 * writes c:\obj\result.txt; run.py writes both inputs. Built and run by
 * source/tests/run.py util.
 * -DFIXT: clzw.c was compiled with FIX_BUGS 1 (corrupt-input results are reported, not failed).
 */
#include <stdio.h>
#include <osbind.h>

long _stksize = 16384L;

extern long tCallReg();
extern tHook(), tUnhook(), tDrawTiles();
extern long tTicks();
long gFixedRand;
unsigned long gVblCount;
int gScreenRowOffset[200];
extern unsigned char gMapTiles[];
char *gThePort = (char *)0x12345678L;

extern SinMulThunk(), CosMul(), CosMulReg(), SinMul(), IntToPString(), BlockMoveBackward();
extern DrawNumberPadded(), DrawNumPadReg(), RandomMod(), SDiv(), WaitTicksReg(), DrawTileString();
extern LZW_Decompress();
extern unsigned long XbiosRandom();
extern cSinMul(), cCosMul(), cIntToPStr(), cBlkMove(), cDrawNumPad(), cRandomMod(), cSDiv();
extern cWaitTicks(), cDrawTiles(), cLZW();
#ifdef FIXT
extern cLZWMax();
#endif
extern unsigned cXbiosRandom();
extern bCosMulReg(), bSinMul(), bDrawNumPadReg(), bWaitTicksReg(), bRandomMod(), bSDiv();

FILE *gOut;
char gLine[300];
long gFails, gChecks, gTotalFails, gTotalChecks;
int gShown;

msg(s)
char *s;
{
	fputs(s, gOut);
	fputs(s, stdout);
	fflush(gOut);
}

fail(s)
char *s;
{
	gFails++;
	if (gShown++ < 40)
		msg(s);
}

/* the text DrawText was last given */
long gTxtPort;
int gTxtLen, gTxtCalls;
char gTxt[300];

DrawText(port, s, n)
char *port, *s;
int n;
{
	register int i;

	gTxtCalls++;
	gTxtPort = (long)port;
	gTxtLen = n;
	for (i = 0; i < n && i < 299; i++)
		gTxt[i] = s[i];
}

unsigned long gSeed = 12345L;
rnd()
{
	gSeed = gSeed * 1103515245L + 12345L;
	return (int)(gSeed >> 16) & 0x7FFF;
}

int rlist[] = { -32768, -32767, -32766, -16385, -16384, -16383, -8192, -4097, -4096, -1025, -1024,
	-257, -256, -255, -129, -128, -127, -2, -1, 0, 1, 2, 127, 128, 129, 255, 256, 257, 1023,
	1024, 1025, 4095, 4096, 8191, 8192, 16383, 16384, 16385, 32765, 32766, 32767, 12345,
	-12345, 30000, -30000, 999, -999, 100, -100, 0x7F80, -0x7F80, 384, -384, 200, -200 };
#define NR	(sizeof(rlist) / sizeof(rlist[0]))

long ra[14], rb[14];

/* the registers in ra / rb that differ, among those in mask (bit i = regs[i]; d0 compared as a word) */
regdiff(what, mask, x, y)
char *what;
int mask, x, y;
{
	register int i;

	gChecks++;
	if ((mask & 1) && (int)ra[0] != (int)rb[0]) {
		sprintf(gLine, "%s(%d,%d): d0 %lx / %lx\n", what, x, y, ra[0], rb[0]);
		fail(gLine);
		return;
	}
	for (i = 1; i < 14; i++)
		if ((mask >> i & 1) && ra[i] != rb[i]) {
			sprintf(gLine, "%s(%d,%d): reg %d %lx / %lx\n", what, x, y, i, ra[i], rb[i]);
			fail(gLine);
			return;
		}
}

#define D0	1
#define KEEP_SINMUL	(D0 | 0x3EFC)	/* d2-d7, a1-a5 */
#define KEEP_SDIV	(D0 | 0x3FFC)	/* d2-d7, a0-a5 */
#define KEEP_C		(0x38F8)	/* d3-d7, a3-a5 */

section(name, t0)
char *name;
long t0;
{
	sprintf(gLine, "%-28s checks %8ld fails %ld (%ld ticks)\n", name, gChecks, gFails,
	    Supexec(tTicks) - t0);
	msg(gLine);
	gTotalFails += gFails;
	gTotalChecks += gChecks;
	gChecks = gFails = 0;
	gShown = 0;
}

testSin()
{
	register int a, r, i, x, y;
	long t0;

	t0 = Supexec(tTicks);
	for (a = -256; a < 512; a++) {
		for (i = -600 - (int)NR; i <= 600; i++) {
			r = i < -600 ? rlist[i + 600 + NR] : i;
			gChecks += 2;
			if ((x = SinMulThunk(a, r)) != (y = cSinMul(a, r))) {
				sprintf(gLine, "SinMulThunk(%d,%d) %d / %d\n", a, r, x, y);
				fail(gLine);
			}
			if ((x = CosMul(a, r)) != (y = cCosMul(a, r))) {
				sprintf(gLine, "CosMul(%d,%d) %d / %d\n", a, r, x, y);
				fail(gLine);
			}
		}
	}
	section("SinMulThunk / CosMul", t0);
	t0 = Supexec(tTicks);
	for (a = -256; a < 512; a += 3)
		for (i = 0; i < NR; i++) {
			r = rlist[i];
			tCallReg(SinMul, (long)a, (long)r, 0L, 0L, ra);
			tCallReg(bSinMul, (long)a, (long)r, 0L, 0L, rb);
			regdiff("SinMul bridge", KEEP_SINMUL, a, r);
			tCallReg(CosMulReg, (long)a, (long)r, 0L, 0L, ra);
			tCallReg(bCosMulReg, (long)a, (long)r, 0L, 0L, rb);
			regdiff("CosMulReg bridge", KEEP_SINMUL, a, r);
		}
	section("SinMul / CosMulReg bridges", t0);
}

testItoa()
{
	char a[10], b[10], s[10];
	register int i;
	long v;
	long t0;

	t0 = Supexec(tTicks);
	for (v = -32768L; v <= 32767L; v++) {
		for (i = 0; i < 10; i++)
			a[i] = b[i] = 0x55;
		tCallReg(IntToPString, v, 0L, a, 0L, ra);
		cIntToPStr((int)v, b);
		gChecks++;
		for (i = 0; i < 10; i++)
			if (a[i] != b[i]) {
				sprintf(gLine, "IntToPString(%ld) byte %d: %x / %x\n", v, i, a[i] & 0xFF, b[i] & 0xFF);
				fail(gLine);
				break;
			}
		sprintf(s, "%d", (int)v);
		if (b[0] != strlen(s) || strncmp(b + 1, s, b[0])) {
			sprintf(gLine, "IntToPString(%ld) is not %s\n", v, s);
			fail(gLine);
		}
	}
	section("IntToPString", t0);
}

int wlist[] = { 200, 255, 256, 257, 383, 384, -200, -256, -255, -257, 0x7F80, 0x7F7F, -32768, 32767, 1000, -1000 };

compareText(what, v, w, n)
char *what;
int v, w, n;
{
	static char a[300];
	static int alen;
	static long aport;
	register int i;

	if (n == 0) {
		alen = gTxtLen;
		aport = gTxtPort;
		for (i = 0; i < alen && i < 299; i++)
			a[i] = gTxt[i];
		return;
	}
	gChecks++;
	if (alen != gTxtLen || aport != gTxtPort) {
		sprintf(gLine, "%s(%d,%d): len %d / %d port %lx / %lx\n", what, v, w, alen, gTxtLen, aport, gTxtPort);
		fail(gLine);
		return;
	}
	for (i = 0; i < alen && i < 299; i++)
		if (a[i] != gTxt[i]) {
			sprintf(gLine, "%s(%d,%d): char %d %x / %x\n", what, v, w, i, a[i] & 0xFF, gTxt[i] & 0xFF);
			fail(gLine);
			return;
		}
}

testPad()
{
	register int i, j, v, w;
	long t0;

	t0 = Supexec(tTicks);
	for (i = -20; i < (int)NR; i++) {
		v = i < 0 ? i + 10 : rlist[i];
		for (j = -140; j < 140 + (int)(sizeof(wlist) / sizeof(wlist[0])); j++) {
			w = j < 140 ? j : wlist[j - 140];
			DrawNumberPadded(v, w);
			compareText("DrawNumberPadded", v, w, 0);
			cDrawNumPad(v, w);
			compareText("DrawNumberPadded", v, w, 1);
			if ((j & 7) == 0) {
				tCallReg(DrawNumPadReg, (long)v, (long)w, 0L, 0L, ra);
				compareText("DrawNumPadReg", v, w, 0);
				tCallReg(bDrawNumPadReg, (long)v, (long)w, 0L, 0L, rb);
				compareText("DrawNumPadReg bridge", v, w, 1);
				regdiff("DrawNumPadReg regs", KEEP_C, v, w);
			}
		}
	}
	section("DrawNumberPadded / Reg", t0);
}

testDiv()
{
	register int i, j, d, n;
	long t0;

	t0 = Supexec(tTicks);
	for (i = -300 - (int)NR; i <= 300; i++) {
		d = i < -300 ? rlist[i + 300 + NR] : i;
		for (j = -(int)NR; j < 300; j++) {
			n = j < 0 ? rlist[j + NR] : (j - 150) * 7;
			tCallReg(SDiv, (long)d, (long)n, 0L, 0L, ra);
			rb[0] = cSDiv(d, n);
			regdiff("SDiv", D0, d, n);
			if ((j & 15) == 0) {
				tCallReg(bSDiv, (long)d, (long)n, 0L, 0L, rb);
				regdiff("SDiv bridge", KEEP_SDIV, d, n);
			}
		}
	}
	section("SDiv", t0);
}

long rvlist[] = { 0L, 1L, 0xFFL, 0x100L, 0x1FFL, 0xFFFFL, 0x10000L, 0x123456L, 0xFFFFFFL, 0x7FFFFFL,
	0x800000L, 0xABCDEFL, 0xFF00L, 0xFF00FFL, 0x7FFF00L, 0x800000L, 0x8000FFL, 0x345678L };

testRand()
{
	register int i, j, n;
	long t0;
	unsigned long x;
	unsigned y;

	t0 = Supexec(tTicks);
	Supexec(tHook);
	for (i = 0; i < sizeof(rvlist) / sizeof(rvlist[0]); i++) {
		gFixedRand = rvlist[i];
		x = XbiosRandom();
		y = cXbiosRandom();
		gChecks++;
		if ((unsigned)x != y || x > 0xFFFFL) {
			sprintf(gLine, "XbiosRandom(%lx): %lx / %x\n", gFixedRand, x, y);
			fail(gLine);
		}
		for (j = -300 - (int)NR; j <= 300; j++) {
			n = j < -300 ? rlist[j + 300 + NR] : j;
			tCallReg(RandomMod, (long)n, 0L, 0L, 0L, ra);
			rb[0] = cRandomMod(n);
			regdiff("RandomMod", D0, (int)gFixedRand, n);
			tCallReg(bRandomMod, (long)n, 0L, 0L, 0L, rb);
			regdiff("RandomMod bridge", D0 | KEEP_C, (int)gFixedRand, n);
		}
	}
	Supexec(tUnhook);
	/* WaitTicks(0) returns at once; the bridge keeps d1-d2/a0-a5 like the assembly */
	tCallReg(WaitTicksReg, 0L, 0x11111111L, 0x0A0A0A0AL, 0x0A1A1A1AL, ra);
	tCallReg(bWaitTicksReg, 0L, 0x11111111L, 0x0A0A0A0AL, 0x0A1A1A1AL, rb);
	regdiff("WaitTicksReg bridge", 0x3FFE, 0, 0);
	section("XbiosRandom / RandomMod / Wait", t0);
}

char *gBufA, *gBufB;
#define BIG	200000L

cmpBuf(what, a, b, n, x, y, z)
char *what;
register char *a, *b;
long n;
int x, y, z;
{
	register long i;

	gChecks++;
	for (i = 0; i + 4 <= n && *(long *)(a + i) == *(long *)(b + i); i += 4)
		;
	for (; i < n; i++)
		if (a[i] != b[i]) {
			sprintf(gLine, "%s(%d,%d,%d): byte %ld %x / %x\n", what, x, y, z, i, a[i] & 0xFF, b[i] & 0xFF);
			fail(gLine);
			return 1;
		}
	return 0;
}

int clist[] = { 0, 1, 2, 3, 7, 8, 15, 16, 31, 100, 255, 256, 257, 1000, 32767, -32768, -1, -2, -100 };

testMove()
{
	register long i;
	register int k, so, doff, c;
	long t0;
	char *sa, *sb;
	long lo, hi;

	t0 = Supexec(tTicks);
	for (i = 0; i < BIG; i++)
		gBufA[i] = gBufB[i] = rnd();
	for (k = 0; k < sizeof(clist) / sizeof(clist[0]); k++)
		for (so = -5; so <= 5; so++)
			for (doff = -5; doff <= 5; doff += 2) {
				c = clist[k];
				if ((c < 0 || c > 2000) && (so != 0 || doff != -5 && doff != 5))
					continue;	/* the big copies: twice each */
				sa = gBufA + 100000L + so * 37;
				sb = gBufB + 100000L + so * 37;
				tCallReg(BlockMoveBackward, (long)c, 0L, sa, sa + doff * 13, ra);
				cBlkMove(sb, sb + doff * 13, c);
				if (c >= 0 && c < 2000) {
					lo = 100000L - 4096;
					hi = 100000L + 4096;
				} else {
					lo = 0;
					hi = BIG;
				}
				if (cmpBuf("BlockMoveBackward", gBufA + lo, gBufB + lo, hi - lo, c, so, doff))
					for (i = 0; i < BIG; i++)	/* resync */
						gBufB[i] = gBufA[i];
			}
	section("BlockMoveBackward", t0);
}

testTiles()
{
	register long i;
	register int k, n;
	unsigned char tiles[64];
	int x, y, cnt, tr;
	long t0, ta, tc;

	t0 = Supexec(tTicks);
	for (i = 0; i < 73728L; i++) {
		n = rnd();
		gMapTiles[i] = (n & 0x300) == 0x300 ? 0xFF : (n & 7) == 0 ? 0 : n >> 4;
	}
	for (i = 0; i < 200; i++)
		gScreenRowOffset[i] = i * 160;
	for (i = 0; i < 40000L; i++)
		gBufA[i] = gBufB[i] = rnd();
	for (k = 0; k < 4000; k++) {
		x = rnd() % 336;
		y = rnd() % 200;
		cnt = rnd() % 42;
		tr = rnd() & 3;
		tr = tr == 3 ? -1 : tr;
		for (n = 0; n < 64; n++)
			tiles[n] = (n & 3) == 0 ? rnd() : 80 + rnd() % 72;
		tDrawTiles(tiles, gBufA, x, y, cnt, tr);
		cDrawTiles(tiles, gBufB, x, y, cnt, tr);
		if ((k & 31) == 31 && cmpBuf("DrawTileString", gBufA, gBufB, 40000L, k, x, y))
			for (i = 0; i < 40000L; i++)
				gBufB[i] = gBufA[i];
	}
	cmpBuf("DrawTileString", gBufA, gBufB, 40000L, k, 0, 0);
	section("DrawTileString", t0);
	/* speed: a full map screen (25 rows of 40, opaque) and 1000 single transparent tiles */
	for (n = 0; n < 40; n++)
		tiles[n] = 80 + n;
	for (tr = 0; tr < 2; tr++) {
		t0 = Supexec(tTicks);
		for (k = 0; k < 20; k++)
			for (y = 0; y < 200; y += 8)
				tDrawTiles(tiles, gBufA, 0, y, 40, tr);
		ta = Supexec(tTicks) - t0;
		t0 = Supexec(tTicks);
		for (k = 0; k < 20; k++)
			for (y = 0; y < 200; y += 8)
				cDrawTiles(tiles, gBufB, 0, y, 40, tr);
		tc = Supexec(tTicks) - t0;
		sprintf(gLine, "speed: 20 full screens of tiles (transparent %d): asm %ld, C %ld ticks of 5 ms\n", tr, ta, tc);
		msg(gLine);
	}
	for (n = 0; n < 3; n++) {
		x = n == 0 ? 100 : n == 1 ? -100 : 1000;
		t0 = Supexec(tTicks);
		for (k = 0; k < 20000; k++)
			SinMulThunk(k, x);
		ta = Supexec(tTicks) - t0;
		t0 = Supexec(tTicks);
		for (k = 0; k < 20000; k++)
			cSinMul(k, x);
		tc = Supexec(tTicks) - t0;
		sprintf(gLine, "speed: 20000 SinMulThunk(r=%d): asm %ld, C %ld ticks\n", x, ta, tc);
		msg(gLine);
	}
	msg(gLine);
}

/* clears the stack below the caller's, so that the uninitialised previous code of both versions reads 0 */
zstack()
{
	char b[1024];
	register int i;

	for (i = 0; i < 1024; i++)
		b[i] = 0;
}

#define OUTSZ	70000L
char *gOutA, *gOutB, *gSrc;

lzwOne(name, src, len, explen, expsum, strict)
char *name;
char *src;
long len, explen, expsum;
int strict;
{
	register long i;
	register int ra0, rc0;
	long s;
	int bad;

	for (i = 0; i < OUTSZ; i++)
		gOutA[i] = gOutB[i] = 0xA5;
	zstack();
	ra0 = LZW_Decompress(src, gOutA, len);
	zstack();
	rc0 = cLZW(src, gOutB, len);
	gChecks++;
	bad = 0;
	if (ra0 != rc0)
		bad = 1;
	else
		for (i = 0; i < OUTSZ; i++)
			if (gOutA[i] != gOutB[i]) {
				bad = 2;
				break;
			}
	if (bad) {
		sprintf(gLine, "LZW %s len %ld: %s: asm %d, C %d (first differing byte %ld)\n", name, len,
		    bad == 1 ? "result" : "output", ra0, rc0, bad == 2 ? i : -1L);
		if (strict)
			fail(gLine);
		else
			msg(gLine);
	}
	if (explen >= 0) {
		for (s = 0, i = 0; i < explen; i++)
			s += (gOutA[i] & 0xFF) * (i % 251 + 1);
		gChecks++;
		if (ra0 != 0 || s != expsum || (gOutA[explen] & 0xFF) != 0xA5) {
			sprintf(gLine, "LZW %s: asm %d, sum %lx expected %lx\n", name, ra0, s, expsum);
			fail(gLine);
		}
	}
	return rc0;
}

testLzw()
{
	FILE *f;
	unsigned char h[20];
	int count, k, j;
	long len, explen, expsum, t0, ta, tc;
	long p[3];
	char name[9];
	register long i;
	char *data, *d;
	long dsize;

	f = fopen("c:\\src\\lzwdata.bin", "rb");
	if (f == 0) {
		msg("no lzwdata.bin\n");
		gFails++;
		return;
	}
	dsize = 420000L;
	data = (char *)Malloc(dsize);
	dsize = fread(data, 1, (int)32000, f);	/* MWC fread takes an int count: read in pieces */
	for (d = data + dsize; (k = fread(d, 1, 32000, f)) > 0; d += k)
		dsize += k;
	fclose(f);
	sprintf(gLine, "lzwdata.bin: %ld bytes\n", dsize);
	msg(gLine);
	count = (data[0] & 0xFF) << 8 | data[1] & 0xFF;
	d = data + 2;
	t0 = Supexec(tTicks);
	for (k = 0; k < count; k++) {
		for (j = 0; j < 8; j++)
			name[j] = d[j];
		name[8] = 0;
		len = ((long)(d[8] & 0xFF) << 24) | ((long)(d[9] & 0xFF) << 16) | ((d[10] & 0xFF) << 8) | (d[11] & 0xFF);
		explen = ((long)(d[12] & 0xFF) << 24) | ((long)(d[13] & 0xFF) << 16) | ((d[14] & 0xFF) << 8) | (d[15] & 0xFF);
		expsum = ((long)(d[16] & 0xFF) << 24) | ((long)(d[17] & 0xFF) << 16) | ((long)(d[18] & 0xFF) << 8) | (d[19] & 0xFF);
		d += 20;
		lzwOne(name, d, len, explen, expsum, 1);
		/* corrupt copies: truncated, other code widths, flipped bytes */
		if (k % 4 == 0 || k == count - 1) {
			for (i = 0; i < len; i++)
				gSrc[i] = d[i];
			p[0] = len - 1; p[1] = len - 2; p[2] = len / 2 + 1;
			for (j = 0; j < 3; j++)
				lzwOne(name, gSrc, p[j], -1L, 0L, 1);
			for (j = 0; j < 4; j++)
				lzwOne(name, gSrc, (long)j, -1L, 0L, 1);
			for (j = 0; j < 7; j++) {
				gSrc[1] = "\0\10\11\12\14\200\377"[j];
				lzwOne(name, gSrc, len, -1L, 0L, 0);
			}
			gSrc[1] = d[1];
			for (j = 1; j < 9; j++) {
				i = len * j / 9;
				gSrc[i] ^= 0x5A;
				lzwOne(name, gSrc, len, -1L, 0L, 0);
				gSrc[i] ^= 0x5A;
			}
		}
		if (k == count - 1) {		/* speed: the title block */
			t0 = Supexec(tTicks);
			for (j = 0; j < 3; j++)
				LZW_Decompress(d, gOutA, len);
			ta = Supexec(tTicks) - t0;
			t0 = Supexec(tTicks);
			for (j = 0; j < 3; j++)
				cLZW(d, gOutB, len);
			tc = Supexec(tTicks) - t0;
			sprintf(gLine, "speed: 3 title decompressions: asm %ld, C %ld ticks\n", ta, tc);
			msg(gLine);
#ifdef FIXT
			/* the bound: the title (38,836 bytes) into 32,000 must fail without writing past it */
			for (i = 0; i < OUTSZ; i++)
				gOutB[i] = 0xA5;
			j = cLZWMax(d, gOutB, len, 32000L);
			for (i = 32000L; i < OUTSZ && (gOutB[i] & 0xFF) == 0xA5; i++)
				;
			sprintf(gLine, "FIX: title into 32000 bytes: %d, untouched from %ld (%s)\n", j, i,
			    j == -1 && i == OUTSZ ? "ok" : "WRONG");
			msg(gLine);
			gChecks++;
			if (!(j == -1 && i == OUTSZ))
				gFails++;
			j = cLZWMax(d, gOutB, len, 38836L);
			sprintf(gLine, "FIX: title into 38836 bytes: %d (%s)\n", j, j == 0 ? "ok" : "WRONG");
			msg(gLine);
			gChecks++;
			if (j)
				gFails++;
			j = cLZWMax(d, gOutB, len, 38835L);
			sprintf(gLine, "FIX: title into 38835 bytes: %d (%s)\n", j, j == -1 ? "ok" : "WRONG");
			msg(gLine);
			gChecks++;
			if (j != -1)
				gFails++;
#endif
		}
		d += len + (len & 1);
	}
	section("LZW_Decompress", t0);
}

char *gWhich = "lipdrmts";

run(c)
int c;
{
	return index(gWhich, c) != 0;
}

main(argc, argv)
int argc;
char **argv;
{
	long t;

	if (argc > 1)
		gWhich = argv[1];

	gOut = fopen("c:\\obj\\result.txt", "w");
	gBufA = (char *)Malloc(BIG);
	gBufB = (char *)Malloc(BIG);
	gOutA = (char *)Malloc(OUTSZ + 16);
	gOutB = (char *)Malloc(OUTSZ + 16);
	gSrc = (char *)Malloc(40000L);
	sprintf(gLine, "utest: buffers %lx %lx %lx %lx %lx\n", gBufA, gBufB, gOutA, gOutB, gSrc);
	msg(gLine);
	t = Supexec(tTicks);
	if (run('l'))
		testLzw();
	if (run('i'))
		testItoa();
	if (run('p'))
		testPad();
	if (run('d'))
		testDiv();
	if (run('r'))
		testRand();
	if (run('m'))
		testMove();
	if (run('t'))
		testTiles();
	if (run('s'))
		testSin();
	sprintf(gLine, "done in %ld ticks: %ld checks, %ld FAILS\n", Supexec(tTicks) - t, gTotalChecks, gTotalFails);
	msg(gLine);
	fclose(gOut);
	return 0;
}
