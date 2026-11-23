/*
 * town.h - types and globals shared by town.c, cityinfo.c, monthly.c and
 * governor.c (modules 1-4). To be merged into a common header later.
 */

/* Macintosh-style QuickDraw types; this port stores x before y */
typedef struct {
	int h, v;
} Point;

typedef struct {
	int left, top, right, bottom;
} Rect;

typedef struct {
	char *baseAddr;		/* 4 interleaved bit planes */
	int rowBytes;		/* ((width + 15) & ~15) / 2 */
	Rect bounds;
} BitMap;

typedef struct {
	BitMap portBits;
	Point pnLoc;
	int fgColor;		/* pen / text colour (9 = normal text) */
	int bkColor;
	unsigned mode;
	Rect portRect;
} GrafPort;

typedef struct {
	int what;		/* 1 mouse down, 2 mouse up, 3 key down */
	long message;
	unsigned long when;
	Point where;
	int modifiers;
} EventRecord;

#define mouseDown	1
#define mouseUp		2
#define keyDown		3

#define everyEvent	0xFFFF

typedef char **Handle;

/* one town (28 bytes) */
typedef struct {
	unsigned char flags;		/* CITY_KNOWN, trade modifiers */
	unsigned char x, y;		/* map point */
	unsigned char nation;
	unsigned char forts;
	unsigned char soldiers10;	/* soldiers / 10 */
	unsigned char citizens100;	/* citizens / 100 */
	unsigned char gold1000;		/* treasury / 1000 */
	unsigned char prosperity;	/* >> 6: struggling .. wealthy */
	char attitude;
	unsigned char villainPresent;
	unsigned char daughter;
	char name[16];
} City;

#define CITY_CARGO2_CHEAP	0x01
#define CITY_GOODS_CHEAP	0x02
#define CITY_FOOD_CHEAP		0x04
#define CITY_CARGO2_DEAR	0x08
#define CITY_GOODS_DEAR		0x10
#define CITY_FOOD_DEAR		0x20
#define CITY_OVERLAND		0x40
#define CITY_KNOWN		0x80

#define MAX_CITIES	42

typedef struct {
	unsigned char treasureFleetRoute[16];
	unsigned char silverTrainRoute[16];
	int cityCount;			/* gTownCount + 2 */
	City cities[MAX_CITIES];
} CityResource;

extern GrafPort *gThePort;
extern BitMap gScreenBits;
extern BitMap **gSpriteOffscreen;
extern EventRecord gEvent;
extern CityResource gCityData;
extern int gTownCount;
extern int gNextFrameStyle;

extern Handle FormatCString();
extern char *FormatIndString();

#define NATION_SPAIN	0
#define NATION_ENGLAND	1
#define NATION_FRANCE	2
#define NATION_HOLLAND	3
#define NATION_PIRATES	4

/* an evil Spaniard (8 bytes) */
typedef struct {
	unsigned char nationPlus1;	/* nation + 1; 0 = free slot */
	unsigned char id;
	unsigned char unused2;
	unsigned char town;		/* bits 0-5 */
	unsigned char trail[4];		/* the previous towns, newest first */
} Villain;

/* the governor's mission (5 bytes) */
typedef struct {
	char type;			/* 0 none; negated when reached */
	char fromTown;			/* the governor's town */
	char targetTown;
	char nation;			/* the governor's nation */
	char pirate;			/* MISSION_PIRATE: the pirate's captain id */
} Mission;

/* the player's party (28 bytes) */
typedef struct {
	unsigned char x, y;		/* map point */
	unsigned crew;
	unsigned char cannon;
	unsigned char nation;		/* flag the party sails under */
	unsigned gold10;		/* gold / 10 */
	unsigned char foodTons;
	unsigned char goodsTons;
	unsigned char cargo2Tons;
	unsigned char unused0b;
	unsigned char foodFrac;
	unsigned char fleetPoints;
	unsigned char shipCount;
	unsigned char unused0f;
	char morale;
	unsigned char unused11, unused12;
	char ships[8];			/* damage << 4 | type; [0] is the flagship */
	unsigned char spareShip;
} Party;

extern Party gParty;

extern Villain gVillains[4];
extern Mission gMission;
extern char gNationMatrix[4][4];	/* relations; -1 = war */
extern char gReputation[5];
extern int gMonth;			/* months since the start of the era */
extern int gCurrentCityIndex;
extern unsigned char gDifficulty;

extern unsigned XbiosRandom();

/* a random number 0 .. n - 1 (0 when n is 0) */
#define RANDOM(n)	((n) ? XbiosRandom() % (n) : 0)

/* |x|; the test of an unsigned difference uses the borrow of the subtraction */
#define ABS(x)		((x) < 0 ? -(x) : (x))

/*
 * A ship class record is 7 bytes. A struct would be padded to 8, so the
 * records are byte arrays indexed with these offsets.
 */
#define SR_TYPE		0
#define SR_NATION	1
#define SR_CREW		2
#define SR_GUNS		3
#define SR_QUALITY	4
#define SR_GOLD		5
#define SR_CARGO	6
#define SHIP_RECORD	7

/* the era's 'Main' resource (512 bytes) */
typedef struct {
	char speed[8][16];
	unsigned char aiManoeuvre[4][3][3][3];
	unsigned char unusedEC[12];
	unsigned char diplomacyVolatility;	/* rnd % this < 28 moves a relation */
	unsigned char spanishEmbargo;
	unsigned char unusedFA[6];
	unsigned char nationShips[4][5][SHIP_RECORD];
	unsigned char treasureGalleon[SHIP_RECORD];
	unsigned char fortShip[SHIP_RECORD];
	unsigned char tileEffect[16];
	unsigned char coastStartPos[16][2];
	unsigned char unused1CA[54];
} MainTables;

extern MainTables gMainTables;
