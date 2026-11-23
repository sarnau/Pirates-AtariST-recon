/*
 * travel.c - the travel menu and its screens (module 5, 0x13AD2-0x152B3).
 *
 * TravelMenu is the menu of the voyage (the date, continue, party and
 * personal status, ship's log, maps, cities, sun sight and one item that
 * depends on where the party is).  Its sub-screens live here as well: the
 * status windows, the treasure maps and the search for them, dividing and
 * rejoining the party, and the two placement helpers.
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
	int what;
	long message;
	unsigned long when;
	Point where;
	int modifiers;
} EventRecord;

typedef char **Handle;

/* a party: the player's (gParty) or one left behind (gOtherParties) */
typedef struct {
	unsigned char x, y;		/* map point */
	unsigned crew;
	unsigned char cannon;
	unsigned char nation;
	unsigned gold10;		/* gold / 10 */
	unsigned char foodTons;
	unsigned char goodsTons;
	unsigned char cargo2Tons;
	unsigned char unused0b;
	unsigned char foodFrac;
	unsigned char fleetPoints;	/* sum of (type & 7) * 2 + 2 */
	unsigned char shipCount;	/* 0: slot free */
	unsigned char unused0f;
	char morale;
	unsigned char unused11, unused12;
	char ships[9];			/* type:4, damage:4; [8] is spare */
} Party;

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
	unsigned char treasureFleetRoute[16];
	unsigned char silverTrainRoute[16];
	int cityCount;
	City cities[42];
} CityResource;

/* a buried treasure or lost relative */
typedef struct {
	unsigned char pieces;		/* map pieces found; 0 = no site */
	unsigned char x, y;
	unsigned char town;		/* the nearest town */
	unsigned char unknown4[4];
} HiddenSite;

typedef struct {
	unsigned char nationPlus1;	/* 0 = free slot */
	unsigned char id;
	unsigned char unused2;
	unsigned char town;
	unsigned char trail[4];		/* the towns visited before */
} Villain;

typedef struct {
	char type;			/* < 0 once reached */
	unsigned char fromTown, targetTown, nation;
	char pirate;
} Mission;

typedef struct {
	unsigned image[20][4];
	unsigned mask[20];
	int hotH, hotV;
} Cursor;

/* the voyage engine's block; only the field used here */
typedef struct {
	int unused00[39];
	int encounterParty;		/* +78: gOtherParties index + 1 */
	int rest[41];
} VoyageState;

/* gPartyLocation */
#define LOC_ON_FOOT	1
#define LOC_IN_PORT	2

/* menu items of the location */
#define KIND_ON_FOOT	0
#define KIND_IN_PORT	1
#define KIND_AT_SEA	2
#define KIND_MET_PARTY	3

#define MISSION_PIRATE_CAUGHT	(-3)

#define EV_MOUSEDOWN	1
#define EV_MOUSEUP	2
#define EVERY_EVENT	0xFFFF

/* CStr ids */
#define CSTR_SHIPS			80
#define CSTR_FMT_INDENT_NAME_PAIR	78
#define CSTR_MARRIED			79
#define CSTR_FMT_DATE			138
#define CSTR_PARTY_OF			139
#define CSTR_PERSONAL_STATUS		140
#define CSTR_SELECT_SHIPS_TO_LEAVE	165
#define CSTR_NOT_ENOUGH_ROOM		166
#define CSTR_NOT_ENOUGH_LIEUTENANTS	167
#define CSTR_CHEST_OF_GOLD		309
#define CSTR_RESCUED_RELATIVE		310
#define CSTR_INCA_TREASURE		311
#define CSTR_MANY_YEARS_AGO		314
#define CSTR_FRUITLESS_SEARCH		315

/* CStList ids */
#define CSTL_RANK_TITLES	4
#define CSTL_MONTHS_SHORT	5
#define CSTL_FAME_WORDS		6
#define CSTL_DIFFICULTY		7
#define CSTL_HEALTH		8
#define CSTL_NATION_ADJ		9
#define CSTL_ATTITUDE		10
#define CSTL_RELATIVES		13
#define CSTL_PARTY_MENU		33
#define CSTL_GOVERNOR_STATUS	129
#define CSTL_STATUS_LISTS	130
#define CSTL_TREASURE_MAP	140

#define RT_CSTR		0x43537472L	/* 'CStr' */
#define RT_MSPR		0x4D537072L	/* 'MSpr' */

#define MSPR_PERSON	20
#define MSPR_CHEST	21
#define MSPR_NONE	0xFF

#define ANIM_CHEST	33
#define ANIM_REUNIONF	16

#define TILES_MAP	1001
#define TILES_TREASURE	1002

#define TRADE_PARTY	(-1)
#define TRADE_OVERBOARD	1
#define TRADE_LEAVE	2

#define TERRAIN_LAND	2
#define TERRAIN_SEA	3

#define TEXT_NORMAL	9

#define LOWER_FIRST(s)	if (s[0] >= 'A' && s[0] <= 'Z') s[0] += 'a' - 'A'

extern Party gParty, gOtherParties[3];
extern VoyageState gVoyageState;
extern unsigned char gPartyLocation;
extern HiddenSite gHiddenSites[3];
extern Villain gVillains[4];
extern CityResource gCityData;
extern Mission gMission;
extern long gDisabledChoices;
extern unsigned char gEra, gDifficulty, gLand50Acres, gMarried, gLostRelative;
extern unsigned char gRank[];
extern char gReputation[];
extern char gPrisoners[8];
extern char gFame;
extern unsigned char gSavedCityIndex;
extern int gCurrentCityIndex;
extern int gYearsInEra, gDay, gTownCount;
extern unsigned gPersonalGold10;
extern int gNextFrameStyle;
extern char *gCargo2Name;
extern char gPlayerName[];
extern unsigned char gSpriteFrame[];
extern int gStandardPalette[];
extern GrafPort *gThePort;
extern EventRecord gEvent;
extern Cursor gCursors[];

extern char *FormatIndString();
extern Handle FormatCString(), FormatHandle(), GetCStr(), NewHandle();
extern Handle BuildShipListText(), GetResource();
extern long GetHandleSize();
extern unsigned XbiosRandom();
char *FameWord();

/* the travel menu's colours */
static int gTravelMenuPalette[16] = {
	0x047, 0x006, 0x050, 0x065, 0x600, 0x606, 0x777, 0x555,
	0x333, 0x000, 0x373, 0x500, 0x054, 0x040, 0x005, 0x036
};

/*
 * The travel menu; it returns when "continue travels" (0) is chosen.
 * Item 7 depends on where the party is: search for treasure on foot, save
 * the game in port, divide the party at sea, rejoin the party met.
 */
TravelMenu()
{
	int choice;
	unsigned char kind;
	char month[32];
	char kindItem[32];
	int i;

	choice = -1;
	while (choice) {
		if (gPartyLocation & LOC_IN_PORT)
			kind = KIND_IN_PORT;
		else if (gPartyLocation & LOC_ON_FOOT)
			kind = KIND_ON_FOOT;
		else
			kind = gVoyageState.encounterParty ? KIND_MET_PARTY : KIND_AT_SEA;
		FormatIndString(kindItem, CSTL_PARTY_MENU, kind);
		ClearScreen();
		Setpalette(gTravelMenuPalette);
		gDisabledChoices = 0x10;
		for (i = 0; i < 3; i++)
			if (gHiddenSites[i].pieces)
				gDisabledChoices = 0;
		if (kind == KIND_AT_SEA
		 && (gOtherParties[2].shipCount || gParty.shipCount == 1))
			gDisabledChoices |= 0x80;
		choice = ShowCStrMenuFormatted(80, 32, CSTR_FMT_DATE,
			FormatIndString(month, CSTL_MONTHS_SHORT, gDay / 30),
			gDay % 30 + 1, gYearsInEra + 1560 + gEra * 20, kindItem);
		switch (choice) {
		case 0:
			break;
		case 1:
			ShowPartyStatus();
			break;
		case 2:
			ShowPersonalStatus();
			break;
		case 3:
			ShowShipsLog(0);
			break;
		case 4:
			for (i = 0; i < 3; i++)
				ShowTreasureMap(i);
			break;
		case 5:
			CityInformationScreen();
			break;
		case 6:
			TakeSunSight();
			break;
		case 7:
			switch (kind) {
			case KIND_IN_PORT:
				gSavedCityIndex = gCurrentCityIndex;
				SaveGameDialog();
				SetCursor(gCursors);
				break;
			case KIND_ON_FOOT:
				SearchForTreasure();
				break;
			case KIND_AT_SEA:
				DivideParty();
				break;
			case KIND_MET_PARTY:
				RejoinParty();
				break;
			}
			break;
		}
	}
}

/*
 * Party status: crew, cannon, gold, days of food, morale, cargo; the
 * prisoners; the fleet.  Waits for a click.
 */
ShowPartyStatus()
{
	register int i;
	register int v;
	Handle text;
	Handle prisoners;
	char buf[256];
	unsigned food;

	ComputeMorale();
	v = gParty.morale / 4 + 1;
	if (v > 3)
		v = 3;
	if (v < 0)
		v = 0;
	food = (gParty.foodTons << 8) + gParty.foodFrac;
	gNextFrameStyle = 15;
	ShowCStrWindowFormatted(8, 8, CSTR_PARTY_OF, gPlayerName, gParty.crew,
		gParty.cannon, gParty.gold10, food / gParty.crew,
		FormatIndString(buf, CSTL_ATTITUDE, v), gParty.goodsTons,
		gCargo2Name, gParty.cargo2Tons);

	prisoners = NewHandle(0L);
	for (i = 0; i < 8; i++)
		if (v = gPrisoners[i]) {
			text = FormatCString(FormatIndString(buf, CSTL_STATUS_LISTS,
				v & 0x80 ? 2 : 1), v & 0x7F);
			AppendHandleToString(prisoners, text);
			DisposeHandle(text);
		}
	if (gMission.type == MISSION_PIRATE_CAUGHT) {
		text = FormatCString(FormatIndString(buf, CSTL_STATUS_LISTS, 2),
			gMission.pirate);
		AppendHandleToString(prisoners, text);
		DisposeHandle(text);
	}
	if (GetHandleSize(prisoners)) {
		FormatIndString(buf, CSTL_STATUS_LISTS, 0);
		PtrToHand(buf, &text, strlen(buf) + 1L);
		AppendHandleToString(text, prisoners);
		ShowTextWindowHandle(8, 112, text);
		DisposeHandle(text);
	}
	DisposeHandle(prisoners);

	text = BuildShipListText(&gParty, CSTR_SHIPS);
	HLock(text);
	ShowTextWindow(168, 16, *text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);
}

/*
 * Personal status: wife, standing with each nation, age, health, wealth,
 * land, fame and difficulty.  Waits for a click.
 */
ShowPersonalStatus()
{
	register int i;
	register int nation;
	register int title;
	Handle line;
	Handle standings;
	char buf[192];
	char fameBuf[32];
	char titleBuf[32];

	standings = NewHandle(0L);
	for (i = 1; i <= 4; i++) {
		nation = i & 3;
		if (title = gRank[nation])
			FormatIndString(titleBuf, CSTL_RANK_TITLES, title);
		else {
			title = gReputation[nation];
			FormatIndString(titleBuf, CSTL_GOVERNOR_STATUS,
				title > 1 ? 0 : title > -1 ? 1 : title > -4 ? 2 : 3);
		}
		line = FormatHandle(GetCStr(CSTR_FMT_INDENT_NAME_PAIR),
			FormatIndString(buf, CSTL_NATION_ADJ, nation), titleBuf);
		AppendHandleToString(standings, line);
		DisposeHandle(line);
	}
	gNextFrameStyle = 3;
	ShowCStrWindowFormatted(72, 16, CSTR_PERSONAL_STATUS,
		gMarried ? GetCStr(CSTR_MARRIED) : (Handle)0, standings,
		gYearsInEra + 25, FormatIndString(titleBuf, CSTL_HEALTH, HealthLevel()),
		gPersonalGold10, gLand50Acres * 50, FameWord(fameBuf),
		FormatIndString(buf, CSTL_DIFFICULTY, gDifficulty));
	WaitClickToContinue(96, 176);
	DisposeHandle(standings);
}

/*
 * Three days of digging at the party's position: each site found there is
 * dug up (0 a pirate treasure, 1 a lost relative, 2 the Inca treasure) and
 * cleared.  Nothing found: a window says so.
 */
SearchForTreasure()
{
	int found;
	int gold10;
	int v;
	int j;
	int site;
	int variant;
	char name[32];

	found = 0;
	gold10 = 0;
	AdvanceDays(3, 96, 80);
	for (site = 0; site <= 2; site++)
		if (gHiddenSites[site].pieces && gParty.x == gHiddenSites[site].x
		 && gParty.y == gHiddenSites[site].y) {
			found = 1;
			switch (site) {
			case 0:
				SelectSound(2, XbiosRandom() & 7);
				DrawPicture(16, 72, ANIM_CHEST);
				gold10 = (XbiosRandom() % 9 + 5) * 100;
				PreloadResource(RT_CSTR, CSTR_MANY_YEARS_AGO);
				ShowCStrWindowFormatted(24, 8, CSTR_CHEST_OF_GOLD, gold10);
				PlaySelectedSound(-1, -1);
				WaitClickToContinue(96, 176);
				AddLogEntry(8, 0);
				break;
			case 1:
				SelectSound(3, gLostRelative);
				variant = gLostRelative == 1 || gLostRelative == 2;
				DrawPictureEx(16, 72, (gLostRelative & 1) + ANIM_REUNIONF,
					variant, variant);
				FormatIndString(name, CSTL_RELATIVES, gLostRelative);
				ShowCStrWindowFormatted(24, 8, CSTR_RESCUED_RELATIVE, name, name);
				PlaySelectedSound(-1, -1);
				WaitClickToContinue(96, 176);
				ShowCStrWindow(40, 64, CSTR_MANY_YEARS_AGO);
				WaitClickToContinue(96, 176);
				AddTreasureMapPiece(2);
				AddLogEntry(26, gLostRelative);
				gLostRelative++;
				for (v = 0; v < 4; v++) {
					gVillains[v].nationPlus1 = 0;
					gVillains[v].town = gTownCount + 1;
					for (j = 0; j < 4; j++)
						gVillains[v].trail[j] = gTownCount + 1;
				}
				break;
			case 2:
				SelectSound(2, XbiosRandom() & 7);
				DrawPicture(16, 72, ANIM_CHEST);
				gold10 = 10000;
				ShowCStrWindow(24, 8, CSTR_INCA_TREASURE);
				PlaySelectedSound(-1, -1);
				WaitClickToContinue(96, 176);
				AddLogEntry(7, 0);
				break;
			}
			gParty.gold10 += gold10;
			gHiddenSites[site].pieces = 0;
			StopCurrentSound();
		}
	if (!found) {
		ShowCStrWindow(32, 56, CSTR_FRUITLESS_SEARCH);
		WaitClickToContinue(96, 176);
	}
}

/* The fame word (cowardly .. infamous) into buf; returns buf. */
char *
FameWord(buf)
char *buf;
{
	int index;

	index = gFame / 4 + 1;
	if (index < 0)
		index = 0;
	if (index > 5)
		index = 5;
	return FormatIndString(buf, CSTL_FAME_WORDS, index);
}

/* Draws the MSpr picture id centred on the screen, with its mask. */
ShowMSprCentered(id)
int id;
{
	register int w;
	register int h;
	register int x0;
	register int y0;
	Handle res;
	BitMap image;
	BitMap mask;
	Rect dst;

	if (res = GetResource(RT_MSPR, id)) {
		if (!*res)
			LoadResource(res);
		FixupMSprBaseAddr(res);
		image = *(BitMap *)*res;
		w = image.bounds.right;
		h = image.bounds.bottom;
		x0 = image.bounds.left;
		y0 = image.bounds.top;
		image.bounds.top = 0;
		image.bounds.left = 0;
		mask = image;
		mask.baseAddr += mask.rowBytes * h;
		dst.left = 160 - w / 2 + x0;
		dst.top = 100 - h / 2 + y0;
		dst.right = dst.left + w + x0;
		dst.bottom = dst.top + h + y0;
		SetSpriteClipRect(0, 0, 319, 199);
		HideCursor();
		DrawSpriteMasked(&image, &mask, gThePort, &dst, 0);
		ShowCursor();
	}
}

/*
 * The treasure map of site 0 (pirate treasure), 1 (lost relative) or 2
 * (Inca treasure): the map around the site with the pieces found, the
 * title and, once piece 4 is found, the nearest town.  Waits for a click.
 */
ShowTreasureMap(site)
int site;
{
	char buf[96];
	char title[32];
	Handle text;
	Handle nearText;
	HiddenSite *rec;

	rec = &gHiddenSites[site];
	if (rec->pieces) {
		SelectTileTable(TILES_TREASURE);
		ClearScreen();
		BuildMapView((rec->x - 4) * 64, (rec->y - 6) * 32);
		DrawScreenTiles(rec->pieces & 0x1F);
		SetCursor(&gCursors[1]);
		if (site == 1) {
			ShowMSprCentered(MSPR_PERSON);
			text = FormatCString(FormatIndString(buf, CSTL_TREASURE_MAP, 1),
				FormatIndString(title, CSTL_RELATIVES, gLostRelative));
		} else {
			ShowMSprCentered(MSPR_CHEST);
			FormatIndString(title, CSTL_TREASURE_MAP, site);
			PtrToHand(title, &text, strlen(title) + 1L);
		}
		if (rec->pieces & 0x10) {
			nearText = FormatCString(FormatIndString(buf, CSTL_TREASURE_MAP, 4),
				gCityData.cities[rec->town].name);
			AppendHandleToString(text, nearText);
			DisposeHandle(nearText);
		}
		gThePort->fgColor = 0;
		gThePort->bkColor = 15;
		ShowTextWindowHandle(0, 0, text);
		DisposeHandle(text);
		gThePort->fgColor = TEXT_NORMAL;
		gThePort->bkColor = 6;
		do
			GetNextEventHotkeys(EVERY_EVENT, &gEvent);
		while (gEvent.what != EV_MOUSEUP);
		ClearScreen();
		SelectTileTable(TILES_MAP);
		Setpalette(gStandardPalette);
		SetCursor(gCursors);
	}
}

/*
 * Leaves the ships chosen in SelectShipsToLeave as a party of its own in
 * the first free gOtherParties slot, with 8 men per ship (and the men the
 * remaining ships cannot hold), its share of the gold and some food; the
 * cargo is shared out in the trade screen.  Returns the party's
 * encounterParty number, 0 if cancelled.
 */
DivideParty()
{
	register long i;
	register long j;
	register Party *party;
	int prices[7];
	int amounts[7];
	unsigned bits;
	unsigned mask;
	Handle shipList;

	mask = 0;
	ClearScreen();
	for (party = gOtherParties; party->shipCount; party++)
		;
	if (!(mask = SelectShipsToLeave(mask)))
		return 0;
	ClearScreen();
	party->x = gParty.x;
	party->y = gParty.y;
	party->fleetPoints = 0;
	party->shipCount = 0;
	bits = mask;
	for (i = 0; i < gParty.shipCount; i++)
		while (bits & 1L << i) {
			party->ships[party->shipCount++] = gParty.ships[i];
			party->fleetPoints += (gParty.ships[i] & 7) * 2 + 2;
			for (j = i; j < gParty.shipCount; j++)
				gParty.ships[j] = gParty.ships[j + 1];
			gParty.shipCount--;
			bits >>= 1;
		}
	gParty.fleetPoints -= party->fleetPoints;
	party->foodFrac = 0;
	party->foodTons = 0;
	party->goodsTons = party->cargo2Tons = party->cannon = 0;
	party->crew = party->shipCount * 8;
	gParty.crew -= party->crew;

	shipList = BuildShipListText(&gParty, 0);
	ShowTextWindowHandle(24, 120, shipList);
	DisposeHandle(shipList);
	shipList = BuildShipListText(party, 0);
	ShowTextWindowHandle(168, 120, shipList);
	DisposeHandle(shipList);

	/* the men the remaining ships cannot hold go too */
	j = 0;
	for (i = 0; i < gParty.shipCount; i++)
		j += ((gParty.ships[i] & 0xF) + 2) * 32;
	if (gParty.crew > j) {
		party->crew += gParty.crew - j;
		gParty.crew = j;
	}
	party->gold10 = (unsigned long)gParty.gold10 * party->crew
		/ (gParty.crew + party->crew);
	gParty.gold10 -= party->gold10;

	for (i = 0; i < 7; i++) {
		prices[i] = 0;
		amounts[i] = 0;
	}
	amounts[0] = party->gold10;
	amounts[1] = party->crew;
	amounts[5] = (party->crew * 7 >> 8) + 1;
	amounts[6] = party->fleetPoints * 10;
	gParty.foodTons -= amounts[5];
	for (;;) {
		TradeScreen(TRADE_PARTY, amounts, prices);
		if (prices[6] >= 0)
			break;
		ShowCStrWindow(16, 64, CSTR_NOT_ENOUGH_ROOM);
		WaitClickToContinue(96, 176);
	}
	party->goodsTons = amounts[2];
	party->cargo2Tons = amounts[3];
	party->cannon = amounts[4] * 2;
	party->foodTons = amounts[5];
	return gVoyageState.encounterParty = party - gOtherParties + 1;
}

/*
 * Takes the party met (gVoyageState.encounterParty) back: crew, gold and
 * ships (over 8 ships some must be abandoned), then its cargo in the trade
 * screen, throwing overboard what does not fit.  Frees its slot.
 */
RejoinParty()
{
	register long i;
	register long k;
	register int total;
	register Party *party;
	int amounts[5];
	int prices[5];
	char spare[8];		/* not used */
	Party merged;
	Handle items;

	party = &gOtherParties[gVoyageState.encounterParty - 1];
	ClearScreen();
	gParty.crew += party->crew;
	gParty.gold10 += party->gold10;
	total = gParty.shipCount + party->shipCount;
	if (total > 8) {
		for (i = 0; i < gParty.shipCount; i++)
			merged.ships[i] = gParty.ships[i];
		for (i = gParty.shipCount, k = 0; i < total; i++, k++)
			merged.ships[i] = party->ships[k];
		merged.shipCount = total;
		while (merged.shipCount > 8) {
			items = BuildShipListText(&merged, CSTR_NOT_ENOUGH_LIEUTENANTS);
			total = ShowMenuHandle(2, 16, items);
			DisposeHandle(items);
			merged.shipCount--;
			for (i = total; i < merged.shipCount; i++)
				merged.ships[i] = merged.ships[i + 1];
		}
		gParty.fleetPoints = 0;
		for (i = 0; i < 8; i++) {
			gParty.ships[i] = merged.ships[i];
			gParty.fleetPoints += (gParty.ships[i] & 7) * 2 + 2;
		}
		total = gParty.shipCount = 8;
	} else {
		for (i = gParty.shipCount, k = 0; i < total; i++, k++) {
			gParty.ships[i] = party->ships[k];
			gParty.fleetPoints += (party->ships[k] & 7) * 2 + 2;
		}
		gParty.shipCount = total;
	}

	amounts[0] = 0;
	amounts[1] = party->foodTons;
	amounts[2] = party->goodsTons;
	amounts[3] = party->cargo2Tons;
	amounts[4] = party->cannon >> 1;
	for (total = 0; total < 5; total++)
		prices[total] = 0;
	ClearScreen();
	TradeScreen(TRADE_LEAVE, amounts, prices);
	total = gParty.fleetPoints * 10 - ((gParty.cannon >> 1) + gParty.foodTons
		+ gParty.goodsTons + gParty.cargo2Tons);
	if (total < 0) {
		ClearScreen();
		for (i = 0; i < 5; i++) {
			prices[i] = 0;
			amounts[i] = 0;
		}
		TradeScreen(TRADE_OVERBOARD, amounts, prices);
	}
	party->crew = 0;
	party->shipCount = 0;
	total = 9 - (gVoyageState.encounterParty - 1) * 2;
	gSpriteFrame[total] = MSPR_NONE;
	gVoyageState.encounterParty = 0;
	ComputeMorale();
}

/*
 * The check list of gParty's ships: clicking row n toggles ship n - 1
 * (but one ship must stay); row 0 ends.  Returns the mask (bit i: ship i
 * leaves).
 */
SelectShipsToLeave(mask)
unsigned mask;
{
	Handle text;
	int firstLine;
	int row;
	Rect listRect;
	Rect inner;		/* set, never used */
	unsigned bit;
	unsigned all;

	all = (1 << gParty.shipCount) - 1;
	text = BuildShipListText(&gParty, CSTR_SELECT_SHIPS_TO_LEAVE);
	HLock(text);
	gDisabledChoices = 0;
	firstLine = DrawTextWindow(24, 8, *text, &listRect, (BitMap *)0);
	inner.left = listRect.left;
	inner.right = listRect.right;
	gThePort->mode = 1;
	while (row = TrackCheckListRow(firstLine, &listRect), row) {
		bit = 1 << row - 1;
		mask ^= bit;
		if (mask == all)
			mask ^= bit;
		else if (mask & bit)
			DrawCheckBox(row, firstLine, &listRect, 1);
		else
			DrawCheckBox(row, firstLine, &listRect, 0);
	}
	DisposeHandle(text);
	gThePort->mode = 0;
	return mask;
}

/*
 * Highlights the 8-pixel row under the mouse, from line firstLine of rect
 * on (rows disabled in gDisabledChoices excepted), until one is clicked;
 * returns it (0-based).
 */
TrackCheckListRow(firstLine, rect)
int firstLine;
register Rect *rect;
{
	register int clicked;
	register int prev;
	register int row;
	register int lineH;
	int topOfs;
	Point mouse;
	Rect hilite;

	clicked = -1;
	prev = -1;
	lineH = 8;
	topOfs = firstLine * 8;
	rect->top += topOfs;
	FlushEvents(EVERY_EVENT, 0);
	hilite.left = rect->left + 4;
	hilite.right = rect->right - 4;
	while (clicked == -1) {
		GetMouse(&mouse);
		if (PtInRect(mouse, rect))
			row = (mouse.v - (rect->top + 1)) / lineH;
		else
			row = -1;
		if (row != prev) {
			if (prev >= 0 && !(1 << prev & gDisabledChoices)) {
				hilite.top = prev * lineH + rect->top + 1;
				hilite.bottom = hilite.top + lineH - 1;
				HideCursor();
				RecolorRect(&hilite, 4, 9);
				ShowCursor();
			}
			if (row >= 0 && !(1 << row & gDisabledChoices)) {
				hilite.top = row * lineH + rect->top + 1;
				hilite.bottom = hilite.top + lineH - 1;
				HideCursor();
				RecolorRect(&hilite, 9, 4);
				ShowCursor();
			}
		}
		prev = row;
		if (GetNextEventHotkeys(EVERY_EVENT, &gEvent) && gEvent.what == EV_MOUSEUP
		 && row >= 0 && !(1 << row & gDisabledChoices)) {
			HideCursor();
			RecolorRect(&hilite, 4, 9);
			ShowCursor();
			clicked = row;
		}
	}
	rect->top -= topOfs;
	return clicked;
}

/* The check box of row (glyph 0xCB checked, 0xCA not) in colour 1. */
DrawCheckBox(row, firstLine, rect, checked)
int row, firstLine;
Rect *rect;
int checked;
{
	char glyph;

	glyph = checked ? 0xCB : 0xCA;
	gThePort->fgColor = 1;
	MoveTo(rect->left + 4, firstLine * 8 + rect->top + row * 8 + 7);
	DrawText(gThePort, &glyph, 1);
	gThePort->fgColor = TEXT_NORMAL;
}

/*
 * After the last ship is lost: looks around the party for a sea point
 * enclosed by land and puts the party there.  (The ternaries lack their
 * parentheses, so the search only ever goes one way per row.)
 */
PlaceCastawayOnIsland()
{
	register int i;
	register int j;
	int px;
	int py;
	int x;
	int y;
	int d;

	px = gParty.x;
	py = gParty.y;
	for (i = 0; i < 16; i++) {
		d = (i + 1) * 2;
		y = py + (i & 1) ? -d : d;
		for (j = 0; j < 16; j++) {
			d = (j + 1) * 2;
			x = px + (i & 1) ? -d : d;
			if (x < 6 || x > 153)
				continue;
			if (y >= 6 && y <= 193 && y - x * 2 <= 64
			 && GetTerrain(x, y) == TERRAIN_SEA
			 && GetTerrain(x, y - 1) == TERRAIN_LAND
			 && GetTerrain(x, y + 1) == TERRAIN_LAND
			 && GetTerrain(x + 1, y) == TERRAIN_LAND
			 && GetTerrain(x - 1, y) == TERRAIN_LAND) {
				gParty.x = x;
				gParty.y = y;
				return;
			}
		}
	}
}

/*
 * Puts the party on a sea point next to town (above, below, below left or
 * below right); returns 1 if there is none.
 */
PlacePartyNextToTown(town)
City *town;
{
	int result;
	int x;
	int y;

	result = 1;
	x = town->x;
	y = town->y;
	if (GetTerrain(x, --y) == TERRAIN_SEA || GetTerrain(x, y += 2) == TERRAIN_SEA
	 || GetTerrain(--x, ++y) == TERRAIN_SEA || GetTerrain(x += 2, y) == TERRAIN_SEA) {
		result = 0;
		gParty.x = x;
		gParty.y = y;
	}
	return result;
}
