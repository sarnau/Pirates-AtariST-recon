/*
 * sprite.c - the sprite library (module 20, 0x20044-0x20C85).
 *
 * Sixteen sprites drawn with masks into a 320 x 200 offscreen copy of the
 * screen; each frame the saved backgrounds are restored, the sprites drawn
 * from the last to the first, and the changed rectangles copied to the
 * screen. Slots 8-15 follow the engines' gSpriteX/Y/Frame/Attr tables; a
 * slot's attachment (flag, splash, wake) is the sprite 8 slots before it.
 */

#define RT_MSPR		0x4D537072L	/* 'MSpr' */

#define NSPRITES	16
#define MSPR_WIND	1100	/* the wind indicator arrow */

/* gSpriteAttr bits */
#define ATTR_XOR	0x01
#define ATTR_FRAME	0x08
#define ATTR_ATTACH	0x30	/* kind of attachment: 0x10 / 0x20 / 0x30 */
#define ATTR_TINT1	0x40
#define ATTR_TINT2	0x80

#define ATTACH_WAKE	16
#define ATTACH_SPLASH	32
#define ATTACH_FLAG	48

#define MIN(a, b)	((a) < (b) ? (a) : (b))

typedef struct {
	int left, top, right, bottom;
} Rect;

typedef struct {
	int h, v;
} Point;

typedef struct {
	char *baseAddr;		/* +0 */
	int rowBytes;		/* +4 */
	Rect bounds;		/* +6 */
} BitMap;			/* 14 bytes; an 'MSpr' resource starts with one */

typedef struct {
	BitMap portBits;	/* +0 */
	int penH, penV;		/* +14 */
	int fgColor;		/* +18 */
	int bkColor;		/* +20 */
	int mode;		/* +22 */
	Rect portRect;		/* +24 */
} GrafPort;

typedef struct {
	unsigned loaded:1;	/* image loaded from its 'MSpr' */
	unsigned visible:1;
	unsigned drawn:1;	/* drawn into the offscreen bitmap */
	unsigned changed:1;	/* its rectangle must go to the screen */
	unsigned xorMode:1;
	unsigned frame:1;	/* draw a frame around it */
	BitMap image;		/* +2 */
	BitMap mask;		/* +16 */
	BitMap save;		/* +30 the background under it */
	BitMap **res;		/* +44 */
	Rect dest;		/* +48 clipped */
	Rect dirty;		/* +56 area to copy to the screen */
	Point hotspot;		/* +64 */
	Rect drawRect;		/* +68 unclipped */
	char tint;		/* +76 RecolorRect colour + 1, 0 = none */
	char tintTo;		/* +77 */
} Sprite;			/* 78 bytes */

/* commons owned by the sprite library */
/* defined in commons.s (the uninitialised globals) */
extern Sprite gSprites[NSPRITES];
extern BitMap **gSpriteOffscreen;
extern int gSpriteLoadedFrame[8];

extern GrafPort *gThePort;
extern unsigned char gSpriteFrame[8];
extern unsigned char gSpriteAttr[8];
extern int gSpriteX[8], gSpriteY[8];
extern int gSpriteFullCopy;
extern unsigned char gSteerDir;
extern unsigned char gMouseHeading;
extern char gFirePressed;

extern char **GetResource(), **NewHandle();
extern char *NewPtr();

BitMap **NewBitmap();

static Rect gSpriteClip = { 0, 0, 319, 199 };
static int gSpritesAllocated = 0;
static int gSceneMode = 3;

/* where a flag flies on the ship, per heading (16 directions) */
static Point gAttachOffsets[16] = {
	0, -22, 11, -22, 18, -18, 22, -11, 22, 0, 22, 11, 18, 18, 11, 22,
	0, 22, -11, 22, -18, 18, -22, 11, -26, 0, -22, -11, -18, -18, -11, -22
};

/* the wind indicator around the sea battle panel, per wind direction */
static Point gWindIndicatorPos[16] = {
	154, 137, 77, 137, 1, 137, 1, 102, 1, 68, 1, 34, 1, 1, 77, 1,
	154, 1, 230, 1, 308, 1, 308, 34, 308, 68, 308, 102, 308, 137, 230, 137
};

/* CopyBits of the smaller of the two rectangles. */
CopyBitsClipped(src, dst, srcRect, dstRect, mode, maskRgn)
BitMap *src, *dst;
register Rect *srcRect, *dstRect;
int mode;
long maskRgn;
{
	register int width, height, dstWidth, dstHeight;

	width = srcRect->right - srcRect->left;
	height = srcRect->bottom - srcRect->top;
	dstWidth = dstRect->right - dstRect->left;
	dstHeight = dstRect->bottom - dstRect->top;
	width = MIN(width, dstWidth);
	height = MIN(height, dstHeight);
	if (width && height)
		CopyBits(src, srcRect->left, srcRect->top, dst,
		    dstRect->left, dstRect->top, width, height);
}

/* Draws image through mask into dst at where, clipped to gSpriteClip. */
DrawSpriteMasked(image, mask, dst, where, xorMode)
BitMap *image, *mask, *dst;
register Point *where;
int xorMode;
{
	int width;
	int height;
	register Rect *bounds;

	bounds = &image->bounds;
	width = bounds->right - bounds->left;
	height = bounds->bottom - bounds->top;
	DrawMaskedBitmap(dst->baseAddr, where->h, where->v, image->baseAddr,
	    width, height, mask->baseAddr, &gSpriteClip, xorMode);
}

/*
 * Allocates the offscreen bitmap and the background buffers once
 * (72 bytes for the small sprites 0-7, 512 for 8-15), then copies the
 * screen into the offscreen bitmap.
 */
InitSprites()
{
	register int i;
	register Sprite *spr;

	if (!gSpritesAllocated) {
		gSpritesAllocated = 1;
		gSpriteOffscreen = NewBitmap(320, 200);
		HLock(gSpriteOffscreen);
		for (i = 0, spr = gSprites; i < 8; i++, spr++)
			spr->save.baseAddr = NewPtr(72L);
		for (; i < NSPRITES; i++, spr++)
			spr->save.baseAddr = NewPtr(512L);
	}
	CopyScreenToOffscreen();
}

/* Copies the screen into the offscreen bitmap. */
CopyScreenToOffscreen()
{
	if (gSpriteOffscreen)
		CopyScreen(gThePort->portBits.baseAddr, (*gSpriteOffscreen)->baseAddr);
}

/* Left over from the Mac sprite library. */
SpriteShutdownNop()
{
}

/* Restores the backgrounds of all drawn sprites in the offscreen bitmap. */
EraseSprites()
{
	register int i;
	register Sprite *spr;

	if (gSpriteOffscreen) {
		for (i = 0, spr = gSprites; i < NSPRITES; i++, spr++) {
			if (spr->loaded && spr->drawn) {
				CopyBitsClipped(&spr->save, *gSpriteOffscreen,
				    &spr->save.bounds, &spr->dest, 1, 0L);
				spr->drawn = 0;
				spr->changed = 1;
			}
		}
	}
}

/*
 * Loads 'MSpr' id into spr unless it already has an image: image and mask
 * bitmaps, the hotspot from the resource's bounds.
 */
SpriteSetImage(spr, id)
register Sprite *spr;
int id;
{
	long size;

	if (!spr->loaded) {
		if (spr->res = (BitMap **)GetResource(RT_MSPR, id)) {
			HLock(spr->res);
			spr->image.baseAddr = (char *)(*spr->res + 1);
			spr->image.rowBytes = (*spr->res)->rowBytes;
			spr->image.bounds = (*spr->res)->bounds;
			spr->hotspot.h = spr->image.bounds.left;
			spr->hotspot.v = spr->image.bounds.top;
			spr->image.bounds.left = 0;
			spr->image.bounds.top = 0;
			size = (spr->image.bounds.bottom - spr->image.bounds.top)
			    * spr->image.rowBytes;
			spr->mask.baseAddr = spr->image.baseAddr + size;
			spr->mask.bounds = spr->image.bounds;
			spr->mask.rowBytes = spr->image.rowBytes;
			spr->save.rowBytes = spr->image.rowBytes;
			spr->save.bounds = spr->image.bounds;
			spr->loaded = spr->visible = 1;
		}
	}
}

/* Frees the slot of a loaded sprite that is not drawn. */
SpriteRelease(spr)
register Sprite *spr;
{
	if (spr->loaded && !spr->drawn)
		spr->loaded = spr->visible = spr->changed = 0;
}

/*
 * Moves spr to (h, v) (its hotspot there), clips it to gSpriteClip and
 * adds the new rectangle to the area to be copied to the screen.
 */
SpriteSetPosition(spr, h, v)
register Sprite *spr;
register int h, v;
{
	int width;
	int height;

	width = spr->image.bounds.right - spr->image.bounds.left;
	height = spr->image.bounds.bottom - spr->image.bounds.top;
	h += spr->hotspot.h;
	v += spr->hotspot.v;
	spr->dest.left = h;
	spr->dest.right = h + width;
	spr->dest.top = v;
	spr->dest.bottom = v + height;
	spr->drawRect = spr->dest;
	if (spr->dest.top < gSpriteClip.top)
		spr->dest.top = gSpriteClip.top;
	else if (spr->dest.top > gSpriteClip.bottom)
		spr->dest.top = gSpriteClip.bottom;
	if (spr->dest.bottom < gSpriteClip.top)
		spr->dest.bottom = gSpriteClip.top;
	else if (spr->dest.bottom > gSpriteClip.bottom)
		spr->dest.bottom = gSpriteClip.bottom;
	if (spr->dest.left < gSpriteClip.left)
		spr->dest.left = gSpriteClip.left;
	else if (spr->dest.left > gSpriteClip.right)
		spr->dest.left = gSpriteClip.right;
	if (spr->dest.right < gSpriteClip.left)
		spr->dest.right = gSpriteClip.left;
	else if (spr->dest.right > gSpriteClip.right)
		spr->dest.right = gSpriteClip.right;
	if (spr->dirty.bottom > gSpriteClip.bottom)
		spr->dirty.bottom = gSpriteClip.bottom;
	if (spr->dirty.left < gSpriteClip.left)
		spr->dirty.left = gSpriteClip.left;
	UnionRect(&spr->dest, &spr->dirty, &spr->dirty);
}

/*
 * Saves the backgrounds, draws the visible sprites (tint, frame) into the
 * offscreen bitmap and copies the changed rectangles (or with
 * gSpriteFullCopy the whole clip area) to the screen.
 */
DrawSprites()
{
	int savedRight;
	GrafPort port;
	GrafPort *savedPort;
	register int i;
	register Sprite *spr;

	if (gSpriteOffscreen) {
		for (i = 0, spr = gSprites; i < NSPRITES; i++, spr++)
			if (spr->loaded && !spr->drawn && spr->visible)
				CopyBitsClipped(*gSpriteOffscreen, &spr->save,
				    &spr->dest, &spr->save.bounds, 1, 0L);
		savedPort = gThePort;
		OpenPort(&port);
		SetPortBits(*gSpriteOffscreen);
		port.portRect = (*gSpriteOffscreen)->bounds;
		for (i = NSPRITES - 1, spr = &gSprites[i]; i >= 0; i--, spr--) {
			if (spr->loaded && !spr->drawn && spr->visible) {
				DrawSpriteMasked(&spr->image, &spr->mask, *gSpriteOffscreen,
				    &spr->drawRect, spr->xorMode);
				if (spr->tint)
					RecolorRect(&spr->dest, spr->tint - 1, spr->tintTo);
				if (spr->frame) {
					savedRight = spr->dest.right;
					spr->dest.right = spr->drawRect.left + 23;
					if (spr->dest.right > 319)
						spr->dest.right = 319;
					spr->dest.bottom--;
					gThePort->fgColor = 15;
					FrameRect(&spr->dest);
					gThePort->fgColor = 0;
					spr->dest.right = savedRight;
					spr->dest.bottom++;
				}
				spr->drawn = spr->changed = 1;
			}
		}
		gThePort = savedPort;
		ClosePort(&port);
		if (gSpriteFullCopy)
			CopyBitsClipped(*gSpriteOffscreen, gThePort, &gSpriteClip,
			    &gSpriteClip, 1, 0L);
		for (i = NSPRITES - 1, spr = &gSprites[i]; i >= 0; i--, spr--) {
			if (spr->loaded && (spr->visible || spr->changed)) {
				if (!gSpriteFullCopy)
					CopyBitsClipped(*gSpriteOffscreen, gThePort,
					    &spr->dirty, &spr->dirty, 1, 0L);
				spr->dirty = spr->dest;
				spr->changed = 0;
			}
		}
	}
}

/* 0 land / map, 1 sword fight, 2 and 3 sea and town scenes */
SetSceneMode(mode)
int mode;
{
	gSceneMode = mode;
}

GetSceneMode()
{
	return gSceneMode;
}

/*
 * One frame of the engine-driven sprites 8-15: loads the frames the
 * engines picked, sets xor / frame / tint from gSpriteAttr, positions them
 * and their attachments, then draws the sparkles and all sprites.
 */
AnimateSprites()
{
	int frame;
	register long i;
	register char attr;
	register Sprite *spr;

	EraseSprites();
	for (i = 0, spr = &gSprites[8]; i < 8; i++, spr++) {
		frame = gSpriteFrame[i];
		if (gSpriteLoadedFrame[i] != frame) {
			SpriteRelease(spr);
			SpriteSetImage(spr, frame);
			gSpriteLoadedFrame[i] = frame;
		}
		if (!spr->loaded)
			continue;
		attr = gSpriteAttr[i];
		if (attr & ATTR_XOR)
			spr->xorMode = 1;
		else
			spr->xorMode = 0;
		if (attr & ATTR_FRAME)
			spr->frame = 1;
		else
			spr->frame = 0;
		switch (gSceneMode) {
		case 1:
			if (attr & ATTR_TINT1) {
				spr->tint = 7;
				spr->tintTo = 4;
			} else if (attr & ATTR_TINT2) {
				spr->tint = 11;
				spr->tintTo = 4;
			} else
				spr->tint = 0;
			break;
		case 0:
			if (attr & ATTR_TINT1) {
				spr->tint = 4;
				spr->tintTo = 0;
			} else if (attr & ATTR_TINT2) {
				spr->tint = 1;
				spr->tintTo = 13;
			}
			break;
		default:
			if (attr & ATTR_TINT1) {
				spr->tint = 4;
				spr->tintTo = 0;
			} else
				spr->tint = 0;
			break;
		}
		if (!gSpriteX[i] || !gSpriteY[i])
			spr->visible = 0;
		else {
			spr->visible = 1;
			SpriteSetPosition(spr, gSpriteX[i] - 24, gSpriteY[i] - 50);
		}
		if (gSceneMode || i == 1)
			SpriteUpdateAttachment(spr, gSpriteAttr[i] & ATTR_ATTACH);
		gSpriteAttr[i] = 0;
	}
	DrawSeaSparkles();
	DrawSprites();
}

/* Empties the engine sprite tables (frame 255 = none). */
ResetSprites()
{
	register int i;

	InitSprites();
	for (i = 0; i < 8; i++) {
		gSpriteX[i] = gSpriteY[i] = gSpriteAttr[i] = 0;
		gSpriteFrame[i] = gSpriteLoadedFrame[i] = 255;
	}
}

/* Restores the backgrounds and frees all slots. */
ShutdownSprites()
{
	register long i;
	register Sprite *spr;

	EraseSprites();
	for (i = 0, spr = gSprites; i < NSPRITES; i++, spr++)
		SpriteRelease(spr);
	SpriteShutdownNop();
}

SetSpriteClipRect(left, top, right, bottom)
int left, top, right, bottom;
{
	gSpriteClip.left = left;
	gSpriteClip.top = top;
	gSpriteClip.right = right;
	gSpriteClip.bottom = bottom;
}

/*
 * Places the attachment of spr (the sprite 8 slots before it): a wake or
 * splash steered by gSteerDir, or the flag at the mast for the heading.
 */
SpriteUpdateAttachment(spr, kind)
register Sprite *spr;
int kind;
{
	int n;
	register Sprite *attached;
	register int x, y;
	register BitMap **res;

	attached = spr - 8;
	if (!kind || !gSteerDir && kind != ATTACH_FLAG) {
		attached->visible = 0;
		return;
	}
	if (kind == ATTACH_SPLASH)
		n = gSteerDir + 512;
	else if (kind == ATTACH_WAKE)
		n = gSteerDir + 256;
	else
		n = 256;
	SpriteRelease(attached);
	SpriteSetImage(attached, n);
	/* centre the attachment on the sprite */
	res = spr->res;
	x = ((*res)->bounds.right >> 1) + spr->dest.left;
	y = ((*res)->bounds.bottom >> 1) + spr->dest.top;
	res = attached->res;
	x -= (*res)->bounds.right >> 1;
	y -= (*res)->bounds.bottom >> 1;
	if (kind == ATTACH_WAKE) {
		if (gSteerDir & 1)
			x -= 16;
		if (gSteerDir & 2)
			x += 16;
		if (gSteerDir & 4)
			y -= 16;
		if (gSteerDir & 8)
			y += 16;
	} else if (kind == ATTACH_SPLASH) {
		x -= 6;
		y += 20;
		if (gSteerDir & 1)
			x -= 20;
		if (gSteerDir & 2)
			x += 26;
		if (gSteerDir & 4)
			y -= 44;
		if (gSteerDir & 8)
			y += 16;
	} else {
		n = (gMouseHeading & 0xFF) >> 4;
		x += gAttachOffsets[n].h;
		y += gAttachOffsets[n].v;
		x &= ~1;
		y |= 1;
	}
	attached->visible = 1;
	attached->xorMode = kind == ATTACH_SPLASH && gSteerDir & 1 && gFirePressed;
	SpriteSetPosition(attached, x, y);
}

/* The wind arrow (sprite 7) at the position for direction dir. */
DrawWindIndicator(dir)
int dir;
{
	register Sprite *spr;
	register Point *pos;

	spr = &gSprites[7];
	pos = &gWindIndicatorPos[dir];
	EraseSprites();
	SpriteRelease(spr);
	SpriteSetImage(spr, MSPR_WIND);
	SpriteSetPosition(spr, pos->h, pos->v);
	spr->visible = 1;
	DrawSprites();
}

/* Points a bitmap handle's baseAddr at the pixels after its header. */
FixupMSprBaseAddr(h)
BitMap **h;
{
	(*h)->baseAddr = (char *)(*h + 1);
}

/* A width x height 4-plane bitmap in a new handle. */
BitMap **
NewBitmap(width, height)
int width, height;
{
	BitMap *bm;
	BitMap **h;
	int rowBytes;

	rowBytes = (width + 15 & ~15) >> 1;
	if (h = (BitMap **)NewHandle((long)(rowBytes * height) + 14)) {
		bm = *h;
		bm->rowBytes = rowBytes;
		bm->bounds.left = 0;
		bm->bounds.top = 0;
		bm->bounds.bottom = height;
		bm->bounds.right = width;
		bm->baseAddr = (char *)(bm + 1);
	}
	return h;
}

DisposeBitmap(h)
BitMap **h;
{
	DisposeHandle(h);
}
