/*
 * mapview.c - the tiled map view (module 11, 0x19B72-0x1A277).
 *
 * The voyage map is drawn from 8x8 tiles: gScreenTiles holds 25 rows of
 * 40 tile characters, built from the terrain bitmap (GetTerrain) by
 * BuildMapView / DrawMapCell, and drawn by DrawScreenTiles.  Treasure maps
 * use the same code offscreen, with a random border and the missing
 * quadrants blanked out.
 */
#include <osbind.h>

typedef struct {
	int	left, top, right, bottom;
} Rect;

typedef struct {
	int	h, v;
} Point;

typedef struct {
	char	*baseAddr;
	int	rowBytes;
	Rect	bounds;
} BitMap;

typedef struct {
	BitMap	portBits;	/* +0 */
	Point	pnLoc;		/* +14 */
	int	fgColor;	/* +18 */
	int	bkColor;	/* +20 */
	int	mode;		/* +22 */
	Rect	portRect;	/* +24 */
} GrafPort;

#define MAP_ROWS		25
#define MAP_COLS		40

#define PIC_TREASURE_MAP	1002	/* picture id that uses the treasure palette */
#define CSTL_TREASURE_MAP_TITLES 140
#define ALL_PIECES		-1

#define COAST_EDGE_IF_WATER	8	/* tile-base bit set for sea and shoals */

/* border tiles of a treasure map */
#define TILE_CORNER_TL		0x80
#define TILE_CORNER_TR		0x81
#define TILE_CORNER_BL		0x82
#define TILE_CORNER_BR		0x83
#define TILE_EDGE_TOP		0x84	/* + 0..4 */
#define TILE_EDGE_BOTTOM	0x89
#define TILE_EDGE_LEFT		0x8E
#define TILE_EDGE_RIGHT		0x93

extern GrafPort *gThePort;
extern char gAnimsRunning;
extern BitMap **gSpriteOffscreen;
extern unsigned char gMapBlockGrid[];
extern unsigned char gMapBlocks[];
extern unsigned XbiosRandom();

extern char gScreenTiles[MAP_ROWS][MAP_COLS];	/* commons.s: the tile characters on screen */

/* the two 16-colour palettes of the map pictures */
static int gTileTableMap[16] = {
	0x000, 0x006, 0x050, 0x006, 0x700, 0x333, 0x430, 0x456,
	0x123, 0x047, 0x373, 0x006, 0x000, 0x320, 0x770, 0x777
};
static int gTileTableTreasure[16] = {
	0x000, 0x667, 0x764, 0x006, 0x700, 0x320, 0x642, 0x555,
	0x222, 0x047, 0x551, 0x667, 0x000, 0x320, 0x650, 0x777
};
static int *gTileTable = gTileTableMap;

/* first tile per terrain (town, shoals, land, sea); bit 3 = water */
static char gTerrainTileBase[4] = { 0x00, 0x0C, 0x04, 0x08 };

static char gCoastAbove[16];	/* water bit of the point above, per x & 15 */
static int gCoastLeft;		/* water bit of the point to the left */

/* Selects the palette for a picture: the treasure palette for id 1002. */
SelectTileTable(id)
int id;
{
	gTileTable = id == PIC_TREASURE_MAP ? gTileTableTreasure : gTileTableMap;
}

/*
 * Draws gScreenTiles (25 x 40).  pieces == -1: the normal map, straight on
 * the screen.  Otherwise a treasure map, drawn offscreen with a random
 * border; the quadrants whose bit 0..3 in pieces is clear are blanked and
 * labelled with string list 140 entry 3, then the picture is copied.
 */
DrawScreenTiles(pieces)
int pieces;
{
	Rect quadRect;
	GrafPort port;
	GrafPort *savedPort;
	char title[32];
	int len;
	int titleWidth;
	register int i, y = 0;
	register char (*tiles)[MAP_COLS] = gScreenTiles;
	register BitMap **h = 0;
	register char *screen;

	gAnimsRunning = 0;
	if (pieces != ALL_PIECES)
		h = gSpriteOffscreen;
	if (h) {
		HLock(h);
		savedPort = gThePort;
		OpenPort(&port);
		SetPortBits(*h);
		port.portRect = (*h)->bounds;
		gThePort->fgColor = 0;
		gThePort->bkColor = 15;
		gThePort->mode = 0;
	}
	HideCursor();
	EraseSprites();
	Setpalette(gTileTable);
	screen = gThePort->portBits.baseAddr;
	for (i = 0; i < MAP_ROWS; i++, y += 8, tiles++)
		DrawTileString(tiles, screen, 0, y, MAP_COLS, 0);
	if (h) {
		gThePort->fgColor = 15;
		DrawHorizontalBorderTiles(screen);
		DrawVerticalBorderTiles(screen);
		FormatIndString(title, CSTL_TREASURE_MAP_TITLES, 3);
		len = strlen(title);
		titleWidth = TextWidth(title, 0, len);
		for (i = 0; i < 4; i++) {
			if (!(pieces & 1 << i)) {
				DrawBorderQuadrant(i, screen);
				quadRect.left = i & 1 ? 176 : 0;
				quadRect.top = i & 2 ? 112 : 0;
				quadRect.right = quadRect.left + 143;
				quadRect.bottom = quadRect.top + 87;
				FillRectColor(&quadRect, 0);
				MoveTo((quadRect.right + quadRect.left - titleWidth) / 2,
				    (quadRect.bottom + quadRect.top + 8) / 2);
				DrawText(gThePort, title, len);
			}
		}
		gThePort = savedPort;
		ClosePort(&port);
		CopyScreen(screen, gThePort->portBits.baseAddr);
		HUnlock(h);
	}
	CopyScreenToOffscreen();
	ShowCursor();
}

/*
 * BuildMapView(x * 64, y * 32): fills gScreenTiles (40 x 25 tile chars)
 * from a 10 x 13 point window of the terrain, 4 x 2 tiles per point.
 */
BuildMapView(x64, y32)
unsigned x64, y32;
{
	int px, py;
	register int row, i;
	register int x, y;

	px = x64 >> 6;
	py = y32 >> 5;
	x = px;
	y = py == 0 ? 0 : py - 1;
	for (i = 0; i < 10; i++) {
		gCoastAbove[x & 15] = gTerrainTileBase[GetTerrain(x, y)]
		    & COAST_EDGE_IF_WATER ^ COAST_EDGE_IF_WATER;
		x++;
	}
	y = py;
	for (row = 0; row < 13; row++) {
		x = px;
		gCoastLeft = gTerrainTileBase[GetTerrain(x - 1, y)]
		    & COAST_EDGE_IF_WATER ^ COAST_EDGE_IF_WATER;
		for (i = 0; i < 10; i++) {
			DrawMapCell(row << 1, i << 2, x, y);
			x++;
		}
		y++;
	}
}

/*
 * One terrain point -> 4 x 2 tile chars at (row, col): 'P' | base + rand() % 4,
 * seeded from the position so the map always looks the same; coast tiles
 * (^ 0x30 in the top row, | 0x31 in the left column) where water meets land.
 */
DrawMapCell(row, col, x, y)
int row, col, x, y;
{
	int tile;
	int edge;
	register long r, c;
	register char *p;

	tile = gTerrainTileBase[GetTerrain(x, y)] | 0x50;
	edge = tile & COAST_EDGE_IF_WATER;
	if (edge == gCoastAbove[x & 15])
		tile ^= 0x30;
	gCoastAbove[x & 15] = edge ^ COAST_EDGE_IF_WATER;
	srand((y * 2 + 1) * 0x4200 + (x * 2 + 1) * 0x3001);
	for (r = 0; r < 2; r++) {
		p = &gScreenTiles[row + r][col];
		for (c = 3; c >= 0; c--)
			p[c] = tile + rand() % 4;
		if (edge == gCoastLeft)
			*p = tile | (tile & 0x10) != 0 | 0x30;
		tile = tile & 15 | 0x50;
	}
	gCoastLeft = edge ^ COAST_EDGE_IF_WATER;
}

/*
 * GetTerrain(x 0..159, y 0..199): 0 town, 1 shoals, 2 land, 3 sea.
 * Each map block holds 4 x 8 points, 2 bits per point.
 */
int
GetTerrain(x, y)
unsigned x, y;
{
	unsigned char blk, bits;

	blk = gMapBlockGrid[(y >> 3) * 40 + (x >> 2)];
	bits = gMapBlocks[blk * 8 + (y & 7)];
	bits >>= 6 - (x & 3) * 2;
	return bits & 3;
}

/* Random border tiles along the top and bottom rows of a treasure map. */
DrawHorizontalBorderTiles(screen)
char *screen;
{
	char topRow[MAP_COLS];
	char bottomRow[MAP_COLS];
	register int i;

	topRow[0] = TILE_CORNER_TL;
	topRow[39] = TILE_CORNER_TR;
	bottomRow[0] = TILE_CORNER_BL;
	bottomRow[39] = TILE_CORNER_BR;
	for (i = 1; i < 39; i++) {
		topRow[i] = rand() % 5 + TILE_EDGE_TOP;
		bottomRow[i] = rand() % 5 + TILE_EDGE_BOTTOM;
	}
	DrawTileString(topRow, screen, 0, 0, MAP_COLS, 1);
	DrawTileString(bottomRow, screen, 0, 192, MAP_COLS, 1);
}

/* Random border tiles down the left and right edges of a treasure map. */
DrawVerticalBorderTiles(screen)
register char *screen;
{
	char tile[2];
	register int row, y;
	register char *tp = tile;

	for (row = 1, y = 8; row < 24; row++, y += 8) {
		tile[0] = rand() % 5 + TILE_EDGE_LEFT;
		DrawTileString(tp, screen, 0, y, 1, 1);
		tile[0] = rand() % 5 + TILE_EDGE_RIGHT;
		DrawTileString(tp, screen, 312, y, 1, 1);
	}
}

/*
 * The inner border of one quadrant of a treasure map (bit 0: right half,
 * bit 1: bottom half), drawn where a missing piece meets the map.
 */
DrawBorderQuadrant(quadrant, screen)
register int quadrant;
register char *screen;
{
	char rowTiles[18];
	char oneTile[2];
	int rowX, rowY;
	char sideTile;
	register int i, x, y;
	register char rowTile;

	if (quadrant & 1) {
		sideTile = TILE_EDGE_RIGHT;
		rowX = 176;
		x = 168;
	} else {
		sideTile = TILE_EDGE_LEFT;
		rowX = 0;
		x = 144;
	}
	if (quadrant & 2) {
		rowTile = TILE_EDGE_BOTTOM;
		rowY = 104;
		y = 112;
	} else {
		rowTile = TILE_EDGE_TOP;
		rowY = 88;
		y = 0;
	}
	for (i = 0; i < 18; i++)
		rowTiles[i] = rowTile + XbiosRandom() % 5;
	DrawTileString(rowTiles, screen, rowX, rowY, 18, 1);
	for (i = 0; i < 11; i++, y += 8) {
		oneTile[0] = sideTile + XbiosRandom() % 5;
		DrawTileString(oneTile, screen, x, y, 1, 1);
	}
}
