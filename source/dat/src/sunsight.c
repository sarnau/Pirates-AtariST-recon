/*
 * sunsight.c - taking a sun sight for the latitude (module 19,
 * 0x1F9D8-0x20043).
 *
 * The player lines up the sextant gauge with the sun on the horizon; the
 * latitude is shown while it moves. Below the hardest-but-one level the
 * dead-reckoning longitude is shown too.
 */

#define RT_MSPR		0x4D537072L	/* 'MSpr' */

#define ANIM_SUNSIGHT	30
#define CSTR_LATITUDE_N	95
#define CSTR_DEAD_RECKONING_LONGITUDE_W	96

#define MSPR_GAUGE	18
#define MSPR_POLE	19
#define MSPR_SUN	28
#define MSPR_CLOUD0	44
#define MSPR_CLOUD1	45

#define SPR_GAUGE	0		/* sprite slots */
#define SPR_POLE	1
#define SPR_CLOUD_FIRST	2
#define SPR_CLOUD_LAST	6
#define SPR_SUN		7

#define SCENE_SAILING	3
#define SCENE_SUNSIGHT	4

#define COLOR_TEXT	9

typedef char **Handle;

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
	int fgColor;
	int bkColor;
	unsigned mode;			/* bit 0: opaque text */
	Rect portRect;
} GrafPort;

typedef struct {
	unsigned char x, y;		/* map point */
	unsigned crew;
	unsigned char cannon;
	unsigned char nation;
	unsigned gold10;
	unsigned char foodTons, goodsTons, cargo2Tons, unused0b;
	unsigned char foodFrac, fleetPoints, shipCount, unused0f;
	char morale;
	unsigned char unused11, unused12;
	unsigned char ships[8];
	unsigned char spareShip;
} Party;

extern Handle GetCStr();
extern Handle FormatHandle();
extern char *strchr();
extern long GetSteeringInput();	/* a Point, in D0 */

extern GrafPort *gThePort;
extern Party gParty;
extern unsigned char gDifficulty;
extern char gFirePressed;
extern unsigned char gSpriteFrame[8];
extern int gSpriteX[8];
extern int gSpriteY[8];

/*
 * The sun sight screen: the picture, a box with the latitude caption (and
 * the dead-reckoning longitude at the lowest difficulty), the sprites, the
 * sun sight itself, and one day passes.
 */
TakeSunSight()
{
	Handle lat;
	Handle lonHandle;
	char *latStr;
	char *lonStr;
	Rect box;
	int latX;
	int latWidth;
	int lonWidth;
	int latLen;
	int lonLen;
	int width;
	int boxHeight;
	int sightX;
	int sightY;
	int picX;
	int picY;
	int centerX;

	lonWidth = 0;
	centerX = 159;
	HideCursor();
	ClearScreen();
	picX = centerX - 72;
	picY = 24;
	DrawPicture(picX - 4, picY - 4, ANIM_SUNSIGHT);
	SetSpriteClipRect(picX + 1, picY + 1, picX + 145, picY + 75);
	lat = GetCStr(CSTR_LATITUDE_N);
	HLock(lat);
	latStr = *lat;
	latLen = strlen(latStr);
	latWidth = TextWidth(latStr, 0, latLen);
	boxHeight = 28;
	if (!gDifficulty) {
		lonHandle = FormatHandle(GetCStr(CSTR_DEAD_RECKONING_LONGITUDE_W),
		    (int)(96.7 - gParty.x * .24));
		HLock(lonHandle);
		lonStr = *lonHandle;
		lonLen = strlen(lonStr);
		lonWidth = TextWidth(lonStr, 0, lonLen);
		boxHeight += 8;
	}
	width = (latWidth > lonWidth ? latWidth : lonWidth) + 20;
	box.left = centerX - width / 2;
	box.right = box.left + width;
	box.top = 158;
	box.bottom = box.top + boxHeight;
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box, COLOR_TEXT);
	latX = centerX - latWidth / 2;
	MoveTo(latX, 176);
	DrawText(gThePort, latStr, latLen);
	if (!gDifficulty) {
		MoveTo(centerX - lonWidth / 2, 184);
		DrawText(gThePort, lonStr, lonLen);
		DisposeHandle(lonHandle);
	}
	/* the reading is drawn where the caption has its "00" */
	sightX = TextWidth(latStr, 0, strchr(latStr, '0') - latStr) + latX;
	sightY = 176;
	HUnlock(lat);
	LoadResourceNoPurge(RT_MSPR, MSPR_GAUGE);
	LoadResourceNoPurge(RT_MSPR, MSPR_POLE);
	LoadResourceNoPurge(RT_MSPR, MSPR_SUN);
	LoadResourceNoPurge(RT_MSPR, MSPR_CLOUD0);
	LoadResourceNoPurge(RT_MSPR, MSPR_CLOUD1);
	InitBattleStruct(0L, 0L, 0L);
	ResetSprites();
	gThePort->mode = 1;
	SetSceneMode(SCENE_SUNSIGHT);
	SunSightLoop(sightX, sightY);
	SetSceneMode(SCENE_SAILING);
	gThePort->mode = 0;
	ShutdownSprites();
	ReleaseResourceById(RT_MSPR, MSPR_GAUGE);
	ReleaseResourceById(RT_MSPR, MSPR_POLE);
	ReleaseResourceById(RT_MSPR, MSPR_SUN);
	ReleaseResourceById(RT_MSPR, MSPR_CLOUD0);
	ReleaseResourceById(RT_MSPR, MSPR_CLOUD1);
	while (WaitMouseUp())
		;
	AdvanceDays(1, 224, 64);
	ShowCursor();
}

/*
 * The sun sight: the sun rises and sets over 1024 frames while the player
 * steers the gauge; the latitude reading at (x, y) follows the gauge's
 * height above the horizon. Clouds drift by. Ends on fire.
 */
SunSightLoop(x, y)
int x, y;
{
	register int i;
	register int v;
	int sunX0;
	int horizon;
	int gaugeX;
	int gaugeY;
	int frame;
	int latBase;
	int phase;
	int unused;		/* never used, but the frame has its slot */
	int cloudX[7];
	union {
		long l;
		Point pt;
	} input;

	sunX0 = (unsigned)XbiosRandom() % 30 + 142;
	horizon = (unsigned)XbiosRandom() % 12 + 70;
	gaugeX = 140;
	gaugeY = 130;
	frame = 0;
	latBase = (1482 - gParty.y * 4) / 49;
	gSpriteFrame[SPR_GAUGE] = MSPR_GAUGE;
	gSpriteFrame[SPR_POLE] = MSPR_POLE;
	gSpriteFrame[SPR_SUN] = MSPR_SUN;
	gSpriteY[SPR_POLE] = 107;
	for (i = SPR_CLOUD_FIRST; i <= SPR_CLOUD_LAST; i++) {
		cloudX[i] = 0;
		gSpriteFrame[i] = (i & 1) + MSPR_CLOUD0;
	}
	do {
		frame++;
		phase = frame - 512;
		gSpriteX[SPR_SUN] = (phase >> 3) + sunX0;
		v = horizon + 128;
		v -= CosMul(phase >> 4, 128);
		gSpriteY[SPR_SUN] = v;
		input.l = GetSteeringInput(0);
		gaugeX += input.pt.h;
		if (gaugeX < 110)
			gaugeX = 110;
		if (gaugeX > 238)
			gaugeX = 238;
		gaugeY += input.pt.v;
		if (gaugeY < 116)
			gaugeY = 116;
		if (gaugeY > 137)
			gaugeY = 137;
		gSpriteX[SPR_GAUGE] = gaugeX;
		gSpriteX[SPR_POLE] = gaugeX + 1;
		gSpriteY[SPR_GAUGE] = gaugeY - 30;
		MoveTo(x, y);
		v = horizon - gaugeY + latBase + 47;
		if (v < 0)
			v = 0;
		DrawNumberPadded(v, 2);
		for (i = SPR_CLOUD_FIRST; i <= SPR_CLOUD_LAST; i++) {
			if (cloudX[i] > 0) {
				cloudX[i] += i >= 5 ? 2 : 1;
				gSpriteX[i] = cloudX[i];
				if (cloudX[i] > 350)
					cloudX[i] = 0;
			} else {
				cloudX[i] = (unsigned)XbiosRandom() % 65;
				gSpriteY[i] = (unsigned)XbiosRandom() % 30 + horizon;
			}
		}
		AnimateSprites();
	} while (frame <= 1024 && !gFirePressed);
}
