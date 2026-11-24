/*
 * landbtl.c - the land assault on a town (module 6, 0x152B4-0x16ADF).
 *
 * LandBattle runs the battle of up to three pirate units (gLandUnits[1..3])
 * against the defenders (gLandUnits[4..7], the garrison among them) in
 * frames of LandBattleStep, and keeps the panel at the bottom of the screen
 * up to date.  SackTown follows a victory.
 */

#include <osbind.h>
#include "pirates.h"

/* LandBattleBlock.event */
#define EVENT_PLAYER_MORALE	1
#define EVENT_VICTORY		2
#define EVENT_DEFEAT		3
#define EVENT_ENEMY_MORALE	4
#define EVENT_TERRAIN		5

/* MainTables.tileEffect: the terrain effect of a tile */
#define EFFECT_CLEAR	0
#define EFFECT_COVER	1
#define EFFECT_WATER	3

#define MSPR_BOAT	16
#define MSPR_MEN26	26	/* + frame, + MEN_PIRATES, + MEN_CAVALRY */
#define MEN_PIRATES	20	/* the pirates' figures */
#define MEN_CAVALRY	7	/* the cavalry's figures */
#define MSPR_CAVALRY1	34	/* the cavalry's second frame (MSPR_MEN26 + MEN_CAVALRY + frame) */

/* gSpriteAttr bits (sprite.c's ATTR_FRAME, ATTACH_WAKE) */
#define SPRITE_FRAMED	0x08	/* the selected unit */
#define SPRITE_ARROW	0x10	/* the small direction arrow: the unit steered */

/* CSt#141 (CSTL_LAND_BATTLE_LABELS): the terrain effects 0.. first */
#define LABEL_MEN_MUSKETS	5	/* "men, muskets" (up to the comma) */
#define LABEL_PIRATES		6
#define LABEL_DEFENDERS		7
#define LABEL_TERRAIN		8
#define LABEL_MORALE		9

#define MORALE_STRONG	4	/* CSt#25 (CSTL_MORALE): "Strong", the label at the start */

#define DEFENDER_COLOR	3	/* the palette entry set to the defenders' nation colour */

#define CSTR_MEN_SCATTERED_EXHAUSTED_ATTACK	317
#define CSTR_ONCE_PROUD_TOWN_MERCY	319
#define CSTR_LOCAL_GOVERNOR_FLEES_SIGHT	320
#define CSTR_TOWN_HAD_WARNING_PARTYS	321
#define CSTR_CAPTURED_ROYAL_SPANISH_TREASURE	312
#define CSTR_CAPTURED_SILVER_TRAIN_BEARING	313

/* gLandUnits[1..3] are the player's units, [4..7] the defenders: bit 2 of the index */
#define LAST_PLAYER_UNIT	3
#define FIRST_DEFENDER	4
#define LAST_UNIT	7

/* the unit record i (or at the byte offset i << 4) */
#define UNIT(i)		((char *)gLandUnits + ((i) << 4))

#define TILE(u)		gScreenTiles[(u).y >> 5][(u).x >> 5]

extern char CheckEvilSpaniardInTown();

/* the sprites of the battle */
static int gLandBattleSprites[6] = {
	MSPR_BOAT, MSPR_MEN26, MSPR_MEN26 + 1, MSPR_MEN26 + MEN_PIRATES, MSPR_MEN26 + MEN_PIRATES + 1, MSPR_FORT
};

/* the defenders' colour by nation */
static int gLandBattleNationColors[NUM_NATIONS] = { 0x067, 0x400, 0x004, 0x030 };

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
	gThePort->fgColor = COLOR_BLACK;
	gThePort->bkColor = COLOR_WHITE;
	DrawLandBattlePanel(&battle->musketsXP);
	battle->cityOfs = A5OFS(gCurrentCity);
	playerRect.left = terrainRect.left = 72;
	enemyRect.left = 168;
	playerRect.right = enemyRect.left - 1;
	enemyRect.right = terrainRect.right = 304;
	playerRect.top = enemyRect.top = 178;
	playerRect.bottom = enemyRect.bottom = terrainRect.top = 186;
	terrainRect.bottom = 194;
	Setcolor(DEFENDER_COLOR, gLandBattleNationColors[gCurrentCity->nation]);
	SetSpriteClipRect(0, 0, 319, 155);
	ResetSprites();
	gThePort->mode = MODE_OPAQUE;
	for (i = 0; i < 6; i++)
		LoadResourceNoPurge(RT_MSPR, gLandBattleSprites[i]);
	for (i = MSPR_EXPLODE0; i <= MSPR_CAVALRY1; i++)
		LoadResourceNoPurge(RT_MSPR, i);
	InitSeaSparkles(18);

	while (result == -1) {
		gMouseKeysEnabled = 0;
		LandBattleStep(battle);
		gMouseKeysEnabled = 1;
		switch (gEngineResult.code) {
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
				ShowCStrWindowFormatted(24, 24, CSTR_MEN_SCATTERED_EXHAUSTED_ATTACK,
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
			FormatIndString(text, CSTL_LAND_BATTLE_LABELS, battle->tileEffectSel);
			DrawCString(text);
			MoveTo(168, 192);
			FormatIndString(text, CSTL_LAND_BATTLE_LABELS, battle->tileEffectEnemy);
			DrawCString(text);
			break;
		}
	}

	StopSeaSparkles();
	gThePort->mode = MODE_NORMAL;
	ShutdownSprites();
	for (i = 0; i < 6; i++)
		ReleaseResourceById(RT_MSPR, gLandBattleSprites[i]);
	for (i = MSPR_EXPLODE0; i <= MSPR_CAVALRY1; i++)
		ReleaseResourceById(RT_MSPR, i);
	gThePort->fgColor = COLOR_TEXT;
	gThePort->bkColor = COLOR_BACKGROUND;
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
	DrawWindowFrame(&rect, COLOR_BLACK);
	MoveTo(72, 168);
	FormatIndString(label, CSTL_LAND_BATTLE_LABELS, LABEL_PIRATES);
	DrawCString(label);
	MoveTo(168, 168);
	FormatIndString(label, CSTL_LAND_BATTLE_LABELS, LABEL_DEFENDERS);
	DrawCString(label);
	FormatIndString(label, CSTL_LAND_BATTLE_LABELS, LABEL_MEN_MUSKETS);
	MoveTo(8, 176);
	DrawCString(label);
	MoveTo(168, 176);
	DrawCString(label);
	*musketsX = TextWidth(label, 0, strchr(label, ',') - label + 2) + 8;
	musketsX[1] = *musketsX + 160;
	MoveTo(8, 184);
	FormatIndString(label, CSTL_LAND_BATTLE_LABELS, LABEL_MORALE);
	DrawCString(label);
	MoveTo(72, 184);
	FormatIndString(label, CSTL_MORALE, MORALE_STRONG);
	DrawCString(label);
	MoveTo(168, 184);
	DrawCString(label);
	MoveTo(8, 192);
	FormatIndString(label, CSTL_LAND_BATTLE_LABELS, LABEL_TERRAIN);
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
	int prices[NUM_TRADE_ROWS];
	unsigned loot[NUM_TRADE_ROWS];
	unsigned garrison;

	if (gCurrentCity->prosperity > 20)
		gCurrentCity->prosperity -= 20;
	else
		gCurrentCity->prosperity = 0;
	gCurrentCity->flags |= CITY_KNOWN;
	PreloadResource(RT_ANIM, ANIM_HAPPY);
	PreloadResource(RT_CSTR, CSTR_ONCE_PROUD_TOWN_MERCY);
	PreloadResource(RT_CSTR, CSTR_TOWN_HAD_WARNING_PARTYS);
	SelectSound(TUNE_GROUP_GOOD_NEWS, XbiosRandom() & 7);
	DrawPicture(88, 80, ANIM_HAPPY);
	ShowCStrWindowFormatted(16, 8, CSTR_ONCE_PROUD_TOWN_MERCY, gCurrentCity->name);
	PlaySelectedSound(TUNE_GROUP_KEEP, -1);
	WaitClickToContinue(80, 160);
	if (gMission.type == MISSION_RESCUE_SON && gMission.targetTown == gCurrentCityIndex)
		MissionReached();
	if (gTownAlert >= 12) {
		n = (gTownAlert - 12) / 15 < 2 ? (gTownAlert - 12) / 15 : 2;
		if (n >= 0) {
			ShowCStrWindowFormatted(16, 32, CSTR_TOWN_HAD_WARNING_PARTYS,
				FormatIndString(quantity, CSTL_QUANTITY, n));
			WaitClickToContinue(80, 160);
		}
	}
	(void)CheckEvilSpaniardInTown();
	for (i = ROW_FOOD; i < NUM_TRADE_ROWS; i++) {
		loot[i] = gCurrentCity->prosperity
			? XbiosRandom() % gCurrentCity->prosperity : 0;
		prices[i] = 0;
	}
	loot[ROW_GOLD] = (unsigned long)gCurrentCity->gold1000 * 1500 / (gTownAlert + 15);
	prices[ROW_GOLD] = 0;
	if (gCurrentCityIndex == gTreasureFleetTown) {
		gTreasureFleetTown = ROUTE_AWAY;
		AddLogEntry(LOG_FLEET_CAPTURED, 0);
		gWrapWidth = 144;
		ShowCStrWindow(40, 80, CSTR_CAPTURED_ROYAL_SPANISH_TREASURE);
		WaitClickToContinue(80, 160);
		loot[ROW_GOLD] += gMainTables.treasureGalleon[SR_GOLD] * 20;
		gTreasureFleetRoutePos = 16;	/* past the end of the route */
	}
	if (gCurrentCityIndex == gSilverTrainTown) {
		gSilverTrainTown = ROUTE_AWAY;
		AddLogEntry(LOG_TRAIN_CAPTURED, 0);
		gWrapWidth = 240;
		ShowCStrWindow(32, 80, CSTR_CAPTURED_SILVER_TRAIN_BEARING);
		WaitClickToContinue(80, 160);
		loot[ROW_GOLD] += gMainTables.treasureGalleon[SR_GOLD] * 20;
		gSilverTrainRoutePos = 16;	/* past the end of the route */
	}
	n = loot[ROW_GOLD] / 50;
	if (gCurrentCity->gold1000 < n)
		gCurrentCity->gold1000 = 0;
	else
		gCurrentCity->gold1000 -= n;
	if (gCurrentCity->prosperity < 20)
		gCurrentCity->prosperity = 0;
	else
		gCurrentCity->prosperity -= 20;
	ApplyRepChange(-1);
	if (loot[ROW_GOLD] > 99) {
		ApplyRepChange(-2);
		gFame += 2;
	}
	gCurrentCity->attitude -= 3;
	garrison = gCurrentCity->citizens100 * 10;
	garrison += garrison ? XbiosRandom() % garrison : 0;
	if (gParty.crew >= garrison) {
		n = ShowCStrMenu(24, 24, CSTR_LOCAL_GOVERNOR_FLEES_SIGHT);
		gCurrentCity->nation = n;
		gCurrentCity->attitude = 2;
		gCurrentCity->daughter = XbiosRandom() & 15;
		if (n != gCityNation) {
			gReputation[n] += 3;
			ApplyRepChange(-2);
			gCityNation = n;
		}
		AddLogEntry(LOG_TOWN_CAPTURED, gCurrentCityIndex << 2 | n);
	} else
		AddLogEntry(LOG_PLUNDERED, gCurrentCityIndex);
	loot[ROW_CANNON] = gCurrentCity->forts * 6;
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
#if FIX_BUGS
	long power;
#endif

	do {
		deadline = gVblCount + 15;
		battle->event = 0;
		battle->queuedSound = SND_NONE;
		if (!battle->frames)
			LandBattleInitSelection(battle);
		if (!(battle->frames & 15)) {
			battle->tx = battle->ty = battle->firepower = 0;
			for (i = 1; i <= LAST_UNIT; i++) {
				BlockMove(UNIT(i), &battle->unit, (long)sizeof(LandUnit));
				if (battle->unit.flags > 0)
					if (!(i & FIRST_DEFENDER)) {
						battle->firepower += battle->unit.men;
						if (battle->unit.flags & LU_VISIBLE)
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
		PTLONG(steer) = GetSteeringInput(STEER_MODE_ZONE);
		battle->fireButton = IsFireButton();
		if (!battle->fireLatch && battle->fireButton > 0) {
			for (k = 7; k > 0; k--) {
				t = battle->selectedUnit + 1 & 3;
				if (!t)
					t = 1;
				battle->selectedUnit = t;
				BlockMove(UNIT(t), &battle->unit, (long)sizeof(LandUnit));
				if (battle->unit.flags)
					break;
			}
			battle->event = EVENT_PLAYER_MORALE;
			battle->fireLatch = 1;
		}
		if (battle->fireLatch > 0)
			battle->fireLatch = battle->fireButton;
		battle->explosion = 0;

		for (i = 1; i <= LAST_UNIT; i++) {
			slot = UNIT(i);
			BlockMove(slot, &battle->unit, (long)sizeof(LandUnit));
			if (!battle->unit.flags) {
				gSpriteY[i] = 0;
				continue;
			} else {	/* the else after continue places the loop's increment here */
				t = TILE(battle->unit);
				battle->tileEffect = gMainTables.tileEffect[t & 15];
				if (battle->tileEffect != EFFECT_COVER)
					battle->unit.flags |= LU_VISIBLE;
				t = battle->tileEffect + 1;
				if (i & FIRST_DEFENDER)
					t &= 3;
				battle->speed = 9 / (t + 2) * 2;
				if (!battle->tileEffect)
					battle->speed += battle->unit.flags & LU_CAVALRY;
				if (battle->unit.morale > 16)
					battle->speed += battle->speed / 2;
				battle->moved = 0;
				if ((battle->selectedUnit == i) + battle->fireButton
				    - battle->unit.targetX - (i & FIRST_DEFENDER) > 0) {
					/* the selected unit, steered by the player */
					PTLONG(steer) = GetSteeringInput(STEER_MODE_ZONE);
					battle->moved = ABS(steer.h);
					battle->unit.x += battle->speed * steer.h / 2;
					battle->moved += ABS(steer.v);
					battle->unit.y += battle->speed * steer.v / 2;
					gSpriteAttr[i] |= SPRITE_ARROW;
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
						if ((battle->unit.flags & LU_MERGE_MASK) > 0) {
							/* arrived: joins the unit it was sent to */
							t = battle->unit.men;
							k = battle->unit.flags & LU_MERGE_MASK;
							battle->unit.men = 0;
							battle->unit.flags = 0;
							BlockMove(&battle->unit, slot, (long)sizeof(LandUnit));
							BlockMove((char *)gLandUnits + k, &battle->unit, (long)sizeof(LandUnit));
							battle->unit.men += t;
							BlockMove(&battle->unit, (char *)gLandUnits + k, (long)sizeof(LandUnit));
							continue;
						}
					}
				}
				if (battle->unit.x < 0 || battle->unit.x > 1279
				 || battle->unit.y < 0 || battle->unit.y > 607) {
					/* left the field */
					battle->unit.flags = 0;
					BlockMove(&battle->unit, slot, (long)sizeof(LandUnit));
					continue;
				}
				if (!IsFireButton(0))
					battle->fireLatch = 0;

				/* the sprite */
				t = (battle->unit.flags & LU_VISIBLE) + (i & FIRST_DEFENDER ^ FIRST_DEFENDER);
				if (battle->unit.flags == LU_FORT) {
					t++;
					battle->unit.flags |= LU_VISIBLE;
				}
				if (t > 0) {
					gSpriteX[i] = (battle->unit.x >> 2) + 14;
					gSpriteY[i] = (battle->unit.y >> 2) + 40;
					t = MSPR_MEN26;
					if ((i & FIRST_DEFENDER) + battle->moved > 0)
						t += battle->frames & 1;
					if (i < FIRST_DEFENDER)
						t += MEN_PIRATES;
					if ((battle->unit.flags & LU_CAVALRY) > 0)
						t += MEN_CAVALRY;
					if (battle->tileEffect == EFFECT_WATER && (i & FIRST_DEFENDER) > 0)
						t = MSPR_BOAT;
					if ((i & FIRST_DEFENDER) > 0) {
						if ((battle->unit.flags & LU_TYPE_MASK) == LU_FORT)
							t = MSPR_FORT;
					} else if (battle->selectedUnit == i)
						gSpriteAttr[i] |= SPRITE_FRAMED;
					gSpriteFrame[i] = t;
				} else
					gSpriteX[i] = 0;

				/* every 32 frames: hidden again, morale recovers */
				if ((battle->frames & 31) == i) {
					battle->unit.flags &= ~LU_VISIBLE & 0xFF;
					t = battle->unit.morale;
					battle->unit.morale += 3;
					if (battle->unit.morale > 79)
						battle->unit.morale = 79;
					if ((battle->unit.morale & 15) != (t & 15)
					 && i == battle->selectedUnit)
						battle->event = EVENT_PLAYER_MORALE;
				}
				BlockMove(&battle->unit, slot, (long)sizeof(LandUnit));
				if (i * 2 != (battle->frames & 15))
					continue;

				/* every 16 frames: the nearest enemy, and a shot at it */
				battle->tx = battle->unit.x;
				battle->ty = battle->unit.y;
				t = (long)battle->unit.men * battle->unit.morale / 80;
				if ((battle->unit.flags & LU_TYPE_MASK) == LU_CAVALRY)
					t <<= 2;
				battle->strength = t;
				battle->firepower = (long)t * battle->unit.muskets >> 4;
				battle->nearestDist = 9999;
				battle->nearestUnit = 0;
				for (k = i & FIRST_DEFENDER ? 1 : FIRST_DEFENDER, last = k | 3; k <= last; k++) {
					BlockMove(UNIT(k), &battle->unit, (long)sizeof(LandUnit));
					if (battle->unit.flags > 0) {
						battle->scratch = ABS(battle->unit.x - battle->tx);
						t = ABS(battle->unit.y - battle->ty);
						battle->scratch = battle->scratch < t
							? battle->scratch / 2 + t : t / 2 + battle->scratch;
						if (!(battle->unit.flags & LU_VISIBLE) && battle->scratch > 31)
							battle->scratch = 9999;
						if (battle->nearestDist > battle->scratch) {
							battle->nearestDist = battle->scratch;
							battle->nearestUnit = k;
						}
					}
				}
				if (i == battle->selectedUnit && battle->nearestUnit > 0)
					battle->targetUnit = battle->nearestUnit;
				BlockMove(UNIT(battle->nearestUnit), &battle->unit, (long)sizeof(LandUnit));
				if (battle->nearestDist < 128 && !((battle->nearestDist >> 5) * battle->moved)) {
					/* fire */
					battle->moved = -1;
					battle->framesSinceShot = 0;
					gSpriteX[0] = (battle->unit.x >> 2) + 14;
					gSpriteY[0] = (battle->unit.y >> 2) + 40;
					battle->explosion = 1;
					gEngineResult.code = battle->scratch = !(i & FIRST_DEFENDER);
					battle->queuedSound = gEngineResult.code
						? SND_VOLLEY_PIRATES : SND_VOLLEY_DEFENDERS;
					PlaySound(battle->queuedSound);
					t = TILE(battle->unit);
					battle->tileEffect = gMainTables.tileEffect[t & 15];
					if (battle->nearestDist < 32) {
						battle->nearestDist = 31;
						battle->firepower = battle->strength;
					}
#if FIX_BUGS
					/*
					 * fix for bug 1.17 (original_game_bugs.md): the hit in 32 bits.
					 * power * 32 no longer wraps negative, and the range of the
					 * roll is capped at 0x7FFF (it then kills any unit anyway).
					 */
					power = (long)battle->firepower * 32;
					if (battle->tileEffect == EFFECT_COVER)
						power >>= 1;
					if (battle->tileEffect == EFFECT_WATER)
						power <<= 1;
					if ((battle->unit.flags & LU_TYPE_MASK) == LU_FORT) {
						power >>= 2;
						if (battle->nearestDist < 32)
							battle->event = EVENT_VICTORY;
					}
					power = battle->nearestDist ? (power + 16) / battle->nearestDist : 0;
					if (power > 0x7FFF)
						power = 0x7FFF;
					battle->scratch = power > 0 ? XbiosRandom() % (unsigned)power : 0;
#else
					t = battle->firepower * 32;
					if (battle->tileEffect == EFFECT_COVER)
						t >>= 1;
					if (battle->tileEffect == EFFECT_WATER)
						t <<= 1;
					if ((battle->unit.flags & LU_TYPE_MASK) == LU_FORT) {
						t >>= 2;
						if (battle->nearestDist < 32)
							battle->event = EVENT_VICTORY;
					}
					battle->scratch = battle->nearestDist && (t + 16) / battle->nearestDist
						? XbiosRandom() % ((t + 16) / battle->nearestDist) : 0;
#endif
					t = battle->unit.men - ((battle->scratch >> 1) + 1);
					if (t < 0)
						t = 0;
					if (t > 999)
						t = 999;
					battle->unit.men = t;
#if FIX_BUGS
					/* fix for bug 1.17: r * 128 in 32 bits, so a big hit lowers the morale */
					power = battle->unit.men
						? battle->unit.morale - ((long)battle->scratch << 7) / battle->unit.men : 0;
					t = power < 0 ? 0 : power > 255 ? 255 : power;
#else
					t = battle->unit.men
						? battle->unit.morale - (battle->scratch << 7) / battle->unit.men : 0;
					if (t < 0)
						t = 0;
					if (t > 255)
						t = 255;
#endif
					if (!(battle->unit.morale = t))
						battle->unit.men -= battle->unit.men >> 3;
					if (battle->nearestUnit == battle->selectedUnit)
						battle->event = EVENT_PLAYER_MORALE;
					if (!battle->unit.men && (battle->unit.flags & LU_TYPE_MASK) != LU_FORT)
						battle->unit.flags = 0;
					BlockMove(&battle->unit, UNIT(battle->nearestUnit), (long)sizeof(LandUnit));
				}
				battle->tx = battle->unit.x;
				battle->ty = battle->unit.y;
				battle->strength = battle->unit.men;
				battle->firepower = battle->unit.men * battle->unit.muskets >> 4;
				t = TILE(battle->unit);
				battle->tileEffect = gMainTables.tileEffect[t & 15];
				BlockMove(slot, &battle->unit, (long)sizeof(LandUnit));

				/* the defenders: attack, hold or fall back */
				if ((i & FIRST_DEFENDER) > 0) {
					battle->unit.targetX = 0;
					if (battle->nearestUnit > 0)
						if ((battle->unit.flags & LU_TYPE_MASK) != LU_FORT) {
							battle->scratch = ((battle->unit.flags & LU_CAVALRY) > 0) + 1;
							t = battle->unit.men;
							if ((battle->unit.flags & LU_TYPE_MASK) == LU_CAVALRY)
								t <<= 1;
							if (battle->strength * 2 < t)
								battle->scratch = -1;
							if ((battle->unit.flags & LU_TYPE_MASK) != LU_CAVALRY) {
								t = (battle->unit.men * battle->unit.muskets >> 4)
									* battle->unit.morale / 65;
								if (battle->tileEffect == EFFECT_COVER)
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
								battle->unit.flags = (battle->unit.flags & (~LU_MERGE_MASK & 0xFF))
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
				 && (battle->unit.flags & LU_TYPE_MASK) != LU_FORT) {
					battle->unit.targetX = battle->unit.x + battle->unit.x - battle->tx;
					battle->unit.targetY = battle->unit.y + battle->unit.y - battle->ty;
					battle->unit.flags &= LU_TYPE_MASK;
				}
				if (battle->moved < 0)
					battle->unit.flags |= LU_VISIBLE;
				BlockMove(&battle->unit, slot, (long)sizeof(LandUnit));
			}
		}

		if (battle->explosion > 0) {
			BlockMove(gSpriteAttr, savedAttr, (long)sizeof(savedAttr));
			for (i = 0; i <= 3; i++) {	/* MSPR_EXPLODE0 .. + 3 */
				gSpriteFrame[0] = i + MSPR_EXPLODE0;
				AnimateSprites();
				BlockMove(savedAttr, gSpriteAttr, (long)sizeof(savedAttr));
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
		for (i = 1; i <= LAST_PLAYER_UNIT; i++) {
			BlockMove(UNIT(i), &battle->unit, (long)sizeof(LandUnit));
			t += battle->unit.men;
		}
		if (t <= 0)
			t = 1;
		gParty.crew = t;
		t = 0;
		for (i = FIRST_DEFENDER; i <= LAST_UNIT; i++) {
			BlockMove(UNIT(i), &battle->unit, (long)sizeof(LandUnit));
			t += battle->unit.men;
		}
		gCurrentCity->soldiers10 = t / 10;
	}
	gEngineResult.code = battle->event;
}

/*
 * The panel, every frame: men and muskets of the selected unit and of
 * targetUnit, their morale and terrain (events 4 and 5 when they change).
 */
UpdateLandBattlePanel(battle)
register LandBattleBlock *battle;
{
	BlockMove(UNIT(battle->selectedUnit), &battle->unit, (long)sizeof(LandUnit));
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

	BlockMove(UNIT(battle->targetUnit), &battle->unit, (long)sizeof(LandUnit));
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
	battle->targetUnit = FIRST_DEFENDER;
	BlockMove(&gLandUnits[FIRST_DEFENDER], &battle->unit, (long)sizeof(LandUnit));
	battle->garrisonX = battle->unit.x;
	battle->garrisonY = battle->unit.y;
}
