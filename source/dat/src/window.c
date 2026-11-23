/*
 * window.c - text windows and menus (module 12, 0x1A278-0x1AF0D).
 *
 * A text window is a framed box sized to its word-wrapped text.  Lines are
 * separated by CR; '$n' changes the pen colour.  Lines that start with a
 * space are the choices of a menu, which TrackMenuChoice lets the player
 * pick with the mouse; choices whose bit is set in gDisabledChoices are
 * greyed out and cannot be picked.
 */

typedef struct {
	int	left, top, right, bottom;
} Rect;

typedef struct {
	int	h, v;
} Point;

typedef struct {
	char	*baseAddr;
	int	rowBytes;
	Rect	bounds;
} BitMap;

typedef struct {
	BitMap	portBits;	/* +0 */
	Point	pnLoc;		/* +14 */
	int	fgColor;	/* +18 */
	int	bkColor;	/* +20 */
	int	mode;		/* +22 */
	Rect	portRect;	/* +24 */
} GrafPort;

typedef struct {
	int	what;
	long	message;
} EventRecord;

typedef char **Handle;

#define CR		'\r'
#define COLOUR_CODE	'$'

#define SCREEN_RIGHT	319
#define SCREEN_BOTTOM	199
#define MAX_TEXT_WIDTH	190	/* wider text is wrapped */

#define TEXT_COLOUR	9	/* normal text */
#define HILITE_COLOUR	4	/* the choice under the mouse */
#define CLICK_COLOUR	1	/* the choice clicked */
#define GREY_COLOUR	7	/* a disabled choice */

#define EVERY_EVENT	0xFFFF
#define EVT_MOUSE_DOWN	1
#define EVT_MOUSE_UP	2

#define CSTR_CLICK_CONTINUE 255
#define CLICK_WAIT_VBLS	420

extern GrafPort *gThePort;
extern BitMap **gSpriteOffscreen;
extern int gNextFrameStyle;	/* -1: a random frame colour */
extern int gWrapWidth;		/* wrap width for text without choices */
extern EventRecord gEvent;
extern unsigned long gVblCount;
extern unsigned XbiosRandom();
extern Handle GetCStr();

extern long gDisabledChoices;	/* commons.s: bit n greys out choice n */

/* ShowMenuHandle(x, y, GetCStr(cstrId)): the chosen line, -1 if no such CStr. */
ShowCStrMenu(x, y, cstrId)
int x, y, cstrId;
{
	Handle items;
	int choice;

	choice = -1;
	if (items = GetCStr(cstrId))
		choice = ShowMenuHandle(x, y, items);
	return choice;
}

/* Locks a text handle and runs ShowTextMenu on it. */
ShowMenuHandle(x, y, items)
int x, y;
Handle items;
{
	int choice;

	HLock(items);
	choice = ShowTextMenu(x, y, *items);
	HUnlock(items);
	return choice;
}

/* Draws a text window and lets the player pick one of its choice lines. */
ShowTextMenu(x, y, text)
int x, y;
char *text;
{
	int first;
	int choice;
	Rect content;

	first = DrawTextWindow(x, y, text, &content, 0L);
	choice = TrackMenuChoice(first, &content, 1);
	gDisabledChoices = 0;
	return choice;
}

/* The same with 16-pixel rows (each choice is two lines high). */
ShowTextMenuDoubleRows(x, y, text)
int x, y;
char *text;
{
	int first;
	int choice;
	Rect content;

	first = DrawTextWindow(x, y, text, &content, 0L);
	choice = TrackMenuChoice(first, &content, 2);
	gDisabledChoices = 0;
	return choice;
}

/* ShowTextWindowHandle(x, y, GetCStr(cstrId)) if the CStr exists. */
ShowCStrWindow(x, y, cstrId)
int x, y, cstrId;
{
	Handle text;

	if (text = GetCStr(cstrId))
		ShowTextWindowHandle(x, y, text);
}

/*
 * Draws a text window at (x, y) without input.  Returns nothing; callers
 * that use the value get DrawTextWindow's first choice line as a signed byte.
 */
ShowTextWindow(x, y, text)
int x, y;
char *text;
{
	(void)DrawTextWindow(x, y, text, 0L, 0L);
}

/* Locks a text handle and draws it as a text window. */
ShowTextWindowHandle(x, y, text)
int x, y;
Handle text;
{
	HLock(text);
	(void)DrawTextWindow(x, y, *text, 0L, 0L);
	HUnlock(text);
}

/* A random window frame colour 1..5 (3 is replaced by 1). */
RandomFrameStyle()
{
	int style;

	style = XbiosRandom() % 5 + 1;
	return style == 3 ? 1 : style;
}

/*
 * Word-wraps text into a box at (x, y); x == -1 centres it.  The box is
 * kept inside the 320 x 200 screen.  If saveBits is given, the screen under
 * the box is saved into it (in the sprite offscreen).  The box is filled,
 * framed in gNextFrameStyle (then reset to -1) and the lines drawn in
 * colour 9.  contentRect (optional) gets the box inset by (5, 7).
 * Returns the first choice line.
 */
DrawTextWindow(x, y, text, contentRect, saveBits)
int x, y;
char *text;
Rect *contentRect;
BitMap *saveBits;
{
	int lineCount;
	int firstChoice;
	int width;
	int w;
	int h;
	Rect box;

	width = WordWrapText(text, &lineCount, &firstChoice);
	w = width + 20;
	h = lineCount * 8 + 14;
	if (x == -1)
		x = 159 - (w >> 1);
	box.left = x;
	box.top = y;
	box.right = x + w - 1;
	box.bottom = y + h - 1;
	if (box.bottom > SCREEN_BOTTOM) {
		box.top -= box.bottom - SCREEN_BOTTOM;
		box.bottom = SCREEN_BOTTOM;
	}
	if (box.right > SCREEN_RIGHT) {
		box.left -= box.right - SCREEN_RIGHT;
		box.right = SCREEN_RIGHT;
	}
	if (saveBits) {
		saveBits->bounds.top = 0;
		saveBits->bounds.left = 0;
		saveBits->bounds.right = box.right + 1 - box.left;
		saveBits->bounds.bottom = box.bottom + 1 - box.top;
		saveBits->rowBytes = (saveBits->bounds.right + 15 & ~15) >> 1;
		saveBits->baseAddr = (*gSpriteOffscreen)->baseAddr;
		SaveScreenBits(&saveBits, box.left, box.top);
	}
	StopAnimsInRect(&box);
	FillRectColor(&box, gThePort->bkColor);
	DrawWindowFrame(&box,
	    gNextFrameStyle == -1 ? RandomFrameStyle() : gNextFrameStyle);
	gNextFrameStyle = -1;
	gThePort->fgColor = TEXT_COLOUR;
	DrawWrappedLines(&box, text, lineCount, firstChoice);
	if (contentRect) {
		InsetRect(&box, 5, 7);
		*contentRect = box;
	}
	return firstChoice;
}

/* TextWidth of text[firstByte .. firstByte + byteCount), skipping '$n' codes. */
TextWidthNoCodes(text, firstByte, byteCount)
char *text;
int firstByte;
register int byteCount;
{
	register int width = 0;
	register char *p = text + firstByte;
	register char *start;

	do {
		start = p;
		while (byteCount > 0 && *p != COLOUR_CODE) {
			p++;
			byteCount--;
		}
		width += TextWidth(start, 0, p - start);
		if (*p == COLOUR_CODE) {
			p++;
			byteCount--;
			if (*p >= '0' && *p <= '9') {
				p++;
				byteCount--;
			}
		}
	} while (byteCount > 0);
	return width;
}

/*
 * Measures the CR-separated lines (at most 24).  If the widest is wider
 * than 190 pixels the text is re-wrapped IN PLACE (spaces become CRs): all
 * of it at gWrapWidth if there are no choice lines, else only the lines
 * above the choices, at 1.5 x the widest choice line (116..190).
 * gWrapWidth is reset to 270.  Returns the widest line's width;
 * *lineCount = lines, *firstChoice = the first line that starts with a
 * space (choices are indented), -1 if none.
 */
WordWrapText(text, lineCount, firstChoice)
char *text;
int *lineCount, *firstChoice;
{
	int lineWidths[24];
	int maxWidth;
	int choiceLine;
	int wrapWidth;
	register int i, lines;
	register char *p, *start;

	maxWidth = 0;
	choiceLine = -1;
	lines = 0;
	p = text;
	while (*p) {
		start = p;
		if (choiceLine == -1 && *p == ' ')
			choiceLine = lines;
		while (*p && *p != CR)
			p++;
		lineWidths[lines] = TextWidthNoCodes(start, 0, p - start);
		lines++;
		if (*p == CR)
			p++;
	}
	for (i = 0; i < lines; i++)
		if (lineWidths[i] > maxWidth)
			maxWidth = lineWidths[i];
	if (maxWidth > MAX_TEXT_WIDTH) {
		if (choiceLine < 0) {
			wrapWidth = gWrapWidth;
			choiceLine = lines;
		} else {
			wrapWidth = 0;
			for (i = choiceLine; i < lines; i++)
				if (lineWidths[i] > wrapWidth)
					wrapWidth = lineWidths[i];
			wrapWidth = wrapWidth * 3 / 2;
			if (wrapWidth > MAX_TEXT_WIDTH)
				wrapWidth = MAX_TEXT_WIDTH;
			else if (wrapWidth < 116)
				wrapWidth = 116;
		}
		maxWidth = 0;
		p = text;
		for (i = 0; i < choiceLine; i++) {
			start = p;
			while (*p && *p != CR
			    && TextWidthNoCodes(start, 0, p - start) < wrapWidth)
				p++;
			while (*p && *p != ' ' && *p != CR)
				p--;
			if ((lineWidths[i] = TextWidthNoCodes(start, 0, p - start)) > maxWidth)
				maxWidth = lineWidths[i];
			if (!*p)
				break;
			if (*p == CR)
				p++;
			else {
				*p++ = CR;
				lines++;
				choiceLine++;
			}
		}
		while (*p) {
			start = p;
			while (*p && *p != CR)
				p++;
			if ((lineWidths[i] = TextWidthNoCodes(start, 0, p - start)) > maxWidth)
				maxWidth = lineWidths[i];
			if (*p == CR)
				p++;
			i++;
		}
	}
	*lineCount = lines;
	*firstChoice = choiceLine > lines ? -1 : choiceLine;
	gWrapWidth = 270;
	return maxWidth;
}

/* DrawWindowFrameEx(r, colour, 0). */
DrawWindowFrame(r, colour)
register Rect *r;
int colour;
{
	DrawWindowFrameEx(r, colour, 0);
}

/*
 * A window frame in colour around box: notched corners (4 pixels, 3 if
 * narrow), then four nested outlines (narrow: a thinner, stepped frame).
 */
DrawWindowFrameEx(box, colour, narrow)
register Rect *box;
int colour, narrow;
{
	Rect r;
	int savedColour;
	register int i, notch;

	savedColour = gThePort->fgColor;
	notch = narrow ? 3 : 4;

	/* top left */
	r.left = box->left;
	r.top = box->top;
	r.right = box->left + 5;
	r.bottom = box->top + notch + 1;
	FillRectColor(&r, colour);
	r.left = box->left + 4;
	r.top = box->top + notch;
	r.right = box->left + 6;
	r.bottom = box->top + notch + 2;
	FillRectColor(&r, colour);

	/* top right */
	r.left = box->right - 5;
	r.top = box->top;
	r.right = box->right;
	r.bottom = box->top + notch + 1;
	FillRectColor(&r, colour);
	r.left = box->right - 6;
	r.top = box->top + notch;
	r.right = box->right - 4;
	r.bottom = box->top + notch + 2;
	FillRectColor(&r, colour);

	/* bottom right */
	r.left = box->right - 5;
	r.top = box->bottom - notch - 1;
	r.right = box->right;
	r.bottom = box->bottom;
	FillRectColor(&r, colour);
	r.left = box->right - 6;
	r.top = box->bottom - notch - 2;
	r.right = box->right - 4;
	r.bottom = box->bottom - notch;
	FillRectColor(&r, colour);

	/* bottom left */
	r.left = box->left;
	r.top = box->bottom - notch - 1;
	r.right = box->left + 5;
	r.bottom = box->bottom;
	FillRectColor(&r, colour);
	r.left = box->left + 4;
	r.top = box->bottom - notch - 2;
	r.right = box->left + 6;
	r.bottom = box->bottom - notch;
	FillRectColor(&r, colour);

	gThePort->fgColor = colour;
	r = *box;
	if (!narrow) {
		for (i = 0; i < 3; i++) {
			FrameRect(&r);
			InsetRect(&r, 1, 1);
		}
		InsetRect(&r, 1, 1);
		FrameRect(&r);
	} else {
		FrameRect(&r);
		InsetRect(&r, 1, 1);
		FrameRect(&r);
		InsetRect(&r, 1, 0);
		FrameRect(&r);
		InsetRect(&r, 2, 2);
		FrameRect(&r);
	}
	gThePort->fgColor = savedColour;
}

/*
 * Draws lineCount lines of text inside box: line i at (10, 14 + 8 i) from
 * the box's corner.  '$n' sets the pen colour to n ($3 -> 0, $0 -> 9);
 * disabled choice lines are drawn in grey.
 */
DrawWrappedLines(box, text, lineCount, firstChoice)
Rect *box;
char *text;
int lineCount, firstChoice;
{
	register int line, colour;
	register char *p, *start;

	SetOrigin(-box->left, -box->top);
	for (line = 0, p = text; line < lineCount; line++, p++) {
		MoveTo(10, line * 8 + 14);
		if (line >= firstChoice && gDisabledChoices & 1 << line - firstChoice)
			gThePort->fgColor = GREY_COLOUR;
		do {
			start = p;
			while (*p && *p != COLOUR_CODE && *p != CR)
				p++;
			DrawText(gThePort, start, p - start);
			if (*p == COLOUR_CODE) {
				p++;
				if (*p >= '0' && *p <= '9') {
					colour = *p++ - '0';
					if (colour == 3)
						colour = 0;
					else if (colour == 0)
						colour = TEXT_COLOUR;
					gThePort->fgColor = colour;
				}
			}
		} while (*p && *p != CR);
		if (line >= firstChoice && gDisabledChoices & 1 << line - firstChoice)
			gThePort->fgColor = TEXT_COLOUR;
	}
	SetOrigin(0, 0);
}

/*
 * Lets the player pick a choice: rows of rowLines * 8 pixels from line
 * firstLine of rect.  The row under the mouse is hilited (colour 9 -> 4),
 * disabled rows are skipped; a click flashes the row (4 -> 1) and returns it.
 */
TrackMenuChoice(firstLine, rect, rowLines)
int firstLine;
register Rect *rect;
int rowLines;
{
	Point mouse;
	Rect hilite;
	register int choice = -1, last = -1, row, rowHeight;

	rowHeight = rowLines * 8;
	rect->top += firstLine * 8;
	FlushEvents(EVERY_EVENT, 0);
	hilite.left = rect->left + 4;
	hilite.right = rect->right - 4;
	while (choice == -1) {
		GetMouse(&mouse);
		if (PtInRect(mouse, rect))
			row = (mouse.v - (rect->top + 1)) / rowHeight;
		else
			row = -1;
		if (row != last) {
			if (last >= 0 && !(gDisabledChoices & 1 << last)) {
				hilite.top = last * rowHeight + rect->top + 1;
				hilite.bottom = hilite.top + rowHeight - 1;
				HideCursor();
				RecolorRect(&hilite, HILITE_COLOUR, TEXT_COLOUR);
				ShowCursor();
			}
			if (row >= 0 && !(gDisabledChoices & 1 << row)) {
				hilite.top = row * rowHeight + rect->top + 1;
				hilite.bottom = hilite.top + rowHeight - 1;
				HideCursor();
				RecolorRect(&hilite, TEXT_COLOUR, HILITE_COLOUR);
				ShowCursor();
			}
		}
		last = row;
		if (GetNextEventHotkeys(EVERY_EVENT, &gEvent) && gEvent.what == EVT_MOUSE_UP
		    && row >= 0 && !(gDisabledChoices & 1 << row)) {
			HideCursor();
			RecolorRect(&hilite, HILITE_COLOUR, CLICK_COLOUR);
			ShowCursor();
			choice = row;
		}
	}
	return choice;
}

/*
 * Waits up to 420 VBLs for a click (then for the release, animating).
 * Without a click it shows CStr 255 ("Click to continue...") at (h, v),
 * waits for a mouse-up, restores the screen and returns 1; else 0.
 */
WaitClickToContinue(h, v)
int h, v;
{
	Handle text;
	unsigned long deadline;
	BitMap saved;
	BitMap *savePtr;

	deadline = gVblCount + CLICK_WAIT_VBLS;
	savePtr = &saved;
	FlushEvents(EVERY_EVENT, 0);
	do {
		GetNextEventHotkeys(EVERY_EVENT, &gEvent);
		if (gEvent.what == EVT_MOUSE_DOWN) {
			while (WaitMouseUp())
				AnimateScenes();
			break;
		}
	} while (gVblCount < deadline);
	if (gEvent.what != EVT_MOUSE_DOWN && (text = GetCStr(CSTR_CLICK_CONTINUE))) {
		HLock(text);
		(void)DrawTextWindow(h, v, *text, 0L, savePtr);
		HUnlock(text);
		do
			GetNextEventHotkeys(EVERY_EVENT, &gEvent);
		while (gEvent.what != EVT_MOUSE_UP);
		RestoreScreenBits(&savePtr, h, v);
		return 1;
	}
	return 0;
}
