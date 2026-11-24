/*
 * cityinfo.c - the "City Information" screen of the travel menu
 * (module 2, 0x11782-0x11E1D): a three-column list of the known towns,
 * coloured by nation; clicking one shows its details.
 */
#include "pirates.h"

#define LIST_TOP		47	/* y of the first list row */
#define ROW_HEIGHT		9
#define INFO_X			152
#define INFO_Y			2

/* CSt#132 (CSTL_CITY_INFO_TITLES) */
#define TITLE_CITY_INFORMATION	0	/* "City Information" */
#define TITLE_SELECT_CITY	1	/* "Select a city:" */

/* CSt#131 (CSTL_CITY_INFO_LINES) */
#define INFO_KNOWN		0	/* the details */
#define INFO_UNKNOWN		1	/* "%s / (no info)" */
#define INFO_FORTS		2	/* "  %s fort%s" */
#define INFO_GOLD		3	/* "  %u,000 gold" */

#define NUMBER_WORDS_PLURAL	0	/* CSt#15: "s" */

/* SelectCityFromList */
#define SELECT_PENDING		(-2)	/* nothing chosen yet */
#define SELECT_CONTINUE		(-1)	/* the Continue button */

/* x of the three list columns, and the right edge of the last */
static int gCityListColumnX[4] = { 2, 104, 206, 308 };

/* text colour per nation: Spain in colour 0 (the light blue of the screen) */
static int gCityListNationColors[5] = { 0, COLOR_RED, COLOR_BLUE, COLOR_GREEN, COLOR_TEXT };

extern char *DrawCString();

/*
 * The screen: lists all towns (unknown ones in the plain text colour) and
 * shows ShowCityInfo for each one clicked, until the Continue button.
 */
CityInformationScreen()
{
	Rect frame;
	Rect listRect;
	Rect buttonRect;
	char title[64];
	int done;
	BitMap saveBits;
	BitMap *savePtr;
	register int i;
	register City *city;

	done = 0;
	FillScreenColor(gScreenBits.baseAddr, 0);
	frame = gThePort->portRect;
	InsetRect(&frame, 0, 2);
	frame.top += 18;
	FillRectColor(&frame, gThePort->bkColor);
	DrawWindowFrame(&frame, COLOR_TEXT);
	InsetRect(&frame, 5, 5);
	SetOrigin(-frame.left, -frame.top);
	MoveTo(2, 18);
	FormatIndString(title, CSTL_CITY_INFO_TITLES, TITLE_CITY_INFORMATION);
	DrawCString(title);
	MoveTo(2, 36);
	FormatIndString(title, CSTL_CITY_INFO_TITLES, TITLE_SELECT_CITY);
	DrawCString(title);
	buttonRect.left = 206;
	buttonRect.right = buttonRect.left + 76;
	buttonRect.top = 14;
	buttonRect.bottom = buttonRect.top + 16;
	ShowSingleButton(&buttonRect, CSTR_CONTINUE);
	for (i = 0, city = gCityData.cities; i < gTownCount; i++, city++) {
		MoveTo(gCityListColumnX[i % 3], i / 3 * ROW_HEIGHT + 53);
		if (!(city->flags & CITY_KNOWN))
			gThePort->fgColor = COLOR_TEXT;
		else
			gThePort->fgColor = gCityListNationColors[city->nation];
		DrawCString(city->name);
	}
	SetOrigin(0, 0);
	gThePort->fgColor = 0;
	listRect.left = 2;
	listRect.top = 46;
	listRect.right = 308;
	listRect.bottom = gTownCount / 3 * ROW_HEIGHT + listRect.top - 1;
	saveBits.bounds.top = 0;
	saveBits.bounds.left = 0;
	saveBits.bounds.right = frame.right - INFO_X;
	saveBits.bounds.bottom = 80;
	saveBits.rowBytes = (saveBits.bounds.right + 15 & ~15) >> 1;
	saveBits.baseAddr = (*gSpriteOffscreen)->baseAddr;
	savePtr = &saveBits;
	while (!done) {
		SetOrigin(-frame.left, -frame.top);
		i = SelectCityFromList(&listRect, gTownCount);
		SetOrigin(0, 0);
		if (i < 0)
			done = 1;
		else {
			SaveScreenBits(&savePtr, INFO_X, INFO_Y);
			ShowCityInfo(&gCityData.cities[i], INFO_X, INFO_Y);
			do
				GetNextEventHotkeys(EVERY_EVENT, &gEvent);
			while (gEvent.what != MOUSE_UP);
			RestoreScreenBits(&savePtr, INFO_X, INFO_Y);
		}
	}
	MaybeDisposeSingleButton();
}

/*
 * The town's details at (x, y) in a blue frame. Unknown town:
 * CSt#131[1] "(no info)". Known: CSt#131[0], formatted with the nation
 * colour (the %c code 16 + nation), the name, the nation, the forts line, soldiers, citizens, the
 * gold line and the prosperity word.
 */
ShowCityInfo(city, x, y)
register City *city;
int x, y;
{
	Handle text;
	Handle fortsLine;
	Handle goldLine;
	char line[96];
	char fmt[16];
	char plural[8];
	char word[8];

	fortsLine = 0;
	goldLine = 0;
	if (!(city->flags & CITY_KNOWN))
		text = FormatCString(FormatIndString(word, CSTL_CITY_INFO_LINES, INFO_UNKNOWN), city->name);
	else {
		if (city->forts)
			fortsLine = FormatCString(FormatIndString(fmt, CSTL_CITY_INFO_LINES, INFO_FORTS),
			    FormatIndString(word, CSTL_NUMBER_WORDS, city->forts),
			    city->forts == 1 ? (char *)0 : FormatIndString(plural, CSTL_NUMBER_WORDS, NUMBER_WORDS_PLURAL));
		if (city->gold1000)
			goldLine = FormatCString(FormatIndString(word, CSTL_CITY_INFO_LINES, INFO_GOLD),
			    city->gold1000);
		text = FormatCString(FormatIndString(line, CSTL_CITY_INFO_LINES, INFO_KNOWN),
		    city->nation + 16, city->name,
		    FormatIndString(word, CSTL_NATION_ADJ, city->nation),
		    fortsLine, city->soldiers10 * 10, city->citizens100 * 100, goldLine,
		    FormatIndString(fmt, CSTL_PROSPERITY, city->prosperity >> 6));
		if (fortsLine)
			DisposeHandle(fortsLine);
		if (goldLine)
			DisposeHandle(goldLine);
	}
	HLock(text);
	gNextFrameStyle = COLOR_BLUE;
	ShowTextWindow(x, y, *text);
	DisposeHandle(text);
}

/*
 * Tracks the mouse over the city list (count entries), highlighting the
 * entry under it. Returns the index of the entry released on, or
 * SELECT_CONTINUE when the Continue button was clicked.
 */
SelectCityFromList(listRect, count)
Rect *listRect;
int count;
{
	int item;
	int previous;
	int result;
	Point pt;
	Rect itemRect;
	EventRecord event;

	previous = count + 1;
	result = SELECT_PENDING;
	while (result == SELECT_PENDING) {
		GetNextEventHotkeys(EVERY_EVENT, &event);
		pt = event.where;
		LocalToGlobal(&pt);
		item = PtInRect(pt, listRect)
		    ? (pt.v - LIST_TOP) / ROW_HEIGHT * 3 + CityListColumnFromX(pt.h)
		    : count + 1;
		if (item != previous) {
			if (previous <= count) {
				GetCityListItemRect(&itemRect, previous);
				HideCursor();
				InvertRect(&itemRect);
				ShowCursor();
			}
			if (item <= count) {
				GetCityListItemRect(&itemRect, item);
				HideCursor();
				InvertRect(&itemRect);
				ShowCursor();
			}
		}
		previous = item;
		if (event.what == MOUSE_UP) {
			if (item <= count) {
				result = item;
				InvertRect(&itemRect);
			}
		} else if (event.what == MOUSE_DOWN && PtInSingleButton(pt) && TrackSingleButton(pt))
			result = SELECT_CONTINUE;
	}
	return result;
}

/* The rectangle of list entry index (three per row). */
GetCityListItemRect(r, index)
register Rect *r;
int index;
{
	r->left = gCityListColumnX[index % 3];
	r->top = index / 3 * ROW_HEIGHT + LIST_TOP;
	r->right = gCityListColumnX[index % 3 + 1] - 1;
	r->bottom = r->top + 7;
}

/* The list column (0-2) of an x coordinate. */
CityListColumnFromX(x)
register int x;
{
	register int i;
	register int *p;

	for (p = &gCityListColumnX[1], i = 0; x > *p++; i++)
		;
	return i;
}
