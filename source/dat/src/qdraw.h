/*
 * qdraw.h - the QuickDraw-like types shared by the toolbox modules
 * (event.c, qdraw.c, textedit.c, strbtn.c, memory.c, savegame.c, filesel.c).
 *
 * Unlike the Macintosh, Point is {h, v} and Rect is {left, top, right, bottom}.
 */

typedef struct {
	int	h, v;
} Point;

typedef struct {
	int	left, top, right, bottom;
} Rect;

typedef struct {
	char	*baseAddr;
	int	rowBytes;
	Rect	bounds;
} BitMap;			/* 14 bytes */

typedef struct {
	BitMap	portBits;	/* +0 */
	Point	pnLoc;		/* +14: the pen, in screen coordinates */
	int	fgColor;	/* +18: 9 = normal text */
	int	bkColor;	/* +20 */
	int	mode;		/* +22: bit 0 opaque text, bit 1 XOR lines */
	Rect	portRect;	/* +24 */
} GrafPort;			/* 32 bytes */

typedef char *Ptr;
typedef char **Handle;
