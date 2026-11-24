/*
 * toolutil.c - Macintosh-style toolbox utilities (module 33, 0x28260-0x28527):
 * quitting, Munger, BlockMove and NumToString.
 */
#include "pirates.h"

extern SetHandleSize();
extern BlockMove();

/* powers of ten for NumToString; [0] is unused */
static int gPowersOf10[] = { 0, 1, 10, 100, 1000, 10000 };

/* Leaves the game: exit(0). */
QuitGame()
{
	exit(0);
}

/*
 * Mac Munger: searches the handle's data from offset for the len1 bytes at
 * ptr1 (ptr1 == 0: take len1 bytes at offset; len1 < 0: up to the end),
 * then replaces them with the len2 bytes at ptr2, resizing the handle.
 * Returns the offset after the inserted bytes, or the offset of the match
 * when ptr2 is 0, or -1 when the pattern is not found.
 *
 * BUG (latent): after a partial match the search does not advance, so the
 * same position matches again and the loop never ends.
 */
long
Munger(h, offset, ptr1, len1, ptr2, len2)
char **h;
register long offset;
char *ptr1;
long len1;
char *ptr2;
long len2;
{
	char *end;
	long size;
	long newSize;
	register int n;
	register char *pat, *q, *p;

	size = GetHandleSize(h);
	p = *h + offset;
	end = *h + size;
	if (ptr1 == 0) {
		if (len1 < 0)
			len1 = size - offset;
	} else {
#if FIX_BUGS
		/*
		 * fix for bug 2.8 (original_game_bugs.md): after a partial match
		 * the search goes on at the next byte, and a pattern cut off by
		 * the end of the data is not a match
		 */
		for (;;) {
			while (p < end && *p != *ptr1)
				p++;
			if (p >= end)
				return -1;
			for (n = 0, pat = ptr1, q = p; n < len1 && q < end && *q == *pat; pat++, q++, n++)
				;
			if (n >= len1)
				break;
			if (q >= end)
				return -1;
			p++;
		}
#else
		do {
			while (*p != *ptr1 && p < end)
				p++;
			if (p >= end)
				return -1;
			for (n = 0, pat = ptr1, q = p; *q == *pat && n < len1 && q < end; pat++, q++, n++)
				;
		} while (n < len1 && q < end);
#endif
	}
	offset = p - *h;
	if (ptr2) {
		if ((newSize = size - len1 + len2) > size)
			SetHandleSize(h, newSize);
		pat = *h + (offset + len1);
		BlockMove(pat, *h + (offset + len2), (long)(*h + size) - (long)pat);
		BlockMove(ptr2, *h + offset, len2);
		if (newSize < size)
			SetHandleSize(h, newSize);
		offset += len2;
	}
	return offset;
}

/*
 * Mac BlockMove(src, dst, count), overlap-safe (memmove). The addresses are
 * masked to 24 bits. When dst lies inside (src, src + count) it copies
 * backwards. Long words when src and dst are both even, bytes otherwise and
 * for the rest.
 */
BlockMove(src, dst, count)
register char *src, *dst;
register unsigned long count;
{
	char aligned;

	aligned = ((long)src & 1) == 0 && ((long)dst & 1) == 0;
	src = (char *)((long)src & 0xFFFFFFL);
	dst = (char *)((long)dst & 0xFFFFFFL);
	if (src < dst && src + count > dst) {
		src += count;
		dst += count;
		if (aligned) {
			while (count & 3) {
				count--;
				*--dst = *--src;
			}
			while (count >= 4) {
				*--((long *)dst) = *--((long *)src);
				count -= 4;
			}
		}
		while (count--)
			*--dst = *--src;
	} else {
		if (aligned) {
			while (count >= 4) {
				*((long *)dst)++ = *((long *)src)++;
				count -= 4;
			}
		}
		while (count--)
			*dst++ = *src++;
	}
}

/*
 * Decimal ASCII of n into s, with a '-' sign. Five digits at most: only
 * correct for |n| < 100000.
 */
NumToString(n, s)
register long n;
register char *s;
{
	register int i;

	if (n == 0)
		*s++ = '0';
	else {
		if (n < 0) {
			*s++ = '-';
			n *= -1;
		}
		for (i = 5; n < gPowersOf10[i]; i--)
			;
		do {
			*s++ = n / gPowersOf10[i] + '0';
			n %= gPowersOf10[i];
		} while (--i);
	}
	*s = 0;
}
