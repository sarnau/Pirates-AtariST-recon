/*
 * strbtn.c - text resources, string formatting and push buttons
 * (module 30, 0x26F10-0x27BA5).
 *
 * CStr resources hold one C string, CSt# resources a word count followed by
 * that many C strings.  ExpandFormatArgs is a small printf: the format is
 * copied into a handle and every %-conversion is replaced in place (Munger).
 * The buttons are a list of Button records that the dialogs set up with
 * SetButtonList and hit-test with FindAndTrackButton.
 */
#include "qdraw.h"
#include "event.h"
#include "strbtn.h"

#define RT_CSTR		0x43537472L	/* 'CStr' */
#define RT_CSTL		0x43537423L	/* 'CSt#' */
#define CSTL_RANKS	4		/* rank titles */


#define TEXT_COLOR	9
#define DIM_COLOR	7

/* the argument after a printf-style format, taken from the stack */
#define NEXTARG(ap, type)	(*(type *)(((ap) += sizeof(type)) - sizeof(type)))



extern GrafPort *gThePort;
extern unsigned char gNameListSel;	/* which CSt# of names: 0..3 */
extern int gMusicOn;			/* -1 on, 0 off (sound.s) */

extern Handle GetResource();
extern long Munger();
extern char *strcpy(), *strcat();
extern LoadResource(), HLock(), HUnlock(), HPurge(), HNoPurge(), DisposeHandle();
extern HandToHand(), PtrToHand(), HandAndHand(), PtrAndHand();
extern long GetHandleSize();
extern NumToString(), DrawText(), TextWidth(), ShowTextMenu(), ShowTextWindow();
extern MoveTo(), LineTo(), InsetRect(), FrameRect(), InvertRect(), FillRectColor();
extern PtInRect(), GetMouse(), WaitMouseUp(), GetNextEvent(), AnimateScenes();
extern HideCursor(), ShowCursor(), CopyBits(), QuitToDesktop(), QuitGame();

static int gButtonCount = 0;
static Button gSingleButton;	/* the one-button dialogs' button */
static Button *gButtonList;

Handle GetCStr();

/* The CStr resource id, loaded. */
Handle
GetCStr(id)
int id;
{
	Handle h;

	h = GetResource(RT_CSTR, id);
	if (!*h)
		LoadResource(h);
	return h;
}

/*
 * Copies string index of the CSt# list listId into buf and returns buf;
 * buf = "" and NULL when the list or the string does not exist.
 */
char *
FormatIndString(buf, listId, index)
char *buf;
int listId;
register int index;
{
	Handle res;
	int count;
	register char *s;

	if (!(res = GetResource(RT_CSTL, listId))) {
fail:
		*buf = 0;
		return 0;
	}
	if (!*res)
		LoadResource(res);
	count = *(int *)*res;
	if (index < 0 || index >= count)
		goto fail;
	s = *res + 2;
	while (index--)
		while (*s++)
			;
	strcpy(buf, s);
	return buf;
}

/* Draws s at the pen. */
DrawCString(s)
char *s;
{
	DrawText(gThePort, s, strlen(s));
}

/*
 * The name of captain id: bit 7 clear, "<rank> <name>" with the rank from
 * bits 0-2 and the name index from bits 3-6 in the current name list; bit 7
 * set, a name from the next list.
 */
FormatCaptainName(id, buf)
int id;
char *buf;
{
	if (id & 0x80)
		FormatIndString(buf, gNameListSel + 1 & 3, (id & 0x7F) >> 3);
	else {
		FormatIndString(buf, CSTL_RANKS, (id & 7) + 2);
		strcat(buf, " ");
		FormatIndString(buf + strlen(buf), gNameListSel, id >> 3);
	}
}

/* Appends the string in src to the string in dst. */
AppendHandleToString(dst, src)
Handle dst, src;
{
	long size;

	size = GetHandleSize(dst);
	if (size)
		SetHandleSize(dst, size - 1);
	HandAndHand(src, dst);
}

/* Appends s to the string in h. */
AppendCStringToHandle(h, s)
Handle h;
char *s;
{
	long size;

	size = GetHandleSize(h);
	if (size)
		SetHandleSize(h, size - 1);
	PtrAndHand(s, h, (long)strlen(s) + 1);
}

/* A new handle: the format string in format with its arguments expanded. */
Handle
FormatHandle(format, args)
Handle format;
int args;
{
	Handle result;
	register char *ap;

	result = format;
	HandToHand(&result);
	HLock(format);
	ap = (char *)&args;
	ExpandFormatArgs(result, *format, ap);
	HUnlock(format);
	return result;
}

/* A new handle: format with its arguments expanded. */
Handle
FormatCString(format, args)
char *format;
int args;
{
	Handle result;
	register char *ap;

	PtrToHand(format, &result, (long)strlen(format) + 1);
	ap = (char *)&args;
	ExpandFormatArgs(result, format, ap);
	return result;
}

/*
 * Replaces each conversion of format (already copied into dst) by its
 * argument from args:
 *	%s string	%d int		%u unsigned	%l long
 *	%h handle	%n captain id	%c char		%% a '%'
 * %d / %u of 0 followed by '0' are deleted.  An unknown conversion stays in
 * dst; Munger then meets it first for the next one and loops for ever.
 */
ExpandFormatArgs(dst, format, args)
Handle dst;
register char *format, *args;
{
	long pos;
	long num;
	char *str;
	Handle h;
	char buf[256];
	char conv;

	pos = 0;
	for (;;) {
		while (*format && *format != '%')
			format++;
		if (!*format++)
			return;
		switch (conv = *format++) {
		case 's':
			if (!(str = NEXTARG(args, char *)))
				pos = Munger(dst, pos, "%s", 2L, (char *)-1L, 0L);
			else
				pos = Munger(dst, pos, "%s", 2L, str, (long)strlen(str));
			break;
		case 'd':
			num = NEXTARG(args, int);
			if (!num && *format == '0')
				pos = Munger(dst, pos, "%d", 2L, (char *)-1L, 0L);
			else {
				NumToString(num, buf);
				pos = Munger(dst, pos, "%d", 2L, buf, (long)strlen(buf));
			}
			break;
		case 'u':
			num = NEXTARG(args, unsigned);
			if (!num && *format == '0')
				pos = Munger(dst, pos, "%u", 2L, (char *)-1L, 0L);
			else {
				NumToString(num, buf);
				pos = Munger(dst, pos, "%u", 2L, buf, (long)strlen(buf));
			}
			break;
		case 'l':
			NumToString(NEXTARG(args, long), buf);
			pos = Munger(dst, pos, "%l", 2L, buf, (long)strlen(buf));
			break;
		case 'h':
			if (!(h = NEXTARG(args, Handle)) || !*h)
				pos = Munger(dst, pos, "%h", 2L, (char *)-1L, 0L);
			else {
				HLock(h);
				pos = Munger(dst, pos, "%h", 2L, *h, (long)strlen(*h));
				HUnlock(h);
			}
			break;
		case 'n':
			FormatCaptainName(NEXTARG(args, int), buf);
			pos = Munger(dst, pos, "%n", 2L, buf, (long)strlen(buf));
			break;
		case 'c':
			buf[0] = NEXTARG(args, int);
			pos = Munger(dst, pos, "%c", 2L, buf, 1L);
			break;
		case '%':
			pos = Munger(dst, pos, "%%", 2L, "%", 1L);
			break;
		default:
			break;
		}
	}
}

/*
 * Shows CStr cstrId, formatted with the arguments, as a menu at (x, y);
 * returns the chosen line, or -1 when the CStr does not exist.
 */
ShowCStrMenuFormatted(x, y, cstrId, args)
int x, y, cstrId, args;
{
	Handle copy, h;
	int choice;
	register char *ap;

	if (!(h = GetCStr(cstrId)))
		return -1;
	copy = h;
	HandToHand(&copy);
	HLock(h);
	ap = (char *)&args;
	ExpandFormatArgs(copy, *h, ap);
	HUnlock(h);
	HLock(copy);
	choice = ShowTextMenu(x, y, *copy);
	DisposeHandle(copy);
	return choice;
}

/*
 * Shows CStr cstrId, formatted with the arguments, as a text window at
 * (x, y).  Returns -1 when the CStr does not exist (nothing otherwise).
 */
ShowCStrWindowFormatted(x, y, cstrId, args)
int x, y, cstrId, args;
{
	Handle copy, h;
	register char *ap;

	if (!(h = GetCStr(cstrId)))
		return -1;
	copy = h;
	HandToHand(&copy);
	HLock(h);
	ap = (char *)&args;
	ExpandFormatArgs(copy, *h, ap);
	HUnlock(h);
	HLock(copy);
	ShowTextWindow(x, y, *copy);
	DisposeHandle(copy);
}

/* A yes/no menu (CStr 144) around CStr id: 1 for the first line. */
ConfirmAction(id)
int id;
{
	return !ShowCStrMenuFormatted(80, 136, 144, GetCStr(id));
}

/*
 * GetNextEvent that also handles the global keys: Alternate-Q quits,
 * Alternate-M switches the music on or off.
 */
GetNextEventHotkeys(eventMask, theEvent)
int eventMask;
EventRecord *theEvent;
{
	register int key, got;

	AnimateScenes();
	if ((got = GetNextEvent(eventMask, theEvent)) && theEvent->what == KEY_DOWN) {
		key = theEvent->message & 0xFF;
		if ((key == 'Q' || key == 'q') && theEvent->modifiers & ALTERNATE_KEY) {
			QuitToDesktop();
			QuitGame();
		} else if ((key == 'M' || key == 'm') && theEvent->modifiers & ALTERNATE_KEY)
			gMusicOn = gMusicOn == -1 ? 0 : -1;
	}
	return got;
}

/* Copies the screen at (h, v) into the bitmap *bits. */
SaveScreenBits(bits, h, v)
BitMap **bits;
int h, v;
{
	HideCursor();
	CopyBits(gThePort, h, v, *bits, 0, 0, (*bits)->bounds.right, (*bits)->bounds.bottom);
	ShowCursor();
}

/* Copies the bitmap *bits back to the screen at (h, v). */
RestoreScreenBits(bits, h, v)
BitMap **bits;
int h, v;
{
	HideCursor();
	CopyBits(*bits, 0, 0, gThePort, h, v, (*bits)->bounds.right, (*bits)->bounds.bottom);
	ShowCursor();
}

/* Loads resource (type, id) unless it is in memory. */
PreloadResource(type, id)
long type;
int id;
{
	Handle h;

	if ((h = GetResource(type, id)) && !*h)
		LoadResource(h);
}

/* Loads resource (type, id) and makes it unpurgeable. */
LoadResourceNoPurge(type, id)
long type;
int id;
{
	Handle h;

	AnimateScenes();
	if (h = GetResource(type, id)) {
		if (!*h)
			LoadResource(h);
		HNoPurge(h);
	}
}

/* Unlocks resource (type, id) and makes it purgeable. */
ReleaseResourceById(type, id)
long type;
int id;
{
	Handle h;

	if (h = GetResource(type, id)) {
		HUnlock(h);
		HPurge(h);
	}
}

/* Outlines r with the corners cut off. */
FrameRoundRect(r)
register Rect *r;
{
	MoveTo(r->left, r->top + 1);
	LineTo(r->left, r->bottom - 1);
	MoveTo(r->left + 1, r->bottom);
	LineTo(r->right - 1, r->bottom);
	MoveTo(r->right, r->bottom - 1);
	LineTo(r->right, r->top + 1);
	MoveTo(r->right - 1, r->top);
	LineTo(r->left + 1, r->top);
}

/* Sets up the single button in r with the title CStr titleId, and draws it. */
ShowSingleButton(r, titleId)
register Rect *r;
int titleId;
{
	Handle strH;

	if (strH = GetCStr(titleId))
		strcpy(gSingleButton.title, *strH);
	gSingleButton.rect = *r;
	gSingleButton.flags = BTN_DEFAULT;
	DrawButton(&gSingleButton);
}

PtInSingleButton(pt)
Point pt;
{
	return PtInRect(pt, &gSingleButton.rect);
}

TrackSingleButton(pt)
Point pt;
{
	return TrackButton(&gSingleButton, pt);
}

MaybeDisposeSingleButton()
{
}

/* Gives b new flags and redraws it. */
SetButtonHilite(b, flags)
register Button *b;
int flags;
{
	if (b->flags != flags) {
		if (b->flags == BTN_DEFAULT)
			InsetRect(&b->rect, -2, -2);
		else
			InsetRect(&b->rect, -1, -1);
		b->flags = flags;
		DrawButton(b);
	}
}

/*
 * Draws b: filled, with cut corners (a double frame for the default
 * button) and the title centred.  The frame insets the rect.
 */
DrawButton(b)
register Button *b;
{
	int width;
	int oldColor;
	register char *s;
	register Rect *r;

	s = b->title;
	r = &b->rect;
	if (!(b->flags & BTN_HIDDEN)) {
		oldColor = gThePort->fgColor;
		if (b->flags & BTN_DIMMED)
			gThePort->fgColor = DIM_COLOR;
		else
			gThePort->fgColor = TEXT_COLOR;
		FillRectColor(r, gThePort->bkColor);
		FrameRoundRect(r);
		if (b->flags & BTN_DEFAULT) {
			InsetRect(r, 1, 1);
			FrameRect(r);
		}
		InsetRect(r, 1, 1);
		width = TextWidth(s, 0, strlen(s));
		MoveTo(r->left + (r->right - r->left - width >> 1),
		    r->top + (r->bottom - r->top - 8 >> 1) + 7);
		DrawCString(s);
		gThePort->fgColor = oldColor;
	}
}

/* 1 if pt is in b and b is neither dimmed nor hidden. */
ButtonHit(b, pt)
Button *b;
Point pt;
{
	if (!(b->flags & BTN_DIMMED) && !(b->flags & BTN_HIDDEN) && PtInRect(pt, &b->rect))
		return 1;
	return 0;
}

/* Inverts b while the mouse is held on it; 1 if released inside. */
TrackButton(b, pt)
register Button *b;
Point pt;
{
	register char inside;

	InvertRect(&b->rect);
	inside = 1;
	while (WaitMouseUp()) {
		AnimateScenes();
		GetMouse(&pt);
		if (inside != PtInRect(pt, &b->rect)) {
			InvertRect(&b->rect);
			inside = !inside;
		}
	}
	if (inside)
		InvertRect(&b->rect);
	return inside;
}

GetButtonList(list)
Button **list;
{
	*list = gButtonList;
	return gButtonCount;
}

SetButtonList(list, count)
Button *list;
int count;
{
	gButtonCount = count;
	gButtonList = list;
}

ClearButtonList()
{
	gButtonCount = 0;
}

DrawButtonList()
{
	register int n;
	register Button *b;

	n = gButtonCount;
	b = gButtonList;
	while (n--)
		DrawButton(b++);
}

/* The id of the button clicked at pt and released inside, else -1. */
FindAndTrackButton(pt)
Point pt;
{
	register int n;
	register Button *b;

	n = gButtonCount;
	b = gButtonList;
	while (n--) {
		if (ButtonHit(b, pt)) {
			if (TrackButton(b, pt))
				return b->id;
			break;
		}
		b++;
	}
	return -1;
}
