/*
 * melee.c - sword fights (module 22, 0x21254-0x21B3F).
 *
 * Duel() and the crew battle both end up in Melee(), which shows the fight
 * picture and the panel and lets MeleeSetup() build the engine block for the
 * assembly engine MeleeStep() (meleeeng.s).
 */
#include <osbind.h>

#define MELEE_INTRO	(-1)
#define MELEE_CREW	0
#define MELEE_DUEL	1

#define NATION_UNKNOWN	5
#define NATION_NONE	255

#define RT_CSTL		0x43537423L	/* 'CSt#' */
#define CSTL_NATION_ADJ	9
#define CSTL_OPPONENT_KINDS 24
#define CSTL_MORALE	25
#define CSTL_DIFFICULTY_ARTICLE 17
#define CSTL_WEAPONS	32
#define CSTL_MELEE_LABELS 139

#define CSTR_WHICH_WEAPON	160
#define CSTR_DISGRACED		301
#define CSTR_MEN_FLEE_PANIC	302
#define CSTR_FORMER_COMRADES	316

#define ANIM_PRISON	15

#define ENGINE_CONTINUE	4	/* gEngineResult.code: redraw the morale labels */

typedef struct {
	int left, top, right, bottom;
} Rect;

typedef struct {
	char pad0[18];
	int fgColor;		/* +18 */
	int bkColor;		/* +20 */
	int mode;		/* +22 */
} GrafPort;

/* Duel / crew battle parameters */
typedef struct {
	int menP;		/* +0 player men */
	int moraleP;		/* +2 */
	int menE;		/* +4 enemy men */
	int moraleE;		/* +6 */
	unsigned char opponent;	/* +8 captain index or opponent kind */
	unsigned char nation;	/* +9 */
	unsigned char skill;	/* +10 */
	char mode;		/* +11 MELEE_INTRO / MELEE_CREW / MELEE_DUEL */
} MeleeRecord;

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

/* only the field used here; the full Party is defined with gParty */
struct Party {
	unsigned char x, y;
	int crew;		/* +2 */
};

typedef struct {
	unsigned char code;
} EngineResult;

extern struct Party gParty;
extern GrafPort *gThePort;
extern int gSceneWidth, gSceneHeight;
extern char gAnimsRunning;
extern int gMouseKeysEnabled;
extern char gPlayerName[];
extern char gFame;
extern int gWrapWidth;
extern EngineResult gEngineResult;
extern char gMoveHistory_gLandUnits[];	/* 16-byte move history */
extern char gFencingMoves[];
/* The engines' A5 base 0x37D1C lies inside town.c's static gMerchantPictureVariants, so it
 * has no symbol of its own: it is reached as gParty - 0x2F4 (gParty is at 0x38010). */
#define gEngineA5Base (((char *)&gParty)[-0x2F4])
extern int crc_code_words;
extern CRC16_Words();
extern char gWounds;
extern unsigned char gDifficulty;
extern char gVoyageResume;
extern int gCityNation, gCurrentCityIndex, gTownCount;
extern struct City {
	char pad0[3];
	unsigned char nation;	/* +3 */
	char pad4[8];
	char name[1];		/* +12 */
} *gCurrentCity;

extern char *FormatIndString();
extern char **FormatCString();
extern char *strchr();
extern char *strcat(), *strcpy();

/* palette colour 10 for the opponent's weapon: rapier, longsword, cutlass */
static int gMeleeWeaponColors[3] = { 0x373, 0x537, 0x773 };

/*
 * One-to-one sword fight against opponent (a captain or a kind of opponent)
 * of nation, with the given skill. Returns Melee(): 1 won, 0 fled, -1 lost.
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
 * fight), panel, MeleeSetup(), then the outcome. Returns 1 won, 0 fled,
 * -1 lost.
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
	/* tamper check over the protection code */
	if (CRC16_Args(CRC16_Words, crc_code_words, 472, 1961) != 0x3FB5)
		Pterm(2);
	SetSceneMode(1);
	InitCursor();
	if (rec->mode != MELEE_INTRO) {
		PreloadResource(RT_CSTL, CSTL_WEAPONS);
		weapon = ShowCStrMenu(96, 144, CSTR_WHICH_WEAPON);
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
		DrawWindowFrame(&panel, 2);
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
	h = FormatCString(FormatIndString(labelFmt, CSTL_MELEE_LABELS, 0),
	    gPlayerName, nationText, opponentName);
	HLock(h);
	ShowTextWindowHandle(160 - (TextWidthNoCodes(*h, 0, strlen(*h)) / 2 + 14), 1, h);
	DisposeHandle(h);
	if (rec->mode != MELEE_INTRO) {
		gThePort->fgColor = 9;
		MoveTo(96, 164);
		DrawCString(rec->nation == NATION_NONE && !(rec->opponent & 0x80)
		    ? strchr(opponentName, ' ') + 1 : opponentName);
		MoveTo(192, 164);
		DrawCString(gPlayerName);
		MoveTo(36, 172);
		FormatIndString(nationText, CSTL_MELEE_LABELS, 1);
		DrawCString(nationText);
		MoveTo(36, 180);
		FormatIndString(nationText, CSTL_MELEE_LABELS, 2);
		DrawCString(nationText);
		MoveTo(36, 188);
		FormatIndString(nationText, CSTL_MELEE_LABELS, 5);
		DrawCString(nationText);
	}
	gMouseKeysEnabled = 0;
	result = MeleeSetup(rec, rec->mode == MELEE_INTRO ? 0 : weapon);
	while (WaitMouseUp())
		;
	ClearScreen();
	gMouseKeysEnabled = 1;
	if (rec->mode != MELEE_INTRO) {
		if (result != 1 && rec->mode != MELEE_CREW) {
			ShowCStrWindow(16, 16, CSTR_DISGRACED);
			WaitClickToContinue(96, 176);
			gFame = -1;
		} else if (result == -1) {
			CapturedByEnemy();
			result = 0;
		} else if (rec->mode == MELEE_CREW)
			gParty.crew -= menBefore - rec->menP;
	}
	SetSceneMode(3);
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

	away = (gCurrentCity->nation & 0xFF) != gCityNation
	    || gCurrentCityIndex > gTownCount;
	SetSceneMode(3);
	gWounds++;
	DrawPicture(16, 64, ANIM_PRISON);
	strcpy(buf, gCurrentCity->name);
	if (away)
		FormatIndString(buf, CSTL_MELEE_LABELS, 4);
	ShowCStrWindowFormatted(8, 8, CSTR_MEN_FLEE_PANIC, buf);
	WaitClickToContinue(96, 176);
	if (!away)
		gVoyageResume = PlacePartyNextToTown(gCurrentCity);
	Imprisoned();
	gWrapWidth = 192;
	ShowCStrWindowFormatted(-1, 80, CSTR_FORMER_COMRADES,
	    FormatIndString(buf, CSTL_DIFFICULTY_ARTICLE, gDifficulty));
	WaitClickToContinue(96, 176);
}

/*
 * Builds the engine block from rec (weapon 0 rapier, 1 longsword,
 * 2 cutlass) and runs MeleeStep until the fight ends. Writes the surviving
 * men back. Returns 1 won, 0 fled, -1 lost.
 */
MeleeSetup(rec, weapon)
MeleeRecord *rec;
int weapon;
{
	MeleeBlock block;
	char text[32];
	Rect moraleRect;
	register int i;

	InitBattleStruct(&block, 1L, (long)rec->skill);
	block.menP = rec->menP;
	block.menE = rec->menE;
	block.playerPoints = rec->menP * ((long)rec->moraleP * 31)
	    / ((long)rec->menP * rec->moraleP + (long)rec->menE * rec->moraleE) + 8;
	block.enemyPoints = 47 - block.playerPoints;
	block.playerWeapon = weapon;
	block.mode = rec->mode;
	if (rec->mode == MELEE_CREW) {
		block.enemyWeapon = ((int)Random() & 1) + 1;
		MoveTo(96, 172);
		FormatIndString(text, CSTL_MELEE_LABELS, 3);
		DrawCString(text);
		MoveTo(192, 172);
		DrawCString(text);
	} else
		block.enemyWeapon = 0;
	Setcolor(10, gMeleeWeaponColors[block.enemyWeapon]);
	if (rec->mode != MELEE_INTRO) {
		MoveTo(96, 188);
		FormatIndString(text, CSTL_WEAPONS, block.enemyWeapon);
		DrawCString(text);
		MoveTo(192, 188);
		FormatIndString(text, CSTL_WEAPONS, weapon);
		DrawCString(text);
	}
	block.moveTableOfs = gFencingMoves - &gEngineA5Base;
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
	gThePort->mode = 1;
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
	gThePort->mode = 0;
	ShutdownSprites();
	ClearScreen();
	InitCursor();
	rec->menP = block.menP;
	rec->menE = block.menE;
	return 2 - gEngineResult.code;
}
