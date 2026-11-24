/*
 * tavern.c - the tavern (module 23, 0x21B40-0x2214D).
 *
 * Telling your exploits, recruiting men, the traveller who sells news of a
 * town, the scruffy pirate with a piece of a treasure map.
 */
#include "pirates.h"

#define CSTR_TAVERNKEEPER_LISTENS_INTEREST_DESCRIBE 162
#define CSTR_LOOK_ITS_SEA_DOG	276
#define CSTR_TRAVELLER_FROM_OFFERS_SELL	277
#define CSTR_DARK_CORNER_TAVERN_SCRUFFY	278

#define ALL_MAP_PIECES	31

/* the menus' first choices */
#define CHOICE_SIGN_UP	0	/* CStr 276: "sign them up?" */
#define CHOICE_BUY_MAP	0	/* CStr 278: "Buy the map" */

#define NO_OFFER	5	/* TavernInfoSeller's price: no traveller */

/* InquireAboutVillains' informants (CSt#28) */
#define INFORMANT_PATRONS	1
#define INFORMANT_TRAVELLERS	2


/* picture variants of each town's tavernkeeper, kept between visits */
static unsigned char gTavernPictureVariants[MAX_CITIES][2];

/*
 * The tavernkeeper listens to the story of your last notable deed
 * (from the ship's log).
 */
TavernTellExploits()
{
	char word[32];
	char buf[32];
	char **text;
	char **format;
	int exploit;		/* enum LogType */
	unsigned char *variants;
	register LogEntry *entry;

	variants = gTavernPictureVariants[gCurrentCityIndex];
	DrawPictureEx(8, 88, ANIM_TAV, variants[0], variants[1]);
	GetLastPictureVariants(variants, variants + 1);
	entry = &gLog[gLogCount - 1];
	if (entry->type == LOG_VISIT)		/* skip this visit */
		entry--;
	/* skip villains, news and missions: back to the last exploit */
	while ((entry->type >= LOG_VILLAIN && entry->type <= LOG_SILVER_TRAIN || entry->type >= LOG_SAVED)
	    && entry >= gLog)
		entry--;
	if (entry < gLog || entry->type == LOG_VISIT && entry->param == gCurrentCityIndex)
		exploit = 0;
	else
		exploit = entry->type & LOG_TYPE_MASK;
	format = FormatHandle(GetCStr(CSTR_TAVERNKEEPER_LISTENS_INTEREST_DESCRIBE),
	    FormatIndString(buf, CSTL_TAVERN_EXPLOITS, exploit));
	switch (exploit) {
	case LOG_VISIT:
	case LOG_PLUNDERED:
	case LOG_ATTACK_REPULSED:
		text = FormatHandle(format, gCities[entry->param].name);
		break;
	case LOG_PROMOTED:
		text = FormatHandle(format,
		    FormatIndString(buf, CSTL_NATION_ADJ_ARTICLE, entry->param >> 6),
		    FormatIndString(word, CSTL_RANK_TITLES, entry->param & 0x3F));
		break;
	case LOG_SHIP_CAPTURED:
	case LOG_SHIP_SUNK:
	case LOG_SHIP_ENGAGED:
		FormatIndString(word, CSTL_SHIP_TYPES, SHIP_TYPE(entry->param));
		LOWER_FIRST(word);
		text = FormatHandle(format,
		    FormatIndString(buf, CSTL_NATION_ADJ_ARTICLE, entry->param >> 4),
		    word);
		break;
	default:
		text = format;
		break;
	case LOG_RELATIVE_FOUND:
		text = FormatHandle(format,
		    FormatIndString(buf, CSTL_RELATIVES, entry->param));
		break;
	case LOG_TOWN_CAPTURED:
		text = FormatHandle(format, gCities[entry->param >> 2].name,
		    FormatIndString(buf, CSTL_NATION_ADJ, entry->param & 3));
		break;
	}
	if (format != text)
		DisposeHandle(format);
	ShowTextWindowHandle(16, 16, text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);
}

/*
 * Men willing to sign on: more in big towns and for a famous captain,
 * at least a minimum on a small crew, at most what the fleet can carry.
 * Returns 1 if the offer was made.
 */
TavernRecruit()
{
	char rankTitle[16];
	char fame[16];
	register int men;
	register int n;

	n = gCurrentCity->citizens100;
	n += RANDOM(n);
	men = (long)n * (gFame + 7 - gDifficulty) / 9;
	n = (4 - gDifficulty) * 6;
	if (gParty.crew < n * 4 && men < n)
		men = n;
	n = (gParty.fleetPoints + gParty.shipCount * 2) * 16;
	if (gParty.crew + men > n)
		men = n - gParty.crew;
	if (men <= 2 || gVisitFlags & VF_TAVERN_DONE)
		return 0;
	ClearScreen();
	DrawPicture(8, 88, ANIM_CREW);
	if (ShowCStrMenuFormatted(48, 2, CSTR_LOOK_ITS_SEA_DOG, FameWord(fame),
	    FormatIndString(rankTitle, CSTL_RANK_TITLES, gRank[gCityNation]),
	    gPlayerName, men) == CHOICE_SIGN_UP)
		gParty.crew += men;
	return 1;
}

/*
 * A traveller offers news of town for price gold (NO_OFFER means no
 * offer). Returns 1 if the offer was made.
 */
TavernInfoSeller(town, price)
int town, price;
{
	int choice;
	register City *city;

	city = &gCities[town];
	if (price == NO_OFFER)
		return 0;
	ClearScreen();
	DrawPicture(8, 8, ANIM_INFORMAN);
	choice = ShowCStrMenuFormatted(176, 112, CSTR_TRAVELLER_FROM_OFFERS_SELL, city->name, price);
	if (choice == MENU_YES && PayGold(price)) {
		city->flags |= CITY_KNOWN;
		ShowCityInfo(city, 176, 2);
		WaitClickToContinue(96, 176);
		InquireAboutVillains(INFORMANT_TRAVELLERS, town);
	}
	return 1;
}

/*
 * One time in five a scruffy pirate sells a piece of a treasure map for
 * 500 gold. Returns 1 if the offer was made.
 */
TavernMapSeller()
{
	if (gHiddenSites[SITE_TREASURE].pieces == ALL_MAP_PIECES || RANDOM(5))
		return 0;
	ClearScreen();
	DrawPicture(152, 88, ANIM_MAP);
	if (ShowCStrMenu(8, 16, CSTR_DARK_CORNER_TAVERN_SCRUFFY) == CHOICE_BUY_MAP && PayGold(50))
		AddTreasureMapPiece(SITE_TREASURE);
	return 1;
}

/* A visit to the tavern. */
VisitTavern()
{
	int price;
	int town;
	unsigned lastDay;

	ClearScreen();
	TavernTellExploits();
#if COPY_PROTECTION
	VerifyVectorsB();	/* VerifyLoaderVectors_B, renamed for the 16-character symbol limit */
#endif
	TavernRecruit();
	do {
		gVisitFlags |= VF_TAVERN_DONE;
		CheckEvilSpaniardInTown();
		price = RANDOM(10) + 5;	/* 5 .. 14; NO_OFFER: none */
		town = RANDOM(gTownCount);
	} while (gCities[town].flags & CITY_KNOWN && price != NO_OFFER);
	TavernInfoSeller(town, price);
	if ((gMission.type == MISSION_LETTER || gMission.type == MISSION_DOCUMENTS)
	    && gMission.targetTown == gCurrentCityIndex)
		MissionReached();
	TavernMapSeller();
	lastDay = gLastEncounterDay;
	gLastEncounterDay = gYearsInEra * DAYS_PER_YEAR + gDay;
	if (gLastEncounterDay - lastDay > DAYS_PER_MONTH)
		ShowShipsLog(LOG_PAGE_TAVERN);
	InquireAboutVillains(INFORMANT_PATRONS, gCurrentCityIndex);
}
