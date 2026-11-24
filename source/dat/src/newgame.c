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
#include "pirates.h"
#include "textedit.h"

/* a 'Char' resource: a starting setup (a nationality in an era, or a famous expedition) */
typedef struct {
	char		name[20];
	unsigned	crew;		/* +20: the party block, 13 bytes */
	unsigned char	cannon;
	unsigned char	nation;
	unsigned	gold10;
	unsigned char	foodTons, goodsTons, cargo2Tons, unused1D;
	unsigned char	foodFrac, fleetPoints, shipCount;
	char		ships[MAX_SHIPS]; /* +33 */
	char		pad29;
	char		reputation[5];	/* +42 */
	char		rank[5];	/* +47 */
	char		nationMatrix[NUM_NATIONS][NUM_NATIONS]; /* +52 */
	MapPoint	startPos[4];	/* +68 */
	int		era;		/* +76 */
	int		day;		/* +78 */
	int		discontent;	/* +80 */
} CharSetup;

#define NUM_ERAS		7
#define ERA_DEFAULT		ERA_1660
#define CHAR_JOHN_HAWKINS	17	/* the first famous expedition */

/* strings (CStr) */
#define CSTR_MORE_PRECISE_WILL_ARRIVE	42
#define CSTR_CAREFULLY_CONSULT	41
#define CSTR_INCOGNITO		66
#define CSTR_A_FEW		71
#define CSTR_MANY		72
#define CSTR_WELCOME_PIRATES_RETURN_US		128
#define CSTR_SELECT_EXPEDITION	129
#define CSTR_DO_WISH_SELECT_SPECIAL	130
#define CSTR_SELECT_TIME_PERIOD	131
#define CSTR_WHAT_FAMILY_NAME	133
#define CSTR_MR_WHICH_DIFFICULTY_LEVEL		134
#define CSTR_WHICH_SPECIAL_ABILITY_DO	135
#define CSTR_SAILING_MASTER_TAKES_ASIDE	136
#define CSTR_CLOSEST_CITY_WHICH_LIES	137
#define CSTR_WHICH_NATIONALITY_WILL_CHOOSE	254
#define CSTR_GOTTEN_OFF_RATHER_UNPROMISING		6

#define ANIM_MERCHMAN		22

/* the title menu (CStr 128) */
#define TITLE_NEW_CAREER	0
#define TITLE_LOAD_GAME		1
#define TITLE_EXPEDITION	2
#define TITLE_HALL_OF_FAME	3

#define PERIOD_YES		1	/* CStr 130: "Yes" */

/* the intro set-up (InitNewCareerRandomState) */
#define INTRO_TOWN		63	/* bits 0-5: the town of the quiz */
#define INTRO_SILVER_TRAIN	64	/* the silver train's schedule, else the fleet's */

/* CSt#27 */
#define DIR_NORTH		0
#define DIR_SOUTH		1
#define DIR_EAST		2
#define DIR_WEST		3

#define MAX_FAMILY_NAME	11	/* characters of the family name */
#define ENTER_KEY	3	/* the Macintosh Enter key's character code (ETX) */

#define MONTH_PENDING	(-2)	/* SelectMonthFromGrid: nothing chosen yet */

extern unsigned char gStartDifficulty;

extern CharSetup **ChooseStartingSetup();

static int gTitleShown = 0;

/* the 'Char' setups offered per era, one per nationality; 0 = none */
static char gSetupChoices[NUM_ERAS][NUM_NATIONS] = {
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
		switch (ShowCStrMenu(40, 24, CSTR_WELCOME_PIRATES_RETURN_US)) {
		case TITLE_NEW_CAREER:
			ChooseEraAndStart();
			break;
		case TITLE_LOAD_GAME:
			if (!LoadGameDialog())
				continue;
			ClearScreen();
			InitLoadedEra();
			SetCursor(gCursors);
			again = 0;
			break;
		case TITLE_EXPEDITION:
			ChooseFamousExpedition();
			break;
		case TITLE_HALL_OF_FAME:
			HallOfFame(HOF_SHOW_ONLY, HOF_SHOW_ONLY);
			continue;
		}
		if (again) {
			InitSchedules();
			AskFamilyName(gPlayerName);
			gStartDifficulty = gDifficulty =
			    ShowCStrMenuFormatted(96, 104, CSTR_MR_WHICH_DIFFICULTY_LEVEL, gPlayerName);
			gSpecialSkill = ShowCStrMenu(56, 120, CSTR_WHICH_SPECIAL_ABILITY_DO) + SKILL_FENCING;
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
		OpenResFile(RES_FILE_B);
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

	for (i = 0, p = (char *)&gVoyageState; i < sizeof(VoyageState); i++)
		*p++ = 0;
	for (i = 0, p = gPrisoners; i < MAX_PRISONERS; i++)
		*p++ = 0;
	for (i = 0, p = gPlayerState; i < PLAYER_STATE_SIZE; i++)
		*p++ = 0;
	for (i = 0, p = (char *)&gParty; i < sizeof(Party); i++)
		*p++ = 0;
	gMission.type = MISSION_NONE;
	for (i = 0; i < MAX_VILLAINS; i++)
		gVillains[i].nationPlus1 = 0;
	for (i = 0; i < MAX_SITES; i++) {
		gHiddenSites[i].pieces = 0;
		gOtherParties[i].shipCount = 0;
	}
	gVoyageResume = RESUME_NEW;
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
	BlockMove(*res, &gCityData, (long)sizeof(CityResource));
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
	BlockMove(*res, &gMainTables, (long)sizeof(MainTables));
	if (gMemSizeClass) {
		HUnlock(res);
		HPurge(res);
	} else
		ReleaseResource(res);
	for (other = 0; other <= ERA_1680; other++) {
		if (other == ERA_1580 || other == era)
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

	if (ShowCStrMenu(16, 8, CSTR_DO_WISH_SELECT_SPECIAL) == PERIOD_YES) {
		era = ShowCStrMenu(16, 8, CSTR_SELECT_TIME_PERIOD);
		if (era)
			era++;		/* no ERA_1580 */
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
	CharSetup **setups[NUM_NATIONS];
	Handle menu;
	register int i, choice;
	register char *choices;

	choices = gSetupChoices[era];
	menu = GetCStr(CSTR_WHICH_NATIONALITY_WILL_CHOOSE);
	HandToHand(&menu);
	for (i = 0; i < NUM_NATIONS; i++)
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
	for (i = 0; i < NUM_NATIONS; i++)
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
	dayOfYear = gDay % DAYS_PER_YEAR;
	gYearsElapsed = gDay / DAYS_PER_YEAR;
	v = dayOfYear / 15 - 18 + (gEra & 1) * 2;
	if (v < 0)
		v += 24;
	gTreasureFleetRoutePos = v;
	/* -1: ROUTE_AWAY (an int -1 compiles differently from 0xFF) */
	gTreasureFleetTown = v >= ROUTE_STOPS ? -1 : gCityData.treasureFleetRoute[v];
	v = dayOfYear / 15 - 6 + (gEra & 1) * 2;
	if (v < 0)
		v += 24;
	gSilverTrainRoutePos = v;
	gSilverTrainTown = v >= ROUTE_STOPS ? -1 : gCityData.silverTrainRoute[v];
	gNameListSel = XbiosRandom() & 3;
	yearStart = gDay - gDay % DAYS_PER_YEAR;
	dayStep = (gDay - yearStart) / 6;
	logDay = yearStart + dayStep / 2;
	gLogCount = 0;
	for (i = 0; i <= NATION_FRANCE; i++)
		for (j = i + 1; j <= NATION_HOLLAND; j++) {
			v = gNationMatrix[i][j];
			n = gLogCount++;
			e->day = logDay;
			if (v) {
				e->type = (unsigned char)(v + LOG_RELATION);
				e->param = i * 4 + j;
			} else {
				e->type = (unsigned char)(XbiosRandom() % 5) + LOG_INDIAN_ATTACK;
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

	text = GetCStr(CSTR_WHAT_FAMILY_NAME);
	HLock(text);
	textWidth = WordWrapText(*text, &lineCount, &firstChoice);
	boxWidth = textWidth + 20;
	boxHeight = lineCount * 8 + 56;
	box.left = 40;
	box.top = 80;
	box.right = boxWidth + 40;
	box.bottom = boxHeight + 80;
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box, COLOR_TEXT);
#if FIX_BUGS
	/* fix for bug 1.9 (original_game_bugs.md): all four arguments; lineCount = no choice lines */
	DrawWrappedLines(&box, *text, lineCount, lineCount);
#else
	DrawWrappedLines(&box, *text, lineCount);
#endif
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
	FlushEvents(1 << MOUSE_DOWN | 1 << KEY_DOWN, 0);
	for (;;) {
		TEIdle(hTE);
		if (!GetNextEventHotkeys(EVERY_EVENT, &ev))
			continue;
		if (ev.what == KEY_DOWN) {
			key = ev.message & CHAR_CODE_MASK;
			if (key == '\r' || key == ENTER_KEY)
				break;
			if ((*hTE)->teLength >= MAX_FAMILY_NAME && key >= ' '
			    && (*hTE)->selStart == (*hTE)->selEnd)
				SysBeep(5);
			else
				TEKey(key, hTE);
		} else if (ev.what == MOUSE_DOWN) {
			LocalToGlobal(&ev.where);
			if (PtInSingleButton(ev.where)) {
				if (TrackSingleButton(ev.where))
					break;
			} else if (PtInRect(ev.where, &fieldRect))
				TEClick(ev.where, ev.modifiers & MOD_SHIFT ? 1 : 0, hTE);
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
	BlockMove(sp->ships, gParty.ships, (long)sizeof(gParty.ships));
	BlockMove(sp->reputation, gReputation, (long)sizeof(gReputation));
	gReputation[NATION_PIRATES] = -1;
	gPersonalGold10 = 20;
	BlockMove(sp->rank, gRank, (long)sizeof(gRank));
	BlockMove(sp->nationMatrix, gNationMatrix, (long)sizeof(gNationMatrix));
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

	city = &gCityData.cities[setup & INTRO_TOWN];
	result = -1;
	textCount = 0;
	fleetWord = GetCStr(setup & INTRO_SILVER_TRAIN ? CSTR_SILVER_TRAIN : CSTR_TREASURE_FLEET);
	HNoPurge(fleetWord);
	cityName = city->name;
	year = gEra * YEARS_PER_ERA + START_YEAR;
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
			PlaySelectedSound(TUNE_GROUP_GOOD_NEWS, 2);
		} else if (!rawOp)
			result = 0;
		else if (op >= '2' && op <= '7') {
			if (rawOp < 0)
				ClearScreen();
			if (op == '4')
				op = ANIM_MERCHMAN;
			PreloadResource(RT_ANIM, op);
			PreloadResource(RT_CSTR, *ip);
			DrawPicture(80, 72, op);
			if (op == ANIM_MERCHMAN)
				Setcolor(COLOR_FLAG, gNationFlagColors[gParty.nation]);
		} else {
			gNextFrameStyle = COLOR_TEXT;
			if (op == ')')
				gSetupId = (AskMonth() + 2) * 2;
			else if (op == '*') {
				gSetupId += ShowCStrMenu(96, 96, CSTR_MORE_PRECISE_WILL_ARRIVE) + 2;
				LoadMapData();
				CheckQuizAnswer(&rec);
				if (gDifficulty == DIFFICULTY_DUELIST)	/* the wrong answer */
					while (*ip++)
						;
				ClearScreen();
			} else if (op == CSTR_GOTTEN_OFF_RATHER_UNPROMISING)
				result = !ShowCStrMenu(90, 100, CSTR_GOTTEN_OFF_RATHER_UNPROMISING);
			else {
				ShowCStrWindowFormatted(WINDOW_CENTERED, 2, op, fleetWord, cityName, year, playerName);
				textCount++;
				if (textCount == 1)
					PlaySelectedSound(TUNE_GROUP_GOOD_NEWS, 1);
				else if (textCount == 2)
					PlaySelectedSound(TUNE_GROUP_GOOD_NEWS, 2);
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
	for (i = 0; i < NUM_NATIONS; i++) {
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
	text = FormatHandle(GetCStr(CSTR_SAILING_MASTER_TAKES_ASIDE), gCurrentCity->name,
	    FormatIndString(buf, CSTL_NATION_ADJ, gCurrentCity->nation));
	for (i = 0; i < NUM_NATIONS; i++) {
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
			FormatIndString(dirNS, CSTL_DIRECTIONS, DIR_NORTH);
		if (dy > 0)
			FormatIndString(dirNS, CSTL_DIRECTIONS, DIR_SOUTH);
		if (dx < 0)
			FormatIndString(dirEW, CSTL_DIRECTIONS, DIR_WEST);
		if (dx > 0)
			FormatIndString(dirEW, CSTL_DIRECTIONS, DIR_EAST);
		distWord = GetCStr(ABS(dx) + ABS(dy) > 30 ? CSTR_MANY : CSTR_A_FEW);
		line = FormatHandle(GetCStr(CSTR_CLOSEST_CITY_WHICH_LIES),
		    FormatIndString(buf, CSTL_NATION_ADJ, i), c->name, distWord, dirNS, dirEW);
		AppendHandleToString(text, line);
		DisposeHandle(line);
	}
	SetHandleSize(text, GetHandleSize(text) - 2);
	PtrAndHand("\323\r", text, 3L);
	HLock(text);
	gNextFrameStyle = COLOR_RED;
	ShowTextWindow(WINDOW_CENTERED, 24, *text);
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
	DrawWindowFrame(&box, COLOR_TEXT);
	text = GetCStr(CSTR_CAREFULLY_CONSULT);
	HLock(text);
	(void)WordWrapText(*text, &lineCount, &firstChoice);
	DrawWrappedLines(&box, *text, lineCount, firstChoice);
	SetOrigin(-box.left, -box.top);
	for (i = 0; i < MONTHS_PER_YEAR; i++) {
		MoveTo(i / 6 * 120 + 14, (i % 6 + 2) * 8 + 14);
		FormatIndString(str, CSTL_MONTHS_QUOTED, i);
		DrawCString(str);
	}
	SetOrigin(0, 0);
	InsetRect(&box, 4, 7);
	return SelectMonthFromGrid(&box, MONTHS_PER_YEAR);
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
	result = MONTH_PENDING;
	hitRect.left = 0;
	hitRect.top = 16;
	hitRect.right = 239;
	hitRect.bottom = hitRect.top + 47;
	while (result == MONTH_PENDING) {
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
				RecolorRect(&cellRect, COLOR_HILITE, COLOR_TEXT);
				ShowCursor();
			}
			if (month >= 0 && month < count) {
				GetMonthCellRect(&cellRect, month);
				HideCursor();
				RecolorRect(&cellRect, COLOR_TEXT, COLOR_HILITE);
				ShowCursor();
			}
		}
		hilited = month;
		if (event.what == MOUSE_UP && month >= 0 && month < count) {
			result = month;
			HideCursor();
			RecolorRect(&cellRect, COLOR_HILITE, COLOR_BLUE);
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
