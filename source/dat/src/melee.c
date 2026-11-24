/*
 * melee.c - sword fights (module 22, 0x21254-0x21B3F).
 *
 * Duel() and the crew battle both end up in Melee(), which shows the fight
 * picture and the panel and lets MeleeSetup() build the engine block for the
 * assembly engine MeleeStep() (meleeeng.s).
 */
#include <osbind.h>
#include "pirates.h"

#define CSTR_WHICH_WEAPON_WILL_USE	160
#define CSTR_DISGRACED_YOURSELF_PERSONAL_COMBAT		301

#define ENGINE_CONTINUE	4	/* gEngineResult.code: redraw the morale labels */

/* CSt#32 / CStr 160: the weapons */
#define WEAPON_RAPIER		0
#define WEAPON_LONGSWORD	1
#define WEAPON_CUTLASS		2
#define NUM_WEAPONS		3

/* CSt#139 (CSTL_MELEE_LABELS) */
#define ML_TITLE	0	/* "%s vs. %s%s" */
#define ML_FORCE	1	/* "Force:" */
#define ML_MORALE	2	/* "Morale:" */
#define ML_MEN		3	/* "     men" */
#define ML_THE_SHIP	4	/* "the ship" */
#define ML_WEAPON	5	/* "Weapon:" */

#define COLOR_WEAPON	10	/* the palette colour of the opponent's weapon */

/* the 0xA0-byte engine block of MeleeStep (land_and_melee.md A.1) */
typedef struct {
	int unused00;		/* +0x00 */
	int playerX, playerY;	/* +0x02 */
	int playerWeapon;	/* +0x06 */
	int menP;		/* +0x08 */
	int playerPoints;	/* +0x0A */
	int engine0C[17];	/* +0x0C */
	int mode;		/* +0x2E */
	int engine30[16];	/* +0x30 */
	int textXEnemy;		/* +0x50 */
	int textXPlayer;	/* +0x52 */
	int textY;		/* +0x54 */
	int engine56[13];	/* +0x56 */
	int menE;		/* +0x70 */
	int enemyPoints;	/* +0x72 */
	int engine74[5];	/* +0x74 */
	int enemyWeapon;	/* +0x7E */
	int engine80[14];	/* +0x80 */
	int moveTableOfs;	/* +0x9C */
	int unused9E;		/* +0x9E */
} MeleeBlock;

/* COLOR_WEAPON for the opponent's weapon: rapier, longsword, cutlass */
static int gMeleeWeaponColors[NUM_WEAPONS] = { 0x373, 0x537, 0x773 };

/*
 * One-to-one sword fight against opponent (a captain or a kind of opponent)
 * of nation, with the given skill. Returns Melee(): FIGHT_WON, FIGHT_FLED or FIGHT_LOST.
 */
Duel(anim, opponent, nation, skill)
int anim, opponent, nation, skill;
{
	MeleeRecord rec;

	rec.menP = rec.menE = 1;
	rec.moraleP = rec.moraleE = 9;
	rec.opponent = opponent;
	rec.nation = nation;
	rec.skill = skill;
	rec.mode = MELEE_DUEL;
	return Melee(anim, &rec);
}

/*
 * The fight scene: picture anim, title, weapon menu (not in the intro
 * fight), panel, MeleeSetup(), then the outcome. Returns FIGHT_WON,
 * FIGHT_FLED or FIGHT_LOST.
 */
Melee(anim, rec)
int anim;
MeleeRecord *rec;
{
	int weapon;
	Rect panel;
	char labelFmt[64];
	char opponentName[32];
	char nationText[32];
	int menBefore;
	char **h;
	int result;

	menBefore = rec->menP;
	PreloadResource(RT_CSTL, CSTL_MORALE);
#if COPY_PROTECTION
	/* tamper check over the protection code */
	if (CRC16_Args(CRC16_Words, crc_code_words, 472, 1961) != 0x3FB5)
		Pterm(2);
#endif
	SetSceneMode(SCENE_MELEE);
	InitCursor();
	if (rec->mode != MELEE_INTRO) {
		PreloadResource(RT_CSTL, CSTL_WEAPONS);
		weapon = ShowCStrMenu(96, 144, CSTR_WHICH_WEAPON_WILL_USE);
	}
	HideCursor();
	ClearScreen();
	DrawPicture(11, 24, anim);
	gAnimsRunning = 0;
	SetSpriteClipRect(16, 28, gSceneWidth * 2 + 16, gSceneHeight + 32);
	if (rec->mode != MELEE_INTRO) {
		panel.left = 24;
		panel.top = 148;
		panel.right = 296;
		panel.bottom = 196;
		FillRectColor(&panel, gThePort->bkColor);
		DrawWindowFrame(&panel, COLOR_GREEN);
	}
	nationText[0] = 0;
	if (rec->mode == MELEE_CREW && rec->nation != NATION_UNKNOWN
	    && rec->nation != NATION_NONE) {
		FormatIndString(nationText, CSTL_NATION_ADJ, rec->nation);
		strcat(nationText, " ");
	}
	if (rec->nation == NATION_NONE)
		FormatCaptainName(rec->opponent, opponentName);
	else
		FormatIndString(opponentName, CSTL_OPPONENT_KINDS, rec->opponent);
	h = FormatCString(FormatIndString(labelFmt, CSTL_MELEE_LABELS, ML_TITLE),
	    gPlayerName, nationText, opponentName);
	HLock(h);
	ShowTextWindowHandle(160 - (TextWidthNoCodes(*h, 0, strlen(*h)) / 2 + 14), 1, h);
	DisposeHandle(h);
	if (rec->mode != MELEE_INTRO) {
		gThePort->fgColor = COLOR_TEXT;
		MoveTo(96, 164);
		DrawCString(rec->nation == NATION_NONE && !(rec->opponent & CAPTAIN_PIRATE)
		    ? strchr(opponentName, ' ') + 1 : opponentName);
		MoveTo(192, 164);
		DrawCString(gPlayerName);
		MoveTo(36, 172);
		FormatIndString(nationText, CSTL_MELEE_LABELS, ML_FORCE);
		DrawCString(nationText);
		MoveTo(36, 180);
		FormatIndString(nationText, CSTL_MELEE_LABELS, ML_MORALE);
		DrawCString(nationText);
		MoveTo(36, 188);
		FormatIndString(nationText, CSTL_MELEE_LABELS, ML_WEAPON);
		DrawCString(nationText);
	}
	gMouseKeysEnabled = 0;
	result = MeleeSetup(rec, rec->mode == MELEE_INTRO ? WEAPON_RAPIER : weapon);
	while (WaitMouseUp())
		;
	ClearScreen();
	gMouseKeysEnabled = 1;
	if (rec->mode != MELEE_INTRO) {
		if (result != FIGHT_WON && rec->mode != MELEE_CREW) {
			ShowCStrWindow(16, 16, CSTR_DISGRACED_YOURSELF_PERSONAL_COMBAT);
			WaitClickToContinue(96, 176);
			gFame = -1;
		} else if (result == FIGHT_LOST) {
			CapturedByEnemy();
			result = FIGHT_FLED;
		} else if (rec->mode == MELEE_CREW)
			gParty.crew -= menBefore - rec->menP;
	}
	SetSceneMode(SCENE_SAILING);
	return result;
}

/*
 * A lost crew battle: one more wound, the prison picture, and the way back
 * (next to the town, if it was one of ours).
 */
CapturedByEnemy()
{
	char buf[32];
	char away;

#if FIX_BUGS
	/* fix for bug 2.4 (original_game_bugs.md): index gTownCount is a waypoint, not a town */
	away = (gCurrentCity->nation & 0xFF) != gCityNation
	    || gCurrentCityIndex >= gTownCount;
#else
	away = (gCurrentCity->nation & 0xFF) != gCityNation
	    || gCurrentCityIndex > gTownCount;
#endif
	SetSceneMode(SCENE_SAILING);
	gWounds++;
	DrawPicture(16, 64, ANIM_PRISON);
	strcpy(buf, gCurrentCity->name);
	if (away)
		FormatIndString(buf, CSTL_MELEE_LABELS, ML_THE_SHIP);
	ShowCStrWindowFormatted(8, 8, CSTR_MEN_FLEE_PANIC_TIDE, buf);
	WaitClickToContinue(96, 176);
	if (!away)
		gVoyageResume = PlacePartyNextToTown(gCurrentCity);
	Imprisoned();
	gWrapWidth = 192;
	ShowCStrWindowFormatted(WINDOW_CENTERED, 80, CSTR_FORMER_COMRADES_TAKE_PITY,
	    FormatIndString(buf, CSTL_DIFFICULTY_ARTICLE, gDifficulty));
	WaitClickToContinue(96, 176);
}

/*
 * Builds the engine block from rec (weapon 0 rapier, 1 longsword,
 * 2 cutlass) and runs MeleeStep until the fight ends. Writes the surviving
 * men back. Returns FIGHT_WON, FIGHT_FLED or FIGHT_LOST.
 */
MeleeSetup(rec, weapon)
MeleeRecord *rec;
int weapon;
{
	MeleeBlock block;
	char text[32];
	Rect moraleRect;
	register int i;

	InitBattleStruct(&block, (long)SKILL_FENCING, (long)rec->skill);
	block.menP = rec->menP;
	block.menE = rec->menE;
	block.playerPoints = rec->menP * ((long)rec->moraleP * 31)
	    / ((long)rec->menP * rec->moraleP + (long)rec->menE * rec->moraleE) + 8;
	block.enemyPoints = 47 - block.playerPoints;
	block.playerWeapon = weapon;
	block.mode = rec->mode;
	if (rec->mode == MELEE_CREW) {
		block.enemyWeapon = ((int)Random() & 1) + WEAPON_LONGSWORD;	/* or the cutlass */
		MoveTo(96, 172);
		FormatIndString(text, CSTL_MELEE_LABELS, ML_MEN);
		DrawCString(text);
		MoveTo(192, 172);
		DrawCString(text);
	} else
		block.enemyWeapon = WEAPON_RAPIER;
	Setcolor(COLOR_WEAPON, gMeleeWeaponColors[block.enemyWeapon]);
	if (rec->mode != MELEE_INTRO) {
		MoveTo(96, 188);
		FormatIndString(text, CSTL_WEAPONS, block.enemyWeapon);
		DrawCString(text);
		MoveTo(192, 188);
		FormatIndString(text, CSTL_WEAPONS, weapon);
		DrawCString(text);
	}
	block.moveTableOfs = gFencingMoves - ENGINE_BASE;
	block.textXEnemy = 96;
	block.textXPlayer = 192;
	block.textY = 172;
	for (i = 0; i < 16; i++)
		gMoveHistory_gLandUnits[i] = 5;
	ResetSprites();
	moraleRect.left = 96;
	moraleRect.right = moraleRect.left + 160;
	moraleRect.top = 174;
	moraleRect.bottom = moraleRect.top + 7;
	gThePort->mode = MODE_OPAQUE;
	do {
		MeleeStep(&block);
		if (gEngineResult.code == ENGINE_CONTINUE && rec->mode != MELEE_INTRO) {
			FillRectColor(&moraleRect, gThePort->bkColor);
			MoveTo(96, 180);
			FormatIndString(text, CSTL_MORALE, block.enemyPoints / 8);
			DrawCString(text);
			MoveTo(192, 180);
			FormatIndString(text, CSTL_MORALE, block.playerPoints / 8);
			DrawCString(text);
		}
	} while (gEngineResult.code == ENGINE_CONTINUE);
	gThePort->mode = MODE_NORMAL;
	ShutdownSprites();
	ClearScreen();
	InitCursor();
	rec->menP = block.menP;
	rec->menE = block.menE;
	return 2 - gEngineResult.code;
}
