/*
 * mapeng.c - the map-voyage engine (C_CODE 1): the C version of mapeng.s,
 * module 37 (0x2ADBC-0x2BC96), and the party blocks gParty and
 * gOtherParties[3].
 *
 * MapVoyageEngine sails the map on a VoyageState block until the voyage
 * ends.  The assembly keeps the block in A3, the engine base
 * (gEngineA5Base 0x37D1C = gParty - 0x2F4, ENGINE_BASE) in A5 and an
 * expression stack in A4, and leaves through MapVoyageEngineExit, which
 * unwinds to the engine's frame.  Here the block is a register pointer, the
 * expression stack becomes C temporaries, and the exit is a plain return:
 * the only jump to MapVoyageEngineExit is at the end of the frame loop, so no
 * longjmp is needed.  The tables are reached as ENGINE_BASE + the block's
 * offset fields, exactly as the assembly does (cityOfs, stormRecOfs,
 * partyOfs, spriteFrameOfs, moveHistoryOfs, resultOfs, tileMapOfs,
 * mainOfs2), with the same 16-bit wrap of the sums.  Logical and arithmetic
 * shifts and signed / unsigned compares follow the assembly one for one.
 *
 * The bsr helpers (MapEngineInitPosition, MapEngineNearestTown,
 * MapToScreenCoords, MapFindPartyAtPosition, MapPlaceOtherParties) are
 * static C functions with the block as an argument.  MapVoyageEngineExit
 * has no counterpart (its name is MapVoyageEngine within MWC's 15
 * significant characters, and nothing outside mapeng.s calls it).
 * SetCursorFromHeading keeps its stack-argument entry (seaeng.s calls it).
 *
 * Calls into other modules go through their stack-argument entries:
 * SinMulThunk / CosMul for SinMul / CosMulReg, XbiosRandom() % n for
 * RandomMod (the same Random() calls, none for n = 0).
 *
 * Data: gParty and gOtherParties[3] (contiguous: partyOfs + i * 28 walks
 * from one into the other) are defined in mapbss.s, BSS in module 37's
 * place as in the original. ENGINE_BASE (gParty - 0x2F4) moves with gParty,
 * and every offset the engines use must stay within -0x8000..0x7FFF of it;
 * C cannot place a global there (see mapbss.s).
 */
#define CCODE_FILE	1		/* see ccheck.c: the check build renames this file's functions */
#include "pirates.h"

#if C_CODE

/* the player's fleet and up to 3 land parties split off by DivideParty: mapbss.s */
extern Party gParty;
extern Party gOtherParties[3];

extern unsigned long gVblCount;
extern long GetSteeringInput();

/* gSpriteFrame / gSpriteX / gSpriteY slots of the map engine */
#define SPR_SHIP	4	/* the ship, or the party ashore */
#define SPR_WALKER	6	/* the party walking ashore (the ship stays in slot 4) */

#define FRAME_CLOUD	37	/* slots 0-3: the storm clouds, frames 37..40 */
#define FRAME_PARTY	43	/* slots 7, 5, 3: the other parties */
#define FRAME_WALK	46	/* 46 / 47: walking */
#define FRAME_LANDING	60	/* the first frame ashore */

/*
 * A storm record (24 bytes, records 1.. at moveHistoryOfs): fine x, y and
 * 20 bytes copied along unread.  The copy in the block (stormX ..) also
 * covers mouseCenter (+120), as in the assembly.
 */
typedef struct {
	long	w[6];
} StormRec;

/*
 * The block's map view origin applied to a fine position (x = map x * 256,
 * y = map y * 128): the sprite position on the screen, each axis clamped to
 * 0 (off the range 0..360 / 0..255).  0x2bb42
 */
static
MapToScreenCoords(b, x, y, sx, sy)
register VoyageState *b;
unsigned x, y;
int *sx, *sy;
{
	register int v;

	v = (y >> 3) - b->viewY + 44;
	if (v > 255)
		v = 0;
	if (v < 0)
		v = 0;
	*sy = v;
	v = (x >> 3) - b->viewX + 16;
	if (v > 360)
		v = 0;
	if (v < 0)
		v = 0;
	*sx = v;
}

/*
 * Voyage start: for a new voyage (initState 0) the fine position from
 * gParty's map point, heading 0x40 with the mouse put there, wind 0xC0.
 * Then frames to frames & 63, maxShipType = the largest type of the fleet,
 * the storm cloud frames into sprite slots 0-3, initState 2,
 * nearestStormDist 999, and the storm sprites cleared.  0x2ba2c
 */
static
MapEngineInitPosition(b)
register VoyageState *b;
{
	register unsigned char *base;
	register int i;
	register int n;

	base = (unsigned char *)ENGINE_BASE;
	if (!b->initState) {
		b->fineX = (base[b->partyOfs + 1] << 8) + 128;
		b->fineY = (base[b->partyOfs + 2] << 7) + 64;
		b->heading = 64;
		SetCursorFromHeading(64);
		b->windDir = 192;
	}
	b->frames &= 63;
	b->maxShipType = 0;
	n = base[b->partyOfs + 15];		/* gParty.shipCount */
	for (i = 1; i <= n; i++) {
		/* ships[i - 1] */
		b->scratch = base[b->partyOfs + i + 19] & 7;
		if (b->maxShipType < b->scratch)
			b->maxShipType = b->scratch;
	}
	for (i = 0; i <= 3; i++)
		base[b->spriteFrameOfs + i] = FRAME_CLOUD + i;
	b->initState = RESUME_UNDER_WAY;
	b->nearestStormDist = 999;
	((long *)gSpriteX)[0] = 0;
	((long *)gSpriteX)[1] = 0;
	((long *)gSpriteY)[0] = 0;
	((long *)gSpriteY)[1] = 0;
}

/*
 * cityOfs = the offset of the town nearest to the map point (NearestTown
 * over townCount towns) from the engine base.  0x2bb20
 */
static
MapEngineNearestTown(b)
register VoyageState *b;
{
	b->cityOfs = (unsigned)NearestTown(b->mapX, b->mapY, b->townCount) * 28 + b->citiesOfs;
}

/*
 * encounterParty = the number (1..3) of the first other party standing on
 * the map point, 0 if none.  0x2bb8a
 */
static
MapFindPartyAtPosition(b)
register VoyageState *b;
{
	register unsigned char *p;
	register int i;

	b->encounterParty = 0;
	p = (unsigned char *)ENGINE_BASE + b->partyOfs;
	for (i = 1; i <= 3; i++) {
		if (p[i * 28 + 15] && p[i * 28 + 1] == b->mapX && p[i * 28 + 2] == b->mapY) {
			b->encounterParty = i;
			break;
		}
	}
}

/*
 * Puts the other parties (gOtherParties[0..2]) into sprite slots 7, 5 and
 * 3, frame 43, at their map points.  0x2bbd0
 */
static
MapPlaceOtherParties(b)
register VoyageState *b;
{
	register unsigned char *p;
	register int i;
	register int slot;

	for (i = 1; i <= 3; i++) {
		p = (unsigned char *)ENGINE_BASE + b->partyOfs + i * 28;
		if (!p[15])
			continue;
		slot = 9 - i - i;
		((unsigned char *)ENGINE_BASE)[b->spriteFrameOfs + slot] = FRAME_PARTY;
		MapToScreenCoords(b, p[1] << 8, p[2] << 7, &gSpriteX[slot], &gSpriteY[slot]);
	}
}

/*
 * The sign of x as -1 / 0 / +1 (the assembly's sne / neg.b / ext).
 */
#define SIGN(x)		((x) > 0 ? 1 : (x) < 0 ? -1 : 0)

/*
 * Map-sailing engine on block (gVoyageState), one frame per 3 VBLs at
 * least, until an event, a town or the fire button ends the voyage; the
 * event code (VOYAGE_...) is left in gEngineResult.  Game rules: see
 * analysis/game_rules.md and mwc_library.md (gVoyageState, storms, speed,
 * going ashore).  0x2adbc
 */
MapVoyageEngine(block)
VoyageState *block;
{
	register VoyageState *b;
	register unsigned char *base;
	register int t;
	register int u;
	register int i;
	unsigned long deadline;
	Point dir;
	int n;
	int *view;

	b = block;
	base = (unsigned char *)ENGINE_BASE;
	for (;;) {
		/* 0x2add2: a new or resumed voyage */
		if (!(b->initState & 0xFE)) {
			b->noiseLevel = 252;
			b->frames |= 63;
			MapEngineInitPosition(b);
			if (b->arrivedByShip > 0)
				b->onLand = 1;
			b->arrivedByShip = 0;
		}
		b->frames++;
		b->eventCode = 0;
		b->prevFineX = b->fineX;
		b->prevFineY = b->fineY;
		deadline = gVblCount + 3;
		if (!b->onLand) {
			/* at sea: steer (a turn on even frames, half at skill 0) */
			b->shipFineX = b->fineX;
			b->shipFineY = b->fineY;
			if (!b->steerLockFrames) {
				PTLONG(dir) = GetSteeringInput(STEER_MODE_HEADING, b->heading);
				t = dir.h << 4;
				if (!b->skill)
					t >>= 1;
				if (b->frames & 1)
					t = 0;
				b->heading = b->heading + t & 255;
			} else
				b->steerLockFrames--;
			/* 0x2aea2: the target speed from the sail table of the largest ship type */
			t = ((unsigned)(b->heading + 8 - b->windDir) >> 4) & 15;
			t = ((char *)base)[(int)((b->maxShipType << 4) + (b->mainOfs2 + t))];
			t = ((unsigned)(5 - b->skill) >> 1) + t;
			t = t + t + t;
			if (700 > b->nearestStormDist)
				t <<= 1;
			if (b->skill << 6 > b->nearestStormDist) {
				/* in a storm: pulled towards the wind every other frame, half speed */
				if (!(b->frames + 12 & 31))
					b->scratch = 6;	/* a dead store: scratch = 0 below */
				if (!(b->frames & 1)) {
					u = (char)(b->windDir - b->heading);
					b->heading = b->heading + (SIGN(u) << 4);
					SetCursorFromHeading(b->heading);
				}
				t >>= 1;
			}
			/* 0x2af6c: the speed eases 2 towards the target; move */
			t -= b->speed;
			b->speed = b->speed + (SIGN(t) << 1);
			b->fineX = b->fineX + SinMulThunk(b->heading & 0xF0, b->speed >> 1);
			b->fineY = b->fineY - CosMul(b->heading & 0xF0, b->speed >> 1);
		} else {
			/* 0x2afd4: ashore: walk 2 per step, the walking sprite blinks */
			PTLONG(dir) = GetSteeringInput(STEER_MODE_ZONE, b->heading);
			b->walkDx = dir.h;
			b->fineX = b->fineX + (dir.h << 1);
			b->walkDy = dir.v;
			b->fineY = b->fineY + (dir.v << 1);
			base[b->spriteFrameOfs + SPR_WALKER] = (((unsigned)b->frames >> 1) & 1) + FRAME_WALK;
		}
		/* 0x2b02e: clamp the fine position to the map (x keeps its low bit) */
		t = (unsigned)b->fineX >> 1;
		if (t > 0x4F2C)
			t = 0x4F2C;
		if (t < 194)
			t = 194;
		b->fineX = (t << 1) + (b->fineX & 1);
		t = b->fineY;
		if (t > 0x6318)
			t = 0x6318;
		if (t < 210)
			t = 210;
		b->fineY = t;
		/* the ship frame by heading, + 0x30 for the large ships */
		t = ((unsigned)b->heading >> 4) & 15;
		if (b->maxShipType > 2)
			t += 48;
		base[b->spriteFrameOfs + SPR_SHIP] = t;
		/* 0x2b09e: near an edge of the view? */
		b->scratch = 0;
		t = ((unsigned)b->fineX >> 3) - b->viewX;
		if (t > 270)
			t = 0;
		if (t < 48)
			t = 0;
		if (!t)
			b->scratch = 1;
		t = ((unsigned)b->fineY >> 3) - b->viewY;
		if (t > 173)
			t = 0;
		if (t < 26)
			t = 0;
		if (!t)
			b->scratch = 1;
		if (b->scratch > 0) {
			/* 0x2b0fe: scroll: centre the view, 48 / 32 ahead when heading across */
			view = (int *)(base + b->resultOfs);
			t = ((unsigned)b->fineX >> 3) - 160;
			u = (char)b->heading;
			n = u < 0 ? -u : u;
			if (n > 96)
				n = 0;
			if (n < 32)
				n = 0;
			if (n > 0)
				t = 48 * SIGN(u) + t;
			t >>= 5;
			if (t > 150)
				t = 150;
			if (t < 0)
				t = 0;
			b->viewX = t <<= 5;
			view[0] = t << 1;
			t = ((unsigned)b->fineY >> 3) - 96;
			u = (char)(b->heading - 64);
			n = u < 0 ? -u : u;
			if (n > 96)
				n = 0;
			if (n < 32)
				n = 0;
			if (n > 0)
				t = 32 * SIGN(u) + t;
			t >>= 4;
			if (t > 188)
				t = 188;
			if (t < 0)
				t = 0;
			b->viewY = t <<= 4;
			view[1] = t << 1;
			EraseSprites();
			BuildMapView(view[0], view[1]);
			DrawScreenTiles(MAP_VIEW_NORMAL);
			CopyScreenToOffscreen();
			InitSeaSparkles(24);
		}
		/* 0x2b218: the sprites of the ship and the party */
		if (b->onLand > 0) {
			MapToScreenCoords(b, b->shipFineX, b->shipFineY, &gSpriteX[SPR_SHIP], &gSpriteY[SPR_SHIP]);
			MapToScreenCoords(b, b->fineX, b->fineY, &gSpriteX[SPR_WALKER], &gSpriteY[SPR_WALKER]);
			gSpriteAttr[SPR_WALKER] = 16;
			gSpriteAttr[SPR_SHIP] = 64;
		} else {
			MapToScreenCoords(b, b->fineX, b->fineY, &gSpriteX[SPR_SHIP], &gSpriteY[SPR_SHIP]);
			gSpriteY[SPR_WALKER] = 0;
			gSpriteAttr[SPR_SHIP] |= 112;
		}
		/* 0x2b294: the terrain under the party; a town ends the voyage */
		b->mapX = (unsigned)b->fineX >> 8;
		b->mapY = (unsigned)b->fineY >> 7;
		b->scratch = GetTerrain(b->mapX, b->mapY);
		MapFindPartyAtPosition(b);
		if (!b->scratch) {
			if (b->leftTownTile > 0) {
				b->eventCode = VOYAGE_END;
				b->leftTownTile = 0;
				if (!b->onLand) {
					b->arrivedByShip = 1;
					b->shipFineX = b->prevFineX;
					b->shipFineY = b->prevFineY;
				}
				MapEngineNearestTown(b);
				goto done;
			}
		} else
			b->leftTownTile = 1;
		/* 0x2b304: going ashore or back on board */
		u = (b->scratch & 1) ^ 1;		/* 1 = land */
		if (b->onLand != u) {
			b->frames |= 31;
			if (!b->onLand) {
				/* landing: the walker appears, the mouse goes to the centre */
				base[b->spriteFrameOfs + SPR_WALKER] = FRAME_LANDING;
				b->mouseCenter.h = 160;
				b->mouseCenter.v = 100;
				GlobalToLocal(&b->mouseCenter);
				SetMousePosition(&b->mouseCenter);
				gSteerDir = 0;
			} else {
				/* 0x2b370: into the sea: on board if near the ship, else stay */
				t = b->fineX - b->shipFineX;
				if (t < 0)
					t = -t;
				n = b->fineY - b->shipFineY;
				if (n < 0)
					n = -n;
				if (130 > n + t) {
					t = (b->walkDy << 6) + 64;
					if (b->walkDx < 0)
						t = -t;
					b->heading = t;
					SetCursorFromHeading(b->heading);
					b->speed = 0;
					b->steerLockFrames = 6;
				} else {
					b->fineX = b->prevFineX;
					b->fineY = b->prevFineY;
					u |= 1;
				}
			}
		}
		b->onLand = u;
		if (!b->onLand) {
			/* a dead store to scratch (overwritten by the storm loop), but a Random() call */
			t = XbiosRandom() % 256;
			if (!((b->scratch << 3 | 7) & t))
				b->scratch = 5 - ((unsigned)b->scratch >> 1);
		}
		/* 0x2b430: every 128 frames the wind turns towards 0x90..0xF0 */
		if (!(b->frames & 127)) {
			t = (int)(XbiosRandom() % 7) + 9;
			t = t - (int)((unsigned)b->windDir >> 4) + 1;
			b->windDir = (t >> 1 << 4) + b->windDir & 255;
		}
		/* 0x2b46a: every 128 frames the nearest town: alert, sail ho, crew check */
		if (!(b->frames + 4 & 127)) {
			n = b->cityOfs;
			MapEngineNearestTown(b);
			if (b->cityOfs != n)
				b->townAlert = 0;
			if (!b->onLand) {
				t = base[b->cityOfs + 1] - b->mapX;
				if (t < 0)
					t = -t;
				u = base[b->cityOfs + 2] - b->mapY;
				if (u < 0)
					u = -u;
				b->nearestTownDist = t = u + t;
				t = ((unsigned)b->townAlert >> 2) + t;
				if (8 > b->nearestTownDist)
					b->townAlert = b->townAlert + 8 - b->nearestTownDist;
				t -= 4;
				if (t < 0)
					t = -t;
				/* RandomMod(|t|): no Random() call for 0 */
				if (!(t ? XbiosRandom() % (unsigned)t : 0))
					b->eventCode = VOYAGE_SAIL_HO;
				/* gParty: fewer than 8 men a ship */
				if ((int)(base[b->partyOfs + 15] << 3) > *(int *)(base + b->partyOfs + 3))
					b->eventCode = VOYAGE_NONE;
			}
		}
		/* 0x2b542: every 64 frames each party eats; warn about the food, starve the others */
		if (!(b->frames + 2 & 63)) {
			register unsigned char *p;

			for (i = 3; i >= 0; i--) {
				p = base + (int)(i * 28 + b->partyOfs);
				if (!p[15] || !*(unsigned *)(p + 3))
					continue;
				t = p[9] << 8 | p[13];		/* foodTons:foodFrac */
				if ((unsigned)t >= *(unsigned *)(p + 3))
					t -= *(unsigned *)(p + 3);
				else
					t = 0;
				p[13] = t;
				p[9] = (unsigned)t >> 8;
				t = (unsigned)t / *(unsigned *)(p + 3);
				if (!i) {
					b->foodDays = t;
					if ((unsigned)t <= 20 && !(t & 3))
						b->eventCode = VOYAGE_FOOD;
				} else if (!t) {
					p[15] = 0;
					*(unsigned *)(p + 3) = 0;
					gSpriteX[9 - i - i] = 0;
				}
			}
		}
		/* 0x2b5d8: every 16 frames at sea a reef under the ship (tile 0x5E / 0x5F) */
		if (!b->onLand && !(b->frames + 1 & 15)) {
			t = ((unsigned)b->fineX >> 3) - b->viewX;
			if (t > 360)
				t = 0;
			if (t < 0)
				t = 0;
			u = ((unsigned)b->fineY >> 3) - b->viewY;
			if (u > 255)
				u = 0;
			if (u < 0)
				u = 0;
			t = 40 * ((unsigned)u >> 3) + ((unsigned)t >> 3);
			if ((base[b->tileMapOfs + t] & 0xFE) == 0x5E && 1 < b->maxShipType) {
				b->eventCode = VOYAGE_REEF;
				/* the last ship larger than type 1 is the one lost */
				n = base[b->partyOfs + 15] - 1;
				for (i = 0; i <= n; i++)
					if (1 < (int)(base[b->partyOfs + i + 20] & 7))
						base[b->moveHistoryOfs] = i;
			}
		}
		/* 0x2b6b8: the storms, records 1.. of the table at moveHistoryOfs */
		b->nearestStormDist = 9999;
		n = b->windStrength;
		for (i = 0; i <= n; i++) {
			b->stormRecOfs = (i + 1) * 24 + b->moveHistoryOfs;
			*(StormRec *)&b->stormX = *(StormRec *)(base + b->stormRecOfs);
			b->scratch = ((i << 2) + 6) << 1;
			b->stormX = b->stormX + (SinMulThunk(b->windDir, b->scratch) >> 1);
			b->stormY = b->stormY - (CosMul(b->windDir, b->scratch) >> 1);
			b->scratch = 0;
			t = ((unsigned)b->stormY >> 3) - b->viewY + 34;
			u = t;
			if (u > 255)
				u = 0;
			if (u < 0)
				u = 0;
			if (!u)
				b->scratch = 1;
			gSpriteY[i] = t;		/* not clamped */
			t = ((unsigned)b->stormX >> 3) - b->viewX + 8;
			u = t;
			if (u > 350)
				u = 0;
			if (u < 0)
				u = 0;
			if (!u) {
				b->scratch = 1;
				gSpriteY[i] = 0;
				t = 336;
			}
			gSpriteX[i] = t;
			t = b->fineX - b->stormX;
			if (t < 0)
				t = -t;
			b->stormDx = t;
			t = b->fineY - b->stormY;
			if (t < 0)
				t = -t;
			b->stormDy = t;
			/* max + min / 2 */
			if (b->stormDy > b->stormDx)
				b->stormDist = ((unsigned)b->stormDx >> 1) + b->stormDy;
			else
				b->stormDist = ((unsigned)b->stormDy >> 1) + b->stormDx;
			if (b->scratch > 0) {
				/* off the view: back in at the upwind edge */
				gSpriteX[i] = 336;
				gSpriteY[i] = 0;
				b->stormRespawnAngle = b->windDir - (int)(XbiosRandom() % 64) + 32;
				t = SinMulThunk(b->stormRespawnAngle, 230) + 168;
				if (t > 348)
					t = 348;
				if (t < 2)
					t = 2;
				b->stormX = (b->viewX + 160 - (t - 168)) << 3;
				t = CosMul(b->stormRespawnAngle, 160) + 134;
				if (t > 253)
					t = 253;
				if (t < 2)
					t = 2;
				b->stormY = (b->viewY + 100 + (t - 134)) << 3;
			}
			if (b->nearestStormDist > b->stormDist)
				b->nearestStormDist = b->stormDist;
			*(StormRec *)(base + b->stormRecOfs) = *(StormRec *)&b->stormX;
		}
		/* 0x2b93a: the sea noise follows the nearest storm, fades out ashore */
		t = (unsigned)b->nearestStormDist >> 2;
		if (t > 252)
			t = 252;
		u = b->noiseLevel;
		if (!b->onLand) {
			if (t >= u) {
				u += 6;
				if (t > u)
					t = u;
			} else {
				u -= 6;
				if (t < u)
					t = u;
			}
		} else {
			if (u >= 248)
				u = 248;
			else
				u += 4;
			if (t < u)
				t = u;
		}
		if (t > 252)
			t = 252;
		if (t < 0)
			t = 0;
		b->noiseLevel = t;
		PlayNoiseBurst(t);
		base[b->partyOfs + 1] = b->mapX;	/* gParty.x, .y */
		base[b->partyOfs + 2] = b->mapY;
		if (b->viewX | b->viewY) {
			if (b->onLand > 0)
				gSpriteAttr[SPR_WALKER] |= 16;
			else
				gSpriteAttr[SPR_SHIP] |= 48;
			MapPlaceOtherParties(b);
			AnimateSprites();
		}
		if (IsFireButton() || b->eventCode)
			break;
		while (deadline > gVblCount)
			;
	}
done:
	base[b->resultOfs] = b->eventCode;	/* gEngineResult.code */
}

/*
 * gMouseHeading = heading; puts the mouse on the circle of radius 100
 * around the screen centre (160, 100) in that direction.  0x2bc44
 */
SetCursorFromHeading(heading)
int heading;
{
	Point pt;

	gMouseHeading = heading;
	pt.v = CosMul(heading, -100) + 100;
	pt.h = SinMulThunk(heading, 100) + 160;
	GlobalToLocal(&pt);
	SetMousePosition(&pt);
}

#endif /* C_CODE */
