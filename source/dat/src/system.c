/*
 * system.c - start-up and shut-down of the game (module 15, 0x1D36A-0x1D903).
 *
 * InitSystem checks the protection code, sets up the screen port and every
 * driver and shows the title picture; QuitToDesktop undoes it again.
 */
#include <osbind.h>

#define SCREEN_ROWBYTES	160
#define SCREEN_WIDTH	320
#define SCREEN_HEIGHT	200

#define COLOR_BLACK	0
#define COLOR_WHITE	15

#define ETV_CRITIC	0x101		/* critical error handler vector */

#define CRC_INIT	0x8005
#define CRC_POLY	0x0FFF
#define CRC_PROTECT	0x574C		/* CRC16 of the protection code */

#define TITLE_LZW_SIZE	30372		/* compressed title picture */
#define TITLE_SIZE	39000L		/* decompressed: palette, picture, overlay */
#define TUNE_GROUP_TITLE 1
#define EVERY_EVENT	0xFFFF		/* event mask: all events */

typedef char *Ptr;

typedef struct {
	int left, top, right, bottom;	/* x first, unlike the Mac */
} Rect;

typedef struct {
	int h, v;
} Point;

typedef struct {
	Ptr baseAddr;			/* 4 interleaved bit planes */
	int rowBytes;
	Rect bounds;
} BitMap;

typedef struct {
	BitMap portBits;
	Point pnLoc;
	int fgColor;			/* pen / text colour */
	int bkColor;
	unsigned mode;			/* bit 0: opaque text, bit 1: XOR lines */
	Rect portRect;
} GrafPort;

extern DiskProtectionCheck();
extern DiskErrorAlert();
extern Ptr NewPtr();

/*
 * VerifyLoaderVectors_A (diskchk.s, 0x1F4C2): renamed, because the object
 * format keeps 15 characters of a name and VerifyLoaderVectors_B would be the
 * same symbol.
 */
#define VerifyLoaderVectors_A	VerifyVectorsA

extern int protect_code_words;		/* in the protection code itself */
extern BitMap gScreenBits;
extern BitMap **gSpriteOffscreen;
extern char gCursors[];
extern int gMouseKeysEnabled;
extern int gStandardPalette[16];
extern int gHallOfFameFile;
extern char *gResFileNames[];
extern char gAnimsRunning;
extern char gEvent[];

/* the version, in the title font */
static char gTitleVersion[] = "\264\263\262\265\260\262";

static GrafPort gScreenPort;
GrafPort *gThePort = &gScreenPort;
static long gOldCriticHandler;

/*
 * Start-up: the tamper check (CRC16 of the protection code), the screen and
 * its port, the memory manager, sprites, animation buffer, event queue,
 * mouse, critical error handler, sound, drive mode, the title picture and
 * the resource file; then a fade to the standard palette.
 */
InitSystem()
{
	if (CRC16_Args(DiskProtectionCheck, protect_code_words, CRC_INIT, CRC_POLY) != CRC_PROTECT)
		Pterm(2);
	gScreenBits.baseAddr = Physbase();
	gScreenBits.rowBytes = SCREEN_ROWBYTES;
	gScreenBits.bounds.left = 0;
	gScreenBits.bounds.top = 0;
	gScreenBits.bounds.right = SCREEN_WIDTH - 1;
	gScreenBits.bounds.bottom = SCREEN_HEIGHT - 1;
	gThePort->portBits = gScreenBits;
	gThePort->portRect = gScreenBits.bounds;
	gThePort->fgColor = COLOR_BLACK;
	gThePort->bkColor = COLOR_WHITE;
	InitMemoryManager();
	MoreMasters();
	MoreMasters();
	MoreMasters();
	MoreMasters();
	MoreMasters();
	InitSprites();
	InitAnimBuffer();
	InitEventQueue();
	InitMouseDriver(gThePort->portBits.baseAddr, gCursors);
	gOldCriticHandler = Setexc(ETV_CRITIC, DiskErrorAlert);
	SoundInit();
	DetectDriveMode();
	ShowTitlePicture();
	gMouseKeysEnabled = 1;
	OpenResFile(0);
	FillScreenColor((*gSpriteOffscreen)->baseAddr, COLOR_WHITE);
	Setcolor(COLOR_WHITE, 0x47);
	DissolveCopy((*gSpriteOffscreen)->baseAddr, gScreenBits.baseAddr, &gScreenBits.bounds);
	Setcolor(COLOR_BLACK, 0x47);
	FillScreenColor(gScreenBits.baseAddr, COLOR_BLACK);
	Setpalette(gStandardPalette);
	StopCurrentSound();
	MakeTune17PlayOnce();
	gThePort->fgColor = 9;
	gThePort->bkColor = 6;
	ShowCursor();
}

/*
 * Shut-down: closes the resource files and the Hall of Fame, asks for disk
 * A again in floppy mode, frees the heap, restores the critical error
 * handler, removes the mouse driver and the sound, and drains the keyboard.
 */
QuitToDesktop()
{
	int i;

	CloseResFiles();
	if (gHallOfFameFile > 0)
		close(gHallOfFameFile);
	if (IsFloppyMode()) {
		OpenResFileWithDiskPrompt(2);
		close(open(gResFileNames[0], 0));
	}
	FreeHeapMemory();
	Setexc(ETV_CRITIC, gOldCriticHandler);
	RemoveMouseDriver();
	SoundShutdown();
	for (i = 0; i < 200; i++)
		;
	while (Cconis()) {
		Cnecin();
		for (i = 0; i < 100; i++)
			;
	}
}

/*
 * Fills the screen with colour 0, sets the standard palette and the arrow
 * cursor, and stops the town animations.
 */
ClearScreen()
{
	gAnimsRunning = 0;
	HideCursor();
	FillScreenColor(gScreenBits.baseAddr, COLOR_BLACK);
	Setpalette(gStandardPalette);
	SetCursor(gCursors);
	ShowCursor();
}

/*
 * The title screen: reads the LZW-packed title from XPIRATES.REZ into the
 * sprite offscreen bitmap and unpacks it into a NewPtr block holding the
 * palette, the picture (BitMap header + pixels) and an overlay (BitMap
 * header + rows). Dissolves the picture onto the screen, waits 45 ticks,
 * copies the overlay rows right-aligned into the picture, draws the version
 * at (290, 197) and dissolves the overlay rect onto the screen. Any failure
 * returns quietly.
 */
ShowTitlePicture()
{
	register int row;
	register int skip;
	register long size;
	register long pos;
	register char *src;
	register char *dest;
	GrafPort port;
	GrafPort *savedPort;
	BitMap picture;
	BitMap overlay;
	int fd;
	int palette[16];
	long offset;
	char *buf;

	if ((fd = open("xpirates.rez", 0)) == -1)
		return;
	if (read(fd, &offset, 4) != 4) {
		close(fd);
		return;
	}
	lseek(fd, offset, 0);
	if (read(fd, (*gSpriteOffscreen)->baseAddr, TITLE_LZW_SIZE) != TITLE_LZW_SIZE) {
		close(fd);
		return;
	}
	close(fd);
	buf = NewPtr(TITLE_SIZE);
	if (buf == 0)
		return;
	if (LZW_Decompress((*gSpriteOffscreen)->baseAddr, buf, (long)TITLE_LZW_SIZE)) {
		DisposePtr(buf);
		return;
	}
	BlockMove(buf, palette, 32L);
	pos = 32;
	BlockMove(buf + pos, &picture, 14L);
	pos += 14;
	size = (picture.bounds.bottom + 1 - picture.bounds.top) * picture.rowBytes;
	picture.baseAddr = (*gSpriteOffscreen)->baseAddr;
	BlockMove(buf + pos, picture.baseAddr, size);
	pos += size;
	while (GetNextEventHotkeys(EVERY_EVENT, gEvent))
		;
	PlaySelectedSound(TUNE_GROUP_TITLE, 0);
	Setpalette(palette);
	DissolveCopy(picture.baseAddr, gScreenBits.baseAddr, &picture.bounds);
	WaitTicks(45L);
	VerifyLoaderVectors_A();
	while (GetNextEventHotkeys(EVERY_EVENT, gEvent))
		;
	BlockMove(buf + pos, &overlay, 14L);
	pos += 14;
	size = (unsigned)overlay.rowBytes;
	skip = SCREEN_ROWBYTES - size;
	src = buf + pos;
	dest = picture.baseAddr + (overlay.bounds.top * SCREEN_ROWBYTES + skip);
	skip = SCREEN_ROWBYTES;
	for (row = overlay.bounds.top; row < SCREEN_HEIGHT; row++, dest += skip, src += size)
		BlockMove(src, dest, size);
	DisposePtr(buf);
	savedPort = gThePort;
	OpenPort(&port);
	SetPortBits(&picture);
	port.portRect = picture.bounds;
	gThePort->fgColor = 7;
	gThePort->bkColor = 6;
	gThePort->mode = 0;
	MoveTo(290, 197);
	DrawCString(gTitleVersion);
	gThePort = savedPort;
	ClosePort(&port);
	DissolveCopy(picture.baseAddr, gScreenBits.baseAddr, &overlay.bounds);
}
