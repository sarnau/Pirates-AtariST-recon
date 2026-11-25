/*
 * trade.c - the exchange screen (module 24, 0x2214E-0x234D9).
 *
 * Buying and selling with a merchant, dividing the cargo with another
 * party and taking plunder all use the same screen: two columns (yours and
 * the other side's) of gold, food (or men), goods, the second cargo and
 * cannon, with arrows to move one unit (or, on a click, as much as
 * possible) from one side to the other.
 *
 * amounts[] is the other side's stock by ROW_ (amounts[ROW_GOLD] its gold,
 * amounts[ROW_HOLD] in party mode the free hold), prices[] the price per unit
 * in gold / 10 (prices[ROW_GOLD] == 0 means free gold to take).
 */
#include "pirates.h"

#define MAXGOLD10	65535L
#define CAP255(x)	((x) > 255 ? 255 : (x))

/* the rows of amounts[], prices[] and have[]: ROW_GOLD .. ROW_CANNON, then */
#define ROW_PARTY_FOOD	5	/* party mode only */
#define ROW_HOLD	6	/* party mode: the other party's free hold */

/* CSt#18 (CSTL_TRADE_LABELS) */
#define TL_PRICE	0
#define TL_GOLD		1
#define TL_FOOD		2
#define TL_GOODS	3
#define TL_CANNON	4
#define TL_HOLD		5	/* "Space in hold: " */
#define TL_PLUNDERED	6	/* " gold pieces plundered!" */
#define TL_PIECES	8
#define TL_TONS		9
#define TL_DAYS		10
#define TL_MEN		11

#define DD_MAIN_PARTY	4	/* CSt#29 (by trade mode): "Main party" */

#define BLANK_DIGIT	0xCA	/* the font's blank digit */

extern char gTradePartyMode;

/* font characters 0xFC-0xFF: the boxed left / right arrow and its bottom edge */
static char gTradeArrowGlyphs[][2] = { 0xFC, 0xFD };
static char gTradeArrowEdge[2] = { 0xFE, 0xFF };

static char gTradeNoFreeGold;	/* no "gold pieces plundered" line */

/*
 * The exchange screen: window, then DrawTradeScreen and TradeLoop in a
 * private copy of the port with the origin at the window's inner corner.
 */
TradeScreen(mode, amounts, prices)
int mode;
unsigned *amounts;
int *prices;
{
	Rect frame;
	GrafPort *savedPort;
	GrafPort port;

	gTradePartyMode = mode == TRADE_PARTY;
	frame.left = 4;
	frame.top = 0;
	frame.right = 315;
	frame.bottom = 86;
	if (gTradePartyMode)
		frame.bottom += 21;
	else if (*prices != 0 || *amounts == 0)
		frame.bottom -= 6;
	FillRectColor(&frame, gThePort->bkColor);
	DrawWindowFrame(&frame, COLOR_TEXT);
	StopAnimsInRect(&frame);
	InsetRect(&frame, 5, 7);
	savedPort = gThePort;
	port = *savedPort;
	gThePort = &port;
	SetOrigin(-frame.left, -frame.top);
	gThePort->bkColor = COLOR_BACKGROUND;
	gThePort->mode = MODE_OPAQUE;
	DrawTradeScreen(mode, amounts, prices);
	TradeLoop(amounts, prices);
	SetOrigin(0, 0);
	gThePort = savedPort;
}

/* The arrow box of one row at x 137; lastLine also draws its bottom edge. */
DrawTradeArrows(line, arrow, lastLine)
int line, arrow, lastLine;
{
	gThePort->fgColor = COLOR_BLUE;
	MoveTo(137, line * 8 + 9);
	DrawText(gThePort, gTradeArrowGlyphs[arrow], 2);
	if (lastLine) {
		MoveTo(137, (line + 1) * 8 + 9);
		DrawText(gThePort, gTradeArrowEdge, 2);
	}
	gThePort->fgColor = COLOR_TEXT;
}

/*
 * Column titles, the free gold line (the gold is taken at once), the row
 * names, the hold line, the arrows and the button.
 */
DrawTradeScreen(mode, amounts, prices)
int mode;
unsigned *amounts;
int *prices;
{
	char hasPrices;
	char text[64];
	int row;
	unsigned long gold;
	Rect button;
	int y;

	hasPrices = 0;
	gTradeNoFreeGold = *prices || !*amounts || gTradePartyMode;
	y = gTradeNoFreeGold ? 9 : 17;
	MoveTo(64, y);
	if (gTradePartyMode) {
		FormatIndString(text, CSTL_DIVIDE_DESTINATIONS, DD_MAIN_PARTY);
		DrawCString(text);
		mode = TRADE_LEAVE;
	} else
		DrawCString(gPlayerName);
	MoveTo(166, y);
	FormatIndString(text, CSTL_DIVIDE_DESTINATIONS, mode);
	DrawCString(text);
	if (*prices) {
		hasPrices = 1;
		MoveTo(248, y);
		FormatIndString(text, CSTL_TRADE_LABELS, TL_PRICE);
		DrawCString(text);
	}
	if (!gTradeNoFreeGold) {
		MoveTo(6, 9);
		NumToString(*amounts * 10L, text);
		DrawCString(text);
		FormatIndString(text, CSTL_TRADE_LABELS, TL_PLUNDERED);
		DrawCString(text);
#if FIX_BUGS
		/* fix for bug 1.1 (original_game_bugs.md): add in long, so the cap works */
		gold = (unsigned long)gParty.gold10 + *amounts;
#else
		gold = gParty.gold10 + *amounts;
#endif
		if (gold > MAXGOLD10)
			gold = MAXGOLD10;
		gParty.gold10 = gold;
		*amounts = 0;
	}
	y = gTradeNoFreeGold ? 17 : 25;
	MoveTo(6, y);
	gThePort->fgColor = 5;		/* dark red in the town palette */
	FormatIndString(text, CSTL_TRADE_LABELS, TL_GOLD);
	DrawCString(text);
	MoveTo(96, y);
	FormatIndString(text, CSTL_TRADE_LABELS, TL_PIECES);
	DrawCString(text);
	if (hasPrices || gTradePartyMode) {
		MoveTo(190, y);
		DrawCString(text);
	}
	gThePort->fgColor = COLOR_GREEN;
	FormatIndString(text, CSTL_TRADE_LABELS, gTradePartyMode ? TL_MEN : TL_FOOD);
	DrawTradeRowLabel(gTradeNoFreeGold ? 2 : 3, text, hasPrices, !gTradePartyMode);
	gThePort->fgColor = COLOR_BLUE;
	FormatIndString(text, CSTL_TRADE_LABELS, TL_GOODS);
	DrawTradeRowLabel(gTradeNoFreeGold ? 3 : 4, text, hasPrices, 1);
	gThePort->fgColor = 3;		/* brown in the town palette */
	HLock(gCargo2Name);
	DrawTradeRowLabel(gTradeNoFreeGold ? 4 : 5, *gCargo2Name, hasPrices, 1);
	HUnlock(gCargo2Name);
	gThePort->fgColor = COLOR_TEXT;
	FormatIndString(text, CSTL_TRADE_LABELS, TL_CANNON);
	DrawTradeRowLabel(gTradeNoFreeGold ? 5 : 6, text, hasPrices, 0);
	if (gTradePartyMode) {
		gThePort->fgColor = COLOR_GREEN;
		FormatIndString(text, CSTL_TRADE_LABELS, TL_FOOD);
		DrawTradeRowLabel(6, text, hasPrices, 1);
		MoveTo(96, 65);
		FormatIndString(text, CSTL_TRADE_LABELS, TL_DAYS);
		DrawCString(text);
		MoveTo(190, 65);
		DrawCString(text);
	}
	y = gTradePartyMode ? 76 : gTradeNoFreeGold ? 64 : 72;
	gThePort->fgColor = COLOR_RED;
	MoveTo(6, y);
	FormatIndString(text, CSTL_TRADE_LABELS, TL_HOLD);
	DrawCString(text);
	gThePort->fgColor = COLOR_TEXT;
	MoveTo(140, y);
	FormatIndString(text, CSTL_TRADE_LABELS, TL_TONS);
	DrawCString(text);
	if (gTradePartyMode) {
		MoveTo(216, y);
		DrawCString(text);
	}
	for (row = 3; row <= 6; row++)
		DrawTradeArrows(gTradeNoFreeGold && !gTradePartyMode ? row - 1 : row,
		    0, row == 6);
	button.right = gTradePartyMode ? 280 : 296;
	button.left = button.right - 76;
	button.top = gTradePartyMode ? 79 : gTradeNoFreeGold ? 52 : 58;
	button.bottom = button.top + 14;
	ShowSingleButton(&button, CSTR_CONTINUE);
}

/* A row's name, with "tons" after both columns and "pieces" for the price. */
DrawTradeRowLabel(line, label, priceColumn, units)
int line;
char *label;
int priceColumn, units;
{
	char word[16];

	MoveTo(6, line * 8 + 9);
	DrawCString(label);
	if (units) {
		MoveTo(96, line * 8 + 9);
		FormatIndString(word, CSTL_TRADE_LABELS, TL_TONS);
		DrawCString(word);
		MoveTo(190, line * 8 + 9);
		DrawCString(word);
	}
	if (priceColumn) {
		MoveTo(256, line * 8 + 9);
		FormatIndString(word, CSTL_TRADE_LABELS, TL_PIECES);
		DrawCString(word);
	}
}

/*
 * The exchange: holding the mouse on an arrow moves one unit at a time
 * (faster and faster), a click moves as much as gold, stock and hold
 * allow. The button stores the result in gParty.
 */
TradeLoop(amounts, prices)
unsigned *amounts;
int *prices;
{
	int holdFree;
	int have[ROW_PARTY_FOOD + 1];	/* the player's side; [ROW_GOLD] unused */
	unsigned otherGold;
	int row;
	int dir;
	int repeatDelay;
	int changed;
	unsigned long until;
	Point where;
	unsigned long gold;
	unsigned startFood;
	int n;
	int m;
	int k;

	otherGold = amounts[ROW_GOLD];
	startFood = amounts[ROW_PARTY_FOOD];
	holdFree = gParty.fleetPoints * 10;
	holdFree -= have[ROW_GOODS] = gParty.goodsTons;
	holdFree -= have[ROW_CARGO2] = gParty.cargo2Tons;
	holdFree -= have[ROW_CANNON] = gParty.cannon >> 1;
	if (gTradePartyMode) {
		have[ROW_MEN] = gParty.crew;
		holdFree -= have[ROW_PARTY_FOOD] = gParty.foodTons;
	} else
		holdFree -= have[ROW_FOOD] = gParty.foodTons;
	for (;;) {
		DrawTradeGold(gParty.gold10, otherGold);
		do {
			DrawTradeAllValues(have, amounts, prices, holdFree);
			for (;;) {
				repeatDelay = 20;
				GetNextEventHotkeys(EVERY_EVENT, &gEvent);
				where = gEvent.where;
				LocalToGlobal(&where);
				if (gEvent.what != MOUSE_DOWN && gEvent.what != RIGHT_DOWN)
					continue;
				if (gEvent.what == MOUSE_DOWN && PtInSingleButton(where)
				    && TrackSingleButton(where))
					goto done;
				TradeHitTest(&row, &dir);
				if (gEvent.what == MOUSE_DOWN) {
					while (WaitMouseUp()) {
						AnimateScenes();
						if (dir) {
							changed = 0;
							if (dir < 0 && gParty.gold10 >= prices[row]
							    && amounts[row] && holdFree > 0
							    && (row != ROW_PARTY_FOOD || amounts[ROW_PARTY_FOOD] > startFood)) {
								have[row]++;
								amounts[row]--;
								gParty.gold10 -= prices[row];
								otherGold += prices[row];
								holdFree--;
								if (gTradePartyMode)
									amounts[ROW_HOLD]++;
								changed = 1;
							}
							if (dir > 0 && have[row] > 0
							    && otherGold >= prices[row]
							    && (!gTradePartyMode || amounts[ROW_HOLD])) {
								have[row]--;
								amounts[row]++;
								if (prices[row]) {
#if FIX_BUGS
									/* fix for bug 1.1 (original_game_bugs.md): the same add when selling */
									gold = (unsigned long)gParty.gold10 + (unsigned)prices[row];
#else
									gold = gParty.gold10 + (unsigned)prices[row];
#endif
									if (gold > MAXGOLD10)
										gold = MAXGOLD10;
									gParty.gold10 = gold;
								}
								otherGold -= prices[row];
								holdFree++;
								if (gTradePartyMode)
									amounts[ROW_HOLD]--;
								changed = 1;
							}
							if (changed) {
								if (!gTradePartyMode)
									DrawTradeGold(gParty.gold10, otherGold);
								DrawTradeAllValues(have, amounts, prices, holdFree);
							}
							if (repeatDelay)
								repeatDelay--;
							until = gVblCount + repeatDelay;
							while (gVblCount < until)
								AnimateScenes();
						}
					}
				} else if (dir)
					break;
			}
			/* a click: move as much as possible */
			if (dir < 0 && gParty.gold10 >= prices[row] && amounts[row]
			    && holdFree > 0 && (row != ROW_PARTY_FOOD || amounts[ROW_PARTY_FOOD] > startFood)) {
				n = MIN(holdFree, amounts[row]);
				m = prices[row] ? gParty.gold10 / prices[row] : n;
				k = MIN(m, n);
				have[row] += k;
				amounts[row] -= k;
				gParty.gold10 -= prices[row] * k;
				otherGold += prices[row] * k;
				holdFree -= k;
				if (gTradePartyMode)
					amounts[ROW_HOLD] += k;
			}
			if (dir > 0 && have[row] > 0 && otherGold >= prices[row]
			    && (!gTradePartyMode || amounts[ROW_HOLD])) {
				n = !gTradePartyMode ? have[row] : MIN(have[row], amounts[ROW_HOLD]);
				m = prices[row] ? otherGold / prices[row] : n;
				k = MIN(m, n);
				have[row] -= k;
				amounts[row] += k;
				if (prices[row]) {
					gold = gParty.gold10 + prices[row] * k;
					if (gold > MAXGOLD10)
						gold = MAXGOLD10;
					gParty.gold10 = gold;
				}
				otherGold -= prices[row] * k;
				holdFree += k;
				if (gTradePartyMode)
					amounts[ROW_HOLD] -= k;
			}
		} while (gTradePartyMode);
	}
done:
	gParty.foodTons = CAP255(gTradePartyMode ? have[ROW_PARTY_FOOD] : have[ROW_FOOD]);
	gParty.goodsTons = CAP255(have[ROW_GOODS]);
	gParty.cargo2Tons = CAP255(have[ROW_CARGO2]);
#if FIX_BUGS
	/*
	 * fix for quirk 3.10 (original_game_bugs.md): the screen moves cannon in
	 * pairs; keep the odd gun (gParty.cannon is not changed in the loop)
	 */
	gParty.cannon = CAP255(have[ROW_CANNON] * 2 + (gParty.cannon & 1));
#else
	gParty.cannon = CAP255(have[ROW_CANNON] * 2);
#endif
	if (gTradePartyMode)
		prices[ROW_HOLD] = holdFree;
	else
		*amounts = otherGold;
	MaybeDisposeSingleButton();
}

/*
 * The arrow under the mouse: *row 1-4 (party mode 2-5), *dir -1 on the
 * left half (take), +1 on the right (give); 0 and 0 when none.
 */
TradeHitTest(row, dir)
int *row, *dir;
{
	Point mouse;
	Rect arrow;
	register int r;

	GetMouse(&mouse);
	arrow.left = 138;
	arrow.right = arrow.left + 14;
	*dir = 0;
	*row = 0;
	for (r = 1; r < 5; r++) {
		arrow.top = (gTradeNoFreeGold && !gTradePartyMode ? r + 1 : r + 2) * 8 + 5;
		arrow.bottom = arrow.top + 6;
		if (PtInRect(mouse, &arrow)) {
			*row = gTradePartyMode ? r + 1 : r;
			if (mouse.h >= arrow.left + 8)
				*dir = 1;
			else
				*dir = -1;
			break;
		}
	}
}

/* The two gold amounts (in gold / 10, shown with a trailing 0). */
DrawTradeGold(playerGold, otherGold)
unsigned playerGold, otherGold;
{
	char text[6];
	int y;

	y = gTradeNoFreeGold ? 17 : 25;
	FormatUnsigned6(playerGold, text);
	MoveTo(46, y);
	DrawText(gThePort, text, 6);
	FormatUnsigned6(otherGold, text);
	MoveTo(140, y);
	DrawText(gThePort, text, 6);
}

/* The two stock numbers of a row, and the price if there are prices. */
DrawTradeRowValues(line, player, other, prices)
int line, player, other;
unsigned *prices;
{
	char text[8];

	FormatSigned4(player, text);
	MoveTo(62, (line + 2) * 8 + 9);
	DrawText(gThePort, text, 4);
	FormatSigned4(other, text);
	MoveTo(156, (line + 2) * 8 + 9);
	DrawText(gThePort, text, 4);
	if (prices && prices[ROW_GOLD]) {
		FormatSigned4(prices[line + 1] * 10, text);
		MoveTo(222, (line + 2) * 8 + 9);
		DrawText(gThePort, text, 4);
	}
}

/*
 * All rows (cannon counted in pairs internally, shown singly), in party
 * mode the food in days for each side, and the free hold.
 */
DrawTradeAllValues(have, amounts, prices, holdFree)
unsigned *have, *amounts, *prices;
int holdFree;
{
	char text[8];
	int n;
	register int i;

	n = gTradePartyMode ? 6 : 5;
#if FIX_BUGS
	/*
	 * fix for quirk 3.10 (original_game_bugs.md): show the odd gun
	 * TradeLoop keeps (the >>= 1 below drops it again)
	 */
	have[ROW_CANNON] = (have[ROW_CANNON] << 1) + (gParty.cannon & 1);
#else
	have[ROW_CANNON] <<= 1;
#endif
	amounts[ROW_CANNON] <<= 1;
	for (i = 1; i < n; i++)
		DrawTradeRowValues(gTradeNoFreeGold ? i - 1 : i, have[i], amounts[i], prices);
	if (gTradePartyMode)
		DrawTradeRowValues(5, (have[ROW_PARTY_FOOD] << 8) / gParty.crew,
		    (amounts[ROW_PARTY_FOOD] << 8) / amounts[ROW_MEN], 0L);
	have[ROW_CANNON] >>= 1;
	amounts[ROW_CANNON] >>= 1;
	FormatSigned4(holdFree, text);
	n = gTradePartyMode ? 76 : gTradeNoFreeGold ? 64 : 72;
	MoveTo(104, n);
	DrawText(gThePort, text, 4);
	if (gTradePartyMode) {
		FormatSigned4(amounts[ROW_HOLD], text);
		MoveTo(180, n);
		DrawText(gThePort, text, 4);
	}
}

/* n as 5 digits and a trailing 0, right-aligned in 6 characters. */
FormatUnsigned6(n, buf)
unsigned n;
char *buf;
{
	register char *p;

	p = buf + 5;
	*p-- = '0';
	while (n) {
		*p-- = n % 10 + '0';
		n /= 10;
	}
	while (p >= buf)
		*p-- = BLANK_DIGIT;
}

/* n (clamped to -999..9999) right-aligned in 4 characters. */
FormatSigned4(n, buf)
int n;
char *buf;
{
	int v;
	register char *p;

	p = buf + 3;
	v = n < 0 ? -n : n;
	if (n > 9999)
		v = 9999;
	else if (n < -999)
		v = 999;
	do {
		*p-- = v % 10 + '0';
		v /= 10;
	} while (v);
	if (n < 0)
		*p-- = '-';
	while (p >= buf)
		*p-- = BLANK_DIGIT;
}
