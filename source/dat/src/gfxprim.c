/*
 * gfxprim.c - the low-level QuickDraw primitives (C_CODE 1): the C version
 * of gfxprim.s, module 43 (0x2E686-0x2F082): lines, pixels, rectangle fill
 * and invert, text and CopyBitsLow on 4-plane bitmaps (320 x 200 screen,
 * 160 bytes per line, 4 interleaved plane words per 16-pixel chunk).
 *
 * Form, compared with the assembly:
 * - The assembly plots line pixels with self-modifying code: DrawLineLow
 *   copies per-colour bset / bclr / bchg opcodes (gPixelPlotOps /
 *   gLinePlotRegOps in blit.s's text) over its own code, SetPixel runs a
 *   gPixelPlotOps entry in place. Here a pixel (or a run of pixels in one
 *   chunk) is merged into the planes with the colour's plane words from
 *   gColourPlanes: plane = plane ^ ((plane ^ colour) & bits), or in XOR mode
 *   plane ^= colour & bits. For the colours 0-15 that is exactly what those
 *   opcodes do. A flat line collects the pixels of one chunk and row in a
 *   mask and writes them when it leaves the chunk, as the assembly keeps the
 *   chunk in D1-D4 and writes it back then.
 * - Two planes are handled at once as a long wherever a mask is the same for
 *   both (fills, inversion, text, lines): the same bits, half the work.
 * - PixelBitIndex (a register-only helper) is the macro PIXEL_ADDR.
 * - ShieldCursor takes its Rect as a stack argument (ikbd.c); the assembly
 *   passes it in A0.
 * - CopyBitsLow shifts a 32-bit window of two source words, as the assembly;
 *   its four shift cases (left / right, the source pointer moved by a chunk)
 *   all reduce to one: the low word of (left word : right word) >> r. The
 *   reads and writes come in the same order, so overlapping copies give the
 *   same result.
 *   An aligned copy (r = 0) moves the words without the window.
 * Differences only outside what the game does: a pen colour above 15 makes
 * the assembly's lines run other code (the opcode tables have 32 entries),
 * here it reads gColourPlanes past its end as the fills do; coordinates that
 * differ by more than 32767 may sort differently (the assembly tests the
 * sign of a 16-bit difference, the C compares).
 * Nothing stays in assembly.
 */
#define CCODE_FILE	1		/* see ccheck.c: the check build renames this file's functions */
#include "pirates.h"
#if C_CODE

/* blit.s's shared tables (blit.c under C_CODE) */
extern unsigned char gFontWidths[];	/* [256]: pixel width of each character, 0 = not drawn */
extern unsigned char gFontGlyphs[];	/* [8][256]: glyph rows, MSB = leftmost pixel */
extern unsigned gLeftEdgeMask[];	/* [16]: 0xFFFF >> n */
extern unsigned gRightEdgeMask[];	/* [16]: 0xFFFF << (15 - n) */
extern unsigned gColourPlanes[];	/* [16][4]: colour -> 4 plane words (0 / 0xFFFF) */
extern int gScreenRowOffset[];		/* [200]: y * 160 */
extern Ptr gCursorScreen;		/* ikbd: the screen the mouse cursor is drawn into */

#define ROW_BYTES	160		/* the line length all of these assume (but CopyBitsLow) */
#define TEXT_WRAP	320		/* DrawText: a pen at or past this x wraps to the next line */
#define GLYPH_STRIDE	256		/* gFontGlyphs: bytes from one glyph row to the next */

/* the plane words of colour c as two longs (planes 0/1, planes 2/3): fgColor << 3 as the assembly */
#define COLOUR_PLANES(c)	((long *)((char *)gColourPlanes + ((c) << 3)))

/*
 * PixelBitIndex: lp = the plane-0 word of (h, v)'s chunk in port's bitmap
 * (no clipping). The line offset and the chunk offset are added one after
 * the other, each sign-extended, as the assembly's two adda.w.
 */
#define PIXEL_ADDR(lp, port, h, v) \
	lp = (long *)((port)->portBits.baseAddr + gScreenRowOffset[v]); \
	(char *)lp += (h) >> 1 & -8

/*
 * Merges the bits of mm (a mask in both halves of the long) into the 4 plane
 * words at lp in the colour c01 / c23: set (plane = colour there) or, with
 * xorMode, XOR (planes with a 1 in the colour flip there).
 */
#define PLOT_BITS(lp, mm) \
	if (xorMode) { \
		lp[0] ^= c01 & mm; \
		lp[1] ^= c23 & mm; \
	} else { \
		lp[0] ^= (lp[0] ^ c01) & mm; \
		lp[1] ^= (lp[1] ^ c23) & mm; \
	}

/*
 * DrawLineLow's flat line (|dy| < dx): steps + 1 pixels from lp / bit (the
 * start pixel's chunk and bit, the bit in both halves), one per column to
 * the right; the row changes (by rowStep bytes) when the error turns >= 0.
 * The pixels of one chunk and row are collected in run and plotted when the
 * line leaves the chunk, as the assembly keeps the chunk in D1-D4.
 */
static
LineFlat(lp, bit, steps, dx, dy, rowStep, cp, xorMode)
register long *lp;
register unsigned long bit;
register int steps;
int dx, dy, rowStep;
long *cp;
int xorMode;
{
	register unsigned long run;	/* the pixels of this chunk and row, in both halves */
	register int err;		/* the Bresenham error */
	register long c01;		/* the colour's planes 0/1 */
	long c23;			/* and 2/3 */

	c01 = cp[0];
	c23 = cp[1];
	err = -((dx + 1) >> 1);
	run = 0;
	for (;;) {
		run |= bit;
		if (--steps < 0)
			break;
		if ((err += dy) < 0) {
			/* the next column, same row */
			if (bit & 1) {
				PLOT_BITS(lp, run);
				run = 0;
				lp += 2;
				bit = 0x80008000L;
			} else
				bit >>= 1;
		} else {
			/* the next column and row */
			PLOT_BITS(lp, run);
			run = 0;
			err -= dx;
			(char *)lp += rowStep;
			if (bit & 1) {
				lp += 2;
				bit = 0x80008000L;
			} else
				bit >>= 1;
		}
	}
	PLOT_BITS(lp, run);
}

/*
 * DrawLineLow's steep line (|dy| >= dx): steps + 1 pixels from lp / bit,
 * one per row (rowStep bytes), the column moving right when the error turns
 * >= 0. Each pixel is plotted at once (the assembly's bset / bclr / bchg on
 * the plane bytes); one loop per mode.
 */
static
LineSteep(lp, bit, steps, dx, dy, rowStep, cp, xorMode)
register long *lp;
register unsigned long bit;
register int steps;
int dx, dy, rowStep;
long *cp;
int xorMode;
{
	register int err;		/* the Bresenham error */
	register long c01, c23;		/* the colour's planes */

	c01 = cp[0];
	c23 = cp[1];
	err = -((dy + 1) >> 1);
	if (xorMode) {
		for (;;) {
			lp[0] ^= c01 & bit;
			lp[1] ^= c23 & bit;
			if (--steps < 0)
				break;
			if ((err += dx) >= 0) {
				err -= dy;
				if (bit & 1) {
					lp += 2;
					bit = 0x80008000L;
				} else
					bit >>= 1;
			}
			(char *)lp += rowStep;
		}
	} else {
		for (;;) {
			lp[0] ^= (lp[0] ^ c01) & bit;
			lp[1] ^= (lp[1] ^ c23) & bit;
			if (--steps < 0)
				break;
			if ((err += dx) >= 0) {
				err -= dy;
				if (bit & 1) {
					lp += 2;
					bit = 0x80008000L;
				} else
					bit >>= 1;
			}
			(char *)lp += rowStep;
		}
	}
}

/*
 * DrawLineLow's vertical line (dx = 0, where the steep line's error never
 * turns >= 0): steps + 1 pixels from lp / bit, one per row.
 */
static
LineVertical(lp, steps, rowStep, bit, cp, xorMode)
register long *lp;
register int steps;
register int rowStep;
unsigned long bit;
long *cp;
int xorMode;
{
	register long o01, o23;		/* the colour's planes where the bit is */
	register long nb;		/* ~bit */

	o01 = cp[0] & bit;
	o23 = cp[1] & bit;
	if (xorMode)
		do {
			lp[0] ^= o01;
			lp[1] ^= o23;
			(char *)lp += rowStep;
		} while (--steps >= 0);
	else {
		nb = ~bit;
		do {
			lp[0] = lp[0] & nb | o01;
			lp[1] = lp[1] & nb | o23;
			(char *)lp += rowStep;
		} while (--steps >= 0);
	}
}

/*
 * 0x2E686: draws a line from port->pnLoc to (h, v) (screen coordinates) in
 * port->fgColor, XOR when mode bit 1 is set, and leaves the pen at (h, v).
 * A single point goes to SetPixel, a horizontal line to FillRectLow; any
 * other line is a Bresenham line with the cursor shielded around its
 * bounding box: flat (|dy| < dx) or steep, from the left end.
 */
DrawLineLow(port, h, v)
register GrafPort *port;
int h, v;
{
	register long *lp;		/* the start pixel's chunk */
	register unsigned long bit;	/* its bit, in both halves */
	int h0, v0, h1, v1, t;
	int dx, dy, rowStep;
	Rect r;

	h0 = port->pnLoc.h;
	v0 = port->pnLoc.v;
	/* the bounding box, sorted */
	r.left = h0;
	r.top = v0;
	r.right = h;
	r.bottom = v;
	if (r.right - r.left < 0) {
		t = r.left; r.left = r.right; r.right = t;
	}
	if (r.bottom - r.top < 0) {
		t = r.top; r.top = r.bottom; r.bottom = t;
	}
	if (r.top == r.bottom) {
		if (r.left == r.right) {
			SetPixel(port, r.left, r.top);	/* the pen stays (it is already there) */
			return;
		}
		FillRectLow(port, r.left, r.top, r.right, r.bottom);
		port->pnLoc.h = h;
		port->pnLoc.v = v;
		return;
	}
	ShieldCursor(&r);
	port->pnLoc.h = h;
	port->pnLoc.v = v;
	/* draw from the left end: dx >= 0, dy = |v1 - v0| with the row step's sign */
	h1 = h;
	v1 = v;
	if (h1 - h0 < 0) {
		t = h0; h0 = h1; h1 = t;
		t = v0; v0 = v1; v1 = t;
	}
	rowStep = ROW_BYTES;
	dx = h1 - h0;
	if ((dy = v1 - v0) < 0) {
		rowStep = -ROW_BYTES;
		dy = -dy;
	}
	PIXEL_ADDR(lp, port, h0, v0);
	bit = (unsigned)0x8000 >> (h0 & 15);
	bit |= bit << 16;
	if (dy - dx < 0)
		LineFlat(lp, bit, dx, dx, dy, rowStep, COLOUR_PLANES(port->fgColor), port->mode & MODE_XOR);
	else if (dx == 0)
		LineVertical(lp, dy, rowStep, bit, COLOUR_PLANES(port->fgColor), port->mode & MODE_XOR);
	else
		LineSteep(lp, bit, dy, dx, dy, rowStep, COLOUR_PLANES(port->fgColor), port->mode & MODE_XOR);
	UnshieldCursor();
}

/*
 * 0x2E816: plots the pixel (h, v) (screen coordinates) of port in
 * port->fgColor (XOR with mode bit 1). Unused in this game.
 */
PlotPixel(port, h, v)
GrafPort *port;
int h, v;
{
	SetPixel(port, h, v);
}

/*
 * 0x2E832: plots the pixel (h, v) (screen coordinates) of port in
 * port->fgColor (XOR with mode bit 1), with the cursor shielded around it.
 * Called by DrawLineLow for a line of one point (the assembly takes its
 * arguments in A5 / D0 / D1).
 */
SetPixel(port, h, v)
GrafPort *port;
int h, v;
{
	register long *lp;
	register unsigned long bit;
	long c01, c23;
	int xorMode;
	Rect r;

	r.left = r.right = h;
	r.top = r.bottom = v;
	ShieldCursor(&r);
	PIXEL_ADDR(lp, port, h, v);
	bit = (unsigned)0x8000 >> (h & 15);
	bit |= bit << 16;
	c01 = COLOUR_PLANES(port->fgColor)[0];
	c23 = COLOUR_PLANES(port->fgColor)[1];
	xorMode = port->mode & MODE_XOR;
	PLOT_BITS(lp, bit);
	UnshieldCursor();
}

/*
 * 0x2E8A6: fills the rectangle (left, top)-(right, bottom) of port's bitmap
 * (screen coordinates, edges included) with port->fgColor, with the cursor
 * shielded around the rectangle as passed. left / right are swapped if
 * reversed, top / bottom are not: the fill starts at top and covers
 * |bottom - top| + 1 rows downwards.
 */
FillRectLow(port, left, top, right, bottom)
GrafPort *port;
int left, top, right, bottom;
{
	register long *lp;		/* a5: the screen, planes 0/1 or 2/3 */
	register long *end;		/* a4: the end of a row's middle chunks */
	register long c01, c23;		/* d7, d6: the colour's planes */
	register long lm, rm;		/* d5, d4: the edge masks, in both halves */
	register int rows;		/* d3: rows - 1, counted down to -1 */
	int chunks, skip, midBytes, t;
	unsigned ul, ur;
	long *cp;
	Rect r;

	r.left = left;
	r.top = top;
	r.right = right;
	r.bottom = bottom;
	ShieldCursor(&r);
	cp = COLOUR_PLANES(port->fgColor);
	c01 = cp[0];
	c23 = cp[1];
	if (right - left < 0) {
		t = left; left = right; right = t;
	}
	rm = gRightEdgeMask[right & 15];
	rm |= rm << 16;
	lm = gLeftEdgeMask[left & 15];
	lm |= lm << 16;
	/* the chunk offsets use unsigned shifts, as the assembly */
	ul = left & -16;
	ur = right & -16;
	lp = (long *)(port->portBits.baseAddr + gScreenRowOffset[top]);
	(char *)lp += ul >> 1;
	chunks = (ur >> 4) - (ul >> 4);
	skip = (19 - chunks) << 3;		/* to the next line, from the end of this row */
	midBytes = chunks - 1 << 3;		/* the middle chunks */
	if ((rows = top - bottom) < 0)
		rows = -rows;
	do {
		if (chunks == 0) {
			*lp ^= (*lp ^ c01) & lm & rm; lp++;
			*lp ^= (*lp ^ c23) & lm & rm; lp++;
		} else {
			*lp ^= (*lp ^ c01) & lm; lp++;
			*lp ^= (*lp ^ c23) & lm; lp++;
			if (chunks >= 2) {
				end = (long *)((char *)lp + midBytes);
				do {
					*lp++ = c01;
					*lp++ = c23;
				} while (lp < end);
			}
			*lp ^= (*lp ^ c01) & rm; lp++;
			*lp ^= (*lp ^ c23) & rm; lp++;
		}
		(char *)lp += skip;
	} while (--rows != -1);
	UnshieldCursor();
}

/*
 * 0x2E9C4: inverts the rectangle (left, top)-(right, bottom) of port's
 * bitmap on all 4 planes (colour c becomes c ^ 15), edges included, with the
 * cursor hidden. Like FillRectLow: left / right sorted, top / bottom not.
 */
InvertRectLow(port, left, top, right, bottom)
GrafPort *port;
int left, top, right, bottom;
{
	register long *lp;		/* a5 */
	register long lm, rm;		/* d7, d6: the edge masks, in both halves */
	register int rows;		/* d5: rows - 1 */
	register int n;			/* d4: middle chunks - 1 */
	register long ones;		/* d3: -1, for eor.l to memory */
	int chunks, skip, t;
	unsigned ul, ur;

	HideCursor();
	ones = -1L;
	if (right - left < 0) {
		t = left; left = right; right = t;
	}
	rm = gRightEdgeMask[right & 15];
	rm |= rm << 16;
	lm = gLeftEdgeMask[left & 15];
	lm |= lm << 16;
	ul = left & -16;
	ur = right & -16;
	lp = (long *)(port->portBits.baseAddr + gScreenRowOffset[top]);
	(char *)lp += ul >> 1;
	chunks = (ur >> 4) - (ul >> 4);
	skip = (19 - chunks) << 3;
	if ((rows = top - bottom) < 0)
		rows = -rows;
	do {
		if (chunks == 0) {
			*lp++ ^= lm & rm;
			*lp++ ^= lm & rm;
		} else {
			*lp++ ^= lm;
			*lp++ ^= lm;
			if ((n = chunks - 2) >= 0) {
				do {
					*lp++ ^= ones;
					*lp++ ^= ones;
				} while (--n >= 0);
			}
			*lp++ ^= rm;
			*lp++ ^= rm;
		}
		(char *)lp += skip;
	} while (--rows != -1);
	ShowCursor();
}

/*
 * 0x2EAC4: draws len characters of text (len < 0: up to the NUL; a NUL
 * always ends it) in the 8-pixel proportional font at port->pnLoc (the
 * glyph's top row is pnLoc.v - 6) in port->fgColor, advancing the pen by
 * each character's width + 1 and wrapping to 8 rows lower at x 320. Mode
 * bit 0 (opaque) paints bkColor behind the glyphs: the character's width +
 * 1 columns for wide characters (width 8), 8 columns for the others. The
 * cursor is hidden meanwhile. A glyph above the screen top is drawn from
 * line 0 with its top rows (as the assembly).
 */
DrawText(port, text, len)
GrafPort *port;
char *text;
int len;
{
	register long *lp;		/* a5: the screen, planes 0/1 or 2/3 */
	register unsigned char *gp;	/* a4: the glyph row */
	register long k01, k23;		/* d7, d6: fg planes (transparent) / bg planes (opaque) */
	register long gm;		/* d5: the glyph row's bits, in both halves */
	register int sh;		/* d4: the glyph byte's shift */
	register int n;			/* d3: rows - 1, counted down to -1 */
	long x01, x23;			/* opaque: bg ^ fg planes */
	long ml;			/* the character's mask (long: across two chunks) */
	long mA, mB;			/* opaque: the masks of the two chunks, in both halves */
	unsigned m;			/* the character's mask (one chunk) */
	long *cp;
	unsigned char *tp;
	int opaque, c, w, extra, s, x, y;

	tp = (unsigned char *)text;
	w = 0;
	HideCursor();
	if (len < 0)
		len = 0x7FFF;
	opaque = port->mode & MODE_OPAQUE;
	cp = COLOUR_PLANES(port->fgColor);
	k01 = cp[0];
	k23 = cp[1];
	if (opaque) {
		cp = COLOUR_PLANES(port->bkColor);
		x01 = k01 ^ cp[0];
		x23 = k23 ^ cp[1];
		k01 = cp[0];
		k23 = cp[1];
	}
	while (--len >= 0) {
		if ((c = *tp++) == 0)
			break;
		if ((w = gFontWidths[c]) != 0) {
			w++;
			gp = &gFontGlyphs[c];
			n = 7;
			if ((y = port->pnLoc.v - 6) < 0) {
				n += y;
				y = 0;
			}
			x = port->pnLoc.h;
			lp = (long *)(port->portBits.baseAddr + gScreenRowOffset[y]);
			(char *)lp += x >> 1 & -8;
			s = x & 15;
			/* the mask: 8 columns, or width + 1 for a wide glyph (shifted one more) */
			if (w > 8) {
				m = ~(0xFFFF << w);
				extra = w - 8;
				s += extra;
			} else {
				extra = 0;
				m = 0xFF;
			}
			s = 8 - s;
			if (s >= 0) {
				/* within one chunk */
				m <<= s;
				sh = s + extra;
				if (opaque) {
					mA = m;
					mA |= mA << 16;
					do {
						gm = (unsigned)(*gp << sh);
						gm |= gm << 16;
						lp[0] ^= (lp[0] ^ (k01 ^ x01 & gm)) & mA;
						lp[1] ^= (lp[1] ^ (k23 ^ x23 & gm)) & mA;
						gp += GLYPH_STRIDE;
						(char *)lp += ROW_BYTES;
					} while (--n != -1);
				} else {
					do {
						gm = (unsigned)(*gp << sh) & m;
						gm |= gm << 16;
						lp[0] ^= (lp[0] ^ k01) & gm;
						lp[1] ^= (lp[1] ^ k23) & gm;
						gp += GLYPH_STRIDE;
						(char *)lp += ROW_BYTES;
					} while (--n != -1);
				}
			} else {
				/* across two chunks: the high word goes to the first */
				s += 16;
				ml = (long)m << s;
				sh = s + extra;
				if (opaque) {
					mA = ml & 0xFFFF0000L;
					mA |= (unsigned long)mA >> 16;
					mB = ml & 0xFFFF;
					mB |= mB << 16;
					do {
						gm = (long)*gp << sh;
						gm = gm & 0xFFFF0000L | (unsigned long)gm >> 16;
						lp[0] ^= (lp[0] ^ (k01 ^ x01 & gm)) & mA;
						lp[1] ^= (lp[1] ^ (k23 ^ x23 & gm)) & mA;
						gm = (long)*gp << sh & 0xFFFF;
						gm |= gm << 16;
						lp[2] ^= (lp[2] ^ (k01 ^ x01 & gm)) & mB;
						lp[3] ^= (lp[3] ^ (k23 ^ x23 & gm)) & mB;
						gp += GLYPH_STRIDE;
						(char *)lp += ROW_BYTES;
					} while (--n != -1);
				} else {
					do {
						gm = (long)*gp << sh & ml & 0xFFFF0000L;
						gm |= (unsigned long)gm >> 16;
						lp[0] ^= (lp[0] ^ k01) & gm;
						lp[1] ^= (lp[1] ^ k23) & gm;
						gm = (long)*gp << sh & ml & 0xFFFF;
						gm |= gm << 16;
						lp[2] ^= (lp[2] ^ k01) & gm;
						lp[3] ^= (lp[3] ^ k23) & gm;
						gp += GLYPH_STRIDE;
						(char *)lp += ROW_BYTES;
					} while (--n != -1);
				}
			}
		}
		/* advance the pen (by 0 for a character that is not drawn) */
		if ((x = port->pnLoc.h + w) - TEXT_WRAP >= 0) {
			x -= TEXT_WRAP;
			port->pnLoc.v += 8;
		}
		port->pnLoc.h = x;
	}
	ShowCursor();
}

/*
 * 0x2ED22: the width of character c in pixels, spacing column included
 * (font width + 1), 0 for a character the font does not draw.
 */
CharWidth(c)
int c;
{
	register int w;

	if ((w = gFontWidths[c]) != 0)
		w++;
	return w;
}

/*
 * 0x2ED38: the width in pixels of count characters of text from offset
 * firstByte (NULs included), as DrawText advances the pen. count is a
 * 16-bit loop count: -1 counts 65535 characters, as the assembly's dbf.
 */
TextWidth(text, firstByte, count)
char *text;
int firstByte, count;
{
	register unsigned char *p;
	register unsigned n;
	register int sum, w;

	p = (unsigned char *)text + firstByte;
	sum = 0;
	if ((n = count) != 0)
		do {
			if ((w = gFontWidths[*p++]) != 0)
				sum += w + 1;
		} while (--n != 0);
	return sum;
}

/*
 * 0x2ED68: copies a width x height rectangle from (srcH, srcV) of src to
 * (dstH, dstV) of dst (4-plane bitmaps, each with its own rowBytes),
 * shifting each row for the bit offset between srcH and dstH, with the
 * cursor shielded (see bug 1.10). The rows are copied top down, the chunks
 * left to right, the planes in order, as the assembly: an overlapping copy
 * gives the same result.
 */
CopyBitsLow(src, srcH, srcV, dst, dstH, dstV, width, height)
BitMap *src;
int srcH, srcV;
BitMap *dst;
int dstH, dstV, width, height;
{
	register unsigned *sp;		/* a5: the left word of the source window */
	register unsigned *dp;		/* a4: the destination */
	register int r;			/* d7: the window's right shift */
	register unsigned mask;		/* d6: the edge mask */
	register int rows;		/* d5: rows - 1, counted down to -1 */
	register int n;			/* d4: middle chunks - 1 */
	unsigned lmask, rmask, ul, ur;
	int chunks, srcSkip, dstSkip, delta;
	Rect rc;

#if FIX_BUGS
	/*
	 * bug 1.10: the cursor is shielded around the destination as before,
	 * and also around the source when the source is the cursor's screen.
	 * ShieldCursor hides the cursor once at most (a second call does
	 * nothing once it is hidden), and one UnshieldCursor shows it again.
	 */
	rc.left = dstH;
	rc.top = dstV;
	rc.right = dstH + width;
	rc.bottom = dstV + height;
	ShieldCursor(&rc);
	if (src->baseAddr == gCursorScreen) {
		rc.left = srcH;
		rc.top = srcV;
		rc.right = srcH + width;
		rc.bottom = srcV + height;
		ShieldCursor(&rc);
	}
#else
	/*
	 * BUG 1.10 (original): meant to shield the source rectangle when the
	 * source is the screen, but compares the low word of src (the BitMap
	 * pointer) with the high word of gCursorScreen: they never match, so
	 * the destination rectangle is always shielded.
	 */
	if ((unsigned)(long)src == *(unsigned *)&gCursorScreen) {
		rc.left = srcH;
		rc.top = srcV;
	} else {
		rc.left = dstH;
		rc.top = dstV;
	}
	rc.right = rc.left + width;
	rc.bottom = rc.top + height;
	ShieldCursor(&rc);
#endif
	/* the line offset: the low word of the product (mulu), sign-extended (adda.w), as the chunk offset */
	sp = (unsigned *)(src->baseAddr + srcV * src->rowBytes);
	(char *)sp += (srcH & -16) >> 1;
	dp = (unsigned *)(dst->baseAddr + dstV * dst->rowBytes);
	(char *)dp += (dstH & -16) >> 1;
	ul = dstH;
	ur = dstH + width - 1;
	lmask = gLeftEdgeMask[ul & 15];
	rmask = gRightEdgeMask[ur & 15];
	chunks = (ur >> 4) - (ul >> 4);		/* unsigned shifts, as the assembly */
	dstSkip = dst->rowBytes - 8 - (chunks << 3);
	srcSkip = src->rowBytes - 8 - (chunks << 3);
	rows = height - 1;
	/*
	 * A destination word is the low word of (sp[0] : sp[4]) >> r, sp[4]
	 * being the source chunk under it: with the destination further right
	 * (delta >= 0) the window is the source chunk to the left and that one,
	 * otherwise that one and the chunk to its right.
	 */
	if ((delta = (dstH & 15) - (srcH & 15)) >= 0) {
		sp -= 4;
		r = delta;
	} else
		r = delta + 16;
#define WINDOW	(unsigned)(((unsigned long)sp[0] << 16 | sp[4]) >> r)
	if (r == 0) {
		/* aligned: the window is the word itself */
		do {
			mask = lmask;
			if (chunks != 0) {
				*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
				*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
				*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
				*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
				if ((n = chunks - 2) >= 0) {
					do {
						*dp++ = sp[4]; sp++;
						*dp++ = sp[4]; sp++;
						*dp++ = sp[4]; sp++;
						*dp++ = sp[4]; sp++;
					} while (--n >= 0);
				}
				mask = 0xFFFF;
			}
			mask &= rmask;
			*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
			*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
			*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
			*dp ^= (*dp ^ sp[4]) & mask; dp++; sp++;
			(char *)sp += srcSkip;
			(char *)dp += dstSkip;
		} while (--rows != -1);
	} else {
		do {
			mask = lmask;
			if (chunks != 0) {
				*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
				*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
				*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
				*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
				if ((n = chunks - 2) >= 0) {
					do {
						*dp++ = WINDOW; sp++;
						*dp++ = WINDOW; sp++;
						*dp++ = WINDOW; sp++;
						*dp++ = WINDOW; sp++;
					} while (--n >= 0);
				}
				mask = 0xFFFF;
			}
			mask &= rmask;
			*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
			*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
			*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
			*dp ^= (*dp ^ WINDOW) & mask; dp++; sp++;
			(char *)sp += srcSkip;
			(char *)dp += dstSkip;
		} while (--rows != -1);
	}
#undef WINDOW
	UnshieldCursor();
}

#endif /* C_CODE */
