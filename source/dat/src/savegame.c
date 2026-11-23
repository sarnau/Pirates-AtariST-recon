/*
 * savegame.c - saving and loading a game, and the Hall of Fame
 * (module 27, 0x243AA-0x24EF5).
 *
 * A saved game (*.PIR) is a header ('mPir', a word length and the
 * description shown by the file selector) followed by twelve blocks of game
 * state.  The Hall of Fame (HALL_O_F.AME) is a table of ten entries.
 */
#include "qdraw.h"

#define SAVE_TAG	0x6D506972L	/* 'mPir' */
#define CSTR_SAVE_DESC	90		/* "%s in %s (%u) / %s; %u0 gold pieces." */
#define CSTL_DIFFICULTY	7
#define CSTL_JOBS	262		/* the titles of a retired pirate */
#define LOG_SAVED	27		/* AddLogEntry: the game was saved */
#define SHOW_ONLY	(-99)		/* HallOfFame title: only show the table */
#define HOF_ENTRIES	10

/* the error codes of the save and load functions */
#define ERR_OPEN	(-1)
#define ERR_READ	(-2)
#define ERR_CREATE	(-3)
#define ERR_WRITE	(-4)

#define CURSOR_ARROW	0
#define CURSOR_BUSY	4

typedef struct {
	char	data[204];
} Cursor;

typedef struct {
	int	good;		/* 0: cancelled */
	char	name[16];
} SaveReply;

typedef struct {
	char	name[12];
	int	title;		/* index into CSt# 262 */
	int	score;
} HallOfFameEntry;

typedef struct {
	char	unused[12];
	char	name[1];
} City;

/* the saved state */
extern char gPlayerState[], gParty[], gOtherParties[], gHiddenSites[], gMission[];
extern char gSaveBlock3D758[], gVillains[], gPrisoners[], gLog[], gCityData[];
extern char gVoyageState[], gPortraitVariants[];
extern int gLogCount;

extern unsigned char gDifficulty, gEra;
extern int gYearsInEra, gPersonalGold10;
extern char gPlayerName[];
extern City *gCurrentCity;
extern GrafPort *gThePort;
extern Cursor gCursors[];

extern char *strcpy(), *strcat();
extern long lseek();
extern Handle GetCStr(), FormatHandle();
extern char *FormatIndString();

extern int gHallOfFameFile;

static char gSaveFileName[16];	/* the last file saved or loaded */

/*
 * The save dialog: asks for a file name, then writes the game.  Returns 1
 * when the game was saved, 0 when the player cancelled or gave up.
 */
SaveGameDialog()
{
	Handle description;
	Point pt;
	int err;
	int retry;
	int created;
	int fd;
	SaveReply reply;

	created = 0;
	pt.h = pt.v = 50;
	GlobalToLocal(&pt);
	BuildSaveDescription(&description);
	if (!strlen(gSaveFileName))
		strcpy(gSaveFileName, "SaveGame.PIR");
	do {
		retry = 0;
		ClearScreen();
		SaveFileSelector("Enter a name for the saved game", gSaveFileName, &reply);
		ClearScreen();
		if (!reply.good) {
			DisposeHandle(description);
			return 0;
		}
		ShowCenteredMessage("Saving game...");
		SetCursor(&gCursors[CURSOR_BUSY]);
		strcpy(gSaveFileName, reply.name);
		if ((fd = creat(reply.name, 1)) >= 0) {
			created = 1;
			err = 0;
		} else
			err = ERR_CREATE;
		if (!err)
			err = WriteSaveHeader(fd, *description);
		if (!err) {
			AddLogEntry(LOG_SAVED, 0);
			err = WriteSaveGame(fd);
			gLogCount--;
		}
		if (err) {
			retry = FileErrorAlert(err, reply.name);
			if (created) {
				close(fd);
				unlink(reply.name);
			}
		} else
			close(fd);
	} while (retry);
	SetCursor(&gCursors[CURSOR_ARROW]);
	DisposeHandle(description);
	return !err;
}

/* Writes the header of a saved game; 0, or ERR_WRITE. */
WriteSaveHeader(fd, description)
int fd;
char *description;
{
	long tag;
	int descLen;

	tag = SAVE_TAG;
	if (write(fd, &tag, 4) != 4)
		return ERR_WRITE;
	descLen = strlen(description) + 1;
	if (write(fd, &descLen, 2) != 2)
		return ERR_WRITE;
	if (write(fd, description, descLen) != descLen)
		return ERR_WRITE;
	return 0;
}

/* Writes the game state; 0, or ERR_WRITE. */
WriteSaveGame(fd)
int fd;
{
	int n;

	n = 260;
	if (write(fd, gPlayerState, n) != n)
		return ERR_WRITE;
	n = 28;
	if (write(fd, gParty, n) != n)
		return ERR_WRITE;
	n = 84;
	if (write(fd, gOtherParties, n) != n)
		return ERR_WRITE;
	n = 24;
	if (write(fd, gHiddenSites, n) != n)
		return ERR_WRITE;
	n = 8;
	if (write(fd, gMission, n) != n)
		return ERR_WRITE;
	n = 24;
	if (write(fd, gSaveBlock3D758, n) != n)
		return ERR_WRITE;
	n = 32;
	if (write(fd, gVillains, n) != n)
		return ERR_WRITE;
	n = 8;
	if (write(fd, gPrisoners, n) != n)
		return ERR_WRITE;
	n = gLogCount * 4 + 2;
	if (write(fd, &gLogCount, n) != n)
		return ERR_WRITE;
	n = 1210;
	if (write(fd, gCityData, n) != n)
		return ERR_WRITE;
	n = 160;
	if (write(fd, gVoyageState, n) != n)
		return ERR_WRITE;
	n = 168;
	if (write(fd, gPortraitVariants, n) != n)
		return ERR_WRITE;
	return 0;
}

/*
 * The load dialog: lets the player pick a saved game and reads it.
 * Returns 1 when a game was loaded.
 */
LoadGameDialog()
{
	Point pt;
	int fd;
	int retry;
	int err;
	SaveReply reply;

	pt.h = pt.v = 10;
	GlobalToLocal(&pt);
	do {
		retry = 0;
		ClearScreen();
		LoadFileSelector("Select a saved game and click 'Load'", &reply);
		ClearScreen();
		if (!reply.good)
			return 0;
		ShowCenteredMessage("Loading game...");
		SetCursor(&gCursors[CURSOR_BUSY]);
		strcpy(gSaveFileName, reply.name);
		if ((fd = open(reply.name, 0)) >= 0) {
			err = ReadSaveHeader(fd);
			if (!err)
				err = ReadSaveGame(fd);
			close(fd);
		} else
			err = ERR_OPEN;
		if (err)
			retry = FileErrorAlert(err, reply.name);
	} while (retry);
	return !err;
}

/*
 * Reads past the header of a saved game; 0, or ERR_READ.  Neither the tag
 * nor the length is checked.
 */
ReadSaveHeader(fd)
int fd;
{
	int descLen;
	long tag;
	char desc[256];

	if (read(fd, &tag, 4) != 4)
		return ERR_READ;
	if (read(fd, &descLen, 2) != 2)
		return ERR_READ;
	if (read(fd, desc, descLen) != descLen)
		return ERR_READ;
	return 0;
}

/* Reads the game state; 0, or ERR_READ. */
ReadSaveGame(fd)
int fd;
{
	int n;

	n = 260;
	if (read(fd, gPlayerState, n) != n)
		return ERR_READ;
	n = 28;
	if (read(fd, gParty, n) != n)
		return ERR_READ;
	n = 84;
	if (read(fd, gOtherParties, n) != n)
		return ERR_READ;
	n = 24;
	if (read(fd, gHiddenSites, n) != n)
		return ERR_READ;
	n = 8;
	if (read(fd, gMission, n) != n)
		return ERR_READ;
	n = 24;
	if (read(fd, gSaveBlock3D758, n) != n)
		return ERR_READ;
	n = 32;
	if (read(fd, gVillains, n) != n)
		return ERR_READ;
	n = 8;
	if (read(fd, gPrisoners, n) != n)
		return ERR_READ;
	n = 2;
	if (read(fd, &gLogCount, n) != n)
		return ERR_READ;
	n = gLogCount * 4;
	if (read(fd, gLog, n) != n)
		return ERR_READ;
	n = 1210;
	if (read(fd, gCityData, n) != n)
		return ERR_READ;
	n = 160;
	if (read(fd, gVoyageState, n) != n)
		return ERR_READ;
	n = 168;
	if (read(fd, gPortraitVariants, n) != n)
		return ERR_READ;
	return 0;
}

/*
 * *out = the description of the game for the file selector:
 * "<name> in <town> (<year>) / <Difficulty>; <gold>0 gold pieces."
 */
BuildSaveDescription(out)
Handle *out;
{
	Handle desc;
	char difficulty[32];

	FormatIndString(difficulty, CSTL_DIFFICULTY, gDifficulty);
	if (difficulty[0] >= 'a' && difficulty[0] <= 'z')
		difficulty[0] -= 'a' - 'A';
	desc = FormatHandle(GetCStr(CSTR_SAVE_DESC), gPlayerName, gCurrentCity->name,
	    gYearsInEra + 1560 + gEra * 20, difficulty, gPersonalGold10);
	*out = desc;
}

/* The "can't ... game file" alert: 1 for "Try again", 0 for "Cancel". */
FileErrorAlert(err, fileName)
int err;
char *fileName;
{
	char str[256];

	ClearScreen();
	switch (err) {
	case ERR_OPEN:
		strcpy(str, "$4Can't open game file ");
		break;
	case ERR_READ:
		strcpy(str, "$4Can't read game file ");
		break;
	case ERR_CREATE:
		strcpy(str, "$4Can't create game file ");
		break;
	case ERR_WRITE:
		strcpy(str, "$4Can't write game file ");
		break;
	default:
		strcpy(str, "$4Disk Error");
		break;
	}
	strcat(str, fileName);
	return !AlertBox(30, 90, str, "Try again", "Cancel");
}

/*
 * Shows the Hall of Fame, entering the player with title and score unless
 * title is SHOW_ONLY.
 */
HallOfFame(title, score)
int title, score;
{
	if ((gHallOfFameFile = ReadHallOfFame()) > 0) {
		WriteHallOfFame(gHallOfFameFile, title, score);
		close(gHallOfFameFile);
		gHallOfFameFile = -1;
	}
}

/* Opens the Hall of Fame file for reading and writing, creating it if need be. */
ReadHallOfFame()
{
	static char hofFile[] = "HALL_O_F.AME";
	int fd;

	EnsureResFileOpen();
	fd = open(hofFile, 2);
	if (fd == -1)
		fd = creat(hofFile, 2);
	return fd;
}

/*
 * Reads the table (empty if the file is short), enters the player before the
 * first lower score, shows the table with the new entry in colour 4, waits
 * for a click and writes the table back if it changed.
 */
WriteHallOfFame(fd, title, score)
int fd, title, score;
{
	static char hofTitle[] = "Pirates! Hall of Fame";
	int n;
	int seekPos;
	HallOfFameEntry table[HOF_ENTRIES];
	char jobName[256];
	Rect box;
	int rowY;
	int inserted;
	register long i, newPos;
	register long *lp;
	register HallOfFameEntry *p, *q;

	newPos = -1;
	rowY = 44;
	inserted = 0;
	n = sizeof(table);
	if (read(fd, table, n) != n)
		for (i = 0, lp = (long *)table; i < sizeof(table) / sizeof(long); i++)
			*lp++ = 0;
	if (title != SHOW_ONLY) {
		for (newPos = 0, p = table; newPos < HOF_ENTRIES && p->score >= score && p->name[0];
		    newPos++, p++)
			;
		if (newPos < HOF_ENTRIES) {
			inserted = 1;
			for (i = HOF_ENTRIES - 2, p = &table[HOF_ENTRIES - 2], q = p + 1; i >= newPos; i--)
				*q-- = *p--;
			strcpy(q->name, gPlayerName);
			q->title = title;
			q->score = score;
		}
	}
	ClearScreen();
	box.left = 6;
	box.right = 319 - box.left;
	box.top = 16;
	box.bottom = 128;
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box, 2);
	gThePort->fgColor = 1;
	MoveTo(160 - TextWidth(hofTitle, 0, strlen(hofTitle)) / 2, 32);
	DrawCString(hofTitle);
	gThePort->fgColor = 9;
	for (i = 0; i < HOF_ENTRIES && table[i].name[0]; i++) {
		if (i == newPos)
			gThePort->fgColor = 4;
		MoveTo(24, rowY);
		DrawCString(table[i].name);
		MoveTo(138, rowY);
		FormatIndString(jobName, CSTL_JOBS, table[i].title);
		DrawCString(jobName);
		MoveTo(264, rowY);
		DrawNumberPadded(table[i].score, 3);
		gThePort->fgColor = 9;
		rowY += 8;
	}
	WaitClickToContinue(120, 160);
	if (title != SHOW_ONLY && inserted) {
		seekPos = lseek(fd, 0L, 0);
		n = sizeof(table);
		write(fd, table, n);
	}
}

int gHallOfFameFile = -1;	/* open while the Hall of Fame is shown */
