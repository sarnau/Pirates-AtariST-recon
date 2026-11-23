/*
 * landbtl.c - the land assault on a town (module 6, 0x152B4-0x16ADF).
 *
 * LandBattle runs the battle of up to three pirate units (gLandUnits[1..3])
 * against the defenders (gLandUnits[4..7], the garrison among them) in
 * frames of LandBattleStep, and keeps the panel at the bottom of the screen
 * up to date.  SackTown follows a victory.
 */

#include <osbind.h>

typedef struct {
	int h, v;
} Point;

typedef struct {
	int left, top, right, bottom;	/* x first, unlike the Mac */
} Rect;

typedef struct {
	char *baseAddr;
	int rowBytes;
	Rect bounds;
} BitMap;

typedef struct {
	BitMap portBits;
	Point pnLoc;
	int fgColor;		/* pen / text colour */
	int bkColor;		/* background colour */
	unsigned mode;		/* bit 0: opaque text */
	Rect portRect;
} GrafPort;

typedef struct {
	unsigned char flags;
	unsigned char x, y;
	unsigned char nation;
	unsigned char forts, soldiers10, citizens100, gold1000;
	unsigned char prosperity;
	char attitude;
	unsigned char villainPresent;
	unsigned char daughter;
	char name[16];
} City;

typedef struct {
	unsigned char x, y;
	unsigned crew;
	unsigned char rest[24];
} Party;

typedef struct {
	char type;			/* < 0 once reached */
	unsigned char fromTown;
	char targetTown;
	unsigned char nation;
	char pirate;
} Mission;

/* a 7-byte ship record: type, nation, crew, guns, quality, gold, cargo
   (kept as bytes: MWC would pad a 7-byte struct to 8) */
#define SHIP_GOLD	5

/* the game's main tables; only the fields used here */
typedef struct {
	char speed[8][16];
	unsigned char aiManoeuvre[108];
	unsigned char unusedEC[12];
	unsigned char diplomacyVolatility, spanishEmbargo;
	unsigned char unusedFA[6];
	unsigned char nationShips[4][5][7];
	unsigned char treasureGalleon[7];
	unsigned char fortShip[7];
	char tileEffect[16];		/* terrain effect by tile char & 15 */
} MainTables;

/* a land battle unit */
typedef struct {
	int x;			/* 0..1279 (sprite x = x / 4 + 14, tile = x >> 5) */
	int y;			/* 0..607 */
	int men;		/* 0 = dead */
	int flags;		/* UNIT_... */
	int muskets;		/* muskets = men * muskets / 16 */
	int morale;		/* 0..79 */
	int targetX;		/* where it moves to; 0 = nowhere */
	int targetY;
} LandUnit;

/* LandUnit.flags */
#define UNIT_TYPE	0x07	/* pirates, infantry, fort garrison, cavalry */
#define UNIT_CAVALRY	0x04
#define UNIT_FORT	3
#define UNIT_MERGE	0x70	/* unit to join, << 4 */
#define UNIT_VISIBLE	0x80

/* the land battle's engine block */
typedef struct {
	int counter;
	int unused02;
	int selectedUnit;	/* the player unit steered (1-3) */
	int tileEffect;		/* terrain effect under the current unit */
	int speed;		/* speed of the current unit */
	int event;		/* EVENT_... */
	int panelMoraleSel;	/* morale of the selected unit (panel) */
	int frames;		/* frame counter */
	char unused10[4];
	int targetUnit;		/* enemy unit shown in the panel */
	int fireLatch;
	int aggressive;		/* the defenders attack */
	char unused1A[4];
	int scratch;
	int cx, cy, spread, tileBase;	/* used while setting up */
	int moved;		/* |dx| + |dy| this frame; -1 after firing */
	int panelMoraleEnemy;	/* morale of targetUnit (panel) */
	int queuedSound;	/* sound of the shot, 0xFF none */
	int cityOfs;		/* gCurrentCity - gEngineA5Base */
	int garrisonX, garrisonY;
	int explosion;		/* a shot was fired this frame */
	int fireButton;
	char unused38[6];
	int framesSinceShot;
	int tileEffectSel, lastTileSel;
	int tileEffectEnemy, lastTileEnemy;
	int musketsXP, musketsXE;	/* x of the musket numbers in the panel */
	char unused4C[10];
	int garrisonUnit;
	int unused58;
	int scratch2;
	int nearestDist, nearestUnit;	/* nearest target of the current unit */
	int tx;			/* the shooter / target x; in the census: 54 per visible player unit */
	int ty;			/* the shooter / target y; in the census: 54 per defender */
	int firepower;		/* strength * muskets / 16; in the census: player men */
	int strength;		/* men * morale / 80 (cavalry x4) */
	LandUnit unit;		/* work copy of the unit being processed */
	char unused78[8];
	int mainOfs;		/* the engine block's shared tail */
	int unused82;
	int spriteFrameOfs;
	int unitsOfs;
	int unused88;
	int resultOfs;
	char unused8C[4];
	int citiesOfs;
	int skill;
	int partyOfs;
	int hiddenSitesOfs;
	char unused98[8];
} LandBattleBlock;

/* LandBattleBlock.event */
#define EVENT_PLAYER_MORALE	1
#define EVENT_VICTORY		2
#define EVENT_DEFEAT		3
#define EVENT_ENEMY_MORALE	4
#define EVENT_TERRAIN		5

#define TERRAIN_CLEAR	0
#define TERRAIN_COVER	1
#define TERRAIN_WATER	3

#define SND_VOLLEY_DEFENDERS	22
#define SND_VOLLEY_PIRATES	23

#define MSPR_MEN	26	/* + frame, + 20 pirates, + 7 cavalry */
#define MSPR_BOAT	16
#define MSPR_FORT	36
#define MSPR_EXPLODE0	29

#define CSTL_MORALE		25
#define CSTL_QUANTITY		26
#define CSTL_LAND_BATTLE	141

#define CSTR_MEN_SCATTERED	317
#define CSTR_ONCE_PROUD_TOWN	319
#define CSTR_GOVERNOR_FLEES	320
#define CSTR_WARNING_PARTYS	321
#define CSTR_TREASURE_FLEET	312
#define CSTR_SILVER_TRAIN	313

#define RT_CSTR		0x43537472L	/* 'CStr' */
#define RT_ANIM		0x416E696DL	/* 'Anim' */
#define RT_MSPR		0x4D537072L	/* 'MSpr' */

#define ANIM_HAPPY	10
#define MISSION_RESCUE_SON	4
#define TRADE_PLUNDER	3
#define TEXT_NORMAL	9

#define ABS(v)		((v) < 0 ? -(v) : (v))
#define PTLONG(p)	(*(long *)&(p))	/* a Point as the long it is returned as */
#define A5OFS(p)	((long)(p) - (long)gEngineA5Base)

#define gLandUnits	gMoveHistory_gLandUnits
/* the unit record i (or at the byte offset i << 4) */
#define UNIT(i)		((char *)gLandUnits + ((i) << 4))

#define TILE(u)		gScreenTiles[(u).y >> 5][(u).x >> 5]

extern LandUnit gLandUnits[8];
extern char gScreenTiles[][40];
extern MainTables gMainTables;
/* The engines' A5 base 0x37D1C lies inside town.c's static gMerchantPictureVariants, so it
 * has no symbol of its own: it is reached as gParty - 0x2F4 (gParty is at 0x38010). */
#define gEngineA5Base ((char *)&gParty - 0x2F4)
extern GrafPort *gThePort;
extern City *gCurrentCity;
extern int gCurrentCityIndex, gCityNation;
extern Party gParty;
extern Mission gMission;
extern unsigned char gEngineResult;
extern unsigned char gTreasureFleetTown, gSilverTrainTown;
extern unsigned char gTreasureFleetRoutePos, gSilverTrainRoutePos;
extern char gReputation[];
extern char gFame;
extern int gTownAlert, gWrapWidth, gMouseKeysEnabled;
extern unsigned long gVblCount;
extern int gSpriteX[], gSpriteY[];
extern unsigned char gSpriteAttr[], gSpriteFrame[];

extern char *FormatIndString(), *strchr();
extern long GetSteeringInput();
extern unsigned XbiosRandom();
extern char CheckEvilSpaniardInTown();

/* the sprites of the battle */
static int gLandBattleSprites[6] = { 16, 26, 27, 46, 47, 36 };

/* the defenders' colour by nation */
static int gLandBattleNationColors[4] = { 0x067, 0x400, 0x004, 0x030 };

/*
 * The land battle at gCurrentCity.  Returns 1 for a victory, 0 for a
 * defeat (with a message unless the crew is gone).
 */
LandBattle(battle)
LandBattleBlock *battle;
{
	int result;
	int i;
	char text[32];
	Rect playerRect;
	Rect enemyRect;
	Rect terrainRect;

	result = -1;
	HideCursor();
	gThePort->fgColor = 0;
	gThePort->bkColor = 15;
	DrawLandBattlePanel(&battle->musketsXP);
	battle->cityOfs = A5OFS(gCurrentCity);
	playerRect.left = terrainRect.left = 72;
	enemyRect.left = 168;
	playerRect.right = enemyRect.left - 1;
	enemyRect.right = terrainRect.right = 304;
	playerRect.top = enemyRect.top = 178;
	playerRect.bottom = enemyRect.bottom = terrainRect.top = 186;
	terrainRect.bottom = 194;
	Setcolor(3, gLandBattleNationColors[gCurrentCity->nation]);
	SetSpriteClipRect(0, 0, 319, 155);
	ResetSprites();
	gThePort->mode = 1;
	for (i = 0; i < 6; i++)
		LoadResourceNoPurge(RT_MSPR, gLandBattleSprites[i]);
	for (i = 29; i <= 34; i++)
		LoadResourceNoPurge(RT_MSPR, i);
	InitSeaSparkles(18);

	while (result == -1) {
		gMouseKeysEnabled = 0;
		LandBattleStep(battle);
		gMouseKeysEnabled = 1;
		switch (gEngineResult) {
		case EVENT_PLAYER_MORALE:
			FillRectColor(&playerRect, gThePort->bkColor);
			MoveTo(72, 184);
			FormatIndString(text, CSTL_MORALE, battle->panelMoraleSel / 16);
			DrawCString(text);
			break;
		case EVENT_VICTORY:
			result = 1;
			gTownAlert += battle->frames / 99;
			ClearScreen();
			break;
		case EVENT_DEFEAT:
			result = 0;
			gTownAlert += battle->frames / 99;
			ClearScreen();
			ShowCursor();
			if (gParty.crew > 1) {
				ShowCStrWindowFormatted(24, 24, CSTR_MEN_SCATTERED,
					gCurrentCity->name);
				WaitClickToContinue(88, 160);
			}
			HideCursor();
			break;
		case EVENT_ENEMY_MORALE:
			FillRectColor(&enemyRect, gThePort->bkColor);
			MoveTo(168, 184);
			FormatIndString(text, CSTL_MORALE, battle->panelMoraleEnemy / 16);
			DrawCString(text);
			break;
		case EVENT_TERRAIN:
			FillRectColor(&terrainRect, gThePort->bkColor);
			MoveTo(72, 192);
			FormatIndString(text, CSTL_LAND_BATTLE, battle->tileEffectSel);
			DrawCString(text);
			MoveTo(168, 192);
			FormatIndString(text, CSTL_LAND_BATTLE, battle->tileEffectEnemy);
			DrawCString(text);
			break;
		}
	}

	StopSeaSparkles();
	gThePort->mode = 0;
	ShutdownSprites();
	for (i = 0; i < 6; i++)
		ReleaseResourceById(RT_MSPR, gLandBattleSprites[i]);
	for (i = 29; i <= 34; i++)
		ReleaseResourceById(RT_MSPR, i);
	gThePort->fgColor = TEXT_NORMAL;
	gThePort->bkColor = 6;
	ShowCursor();
	return result;
}

/*
 * The panel (0, 155)-(319, 199): pirate party / defenders, men and
 * muskets, morale, terrain.  Stores the x of the two musket numbers.
 */
DrawLandBattlePanel(musketsX)
int *musketsX;
{
	Rect rect;
	char label[32];

	rect.left = 0;
	rect.top = 155;
	rect.right = 319;
	rect.bottom = 199;
	FillRectColor(&rect, gThePort->bkColor);
	DrawWindowFrame(&rect, 0);
	MoveTo(72, 168);
	FormatIndString(label, CSTL_LAND_BATTLE, 6);
	DrawCString(label);
	MoveTo(168, 168);
	FormatIndString(label, CSTL_LAND_BATTLE, 7);
	DrawCString(label);
	FormatIndString(label, CSTL_LAND_BATTLE, 5);
	MoveTo(8, 176);
	DrawCString(label);
	MoveTo(168, 176);
	DrawCString(label);
	*musketsX = TextWidth(label, 0, strchr(label, ',') - label + 2) + 8;
	musketsX[1] = *musketsX + 160;
	MoveTo(8, 184);
	FormatIndString(label, CSTL_LAND_BATTLE, 9);
	DrawCString(label);
	MoveTo(72, 184);
	FormatIndString(label, CSTL_MORALE, 4);
	DrawCString(label);
	MoveTo(168, 184);
	DrawCString(label);
	MoveTo(8, 192);
	FormatIndString(label, CSTL_LAND_BATTLE, 8);
	DrawCString(label);
}

/*
 * The sack of gCurrentCity after a victory: the plunder (more when the
 * treasure fleet or the silver train is in town), the losses of the town,
 * maybe a new governor of the player's choice; then the trade screen.
 */
SackTown()
{
	int i;
	int n;
	char quantity[16];
	int prices[5];
	unsigned loot[5];
	unsigned garrison;

	if (gCurrentCity->prosperity > 20)
		gCurrentCity->prosperity -= 20;
	else
		gCurrentCity->prosperity = 0;
	gCurrentCity->flags |= 0x80;
	PreloadResource(RT_ANIM, ANIM_HAPPY);
	PreloadResource(RT_CSTR, CSTR_ONCE_PROUD_TOWN);
	PreloadResource(RT_CSTR, CSTR_WARNING_PARTYS);
	SelectSound(2, XbiosRandom() & 7);
	DrawPicture(88, 80, ANIM_HAPPY);
	ShowCStrWindowFormatted(16, 8, CSTR_ONCE_PROUD_TOWN, gCurrentCity->name);
	PlaySelectedSound(-1, -1);
	WaitClickToContinue(80, 160);
	if (gMission.type == MISSION_RESCUE_SON && gMission.targetTown == gCurrentCityIndex)
		MissionReached();
	if (gTownAlert >= 12) {
		n = (gTownAlert - 12) / 15 < 2 ? (gTownAlert - 12) / 15 : 2;
		if (n >= 0) {
			ShowCStrWindowFormatted(16, 32, CSTR_WARNING_PARTYS,
				FormatIndString(quantity, CSTL_QUANTITY, n));
			WaitClickToContinue(80, 160);
		}
	}
	(void)CheckEvilSpaniardInTown();
	for (i = 1; i < 5; i++) {
		loot[i] = gCurrentCity->prosperity
			? XbiosRandom() % gCurrentCity->prosperity : 0;
		prices[i] = 0;
	}
	loot[0] = (unsigned long)gCurrentCity->gold1000 * 1500 / (gTownAlert + 15);
	prices[0] = 0;
	if (gCurrentCityIndex == gTreasureFleetTown) {
		gTreasureFleetTown = 0xFF;
		AddLogEntry(24, 0);
		gWrapWidth = 144;
		ShowCStrWindow(40, 80, CSTR_TREASURE_FLEET);
		WaitClickToContinue(80, 160);
		loot[0] += gMainTables.treasureGalleon[SHIP_GOLD] * 20;
		gTreasureFleetRoutePos = 16;
	}
	if (gCurrentCityIndex == gSilverTrainTown) {
		gSilverTrainTown = 0xFF;
		AddLogEntry(25, 0);
		gWrapWidth = 240;
		ShowCStrWindow(32, 80, CSTR_SILVER_TRAIN);
		WaitClickToContinue(80, 160);
		loot[0] += gMainTables.treasureGalleon[SHIP_GOLD] * 20;
		gSilverTrainRoutePos = 16;
	}
	n = loot[0] / 50;
	if (gCurrentCity->gold1000 < n)
		gCurrentCity->gold1000 = 0;
	else
		gCurrentCity->gold1000 -= n;
	if (gCurrentCity->prosperity < 20)
		gCurrentCity->prosperity = 0;
	else
		gCurrentCity->prosperity -= 20;
	ApplyRepChange(-1);
	if (loot[0] > 99) {
		ApplyRepChange(-2);
		gFame += 2;
	}
	gCurrentCity->attitude -= 3;
	garrison = gCurrentCity->citizens100 * 10;
	garrison += garrison ? XbiosRandom() % garrison : 0;
	if (gParty.crew >= garrison) {
		n = ShowCStrMenu(24, 24, CSTR_GOVERNOR_FLEES);
		gCurrentCity->nation = n;
		gCurrentCity->attitude = 2;
		gCurrentCity->daughter = XbiosRandom() & 15;
		if (n != gCityNation) {
			gReputation[n] += 3;
			ApplyRepChange(-2);
			gCityNation = n;
		}
		AddLogEntry(22, gCurrentCityIndex << 2 | n);
	} else
		AddLogEntry(3, gCurrentCityIndex);
	loot[4] = gCurrentCity->forts * 6;
	TradeScreen(TRADE_PLUNDER, loot, prices);
	StopCurrentSound();
}

/*
 * Runs frames of the battle (one per 15 VBLs) until an event is set:
 * the census every 16 frames (no defenders: victory; fewer than 2 men or
 * 1000 frames without a shot: defeat), the fire button cycling the
 * selected unit, then for each unit its movement (steered, or towards its
 * target), terrain and sprite, its shot at the nearest enemy within 128
 * and, for the defenders, the choice to attack, hold or fall back.  At the
 * end the survivors go back to gParty and the town.
 */
LandBattleStep(battle)
register LandBattleBlock *battle;
{
	register int i;
	register int k;
	register int t;
	int last;
	Point steer;
	char *slot;
	unsigned long deadline;
	char savedAttr[8];

	do {
		deadline = gVblCount + 15;
		battle->event = 0;
		battle->queuedSound = 0xFF;
		if (!battle->frames)
			LandBattleInitSelection(battle);
		if (!(battle->frames & 15)) {
			battle->tx = battle->ty = battle->firepower = 0;
			for (i = 1; i <= 7; i++) {
				BlockMove(UNIT(i), &battle->unit, 16L);
				if (battle->unit.flags > 0)
					if (!(i & 4)) {
						battle->firepower += battle->unit.men;
						if (battle->unit.flags & UNIT_VISIBLE)
							battle->tx += 54;
					} else
						battle->ty += 54;
			}
			if (!battle->ty)
				battle->event = EVENT_VICTORY;
			if (battle->firepower <= 1)
				battle->event = EVENT_DEFEAT;
			if (!(battle->frames & 63)) {
				battle->aggressive = battle->ty - battle->tx / 2 > 0;
				if (battle->framesSinceShot > 999)
					battle->event = EVENT_DEFEAT;
			}
		}
		battle->frames++;
		battle->framesSinceShot++;
		PTLONG(steer) = GetSteeringInput(3);
		battle->fireButton = IsFireButton();
		if (!battle->fireLatch && battle->fireButton > 0) {
			for (k = 7; k > 0; k--) {
				t = battle->selectedUnit + 1 & 3;
				if (!t)
					t = 1;
				battle->selectedUnit = t;
				BlockMove(UNIT(t), &battle->unit, 16L);
				if (battle->unit.flags)
					break;
			}
			battle->event = EVENT_PLAYER_MORALE;
			battle->fireLatch = 1;
		}
		if (battle->fireLatch > 0)
			battle->fireLatch = battle->fireButton;
		battle->explosion = 0;

		for (i = 1; i <= 7; i++) {
			slot = UNIT(i);
			BlockMove(slot, &battle->unit, 16L);
			if (!battle->unit.flags) {
				gSpriteY[i] = 0;
				continue;
			} else {	/* the else after continue places the loop's increment here */
				t = TILE(battle->unit);
				battle->tileEffect = gMainTables.tileEffect[t & 15];
				if (battle->tileEffect != TERRAIN_COVER)
					battle->unit.flags |= UNIT_VISIBLE;
				t = battle->tileEffect + 1;
				if (i & 4)
					t &= 3;
				battle->speed = 9 / (t + 2) * 2;
				if (!battle->tileEffect)
					battle->speed += battle->unit.flags & UNIT_CAVALRY;
				if (battle->unit.morale > 16)
					battle->speed += battle->speed / 2;
				battle->moved = 0;
				if ((battle->selectedUnit == i) + battle->fireButton
				    - battle->unit.targetX - (i & 4) > 0) {
					/* the selected unit, steered by the player */
					PTLONG(steer) = GetSteeringInput(3);
					battle->moved = ABS(steer.h);
					battle->unit.x += battle->speed * steer.h / 2;
					battle->moved += ABS(steer.v);
					battle->unit.y += battle->speed * steer.v / 2;
					gSpriteAttr[i] |= 0x10;
				} else if (battle->unit.targetX > 0) {
					/* on its way to its target */
					t = Atan2(battle->unit.targetX - battle->unit.x,
						battle->unit.targetY - battle->unit.y);
					battle->scratch = t / 2 - (i & 1) * 16 + 8;
					battle->unit.x += SinMulThunk(battle->scratch, battle->speed) / 2;
					battle->unit.y += CosMul(battle->scratch, battle->speed) / 2;
					if (ABS(battle->unit.targetX - battle->unit.x)
					  + ABS(battle->unit.targetY - battle->unit.y) < 16) {
						battle->unit.targetX = 0;
						if ((battle->unit.flags & UNIT_MERGE) > 0) {
							/* arrived: joins the unit it was sent to */
							t = battle->unit.men;
							k = battle->unit.flags & UNIT_MERGE;
							battle->unit.men = 0;
							battle->unit.flags = 0;
							BlockMove(&battle->unit, slot, 16L);
							BlockMove((char *)gLandUnits + k, &battle->unit, 16L);
							battle->unit.men += t;
							BlockMove(&battle->unit, (char *)gLandUnits + k, 16L);
							continue;
						}
					}
				}
				if (battle->unit.x < 0 || battle->unit.x > 1279
				 || battle->unit.y < 0 || battle->unit.y > 607) {
					/* left the field */
					battle->unit.flags = 0;
					BlockMove(&battle->unit, slot, 16L);
					continue;
				}
				if (!IsFireButton(0))
					battle->fireLatch = 0;

				/* the sprite */
				t = (battle->unit.flags & UNIT_VISIBLE) + (i & 4 ^ 4);
				if (battle->unit.flags == UNIT_FORT) {
					t++;
					battle->unit.flags |= UNIT_VISIBLE;
				}
				if (t > 0) {
					gSpriteX[i] = (battle->unit.x >> 2) + 14;
					gSpriteY[i] = (battle->unit.y >> 2) + 40;
					t = MSPR_MEN;
					if ((i & 4) + battle->moved > 0)
						t += battle->frames & 1;
					if (i < 4)
						t += 20;
					if ((battle->unit.flags & UNIT_CAVALRY) > 0)
						t += 7;
					if (battle->tileEffect == TERRAIN_WATER && (i & 4) > 0)
						t = MSPR_BOAT;
					if ((i & 4) > 0) {
						if ((battle->unit.flags & UNIT_TYPE) == UNIT_FORT)
							t = MSPR_FORT;
					} else if (battle->selectedUnit == i)
						gSpriteAttr[i] |= 8;
					gSpriteFrame[i] = t;
				} else
					gSpriteX[i] = 0;

				/* every 32 frames: hidden again, morale recovers */
				if ((battle->frames & 31) == i) {
					battle->unit.flags &= 0x7F;
					t = battle->unit.morale;
					battle->unit.morale += 3;
					if (battle->unit.morale > 79)
						battle->unit.morale = 79;
					if ((battle->unit.morale & 15) != (t & 15)
					 && i == battle->selectedUnit)
						battle->event = EVENT_PLAYER_MORALE;
				}
				BlockMove(&battle->unit, slot, 16L);
				if (i * 2 != (battle->frames & 15))
					continue;

				/* every 16 frames: the nearest enemy, and a shot at it */
				battle->tx = battle->unit.x;
				battle->ty = battle->unit.y;
				t = (long)battle->unit.men * battle->unit.morale / 80;
				if ((battle->unit.flags & UNIT_TYPE) == UNIT_CAVALRY)
					t <<= 2;
				battle->strength = t;
				battle->firepower = (long)t * battle->unit.muskets >> 4;
				battle->nearestDist = 9999;
				battle->nearestUnit = 0;
				for (k = i & 4 ? 1 : 4, last = k | 3; k <= last; k++) {
					BlockMove(UNIT(k), &battle->unit, 16L);
					if (battle->unit.flags > 0) {
						battle->scratch = ABS(battle->unit.x - battle->tx);
						t = ABS(battle->unit.y - battle->ty);
						battle->scratch = battle->scratch < t
							? battle->scratch / 2 + t : t / 2 + battle->scratch;
						if (!(battle->unit.flags & UNIT_VISIBLE) && battle->scratch > 31)
							battle->scratch = 9999;
						if (battle->nearestDist > battle->scratch) {
							battle->nearestDist = battle->scratch;
							battle->nearestUnit = k;
						}
					}
				}
				if (i == battle->selectedUnit && battle->nearestUnit > 0)
					battle->targetUnit = battle->nearestUnit;
				BlockMove(UNIT(battle->nearestUnit), &battle->unit, 16L);
				if (battle->nearestDist < 128 && !((battle->nearestDist >> 5) * battle->moved)) {
					/* fire */
					battle->moved = -1;
					battle->framesSinceShot = 0;
					gSpriteX[0] = (battle->unit.x >> 2) + 14;
					gSpriteY[0] = (battle->unit.y >> 2) + 40;
					battle->explosion = 1;
					gEngineResult = battle->scratch = !(i & 4);
					battle->queuedSound = gEngineResult
						? SND_VOLLEY_PIRATES : SND_VOLLEY_DEFENDERS;
					PlaySound(battle->queuedSound);
					t = TILE(battle->unit);
					battle->tileEffect = gMainTables.tileEffect[t & 15];
					if (battle->nearestDist < 32) {
						battle->nearestDist = 31;
						battle->firepower = battle->strength;
					}
					t = battle->firepower * 32;
					if (battle->tileEffect == TERRAIN_COVER)
						t >>= 1;
					if (battle->tileEffect == TERRAIN_WATER)
						t <<= 1;
					if ((battle->unit.flags & UNIT_TYPE) == UNIT_FORT) {
						t >>= 2;
						if (battle->nearestDist < 32)
							battle->event = EVENT_VICTORY;
					}
					battle->scratch = battle->nearestDist && (t + 16) / battle->nearestDist
						? XbiosRandom() % ((t + 16) / battle->nearestDist) : 0;
					t = battle->unit.men - ((battle->scratch >> 1) + 1);
					if (t < 0)
						t = 0;
					if (t > 999)
						t = 999;
					battle->unit.men = t;
					t = battle->unit.men
						? battle->unit.morale - (battle->scratch << 7) / battle->unit.men : 0;
					if (t < 0)
						t = 0;
					if (t > 255)
						t = 255;
					if (!(battle->unit.morale = t))
						battle->unit.men -= battle->unit.men >> 3;
					if (battle->nearestUnit == battle->selectedUnit)
						battle->event = EVENT_PLAYER_MORALE;
					if (!battle->unit.men && (battle->unit.flags & UNIT_TYPE) != UNIT_FORT)
						battle->unit.flags = 0;
					BlockMove(&battle->unit, UNIT(battle->nearestUnit), 16L);
				}
				battle->tx = battle->unit.x;
				battle->ty = battle->unit.y;
				battle->strength = battle->unit.men;
				battle->firepower = battle->unit.men * battle->unit.muskets >> 4;
				t = TILE(battle->unit);
				battle->tileEffect = gMainTables.tileEffect[t & 15];
				BlockMove(slot, &battle->unit, 16L);

				/* the defenders: attack, hold or fall back */
				if ((i & 4) > 0) {
					battle->unit.targetX = 0;
					if (battle->nearestUnit > 0)
						if ((battle->unit.flags & UNIT_TYPE) != UNIT_FORT) {
							battle->scratch = ((battle->unit.flags & UNIT_CAVALRY) > 0) + 1;
							t = battle->unit.men;
							if ((battle->unit.flags & UNIT_TYPE) == UNIT_CAVALRY)
								t <<= 1;
							if (battle->strength * 2 < t)
								battle->scratch = -1;
							if ((battle->unit.flags & UNIT_TYPE) != UNIT_CAVALRY) {
								t = (battle->unit.men * battle->unit.muskets >> 4)
									* battle->unit.morale / 65;
								if (battle->tileEffect == TERRAIN_COVER)
									t >>= 1;
								if ((battle->scratch2 = t) < battle->firepower)
									battle->scratch = 2;
							}
							if (!battle->aggressive)
								battle->scratch = 99;
							if (battle->nearestDist >> 6 > battle->scratch) {
								battle->unit.targetX = battle->tx;
								battle->unit.targetY = battle->ty;
							} else if (battle->nearestDist >> 6 == battle->scratch)
								battle->unit.targetX = 0;
							else {
								battle->unit.targetX = battle->garrisonX;
								battle->unit.targetY = battle->garrisonY;
								battle->unit.flags = (battle->unit.flags & 0x8F)
									+ (battle->garrisonUnit << 4);
							}
						} else {
							battle->garrisonX = battle->unit.x;
							battle->garrisonY = battle->unit.y;
							battle->garrisonUnit = i;
						}
				}
				/* low morale: run away from the enemy */
				if (battle->unit.morale < 16 && battle->nearestDist < 100
				 && (battle->unit.flags & UNIT_TYPE) != UNIT_FORT) {
					battle->unit.targetX = battle->unit.x + battle->unit.x - battle->tx;
					battle->unit.targetY = battle->unit.y + battle->unit.y - battle->ty;
					battle->unit.flags &= UNIT_TYPE;
				}
				if (battle->moved < 0)
					battle->unit.flags |= UNIT_VISIBLE;
				BlockMove(&battle->unit, slot, 16L);
			}
		}

		if (battle->explosion > 0) {
			BlockMove(gSpriteAttr, savedAttr, 8L);
			for (i = 0; i <= 3; i++) {
				gSpriteFrame[0] = i + MSPR_EXPLODE0;
				AnimateSprites();
				BlockMove(savedAttr, gSpriteAttr, 8L);
			}
		}
		gSpriteX[0] = 0;
		UpdateLandBattlePanel(battle);
		AnimateSprites();
		while (gVblCount < deadline)
			;
	} while (!battle->event);

	if (battle->event > 1) {
		t = 0;
		for (i = 1; i <= 3; i++) {
			BlockMove(UNIT(i), &battle->unit, 16L);
			t += battle->unit.men;
		}
		if (t <= 0)
			t = 1;
		gParty.crew = t;
		t = 0;
		for (i = 4; i <= 7; i++) {
			BlockMove(UNIT(i), &battle->unit, 16L);
			t += battle->unit.men;
		}
		gCurrentCity->soldiers10 = t / 10;
	}
	gEngineResult = battle->event;
}

/*
 * The panel, every frame: men and muskets of the selected unit and of
 * targetUnit, their morale and terrain (events 4 and 5 when they change).
 */
UpdateLandBattlePanel(battle)
register LandBattleBlock *battle;
{
	BlockMove(UNIT(battle->selectedUnit), &battle->unit, 16L);
	MoveTo(8, 176);
	DrawNumberPadded(battle->unit.men, 3);
	MoveTo(battle->musketsXP, 176);
	DrawNumberPadded(battle->unit.muskets * battle->unit.men >> 4, 3);
	battle->tileEffect = TILE(battle->unit);
	battle->tileEffectSel = gMainTables.tileEffect[battle->tileEffect & 15];
	if (battle->tileEffect != battle->lastTileSel) {
		battle->event = EVENT_TERRAIN;
		battle->lastTileSel = battle->tileEffect;
	}
	battle->panelMoraleSel = battle->unit.morale;

	BlockMove(UNIT(battle->targetUnit), &battle->unit, 16L);
	MoveTo(168, 176);
	DrawNumberPadded(battle->unit.men, 3);
	MoveTo(battle->musketsXE, 176);
	DrawNumberPadded(battle->unit.muskets * battle->unit.men >> 4, 3);
	if (battle->panelMoraleEnemy >> 4 != battle->unit.morale >> 4)
		battle->event = EVENT_ENEMY_MORALE;
	battle->panelMoraleEnemy = battle->unit.morale;
	battle->tileEffect = TILE(battle->unit);
	battle->tileEffectEnemy = gMainTables.tileEffect[battle->tileEffect & 15];
	if (battle->tileEffect != battle->lastTileEnemy) {
		battle->event = EVENT_TERRAIN;
		battle->lastTileEnemy = battle->tileEffect;
	}
}

/* The first frame: player unit 1 and enemy unit 4 selected, the garrison at unit 4. */
LandBattleInitSelection(battle)
register LandBattleBlock *battle;
{
	battle->selectedUnit = 1;
	battle->targetUnit = 4;
	BlockMove(&gLandUnits[4], &battle->unit, 16L);
	battle->garrisonX = battle->unit.x;
	battle->garrisonY = battle->unit.y;
}
