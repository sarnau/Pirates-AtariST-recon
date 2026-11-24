/*
 * lzw.c - MPS Labs LZW decompression (C_CODE 1): the C version of lzw.s,
 * module 46 (0x303A0-0x304D4).
 *
 * One function, LZW_Decompress, a statement-by-statement port of the
 * assembly (register names in the comments). Differences in form: the
 * decoded string is reversed through the static gLzwStack where the
 * assembly pushes it on the machine stack (two bytes per character, a7
 * stays even); the dictionary gLzwPrefix / gLzwSuffix, local labels of
 * lzw.s, are statics here, in the same order and contiguous (4,096 + 2,048
 * bytes of BSS). Nothing stays in assembly.
 *
 * FIX_BUGS (original_game_bugs.md 2.7, the LZW part): a stream that would
 * widen its codes past 11 bits (past the 2048-entry tables) fails when it
 * gets there; the first code no longer takes an uninitialised previous
 * code; the string stack is bounded (a corrupt dictionary can chain in a
 * cycle); and the output is bounded: by LZW_DecodeMax's dstMax, or by
 * LZW_OUT_MAX for LZW_Decompress, whose interface has no size. Each of them
 * returns -1, like a bad code.
 */
#define CCODE_FILE	1		/* see ccheck.c: the check build renames this file's functions */
#include "pirates.h"

#if C_CODE

#define LZW_ENTRIES	2048		/* dictionary size: codes of up to 11 bits */
#define LZW_STACK	2048		/* the longest string: a chain through every entry */

static unsigned char gLzwStack[LZW_STACK];	/* the string of a code, last byte first */

/*
 * The dictionary (lzw.s BSS), last in the module's BSS as in lzw.s:
 * gLzwPrefix[i] is the prefix code of entry i, 0xFFFF for none (entries
 * 0..255 are the literals); gLzwSuffix[i] is its last byte. Without
 * FIX_BUGS, a maximum code width over 11 writes prefix codes on into
 * gLzwSuffix and suffixes past it (into the library's BSS), as in the
 * original.
 */
static int gLzwPrefix[LZW_ENTRIES];
static unsigned char gLzwSuffix[LZW_ENTRIES];

/* the prefix of code: a word index that wraps at 16 bits like 0(a3,d0.w) with d0 = 2 * code */
#define PREFIX(code)	(*(int *)((char *)gLzwPrefix + ((code) + (code))))

/*
 * Decompresses srcLen bytes of MPS Labs LZW from src to dst (0x303A0).
 * The input is big-endian 16-bit words, codes taken least-significant bit
 * first; the low byte of the first word (src[1]) is the maximum code width
 * (11 in Pirates!) and its high byte (src[0]) already holds the first 8
 * code bits. Codes start at 9 bits and widen when the next free code reaches
 * the limit; there is no clear code: past the maximum width the dictionary
 * is reset to the 256 literals. An odd final byte is read as 8 more bits
 * (the bits it leaves over read as 0). KwKwK (code == next) is handled; the
 * first code after a start also adds an entry, with the previous code as
 * its prefix: uninitialised for the very first, as in the assembly, and the
 * previous round's last code after a reset. The output is not bounded.
 * Returns 0 when the input runs out, -1 on a code above the next free one.
 * Callers: LoadAnimPicture ('Anim' resources) and ShowTitlePicture.
 * With FIX_BUGS this is LZW_DecodeMax, with at most dstMax bytes of output
 * and the checks of bug 2.7 (-1 for each); LZW_Decompress follows it.
 */
#if FIX_BUGS
LZW_DecodeMax(src, dstStart, srcLen, dstMax)
#else
LZW_Decompress(src, dstStart, srcLen)
#endif
unsigned char *src, *dstStart;
long srcLen;
#if FIX_BUGS
long dstMax;
#endif
{
	register int code;	/* -6(a6): the code just read */
	register unsigned bits;	/* d3: the code being assembled, then (d0) its chain */
	register int next;	/* d5: the next free code */
	register int avail;	/* d7: unread bits at the top of word */
	register unsigned word;	/* d6: the last input word */
	register unsigned char *dst;	/* a0 */
	register unsigned char *sp;	/* the string stack (a7 in the assembly) */
	register unsigned *in;	/* a1 */
	unsigned *end;		/* a2: the end of the whole words */
	int nbits;		/* d4: the code width */
	int mask;		/* -8(a6): limit - 1 */
	int limit;		/* -10(a6): 1 << nbits */
	int prev;		/* -4(a6): the code before it */
	unsigned char last;	/* d2: the first byte of the last string */
	char maxbits;		/* -2(a6): src[1], compared as a signed byte */
	char odd;		/* -1(a6): srcLen was odd, the last byte is still unread */
#if FIX_BUGS
	unsigned char *dstEnd;

	dstEnd = dstStart + dstMax;
	prev = -1;		/* the dummy entry 256 of the first round: a 1-byte string */
#endif

	dst = dstStart;
	in = (unsigned *)src;
	end = (unsigned *)(src + (srcLen & ~1L));
	odd = srcLen & 1;
	word = *in++;
	maxbits = word;
	avail = 8;
	for (;;) {
		/* (re)start: the 256 literals, the rest empty (ResetDict 0x30496) */
		for (sp = (unsigned char *)gLzwPrefix; sp != gLzwSuffix; sp += 4)
			*(long *)sp = -1L;		/* no prefix, two entries at a time (gLzwSuffix follows) */
		for (code = 0; code < 256; )
			*sp++ = code++;
		for (; sp != gLzwSuffix + LZW_ENTRIES; sp += 4)
			*(long *)sp = 0L;
		nbits = 9;
		next = 256;
		mask = 511;
		limit = 512;
		for (;;) {
			/* the next code (ReadCode 0x303DA): leftover bits, then whole words */
			bits = word >> 16 - avail;
			while (avail < nbits) {
				if (in >= end) {		/* InputEnd 0x30470 */
					if (!odd)
						return 0;
					odd = 0;
					word = *(unsigned char *)in;
					in = (unsigned *)((unsigned char *)in + 1);
					bits |= word << avail;
					avail += 8;
					continue;
				}
				word = *in++;
				bits |= word << avail;
				avail += 16;
			}
			avail -= nbits;
			code = bits & mask;
			if (code > next)
				return -1;
			/* its string, last byte first (DecodeCode 0x30410) */
			sp = gLzwStack + LZW_STACK;
			bits = code;
			if (code == next) {		/* KwKwK: the previous string + its first byte */
#if FIX_BUGS
				if (prev < 0)		/* no previous string yet */
					return -1;
#endif
				*--sp = last;
				bits = prev;
			}
			/*
			 * The chain down to the literal, all of it on the stack (the
			 * assembly keeps the literal in d2 and writes it first): it
			 * comes off the stack first.
			 */
			do {
#if FIX_BUGS
				if (sp == gLzwStack)	/* longer than the dictionary: a cycle */
					return -1;
#endif
				*--sp = gLzwSuffix[(int)bits];
			} while ((bits = PREFIX((int)bits)) != 0xFFFF);
			last = *sp;
#if FIX_BUGS
			if ((long)dstEnd - (long)dst < (long)(gLzwStack + LZW_STACK - sp))
				return -1;	/* the string does not fit */
#endif
			do
				*dst++ = *sp++;
			while (sp != gLzwStack + LZW_STACK);
			/* a new entry: the previous string + this one's first byte (AddEntry 0x30434) */
			PREFIX(next) = prev;
			gLzwSuffix[next] = last;
			prev = code;
			if (++next < limit)
				continue;
			nbits++;
			limit <<= 1;
			mask = limit - 1;
			if ((char)nbits > maxbits)
				break;
#if FIX_BUGS
			if (next >= LZW_ENTRIES)	/* 12-bit codes and more do not fit the tables */
				return -1;
#endif
		}
	}
}

#if FIX_BUGS
#define LZW_OUT_MAX	39000L		/* the largest output buffer: ShowTitlePicture's NewPtr(TITLE_SIZE) */

/*
 * LZW_Decompress (bug 2.7): LZW_DecodeMax with LZW_OUT_MAX bytes of output
 * at most. LoadAnimPicture's picture buffer is smaller (32,000 bytes); a
 * caller that knows its buffer should call LZW_DecodeMax.
 */
LZW_Decompress(src, dst, srcLen)
unsigned char *src, *dst;
long srcLen;
{
	return LZW_DecodeMax(src, dst, srcLen, LZW_OUT_MAX);
}
#endif

#endif /* C_CODE */
