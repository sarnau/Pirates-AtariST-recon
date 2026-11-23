/*
 * tavern.c - the tavern (module 23, 0x21B40-0x2214D).
 *
 * Telling your exploits, recruiting men, the traveller who sells news of a
 * town, the scruffy pirate with a piece of a treasure map.
 */

#define RT_CSTL			0x43537423L	/* 'CSt#' */
#define CSTL_RANK_TITLES	4
#define CSTL_NATION_ADJ		9
#define CSTL_SHIP_TYPES		11
#define CSTL_RELATIVES		13
#define CSTL_NATION_ADJ_ARTICLE	16
#define CSTL_TAVERN_EXPLOITS	142

#define CSTR_TAVERNKEEPER_LISTENS 162
#define CSTR_LOOK_ITS_SEA_DOG	276
#define CSTR_TRAVELLER_OFFERS	277
#define CSTR_SCRUFFY_PIRATE	278

#define ANIM_CREW	7
#define ANIM_MAP	12
#define ANIM_INFORMAN	32
#define ANIM_TAV	50

#define CITY_KNOWN	0x80
#define VF_TAVERN_DONE	2L
#define MISSION_LETTER	1
#define MISSION_DOCUMENTS 2
#define ALL_MAP_PIECES	31

/* XBIOS Random(), cut to 16 bits, modulo n */
#define RANDOM(n)	((unsigned)XbiosRandom() % (n))

typedef struct City {
	unsigned char flags;	/* +0 CITY_KNOWN ... */
	unsigned char x, y;	/* +1 */
	unsigned char nation;	/* +3 */
	unsigned char forts;	/* +4 */
	unsigned char soldiers10; /* +5 */
	unsigned char citizens100; /* +6 */
	unsigned char gold1000;	/* +7 */
	unsigned char prosperity; /* +8 */
	char attitude;		/* +9 */
	char evilSpaniard;	/* +10 */
	unsigned char daughter;	/* +11 */
	char name[16];		/* +12 */
} City;

typedef struct {
	int day;
	unsigned char type;
	unsigned char param;
} LogEntry;

typedef struct {
	unsigned char x, y;
	unsigned crew;		/* +0x02 */
	unsigned char cannon;	/* +0x04 */
	unsigned char nation;	/* +0x05 */
	unsigned gold10;	/* +0x06 */
	unsigned char foodHi;	/* +0x08 */
	unsigned char goodsTons; /* +0x09 */
	unsigned char cargo2Tons; /* +0x0A */
	unsigned char unused0B;
	unsigned char foodLo;	/* +0x0C */
	unsigned char fleetPoints; /* +0x0D */
	unsigned char shipCount; /* +0x0E */
	unsigned char unused0F;
	unsigned char morale;	/* +0x10 */
	unsigned char unused11, unused12;
	unsigned char ships[8];	/* +0x13 */
	unsigned char spareShip; /* +0x1B */
} Party;

typedef struct {
	char type;		/* MISSION_... */
	char unused1;
	char targetTown;	/* +2 */
} Mission;

typedef struct {
	unsigned char pieces;	/* bit mask of the map pieces found */
} HiddenSite;

extern Party gParty;
extern City gCities[];
extern City *gCurrentCity;
extern int gCurrentCityIndex;
extern unsigned gTownCount;
extern int gCityNation;
extern LogEntry gLog[];
extern int gLogCount;
extern char gFame;
extern unsigned char gDifficulty;
extern unsigned char gRank[];
extern char gPlayerName[];
extern long gVisitFlags;
extern HiddenSite gHiddenSites[];
extern Mission gMission;
extern int gDay, gYearsInEra;
extern unsigned gLastEncounterDay;

extern long XbiosRandom();
extern char *FormatIndString(), *FameWord();
extern char **GetCStr(), **FormatHandle();

/* picture variants of each town's tavernkeeper, kept between visits */
static unsigned char gTavernPictureVariants[42][2];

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
	int exploit;
	unsigned char *variants;
	register LogEntry *entry;

	variants = gTavernPictureVariants[gCurrentCityIndex];
	DrawPictureEx(8, 88, ANIM_TAV, variants[0], variants[1]);
	GetLastPictureVariants(variants, variants + 1);
	entry = &gLog[gLogCount - 1];
	if (entry->type == 1)
		entry--;
	while ((entry->type >= 9 && entry->type <= 21 || entry->type >= 27)
	    && entry >= gLog)
		entry--;
	if (entry < gLog || entry->type == 1 && entry->param == gCurrentCityIndex)
		exploit = 0;
	else
		exploit = entry->type & 0x3F;
	format = FormatHandle(GetCStr(CSTR_TAVERNKEEPER_LISTENS),
	    FormatIndString(buf, CSTL_TAVERN_EXPLOITS, exploit));
	switch (exploit) {
	case 1:
	case 3:
	case 23:
		text = FormatHandle(format, gCities[entry->param].name);
		break;
	case 2:
		text = FormatHandle(format,
		    FormatIndString(buf, CSTL_NATION_ADJ_ARTICLE, entry->param >> 6),
		    FormatIndString(word, CSTL_RANK_TITLES, entry->param & 0x3F));
		break;
	case 4:
	case 5:
	case 6:
		FormatIndString(word, CSTL_SHIP_TYPES, entry->param & 15);
		if (word[0] >= 'A' && word[0] <= 'Z')
			word[0] += 32;
		text = FormatHandle(format,
		    FormatIndString(buf, CSTL_NATION_ADJ_ARTICLE, entry->param >> 4),
		    word);
		break;
	default:
		text = format;
		break;
	case 26:
		text = FormatHandle(format,
		    FormatIndString(buf, CSTL_RELATIVES, entry->param));
		break;
	case 22:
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
	n += n ? RANDOM(n) : 0;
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
	if (!ShowCStrMenuFormatted(48, 2, CSTR_LOOK_ITS_SEA_DOG, FameWord(fame),
	    FormatIndString(rankTitle, CSTL_RANK_TITLES, gRank[gCityNation]),
	    gPlayerName, men))
		gParty.crew += men;
	return 1;
}

/*
 * A traveller offers news of town for price gold (price 5 means no
 * offer). Returns 1 if the offer was made.
 */
TavernInfoSeller(town, price)
int town, price;
{
	int choice;
	register City *city;

	city = &gCities[town];
	if (price == 5)
		return 0;
	ClearScreen();
	DrawPicture(8, 8, ANIM_INFORMAN);
	choice = ShowCStrMenuFormatted(176, 112, CSTR_TRAVELLER_OFFERS, city->name, price);
	if (choice == 0 && PayGold(price)) {
		city->flags |= CITY_KNOWN;
		ShowCityInfo(city, 176, 2);
		WaitClickToContinue(96, 176);
		InquireAboutVillains(2, town);
	}
	return 1;
}

/*
 * One time in five a scruffy pirate sells a piece of a treasure map for
 * 500 gold. Returns 1 if the offer was made.
 */
TavernMapSeller()
{
	if (gHiddenSites[0].pieces == ALL_MAP_PIECES || RANDOM(5))
		return 0;
	ClearScreen();
	DrawPicture(152, 88, ANIM_MAP);
	if (!ShowCStrMenu(8, 16, CSTR_SCRUFFY_PIRATE) && PayGold(50))
		AddTreasureMapPiece(0);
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
	VerifyVectorsB();	/* VerifyLoaderVectors_B, renamed for the 16-character symbol limit */
	TavernRecruit();
	do {
		gVisitFlags |= VF_TAVERN_DONE;
		CheckEvilSpaniardInTown();
		price = RANDOM(10) + 5;
		town = gTownCount ? RANDOM(gTownCount) : 0;
	} while (gCities[town].flags & CITY_KNOWN && price != 5);
	TavernInfoSeller(town, price);
	if ((gMission.type == MISSION_LETTER || gMission.type == MISSION_DOCUMENTS)
	    && gMission.targetTown == gCurrentCityIndex)
		MissionReached();
	TavernMapSeller();
	lastDay = gLastEncounterDay;
	gLastEncounterDay = gYearsInEra * 360 + gDay;
	if (gLastEncounterDay - lastDay > 30)
		ShowShipsLog(1);
	InquireAboutVillains(1, gCurrentCityIndex);
}
