/*
 * seaeng.c - the sea-battle engine (C_CODE 1): the C version of seaeng.s,
 * module 36 (0x298BE-0x2ADBC).
 *
 * SeaBattleStep runs the frames of a sea battle on the block SeaBattle
 * (seabtl.c) hands it, until a frame sets an event; then it writes the
 * event and the flagship back and returns. InitBattleShips sets the block
 * up on frame 0; SeaBattleRecenterOrEscape, SeaBattleDrawStatusNumbers and
 * SeaBattlePlayPendingSound are its other helpers. The rules are in
 * extracted/analysis/sea_battle.md and game_rules.md 3.2-3.5.
 *
 * How it differs from the assembly in form:
 * - The assembly holds the block in A3, the engine base gEngineA5Base
 *   (0x37D1C, ENGINE_BASE) in A5 and evaluates its expressions on a soft
 *   stack (A4) in its frame; the helpers are bsr routines that inherit those
 *   registers. Here the helpers are C functions that take the block, the
 *   expressions are plain C, and the soft stack is gone. The globals are
 *   still reached as ENGINE_BASE + the block's offset fields (mainOfs,
 *   spriteFrameOfs, moveHistoryOfs, resultOfs, partyOfs, cityOfs,
 *   enemyShipOfs, panelOfs, tileMapOfs), as the assembly does, because
 *   InitBattleStruct and SeaBattle set them at run time.
 * - SeaBattleStepExit (0x2ADB0) restored SP from the frame and returned from
 *   SeaBattleStep at any depth. Its only user from below is
 *   SeaBattleRecenterOrEscape's escape (event 6 in a fort battle): here that
 *   function returns 1 and SeaBattleStep goes to the write-back and returns.
 *   No other module calls SeaBattleStepExit, so it has no C counterpart.
 * - The assembly's register-argument calls become their stack-argument
 *   entries: SinMul -> SinMulThunk, CosMulReg -> CosMul, DrawNumPadReg ->
 *   DrawNumberPadded, WaitTicksReg -> WaitTicks, RandomMod(n) (n > 0 here)
 *   -> RANDOM(n), SDiv -> SDIV below.
 * - One quirk of the soft stack is kept on purpose: on odd frames the turn
 *   input is never popped, so the sail test reads the negated turn instead
 *   of the negated vertical input (see the steering in SeaBattleStep).
 * Nothing stays in assembly; there is no bridge (the remaining assembly does
 * not call this module).
 *
 * Every field is a 16-bit int, so the arithmetic wraps as the assembly's
 * word arithmetic does. Where the assembly shifts logically (lsr) the C
 * shifts an unsigned value; where it compares signed after such a shift the
 * C casts back to int. MWC 3.0.5 drops some casts: (unsigned)(a - 44) >> 3
 * and (unsigned)(x + rnd) >> 6 come out as asr, (unsigned char) and (char)
 * of a char element are ignored. So the logical shifts of sums go through
 * the unsigned variable w, the engine base is an unsigned char pointer (the
 * assembly's move.b + and #255), and a signed byte is read through a
 * (char *) cast of that pointer (move.b + ext).
 */
#define CCODE_FILE	1		/* see ccheck.c: the check build renames this file's functions */
#include "pirates.h"
#if C_CODE

/* the sea battle engine's block (160 bytes); the same layout as seabtl.c's */
typedef struct {
	int unused00;
	int playerX, playerY;		/* +2 */
	int playerHeading;		/* +6: 0..255, 0 north */
	int playerGuns;			/* +8 */
	int playerCrew;			/* +10 */
	int playerType;			/* +12 */
	int playerQuality;		/* +14 */
	int windDir;			/* +16 */
	int playerDamage;		/* +18 */
	int playerSails;		/* +20: +1 full sails, -1 battle sails */
	int sailChange;			/* +22: 0, or 1..63 while the sails change */
	int playerTurnRate;		/* +24 */
	int windStrength;		/* +26: 0..2 */
	int unused1C;
	int scratch;			/* +30 */
	int dx, dy;			/* +32 */
	int bearing;			/* +36 */
	int speed;			/* +38 */
	int frames;			/* +40 */
	int playerShotTimer;		/* +42 */
	int playerShotX, playerShotY;	/* +44 */
	int viewX, viewY;		/* +48 */
	int playerShotDir;		/* +52 */
	int playerShotRange;		/* +54 */
	int range;			/* +56 */
	int event;			/* +58 */
	int playerReload;		/* +60 */
	int idleFrames;			/* +62 */
	int crewElsewhere;		/* +64: not on the flagship */
	int gunsElsewhere;		/* +66 */
	int fort;			/* +68: 0 at sea, 1 against a fort */
	int cityOfs;			/* +70: gCurrentCity - ENGINE_BASE */
	int aiStance;			/* +72 */
	int tileMapOfs;			/* +74: gScreenTiles - ENGINE_BASE */
	char unused4C[8];
	int playerShotHit;		/* +84 */
	int enemyShotHit;		/* +86 */
	int queuedSound;		/* +88: SND_..., SND_NONE */
	int enemyShotScreenY;		/* +90 */
	int unused5C;
	int enemyTurnRate;		/* +94 */
	int enemyX, enemyY;		/* +96 */
	int enemyHeading;		/* +100 */
	int enemyTargetHeading;		/* +102 */
	int enemyShotTimer;		/* +104 */
	int enemyShotX, enemyShotY;	/* +106 */
	int enemyShotDir;		/* +110 */
	int enemyShotRange;		/* +112 */
	int enemyDamage;		/* +114 */
	int enemyGuns;			/* +116 */
	int enemyCrew;			/* +118 */
	int enemyType;			/* +120 */
	int enemyReload;		/* +122 */
	int enemyQuality;		/* +124 */
	int enemySails;			/* +126: 1 full, 0 battle */
	int mainOfs;			/* +128: &gMainTables - ENGINE_BASE */
	int unused82;
	int spriteFrameOfs;		/* +132: gSpriteFrame - ENGINE_BASE */
	int moveHistoryOfs;		/* +134: gMoveHistory_gLandUnits - ENGINE_BASE */
	int unused88;
	int resultOfs;			/* +138: &gEngineResult - ENGINE_BASE */
	char unused8C[4];
	int citiesOfs;			/* +144 */
	int skill;			/* +146: the battle's difficulty, 0..4 */
	int partyOfs;			/* +148: &gParty - 1 - ENGINE_BASE */
	int hiddenSitesOfs;		/* +150 */
	int enemyShipOfs;		/* +152: gEncounterShip - ENGINE_BASE */
	int unused9A;
	int panelOfs;			/* +156: &gSeaPanelLayout - ENGINE_BASE */
	int unused9E;
} SeaBattleBlock;

/* the events (block->event, the exit code in gEngineResult); see seabtl.c */
#define SEA_FIRED		1
#define SEA_GUNS_LOADED		2
#define SEA_WIND		4
#define SEA_CONTACT		5
#define SEA_OUT_OF_RANGE	6
#define SEA_NUMBERS		7
#define SEA_SUNSET		8	/* also: aground in a fort battle */
#define SEA_STRIKES		9
#define SEA_SAILS_CHANGING	10
#define SEA_SAILS_SET		11
#define SEA_ENEMY_SAILS		12

/* 'MSpr' ids of the shots (sprite slots 4..7) */
#define MSPR_CANNON		17	/* the ball */
#define MSPR_CANNON_SHADOW	22	/* its shadow; 22..25 also the splash */
#define MSPR_SPLASH0		22

/* the party's bytes as the block's partyOfs reaches them (partyOfs = gParty - 1) */
#define P_X		1
#define P_Y		2
#define P_CREW		3	/* a word */
#define P_CANNON	5
#define P_SHIP_COUNT	15
#define P_MORALE	17
#define P_SHIPS		20

/* a town (City) through cityOfs, a ship record through enemyShipOfs */
#define C_X		1
#define C_Y		2
#define C_ATTITUDE	9

/* gSeaPanelLayout through panelOfs: byte offsets of its words */
#define PNL_PLAYER_GUNS_X	0
#define PNL_PLAYER_CREW_X	2
#define PNL_ENEMY_GUNS_X	4
#define PNL_ENEMY_CREW_X	6
#define PNL_PLAYER_SPEED_X	8
#define PNL_ENEMY_SPEED_X	10
#define PNL_NUMBERS_Y		12
#define PNL_SPEED_Y		14

#define SHOT_FAR	19999	/* 0x4E1F: a new ball's closest approach */
#define RECENTER	16000	/* 0x3E80: where the player is put back */

/* a word at ENGINE_BASE + offset */
#define BASEW(base, ofs)	(*(int *)((base) + (ofs)))

/* SDiv (asmutil.s): dividend / divisor in signed words, 0 for a divisor of 0 */
#define SDIV(dividend, divisor)	((divisor) ? (dividend) / (divisor) : 0)

extern char gSamplePlaying;	/* mididigi: the first byte is 0xFF while a sample plays */

/*
 * 0x298BE: one leg of a sea battle. Runs frames (at least 4 VBLs each, the
 * steering, both ships, the broadsides, the wind, the enemy AI, the sprites
 * and the queued sound) until a frame sets block->event. Then it writes the
 * event to gEngineResult, the flagship's crew, cannon and ships[0] (type and
 * damage) to gParty, and to gMoveHistory_gLandUnits[0] the ship that would
 * be left behind when fleeing (-1 for none), and returns. Frame 0 sets up
 * both ships (InitBattleShips).
 */
SeaBattleStep(b)
register SeaBattleBlock *b;
{
	register int t;		/* the expression of the moment */
	register int u;
	register int i;
	register unsigned w;	/* for the logical shifts */
	register unsigned char *base;	/* ENGINE_BASE, the assembly's A5 */
	int turn;		/* the steering input's horizontal word */
	long input;
	unsigned long deadline;

	base = (unsigned char *)ENGINE_BASE;
	for (;;) {
		b->event = 0;
		b->queuedSound = SND_NONE;
		if (!b->frames) {
			InitBattleShips(b);
			SeaBattleDrawStatusNumbers(b);
		}
		if (b->frames == 2)
			WaitTicks(5L);
		b->frames++;
		if (++b->idleFrames > 1500)	/* a long chase without a hit */
			b->event = SEA_SUNSET;
		for (i = 4; i <= 7; i++)	/* the shots and their shadows */
			base[b->spriteFrameOfs + i] = i <= 5 ? MSPR_CANNON : MSPR_CANNON_SHADOW;
		deadline = gVblCount + 4;

		/*
		 * Steering: the high word turns, the low word asks for sails (up -1
		 * full, down +1 battle). The assembly pushes both words on its soft
		 * stack and pops the turn only on even frames; on odd frames the
		 * negated turn takes the place of the negated sail word, and the
		 * test below then never fires (it needs a zero turn).
		 */
		input = GetSteeringInput(STEER_MODE_HEADING, b->playerHeading);
		turn = (int)(input >> 16);
		if (!(b->frames & 1)) {
			b->playerHeading = b->playerHeading + b->playerTurnRate * turn & 255;
			b->scratch = -(int)input;
		} else
			b->scratch = -turn;
		if (b->scratch && !turn && b->scratch != b->playerSails && !b->sailChange) {
			b->event = SEA_SAILS_CHANGING;
			b->sailChange = 1;
		}
		if (b->sailChange > 0) {
			if (++b->sailChange > 63) {
				b->playerSails = -b->playerSails;
				b->sailChange = 0;
				b->event = SEA_SAILS_SET;
			}
		} else if (b->playerReload > 0 && !--b->playerReload) {
			if (!b->playerShotTimer)
				b->event = SEA_GUNS_LOADED;
			else
				b->playerReload = 1;	/* wait for the ball in flight */
		}

		/* the player's speed: Main.speed[type][point of sail], signed */
		t = ((char *)base)[b->mainOfs + ((unsigned)(b->playerHeading + 8 - b->windDir) >> 4 & 15)
		    + (b->playerType << 4)];
		t = (t << 2) - (b->playerDamage >> 2);
		if (b->playerSails > 0)
			t += t >> 1;
		t = SDIV(t << 3, 8 - (3 - b->playerTurnRate) * b->windStrength);
		if (t > 80)
			t = 80;
		if (t < -24)
			t = -24;
		b->speed = t;
		MoveTo(BASEW(base, b->panelOfs + PNL_PLAYER_SPEED_X), BASEW(base, b->panelOfs + PNL_SPEED_Y));
		DrawNumberPadded(b->speed >> 2, 2);
		b->scratch = b->playerHeading;
		if (b->speed < 0) {		/* drift down-wind */
			b->speed = -b->speed;
			b->scratch = b->windDir;
		}
		b->playerX = SinMulThunk(b->scratch, b->speed) + b->playerX;
		b->playerY -= CosMul(b->scratch, b->speed);

		/* the player's sprite; leaving the view re-centres it (or ends a fort battle) */
		b->dx = t = b->playerX - b->viewX >> 5;
		if ((t > 312 || t < 32) && SeaBattleRecenterOrEscape(b))
			goto writeBack;
		gSpriteX[1] = t;
		b->dy = t = b->playerY - b->viewY >> 6;
		if ((t > 178 || t < 52) && SeaBattleRecenterOrEscape(b))
			goto writeBack;
		gSpriteY[1] = t;
		t = (unsigned)(b->playerHeading + 8) >> 4 & 15;
		if (b->playerType > 2)
			t += 48;		/* GALLnn instead of BARQnn */
		base[b->spriteFrameOfs + 1] = t;
		/*
		 * In a fort battle a tile without bit 3 under the ship is land. (MWC
		 * drops a cast of an expression to unsigned in some forms, so the
		 * logical shifts go through the unsigned w.)
		 */
		if (b->fort > 0) {
			w = b->dy - 44;
			t = (w >> 3) * 40;
			w = b->dx - 16;
			t += w >> 3;
			t += b->tileMapOfs;
			if (!(base[t] & 8)) {
				b->event = SEA_SUNSET;		/* aground */
				if (b->range < 2000)
					b->event = SEA_CONTACT;	/* a landing */
			}
		}

		/* the player's broadside */
		if (!b->playerShotTimer) {
			gSpriteX[4] = gSpriteX[6] = gSpriteX[2] = 0;
			b->playerShotHit = 0;
			/* IsFireButton's flags are those of its move.b of gFirePressed */
			if ((char)IsFireButton() > 0 && !b->playerReload && b->playerGuns > 0) {
				b->playerShotTimer = -48;
				t = (char)(b->playerHeading - b->bearing);	/* the beam facing the enemy */
				b->playerShotDir = (b->playerHeading + 8 & 240) + (t > 0 ? 64 : t < 0 ? -64 : 0);
				b->playerShotX = b->playerX;
				b->playerShotY = b->playerY;
				b->playerShotRange = SHOT_FAR;
				t = 144 - (b->playerQuality << 3);
				b->playerReload = t < 0 ? -t : t;
				b->queuedSound = SND_CANNON;
				b->event = SEA_FIRED;
			}
		} else {
			/* the ball flies | |timer + 24| - 24 | above its shadow, at most range / 128 */
			t = b->playerShotTimer + 24;
			if (t < 0)
				t = -t;
			t -= 24;
			if (t < 0)
				t = -t;
			b->scratch = t;
			if ((int)((unsigned)b->playerShotRange >> 7) < t)
				b->scratch = (unsigned)b->playerShotRange >> 7;
			t = b->playerShotX - b->viewX >> 5;
			if (!b->playerShotHit)
				gSpriteX[4] = gSpriteX[6] = t;
			else {			/* the explosion sits on the enemy */
				gSpriteX[2] = gSpriteX[3];
				gSpriteY[2] = gSpriteY[3];
				gSpriteX[4] = 0;
				gSpriteX[6] = 0;
			}
			t = b->playerShotY - b->viewY >> 6;
			if (t > 201)
				t = 0;
			if (t < 50)
				t = 0;
			gSpriteY[6] = t;
			gSpriteY[4] = t - b->scratch;
			if (b->playerShotTimer > 0) {
				/* resolved: 15 frames of splash (slot 4) or explosion (slot 2) */
				b->playerShotTimer = t = b->playerShotTimer + 1 & 15;
				if (t) {
					t = (unsigned)t >> 2;
					if (!b->playerShotHit) {
						t += MSPR_SPLASH0;
						u = 4;
						gSpriteX[6] = 0;
					} else {
						t += MSPR_EXPLODE0;
						u = 2;
					}
					base[b->spriteFrameOfs + u] = t;
				}
			} else {
				/* in flight: 128 units a frame; resolves when it starts to recede */
				b->playerShotTimer++;
				b->playerShotX = SinMulThunk(b->playerShotDir, 128) + b->playerShotX;
				b->playerShotY -= CosMul(b->playerShotDir, 128);
				t = b->playerShotX - b->enemyX;
				if (t < 0)
					t = -t;
				b->scratch = t;
				u = b->playerShotY - b->enemyY;
				if (u < 0)
					u = -u;
				b->scratch = t = t >= u ? t + ((unsigned)u >> 1) : u + ((unsigned)t >> 1);
				if (b->playerShotRange < t) {
					b->playerShotTimer = 1;
					if (b->playerShotRange < 500 - 75 * b->skill) {
						if (!b->fort) {
							t = SDIV(b->playerGuns << 2, b->enemyType + 2);
							if (!b->enemySails)
								t = (unsigned)t >> 1;
							b->enemyDamage = t + b->enemyDamage;
						}
						b->idleFrames = 0;
						b->enemyTargetHeading = b->windDir;
						w = SDIV(b->enemyCrew * b->playerGuns, b->enemyType + 3) << 2;
						w += RANDOM(64);
						b->enemyCrew -= w >> 6;
						w = SDIV(b->playerGuns * (b->enemyGuns << 2), b->enemyType + 3);
						w += RANDOM(64);
						b->enemyGuns -= w >> 6;
						SeaBattleDrawStatusNumbers(b);
						b->queuedSound = SND_SHIP_HIT;
						b->playerShotHit = 1;
					} else
						b->queuedSound = SND_SHOT_MISS;
					b->playerShotRange = 0;
				} else
					b->playerShotRange = b->scratch;
			}
		}

		/* the enemy's reload counts towards 0 from either side */
		t = b->enemyReload;
		b->enemyReload = t - (t > 0 ? 1 : t < 0 ? -1 : 0);

		/* range and bearing from the enemy to the player's lead point */
		b->speed = ((unsigned)b->range >> 7) * b->speed;
		b->dx = SinMulThunk(b->playerHeading, b->speed) + b->playerX - b->enemyX;
		b->dy = b->playerY - CosMul(b->playerHeading, b->speed) - b->enemyY;
		b->bearing = Atan2(b->dx, -b->dy) >> 1;
		t = b->dx;
		if (t < 0)
			t = -t;
		b->scratch = t;
		u = b->dy;
		if (u < 0)
			u = -u;
		b->range = t >= u ? t + ((unsigned)u >> 1) : u + ((unsigned)t >> 1);
		if (b->range < 500 + (b->fort << 9))
			b->event = SEA_CONTACT;

		/* every 1024 frames the wind may veer one point */
		if (!(b->frames & 1023)) {
			b->scratch = ((int)RANDOM(3) - 1 << 4) + b->windDir & 255;
			if (b->windDir != b->scratch) {
				b->windDir = b->scratch;
				t = ((int)RANDOM(4) - 1 >> 1) + b->windStrength;
				if (t > 2)
					t = 2;
				if (t < 0)
					t = 0;
				b->windStrength = t;
				b->event = SEA_WIND;
			}
		}
		if (b->range > 8000)
			b->event = SEA_OUT_OF_RANGE;

		if (!b->fort) {
			if (!(b->frames & 63)) {
				/*
				 * The AI's stance: Main.aiManoeuvre[range row][damage][guns][crew].
				 * The row is unsigned; below 512 units, every second time it
				 * wraps to row 3 (quirk 3.1 of original_game_bugs.md).
				 */
				w = b->range - ((b->frames & 127) << 3);
				w += w >> 2;
				t = 27 * (w >> 12);
				if (b->enemyDamage < (int)((unsigned)b->playerDamage >> 1) + 1)
					t += 9;
				if (b->enemyDamage < b->playerDamage << 1)
					t += 9;
				if (b->enemyGuns > (int)((unsigned)b->playerGuns >> 1) + 1)
					t += 3;
				if (b->enemyGuns > b->playerGuns << 1)
					t += 3;
				w = b->enemyCrew * b->enemyQuality;
				b->scratch = w >> 3;
				if (b->scratch > (int)((unsigned)b->playerCrew >> 1) + 1)
					t += 1;
				if (b->scratch > b->playerCrew << 1)
					t += 1;
				if (!t && b->range < 1024)
					b->event = SEA_STRIKES;
				b->aiStance = base[b->mainOfs + t + 128];
				if (!b->event) {
					u = b->aiStance & 1 ^ 1;
					if (b->enemySails != u)
						b->event = SEA_ENEMY_SAILS;
					b->enemySails = u;
				}
				t = (b->aiStance << 6) + b->bearing;
				if (b->aiStance != 1) {
					/* close in (0) or run (2), at most 80 off the wind */
					u = (char)(t - b->windDir) + 80;
					if (u > 160)
						u = 160;
					if (u < 0)
						u = 0;
					t = b->windDir + (u - 80);
				} else {
					/* broadside: the nearer beam, not into the wind */
					u = (char)(t - b->enemyHeading);
					if (u < 0)
						u = -u;
					if (u > 64)
						t += 128;
					u = (char)(t - b->windDir);
					if (u < 0)
						u = -u;
					if (u > 95)
						t += 128;
				}
				b->enemyTargetHeading = t & 240;
			}
			if (!(b->frames & 1)) {		/* turn towards the target (no & 255) */
				t = (char)(b->enemyTargetHeading - b->enemyHeading);
				if (t > 0)
					b->enemyHeading += b->enemyTurnRate;
				else if (t < 0)
					b->enemyHeading -= b->enemyTurnRate;
			}
			t = ((char *)base)[b->mainOfs + ((unsigned)(b->enemyHeading + 8 - b->windDir) >> 4 & 15)
			    + (b->enemyType << 4)];
			if (!b->skill)
				t--;
			t = (t << 2) - (b->enemyDamage >> 2);
			if (b->enemySails > 0)
				t += t >> 1;
			t = SDIV(t << 3, 8 - (3 - b->enemyTurnRate) * b->windStrength);
			if (t > 80)
				t = 80;
			if (t < -24)
				t = -24;
			b->speed = t;
			MoveTo(BASEW(base, b->panelOfs + PNL_ENEMY_SPEED_X), BASEW(base, b->panelOfs + PNL_SPEED_Y));
			DrawNumberPadded(b->speed >> 2, 2);
			b->scratch = b->enemyHeading;
			if (b->speed < 0) {
				b->speed = -b->speed;
				b->scratch = b->windDir;
			}
			b->enemyX = SinMulThunk(b->scratch, b->speed) + b->enemyX;
			b->enemyY -= CosMul(b->scratch, b->speed);
			t = (unsigned)(b->enemyHeading + 8) >> 4 & 15;
			if (b->enemyType > 2)
				t += 48;
			base[b->spriteFrameOfs + 3] = t;
		}

		/* the enemy's sprite (a fort stays put) */
		t = b->enemyX - b->viewX >> 5;
		if ((t > 312 || t < 32) && SeaBattleRecenterOrEscape(b))
			goto writeBack;
		gSpriteX[3] = t;
		t = b->enemyY - b->viewY >> 6;
		if ((t > 172 || t < 48) && SeaBattleRecenterOrEscape(b))
			goto writeBack;
		gSpriteY[3] = t;

		/* the enemy's broadside */
		if (!b->enemyShotTimer) {
			if (b->enemyGuns > 0) {
				gSpriteX[5] = gSpriteX[7] = gSpriteX[0] = 0;
				b->enemyShotHit = 0;
				if (b->fort > 0)	/* a fort always has the player on its beam */
					b->enemyHeading = RANDOM(8) + (b->bearing + 60) & 255;
				t = (char)(b->bearing - b->enemyHeading);
				u = t < 0 ? -t : t;
				u -= 64;
				if (u < 0)
					u = -u;
				if (u < 6 && !b->enemyReload) {
					b->enemyShotTimer = -48;
					b->enemyShotDir = (t > 0 ? 64 : t < 0 ? -64 : 0) + b->enemyHeading;
					b->enemyShotX = b->enemyX;
					b->enemyShotY = b->enemyY;
					b->enemyShotRange = SHOT_FAR;
					b->enemyReload = 144 - (b->enemyQuality << 3);
					b->queuedSound = SND_CANNON_ENEMY;
				}
			}
		} else {
			t = b->enemyShotTimer + 24;
			if (t < 0)
				t = -t;
			t -= 24;
			if (t < 0)
				t = -t;
			b->scratch = t;
			if ((int)((unsigned)b->enemyShotRange >> 7) < t)
				b->scratch = (unsigned)b->enemyShotRange >> 7;
			t = b->enemyShotX - b->viewX >> 5;
			if (!b->enemyShotHit)
				gSpriteX[7] = gSpriteX[5] = t;
			else {			/* the explosion sits on the player */
				gSpriteX[0] = gSpriteX[1];
				gSpriteY[0] = gSpriteY[1];
				gSpriteX[7] = 0;
				gSpriteX[5] = 0;
			}
			t = b->enemyShotY - b->viewY >> 6;
			if (t > 201)
				t = 0;
			if (t < 50)
				t = 0;
			b->enemyShotScreenY = t;
			gSpriteY[7] = t;
			gSpriteY[5] = t - b->scratch;
			if (b->enemyShotTimer > 0) {
				b->enemyShotTimer = t = b->enemyShotTimer + 1 & 15;
				if (t) {
					t = (unsigned)t >> 2;
					if (!b->enemyShotHit) {
						t += MSPR_SPLASH0;
						u = 5;
						gSpriteX[7] = 0;
					} else {
						t += MSPR_EXPLODE0;
						u = 0;
					}
					base[b->spriteFrameOfs + u] = t;
				}
			} else {
				b->enemyShotTimer++;
				b->enemyShotX = SinMulThunk(b->enemyShotDir, 128) + b->enemyShotX;
				b->enemyShotY -= CosMul(b->enemyShotDir, 128);
				t = b->enemyShotX - b->playerX;
				if (t < 0)
					t = -t;
				b->scratch = t;
				u = b->enemyShotY - b->playerY;
				if (u < 0)
					u = -u;
				b->scratch = t = t >= u ? t + ((unsigned)u >> 1) : u + ((unsigned)t >> 1);
				if (b->enemyShotRange < t) {
					b->enemyShotTimer = 1;
					if (b->enemyShotRange < (b->skill << 6) + 64) {
						b->idleFrames = 0;
						t = SDIV(b->enemyGuns << 2, b->playerType + 2);
						if (b->playerSails < 0)
							t = (unsigned)t >> 1;
						b->playerDamage = t + b->playerDamage;
						w = SDIV(b->playerCrew * b->enemyGuns, b->playerType + 3) << 2;
						w += RANDOM(64);
						t = b->playerCrew - (w >> 6);
						if (t > 999)
							t = 999;
						if (t < 1)
							t = 1;
						b->playerCrew = t;
						w = SDIV(b->enemyGuns * (b->playerGuns << 2), b->playerType + 3);
						w += RANDOM(64);
						b->playerGuns -= w >> 6;
						SeaBattleDrawStatusNumbers(b);
						b->queuedSound = SND_SHIP_HIT;
						b->enemyShotHit = 1;
					} else
						b->queuedSound = SND_SHOT_MISS;
					b->enemyShotRange = 0;
				} else
					b->enemyShotRange = b->scratch;
			}
		}

		/* draw, sound, and wait for the frame's 4 VBLs (not while a sample plays) */
		gSpriteAttr[1] = 0x70;
		gSpriteAttr[3] = 0x80;
		AnimateSprites();
		SeaBattlePlayPendingSound(b);
		if (b->frames == 4) {		/* battle sails, and the wind line */
			b->event = SEA_WIND;
			b->playerSails = -1;
		}
		if (!gSamplePlaying)
			while (deadline > gVblCount)
				;
		if (b->event)
			break;
	}
writeBack:
	base[b->resultOfs] = b->event;
	BASEW(base, b->partyOfs + P_CREW) = b->playerCrew + b->crewElsewhere;
	base[b->partyOfs + P_CANNON] = b->playerGuns + b->gunsElsewhere;
	base[b->partyOfs + P_SHIPS] = (b->playerDamage & 240) + b->playerType;
	/* the ship left behind if the player flees: the biggest other one */
	base[b->moveHistoryOfs] = b->dx = -1;
	if (!(b->fort + (b->aiStance & 2) + (b->enemyDamage & 240))) {
		t = base[b->partyOfs + P_SHIP_COUNT] - 1;
		for (i = 1; i <= t; i++) {
			b->scratch = base[b->partyOfs + i + P_SHIPS] & 7;
			if (b->dx < b->scratch) {
				b->dx = b->scratch;
				base[b->moveHistoryOfs] = i;
			}
		}
	}
}

/*
 * 0x2A91C: plays the sound queued in block->queuedSound, unless SND_NONE.
 */
SeaBattlePlayPendingSound(b)
SeaBattleBlock *b;
{
	if (b->queuedSound != SND_NONE)
		PlaySound(b->queuedSound);
}

/*
 * 0x2A932: a ship has left the view. In a fort battle after frame 16 that
 * ends the battle: event 6, and the result 1 tells SeaBattleStep to write
 * back and return (the assembly's jump to SeaBattleStepExit). Otherwise
 * every coordinate is moved so that the player is at (16000, 16000), the
 * view is centred on the midpoint of the ships (sprite (180, 122)), the
 * frame counter goes to the next n * 4 - 1, and the result is 0.
 */
SeaBattleRecenterOrEscape(b)
register SeaBattleBlock *b;
{
	register unsigned w;

	if (b->fort > 0 && b->frames > 16) {
		b->event = SEA_OUT_OF_RANGE;
		return 1;
	}
	b->scratch = RECENTER;
	b->enemyX = b->enemyX - b->playerX + b->scratch;
	b->playerShotX = b->playerShotX - b->playerX + b->scratch;
	b->enemyShotX = b->enemyShotX - b->playerX + b->scratch;
	b->playerX = b->scratch;
	w = b->playerX + b->enemyX;
	b->viewX = (w >> 1) - (180 << 5);
	b->enemyY = b->enemyY - b->playerY + b->scratch;
	b->playerShotY = b->playerShotY - b->playerY + b->scratch;
	b->enemyShotY = b->enemyShotY - b->playerY + b->scratch;
	b->playerY = b->scratch;
	w = b->playerY + b->enemyY;
	b->viewY = (w >> 1) - (122 << 6);
	b->frames |= 3;
	return 0;
}

/*
 * 0x2AA2E: draws the four numbers of the panel (the player's guns and
 * men, the enemy's guns and men) at the places gSeaPanelLayout gives, and
 * sets event 7 (SeaBattleStatusMessage then draws the damage).
 */
SeaBattleDrawStatusNumbers(b)
register SeaBattleBlock *b;
{
	register char *panel;

	panel = ENGINE_BASE + b->panelOfs;
	MoveTo(*(int *)(panel + PNL_PLAYER_GUNS_X), *(int *)(panel + PNL_NUMBERS_Y));
	DrawNumberPadded(b->playerGuns, 2);
	MoveTo(*(int *)(panel + PNL_PLAYER_CREW_X), *(int *)(panel + PNL_NUMBERS_Y));
	DrawNumberPadded(b->playerCrew, 3);
	MoveTo(*(int *)(panel + PNL_ENEMY_GUNS_X), *(int *)(panel + PNL_NUMBERS_Y));
	DrawNumberPadded(b->enemyGuns, 2);
	MoveTo(*(int *)(panel + PNL_ENEMY_CREW_X), *(int *)(panel + PNL_NUMBERS_Y));
	DrawNumberPadded(b->enemyCrew, 3);
	b->event = SEA_NUMBERS;
}

/*
 * 0x2AAB6: frame 0 of a battle. The flagship gets the crew less 8 for each
 * other ship (at most (type + 2) * 32) and the cannon (at most a quarter of
 * its men and (type + 2) * 4); the rest is crewElsewhere / gunsElsewhere.
 * The enemy's guns and men come from its ship record and the town's
 * attitude. The player is put at (16000, 16000), the enemy 2000..4999 units
 * (4000 for a fort) away in the direction of the town, both heading for
 * each other; the mouse is set to the player's heading.
 */
InitBattleShips(b)
register SeaBattleBlock *b;
{
	register unsigned char *base;
	register int t;

	base = (unsigned char *)ENGINE_BASE;
	b->playerHeading = 0;
	SetCursorFromHeading(0);
	t = base[b->partyOfs + P_SHIPS];
	b->playerType = t & 7;
	b->playerDamage = t & 248;
	b->playerCrew = BASEW(base, b->partyOfs + P_CREW) + 8
	    - (base[b->partyOfs + P_SHIP_COUNT] << 3);
	b->scratch = b->playerType + 2 << 5;
	if (b->playerCrew > b->scratch)
		b->playerCrew = b->scratch;
#if FIX_BUGS
	/*
	 * fix for bug 2.6 (original_game_bugs.md): with fewer than 8 men for
	 * each other ship the flagship got no or a negative crew, and with it
	 * no limit on its guns. Keep at least one man on it (none only when the
	 * party has no crew at all).
	 */
	if (b->playerCrew < 1)
		b->playerCrew = BASEW(base, b->partyOfs + P_CREW) > 0;
#endif
	b->crewElsewhere = BASEW(base, b->partyOfs + P_CREW) - b->playerCrew;
	b->playerGuns = base[b->partyOfs + P_CANNON];
	b->scratch = (unsigned)b->playerCrew >> 2;
	if (b->playerGuns > b->scratch)
		b->playerGuns = b->scratch;
	b->scratch = b->playerType + 2 << 2;
	if (b->playerGuns > b->scratch)
		b->playerGuns = b->scratch;
	b->gunsElsewhere = base[b->partyOfs + P_CANNON] - b->playerGuns;
	t = (((char *)base)[b->partyOfs + P_MORALE] >> 1) + 4;	/* morale is signed */
	if (t > 16)
		t = 16;
	if (t < 0)
		t = 0;
	b->playerQuality = t;

	/* the enemy: the ship record, plus |attitude| & ~1 of the town */
	t = ((char *)base)[b->cityOfs + C_ATTITUDE];
	if (t < 0)
		t = -t;
	t &= 254;
	b->enemyGuns = base[b->enemyShipOfs + SR_GUNS] + t;
	b->enemyCrew = base[b->enemyShipOfs + SR_CREW] + t << 2;
	b->enemyType = base[b->enemyShipOfs + SR_TYPE];
	b->enemyQuality = base[b->enemyShipOfs + SR_QUALITY];
	b->playerTurnRate = 3 - ((unsigned)(b->playerType + 2) >> 2);
	b->enemyTurnRate = 3 - ((unsigned)(b->enemyType + 2) >> 2);
	b->playerSails = -1;

	/* the bearing from the party's map position to the town's */
	b->playerX = base[b->partyOfs + P_X] << 8;
	b->playerY = base[b->partyOfs + P_Y] << 7;
	b->enemyX = base[b->cityOfs + C_X] << 8;
	b->enemyY = base[b->cityOfs + C_Y] << 7;
	b->bearing = Atan2(b->enemyX - b->playerX, b->playerY - b->enemyY) >> 1;
	b->playerX = b->playerY = RECENTER;
	b->range = RANDOM(3000) + 2000;
	if (b->fort > 0) {
		b->range = 4000;
		base[b->spriteFrameOfs + 3] = MSPR_FORT;
	}
	b->enemyX = SinMulThunk(b->bearing, b->range) + b->playerX;
	b->enemyY = b->playerY - CosMul(b->bearing, b->range);
	b->playerHeading = b->bearing & 240;
	b->enemyTargetHeading = b->enemyHeading = b->playerHeading + 128;	/* head-on */
	b->viewX = b->playerX - (160 << 5);	/* the player's sprite at (160, 152) */
	b->viewY = b->playerY - (152 << 6);
	SetCursorFromHeading(b->playerHeading);
}

#endif /* C_CODE */
