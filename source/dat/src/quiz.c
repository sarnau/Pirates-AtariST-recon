/*
 * quiz.c - new career set-up, the map data and the intro quiz (module 18,
 * 0x1F5A8-0x1F9D7).
 *
 * The intro quiz asks when the treasure fleet arrives: InitNewCareerRandomState
 * picks a schedule entry, CheckQuizAnswer compares the player's choice with
 * the answer derived from it and fills in the intro fight (a manual check:
 * part of the copy protection).
 */
#include "pirates.h"

#define MAP_GRID_WIDTH	40	/* blocks per row of gMapBlockGrid */

extern unsigned char gQuizIndex;
extern char gMapTiles[];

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

#if COPY_PROTECTION
	VerifyLoaderVectors_B();
	/*
	 * The manual check: a wrong answer starts the career on the hardest
	 * level, broke and wounded, with an intro fight that cannot be won.
	 * Without COPY_PROTECTION every answer counts as right.
	 */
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
	} else
#endif
	if (!(gGameFlags & GF_LOADED_GAME)) {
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
