/*
 * monthly.c - the monthly world update (module 3, 0x11E1E-0x128BD): town
 * growth, conquests, diplomacy, town events, the evil Spaniards, the
 * treasure fleet and the silver train, and the date caption.
 * See analysis/game_rules.md for the rules.
 */
#include "town.h"

#define LOG_TOWN_CONQUERED	19
#define LOG_WAR_DECLARED	10
#define LOG_RELATION		17	/* + new relation: 16 war, 17 peace, 18 alliance */

#define EV_GARRISON_HALVED	11
#define EV_PROSPERITY		12
#define EV_EPIDEMIC		13
#define EV_NEW_GOVERNOR		14
#define EV_TREASURY_LOST	15

#define CSTR_DATE_FORMAT	85
#define CSTL_MONTHS		5

#define START_YEAR		1560

extern unsigned char gPortraitVariants[MAX_CITIES][4];
extern unsigned char gNationAlertTown[];
extern unsigned char gTreasureFleetRoutePos, gTreasureFleetTown;
extern unsigned char gSilverTrainRoutePos, gSilverTrainTown;
extern unsigned long gVblCount;
extern int gYearsInEra;
extern unsigned char gEra;
extern unsigned gPersonalGold10;
extern unsigned char gLand50Acres;
extern unsigned char gDiscontent;
extern char gFame;
extern Handle GetCStr();

/*
 * VerifyLoaderVectors_B (diskchk.s, 0x1F538): renamed, because the object
 * format keeps 15 characters of a name and VerifyLoaderVectors_A would be the
 * same symbol.
 */
#define VerifyLoaderVectors_B	VerifyVectorsB
extern Handle FormatHandle();


/*
 * Each month a quarter of the towns grow: prosperity, citizens, the
 * treasury and the garrison drift towards values set by each other.
 */
TownGrowth()
{
	register int i, v;
	register City *city;

	for (i = 0, city = gCityData.cities; i < gTownCount; i++, city++) {
		if (XbiosRandom() & 3)
			continue;
		city->prosperity += RANDOM(255 - city->prosperity) >> 5;
		v = RANDOM(city->prosperity);
		city->citizens100 += gMonth * 24 + v >> 8;
		v = v * city->citizens100 >> 9;
		if (city->nation == NATION_SPAIN)
			v >>= 1;
		city->gold1000 += v;
		v = (v + city->citizens100 >> 1) - city->soldiers10;
		if (v > 0 && city->soldiers10 < 255)
			city->soldiers10++;
		else if (v < 0 && city->soldiers10)
			city->soldiers10--;
	}
}

/*
 * A random town attacks another (not the mission's town while a mission
 * runs) of a nation it is at war with, when its garrison is more than
 * twice as large and the towns are less than 150 apart.
 */
TownConquest()
{
	register int i;
	register City *attacker, *target;

	attacker = &gCityData.cities[RANDOM(gTownCount)];
	while ((i = RANDOM(gTownCount)) == gMission.fromTown && gMission.type)
		;
	target = &gCityData.cities[i];
	if (gNationMatrix[attacker->nation][target->nation] == -1
	    && target->soldiers10 << 1 < attacker->soldiers10
	    && ABS(attacker->x - target->x) + ABS(attacker->y - target->y) < 150
	    && i != gCurrentCityIndex) {
		target->nation = attacker->nation;
		NewGovernor(target);
		AddLogEntry(LOG_TOWN_CONQUERED, i * 4 + attacker->nation);
	}
}

/*
 * Moves the relation of two random nations one step towards war or
 * alliance. A new war lowers your reputation with the first nation to at
 * most -3.
 */
DiplomacyEvent()
{
	int relation;
	int delta;
	int r;
	register int a, b;

	if ((r = RANDOM(gMainTables.diplomacyVolatility)) < 28) {
		a = r & 3;
		b = r >> 2 & 3;
		if (a == b)
			return 0;
		delta = (r >> 3 & 2) - 1;
		relation = gNationMatrix[a][b];
		if (relation == delta)
			return 0;
		relation += delta;
		gNationMatrix[a][b] = gNationMatrix[b][a] = relation;
		if (relation == 0 && delta == -1)
			return 0;
		AddLogEntry(relation + LOG_RELATION, r & 15);
		if (relation > 0) {
			AddLogEntry(LOG_WAR_DECLARED, a);
			if (gReputation[a] < -3)
				gReputation[a] = -3;
		}
	}
}

/*
 * A new governor: the town's attitude is reset, the daughter (unless
 * married) and the portrait variants are drawn again.
 */
NewGovernor(city)
register City *city;
{
	int index;
	unsigned char *variants;

	index = city - gCityData.cities;
	variants = gPortraitVariants[index];
	city->attitude = 0;
	if (!(city->daughter & 0x40))
		city->daughter = XbiosRandom() & 15;
	variants[0] = variants[1] = variants[2] = variants[3] = 0;
}

/*
 * An event in a random town: the garrison halves, prosperity, an epidemic,
 * a new governor or a lost treasury. The town becomes unknown again.
 */
TownEvent()
{
	int town;
	unsigned char event;
	register City *city;

	if ((town = XbiosRandom() & 63) < gTownCount) {
		city = &gCityData.cities[town];
		while ((event = (unsigned char)RANDOM(5) + EV_GARRISON_HALVED) == EV_NEW_GOVERNOR
		    && gMission.type && town == gMission.fromTown)
			;
		AddLogEntry(event, town);
		city->flags &= 0x7F;		/* ~CITY_KNOWN */
		switch (event) {
		case EV_GARRISON_HALVED:
			city->soldiers10 >>= 1;
			break;
		case EV_NEW_GOVERNOR:
			NewGovernor(city);
			break;
		case EV_EPIDEMIC:
			city->soldiers10 >>= 1;
			city->citizens100 >>= 1;
			break;
		case EV_PROSPERITY:
			if (city->prosperity >= 191)
				city->prosperity = 255;
			else
				city->prosperity += 64;
			if (city->gold1000 >= 243)
				city->gold1000 = 255;
			else
				city->gold1000 += 12;
			break;
		case EV_TREASURY_LOST:
			city->gold1000 = 0;
			city->prosperity -= city->prosperity >> 2;
			break;
		}
	}
}

/*
 * Each active evil Spaniard moves to the best town of his nation without
 * a villain within a random radius: far from where you raised the alarm,
 * friendly, and with a large garrison for its gold.
 * BUG: (gold1000 - soldiers10) is shifted unsigned, so a town with more
 * soldiers than gold scores about -8400 and is never chosen.
 */
MoveVillains()
{
	int bestScore;
	int bestTown;
	int dist;
	register int i, t, r;
	register City *city, *ref;
	register Villain *v;

	for (i = 0, v = gVillains; i < 4; i++, v++) {
		if (!v->nationPlus1)
			continue;
		{
			bestScore = -999;
			bestTown = v->town;
			for (t = 0, city = gCityData.cities; t < gTownCount; t++, city++) {
				if (v->nationPlus1 - 1 != city->nation || city->villainPresent)
					continue;
				{
					ref = &gCityData.cities[v->town & 63];
					dist = ABS(city->x - ref->x) + ABS(city->y - ref->y);
					r = RANDOM(gDifficulty + 5);
					if (r * r > dist) {
						r = -city->attitude * 4;
						r += city->gold1000 - city->soldiers10 >> 3;
						ref = &gCityData.cities[gNationAlertTown[v->nationPlus1 - 1]];
						r -= ABS(city->x - ref->x) + ABS(city->y - ref->y);
						r += 255;
						r = -r;
						if (r > bestScore) {
							bestScore = r;
							bestTown = t;
						}
					}
				}
			}
			if ((v->town & 63) != bestTown) {
				for (t = 3; t >= 0; t--)
					v->trail[t] = v->trail[t - 1];
				v->town = bestTown;
				gCityData.cities[v->trail[0] & 63].villainPresent = 0;
				gCityData.cities[v->town & 63].villainPresent = 1;
			}
		}
	}
}

/*
 * Moves the treasure fleet or the silver train one or two stops on along
 * its route, skipping towns that are not Spanish. The town reached gains
 * 10 prosperity; the treasure fleet takes three quarters of its gold.
 * *pos = the stop, *town = the town or -1 at the end of the route.
 */
AdvanceTreasureRoute(pos, town, route, step)
unsigned char *pos, *town;
char *route;
int step;
{
	int stop;
	int townIdx;
	register City *city;

	do {
		stop = step + (XbiosRandom() & 1) + 1;
		*pos = stop;
		if (stop >= 15) {
			townIdx = -1;
			break;
		}
		townIdx = route[stop];
		city = &gCityData.cities[townIdx];
		if (city->nation != NATION_SPAIN)
			step++;
	} while (city->nation != NATION_SPAIN && townIdx != -1);
	if (townIdx != -1) {
		if (city->prosperity >= 245)
			city->prosperity = 255;
		else
			city->prosperity += 10;
		if (pos == &gTreasureFleetRoutePos)
			city->gold1000 /= 4;
	}
	*town = townIdx;
}

/*
 * The monthly update, with the date shown in a caption box at
 * (boxX, boxY) for at least 60 VBLs.
 */
MonthlyUpdate(boxX, boxY)
int boxX, boxY;
{
	Handle h;
	char monthName[16];
	unsigned long endVbl;
	register int i;

	endVbl = gVblCount + 60;
	VerifyLoaderVectors_B();
	h = FormatHandle(GetCStr(CSTR_DATE_FORMAT),
	    FormatIndString(monthName, CSTL_MONTHS, gMonth % 12),
	    gYearsInEra + (gMonth / 12 + gEra * 20 + START_YEAR));
	HLock(h);
	DrawCaptionBox(*h, boxX, boxY);
	DisposeHandle(h);
	gPersonalGold10 += gLand50Acres >> 1;
	gDiscontent++;
	if (gParty.gold10 > 32767)
		gDiscontent++;
	gFame -= gFame >> 3;
	for (i = 0; i < 4; i++)
		if (gReputation[i] > 100)
			gReputation[i] = 100;
		else if (gReputation[i] < -100)
			gReputation[i] = -100;
	TownGrowth();
	TownConquest();
	DiplomacyEvent();
	TownEvent();
	MoveVillains();
	if (9 - (gEra & 1) == gMonth)
		i = -1;
	else
		i = gTreasureFleetRoutePos;
	AdvanceTreasureRoute(&gTreasureFleetRoutePos, &gTreasureFleetTown,
	    gCityData.treasureFleetRoute, i);
	if (3 - (gEra & 1) == gMonth)
		i = -1;
	else
		i = gSilverTrainRoutePos;
	AdvanceTreasureRoute(&gSilverTrainRoutePos, &gSilverTrainTown,
	    gCityData.silverTrainRoute, i);
	while (gVblCount < endVbl)
		AnimateScenes();
}

/* s centred in an 80 x 22 framed box at (x, y). */
DrawCaptionBox(s, x, y)
char *s;
int x, y;
{
	Rect r;

	r.left = x;
	r.top = y;
	r.right = x + 80;
	r.bottom = y + 22;
	StopAnimsInRect(&r);
	FillRectColor(&r, gThePort->bkColor);
	DrawWindowFrame(&r, RandomFrameStyle());
	MoveTo(30 - TextWidth(s, 0, strlen(s)) / 2 + x + 10, r.bottom - 8);
	DrawCString(s);
}
