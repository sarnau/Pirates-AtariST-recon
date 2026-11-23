/*
 * retire.c - the end of a career (module 7, 0x16AE0-0x1788D).
 *
 * Retire shows what became of the player: rank and land, wealth, fame,
 * age, wife, family and wounds; then the Pirate Points, the job they earn
 * and the offer to play on, to enter the Hall of Fame or to start again.
 * The module's double pool (0x31C9C) holds, in first-use order,
 * 8, 1, 6, 20, -1, 100, 500 and 330.
 */

typedef struct {
	int left, top, right, bottom;	/* x first, unlike the Mac */
} Rect;

typedef struct {
	int h, v;
} Point;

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
	unsigned mode;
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

/* gGameFlags */
#define GF_FAMOUS_EXPEDITION	1
#define GF_CONTINUE_CAREER	4

#define EV_MOUSEDOWN	1

#define DIFFICULTY_DUELIST	4	/* the hardest level */
#define SKILL_MEDICINE		5

/* CStr ids */
#define CSTR_FURTHER_ADVENTURES		194
#define CSTR_LURE_OF_THE_SEA		192
#define CSTR_WISH_EXPLOITS_RECORDED	193
#define CSTR_PLAY_ANOTHER		200
#define CSTR_THANK_GOODBYE		201
#define CSTR_MEMBER_OF_COMMUNITY	195
#define CSTR_RETIRED_AT_AGE		196
#define CSTR_RESCUED_FAMILY		197
#define CSTR_WERE_WOUNDED		198
#define CSTR_PIRATE_POINTS		199

/* CStList ids */
#define CSTL_RANK_TITLES		4
#define CSTL_NUMBER_WORDS		15
#define CSTL_NATION_ADJ_ARTICLE		16
#define CSTL_TIMES			20
#define CSTL_RETIRE_RANK		256
#define CSTL_RETIRE_WEALTH		257
#define CSTL_RETIRE_REPUTATION		258
#define CSTL_RETIRE_BRIDE		259
#define CSTL_RETIRE_MOOD		260
#define CSTL_RETIRE_NOBILITY		261
#define CSTL_RETIRE_JOBS		262

#define RT_CSTR		0x43537472L	/* 'CStr' */
#define RT_ANIM		0x416E696DL	/* 'Anim' */
#define ANIM_ADVISOR	56		/* first of the 24 job pictures */

#define TEXT_NORMAL	9		/* colour of normal text */
#define TEXT_HILITE	1

#define LOWER_FIRST(s)	if (s[0] >= 'A' && s[0] <= 'Z') s[0] += 'a' - 'A'

extern char gPlayerName[];
extern unsigned char gRank[];
extern unsigned char gLostRelative, gWounds, gMarried, gYearsElapsed;
extern unsigned char gLand50Acres, gDifficulty, gSpecialSkill;
extern char gFame;
extern unsigned char gGameFlags;
extern char gCareerEndInPort;
extern int gYearsInEra;
extern unsigned gPersonalGold10;
extern unsigned long gVblCount;
extern GrafPort *gThePort;
extern int gWrapWidth;
extern EventRecord gEvent;

extern double pow(), sqrt();
extern char *FormatIndString();
extern Handle FormatCString(), FormatHandle(), GetCStr();

/*
 * The end of the career.  Returns 0 to go on sailing, -1 for a new game,
 * 1 to quit.
 */
Retire()
{
	register int i;
	int ranks;
	int years;
	int points;
	int job;
	double happiness;
	unsigned long deadline;

	ranks = 0;
	ClearScreen();
	ShowCStrWindowFormatted(40, 56, CSTR_FURTHER_ADVENTURES, gPlayerName);
	WaitClickToContinue(96, 176);
	if (gGameFlags & GF_FAMOUS_EXPEDITION)
		ExpeditionReport();
	for (i = 0; i < 4; i++)
		ranks += gRank[i];
	happiness = gMarried / 8.0 + 1.0 - gWounds / 6.0 + gLostRelative / 8.0;
	years = gYearsInEra - gYearsElapsed;
	happiness *= (25 - years) / 20.0;
	if (happiness < -1.0)
		happiness = -1.0;
	if (gGameFlags & GF_FAMOUS_EXPEDITION)
		happiness = 2.0;
	else
		RetirementReport(ranks, years, happiness);
	points = PiratePointsAndJob(ranks, years, &job);
	if (!(gGameFlags & GF_FAMOUS_EXPEDITION) && gCareerEndInPort) {
		if (gDifficulty != DIFFICULTY_DUELIST
		 && (years + gWounds) / ((gSpecialSkill == SKILL_MEDICINE) + 3) < 4) {
			ClearScreen();
			if (ShowCStrMenu(24, 24, CSTR_LURE_OF_THE_SEA) == 1) {
				gGameFlags |= GF_CONTINUE_CAREER;
				StopCurrentSound();
				return 0;
			}
		}
		if (points >= 0 && ShowCStrMenu(32, 88, CSTR_WISH_EXPLOITS_RECORDED) == 0)
			HallOfFame(job, points);
	}
	gCareerEndInPort = 1;
	if (ShowCStrMenu(16, 136, CSTR_PLAY_ANOTHER) == 0) {
		StopCurrentSound();
		return -1;
	}
	ClearScreen();
	ShowCStrWindow(64, 64, CSTR_THANK_GOODBYE);
	deadline = gVblCount + 300;
	while (deadline > gVblCount && !Button())
		;
	StopCurrentSound();
	return 1;
}

/*
 * The end of a famous expedition: the player's share of the plunder and
 * the reputation it earns, level min(gPersonalGold10 ^ 0.7 / 40, 6).
 */
ExpeditionReport()
{
	char formatBuf[192];
	char phraseBuf[64];
	int level;
	Handle text;

	level = pow((double)gPersonalGold10, 0.7) / 40;
	text = FormatCString(FormatIndString(formatBuf, CSTL_RETIRE_REPUTATION, 1),
		gPersonalGold10,
		FormatIndString(phraseBuf, CSTL_RETIRE_REPUTATION,
			(level < 6 ? level : 6) + 2));
	ShowTextWindowHandle(16, 104, text);
	WaitClickToContinue(96, 176);
	DisposeHandle(text);
}

/*
 * The retirement texts: ranks and land, wealth, reputation, then age,
 * marriage, rescued relatives, wounds and the mood (3 * happiness).
 */
RetirementReport(ranks, years, happiness)
int ranks, years;
double happiness;
{
	register long nation;
	char phrase[128];
	char rankTitle[96];
	char word[32];
	char rankFmt[16];
	Handle text;
	Handle part;
	Handle times;
	int level;

	text = 0;
	if (ranks == 0)
		FormatIndString(word, CSTL_RETIRE_RANK, 0);
	else {
		for (nation = 0; nation < 4; nation++)
			if (gRank[nation]) {
				part = FormatCString(
					FormatIndString(rankFmt, CSTL_RETIRE_RANK, text == 0 ? 2 : 3),
					FormatIndString(word, CSTL_NATION_ADJ_ARTICLE, (int)nation),
					FormatIndString(rankTitle, CSTL_RANK_TITLES, gRank[nation]));
				if (text == 0)
					text = part;
				else {
					AppendHandleToString(text, part);
					DisposeHandle(part);
				}
			}
		FormatIndString(word, CSTL_RETIRE_RANK, 1);
	}
	level = ranks * 5 / 2 + 4;
	if (level > 11)
		level = 11;
	ShowCStrWindowFormatted(8, 8, CSTR_MEMBER_OF_COMMUNITY, word, text,
		FormatIndString(phrase, CSTL_RETIRE_RANK, level));
	if (text)
		DisposeHandle(text);
	WaitClickToContinue(96, 176);

	level = sqrt((gPersonalGold10 + gLand50Acres * 100.0) / 500.0);
	if (level > 6)
		level = 6;
	if (gLand50Acres)
		part = FormatCString(FormatIndString(word, CSTL_RETIRE_WEALTH, 1),
			gLand50Acres * 50);
	else
		part = 0;
	text = FormatCString(FormatIndString(word, CSTL_RETIRE_WEALTH, 0),
		gPersonalGold10, part,
		FormatIndString(phrase, CSTL_RETIRE_WEALTH, level + 2));
	if (part)
		DisposeHandle(part);
	ShowTextWindowHandle(16, 48, text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);

	level = gFame / 4 + 1;
	if (level > 6)
		level = 6;
	if (level < 0)
		level = 0;
	text = FormatCString(FormatIndString(word, CSTL_RETIRE_REPUTATION, 0),
		FormatIndString(phrase, CSTL_RETIRE_REPUTATION, level + 2));
	ShowTextWindowHandle(16, 96, text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);

	text = FormatHandle(GetCStr(CSTR_RETIRED_AT_AGE), years + 25);
	if (!gMarried) {
		FormatIndString(word, CSTL_RETIRE_BRIDE, 0);
		PtrToHand(word, &part, strlen(word) + 1L);
	} else
		part = FormatCString(FormatIndString(word, CSTL_RETIRE_BRIDE, 1),
			FormatIndString(phrase, CSTL_RETIRE_BRIDE, gMarried + 1));
	AppendHandleToString(text, part);
	DisposeHandle(part);

	if (gLostRelative) {
		FormatIndString(word, CSTL_NUMBER_WORDS, gLostRelative);
		LOWER_FIRST(word);
		if (gLostRelative == 1)
			phrase[0] = 0;
		else
			FormatIndString(phrase, CSTL_NUMBER_WORDS, 0);
		part = FormatHandle(GetCStr(CSTR_RESCUED_FAMILY), word, phrase);
		AppendHandleToString(text, part);
		DisposeHandle(part);
	}

	if (gWounds) {
		if (gWounds > 5)
			NumToString((long)gWounds, word);
		else {
			FormatIndString(word, CSTL_NUMBER_WORDS, gWounds);
			LOWER_FIRST(word);
		}
		times = FormatCString(FormatIndString(phrase, CSTL_TIMES,
			gWounds - 1 < 2 ? gWounds - 1 : 2), word);
		part = FormatHandle(GetCStr(CSTR_WERE_WOUNDED), times);
		DisposeHandle(times);
		AppendHandleToString(text, part);
		DisposeHandle(part);
	}

	level = 3 * happiness;
	if (level < 0)
		level = 0;
	if (level > 5)
		level = 5;
	part = FormatCString(FormatIndString(word, CSTL_RETIRE_MOOD, 0),
		FormatIndString(phrase, CSTL_RETIRE_MOOD, level + 1));
	AppendHandleToString(text, part);
	DisposeHandle(part);
	ShowTextWindowHandle(16, 112, text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);
}

/*
 * The Pirate Points: gold, land, ranks, fame, wife and family less wounds,
 * scaled by the years left; then the list of the 24 jobs with the one
 * earned highlighted (*job), its picture and the score.  Returns the points.
 */
PiratePointsAndJob(ranks, years, job)
int ranks, years;
int *job;
{
	register int index;
	register int h;
	register int v;
	long score;
	int points;
	int jobIndex;
	int noble;
	char fmt[192];
	char jobName[32];
	char buf[32];
	Handle jobText;
	Rect panel;

	score = gPersonalGold10;
	score += gLand50Acres * 50;
	score += ranks * 500;
	score += gFame * 200;
	score += gMarried * 1000;
	score += gLostRelative * 1000;
	score -= gWounds * 1000;
	points = score / 330.0 * (25 - years) / 20.0;
	if (points > 0) {
		jobIndex = 19 - points / 5;
		if (jobIndex < 0)
			jobIndex = 0;
	} else {
		jobIndex = 20 - points / 10;
		if (jobIndex > 23)
			jobIndex = 23;
	}
	*job = jobIndex;

	ClearScreen();
	panel.right = 319;
	panel.left = panel.right - 133;
	panel.top = 0;
	panel.bottom = 199;
	FillRectColor(&panel, gThePort->bkColor);
	DrawWindowFrameEx(&panel, RandomFrameStyle(), 1);
	h = panel.left + 9;
	v = panel.top + 11;
	for (index = 0; index < 24; index++, v += 8) {
		if (index == jobIndex)
			gThePort->fgColor = TEXT_HILITE;
		else
			gThePort->fgColor = TEXT_NORMAL;
		if (index == 23) {
			h++;
			v--;
		}
		MoveTo(h, v);
		FormatIndString(buf, CSTL_RETIRE_JOBS, index);
		DrawCString(buf);
	}
	gThePort->fgColor = TEXT_NORMAL;

	noble = (points - 100) / 20;
	if (noble > 4)
		noble = 4;
	FormatIndString(jobName, CSTL_RETIRE_JOBS, jobIndex);
	LOWER_FIRST(jobName);
	jobText = FormatCString(FormatIndString(fmt, CSTL_RETIRE_NOBILITY, 0), jobName,
		noble < 0 ? (char *)0 : FormatIndString(buf, CSTL_RETIRE_NOBILITY, noble + 1));
	gWrapWidth = 162;
	ShowTextWindowHandle(0, 0, jobText);
	DisposeHandle(jobText);

	jobIndex += ANIM_ADVISOR;
	PreloadResource(RT_CSTR, CSTR_PIRATE_POINTS);
	PreloadResource(RT_ANIM, jobIndex);
	SelectSound(1, 0);
	if (points < 0 || points > 9)
		h = 11;
	else
		h = 14;
	ShowCStrWindowFormatted(h, 179, CSTR_PIRATE_POINTS, points);
	DrawPicture(16, 55, jobIndex);
	PlaySelectedSound(-1, -1);
	do
		GetNextEventHotkeys(-1, &gEvent);
	while (gEvent.what != EV_MOUSEDOWN);
	return points;
}
