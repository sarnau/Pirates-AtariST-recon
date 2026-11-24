/*
 * qdraw.h - the QuickDraw-like graphics types of the toolbox port, and the
 * Memory Manager's Ptr / Handle.
 *
 * Unlike the Macintosh, Point is {h, v} and Rect is {left, top, right,
 * bottom}: x always comes first.  The screen is 320 x 200 in 16 colours,
 * 4 interleaved bit planes.
 */
#ifndef QDRAW_H
#define QDRAW_H

typedef char *Ptr;
typedef char **Handle;

/* the flags in the high byte of a master pointer (*h) */
#define MP_LOCKED	0x80	/* HLock */
#define MP_PURGEABLE	0x40	/* HPurge */
#define MP_RESOURCE	0x20	/* HSetRBit */

typedef struct {
	int	h;		/* +0: x */
	int	v;		/* +2: y */
} Point;			/* 4 bytes */

typedef struct {
	int	left;		/* +0 */
	int	top;		/* +2 */
	int	right;		/* +4 */
	int	bottom;		/* +6 */
} Rect;				/* 8 bytes */

typedef struct {
	Ptr	baseAddr;	/* +0: 4 interleaved bit planes */
	int	rowBytes;	/* +4: ((width + 15) & ~15) / 2 */
	Rect	bounds;		/* +6 */
} BitMap;			/* 14 bytes; also the header of an 'MSpr' resource */

typedef struct {
	BitMap	portBits;	/* +0: the bitmap drawn into */
	Point	pnLoc;		/* +14: the pen, relative to the origin (SetOrigin) */
	int	fgColor;	/* +18: pen / text colour (COLOR_TEXT = normal text) */
	int	bkColor;	/* +20: background colour (fills, opaque text) */
	unsigned mode;		/* +22: MODE_... */
	Rect	portRect;	/* +24 */
} GrafPort;			/* 32 bytes, not the Mac layout */

/* GrafPort.mode bits */
#define MODE_NORMAL	0
#define MODE_OPAQUE	1	/* text drawn on bkColor */
#define MODE_XOR	2	/* lines XORed */

/* the mouse pointer: 16 x 20 pixels */
typedef struct {
	unsigned image[20][4];	/* +0: 20 rows of 4 bit-plane words */
	unsigned mask[20];	/* +160: per row, 1 = draw the image pixel */
	int	hotH;		/* +200: hotspot x, subtracted from the mouse x */
	int	hotV;		/* +202: hotspot y */
} Cursor;			/* 204 bytes */

/* colours of the standard palette */
#define COLOR_BLACK	0
#define COLOR_BLUE	1
#define COLOR_HILITE	4	/* the menu choice under the mouse */
#define COLOR_DIM	7	/* dimmed buttons and menu choices */
#define COLOR_TEXT	9	/* normal text */
#define COLOR_WHITE	15

extern GrafPort *gThePort;	/* the current port (system.c) */
extern BitMap gScreenBits;	/* the physical screen */
extern int gOriginH, gOriginV;	/* the current port's origin (SetOrigin) */

#endif
