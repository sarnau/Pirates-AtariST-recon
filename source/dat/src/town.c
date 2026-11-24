/*
 * town.c - arriving at and visiting a town (module 1, 0x10122-0x11781):
 * the arrival screen, the town menu, the merchant and the shipwright,
 * dividing the plunder, attacking the town, and leaving it.
 * See analysis/game_rules.md for the rules.
 */
#include <osbind.h>
#include "pirates.h"

#define CSTR_NOT_ENOUGH_GOLD		86
#define CSTR_DIVIDE_PLUNDER		87
#define CSTR_END_GAME			88
#define CSTR_ADVANCE_LEVEL		89
#define CSTR_BUSTLING_ACTIVITY_WHAT_WILL		141
#define CSTR_ROLL_CALL_REVEALS_CREW		145
#define CSTR_JUMPS_OVERBOARD_ESCAPES		146
#define CSTR_WE_DO_NOT_TRADE		147
#define CSTR_ARRIVED_LOVELY			150
#define CSTR_WHAT_WILL_DO		151
#define CSTR_APPROACH_TOWN_FORT_OPENS		152
#define CSTR_ONE_SHIPS_SUNK		153
#define CSTR_SPOT_EVIL_SPANIARD_SNEAKING		256
#define CSTR_SKILLED_ABLE_SWORDSMAN_I		257
#define CSTR_AMID_GREAT_ANTICIPATION_PLUNDER		280
#define CSTR_CAPTAIN_PARTY_RECEIVE_OFFICERS		281
#define CSTR_CREW_SWAGGERS_OFF_SQUANDER		282
#define CSTR_SHIP_CAREENED_REFITTED_PROVISIONS		283
#define CSTR_SNEAK_INTO_TOWN_RECOGNIZED		288
#define CSTR_MEN_SCALE_WALLS_FORT		318
#define CSTR_MEN_ENTER_TOWN_ENCOUNTER		337

/* the town menu (CSTR_BUSTLING_ACTIVITY_WHAT_WILL) */
#define TOWN_GOVERNOR		0
#define TOWN_TAVERN		1
#define TOWN_MERCHANT		2
#define TOWN_DIVIDE		3
#define TOWN_INFORMATION	4	/* the travel menu */
#define TOWN_LEAVE		5

/* the arrival menu (CSTR_WHAT_WILL_DO) */
#define ARRIVE_ENTER		0	/* sail into the harbor / march into town */
#define ARRIVE_ATTACK		1
#define ARRIVE_SNEAK		2
#define ARRIVE_LEAVE		3
#define ARRIVE_UNDECIDED	255	/* ArriveAtTown's result while the menu is shown */

/* after dividing the plunder (CSTR_CREW_SWAGGERS_OFF_SQUANDER, + CSTR_ADVANCE_LEVEL) */
#define PLUNDER_EXPEDITION	0	/* plan another expedition */
#define PLUNDER_RETIRE		1
#define PLUNDER_ADVANCE		2	/* advance to the next difficulty level */

/* CSt#136 (CSTL_SHIPWRIGHT); the first two are ShipPriceList's modes */
#define SHIPWRIGHT_SELL		0	/* "Would you care to sell any ships?" */
#define SHIPWRIGHT_REPAIR	1	/* "Would you like any ships repaired?" */
#define SHIPWRIGHT_NO_THANKS	2
#define SHIPWRIGHT_PRICE	3	/* "%s%s: %u0 gold pieces" */
#define SHIPWRIGHT_NO_DAMAGE	4	/* "%s (no damage)" */
#define SHIPWRIGHT_SOLD		5
#define SHIPWRIGHT_REPAIRED	6

#define SHIP_TYPES_DAMAGED	10	/* CSt#11: " (damaged)" */

/* CSt#137 (CSTL_TOWN_ARRIVAL_LINES) */
#define ARRIVAL_ONE_FORT	0	/* "One fort guards the harbor entrance." */
#define ARRIVAL_FORTS		1	/* "%s forts guard the harbor entrance." */
#define ARRIVAL_FLEET		2	/* "The treasure fleet is in the harbor!" */
#define ARRIVAL_TRAIN		3	/* "The silver train is in town!" */
#define ARRIVAL_SAIL_IN		4	/* "Sail into the harbor" */
#define ARRIVAL_MARCH_IN	5	/* "March into town" */
#define ARRIVAL_INLAND		6	/* "inland village" */
#define ARRIVAL_SEASIDE		7	/* "seaside town" */
#define ARRIVAL_ONE_FORT_LAND	8	/* "One fort guards the approach to the town." */
#define ARRIVAL_FORTS_LAND	9	/* "%s forts guard the approach to the town." */

#define FLAG_COLOR	13	/* the palette entry of the flag in ANIM_TOWN2 */

/* the fields of the 160-byte battle block that are read back here */
typedef struct {
	int unused00[32];
	int crewElsewhere;	/* +64: crew not on the flagship */
	int unused42[26];
	int enemyCrew;		/* +118 */
	int unused78[20];
} BattleBlock;

extern Handle ShipPriceList();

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
#if COPY_PROTECTION
	VerifyLoaderVectors_B();
#endif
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
		ShowCStrWindowFormatted(48, 128, CSTR_ROLL_CALL_REVEALS_CREW, n);
		WaitClickToContinue(96, 176);
	}
	n = XbiosRandom() & MAX_PRISONERS - 1;
	if (gPrisoners[n] & CAPTAIN_ID && gPartyLocation & LOC_IN_PORT) {
		ShowCStrWindowFormatted(48, 128, CSTR_JUMPS_OVERBOARD_ESCAPES, gPrisoners[n] & CAPTAIN_ID);
		WaitClickToContinue(96, 176);
		gPrisoners[n] = 0;
	}
	CheckCrewAndHold();
}

/*
 * Divides the plunder: each man's share is gold10 / crew * 0.8 + 0.5,
 * the crew's mood and your fame follow its square root, your own share
 * is gold10 * (difficulty + 1) / 20. Then retire, raise the difficulty
 * or start a new expedition. Returns CAREER_OVER to end the game, else
 * CAREER_IN_TOWN.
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
#if FIX_BUGS
		/* fix for bug 1.12 (original_game_bugs.md): the share is capped at 32767 */
		root = (double)gParty.gold10 / gParty.crew * 0.8 + 0.5;
		amount = root > 32767.0 ? 32767 : (int)root;
#else
		amount = (double)gParty.gold10 / gParty.crew * 0.8 + 0.5;
#endif
		root = sqrt((double)amount);
		mood = root / 2.3;
		if (mood > 3)
			mood = 3;
#if FIX_BUGS
		/* fix for bug 1.13 (original_game_bugs.md): fame is capped at 127, the most a char holds */
		{
			int fame;

			fame = ((int)root + gFame + 1) / 2;
			gFame = fame > 127 ? 127 : fame;
		}
#else
		gFame = ((int)root + gFame + 1) / 2;
#endif
		ShowCStrWindowFormatted(16, 2, CSTR_AMID_GREAT_ANTICIPATION_PLUNDER, amount,
		    FormatIndString(word, CSTL_ATTITUDE, mood));
		WaitClickToContinue(96, 176);
		amount = (long)gParty.gold10 * (gDifficulty + 1) / 20;
		ShowCStrWindowFormatted(16, 64, CSTR_CAPTAIN_PARTY_RECEIVE_OFFICERS,
		    FormatIndString(word, CSTL_DIFFICULTY, gDifficulty),
		    (gDifficulty & 3) * 2 + 2, amount);
		WaitClickToContinue(96, 176);
		gPersonalGold10 += amount;
		CheckCareerOver();
		menu = GetCStr(CSTR_CREW_SWAGGERS_OFF_SQUANDER);
		HandToHand(&menu);
		if (gDifficulty < DIFFICULTY_SWASHBUCKLER) {
			part = FormatHandle(GetCStr(CSTR_ADVANCE_LEVEL),
			    FormatIndString(word, CSTL_DIFFICULTY, gDifficulty + 1));
			AppendHandleToString(menu, part);
			DisposeHandle(part);
		}
		choice = ShowMenuHandle(16, 64, menu);
		DisposeHandle(menu);
		if (choice == PLUNDER_RETIRE && ConfirmAction(CSTR_END_GAME))
			return CAREER_OVER;
		if (choice == PLUNDER_ADVANCE)
			gDifficulty++;
		NewExpedition();
	}
	return CAREER_IN_TOWN;
}

/* The ship is careened and refitted: 4 x 26 days pass, a new party. */
NewExpedition()
{
	ShowCStrWindow(8, 8, CSTR_SHIP_CAREENED_REFITTED_PROVISIONS);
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
	unsigned prices[MAX_SHIPS];	/* ShipPriceList's, then the trade rows */
	unsigned amounts[NUM_TRADE_ROWS];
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
			FormatIndString(message, CSTL_SHIPWRIGHT, SHIPWRIGHT_SOLD);
			do {
				menu = ShipPriceList(SHIPWRIGHT_SELL, prices);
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
			FormatIndString(message, CSTL_SHIPWRIGHT, SHIPWRIGHT_REPAIRED);
			do {
				menu = ShipPriceList(SHIPWRIGHT_REPAIR, prices);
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
		for (i = ROW_GOLD; i < ROW_CANNON; i++) {
			amounts[i] = (gCurrentCity->citizens100 + 10) * priceBase / 150;
			amounts[i] += RANDOM(amounts[i]);
			prices[i] = priceBase / 50 + 3 - i / 2;
			if (gCurrentCity->flags & 1 << 3 - i)
				prices[i] = (prices[i] >> 1) + 1;
			if (i > 1 && gCurrentCity->flags & 1 << 6 - i)
				prices[i] <<= 1;
		}
		if ((amounts[ROW_GOLD] *= 15) > 2500)
			amounts[ROW_GOLD] = 2500;
		prices[ROW_GOLD] = 1;
		prices[ROW_CANNON] = 5;
		amounts[ROW_CANNON] = 0;
		if (gMerchantGold != 0xFFFF)
			amounts[ROW_GOLD] = gMerchantGold;
		goldBefore = gParty.gold10;
		TradeScreen(TRADE_MERCHANT, amounts, prices);
		gMerchantGold = amounts[ROW_GOLD];
		if (ABS(goldBefore - gParty.gold10) > 20) {
			i = gCurrentCity->prosperity * 19 / 20 + 12;
			if (i > 255)
				i = 255;
			gCurrentCity->prosperity = i;
		}
	}
}

/*
 * The shipwright's menu: mode SHIPWRIGHT_SELL sells ships ((10 - damage) *
 * (type + 1) * 5 each), SHIPWRIGHT_REPAIR repairs them (damage * (type + 1) * 5). The prices go to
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
	AppendCStringToHandle(list, FormatIndString(word, CSTL_SHIPWRIGHT, SHIPWRIGHT_NO_THANKS));
	for (i = 0, ship = gParty.ships; i < gParty.shipCount; i++, ship++) {
		type = (unsigned char)SHIP_TYPE(*ship);
		price = SHIP_DAMAGE(*ship);
		if (mode == SHIPWRIGHT_SELL)
			price = 10 - price;
		price *= ((int)type + 1) * 5;
		prices[i] = price;
		if (SHIP_DAMAGE(*ship))
			FormatIndString(damagedWord, CSTL_SHIP_TYPES, SHIP_TYPES_DAMAGED);
		else
			damagedWord[0] = 0;
		if (type == SHIP_FRIGATE && gEra < ERA_1640)
			type = SHIP_FAST_GALLEON;
		src = FormatCString(FormatIndString(fmt, CSTL_SHIPWRIGHT,
		    price ? SHIPWRIGHT_PRICE : SHIPWRIGHT_NO_DAMAGE),
		    FormatIndString(word, CSTL_SHIP_TYPES, type), damagedWord, price);
		AppendHandleToString(list, src);
		DisposeHandle(src);
	}
	return list;
}

/*
 * The town menu: governor, tavern, merchant, divide the plunder, travel,
 * leave. Three days pass for each choice except travelling. Returns
 * CAREER_AT_SEA when leaving, CAREER_OVER to end the game.
 */
TownMenu()
{
	int days;
	unsigned char again;

	again = CAREER_IN_TOWN;
	if (gGameFlags & GF_LOADED_GAME) {
		days = 0;
		gGameFlags &= ~GF_LOADED_GAME;
	} else
		days = 3;
	while (again == CAREER_IN_TOWN) {
		if (days > 0)
			AdvanceDays(days, 16, 144);
		days = 3;
		if (gCurrentCity->citizens100 < 6)
			gVisitFlags |= VF_GOVERNOR_DONE;
		gDisabledChoices = gVisitFlags & (VF_NO_DIVIDE | VF_GOVERNOR_DONE);
		switch (ShowCStrMenuFormatted(112, 120, CSTR_BUSTLING_ACTIVITY_WHAT_WILL, gCurrentCity->name)) {
		case TOWN_GOVERNOR:
			VisitGovernor();
			break;
		case TOWN_TAVERN:
			VisitTavern();
			break;
		case TOWN_MERCHANT:
			VisitMerchant();
			break;
		case TOWN_DIVIDE:
			again = DividePlunder();
			break;
		case TOWN_INFORMATION:
			TravelMenu();
			days = 0;
			break;
		case TOWN_LEAVE:
			again = CAREER_AT_SEA;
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
	for (i = 0, v = gVillains; i < MAX_VILLAINS; i++, v++) {
		if (v->nationPlus1 && (v->town & VILLAIN_TOWN) == gCurrentCityIndex) {
			ShowCStrWindowFormatted(32, 64, CSTR_SPOT_EVIL_SPANIARD_SNEAKING, v->id);
			WaitClickToContinue(96, 176);
#if FIX_BUGS
			/* fix for bug 1.5 (original_game_bugs.md): he leaves this town */
			gCurrentCity->villainPresent = 0;
#endif
			v->town = RANDOM(gTownCount);
			StopCurrentSound();
			if (Duel(ANIM_ALLEY, v->id, -1, 0) == FIGHT_WON) {	/* -1: NATION_NONE */
				v->nationPlus1 = 0;
				PreloadResource(RT_ANIM, ANIM_SPANIARD);
				PreloadResource(RT_CSTR, CSTR_SKILLED_ABLE_SWORDSMAN_I);
				SelectSound(TUNE_GROUP_GOOD_NEWS, XbiosRandom() & 7);
				DrawPicture(136, 88, ANIM_SPANIARD);
				ShowCStrWindowFormatted(8, 8, CSTR_SKILLED_ABLE_SWORDSMAN_I,
				    FormatIndString(relativeName, CSTL_RELATIVES, gLostRelative));
				PlaySelectedSound(TUNE_GROUP_KEEP, -1);
				WaitClickToContinue(96, 176);
				AddTreasureMapPiece(SITE_RELATIVE);
				StopCurrentSound();
			}
#if FIX_BUGS
			/* fix for bug 1.5 (original_game_bugs.md): a villain who got away is in the flee town */
			if (v->nationPlus1)
				gCityData.cities[v->town].villainPresent = 1;
#endif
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
	message = CSTR_MEN_SCALE_WALLS_FORT;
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
			SetupCoastalBattle(&battle, COAST_TOWN_ATTACK);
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
		gEncounterShip[SR_TYPE] = SHIP_FORT;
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
		message = CSTR_MEN_ENTER_TOWN_ENCOUNTER;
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
	rec.opponent = OPP_CAPTAIN;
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
 * attack, sneak in, or leave. Returns CAREER_AT_SEA to leave, CAREER_IN_TOWN to
 * enter the town.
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
	result = ARRIVE_UNDECIDED;
	ClearScreen();
	if (gCurrentCity->forts > 1)
		fortText = FormatCString(FormatIndString(fortLine, CSTL_TOWN_ARRIVAL_LINES,
		    overland ? ARRIVAL_FORTS_LAND : ARRIVAL_FORTS),
		    FormatIndString(word, CSTL_NUMBER_WORDS, gCurrentCity->forts));
	else if (gCurrentCity->forts == 1)
		fortText = FormatCString(FormatIndString(word, CSTL_TOWN_ARRIVAL_LINES,
		    overland ? ARRIVAL_ONE_FORT_LAND : ARRIVAL_ONE_FORT));
	else
		fortText = 0;
	if (gCurrentCityIndex == gTreasureFleetTown) {
		fleetText = NewHandle(0L);
		AppendCStringToHandle(fleetText, FormatIndString(word, CSTL_TOWN_ARRIVAL_LINES, ARRIVAL_FLEET));
	}
	if (gCurrentCityIndex == gSilverTrainTown) {
		if (!fleetText)
			fleetText = NewHandle(0L);
		AppendCStringToHandle(fleetText, FormatIndString(word, CSTL_TOWN_ARRIVAL_LINES, ARRIVAL_TRAIN));
	}
	text = FormatHandle(GetCStr(CSTR_ARRIVED_LOVELY),
	    FormatIndString(word, CSTL_TOWN_ARRIVAL_LINES, overland ? ARRIVAL_INLAND : ARRIVAL_SEASIDE),
	    gCurrentCity->name,
	    fortText, FormatIndString(nationAdj, CSTL_NATION_ADJ, gCityNation), fleetText);
	if (fortText)
		DisposeHandle(fortText);
	if (fleetText)
		DisposeHandle(fleetText);
	DrawPicture(164, 64, overland ? ANIM_TOWN2_B : ANIM_TOWN2);
	Setcolor(FLAG_COLOR, gNationFlagColors[gCurrentCity->nation]);
	FormatIndString(word, CSTL_TOWN_ARRIVAL_LINES,
	    gPartyLocation & LOC_ON_FOOT ? ARRIVAL_MARCH_IN : ARRIVAL_SAIL_IN);
	while (result == ARRIVE_UNDECIDED) {
		ShowTextWindowHandle(2, 2, text);
		choice = ShowCStrMenuFormatted(2, 72, CSTR_WHAT_WILL_DO, word);
		gVisitFlags &= VF_GOVERNOR_DONE | VF_TAVERN_DONE;
		if (gLastVisitedCity != gCurrentCityIndex) {
			gMerchantGold = 0xFFFF;
			gVisitFlags = 0;
		}
		gLastVisitedCity = gCurrentCityIndex;
		switch (choice) {
		case ARRIVE_ENTER:
			welcome = gReputation[gCityNation] + gCurrentCity->attitude - gParty.crew / 100.0;
			welcome *= XbiosRandom() / 65536.0;
			if (welcome > -0.5 || !gCurrentCity->forts)
				result = CAREER_IN_TOWN;
			else {
				ClearScreen();
				ShowCStrWindow(8, 16, CSTR_APPROACH_TOWN_FORT_OPENS);
				if (welcome <= -1.0 && gPartyLocation == LOC_IN_PORT) {
					ShowCStrWindow(8, 48, CSTR_ONE_SHIPS_SUNK);
					WaitClickToContinue(96, 176);
					RemoveShip(RANDOM(gParty.shipCount), 0, 1);
					result = CAREER_AT_SEA;
				} else
					WaitClickToContinue(96, 176);
			}
			break;
		case ARRIVE_ATTACK:
			AttackTown();
			result = CAREER_AT_SEA;
			break;
		case ARRIVE_SNEAK:
			gVisitFlags |= VF_NO_DIVIDE | VF_TAVERN_DONE;
			if (gCurrentCity->attitude * gFame > -(int)(XbiosRandom() % 50))
				result = CAREER_IN_TOWN;
			else {
				ShowCStrWindow(16, 16, CSTR_SNEAK_INTO_TOWN_RECOGNIZED);
				(void)Duel(ANIM_ALLEY, OPP_GUARD, gCurrentCity->nation, 1);
				result = CAREER_AT_SEA;
			}
			break;
		case ARRIVE_LEAVE:
			ClearScreen();
			result = CAREER_AT_SEA;
			break;
		}
	}
	DisposeHandle(text);
	return result;
}
