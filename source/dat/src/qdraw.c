/*
 * qdraw.c - the QuickDraw-like port and rectangle calls (module 32,
 * 0x27E36-0x2825F).
 *
 * Every call takes local coordinates; the one origin gOriginH/gOriginV (set by
 * SetOrigin) is subtracted before the assembly primitives draw on gThePort.
 */
#include <osbind.h>
#include "qdraw.h"

#define TEXT_COLOR	9	/* default foreground */
#define BACK_COLOR	6	/* default background */
#define CON_DEV		2	/* BIOS console device */
#define BELL		7

extern GrafPort *gThePort;	/* system.c */
extern BitMap gScreenBits;	/* the physical screen (a common) */
extern int gOriginH, gOriginV;

extern FillRectLow(), InvertRectLow(), ReplaceColorInRect(), DrawLineLow();

/* Initialises port on the whole screen and makes it the current port. */
OpenPort(port)
GrafPort *port;
{
	port->portBits = gScreenBits;
	port->portRect = gScreenBits.bounds;
	gThePort = port;
	gThePort->fgColor = TEXT_COLOR;
	gThePort->bkColor = BACK_COLOR;
}

/* Nothing to release. */
ClosePort()
{
}

/* Retargets the current port to the bitmap bm. */
SetPortBits(bm)
BitMap *bm;
{
	gThePort->portBits = *bm;
}

/* Fills r with colour, keeping the port's foreground colour. */
FillRectColor(r, colour)
register Rect *r;
int colour;
{
	int oldColor;
	register int h, v;

	oldColor = gThePort->fgColor;
	h = gOriginH;
	v = gOriginV;
	gThePort->fgColor = colour;
	FillRectLow(gThePort, r->left - h, r->top - v, r->right - h, r->bottom - v);
	gThePort->fgColor = oldColor;
}

/*
 * Outlines r in the foreground colour, keeping the pen.  Unlike the Mac,
 * the right and bottom edges are part of the frame.
 */
FrameRect(r)
register Rect *r;
{
	Point pen;

	pen = gThePort->pnLoc;
	MoveTo(r->left, r->top);
	LineTo(r->right, r->top);
	LineTo(r->right, r->bottom);
	LineTo(r->left, r->bottom);
	LineTo(r->left, r->top);
	gThePort->pnLoc = pen;
}

/* XOR-inverts r. */
InvertRect(r)
register Rect *r;
{
	register int h, v;

	h = gOriginH;
	v = gOriginV;
	InvertRectLow(gThePort, r->left - h, r->top - v, r->right - h, r->bottom - v);
}

/* Inside r, pixels of colour from become colour to. */
RecolorRect(r, from, to)
register Rect *r;
int from, to;
{
	register int h, v;

	h = gOriginH;
	v = gOriginV;
	ReplaceColorInRect(gThePort, r->left - h, r->top - v, r->right - h, r->bottom - v,
	    from, to);
}

/* Shrinks r by dh at the left and right and by dv at the top and bottom. */
InsetRect(r, dh, dv)
register Rect *r;
int dh, dv;
{
	r->left += dh;
	r->top += dv;
	r->right -= dh;
	r->bottom -= dv;
}

/* dst = the bounding rectangle of a and b. */
UnionRect(a, b, dst)
register Rect *a, *b, *dst;
{
	dst->top = a->top < b->top ? a->top : b->top;
	dst->left = a->left < b->left ? a->left : b->left;
	dst->right = a->right > b->right ? a->right : b->right;
	dst->bottom = a->bottom > b->bottom ? a->bottom : b->bottom;
}

/* 1 if pt lies in r, all four edges included. */
PtInRect(pt, r)
Point pt;
register Rect *r;
{
	if (pt.h >= r->left && pt.h <= r->right && pt.v >= r->top && pt.v <= r->bottom)
		return 1;
	return 0;
}

/* Makes (h, v) the local coordinates of the screen's top-left corner. */
SetOrigin(h, v)
int h, v;
{
	gOriginH = h;
	gOriginV = v;
}

/* Local to screen coordinates. */
LocalToGlobal(pt)
Point *pt;
{
	pt->h += gOriginH;
	pt->v += gOriginV;
}

/* Screen to local coordinates. */
GlobalToLocal(pt)
Point *pt;
{
	pt->h -= gOriginH;
	pt->v -= gOriginV;
}

SetPt(pt, h, v)
Point *pt;
int h, v;
{
	pt->h = h;
	pt->v = v;
}

/* *dst -= src */
SubPt(src, dst)
Point src;
Point *dst;
{
	dst->h -= src.h;
	dst->v -= src.v;
}

/* Moves the pen to (h, v). */
MoveTo(h, v)
int h, v;
{
	gThePort->pnLoc.h = h - gOriginH;
	gThePort->pnLoc.v = v - gOriginV;
}

/* Draws a line from the pen to (h, v); the pen moves there. */
LineTo(h, v)
int h, v;
{
	DrawLineLow(gThePort, h - gOriginH, v - gOriginV);
}

/* Draws a line from the pen by (dh, dv). */
Line(dh, dv)
int dh, dv;
{
	DrawLineLow(gThePort, gThePort->pnLoc.h + dh - gOriginH, gThePort->pnLoc.v + dv - gOriginV);
}

/* Rings the console bell. */
SysBeep()
{
	Bconout(CON_DEV, BELL);
}
