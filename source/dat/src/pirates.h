/*
 * pirates.h - the game's shared types, constants and globals.
 *
 * Struct layouts follow the Ghidra data types of PIRATES.DAT; the offsets
 * in the comments are decimal.  The uninitialised globals are defined in
 * commons.s at their original addresses; the C modules only declare them.
 *
 * Mark Williams C pads every struct to an even size, so a 7-byte ship
 * record cannot be a struct: it is a byte array read with the SR_ offsets.
 */
#ifndef PIRATES_H
#define PIRATES_H

#include "qdraw.h"
#include "event.h"

/*
 * COPY_PROTECTION 1 (the default) builds the shipped game, byte for byte:
 * the track-79 key-disk check, the encrypted OpenResFile, the CRC checks of
 * the protection code (Pterm(2) when they fail) and the checks of the
 * loader's junk exception vectors. 0 (cc -DCOPY_PROTECTION=0, or
 * tools/linkdat.py --no-protection) leaves all of that out and uses a plain
 * C OpenResFile; the result runs from any disk or folder but is not the
 * original binary. PIRATES.PRG must be built with the same setting: the
 * protected game checks the vectors the protected loader installs.
 */
#ifndef COPY_PROTECTION
#define COPY_PROTECTION	1
#endif

/*
 * FIX_BUGS 0 (the default) builds the shipped game, byte for byte, bugs
 * and all. 1 (cc -DFIX_BUGS=1, or tools/linkdat.py --fix-bugs) fixes the
 * original game's bugs that lie in C code: each fix is an #if FIX_BUGS
 * block that names its entry in extracted/analysis/original_game_bugs.md,
 * with the original code, token for token, in the #else part. Bugs in the
 * assembly modules are not fixed (the assembler has no conditionals), nor
 * are the quirks of section 3 of that file. It combines with
 * COPY_PROTECTION; the result is not the original binary.
 */
#ifndef FIX_BUGS
#define FIX_BUGS	0
#endif

/*
 * C_CODE 0 (the default) links the assembly modules (seaeng.s ... lzw.s).
 * 1 (cc -DC_CODE=1, or tools/linkdat.py --c-code) replaces them with C:
 * seaeng.c ... lzw.c, the same functions under the same names, plus small
 * files for what C cannot express (sndvec.s: the MFP interrupt entries;
 * ikbdvec.s: the IKBD vectors that pass their packet in A0; mapbss.s:
 * gParty in its BSS place, which ENGINE_BASE depends on). The
 * hand edits of compiler output (tools/handedits.py) are left out too.
 * It needs COPY_PROTECTION 0, because the protection is hand-written
 * assembly that checksums and patches itself. It combines with FIX_BUGS,
 * which then also fixes the bugs that lay in the assembly. C_CHECK 1
 * (linkdat.py --c-check) is a test build that links both versions and
 * compares them call by call; see ccheck.c.
 */
#ifndef C_CODE
#define C_CODE	0
#endif
#if C_CODE && COPY_PROTECTION
#error C_CODE needs COPY_PROTECTION 0
#endif

/*
 * Routines whose names collide with another within the 15 significant
 * characters of a symbol; see tools/names_alias.tsv.
 */
#define VerifyLoaderVectors_A	VerifyVectorsA	/* diskchk.s, 0x1F4C2 */
#define VerifyLoaderVectors_B	VerifyVectorsB	/* diskchk.s, 0x1F538 */

/* ---------------------------------------------------------------- macros */

/* a random number 0 .. n - 1 (0 when n is 0); XbiosRandom() is 16 bits here */
#define RANDOM(n)	((n) ? XbiosRandom() % (n) : 0)

/* |x|; the test of an unsigned difference uses the borrow of the subtraction */
#define ABS(x)		((x) < 0 ? -(x) : (x))

#define MIN(a, b)	((a) < (b) ? (a) : (b))

/* a Point handled as the one long it is returned and tested as */
#define PTLONG(p)	(*(long *)&(p))

/* lower-case the first letter of a string */
#define LOWER_FIRST(s)	if (s[0] >= 'A' && s[0] <= 'Z') s[0] += 'a' - 'A'

/*
 * The engines' A5 base, 0x37D1C.  The assembly engines address the game's
 * data A5-relative.  The base lies inside town.c's static
 * gMerchantPictureVariants, so it has no symbol of its own: it is reached as
 * gParty - 0x2F4 (gParty is at 0x38010).  A5OFS is a global's offset from it,
 * as the engine blocks store it.
 */
#define ENGINE_BASE	((char *)&gParty - 0x2F4)
#define A5OFS(p)	((long)(p) - (long)ENGINE_BASE)

/* ------------------------------------------------------------- resources */

/* resource types */
#define RT_ANIM		0x416E696DL	/* 'Anim' */
#define RT_CSTL		0x43537423L	/* 'CSt#' */
#define RT_CSTR		0x43537472L	/* 'CStr' */
#define RT_CHAR		0x43686172L	/* 'Char' */
#define RT_CITY		0x43697479L	/* 'City' */
#define RT_DATA		0x44617461L	/* 'Data' */
#define RT_FONT		0x466F6E74L	/* 'Font' */
#define RT_MSPR		0x4D537072L	/* 'MSpr' */
#define RT_MAIN		0x4D61696EL	/* 'Main' */
#define RT_PALC		0x50616C43L	/* 'PalC' */

/*
 * An open resource file (resource.c, resprot.s).  The files are laid out as
 * on the Macintosh: a 16-byte header, the data, then the map.  OpenResFile
 * reads the whole map into a pointer block and fills in the first 24 bytes
 * (the copy of the header, the link and the file); the type list follows at
 * +28, and the reference lists after it.
 */
typedef struct {
	long	dataOffset;	/* +0: file offset of the data; the references count from here */
	long	mapOffset;	/* +4: file offset of the map */
	long	dataLength;	/* +8 */
	long	mapLength;	/* +12: OpenResFile reads only its low 16 bits */
} ResHeader;			/* 16 bytes */

typedef struct {
	long	type;		/* +0: RT_... */
	int	countMinus1;	/* +4: resources of this type - 1 */
	unsigned refListOffset;	/* +6: of its references, from the type list (+28) */
} ResTypeEntry;			/* 8 bytes */

typedef struct ResMap {
	ResHeader	header;		/* +0: copy of the file header */
	struct ResMap	*next;		/* +16: the next open file, NULL at the end */
	int		fileRef;	/* +20: GEMDOS handle, -1 while closed */
	int		fileIndex;	/* +22: 0 APIRATES.REZ, 1 BPIRATES.REZ */
	int		typeListOffset;	/* +24: from the map (28); not read */
	int		nameListOffset;	/* +26: not read */
	int		numTypesMinus1;	/* +28: the type list starts here */
	ResTypeEntry	types[1];	/* +30: numTypesMinus1 + 1 of them */
} ResMap;

typedef struct {
	int		id;		/* +0 */
	int		nameOffset;	/* +2: into the name list, -1 if none; the game never reads the names */
	unsigned char	attributes;	/* +4: RES_... */
	unsigned char	dataOffset24[3]; /* +5: from header.dataOffset: a long length, then the data */
	Handle		handle;		/* +8: NULL until the resource is loaded */
} ResRefEntry;			/* 12 bytes */

/* ResRefEntry.attributes */
#define resPreload	0x04	/* loaded by OpenResFile */
#define resLocked	0x10	/* moved high and locked once loaded */
#define resPurgeable	0x20

/* the data offset of a reference: the low 24 bits of the long at +4 */
#define RES_DATAOFS(r)	(*(long *)&(r)->attributes & 0xFFFFFFL)

extern ResMap *gResFileList;	/* resprot.s: the open files, newest first */

/* 'Data' resources */
#define DATA_INTRO_SCRIPTS	0
#define DATA_FENCING_MOVES	1
#define DATA_HIDDEN_SITE_POINTS	2
#define DATA_MAP_BLOCKS		3
#define DATA_MAP_BLOCK_GRID	4

/* 'Font' resources */
#define FONT_MAP_TILES		16

/* 'CSt#' string lists */
#define CSTL_NAMES_0		0	/* captains' names, 4 lists (gNameListSel) */
#define CSTL_RANK_TITLES	4
#define CSTL_MONTHS_SHORT	5
#define CSTL_FAME_WORDS		6
#define CSTL_DIFFICULTY		7
#define CSTL_HEALTH		8
#define CSTL_NATION_ADJ		9
#define CSTL_ATTITUDE		10
#define CSTL_SHIP_TYPES		11
#define CSTL_NATION_NAMES	12
#define CSTL_RELATIVES		13
#define CSTL_PROSPERITY		14
#define CSTL_NUMBER_WORDS	15
#define CSTL_NATION_ADJ_ARTICLE	16
#define CSTL_DIFFICULTY_ARTICLE	17
#define CSTL_TRADE_LABELS	18
#define CSTL_SHIP_TYPES_ARTICLE	19
#define CSTL_TIMES		20
#define CSTL_WIND_STRENGTH	21
#define CSTL_COMPASS_POINTS	22
#define CSTL_SHIP_DAMAGE	23
#define CSTL_OPPONENT_KINDS	24
#define CSTL_MORALE		25
#define CSTL_QUANTITY		26
#define CSTL_DIRECTIONS		27
#define CSTL_INFORMANT_GROUPS	28
#define CSTL_DIVIDE_DESTINATIONS 29
#define CSTL_LOG_HEADERS	30
#define CSTL_MONTHS_QUOTED	31
#define CSTL_WEAPONS		32
#define CSTL_PARTY_MENU		33
#define CSTL_LOG_ENTRIES	128
#define CSTL_GOVERNOR_STATUS	129
#define CSTL_STATUS_LISTS	130
#define CSTL_CITY_INFO_LINES	131
#define CSTL_CITY_INFO_TITLES	132
#define CSTL_GOVERNOR_WAR_NEWS	133
#define CSTL_INFORMANT_NEWS	134
#define CSTL_TREASURE_LOCATION	135
#define CSTL_SHIPWRIGHT		136
#define CSTL_TOWN_ARRIVAL_LINES	137
#define CSTL_SEA_BATTLE_LABELS	138
#define CSTL_MELEE_LABELS	139
#define CSTL_TREASURE_MAP_TITLES 140
#define CSTL_LAND_BATTLE_LABELS	141
#define CSTL_TAVERN_EXPLOITS	142
#define CSTL_RETIRE_RANK	256
#define CSTL_RETIRE_WEALTH	257
#define CSTL_RETIRE_REPUTATION	258
#define CSTL_RETIRE_BRIDE	259
#define CSTL_RETIRE_MOOD	260
#define CSTL_RETIRE_NOBILITY	261
#define CSTL_RETIRE_JOBS	262

/* 'CStr' strings used by more than one module (the others are defined where used) */
#define CSTR_SILVER_TRAIN	64
#define CSTR_TREASURE_FLEET	65
#define CSTR_CONTINUE		67
#define CSTR_DO_NOT_ENOUGH_LIEUTENANTS 167
#define CSTR_MEN_FLEE_PANIC_TIDE	302
#define CSTR_FORMER_COMRADES_TAKE_PITY	316

/* 'Anim' scene pictures */
#define ANIM_AWARD	0
#define ANIM_BOARDING	1
#define ANIM_DAUGHT1	2	/* .. ANIM_DAUGHT4 5: the governor's daughter */
#define ANIM_CREW	7
#define ANIM_HAPPY	10
#define ANIM_MAP	12
#define ANIM_MERCH	13
#define ANIM_PLUNDER	14
#define ANIM_PRISON	15
#define ANIM_REUNIONF	16
#define ANIM_REUNIONM	17
#define ANIM_PINNACE2	18	/* .. ANIM_FAST 26: the ships, by CSt#11 name */
#define ANIM_SINKING	27
#define ANIM_SPANIARD	28
#define ANIM_SUNSIGHT	30
#define ANIM_INFORMAN	32
#define ANIM_CHEST	33
#define ANIM_WEDDING	36
#define ANIM_CAST	38
#define ANIM_TAV	50
#define ANIM_GOVERNOR	51
#define ANIM_ADVISOR	56	/* .. 79: the 24 retirement jobs */
#define ANIM_TOWN2	90
#define ANIM_TOWN2_B	91	/* ANIM_TOWN2 in its second colour variant (overland) */
#define ANIM_TOWN1	92
#define ANIM_TOWN3	93
#define ANIM_ALLEY	100
#define ANIM_FORT	101
#define ANIM_DECK	103

/* 'MSpr' sprites used by more than one module */
#define MSPR_EXPLODE0	29	/* .. 32 */
#define MSPR_FORT	36

/*
 * Sound ids: the PlaySound command numbers (the entries of gSoundStartTable in
 * sound.s). Same names, values and comments as Ghidra's SoundId / SoundId8
 * (ApplySoundEnums.java). The enum only names the values: variables,
 * parameters and fields holding a sound id stay int or unsigned char.
 */
enum SoundId {
	SND_CANNON_ENEMY = 0,	/* sample gSampleCannon at 7314 Hz: enemy broadside */
	SND_CANNON = 1,		/* sample gSampleCannon at 9600 Hz: the player's broadside */
	SND_SHIP_HIT = 2,	/* sample gSampleShipHit: a broadside hits */
	SND_SHOT_MISS = 3,	/* PSG gSndShotMiss: a shot misses */
	SND_SWING = 4,		/* PSG gSndSwing: melee swing */
	SND_BLOW_PLAYER = 5,	/* sample: the player's blow lands */
	SND_BLOW_OPPONENT = 6,	/* sample: the opponent's blow lands */
	SND_PARRY = 7,		/* PSG gSndParry: melee parry */
	SND_NOISE_BURST = 8,	/* replays the gSndNoiseBurst records (sea noise) */
	SND_STOP_ALL = 9,	/* StopAllSounds: reset the driver */
	SND_OFF = 10,		/* SoundOff: mute */
	SND_ON = 11,		/* SoundOn: unmute */
	SND_TUNE_TITLE = 12,	/* tune 12: title / retirement (group 1) */
	SND_TUNE_13 = 13,	/* tune 13: good news (group 2) */
	SND_TUNE_14 = 14,	/* tune 14 (two channels): treasure / relative found (group 3) */
	SND_TUNE_15 = 15,	/* tune 15: wedding (group 4) */
	SND_TUNE_16 = 16,	/* tune 16: good news (group 2) */
	SND_TUNE_FANFARE = 17,	/* tune 17: promotion fanfare, wedding, loops while loading (group 4) */
	SND_TUNE_18 = 18,	/* tune 18: good news / treasure (groups 2, 3) */
	SND_TUNE_19 = 19,	/* tune 19: good news (group 2) */
	SND_TUNE_20 = 20,	/* tune 20: treasure / good news (group 3) */
	SND_TUNE_21 = 21,	/* tune 21: treasure / good news (group 3) */
	SND_VOLLEY_DEFENDERS = 22,	/* PSG gSndVolleyDefenders: land battle, defenders fire */
	SND_VOLLEY_PIRATES = 23,	/* PSG gSndVolleyPirates: land battle, your men fire */
	SND_NONE = 0xFF		/* no sound queued (battle blocks); PlaySound ignores ids above 23 */
};

/* tune groups (SelectSound, PlaySelectedSound): rows of soundsel.c's tune table; = Ghidra's TuneGroup */
enum TuneGroup {
	TUNE_GROUP_KEEP = -1,		/* PlaySelectedSound: keep the tune selected earlier */
	TUNE_GROUP_TITLE = 1,		/* tunes 12 12 12 12 */
	TUNE_GROUP_GOOD_NEWS = 2,	/* tunes 13 16 18 19; index 4..7 runs on into group 3 */
	TUNE_GROUP_TREASURE = 3,	/* tunes 14 18 20 21 (SearchForTreasure by gLostRelative) */
	TUNE_GROUP_HONOURS = 4		/* tunes 15 17 15 17 (promotion, wedding) */
};

/* Scene modes of the sprite library (SetSceneMode, GetSceneMode): they choose
 * the sprite tint colours and the cursor while the game is paused; 2 is never
 * used. The enum only names the values: MWC 3.0.5 stores an enum type in the
 * smallest type that holds it (a byte here), while the original keeps the mode
 * in an int, so variables and parameters holding a mode are int. */
enum SceneMode {
	SCENE_SEA_BATTLE = 0,	/* sea battle: the game can be paused with the right button */
	SCENE_MELEE = 1,	/* sword fight */
	SCENE_SAILING = 3,	/* map and towns: the default */
	SCENE_SUNSIGHT = 4	/* taking a sun sight */
};

/* ------------------------------------------------------------ the world */

#define NATION_SPAIN	0
#define NATION_ENGLAND	1
#define NATION_FRANCE	2
#define NATION_HOLLAND	3
#define NATION_PIRATES	4
#define NATION_UNKNOWN	5	/* MeleeRecord.nation: not shown */
#define NATION_NONE	0xFF	/* MeleeRecord.nation: a named captain */

/* the special skills (gSpecialSkill; InitBattleStruct's skill argument) */
#define SKILL_FENCING		1
#define SKILL_NAVIGATION	2
#define SKILL_GUNNERY		3
#define SKILL_CHARM		4
#define SKILL_MEDICINE		5

/* ship types (CSt#11), the low bits of a ship byte */
#define SHIP_PINNACE		0
#define SHIP_SLOOP		1
#define SHIP_BARQUE		2
#define SHIP_FLUYT		3
#define SHIP_MERCHANTMAN	4
#define SHIP_FRIGATE		5
#define SHIP_WAR_GALLEON	6
#define SHIP_GALLEON		7
#define SHIP_FAST_GALLEON	8	/* the frigate's name before era 4 */

#define MAX_SHIPS	8
#define MAX_PRISONERS	8

/* a ship byte of a party: type in bits 0..3, damage in bits 4..7 */
#define SHIP_TYPE(s)	((s) & 15)
#define SHIP_DAMAGE(s)	(((s) & 0xF0) >> 4)

/*
 * A ship record of the 'Main' tables (7 bytes): a byte array, read with
 * these offsets (a struct would be padded to 8).
 */
#define SR_TYPE		0	/* 0..7, 8 = fort */
#define SR_NATION	1
#define SR_CREW		2	/* crew / 4 */
#define SR_GUNS		3
#define SR_QUALITY	4	/* 3..9; > 5: hunter / warship */
#define SR_GOLD		5	/* gold factor of the loot */
#define SR_CARGO	6	/* cargo factor of the loot */
#define SHIP_RECORD	7

/* a map point (x 0..159, y 0..199) */
typedef struct {
	unsigned char	x;	/* +0 */
	unsigned char	y;	/* +1 */
} MapPoint;

/* the player's party (gParty) or one left behind (gOtherParties); saved as is */
typedef struct {
	unsigned char	x, y;		/* +0: map point */
	unsigned	crew;		/* +2: men */
	unsigned char	cannon;		/* +4: guns */
	unsigned char	nation;		/* +5: the flag it sails under */
	unsigned	gold10;		/* +6: gold / 10 */
	unsigned char	foodTons;	/* +8: food = foodTons << 8 | foodFrac */
	unsigned char	goodsTons;	/* +9 */
	unsigned char	cargo2Tons;	/* +10: hides / tobacco / sugar by era */
	unsigned char	unused0b;	/* +11: never accessed */
	unsigned char	foodFrac;	/* +12: the part of a ton eaten day by day */
	unsigned char	fleetPoints;	/* +13: sum of (type & 7) * 2 + 2: the hold */
	unsigned char	shipCount;	/* +14: ships in use; 0 = party slot free */
	unsigned char	unused0f;	/* +15: never accessed */
	char		morale;		/* +16: signed, < -3 mutiny */
	unsigned char	unused11;	/* +17: never accessed */
	unsigned char	unused12;	/* +18: never accessed */
	char		ships[MAX_SHIPS]; /* +19: SHIP_TYPE / SHIP_DAMAGE; [0] the flagship */
	char		spareShip;	/* +27: a capture with a full fleet waits here */
} Party;				/* 28 bytes */

/* City.flags */
#define CITY_CARGO2_CHEAP	0x01	/* trade modifiers */
#define CITY_GOODS_CHEAP	0x02
#define CITY_FOOD_CHEAP		0x04
#define CITY_CARGO2_DEAR	0x08
#define CITY_GOODS_DEAR		0x10
#define CITY_FOOD_DEAR		0x20	/* no effect: the price loop skips food */
#define CITY_OVERLAND		0x40	/* approached overland */
#define CITY_KNOWN		0x80	/* its information is shown */

#define MAX_CITIES	42

/* a town record of the 'City' resource; the last two of an era are waypoints */
typedef struct {
	unsigned char	flags;		/* +0: CITY_... */
	unsigned char	x, y;		/* +1: map point */
	unsigned char	nation;		/* +3: the owner */
	unsigned char	forts;		/* +4: 0 none, n forts */
	unsigned char	soldiers10;	/* +5: soldiers / 10 */
	unsigned char	citizens100;	/* +6: citizens / 100 */
	unsigned char	gold1000;	/* +7: treasury / 1000 */
	unsigned char	prosperity;	/* +8: >> 6: struggling .. wealthy */
	char		attitude;	/* +9: to the player (signed) */
	unsigned char	villainPresent;	/* +10: 1 while an evil Spaniard is in town */
	unsigned char	daughter;	/* +11: bits 2-3 picture, 0x40 married, 0x80 informant */
	char		name[16];	/* +12 */
} City;					/* 28 bytes */

/* the 'City' resource of an era, as loaded (gCityData) */
typedef struct {
	unsigned char	treasureFleetRoute[16];	/* +0: town indices of its schedule */
	unsigned char	silverTrainRoute[16];	/* +16 */
	int		cityCount;		/* +32: gTownCount + 2 */
	City		cities[MAX_CITIES];	/* +34: gCities */
} CityResource;				/* 1210 bytes */

/* an evil Spaniard who knows where a lost relative is (gVillains) */
typedef struct {
	unsigned char	nationPlus1;	/* +0: nation + 1; 0 = free slot */
	unsigned char	id;		/* +1: group * 8 + name */
	unsigned char	unused2;	/* +2: set to 6, never used */
	unsigned char	town;		/* +3: bits 0-5; empty = gTownCount + 1 */
	unsigned char	trail[4];	/* +4: the previous towns, newest first; bit 7 told */
} Villain;				/* 8 bytes */

/* a buried treasure or a lost relative (gHiddenSites) */
typedef struct {
	unsigned char	pieces;		/* +0: map pieces found (bits); 0 = no site; 0x1F complete */
	unsigned char	x, y;		/* +1: map point, from 'Data' 2 */
	unsigned char	town;		/* +3: the nearest town */
	unsigned char	unknown4[4];	/* +4: never accessed */
} HiddenSite;				/* 8 bytes */

/* Mission.type */
#define MISSION_NONE		0
#define MISSION_LETTER		1
#define MISSION_DOCUMENTS	2
#define MISSION_PIRATE		3
#define MISSION_RESCUE_SON	4
#define MISSION_PIRATE_CAUGHT	(-3)	/* negated: reached */

/* the governor's mission (gMission) */
typedef struct {
	char	type;		/* +0: MISSION_...; negated when reached */
	char	fromTown;	/* +1: the governor's town */
	char	targetTown;	/* +2 */
	char	nation;		/* +3: the governor's nation */
	char	pirate;		/* +4: MISSION_PIRATE: the pirate's CaptainId */
} Mission;			/* 5 bytes */

/*
 * Ship's log entry types (AddLogEntry): bits 0-5 of LogEntry.type, the number
 * of the entry's CSt#128 text. The comment gives that text and what
 * LogEntry.param holds. The enum only names the values: MWC 3.0.5 stores an
 * enum type in the smallest type that holds it, while LogEntry.type is a byte
 * with bits 6-7 in use, and variables holding a type are int (see idioms.md).
 * 10..19 are news: shown in the tavern and the ship's news, not in the log.
 */
enum LogType {
	LOG_VISIT = 1,		/* "Visited %s."  town */
	LOG_PROMOTED = 2,	/* "Titled as %s %s."  nation << 6 | rank */
	LOG_PLUNDERED = 3,	/* "Plundered %s."  town */
	LOG_SHIP_CAPTURED = 4,	/* "Captured %s %s."  ship type | nation << 4 */
	LOG_SHIP_SUNK = 5,	/* "Sank %s %s."  ship type | nation << 4 */
	LOG_SHIP_ENGAGED = 6,	/* "Engaged %s %s."  ship type | nation << 4 */
	LOG_INCA_TREASURE = 7,	/* "Found the lost Inca treasure!" */
	LOG_BURIED_TREASURE = 8,	/* "Found buried treasure!" */
	LOG_VILLAIN = 9,	/* "%s in %s."  villain << 6 | town */
	LOG_AMNESTY = 10,	/* "%s offers pirate amnesty!"  nation */
	LOG_INDIAN_ATTACK = 11,	/* "Indians attack %s."  town (TownEvent: garrison halved) */
	LOG_GOLD_MINE = 12,	/* "New gold mine at %s."  town (prosperity up) */
	LOG_MALARIA = 13,	/* "Malaria strikes %s."  town (epidemic) */
	LOG_NEW_GOVERNOR = 14,	/* "New governor in %s."  town */
	LOG_PIRATES_PLUNDER = 15,	/* "Pirates plunder %s."  town (treasury lost) */
	LOG_WAR = 16,		/* "%s at war with %s."  nation a | nation b << 2 */
	LOG_PEACE = 17,		/* "%s and %s make peace."  as LOG_WAR */
	LOG_ALLIANCE = 18,	/* "%s allies with %s."  as LOG_WAR */
	LOG_RELATION = LOG_PEACE,	/* + the new relation (-1 war, 0 peace, 1 alliance) */
	LOG_TOWN_CONQUERED = 19,	/* "%s captures %s."  nation | town << 2 */
	LOG_TREASURE_FLEET = 20,	/* "Treasure fleet in %s."  town */
	LOG_SILVER_TRAIN = 21,	/* "Silver train in %s."  town */
	LOG_TOWN_CAPTURED = 22,	/* "Captured %s for %s."  town << 2 | nation */
	LOG_ATTACK_REPULSED = 23,	/* "Failed to capture %s."  town */
	LOG_FLEET_CAPTURED = 24,	/* "Captured the treasure fleet!" */
	LOG_TRAIN_CAPTURED = 25,	/* "Captured the silver train!" */
	LOG_RELATIVE_FOUND = 26,	/* "Rescued my %s."  relative (CSt#13, CSTL_RELATIVES) */
	LOG_SAVED = 27,		/* no text: the game was saved */
	LOG_MISSION_ACCEPTED = 27,	/* + mission type 1-4: */
	LOG_ACCEPT_LETTER = 28,	/*   "Accepted letter for %s."  town */
	LOG_ACCEPT_PAPERS = 29,	/*   "Accepted papers for %s."  town */
	LOG_MISSION_PIRATE = 30,	/*   "Pirate %n off %s."  nation << 6 | town (type bits 6-7 too) */
	LOG_ACCEPT_RESCUE = 31,	/*   "Accepted rescue mission to %s."  town */
	LOG_MISSION_DONE = 31,	/* + mission type 1-4: */
	LOG_DELIVER_LETTER = 32,	/*   "Delivered letter to %s."  town */
	LOG_DELIVER_PAPERS = 33,	/*   "Delivered papers to %s."  town */
	LOG_PIRATE_CAUGHT = 34,	/*   "Captured the pirate %n."  nation << 6 | town */
	LOG_PRISONER_RESCUED = 35,	/*   "Rescued prisoner from %s."  town */
	LOG_MISSION_FAILED = 36	/* "Governor displeased by failure." */
};
#define LOG_TYPE_MASK		63	/* LogEntry.type bits 6-7 carry extra bits (LOG_MISSION_PIRATE) */

/* ShowShipsLog pages: the CSt#30 headers */
enum LogPage {
	LOG_PAGE_LOG = 0,	/* "Ship's log:" (the travel menu) */
	LOG_PAGE_TAVERN = 1,	/* "Tavern news:" */
	LOG_PAGE_NEWS = 2,	/* "Ship's news:" (sea battle) */
	LOG_PAGE_EMPTY = 3	/* "  (no entries)" */
};

#define MAX_LOG		64

/* an entry of the ship's log (gLog) */
typedef struct {
	int		day;	/* +0: gDay + 360 * gYearsInEra */
	unsigned char	type;	/* +2: bits 0-5: enum LogType; bits 6-7 extra (LOG_MISSION_PIRATE) */
	unsigned char	param;	/* +3: town, rank, ship ... by kind */
} LogEntry;			/* 4 bytes */

/* the 'Main' resource of an era (gMainTables) */
typedef struct {
	char	speed[8][16];		/* +0: [ship type][point of sail]; -1 cannot sail */
	unsigned char aiManoeuvre[4][3][3][3]; /* +128: sea battle AI steering */
	unsigned char unusedEC[12];	/* +236: never read */
	unsigned char diplomacyVolatility; /* +248: rnd % this < 28 moves a relation */
	unsigned char spanishEmbargo;	/* +249: Spanish merchants refuse above this */
	unsigned char unusedFA[6];	/* +250 */
	unsigned char nationShips[4][5][SHIP_RECORD]; /* +256: the ships each nation sails */
	unsigned char treasureGalleon[SHIP_RECORD]; /* +396 */
	unsigned char fortShip[SHIP_RECORD]; /* +403: a town's fort, filled by AttackTown */
	char	tileEffect[16];		/* +410: land battle: terrain effect by tile & 15 */
	MapPoint coastStartPos[16];	/* +426: coastal battle start positions */
	unsigned char unused1CA[54];	/* +458: never read */
} MainTables;				/* 512 bytes */

/* Party location (gPartyLocation) */
#define LOC_AT_SEA		0
#define LOC_ON_FOOT		1
#define LOC_IN_PORT		2
#define LOC_IN_TOWN_ON_FOOT	3

/* gGameFlags */
#define GF_FAMOUS_EXPEDITION	1
#define GF_LOADED_GAME		2
#define GF_CONTINUE_CAREER	4

/* gVisitFlags: what was done in this town */
#define VF_GOVERNOR_DONE	1L
#define VF_TAVERN_DONE		2L
#define VF_NO_DIVIDE		8L

/* TradeScreen modes */
#define TRADE_PARTY		(-1)	/* dividing with another party */
#define TRADE_MERCHANT		0
#define TRADE_OVERBOARD		1
#define TRADE_LEAVE		2	/* take what you like */
#define TRADE_PLUNDER		3

/* GetTerrain */
#define TERRAIN_TOWN		0
#define TERRAIN_SHOALS		1
#define TERRAIN_LAND		2
#define TERRAIN_SEA		3

/* ------------------------------------------------------------- fights */

/* MeleeRecord.mode */
#define MELEE_INTRO	(-1)	/* the intro fight: no menus */
#define MELEE_CREW	0	/* town or boarding: losses written back */
#define MELEE_DUEL	1

/* MeleeRecord.opponent: CSt#24 roles */
#define OPP_GUARD		0
#define OPP_SUITOR		1
#define OPP_MUTINEER		2
#define OPP_ENEMY_CAPTAIN	3
#define OPP_CAPTAIN		4

/* a fight, handed to Melee / MeleeSetup */
typedef struct {
	int	menP;		/* +0: the player's men; written back */
	int	moraleP;	/* +2: the player's strength per man */
	int	menE;		/* +4: the enemy's men */
	int	moraleE;	/* +6: the enemy's strength per man */
	unsigned char opponent;	/* +8: OPP_..., or a CaptainId when nation is NATION_NONE */
	unsigned char nation;	/* +9: CSt#9 adjective; NATION_UNKNOWN / NATION_NONE */
	unsigned char skill;	/* +10: the enemy's level */
	char	mode;		/* +11: MELEE_... */
} MeleeRecord;			/* 12 bytes */

/* what an engine leaves in gEngineResult */
typedef union {
	unsigned char code;	/* the exit code: sea battle event, land battle 2 won /
				 * 3 lost, melee 4 = go on, voyage event */
	Point	mapView;	/* MapVoyageEngine: viewX * 2, viewY * 2 */
} EngineResult;			/* 4 bytes */

/* the voyage map engine's exit codes (VoyageState.eventCode) */
#define VOYAGE_MENU	0
#define VOYAGE_SAIL_HO	1
#define VOYAGE_FOOD	2
#define VOYAGE_REEF	3
#define VOYAGE_END	4
#define VOYAGE_NONE	5

/*
 * The engine blocks (160 bytes).  Each engine (the assembly mapeng.s,
 * seaeng.s and meleeeng.s, and the land battle in landbtl.c) runs on one; InitBattleStruct (steer.c)
 * fills the shared tail at +128 with the A5 offsets of the tables.
 */

/* the map sailing engine's block (gVoyageState), saved with the game */
typedef struct {
	int	unused00;	/* +0 */
	int	fineX, fineY;	/* +2: x = map x * 256 + 128, y = map y * 128 + 64; both 0: new voyage */
	int	heading;	/* +6 */
	int	townAlert;	/* +8: copy of gTownAlert */
	int	onLand;		/* +10: 1 ashore, 0 at sea */
	int	maxShipType;	/* +12: the largest ship type in the fleet */
	int	leftTownTile;	/* +14: 1 once off the start town's tile */
	int	windDir;	/* +16 */
	int	nearestStormDist; /* +18 */
	int	stormRespawnAngle; /* +20 */
	int	foodDays;	/* +22: days of food left */
	int	windStrength;	/* +24: (|gMonth - 5| + 1) / 2 */
	int	mapX, mapY;	/* +26: map point */
	int	scratch;	/* +30 */
	int	stormDx, stormDy; /* +32 */
	int	initState;	/* +36: 0 new voyage, 1 resumed, 2 running */
	int	speed;		/* +38 */
	int	frames;		/* +40: arriving costs frames / 64 + 1 days */
	int	stormRecOfs;	/* +42 */
	int	townCount;	/* +44: gTownCount */
	int	cityOfs;	/* +46: gCurrentCity - ENGINE_BASE */
	int	viewX, viewY;	/* +48: the view origin */
	int	nearestTownDist; /* +52: to gNearestTownDist after the voyage */
	int	unused36;	/* +54 */
	int	stormDist;	/* +56 */
	int	eventCode;	/* +58: VOYAGE_... */
	int	prevFineX, prevFineY; /* +60 */
	char	unused40[4];	/* +64 */
	int	shipFineX, shipFineY; /* +68: where the ship is */
	char	unused48[6];	/* +72 */
	int	encounterParty;	/* +78: gOtherParties index + 1 of the party met; 0 none */
	int	steerLockFrames; /* +80 */
	int	tileMapOfs;	/* +82: gScreenTiles - ENGINE_BASE */
	int	arrivedByShip;	/* +84 */
	char	unused56[4];	/* +86 */
	int	noiseLevel;	/* +90: sea noise, 0 loud .. 0xFC silent */
	char	unused5C[4];	/* +92 */
	int	walkDx, walkDy;	/* +96: the last step ashore */
	int	unused64, unused66; /* +100: -44, -88 on a new voyage, never read */
	int	stormX, stormY;	/* +104: the current storm record (24 bytes) */
	char	stormRecRest[12]; /* +108 */
	Point	mouseCenter;	/* +120 */
	char	stormRecRest2[4]; /* +124 */
	int	mainOfs;	/* +128: the shared tail */
	int	unused82;	/* +130 */
	int	spriteFrameOfs;	/* +132 */
	int	moveHistoryOfs;	/* +134 */
	int	unused88;	/* +136 */
	int	resultOfs;	/* +138 */
	char	unused8C[4];	/* +140 */
	int	citiesOfs;	/* +144 */
	int	skill;		/* +146 */
	int	partyOfs;	/* +148 */
	int	hiddenSitesOfs;	/* +150 */
	char	unused98[6];	/* +152 */
	int	mainOfs2;	/* +158: &gMainTables - ENGINE_BASE (SailVoyage) */
} VoyageState;			/* 160 bytes */

/* LandUnit.flags */
#define LU_NONE		0
#define LU_PIRATES	1
#define LU_INFANTRY	2
#define LU_FORT		3	/* the fort's garrison */
#define LU_CAVALRY	4
#define LU_TYPE_MASK	0x07
#define LU_MERGE_MASK	0x70	/* the unit to join, << 4 */
#define LU_VISIBLE	0x80

/* a land battle unit: gLandUnits[1..3] the player's, [4..7] the defenders */
typedef struct {
	int	x;		/* +0: 0..1279 (sprite x = x / 4 + 14, tile = x >> 5) */
	int	y;		/* +2: 0..607 */
	int	men;		/* +4: 0 = dead */
	int	flags;		/* +6: LU_... */
	int	muskets;	/* +8: muskets = men * muskets / 16 */
	int	morale;		/* +10: 0..79 */
	int	targetX;	/* +12: where it moves to; 0 = nowhere */
	int	targetY;	/* +14 */
} LandUnit;			/* 16 bytes */

/* the land units share their place with the melee's move history */
#define gLandUnits	((LandUnit *)gMoveHistory_gLandUnits)

/*
 * The land battle's engine block.  SetupCoastalBattle (voyage.c) uses a few
 * words differently while it builds the battlefield; see there.
 */
typedef struct {
	int	counter;	/* +0 */
	int	unused02;	/* +2 */
	int	selectedUnit;	/* +4: the player unit steered (1-3) */
	int	tileEffect;	/* +6: terrain effect under the current unit */
	int	speed;		/* +8: speed of the current unit */
	int	event;		/* +10: 1 player morale, 2 victory, 3 defeat, 4 enemy morale, 5 terrain */
	int	panelMoraleSel;	/* +12: morale of the selected unit (panel) */
	int	frames;		/* +14 */
	char	unused10[4];	/* +16 */
	int	targetUnit;	/* +20: the enemy unit shown in the panel */
	int	fireLatch;	/* +22 */
	int	aggressive;	/* +24: the defenders attack */
	char	unused1A[4];	/* +26 */
	int	scratch;	/* +30 */
	int	cx, cy;		/* +32: set-up: cluster / town centre tile */
	int	spread;		/* +36 */
	int	tileBase;	/* +38: set-up: tile character of a cluster */
	int	moved;		/* +40: |dx| + |dy| this frame; -1 after firing */
	int	panelMoraleEnemy; /* +42: morale of targetUnit (panel) */
	int	queuedSound;	/* +44: sound of the shot, 0xFF none */
	int	cityOfs;	/* +46: gCurrentCity - ENGINE_BASE */
	int	garrisonX, garrisonY; /* +48 */
	int	explosion;	/* +52: a shot was fired this frame */
	int	fireButton;	/* +54 */
	char	unused38[6];	/* +56 */
	int	framesSinceShot; /* +62 */
	int	tileEffectSel;	/* +64 */
	int	lastTileSel;	/* +66 */
	int	tileEffectEnemy; /* +68 */
	int	lastTileEnemy;	/* +70 */
	int	musketsXP, musketsXE; /* +72: x of the musket numbers in the panel */
	char	unused4C[10];	/* +76 */
	int	garrisonUnit;	/* +86 */
	int	unused58;	/* +88 */
	int	scratch2;	/* +90 */
	int	nearestDist;	/* +92: the nearest target of the current unit */
	int	nearestUnit;	/* +94 */
	int	tx;		/* +96: shooter / target x; census: 54 per visible player unit */
	int	ty;		/* +98: shooter / target y; census: 54 per defender */
	int	firepower;	/* +100: strength * muskets / 16; census: the player's men */
	int	strength;	/* +102: men * morale / 80 (cavalry x4) */
	LandUnit unit;		/* +104: work copy of the unit being processed */
	char	unused78[8];	/* +120 */
	int	mainOfs;	/* +128: the shared tail */
	int	unused82;	/* +130 */
	int	spriteFrameOfs;	/* +132 */
	int	unitsOfs;	/* +134: gLandUnits - ENGINE_BASE */
	int	unused88;	/* +136 */
	int	resultOfs;	/* +138 */
	char	unused8C[4];	/* +140 */
	int	citiesOfs;	/* +144 */
	int	skill;		/* +146 */
	int	partyOfs;	/* +148 */
	int	hiddenSitesOfs;	/* +150 */
	char	unused98[8];	/* +152 */
} LandBattleBlock;		/* 160 bytes */

/* ----------------------------------------------------------- the screen */

#define ANIM_LEVELS	20	/* nesting levels of an animation script */

/* an animation group of the current scene (gAnimGroups) */
typedef struct {
	int	x, y;		/* +0: box, relative to gScenePosH / V */
	int	width, height;	/* +4 */
	int	running;	/* +8: 1 = animate */
	int	scrollH, scrollV; /* +10 */
	int	speed;		/* +14: added to accum each tick, 256 = one step */
	unsigned accum;		/* +16 */
	int	firstFrame;	/* +18: index into gAnimFrames */
	int	unused14;	/* +20 */
	int	level;		/* +22: nesting level of "(" */
	unsigned char repeat[ANIM_LEVELS]; /* +24: pending repeats per level */
	unsigned char pos[ANIM_LEVELS];	/* +44: script position per level */
	unsigned char script[252];	/* +64 */
} AnimGroup;			/* 316 bytes */

/* the result of SaveFileSelector (like the Mac's SFReply) */
typedef struct {
	int	good;		/* +0: 1 save under name, 0 cancelled */
	char	name[16];	/* +2: file name + ".PIR" */
} SaveReply;			/* 18 bytes */

#define SAVE_TAG	0x6D506972L	/* 'mPir': the header of a saved game */

/* --- constants added by group X --- */

/* what Retire returns: what main() does next */
#define RETIRE_NEW_GAME		(-1)	/* the title menu and a new career */
#define RETIRE_PLAY_ON		0	/* "return to the pirate life" */
#define RETIRE_QUIT		1	/* back to the desktop */

/* the career loop's state (GameMainLoop): TownMenu / DividePlunder end the game */
#define CAREER_OVER		255

/* gDifficulty (CSt#7) */
#define DIFFICULTY_APPRENTICE	0
#define DIFFICULTY_JOURNEYMAN	1
#define DIFFICULTY_ADVENTURER	2
#define DIFFICULTY_SWASHBUCKLER	3
#define DIFFICULTY_DUELIST	4	/* the hardest level */

/* gRank (CSt#4 titles: Mr., Ensign .. Duke) */
#define RANK_DUKE		9	/* the highest */

/* gNationMatrix: the relation of two nations */
#define RELATION_WAR		(-1)
#define RELATION_PEACE		0
#define RELATION_ALLIANCE	1

#define NUM_NATIONS		4	/* Spain .. Holland (gNationMatrix, gRank) */
#define MAX_VILLAINS		4	/* gVillains */
#define MAX_RELATIVES		4	/* gLostRelative: CSt#13, the relatives rescued so far */
#define MAX_SITES		3	/* gHiddenSites: SITE_... */

/* City.daughter */
#define DAUGHTER_CLASS		0x0C	/* bits 2-3: her picture, ANIM_DAUGHT1 + class */
#define DAUGHTER_MARRIED	0x40	/* she married the player */
#define DAUGHTER_INFORMANT	0x80	/* she became the player's informant */

/* Villain.town and Villain.trail[] */
#define VILLAIN_TOWN		63	/* bits 0-5: the town */

/* a CaptainId (gPrisoners, Mission.pirate, Villain.id) */
#define CAPTAIN_RANK		0x07	/* bits 0-2: CSt#4[rank + 2]; not a gRank */
#define CAPTAIN_ID		0x7F	/* the id without the pirate bit */
#define CAPTAIN_PIRATE		0x80	/* a pirate; else a pirate hunter */


/* GetSteeringInput modes */
#define STEER_MODE_ZONE_KEYS	(-1)	/* as STEER_MODE_ZONE; a steering key re-centres the mouse */
#define STEER_MODE_MOUSE_POS	0	/* mouse movement; returns the re-centred position */
#define STEER_MODE_MOUSE_MOVE	1	/* mouse movement; returns its signs */
#define STEER_MODE_HEADING	2	/* a turn towards the mouse's heading from the centre */
#define STEER_MODE_ZONE		3	/* the screen third the mouse is in */

#define COLOR_BACKGROUND	6	/* the default bkColor (qdraw.c's BACK_COLOR) */

/* the choices of a "Yes / No" CStr menu (ShowCStrMenu) */
#define MENU_YES		0
#define MENU_NO			1

/* what Duel and Melee return */
#define FIGHT_LOST		(-1)
#define FIGHT_FLED		0
#define FIGHT_WON		1

/* --- constants added by group Z --- */

#define PLAYER_STATE_SIZE	260	/* bytes of gPlayerState (saved as one block) */

/* gCursors (SetCursor) */
#define CURSOR_ARROW		0	/* the cutlass (InitCursor) */
#define CURSOR_MAP		1	/* the blue cutlass of the treasure maps */
#define CURSOR_HOURGLASS	2	/* 2 / 3: an hourglass, animated */
#define CURSOR_BUSY		4	/* 4 / 5: the other hourglass, animated */

/* gDriveMode (filesel.c): where the game runs from */
#define ONE_FLOPPY	0
#define TWO_FLOPPIES	1
#define HARD_DISK	2

/* the resource files (gResFileNames, ResMap.fileIndex, OpenResFile) */
#define RES_FILE_A	0	/* APIRATES.REZ, disk A */
#define RES_FILE_B	1	/* BPIRATES.REZ, disk B */
#define RES_FILE_BOOT	2	/* OpenResFileWithDiskPrompt: file A, on the boot disk */

/* open() modes and the lseek() origin (MWC 3.0.5 has no fcntl.h) */
#define OPEN_READ	0
#define OPEN_WRITE	1
#define OPEN_RDWR	2
#define SEEK_START	0

/* --- constants added by group Y --- */

/* gEra: the 'City' / 'Main' resource of a period, year = 1560 + 20 * era (CStr 131) */
#define ERA_1560		0	/* "The Silver Empire" */
#define ERA_1580		1	/* no starting setups */
#define ERA_1600		2	/* "Merchants and Smugglers": tobacco from here on */
#define ERA_1620		3	/* "The New Colonists" */
#define ERA_1640		4	/* "War for Profit": sugar, and the frigate's name */
#define ERA_1660		5	/* "The Buccaneer Heroes": the default */
#define ERA_1680		6	/* "Pirates' Sunset" */

/* gHiddenSites (AddTreasureMapPiece, ShowTreasureMap; the CSt#140 titles) */
#define SITE_TREASURE		0	/* a pirate treasure: 5 pieces */
#define SITE_RELATIVE		1	/* a lost relative */
#define SITE_INCA		2	/* the lost Inca treasure: 4 pieces */

/* gTreasureFleetTown / gSilverTrainTown: not in the Caribbean (CSt#135: Spain / Peru) */
#define ROUTE_AWAY		0xFF

/* gVoyageResume and VoyageState.initState */
#define RESUME_NEW		0	/* a new voyage */
#define RESUME_SAVED		1	/* resume the voyage state (a loaded game) */
#define RESUME_UNDER_WAY	2	/* the engine block is set up */

/* gScreenTiles: the tile characters of the map view */
#define MAP_ROWS		25
#define MAP_COLS		40
#define MAP_GRID_WIDTH		40	/* gMapBlockGrid: blocks per row (4 map points each) */
#define MAP_VIEW_NORMAL		(-1)	/* DrawScreenTiles: the map, not a treasure map */

/* tile characters of gScreenTiles (Ghidra enum MapTile): 4 variants of each terrain */
#define TILE_TOWN_0		'P'
#define TILE_LAND_0		'T'
#define TILE_LAND_2		'V'	/* woods */
#define TILE_SEA_0		'X'	/* sea and shoals from here */

/* SetupCoastalBattle modes */
#define COAST_TOWN_ATTACK	0	/* the land battle of a town attack */
#define COAST_FORT_BATTLE	1	/* the sea battle against a town's fort */

/* the water colours of the map palette, cycled by sparkle.c */
#define COLOR_WATER_A		5
#define COLOR_WATER_B		11

/* the colour a picture's flag is drawn in: set to gNationFlagColors[nation] */
#define COLOR_FLAG		13

/* the x of a text window (DrawTextWindow, ShowTextWindow ...): centred on the screen */
#define WINDOW_CENTERED		(-1)

/* the calendar: gDay counts 360-day years of 30-day months */
#define DAYS_PER_MONTH		30
#define DAYS_PER_YEAR		360

/* gSteerDir bits: the steering directions (steer.c, sprite.c) */
#define STEER_LEFT	1
#define STEER_RIGHT	2
#define STEER_UP	4
#define STEER_DOWN	8

#define MSPR_NONE	0xFF	/* gSpriteFrame: no sprite */

/* --- constants added by group L2 --- */

/*
 * Colours of the standard palette by hue (the town and menu screens): a frame
 * colour of DrawWindowFrame or gNextFrameStyle is one of these too.
 */
#define COLOR_GREEN		2	/* food in the trade screen; the melee panel's frame */
#define COLOR_RED		4	/* the same entry as COLOR_HILITE */

#define SHIP_FORT		8	/* SR_TYPE of a town's fort (gMainTables.fortShip); CSt#11 calls it entry 9 */

#define HOF_SHOW_ONLY		(-99)	/* HallOfFame's title: only show the table */

/* the career loop's other states (GameMainLoop; CAREER_OVER ends it) */
#define CAREER_AT_SEA		0	/* sailing: ArriveAtTown 0, TownMenu leaving */
#define CAREER_IN_TOWN		1	/* ArriveAtTown entered the town; the town menu */

#define VILLAIN_TRAIL		4	/* Villain.trail[]: the towns he left; trail[-1] is Villain.town */

/* gTreasureFleetRoutePos / gSilverTrainRoutePos: stops 0..14 of the route are in the Caribbean */
#define ROUTE_STOPS		15	/* from here on the fleet / train is away (ROUTE_AWAY) */

#define MEN_PER_SHIP		8	/* the least crew a ship sails with: fewer, and one is abandoned */

/* the rows of the trade screen: TradeScreen's amounts[] and prices[] */
#define ROW_GOLD		0
#define ROW_FOOD		1	/* party mode: the men */
#define ROW_MEN			1
#define ROW_GOODS		2
#define ROW_CARGO2		3
#define ROW_CANNON		4	/* in pairs */
#define NUM_TRADE_ROWS		5	/* trade.c adds two rows in party mode */

/* the calendar of the eras: year = START_YEAR + YEARS_PER_ERA * gEra + gYearsInEra */
#define START_YEAR		1560
#define YEARS_PER_ERA		20
#define MONTHS_PER_YEAR		12	/* gMonth counts on through the years */

/* -------------------------------------------------------------- globals */

/* the career */
extern char gPlayerName[];
extern char gPlayerState[];		/* the 260 bytes of career state from gDifficulty on */
extern unsigned char gDifficulty;	/* 0..3 apprentice .. swashbuckler */
extern unsigned char gSetupId;		/* the 'Char' setup */
extern unsigned char gGameFlags;	/* GF_... */
extern unsigned char gEra;
extern unsigned char gSpecialSkill;	/* SKILL_... */
extern unsigned char gYearsElapsed;	/* gDay / 360 */
extern unsigned char gWounds;
extern unsigned char gDiscontent;	/* grows with time, lowers morale */
extern unsigned char gLand50Acres;	/* land / 50 acres */
extern unsigned char gLostRelative;	/* sister / father / mother / uncle */
extern unsigned char gMarried;		/* daughter class + 1 */
extern unsigned gPersonalGold10;	/* the personal share / 10 */
extern char gFame;
extern char gReputation[5];		/* per nation and the pirates (signed) */
extern unsigned char gRank[5];		/* per nation */
extern char gNationMatrix[4][4];	/* relations between the nations; < 0 war */
extern char gCareerEndInPort;		/* the career ended in port */
extern int gDay;			/* days since the era began (360-day years) */
extern int gMonth;
extern int gYearsInEra;

/* the party */
extern Party gParty;
extern Party gOtherParties[3];		/* parties split off by DivideParty */
extern char gPartyLocation;		/* LOC_... */
extern char gVoyageResume;		/* 0 new, 1 resume, 2 under way */
extern VoyageState gVoyageState;
extern unsigned gNearestTownDist;
extern int gTownAlert;
extern Handle gCargo2Name;		/* hides / tobacco / sugar */
extern char gPrisoners[MAX_PRISONERS];	/* CaptainIds, 0 = free */
extern Villain gVillains[4];
extern HiddenSite gHiddenSites[3];
extern Mission gMission;
extern LogEntry gLog[MAX_LOG];		/* the ship's log */
extern int gLogCount;
extern unsigned gLastEncounterDay;
extern unsigned char gNameListSel;	/* which CSt# of names: 0..3 */

/* the towns */
extern CityResource gCityData;
extern City gCities[];			/* gCityData.cities */
extern int gTownCount;			/* cityCount - 2 */
extern City *gCurrentCity;
extern int gCurrentCityIndex;
extern int gCityNation;			/* gCurrentCity->nation */
extern unsigned char gSavedCityIndex;
extern int gLastVisitedCity;
extern long gVisitFlags;		/* VF_... */
extern unsigned gMerchantGold;		/* 0xFFFF: not set for this town */
extern unsigned char gPortraitVariants[MAX_CITIES][4];
extern unsigned char gNationAlertTown[];
extern unsigned char gTreasureFleetTown, gTreasureFleetRoutePos;
extern unsigned char gSilverTrainTown, gSilverTrainRoutePos;
extern MainTables gMainTables;
extern unsigned char *gEncounterShip;	/* a ship record */

/* the engines */
extern EngineResult gEngineResult;
extern char gMoveHistory_gLandUnits[];	/* the melee's move history / gLandUnits */
extern char gScreenTiles[25][40];	/* the tile characters on the screen */
extern char gFencingMoves[];		/* 'Data' 1 */
extern unsigned char gMapBlockGrid[];	/* 'Data' 4: [25][40] block numbers */
extern unsigned char gMapBlocks[];	/* 'Data' 3: [256][8] rows of 4 2-bit points */
extern int gSpriteX[8], gSpriteY[8];	/* the engines' sprites */
extern unsigned char gSpriteFrame[8];
extern unsigned char gSpriteAttr[8];
extern Point gMouseRef;
extern unsigned char gSteerDir;
extern unsigned char gMouseHeading;
extern unsigned char gFirePressed;	/* the fire button or key is down */
extern int gMouseKeysEnabled;

/* the screen */
extern BitMap **gSpriteOffscreen;
extern Cursor gCursors[];
extern int gStandardPalette[16];
extern int gNationFlagColors[5];
extern long gDisabledChoices;		/* bit n greys out menu choice n */
extern int gNextFrameStyle;		/* frame of the next text window; -1 random */
extern int gWrapWidth;			/* text window wrap width */
extern char gAnimsRunning;
extern AnimGroup gAnimGroups[];
extern int gAnimGroupCount;
extern BitMap *gAnimFrames[];
extern int gScenePosH, gScenePosV;
extern int gSceneWidth, gSceneHeight;

/* the system */
extern int gMemSizeClass;		/* 0 below 512 KB free, 1 below 1 MB, 2 more */
extern int gHallOfFameFile;
extern int gGemdosKeyPoll;
extern char *gResFileNames[];
extern int protect_code_words;		/* in the protection code itself */
extern int crc_code_words;
extern int CRC16_Words[];		/* diskchk.s: the words the CRC covers */

/* ------------------------------------------------------------- routines */

extern unsigned XbiosRandom();		/* Random(); only the low 16 bits are used */
extern long GetSteeringInput();		/* a Point, in D0 */
extern Handle GetResource();
extern Handle NewHandle();
extern Ptr NewPtr();
extern long GetHandleSize();
extern Handle GetCStr();
extern Handle FormatHandle();
extern Handle FormatCString();
extern char *FormatIndString();
extern Handle BuildShipListText();
extern char *FameWord();

/* the C library (MWC 3.0.5 has no string.h) */
extern char *strcpy(), *strcat(), *strncpy(), *strchr();
extern double sqrt();

#endif
