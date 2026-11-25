/*
 * voyage.c - sailing the map and the coastal battlefield (module 14,
 * 0x1C732-0x1D369).
 *
 * SailVoyage runs the map engine (mapeng.s) until a voyage event ends the
 * voyage; VoyageEvent handles each event. SetupCoastalBattle builds the
 * battlefield of a town attack or a fort battle in gScreenTiles.
 */
#include <osbind.h>
#include "pirates.h"

#define CSTR_CAPTAIN_WE_ONLY_DAYS	161
#define CSTR_CREW_STARVING_SURLY_GROUP	307
#define CSTR_JARRING_CRASH_ONE_SHIPS	308

#define MSPR_CLD1	37		/* 37..40: the clouds and the storm */
#define MSPR_STORMCLD	40
#define MSPR_PTYBOAT	43
#define MSPR_MEN46	46
#define MSPR_MEN47	47

#define MAX_FOOD_DAYS	20

/*
 * SetupCoastalBattle builds the battlefield in the land battle's engine
 * block and uses some of its words for the set-up.
 */
#define crewLeft	selectedUnit	/* crew still to place */
#define defendersLeft	tileEffect	/* defenders still to place */
#define fortsLeft	speed
#define approachDx	explosion	/* sign(party - town) */
#define approachDy	fireButton
#define setupMode	lastTileSel	/* COAST_TOWN_ATTACK / COAST_FORT_BATTLE */

/*
 * Handles the map engine's exit code: sail ho (an encounter, or the town's
 * alert rises when avoided), food running low, a reef, the voyage's end, or
 * the travel menu. Returns 1 only when the voyage ends.
 */
VoyageEvent(event)
int event;
{
	register int i;
	register int capacity;
	int level;
	Point savedMouse;
	Point centre;

	if (event != VOYAGE_NONE) {
		GetMouse(&savedMouse);
		GlobalToLocal(&savedMouse);
		centre.h = 160;
		centre.v = 80;
		SetMousePosition(&centre);
		ShowCursor();
		switch (event) {
		case VOYAGE_SAIL_HO:
			while (WaitMouseUp())
				;
			if (!SeaEncounter(&level))
				gTownAlert += 16;
			else
				StartSeaBattle(0L, 0, level);
			break;
		case VOYAGE_FOOD:
			if (gVoyageState.foodDays > MAX_FOOD_DAYS)
				gVoyageState.foodDays = MAX_FOOD_DAYS;
			if (gVoyageState.foodDays) {
				ShowCStrWindowFormatted(16, 32, CSTR_CAPTAIN_WE_ONLY_DAYS,
				    gVoyageState.foodDays);
				WaitClickToContinue(96, 176);
			} else {
				ShowCStrWindow(32, 32, CSTR_CREW_STARVING_SURLY_GROUP);
				WaitClickToContinue(96, 176);
				gParty.foodTons = 5;
				CrewLeaves(gParty.crew / 3);
			}
			break;
		case VOYAGE_REEF:
			ShowCStrWindow(32, 40, CSTR_JARRING_CRASH_ONE_SHIPS);
			WaitClickToContinue(96, 176);
			RemoveShip(gMoveHistory_gLandUnits[0], 0, 0);
			capacity = 0;
			for (i = 0; i < gParty.shipCount; i++)
				capacity += (SHIP_TYPE(gParty.ships[i]) + 2) * 32;
			if (gParty.crew > capacity)
				gParty.crew = capacity;
			break;
		case VOYAGE_END:
			gPartyLocation |= LOC_IN_PORT;
			return 1;
		default:
			while (WaitMouseUp())
				;
			TravelMenu();
		}
		HideCursor();
		SetMousePosition(&savedMouse);
		ClearScreen();
	}
	return 0;
}

/*
 * The voyage loop: sets up the map engine's block for a new or a resumed
 * voyage, loads the sprites, runs MapVoyageEngine, takes the position and
 * the town back, lets the days pass, and repeats until VoyageEvent ends the
 * voyage.
 */
SailVoyage()
{
	register int i;
	Point mousePt;

	HideCursor();
	do {
		CheckCrewAndHold();
		if (gVoyageResume < RESUME_UNDER_WAY) {
			InitBattleStruct(&gVoyageState, (long)SKILL_NAVIGATION, 0L);
			if (gVoyageResume && !gVoyageState.fineX && !gVoyageState.fineY)
				gVoyageResume = RESUME_NEW;
		}
		if (gVoyageResume) {
			gVoyageState.initState = RESUME_SAVED;
			gMouseRef.h = gMouseRef.v = -1;
			gFirePressed = 0;
			gSteerDir = 0;
			if (gVoyageState.onLand) {
				mousePt.h = 160;
				mousePt.v = 100;
				GlobalToLocal(&mousePt);
				SetMousePosition(&mousePt);
			}
		} else {
			gVoyageState.speed = 0;
			gVoyageState.townCount = gTownCount;
			gVoyageState.cityOfs = (char *)gCurrentCity - ENGINE_BASE;
			gVoyageState.unused64 = -44;
			gVoyageState.unused66 = -88;
		}
		gVoyageResume = RESUME_UNDER_WAY;
		if (gTownAlert > 15)
			gNationAlertTown[gCurrentCity->nation] = gCurrentCityIndex;
		gVoyageState.townAlert = gTownAlert;
		gVoyageState.windStrength = (ABS(gMonth - 5) + 1) / 2;
		gVoyageState.mainOfs2 = (char *)&gMainTables - ENGINE_BASE;
		gVoyageState.tileMapOfs = (char *)gScreenTiles - ENGINE_BASE;
		gVoyageState.viewY = 0;
		gVoyageState.viewX = 0;
		gAnimsRunning = 0;
		for (i = MSPR_CLD1; i <= MSPR_STORMCLD; i++)
			LoadResourceNoPurge(RT_MSPR, i);
		LoadResourceNoPurge(RT_MSPR, MSPR_PTYBOAT);
		LoadResourceNoPurge(RT_MSPR, MSPR_MEN46);
		LoadResourceNoPurge(RT_MSPR, MSPR_MEN47);
		SetSpriteClipRect(0, 0, 319, 199);
		SetSceneMode(SCENE_SAILING);
		ResetSprites();
		MapVoyageEngine(&gVoyageState);
		PlaySound(SND_STOP_ALL);
		StopSeaSparkles();
		ShutdownSprites();
		for (i = MSPR_CLD1; i <= MSPR_STORMCLD; i++)
			ReleaseResourceById(RT_MSPR, i);
		ReleaseResourceById(RT_MSPR, MSPR_PTYBOAT);
		ReleaseResourceById(RT_MSPR, MSPR_MEN46);
		ReleaseResourceById(RT_MSPR, MSPR_MEN47);
		ClearScreen();
		gPartyLocation = gVoyageState.onLand;
		gCurrentCity = (City *)(ENGINE_BASE + gVoyageState.cityOfs);
		gTownAlert = gVoyageState.townAlert;
		gNearestTownDist = gVoyageState.nearestTownDist;
		gCurrentCityIndex = gCurrentCity - gCities;
		AdvanceDays(gVoyageState.frames / 64 + 1, 96, 80);
		gCityNation = gCurrentCity->nation;
#if FIX_BUGS
	/*
	 * fix for bug 1.18 (original_game_bugs.md): a mutiny in AdvanceDays runs a
	 * duel, which leaves its own result in gEngineResult.code; take the
	 * voyage event from the engine's block, where only the map engine writes it
	 */
	} while (!VoyageEvent(gVoyageState.eventCode));
#else
	} while (!VoyageEvent(gEngineResult.code));
#endif
	ShowCursor();
}

/*
 * Builds the coastal battlefield around the current town in gScreenTiles:
 * the approach direction (sign of party - town; for a town attack only one
 * axis), a canned coast picked by the land mask of the town's neighbours,
 * land cleared, 9-24 clusters of woods and clearings, and the town. Mode 1
 * (fort sea battle) stops there; mode 0 (town attack) also places the
 * player's units 1-3 from the crew and the defenders 7..4 in gLandUnits.
 */
SetupCoastalBattle(battle, mode)
register LandBattleBlock *battle;
int mode;		/* COAST_... */
{
	register int i;
	register int j;
	register int mask;
	int viewX;
	int viewY;
	int count;

	InitBattleStruct(battle, 0L, 0L);
	ClearScreen();
	battle->setupMode = mode;
	battle->garrisonX = gCurrentCity->x;
	battle->garrisonY = gCurrentCity->y;
	battle->approachDx = Sign(gParty.x - battle->garrisonX);
	mask = Sign(gParty.y - battle->garrisonY);
	if (battle->approachDx && !mode)
		mask = 0;
	battle->approachDy = mask;
	mask = 0;
	if (!mode && !battle->approachDx) {
		/* straight from above or below: turn it into a side approach */
		battle->approachDx = battle->approachDy;
		battle->approachDy = 0;
		if (battle->approachDx > 0)
			mask |= 4;
		else if (battle->approachDx < 0)
			mask |= 2;
		if (GetTerrain(battle->garrisonX - 1, battle->garrisonY) == TERRAIN_LAND)
			mask |= 8;
		if (GetTerrain(battle->garrisonX, battle->garrisonY + 1) == TERRAIN_LAND)
			mask |= 4;
		if (GetTerrain(battle->garrisonX, battle->garrisonY - 1) == TERRAIN_LAND)
			mask |= 2;
		if (GetTerrain(battle->garrisonX + 1, battle->garrisonY) == TERRAIN_LAND)
			mask |= 1;
	} else {
		if (!mode) {
			if (battle->approachDx > 0)
				mask |= 4;
			else if (battle->approachDx < 0)
				mask |= 2;
			if (battle->approachDy > 0)
				mask |= 8;
			else if (battle->approachDy < 0)
				mask |= 1;
		}
		if (GetTerrain(battle->garrisonX, battle->garrisonY + 1) == TERRAIN_LAND)
			mask |= 8;
		if (GetTerrain(battle->garrisonX + 1, battle->garrisonY) == TERRAIN_LAND)
			mask |= 4;
		if (GetTerrain(battle->garrisonX - 1, battle->garrisonY) == TERRAIN_LAND)
			mask |= 2;
		if (GetTerrain(battle->garrisonX, battle->garrisonY - 1) == TERRAIN_LAND)
			mask |= 1;
	}
	battle->scratch = mask << 1;
	battle->unit.x = gMainTables.coastStartPos[mask].x;
	battle->unit.y = gMainTables.coastStartPos[mask].y;
	viewX = (battle->unit.x + battle->approachDx * 4 - 5) * 64;
	viewY = (battle->unit.y + battle->approachDy * 4 - 5) * 32;
	BuildMapView(viewX, viewY);
	for (i = 0; i < MAP_ROWS * MAP_COLS; i++)
		if (gScreenTiles[0][i] < TILE_SEA_0)
			gScreenTiles[0][i] = TILE_LAND_0;
	count = (XbiosRandom() & 15) + 8;
	for (j = 0; j <= count; j++) {
		battle->spread = 6;
		battle->tileBase = TILE_LAND_2;
		if (!((unsigned)XbiosRandom() % 3))
			battle->tileBase = TILE_LAND_0;
		battle->cx = (unsigned)XbiosRandom() % MAP_COLS;
		battle->cy = (unsigned)XbiosRandom() % 18 + 3;
		for (battle->counter = 0; battle->counter <= 20; battle->counter++)
			PlaceRandomTerrainTile(battle);
	}
	/* the town, its size by the citizens */
	battle->cx = 20 - battle->approachDx * 16;
	battle->cy = 11 - battle->approachDy * 8;
	battle->garrisonX = battle->cx << 5;
	battle->garrisonY = battle->cy << 5;
	battle->spread = (gCurrentCity->citizens100 >> 2) + 3;
	battle->tileBase = TILE_TOWN_0;
	count = battle->spread * battle->spread >> 1;
	for (battle->counter = 0; battle->counter <= count; battle->counter++)
		PlaceRandomTerrainTile(battle);
	DrawScreenTiles(MAP_VIEW_NORMAL);
	Setcolor(COLOR_WATER_A, 0x006);	/* plain blue water */
	Setcolor(COLOR_WATER_B, 0x006);
	if (mode <= 0) {
		battle->cx = (battle->approachDx * 8 + 20) * 32;
		battle->cy = (battle->approachDy * 4 + 10) * 32;
		battle->crewLeft = gParty.crew;
		battle->defendersLeft = gCurrentCity->soldiers10 * 10
		    + gCurrentCity->villainPresent * 128 + 5;
		battle->fortsLeft = gCurrentCity->forts;
		/* the player's three units */
		for (i = 1; i <= 3; i++) {
			BlockMove(gMoveHistory_gLandUnits + (i << 4), &battle->unit, 16L);
			if (i == 1)
				battle->unit.men = (battle->crewLeft + 1) >> 1;
			else {
				battle->unit.men = battle->crewLeft;
				if (battle->crewLeft > 100 && i != 3)
					battle->unit.men = battle->crewLeft >> 1;
			}
			if (battle->unit.men > 0) {
				battle->unit.flags = LU_PIRATES;
				battle->unit.x = battle->cx + 64 - (XbiosRandom() & 127);
				battle->unit.y = battle->cy + 32 - (XbiosRandom() & 63);
				battle->unit.muskets = (unsigned)XbiosRandom() % 6 + 10;
				battle->unit.morale = 79;
				battle->crewLeft -= battle->unit.men;
			} else {
				battle->unit.flags = LU_NONE;
				gSpriteX[i] = 0;
			}
			BlockMove(&battle->unit, gMoveHistory_gLandUnits + (i << 4), 16L);
		}
		/* the defenders: a garrison when there are forts, unit 4 cavalry */
		for (i = 7; i >= 4; i--) {
			battle->unit.men = battle->defendersLeft >> 1;
			if (i == 4)
				battle->unit.men = battle->defendersLeft;
			if (battle->unit.men < 50)
				battle->unit.men = battle->defendersLeft;
			if (battle->unit.men > 0) {
				battle->unit.muskets = (unsigned)XbiosRandom() % 6
				    + (gDifficulty + 1) * 2;
				mask = LU_INFANTRY;
				if (battle->fortsLeft > 0) {
					mask++;			/* LU_FORT */
					battle->fortsLeft = 0;
					battle->unit.men >>= 1;
				} else if (i == 4) {
					mask += 2;		/* LU_CAVALRY */
					battle->unit.muskets = 0;
				}
				battle->unit.flags = mask;
				/* the first clear tile spiralling out from the town */
				for (j = 0; j <= 47; j++) {
					mask = ((j & 7) + 1) >> 1;
					if (j & 1)
						mask = -mask;
					battle->unit.x = battle->garrisonX + (mask << 5);
					mask = ((j >> 3) + 1) >> 1;
					if (j & 8)
						mask = -mask;
					battle->unit.y = battle->garrisonY + (mask << 5);
					GetUnitTileEffect(battle);
					if (battle->moved <= 0)
						break;
				}
				battle->unit.morale = 79;
				battle->defendersLeft -= battle->unit.men;
			} else {
				battle->unit.flags = LU_NONE;
				gSpriteX[i] = 0;
			}
			BlockMove(&battle->unit, gMoveHistory_gLandUnits + (i << 4), 16L);
		}
	}
}

/*
 * Drops the cluster's tile at a random spot around its centre (cx, cy),
 * on land only; odd counts take the next tile char.
 */
PlaceRandomTerrainTile(battle)
register LandBattleBlock *battle;
{
	register int x;
	register int y;

	x = battle->cx + (int)RANDOM(battle->spread) - (battle->spread >> 1);
	if (x < 0)
		x = 0;
	if (x > MAP_COLS - 1)
		x = MAP_COLS - 1;
	y = battle->cy + (((int)RANDOM(battle->spread) - (battle->spread >> 1)) >> 1);
	if (y < 0)
		y = 0;
	if (21 - battle->setupMode < y)
		y = 21 - battle->setupMode;
	if (gScreenTiles[0][y * MAP_COLS + x] < TILE_SEA_0)
		gScreenTiles[0][y * MAP_COLS + x] = battle->tileBase + (battle->counter & 1);
}

/*
 * The terrain effect under the work unit (0 clear, 1 cover, 2 swamp,
 * 3 water) into battle->moved.
 */
GetUnitTileEffect(battle)
register LandBattleBlock *battle;
{
	register int tile;

	tile = gScreenTiles[0][(battle->unit.x >> 5) + (battle->unit.y >> 5) * MAP_COLS];
	battle->moved = gMainTables.tileEffect[tile & 15];
}

/* -1, 0 or 1. */
Sign(x)
int x;
{
	if (x > 0)
		return 1;
	else if (x < 0)
		return -1;
	else
		return 0;
}
