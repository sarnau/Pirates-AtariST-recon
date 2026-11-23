/*
 * steer.c - steering input and engine set-up (module 8, 0x1788E-0x18217).
 *
 * The scene engines (voyage, sea battle, land battle, melee) read a direction
 * per frame from GetSteeringInput: from the keyboard (gSteerKeys), or from the
 * mouse in one of three ways (movement since the last frame, the screen third
 * the pointer is in, or a heading from the screen centre).  A direction is a
 * Point of -1 / 0 / +1 per axis; it is passed around as a long, which is how
 * the original returned it (in D0).
 */

typedef struct {
	int h;			/* x */
	int v;			/* y */
} Point;

/* a Point handled as one long, the way the code returns and tests it */
#define PTLONG(p)	(*(long *)&(p))

typedef struct {
	int what;
	long message;
	unsigned long when;
	Point where;
	int modifiers;
} EventRecord;

#define MOD_SHIFT	0x200

typedef struct {
	unsigned char flags;
	unsigned char x, y;
	unsigned char nation;
	unsigned char rest[24];
} City;

typedef struct {
	unsigned char treasureFleetRoute[16];
	unsigned char silverTrainRoute[16];
	int cityCount;
	City cities[42];
} CityResource;

/* the 32-byte tail every engine block shares; offsets are from gEngineA5Base */
typedef struct {
	long engineData[32];
	int mainOfs;
	int unused82;
	int spriteFrameOfs;
	int moveHistoryOfs;
	int unused88;
	int resultOfs;
	char unused8C[4];
	int citiesOfs;
	int skill;
	int partyOfs;
	int hiddenSitesOfs;
	int engineOfs98;
	int unused9A;
	int engineOfs9C;
	int engineOfs9E;
} EngineBlock;

/* a steering key: scan code, gSteerDir bits, direction */
typedef struct {
	char scanCode;
	unsigned char steerDir;
	Point delta;
} SteerKey;

typedef struct {
	unsigned image[20][4];
	unsigned mask[20];
	int hotH, hotV;
} Cursor;

/* gSteerDir bits */
#define STEER_LEFT	1
#define STEER_RIGHT	2
#define STEER_UP	4
#define STEER_DOWN	8

/* event codes */
#define EV_MOUSEDOWN	1
#define EV_MOUSEUP	2
#define EV_KEYDOWN	3
#define EV_RIGHTCLICK	12

#define EVERY_EVENT	0xFFFF	/* event mask */

#define SND_OFF		10
#define SND_ON		11

#define SCREEN_CX	160
#define SCREEN_CY	100

/* an engine offset: the distance of a global from the engines' A5 */
#define A5OFS(p)	((long)(p) - (long)gEngineA5Base)

extern CityResource gCityData;
extern EventRecord gEvent;
extern Point gMouseRef;
extern unsigned char gSteerDir, gMouseHeading, gFirePressed;
extern char gVoyageResume;
extern unsigned char gSpecialSkill, gDifficulty;
/* The engines' A5 base 0x37D1C lies inside town.c's static gMerchantPictureVariants, so it
 * has no symbol of its own: it is reached as gParty - 0x2F4 (gParty is at 0x38010). */
#define gEngineA5Base (gParty - 0x2F4)
extern char gMainTables[], gSpriteFrame[];
extern char gMoveHistory_gLandUnits[], gEngineResult[], gCities[];
extern char gParty[], gHiddenSites[];
extern EngineBlock gVoyageState;
extern Cursor gCursors[];

extern long lrdiv(), lrmul();

/* 1: the sea battle's right click is in progress (2 = the second half) */
static int gRightClickPulse = 0;

/* scan code, gSteerDir, dx, dy */
static SteerKey gSteerKeys[13] = {
	0x6A, STEER_LEFT, -1, 0,		/* keypad 4 */
	0x6C, STEER_RIGHT, 1, 0,		/* keypad 6 */
	0x68, STEER_UP, 0, -1,			/* keypad 8 */
	0x6E, STEER_DOWN, 0, 1,			/* keypad 2 */
	0x67, STEER_LEFT | STEER_UP, -1, -1,	/* keypad 7 */
	0x69, STEER_RIGHT | STEER_UP, 1, -1,	/* keypad 9 */
	0x6D, STEER_LEFT | STEER_DOWN, -1, 1,	/* keypad 1 */
	0x6F, STEER_RIGHT | STEER_DOWN, 1, 1,	/* keypad 3 */
	0x6B, 0, 0, 0,				/* keypad 5: fire */
	0x4B, STEER_LEFT, -1, 0,		/* cursor left */
	0x4D, STEER_RIGHT, 1, 0,		/* cursor right */
	0x48, STEER_UP, 0, -1,			/* cursor up */
	0x50, STEER_DOWN, 0, 1			/* cursor down */
};

#define ABS(v)	((v) < 0 ? -(v) : (v))

/*
 * Index of the town among gCities[0 .. count - 1] with the smallest
 * |dx| + |dy| to (x, y).  count <= 0 returns an undefined value.
 */
NearestTown(x, y, count)
unsigned x, y;
int count;
{
	register int i;
	register unsigned dist;
	register unsigned bestDist;
	register City *city;
	int best;

	bestDist = 0xFFFF;
	city = gCityData.cities;
	for (i = 0; i < count; i++, city++) {
		dist = ABS(city->x - x) + ABS(city->y - y);
		if (dist < bestDist) {
			bestDist = dist;
			best = i;
		}
	}
	return best;
}

/*
 * Angle of (dx, dy), 0x200 per full turn: 0 for +dy, 0x80 for +dx,
 * 0x100 for -dy, 0x180 for -dx.  A polynomial approximation of the
 * arc tangent in 16-bit fixed point (0x4000 = 1, 0x10000 per turn).
 */
Atan2(dx, dy)
int dx, dy;
{
	register int angle;
	register int den;
	register int ratio;
	register long num;
	char swapped;

	if (dx == 0) {
		if (dy > 0)
			return 0;
		return 0x100;
	}
	if (dy == 0) {
		if (dx > 0)
			return 0x80;
		return 0x180;
	}
	if (ABS(dx) > ABS(dy)) {
		num = (long)ABS(dy) << 14;
		den = ABS(dx);
		swapped = 1;
	} else {
		num = (long)ABS(dx) << 14;
		den = ABS(dy);
		swapped = 0;
	}
	ratio = num / den;
	angle = (10240L - ((long)ABS(ratio - 4915) * 0xB00L >> 14)) * ratio >> 14;
	angle = dx > 0
		? (dy > 0 ? (swapped ? 0x4000 - angle : angle)
			  : (swapped ? angle + 0x4000 : 0x8000 - angle))
		: (dy > 0 ? (swapped ? angle + 0xC000 : -angle)
			  : (swapped ? 0xC000 - angle : angle + 0x8000));
	return angle >> 7;
}

/*
 * Sets up the shared tail of an engine block (the A5 offsets and the enemy
 * skill) after clearing the block (not for gVoyageState) and the move
 * history; then flushes the events and centres the mouse.  battle == 0
 * only does the reset.
 */
InitBattleStruct(battle, specialSkill, level)
EngineBlock *battle;
long specialSkill, level;
{
	register long i;
	register long *p;
	Point center;

	if (battle) {
		if (battle != &gVoyageState)
			for (i = 0, p = (long *)battle; i < 40; i++)
				*p++ = 0;
		gVoyageResume = gVoyageResume > 0;
		for (i = 0, p = (long *)gMoveHistory_gLandUnits; i < 32; i++)
			*p++ = 0;
		battle->mainOfs = A5OFS(gMainTables);
		battle->spriteFrameOfs = A5OFS(gSpriteFrame);
		battle->moveHistoryOfs = A5OFS(gMoveHistory_gLandUnits);
		battle->resultOfs = A5OFS(gEngineResult);
		battle->citiesOfs = A5OFS(gCities);
		i = gDifficulty + level - (gSpecialSkill == specialSkill);
		if (i < 0)
			i = 0;
		if (i > 4)
			i = 4;
		battle->skill = i;
		battle->partyOfs = A5OFS(gParty - 1);
		battle->hiddenSitesOfs = A5OFS(gHiddenSites);
	}
	gMouseRef.h = gMouseRef.v = -1;
	FlushEvents(EVERY_EVENT, 0);
	gFirePressed = 0;
	gSteerDir = 0;
	center.h = SCREEN_CX;
	center.v = SCREEN_CY;
	GlobalToLocal(&center);
	SetMousePosition(&center);
}

/*
 * Modes 0 / 1: the signs of the mouse movement since gMouseRef (-1 / 0 / +1
 * per axis, gSteerDir set).  Without movement the mouse is re-centred.
 * Mode 0 returns the (re-centred) position instead of the signs.
 */
long
MouseMoveDirection(where, mode)
Point where;
int mode;
{
	Point dir;

	if (gMouseRef.h == -1 && gMouseRef.v == -1)
		gSteerDir = PTLONG(dir) = 0;
	else {
		SubPt(gMouseRef, &where);
		gSteerDir = 0;
		if (where.h < 0) {
			dir.h = -1;
			gSteerDir |= STEER_LEFT;
		} else if (where.h > 0) {
			dir.h = 1;
			gSteerDir |= STEER_RIGHT;
		}
		if (where.v < 0) {
			dir.v = -1;
			gSteerDir |= STEER_UP;
		} else if (where.v > 0) {
			dir.v = 1;
			gSteerDir |= STEER_DOWN;
		}
	}
	if (PTLONG(dir))
		gMouseRef = gEvent.where;
	else {
		where.h = SCREEN_CX;
		where.v = SCREEN_CY;
		GlobalToLocal(&where);
		SetMousePosition(&where);
		gMouseRef = where;
	}
	return mode ? PTLONG(dir) : PTLONG(where);
}

/*
 * Modes -1 / 3: the direction from the screen third the mouse is in
 * (x < 107 / < 214, y < 66 / <= 132), gSteerDir set.
 */
long
MouseZoneDirection(where)
Point where;
{
	LocalToGlobal(&where);
	gSteerDir = 0;
	if (where.h < 107) {
		where.h = -1;
		gSteerDir |= STEER_LEFT;
	} else if (where.h >= 214) {
		where.h = 1;
		gSteerDir |= STEER_RIGHT;
	} else
		where.h = 0;
	if (where.v < 66) {
		where.v = -1;
		gSteerDir |= STEER_UP;
	} else if (where.v > 132) {
		where.v = 1;
		gSteerDir |= STEER_DOWN;
	} else
		where.v = 0;
	gMouseRef = gEvent.where;
	return PTLONG(where);
}

/*
 * Mode 2: gMouseHeading = the heading from the screen centre to the mouse
 * (a multiple of 16); returns (turn, 0), the turn -1 / 0 / +1 from heading
 * towards it (gSteerDir left / none / right).
 */
long
MouseHeadingTurn(where, heading)
Point where;
register unsigned heading;
{
	register unsigned char target;

	LocalToGlobal(&where);
	where.h -= SCREEN_CX;
	where.v -= SCREEN_CY;
	target = Atan2(where.h, -where.v) >> 1;
	target += 8;
	target &= ~0xF;
	PTLONG(where) = gSteerDir = 0;
	if (heading < 0x80) {
		if (target > heading && target <= heading + 0x80) {
right:
			where.h = 1;
			gSteerDir |= STEER_RIGHT;
			goto done;
		}
	} else if (target > heading || target <= heading - 0x80)
		goto right;
	if (target != heading) {
		where.h = -1;
		gSteerDir |= STEER_LEFT;
	}
done:
	gMouseHeading = target;
	return PTLONG(where);
}

/*
 * The steering input of the scene modes: -1 / 3 screen zone, 0 / 1 mouse
 * movement, 2 heading.  mouseDown / mouseUp set gFirePressed, Space pauses,
 * a right click in mode 2 during the sea battle gives (0, -1) and on the
 * next call (0, +1).  The steering keys win over the mouse; in mode 2 a key
 * turns gMouseHeading by 16 and moves the mouse there.
 */
long
GetSteeringInput(mode, heading)
int mode, heading;
{
	Point dir;
	Point pt;
	char key;

	if (gRightClickPulse) {
		if (gRightClickPulse == 1 && mode == 2 && GetSceneMode() == 0) {
			gRightClickPulse = 2;
			pt.h = 0;
			pt.v = -1;
			gSteerDir |= STEER_UP;
			return PTLONG(pt);
		} else {	/* this else (after a return) is what places the block */
			gRightClickPulse = 0;
			if (mode == 2 && GetSceneMode() == 0) {
				pt.h = 0;
				pt.v = 1;
				gSteerDir |= STEER_DOWN;
				return PTLONG(pt);
			}
		}
	}
	if (GetNextEventHotkeys(EVERY_EVENT, &gEvent)) {
		switch (gEvent.what) {
		case EV_MOUSEDOWN:
			gFirePressed = 1;
			break;
		case EV_MOUSEUP:
			gFirePressed = 0;
			break;
		case EV_RIGHTCLICK:
			if (mode == 2 && GetSceneMode() == 0) {
				gRightClickPulse = 1;
				pt.h = 0;
				pt.v = -1;
				gSteerDir |= STEER_UP;
				return PTLONG(pt);
			}
			break;
		case EV_KEYDOWN:
			key = gEvent.message & 0xFF;
			if (key == ' ') {
				PauseGame();
				gFirePressed = 0;
				gSteerDir = 0;
				return 0L;
			}
			break;
		}
	}
	if (ReadSteeringKeys(&gEvent, &dir)) {
		if (mode == 2 && (heading + 8 & 0xFFF0) == gMouseHeading) {
			gMouseHeading += dir.h << 4;
			pt.v = CosMul(gMouseHeading, -100) + SCREEN_CY;
			pt.h = SinMulThunk(gMouseHeading, 100) + SCREEN_CX;
			GlobalToLocal(&pt);
			SetMousePosition(&pt);
		} else if (mode == -1) {
			pt.v = SCREEN_CY;
			pt.h = SCREEN_CX;
			GlobalToLocal(&pt);
			SetMousePosition(&pt);
		}
	} else {
		switch (mode) {
		case 0:
		case 1:
			PTLONG(dir) = MouseMoveDirection(gEvent.where, mode);
			break;
		case -1:
		case 3:
			PTLONG(dir) = MouseZoneDirection(gEvent.where);
			break;
		case 2:
			PTLONG(dir) = MouseHeadingTurn(gEvent.where, heading);
			break;
		}
	}
	return PTLONG(dir);
}

/*
 * Looks for the first held key of gSteerKeys (IsKeyInMap wants the scan
 * code with its low 3 bits flipped): sets gSteerDir and *delta and returns 1;
 * none held returns 0.  gFirePressed is set when that key has no direction
 * (keypad 5), when key 0x6C is down, or when Shift is.
 */
ReadSteeringKeys(ev, delta)
EventRecord *ev;
Point *delta;
{
	register long i;
	register long n;
	register SteerKey *k;
	char keys[16];

	n = 13;
	GetKeys(keys);
	for (i = 0, k = gSteerKeys; i < n; i++, k++)
		if (IsKeyInMap(keys, k->scanCode & 0xF8 | -((k->scanCode & 7) - 7))) {
			gSteerDir = k->steerDir;
			*delta = k->delta;
			if (gSteerDir == 0)
				gFirePressed = 1;
			else
				gFirePressed = IsKeyInMap(keys, 0x6C)
					|| (ev->modifiers & MOD_SHIFT);
			return 1;
		}
	return 0;
}

/*
 * Space: sound off, the mouse to the centre, the pause cursor; waits for
 * Space again, then restores the cursor, the mouse and the sound.
 */
PauseGame()
{
	EventRecord ev;
	int level;
	Point savedMouse;
	Point centre;
	char key;
	int mode;

	level = GetCursorLevel();
	mode = GetSceneMode();
	PlaySound(SND_OFF);
	GetMouse(&savedMouse);
	GlobalToLocal(&savedMouse);
	centre.h = SCREEN_CX;
	centre.v = SCREEN_CY;
	SetMousePosition(&centre);
	SetCursor(mode == 1 || mode == 4 ? &gCursors[4] : &gCursors[2]);
	ShowCursor();
	do {
		while (!GetNextEventHotkeys(8, &ev))
			;
		key = ev.message & 0xFF;
	} while (key != ' ');
	FlushEvents(EVERY_EVENT, 0);
	InitCursor();
	if (level < 0)
		HideCursor();
	SetMousePosition(&savedMouse);
	PlaySound(SND_ON);
}

/* The fire button flag. */
IsFireButton()
{
	return gFirePressed;
}
