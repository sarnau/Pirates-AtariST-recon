/*
 * governor.c - a visit to the governor (module 4, 0x128BE-0x13AD1): war
 * news, missions, rewards for captured pirates, promotions, ransom offers,
 * the governor's daughter and letters of marque.
 * See analysis/game_rules.md for the rules.
 */
#include "pirates.h"


#define CSTR_SO_BROUGHT_ME_DESPICABLE	258
#define CSTR_GOVERNOR_PRESENTS_ELABORATELY_WRITTEN		259
#define CSTR_I_SHALL_ALSO_GRANT		260
#define CSTR_S_FAMILY_WILL_PAY		261
#define CSTR_I_RECENTLY_HAD_NEWS	262
#define CSTR_HE_WAS_LAST_SEEN		263
#define CSTR_GOVERNOR_INTRODUCES_HIS_YOUNG	266
#define CSTR_WELL_WHAT_CHEEK_HRMMMPH		267
#define CSTR_CAPTURED_MY_HEART_WOULD		269
#define CSTR_AMID_MERRIMENT_CELEBRATION_LOVELY		270
#define CSTR_GOVERNORS_DAUGHTER_OVERWHELMED_CHARM	271
#define CSTR_OVER_DELICIOUS_DINNER_GOVERNOR	272
#define CSTR_THOUGH_OFFENDED_CROWN_WE	273
#define CSTR_CONVERSE_GOVERNOR_ABOUT_VARIOUS	274
#define CSTR_I_AM_DISAPPOINTED_FAILED		325
#define CSTR_I_URGENT_MISSION_GOVERNOR		326
#define CSTR_PIRATE_AGAIN_ROAMING_SEAS	329
#define CSTR_I_AM_GREATLY_PLEASED	335

/* CSt#133 (CSTL_GOVERNOR_WAR_NEWS) */
#define WAR_NEWS_GREETING	0	/* "My dear %s %s" */
#define WAR_NEWS_ALLIED		1	/* ", we are allied with the " */
#define WAR_NEWS_AT_WAR		2	/* ", %swe are at war with the " */
#define WAR_NEWS_NATIONS	3	/* .. 5: one, two or three nation names */
#define WAR_NEWS_DESTROY	6	/* ". I charge you to seek out and destroy ..." */
#define WAR_NEWS_AND		7	/* "and " */
#define WAR_NEWS_END		8	/* ".\"" */

/* menu choices */
#define RANSOM_TAKE		0	/* CSTR_S_FAMILY_WILL_PAY: "Take the gold" */
#define DAUGHTER_PROPOSE	1	/* CSTR_GOVERNOR_INTRODUCES_HIS_YOUNG: "propose marriage?" */
#define HEART_FIGHT_DUEL	0	/* CSTR_CAPTURED_MY_HEART_WOULD: "Fight the duel" */
#define MISSION_DECLINE		1	/* CSTR_I_URGENT_MISSION_GOVERNOR: "decline the mission?" */

extern unsigned char gInformants;

/* the portrait variants of the town being visited: governor [2], [3]; daughter [0], [1] */
static unsigned char *gTownPortraitVariants;

/*
 * The governor's news: the nations at peace and at war with his own,
 * and whether he will reward attacks on his enemies.
 */
GovernorWarNews()
{
	int i;
	int allyCount;
	int enemyCount;
	int allies[3];
	int enemies[3];
	Handle text;
	Handle part;
	char conj[8];
	char adj3[24];
	char adj2[16];
	char adj1[16];
	char fmt[32];
	char buf[32];

	enemyCount = 0;
	allyCount = 0;
	text = FormatCString(FormatIndString(fmt, CSTL_GOVERNOR_WAR_NEWS, WAR_NEWS_GREETING),
	    FormatIndString(buf, CSTL_RANK_TITLES, gRank[gCityNation]), gPlayerName);
	for (i = 0; i < NUM_NATIONS; i++)
		if (gNationMatrix[gCityNation][i] == RELATION_ALLIANCE)
			allies[allyCount++] = i;
		else if (gNationMatrix[gCityNation][i] == RELATION_WAR)
			enemies[enemyCount++] = i;
	if (allyCount) {
		FormatIndString(buf, CSTL_GOVERNOR_WAR_NEWS, WAR_NEWS_ALLIED);
		FormatIndString(buf + strlen(buf), CSTL_GOVERNOR_WAR_NEWS, allyCount + 2);
		part = FormatCString(buf, FormatIndString(adj1, CSTL_NATION_ADJ, allies[0]),
		    allyCount >= 2 ? FormatIndString(adj2, CSTL_NATION_ADJ, allies[1]) : (char *)0,
		    allyCount == 3 ? FormatIndString(adj3, CSTL_NATION_ADJ, allies[2]) : (char *)0);
		AppendHandleToString(text, part);
		DisposeHandle(part);
		FormatIndString(conj, CSTL_GOVERNOR_WAR_NEWS, WAR_NEWS_AND);
	} else
		conj[0] = 0;
	if (enemyCount) {
		FormatIndString(buf, CSTL_GOVERNOR_WAR_NEWS, WAR_NEWS_AT_WAR);
		FormatIndString(buf + strlen(buf), CSTL_GOVERNOR_WAR_NEWS, enemyCount + 2);
		part = FormatCString(buf, conj, FormatIndString(adj1, CSTL_NATION_ADJ, enemies[0]),
		    enemyCount >= 2 ? FormatIndString(adj2, CSTL_NATION_ADJ, enemies[1]) : (char *)0,
		    enemyCount == 3 ? FormatIndString(adj3, CSTL_NATION_ADJ, enemies[2]) : (char *)0);
		AppendHandleToString(text, part);
		DisposeHandle(part);
	}
	i = enemyCount && gReputation[gCityNation] >= 2 ? WAR_NEWS_DESTROY : WAR_NEWS_END;
	AppendCStringToHandle(text, FormatIndString(buf, CSTL_GOVERNOR_WAR_NEWS, i));
	if (enemyCount + allyCount) {
		HLock(text);
		gWrapWidth = 208;
		ShowTextWindow(8, 8, *text);
	} else {
		gWrapWidth = 208;
		ShowCStrWindow(24, 16, CSTR_CONVERSE_GOVERNOR_ABOUT_VARIOUS);
	}
	WaitClickToContinue(64, 176);
	DisposeHandle(text);
}

/*
 * After a promotion, while a villain slot is free: a new evil Spaniard
 * holds one of your lost relatives. He starts in a random Spanish town,
 * from a villain group not yet in use.
 */
LostRelativeNews()
{
	int v;
	int i;
	char relative[128];
	int freeGroups[4];
	int freeCount;
	register Villain *villain;

	freeCount = 0;
	if (!gVillains[MAX_VILLAINS - 1].nationPlus1) {
		gNameListSel = gNameListSel + 3 & 3;
		for (i = 0; i < 4; i++)
			freeGroups[i] = 1;
		for (i = 0, villain = gVillains; i < MAX_VILLAINS; i++, villain++)
			if (villain->nationPlus1)
				freeGroups[villain->id >> 3] = 0;
		for (i = 0; i < 4; i++)
			if (freeGroups[i])
				freeGroups[freeCount++] = i;
		for (villain = gVillains; villain->nationPlus1; villain++)
			;
		do
			v = RANDOM(gTownCount);
		while (gCityData.cities[v].nation != NATION_SPAIN);
		villain->nationPlus1 = NATION_SPAIN + 1;
		villain->town = v;
		for (i = 0; i < VILLAIN_TRAIL; i++)
			villain->trail[i] = gTownCount + 1;
		villain->id = v = (XbiosRandom() & 7) + freeGroups[RANDOM(freeCount)] * 8;
		villain->unused2 = 6;
		ClearScreen();
		DrawPicture(144, 88, ANIM_SPANIARD);
		FormatIndString(relative, CSTL_RELATIVES, gLostRelative);
		gWrapWidth = 240;
		ShowCStrWindowFormatted(8, 8, CSTR_I_RECENTLY_HAD_NEWS, relative, v, relative);
		WaitClickToContinue(64, 176);
		gWrapWidth = 112;
		ShowCStrWindowFormatted(8, 80, CSTR_HE_WAS_LAST_SEEN,
		    gCityData.cities[villain->town].name);
		WaitClickToContinue(64, 176);
		AddLogEntry(LOG_VILLAIN, (villain - gVillains) << 6 | villain->town);
		gNameListSel = gNameListSel + 1 & 3;
	}
}

/* Pirates of the governor's nation held prisoner earn reputation. */
DeliverPirates()
{
	register int i, c;

	for (i = 0; i < MAX_PRISONERS; i++) {
		c = gPrisoners[i];
		if (c & CAPTAIN_PIRATE && (c & CAPTAIN_ID) >> 5 == gCityNation) {
			gPrisoners[i] = 0;
			gReputation[gCityNation] += (c & CAPTAIN_RANK) / 2 + 1;
			gWrapWidth = 112;
			ShowCStrWindowFormatted(8, 96, CSTR_SO_BROUGHT_ME_DESPICABLE, c & CAPTAIN_ID);
			WaitClickToContinue(64, 176);
		}
	}
}

/*
 * A promotion when the reputation reaches rank * rank + 2 for the next
 * rank; the surplus plus the town's attitude is granted as land.
 */
Promote()
{
	int rank;
	int surplus;
	char title[96];
	char nationAdj[32];

	rank = gRank[gCityNation] + 1;
	surplus = gReputation[gCityNation] - (rank * rank + 2);
	if (surplus < 0 || rank > RANK_DUKE)
		return 0;
	gRank[gCityNation] = rank;
	gReputation[gCityNation] -= surplus;
	ClearScreen();
	PreloadResource(RT_ANIM, ANIM_AWARD);
	PreloadResource(RT_CSTR, CSTR_GOVERNOR_PRESENTS_ELABORATELY_WRITTEN);
	PreloadResource(RT_CSTR, CSTR_I_SHALL_ALSO_GRANT);
	SelectSound(TUNE_GROUP_HONOURS, 1);
	DrawPictureEx(136, 72, ANIM_AWARD, gTownPortraitVariants[2], gTownPortraitVariants[3]);
	AddLogEntry(LOG_PROMOTED, gCityNation * 64 + rank);
	gWrapWidth = 256;
	ShowCStrWindowFormatted(8, 8, CSTR_GOVERNOR_PRESENTS_ELABORATELY_WRITTEN,
	    FormatIndString(nationAdj, CSTL_NATION_ADJ, gCityNation),
	    FormatIndString(title, CSTL_RANK_TITLES, rank));
	PlaySelectedSound(TUNE_GROUP_KEEP, -1);
	WaitClickToContinue(64, 176);
	surplus += gCurrentCity->attitude;
	if (surplus > 0) {
		gLand50Acres += surplus;
		gWrapWidth = 112;
		ShowCStrWindowFormatted(8, 80, CSTR_I_SHALL_ALSO_GRANT, surplus * 50);
		WaitClickToContinue(64, 176);
	}
	if (gLostRelative < MAX_RELATIVES && !(gGameFlags & GF_FAMOUS_EXPEDITION))
		LostRelativeNews();
}

/* A random prisoner's family offers a ransom of (rank + 1) * 50 * (1..3). */
OfferRansom()
{
	int slot;
	int id;
	int amount;

	slot = XbiosRandom() & MAX_PRISONERS - 1;
	id = gPrisoners[slot] & CAPTAIN_ID;
	if (id) {
		amount = ((id & CAPTAIN_RANK) + 1) * 50 * (XbiosRandom() % 3 + 1);
		if (ShowCStrMenuFormatted(32, 24, CSTR_S_FAMILY_WILL_PAY, id, amount) == RANSOM_TAKE) {
			gParty.gold10 += amount;
			gPrisoners[slot] = 0;
		}
	}
}

/*
 * The governor's daughter. Once she is married or an informant she tells
 * about the treasure fleet and the silver train. Otherwise her affection
 * depends on the difficulty, your gold and rank, and her class; a proposal
 * may lead to a duel with a rival and a wedding, or she becomes an
 * informant.
 */
GovernorsDaughter()
{
	int daughter;
	int cls;
	int affection;
	int choice;
	int opponent;
	char fmt[240];
	char buf[16];
	Handle informText;

	daughter = gCurrentCity->daughter;
	cls = (daughter & DAUGHTER_CLASS) >> 2;
	if (daughter & 0xE0) {		/* DAUGHTER_MARRIED, DAUGHTER_INFORMANT and bit 5 */
		ClearScreen();
		DrawPictureEx(136, 88, cls + ANIM_DAUGHT1, gTownPortraitVariants[0],
		    gTownPortraitVariants[1]);
		GetLastPictureVariants(gTownPortraitVariants, &gTownPortraitVariants[1]);
		informText = FormatCString(FormatIndString(fmt, CSTL_INFORMANT_NEWS, 0),
		    FormatIndString(buf, CSTL_INFORMANT_NEWS, ((daughter & DAUGHTER_MARRIED) != 0) + 1));
		HLock(informText);
		gWrapWidth = 272;
		ShowTextWindow(8, 8, *informText);
		DisposeHandle(informText);
		WaitClickToContinue(96, 176);
		ShowTreasureFleet();
		ShowSilverTrain();
	} else {
		affection = (gRank[gCityNation] * 2 + gPersonalGold10 / 499 + gDifficulty) / (cls + 1);
		if (affection < 1 || gMarried)
			return 0;
		affection /= 2;
		ClearScreen();
		DrawPictureEx(136, 88, cls + ANIM_DAUGHT1, gTownPortraitVariants[0],
		    gTownPortraitVariants[1]);
		GetLastPictureVariants(gTownPortraitVariants, &gTownPortraitVariants[1]);
		if (gSpecialSkill == SKILL_CHARM)
			affection <<= 1;
		gNameListSel = gNameListSel + 2 & 3;
		opponent = cls * 2 + gCityNation * 32 + (gCurrentCityIndex & 3) * 8 + 1;
		choice = ShowCStrMenuFormatted(4, 2, CSTR_GOVERNOR_INTRODUCES_HIS_YOUNG, opponent);
		if (choice == DAUGHTER_PROPOSE) {
			if (affection < 4) {
				ShowCStrWindowFormatted(8, 8, affection / 2 + CSTR_WELL_WHAT_CHEEK_HRMMMPH,
				    FormatIndString(buf, CSTL_DIFFICULTY, gDifficulty));
				WaitClickToContinue(96, 176);
			} else {
				FormatIndString(buf, CSTL_RANK_TITLES, gRank[gCityNation]);
				if (ShowCStrMenuFormatted(8, 8, CSTR_CAPTURED_MY_HEART_WOULD, buf, gPlayerName) == HEART_FIGHT_DUEL
				    && Duel(ANIM_ALLEY, opponent, -1, 0) == FIGHT_WON) {
					ClearScreen();
					gMarried = cls + 1;
					PreloadResource(RT_ANIM, ANIM_WEDDING);
					PreloadResource(RT_CSTR, CSTR_AMID_MERRIMENT_CELEBRATION_LOVELY);
					SelectSound(TUNE_GROUP_HONOURS, XbiosRandom() & 1);
					DrawPicture(32, 88, ANIM_WEDDING);
					ShowCStrWindow(16, 8, CSTR_AMID_MERRIMENT_CELEBRATION_LOVELY);
					PlaySelectedSound(TUNE_GROUP_KEEP, -1);
					WaitClickToContinue(96, 176);
					gCurrentCity->daughter |= DAUGHTER_MARRIED;
					gCurrentCity->attitude += 2;
				}
			}
		} else if (RANDOM(affection) > 2) {
			gVisitFlags &= ~VF_NO_DIVIDE & 0xFF;	/* clears the high bits too */
			ShowCStrWindow(8, 8, CSTR_GOVERNORS_DAUGHTER_OVERWHELMED_CHARM);
			WaitClickToContinue(96, 176);
			gCurrentCity->daughter |= DAUGHTER_INFORMANT;
			gInformants++;
		}
		gNameListSel = gNameListSel + 2 & 3;
	}
}

/*
 * The governor offers a letter of marque for price; it clears the town's
 * attitude and raises your reputation by 2 (to at most 2).
 */
SellLetterOfMarque(price)
int price;
{
	char nationAdj[16];
	int choice;
	int msg;

	if (gReputation[gCityNation] >= 0) {
		msg = CSTR_OVER_DELICIOUS_DINNER_GOVERNOR;
		FormatIndString(nationAdj, CSTL_NATION_ADJ_ARTICLE, gCityNation);
	} else {
		msg = CSTR_THOUGH_OFFENDED_CROWN_WE;
		FormatIndString(nationAdj, CSTL_NATION_ADJ, gCityNation);
	}
	choice = ShowCStrMenuFormatted(4, 40, msg, nationAdj, price);
	if (choice == MENU_YES && PayGold(price)) {
		gCurrentCity->attitude = 0;
		if ((gReputation[gCityNation] += 2) > 2)
			gReputation[gCityNation] = 2;
	}
}

/*
 * Missions: a running mission given here is judged (success raises the
 * reputation with its nation and the town's attitude), or the governor
 * offers a new one: a letter, documents, a pirate, a son or an escort
 * (type 5 is never offered).
 */
Missions()
{
	int type;		/* MISSION_... */
	int targetIndex;
	char rel;
	City *target;
	register int tries;

	if (gMission.type) {
		if (gMission.fromTown == gCurrentCityIndex) {
			gWrapWidth = 272;
			if (gMission.type > 0) {
				ShowCStrWindow(8, 8, CSTR_I_AM_DISAPPOINTED_FAILED);
				gReputation[gCityNation]--;
				gCurrentCity->attitude--;
				AddLogEntry(LOG_MISSION_FAILED, 0);
			} else {
				if (gMission.type == MISSION_PIRATE_CAUGHT)
					ShowCStrWindowFormatted(8, 8, CSTR_SO_BROUGHT_ME_DESPICABLE,
					    gMission.pirate);
				else
					ShowCStrWindow(8, 8, CSTR_I_AM_GREATLY_PLEASED);
				gReputation[gMission.nation]++;
#if FIX_BUGS
				/* fix for bug 1.2 (original_game_bugs.md): type is negated when done, so subtract it */
				gCityData.cities[gMission.fromTown].attitude -= gMission.type;
#else
				gCityData.cities[gMission.fromTown].attitude += gMission.type;
#endif
			}
			WaitClickToContinue(64, 176);
			gMission.type = MISSION_NONE;
		}
		return 0;
	}
	do {
		type = XbiosRandom() % 5 + 1;
		for (tries = 0; tries < 10; tries++) {
			if ((targetIndex = RANDOM(gTownCount)) == gCurrentCityIndex)
				continue;
			target = &gCityData.cities[targetIndex];
			rel = gNationMatrix[gCityNation][target->nation];
			if (type & 1) {
				if (type == MISSION_PIRATE
				    && (rel > 0 || target->nation == gCityNation)
				    && !(target->flags & CITY_OVERLAND)
				    || type != MISSION_PIRATE && rel == 0)
					break;
			} else if (rel < 0)
				break;
		}
	} while (tries == 10);
	/* type 5 has no mission text: it is never offered */
	if (gReputation[gCityNation] >> 2 >= type && type != 5 && gCurrentCity->attitude >= 0) {
		if (ShowCStrMenu(8, 8, CSTR_I_URGENT_MISSION_GOVERNOR) == MISSION_DECLINE)
			return 1;
		gMission.type = type;
		gMission.fromTown = gCurrentCityIndex;
		gMission.targetTown = targetIndex;
		gMission.nation = gCityNation;
		gWrapWidth = 208;
		if (type == MISSION_PIRATE) {
			tries = XbiosRandom() & 3;
			gMission.pirate = (gCityNation << 2 | tries) << 3 | CAPTAIN_PIRATE;
			gWrapWidth = 112;
			ShowCStrWindowFormatted(8, 48, CSTR_PIRATE_AGAIN_ROAMING_SEAS, gMission.pirate,
			    target->name);
			AddLogEntry(gCityNation << 6 | LOG_MISSION_PIRATE,
			    tries << 6 | gMission.targetTown & 63);
		} else {
			gWrapWidth = 112;
			ShowCStrWindowFormatted(8, 48, type + CSTR_I_URGENT_MISSION_GOVERNOR, target->name);
			AddLogEntry(type + LOG_MISSION_ACCEPTED, gMission.targetTown);
		}
		return WaitClickToContinue(64, 176);
	}
	return 0;
}

/*
 * The governor's mansion: his portrait, the news, missions, rewards and
 * promotions, then the daughter or a letter of marque, whose price is
 * (4 - rep^3) * 20.
 */
VisitGovernor()
{
	int rep;
	long price;

	gVisitFlags |= VF_GOVERNOR_DONE;
	ClearScreen();
	gTownPortraitVariants = gPortraitVariants[gCurrentCityIndex];
	DrawPictureEx(136, 88, ANIM_GOVERNOR, gTownPortraitVariants[2], gTownPortraitVariants[3]);
	GetLastPictureVariants(&gTownPortraitVariants[2], &gTownPortraitVariants[3]);
	GovernorWarNews();
	CheckEvilSpaniardInTown();
	Missions();
	DeliverPirates();
	Promote();
	OfferRansom();
	rep = gReputation[gCityNation];
	if (rep > -4) {
		price = (4 - (long)rep * rep * rep) * 20;
		if (price < 10)
			GovernorsDaughter();
		else
			SellLetterOfMarque((int)price);
	}
	StopCurrentSound();
}
