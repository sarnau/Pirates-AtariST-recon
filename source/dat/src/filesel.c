/*
 * filesel.c - the file selectors, disk prompts and alert boxes
 * (module 28, 0x24EF6-0x26883).
 *
 * The load and save selectors list the *.PIR files of the current directory
 * (sorted, with the description of each saved game for loading) and page
 * through them twelve at a time.  gDriveMode says where the game runs from:
 * 0 one floppy drive, 1 two floppy drives, 2 a hard disk.  The protection
 * (resprot.s) uses the disk prompts and file-name tables defined here.
 */
#include <osbind.h>
#include <ctype.h>
#include "pirates.h"
#include "strbtn.h"
#include "textedit.h"

#define LIST_ROWS	12		/* file names a list shows */
#define PAGE_ROWS	11		/* lines Page Up / Page Down move */
#define MAX_FILE_NAME	8		/* characters of a save file's name (8.3) */
#define WRITE_PROTECT	(-13)		/* GEMDOS error code */

/* the buttons of a file selector */
#define BTN_PAGE_UP	0
#define BTN_PAGE_DOWN	1
#define BTN_CANCEL	2
#define BTN_OK		3
#define NUM_BUTTONS	4

/* SetupFileDialogButtons modes */
#define DIALOG_LOAD	3
#define DIALOG_SAVE	4

/* AlertBox's buttons */
#define ALERT_LEFT	0	/* button0 */
#define ALERT_RIGHT	1	/* button1: the default */

#define CRITIC_RETRY	0x10000L	/* etv_critic: retry */

#define TITLE_COLOR	1

#define NFLOPS		0x4A6L		/* TOS variable _nflops */

typedef struct {
	char	d_reserved[21];
	char	d_attrib;
	int	d_time;
	int	d_date;
	long	d_size;
	char	d_fname[16];	/* +30 */
} DTA;			/* 46 bytes */

typedef struct sfe {
	char		name[15];	/* +0 */
	char		line1[45];	/* +15: the description up to the CR */
	char		line2[46];	/* +60: the rest */
	struct sfe	*prev;		/* +106 */
	struct sfe	*next;		/* +110 */
	int		number;		/* +114: 1 for the first */
} SaveFileEntry;		/* 116 bytes */

extern SaveFileEntry *ReadSaveFileInfo(), *ScanSaveFiles();

static char gSavePattern[] = "*.PIR";
static char *gDriveNames[] = { "A:", "B:" };
static char *gDiskNames[] = {
	"the Pirates! game disk A",
	"the Pirates! game disk B",
	"the disk that you booted from"
};
char *gResFileNames[] = { "APIRATES.REZ", "BPIRATES.REZ" };
#if COPY_PROTECTION		/* used by OpenResFile's key-disk check (resprot.s) */
char *gKeyDiskPrompt = "your original $7Pirates! key disk$3 (Disk A)";
char *gBackupDiskPrompt = "a $7backup copy$3 of Disk A";
char *gKeyDiskPromptArgs[] = { "$7A:", "$7B:" };
#endif
int gDriveMode = ONE_FLOPPY;
static char gRootPath[] = "\\";		/* not used */

/*
 * The load selector's frame, title, current directory, file list box
 * (listRect) and description box (infoRect).
 */
DrawLoadDialog(title, dialogRect, listRect, infoRect)
char *title;
Rect *dialogRect, *listRect, *infoRect;
{
	char dirPath[100];
	register int h;

	dialogRect->left = 15;
	dialogRect->top = 2;
	dialogRect->right = 304;
	dialogRect->bottom = 197;
	gThePort->fgColor = COLOR_TEXT;
	FillRectColor(dialogRect, gThePort->bkColor);
	DrawWindowFrame(dialogRect, COLOR_TEXT);
	InsetRect(dialogRect, 6, 6);
	h = dialogRect->left + 4;
	MoveTo(h, 14);
	gThePort->fgColor = TITLE_COLOR;
	DrawCString(title);
	gThePort->fgColor = COLOR_TEXT;
	MoveTo(h, 23);
	DrawCString("The current directory is");
	MoveTo(h, 31);
	GetCurrentDirPath(dirPath);
	DrawCString(dirPath);
	MoveTo(h, 40);
	DrawCString("Saved games in this directory");
	listRect->left = h;
	listRect->top = 43;
	listRect->right = h + 120;
	listRect->bottom = 141;
	FrameRect(listRect);
	MoveTo(h, 152);
	DrawCString("Game Information");
	infoRect->left = h;
	infoRect->top = 154;
	infoRect->right = dialogRect->right - 4;
	infoRect->bottom = 172;
	FrameRect(infoRect);
}

/*
 * The save selector's frame, title, current directory, file list box
 * (listRect) and name field (fieldRect, followed by ".PIR").
 */
DrawSaveDialog(title, dialogRect, listRect, fieldRect)
char *title;
Rect *dialogRect, *listRect, *fieldRect;
{
	char dirPath[100];
	register int h;

	dialogRect->left = 48;
	dialogRect->top = 2;
	dialogRect->right = 284;
	dialogRect->bottom = 193;
	gThePort->fgColor = COLOR_TEXT;
	FillRectColor(dialogRect, gThePort->bkColor);
	DrawWindowFrame(dialogRect, COLOR_TEXT);
	InsetRect(dialogRect, 6, 6);
	h = dialogRect->left + 4;
	MoveTo(h, 14);
	gThePort->fgColor = TITLE_COLOR;
	DrawCString(title);
	gThePort->fgColor = COLOR_TEXT;
	MoveTo(h, 23);
	DrawCString("The current directory is");
	MoveTo(h, 31);
	GetCurrentDirPath(dirPath);
	DrawCString(dirPath);
	MoveTo(h, 40);
	DrawCString("Saved games in this directory");
	listRect->left = h;
	listRect->top = 43;
	listRect->right = h + 120;
	listRect->bottom = 141;
	FrameRect(listRect);
	MoveTo(h, 152);
	DrawCString("Save File Name :");
	fieldRect->left = h;
	fieldRect->top = 154;
	fieldRect->right = h + 120;
	fieldRect->bottom = 168;
	FrameRect(fieldRect);
	fieldRect->right -= 32;
	MoveTo(fieldRect->right, fieldRect->bottom - 3);
	gThePort->fgColor = COLOR_DIM;
	DrawCString(".PIR");
	gThePort->fgColor = COLOR_TEXT;
}

/*
 * Page Up and Page Down right of the list, Cancel and Load (DIALOG_LOAD)
 * or Save at the bottom; makes them the button list with ids BTN_....
 */
SetupFileDialogButtons(b, dialogRect, listRect, mode)
register Button *b;
Rect *dialogRect, *listRect;
int mode;
{
	int id;

	strcpy(b[BTN_PAGE_UP].title, "Page Up");
	strcpy(b[BTN_PAGE_DOWN].title, "Page Down");
	strcpy(b[BTN_CANCEL].title, "Cancel");
	if (mode == DIALOG_LOAD)
		strcpy(b[BTN_OK].title, "Load");
	else
		strcpy(b[BTN_OK].title, "Save");
	b[BTN_PAGE_UP].rect.left = b[BTN_PAGE_DOWN].rect.left = b[BTN_OK].rect.left
	    = listRect->right + 6;
	b[BTN_PAGE_UP].rect.right = b[BTN_PAGE_DOWN].rect.right = b[BTN_OK].rect.right
	    = listRect->right + 84;
	b[BTN_CANCEL].rect.right = b[BTN_OK].rect.left - 6;
	b[BTN_CANCEL].rect.left = b[BTN_CANCEL].rect.right - 78;
	b[BTN_CANCEL].rect.bottom = b[BTN_OK].rect.bottom = dialogRect->bottom - 1;
	b[BTN_CANCEL].rect.top = b[BTN_OK].rect.top = b[BTN_CANCEL].rect.bottom - 16;
	b[BTN_PAGE_DOWN].rect.bottom = listRect->bottom;
	b[BTN_PAGE_DOWN].rect.top = listRect->bottom - 16;
	b[BTN_PAGE_UP].rect.top = listRect->top;
	b[BTN_PAGE_UP].rect.bottom = listRect->top + 16;
	SetButtonList(b, NUM_BUTTONS);
	for (id = 0; id < NUM_BUTTONS; id++, b++)
		b->id = id;
}

/* Clears the list box and draws up to twelve names from first on. */
DrawFileList(listRect, first)
Rect *listRect;
register SaveFileEntry *first;
{
	register int h, v, rows = LIST_ROWS;
	Rect box;

	box = *listRect;
	InsetRect(&box, 1, 1);
	FillRectColor(&box, gThePort->bkColor);
	h = box.left + 3;
	v = box.top + 7;
	while (rows-- && first) {
		MoveTo(h, v);
		DrawCString(first->name);
		v += 8;
		first = first->next;
	}
}

/* Clears the description box and draws the description of entry. */
DrawFileDescription(infoRect, entry)
Rect *infoRect;
SaveFileEntry *entry;
{
	register int h, v;
	Rect box;
	int savedFg;

	box = *infoRect;
	InsetRect(&box, 1, 1);
	FillRectColor(&box, gThePort->bkColor);
	h = box.left + 3;
	v = box.top + 7;
	if (entry) {
		savedFg = gThePort->fgColor;
		gThePort->fgColor = COLOR_HILITE;
		MoveTo(h, v);
		DrawCString(entry->line1);
		v += 8;
		MoveTo(h, v);
		DrawCString(entry->line2);
		gThePort->fgColor = savedFg;
	}
}

/* Shows item highlighted (on) or not, when it is on the page starting at top. */
HiliteFileListItem(r, item, top, on)
register Rect *r;
SaveFileEntry *item, *top;
register int on;
{
	register int topNum, itemNum, row;
	Rect rowRect;

	if (top) {
		topNum = top->number;
		itemNum = item->number;
		row = itemNum - topNum;
		if (topNum <= itemNum && row < LIST_ROWS) {
			rowRect.top = row * 8 + r->top + 2;
			rowRect.bottom = rowRect.top + 6;
			rowRect.left = r->left + 1;
			rowRect.right = r->right - 1;
			HideCursor();
			RecolorRect(&rowRect, on ? COLOR_TEXT : COLOR_HILITE, on ? COLOR_HILITE : COLOR_TEXT);
			ShowCursor();
		}
	}
}

/* A click in the list at where selects the file under it. */
FileListClick(where, r, selected, top, count, infoRect)
Point where;
register Rect *r;
SaveFileEntry **selected, *top;
int count;
Rect *infoRect;
{
	int selNum;
	int newNum;
	register int topNum, row;
	register SaveFileEntry *item;

	if (top) {
		topNum = top->number;
		selNum = (*selected)->number;
		row = where.v - (r->top + 2) >> 3;
		row = row > 0 ? row : 0;
		row = row < PAGE_ROWS ? row : PAGE_ROWS;
		if ((newNum = topNum + row) != selNum && newNum <= count) {
			HiliteFileListItem(r, *selected, top, 0);
			for (item = top; row--; )
				item = item->next;
			HiliteFileListItem(r, item, top, 1);
			DrawFileDescription(infoRect, item);
			*selected = item;
		}
	}
}

/*
 * Pages the list up (dir 0) or down by eleven names, dims Page Up and Page
 * Down at the ends, and redraws it; *top becomes the new first line.
 */
FileListPage(dir, listRect, buttons, top, selected, count, first)
int dir;
Rect *listRect;
Button *buttons;
SaveFileEntry **top, *selected;
int count;
register SaveFileEntry *first;
{
	int maxTop;
	register int newTop, cur;

	cur = (*top)->number;
	maxTop = count - PAGE_ROWS;
	newTop = dir == 0 ? cur - PAGE_ROWS : cur + PAGE_ROWS;
	if (newTop >= maxTop) {
		newTop = maxTop;
		SetButtonHilite(&buttons[BTN_PAGE_UP], 0);
		SetButtonHilite(&buttons[BTN_PAGE_DOWN], BTN_DIMMED);
	} else {
		if (newTop <= 1) {
			newTop = 1;
			SetButtonHilite(&buttons[BTN_PAGE_UP], BTN_DIMMED);
		} else
			SetButtonHilite(&buttons[BTN_PAGE_UP], 0);
		SetButtonHilite(&buttons[BTN_PAGE_DOWN], 0);
	}
	while (first->number != newTop)
		first = first->next;
	DrawFileList(listRect, first);
	if (selected)
		HiliteFileListItem(listRect, selected, first, 1);
	*top = first;
}

/*
 * A new list entry for the file of dta when it is a saved game ('mPir'),
 * with its description when withInfo is set; NULL otherwise.  The lengths
 * are not checked.
 */
SaveFileEntry *
ReadSaveFileInfo(dta, withInfo)
DTA *dta;
int withInfo;
{
	SaveFileEntry *sfe;
	int fh;
	int descLen;
	long tag;
	char desc[120];
	register int ok, n;
	register char *src, *dst;

	sfe = 0;
	ok = (fh = open(dta->d_fname, OPEN_READ)) >= 0;
	if (ok)
		ok = read(fh, &tag, sizeof(tag)) == sizeof(tag) && tag == SAVE_TAG;
	if (ok) {
		sfe = (SaveFileEntry *)NewPtr((long)sizeof(SaveFileEntry));
		if (sfe) {
			for (n = 0, dst = (char *)sfe; n < sizeof(SaveFileEntry); n++)
				*dst++ = 0;
			strcpy(sfe->name, dta->d_fname);
		}
		if (sfe && withInfo) {
			ok = read(fh, &descLen, sizeof(descLen)) == sizeof(descLen);
#if FIX_BUGS
			/*
			 * fix for bug 2.1 (original_game_bugs.md): the length must fit
			 * desc, and each line is cut to fit line1 / line2
			 */
			if (ok)
				ok = descLen >= 0 && descLen <= sizeof(desc)
				    && read(fh, desc, descLen) == descLen;
			if (ok) {
				src = desc;
				dst = sfe->line1;
				for (n = descLen; n > 0 && *src != '\r'; n--, src++)
					if (dst < sfe->line1 + sizeof(sfe->line1) - 1)
						*dst++ = *src;
				*dst = 0;
				if (n > 0) {
					src++;
					n--;
				}
				dst = sfe->line2;
				for (; n > 0; n--, src++)
					if (dst < sfe->line2 + sizeof(sfe->line2) - 1)
						*dst++ = *src;
				*dst = 0;
			}
#else
			if (ok)
				ok = read(fh, desc, descLen) == descLen;
			if (ok) {
				src = desc;
				dst = sfe->line1;
				n = descLen;
				while (n-- && *src != '\r')
					*dst++ = *src++;
				*dst = 0;
				if (n) {
					src++;
					n--;
				}
				dst = sfe->line2;
				while (n--)
					*dst++ = *src++;
				*dst = 0;
			}
#endif
		}
	}
	if (fh >= 0)
		close(fh);
	if (ok)
		return sfe;
	if (sfe)
		DisposePtr(sfe);
	return 0;
}

/* Frees every entry of a list. */
FreeFileList(first)
register SaveFileEntry *first;
{
	register SaveFileEntry *next;

	while (first) {
		next = first->next;
		DisposePtr(first);
		first = next;
	}
}

/* Inserts node into the list *head, sorted by name. */
InsertFileSorted(head, node)
SaveFileEntry **head;
register SaveFileEntry *node;
{
	register SaveFileEntry *p;

	if (!*head) {
		*head = node;
		return;
	}
	p = *head;
	for (;;) {
		if (strcmp(node->name, p->name) <= 0) {
			if (p->prev) {
				p->prev->next = node;
				node->prev = p->prev;
				p->prev = node;
				node->next = p;
				return;
			}
			p->prev = node;
			node->next = p;
			*head = node;
			return;
		}
		if (!p->next)
			break;
		p = p->next;
	}
	p->next = node;
	node->prev = p;
}

/*
 * The sorted, numbered list of the saved games here; *count = their number.
 *
 * Hand edit (source/tools/handedits.py): the original shares one test of d0
 * between Fsfirst and Fsnext,
 *	trap Fsfirst; X: move.l d0,d0; bne out; <body>; trap Fsnext; bra X
 * while the compiler tests again after Fsnext ("move.l d0,d0; beq body", 2
 * bytes more). No C form gives the shared test, so the build compiles this
 * module with cc -S, replaces the bottom test with "bra.s X" and assembles it.
 */
SaveFileEntry *
ScanSaveFiles(count, withInfo)
int *count;
int withInfo;
{
	SaveFileEntry *head;
	DTA dta;
	register int n;
	register SaveFileEntry *node;

	head = 0;
	n = 0;
	Fsetdta(&dta);
	if (!Fsfirst(gSavePattern, 0))
		for (;;) {
			if (node = ReadSaveFileInfo(&dta, withInfo))
				InsertFileSorted(&head, node);
			if (Fsnext())
				break;
		}
	for (node = head; node; node = node->next)
		node->number = ++n;
	*count = n;
	return head;
}

/* 1 if the file name exists. */
FileExists(name)
char *name;
{
	DTA dta;

	Fsetdta(&dta);
	return !Fsfirst(name, 0);
}

/*
 * The load selector: the saved games with their descriptions.  On Load,
 * reply->name is the chosen file and reply->good 1; on Cancel good is 0.
 */
LoadFileSelector(prompt, reply)
char *prompt;
SaveReply *reply;
{
	Rect dialogRect, listRect, infoRect;
	Button buttons[NUM_BUTTONS];
	int choice;
	int count;
	SaveFileEntry *first, *top, *selected;
	int savedFg;
	int wasHidden;

	choice = NO_BUTTON;
	savedFg = gThePort->fgColor;
	wasHidden = GetCursorLevel() < 0;
	if (wasHidden)
		ShowCursor();
	if (gDriveMode < HARD_DISK) {
		PromptInsertDisk("a disk with saved games", gDriveNames[gDriveMode]);
		if (gDriveMode != Dgetdrv())
			Dsetdrv(gDriveMode);
	}
	DrawLoadDialog(prompt, &dialogRect, &listRect, &infoRect);
	SetupFileDialogButtons(buttons, &dialogRect, &listRect, DIALOG_LOAD);
	first = top = selected = ScanSaveFiles(&count, 1);
	DrawFileList(&listRect, top);
	DrawFileDescription(&infoRect, selected);
	HiliteFileListItem(&listRect, selected, top, 1);
	if (count) {
		buttons[BTN_CANCEL].flags = 0;
		buttons[BTN_OK].flags = BTN_DEFAULT;
	} else {
		buttons[BTN_CANCEL].flags = BTN_DEFAULT;
		buttons[BTN_OK].flags = BTN_DIMMED;
	}
	buttons[BTN_PAGE_UP].flags = count > LIST_ROWS ? BTN_DIMMED : BTN_HIDDEN;
	buttons[BTN_PAGE_DOWN].flags = count > LIST_ROWS ? 0 : BTN_HIDDEN;
	DrawButtonList();
	FlushEvents(EVERY_EVENT, 0);
	while (choice < BTN_CANCEL) {
		while (choice == NO_BUTTON) {
			if (GetNextEventHotkeys(EVERY_EVENT, &gEvent)) {
				switch (gEvent.what) {
				case KEY_DOWN:
					if ((gEvent.message & CHAR_CODE_MASK) == '\r') {
						if (buttons[BTN_OK].flags == BTN_DEFAULT)
							choice = BTN_OK;
						else
							choice = BTN_CANCEL;
					}
					break;
				case MOUSE_DOWN:
					LocalToGlobal(&gEvent.where);
					if (PtInRect(gEvent.where, &listRect))
						FileListClick(gEvent.where, &listRect, &selected, top, count,
						    &infoRect);
					else
						choice = FindAndTrackButton(gEvent.where);
					break;
				}
			}
		}
		switch (choice) {
		case BTN_PAGE_UP:
		case BTN_PAGE_DOWN:
			FileListPage(choice, &listRect, buttons, &top, selected, count, first);
			choice = NO_BUTTON;
			break;
		case BTN_CANCEL:
			reply->good = 0;
			break;
		case BTN_OK:
			strcpy(reply->name, selected->name);
			reply->good = 1;
			break;
		}
	}
	ClearButtonList();
	FreeFileList(first);
	gThePort->fgColor = savedFg;
	if (wasHidden)
		HideCursor();
}

/*
 * The save selector: a name field with defaultName up to its '.' (which is
 * overwritten) and the saved games of the directory.  Names are upper case,
 * at most eight characters, without spaces.  On Save, reply->name is the
 * name + ".PIR" and good 1, unless an existing file is not to be replaced.
 */
SaveFileSelector(prompt, defaultName, reply)
char *prompt, *defaultName;
SaveReply *reply;
{
	Rect dialogRect, listRect, fieldRect;
	Button buttons[NUM_BUTTONS];
	int choice;
	int fileCount;
	int key;
	SaveFileEntry *fileList, *listPos;
	int savedFg;
	TEHandle hTE;
	char *dot;
	char alertText[60];
	int wasHidden;

	choice = NO_BUTTON;
	savedFg = gThePort->fgColor;
	wasHidden = GetCursorLevel() < 0;
	if (wasHidden)
		ShowCursor();
	if (gDriveMode < HARD_DISK) {
		PromptInsertDisk("a formatted disk", gDriveNames[gDriveMode]);
		if (gDriveMode != Dgetdrv())
			Dsetdrv(gDriveMode);
	}
	DrawSaveDialog(prompt, &dialogRect, &listRect, &fieldRect);
	SetupFileDialogButtons(buttons, &dialogRect, &listRect, DIALOG_SAVE);
	InsetRect(&fieldRect, 3, 3);
	hTE = TENew(&fieldRect);
	dot = strchr(defaultName, '.');
	if (dot)
		*dot = 0;
	TESetText(defaultName, (long)strlen(defaultName), hTE);
	TESetSelect(0, 50, hTE);
	TEUpdate(&fieldRect, hTE);
	TEActivate(hTE);
	fileList = listPos = ScanSaveFiles(&fileCount, 0);
	gThePort->fgColor = COLOR_DIM;
	DrawFileList(&listRect, listPos);
	gThePort->fgColor = COLOR_TEXT;
	if ((*hTE)->teLength) {
		buttons[BTN_CANCEL].flags = 0;
		buttons[BTN_OK].flags = BTN_DEFAULT;
	} else {
		buttons[BTN_CANCEL].flags = BTN_DEFAULT;
		buttons[BTN_OK].flags = BTN_DIMMED;
	}
	buttons[BTN_PAGE_UP].flags = fileCount > LIST_ROWS ? BTN_DIMMED : BTN_HIDDEN;
	buttons[BTN_PAGE_DOWN].flags = fileCount > LIST_ROWS ? 0 : BTN_HIDDEN;
	DrawButtonList();
	FlushEvents(EVERY_EVENT, 0);
	while (choice < BTN_CANCEL) {
		while (choice == NO_BUTTON) {
			TEIdle(hTE);
			if ((*hTE)->teLength == 0) {
				SetButtonHilite(&buttons[BTN_OK], BTN_DIMMED);
				SetButtonHilite(&buttons[BTN_CANCEL], BTN_DEFAULT);
			} else {
				SetButtonHilite(&buttons[BTN_OK], BTN_DEFAULT);
				SetButtonHilite(&buttons[BTN_CANCEL], 0);
			}
			if (GetNextEventHotkeys(EVERY_EVENT, &gEvent)) {
				switch (gEvent.what) {
				case KEY_DOWN:
					if ((key = gEvent.message & CHAR_CODE_MASK) == '\r') {
						if (buttons[BTN_OK].flags == BTN_DEFAULT)
							choice = BTN_OK;
						else
							choice = BTN_CANCEL;
					} else if ((*hTE)->teLength >= MAX_FILE_NAME && key >= ' '
					    && (*hTE)->selStart == (*hTE)->selEnd)
						SysBeep(5);
					else if (key != ' ') {
						if (isalpha(key) && islower(key))
							key = toupper(key);
						TEKey(key, hTE);
					}
					break;
				case MOUSE_DOWN:
					LocalToGlobal(&gEvent.where);
					if (PtInRect(gEvent.where, &fieldRect))
						TEClick(gEvent.where, (gEvent.modifiers & MOD_SHIFT) != 0, hTE);
					else
						choice = FindAndTrackButton(gEvent.where);
					break;
				}
			}
		}
		switch (choice) {
		case BTN_PAGE_UP:
		case BTN_PAGE_DOWN:
			gThePort->fgColor = COLOR_DIM;
			FileListPage(choice, &listRect, buttons, &listPos, (SaveFileEntry *)0, fileCount,
			    fileList);
			gThePort->fgColor = COLOR_TEXT;
			choice = NO_BUTTON;
			break;
		case BTN_CANCEL:
			reply->good = 0;
			break;
		case BTN_OK:
			strncpy(reply->name, *(*hTE)->hText, (*hTE)->teLength);
			reply->name[(*hTE)->teLength] = 0;
			strcat(reply->name, ".PIR");
			reply->good = 1;
			if (FileExists(reply->name)) {
				strcpy(alertText, "Replace existing ");
				strcat(alertText, reply->name);
				strcat(alertText, "?");
				ClearButtonList();
				if (AlertBox(15, 60, alertText, "Yes", "No"))	/* ALERT_RIGHT: No */
					choice = NO_BUTTON;
				SetButtonList(buttons, NUM_BUTTONS);
			}
			break;
		}
	}
	TEDeactivate(hTE);
	TEDispose(hTE);
	ClearButtonList();
	FreeFileList(fileList);
	gThePort->fgColor = savedFg;
	if (wasHidden)
		HideCursor();
}

/* buf = "X:\path\" of the current drive and directory. */
GetCurrentDirPath(buf)
char *buf;
{
	int drive;

	*buf++ = (drive = Dgetdrv()) + 'A';
	*buf++ = ':';
	Dgetpath(buf, drive + 1);
	buf += strlen(buf);
	*buf++ = '\\';
	*buf = 0;
}

/* "Please insert <what> into drive <drive>.  Click 'Continue' when ready." */
PromptInsertDisk(what, drive)
char *what, *drive;
{
	char str[256];

	CloseResFileHandles();
	strcpy(str, "Please insert $1");
	strcat(str, what);
	strcat(str, "$0 into drive $4");
	strcat(str, drive);
	strcat(str, "$0.  Click 'Continue' when ready.");
	AlertBox(20, 80, str, (char *)0, "Continue");
}

/*
 * A modal box at (h, v) with the wrapped text and one or two buttons:
 * button0 (id 0, left, none when NULL) and button1 (id 1, right, the
 * default).  The screen under it is saved and restored, the animations
 * pause and the caller's button list is kept.  Returns the button id
 * (Return = 1); a click outside the box beeps.
 */
AlertBox(h, v, text, button0, button1)
int h, v;
char *text, *button0, *button1;
{
	int width;
	int textWidth;
	int height;
	int lineCount;
	int lastLineWidth;
	Rect box;
	Button buttons[2];
	Button *savedList;
	int savedCount;
	int result;
	int savedColor;
	BitMap save;
	BitMap *savePtr;
	char animsWas;
	int wasHidden;

	result = NO_BUTTON;
	savedColor = gThePort->fgColor;
	animsWas = gAnimsRunning;
	wasHidden = GetCursorLevel() < 0;
	SetCursor(&gCursors[CURSOR_ARROW]);
	if (wasHidden)
		ShowCursor();
	gAnimsRunning = 0;
	textWidth = WordWrapText(text, &lineCount, &lastLineWidth);
	textWidth = textWidth > 160 ? textWidth : 160;
	width = textWidth + 20;
	height = lineCount * 8 + 38;
	box.left = h;
	box.top = v;
	box.right = h + width;
	box.bottom = v + height;
	save.bounds.top = 0;
	save.bounds.left = 0;
	save.bounds.right = box.right + 1 - box.left;
	save.bounds.bottom = box.bottom + 1 - box.top;
	save.rowBytes = (save.bounds.right + 15 & ~15) >> 1;
	save.baseAddr = (*gSpriteOffscreen)->baseAddr;
	savePtr = &save;
	SaveScreenBits(&savePtr, box.left, box.top);
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box, COLOR_TEXT);
#if FIX_BUGS
	/* fix for bug 1.9 (original_game_bugs.md): all four arguments; lineCount = no choice lines */
	DrawWrappedLines(&box, text, lineCount, lineCount);
#else
	DrawWrappedLines(&box, text, lineCount);
#endif
	buttons[ALERT_LEFT].rect.bottom = buttons[ALERT_RIGHT].rect.bottom = box.bottom - 8;
	buttons[ALERT_LEFT].rect.top = buttons[ALERT_RIGHT].rect.top
	    = buttons[ALERT_LEFT].rect.bottom - 16;
	buttons[ALERT_LEFT].rect.left = box.left + 10;
	buttons[ALERT_LEFT].rect.right = buttons[ALERT_LEFT].rect.left + 78;
	buttons[ALERT_RIGHT].rect.right = box.right - 10;
	buttons[ALERT_RIGHT].rect.left = buttons[ALERT_RIGHT].rect.right - 78;
	strcpy(buttons[ALERT_RIGHT].title, button1);
	buttons[ALERT_RIGHT].flags = BTN_DEFAULT;
	buttons[ALERT_RIGHT].id = ALERT_RIGHT;
	if (button0) {
		strcpy(buttons[ALERT_LEFT].title, button0);
		buttons[ALERT_LEFT].id = ALERT_LEFT;
		buttons[ALERT_LEFT].flags = 0;
	} else
		buttons[ALERT_LEFT].flags = BTN_HIDDEN;
	savedCount = GetButtonList(&savedList);
	SetButtonList(buttons, 2);
	gThePort->fgColor = COLOR_TEXT;
	DrawButtonList();
	FlushEvents(EVERY_EVENT, 0);
	while (result == NO_BUTTON) {
		if (GetNextEventHotkeys(EVERY_EVENT, &gEvent)) {
			switch (gEvent.what) {
			case KEY_DOWN:
				if ((gEvent.message & CHAR_CODE_MASK) == '\r')
					result = ALERT_RIGHT;
				break;
			case MOUSE_DOWN:
				LocalToGlobal(&gEvent.where);
				if (PtInRect(gEvent.where, &box))
					result = FindAndTrackButton(gEvent.where);
				else
					SysBeep(1);
				break;
			}
		}
	}
	gThePort->fgColor = savedColor;
	ClearButtonList();
	SetButtonList(savedList, savedCount);
	RestoreScreenBits(&savePtr, box.left, box.top);
	gAnimsRunning = animsWas;
	if (wasHidden)
		HideCursor();
	return result;
}

/* Sets gDriveMode at start-up from the current drive and _nflops. */
DetectDriveMode()
{
	int nflops;

	nflops = peekw(NFLOPS);
	if (Dgetdrv() > 1)
		gDriveMode = HARD_DISK;
	else if (nflops == 2)
		gDriveMode = TWO_FLOPPIES;
}

/* 1 when the game runs from floppies. */
IsFloppyMode()
{
	return gDriveMode < HARD_DISK;
}

/*
 * Waits until the resource file fileIndex exists (RES_FILE_BOOT: file A on
 * the boot disk), asking for the disk, or on a hard disk explaining and
 * quitting.
 */
OpenResFileWithDiskPrompt(fileIndex)
int fileIndex;
{
	int drive;
	int resNo;
	char *resName;
	char msg[256];

	resNo = fileIndex == RES_FILE_BOOT ? RES_FILE_A : fileIndex;
	resName = gResFileNames[resNo];
	for (;;) {
		if (FileExists(resName))
			return;
		if (gDriveMode == HARD_DISK) {
			strcpy(msg, "Can't open the resource file $1");
			strcat(msg, resName);
			strcat(msg, "$0 on the hard disk. Copy it from the original game disk to the same hard disk folder as PIRATES.PRG");
			ClearScreen();
			AlertBox(10, 20, msg, (char *)0, "Quit");
			QuitToDesktop();
			exit(1);
		} else if (gDriveMode == TWO_FLOPPIES && resNo != Dgetdrv())
			Dsetdrv(resNo);
		else {
			drive = gDriveMode == ONE_FLOPPY ? 0 : resNo;
			if (drive != Dgetdrv())
				Dsetdrv(drive);
			PromptInsertDisk(gDiskNames[fileIndex], gDriveNames[drive]);
		}
	}
}

/* msg in a framed box centred on the screen ("Saving game..."). */
ShowCenteredMessage(msg)
char *msg;
{
	Rect box;
	int width;

	width = TextWidth(msg, 0, strlen(msg)) + 20;
	box.top = 80;
	box.bottom = box.top + 22;
	box.left = 158 - width / 2;
	box.right = box.left + width;
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box, RandomFrameStyle());
	MoveTo(box.left + 10, box.bottom - 8);
	DrawCString(msg);
}

/*
 * The TOS critical-error handler (etv_critic): explains a write-protected
 * disk or a drive that does not respond, and asks for a retry.  GEMDOS is
 * not re-entrant, so the key polling of GetOSEvent is off meanwhile.
 */
long
DiskErrorAlert(err, drive)
int err, drive;
{
	static char writeProtected[] = "This disk is write protected. Make sure the write-protect tab is closed before continuing.";
	static char notResponding[] = "This drive is not responding. Be sure a formatted disk is in the drive before continuing.";
	char *text;

	text = err == WRITE_PROTECT ? writeProtected : notResponding;
	gGemdosKeyPoll = 0;
	AlertBox(10, 50, text, (char *)0, "Continue");
	gGemdosKeyPoll = 1;
	return CRITIC_RETRY;
}
