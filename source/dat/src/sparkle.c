/*
 * sparkle.c - the glitter on the water and the water colour cycling
 * (module 21, 0x20C86-0x21253).
 *
 * Each sparkle sits on a random sea tile and counts its phase down from 19;
 * at a few phases it draws a small star, on the screen and in the sprite
 * offscreen bitmap, which the sprites restore from. At phase 20 it is placed
 * again.
 */
#include <osbind.h>

#define MAX_SPARKLES	12
#define PHASE_START	19
#define PHASE_PLACE	20		/* not placed: try again */

#define TILE_SEA_FIRST	88		/* open sea tiles */
#define TILE_SEA_LAST	93

#define MAP_ROWS_FULL	24		/* the full map view; 12 sparkles */

#define COLOR_BLUE	1
#define COLOR_WATER_A	5
#define COLOR_TEXT	9
#define COLOR_WATER_B	11
#define COLOR_WHITE	15

typedef struct {
	int left, top, right, bottom;	/* x first, unlike the Mac */
} Rect;

typedef struct {
	int h, v;
} Point;

typedef struct {
	char *baseAddr;
	int rowBytes;
	Rect bounds;
} BitMap;

typedef struct {
	BitMap portBits;
	Point pnLoc;
	int fgColor;
	int bkColor;
	unsigned mode;
	Rect portRect;
} GrafPort;

typedef struct {
	int h, v;			/* screen position */
	int phase;			/* counts down from 19 */
} Sparkle;

extern GrafPort *gThePort;
extern BitMap **gSpriteOffscreen;
extern char gScreenTiles[][40];

static char gSparklesOn = 0;
static int gWaterColorsA[6] = { 0x006, 0x035, 0x006, 0x333, 0x006, 0x333 };
static int gWaterColorsB[6] = { 0x035, 0x006, 0x333, 0x006, 0x035, 0x006 };
static int gWaterIndexA = 0;
static int gWaterIndexB = 0;
static int gWaterFrame = 0;

static Sparkle gSparkles[MAX_SPARKLES];
static int gSparkleRows;		/* rows of the map view */
static int gSparkleCount;

/*
 * Starts the glitter for a map view of the given number of tile rows: 12
 * sparkles on the full view, else 6, each at a random phase.
 */
InitSeaSparkles(rows)
int rows;
{
	register int i;
	register Sparkle *sp;

	gSparklesOn = 1;
	gSparkleRows = rows;
	gSparkleCount = rows == MAP_ROWS_FULL ? 12 : 6;
	for (i = 0, sp = gSparkles; i < gSparkleCount; i++, sp++) {
		PlaceSparkle(sp);
		if (sp->phase != PHASE_PLACE)
			sp->phase = (unsigned)XbiosRandom() % 20;
	}
}

/* Turns the glitter off. */
StopSeaSparkles()
{
	gSparklesOn = 0;
}

/*
 * Puts a sparkle on a random tile of the view; if that is not open sea it
 * stays unplaced (phase 20) and tries again next time.
 */
PlaceSparkle(sp)
register Sparkle *sp;
{
	register int tile;
	register int col;
	register int row;

	col = (unsigned)XbiosRandom() % 35 + 2;
	row = (unsigned)XbiosRandom() % 23 + 1;
	tile = gScreenTiles[row][col];
	if (row < gSparkleRows && tile >= TILE_SEA_FIRST && tile <= TILE_SEA_LAST) {
		sp->phase = PHASE_START;
		sp->h = col * 8 + 1;
		sp->v = row * 8 + 5;
	} else
		sp->phase = PHASE_PLACE;
}

/*
 * One step of the glitter: every sparkle counts its phase down and draws its
 * star of the moment, on the screen and in the sprite offscreen bitmap.
 */
DrawSeaSparkles()
{
	register int i;
	register Sparkle *sp;
	register BitMap *offscreen;
	BitMap saved;
	int savedFg;

	offscreen = *gSpriteOffscreen;
	if (gSparklesOn) {
		if (gSparkleRows == MAP_ROWS_FULL)
			CycleWaterColors();
		saved = gThePort->portBits;
		savedFg = gThePort->fgColor;
		for (i = 0, sp = gSparkles; i < gSparkleCount; i++, sp++) {
			switch (sp->phase) {
			case PHASE_PLACE:
				PlaceSparkle(sp);
				break;
			case 10:
				gThePort->fgColor = COLOR_TEXT;
				MoveTo(sp->h + 2, sp->v);
				Line(0, 0);
				gThePort->portBits = *offscreen;
				Line(0, 0);
				gThePort->portBits = saved;
				/* fall through */
			default:
				sp->phase--;
				break;
			case 8:
				gThePort->fgColor = COLOR_TEXT;
				MoveTo(sp->h + 1, sp->v);
				Line(2, 0);
				gThePort->portBits = *offscreen;
				Line(-2, 0);
				gThePort->portBits = saved;
				sp->phase--;
				break;
			case 6:
				gThePort->fgColor = COLOR_TEXT;
				MoveTo(sp->h, sp->v);
				Line(4, 0);
				gThePort->pnLoc.h -= 2;
				gThePort->fgColor = COLOR_BLUE;
				Line(0, 0);
				gThePort->pnLoc.v -= 1;
				gThePort->fgColor = COLOR_WHITE;
				Line(0, 0);
				gThePort->portBits = *offscreen;
				gThePort->fgColor = COLOR_TEXT;
				MoveTo(sp->h, sp->v);
				Line(4, 0);
				gThePort->pnLoc.h -= 2;
				gThePort->fgColor = COLOR_BLUE;
				Line(0, 0);
				gThePort->pnLoc.v -= 1;
				gThePort->fgColor = COLOR_WHITE;
				Line(0, 0);
				gThePort->portBits = saved;
				sp->phase--;
				break;
			case 3:
				gThePort->fgColor = COLOR_BLUE;
				MoveTo(sp->h + 2, sp->v - 1);
				Line(0, 0);
				gThePort->pnLoc.v += 1;
				gThePort->fgColor = COLOR_TEXT;
				Line(0, 0);
				gThePort->fgColor = COLOR_BLUE;
				gThePort->pnLoc.h -= 2;
				Line(0, 0);
				gThePort->pnLoc.h += 4;
				Line(0, 0);
				gThePort->portBits = *offscreen;
				gThePort->fgColor = COLOR_BLUE;
				MoveTo(sp->h + 2, sp->v - 1);
				Line(0, 0);
				gThePort->pnLoc.v += 1;
				gThePort->fgColor = COLOR_TEXT;
				Line(0, 0);
				gThePort->fgColor = COLOR_BLUE;
				gThePort->pnLoc.h -= 2;
				Line(0, 0);
				gThePort->pnLoc.h += 4;
				Line(0, 0);
				gThePort->portBits = saved;
				sp->phase--;
				break;
			case 1:
				MoveTo(sp->h + 1, sp->v);
				gThePort->fgColor = COLOR_BLUE;
				Line(0, 0);
				gThePort->pnLoc.h += 2;
				Line(0, 0);
				gThePort->portBits = *offscreen;
				Line(0, 0);
				gThePort->pnLoc.h -= 2;
				Line(0, 0);
				gThePort->portBits = saved;
				sp->phase--;
				break;
			case 0:
				gThePort->fgColor = COLOR_BLUE;
				MoveTo(sp->h + 2, sp->v);
				Line(0, 0);
				gThePort->portBits = *offscreen;
				Line(0, 0);
				gThePort->portBits = saved;
				sp->phase = PHASE_PLACE;
				break;
			}
		}
		gThePort->fgColor = savedFg;
	}
}

/*
 * Every other call: colour 5 steps through gWaterColorsA, colour 11 through
 * gWaterColorsB.
 */
CycleWaterColors()
{
	if (gWaterFrame++ >= 1) {
		gWaterFrame = 0;
		if (gWaterIndexA >= 6)
			gWaterIndexA = 0;
		Setcolor(COLOR_WATER_A, gWaterColorsA[gWaterIndexA++]);
		if (gWaterIndexB >= 6)
			gWaterIndexB = 0;
		Setcolor(COLOR_WATER_B, gWaterColorsB[gWaterIndexB++]);
	}
}
