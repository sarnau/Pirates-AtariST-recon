/*
 * asmutil.c - small helpers (C_CODE 1): the C version of asmutil.s, module 39
 * (0x2C7AE-0x2C9D8): sine / cosine scaling, IntToPString, BlockMoveBackward,
 * padded number drawing, RandomMod, SDiv, WaitTicks, XbiosRandom and the map
 * tile string blitter DrawTileString.
 *
 * The functions keep the assembly's names and its stack-argument prototypes.
 * Differences in form:
 * - SinMul, CosMulReg, DrawNumPadReg (DrawNumberPaddedReg) and WaitTicksReg
 *   take their arguments in registers; only the engines call them, and in a
 *   mixed build xasmutil.s maps them onto SinMulThunk, CosMul,
 *   DrawNumberPadded and WaitTicks. RandomMod and SDiv are register entries
 *   too (D0, D1) with no stack form in the assembly; their C forms are
 *   RandomModThunk and SDivThunk, which xasmutil.s calls.
 * - IntToPString and BlockMoveBackward take registers in the assembly (D0/A0,
 *   A0/A1/D0) and are only called inside the module; here they are C
 *   functions with the prototypes of their headers.
 * - DrawTileString writes the plane bytes one by one where the assembly uses
 *   movep.l (no C form).
 * gPowersOf10W and gSineTable are local labels in the assembly, so they are
 * statics here (constant data, nothing to share with a check build).
 * Nothing stays in assembly.
 */
#define CCODE_FILE	1		/* see ccheck.c: the check build renames this file's functions */
#include <osbind.h>
#include "pirates.h"

#if C_CODE

extern DrawText();
extern int gScreenRowOffset[];		/* blit: y * 160 for each screen line */
extern unsigned char gMapTiles[];	/* quiz.c loads Font 16 here: 8x8 tiles, 32 bytes each */

/* word powers of ten for IntToPString (asmutil.s data, 0x2C9D8 area) */
static int gPowersOf10W[6] = { 0, 1, 10, 100, 1000, 10000 };

/*
 * sin for angles 0..127 (256 per turn), * 255: SinMul shifts the product
 * right by 8. Generated from asmutil.s's gSineTable by
 * scratchpad/ccode/util/gentables.py.
 */
static unsigned char gSineTable[128] = {
	0, 6, 13, 19, 25, 31, 37, 44, 50, 56, 62, 68, 74, 80, 86, 92,
	98, 103, 109, 115, 120, 126, 131, 136, 142, 147, 152, 157, 162, 167, 171, 176,
	180, 185, 189, 193, 197, 201, 205, 208, 212, 215, 219, 222, 225, 228, 231, 233,
	236, 238, 240, 242, 244, 246, 247, 249, 250, 251, 252, 253, 254, 254, 255, 255,
	255, 255, 255, 254, 254, 253, 252, 251, 250, 249, 247, 246, 244, 242, 240, 238,
	236, 233, 231, 228, 225, 222, 219, 215, 212, 208, 205, 201, 197, 193, 189, 185,
	180, 176, 171, 167, 162, 157, 152, 147, 142, 136, 131, 126, 120, 115, 109, 103,
	98, 92, 86, 80, 74, 68, 62, 56, 50, 44, 37, 31, 25, 19, 13, 6
};

/*
 * The body of SinMul (0x2C7C6): r * sin(angle) / 256, angle 0..255 a full
 * turn (only its low 8 bits count). The second half of the turn negates r
 * (-32768 stays -32768, as with neg.w). The assembly takes the 32-bit
 * product tab * r (muls) shifted right by 8; with r = 256 * h + l (h = r >> 8 signed, l = r & 0xFF) that is
 * exactly tab * h + (tab * l >> 8), two 16-bit products that need no long
 * multiply (lrmul). (A one-product path for |r| < 256 was tried: 6% faster
 * for small r, 8% slower for large r; not kept.)
 */
#define SIN_MUL(angle, r, t)						\
	if (angle & 0x80)		/* the second half-turn */	\
		r = -r;							\
	t = gSineTable[angle & 0x7F];					\
	return t * (r >> 8) + (t * (r & 0xFF) >> 8)

/*
 * r * sin(angle) / 256 (SinMul with stack arguments, 0x2C7AE); angle 0..255
 * is a full turn.
 */
SinMulThunk(angle, r)
int angle;
register int r;
{
	register unsigned t;

	SIN_MUL(angle, r, t);
}

/*
 * r * cos(angle) / 256 (0x2C7B8): SinMul of angle + 64.
 */
CosMul(angle, r)
int angle;
register int r;
{
	register unsigned t;

	angle += 64;
	SIN_MUL(angle, r, t);
}

/*
 * Writes value as a Pascal string to buf (0x2C7E2): the length byte, a '-'
 * for a negative value, then the digits without leading zeros. -32768 comes
 * out as "-32768" (neg.w leaves 0x8000, which then counts as 32768). No NUL.
 */
IntToPString(value, buf)
int value;
char *buf;
{
	register unsigned v;
	register char *p;
	register int *pw;

	v = value;
	p = buf + 1;
	if (v == 0)
		*p++ = '0';
	else {
		if ((int)v < 0) {
			*p++ = '-';
			v = -v;
		}
		/* the highest power of ten that is not above v (cmp + bmi: v - *pw < 0 never wraps here) */
		for (pw = &gPowersOf10W[5]; v < *pw; pw--)
			;
		do {
			*p++ = v / *pw + '0';
			v %= *pw;
		} while (--pw != gPowersOf10W);
	}
	*buf = p - buf - 1;
}

/*
 * Copies count bytes from src to dst, starting at the end (0x2C82E), so that
 * an overlapping move to a higher address is safe. Like the assembly's dbf
 * loop, count is an unsigned word (-1 copies 65,535 bytes) while the start
 * offset src + count is signed.
 */
BlockMoveBackward(src, dst, count)
register char *src, *dst;
int count;
{
	register unsigned n;

	n = count;
	src += count;
	dst += count;
	while (n--)
		*--dst = *--src;
}

/*
 * Draws value right-aligned to |width| characters at the pen of gThePort
 * (DrawNumberPadded 0x2C83C, DrawNumberPaddedReg 0x2C844), padded in front
 * with the blank glyph 0xCA (width > 0) or '0' (width < 0). As in the
 * assembly, the field width is the low byte of width (signed, |-128| stays
 * -128 and gives no padding) while the pad character goes by the sign of
 * the whole word.
 */
DrawNumberPadded(value, width)
int value, width;
{
	char buf[128];		/* length byte + at most 127 characters (the assembly reserves 256) */
	register char w;
	register int pad;
	register char *p;

	IntToPString(value, buf);
	w = width;
	if (w < 0)
		w = -w;
	if (w > buf[0]) {
		pad = w - buf[0];
		BlockMoveBackward(buf + 1, buf + 1 + pad, buf[0]);
		buf[0] += pad;
		w = width < 0 ? '0' : 0xCA;
		for (p = buf + 1; pad--; )
			*p++ = w;
	}
	DrawText(gThePort, buf + 1, buf[0]);
}

/*
 * RandomMod (0x2C8B2) with a stack argument (the assembly takes n in D0):
 * XbiosRandom() % |n|, 0 for n == 0. |-32768| is 32768 (divu by 0x8000).
 * Game rules, see analysis/game_rules.md.
 */
RandomModThunk(n)
register int n;
{
	if (n == 0)
		return 0;
	if (n < 0)
		n = -n;
	return XbiosRandom() % (unsigned)n;
}

/*
 * SDiv (0x2C8C8) with stack arguments (the assembly takes D0 = divisor,
 * D1 = dividend): dividend / divisor, signed words, rounded towards zero;
 * 0 for divisor 0. -32768 / -1 overflows divs, which leaves the dividend.
 * Game rules, see analysis/game_rules.md.
 */
SDivThunk(divisor, dividend)
register int divisor, dividend;
{
	if (divisor == 0)
		return 0;
	if (divisor == -1 && dividend == -32767 - 1)
		return dividend;
	return dividend / divisor;
}

/*
 * Busy-waits ticks vertical blanks (0x2C8D4): until gVblCount reaches its
 * value at the start + ticks (an unsigned compare, as the assembly's bcs).
 */
WaitTicks(ticks)
long ticks;
{
	register unsigned long end;

	end = gVblCount + ticks;
	while (gVblCount < end)
		;
}

/*
 * XBIOS Random() >> 8 (0x2C8F0): 16 random bits.
 */
unsigned
XbiosRandom()
{
	return (unsigned long)Random() >> 8;
}

/*
 * Draws count 8x8 map tiles (0x2C8FC) at pixel x, line y of screen: tiles
 * holds one character per tile, 'P' (80) being tile 0 of gMapTiles (32
 * bytes: 8 rows of the 4 plane bytes). x is taken down to a multiple of 8;
 * the tiles go to the plane bytes at even / odd offsets of each 16-pixel
 * group. With transparent, the tile's colour-15 pixels leave the screen as
 * it is.
 * Like the assembly, the screen offset and the tile offset are unsigned
 * words (zero-extended): a character below 'P' reads 64 KB minus its
 * distance past gMapTiles. The assembly also adds the upper words of the
 * caller's D0 and D6, which are 0 at every call site (moveq / word moves).
 */
DrawTileString(tiles, screen, x, y, count, transparent)
unsigned char *tiles;
char *screen;
int x, y, count, transparent;
{
	register unsigned char *s;	/* the tile's bytes */
	register char *d;		/* the screen byte of plane 0, row by row */
	register unsigned char *tp;	/* the next tile character */
	register long col;		/* plane-0 byte of the current 8-pixel column */
	register unsigned n;		/* tiles left */
	register int a;			/* the colour-15 pixels of a row */
	register int rows;
	unsigned xoff;

	xoff = (unsigned)(x & ~7) >> 1;		/* (x / 16) * 8, + 4 for an odd 8-pixel column */
	if (xoff & 4)
		xoff -= 3;			/* ... which is the next byte: + 1 */
	col = (long)screen + (unsigned long)(unsigned)gScreenRowOffset[y] + (unsigned long)xoff;
	if ((n = count) == 0)
		return;
	tp = tiles;
	if (!transparent)
		do {
			s = gMapTiles + (unsigned long)(unsigned)((*tp++ - 80) << 5);
			d = (char *)col;
			d[0] = *s++;	d[2] = *s++;	d[4] = *s++;	d[6] = *s++;
			d[160] = *s++;	d[162] = *s++;	d[164] = *s++;	d[166] = *s++;
			d[320] = *s++;	d[322] = *s++;	d[324] = *s++;	d[326] = *s++;
			d[480] = *s++;	d[482] = *s++;	d[484] = *s++;	d[486] = *s++;
			d[640] = *s++;	d[642] = *s++;	d[644] = *s++;	d[646] = *s++;
			d[800] = *s++;	d[802] = *s++;	d[804] = *s++;	d[806] = *s++;
			d[960] = *s++;	d[962] = *s++;	d[964] = *s++;	d[966] = *s++;
			d[1120] = *s++;	d[1122] = *s++;	d[1124] = *s++;	d[1126] = *s;
			if (col & 1)	/* the next 8-pixel column: odd byte -> next group */
				col += 7;
			else
				col++;
		} while (--n);
	else
		do {
			s = gMapTiles + (unsigned long)(unsigned)((*tp++ - 80) << 5);
			d = (char *)col;
			for (rows = 8; rows--; d += 160) {
				/* the screen where all four planes are set, the tile elsewhere */
				a = s[0] & s[1] & s[2] & s[3];
				d[0] = d[0] & a | *s++ ^ a;
				d[2] = d[2] & a | *s++ ^ a;
				d[4] = d[4] & a | *s++ ^ a;
				d[6] = d[6] & a | *s++ ^ a;
			}
			if (col & 1)
				col += 7;
			else
				col++;
		} while (--n);
}

#endif /* C_CODE */
