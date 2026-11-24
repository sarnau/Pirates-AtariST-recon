/*
 * ccheck.c - the differential check of the C replacements of the assembly
 * modules (C_CHECK 1, built by tools/linkdat.py --c-check). Test build only.
 *
 * The check build links each assembly module together with its C version.
 * tools/linkdat.py generates cchk.h, which gives the C versions' functions
 * names of their own (c...) and sends the game's C calls of the functions
 * listed under CHECKED below to the wrappers in this file (k...). A wrapper
 *  1. saves the memory the call can change (ChkBegin),
 *  2. runs the assembly, keeps the memory it leaves and puts the saved
 *     memory back (ChkMiddle),
 *  3. runs the C version and compares its memory and result with the
 *     assembly's, byte for byte (ChkEnd).
 * The game goes on with the C version's result. While one of the two runs
 * is going, every call of a checked function goes to the same side
 * (assembly or C) without a check of its own (gChk.world).
 *
 * The memory saved and compared: the program's data and BSS (without gChk),
 * the heap's header and used blocks, the user stack from the wrapper's
 * arguments up, and the logical and physical screens; also gfxprim.s's
 * text, which patches itself for the pen colour (restored, not compared). The copies run in
 * supervisor mode with the interrupts masked (ccheckv.s), so an interrupt
 * never sees half-restored memory. XBIOS Random() is answered from a seed in
 * the saved memory (ccheckv.s hooks trap #14), so both runs draw the same
 * numbers. What interrupts change during a run (the VBL count, the mouse,
 * the sound channels) can still differ: a self-check (mode 2: the assembly
 * twice) shows it, and gChk.excl leaves such ranges out of the comparison.
 *
 * gChk is read and written by test scripts through Hatari's debugger (the
 * symbol gChk_ in pirates.unx; the offsets are in the comments):
 *   mode	0 off (the assembly only), 1 check, 2 self-check
 *   on[id]	0: do not check function id, n: check every n-th call
 *   cDefault	what an unchecked call runs: 0 the assembly, 1 the C version
 *   excl	up to CHK_NEXCL [start, end) address ranges not compared
 *   keep	up to CHK_NKEEP ranges neither restored nor compared: state an
 *		interrupt owns together with the hardware, such as a digitised
 *		sample playing (restoring it under the running interrupt crashes)
 *   seen / calls / bad [id]	calls made, calls checked, checks that differed
 *   log	the first CHK_NLOG differences (ChkLogEntry); nLog = 0 empties it
 * The ids are the positions in the CHECKED list. A wrapper exists only when its
 * module is in the check build (cchk.h defines K_<name> for it).
 *
 * Without a check build, nothing here exists: the file is all #if C_CHECK.
 *
 * The functions are the ones the game's C code calls, in the order of their ids:
 * CHECKED: SeaBattleStep MapVoyageEngine MeleeStep LZW_Decompress SinMulThunk CosMul DrawNumberPadded XbiosRandom DrawTileString DrawLineLow FillRectLow InvertRectLow DrawText CharWidth TextWidth CopyBitsLow DissolveCopy DrawMaskedBitmap ReplaceColorInRect CopyScreen FillScreenColor */
#define CCHECK_FILE	1
#include <osbind.h>
#include "pirates.h"
#if C_CHECK

#define CHK_NFN		32	/* function ids */
#define CHK_NEXCL	16	/* ranges left out of the comparison */
#define CHK_NKEEP	8	/* ranges neither restored nor compared */
#define CHK_NLOG	64	/* differences kept */
#define CHK_NREG	400	/* memory regions of one check */
#define CHK_HEAP_MIN	1100000L	/* memory left for the game's heap */
#define CHK_BUF_MAX	1600000L	/* bytes per buffer at most */

/* a - b in bytes: MWC's pointer difference is a 16-bit int */
#define DIFF(a, b)	((long)(a) - (long)(b))

#define W_NONE	0
#define W_ASM	1
#define W_C	2

/* the function ids: the CHECKED list's order */
#define ID_SeaBattleStep	0
#define ID_MapVoyageEngine	1
#define ID_MeleeStep	2
#define ID_LZW_Decompress	3
#define ID_SinMulThunk	4
#define ID_CosMul	5
#define ID_DrawNumberPadded	6
#define ID_XbiosRandom	7
#define ID_DrawTileString	8
#define ID_DrawLineLow	9
#define ID_FillRectLow	10
#define ID_InvertRectLow	11
#define ID_DrawText	12
#define ID_CharWidth	13
#define ID_TextWidth	14
#define ID_CopyBitsLow	15
#define ID_DissolveCopy	16
#define ID_DrawMaskedBitmap	17
#define ID_ReplaceColorInRect	18
#define ID_CopyScreen	19
#define ID_FillScreenColor	20

typedef struct {
	short	id;		/* +0: the function */
	short	region;		/* +2: the region the address lies in; -1 = the result */
	long	call;		/* +4: the number of the call (gChk.seen[id]) */
	char	*addr;		/* +8: the first differing byte */
	long	asmValue;	/* +12: the long at addr after the assembly */
	long	cValue;		/* +16: and after the C version */
} ChkLogEntry;			/* 20 bytes */

typedef struct {
	char	*start;
	long	len;
	short	noCmp;		/* saved and restored, but not compared */
} ChkRegion;

/* All state of the check, in one block that is never saved, restored or compared. */
struct {
	short	mode;			/* +0: 0 off, 1 check, 2 self-check */
	short	world;			/* +2: W_ASM / W_C while a run goes on */
	short	cDefault;		/* +4: unchecked calls run 0 the assembly, 1 the C */
	short	nExcl;			/* +6 */
	char	*excl[CHK_NEXCL][2];	/* +8: [start, end) */
	short	on[CHK_NFN];		/* +136 */
	long	seen[CHK_NFN];		/* +200: calls made */
	long	calls[CHK_NFN];		/* +328: calls checked */
	long	bad[CHK_NFN];		/* +456: checks with a difference */
	short	nLog;			/* +584 */
	short	overflow;		/* +586: checks skipped because the memory did not fit */
	ChkLogEntry log[CHK_NLOG];	/* +588 */
	long	ra, rc;			/* +1868: the results of the two runs */
	short	id;			/* +1876: the function being checked */
	short	nReg;			/* +1878 */
	long	total;			/* +1880: bytes in the regions */
	char	*bufPre;		/* +1884: the memory before the call */
	char	*bufAsm;		/* +1888: the memory the assembly left */
	long	bufSize;		/* +1892 */
	char	*dataStart, *dataEnd;	/* +1896: the program's data and BSS */
	char	*stackLow, *stackTop;	/* +1904: the stack saved */
	unsigned long seed;		/* +1912: gChkSeed kept over a check of XbiosRandom */
	short	noCmp;		/* +1916: ChkAddRegion's kind of region */
	char	*keep[CHK_NKEEP][2];	/* +1918: [start, end) */
	short	nKeep;			/* +1982 */
	ChkRegion reg[CHK_NREG];	/* +1984 */
} gChk;

long gChkOldTrap14;		/* the trap #14 handler before ChkTrap14 (ccheckv.s) */
unsigned long gChkSeed = 0x2F1D3A5BL;	/* the Random() seed: saved and restored with the data */

extern ChkTrap14(), ChkCopy(), ChkIplOff(), ChkIplSet();
#ifdef C_XbiosRandom
extern unsigned C_XbiosRandom();	/* as pirates.h declares XbiosRandom: compared zero-extended, as the asm's */
#endif
extern long ChkCmp();
extern ChkHeapRange();		/* memory.c */
extern DrawLineLow(), GetKeys();	/* gfxprim.s, ikbd.s */
static ChkSaveAll(), ChkMiddleSuper();

/* Supervisor: the basepage of the running program (PIRATES.DAT), from the OS header's p_run. */
static long
ChkFindBasepage()
{
	long sysbase;

	sysbase = *(long *)0x4F2L;
	return **(long **)(sysbase + 0x28);
}

/* XBIOS Random() for the check build (called by ChkTrap14): the TOS formula on gChkSeed. */
long
ChkRandom()
{
	gChkSeed = gChkSeed * 3141592621L + 1;
	return (gChkSeed >> 8) & 0xFFFFFFL;
}

/* Called by main() before InitSystem: finds the data, BSS and stack, takes the two buffers
 * before the heap takes the rest of the memory, hooks Random(), and switches the check on. */
ChkInit()
{
	register char *bp;
	register long size;
	register int i;

	bp = (char *)Supexec(ChkFindBasepage);
	gChk.dataStart = *(char **)(bp + 0x10);				/* p_dbase */
	gChk.dataEnd = *(char **)(bp + 0x18) + *(long *)(bp + 0x1C);	/* p_bbase + p_blen */
	gChk.stackTop = *(char **)(bp + 4);	/* p_hitpa: crts0 put the stack top there */
	size = (Malloc(-1L) - CHK_HEAP_MIN) / 2;
	if (size > CHK_BUF_MAX)
		size = CHK_BUF_MAX;
	size &= ~3L;
	if (size > 0) {
		gChk.bufPre = (char *)Malloc(size);
		gChk.bufAsm = (char *)Malloc(size);
		gChk.bufSize = size;
	}
	for (i = 0; i < CHK_NFN; i++)
		gChk.on[i] = 1;
	gChk.mode = 0;	/* off until a test script switches it on: checking every call makes menus very slow */
	gChkOldTrap14 = Setexc(46, ChkTrap14);
}

/* Adds [start, start + len) to the regions, without gChk and the buffers. */
static
ChkAddRegion(start, len)
register char *start;
long len;
{
	register char *end, *s, *e;

	register int i;

	end = start + len;
	for (i = -1; i < gChk.nKeep; i++) {	/* cut out gChk and the kept ranges */
		if (i < 0) {
			s = (char *)&gChk;
			e = s + sizeof(gChk);
		} else {
			s = gChk.keep[i][0];
			e = gChk.keep[i][1];
		}
		if (start < e && end > s) {
			if (start < s)
				ChkAddRegion(start, DIFF(s, start));
			if (end > e)
				ChkAddRegion(e, DIFF(end, e));
			return;
		}
	}
	if (start < gChk.bufPre + gChk.bufSize && end > gChk.bufPre
	    || start < gChk.bufAsm + gChk.bufSize && end > gChk.bufAsm)
		return;		/* never the buffers */
	start = (char *)((long)start & ~1L);
	len = (DIFF(end, start) + 1) & ~1L;
	if (len <= 0)
		return;
	if (gChk.nReg > 0) {			/* join a region that ends where this one starts */
		register ChkRegion *r;

		r = &gChk.reg[gChk.nReg - 1];
		if (r->start + r->len == start && r->noCmp == gChk.noCmp) {
			r->len += len;
			gChk.total += len;
			return;
		}
	}
	if (gChk.nReg >= CHK_NREG) {
		gChk.total = gChk.bufSize + 1;		/* too many: the check is skipped */
		return;
	}
	gChk.reg[gChk.nReg].start = start;
	gChk.reg[gChk.nReg].len = len;
	gChk.reg[gChk.nReg].noCmp = gChk.noCmp;
	gChk.nReg++;
	gChk.total += len;
}

/* Is addr in one of the excluded ranges? Returns the end of that range, or 0. */
static char *
ChkExcluded(addr)
register char *addr;
{
	register int i;

	for (i = 0; i < gChk.nExcl; i++)
		if (addr >= gChk.excl[i][0] && addr < gChk.excl[i][1])
			return gChk.excl[i][1];
	return (char *)0;
}

/* Lists the memory of this call: data and BSS, the heap, the stack from args up, the screens. */
static
ChkRegions(args)
char *args;
{
	char *heap, *first, *end;
	register char *b;
	register long len;
	register char *scr;

	ChkAddRegion(gChk.dataStart, DIFF(gChk.dataEnd, gChk.dataStart));
	ChkHeapRange(&heap, &first, &end);
	ChkAddRegion(heap, DIFF(first, heap));
	for (b = first; b < end; b += len) {	/* the heap's blocks: header + length; free ones have flags 0 */
		len = *(long *)b & 0xFFFFFFL;
		if (len <= 0)
			break;
		if (*(unsigned char *)b)
			ChkAddRegion(b, len);
	}
	gChk.stackLow = args;
	ChkAddRegion(args, DIFF(gChk.stackTop, args));
	scr = (char *)Logbase();
	if (scr < heap || scr >= end)
		ChkAddRegion(scr, 32000L);
	b = (char *)Physbase();
	if (b != scr && (b < heap || b >= end))
		ChkAddRegion(b, 32000L);
#ifdef C_DrawLineLow
	/* gfxprim.s patches its own code for the pen colour: put it back between the runs (the C has no such
	 * state, so it is not compared). The module's text runs from DrawLineLow to ikbd.s's GetKeys. */
	gChk.noCmp = 1;
	ChkAddRegion((char *)DrawLineLow, DIFF(GetKeys, DrawLineLow));
	gChk.noCmp = 0;
#endif
}

/* Supervisor, interrupts masked: the regions -> gChk.bufPre. */
static
ChkSaveAll()
{
	register int i, sr;
	register char *buf;

	sr = ChkIplOff();
	buf = gChk.bufPre;
	for (i = 0; i < gChk.nReg; i++) {
		ChkCopy(buf, gChk.reg[i].start, gChk.reg[i].len);
		buf += gChk.reg[i].len;
	}
	ChkIplSet(sr);
}

/* Supervisor, interrupts masked: the regions -> gChk.bufAsm, then gChk.bufPre -> the regions. */
static
ChkMiddleSuper()
{
	register int i, sr;
	register char *pre, *after;

	sr = ChkIplOff();
	pre = gChk.bufPre;
	after = gChk.bufAsm;
	for (i = 0; i < gChk.nReg; i++) {
		ChkCopy(after, gChk.reg[i].start, gChk.reg[i].len);
		ChkCopy(gChk.reg[i].start, pre, gChk.reg[i].len);
		pre += gChk.reg[i].len;
		after += gChk.reg[i].len;
	}
	ChkIplSet(sr);
}

/* Starts the check of a call of function id whose first argument is at args.
 * Returns 0 if this call is not checked (the caller then runs one version). */
ChkBegin(id, args, pure)
int id;
char *args;
int pure;
{
	gChk.seen[id]++;
	if (gChk.mode == 0 || gChk.on[id] == 0 || gChk.seen[id] % gChk.on[id] != 0)
		return 0;
	gChk.nReg = 0;
	gChk.total = 0;
	if (!pure)
		ChkRegions(args);
	if (gChk.total > gChk.bufSize) {
		gChk.overflow++;
		return 0;
	}
	gChk.id = id;
	if (gChk.nReg)
		Supexec(ChkSaveAll);
	gChk.world = W_ASM;
	return 1;
}

/* After the assembly's run: keep its memory and put the memory from before back. */
ChkMiddle()
{
	gChk.world = W_NONE;
	if (gChk.nReg)
		Supexec(ChkMiddleSuper);
	gChk.world = W_C;
}

/* Logs one difference. */
static
ChkLog(region, addr, asmValue, cValue)
int region;
char *addr;
long asmValue, cValue;
{
	register ChkLogEntry *e;

	if (gChk.nLog >= CHK_NLOG)
		return;
	e = &gChk.log[gChk.nLog++];
	e->id = gChk.id;
	e->region = region;
	e->call = gChk.seen[gChk.id];
	e->addr = addr;
	e->asmValue = asmValue;
	e->cValue = cValue;
}

/* After the C version's run: compares its memory and result with the assembly's. */
ChkEnd()
{
	register int i, differs;
	register char *mem, *after, *x;
	register long len, off;

	gChk.world = W_NONE;
	gChk.calls[gChk.id]++;
	differs = 0;
	if (gChk.ra != gChk.rc) {
		ChkLog(-1, (char *)0, gChk.ra, gChk.rc);
		differs = 1;
	}
	after = gChk.bufAsm;
	for (i = 0; i < gChk.nReg; i++) {
		mem = gChk.reg[i].start;
		len = gChk.reg[i].len;
		if (gChk.reg[i].noCmp) {
			after += len;
			continue;
		}
		while (len > 0 && (off = ChkCmp(mem, after, len)) >= 0) {
			mem += off;
			after += off;
			len -= off;
			if (x = ChkExcluded(mem)) {	/* skip the rest of the excluded range */
				off = DIFF(x, mem);
			} else {
				ChkLog(i, mem, *(long *)((long)after & ~1L), *(long *)((long)mem & ~1L));
				differs = 1;
				off = 1;	/* look on behind the difference */
			}
			if ((long)(mem + off) & 1)	/* from an even address: ChkCmp compares longs */
				off++;
			if (off > len)
				off = len;
			mem += off;
			after += off;
			len -= off;
		}
		after += len;
	}
	if (differs)
		gChk.bad[gChk.id]++;
}

/* The wrapper of a function without a result (a void function), and of one with a result. acall runs the
 * assembly, ccall the C version; args is the address of the wrapper's first parameter. */
#define CHKV(id, args, acall, ccall) \
	if (gChk.world == W_C) { ccall; return; } \
	if (gChk.world == W_ASM) { acall; return; } \
	if (!ChkBegin(id, (char *)(args), 0)) { if (gChk.cDefault) ccall; else acall; return; } \
	acall; gChk.ra = gChk.rc = 0; ChkMiddle(); \
	if (gChk.mode == 2) acall; else ccall; ChkEnd()
#define CHKR(id, args, pure, acall, ccall) \
	if (gChk.world == W_C) return ccall; \
	if (gChk.world == W_ASM) return acall; \
	if (!ChkBegin(id, (char *)(args), pure)) return gChk.cDefault ? ccall : acall; \
	gChk.ra = acall; ChkMiddle(); \
	gChk.rc = gChk.mode == 2 ? acall : ccall; ChkEnd(); return gChk.rc
/* XbiosRandom: the only memory it changes is the seed, so only the seed is put back between the runs */
#define CHKRND(id, acall, ccall) \
	if (gChk.world == W_C) return ccall; \
	if (gChk.world == W_ASM) return acall; \
	if (!ChkBegin(id, (char *)0, 1)) return gChk.cDefault ? ccall : acall; \
	gChk.seed = gChkSeed; gChk.ra = acall; ChkMiddle(); \
	gChkSeed = gChk.seed; gChk.rc = gChk.mode == 2 ? acall : ccall; ChkEnd(); return gChk.rc

#ifdef K_SeaBattleStep
K_SeaBattleStep(battle)
char *battle;
{
	CHKV(ID_SeaBattleStep, &battle, SeaBattleStep(battle), C_SeaBattleStep(battle));
}
#endif

#ifdef K_MapVoyageEngine
K_MapVoyageEngine(block)
char *block;
{
	CHKV(ID_MapVoyageEngine, &block, MapVoyageEngine(block), C_MapVoyageEngine(block));
}
#endif

#ifdef K_MeleeStep
K_MeleeStep(block)
char *block;
{
	CHKV(ID_MeleeStep, &block, MeleeStep(block), C_MeleeStep(block));
}
#endif

#ifdef K_LZW_Decompress
K_LZW_Decompress(src, dst, srcLen)
char *src;
char *dst;
long srcLen;
{
	CHKR(ID_LZW_Decompress, &src, 0, LZW_Decompress(src, dst, srcLen), C_LZW_Decompress(src, dst, srcLen));
}
#endif

#ifdef K_SinMulThunk
K_SinMulThunk(angle, r)
int angle;
int r;
{
	CHKR(ID_SinMulThunk, &angle, 1, SinMulThunk(angle, r), C_SinMulThunk(angle, r));
}
#endif

#ifdef K_CosMul
K_CosMul(angle, r)
int angle;
int r;
{
	CHKR(ID_CosMul, &angle, 1, CosMul(angle, r), C_CosMul(angle, r));
}
#endif

#ifdef K_DrawNumberPadded
K_DrawNumberPadded(value, width)
int value;
int width;
{
	CHKV(ID_DrawNumberPadded, &value, DrawNumberPadded(value, width), C_DrawNumberPadded(value, width));
}
#endif

#ifdef K_XbiosRandom
long
K_XbiosRandom(dummy)
int dummy;
{
	CHKRND(ID_XbiosRandom, XbiosRandom(), C_XbiosRandom());
}
#endif

#ifdef K_DrawTileString
K_DrawTileString(tiles, screen, x, y, count, transparent)
char *tiles;
char *screen;
int x;
int y;
int count;
int transparent;
{
	CHKV(ID_DrawTileString, &tiles, DrawTileString(tiles, screen, x, y, count, transparent), C_DrawTileString(tiles, screen, x, y, count, transparent));
}
#endif

#ifdef K_DrawLineLow
K_DrawLineLow(port, h, v)
char *port;
int h;
int v;
{
	CHKV(ID_DrawLineLow, &port, DrawLineLow(port, h, v), C_DrawLineLow(port, h, v));
}
#endif

#ifdef K_FillRectLow
K_FillRectLow(port, left, top, right, bottom)
char *port;
int left;
int top;
int right;
int bottom;
{
	CHKV(ID_FillRectLow, &port, FillRectLow(port, left, top, right, bottom), C_FillRectLow(port, left, top, right, bottom));
}
#endif

#ifdef K_InvertRectLow
K_InvertRectLow(port, left, top, right, bottom)
char *port;
int left;
int top;
int right;
int bottom;
{
	CHKV(ID_InvertRectLow, &port, InvertRectLow(port, left, top, right, bottom), C_InvertRectLow(port, left, top, right, bottom));
}
#endif

#ifdef K_DrawText
K_DrawText(port, text, len)
char *port;
char *text;
int len;
{
	CHKV(ID_DrawText, &port, DrawText(port, text, len), C_DrawText(port, text, len));
}
#endif

#ifdef K_CharWidth
K_CharWidth(c)
int c;
{
	CHKR(ID_CharWidth, &c, 1, CharWidth(c), C_CharWidth(c));
}
#endif

#ifdef K_TextWidth
K_TextWidth(text, firstByte, byteCount)
char *text;
int firstByte;
int byteCount;
{
	CHKR(ID_TextWidth, &text, 1, TextWidth(text, firstByte, byteCount), C_TextWidth(text, firstByte, byteCount));
}
#endif

#ifdef K_CopyBitsLow
K_CopyBitsLow(src, srcH, srcV, dst, dstH, dstV, width, height)
char *src;
int srcH;
int srcV;
char *dst;
int dstH;
int dstV;
int width;
int height;
{
	CHKV(ID_CopyBitsLow, &src, CopyBitsLow(src, srcH, srcV, dst, dstH, dstV, width, height), C_CopyBitsLow(src, srcH, srcV, dst, dstH, dstV, width, height));
}
#endif

#ifdef K_DissolveCopy
K_DissolveCopy(src, dst, area)
char *src;
char *dst;
char *area;
{
	CHKV(ID_DissolveCopy, &src, DissolveCopy(src, dst, area), C_DissolveCopy(src, dst, area));
}
#endif

#ifdef K_DrawMaskedBitmap
K_DrawMaskedBitmap(screen, x, y, planes, width, height, mask, clip, xorMode)
char *screen;
int x;
int y;
char *planes;
int width;
int height;
char *mask;
char *clip;
int xorMode;
{
	CHKV(ID_DrawMaskedBitmap, &screen, DrawMaskedBitmap(screen, x, y, planes, width, height, mask, clip, xorMode), C_DrawMaskedBitmap(screen, x, y, planes, width, height, mask, clip, xorMode));
}
#endif

#ifdef K_ReplaceColorInRect
K_ReplaceColorInRect(port, left, top, right, bottom, from, to)
char *port;
int left;
int top;
int right;
int bottom;
int from;
int to;
{
	CHKV(ID_ReplaceColorInRect, &port, ReplaceColorInRect(port, left, top, right, bottom, from, to), C_ReplaceColorInRect(port, left, top, right, bottom, from, to));
}
#endif

#ifdef K_CopyScreen
K_CopyScreen(src, dst)
char *src;
char *dst;
{
	CHKV(ID_CopyScreen, &src, CopyScreen(src, dst), C_CopyScreen(src, dst));
}
#endif

#ifdef K_FillScreenColor
K_FillScreenColor(screen, colour)
char *screen;
int colour;
{
	CHKV(ID_FillScreenColor, &screen, FillScreenColor(screen, colour), C_FillScreenColor(screen, colour));
}
#endif

#endif /* C_CHECK */
