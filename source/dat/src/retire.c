/*
 * retire.c - the end of a career (module 7, 0x16AE0-0x1788D).
 *
 * Retire shows what became of the player: rank and land, wealth, fame,
 * age, wife, family and wounds; then the Pirate Points, the job they earn
 * and the offer to play on, to enter the Hall of Fame or to start again.
 * The module's double pool (0x31C9C) holds, in first-use order,
 * 8, 1, 6, 20, -1, 100, 500 and 330.
 */
#include "pirates.h"

/* CStr ids */
#define CSTR_FURTHER_ADVENTURES		194
#define CSTR_LURE_SEA_STRONG_MAY		192
#define CSTR_DO_WISH_EXPLOITS_RECORDED	193
#define CSTR_DO_WISH_PLAY_ANOTHER		200
#define CSTR_THANK_GOODBYE		201
#define CSTR_MAKING_MEMBER_COMMUNITY	195
#define CSTR_RETIRED_FROM_PRIVATEERING_AGE		196
#define CSTR_SUCCEEDED_RESCUING_MEMBER_FAMILY		197
#define CSTR_WERE_WOUNDED		198
#define CSTR_PIRATE_POINTS		199

#define TEXT_HILITE	COLOR_BLUE

#define NUMBER_WORDS_PLURAL	0	/* CSt#15: "s" */

/* CSt#256 (CSTL_RETIRE_RANK) */
#define RR_NO_RANK	0	/* "You failed to achieve a rank" */
#define RR_TITLE	1	/* "You achieved the title of " */
#define RR_FIRST_RANK	2	/* "%s$0 %s" */
#define RR_NEXT_RANK	3	/* " and %s$0 %s" */
#define RR_LEVEL	4	/* .. 11: "an undistinguished" .. "an extremely important" */
#define RR_LEVEL_MAX	11

/* CSt#257 (CSTL_RETIRE_WEALTH) */
#define RW_SENTENCE	0	/* "You accumulated the sum of %u0 gold pieces ..." */
#define RW_LAND		1	/* "and %u acres of land " */
#define RW_LEVEL	2	/* .. 8: "a penniless pauper" .. "an extremely wealthy man" */

/* CSt#258 (CSTL_RETIRE_REPUTATION) */
#define RREP_CAREER	0	/* "Your exploits on the high seas leave you ..." */
#define RREP_EXPEDITION	1	/* "Your share of the expedition's plunder ..." */
#define RREP_LEVEL	2	/* .. 8: "a cautious and cowardly" .. "a brave, bold, and fearless" */

/* CSt#259 (CSTL_RETIRE_BRIDE) */
#define RB_NO_BRIDE	0	/* "You were unable to find a bride." */
#define RB_BRIDE	1	/* "Your bride is %s." ; + gMarried: her description */

/* CSt#260 (CSTL_RETIRE_MOOD) */
#define RM_SENTENCE	0	/* "In the course of your travels, you become %s." */
#define RM_LEVEL	1	/* .. 6: "sad and bitter" .. "happy and fun-loving" */

/* CSt#261 (CSTL_RETIRE_NOBILITY) */
#define RN_SENTENCE	0	/* "Your pirating days are at an end. ... you become a %s%s." */
#define RN_TITLE	1	/* .. 5: " (baron)" .. " (prince)" */

#define LURE_RETURN	1	/* CSTR_LURE_SEA_STRONG_MAY: "return to the pirate life?" */

#define RETIRE_JOBS	24	/* CSt#262, ANIM_ADVISOR .. */

extern double pow();

/*
 * The end of the career.  Returns RETIRE_PLAY_ON to go on sailing,
 * RETIRE_NEW_GAME for a new game, RETIRE_QUIT to quit.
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
	for (i = 0; i < NUM_NATIONS; i++)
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
			if (ShowCStrMenu(24, 24, CSTR_LURE_SEA_STRONG_MAY) == LURE_RETURN) {
				gGameFlags |= GF_CONTINUE_CAREER;
				StopCurrentSound();
				return RETIRE_PLAY_ON;
			}
		}
		if (points >= 0 && ShowCStrMenu(32, 88, CSTR_DO_WISH_EXPLOITS_RECORDED) == MENU_YES)
			HallOfFame(job, points);
	}
	gCareerEndInPort = 1;
	if (ShowCStrMenu(16, 136, CSTR_DO_WISH_PLAY_ANOTHER) == MENU_YES) {
		StopCurrentSound();
		return RETIRE_NEW_GAME;
	}
	ClearScreen();
	ShowCStrWindow(64, 64, CSTR_THANK_GOODBYE);
	deadline = gVblCount + 300;
	while (deadline > gVblCount && !Button())
		;
	StopCurrentSound();
	return RETIRE_QUIT;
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
	text = FormatCString(FormatIndString(formatBuf, CSTL_RETIRE_REPUTATION, RREP_EXPEDITION),
		gPersonalGold10,
		FormatIndString(phraseBuf, CSTL_RETIRE_REPUTATION,
			(level < 6 ? level : 6) + RREP_LEVEL));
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
		FormatIndString(word, CSTL_RETIRE_RANK, RR_NO_RANK);
	else {
		for (nation = 0; nation < NUM_NATIONS; nation++)
			if (gRank[nation]) {
				part = FormatCString(
					FormatIndString(rankFmt, CSTL_RETIRE_RANK, text == 0 ? RR_FIRST_RANK : RR_NEXT_RANK),
					FormatIndString(word, CSTL_NATION_ADJ_ARTICLE, (int)nation),
					FormatIndString(rankTitle, CSTL_RANK_TITLES, gRank[nation]));
				if (text == 0)
					text = part;
				else {
					AppendHandleToString(text, part);
					DisposeHandle(part);
				}
			}
		FormatIndString(word, CSTL_RETIRE_RANK, RR_TITLE);
	}
	level = ranks * 5 / 2 + RR_LEVEL;
	if (level > RR_LEVEL_MAX)
		level = RR_LEVEL_MAX;
	ShowCStrWindowFormatted(8, 8, CSTR_MAKING_MEMBER_COMMUNITY, word, text,
		FormatIndString(phrase, CSTL_RETIRE_RANK, level));
	if (text)
		DisposeHandle(text);
	WaitClickToContinue(96, 176);

	level = sqrt((gPersonalGold10 + gLand50Acres * 100.0) / 500.0);
	if (level > 6)
		level = 6;
	if (gLand50Acres)
		part = FormatCString(FormatIndString(word, CSTL_RETIRE_WEALTH, RW_LAND),
			gLand50Acres * 50);
	else
		part = 0;
	text = FormatCString(FormatIndString(word, CSTL_RETIRE_WEALTH, RW_SENTENCE),
		gPersonalGold10, part,
		FormatIndString(phrase, CSTL_RETIRE_WEALTH, level + RW_LEVEL));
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
	text = FormatCString(FormatIndString(word, CSTL_RETIRE_REPUTATION, RREP_CAREER),
		FormatIndString(phrase, CSTL_RETIRE_REPUTATION, level + RREP_LEVEL));
	ShowTextWindowHandle(16, 96, text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);

	text = FormatHandle(GetCStr(CSTR_RETIRED_FROM_PRIVATEERING_AGE), years + 25);
	if (!gMarried) {
		FormatIndString(word, CSTL_RETIRE_BRIDE, RB_NO_BRIDE);
		PtrToHand(word, &part, strlen(word) + 1L);
	} else
		part = FormatCString(FormatIndString(word, CSTL_RETIRE_BRIDE, RB_BRIDE),
			FormatIndString(phrase, CSTL_RETIRE_BRIDE, gMarried + RB_BRIDE));
	AppendHandleToString(text, part);
	DisposeHandle(part);

	if (gLostRelative) {
		FormatIndString(word, CSTL_NUMBER_WORDS, gLostRelative);
		LOWER_FIRST(word);
		if (gLostRelative == 1)
			phrase[0] = 0;
		else
			FormatIndString(phrase, CSTL_NUMBER_WORDS, NUMBER_WORDS_PLURAL);
		part = FormatHandle(GetCStr(CSTR_SUCCEEDED_RESCUING_MEMBER_FAMILY), word, phrase);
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
	part = FormatCString(FormatIndString(word, CSTL_RETIRE_MOOD, RM_SENTENCE),
		FormatIndString(phrase, CSTL_RETIRE_MOOD, level + RM_LEVEL));
	AppendHandleToString(text, part);
	DisposeHandle(part);
	ShowTextWindowHandle(16, 112, text);
	DisposeHandle(text);
	WaitClickToContinue(96, 176);
}

/*
 * The Pirate Points: gold, land, ranks, fame, wife and family less wounds,
 * scaled by the years left; then the list of the RETIRE_JOBS jobs with the one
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
		if (jobIndex > RETIRE_JOBS - 1)
			jobIndex = RETIRE_JOBS - 1;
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
	for (index = 0; index < RETIRE_JOBS; index++, v += 8) {
		if (index == jobIndex)
			gThePort->fgColor = TEXT_HILITE;
		else
			gThePort->fgColor = COLOR_TEXT;
		if (index == RETIRE_JOBS - 1) {
			h++;
			v--;
		}
		MoveTo(h, v);
		FormatIndString(buf, CSTL_RETIRE_JOBS, index);
		DrawCString(buf);
	}
	gThePort->fgColor = COLOR_TEXT;

	noble = (points - 100) / 20;
	if (noble > 4)
		noble = 4;
	FormatIndString(jobName, CSTL_RETIRE_JOBS, jobIndex);
	LOWER_FIRST(jobName);
	jobText = FormatCString(FormatIndString(fmt, CSTL_RETIRE_NOBILITY, RN_SENTENCE), jobName,
		noble < 0 ? (char *)0 : FormatIndString(buf, CSTL_RETIRE_NOBILITY, noble + RN_TITLE));
	gWrapWidth = 162;
	ShowTextWindowHandle(0, 0, jobText);
	DisposeHandle(jobText);

	jobIndex += ANIM_ADVISOR;
	PreloadResource(RT_CSTR, CSTR_PIRATE_POINTS);
	PreloadResource(RT_ANIM, jobIndex);
	SelectSound(TUNE_GROUP_TITLE, 0);
	if (points < 0 || points > 9)
		h = 11;
	else
		h = 14;
	ShowCStrWindowFormatted(h, 179, CSTR_PIRATE_POINTS, points);
	DrawPicture(16, 55, jobIndex);
	PlaySelectedSound(TUNE_GROUP_KEEP, -1);
	do
		GetNextEventHotkeys(-1, &gEvent);	/* every event (not EVERY_EVENT: -1 compiles differently) */
	while (gEvent.what != MOUSE_DOWN);
	return points;
}
