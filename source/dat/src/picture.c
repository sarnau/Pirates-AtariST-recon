/*
 * picture.c - scene pictures (module 26, 0x23A26-0x243A9).
 *
 * An 'Anim' resource holds an LZW-packed scene: a 46-byte header (size,
 * palette, background offset, group count), the background and the frames
 * of each animation group as planar PackBits bitmaps. They are decoded into
 * a 24,400-byte picture buffer that is reset for each picture. 'PalC'
 * resources give colour variants (towns, faces).
 */
#include <osbind.h>
#include "pirates.h"

#define ANIM_BUF_SIZE	0x5F50L

/* the words of the 46-byte Anim header */
#define AH_WIDTH	1
#define AH_HEIGHT	2
#define AH_BACKGROUND	3	/* offset of the background bitmap */
#define AH_PALETTE	4	/* 16 colours */
#define AH_MAX_FRAMES	21
#define AH_GROUPS	22
#define AH_WORDS	23
#define AH_SIZE		46	/* bytes: AH_WORDS words */

#define AGH_SIZE	12	/* bytes of an AnimGroupHeader */
#define VARIANTS	5	/* colour variants of a 'PalC' table entry */

/* the 12-byte header of a group in the Anim resource */
typedef struct {
	unsigned frameCount;
	int width, height;
	int x, y;
	int speed;
} AnimGroupHeader;

extern int gAnimFrameCount, gAnimMaxGroupFrames;
extern char *gAnimBufBase, *gAnimBufNext;
extern long gAnimBufFree;

BitMap *DecodePackBitsPlanarBitmap(), *AllocBitmap();
char *AllocAnimBuffer();

static int gAnimBufAllocated = 0;
static unsigned char gLastVariantA = 0;	/* colour variants of the last picture */
static unsigned char gLastVariantB = 0;

/*
 * Loads scene picture id into the picture buffer and shows it in *frame
 * (twice, side by side, for the two-panel pictures). Any failure returns
 * early, with whatever was set so far.
 */
LoadAnimPicture(id, twoPanels, variantA, variantB, frame)
int id, twoPanels, variantA, variantB;
Rect *frame;
{
	unsigned hdr[AH_WORDS];
	unsigned frames;
	unsigned groupOffsets[31];
	unsigned frameOffsets[128];
	unsigned char *data;
	char **res;
	register int i;
	register int j;
	register int n;
	register AnimGroup *group;

	InitAnimBuffer();
	if ((res = GetResource(RT_ANIM, id)) == 0)
		return;
	if (*res == 0)
		LoadResource(res);
	data = (*gSpriteOffscreen)->baseAddr;
#if FIX_BUGS && C_CODE
	/* fix for bug 2.7 (original_game_bugs.md), the LZW part: at most the 32,000 bytes of the offscreen bitmap */
	if (LZW_DecodeMax(*res, data, GetHandleSize(res), 32000L))
		return;
#else
	if (LZW_Decompress(*res, data, GetHandleSize(res)))
		return;
#endif
	gScenePosH = frame->left + 5;
	gScenePosV = frame->top + 5;
	gAnimsRunning = 1;
	BlockMove(data, hdr, (long)AH_SIZE);
	gSceneWidth = hdr[AH_WIDTH];
	gSceneHeight = hdr[AH_HEIGHT];
	for (i = 0; i < 16; i++)
		Setcolor(i, hdr[i + AH_PALETTE] & 0x777);
	LoadPalC(id, variantA, variantB);
	gAnimMaxGroupFrames = hdr[AH_MAX_FRAMES];
	gAnimGroupCount = hdr[AH_GROUPS];
	BlockMove(data + AH_SIZE, groupOffsets, (long)gAnimGroupCount * 2);
	if ((gAnimFrames[0] = DecodePackBitsPlanarBitmap(data + hdr[AH_BACKGROUND],
	    gSceneWidth, gSceneHeight)) == 0)
#if FIX_BUGS
		goto fail;
#else
		return 0;
#endif
	n = 1;
	for (i = 0, group = gAnimGroups; i < gAnimGroupCount; i++, group++) {
		if ((frames = ParseAnimGroupHeader(data + groupOffsets[i], group,
		    frameOffsets)) == 0)
#if FIX_BUGS
			goto fail;
#else
			return 0;
#endif
		group->firstFrame = n;
		for (j = 1; j <= frames; j++)
			if ((gAnimFrames[n++] = DecodePackBitsPlanarBitmap(
			    data + frameOffsets[j - 1], group->width, group->height)) == 0)
#if FIX_BUGS
				goto fail;
#else
				return 0;
#endif
	}
	gAnimFrameCount = n;
	FillRectColor(frame, gThePort->bkColor);
	DrawWindowFrame(frame, COLOR_TEXT);
	CopyBits(gAnimFrames[0], 0, 0, gThePort, gScenePosH, gScenePosV,
	    gSceneWidth, gSceneHeight);
	if (twoPanels)
		CopyBits(gAnimFrames[0], 0, 0, gThePort, gScenePosH + 144, gScenePosV,
		    gSceneWidth, gSceneHeight);
#if FIX_BUGS
	return;
fail:
	/*
	 * fix for bug 2.7 (original_game_bugs.md): a picture that cannot be
	 * decoded (too wide, picture buffer full, corrupt) runs no animation,
	 * as its groups may have a NULL frame or none at all
	 */
	gAnimGroupCount = 0;
	return 0;
#endif
}

/*
 * Decodes a planar PackBits picture into a new bitmap: per row, the four
 * plane rows are unpacked and then interleaved word by word into the ST
 * layout. src is read through a 256-byte window. Returns 0 when the bitmap
 * cannot be allocated or a row is corrupt.
 */
BitMap *
DecodePackBitsPlanarBitmap(src, width, height)
unsigned char *src;
int width, height;
{
	int planeBytes;
	int refill;
	long maxPacked;
	unsigned char *in;
	unsigned char window[256];
	BitMap *bm;
	char *rowOut;
	int planeRows[4][20];
	register int y, i, srcAvail, used;
	register int *dst;

	if ((bm = AllocBitmap(width, height)) == 0)
		return 0;
	planeBytes = bm->rowBytes >> 2;
#if FIX_BUGS
	/* fix for bug 2.7 (original_game_bugs.md): a row must fit planeRows (320 pixels) */
	if (planeBytes > sizeof(planeRows[0]))
		return 0;
#endif
	maxPacked = planeBytes + (planeBytes + 127 >> 7);
	dst = (int *)bm->baseAddr;
	in = window + 256;		/* empty: the first row refills it */
	for (y = 0; y < height; y++) {
		for (i = 0; i < 4; i++) {
			rowOut = (char *)planeRows[i];
			used = in - window;
			srcAvail = 256 - used;
			if (srcAvail < maxPacked) {
				BlockMove(in, window, (long)srcAvail);
				BlockMove(src, &window[srcAvail], (long)used);
				refill = used;
				src += used;
				in = window;
				srcAvail += refill;
				used = 256 - srcAvail;
			}
			if (UnpackBitsRow(&in, &rowOut, srcAvail, planeBytes))
				return 0;
		}
		for (i = 0; i < planeBytes / 2; i++) {
			*dst++ = planeRows[0][i];
			*dst++ = planeRows[1][i];
			*dst++ = planeRows[2][i];
			*dst++ = planeRows[3][i];
		}
	}
	return bm;
}

/*
 * Fills group from the group header at src (box, speed, the script as a
 * Pascal string padded to even length) and copies the frame offsets that
 * follow. Returns the number of frames.
 */
ParseAnimGroupHeader(src, group, frameOffsets)
register unsigned char *src;
register AnimGroup *group;
unsigned *frameOffsets;
{
	AnimGroupHeader hdr;
	unsigned char len;

	BlockMove(src, &hdr, (long)AGH_SIZE);
	src += AGH_SIZE;
	group->width = hdr.width;
	group->height = hdr.height;
	group->x = hdr.x;
	group->y = hdr.y;
	group->speed = hdr.speed;
	group->running = 1;
	group->scrollH = 0;
	group->scrollV = 0;
	group->accum = 0;
	group->firstFrame = 0;
	group->unused14 = 0;
	group->level = 0;
	group->repeat[0] = 1;	/* the first step runs position 0 */
	group->pos[0] = 0;
	len = *src++;
#if FIX_BUGS
	/* fix for bug 2.7 (original_game_bugs.md): the script is cut to fit group->script */
	if (len < sizeof(group->script)) {
		BlockMove(src, group->script, (long)len + !(len & 1));
		group->script[len] = 0;
	} else {
		BlockMove(src, group->script, (long)sizeof(group->script) - 1);
		group->script[sizeof(group->script) - 1] = 0;
	}
	src += len + !(len & 1);
#else
	BlockMove(src, group->script, (long)len + !(len & 1));
	src += len + !(len & 1);
	group->script[len] = 0;
#endif
	BlockMove(src, frameOffsets, hdr.frameCount * 2L);
	return hdr.frameCount;
}

/*
 * Resets the picture buffer, which frees every bitmap at once. The buffer
 * itself is allocated on the first call.
 */
InitAnimBuffer()
{
	if (!gAnimBufAllocated) {
		gAnimBufAllocated = 1;
		gAnimBufBase = NewPtr(ANIM_BUF_SIZE);
	}
	gAnimBufFree = ANIM_BUF_SIZE;
	gAnimBufNext = gAnimBufBase;
}

/* Takes size bytes from the picture buffer (no overflow check). */
char *
AllocAnimBuffer(size)
long size;
{
	char *block;

#if FIX_BUGS
	/* fix for bug 2.7 (original_game_bugs.md): NULL when the picture buffer is full */
	if (!gAnimBufNext || size > gAnimBufFree)
		return 0;
#endif
	block = gAnimBufNext;
	gAnimBufNext += size;
	gAnimBufFree -= size;
	return block;
}

/* A width x height 4-plane bitmap in the picture buffer. */
BitMap *
AllocBitmap(width, height)
int width, height;
{
	BitMap *bm;
	int rowBytes;

	rowBytes = (width + 15 & ~15) >> 1;
#if FIX_BUGS
	/* fix for bug 2.7 (original_game_bugs.md): the size in long, not a signed word */
	if (bm = (BitMap *)AllocAnimBuffer((long)rowBytes * height + 14)) {
#else
	if (bm = (BitMap *)AllocAnimBuffer((long)(rowBytes * height) + 14)) {
#endif
		bm->rowBytes = rowBytes;
		bm->bounds.left = 0;
		bm->bounds.top = 0;
		bm->bounds.bottom = height;
		bm->bounds.right = width;
		bm->baseAddr = (char *)(bm + 1);
	}
	return bm;
}

/* Scene picture anim at (x, y) with random colour variants. */
DrawPicture(x, y, anim)
int x, y, anim;
{
	DrawPictureEx(x, y, anim, 0, 0);
}

/*
 * Scene picture anim at (x, y) with colour variants A and B (0 = random),
 * 153 x 121 or 297 wide for the two-panel pictures; kept above line 200.
 */
DrawPictureEx(x, y, anim, variantA, variantB)
int x, y, anim, variantA, variantB;
{
	int width;
	int height;
	Rect frame;
	int twoPanels;
	int result;

	twoPanels = 0;
	result = 1;
	switch (anim) {
	case ANIM_ALLEY:
	case ANIM_FORT:
	case ANIM_DECK:
		twoPanels = 1;
		break;
	case ANIM_TOWN2:
		variantA = 1;
		break;
	case ANIM_TOWN2_B:
		anim = ANIM_TOWN2;
		variantA = 2;
		break;
	}
	if (twoPanels) {
		width = 297;
		x = x < 31 ? x : 31;
	} else
		width = 153;
	height = 121;
	frame.left = x;
	frame.top = y;
	frame.right = x + width;
	frame.bottom = y + height;
	if (frame.bottom > 199) {
		frame.top -= frame.bottom - 198;
		frame.bottom = 199;
	}
	LoadAnimPicture(anim, twoPanels, variantA, variantB, &frame);
	return 1;
}

/* CopyBitsLow for a non-empty rectangle. */
CopyBits(src, srcH, srcV, dst, dstH, dstV, width, height)
BitMap *src;
int srcH, srcV;
BitMap *dst;
int dstH, dstV, width, height;
{
	if (width && height)
		CopyBitsLow(src, srcH, srcV, dst, dstH, dstV, width, height);
}

/* Stops the animation groups that overlap *r (a window drawn over them). */
StopAnimsInRect(r)
register Rect *r;
{
	Rect box;
	register int i;
	register AnimGroup *group;

	for (i = 0, group = gAnimGroups; i < gAnimGroupCount; i++, group++) {
		if (group->running == 1) {
			box.left = group->x + gScenePosH;
			box.right = box.left + group->width;
			box.top = group->y + gScenePosV;
			box.bottom = box.top + group->height;
			if (r->left > box.left)
				box.left = r->left;
			if (r->right < box.right)
				box.right = r->right;
			if (r->top > box.top)
				box.top = r->top;
			if (r->bottom < box.bottom)
				box.bottom = r->bottom;
			if (box.left < box.right && box.top < box.bottom)
				group->running = 0;
		}
	}
}

/*
 * Sets the colours of 'PalC' resource id: variant A of the first table,
 * variant B of the second (0 = random). Remembers the variants used.
 */
LoadPalC(id, variantA, variantB)
int id, variantA, variantB;
{
	char **h;
	register int count;
	register int *pal;

	if (h = GetResource(RT_PALC, id)) {
		if (*h == 0)
			LoadResource(h);
		HLock(h);
		pal = (int *)*h;
		count = *pal;
		gLastVariantA = ApplyPalCVariant(pal, variantA);
		pal += count * (VARIANTS + 1) + 1;
		gLastVariantB = ApplyPalCVariant(pal, variantB);
		HUnlock(h);
	}
}

/*
 * A colour table: count, then per entry the colour register and five
 * variants. Sets variant (1-5, 0 = random) and returns it.
 */
ApplyPalCVariant(pal, variant)
register int *pal;
register int variant;
{
	register int count;

	if (variant == 0)
		variant = RANDOM(VARIANTS) + 1;
	count = *pal++;
	while (count--) {
		Setcolor(pal[0], pal[variant]);
		pal += VARIANTS + 1;
	}
	return (unsigned char)variant;
}

/* The colour variants of the last picture. */
GetLastPictureVariants(a, b)
char *a, *b;
{
	*a = gLastVariantA;
	*b = gLastVariantB;
}

/*
 * Unpacks one PackBits row of count bytes from *srcp (srcAvail bytes
 * left) to *dstp and advances both. Returns 1 when the data runs out.
 */
UnpackBitsRow(srcp, dstp, srcAvail, count)
char **srcp, **dstp;
int srcAvail, count;
{
	register char *src = *srcp;
	register char *dst = *dstp;
	register int n;
	register char b;
	register int avail = srcAvail;
	register int left = count;
	char err = 1;
	int noop = -128;

	while (left > 0) {
		if (--avail < 0)
			goto out;
		n = *src++;
		if (n >= 0) {
			n++;
			if ((avail -= n) < 0)
				goto out;
			if ((left -= n) < 0)
				goto out;
			do
				*dst++ = *src++;
			while (--n > 0);
		} else if (n != noop) {
			n = -n + 1;
			if (--avail < 0)
				goto out;
			if ((left -= n) < 0)
				goto out;
			b = *src++;
			do
				*dst++ = b;
			while (--n > 0);
		}
	}
	err = 0;
out:
	*srcp = src;
	*dstp = dst;
	return err;
}
