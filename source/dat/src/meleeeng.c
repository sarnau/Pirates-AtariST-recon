/*
 * meleeeng.c - the sword-fight engine (C_CODE 1): the C version of meleeeng.s, module 38
 * (0x2BC96-0x2C7AE).
 *
 * MeleeStep(block) runs frames of a duel or a crew melee on the 0xA0-byte engine block that
 * MeleeSetup (melee.c) builds, until something happens, and leaves the event in gEngineResult
 * (land_and_melee.md A.1-A.6).  The two tables hold the pose corrections of the outer sprite
 * parts of each fighter.
 *
 * The assembly is written in the engine style (land_and_melee.md section 0): A3 = the block,
 * A5 = gEngineA5Base (0x37D1C = gParty - 0x2F4) with the globals reached as A5 + an offset field
 * of the block, the intermediate values on a soft expression stack in A4, and the exit through
 * MeleeStepExit, which reloads SP from the frame.  In C:
 * - the block is the struct MeleeBlock below (the field offsets of the assembly);
 * - every A5-relative access is ENGINE_BASE + the same offset field (stateBaseOfs and the state
 *   and pose offsets made from it, spriteFrameOfs, moveHistoryOfs, resultOfs), read from the
 *   block at the same moment, with the index sums in int (16 bits) as in the assembly (macros
 *   A5B / A5S);
 * - the soft stack becomes ordinary locals;
 * - MeleeStepExit is reached only from the end of the frame loop (StoreResult), never from a
 *   nested helper, so it is a plain return (no setjmp needed);
 * - the bsr helpers (MeleeInitPositions, ShiftToPlayer / ShiftToEnemy = Ghidra's
 *   MaybeMeleeShiftToPlayer / ...Enemy, MeleePlayPendingSound) are static functions of the block;
 * - calls into other modules use their stack-argument entries: RandomMod (asmutil.s, argument
 *   in D0) is done here on XbiosRandom (MeleeRandom), DrawNumPadReg is called as
 *   DrawNumberPadded, and the test of IsFireButton's flags (move.b of gFirePressed) is the
 *   (char) of its result.
 * Nothing stays in assembly.  No bridge is needed: MeleeStep's only caller is melee.c (C), and
 * no other module calls the helpers or reads the tables.
 */
#define CCODE_FILE	1		/* see ccheck.c: the check build renames this file's functions */
#include "pirates.h"
#if C_CODE

/* the 0xA0-byte engine block (land_and_melee.md A.1); every field is a word */
typedef struct {
	int unused00;		/* +0x00 */
	int playerX;		/* +0x02: x of the player (200 at the start) */
	int playerY;		/* +0x04: y of the player (182) */
	int playerWeapon;	/* +0x06: 0 rapier, 1 longsword, 2 cutlass */
	int menP;		/* +0x08: the player's men */
	int playerPoints;	/* +0x0A: the player's balance points (with enemyPoints 47) */
	int stateBaseOfs;	/* +0x0C: A5 offset of state 0 (moveTableOfs + 0x10) */
	int hitFlash;		/* +0x0E: bit 0 the player was hit, bit 1 the opponent */
	int playerPose;		/* +0x10: pose (state byte +9) */
	int playerState;	/* +0x12: state index */
	int playerPoseOfs;	/* +0x14: A5 offset of the pose's state record */
	int playerStateOfs;	/* +0x16: A5 offset of the state record (state * 24 + stateBaseOfs) */
	int inputBits;		/* +0x18: (joystick bits ^ 0x1F) + 0x60 */
	int command;		/* +0x1A: the command 1-9 (player, then the opponent) */
	int unused1C;		/* +0x1C */
	int scratch;		/* +0x1E: part offset, sound id */
	int attack;		/* +0x20: attack byte of the state just entered */
	int distance;		/* +0x22: playerFrontX - (oppFrontX + 24) */
	int farFlag;		/* +0x24: more than 48 apart, for the side being moved */
	int playerFrontX;	/* +0x26: x of the player's outer part */
	int frameCounter;	/* +0x28: 0 = not started */
	int joyY;		/* +0x2A: -1, 0, 1 */
	int joyX;		/* +0x2C */
	int mode;		/* +0x2E: MELEE_INTRO, MELEE_CREW, MELEE_DUEL */
	int unused30[2];	/* +0x30 */
	int event;		/* +0x34: 1 won, 2 left the field, 3 lost, 4 morale labels */
	int exhaustedSide;	/* +0x36: 1 the opponent, 3 the player is out of points or men */
	int guardP;		/* +0x38: the player's guard mask */
	int guardE;		/* +0x3A: the opponent's guard mask */
	int aiButtonMode;	/* +0x3C: 1 - rnd(4): > 0 always the button, 0 never, < 0 as recorded */
	int queuedSound;	/* +0x3E: SND_NONE or the sound of this side */
	int delayedSound1;	/* +0x40: the delay line (0 = empty) */
	int delayedSound2;	/* +0x42 */
	int unused44[6];	/* +0x44 */
	int textXEnemy;		/* +0x50: x of the men counts */
	int textXPlayer;	/* +0x52 */
	int textY;		/* +0x54: their y */
	int unused56[9];	/* +0x56 */
	int oppX;		/* +0x68: x of the opponent (141) */
	int oppPose;		/* +0x6A */
	int oppY;		/* +0x6C: y of the opponent (182) */
	int unused6E;		/* +0x6E */
	int menE;		/* +0x70: the enemy's men */
	int enemyPoints;	/* +0x72: the enemy's balance points */
	int oppState;		/* +0x74 */
	int oppStateOfs;	/* +0x76 */
	int oppPoseOfs;		/* +0x78 */
	int unused7A;		/* +0x7A */
	int oppFrontX;		/* +0x7C: x of the opponent's outer part */
	int enemyWeapon;	/* +0x7E */
	int mainOfs;		/* +0x80: not used here */
	int unused82;		/* +0x82 */
	int spriteFrameOfs;	/* +0x84: A5 offset of gSpriteFrame (0..2 opponent, 3..5 player) */
	int moveHistoryOfs;	/* +0x86: A5 offset of the 16-byte move history */
	int unused88;		/* +0x88 */
	int resultOfs;		/* +0x8A: A5 offset of gEngineResult */
	int unused8C[2];	/* +0x8C */
	int citiesOfs;		/* +0x90: not used here */
	int skill;		/* +0x92: 0-4, higher is harder */
	int partyOfs;		/* +0x94: not used here */
	int hiddenSitesOfs;	/* +0x96: not used here */
	int unused98[2];	/* +0x98 */
	int moveTableOfs;	/* +0x9C: A5 offset of gFencingMoves */
	int unused9E;		/* +0x9E */
} MeleeBlock;

/* the fields of a 24-byte state record of gFencingMoves (open_data.md 2) */
#define ST_PART_FRAME	0	/* [3] sprite frames of the 3 parts */
#define ST_PART_DX	3	/* [3] signed x offsets */
#define ST_PART_DY	6	/* [3] signed y offsets */
#define ST_POSE		9	/* the pose shown */
#define ST_NEXT		9	/* + command 1-9: the next state; bit 7: the button picks ST_ALT_NEXT */
#define ST_ALT_NEXT	0x13
#define ST_STEP		0x14	/* x step, bit 7 = backwards for the player */
#define ST_ATTACK	0x15	/* bits 0-2 less reach, bit 3 double damage, bits 2-3 the parry state */
#define ST_GUARD	0x16	/* guard mask */
#define ST_CODE		0x17	/* the move code recorded for the AI */
#define ST_SIZE		24
#define STATE_PARRIED	26	/* 26-29: recoil after a parried attack */
#define STATE_DISARMED	38	/* entered by an exhausted side that is hit */
#define STATE_DOWN	34	/* down: ends the fight */

/*
 * Byte k at ENGINE_BASE + index, unsigned and signed: the assembly's move.b k(a5,dn.w).  The
 * index + k is an int sum (the compiler folds k into it anyway), which differs from the 32-bit
 * address sum of the assembly only if it passed 0x7FFF (the offsets stay below 0x4000).  It is
 * written as a subscript: MWC 3.0.5 compiles pointer + int, with the int a plain variable or
 * field, as a long add (movea.l dn / adda.l field), which takes the high word along.
 */
#define A5B(ix, k)	((unsigned char *)base)[(ix) + (k)]
#define A5S(ix, k)	base[(ix) + (k)]

extern char gSamplePlaying;	/* mididigi: a digitised sample is playing (no frame delay) */

/*
 * The sprite part corrections, per pose {dx part A, dx part B, dy part A, dy part B}, signed:
 * part A is the first sprite of the fighter (slot 3 / slot 0), part B the third (5 / 2); the
 * middle part takes none.  Generated from meleeeng.s by the scratch script gentables.py.
 * Both tables are kept in this order: an out-of-range pose would read past the first into the
 * second, as in the assembly.  They are local to the module there too (no .globl), and constant,
 * so the check build can keep its own copy.
 */
static char gMeleePlayerSpriteOfs[35 * 4] = {
	 -5,  -2,  -4,  -3,	/* pose 0 */
	  0,  -2,  -5,  -3,	/* pose 1 */
	 -3,  -3,  -4,  -2,	/* pose 2 */
	 -2,   0,  -3,  -3,	/* pose 3 */
	 -2,   2,  -4,  -4,	/* pose 4 */
	-13,  -1,  -6,  -5,	/* pose 5 */
	 -3,   2,  -4,  -4,	/* pose 6 */
	 -5,  -2,  -3,  -3,	/* pose 7 */
	 -3,   1,   0,  -3,	/* pose 8 */
	 -7,  -3,  -8,  -2,	/* pose 9 */
	 -6,   0,  -1,  -3,	/* pose 10 */
	 -5,   0,  -2,  -3,	/* pose 11 */
	 -1,   2,  -5,  -5,	/* pose 12 */
	 -4,  -1,  -3,  -3,	/* pose 13 */
	  5,   1,  -3,  -3,	/* pose 14 */
	 -5,  -3,  -2,  -2,	/* pose 15 */
	  4,   0,  -3,  -3,	/* pose 16 */
	 -7,   0,  -2,  -3,	/* pose 17 */
	 -1,   2,  -5,  -5,	/* pose 18 */
	 -4,   0,  -2,  -3,	/* pose 19 */
	 -8,   2,  -7,  -5,	/* pose 20 */
	 -6,  -2,  -4,  -3,	/* pose 21 */
	 -8,  -6,  -3,  -2,	/* pose 22 */
	 -9,  -6,  -2,  -2,	/* pose 23 */
	 -9,  -6,  -2,  -2,	/* pose 24 */
	 -9,  -5,  -3,  -2,	/* pose 25 */
	  5,   2,  -7,  -5,	/* pose 26 */
	 -1,   2,  -4,  -5,	/* pose 27 */
	  3,  -1,  -7,  -5,	/* pose 28 */
	 -4,  -1,  -5,  -5,	/* pose 29 */
	 -5,  -1,  -4,  -5,	/* pose 30 */
	 -3,  -1,  -6,  -5,	/* pose 31 */
	 -6,   1,  -2,  -3,	/* pose 32 */
	  4,   1,  -2,  -3,	/* pose 33 */
	  0,  -3,   0,  -1 	/* pose 34 */
};
static char gMeleeOpponentSpriteOfs[35 * 4] = {
	  7,   6,  -4,  -3,	/* pose 0 */
	  5,   6,  -6,  -3,	/* pose 1 */
	 -2,   0,  -5,  -2,	/* pose 2 */
	  1,   0,  -4,  -3,	/* pose 3 */
	  7,  -1,  -9,  -4,	/* pose 4 */
	  4,   2,  -5,  -5,	/* pose 5 */
	  6,  -1,  -3,  -4,	/* pose 6 */
	 10,   6,  -3,  -3,	/* pose 7 */
	  8,   3,  -2,  -3,	/* pose 8 */
	  5,   0,  -8,  -2,	/* pose 9 */
	  7,   0,  -3,  -3,	/* pose 10 */
	  8,   0,  -2,  -3,	/* pose 11 */
	  3,   1,  -5,  -5,	/* pose 12 */
	  8,   5,  -3,  -3,	/* pose 13 */
	  4,   3,  -2,  -3,	/* pose 14 */
	  0,   0,  -2,  -2,	/* pose 15 */
	  1,   0,  -2,  -3,	/* pose 16 */
	  8,  -1,  -3,  -3,	/* pose 17 */
	  3,   1,  -5,  -5,	/* pose 18 */
	  7,  -1,  -9,  -3,	/* pose 19 */
	  2,   1,  -5,  -5,	/* pose 20 */
	  9,   6,  -4,  -3,	/* pose 21 */
	  3,   2,  -3,  -2,	/* pose 22 */
	  6,   2,  -2,  -2,	/* pose 23 */
	  5,   2,  -2,  -2,	/* pose 24 */
	  5,   1,  -3,  -2,	/* pose 25 */
	  0,   1,  -7,  -5,	/* pose 26 */
	  4,   1,  -5,  -5,	/* pose 27 */
	  1,   2,  -7,  -5,	/* pose 28 */
	  7,   2,  -5,  -5,	/* pose 29 */
	  4,   2,  -4,  -5,	/* pose 30 */
	  4,   2,  -5,  -5,	/* pose 31 */
	 10,   0,  -3,  -3,	/* pose 32 */
	  2,   1,   0,  -3,	/* pose 33 */
	  0,   3,   0,  -1 	/* pose 34 */
};

/*
 * RandomMod (asmutil.s 0x2C8B2, which takes n in D0): XbiosRandom() modulo |n|, as an unsigned
 * 16-bit division; 0 for n = 0.
 */
static int
MeleeRandom(n)
register int n;
{
	if (n == 0)
		return 0;
	if (n < 0)
		n = -n;
	return XbiosRandom() % (unsigned)n;
}

/*
 * 0x2C69E MaybeMeleeShiftToPlayer: moves one balance point from the enemy to the player, if the
 * enemy has one.  Every 8th point of the player sets event 4 (redraw the morale labels); the
 * enemy left with less than 1 is exhausted (exhaustedSide 1).
 */
static
ShiftToPlayer(b)
register MeleeBlock *b;
{
	if (b->enemyPoints > 0) {
		if ((++b->playerPoints & 7) == 0)
			b->event = 4;
		if (--b->enemyPoints < 1)
			b->exhaustedSide = 1;
	}
}

/*
 * 0x2C6DC MaybeMeleeShiftToEnemy: the mirror image; the player left with less than 1 point is
 * exhausted (exhaustedSide 3).
 */
static
ShiftToEnemy(b)
register MeleeBlock *b;
{
	if (b->playerPoints > 0) {
		if ((++b->enemyPoints & 7) == 0)
			b->event = 4;
		if (--b->playerPoints < 1)
			b->exhaustedSide = 3;
	}
}

/*
 * 0x2C71A: the start positions of both fencers (player 200, opponent 141, both at y 182), state
 * 0 for both, the opponent's button mode 1 - rnd(4), and event 4 (the first step returns at
 * once).
 */
static
MeleeInitPositions(b)
register MeleeBlock *b;
{
	b->playerX = 200;
	b->oppX = 141;
	b->oppY = b->playerY = 182;
	b->playerStateOfs = b->stateBaseOfs = b->moveTableOfs + 16;
	b->aiButtonMode = 1 - MeleeRandom(4);
	b->oppStateOfs = b->stateBaseOfs;
	b->event = 4;
}

/*
 * 0x2C76E: plays the queued sound, if any, and clears the queue.  The two blows go into the
 * delay line instead: SND_BLOW_OPPONENT into slot 1 (plays a frame later), SND_BLOW_PLAYER into
 * slot 2 (plays at the end of this frame, after the hit is drawn).
 */
static
MeleePlayPendingSound(b)
register MeleeBlock *b;
{
	register int s;

	if ((s = b->queuedSound) == SND_NONE)
		return;
	if (s == SND_BLOW_OPPONENT)
		b->delayedSound1 = s;
	else if (s == SND_BLOW_PLAYER)
		b->delayedSound2 = s;
	else
		PlaySound(s);
	b->queuedSound = SND_NONE;
}

/*
 * 0x2BC96: runs frames of the sword fight on block until one of them sets an event, then writes
 * the event to gEngineResult (through resultOfs) and returns.  The first call (frameCounter 0)
 * only places the fencers and draws the men counts (event 4).  Each later frame (A.3):
 * the player's input -> command -> state, his attack against the opponent's guard, the player's
 * sprites (slots 3-5) and step, the move code into the history; the opponent replays that
 * history with a random lag, attacks, is drawn (slots 0-2) and steps; AnimateSprites, the delayed
 * sounds; every 16th frame the crew roll (crew melee) and the men counts; every 32nd the test
 * for a fighter down; then the wait of 3 * (6 - skill - (mode != 0)) VBLs, skipped while a
 * digitised sample plays.  Events: 1 won, 2 the player left the field, 3 lost, 4 the balance
 * changed by 8 points (MeleeSetup redraws the morale labels and calls again).
 */
MeleeStep(block)
MeleeBlock *block;
{
	register MeleeBlock *b;		/* the assembly's A3 */
	register char *base;		/* its A5: ENGINE_BASE */
	register char *tab;		/* A2: the pose's row of a sprite offset table */
	register int i;			/* D7: the part, the shift loop */
	register int v;			/* D6 */
	register int ix;		/* D5: the part's byte in the pose record; the x step */
	register int x;			/* D4 */
	register int k;			/* D3 */
	int y;
	int frame;
	int end;
	unsigned u;
	union {
		long l;
		int w[2];		/* [0] x (high word), [1] y */
	} joy;
	unsigned long until;

	b = block;
	base = ENGINE_BASE;
	for (;;) {
		/* 0x2BCAC FrameLoop */
		b->event = 0;
		b->queuedSound = SND_NONE;
		if (b->frameCounter == 0) {
			MeleeInitPositions(b);
			b->delayedSound1 = 0;
			b->delayedSound2 = 0;
			b->frameCounter = 1;
			goto showMen;
		}
		b->frameCounter++;
		b->distance = b->playerFrontX - (b->oppFrontX + 24);

		/* ---- the player: input -> command (A.2) */
		joy.l = GetSteeringInput(-1);
		b->joyX = joy.w[0];
		b->joyY = joy.w[1];
		v = 0;
		if (b->joyX > 0)
			v += 8;
		if (b->joyX < 0)
			v += 4;
		if (b->joyY > 0)
			v += 2;
		if (b->joyY < 0)
			v += 1;
		if ((char)IsFireButton() > 0)	/* the assembly tests the flags of its move.b */
			v += 0x10;
		b->inputBits = v = (v ^ 0x1F) + 0x60;
		b->command = A5B(b->stateBaseOfs - 16 + (v & 0xF), 0);	/* joyToCommand */
		v = 0;
		if (b->distance > 48 && !(b->inputBits & 4)) {	/* far apart and pushing forward: walk */
			v = 1;
			b->command -= 2;
		}
		b->farFlag = v;

		/* the next state; with bit 7 and the button held the alternative */
		v = A5B(b->playerStateOfs + b->command, ST_NEXT);
		b->playerState = v & 0x3F;
		if ((v & 0x80) && !(b->inputBits & 0x10))
			b->playerState = A5B(b->playerStateOfs, ST_ALT_NEXT);
		b->playerStateOfs = b->playerState * ST_SIZE + b->stateBaseOfs;
		b->guardP = A5B(b->playerStateOfs, ST_GUARD);
		if (b->attack = A5B(b->playerStateOfs, ST_ATTACK)) {
			b->guardP = 0;
			b->queuedSound = b->scratch = SND_SWING;
			if (!(b->guardE & b->attack)) {
				if (b->distance < 36 - (b->playerWeapon << 2) - (b->attack & 7)) {
					/* a hit on the opponent */
					b->hitFlash |= 2;
					b->queuedSound = b->scratch = SND_BLOW_PLAYER;
					b->guardP = 7;
					b->oppX -= 4;
					end = b->playerWeapon + 1;
					for (i = 0; i <= end; i++) {
						ShiftToPlayer(b);
						if (b->attack & 8)
							ShiftToPlayer(b);
					}
					if (b->exhaustedSide == 1)
						b->oppStateOfs = STATE_DISARMED * ST_SIZE + b->stateBaseOfs;
				}
			} else if (b->distance < 36) {
				/* 0x2BEEC: parried */
				b->queuedSound = b->scratch = SND_PARRY;
				b->playerState = STATE_PARRIED + ((b->attack & 0xC) >> 2);
				b->playerStateOfs = b->stateBaseOfs + b->playerState * ST_SIZE;
				b->attack = 0;
			}
			MeleePlayPendingSound(b);
		}

		/* 0x2BF38: the player's three parts, sprite slots 3-5 */
		b->playerPose = A5B(b->playerStateOfs, ST_POSE);
		b->playerPoseOfs = b->playerPose * ST_SIZE + b->stateBaseOfs;
		tab = gMeleePlayerSpriteOfs + (b->playerPose << 2);
		gSpriteAttr[5] = 0x20;
		for (i = 3; i <= 5; i++) {
			b->scratch = ix = b->playerPoseOfs + i - 3;
			frame = A5B(ix, ST_PART_FRAME);
			x = b->playerX - A5S(ix, ST_PART_DX);
			if (i != 4) {
				b->playerFrontX = x;	/* the last outer part's, before the correction */
				if (b->hitFlash & 1) {
					gSpriteAttr[5] = 0x60;
					gSpriteAttr[3] = 0x40;
				}
			}
			y = A5S(ix, ST_PART_DY) + b->playerY;
			if (i != 4) {
				k = i == 3 ? 0 : 1;
				y += tab[2 + k];
				x += tab[k];
			}
			gSpriteY[i] = y;
			gSpriteX[i] = x;
			A5B(b->spriteFrameOfs + i, 0) = frame += 0x80;	/* the player's bank */
			if ((unsigned char)frame >= 0x93 && (unsigned char)frame <= 0x97)
				gSpriteX[i] = 0;	/* frames 0x13-0x17 are not shown */
		}
		b->hitFlash &= 0xFE;

		/* the step: bit 7 forward (to the left), else back */
		v = A5B(b->playerStateOfs, ST_STEP);
		ix = v & 0x80 ? v & 0x7F : -v;
		if (b->farFlag > 0)
			ix -= 8;
		if (b->distance < 17 && ix < 0)
			ix = 0;
		b->playerX += ix;
		if (b->playerX > 296)
			b->event = 2;	/* walked off the right edge */
		/* 0x2C0D8: the move code into the history slot of this frame pair */
		A5B(b->moveHistoryOfs + (int)((unsigned)b->frameCounter >> 1 & 0xF), 0)
		    = A5B(b->playerStateOfs, ST_CODE);

		/* ---- the opponent: a jittered replay of the player's moves (A.5) */
		b->distance = b->playerFrontX - (b->oppFrontX + 24);
		v = MeleeRandom(15 - 3 * b->skill);	/* aiDelay */
		if (b->exhaustedSide == 3)
			v &= 1;
		v = A5B(b->moveHistoryOfs + (int)(((unsigned)b->frameCounter >> 1) - v & 0xF), 0);
		if (b->aiButtonMode == 0)
			v &= 0x7F;
		if (b->aiButtonMode > 0)
			v |= 0x80;
		b->command = v;
		v = 0;
		if (b->distance > 48) {
			b->command = 4;
			v = 1;
		}
		b->farFlag = v;
		v = A5B(b->oppStateOfs + (b->command & 0xF), ST_NEXT);
		b->oppState = v & 0x3F;
		if ((v & 0x80) && (b->command & 0x80))
			b->oppState = A5B(b->oppStateOfs, ST_ALT_NEXT);
		b->oppStateOfs = b->oppState * ST_SIZE + b->stateBaseOfs;
		b->guardE = A5B(b->oppStateOfs, ST_GUARD);
		if (b->attack = A5B(b->oppStateOfs, ST_ATTACK)) {
			b->guardE = 0;
			b->queuedSound = b->scratch = SND_SWING;
			if (!(b->guardP & b->attack)) {
				/* reach 28, +8 from skill 1 (-8 for a negative skill) */
				v = b->skill > 0 ? 8 : b->skill < 0 ? -8 : 0;
				if (b->distance < v + 28 - (b->enemyWeapon << 2) - (b->attack & 7)) {
					/* a hit on the player */
					b->hitFlash |= 1;
					b->guardE = 7;
					b->queuedSound = b->scratch = SND_BLOW_OPPONENT;
					b->playerX += 4;
					end = b->enemyWeapon + 1;
					for (i = 0; i <= end; i++) {
						ShiftToEnemy(b);
						if (b->attack & 8)
							ShiftToEnemy(b);
					}
					if (b->exhaustedSide == 3)
						b->playerStateOfs = STATE_DISARMED * ST_SIZE + b->stateBaseOfs;
				}
			} else if (b->distance < 36) {
				/* 0x2C2F4: parried */
				b->queuedSound = b->scratch = SND_PARRY;
				b->oppState = STATE_PARRIED + ((b->attack & 0xC) >> 2);
				b->oppStateOfs = b->stateBaseOfs + b->oppState * ST_SIZE;
				b->attack = 0;
			}
			MeleePlayPendingSound(b);
		}

		/* 0x2C340: the opponent's three parts, sprite slots 0-2 */
		b->oppPose = A5B(b->oppStateOfs, ST_POSE);
		b->oppPoseOfs = b->oppPose * ST_SIZE + b->stateBaseOfs;
		tab = gMeleeOpponentSpriteOfs + (b->oppPose << 2);
		for (i = 0; i <= 2; i++) {
			b->scratch = ix = b->oppPoseOfs + i;
			frame = A5B(ix, ST_PART_FRAME) + 0x20;	/* the opponent's bank */
			x = A5S(ix, ST_PART_DX) + b->oppX;
			if (i != 1) {
				b->oppFrontX = x;
				if (b->hitFlash & 2) {
					gSpriteAttr[2] = 0x80;
					gSpriteAttr[0] = 0x80;
				}
			}
			y = A5S(ix, ST_PART_DY) + b->oppY;
			if (i != 1) {
				k = i == 0 ? 0 : 1;
				y += tab[2 + k];
				x += tab[k];
			}
			gSpriteY[i] = y;
			gSpriteX[i] = x;
			A5B(b->spriteFrameOfs + i, 0) = frame += 0x80;
			if ((unsigned char)frame >= 0xB3 && (unsigned char)frame <= 0xB7)
				gSpriteX[i] = 0;
		}
		b->hitFlash &= 0xFD;
		if (b->oppPose < 32) {		/* not falling */
			v = A5B(b->oppStateOfs, ST_STEP);
			ix = v;
			if (v & 0x80)
				ix = -(v & 0x7F);
			if (b->oppX < 80) {	/* cannot retreat further */
				if (ix > 99)
					ix = 99;
				if (ix < 0)
					ix = 0;
			}
			if (b->farFlag > 0)
				ix += 8;
			b->oppX += ix;
		}
		if (b->oppX < 50)
			b->event = 1;	/* driven off the left edge */

		/* 0x2C4E2 */
		AnimateSprites();
		if (b->delayedSound2)
			PlaySound(b->delayedSound2);
		b->delayedSound2 = b->delayedSound1;
		b->delayedSound1 = 0;
		if (b->frameCounter & 0xF)
			goto checkDown;
		if (b->mode != MELEE_CREW)
			goto showMen;
		/* the crew roll: one side loses men and a point (A.4) */
		/* the shifts are lsr in the assembly: through the unsigned u (a cast gives asr) */
		u = b->menP + 8;
		v = MeleeRandom(b->playerPoints * (int)(u >> 2));
		u = b->menE + 8;
		x = MeleeRandom(b->enemyPoints * (int)(u >> 2));
		b->queuedSound = SND_NONE;
		if (x < v) {
			b->queuedSound = SND_VOLLEY_PIRATES;
			u = b->menP + b->menE;
			v = b->menE - (int)(u >> 6) - 1;
			if (v > 9999)
				v = 9999;
			if (v < 1)
				v = 1;
			if ((b->menE = v) == 1)
				b->exhaustedSide = 1;
			ShiftToPlayer(b);
		} else {
			/* 0x2C5A2 */
			b->queuedSound = SND_VOLLEY_DEFENDERS;
			u = b->menE + b->menP;
			v = b->menP - (int)(u >> 6) - 1;
			if (v > 9999)
				v = 9999;
			if (v < 1)
				v = 1;
			if ((b->menP = v) == 1)
				b->exhaustedSide = 3;
			ShiftToEnemy(b);
		}
		MeleePlayPendingSound(b);
	showMen:
		/* 0x2C5EC: the men counts, 3 digits (not in the intro fight) */
		if (b->mode >= 0) {
			MoveTo(b->textXPlayer, b->textY);
			DrawNumberPadded(b->menP, 3);
			MoveTo(b->textXEnemy, b->textY);
			DrawNumberPadded(b->menE, 3);
		}
	checkDown:
		/* 0x2C62A */
		if (!(b->frameCounter & 0x1F)) {
			if (b->playerState == STATE_DOWN)
				b->event = 3;
			if (b->oppState == STATE_DOWN)
				b->event = 1;
		}
		/* 0x2C658: the frame delay, from now (A.6) */
		if (!gSamplePlaying) {
			v = 6 - b->skill;
			if (b->mode)
				v--;
			until = (unsigned)v;			/* mulu #3: v as unsigned */
			until += until + until + gVblCount;	/* 3 * v + now */
			while (until > gVblCount)
				;
		}
		if (b->event)
			break;
	}
	/* 0x2C68A StoreResult, then MeleeStepExit */
	A5B(b->resultOfs, 0) = b->event;
}

#endif /* C_CODE */
