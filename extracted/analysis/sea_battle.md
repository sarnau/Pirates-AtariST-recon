# Pirates! (Atari ST) — the sea battle engine

Source: `decompiled/PIRATES_DAT.c` and `PIRATES_DAT.lst` (base 0x10000), checked against the assembly where the
soft-stack code matters. **[C]** confirmed by the code, **[L]** likely (mechanism certain, meaning inferred).

This file covers the engine: its block, its flow and frame logic, and the mechanics of sailing, gunnery and the
endings. The player-facing rules and the setup numbers are in `game_rules.md` **3.1** (encounter), **3.2** (setup),
**3.3** (speed), **3.4** (gunnery), **3.5** (surrender and end), **3.6** (boarding melee), **3.7** (town attack and
the fort battle) and **3.8** (captured ship). The byte-by-byte `SeaBattleBlock` table is in `mwc_library.md`
("SeaBattleBlock", "SeaBattleBlock: the remaining bytes"). The engine conventions (A3 / A4 / A5, soft stack, exit
stub) are shared with the sword fight and the voyage engine and are described in `land_and_melee.md` section 0.
Bugs and quirks are collected in `original_game_bugs.md`. `tools/sea_battle.py` renders the speed tables and the
turning animations into `images/sea_battle/`.

---------------------------------------------------------------------------------------------------------

## 1. Units [C]

* Heading `h` and wind direction `w`: 0–255 for a full circle, 0 = north (up the screen), 64 = east.
  `w` is the direction the wind blows *towards*: point of sail 0 (`h ≈ w`) is running before the wind.
* Position: 16-bit world units. The sprite position is `(x − viewX) >> 5`, `(y − viewY) >> 6`, so a unit
  north–south is worth half a unit east–west (the ST low-resolution pixel aspect).
* `SinMul(angle, r)` 0x2C7C4 = `r × sin(angle) / 256` from a 128-entry table of sin(0…180°) × 255 (unsigned bytes,
  `gSineTable` 0x3213C); the second half circle negates `r`. `CosMulReg(a, r)` is `SinMul(a + 64, r)`. A move by
  `s` along heading `h` is `x += SinMul(h, s); y −= CosMulReg(h, s)`.
* `Atan2(dx, −dy) >> 1` gives a heading. Atan2 0x17912 works in 512ths of a turn but ends with `asr.w #7`, so it
  returns a signed −256..255 (the second half circle comes out negative; only the exact axes give 0, 128, 256, 384).
  Every user reduces it mod 256 (`& 0xF0`, signed-byte differences, SinMul's `& 255`), so this changes nothing.

## 2. The block (`SeaBattleBlock`, 0xA0 bytes, all words) [C]

Summary; offsets and every field are in mwc_library.md.

| Group | Fields |
|---|---|
| Player ship | `playerX/Y` +0x02/+0x04, `playerHeading` +0x06, `playerGuns` +0x08, `playerCrew` +0x0A, `playerType` +0x0C, `playerQuality` +0x0E, `playerDamage` +0x12, `playerSails` +0x14 (+1 full, −1 battle), `sailChange` +0x16 (0, or 1..64 while changing), `playerTurnRate` +0x18 |
| Player broadside | `playerShotTimer` +0x2A, `playerShotX/Y` +0x2C/+0x2E, `playerShotDir` +0x34, `playerShotRange` +0x36 (closest approach so far), `playerReload` +0x3C, `playerShotHit` +0x54 |
| Battle | `windDir` +0x10, `windStrength` +0x1A (0–2), `dx/dy` +0x20/+0x22 (scratch), `bearing` +0x24, `speed` +0x26, `frames` +0x28, `viewX/Y` +0x30/+0x32, `range` +0x38, `event` +0x3A, `idleFrames` +0x3E, `crewElsewhere/gunsElsewhere` +0x40/+0x42, `fort` +0x44, `cityOfs` +0x46, `aiStance` +0x48, `tileMapOfs` +0x4A, `queuedSound` +0x58, `scratch` +0x1E |
| Enemy ship | `enemyTurnRate` +0x5E, `enemyX/Y` +0x60/+0x62, `enemyHeading` +0x64, `enemyTargetHeading` +0x66, `enemyDamage` +0x72, `enemyGuns` +0x74, `enemyCrew` +0x76, `enemyType` +0x78, `enemyReload` +0x7A, `enemyQuality` +0x7C, `enemySails` +0x7E (1 full, 0 battle) |
| Enemy broadside | `enemyShotTimer` +0x68, `enemyShotX/Y` +0x6A/+0x6C, `enemyShotDir` +0x6E, `enemyShotRange` +0x70, `enemyShotHit` +0x56, `enemyShotScreenY` |
| Shared tail (InitBattleStruct) | `mainOfs` +0x80, `spriteFrameOfs` +0x84, `moveHistoryOfs` +0x86, `resultOfs` +0x8A, `skill` +0x92 (battle difficulty D), `partyOfs` +0x94 |
| Set by SeaBattle | `enemyShipOfs` +0x98 (gEncounterShip − A5), `panelOfs` +0x9C (`gSeaPanelLayout` − A5 = 0xF8D2) |

Note the two sail encodings: the player uses ±1, the enemy 0/1. Unused bytes: +0x00, +0x1C, +0x4C, +0x5C, the tail
slots +0x82/+0x88/+0x8C/+0x9A, +0x9E.

`bearing` is recomputed every frame as the heading **from the enemy to the player** (in InitBattleShips it is first
the heading from the player to the enemy, used only to place the enemy). mwc_library.md's "player → enemy" applies
to that first use only.

## 3. Flow [C]

```
VoyageEvent 0x1C732 ─ SeaEncounter 0x1D93A (level) ─ StartSeaBattle(NULL, 0, level)        ; result ignored
AttackTown 0x10FC0  ─ fort ship record ─────────────── StartSeaBattle(&battle.sea, 1, 0)    ; 0 → attack ends

StartSeaBattle(battle, fort, level) 0x1F23E
  windStrength = rnd(3)
  with > 1 ship: CStr 159 menu (men ready = crew + 8 − 8·ships, cannon = min(cannon, men/4)), the pick is
                 swapped into gParty.ships[0]
  battle == NULL → a local 0xA0 block ; return SeaBattle(battle, fort, windStrength, level)

SeaBattle(battle, fort, wind, level) 0x1E424
  gVisitFlags = 0 ; open sea (1000 TILE_SEA_0 tiles) or the coast: SetupCoastalBattle(block, 1)
  InitBattleStruct(block, 3 = gunnery, level)    ; clears the block, skill = clamp(level + gDifficulty − gunnery, 0, 4)
  windDir = gVoyageState.windDir, windStrength, fort, cityOfs, enemyShipOfs, panelOfs, tileMapOfs
  load MSpr 22–25 (splash), MSPR_CANNON, 29–32 (explosion), MSPR_FORT ; panel ; sparkles ; flag colour
  loop: SeaBattleStep(block) ; outcome = SeaBattleStatusMessage(gEngineResult, …)   until outcome != 0
  outcome switch (section 9), log entry, gTownAlert += 24 − 2·gNearestTownDist when gNearestTownDist < 12

SeaBattleStep(battle) 0x298BE      ; engine: A3 = battle, A4 = soft stack, A5 = gEngineA5Base
  every frame: lea (−4,A6),A4 (the loop branches back to 0x298D4), event = 0, queuedSound = 0xFF
  frame 0: InitBattleShips, SeaBattleDrawStatusNumbers
  … frame body (sections 4–8) …
  until event != 0 ; then write back and leave through SeaBattleStepExit 0x2ADB0
```

SeaBattleStep returns on **every** event, including display events; SeaBattleStatusMessage handles those and
returns 0, and SeaBattle calls SeaBattleStep again (frames ≠ 0, so no re-initialisation). Each return writes back
to gParty: `crew = playerCrew + crewElsewhere`, `cannon = playerGuns + gunsElsewhere`,
`ships[0] = (playerDamage & 0xF0) + playerType`, and the "ship lost while fleeing" index into gMoveHistory[0]
(section 9).

**Engine registers.** As described in `land_and_melee.md` section 0. The bsr helpers take:
`InitBattleShips(battle @A3, exprSp @A4, a5Base @A5)`, `SeaBattleRecenterOrEscape(battle @A3, exprSp @A4, a5Base @A5)`,
`SeaBattleDrawStatusNumbers(battle @A3, a5Base @A5)`, `SeaBattlePlayPendingSound(battle @A3)`. SeaBattleStep's frame
slots are `savedSp` −0x4, `exprTop` −0x6, `exprNext` −0x8, `expr3` −0xA, `expr4` −0xC; the decompile keeps the live A4
in the register variable `exprSp`. The A5 accesses appear as `(&gEngineA5Base)[battle->partyOfs + n]`; with
`partyOfs` = &gParty − 1 − A5, `+3` is gParty.crew, `+5` cannon, `+0xF` shipCount, `+0x11` morale and `+0x14 + i`
is `ships[i]`. `cityOfs + 1/2/9` are the town's x, y and attitude; `enemyShipOfs + 0..4` the ShipRecord's type,
nation, crew/4, guns and quality.

**Status events** (`event`, shown by SeaBattleStatusMessage 0x1EFB2 with CSt#138 labels):

| event | Meaning | Display |
|---|---|---|
| 1 | player fired | "Reloading" (#0) |
| 2 | player guns loaded | "Guns loaded" (#1) |
| 4 | wind changed (and frame 4) | DrawWindInfo |
| 5 | contact | outcome |
| 6 | out of range / escaped | outcome |
| 7 | numbers redrawn (frame 0 and after every hit) | DrawShipDamage, which also detects a sinking (below) |
| 8 | sunset (idle) or aground | outcome |
| 9 | enemy strikes its colours | outcome |
| 10 | player sails start changing | "Lowering sail" (#5) when full, else "Raising sail" (#4) |
| 11 | player sails set | "Full sails" (#3) / "Battle sails" (#2) |
| 12 | enemy changed sails | #3 / #2 in the enemy column |

**Sinking is detected by DrawShipDamage** 0x1ECB8. It returns −1 when `playerDamage / 16 − 1 ≥ 4` (damage ≥ 80) and
otherwise −2 when the enemy's damage is ≥ 80, else 0 (assembly 0x1ED4C–0x1EDF6; the decompile types it `void` and
shows the value as `extraout_D0w`). SeaBattleStatusMessage returns that value for event 7, which ends the battle.

## 4. Setup: InitBattleShips 0x2AAB6 [C]

```
playerType    = ships[0] & 7 ; playerDamage = ships[0] & 0xF8
playerCrew    = min(crew + 8 − 8·shipCount, (type + 2)·32)    ; crewElsewhere = crew − playerCrew
playerGuns    = min(cannon, playerCrew >> 2, (type + 2)·4)     ; gunsElsewhere = cannon − playerGuns
playerQuality = clamp((morale >> 1) + 4, 0, 16)                ; morale is signed (asr: −3 → −2)
enemyGuns     = (|town attitude| & ~1) + rec.guns
enemyCrew     = ((|town attitude| & ~1) + rec.crew)·4
enemyType, enemyQuality = rec.type, rec.quality
turnRate      = 3 − (type + 2) >> 2                            ; both ships: pinnace/sloop 3, … galleons 1
playerSails   = −1 (battle sails)
bearing       = heading from the party's map position (x·256, y·128) to the town's (the current / nearest town)
player        = (16000, 16000); range = 2000 + rnd(3000), or 4000 against a fort (sprite slot 3 = FORT)
enemy         = player + range along bearing
playerHeading = bearing & 0xF0 ; enemyHeading = enemyTargetHeading = playerHeading + 0x80   ; head-on
viewX/Y       = player − (160·32, 152·64)                      ; player sprite at (160, 152)
```
So the enemy starts in the direction of the town the encounter belongs to, coming straight at you.

## 5. Wind, sails and steering [C]

**Steering** (`GetSteeringInput(2, playerHeading)`: mouse heading, keys or joystick). The frame deadline
`gVblCount + 4` is taken just before this call. On even frames `playerHeading += playerTurnRate × steer` (steer
−1/0/+1).

**Sails.** On even frames with no steering input, a vertical input asks for a sail setting: up (−1) → full (+1),
down (+1) → battle (−1). If that differs from `playerSails` and no change is running: event 10 and
`sailChange = 1`. The counter already steps to 2 in that frame and the change ends when it reaches 64 (63 frames),
then `playerSails = −playerSails` and event 11. **While the sails
are changing, the reload counter does not run.** A right click in the sea battle (event 12 in
`GetSteeringInput` 0x17E5C, `gRightClickPulse` 1 → 2 → 0) returns up, up, down on three consecutive calls, one per
frame. From battle sails one of the two "up" frames is even, so a right click always sets full sails. From full sails
only the "down" counts, and it falls on an even frame only when the click did: a right click lowers the sails on
about half of the clicks (keys and joystick are held for several frames and are not affected). Frame 4 forces battle sails
again (event 4).

**Speed** (the same code for both ships; enemy differences marked):
```
column = ((h + 8 − w) >> 4) & 15                  ; 0 = running before the wind, 8 = head to wind
s = Main.speed[type][column]                      ; signed bytes, Main +0x000
enemy only: if skill == 0: s −= 1
s = s·4 − damage/4
full sails: s += s >> 1                           ; ×1.5 (player playerSails > 0, enemy enemySails > 0)
s = (s << 3) / (8 − (3 − turnRate)·windStrength)  ; signed SDiv
s = clamp(s, −24, 80)
panel: s >> 2 at gSeaPanelLayout.playerSpeedX / enemySpeedX
s < 0: the ship moves |s| along w (drifts down-wind) instead of along h
```
The wind divisor leaves the pinnace and sloop (turn rate 3) unaffected, speeds the turn-rate-2 ships by 8/7 and 8/6,
and the galleons by 8/6 and 8/4 (×2 in a strong wind). The speed table per era is in `images/sea_battle/sailing_speed.txt`
and the polar charts `sailing_speed_<year>.svg`: the fore-and-aft rigs (pinnace, sloop, barque) still make way close
to the wind; the square riggers have −1 head to wind and are fastest on a broad reach. Only the frigate's row changes
between eras (better from 1640 on).

**Wind change**, every 1024 frames (`(frames & 0x3FF) == 0`):
```
w' = (w + (rnd(3) − 1)·16) & 0xFF                 ; one point of 16 left, none, or right
if w' != w: w = w' ; windStrength = clamp(windStrength + ((rnd(4) − 1) >> 1), 0, 2) ; event 4
```
so the strength changes only when the direction does: −1 25 %, 0 50 %, +1 25 %. **[run]** 23 checks with the frame
counter poked to k·1024 − 2 (k = 1 … 25) gave 10 changes, every one as above, including the clamp at 0 and the cap
at 2; the strength roll is skipped when the direction stays (`runtime_verification.md`, second campaign).

**Sprites.** Ship image `((h + 8) >> 4) & 15`, + 0x30 for types > 2: BARQnn (MSpr 0–15) for pinnace, sloop and barque,
GALLnn (MSpr 48–63) for the larger ships. Slots: 1 player ship (gSpriteAttr 0x70), 3 enemy ship (attr 0x80), 4 / 6 the
player's ball and its splash, 5 / 7 the enemy's, 2 / 0 the explosion on a hit (on the enemy / on the player).

**View.** A ship whose sprite x leaves 32..312, or y leaves 52..178 (player) / 48..172 (enemy), calls
SeaBattleRecenterOrEscape 0x2A932:
* at sea, or in the first 16 frames of a fort battle: every coordinate is shifted so that the player is at 16000,
  `viewX/Y` are recentred on the midpoint of the two ships (sprite (180, 122)), and `frames |= 3`;
* in a fort battle after frame 16: event 6, the write-back, and SeaBattleStepExit (you sailed out of the harbour).

The `frames |= 3` moves the frame counter forward to the next value below a multiple of 4. Since every periodic
check (2, 4, 64, 1024 frames) falls on a multiple of 4, none is skipped; they only come up to 3 frames early. Its
purpose is not visible in the code.

## 6. Range and the enemy AI [C]

After the player's move:
```
lead  = speed·(range >> 7)                                     ; the player's speed
dx, dy = (player + lead along playerHeading) − enemy           ; where the player will be
bearing = Atan2(dx, −dy) >> 1                                  ; enemy → that point
range = max(|dx|, |dy|) + min(|dx|, |dy|)/2
range < 500 + 512·fort  → event 5 (contact)
range > 8000            → event 6 (out of range)
```
`range` is therefore measured to a lead point, not to the player's position. It drives contact, escape, the AI and
the surrender test. (The broadside hit tests in section 7 use the true distance of the ball.)

**AI** (not in a fort battle), every 64 frames (`(frames & 0x3F) == 0`): the stance index (formula in
`game_rules.md` 3.5) is
```
s = 27·(((d + d/4) >> 12)), d = range − 8·(frames & 0x7F)  (16-bit unsigned)
  + 9 / + 9  enemy damage < player damage/2 + 1 / < 2·player damage
  + 3 / + 3  enemy guns > player guns/2 + 1 / > 2·player guns
  + 1 / + 1  enemyCrew·enemyQuality/8 > player crew/2 + 1 / > 2·player crew
s == 0 and range < 1024 → event 9 (the enemy strikes)
aiStance = Main[0x80 + s] (0..2) ; enemySails = (aiStance & 1) ^ 1 (event 12 if changed;
                                   skipped when another event is already set in this frame)
```
With `frames & 0x7F == 64`, d = range − 512; for range < 512 it wraps and gives a fourth range row, so bytes
Main +0xD1…+0xEB (garbage) are read (open_data.md, original_game_bugs.md).

The target heading:
```
stance 1 (broadside): t = bearing + 64
                      if |(t − enemyHeading) as signed byte| > 64: t += 128     ; the nearer beam
                      if |(t − w) as signed byte| > 0x5F:           t += 128     ; not into the wind
stance 0 / 2:         t = bearing + stance·64                                    ; 0 close in, 2 run away
                      t = w + clamp((t − w) as signed byte, −80, 80)              ; at most 80 off the wind
enemyTargetHeading = t & 0xF0
```
On even frames the enemy turns by `enemyTurnRate` towards it. A hit by the player also sets
`enemyTargetHeading = windDir` (the enemy falls off before the wind until the next AI step).

## 7. Broadsides, reload and damage [C]

**Player fires** when `playerShotTimer == 0`, fire is pressed, `playerReload == 0` and `playerGuns > 0`:
```
playerShotDir   = ((playerHeading + 8) & 0xF0) + 64·sign((playerHeading − bearing) as signed byte)   ; the beam facing the enemy
playerShotTimer = −48 ; ball at the ship ; playerShotRange = 19999
playerReload    = |0x90 − 8·playerQuality|                     ; 144 … 16 frames
queuedSound = SND_CANNON ; event 1
```
**Enemy fires** when its shot timer is 0, it has guns, `enemyReload == 0` and the player is within 6 of its beam
(`| |(bearing − enemyHeading) as signed byte| − 64 | < 6`). A fort first sets `enemyHeading = bearing + 60 + rnd(8)`,
so it always has the player on its beam. `enemyShotDir = enemyHeading ± 64`, `enemyReload = 0x90 − 8·enemyQuality`
(no absolute value; the counter moves towards 0 from either side), sound SND_CANNON_ENEMY.

**Flight** (both sides): while the timer is < 1 it rises by 1 a frame and the ball moves 128 units along its
direction. Its distance to the target ship `max + min/2` is tracked; while it shrinks it is stored as the shot
range. The first frame it grows, the ball has passed its closest approach and the shot resolves (timer = 1):
```
player ball hits if closest < 500 − 75·skill
enemy  ball hits if closest < 64·(skill + 1)
```
A ball that has not resolved after 48 frames (6144 units) simply ends. After a resolve the timer counts 1..15 for the splash (MSpr 22–25, slot 6 / 7) or the explosion on the ship (29–32,
slot 2 / 0). The ball is drawn `| |timer + 24| − 24 |` above its shadow (capped at range/128): an arc. When the
player's reload reaches 0 while the ball is still flying, it is held at 1 until the shot is over; then event 2.

**Damage on a hit** (formulas as in `game_rules.md` 3.4; the order of operations matters in 16-bit integers):
```
target.damage += 4·guns / (target.type + 2), halved if the target is under battle sails
                 (player target: playerSails < 0; enemy target: enemySails == 0); not applied to a fort
target.crew   −= ((target.crew·guns / (target.type + 3))·4 + rnd(64)) >> 6       ; player crew clamped 1..999
target.guns   −= ((target.guns·4·guns) / (target.type + 3) + rnd(64)) >> 6
idleFrames = 0 ; sound SND_SHIP_HIT (a miss: SND_SHOT_MISS) ; SeaBattleDrawStatusNumbers → event 7
```
The fort's crew and guns are reduced by hits, its damage never: a fort cannot be sunk. `idleFrames` counts frames
since the last hit; more than 1500 gives event 8 ("after a long chase the sun sets").

**Timing.** A frame lasts at least 4 VBL (`gVblCount` ≥ deadline + 4 at the end, deadline taken at the start;
skipped while `gSamplePlaying`): at most 12.5 frames/s at 50 Hz. So the sunset comes after at least 2 minutes
without a hit, a wind change at most every 82 s, a reload of 144 frames is 11.5 s. Frame 2 also waits 5 ticks.

## 8. The fort battle [C]

AttackTown, in port at a town with forts, builds `gMainTables.fortShip` (type 8, the town's nation, crew
(soldiers10 + 1)/2, guns (forts & 7)·12, quality 0) and calls `StartSeaBattle(&battle.sea, 1, 0)`. In the engine
`fort = 1` changes:
* the coast is drawn with `SetupCoastalBattle(block, 1)`; the enemy sprite is the FORT and it never moves;
* start range 4000; contact at range < 1012;
* the player's sprite position is checked against the tile map (`tileMapOfs` = gScreenTiles): a tile without bit 3
  (land) gives event 8 (aground), or event 5 (landing) if range < 2000;
* leaving the view after frame 16 is event 6;
* the fort always aims (above), is never damaged, and the AI / surrender block does not run.

Afterwards AttackTown sets `soldiers10 = enemyCrew/10 + (soldiers10 + 1)/2` and the assault's
`menP = gCrew − crewElsewhere`: only the flagship's men storm the town (`game_rules.md` 3.7).

## 9. Outcomes [C]

| outcome | At sea | Against a fort |
|---|---|---|
| 5 contact | `Boarding(block)` 0x1F118 (melee, game_rules 3.6). Won → `CaptureShip(enemyType, enemyDamage, (enemyGuns + 1) & ~1)`, log type 4. Lost or fled → gTownAlert += 16, gFame −= 2. Returns 1 either way | the landing: gTownAlert += 16, gFame −= 2 (the same branch as a failed boarding, assembly 0x1E832–0x1E858), returns 1 → the assault follows |
| 6 out of range | if a ship index was stored (below): `CSTR_FLEE_BATTLE_UNDAMAGED_ENEMY` with that ship's type, `RemoveShip(i, 0, fort)`; else `CSTR_SHIP_SAILS_OUT_RANGE`, or `CSTR_USING_FULL_SAILS_SKILLFUL` when aiStance == 2 | `CSTR_ACCURATE_SALVO_CANNON_FIRE` (driven off), returns 0 |
| 8 | `CSTR_AFTER_LONG_CHASE_SUN` (sunset) | `CSTR_BEACH_SHIP_FAR_FROM` (aground away from the town) |
| 9 strike | the ship's picture, `CSTR_APPROACH_ENEMY_SHIP_WHITE`, then CaptureShip as for 5, returns 1 | (cannot occur) |
| −2 enemy sunk | ANIM_SINKING, `CSTR_ENEMY_SHIP_CATCHES_FIRE`; gCurrentCity prosperity −10 (floor 0) | (cannot occur) |
| −1 flagship sunk | ANIM_SINKING, `CSTR_SHIP_HOLED_DOZEN_PLACES`, `RemoveShip(0, 0, fort)`, gWounds += 1 | same |

Then, at sea, `AddLogEntry(logType, shipName + nation·16)` (6, or 4 after a capture), and after any battle within 12
of a town `gTownAlert += 24 − 2·gNearestTownDist`.

**The ship lost while fleeing** is chosen at every write-back: when `fort + (aiStance & 2) + (enemyDamage & 0xF0)
== 0` (at sea, the enemy not running away and less than 16 damage), the ship among `ships[1..shipCount−1]` with
the highest `type & 7` (the first on a tie, so the largest, slowest one) is stored in gMoveHistory[0]; otherwise
0xFF. Only outcome 6 reads it. A lone flagship is never lost this way.

**Follow-ups.**
* `CaptureShip(type, damage, guns)` 0x1DE5A: the capture dialog, the keep / replace-a-ship menu (a 9th ship goes
  through `gParty.spareShip`), the cargo through `TradeScreen(TRADE_LEAVE)`, the sailors who join, a named Spanish
  captain's information or ransom. Rules in `game_rules.md` 3.8.
* `SackTown` 0x15830 follows the town melee (`game_rules.md` 3.7), not the sea battle itself.
* `RemoveShip(index, …)` 0x194C8 takes the ship's share of the cargo with it (`game_rules.md` 3.8).
