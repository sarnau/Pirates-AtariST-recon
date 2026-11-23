/*
 * town.c - arriving at and visiting a town (module 1, 0x10122-0x11781):
 * the arrival screen, the town menu, the merchant and the shipwright,
 * dividing the plunder, attacking the town, and leaving it.
 * See analysis/game_rules.md for the rules.
 */
#include <osbind.h>
#include "town.h"

#define RT_ANIM		0x416E696DL	/* 'Anim' */
#define RT_CSTR		0x43537472L	/* 'CStr' */

#define ANIM_MERCH	13
#define ANIM_SPANIARD	28
#define ANIM_TOWN2	90
#define ANIM_TOWN2_LAND	91
#define ANIM_TOWN1	92
#define ANIM_TOWN3	93
#define ANIM_ALLEY	100
#define ANIM_FORT	101

#define CSTL_DIFFICULTY		7
#define CSTL_NATION_ADJ		9
#define CSTL_ATTITUDE		10
#define CSTL_SHIP_TYPES		11
#define CSTL_RELATIVES		13
#define CSTL_NUMBER_WORDS	15
#define CSTL_SHIPWRIGHT		136
#define CSTL_TOWN_ARRIVAL	137

#define CSTR_NOT_ENOUGH_GOLD		86
#define CSTR_DIVIDE_PLUNDER		87
#define CSTR_END_GAME			88
#define CSTR_ADVANCE_LEVEL		89
#define CSTR_BUSTLING_ACTIVITY		141
#define CSTR_ROLL_CALL_REVEALS		145
#define CSTR_JUMPS_OVERBOARD		146
#define CSTR_WE_DO_NOT_TRADE		147
#define CSTR_ARRIVED			150
#define CSTR_WHAT_WILL_DO		151
#define CSTR_FORT_OPENS_FIRE		152
#define CSTR_ONE_SHIP_SUNK		153
#define CSTR_SPOT_EVIL_SPANIARD		256
#define CSTR_SKILLED_SWORDSMAN		257
#define CSTR_AMID_ANTICIPATION		280
#define CSTR_PARTY_RECEIVES		281
#define CSTR_CREW_SWAGGERS_OFF		282
#define CSTR_SHIP_CAREENED		283
#define CSTR_SNEAK_RECOGNIZED		288
#define CSTR_MEN_SCALE_WALLS		318
#define CSTR_MEN_ENTER_TOWN		337

#define TUNE_GROUP_GOOD_NEWS	2
#define TUNE_KEEP		-1

#define LOG_VISIT		1
#define LOG_ATTACK_REPULSED	23

#define LOC_ON_FOOT		1
#define LOC_IN_PORT		2
#define LOC_IN_TOWN_ON_FOOT	3

#define VF_GOVERNOR_DONE	1L
#define VF_TAVERN_DONE		2L
#define VF_NO_DIVIDE		8L

#define GF_LOADED_GAME		2

#define TRADE_MERCHANT		0
#define MELEE_CREW		0

#define SHIP_TYPE(s)		((s) & 15)
#define SHIP_DAMAGE(s)		(((s) & 0xF0) >> 4)

/* the fields of the 160-byte battle block that are read back here */
typedef struct {
	int unused00[32];
	int crewElsewhere;	/* +64: crew not on the flagship */
	int unused42[26];
	int enemyCrew;		/* +118 */
	int unused78[20];
} BattleBlock;

/* a melee (12 bytes) */
typedef struct {
	int menP, moraleP;
	int menE, moraleE;
	unsigned char opponent;
	unsigned char nation;
	unsigned char skill;
	unsigned char mode;
} MeleeRecord;

extern char gPrisoners[8];
extern unsigned char gRank[5];
extern int gCityNation;
extern City *gCurrentCity;
extern unsigned char gGameFlags;
extern unsigned char gEra;
extern unsigned char gLostRelative;
extern unsigned char gNameListSel;
extern unsigned char gSilverTrainTown, gTreasureFleetTown;
extern unsigned gPersonalGold10;
extern unsigned char gDiscontent;
extern char gFame;
extern char gPartyLocation;
extern long gVisitFlags;
extern long gDisabledChoices;
extern unsigned gMerchantGold;		/* 0xFFFF: not set for this town */
extern int gLastVisitedCity;
extern unsigned char *gEncounterShip;
extern unsigned gNationFlagColors[];
extern Handle GetCStr();
extern Handle FormatHandle();
extern Handle NewHandle();
extern Handle ShipPriceList();
extern double sqrt();

/*
 * VerifyLoaderVectors_B (diskchk.s, 0x1F538): renamed, because the object
 * format keeps 15 characters of a name and VerifyLoaderVectors_A would be the
 * same symbol.
 */
#define VerifyLoaderVectors_B	VerifyVectorsB

/*
 * The merchant's picture variants per town. Its bytes 56.. hold the A5 base
 * of the assembly engines (0x37D1C), which other modules reach through a
 * global symbol.
 */
static unsigned char gMerchantPictureVariants[MAX_CITIES][2];

/*
 * The town is reached: logs the visit and marks the town known (not when
 * a saved game is resumed), shows its details and its picture.
 */
ShowTownArrival()
{
	char overland;

	overland = (gCurrentCity->flags & CITY_OVERLAND) != 0;
	VerifyLoaderVectors_B();
	if (!(gGameFlags & GF_LOADED_GAME)) {
		AddLogEntry(LOG_VISIT, gCurrentCityIndex);
		ClearScreen();
		gCurrentCity->flags |= CITY_KNOWN;
	}
	ShowCityInfo(gCurrentCity, 176, 2);
	DrawPicture(8, 8, overland ? ANIM_TOWN3 : ANIM_TOWN1);
}

/*
 * Leaving town: (3 - morale) * crew / 15 men desert (never the last one),
 * and in port a random prisoner may jump overboard.
 */
LeaveTown()
{
	int n;

	n = (3 - gParty.morale) * (int)gParty.crew / 15;
	if (n >= (int)gParty.crew)
		n = gParty.crew - 1;
	if (n > 1) {
		CrewLeaves(n);
		ShowCStrWindowFormatted(48, 128, CSTR_ROLL_CALL_REVEALS, n);
		WaitClickToContinue(96, 176);
	}
	n = XbiosRandom() & 7;
	if (gPrisoners[n] & 0x7F && gPartyLocation & LOC_IN_PORT) {
		ShowCStrWindowFormatted(48, 128, CSTR_JUMPS_OVERBOARD, gPrisoners[n] & 0x7F);
		WaitClickToContinue(96, 176);
		gPrisoners[n] = 0;
	}
	CheckCrewAndHold();
}

/*
 * Divides the plunder: each man's share is gold10 / crew * 0.8 + 0.5,
 * the crew's mood and your fame follow its square root, your own share
 * is gold10 * (difficulty + 1) / 20. Then retire, raise the difficulty
 * or start a new expedition. Returns 255 to end the game, else 1.
 */
DividePlunder()
{
	char unused;
	double root;
	int amount;
	int mood;
	int choice;
	Handle menu;
	Handle part;
	char word[32];

	unused = 1;
	if (ConfirmAction(CSTR_DIVIDE_PLUNDER)) {
		ClearScreen();
		PlaySelectedSound(TUNE_GROUP_GOOD_NEWS, XbiosRandom() & 7);
		amount = (double)gParty.gold10 / gParty.crew * 0.8 + 0.5;
		root = sqrt((double)amount);
		mood = root / 2.3;
		if (mood > 3)
			mood = 3;
		gFame = ((int)root + gFame + 1) / 2;
		ShowCStrWindowFormatted(16, 2, CSTR_AMID_ANTICIPATION, amount,
		    FormatIndString(word, CSTL_ATTITUDE, mood));
		WaitClickToContinue(96, 176);
		amount = (long)gParty.gold10 * (gDifficulty + 1) / 20;
		ShowCStrWindowFormatted(16, 64, CSTR_PARTY_RECEIVES,
		    FormatIndString(word, CSTL_DIFFICULTY, gDifficulty),
		    (gDifficulty & 3) * 2 + 2, amount);
		WaitClickToContinue(96, 176);
		gPersonalGold10 += amount;
		CheckCareerOver();
		menu = GetCStr(CSTR_CREW_SWAGGERS_OFF);
		HandToHand(&menu);
		if (gDifficulty < 3) {
			part = FormatHandle(GetCStr(CSTR_ADVANCE_LEVEL),
			    FormatIndString(word, CSTL_DIFFICULTY, gDifficulty + 1));
			AppendHandleToString(menu, part);
			DisposeHandle(part);
		}
		choice = ShowMenuHandle(16, 64, menu);
		DisposeHandle(menu);
		if (choice == 1 && ConfirmAction(CSTR_END_GAME))
			return 255;
		if (choice == 2)
			gDifficulty++;
		NewExpedition();
	}
	return 1;
}

/* The ship is careened and refitted: 4 x 26 days pass, a new party. */
NewExpedition()
{
	ShowCStrWindow(8, 8, CSTR_SHIP_CAREENED);
	WaitClickToContinue(96, 176);
	gDiscontent = 240;
	AdvanceDays(26, 16, 144);
	AdvanceDays(26, 16, 144);
	AdvanceDays(26, 16, 144);
	AdvanceDays(26, 16, 144);
	ResetParty(gParty.gold10);
}

/*
 * The merchant (Spanish towns refuse when their prosperity exceeds the
 * embargo + 25 * your Spanish rank). In port the shipwright buys ships and
 * repairs damage first. Prices and amounts follow prosperity, citizens and
 * the season, then the town's cheap / dear flags. A trade of more than 200
 * gold makes the town more prosperous.
 */
VisitMerchant()
{
	double priceBase;
	Handle menu;
	int choice;
	int damaged;
	char message[64];
	unsigned prices[8];
	unsigned amounts[5];
	unsigned goldBefore;
	unsigned char *variants;
	register int i;

	damaged = 0;
	variants = gMerchantPictureVariants[gCurrentCityIndex];
	if (!gCityNation
	    && gRank[NATION_SPAIN] * 25 + gMainTables.spanishEmbargo < gCurrentCity->prosperity) {
		ShowCStrWindow(40, 160, CSTR_WE_DO_NOT_TRADE);
		WaitClickToContinue(96, 176);
	} else {
		ClearScreen();
		DrawPictureEx(88, 80, ANIM_MERCH, variants[0], variants[1]);
		GetLastPictureVariants(variants, &variants[1]);
		if (gParty.shipCount > 1 && gPartyLocation != LOC_IN_TOWN_ON_FOOT) {
			FormatIndString(message, CSTL_SHIPWRIGHT, 5);
			do {
				menu = ShipPriceList(0, prices);
				choice = ShowMenuHandle(8, 16, menu);
				DisposeHandle(menu);
				if (choice) {
					RemoveShip(choice - 1, 1, 0);
					gParty.gold10 += prices[choice - 1];
					ShowTextWindow(0, 160, message);
				}
			} while (choice && gParty.shipCount > 1);
		}
		for (i = 0; i < gParty.shipCount; i++)
			if (SHIP_DAMAGE(gParty.ships[i]))
				damaged++;
		if (damaged && gPartyLocation != LOC_IN_TOWN_ON_FOOT) {
			FormatIndString(message, CSTL_SHIPWRIGHT, 6);
			do {
				menu = ShipPriceList(1, prices);
				choice = ShowMenuHandle(32, 16, menu);
				DisposeHandle(menu);
				if (choice) {
					gParty.ships[choice - 1] &= 15;
					gParty.gold10 -= prices[choice - 1];
					ShowTextWindow(0, 160, message);
					damaged--;
				}
			} while (choice && damaged);
		}
		priceBase = gCurrentCity->prosperity * (ABS(6 - gMonth) + 6.0) / 6.0;
		for (i = 0; i < 4; i++) {
			amounts[i] = (gCurrentCity->citizens100 + 10) * priceBase / 150;
			amounts[i] += RANDOM(amounts[i]);
			prices[i] = priceBase / 50 + 3 - i / 2;
			if (gCurrentCity->flags & 1 << 3 - i)
				prices[i] = (prices[i] >> 1) + 1;
			if (i > 1 && gCurrentCity->flags & 1 << 6 - i)
				prices[i] <<= 1;
		}
		if ((amounts[0] *= 15) > 2500)
			amounts[0] = 2500;
		prices[0] = 1;
		prices[4] = 5;
		amounts[4] = 0;
		if (gMerchantGold != 0xFFFF)
			amounts[0] = gMerchantGold;
		goldBefore = gParty.gold10;
		TradeScreen(TRADE_MERCHANT, amounts, prices);
		gMerchantGold = amounts[0];
		if (ABS(goldBefore - gParty.gold10) > 20) {
			i = gCurrentCity->prosperity * 19 / 20 + 12;
			if (i > 255)
				i = 255;
			gCurrentCity->prosperity = i;
		}
	}
}

/*
 * The shipwright's menu: mode 0 sells ships ((10 - damage) * (type + 1) * 5
 * each), mode 1 repairs them (damage * (type + 1) * 5). The prices go to
 * prices[]; returns the menu text.
 */
Handle
ShipPriceList(mode, prices)
int mode;
unsigned *prices;
{
	char damagedWord[32];
	char word[32];
	char fmt[32];
	Handle list;
	Handle src;
	unsigned price;
	unsigned char type;
	register int i;
	register char *ship;

	FormatIndString(word, CSTL_SHIPWRIGHT, mode);
	PtrToHand(word, &list, (long)strlen(word) + 1);
	AppendCStringToHandle(list, FormatIndString(word, CSTL_SHIPWRIGHT, 2));
	for (i = 0, ship = gParty.ships; i < gParty.shipCount; i++, ship++) {
		type = (unsigned char)SHIP_TYPE(*ship);
		price = SHIP_DAMAGE(*ship);
		if (mode == 0)
			price = 10 - price;
		price *= ((int)type + 1) * 5;
		prices[i] = price;
		if (SHIP_DAMAGE(*ship))
			FormatIndString(damagedWord, CSTL_SHIP_TYPES, 10);
		else
			damagedWord[0] = 0;
		if (type == 5 && gEra < 4)
			type = 8;
		src = FormatCString(FormatIndString(fmt, CSTL_SHIPWRIGHT, price ? 3 : 4),
		    FormatIndString(word, CSTL_SHIP_TYPES, type), damagedWord, price);
		AppendHandleToString(list, src);
		DisposeHandle(src);
	}
	return list;
}

/*
 * The town menu: governor, tavern, merchant, divide the plunder, travel,
 * leave. Three days pass for each choice except travelling. Returns 0 when
 * leaving, 255 to end the game.
 */
TownMenu()
{
	int days;
	unsigned char again;

	again = 1;
	if (gGameFlags & GF_LOADED_GAME) {
		days = 0;
		gGameFlags &= ~GF_LOADED_GAME;
	} else
		days = 3;
	while (again == 1) {
		if (days > 0)
			AdvanceDays(days, 16, 144);
		days = 3;
		if (gCurrentCity->citizens100 < 6)
			gVisitFlags |= VF_GOVERNOR_DONE;
		gDisabledChoices = gVisitFlags & (VF_NO_DIVIDE | VF_GOVERNOR_DONE);
		switch (ShowCStrMenuFormatted(112, 120, CSTR_BUSTLING_ACTIVITY, gCurrentCity->name)) {
		case 0:
			VisitGovernor();
			break;
		case 1:
			VisitTavern();
			break;
		case 2:
			VisitMerchant();
			break;
		case 3:
			again = DividePlunder();
			break;
		case 4:
			TravelMenu();
			days = 0;
			break;
		case 5:
			again = 0;
			break;
		}
	}
	return again;
}

/*
 * An evil Spaniard in this town: he flees to a random town and fights a
 * duel; beaten, he tells where a relative is and leaves a piece of a
 * treasure map. Returns 1 when one was here.
 * BUG: villainPresent is not updated for the old town nor the flee town.
 */
CheckEvilSpaniardInTown()
{
	int i;
	int found;
	char relativeName[32];
	register Villain *v;

	found = 0;
	gNameListSel = gNameListSel + 3 & 3;
	for (i = 0, v = gVillains; i < 4; i++, v++) {
		if (v->nationPlus1 && (v->town & 63) == gCurrentCityIndex) {
			ShowCStrWindowFormatted(32, 64, CSTR_SPOT_EVIL_SPANIARD, v->id);
			WaitClickToContinue(96, 176);
			v->town = RANDOM(gTownCount);
			StopCurrentSound();
			if (Duel(ANIM_ALLEY, v->id, -1, 0) == 1) {
				v->nationPlus1 = 0;
				PreloadResource(RT_ANIM, ANIM_SPANIARD);
				PreloadResource(RT_CSTR, CSTR_SKILLED_SWORDSMAN);
				SelectSound(TUNE_GROUP_GOOD_NEWS, XbiosRandom() & 7);
				DrawPicture(136, 88, ANIM_SPANIARD);
				ShowCStrWindowFormatted(8, 8, CSTR_SKILLED_SWORDSMAN,
				    FormatIndString(relativeName, CSTL_RELATIVES, gLostRelative));
				PlaySelectedSound(TUNE_KEEP, -1);
				WaitClickToContinue(96, 176);
				AddTreasureMapPiece(1);
				StopCurrentSound();
			}
			found = 1;
		}
	}
	gNameListSel = gNameListSel + 1 & 3;
	return found;
}

/* Pays gold10 and returns 1; without enough gold says so and returns 0. */
PayGold(gold10)
unsigned gold10;
{
	if (gold10 > gParty.gold10) {
		ShowCStrWindow(16, 80, CSTR_NOT_ENOUGH_GOLD);
		WaitClickToContinue(96, 176);
		return 0;
	}
	gParty.gold10 -= gold10;
	return 1;
}

/*
 * Attacking the town. The treasure fleet and the silver train each add 100
 * soldiers. From the sea a fort is fought as a ship first; on land a
 * strong fortified garrison is fought in a land battle first. Then the
 * melee; won, the town is sacked.
 */
AttackTown()
{
	MeleeRecord rec;
	int picture;
	int message;
	int unused;
	BattleBlock battle;
	int soldiers;
	int crewElsewhere;

	picture = ANIM_FORT;
	message = CSTR_MEN_SCALE_WALLS;
	unused = 0;
	soldiers = gCurrentCity->soldiers10;
	crewElsewhere = 0;
	if (gSilverTrainTown == gCurrentCityIndex)
		soldiers += 10;
	if (gTreasureFleetTown == gCurrentCityIndex)
		soldiers += 10;
	gCurrentCity->soldiers10 = soldiers < 255 ? soldiers : 255;
	if (gPartyLocation != LOC_IN_PORT) {
		if (gParty.crew <= gCurrentCity->soldiers10 * 15 && gCurrentCity->forts
		    && gCurrentCity->soldiers10 >= 10) {
			SetupCoastalBattle(&battle, 0);
			if (!LandBattle(&battle)) {
				AddLogEntry(LOG_ATTACK_REPULSED, gCurrentCityIndex);
				if (gParty.crew <= 1)
					CapturedByEnemy();
				else
					CheckCrewAndHold();
				return;
			}
		}
	} else if (gCurrentCity->forts) {
		gEncounterShip = gMainTables.fortShip;
		gEncounterShip[SR_TYPE] = 8;		/* a fort */
		gEncounterShip[SR_NATION] = gCityNation;
		gEncounterShip[SR_CREW] = gCurrentCity->soldiers10 + 1 >> 1;
		gEncounterShip[SR_GUNS] = (gCurrentCity->forts & 7) * 12;
		gEncounterShip[SR_QUALITY] = 0;
		if (!StartSeaBattle(&battle, 1, 0))
			return;
		gCurrentCity->soldiers10 = (gCurrentCity->soldiers10 + 1 >> 1) + battle.enemyCrew / 10;
		crewElsewhere = battle.crewElsewhere;
	}
	if (!gCurrentCity->forts) {
		picture = ANIM_ALLEY;
		message = CSTR_MEN_ENTER_TOWN;
	}
	ShowCStrWindow(24, 24, message);
	WaitClickToContinue(96, 176);
	rec.moraleP = gParty.morale / 2 + XbiosRandom() % 3 + 3;
	rec.moraleE = gCurrentCity->forts + 5;
	rec.menE = gCurrentCity->soldiers10 * 10 + 5;
	rec.menP = gParty.crew - crewElsewhere;
	rec.nation = (unsigned char)gCityNation;
	rec.skill = 0;
	rec.mode = MELEE_CREW;
	rec.opponent = 4;
	if (!Melee(picture, &rec)) {
		gFame--;
		ApplyRepChange(-1);
	} else {
		gCurrentCity->soldiers10 = (rec.menE + 9) / 10;
		SackTown();
		InquireAboutVillains(0, gCurrentCityIndex);
	}
}

/*
 * Arriving at a town: the welcome text (forts, treasure fleet, silver
 * train), then sail in (a hostile fort may open fire and sink a ship),
 * attack, sneak in, or leave. Returns 0 to leave, 1 to enter the town.
 */
ArriveAtTown()
{
	Handle text;
	Handle fortText;
	Handle fleetText;
	char overland;
	unsigned char result;
	int choice;
	char nationAdj[48];
	char fortLine[8];
	char word[8];
	double welcome;

	fleetText = 0;
	overland = (gCurrentCity->flags & CITY_OVERLAND) != 0;
	result = 255;
	ClearScreen();
	if (gCurrentCity->forts > 1)
		fortText = FormatCString(FormatIndString(fortLine, CSTL_TOWN_ARRIVAL, overland ? 9 : 1),
		    FormatIndString(word, CSTL_NUMBER_WORDS, gCurrentCity->forts));
	else if (gCurrentCity->forts == 1)
		fortText = FormatCString(FormatIndString(word, CSTL_TOWN_ARRIVAL, overland ? 8 : 0));
	else
		fortText = 0;
	if (gCurrentCityIndex == gTreasureFleetTown) {
		fleetText = NewHandle(0L);
		AppendCStringToHandle(fleetText, FormatIndString(word, CSTL_TOWN_ARRIVAL, 2));
	}
	if (gCurrentCityIndex == gSilverTrainTown) {
		if (!fleetText)
			fleetText = NewHandle(0L);
		AppendCStringToHandle(fleetText, FormatIndString(word, CSTL_TOWN_ARRIVAL, 3));
	}
	text = FormatHandle(GetCStr(CSTR_ARRIVED),
	    FormatIndString(word, CSTL_TOWN_ARRIVAL, overland ? 6 : 7), gCurrentCity->name,
	    fortText, FormatIndString(nationAdj, CSTL_NATION_ADJ, gCityNation), fleetText);
	if (fortText)
		DisposeHandle(fortText);
	if (fleetText)
		DisposeHandle(fleetText);
	DrawPicture(164, 64, overland ? ANIM_TOWN2_LAND : ANIM_TOWN2);
	Setcolor(13, gNationFlagColors[gCurrentCity->nation]);
	FormatIndString(word, CSTL_TOWN_ARRIVAL, gPartyLocation & LOC_ON_FOOT ? 5 : 4);
	while (result == 255) {
		ShowTextWindowHandle(2, 2, text);
		choice = ShowCStrMenuFormatted(2, 72, CSTR_WHAT_WILL_DO, word);
		gVisitFlags &= VF_GOVERNOR_DONE | VF_TAVERN_DONE;
		if (gLastVisitedCity != gCurrentCityIndex) {
			gMerchantGold = 0xFFFF;
			gVisitFlags = 0;
		}
		gLastVisitedCity = gCurrentCityIndex;
		switch (choice) {
		case 0:
			welcome = gReputation[gCityNation] + gCurrentCity->attitude - gParty.crew / 100.0;
			welcome *= XbiosRandom() / 65536.0;
			if (welcome > -0.5 || !gCurrentCity->forts)
				result = 1;
			else {
				ClearScreen();
				ShowCStrWindow(8, 16, CSTR_FORT_OPENS_FIRE);
				if (welcome <= -1.0 && gPartyLocation == LOC_IN_PORT) {
					ShowCStrWindow(8, 48, CSTR_ONE_SHIP_SUNK);
					WaitClickToContinue(96, 176);
					RemoveShip(RANDOM(gParty.shipCount), 0, 1);
					result = 0;
				} else
					WaitClickToContinue(96, 176);
			}
			break;
		case 1:
			AttackTown();
			result = 0;
			break;
		case 2:
			gVisitFlags |= VF_NO_DIVIDE | VF_TAVERN_DONE;
			if (gCurrentCity->attitude * gFame > -(int)(XbiosRandom() % 50))
				result = 1;
			else {
				ShowCStrWindow(16, 16, CSTR_SNEAK_RECOGNIZED);
				(void)Duel(ANIM_ALLEY, 0, gCurrentCity->nation, 1);
				result = 0;
			}
			break;
		case 3:
			ClearScreen();
			result = 0;
			break;
		}
	}
	DisposeHandle(text);
	return result;
}
