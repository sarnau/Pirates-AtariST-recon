/*
 * career.c - the career loop and its bookkeeping (module 9, 0x18218-0x19AF5).
 *
 * PlayCareer runs one career: GameMainLoop alternates between sailing and
 * visiting towns until a longjmp to gCareerJmpBuf ends it.  Also here: the
 * calendar (AdvanceDays), the ship's log, morale, crew and hold checks,
 * losing ships, prison, treasure-map pieces and villain rumours.
 */
#include <osbind.h>
#include <setjmp.h>

typedef char **Handle;

typedef struct {
	int	h, v;
} Point;

typedef struct {
	int	what;
	long	message;
	long	when;
	Point	where;
	int	modifiers;
} EventRecord;

/* one ship: type in bits 0..3, damage in bits 4..7 */
#define SHIP_TYPE(s)	((s) & 15)
#define SHIP_DAMAGE(s)	(((s) & 0xF0) >> 4)

typedef struct {
	unsigned char	x, y;
	unsigned	crew;		/* +2 */
	unsigned char	cannon;		/* +4 */
	unsigned char	nation;
	unsigned	gold10;		/* +6 */
	unsigned char	foodTons;	/* +8 */
	unsigned char	goodsTons;
	unsigned char	cargo2Tons;
	unsigned char	unused0b;
	unsigned char	foodFrac;	/* +12 */
	unsigned char	fleetPoints;
	unsigned char	shipCount;	/* +14 */
	unsigned char	unused0f;
	char		morale;		/* +16 */
	unsigned char	unused11, unused12;
	char		ships[8];	/* +19 */
	char		spareShip;
} Party;

typedef struct {
	unsigned char	flags, x, y, nation;
	unsigned char	forts, soldiers10, citizens100, gold1000;
	unsigned char	prosperity;
	char		attitude;
	unsigned char	villainPresent, daughter;
	char		name[16];	/* +12 */
} City;

typedef struct {
	unsigned char	treasureFleetRoute[16];
	unsigned char	silverTrainRoute[16];
	int		cityCount;	/* +32 */
	City		cities[42];	/* +34 */
} CityResource;

typedef struct {
	int		day;		/* days since the start of the era */
	unsigned char	type;		/* bits 0..5: CSt#128 entry */
	unsigned char	param;
} LogEntry;

typedef struct {
	unsigned char	nationPlus1;	/* 0: no villain */
	unsigned char	id;
	unsigned char	unused2;
	unsigned char	town;
	unsigned char	trail[4];	/* towns, newest last; bit 7 = told */
} Villain;

typedef struct {
	unsigned char	pieces;		/* bit per map piece; 0x1F complete */
	unsigned char	x, y, town;
	unsigned char	unknown4[4];
} HiddenSite;

typedef struct {
	char	type;
	char	fromTown;
	char	targetTown;
	char	nation;
	char	pirate;
} Mission;

/* gGameFlags */
#define GF_FAMOUS_EXPEDITION	1
#define GF_LOADED_GAME		2
#define GF_CONTINUE_CAREER	4

/* gPartyLocation */
#define LOC_AT_SEA		0
#define LOC_IN_PORT		2

#define DAYS_PER_MONTH		30
#define DAYS_PER_YEAR		360
#define CAREER_OVER		255	/* GameMainLoop state / longjmp value */

#define MAX_LOG			64
#define LOG_SHOWN		19

#define MISSION_PIRATE		3

/* string lists (CSt#) */
#define CSTL_RANK_TITLES	4
#define CSTL_MONTHS_SHORT	5
#define CSTL_SHIP_TYPES		11
#define CSTL_NATION_NAMES	12
#define CSTL_RELATIVES		13
#define CSTL_NATION_ADJ_ARTICLE	16
#define CSTL_DIFFICULTY_ARTICLE	17
#define CSTL_INFORMANT_GROUPS	28
#define CSTL_LOG_HEADERS	30
#define CSTL_LOG_ENTRIES	128
#define CSTL_TREASURE_LOCATION	135

#define SHIP_NAME_DAMAGED	10

/* strings (CStr) */
#define CSTR_SILVER_TRAIN	64
#define CSTR_TREASURE_FLEET	65
#define CSTR_HIDES		75
#define CSTR_TOBACCO		76
#define CSTR_SUGAR		77
#define CSTR_LEFT_FOR		142
#define CSTR_IS_NOW_IN		143
#define CSTR_CREW_TOO_SMALL_MAN	148
#define CSTR_MORE_CARGO_THAN_WILL 149
#define CSTR_DO_NOT_ENOUGH_CREWMEN 164
#define CSTR_LIEUTENANT_CONFRONTS 264
#define CSTR_SAILING_MASTER_WARNS_MEN 265
#define CSTR_QUITE_FAMILIAR	279
#define CSTR_CREW_RUSHES_OFF	284
#define CSTR_CREW_SCATTERS	285
#define CSTR_LAST_SHIP_GONE	286
#define CSTR_ONE_DAY_SMALL_SHIP	287
#define CSTR_MEN_FLEE_PANIC	302
#define CSTR_MONTHS_PASS	303
#define CSTR_FORMER_COMRADES	316
#define CSTR_SAILING_MASTER_WARNS_WEVE 336
#define CSTR_MISSION_REACHED	330

#define ANIM_PRISON		15
#define ANIM_CAST		38
#define ANIM_DECK		103
#define NATION_UNKNOWN		5

#define TRADE_OVERBOARD		1

#define EVERY_EVENT		0xFFFF
#define RT_DATA			0x44617461L	/* 'Data' */
#define DATA_HIDDEN_SITE_POINTS	2

extern Party gParty;
extern CityResource gCityData;
extern City *gCurrentCity;
extern int gCurrentCityIndex;
extern unsigned char gSavedCityIndex;
extern int gCityNation;
extern int gTownCount;
extern unsigned char gGameFlags;
extern unsigned char gEra;
extern int gDay;
extern int gMonth;
extern int gYearsInEra;
extern unsigned char gYearsElapsed;
extern unsigned char gWounds;
extern unsigned char gSpecialSkill;
extern char gFame;
extern unsigned char gDiscontent;
extern unsigned char gDifficulty;
extern char gReputation[];
extern char gNationMatrix[4][4];
extern unsigned gPersonalGold10;
extern long gVisitFlags;
extern char gPartyLocation;
extern unsigned gMerchantGold;
extern int gLastVisitedCity;
extern Handle gCargo2Name;
extern char gVoyageResume;
extern char gAnimsRunning;
extern unsigned char gNameListSel;
extern unsigned gLastEncounterDay;
extern unsigned char gTreasureFleetTown;
extern unsigned char gSilverTrainTown;
extern char gCareerEndInPort;
extern int gWrapWidth;
extern Villain gVillains[4];
extern HiddenSite gHiddenSites[3];
extern Mission gMission;
extern char gPrisoners[8];

extern int CRC16_Words[];	/* in diskchk.s: the words the CRC covers */
extern int crc_code_words;
extern double sqrt();
extern Handle GetCStr(), NewHandle(), FormatHandle(), FormatCString();
extern Handle GetResource();
extern char *FormatIndString();

extern int gLogCount;		/* commons.s */
extern LogEntry gLog[MAX_LOG];	/* commons.s: the ship's log */

static jmp_buf gCareerJmpBuf;	/* longjmp(.., 255) ends the career */

/*
 * Runs one career: after loading a game, rebuilds the derived state; a
 * famous expedition starts in the travel menu, otherwise at sea.
 */
PlayCareer()
{
	if (!(gGameFlags & GF_CONTINUE_CAREER))
		RestoreStateAfterLoad();
	if ((gGameFlags & (GF_LOADED_GAME | GF_FAMOUS_EXPEDITION)) == GF_FAMOUS_EXPEDITION) {
		TravelMenu();
		GameMainLoop(0);
	} else {
		gVoyageResume = gGameFlags != 0;
		if (gGameFlags & GF_CONTINUE_CAREER) {
			gGameFlags &= GF_LOADED_GAME | GF_FAMOUS_EXPEDITION;
			NewExpedition();
		}
		GameMainLoop(1);
	}
}

/*
 * Rebuilds the state a saved game does not hold: town count, date (from
 * the last log entry), the name of the second cargo, the current city,
 * morale and the party's location.
 */
RestoreStateAfterLoad()
{
	LogEntry *e;

	e = &gLog[gLogCount - 1];
	gTownCount = gCityData.cityCount - 2;
	gDay = e->day;
	gYearsInEra = gDay / DAYS_PER_YEAR;
	gDay -= gYearsInEra * DAYS_PER_YEAR;
	if (e->type == 27)
		gLogCount--;
	gCargo2Name = GetCStr(gEra >= 4 ? CSTR_SUGAR : gEra >= 2 ? CSTR_TOBACCO : CSTR_HIDES);
	HNoPurge(gCargo2Name);
	gCurrentCityIndex = gSavedCityIndex;
	gCurrentCity = &gCityData.cities[gCurrentCityIndex];
	ComputeMorale();
	ClearScreen();
	gCityNation = (unsigned char)gCurrentCity->nation;
	if ((gGameFlags & (GF_LOADED_GAME | GF_FAMOUS_EXPEDITION)) == GF_FAMOUS_EXPEDITION)
		gPartyLocation = LOC_AT_SEA;
	else
		gPartyLocation = LOC_IN_PORT;
	if (!(gGameFlags & GF_LOADED_GAME)) {
		gMerchantGold = -1;
		gLastVisitedCity = -1;
	}
}

/*
 * The career loop: sail (state 0) until a town is reached, then the town
 * menu, until a state of 255.  CheckCareerOver longjmps back here.
 */
GameMainLoop(state)
int state;
{
	if (!setjmp(gCareerJmpBuf))
		while (state != CAREER_OVER) {
			while (!state) {
				SailVoyage();
				CheckCrewAndHold();
				state = ArriveAtTown();
			}
			ShowTownArrival();
			state = TownMenu();
			if (state != CAREER_OVER)
				LeaveTown();
			gAnimsRunning = 0;
		}
}

/* Morale = 2 sqrt(gold / crew) - discontent + 4 - difficulty. */
ComputeMorale()
{
	int m;

	m = 2 * sqrt((double)gParty.gold10 / (double)gParty.crew);
	gParty.morale = m - gDiscontent + 4 - gDifficulty;
}

/*
 * Health index for CSt#8 (fine, good, fair, poor):
 * (gWounds + years) / (3 + (gSpecialSkill == 5)), at most 3.
 */
HealthLevel()
{
	int level;

	level = (gYearsInEra - gYearsElapsed + gWounds) / ((gSpecialSkill == 5) + 3);
	if (level > 3)
		level = 3;
	return level;
}

/*
 * A text handle: CStr headerCStr (0: none), then one line per ship,
 * "  " + its type name (+ " (damaged)").  Type 5 is named 8 before era 4.
 */
Handle
BuildShipListText(party, headerCStr)
Party *party;
int headerCStr;
{
	Handle text;
	unsigned char nameIndex;
	char buf[128];
	register int i;
	register char *ship;

	if (headerCStr) {
		text = GetCStr(headerCStr);
		HandToHand(&text);
	} else
		text = NewHandle(0L);
	for (i = 0, ship = party->ships; i < party->shipCount; i++, ship++) {
		nameIndex = (unsigned char)SHIP_TYPE(*ship);
		if (nameIndex == 5 && gEra < 4)
			nameIndex = 8;
		AppendCStringToHandle(text, "  ");
		AppendCStringToHandle(text, FormatIndString(buf, CSTL_SHIP_TYPES, nameIndex));
		if (SHIP_DAMAGE(*ship))
			AppendCStringToHandle(text,
			    FormatIndString(buf, CSTL_SHIP_TYPES, SHIP_NAME_DAMAGED));
		AppendCStringToHandle(text, "\r");
	}
	return text;
}

/*
 * Lets days pass.  Each new month runs MonthlyUpdate (its window at
 * (boxX, boxY)) and recomputes morale; at sea a low morale brings a
 * warning or a mutiny (a duel with the lieutenant).
 */
AdvanceDays(days, boxX, boxY)
int days, boxX, boxY;
{
	int month;
	int message;
	int cursorLevel;

	month = gDay / DAYS_PER_MONTH;
	gDay += days;
	if (gDay / DAYS_PER_MONTH != month) {
		for (gMonth = month + 1; gDay / DAYS_PER_MONTH >= gMonth; gMonth++) {
			MonthlyUpdate(boxX, boxY);
			ComputeMorale();
			if (!gPartyLocation && gParty.crew != 1) {
				cursorLevel = GetCursorLevel();
				ShowCursor();
				if (gParty.morale <= -4) {
					ClearScreen();
					ShowCStrWindow(32, 32, CSTR_LIEUTENANT_CONFRONTS);
					WaitClickToContinue(96, 176);
					CrewLeaves(gParty.crew / 3);
					(void)Duel(ANIM_DECK, 2, NATION_UNKNOWN, 1);
					gFame -= 4;
				} else if (gParty.morale < 0) {
					ClearScreen();
					if (gDiscontent >= 12)
						message = CSTR_SAILING_MASTER_WARNS_WEVE;
					else
						message = CSTR_SAILING_MASTER_WARNS_MEN;
					ShowCStrWindow(8, 32, message);
					WaitClickToContinue(96, 176);
				}
				if (cursorLevel < 0)
					HideCursor();
			}
			if (!(gPartyLocation & LOC_IN_PORT))
				gVisitFlags = 0;
		}
		if (gDay >= DAYS_PER_YEAR) {
			gDay -= DAYS_PER_YEAR;
			gYearsInEra++;
		}
		gMonth = gDay / DAYS_PER_MONTH;
	}
}

/*
 * Shows the last 19 log entries: mode 0 the ship's log, otherwise the
 * news (tavern / ship's news: only the news entries since the last
 * encounter).  First checks the protection code with a CRC.
 */
ShowShipsLog(mode)
int mode;
{
	char format[32];
	char name[32];
	char entryText[24];
	char word[8];
	Handle line;
	Handle dated;
	Handle text;
	char notNews;
	register int i;
	register unsigned char idx;
	register int shown;
	register LogEntry *e;

	shown = 0;
	if (CRC16_Args(CRC16_Words, crc_code_words, 0x110, 0x1964) != 0xBDC8)
		Pterm(2);
	FormatIndString(word, CSTL_LOG_HEADERS, mode);
	PtrToHand(word, &text, (long)strlen(word) + 1);
	FormatIndString(format, CSTL_LOG_ENTRIES, 0);
	i = gLogCount - LOG_SHOWN < 0 ? 0 : gLogCount - LOG_SHOWN;
	for (e = &gLog[i]; i < gLogCount; i++, e++) {
		idx = e->type & 63;
		if (mode) {
			if (idx == 22)
				idx = 19;
			else if (idx == 3)
				idx = 15;
		}
		notNews = idx <= 9 || idx >= 20;
		if (notNews && mode || !notNews && e->day > gLastEncounterDay)
			continue;
		dated = FormatCString(format,
		    FormatIndString(word, CSTL_MONTHS_SHORT, e->day % DAYS_PER_YEAR / DAYS_PER_MONTH),
		    e->day % DAYS_PER_MONTH + 1,
		    FormatIndString(entryText, CSTL_LOG_ENTRIES, idx));
		switch (idx) {
		case 1: case 3: case 11: case 12: case 13: case 14: case 15:
		case 20: case 21: case 23: case 28: case 29: case 31: case 32:
		case 33: case 35:
			if (e->param >= gTownCount) {
				DisposeHandle(dated);
				continue;
			}
			line = FormatHandle(dated, gCityData.cities[e->param].name);
			break;
		case 2:
			line = FormatHandle(dated,
			    FormatIndString(word, CSTL_NATION_ADJ_ARTICLE, e->param >> 6),
			    FormatIndString(name, CSTL_RANK_TITLES, e->param & 63));
			break;
		case 4: case 5: case 6:
			FormatIndString(name, CSTL_SHIP_TYPES, e->param & 15);
			if (name[0] >= 'A' && name[0] <= 'Z')
				name[0] += 'a' - 'A';
			line = FormatHandle(dated,
			    FormatIndString(word, CSTL_NATION_ADJ_ARTICLE, e->param >> 4), name);
			break;
		case 7: case 8: case 24: case 25: case 36:
			line = dated;
			break;
		case 9:
			gNameListSel = gNameListSel + 3 & 3;
			FormatCaptainName(gVillains[e->param >> 6].id, word);
			line = FormatHandle(dated, word, gCityData.cities[e->param & 63].name);
			gNameListSel = gNameListSel + 1 & 3;
			break;
		case 10:
			line = FormatHandle(dated,
			    FormatIndString(word, CSTL_NATION_NAMES, e->param));
			break;
		case 16: case 17: case 18:
			line = FormatHandle(dated,
			    FormatIndString(word, CSTL_NATION_NAMES, e->param & 3),
			    FormatIndString(name, CSTL_NATION_NAMES, e->param >> 2));
			break;
		case 19:
			line = FormatHandle(dated,
			    FormatIndString(word, CSTL_NATION_NAMES, e->param & 3),
			    gCityData.cities[e->param >> 2].name);
			break;
		case 22:
			line = FormatHandle(dated, gCityData.cities[e->param >> 2].name,
			    FormatIndString(word, CSTL_NATION_NAMES, e->param & 3));
			break;
		case 26:
			line = FormatHandle(dated,
			    FormatIndString(word, CSTL_RELATIVES, e->param));
			break;
		case 30: case 34:
			line = FormatHandle(dated,
			    ((char)e->param & 0xC0) >> 3 | ((char)e->type & 0xC0) >> 1 | 0x80,
			    gCityData.cities[e->param & 63].name);
			break;
		default:
			DisposeHandle(dated);
			continue;
		}
		AppendHandleToString(text, line);
		shown++;
		DisposeHandle(line);
		if (line != dated)
			DisposeHandle(dated);
	}
	if (!shown)
		AppendCStringToHandle(text, FormatIndString(word, CSTL_LOG_HEADERS, 3));
	HLock(text);
	gWrapWidth = 296;
	ShowTextWindow(0, 0, *text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);
}

/* Appends an entry to the log; a full log drops its oldest 32 entries. */
AddLogEntry(type, param)
int type, param;
{
	register LogEntry *e;

	if (gLogCount >= MAX_LOG) {
		BlockMove(&gLog[32], gLog, 128L);
		gLogCount -= 32;
	}
	e = &gLog[gLogCount];
	e->day = gYearsInEra * DAYS_PER_YEAR + gDay;
	e->type = type;
	e->param = param;
	gLogCount++;
}

/* Where the treasure fleet is bound (CStr 65). */
ShowTreasureFleet()
{
	Handle h;
	char fmt[64];
	char endName[16];
	char *place;

	FormatIndString(fmt, CSTL_TREASURE_LOCATION, 0);
	place = gTreasureFleetTown == 255
	    ? FormatIndString(endName, CSTL_TREASURE_LOCATION, 1)
	    : gCityData.cities[gTreasureFleetTown].name;
	h = FormatCString(fmt, GetCStr(CSTR_TREASURE_FLEET), place);
	HLock(h);
	ShowTextWindow(8, 80, *h);
	DisposeHandle(h);
	WaitClickToContinue(96, 176);
}

/* Where the silver train is bound (CStr 64). */
ShowSilverTrain()
{
	Handle h;
	char fmt[64];
	char endName[16];
	char *place;

	FormatIndString(fmt, CSTL_TREASURE_LOCATION, 0);
	place = gSilverTrainTown == 255
	    ? FormatIndString(endName, CSTL_TREASURE_LOCATION, 2)
	    : gCityData.cities[gSilverTrainTown].name;
	h = FormatCString(fmt, GetCStr(CSTR_SILVER_TRAIN), place);
	HLock(h);
	ShowTextWindow(8, 104, *h);
	DisposeHandle(h);
	WaitClickToContinue(96, 176);
}

/*
 * Changes the reputation with the current town's nation by delta, and with
 * the others by delta times their relation to it; crossing the line between
 * 1 and 2 stops at the line.
 */
ApplyRepChange(delta)
int delta;
{
	register int n, rep;

	gReputation[gCityNation] += delta;
	for (n = 0; n < 4; n++) {
		if (n == gCityNation)
			continue;
		rep = delta * gNationMatrix[gCityNation][n] + gReputation[n];
		if (rep >= 2 && gReputation[n] < 2)
			rep = 1;
		else if (rep < 2 && gReputation[n] >= 2)
			rep = 2;
		gReputation[n] = rep;
	}
}

/*
 * Asks about the villains seen in town (source: CSt#28 informant).  A menu
 * of the villains whose trail holds the town; each pick tells where that
 * villain went ("left for" / "is now in") and logs it.  Returns 1 if the
 * menu was shown.
 */
InquireAboutVillains(source, town)
int source, town;
{
	int matches[4];
	Handle menuText;
	Handle names;
	char buf[64];
	int nextTown;
	int choice;
	int logParam;
	register int v, slot, count;
	register Villain *villain;

	gNameListSel = gNameListSel + 3 & 3;
	count = 0;
	for (v = 0; v < 4; v++)
		if (gVillains[v].nationPlus1) {
			for (slot = -1; slot < 4; slot++)
				if ((gVillains[v].trail[slot] & 63) == town)
					break;
			if (slot < 4)
				matches[count++] = v;
		}
	if (!count) {
		gNameListSel = gNameListSel + 1 & 3;
		return 0;
	}
	names = NewHandle(0L);
	for (v = 0; v < count; v++) {
		FormatCaptainName(gVillains[matches[v]].id, buf);
		AppendCStringToHandle(names, "  ");
		AppendCStringToHandle(names, buf);
		AppendCStringToHandle(names, "?\r");
	}
	menuText = FormatHandle(GetCStr(CSTR_QUITE_FAMILIAR),
	    FormatIndString(buf, CSTL_INFORMANT_GROUPS, source), gCityData.cities[town].name, names);
	DisposeHandle(names);
	MaybeMoveHHi(menuText);
	HLock(menuText);
	do {
		if ((choice = ShowTextMenu(80, 72, *menuText)) == count)
			break;
		villain = &gVillains[matches[choice]];
		for (v = 3; v >= -1; v--)
			if ((villain->trail[v] & 63) == town) {
				nextTown = villain->trail[v - 1] & 63;
				slot = v;
			}
		villain->trail[slot] = town + 128;
		logParam = (villain - gVillains) << 6;
		if (slot > -1) {
			source = CSTR_LEFT_FOR;
			logParam += nextTown;
		} else {
			source = CSTR_IS_NOW_IN;
			logParam += town;
		}
		AddLogEntry(9, logParam);
		ShowCStrWindowFormatted((matches[choice] + 2) * 8, (14 - matches[choice]) * 8,
		    source, villain->id, gCityData.cities[logParam & 63].name);
		WaitClickToContinue(96, 176);
	} while (count != 1);
	DisposeHandle(menuText);
	gNameListSel = gNameListSel + 1 & 3;
	return 1;
}

/*
 * A fresh start after prison or a new expedition: one ship of the old
 * flagship's class, 15 tons of food, crew 16 + fame.  gold10 == 0 takes a
 * tenth of the personal share.
 */
ResetParty(gold10)
unsigned gold10;
{
	int type;

	if (!gold10) {
		gPersonalGold10 -= gPersonalGold10 / 10;
		gold10 = gPersonalGold10;
	}
	gParty.gold10 = gold10 / 10;
	gParty.ships[0] &= 7;
	type = gParty.ships[0];
	gParty.fleetPoints = type * 2 + 2;
	gParty.cannon = type * 2 + 6;
	gParty.cargo2Tons = 0;
	gParty.goodsTons = 0;
	gParty.foodTons = 15;
	gParty.foodFrac = 0;
	gParty.shipCount = 1;
	if (!(gParty.crew = gFame + 16))
		gParty.crew = 1;
	gDiscontent = 0;
	gVisitFlags = 0;
}

/* count men leave (at least one stays) and take their share of the gold. */
CrewLeaves(count)
int count;
{
	if (count >= gParty.crew)
		count = gParty.crew - 1;
	gParty.gold10 -= (long)count * gParty.gold10 / gParty.crew;
	gParty.crew -= count;
}

/*
 * Adds a map piece: site 0 pirate treasure (5 pieces), 1 lost relative,
 * 2 Inca treasure (4 pieces).  An empty site first gets a random place
 * from 'Data' 2 whose nearest town is neither the current town nor any
 * site's town.  Then ShowTreasureMap(site).
 * BUG (original): a complete site 0 ors in an uninitialised piece.
 */
AddTreasureMapPiece(site)
int site;
{
	char **res;
	register int n, piece;
	register HiddenSite *rec;

	rec = &gHiddenSites[site];
	if (!rec->pieces) {
		res = GetResource(RT_DATA, DATA_HIDDEN_SITE_POINTS);
		if (!*res)
			LoadResource(res);
		do {
			n = (unsigned)Random() % 112 * 2;
			rec->x = (*res)[n];
			rec->y = (*res)[n + 1];
			n = NearestTown(rec->x, rec->y, gTownCount);
		} while (gCurrentCityIndex == n || gHiddenSites[0].town == n
		    || gHiddenSites[1].town == n || gHiddenSites[2].town == n);
		rec->town = n;
	}
	if (!site) {
		n = rec->pieces;
		if ((n & 31) != 31)
			do
				piece = 16 >> (unsigned)Random() % 5;
			while (n & piece);
		rec->pieces = n | piece;
		if (!gDifficulty)
			rec->pieces = 31;
	} else {
		n = rec->pieces;
		if ((n & 15) != 15) {
			do
				piece = 8 >> ((unsigned)Random() & 3);
			while (n & piece);
			rec->pieces = n | piece;
		}
		if ((rec->pieces & 15) == 15)
			rec->pieces = 31;
	}
	ShowTreasureMap(site);
}

/*
 * Ends the career (longjmp 255) at the end of a famous expedition, or when
 * the captain is too old and ill.
 */
CheckCareerOver()
{
	gCareerEndInPort = gPartyLocation & LOC_IN_PORT;
	if (gGameFlags & GF_FAMOUS_EXPEDITION) {
		ShowCStrWindow(24, 104, CSTR_CREW_RUSHES_OFF);
		WaitClickToContinue(96, 176);
		longjmp(gCareerJmpBuf, CAREER_OVER);
	}
	if (HealthLevel() == 3) {
		ShowCStrWindow(24, 104, CSTR_CREW_SCATTERS);
		WaitClickToContinue(96, 176);
		longjmp(gCareerJmpBuf, CAREER_OVER);
	}
}

/*
 * Removes ship index.  The last ship: the captain is put ashore next to
 * the town (inPort) or cast away on an island, then imprisoned.
 * Otherwise, unless keepCargo, the ship's share of gold and cargo is lost.
 */
RemoveShip(index, keepCargo, inPort)
int index, keepCargo, inPort;
{
	unsigned shipPoints;
	unsigned food;
	double share;
	char word[64];
	register int i;

	if (gParty.shipCount == 1) {
		ClearScreen();
		if (inPort) {
			DrawPicture(16, 64, ANIM_PRISON);
			ShowCStrWindowFormatted(8, 8, CSTR_MEN_FLEE_PANIC, gCurrentCity->name);
			PlacePartyNextToTown(gCurrentCity);
		} else {
			DrawPicture(24, 72, ANIM_CAST);
			ShowCStrWindow(8, 8, CSTR_LAST_SHIP_GONE);
			PlaceCastawayOnIsland();
		}
		gVoyageResume = 0;
		Imprisoned();
		ShowCStrWindowFormatted(8, 120, inPort ? CSTR_FORMER_COMRADES : CSTR_ONE_DAY_SMALL_SHIP,
		    FormatIndString(word, CSTL_DIFFICULTY_ARTICLE, gDifficulty));
		WaitClickToContinue(96, 176);
	} else {
		shipPoints = SHIP_TYPE(gParty.ships[index]) * 2 + 2;
		share = (double)shipPoints / (double)gParty.fleetPoints;
		gParty.fleetPoints -= shipPoints;
		for (i = index; i < 8; i++)
			gParty.ships[i] = gParty.ships[i + 1];
		gParty.shipCount--;
		if (!keepCargo) {
			gParty.gold10 -= (unsigned)(gParty.gold10 * share);
			food = gParty.foodTons << 8 | gParty.foodFrac;
			food -= (unsigned)(food * share + 0.5);
			gParty.foodTons = food >> 8;
			gParty.foodFrac = food & 255;
			gParty.goodsTons -= (unsigned char)(unsigned)(gParty.goodsTons * share + 0.5);
			gParty.cargo2Tons -= (unsigned char)(unsigned)(gParty.cargo2Tons * share + 0.5);
			gParty.cannon -= (unsigned char)(unsigned)(gParty.cannon * share);
		}
	}
}

/*
 * Too few men for the ships: the player picks a ship to abandon.  Too
 * much cargo for the hold: the trade screen throws some overboard.
 * Repeats until both fit.
 */
CheckCrewAndHold()
{
	int freeTons;
	unsigned amounts[5];
	int prices[5];
	Handle items;
	int cursorLevel;
	register int i;

	cursorLevel = GetCursorLevel();
	for (;;) {
		if (gParty.shipCount * 8 > gParty.crew) {
			if (cursorLevel < 0)
				ShowCursor();
			if (gParty.shipCount == 1) {
				gWrapWidth = 192;
				ShowCStrWindow(48, 48, CSTR_DO_NOT_ENOUGH_CREWMEN);
				WaitClickToContinue(96, 176);
				RemoveShip(0, 0, gPartyLocation & LOC_IN_PORT ? 1 : 0);
			} else {
				items = BuildShipListText(&gParty, CSTR_CREW_TOO_SMALL_MAN);
				RemoveShip(ShowMenuHandle(32, 48, items), 1, 0);
				DisposeHandle(items);
			}
			if (cursorLevel < 0)
				HideCursor();
		} else {
			freeTons = gParty.fleetPoints * 10 - (gParty.cannon / 2 + gParty.foodTons
			    + gParty.goodsTons + gParty.cargo2Tons);
			if (freeTons >= 0)
				break;
			ClearScreen();
			ShowCStrWindow(16, 160, CSTR_MORE_CARGO_THAN_WILL);
			for (i = 0; i < 5; i++) {
				prices[i] = 0;
				amounts[i] = 0;
			}
			if (cursorLevel < 0)
				ShowCursor();
			TradeScreen(TRADE_OVERBOARD, amounts, prices);
			if (cursorLevel < 0)
				HideCursor();
		}
	}
}

/*
 * Prison: months pass (fame / 2 + 6 times 27 days), then the party starts
 * again with nothing; the mission and the prisoners are lost, and the
 * difficulty drops a level.
 */
Imprisoned()
{
	EventRecord event;
	register int i;

	CheckCareerOver();
	gDiscontent = 0xF0;
	for (i = 0; i <= gFame / 2 + 6; i++) {
		GetNextEventHotkeys(EVERY_EVENT, &event);
		AdvanceDays(27, 176, 80);
	}
	ResetParty(0);
	gMission.type = 0;
	for (i = 0; i < 8; i++)
		gPrisoners[i] = 0;
	i = HealthLevel();
	ShowCStrWindow(32, 64, i + CSTR_MONTHS_PASS);
	WaitClickToContinue(96, 176);
	gDifficulty -= (gDifficulty & 3) != 0;
}

/* The mission's target is reached: tells it, logs it, marks it done (negative). */
MissionReached()
{
	City *city;

	city = &gCityData.cities[gMission.fromTown];
	gWrapWidth = 240;
	ShowCStrWindowFormatted(64, 32, gMission.type + CSTR_MISSION_REACHED, city->name,
	    gMission.pirate);
	WaitClickToContinue(96, 176);
	if (gMission.type == MISSION_PIRATE)
		AddLogEntry(gMission.nation << 6 | 34,
		    (gMission.pirate & 24) << 3 | gMission.targetTown & 63);
	else
		AddLogEntry(gMission.type + 31, gMission.targetTown);
	gMission.type = -gMission.type;
}
