/*
 * trade.c - the exchange screen (module 24, 0x2214E-0x234D9).
 *
 * Buying and selling with a merchant, dividing the cargo with another
 * party and taking plunder all use the same screen: two columns (yours and
 * the other side's) of gold, food (or men), goods, the second cargo and
 * cannon, with arrows to move one unit (or, on a click, as much as
 * possible) from one side to the other.
 *
 * amounts[] is the other side's stock (amounts[0] its gold, amounts[6] in
 * party mode the free hold), prices[] the price per unit in gold / 10
 * (prices[0] == 0 means free gold to take).
 */

#define TRADE_PARTY	(-1)	/* dividing with another party */
#define TRADE_LEAVE	2

#define CSTL_TRADE_LABELS	18
#define CSTL_DIVIDE_DESTINATIONS 29
#define CSTR_CONTINUE		67

#define ALL_EVENTS	0xFFFF
#define EV_MOUSEDOWN	1
#define EV_KEY		12

#define MAXGOLD10	65535L
#define CAP255(x)	((x) > 255 ? 255 : (x))
#define MIN(a, b)	((a) < (b) ? (a) : (b))

typedef struct {
	int left, top, right, bottom;
} Rect;

typedef struct {
	int h, v;
} Point;

typedef struct {
	char pad0[18];
	int fgColor;		/* +18 */
	int bkColor;		/* +20 */
	int mode;		/* +22 */
	char pad24[8];
} GrafPort;			/* 32 bytes */

typedef struct {
	int what;		/* +0 */
	long message;		/* +2 */
	long when;		/* +6 */
	Point where;		/* +10 */
	int modifiers;		/* +14 */
} EventRecord;

typedef struct {
	unsigned char x, y;
	unsigned crew;		/* +0x02 */
	unsigned char cannon;	/* +0x04 */
	unsigned char nation;	/* +0x05 */
	unsigned gold10;	/* +0x06 */
	unsigned char foodTons;	/* +0x08 */
	unsigned char goodsTons; /* +0x09 */
	unsigned char cargo2Tons; /* +0x0A */
	unsigned char unused0B;
	unsigned char foodLo;	/* +0x0C */
	unsigned char fleetPoints; /* +0x0D */
	unsigned char shipCount; /* +0x0E */
	unsigned char unused0F;
	unsigned char morale;	/* +0x10 */
	unsigned char unused11, unused12;
	unsigned char ships[8];	/* +0x13 */
	unsigned char spareShip; /* +0x1B */
} Party;

extern Party gParty;
extern GrafPort *gThePort;
extern EventRecord gEvent;
extern char gPlayerName[];
extern char **gCargo2Name;
extern char gTradePartyMode;
extern unsigned long gVblCount;

extern char *FormatIndString();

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
	DrawWindowFrame(&frame, 9);
	StopAnimsInRect(&frame);
	InsetRect(&frame, 5, 7);
	savedPort = gThePort;
	port = *savedPort;
	gThePort = &port;
	SetOrigin(-frame.left, -frame.top);
	gThePort->bkColor = 6;
	gThePort->mode = 1;
	DrawTradeScreen(mode, amounts, prices);
	TradeLoop(amounts, prices);
	SetOrigin(0, 0);
	gThePort = savedPort;
}

/* The arrow box of one row at x 137; lastLine also draws its bottom edge. */
DrawTradeArrows(line, arrow, lastLine)
int line, arrow, lastLine;
{
	gThePort->fgColor = 1;
	MoveTo(137, line * 8 + 9);
	DrawText(gThePort, gTradeArrowGlyphs[arrow], 2);
	if (lastLine) {
		MoveTo(137, (line + 1) * 8 + 9);
		DrawText(gThePort, gTradeArrowEdge, 2);
	}
	gThePort->fgColor = 9;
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
		FormatIndString(text, CSTL_DIVIDE_DESTINATIONS, 4);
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
		FormatIndString(text, CSTL_TRADE_LABELS, 0);
		DrawCString(text);
	}
	if (!gTradeNoFreeGold) {
		MoveTo(6, 9);
		NumToString(*amounts * 10L, text);
		DrawCString(text);
		FormatIndString(text, CSTL_TRADE_LABELS, 6);
		DrawCString(text);
		gold = gParty.gold10 + *amounts;
		if (gold > MAXGOLD10)
			gold = MAXGOLD10;
		gParty.gold10 = gold;
		*amounts = 0;
	}
	y = gTradeNoFreeGold ? 17 : 25;
	MoveTo(6, y);
	gThePort->fgColor = 5;
	FormatIndString(text, CSTL_TRADE_LABELS, 1);
	DrawCString(text);
	MoveTo(96, y);
	FormatIndString(text, CSTL_TRADE_LABELS, 8);
	DrawCString(text);
	if (hasPrices || gTradePartyMode) {
		MoveTo(190, y);
		DrawCString(text);
	}
	gThePort->fgColor = 2;
	FormatIndString(text, CSTL_TRADE_LABELS, gTradePartyMode ? 11 : 2);
	DrawTradeRowLabel(gTradeNoFreeGold ? 2 : 3, text, hasPrices, !gTradePartyMode);
	gThePort->fgColor = 1;
	FormatIndString(text, CSTL_TRADE_LABELS, 3);
	DrawTradeRowLabel(gTradeNoFreeGold ? 3 : 4, text, hasPrices, 1);
	gThePort->fgColor = 3;
	HLock(gCargo2Name);
	DrawTradeRowLabel(gTradeNoFreeGold ? 4 : 5, *gCargo2Name, hasPrices, 1);
	HUnlock(gCargo2Name);
	gThePort->fgColor = 9;
	FormatIndString(text, CSTL_TRADE_LABELS, 4);
	DrawTradeRowLabel(gTradeNoFreeGold ? 5 : 6, text, hasPrices, 0);
	if (gTradePartyMode) {
		gThePort->fgColor = 2;
		FormatIndString(text, CSTL_TRADE_LABELS, 2);
		DrawTradeRowLabel(6, text, hasPrices, 1);
		MoveTo(96, 65);
		FormatIndString(text, CSTL_TRADE_LABELS, 10);
		DrawCString(text);
		MoveTo(190, 65);
		DrawCString(text);
	}
	y = gTradePartyMode ? 76 : gTradeNoFreeGold ? 64 : 72;
	gThePort->fgColor = 4;
	MoveTo(6, y);
	FormatIndString(text, CSTL_TRADE_LABELS, 5);
	DrawCString(text);
	gThePort->fgColor = 9;
	MoveTo(140, y);
	FormatIndString(text, CSTL_TRADE_LABELS, 9);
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
		FormatIndString(word, CSTL_TRADE_LABELS, 9);
		DrawCString(word);
		MoveTo(190, line * 8 + 9);
		DrawCString(word);
	}
	if (priceColumn) {
		MoveTo(256, line * 8 + 9);
		FormatIndString(word, CSTL_TRADE_LABELS, 8);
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
	int have[6];		/* the player's side; [0] unused */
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

	otherGold = amounts[0];
	startFood = amounts[5];
	holdFree = gParty.fleetPoints * 10;
	holdFree -= have[2] = gParty.goodsTons;
	holdFree -= have[3] = gParty.cargo2Tons;
	holdFree -= have[4] = gParty.cannon >> 1;
	if (gTradePartyMode) {
		have[1] = gParty.crew;
		holdFree -= have[5] = gParty.foodTons;
	} else
		holdFree -= have[1] = gParty.foodTons;
	for (;;) {
		DrawTradeGold(gParty.gold10, otherGold);
		do {
			DrawTradeAllValues(have, amounts, prices, holdFree);
			for (;;) {
				repeatDelay = 20;
				GetNextEventHotkeys(ALL_EVENTS, &gEvent);
				where = gEvent.where;
				LocalToGlobal(&where);
				if (gEvent.what != EV_MOUSEDOWN && gEvent.what != EV_KEY)
					continue;
				if (gEvent.what == EV_MOUSEDOWN && PtInSingleButton(where)
				    && TrackSingleButton(where))
					goto done;
				TradeHitTest(&row, &dir);
				if (gEvent.what == EV_MOUSEDOWN) {
					while (WaitMouseUp()) {
						AnimateScenes();
						if (dir) {
							changed = 0;
							if (dir < 0 && gParty.gold10 >= prices[row]
							    && amounts[row] && holdFree > 0
							    && (row != 5 || amounts[5] > startFood)) {
								have[row]++;
								amounts[row]--;
								gParty.gold10 -= prices[row];
								otherGold += prices[row];
								holdFree--;
								if (gTradePartyMode)
									amounts[6]++;
								changed = 1;
							}
							if (dir > 0 && have[row] > 0
							    && otherGold >= prices[row]
							    && (!gTradePartyMode || amounts[6])) {
								have[row]--;
								amounts[row]++;
								if (prices[row]) {
									gold = gParty.gold10 + (unsigned)prices[row];
									if (gold > MAXGOLD10)
										gold = MAXGOLD10;
									gParty.gold10 = gold;
								}
								otherGold -= prices[row];
								holdFree++;
								if (gTradePartyMode)
									amounts[6]--;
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
			    && holdFree > 0 && (row != 5 || amounts[5] > startFood)) {
				n = MIN(holdFree, amounts[row]);
				m = prices[row] ? gParty.gold10 / prices[row] : n;
				k = MIN(m, n);
				have[row] += k;
				amounts[row] -= k;
				gParty.gold10 -= prices[row] * k;
				otherGold += prices[row] * k;
				holdFree -= k;
				if (gTradePartyMode)
					amounts[6] += k;
			}
			if (dir > 0 && have[row] > 0 && otherGold >= prices[row]
			    && (!gTradePartyMode || amounts[6])) {
				n = !gTradePartyMode ? have[row] : MIN(have[row], amounts[6]);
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
					amounts[6] -= k;
			}
		} while (gTradePartyMode);
	}
done:
	gParty.foodTons = CAP255(gTradePartyMode ? have[5] : have[1]);
	gParty.goodsTons = CAP255(have[2]);
	gParty.cargo2Tons = CAP255(have[3]);
	gParty.cannon = CAP255(have[4] * 2);
	if (gTradePartyMode)
		prices[6] = holdFree;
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
	if (prices && prices[0]) {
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
	have[4] <<= 1;
	amounts[4] <<= 1;
	for (i = 1; i < n; i++)
		DrawTradeRowValues(gTradeNoFreeGold ? i - 1 : i, have[i], amounts[i], prices);
	if (gTradePartyMode)
		DrawTradeRowValues(5, (have[5] << 8) / gParty.crew,
		    (amounts[5] << 8) / amounts[1], 0L);
	have[4] >>= 1;
	amounts[4] >>= 1;
	FormatSigned4(holdFree, text);
	n = gTradePartyMode ? 76 : gTradeNoFreeGold ? 64 : 72;
	MoveTo(104, n);
	DrawText(gThePort, text, 4);
	if (gTradePartyMode) {
		FormatSigned4(amounts[6], text);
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
		*p-- = 0xCA;		/* the font's blank digit */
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
		*p-- = 0xCA;
}
