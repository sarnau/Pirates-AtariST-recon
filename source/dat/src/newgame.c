/*
 * newgame.c - the title menu and the start of a career (module 13,
 * 0x1AF0E-0x1C731).
 *
 * TitleMenu offers a new career, a saved game, a famous expedition or the
 * Hall of Fame.  A new career picks an era and a nationality (a 'Char'
 * setup resource), asks for the family name, difficulty and special skill,
 * and runs the intro script with its little quiz (AskMonth).
 */
#include <osbind.h>

typedef char **Handle;

typedef struct {
	int	left, top, right, bottom;
} Rect;

typedef struct {
	int	h, v;
} Point;

typedef struct {
	char	*baseAddr;
	int	rowBytes;
	Rect	bounds;
} BitMap;

typedef struct {
	BitMap	portBits;	/* +0 */
	Point	pnLoc;		/* +14 */
	int	fgColor;	/* +18 */
	int	bkColor;	/* +20 */
	int	mode;		/* +22 */
	Rect	portRect;	/* +24 */
} GrafPort;

typedef struct {
	int	what;		/* +0 */
	long	message;	/* +2 */
	long	when;		/* +6 */
	Point	where;		/* +10 */
	int	modifiers;	/* +14 */
} EventRecord;

typedef struct {
	Rect	viewRect;
	Rect	selRect;
	char	unused10[4];
	int	selStart;	/* +20 */
	int	selEnd;		/* +22 */
	char	unused18[4];
	long	caretTime;
	int	caretState;
	int	caretMode;
	int	teLength;	/* +36 */
	Handle	hText;
} TERec, **TEHandle;

typedef struct {
	unsigned char	x, y;
	unsigned	crew;
	unsigned char	cannon;
	unsigned char	nation;		/* +5 */
	unsigned	gold10;
	unsigned char	foodTons, goodsTons, cargo2Tons, unused0b;
	unsigned char	foodFrac, fleetPoints;
	unsigned char	shipCount;	/* +14 */
	unsigned char	unused0f;
	char		morale;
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
	int		day;
	unsigned char	type;
	unsigned char	param;
} LogEntry;

typedef struct {
	unsigned char	nationPlus1;
	unsigned char	id;
	unsigned char	unused2;
	unsigned char	town;
	unsigned char	trail[4];
} Villain;

typedef struct {
	unsigned char	pieces;
	unsigned char	x, y, town;
	unsigned char	unknown4[4];
} HiddenSite;

typedef struct {
	unsigned char	x, y;
} MapPoint;

typedef struct {
	char	type;
	char	fromTown;
	char	targetTown;
	char	nation;
	char	pirate;
} Mission;

/* a 'Char' resource: a starting setup (a nationality in an era, or a famous expedition) */
typedef struct {
	char		name[20];
	unsigned	crew;		/* +20: the party block, 13 bytes */
	unsigned char	cannon;
	unsigned char	nation;
	unsigned	gold10;
	unsigned char	foodTons, goodsTons, cargo2Tons, unused1D;
	unsigned char	foodFrac, fleetPoints, shipCount;
	char		ships[8];	/* +33 */
	char		pad29;
	char		reputation[5];	/* +42 */
	char		rank[5];	/* +47 */
	char		nationMatrix[4][4]; /* +52 */
	MapPoint	startPos[4];	/* +68 */
	int		era;		/* +76 */
	int		day;		/* +78 */
	int		discontent;	/* +80 */
} CharSetup;

typedef struct {
	int		menP, moraleP, menE, moraleE;
	unsigned char	opponent, nation, skill, mode;
} MeleeRecord;

#define ABS(x)		((x) < 0 ? -(x) : (x))

#define EVERY_EVENT	0xFFFF
#define EVT_MOUSE_DOWN	1
#define EVT_MOUSE_UP	2
#define EVT_KEY_DOWN	3
#define SHIFT_KEY	0x200

/* gGameFlags */
#define GF_FAMOUS_EXPEDITION	1
#define GF_LOADED_GAME		2

#define CITY_KNOWN		0x80

/* resource types */
#define RT_ANIM		0x416E696DL	/* 'Anim' */
#define RT_CHAR		0x43686172L	/* 'Char' */
#define RT_CITY		0x43697479L	/* 'City' */
#define RT_CSTR		0x43537472L	/* 'CStr' */
#define RT_DATA		0x44617461L	/* 'Data' */
#define RT_MAIN		0x4D61696EL	/* 'Main' */
#define DATA_INTRO_SCRIPTS	0

#define NUM_ERAS		7
#define ERA_DEFAULT		5
#define CHAR_JOHN_HAWKINS	17	/* the first famous expedition */

/* string lists (CSt#) */
#define CSTL_NATION_ADJ		9
#define CSTL_DIRECTIONS		27
#define CSTL_MONTHS_QUOTED	31

/* strings (CStr) */
#define CSTR_MORE_PRECISE	42
#define CSTR_CAREFULLY_CONSULT	41
#define CSTR_SILVER_TRAIN	64
#define CSTR_TREASURE_FLEET	65
#define CSTR_INCOGNITO		66
#define CSTR_CONTINUE		67
#define CSTR_A_FEW		71
#define CSTR_MANY		72
#define CSTR_WELCOME		128
#define CSTR_SELECT_EXPEDITION	129
#define CSTR_SPECIAL_PERIOD	130
#define CSTR_SELECT_PERIOD	131
#define CSTR_FAMILY_NAME	133
#define CSTR_DIFFICULTY		134
#define CSTR_SPECIAL_ABILITY	135
#define CSTR_SAILING_MASTER	136
#define CSTR_CLOSEST_CITY	137
#define CSTR_WHICH_NATIONALITY	254
#define CSTR_GOTTEN_OFF		6

#define ANIM_DECK		103
#define ANIM_FLAG		22
#define TUNE_GOOD_NEWS		2

#define MAX_NAME		11

extern GrafPort *gThePort;
extern long gDisabledChoices;
extern int gNextFrameStyle;
extern Party gParty;
extern Party gOtherParties[3];
extern CityResource gCityData;
extern City *gCurrentCity;
extern int gCurrentCityIndex;
extern unsigned char gSavedCityIndex;
extern int gTownCount;
extern unsigned char gGameFlags;
extern unsigned char gEra;
extern int gDay;
extern unsigned char gYearsElapsed;
extern unsigned char gWounds;
extern unsigned char gSpecialSkill;
extern unsigned char gDifficulty;
extern unsigned char gStartDifficulty;
extern unsigned char gDiscontent;
extern unsigned char gSetupId;
extern unsigned gPersonalGold10;
extern char gReputation[];
extern char gRank[];
extern char gNationMatrix[4][4];
extern unsigned char gTreasureFleetRoutePos, gSilverTrainRoutePos;
extern unsigned char gTreasureFleetTown, gSilverTrainTown;
extern unsigned char gNameListSel;
extern int gLogCount;
extern LogEntry gLog[];
extern char gVoyageResume;
extern char gVoyageState[];	/* 160 bytes */
extern char gPrisoners[8];
extern char gPlayerState[];	/* 260 bytes of career state */
extern char gPlayerName[];
extern Mission gMission;
extern char gMainTables[];	/* 512 bytes, the era's 'Main' resource */
extern Villain gVillains[4];
extern HiddenSite gHiddenSites[3];
extern int gMemSizeClass;	/* 0: little memory, release resources */
extern char gCursors[];
extern int gNationFlagColors[];

extern unsigned XbiosRandom();
extern Handle GetCStr(), GetResource(), FormatHandle(), TEGetText();
extern TEHandle TENew();
extern char *FormatIndString();
extern long GetHandleSize();
extern CharSetup **ChooseStartingSetup();

static int gTitleShown = 0;

/* the 'Char' setups offered per era, one per nationality; 0 = none */
static char gSetupChoices[NUM_ERAS][4] = {
	1, 2, 7, 0,
	0, 0, 0, 0,
	4, 5, 6, 7,
	8, 9, 3, 7,
	8, 10, 6, 7,
	12, 13, 14, 7,
	15, 13, 11, 16
};

/*
 * The start menu: new career / continue a saved game / famous expedition /
 * Hall of Fame, until a career is set up.
 */
TitleMenu()
{
	int setup;
	int again;

	again = 1;
	ClearGameState();
	gDay = XbiosRandom() % 150 + 65;
	while (again) {
		ClearScreen();
		gDisabledChoices = 0;
		switch (ShowCStrMenu(40, 24, CSTR_WELCOME)) {
		case 0:
			ChooseEraAndStart();
			break;
		case 1:
			if (!LoadGameDialog())
				continue;
			ClearScreen();
			InitLoadedEra();
			SetCursor(gCursors);
			again = 0;
			break;
		case 2:
			ChooseFamousExpedition();
			break;
		case 3:
			HallOfFame(-99, -99);
			continue;
		}
		if (again) {
			InitSchedules();
			AskFamilyName(gPlayerName);
			gStartDifficulty = gDifficulty =
			    ShowCStrMenuFormatted(96, 104, CSTR_DIFFICULTY, gPlayerName);
			gSpecialSkill = ShowCStrMenu(56, 120, CSTR_SPECIAL_ABILITY) + 1;
			ClearScreen();
			setup = InitNewCareerRandomState();
			again = RunIntroScript(setup);
		}
	}
	if (!gGameFlags)
		SailingMasterAdvice();
	ClearScreen();
	if (!gTitleShown) {
		gTitleShown = 1;
		OpenResFile(1);
	}
	StopCurrentSound();
}

/*
 * Zeroes the voyage state, the prisoners, the player state, the party,
 * the mission, the villains, the hidden sites and the other parties.
 */
ClearGameState()
{
	register int i;
	register char *p;

	for (i = 0, p = gVoyageState; i < 160; i++)
		*p++ = 0;
	for (i = 0, p = gPrisoners; i < 8; i++)
		*p++ = 0;
	for (i = 0, p = gPlayerState; i < 260; i++)
		*p++ = 0;
	for (i = 0, p = (char *)&gParty; i < 28; i++)
		*p++ = 0;
	gMission.type = 0;
	for (i = 0; i < 4; i++)
		gVillains[i].nationPlus1 = 0;
	for (i = 0; i < 3; i++) {
		gHiddenSites[i].pieces = 0;
		gOtherParties[i].shipCount = 0;
	}
	gVoyageResume = 0;
}

/* After loading a game: town count, the era's tables, the current city, the map. */
InitLoadedEra()
{
	gGameFlags |= GF_LOADED_GAME;
	gTownCount = gCityData.cityCount - 2;
	LoadMainTables(gEra);
	gCurrentCityIndex = gSavedCityIndex;
	gCurrentCity = &gCityData.cities[gCurrentCityIndex];
	gCurrentCity->flags |= CITY_KNOWN;
	LoadMapData();
}

/* Copies the 'City' resource of an era into gCityData. */
LoadCities(era)
int era;
{
	Handle res;

	res = GetResource(RT_CITY, era);
	if (!*res)
		LoadResource(res);
	BlockMove(*res, &gCityData, 0x4BAL);
	if (gMemSizeClass) {
		HUnlock(res);
		HPurge(res);
	} else
		ReleaseResource(res);
	gTownCount = gCityData.cityCount - 2;
}

/* Copies the 'Main' resource of an era into gMainTables; lets the others go. */
LoadMainTables(era)
int era;
{
	Handle res;
	int other;

	res = GetResource(RT_MAIN, era);
	if (!*res)
		LoadResource(res);
	BlockMove(*res, gMainTables, 512L);
	if (gMemSizeClass) {
		HUnlock(res);
		HPurge(res);
	} else
		ReleaseResource(res);
	for (other = 0; other <= 6; other++) {
		if (other == 1 || other == era)
			continue;
		res = GetResource(RT_MAIN, other);
		if (gMemSizeClass) {
			HUnlock(res);
			HPurge(res);
		} else
			ReleaseResource(res);
	}
}

/* A new career: the era (a special period or the default 1660), then the nationality. */
ChooseEraAndStart()
{
	CharSetup **setup;
	int era;

	if (ShowCStrMenu(16, 8, CSTR_SPECIAL_PERIOD) == 1) {
		era = ShowCStrMenu(16, 8, CSTR_SELECT_PERIOD);
		if (era)
			era++;
	} else
		era = ERA_DEFAULT;
	gEra = era;
	gGameFlags = 0;
	LoadCities(era);
	LoadMainTables(era);
	setup = ChooseStartingSetup(era);
	ApplyStartingSetup(setup);
	HPurge(setup);
}

/* A famous expedition: Char 17..22 from a menu, with its own era and date. */
ChooseFamousExpedition()
{
	CharSetup **setup;
	int era;
	Handle h;

	h = GetCStr(CSTR_SELECT_EXPEDITION);
	HLock(h);
	gSetupId = ShowTextMenuDoubleRows(16, 16, *h) + CHAR_JOHN_HAWKINS;
	HUnlock(h);
	gGameFlags = GF_FAMOUS_EXPEDITION;
	setup = GetResource(RT_CHAR, gSetupId);
	if (!*setup)
		LoadResource(setup);
	era = (*setup)->era;
	LoadCities(era);
	LoadMainTables(era);
	ApplyStartingSetup(setup);
	gEra = era;
	gDay = (*setup)->day;
	gDiscontent = (*setup)->discontent;
	ReleaseResource(setup);
}

/*
 * Offers the era's setups (one per nationality) and returns the chosen
 * one's handle; gSetupId = its id.
 */
CharSetup **
ChooseStartingSetup(era)
int era;
{
	CharSetup **setups[4];
	Handle menu;
	register int i, choice;
	register char *choices;

	choices = gSetupChoices[era];
	menu = GetCStr(CSTR_WHICH_NATIONALITY);
	HandToHand(&menu);
	for (i = 0; i < 4; i++)
		if (choices[i]) {
			AppendCStringToHandle(menu, "  ");
			setups[i] = GetResource(RT_CHAR, choices[i]);
			if (!*setups[i])
				LoadResource(setups[i]);
			HLock(setups[i]);
			AppendCStringToHandle(menu, (*setups[i])->name);
			HUnlock(setups[i]);
			AppendCStringToHandle(menu, "\r");
		} else
			setups[i] = 0;
	choice = ShowMenuHandle(80, 40, menu);
	DisposeHandle(menu);
	gSetupId = choices[choice];
	for (i = 0; i < 4; i++)
		if (i != choice && setups[i]) {
			if (gMemSizeClass) {
				HUnlock(setups[i]);
				HPurge(setups[i]);
			} else
				ReleaseResource(setups[i]);
		}
	return setups[choice];
}

/*
 * The date and the schedules: the treasure fleet's and silver train's
 * positions on their routes, the villains' name list, and a first log of
 * the relations between the nations.
 */
InitSchedules()
{
	int dayOfYear;
	int yearStart;
	int dayStep;
	int n;		/* set but never used */
	int logDay;
	int v;
	register int i, j;
	register LogEntry *e = gLog;

	gWounds = 0;
	dayOfYear = gDay % 360;
	gYearsElapsed = gDay / 360;
	v = dayOfYear / 15 - 18 + (gEra & 1) * 2;
	if (v < 0)
		v += 24;
	gTreasureFleetRoutePos = v;
	gTreasureFleetTown = v >= 15 ? -1 : gCityData.treasureFleetRoute[v];
	v = dayOfYear / 15 - 6 + (gEra & 1) * 2;
	if (v < 0)
		v += 24;
	gSilverTrainRoutePos = v;
	gSilverTrainTown = v >= 15 ? -1 : gCityData.silverTrainRoute[v];
	gNameListSel = XbiosRandom() & 3;
	yearStart = gDay - gDay % 360;
	dayStep = (gDay - yearStart) / 6;
	logDay = yearStart + dayStep / 2;
	gLogCount = 0;
	for (i = 0; i <= 2; i++)
		for (j = i + 1; j <= 3; j++) {
			v = gNationMatrix[i][j];
			n = gLogCount++;
			e->day = logDay;
			if (v) {
				e->type = (unsigned char)(v + 17);
				e->param = i * 4 + j;
			} else {
				e->type = (unsigned char)(XbiosRandom() % 5) + 11;
				e->param = gTownCount ? XbiosRandom() % gTownCount : 0;
			}
			logDay += dayStep;
			e++;
		}
}

/*
 * The family-name dialog: CStr 133 with a Continue button and a text field
 * preset to "Incognito".  Return, Enter or the button end it; at most 11
 * characters.  The name is copied to name.
 * BUG (original): DrawWrappedLines is called without firstChoice.
 */
AskFamilyName(name)
char *name;
{
	int lineCount;
	int firstChoice;
	int textWidth;
	int boxWidth;
	int boxHeight;
	Rect box;
	Rect fieldRect;
	Rect buttonRect;
	Handle text;
	EventRecord ev;
	char key;
	TEHandle hTE;

	text = GetCStr(CSTR_FAMILY_NAME);
	HLock(text);
	textWidth = WordWrapText(*text, &lineCount, &firstChoice);
	boxWidth = textWidth + 20;
	boxHeight = lineCount * 8 + 56;
	box.left = 40;
	box.top = 80;
	box.right = boxWidth + 40;
	box.bottom = boxHeight + 80;
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box, 9);
	DrawWrappedLines(&box, *text, lineCount);
	HUnlock(text);
	HPurge(text);
	buttonRect.right = box.right - 36;
	buttonRect.left = buttonRect.right - 76;
	buttonRect.bottom = box.bottom - 10;
	buttonRect.top = buttonRect.bottom - 16;
	ShowSingleButton(&buttonRect, CSTR_CONTINUE);
	fieldRect.top = lineCount * 8 + box.top + 11;
	fieldRect.bottom = fieldRect.top + 14;
	fieldRect.left = box.left + 36;
	fieldRect.right = box.right - 36;
	FrameRect(&fieldRect);
	InsetRect(&fieldRect, 3, 3);
	hTE = TENew(&fieldRect);
	text = GetCStr(CSTR_INCOGNITO);
	HLock(text);
	TESetText(*text, (long)strlen(*text), hTE);
	HUnlock(text);
	HPurge(text);
	TESetSelect(0, 50, hTE);
	TEUpdate(&fieldRect, hTE);
	TEActivate(hTE);
	FlushEvents(10, 0);
	for (;;) {
		TEIdle(hTE);
		if (!GetNextEventHotkeys(EVERY_EVENT, &ev))
			continue;
		if (ev.what == EVT_KEY_DOWN) {
			key = ev.message & 0xFF;
			if (key == '\r' || key == 3)
				break;
			if ((*hTE)->teLength >= MAX_NAME && key >= ' '
			    && (*hTE)->selStart == (*hTE)->selEnd)
				SysBeep(5);
			else
				TEKey(key, hTE);
		} else if (ev.what == EVT_MOUSE_DOWN) {
			LocalToGlobal(&ev.where);
			if (PtInSingleButton(ev.where)) {
				if (TrackSingleButton(ev.where))
					break;
			} else if (PtInRect(ev.where, &fieldRect))
				TEClick(ev.where, ev.modifiers & SHIFT_KEY ? 1 : 0, hTE);
		}
	}
	text = TEGetText(hTE);
	strncpy(name, *text, (*hTE)->teLength);
	name[(*hTE)->teLength] = 0;
	TEDeactivate(hTE);
	TEDispose(hTE);
	MaybeDisposeSingleButton();
}

/*
 * Copies a 'Char' setup into the party, ships, reputation, ranks and the
 * nation matrix; picks one of its 4 start positions and the nearest town.
 */
ApplyStartingSetup(setup)
CharSetup **setup;
{
	register int i;
	register CharSetup *sp;

	sp = *setup;
	BlockMove(&sp->crew, &gParty.crew, (long)sp->ships - (long)&sp->crew);
	BlockMove(sp->ships, gParty.ships, 8L);
	BlockMove(sp->reputation, gReputation, 5L);
	gReputation[4] = -1;
	gPersonalGold10 = 20;
	BlockMove(sp->rank, gRank, 5L);
	BlockMove(sp->nationMatrix, gNationMatrix, 16L);
	i = XbiosRandom() & 3;
	gParty.x = sp->startPos[i].x;
	gParty.y = sp->startPos[i].y;
	gCurrentCityIndex = NearestTown(gParty.x, gParty.y, gTownCount);
	gSavedCityIndex = gCurrentCityIndex;
	gCurrentCity = &gCityData.cities[gCurrentCityIndex];
	gCurrentCity->flags |= CITY_KNOWN;
}

/*
 * Runs the intro script of the starting setup ('Data' 0: one script per
 * setup, each ended by -1).  An op < 0 clears the screen first:
 *   0 end, 'a' a sword fight, '2'..'7' a picture, ')' AskMonth,
 *   '*' the quiz answer, 6 "gotten off to a rather unpromising start?",
 *   anything else a text (CStr op).
 * Returns 0 to start the career, 1 to go back to the title menu.
 */
RunIntroScript(setup)
int setup;
{
	City *city;
	char rawOp;
	char op;
	int result;
	Handle res;
	Handle fleetWord;
	char *cityName;
	char *playerName;
	int year;
	MeleeRecord rec;
	int textCount;
	register unsigned i;
	register char *ip;

	city = &gCityData.cities[setup & 63];
	result = -1;
	textCount = 0;
	fleetWord = GetCStr(setup & 64 ? CSTR_SILVER_TRAIN : CSTR_TREASURE_FLEET);
	HNoPurge(fleetWord);
	cityName = city->name;
	year = gEra * 20 + 1560;
	playerName = gPlayerName;
	res = GetResource(RT_DATA, DATA_INTRO_SCRIPTS);
	if (!*res)
		LoadResource(res);
	HLock(res);
	ip = *res;
	if (gSetupId < CHAR_JOHN_HAWKINS)
		for (i = 0; i < gSetupId; i++)
			while (*ip++ != -1)
				;
	while (result == -1) {
		rawOp = *ip++;
		op = rawOp < 0 ? -rawOp : rawOp;
		if (op == 'a') {
			StopCurrentSound();
			(void)Melee(ANIM_DECK, &rec);
			PlaySelectedSound(TUNE_GOOD_NEWS, 2);
		} else if (!rawOp)
			result = 0;
		else if (op >= '2' && op <= '7') {
			if (rawOp < 0)
				ClearScreen();
			if (op == '4')
				op = ANIM_FLAG;
			PreloadResource(RT_ANIM, op);
			PreloadResource(RT_CSTR, *ip);
			DrawPicture(80, 72, op);
			if (op == ANIM_FLAG)
				Setcolor(13, gNationFlagColors[gParty.nation]);
		} else {
			gNextFrameStyle = 9;
			if (op == ')')
				gSetupId = (AskMonth() + 2) * 2;
			else if (op == '*') {
				gSetupId += ShowCStrMenu(96, 96, CSTR_MORE_PRECISE) + 2;
				LoadMapData();
				CheckQuizAnswer(&rec);
				if (gDifficulty == 4)
					while (*ip++)
						;
				ClearScreen();
			} else if (op == CSTR_GOTTEN_OFF)
				result = !ShowCStrMenu(90, 100, CSTR_GOTTEN_OFF);
			else {
				ShowCStrWindowFormatted(-1, 2, op, fleetWord, cityName, year, playerName);
				textCount++;
				if (textCount == 1)
					PlaySelectedSound(TUNE_GOOD_NEWS, 1);
				else if (textCount == 2)
					PlaySelectedSound(TUNE_GOOD_NEWS, 2);
				WaitClickToContinue(96, 176);
			}
		}
	}
	HUnlock(res);
	if (gMemSizeClass) {
		HUnlock(res);
		HPurge(res);
	} else
		ReleaseResource(res);
	return result;
}

/*
 * The sailing master's advice at the start: for every other nation the
 * nearest city, with its distance (a few / many days) and direction.
 */
SailingMasterAdvice()
{
	int nearest[4];
	int bestDist[4];
	unsigned curX;
	unsigned curY;
	int dist;
	int dx;
	int dy;
	Handle distWord;
	Handle text;
	Handle line;
	char buf[128];
	char dirEW[16];
	char dirNS[16];
	register int i;
	register City *c;

	ClearScreen();
	for (i = 0; i < 4; i++) {
		nearest[i] = -1;
		bestDist[i] = 32767;
	}
	curX = gCurrentCity->x;
	curY = gCurrentCity->y;
	for (i = 0, c = gCityData.cities; i < gTownCount; i++, c++) {
		if (i == gCurrentCityIndex)
			continue;
		dist = ABS(curX - c->x) + ABS(curY - c->y);
		if (dist < bestDist[c->nation]) {
			bestDist[c->nation] = dist;
			nearest[c->nation] = i;
		}
	}
	text = FormatHandle(GetCStr(CSTR_SAILING_MASTER), gCurrentCity->name,
	    FormatIndString(buf, CSTL_NATION_ADJ, gCurrentCity->nation));
	for (i = 0; i < 4; i++) {
		if (i == gCurrentCity->nation || nearest[i] == -1)
			continue;
		c = &gCityData.cities[nearest[i]];
		dx = c->x - curX;
		dy = c->y - curY;
		if (ABS(dx) > ABS(dy) * 2)
			dy = 0;
		if (ABS(dy) > ABS(dx) * 2)
			dx = 0;
		dirEW[0] = 0;
		dirNS[0] = 0;
		if (dy < 0)
			FormatIndString(dirNS, CSTL_DIRECTIONS, 0);
		if (dy > 0)
			FormatIndString(dirNS, CSTL_DIRECTIONS, 1);
		if (dx < 0)
			FormatIndString(dirEW, CSTL_DIRECTIONS, 3);
		if (dx > 0)
			FormatIndString(dirEW, CSTL_DIRECTIONS, 2);
		distWord = GetCStr(ABS(dx) + ABS(dy) > 30 ? CSTR_MANY : CSTR_A_FEW);
		line = FormatHandle(GetCStr(CSTR_CLOSEST_CITY),
		    FormatIndString(buf, CSTL_NATION_ADJ, i), c->name, distWord, dirNS, dirEW);
		AppendHandleToString(text, line);
		DisposeHandle(line);
	}
	SetHandleSize(text, GetHandleSize(text) - 2);
	PtrAndHand("\323\r", text, 3L);
	HLock(text);
	gNextFrameStyle = 4;
	ShowTextWindow(-1, 24, *text);
	WaitClickToContinue(96, 176);
	DisposeHandle(text);
}

/*
 * The first question of the intro quiz: "When will the treasure fleet
 * arrive?" in a box at (8, 88)-(258, 165) with the 12 months in two
 * columns.  Returns the month clicked, 0..11.
 */
AskMonth()
{
	Rect box;
	char str[64];
	int lineCount;
	int firstChoice;
	Handle text;
	register int i;

	box.left = 8;
	box.top = 88;
	box.right = 258;
	box.bottom = 165;
	StopAnimsInRect(&box);
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box, 9);
	text = GetCStr(CSTR_CAREFULLY_CONSULT);
	HLock(text);
	(void)WordWrapText(*text, &lineCount, &firstChoice);
	DrawWrappedLines(&box, *text, lineCount, firstChoice);
	SetOrigin(-box.left, -box.top);
	for (i = 0; i < 12; i++) {
		MoveTo(i / 6 * 120 + 14, (i % 6 + 2) * 8 + 14);
		FormatIndString(str, CSTL_MONTHS_QUOTED, i);
		DrawCString(str);
	}
	SetOrigin(0, 0);
	InsetRect(&box, 4, 7);
	return SelectMonthFromGrid(&box, 12);
}

/* Lets the player click one of count months in AskMonth's grid; returns it. */
SelectMonthFromGrid(grid, count)
Rect *grid;
int count;
{
	int month;
	int hilited;
	int result;
	Point where;
	Rect cellRect;
	Rect hitRect;
	EventRecord event;

	hilited = count + 1;
	result = -2;
	hitRect.left = 0;
	hitRect.top = 16;
	hitRect.right = 239;
	hitRect.bottom = hitRect.top + 47;
	while (result == -2) {
		SetOrigin(0, 0);
		GetNextEventHotkeys(EVERY_EVENT, &event);
		SetOrigin(-grid->left, -grid->top);
		where = event.where;
		LocalToGlobal(&where);
		month = PtInRect(where, &hitRect) ? where.v / 8 + where.h / 120 * 6 - 2 : -1;
		if (month != hilited) {
			if (hilited >= 0 && hilited < count) {
				GetMonthCellRect(&cellRect, hilited);
				HideCursor();
				RecolorRect(&cellRect, 4, 9);
				ShowCursor();
			}
			if (month >= 0 && month < count) {
				GetMonthCellRect(&cellRect, month);
				HideCursor();
				RecolorRect(&cellRect, 9, 4);
				ShowCursor();
			}
		}
		hilited = month;
		if (event.what == EVT_MOUSE_UP && month >= 0 && month < count) {
			result = month;
			HideCursor();
			RecolorRect(&cellRect, 4, 1);
			ShowCursor();
		}
	}
	SetOrigin(0, 0);
	return result;
}

/* The rectangle of month n in AskMonth's grid. */
GetMonthCellRect(r, month)
register Rect *r;
int month;
{
	r->left = month / 6 * 120 + 5;
	r->top = (month % 6 + 2) * 8 + 1;
	r->right = r->left + 115;
	r->bottom = r->top + 7;
}
