/*
 * seabtl.c - meeting, fighting and taking ships at sea (module 16,
 * 0x1D904-0x1F35F).
 *
 * SeaEncounter is the "sail ho!" dialogue; StartSeaBattle runs SeaBattle
 * (the engine is seaeng.s) and then the boarding or the capture.
 */
#include <osbind.h>
#include "pirates.h"

#define CSTR_FMT_NAME_AND		94
#define CSTR_HUNTER			104
#define CSTR_CAPTAIN_WEVE_CAPTURED_GUN	289
#define CSTR_I_INFORMATION_WHICH_MAY	290
#define CSTR_CAPTAIN_SAILORS_WISH_JOIN	291
#define CSTR_SAIL_HO_LOOKOUT_REPORTS	154
#define CSTR_WERE_WATERS_MASTER_REMINDS	155
#define CSTR_SHE_LOOKS_LIKE_CAPTAIN	156
#define CSTR_ARRGH_ITS_PIRATE_HES	157
#define CSTR_SHES_FLYING_COLORS_CAPTAIN	158
#define CSTR_WE_MEN_CANNON_READY	159
#define CSTR_HES_OVERTAKING_US_CAPTAIN	163
#define CSTR_SHIP_HOLED_DOZEN_PLACES	292
#define CSTR_ENEMY_SHIP_CATCHES_FIRE	293
#define CSTR_AFTER_LONG_CHASE_SUN	294
#define CSTR_APPROACH_ENEMY_SHIP_WHITE	295
#define CSTR_TWO_SHIPS_CRASH_TOGETHER	298
#define CSTR_FLEE_BATTLE_UNDAMAGED_ENEMY 299
#define CSTR_BEACH_SHIP_FAR_FROM	300
#define CSTR_ACCURATE_SALVO_CANNON_FIRE	322
#define CSTR_SHIP_SAILS_OUT_RANGE	323
#define CSTR_USING_FULL_SAILS_SKILLFUL	324

#define MSPR_CANNON	17
#define MSPR_CANNON_SHADOW 22		/* 22..25: shadow, shot, splashes */
#define MSPR_SPLASH2	25
#define MSPR_EXPLODE3	32

#define STANCE_FLEE	2		/* SeaBattleBlock.aiStance */

/* SeaBattleStatusMessage outcomes (also the engine's exit codes) */
#define SEA_NONE	0		/* no event (as Ghidra's SeaEvent) */
#define SEA_PLAYER_SUNK	(-1)
#define SEA_ENEMY_SUNK	(-2)
#define SEA_CONTACT	5
#define SEA_OUT_OF_RANGE 6
#define SEA_SUNSET	8
#define SEA_STRIKES	9
/* the engine's status events, shown by SeaBattleStatusMessage */
#define SEA_FIRED	1		/* "Reloading" */
#define SEA_GUNS_LOADED	2
#define SEA_NOT_SHOWN	3		/* an event the status line does not show (as Ghidra's SeaEvent) */
#define SEA_WIND	4		/* the wind changed */
#define SEA_NUMBERS	7		/* redraw the damage (after a hit) */
#define SEA_SAILS_CHANGING 10		/* the player's sails start changing */
#define SEA_SAILS_SET	11
#define SEA_ENEMY_SAILS	12		/* the enemy changed sails */

/* CSt#138 labels */
#define LABEL_RELOADING		0
#define LABEL_GUNS_LOADED	1
#define LABEL_BATTLE_SAILS	2
#define LABEL_FULL_SAILS	3
#define LABEL_RAISING_SAIL	4
#define LABEL_LOWERING_SAIL	5
#define LABEL_NO_DAMAGE		6
#define LABEL_ENEMY_CAPTAIN	7
#define LABEL_WINDS		8	/* "%s winds" */
#define LABEL_FROM		9	/* "from the %s" */
#define LABEL_GUNS_MEN		10	/* "   guns,   men" */

#define SHIP_NAME_FORT	9		/* CSt#11 */

#define INFORMANT_CREWMEN 3		/* CSt#28 */

#define COLOR_ENEMY_FLAG 3

#define CAPTAIN_MISSION	0x80		/* CaptainId: the mission's pirate */

#define MENU_IGNORE	1		/* "sail ho" menu: ignore */
#define MENU_SAIL_AWAY	1		/* "she looks like" menu */
#define MENU_HAIL	1		/* action menu: hail */
#define MENU_EVADE	2
#define MENU_ASK_FLEET	0		/* the captain's information menu */
#define MENU_ASK_TRAIN	1
#define MENU_RANSOM	2


/* the sea battle engine's block (160 bytes) */
typedef struct {
	int unused00;
	int playerX, playerY;
	int playerHeading;
	int playerGuns;
	int playerCrew;
	int playerType;
	int playerQuality;
	int windDir;
	int playerDamage;		/* flagship damage; / 16: 1 sails, 2 mast, 3+ hull, 5 sunk */
	int playerSails;		/* +1 full sails, -1 battle sails */
	int sailChange;
	int playerTurnRate;
	int windStrength;		/* 0..2 */
	int unused1C;
	int scratch;
	int dx, dy;
	int bearing;
	int speed;
	int frames;
	int playerShotTimer;
	int playerShotX, playerShotY;
	int viewX, viewY;
	int playerShotDir;
	int playerShotRange;
	int range;
	int event;
	int playerReload;
	int idleFrames;
	int crewElsewhere;		/* not on the flagship */
	int gunsElsewhere;
	int fort;			/* 0 at sea, 1 against a fort */
	int cityOfs;			/* gCurrentCity - ENGINE_BASE */
	int aiStance;
	int tileMapOfs;
	char unused4C[8];
	int playerShotHit;
	int enemyShotHit;
	int queuedSound;
	int enemyShotScreenY;
	int unused5C;
	int enemyTurnRate;
	int enemyX, enemyY;
	int enemyHeading;
	int enemyTargetHeading;
	int enemyShotTimer;
	int enemyShotX, enemyShotY;
	int enemyShotDir;
	int enemyShotRange;
	int enemyDamage;
	int enemyGuns;
	int enemyCrew;
	int enemyType;
	int enemyReload;
	int enemyQuality;
	int enemySails;			/* +1 full, 0 battle */
	int mainOfs;
	int unused82;
	int spriteFrameOfs;
	int moveHistoryOfs;
	int unused88;
	int resultOfs;
	char unused8C[4];
	int citiesOfs;
	int skill;
	int partyOfs;
	int hiddenSitesOfs;
	int enemyShipOfs;		/* gEncounterShip - ENGINE_BASE */
	int unused9A;
	int panelOfs;			/* &gSeaPanelLayout - ENGINE_BASE */
	int unused9E;
} SeaBattleBlock;

/* where SeaBattleStep draws the panel's numbers */
typedef struct {
	int playerGunsX, playerCrewX;
	int enemyGunsX, enemyCrewX;
	int playerSpeedX, enemySpeedX;
	int numbersY;			/* the guns / men line */
	int speedY;			/* the ship-type line */
	int unusedX1, unusedX2;
	int unusedY1, unusedY2;
} SeaPanelLayout;

extern int gEncounterCaptain;

int gNationFlagColors[5] = { 0x067, 0x600, 0x007, 0x050, 0x000 };

static SeaPanelLayout gSeaPanelLayout = {
	14, 0, 166, 0, 0, 0, 176, 168, -1, -1, 150, 142
};

/*
 * The CSt#11 name of a ship type: type & 7, but a frigate is called a fast
 * galleon before era 4.
 */
ShipTypeName(type)
int type;
{
	unsigned char name;

	name = type & 7;
	if (name == SHIP_FRIGATE && gEra < ERA_1640)
		name = SHIP_FAST_GALLEON;
	return name;
}

/*
 * The "sail ho!" dialogue. Picks the ship met (the town's nation's ships by
 * the voyage's alert and the crew; 40% any ship; a mission's pirate; the
 * treasure galleon near its town) and its captain; *level is the enemy
 * captain's level. Returns 1 to fight, 0 when the player sails on.
 */
SeaEncounter(level)
int *level;
{
	Handle text;
	char word[64];
	int pick;
	int captain;
	unsigned char shipName;
	char missionTarget;
	unsigned char *ship;

	if (gDifficulty < DIFFICULTY_ADVENTURER)
		text = FormatHandle(GetCStr(CSTR_WERE_WATERS_MASTER_REMINDS),
		    FormatIndString(word, CSTL_NATION_ADJ,
		    gNearestTownDist > 12 ? NATION_UNKNOWN : gCityNation) + 2);
	else
		text = 0;
	pick = ShowCStrMenuFormatted(16, 120, CSTR_SAIL_HO_LOOKOUT_REPORTS, text);
	if (text)
		DisposeHandle(text);
	if (pick == MENU_IGNORE)
		return 0;
	pick = gParty.crew / 50 + gTownAlert / 6 - gCurrentCity->attitude;
	if (pick > 0) {
		pick = (pick ? (unsigned)XbiosRandom() % pick : 0) / 3;
		if (pick > 4)
			pick = 4;
	} else
		pick = 0;
	gEncounterShip = gMainTables.nationShips[gCityNation][pick];
	if ((unsigned)XbiosRandom() % 10 < 4 || gNearestTownDist > 12) {
		pick = (unsigned)XbiosRandom() % 20;
		gEncounterShip = gMainTables.nationShips[pick % 4][pick / 4];
	}
	if (gMission.type == MISSION_PIRATE && gMission.targetTown == gCurrentCityIndex
	    && !(XbiosRandom() & 1)) {
		for (pick = 0; pick < 5; pick++) {
			ship = gMainTables.nationShips[gMission.nation][pick];
			if (ship[SR_NATION] == NATION_PIRATES) {
				gEncounterShip = ship;
				break;
			}
		}
	}
	if (gCurrentCityIndex == gTreasureFleetTown && (unsigned)XbiosRandom() % 24 > gTownAlert)
		gEncounterShip = gMainTables.treasureGalleon;
	ClearScreen();
	shipName = ShipTypeName(gEncounterShip[SR_TYPE]);
	DrawPicture(152, 8, shipName + ANIM_PINNACE2);
	pick = ShowCStrMenuFormatted(8, 128, CSTR_SHE_LOOKS_LIKE_CAPTAIN,
	    FormatIndString(word, CSTL_SHIP_TYPES_ARTICLE, shipName));
	gCityNation = gEncounterShip[SR_NATION];
	missionTarget = gMission.type == MISSION_PIRATE && gMission.targetTown == gCurrentCityIndex
	    && gCityNation == NATION_PIRATES;
	gEncounterCaptain = 0;
	*level = 0;
	if (missionTarget || gEncounterShip[SR_QUALITY] >= 6 && gReputation[gCityNation] < 0) {
		/* a named captain: the mission's pirate, or a hunter */
		if (missionTarget) {
			*level = 1;
			captain = gEncounterCaptain = gMission.pirate;
		} else {
			do {
				captain = XbiosRandom() & 31;
				captain += (gCityNation == NATION_PIRATES ? gCurrentCity->nation
				    : gEncounterShip[SR_NATION]) << 5;
			} while (!captain);
			gEncounterCaptain = captain;
			if (gCityNation == NATION_PIRATES)
				text = 0;
			else
				text = GetCStr(CSTR_HUNTER);
			*level = (captain & CAPTAIN_RANK) / 3;
		}
		gWrapWidth = 112;
		ShowCStrWindowFormatted(4, 16, CSTR_ARRGH_ITS_PIRATE_HES,
		    FormatIndString(word, CSTL_FAME_WORDS, *level), text, captain);
		pick = 0;
	}
	if (pick == MENU_SAIL_AWAY)
		return 0;
	Setcolor(COLOR_FLAG, gNationFlagColors[gCityNation]);
	pick = ShowCStrMenuFormatted(4, 112, CSTR_SHES_FLYING_COLORS_CAPTAIN,
	    FormatIndString(word, CSTL_NATION_ADJ, gCityNation) + 2);
	if (pick && gEncounterCaptain && gDifficulty > (unsigned)XbiosRandom() % 3) {
		ShowCStrWindow(16, 16, CSTR_HES_OVERTAKING_US_CAPTAIN);
		WaitClickToContinue(96, 176);
		return 1;
	}
	if (pick == MENU_EVADE)
		return 0;
	if (pick == MENU_HAIL && gReputation[gCityNation] > -4) {
		gLastEncounterDay = gDay + gYearsInEra * DAYS_PER_YEAR;
		ShowShipsLog(LOG_PAGE_NEWS);
		return 0;
	}
	gCurrentCity->attitude -= gNearestTownDist < 7;
	return 1;
}

/*
 * A ship taken: the plunder menu (keep her, or sink her), the fame, the
 * reputation and the nearest town's prosperity, what her captain knows,
 * the loot (gold, food, goods, second cargo and guns) for TradeScreen, and
 * sailors who wish to join.
 */
CaptureShip(type, damage, guns)
int type, damage, guns;
{
	register int s;
	register int i;
	register int k;
	Handle text;
	char word[64];
	int amounts[NUM_TRADE_ROWS];
	int prices[NUM_TRADE_ROWS];
	unsigned long tmp;

	ClearScreen();
	if (gEncounterCaptain)
		text = FormatHandle(GetCStr(CSTR_FMT_NAME_AND), gEncounterCaptain);
	else
		text = 0;
	FormatIndString(word, CSTL_SHIP_TYPES, ShipTypeName(type));
	if (word[0] >= 'A' && word[0] <= 'Z')
		word[0] += 'a' - 'A';
	LoadResourceNoPurge(RT_CSTR, CSTR_CAPTAIN_WEVE_CAPTURED_GUN);
	DrawPicture(88, 88, ANIM_PLUNDER);
	PlaySelectedSound(TUNE_GROUP_GOOD_NEWS, XbiosRandom() & 7);
	i = ShowCStrMenuFormatted(16, 8, CSTR_CAPTAIN_WEVE_CAPTURED_GUN, text, guns, word,
	    type * 20 + 20, gParty.fleetPoints * 10 - (gParty.cannon >> 1)
	    - gParty.foodTons - gParty.goodsTons - gParty.cargo2Tons);
	if (text)
		DisposeHandle(text);
	if (!i) {
		/* keep her: a free slot, or let one of the fleet go */
		if (gParty.shipCount < MAX_SHIPS)
			i = gParty.shipCount++;
		else {
			k = gParty.spareShip;
			gParty.spareShip = type | damage & 0xF0;
			gParty.shipCount++;
			text = BuildShipListText(&gParty, CSTR_DO_NOT_ENOUGH_LIEUTENANTS);
			i = ShowMenuHandle(2, 16, text);
			if (text)
				DisposeHandle(text);
			gParty.fleetPoints -= SHIP_TYPE(gParty.ships[i]) * 2 + 2;
			gParty.shipCount--;
			gParty.spareShip = k;
		}
		gParty.ships[i] = type;
		if (damage >= 32)
			gParty.ships[i] |= damage & 0xF0;
		gParty.fleetPoints += type * 2 + 2;
		if (i * MEN_PER_SHIP > gParty.crew)
			gParty.crew = i * MEN_PER_SHIP;
	}
	gAnimsRunning = 1;
	gFame++;
	if (gCityNation != NATION_PIRATES)
		ApplyRepChange(-1);
	if (type + 5 > gNearestTownDist) {
		if (gCurrentCity->prosperity <= 10)
			gCurrentCity->prosperity = 0;
		else
			gCurrentCity->prosperity -= 10;
		InquireAboutVillains(INFORMANT_CREWMEN, gCurrentCityIndex);
	}
	if (gEncounterCaptain) {
		if (gEncounterCaptain & CAPTAIN_MISSION)
			MissionReached();
		else if (!(gCityNation & 3)) {
			switch (ShowCStrMenuFormatted(32, 32, CSTR_I_INFORMATION_WHICH_MAY,
			    gEncounterCaptain)) {
			case MENU_ASK_FLEET:
				ShowTreasureFleet();
				break;
			case MENU_ASK_TRAIN:
				ShowSilverTrain();
				break;
			case MENU_RANSOM:
				/* take him prisoner */
				for (i = 0; i < MAX_PRISONERS; i++)
					if (!gPrisoners[i]) {
						gPrisoners[i] = gEncounterCaptain | (gCityNation & 4) << 5;
						break;
					}
			}
		}
	}
	gParty.morale += (gEncounterShip[SR_QUALITY] > 5) + 1;
	/* the loot */
	tmp = (gCurrentCity->prosperity + (unsigned long)64 >> 4) * gEncounterShip[SR_GOLD];
	amounts[ROW_GOLD] = tmp ? (unsigned)XbiosRandom() % tmp : 0;
	amounts[ROW_FOOD] = gEncounterShip[SR_CREW] + (gEncounterShip[SR_CREW]
	    ? (unsigned)XbiosRandom() % gEncounterShip[SR_CREW] : 0);
	tmp = (unsigned)XbiosRandom();
	amounts[ROW_GOODS] = (tmp * tmp >> 16) * gEncounterShip[SR_CARGO] >> 16;
	tmp = (unsigned)XbiosRandom();
	amounts[ROW_CARGO2] = (tmp * tmp >> 16) * gEncounterShip[SR_CARGO] >> 16;
	amounts[ROW_CANNON] = guns / 2;
	/* no more than the hold takes */
	for (i = amounts[ROW_FOOD] + amounts[ROW_GOODS] + amounts[ROW_CARGO2] + amounts[ROW_CANNON] / 2;
	    type * 20 + 20 < i; i--) {
		k = i % 3 + ROW_FOOD;	/* food, goods or the second cargo */
		if (amounts[k] > 0)
			amounts[k]--;
	}
	for (i = 0; i < NUM_TRADE_ROWS; i++)
		prices[i] = 0;
	TradeScreen(TRADE_LEAVE, amounts, prices);
	i = (gFame + 5) * gEncounterShip[SR_CREW] / 10
	    ? (unsigned)XbiosRandom() % ((gFame + 5) * gEncounterShip[SR_CREW] / 10) : 0;
	k = 0;
	for (s = 0; s < gParty.shipCount; s++)
		k += (SHIP_TYPE(gParty.ships[s]) + 2) * 32;
	if (i > 1 && i + gParty.crew <= k
	    && !ShowCStrMenuFormatted(16, 128, CSTR_CAPTAIN_SAILORS_WISH_JOIN, i))
		gParty.crew += i;
	StopCurrentSound();
}

/*
 * A sea battle at sea (fort 0) or against a fort (fort 1): sets up the
 * engine's block and the screen, runs SeaBattleStep until
 * SeaBattleStatusMessage gives an outcome, and deals with it (boarding, the
 * enemy striking, fleeing, sunset, a ship sunk). Returns 1 after a contact
 * or the enemy striking, else 0.
 */
SeaBattle(battle, fort, wind, level)
SeaBattleBlock *battle;
int fort, wind, level;
{
	register int i;
	int result;
	int msg;
	int outcome;
	unsigned char shipName;
	unsigned char logType;	/* enum LogType */
	Point msgPos;
	Point textPos;
	Point windPos;
	char word[32];

	gVisitFlags = 0;
	HideCursor();
	if (fort)
		SetupCoastalBattle(battle, COAST_FORT_BATTLE);
	else {
		for (i = 0; i < MAP_ROWS * MAP_COLS; i++)
			gScreenTiles[0][i] = TILE_SEA_0;
		DrawScreenTiles(MAP_VIEW_NORMAL);
	}
	gThePort->fgColor = COLOR_BLACK;
	gThePort->bkColor = COLOR_WHITE;
	InitBattleStruct(battle, (long)SKILL_GUNNERY, (long)level);
	battle->windDir = gVoyageState.windDir;
	battle->windStrength = wind;
	battle->fort = fort;
	battle->cityOfs = (char *)gCurrentCity - ENGINE_BASE;
	battle->enemyShipOfs = gEncounterShip - ENGINE_BASE;
	battle->panelOfs = (char *)&gSeaPanelLayout - ENGINE_BASE;
	battle->tileMapOfs = (char *)gScreenTiles - ENGINE_BASE;
	SetSceneMode(SCENE_SEA_BATTLE);
	gAnimsRunning = 0;
	for (i = MSPR_CANNON_SHADOW; i <= MSPR_SPLASH2; i++)
		LoadResourceNoPurge(RT_MSPR, i);
	LoadResourceNoPurge(RT_MSPR, MSPR_CANNON);
	for (i = MSPR_EXPLODE0; i <= MSPR_EXPLODE3; i++)
		LoadResourceNoPurge(RT_MSPR, i);
	LoadResourceNoPurge(RT_MSPR, MSPR_FORT);
	PreloadResource(RT_CSTL, CSTL_SEA_BATTLE_LABELS);
	PreloadResource(RT_CSTL, CSTL_SHIP_TYPES);
	PreloadResource(RT_CSTL, CSTL_SHIP_DAMAGE);
	PreloadResource(RT_CSTL, CSTL_WIND_STRENGTH);
	DrawSeaBattlePanel(&windPos, &msgPos, &textPos, fort);
	SetSpriteClipRect(0, 0, 319, 147);
	ResetSprites();
	InitSeaSparkles(18);
	Setcolor(COLOR_ENEMY_FLAG, gNationFlagColors[gCityNation]);
	DrawWindInfo(windPos, battle->windStrength, battle->windDir / 16);
	outcome = 0;
	gThePort->mode = MODE_OPAQUE;
	gMouseKeysEnabled = 0;
	while (!outcome) {
		SeaBattleStep(battle);
		outcome = SeaBattleStatusMessage(gEngineResult.code, battle, windPos, msgPos, textPos);
	}
	gMouseKeysEnabled = 1;
	gThePort->mode = MODE_NORMAL;
	StopSeaSparkles();
	ShutdownSprites();
	for (i = MSPR_CANNON_SHADOW; i <= MSPR_SPLASH2; i++)
		ReleaseResourceById(RT_MSPR, i);
	ReleaseResourceById(RT_MSPR, MSPR_CANNON);
	for (i = MSPR_EXPLODE0; i <= MSPR_EXPLODE3; i++)
		ReleaseResourceById(RT_MSPR, i);
	ReleaseResourceById(RT_MSPR, MSPR_FORT);
	shipName = ShipTypeName(gEncounterShip[SR_TYPE]);
	logType = LOG_SHIP_ENGAGED;
	result = 0;
	ClearScreen();
	gThePort->fgColor = COLOR_TEXT;
	gThePort->bkColor = COLOR_BACKGROUND;
	ShowCursor();
	switch (outcome) {
	case SEA_PLAYER_SUNK:
		DrawPicture(152, 8, ANIM_SINKING);
		ShowCStrWindow(8, 136, CSTR_SHIP_HOLED_DOZEN_PLACES);
		WaitClickToContinue(96, 160);
		RemoveShip(0, 0, fort);
		gWounds++;
		break;
	case SEA_ENEMY_SUNK:
		DrawPicture(152, 8, ANIM_SINKING);
		ShowCStrWindow(8, 136, CSTR_ENEMY_SHIP_CATCHES_FIRE);
		WaitClickToContinue(96, 160);
		if (gCurrentCity->prosperity > 10)
			gCurrentCity->prosperity -= 10;
		else
			gCurrentCity->prosperity = 0;
		break;
	case SEA_CONTACT:
#if FIX_BUGS
		/* fix for bug 1.7 (original_game_bugs.md): a fort landing is not a failed boarding */
		if (fort)
			;
		else if (Boarding(battle)) {
#else
		if (!fort && Boarding(battle)) {
#endif
			CaptureShip(battle->enemyType, battle->enemyDamage, battle->enemyGuns + 1 & ~1);
			logType = LOG_SHIP_CAPTURED;
		} else {
			gTownAlert += 16;
			gFame -= 2;
		}
		result = 1;
		break;
	case SEA_OUT_OF_RANGE:
		if ((msg = gMoveHistory_gLandUnits[0]) != -1) {
			/* one of the fleet was left behind */
			FormatIndString(word, CSTL_SHIP_TYPES, SHIP_TYPE(gParty.ships[msg]));
			if (word[0] >= 'A' && word[0] <= 'Z')
				word[0] += 'a' - 'A';
			ShowCStrWindowFormatted(8, 112, CSTR_FLEE_BATTLE_UNDAMAGED_ENEMY, word);
			WaitClickToContinue(96, 160);
			RemoveShip(msg, 0, fort);
			break;
		}
		msg = CSTR_SHIP_SAILS_OUT_RANGE;
		if (fort)
			msg--;		/* CSTR_ACCURATE_SALVO_CANNON_FIRE */
		else if (battle->aiStance == STANCE_FLEE)
			msg++;		/* CSTR_USING_FULL_SAILS_SKILLFUL */
		gWrapWidth = 144;
		ShowCStrWindow(8, 112, msg);
		WaitClickToContinue(96, 160);
		break;
	case SEA_SUNSET:
		if (fort) {
			ShowCStrWindow(8, 112, CSTR_BEACH_SHIP_FAR_FROM);
			WaitClickToContinue(96, 160);
		} else {
			ShowCStrWindow(8, 112, CSTR_AFTER_LONG_CHASE_SUN);
			WaitClickToContinue(96, 160);
		}
		break;
	case SEA_STRIKES:
		DrawPicture(152, 8, shipName + ANIM_PINNACE2);
		Setcolor(COLOR_FLAG, 0x777);
		ShowCStrWindow(8, 136, CSTR_APPROACH_ENEMY_SHIP_WHITE);
		WaitClickToContinue(96, 176);
		if (!fort) {
			CaptureShip(battle->enemyType, battle->enemyDamage, battle->enemyGuns + 1 & ~1);
			logType = LOG_SHIP_CAPTURED;
		}
		result = 1;
		break;
	}
	if (!fort)
		AddLogEntry(logType, shipName + (gEncounterShip[SR_NATION] << 4));
	if (gNearestTownDist < 12)
		gTownAlert += 24 - gNearestTownDist * 2;
	SetSceneMode(SCENE_SAILING);
	return result;
}

/*
 * The panel below the sea view: both ship types (or the fort), "guns, men"
 * and the other labels; works out where SeaBattleStep draws the numbers.
 * windPos, msgPos and textPos are where the wind line and the two message
 * lines go.
 */
DrawSeaBattlePanel(windPos, msgPos, textPos, fort)
Point *windPos, *msgPos, *textPos;
int fort;
{
	Rect rect;
	char str[32];

	rect.left = 0;
	rect.top = 147;
	rect.right = 319;
	rect.bottom = 199;
	FillRectColor(&rect, gThePort->bkColor);
	DrawWindowFrame(&rect, COLOR_BLACK);
	SetPt(windPos, 160, 160);
	FormatIndString(str, CSTL_SHIP_TYPES, ShipTypeName(gParty.ships[0]));
	MoveTo(14, 168);
	DrawCString(str);
	FormatIndString(str, CSTL_SHIP_TYPES, fort ? SHIP_NAME_FORT : ShipTypeName(gEncounterShip[SR_TYPE]));
	MoveTo(166, 168);
	DrawCString(str);
	FormatIndString(str, CSTL_SEA_BATTLE_LABELS, LABEL_GUNS_MEN);
	MoveTo(14, 176);
	DrawCString(str);
	MoveTo(166, 176);
	DrawCString(str);
	gSeaPanelLayout.playerCrewX = TextWidth(str, 0, strchr(str, ',') - str + 2) + 14;
	gSeaPanelLayout.enemyCrewX = gSeaPanelLayout.playerCrewX + 152;
	gSeaPanelLayout.playerSpeedX = 154 - CharWidth('0') * 2 - 24;
	gSeaPanelLayout.enemySpeedX = gSeaPanelLayout.playerSpeedX + 152;
	FormatIndString(str, CSTL_SEA_BATTLE_LABELS, LABEL_NO_DAMAGE);
	MoveTo(14, 184);
	DrawCString(str);
	MoveTo(166, 184);
	DrawCString(str);
	FormatIndString(str, CSTL_SEA_BATTLE_LABELS, LABEL_GUNS_LOADED);
	MoveTo(14, 192);
	DrawCString(str);
	if (!fort) {
		FormatIndString(str, CSTL_SEA_BATTLE_LABELS, LABEL_BATTLE_SAILS);
		MoveTo(166, 192);
		DrawCString(str);
	}
	SetPt(msgPos, 14, 192);
	SetPt(textPos, 166, 192);
}

/*
 * The damage lines (CSt#23: sail damage, lost a mast, hull leaking) of both
 * ships. Returns -1 when the player's flagship sinks, -2 when the enemy
 * does, else 0.
 */
DrawShipDamage(playerDamage, enemyDamage, playerPos, enemyPos)
int playerDamage, enemyDamage;
Point playerPos, enemyPos;
{
	int level;
	char text[32];
	Rect rect;

	level = playerDamage / 16 - 1;
	if (level >= 0) {
		FormatIndString(text, CSTL_SHIP_DAMAGE, level < 2 ? level : 2);
		MoveTo(playerPos.h, playerPos.v - 8);
		rect.left = playerPos.h;
		rect.right = 160;
		rect.top = playerPos.v - 14;
		rect.bottom = rect.top + 7;
		FillRectColor(&rect, gThePort->bkColor);
		DrawCString(text);
	}
	if (level >= 4)
		return SEA_PLAYER_SUNK;
	level = enemyDamage / 16 - 1;
	if (level >= 0) {
		FormatIndString(text, CSTL_SHIP_DAMAGE, level < 2 ? level : 2);
		MoveTo(enemyPos.h, enemyPos.v - 8);
		rect.left = enemyPos.h;
		rect.right = 305;
		rect.top = enemyPos.v - 14;
		rect.bottom = rect.top + 7;
		FillRectColor(&rect, gThePort->bkColor);
		DrawCString(text);
	}
	if (level >= 4)
		return SEA_ENEMY_SUNK;
	else
		return 0;
}

/*
 * "%s winds from the %s" (CSt#21 strength, CSt#22 direction) centred on
 * pos, and the wind indicator.
 */
DrawWindInfo(pos, strength, direction)
Point pos;
int strength, direction;
{
	char fmt[112];
	char word[16];
	Rect rect;
	Handle strengthText;
	Handle directionText;
	int width;
	int width1;
	int width2;

	rect.left = 20;
	rect.right = 300;
	rect.top = pos.v - 7;
	rect.bottom = rect.top + 8;
	FillRectColor(&rect, gThePort->bkColor);
	FormatIndString(word, CSTL_WIND_STRENGTH, strength);
	if (word[0] >= 'a' && word[0] <= 'z')
		word[0] -= 'a' - 'A';
	strengthText = FormatCString(FormatIndString(fmt, CSTL_SEA_BATTLE_LABELS, LABEL_WINDS), word);
	directionText = FormatCString(FormatIndString(fmt, CSTL_SEA_BATTLE_LABELS, LABEL_FROM),
	    FormatIndString(word, CSTL_COMPASS_POINTS, direction));
	HLock(strengthText);
	HLock(directionText);
	width1 = TextWidth(*strengthText, 0, strlen(*strengthText));
	width2 = TextWidth(*directionText, 0, strlen(*directionText));
	width = width1 + width2 + 4;
	MoveTo(pos.h - width / 2, pos.v);
	gThePort->fgColor = COLOR_BLUE;
	DrawCString(*strengthText);
	DisposeHandle(strengthText);
	DrawCString(" ");
	DrawCString(*directionText);
	gThePort->fgColor = COLOR_BLACK;
	DisposeHandle(directionText);
	DrawWindIndicator(direction);
}

/*
 * Shows what the engine reported (CSt#138: reloading, guns loaded, battle
 * or full sails, the damage, the wind) and passes an outcome on: the
 * damage check's, or the event itself when the battle ends.
 */
SeaBattleStatusMessage(event, battle, windPos, msgPos, textPos)
int event;
SeaBattleBlock *battle;
Point windPos, msgPos, textPos;
{
	int result;
	char label[256];
	Rect clearRect;

	result = 0;
	clearRect.left = msgPos.h;
	clearRect.right = 160;
	clearRect.top = msgPos.v - 6;
	clearRect.bottom = clearRect.top + 8;
	switch (event) {
	case SEA_FIRED:
		FormatIndString(label, CSTL_SEA_BATTLE_LABELS, LABEL_RELOADING);
		MoveTo(msgPos.h, msgPos.v);
		FillRectColor(&clearRect, gThePort->bkColor);
		DrawCString(label);
		break;
	case SEA_GUNS_LOADED:
		FormatIndString(label, CSTL_SEA_BATTLE_LABELS, LABEL_GUNS_LOADED);
		MoveTo(msgPos.h, msgPos.v);
		FillRectColor(&clearRect, gThePort->bkColor);
		DrawCString(label);
		break;
	case SEA_WIND:
		DrawWindInfo(windPos, battle->windStrength, battle->windDir / 16);
		break;
	case SEA_NUMBERS:
		result = DrawShipDamage(battle->playerDamage, battle->enemyDamage, msgPos, textPos);
		break;
	case SEA_SAILS_CHANGING:
		FormatIndString(label, CSTL_SEA_BATTLE_LABELS,
		    battle->playerSails == 1 ? LABEL_LOWERING_SAIL : LABEL_RAISING_SAIL);
		MoveTo(msgPos.h, msgPos.v);
		FillRectColor(&clearRect, gThePort->bkColor);
		DrawCString(label);
		break;
	case SEA_SAILS_SET:
		FormatIndString(label, CSTL_SEA_BATTLE_LABELS,
		    battle->playerSails == 1 ? LABEL_FULL_SAILS : LABEL_BATTLE_SAILS);
		MoveTo(msgPos.h, msgPos.v);
		FillRectColor(&clearRect, gThePort->bkColor);
		DrawCString(label);
		break;
	case SEA_ENEMY_SAILS:
		FormatIndString(label, CSTL_SEA_BATTLE_LABELS,
		    battle->enemySails == 1 ? LABEL_FULL_SAILS : LABEL_BATTLE_SAILS);
		MoveTo(textPos.h, textPos.v);
		clearRect.left = textPos.h;
		clearRect.right = clearRect.left + 130;
		FillRectColor(&clearRect, gThePort->bkColor);
		DrawCString(label);
		break;
	case 3:			/* not shown */
		break;
	default:
		result = event;
	}
	return result;
}

/*
 * Boarding: the fight on deck between the crews, set up from the battle's
 * damage. Returns Melee's result (1 won).
 */
Boarding(battle)
SeaBattleBlock *battle;
{
	char name[64];
	MeleeRecord rec;

	DrawPicture(48, 40, ANIM_BOARDING);
	if (gEncounterCaptain)
		FormatCaptainName(gEncounterCaptain, name);
	else
		FormatIndString(name, CSTL_SEA_BATTLE_LABELS, LABEL_ENEMY_CAPTAIN);
	ShowCStrWindowFormatted(24, 0, CSTR_TWO_SHIPS_CRASH_TOGETHER, name);
	WaitClickToContinue(96, 160);
	rec.menE = battle->enemyCrew;
	rec.moraleE = gEncounterShip[SR_QUALITY] - battle->enemyDamage / 16;
	rec.menP = gParty.crew - battle->crewElsewhere;
	rec.moraleP = 7 - battle->playerDamage / 16;
	if (gEncounterCaptain) {
		rec.nation = NATION_NONE;
		rec.opponent = gEncounterCaptain;
	} else {
		rec.nation = gEncounterShip[SR_NATION];
		rec.opponent = OPP_CAPTAIN;
	}
	rec.skill = gEncounterCaptain & CAPTAIN_MISSION ? 1 : (gEncounterCaptain & CAPTAIN_RANK) / 3;
	rec.mode = MELEE_CREW;
	return Melee(ANIM_DECK, &rec);
}

/*
 * Starts a sea battle: with more than one ship the player picks the
 * flagship; the wind's strength is random. A null block means a local one.
 * Has no return statement: the original discards SeaBattle's result with
 * (void), which leaves it in d0 sign-extended (the single ext.w after the
 * call), and the callers use that d0 as the battle's outcome.
 */
StartSeaBattle(battle, fort, level)
SeaBattleBlock *battle;
int fort, level;
{
	int pick;
	int swap;
	int wind;
	int men;
	int guns;
	char word[8];
	SeaBattleBlock block;
	Handle h;

	wind = (unsigned)XbiosRandom() % 3;
	if (gParty.shipCount > 1) {
		men = gParty.crew - gParty.shipCount * MEN_PER_SHIP + MEN_PER_SHIP;
#if FIX_BUGS && C_CODE
		/* fix for bug 2.6 (original_game_bugs.md), as InitBattleShips in seaeng.c: the flagship keeps one man */
		if (men < 1)
			men = gParty.crew > 0;
#endif
		guns = men / 4 > gParty.cannon ? gParty.cannon : men / 4;
		pick = ShowCStrMenuFormatted(24, 24, CSTR_WE_MEN_CANNON_READY, men, guns,
		    FormatIndString(word, CSTL_WIND_STRENGTH, wind), h = BuildShipListText(&gParty, 0));
		DisposeHandle(h);
		swap = gParty.ships[0];
		gParty.ships[0] = gParty.ships[pick];
		gParty.ships[pick] = swap;
	}
	(void)SeaBattle(battle ? battle : &block, fort, wind, level);
}
