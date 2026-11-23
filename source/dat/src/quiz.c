/*
 * quiz.c - new career set-up, the map data and the intro quiz (module 18,
 * 0x1F5A8-0x1F9D7).
 *
 * The intro quiz asks when the treasure fleet arrives: InitNewCareerRandomState
 * picks a schedule entry, CheckQuizAnswer compares the player's choice with
 * the answer derived from it and fills in the intro fight.
 */

#define RT_FONT		0x466F6E74L	/* 'Font' */
#define RT_DATA		0x44617461L	/* 'Data' */

#define FONT_MAP_TILES		16
#define DATA_FENCING_MOVES	1
#define DATA_MAP_BLOCKS		3
#define DATA_MAP_BLOCK_GRID	4

#define CITY_KNOWN	0x80
#define GF_LOADED_GAME	2

#define MELEE_INTRO	(-1)
#define NATION_UNKNOWN	5
#define OPP_ENEMY_CAPTAIN	3

#define MAP_GRID_WIDTH	40	/* blocks per row of gMapBlockGrid */

typedef char **Handle;

/* one town record of the 'City' resource (28 bytes) */
typedef struct {
	unsigned char flags;		/* CityFlags */
	unsigned char x;		/* map point x (0..159) */
	unsigned char y;		/* map point y (0..199) */
	unsigned char nation;
	unsigned char forts;
	unsigned char soldiers10;
	unsigned char citizens100;
	unsigned char gold1000;
	unsigned char prosperity;
	char attitude;			/* to the player */
	unsigned char villainPresent;
	unsigned char daughter;		/* low nibble random */
	char name[16];
} City;

/* the 'City' resource as loaded */
typedef struct {
	unsigned char treasureFleetRoute[16];
	unsigned char silverTrainRoute[16];
	int cityCount;			/* incl. the 2 Florida Channel waypoints */
	City cities[42];
} CityResource;

/* the 12-byte fight set-up handed to Melee */
typedef struct {
	int menP, moraleP;		/* player's men and strength factor */
	int menE, moraleE;		/* enemy's men and strength factor */
	unsigned char opponent;
	unsigned char nation;
	unsigned char skill;
	char mode;			/* MELEE_CREW, MELEE_DUEL, MELEE_INTRO */
} MeleeRecord;

/* the player's party (28 bytes) */
typedef struct {
	unsigned char x, y;
	unsigned crew;
	unsigned char cannon;
	unsigned char nation;
	unsigned gold10;
	unsigned char foodTons, goodsTons, cargo2Tons, unused0b;
	unsigned char foodFrac, fleetPoints, shipCount, unused0f;
	char morale;
	unsigned char unused11, unused12;
	unsigned char ships[8];
	unsigned char spareShip;
} Party;

extern XbiosRandom();

/*
 * VerifyLoaderVectors_B (diskchk.s, 0x1F538): renamed, because the object
 * format keeps 15 characters of a name and VerifyLoaderVectors_A would be the
 * same symbol.
 */
#define VerifyLoaderVectors_B	VerifyVectorsB
extern Handle GetResource();
extern long GetHandleSize();

extern char gReputation[4];
extern unsigned char gDifficulty;
extern unsigned char gQuizIndex;
extern unsigned char gEra;
extern unsigned char gSetupId;
extern unsigned char gGameFlags;
extern unsigned char gWounds;
extern int gTownCount;
extern int gMemSizeClass;
extern CityResource gCityData;
extern Party gParty;
extern char gMoveHistory_gLandUnits[];	/* first byte: the intro set-up */
extern char gMapTiles[];
extern char gFencingMoves[];
extern unsigned char gMapBlockGrid[];	/* [25][40] block numbers */
extern unsigned char gMapBlocks[];	/* [256][8] rows of 4 2-bit points */

static int gMapDataLoaded = 0;

/*
 * Random state of a new career: reputations -16, towns known at random by
 * difficulty, the towns' runtime fields cleared, and a random treasure fleet
 * schedule entry for the intro quiz. Returns the intro set-up.
 */
InitNewCareerRandomState()
{
	register int i;
	register City *city;
	int slot;

	for (i = 0; i <= 3; i++)
		gReputation[i] -= 16;
	for (i = 0, city = gCityData.cities; i < gCityData.cityCount; i++, city++) {
		if (gDifficulty < (XbiosRandom() & 3) + 1)
			city->flags |= CITY_KNOWN;
		city->attitude = 0;
		city->villainPresent = 0;
		city->daughter = XbiosRandom() & 15;
	}
	slot = (unsigned)XbiosRandom() % 29;
	if (slot >= 14)
		slot += 2;
	gQuizIndex = slot;
	gMoveHistory_gLandUnits[0] = gCityData.treasureFleetRoute[slot] + (slot & 16) * 4;
	return gMoveHistory_gLandUnits[0];
}

/*
 * Loads Font 16 (map tiles) to gMapTiles, Data 1 to gFencingMoves and Data 4
 * (the 40 x 25 block grid) to gMapBlockGrid once, and Data 3 (256 blocks of
 * 8 rows, 2 bits per point) to gMapBlocks every time; then stamps terrain 0
 * (town) at every town's map point.
 */
LoadMapData()
{
	register int i;
	register int mask;
	register unsigned char *row;
	register City *city;
	Handle h;
	int block;

	if (!gMapDataLoaded) {
		gMapDataLoaded = 1;
		h = GetResource(RT_FONT, FONT_MAP_TILES);
		if (*h == 0)
			LoadResource(h);
		BlockMove(*h, gMapTiles, GetHandleSize(h));
		ReleaseResource(h);
		h = GetResource(RT_DATA, DATA_FENCING_MOVES);
		if (*h == 0)
			LoadResource(h);
		BlockMove(*h, gFencingMoves, GetHandleSize(h));
		ReleaseResource(h);
		h = GetResource(RT_DATA, DATA_MAP_BLOCK_GRID);
		if (*h == 0)
			LoadResource(h);
		BlockMove(*h, gMapBlockGrid, GetHandleSize(h));
		ReleaseResource(h);
	}
	h = GetResource(RT_DATA, DATA_MAP_BLOCKS);
	if (*h == 0)
		LoadResource(h);
	BlockMove(*h, gMapBlocks, GetHandleSize(h));
	if (gMemSizeClass) {
		HUnlock(h);
		HPurge(h);
	} else
		ReleaseResource(h);
	for (i = 0, city = gCityData.cities; i < gTownCount; i++, city++) {
		block = gMapBlockGrid[(city->y >> 3) * MAP_GRID_WIDTH + (city->x >> 2)];
		row = &gMapBlocks[(block << 3) + (city->y & 7)];
		mask = 0xFF3F >> ((city->x & 3) << 1);
		*row &= mask;
	}
}

/*
 * The intro quiz result. Right (the set-up matches the answer derived from
 * the schedule): reputations +16 unless this is a loaded game, and an easy
 * intro fight; wrong: hardest difficulty, no cannon, 80 gold, 8 wounds and a
 * hard fight.
 */
CheckQuizAnswer(rec)
MeleeRecord *rec;
{
	register int i;
	int slot;
	int correct;

	VerifyLoaderVectors_B();
	for (slot = gQuizIndex;
	     gCityData.treasureFleetRoute[slot] == gCityData.treasureFleetRoute[slot - 1];
	     slot--)
		;
	correct = (slot & 15) - (gEra & 1) * 2 + 6;
	if (!(slot & 16))
		correct += 12;
	correct = correct % 24;
	if (gSetupId - 6 != correct) {
		gDifficulty = 4;
		gParty.cannon = 0;
		gParty.gold10 = 8;
		gWounds = 8;
		rec->menP = 10;
		rec->moraleP = 16;
		rec->menE = 200;
		rec->moraleE = 32;
	} else if (!(gGameFlags & GF_LOADED_GAME)) {
		for (i = 0; i <= 3; i++)
			gReputation[i] += 16;
		rec->menP = 100;
		rec->moraleP = 32;
		rec->menE = 20;
		rec->moraleE = 16;
	}
	rec->opponent = OPP_ENEMY_CAPTAIN;
	rec->nation = NATION_UNKNOWN;
	rec->skill = 0;
	rec->mode = MELEE_INTRO;
}
