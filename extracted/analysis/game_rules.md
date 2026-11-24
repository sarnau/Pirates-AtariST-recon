# Pirates! (Atari ST, 1989) — game rules from the code

Source: `decompiled/PIRATES_DAT.c` / `.lst` (base 0x10000). Names of globals as in `game_data.md`.
All gold amounts in the code are **gold ÷ 10** ("gold10") unless noted; the UI prints them with a trailing `0`.
Integer arithmetic is 16-bit C (division truncates toward zero). `R()` = `XbiosRandom` = XBIOS `Random() >> 8`
(a 16-bit value); `R() % n` is written `rnd(n)`. `rnd64()` = `RandomMod(64)` = `Random() % 64`.

Confidence: **[C]** = read directly from code, **[L]** = likely (interpretation of a field or of obscured code),
**[?]** = not decoded, **[run]** = also reproduced in the Hatari emulator (see `runtime_verification.md`: merchant
prices and embargo, recruiting, info seller, letter of marque, daughter, Promote, the plunder wrap, sea-battle speed
and turning, DividePlunder, PlacePartyNextToTown and the melee aiDelay all matched).

New global names used below (proposals):

| Address | Proposed name | Evidence |
|---|---|---|
| 0x39BD4 | `gCities` (record 0; `+9` = `favour`, `+0xB` = daughter byte) | `gCityData.cities[0].nation` = +3 nation etc. |
| 0x39BB2 / 0x39BC2 | `gTreasureFleetRoute[16]` / `gSilverTrainRoute[16]` | `AdvanceTreasureRoute` calls |
| 0x3A072 | `gMonth` (`gDay / 30`, written only by `AdvanceDays` at a month boundary: 0 = January from a new career until then — bug 1.11 in original_game_bugs.md) | `AdvanceDays` |
| 0x3A498 | `gYear` (years since era start; `+25` = age) | year printing `gEra*20 + gYear + 1560` |
| 0x3A49C | `gCityNation` (nation of current town / encountered ship) | |
| 0x3A496 | `gDistToTown` = Ghidra `gNearestTownDist` (\|dx\|+\|dy\| in map points to the nearest town, set by SailVoyage) | MapVoyageEngine |
| 0x3A4A0 | `gAlert` = Ghidra `gTownAlert` (alert of the nearest town; +8−dist per 128 frames within 8, reset when the nearest town changes) | used for hidden gold |
| 0x3A59C / 0x3A59D | Main+0xF8 `gDiplomacyDivisor`, Main+0xF9 `gSpainTradeLimit` | |
| 0x3A635 | Main+0x191 treasure-fleet gold factor | |
| 0x3E4AE | `gFame` (signed; "cowardly … infamous", CSt#6) | `FameWord` |
| 0x3E4BE | `gWife` (0 none, 1–4 = daughter class + 1) | `GovernorsDaughter` |
| 0x3E4BF | `gInformants` | |
| 0x3E4C0 | `gWounds` | `CapturedByEnemy`, sinking |
| 0x3E4C5 / 0x3E4C6 | treasure-fleet / silver-train route position | |
| 0x3E4A9 / 0x3E4A8 | treasure-fleet / silver-train current town (0xFF = none) | |
| 0x3E522 | `gMerchantGold` (merchant purse cached per visit, −1 = new) | |
| 0x3E524 | `gVisitFlags` (1 governor done, 2 tavern done, 8 sneaked in: no plunder division) | TownMenu, ArriveAtTown |
| 0x3D5A4…A8 | `gMission` {type, origin, target, nation, pirate} | `Missions` |
| 0x3A484[8] | `gPrisoners` | ransom / governor |

---------------------------------------------------------------------------------------------------

## 1. Trade

### 1.1 Merchant prices and stock — `0x10602 VisitMerchant` [C]

```
if gCityNation == Spain and city.prosperity > gSpainTradeLimit + 25*gRank[Spain]:
    "We do not trade with pirates!" (CStr 147) — no trade
(ship sale / repair menus first, see 1.3)

c = city.prosperity * (6 + |6 - gMonth|) / 6          ; double; Jul = ×1, Jan = ×2
for i in 0..3:        ; 0 = merchant gold, 1 = food, 2 = goods, 3 = 2nd cargo
    stock[i] = (city.citizens + 10) * c / 150          ; citizens = city+6 (hundreds)
    stock[i] += rnd(stock[i])
    price[i] = int(c/50 + 3 - i/2)                     ; food c/50+3, goods & cargo2 c/50+2
    if city.flags & (1 << (3-i)):  price[i] = price[i]/2 + 1      ; cheap: 0x04 food, 0x02 goods, 0x01 cargo2
    if i > 1 and city.flags & (1 << (6-i)): price[i] *= 2         ; dear: 0x10 goods, 0x08 cargo2
stock[0] = min(stock[0] * 15, 2500)        ; merchant's purse, gold10 (max 25 000 gold)
price[0] = 1; price[4] (cannon) = 5; stock[4] (cannon) = 0
if gMerchantGold != -1: stock[0] = gMerchantGold   ; purse persists while you stay in this town
```

* `gSpainTradeLimit` = Main+0xF9 of the era's Main resource (ids 0, 2–6): 1560 → 105, 1600 → 150, 1620 → 135, 1640 → 110, 1660 → 115, 1680 → 145 [run: 1660 read 115; refused at prosperity 116 + 25·rank].
* Prices are in gold10 per ton (food, goods, cargo2) and per **pair** of cannon (`5` = 50 gold per 2 cannon).
  The town has **no cannon for sale** (stock 0): cannon can only be sold.
* The town flags 0x01–0x10 (city byte +0, see game_data.md) are these trade specialities: cheap 0x04 food,
  0x02 goods, 0x01 cargo2; dear 0x10 goods, 0x08 cargo2. The dear test runs only for i > 1, so 0x20 (food dear)
  has no effect; the i = 0 test (0x08) only touches price[0], which is then overwritten with 1. A town with both
  bits gets `(p/2 + 1)*2`. [C]
* Buy and sell use the **same price** (CSt#18 has a single "Price" column).

### 1.2 Exchange screen — `0x2214E TradeScreen`, `0x22964 TradeLoop`, `0x22312 DrawTradeScreen` [C]

Generic "two columns" screen used for Merchant (mode 0), Overboard (1), Leave behind/ship capture (2),
Town plunder (3), Divide/Join party (−1); title from CSt#29.

```
hold_free = gFleetPoints*10 - goods - cargo2 - cannon/2 - food_hi       ; tons
gFleetPoints = Σ ships ((type & 7)*2 + 2)  → capacity 20, 40 … 160 tons per ship
buy one unit : needs price <= gGold10, town stock > 0, hold_free > 0
               gGold10 -= price; town_gold += price
sell one unit: needs player has it and town_gold >= price
               gGold10 += price; town_gold -= price
(click-and-hold repeats; the fast-click variant buys/sells the maximum in one step)
```
Food in the hold is `gFoodHi` tons; one ton = 256 man-days (see 5).
Plunder mode adds the shown gold (`gold pieces plundered!`) to `gGold10` and items have price 0. The code means to cap at 65535, but the add is 16-bit, so a large plunder wraps around instead (bug at 0x2247A).

### 1.3 Ship sale and repair — `0x10B3C ShipPriceList` (called from `VisitMerchant`) [C]

```
t = ship & 7 (0 pinnace … 7 galleon), d = ship >> 4 (damage 0..)
sell price   = (10 - d) * (t + 1) * 5      gold10      ; only if gShipCount > 1
repair price = d * (t + 1) * 5             gold10      ; repair clears the damage nibble
```
Ship type 5 is shown as "Fast galleon" before era 4 and as "Frigate" from era 4 (`ShipTypeName`).

### 1.4 What trade does to the town [C]

After leaving the merchant: if |gGold10_after − gGold10_before| > 20 (200 gold):
`prosperity = min(255, prosperity*19/20 + 12)` (moves prosperity towards 240).

### 1.5 Town economy over time — monthly, `0x11E1E TownGrowth` [C]

For each town, with probability 1/4 per month:
```
prosperity += rnd(255 - prosperity) >> 5          (if < 255)
r = rnd(prosperity)
citizens  += (r + gMonth*24) >> 8
g = (r * citizens) >> 9 ;  if Spanish: g >>= 1 ;  gold += g      (byte, may wrap)
t = (citizens + g)/2 - soldiers
soldiers += 1 if t > 0 (soldiers < 255);  soldiers -= 1 if t < 0 (soldiers > 0)
```
Monthly random events (`0x12214 TownEvent`): town = `R() & 63` (if < town count), event `rnd(5)` (log CSt#128 11…15):
0 Indians attack: soldiers /= 2 · 1 New gold mine: prosperity += 64, gold += 12 (cap 255) ·
2 Malaria: soldiers /= 2, citizens /= 2 · 3 New governor: favour = 0, new daughter · 4 Pirates plunder: gold = 0, prosperity −= prosperity/4.
The town's "known" flag (0x80) is cleared.

`0x11F1C TownConquest`: town B is taken by the nation of a random town A if the nations are at war,
`2*B.soldiers < A.soldiers` and `|dx|+|dy| < 150` (not the player's current town).
`0x12074 DiplomacyEvent`: `r = rnd(gDiplomacyDivisor)`; if `r < 28`: nations `a = r&3`, `b = (r>>2)&3`, step
`±1` (`((r>>3)&2) − 1`) applied to `gNationMatrix[a][b]` (−1 war, 0 peace, +1 alliance, log 16/17/18).
When an alliance forms, nation `a` offers pirate amnesty (log 10): `rep[a] = max(rep[a], −3)`.

---------------------------------------------------------------------------------------------------

## 2. Crew

### 2.1 Tavern recruiting — `0x21DAC TavernRecruit` (inside `0x22030 VisitTavern`) [C]

```
n = (citizens + rnd(citizens)) * (gFame + 7 - gDifficulty) / 9
min_n = (4 - gDifficulty) * 6                         ; 24/18/12/6
if gCrew < 4*min_n and n < min_n: n = min_n
max_crew = (gFleetPoints + gShipCount*2) * 16         ; = Σ (type+2)*32
n = min(n, max_crew - gCrew)
offer (CStr 276, rank title + fame word) only if n >= 3 and not yet recruited this visit
```
Other tavern items: information seller (CStr 277, `0x21EFE`, price p = `rnd(10)+5` gold10; p = 5 means no seller — VisitTavern's loop stops and TavernInfoSeller returns 0 — so a seller asks 6–14 gold10 and appears 9 times in 10 [run]; reveals a random unknown town),
treasure-map seller (`0x21FB2`, 1 in 5, CStr 278, 500 gold), lost-relative news.

### 2.2 Dividing the plunder — `0x10296 DividePlunder` [C]

```
share     = int(0.8 * gGold10 / gCrew + 0.5)                       ; gold10 per crewman (CStr 280)
mood      = min(3, int(sqrt(share) / 2.3))  → CSt#10 angry/unhappy/pleased/happy
gFame     = (gFame + int(sqrt(share)) + 1) / 2
portions  = (gDifficulty & 3)*2 + 2                                 ; 2/4/6/8 officer's portions
captain   = gGold10 * (gDifficulty + 1) / 20                        ; 5/10/15/20 % of the hoard (CStr 281)
gPersonalGold10 += captain
```
Then `CheckCareerOver` checks forced endings (famous expedition → CStr 284; health "poor" → CStr 285, see 4.6),
CStr 282 offers "plan another expedition / retire" and (difficulty < 3) "advance to next level" (CStr 89).

New expedition — `0x10570 NewExpedition` + `0x1919E ResetParty(personal)` [C]:
CStr 283, `gDiscontent = −16`, 4 × 26 days pass (104 days), then
```
gGold10 = personal/10 (with argument 0: personal −= personal/10 first — used after shipwreck/prison)
flagship = old flagship type (damage cleared), only one ship
gCannon = type*2 + 6 ; food = 15 tons ; goods = cargo2 = 0
gCrew = gFame + 16 ; gDiscontent = 0
```
(Note: `DividePlunder` passes `gGold10`, which is still the full hoard — the next voyage starts with a tenth of it as working capital.) [C]

### 2.3 Morale and discontent [C]

`0x1841A ComputeMorale` (called each month and on load):
```
gMorale = int(2 * sqrt(gGold10 / gCrew)) - gDiscontent + 4 - gDifficulty        ; signed byte
```
Status word: CSt#10[`gMorale/4 + 1`] (clamped).

Monthly (`0x1262A MonthlyUpdate`): `gDiscontent += 1` (`+2` if gGold10 > 32767);
`gFame -= gFame >> 3`; reputation clamped to ±100; `gPersonalGold10 += gLand50Acres/2` (land income: 5 gold per 50 acres per month).
Capturing a ship: `gMorale += 1 + (enemy quality > 5)` (`CaptureShip`).

### 2.4 Desertion and mutiny [C]

* Leaving a town (`0x101A6 LeaveTown`): `deserters = (3 - gMorale) * gCrew / 15` (only if > 1; ≤ crew−1) — CStr 145.
* Monthly at sea (`0x1861A AdvanceDays`):
  * `gMorale < −3` → mutiny duel (CStr 264, fencing duel `Duel(0x67,…)`), `gCrew/3` men leave, `gFame −= 4`.
  * `gMorale < 0` → warning CStr 265 (discontent < 12) or CStr 336.
* Starvation (`0x1C732`, map event 2): when food runs out: CStr 307, `gCrew/3` desert, food reset to 5 tons.
* Leaving men take their share of the gold: `CrewLeaves(n)`: `gGold10 -= n * gGold10 / gCrew`, `gCrew -= n`.
* Too few men: fewer than 8 per ship → abandon a ship (CStr 148/164, `CheckCrewAndHold`).

---------------------------------------------------------------------------------------------------

## 3. Combat

### 3.1 Encounter at sea — `0x1D93A SeaEncounter` [C]

```
v = gAlert/6 + gCrew/50 - favour(nearest town)
class = v < 1 ? 0 : min(rnd(v)/3, 4)                ; row of gNationShipTable[gCityNation][class]
40 % (or gDistToTown > 12): random nation/class = rnd(20) → class = /4, nation = %4
mission "capture pirate" in this area: 50 % the pirate (record with nation 4)
near the treasure fleet's town and gAlert < rnd(24): treasure-fleet galleon (Main+0x18C)
```
Ship record (Main +0x100, 7 bytes): `type, nation, crew/4, guns, quality, gold factor, cargo factor` [C; names
confirmed at run time [run] from two captures, one with a poked record: crew/4 is also the base of the plunder food
(crew + rnd(crew) tons), quality the morale bonus at capture, and the town's prosperity −10 is applied before the gold
roll]. E.g. 1560 Spain: `[7,0,70,20,5,65,70]` = galleon, 280 men, 20 guns.
Quality > 5 with negative reputation → **pirate hunter** (named captain). Sailing away from a hunter fails if
`rnd(3) < gDifficulty` (CStr 163). On apprentice/journeyman the lookout names the nation (CStr 155).
Attacking near a town (`gDistToTown < 7`): that town's favour −1.

### 3.2 Battle setup — `0x1F23E StartSeaBattle`, `0x1E424 SeaBattle`, `0x2AAB6 InitBattleShips` [C]

```
player men  = min(gCrew + 8 - 8*gShipCount, (type+2)*32)   ; 8 men stay on each other ship
player guns = min(gCannon, men/4, (type+2)*4)
enemy  guns = (|favour of nearest town| & ~1) + rec.guns
enemy  men  = ((|favour| & ~1) + rec.crew) * 4
turn rate   = 3 - (type+2)/4          ; pinnace/sloop 3, barque…frigate 2, war galleon/galleon 1
start range = 2000 + random (vs fort 4000); wind strength = rnd(3) (CSt#21)
D (battle difficulty) = clamp(param + gDifficulty - (gSpecialSkill == gunnery), 0, 4)   ; InitBattleStruct
```

### 3.3 Speed and handling — `0x298BE BattleStep` (player), same code for the enemy [C]

```
turnRate = 3 - (type+2)/4                 ; InitBattleShips: pinnace/sloop 3, barque…frigate 2, war galleon/galleon 1
sector = ((heading + 8 - wind) >> 4) & 15 ; 0 = heading where the wind blows (running), 8 = straight upwind
v = SpeedTable[type*16 + sector]          ; Main bytes 0x00–0x7F (8 types × 16 directions, values −1…7)
enemy only: if D == 0: v -= 1
v = v*4 - damage/4
if sails == full: v += v >> 1             ; full sails ×1.5 (asr; battle sails = no bonus)
speed = clamp((v << 3) / (8 - (3 - turnRate)*windStrength), -24, 80)       ; SDiv; shown as speed/4
speed < 0: the ship drifts |speed| in the wind direction instead of its heading
move: x += SinMul(heading, speed) ; y -= CosMul(heading, speed)             ; every frame
```
* **Wind strength** (0–2, start rnd(3)) only divides by `8 − (3 − turnRate)·strength`: pinnace and sloop are
  unaffected (÷8), turn rate 2 gets ÷8 / ÷7 / ÷6, turn rate 1 ÷8 / ÷6 / ÷4, so a strong wind makes the big ships up to
  twice as fast. Every 1024 frames `wind += 16·(rnd(3) − 1)`; if it changed, `strength += (rnd(4) − 1) >> 1`
  (−1, 0, 0, +1), clamped 0..2.
* **Turning**: on every other frame the player's heading changes by `turnRate × steer` (steer −1/0/+1 from
  `GetSteeringInput(2)`; 256 = full circle). The enemy turns by `turnRate × sign(target − heading)` on the same frames
  towards its target heading (a multiple of 16). That target comes from the stance (3.5): for stance 1 it is
  `bearing + 64`, reversed when it is more than 64 off the current heading or more than 95 off the wind; otherwise it
  is `bearing + 64·stance`, kept within ±80 of the wind direction.
* **Sails**: the player starts under battle sails. Pushing the steering up / down with no turn asks for full /
  battle sails; the change takes 63 frames (the counter runs 1 → 64, starting in the frame of the request), and the
  reload counter is frozen meanwhile. The enemy sets full sails when
  stance bit 0 is clear (`enemySails = (stance & 1) ^ 1`). Battle sails also halve the hull damage taken (3.4).
Speed rows (era 1560): pinnace `4 5 6 7 7 6 4 3 3 3 4 6 7 7 6 5`, galleon `4 4 5 3 3 2 1 0 −1 0 1 2 3 3 5 4`
— small ships sail close to the wind, square riggers cannot.

### 3.4 Gunnery damage [C] (asm 0x29E6A… and 0x2A6D6…, stack code)

Player broadside hits if the ball's closest approach is `< 500 − 75*D`; enemy broadside hits if it is `< 64*(D+1)`:
```
target.damage += 4*shooter.guns / (target.type + 2)        ; halved if the target is under battle sails
target.crew   -= ((target.crew*shooter.guns/(target.type+3))*4 + rnd64()) >> 6    ; divide first; player crew clamped 1..999
target.guns   -= (4*target.guns*shooter.guns/(target.type+3) + rnd64()) >> 6
```
Damage levels: `damage/16` → 1 "Sail damage", 2 "Lost a mast", 3+ "Hull leaking" (CSt#23); `damage/16 − 1 ≥ 4`
(damage ≥ 80, max 0x4F for the enemy) → sunk (CStr 292 own ship, 293 enemy "catches fire"). The damage
nibble is stored back into `gShips` (`(damage & 0xF0) + type`).

### 3.5 Surrender, flight, end of battle [C]

Every 64 frames the enemy evaluates (`0x2A0E2`):
```
s = ((x + x/4) >> 12) * 27,  x = range - 8*(frame & 127)
s += 9 if e.damage < p.damage/2+1 ;  += 9 if e.damage < 2*p.damage
s += 3 if e.guns > p.guns/2+1     ;  += 3 if e.guns > 2*p.guns
e = e.crew*e.quality/8 ; s += 1 if e > p.crew/2+1 ; += 1 if e > 2*p.crew
if s == 0 and range < 1024: enemy strikes its colours (CStr 295) → capture
else s selects an AI stance from Main+0x80… (bit 0 = sail setting)
```
Other outcomes (`SeaBattle` switch): 5 = ships touch → boarding (`0x1F118 Boarding`); 6 = out of range
(CStr 299 a slow ship of your fleet is captured if the enemy is undamaged, or 323/324); 8 = sunset/ran aground
(CStr 294/300); −1 own flagship sunk (`gWounds += 1`), −2 enemy sunk (nearest town prosperity −10).
A lost or fled boarding (and the fort landing): `gFame −= 2`, `gAlert += 16`. After any battle within 12 of a town: `gAlert += 24 − 2*gDistToTown`.

### 3.6 Fencing / boarding / land assault — `0x2129E Melee`, `0x21802 MeleeSetup` [C]

Melee record: `{menP, moraleP, menE, moraleE, captain, nation, skill, mode}`; mode 0 = crew battle, 1 = duel.
```
D_fence = clamp(enemy skill + gDifficulty - (gSpecialSkill == fencing), 0, 4)
balance = 31*menP*moraleP / (menE*moraleE + menP*moraleP) + 8      ; 8..39 of 47
shown as CSt#25 [balance/8] (Panic … Wild) for each side
result (Melee): 1 won, 0 fled, −1 lost
crew battle (mode 0): lost → captured / imprisoned (CStr 302, `0x216E0 CapturedByEnemy`, gWounds += 1, months pass),
                      result becomes 0, crew not reduced; won or fled → gCrew -= menP_start − menP_left
duel (mode 1): fled or lost → CStr 301 "disgraced", gFame = −1 (it still reads "promising": FameWord shows gFame / 4 + 1, truncated, so "cowardly" needs gFame ≤ −4); won → nothing else
```
Inputs: **boarding** (`0x1F118 Boarding`) menP = gCrew − crewElsewhere (the flagship's men), moraleP = 7 − p.damage/16,
menE = enemy crew, moraleE = quality − e.damage/16, skill = (captain & 7)/3 unless the captain is a pirate
(bit 0x80) → 1; no captain (id 0) → 0.
**Town assault** (`0x10FC0 AttackTown`): menP = gCrew − crewElsewhere (after a fort battle only the flagship's men), moraleP = rnd(3) + gMorale/2 + 3,
menE = soldiers*10 + 5, moraleE = forts + 5, skill 0. Duels (`0x21254 Duel`: daughter's suitor, mutineer, guard): 1 man each, morale 9.

**The real-time sword fight** — `0x21802 MeleeSetup`, `0x2BC96 MeleeStep`, `0x2C71A MeleeInitPositions`,
`0x2C69E MaybeMeleeShiftToPlayer` / `0x2C6DC MaybeMeleeShiftToEnemy`, move table `gFencingMoves` (0x3A078 = Data 1,
`FencerState` records) [C]. Full detail: `land_and_melee.md` A.

Setup (MeleeSetup):
```
skill   = clamp(rec.skill + gDifficulty - (gSpecialSkill == 1 fencing), 0, 4)    ; MeleeBlock.skill (InitBattleStruct)
pointsP = 8 + 31*menP*moraleP / (menE*moraleE + menP*moraleP) ; pointsE = 47 - pointsP   ; "balance points"
weaponP = menu pick 0 Rapier, 1 Longsword, 2 Cutlass (Rapier in the intro fight)
weaponE = crew battle: 1 + (Random() & 1) (Longsword or Cutlass) ; duel / intro: 0 Rapier
start x: player 200 (right), opponent 141 (left); move history cleared to 5 (no input)
```
Morale words on the panel: CSt#25[points/8] (Panic, Shaken, Angry, Firm, Strong, Wild), redrawn every 8th point moved.

Controls → moves (joystick, or mouse / keys via `GetSteeringInput(-1)`; forward = towards the opponent =
screen-left; command = `table[(bits ^ 0x1F) & 15]`, then `state = FencerState[state].next[cmd]`, and when that byte has
bit 7 and fire is held, the state's fire alternative is taken):

| Input | No fire | Fire held |
|---|---|---|
| none | en garde, middle guard | – |
| up / down | high guard / low guard | – |
| forward | thrust, middle line (attack 2) | slash, middle (0x0A) |
| up + forward | thrust, high line (attack 1) | slash, high (0x09) |
| down + forward | thrust, low line (attack 4) | slash, low (0x0C) |
| back (or back diagonals) | retreat, 8 px per 2 frames | – |

Guard bits: 1 high, 2 middle, 4 low. Thrusts take 2 frames, slashes 3–4 with an open (guard 0) wind-up; attack bit 3
(slash) doubles the damage. More than 48 px apart, "forward" walks instead (command − 2, +8 px per frame).

Each frame (player first, then the opponent):
```
dist = playerFrontX - (oppFrontX + 24)                       ; 75 at the start
attack a (state byte) != 0: own guard = 0 ; sound "swing"
  not blocked ((enemy guard & a) == 0) and dist < reach:  HIT
      reach player   = 36 - 4*weaponP - (a & 7)
      reach opponent = 28 + 8*(skill > 0) - 4*weaponE - (a & 7)
      hit: own guard = 7 (cannot be hit back this frame), target knocked back 4 px,
           weapon + 2 points move to the hitter (×2 for a slash): Rapier 2, Longsword 3, Cutlass 4
           if the target's side is exhausted: target → state 38 disarmed → 32 → 33 → 34 down
  blocked and dist < 36: parried → attacker forced into a recoil state (26–29)
```
Crew battle only (mode 0), every 16 frames — the crews fight:
```
a = rnd(pointsP * ((menP + 8) >> 2)) ; b = rnd(pointsE * ((menE + 8) >> 2))
b < a: menE -= ((menE + menP) >> 6) + 1 (min 1), one point to the player   ; menE == 1 → enemy exhausted
else : menP -= ((menP + menE) >> 6) + 1 (min 1), one point to the enemy    ; menP == 1 → player exhausted
```
A side is also **exhausted** when its points reach 0 (never cleared). Men are lost only in these crew rolls, never
by sword hits.

Winning and losing (event → MeleeSetup returns `2 − event`):
* **won (1):** the opponent is pushed back past x < 50, or lies in state 34 (checked every 32 frames);
* **fled (0):** the player walks (or is pushed) off the right edge, x > 296;
* **lost (−1):** the player lies in state 34. So a fight is won by draining the other side's points (hits, crew
  rolls) and then landing one more hit, or by driving the opponent off the left edge.

The computer opponent has **no move logic of its own**: it replays the player's own recorded move codes (16-slot
history, one slot per 2 frames, `FencerState` byte +23):
```
aiDelay = RandomMod(15 - 3*skill)   ; 0..14 slots at skill 0, 0..2 at skill 4
if exhaustedSide == 3 (player exhausted): aiDelay &= 1
cmd = history[((frame >> 1) - aiDelay) & 15]
aiButtonMode (per fight) = 1 - rnd(4): 1 always fire, 0 never fire, −1 / −2 as recorded
dist > 48: cmd = 4 (advance)
```
The recorded code is byte +23 of the state the player is in after the move (`MeleeStep` 0x2BC96), a fixed per-state
value from `Data 1`, not the joystick command. So the AI does not copy the player's moves: the middle thrust
(state 12) records 0x83, and command 3 + fire takes the AI from en garde (state 0) to state 1, not into a thrust [C].
That these codes were chosen as "answers" to the player's moves is an interpretation [L]: the table holds no marker
of intent, and the AI plays a delayed sequence of codes rather than one reply per move, so it can't be checked
state by state.

What **skill** (= rec.skill + gDifficulty − fencing) changes: the AI lag (above), the opponent's reach (+8 from
skill 1), and the speed: each frame waits `3*(6 − skill − (mode != 0))` VBLs (18…6 in a crew battle, 15…3 in a duel;
skipped while a sample plays). The weapon changes only reach and damage. The **fencing** special skill lowers skill by
1: a longer, more random AI lag, a slower fight and, at skill 0, no +8 reach for the opponent. rec.skill: town assault 0,
boarding 0–2 (captain) or 1 (pirate), duel the caller's value.

### 3.7 Attacking a town — `0x10FC0 AttackTown`, `0x152B4 LandBattle`, `0x15830 SackTown` [C]

```
soldiers += 10 if silver train in town; += 10 if treasure fleet in town
by sea with forts: fort battle (record type 8, crew (soldiers+1)/2, guns (forts&7)*12),
                   afterwards soldiers = fortMen/10 + (soldiers+1)/2
                   lost / fled fort battle → the attack ends
by land: if gCrew <= soldiers*15 and forts and soldiers > 9 → field battle (below)
         lost → log 0x17 "Failed to capture"; gCrew < 2 → CapturedByEnemy, else CheckCrewAndHold; the attack ends
then the melee (3.6) with menP = gCrew − crewElsewhere (after a fort battle only the flagship's men)
      result 0 (fled; a lost crew melee is turned into 0 after the capture) → gFame −= 1, ApplyRepChange(−1)
      won → soldiers = (enemy men left + 9)/10, SackTown, then InquireAboutVillains
```
The silver-train / treasure-fleet +10 soldiers are written back into the town (capped 255).

**The field battle** — `0x152B4 LandBattle`, `0x15CC8 LandBattleStep`, `0x1CC2A SetupCoastalBattle`, units
`LandUnit gLandUnits[8]` (0x3E52A, shared with the fencing move history), flags `LandUnitFlags` [C]. Full detail:
`land_and_melee.md` B.

Battlefield: a coast template from `gCoastStartPos` (chosen by approach side and the town's land neighbours), land
cleared, 9–24 random clusters of woods / swamp, the town's buildings. You always attack from the left or the right.
Terrain effect `gTileEffect[tile & 15]`: 0 clear, 1 cover (woods, buildings), 2 swamp, 3 water (CSt#141).

Units (LandUnit: x, y in 1/4 px, men, flags, muskets f in 1/16 per man, morale 0…79, move target):
```
player 1–3 (LU_PIRATES): u1 = (gCrew+1)/2, u2 = rest (half of it if > 100), u3 = rest
                         f = 10 + rnd(6), morale 79
defenders 7 → 4: rem = 10*soldiers + 5 + 128*(evil Spaniard in town); each takes rem/2 (all of rem if < 50; unit 4 all)
                 f = 2*(gDifficulty + 1) + rnd(6), morale 79
   unit 7 (town has forts): LU_FORT garrison, its share halved; never moves, never dies, always visible
   unit 4: LU_CAVALRY (no muskets) ; the others LU_INFANTRY
```
Movement: `speed = 2*(9/(u + 2))`, u = effect + 1 (defenders: `u & 3`) → clear 6, cover 4, swamp 2, water 2 (defenders
in water 8, a quirk of the `& 3`); cavalry +4 on clear; morale > 16 → ×1.5. A fire press cycles the selected unit
1 → 2 → 3; the selected unit follows the joystick (`x += speed*jx/2`), and while fire is held all player units do,
except units that are routing. Defenders (and routing pirates) walk to their target. A unit that leaves the field is
lost.

Visibility: a unit outside cover, or one that fired, is visible; the bit is cleared at its morale-recovery slot.
Hidden defenders are not drawn, and hidden units can be targeted only at distance ≤ 31.

Firing and melee — each unit once per 16 steps (slot `(frame & 15) == 2*i`):
```
strength  = men*morale/80 ; cavalry ×4            firepower = strength*f >> 4   (cavalry 0)
target    = nearest live enemy unit, d = max(|dx|,|dy|) + min/2
fires if d < 128, and the unit did not move by joystick this step unless d < 32
    d < 32: melee, power = strength, d = 31 ;  else musketry, power = firepower
    p = power*32 ; target in cover /2, in water ×2 ; target the garrison /4 (and d < 32 → victory)
    r = rnd((p + 16)/d) ;  target.men -= r/2 + 1 ;  target.morale -= r*128/target.men
    target.morale == 0 → target.men -= men/8 (desertion) ;  men 0 → unit dead (not the garrison)
rout: own morale < 16 and d < 100 (not the garrison) → runs straight away from the enemy
recovery: morale += 3 every 32 steps (max 79)
```
Defender AI (every shot slot; c = 1, cavalry 2):
```
much stronger (2*target.men < men, cavalry 2*men) → c = −1 ; infantry outgunned ((men*f>>4)*morale/65, /2 if target
in cover, < the target's firepower) → c = 2 ; not aggressive → c = 99
aggressive (every 64 steps) = live defender units > visible player units / 2
d/64 > c → advance on the target ; == c → hold and fire ; < c → fall back into the garrison and merge with it
```
End (checked every 16 steps):
* **won:** a pirate unit fires at the garrison from d < 32, or no live defender unit is left. With forts (always the
  case here) the garrison never dies, so only the first way can win [C]. `AttackTown` 0x10FC0 starts the field battle
  only when `forts != 0` (and soldiers10 > 9). Then `SetupCoastalBattle` 0x1CC2A always makes unit 7 the LU_FORT
  garrison, because its share is at least (10·10 + 5)/2 = 52 (26 men after halving), never 0. In `LandBattleStep` 0x15CC8 a unit with men 0 is
  cleared only if it is not LU_FORT, and merging clears only the unit that merges. So the defender count
  (`flags > 0`) never reaches 0;
* **lost:** pirate men < 2, or more than 999 steps without any shot (CStr 317 "scattered and exhausted").

Result: `gCrew = Σ pirate men` (min 1), `soldiers = Σ defender men / 10`, `gAlert += frames/99` (win or loss). A win
goes on to the melee above against the remaining soldiers*10 + 5. Timing: one step per 15 VBL (0.3 s at 50 Hz).
Sack (`0x15830`) [C]:
```
prosperity -= 20 (twice in the routine: −40 total, floor 0)
hidden = (gAlert >= 12) ? min((gAlert-12)/15, 2) : none → "Some/Much/Most" of the gold hidden (CStr 321)
loot   = city.gold * 1500 / (gAlert + 15)          ; gold10; = 100 % of city gold (×1000) when gAlert = 0
+ treasure fleet / silver train in town: loot += FleetGold*20 (Main+0x191: 255,240,230,220,160,100 by era)
city.gold -= loot/50 (floor 0)                     ; usually empties it
food/goods/cargo2 offered = rnd(prosperity) each; cannon = forts*6 pairs (all free)
reputation: ApplyRepChange(−1), and if loot >= 100 another −2 and gFame += 2;  favour −= 3
capture: c = citizens*10;  if gCrew >= c + rnd(c): choose new governor nation (CStr 320),
         favour = 2, new daughter; if nation changed: rep[new] += 3, ApplyRepChange(−2) on the old nation
```

### 3.8 Captured ship — `0x1DE5A CaptureShip` [C]

```
hold = type*20 + 20 tons ("Shall we keep her?" CStr 289; ship list max 8)
keep: new ship in slot k = old gShipCount (with 8 ships: pick one to replace, CStr "not enough lieutenants")
      damage nibble kept only if damage >= 0x20 ; fleetPoints += type*2 + 2
      if gCrew < 8*k: gCrew = 8*k                     ; free crew top-up (quirk)
gFame += 1; ApplyRepChange(−1) unless pirate; if gDistToTown < type+5: town prosperity −10 (floor 0)
gMorale += 1 + (quality > 5)
gold   = rnd(((nearest town prosperity + 64) >> 4) * rec.gold)     ; gold10
food   = rec.crew + rnd(rec.crew)
goods, cargo2 = each (R()*R() >> 16) * rec.cargo >> 16             ; two rolls, skewed low
cannon = guns/2 pairs
fit:   for i = cannon/2 + food + goods + cargo2 down to hold+1: item (i % 3) + 1 (food, goods, cargo2) −= 1 if > 0
       ; the cannon are never cut, and a step on an empty item is lost, so the total can stay above the hold
sailors who join (CStr 291): n = rnd(((gFame+5)*rec.crew & 0xFFFF)/10), offered if n > 1 and gCrew + n <= Σ(type+2)*32
named captain of a Spanish or pirate ship (`!(nation & 3)`; the mission's pirate instead completes the mission):
       ask about treasure fleet / silver train or hold for ransom
```
Losing a ship (`0x194C8 RemoveShip`): you lose the fraction `shipPoints/gFleetPoints` of gold, food, goods, cargo2, cannon.

### 3.9 Entering a hostile harbour, sneaking in — `0x11294 ArriveAtTown` [C]

```
x = (favour + rep[nation] - gCrew/100) * (R()/65536)
x > -0.5 or no fort → welcome
else fort fires (CStr 152); if x <= -1 and arriving by sea: one random ship sunk (CStr 153)
sneak in: succeeds if -rnd(50) < gFame * favour, else guard duel (CStr 288)
```

---------------------------------------------------------------------------------------------------

## 4. Career

### 4.1 Reputation change — `0x18E26 ApplyRepChange(delta)` [C]

```
rep[gCityNation] += delta
for other nations n: v = rep[n] + delta * gNationMatrix[gCityNation][n]
   (allies of the victim also lose, its enemies gain) but a side effect never crosses 2:
   if v >= 2 and rep[n] < 2: v = 1 ;  if v < 2 and rep[n] >= 2: v = 2
```
Sources: capture a ship −1 (victim, not for a pirate ship; sinking one changes no reputation), sack town −1/−3, failed assault −1, buying a Letter of Marque/amnesty +2 (capped 2),
mission success +1 (mission's nation), failure −1, captured pirate delivered `+(id&7)/2+1`, new governor +3.

### 4.2 Governor visit — `0x139AE VisitGovernor` [C]

Order: war/alliance news (`0x128BE`), relative info, missions (`0x1366E`), pirates delivered (`0x12E76`),
promotion (`0x12F14`), ransom (`0x130FE`, `(id&7 + 1)*50*(rnd(3)+1)` gold10), then:
```
rep = rep[nation]
rep <= -4                 : nothing further
cost = (4 - rep^3) * 20   (gold10)
cost < 10  (rep >= 2)     : governor's daughter (4.4)
otherwise                 : Letter of Marque (rep >= 0, CStr 272) / amnesty (rep < 0, CStr 273) for cost*10 gold
                            → favour = 0, rep += 2 (max 2)
   rep 1: 600, 0: 800, −1: 1000, −2: 2400, −3: 6200 gold
```

### 4.3 Promotions and land — `0x12F14 Promote` [C]

```
next = rank + 1 ;  excess = rep - (next^2 + 2)
if excess >= 0 and next <= 9:
    rank = next ; rep -= excess            ; rep is reset to the threshold
    acres = favour + excess ; if > 0: gLand50Acres += acres  (×50 acres, CStr 260; byte add, can wrap)
```
`excess` is taken before the reputation is cut back, so the grant is the town's favour plus the reputation above the
new threshold.
Thresholds (reputation needed): Ensign 3, Captain 6, Major 11, Colonel 18, Admiral 27, Baron 38, Count 51, Marquis 66, Duke 83.
Only one step per visit. After a promotion the governor may give news of a lost relative (`0x12C0C`, if gLostRelative < 4 and not on a famous expedition).

### 4.4 Governor's daughter — `0x13192 GovernorsDaughter` [C]

City byte +0xB: bits 2–3 = class `k` (0 plain … 3 beautiful), 0x40 married, 0x80 informant.
```
score = gDifficulty + gPersonalGold10/499 + 2*rank[nation]
a = score / (k+1) ; only if a > 0 and not married
a = a/2 ; if gSpecialSkill == wit&charm: a *= 2
propose:   a < 4 → refused (a < 2: CStr 267 "What cheek", else 268)
           a >= 4 → CStr 269, duel with the suitor; win → married: gWife = k+1, favour += 2
converse:  if rnd(a) > 2 → she becomes an informant (CStr 271), gInformants += 1
later visits (married/informant): she reports the treasure fleet and silver train positions
           (the code tests daughter & 0xE0, so bit 0x20 would also open this branch, but it is never set;
           "married" for the proposal means the global gWife != 0, i.e. married in any town) [run]
```

### 4.5 Missions — `0x1366E Missions` [C]

Type `t = rnd(5)+1` (1 letter, 2 secret documents, 3 pirate hunt, 4 rescue the governor's son; 5 never offered);
target town: even types an enemy town (war), type 3 an allied/own coastal town, type 1 a neutral one.
Offered if `t <= rep>>2` and favour ≥ 0. On return: success → rep +1 and origin favour `+= −t` (sic: the
stored value is negated on completion, `MissionReached`); failure → CStr 325, rep −1, favour −1.

### 4.6 Ageing and health — `0x184AA HealthLevel` [C]

```
years  = gYear - gYearsElapsed                    ; career years
h = (gWounds + years) / (3 + (gSpecialSkill == medicine))      ; clamp 3
health = CSt#8[h]  fine / good / fair / poor ;  age = 25 + years
```
At a plunder division `h == 3` forces retirement (CStr 285). Medicine slows decay from 1 step per 3 years to 1 per 4.
Wounds: +1 per lost personal fight/imprisonment and per sunk flagship. Prison (`0x1995A`) also costs
`gFame/2 + 7` × 27 days.

### 4.7 Retirement — `0x16AE0 Retire`, `0x16EC8 RetirementReport`, `0x1751C PiratePoints` [C]

```
ranks = Σ rank[0..3]
rank text: CSt#256 [min(ranks*5/2 + 4, 11)] ("an undistinguished" … "an extremely important" member, CStr 195)
wealth:    w = min(int(sqrt((gPersonalGold10 + 100*gLand50Acres) / 500)), 6)
           CSt#257 [w+2]: pauper, very poor, average, somewhat prosperous, rather wealthy, very wealthy, extremely wealthy
           (thresholds: <5 000, 20 000, 45 000, 80 000, 125 000, 180 000 gold; 50 acres = 1 000 gold)
fame:      CSt#258 [clamp(gFame/4 + 1, 0, 6) + 2]
bride:     CSt#259 [gWife + 1] ; rescued relatives (CStr 197) ; wounds (CStr 198)
happiness: hp = (1 + gWife/8 - gWounds/6 + rescued/8) * (25 - years)/20 ; hp < -1 → -1 (Ghidra shows the
           MWC double as -512.0) ; famous expedition: hp = 2
           CSt#260 [clamp(int(3*hp), 0, 5) + 1]  (sad and bitter … happy and fun-loving)

score  = 1000*rescued + 1000*gWife + 200*gFame + 500*ranks + 50*gLand50Acres + gPersonalGold10 - 1000*gWounds
points = int(score/330 * (25 - years)/20)                  ; "Pirate points: %d/100" (CStr 199)
job    = points >= 1 ? max(19 - points/5, 0) : min(20 - points/10, 23)    → CSt#262
         (0 King's advisor, 1 Governor … 6 Wealthy merchant, 8 Sugar planter … 22 Pauper, 23 Beggar)
noble suffix: n = min((points-100)/20, 4); if n >= 0: CSt#261[n+1] (baron/count/marquis/duke/prince)
         — C truncation makes points 81–99 also "baron"
```
`gYearsElapsed` holds the start year (`gDay/360` at start), so `years` is the career length; long careers reduce
both points and happiness. Return to piracy (CStr 192) is offered if the unclamped health index
`(years + gWounds)/(3 + medicine)` is < 4, only when the career ended in port, not on a famous expedition and not at
gDifficulty 4.

Famous expeditions end in `0x16DEA`: share text CSt#258 line 1 with `min(int(gPersonalGold10^0.7 / 40), 6)`.

---------------------------------------------------------------------------------------------------

## 5. Travel and time

* `0x1861A AdvanceDays(n)` [C]: `gDay += n`; at each new 30-day month: monthly update (2.3, 1.5), morale, the
  mutiny check (at sea, crew > 1), visit flags cleared unless in port; at day 360 `gDay −= 360`, `gYear += 1`. Year = 1560 + 20*gEra + gYear + gMonth/12.
* Voyage time [C]: the map engine (`0x2ADBC`, stack-coded) counts frames in the voyage block (0x3D5B2 +0x28);
  arriving costs `frames/64 + 1` days (`0x1C91C`). Every 64 frames every party eats `crew` from its 16-bit food
  (1 ton = 256 man-days); days left = food/crew; under 21 days a warning every 4 days (CStr 161, event 2).
* Other map events [C]: reef (tile 0x5E/0x5F) sinks a ship of type ≥ 2 (pinnace and sloop are safe, CStr 308);
  wind direction drifts every 128 frames (`wind += 16·((rnd(7) − wind/16 + 10) >> 1)`); the voyage wind strength (+0x18) is written only by SailVoyage (0x1CA58, see below) and never changes during a voyage — the old "flips to `5 − s/2`" is a dead store at 0x2B42A to the scratch word +0x1E (at sea, when `RandomMod(256) & (scratch·8 | 7)` is 0), overwritten at 0x2B70A by the storm loop before anything reads it; random "Sail ho!" (event 1,
  every 128 frames at sea with chance 1 in `|dist + gAlert/4 − 4|`, dist = nearest-town distance) [C]; crew < 8 × ships → abandon ship. At each start of `SailVoyage` the
  voyage wind strength is set to `(|gMonth − 5| + 1)/2` [C] (gMonth 0 = January: 3 in December / January … 0 in June).
* Voyage speed and storms [C] (`0x2ADBC MapVoyageEngine`; `0x1C91C SailVoyage` calls
  `InitBattleStruct(&gVoyageState, 2 navigation, 0)`, so `skill = clamp(gDifficulty − (gSpecialSkill == 2), 0, 4)`):
  ```
  target = (SpeedTable[maxShipType][sector] + (5 - skill)/2) * 3     ; sector as in 3.3; ×6 instead of ×3 if a storm is < 700 away
  inside a storm (nearestStormDist < skill*64): target /= 2, heading pulled 0x10 towards the wind every other frame
  speed moves 2 per frame towards target ; fineX += SinMul(heading & 0xF0, speed/2), fineY -= CosMul(…)
  steering: heading += 16 per input on every other frame, only 8 at skill 0
  ```
  `windStrength + 1` storms (1–4, more in winter) drift with the wind and re-enter at the upwind edge; their distance is
  `max(dx,dy) + min/2`. At skill 0 the ship can never be inside one. The sea noise grows as a storm comes closer.
* In town: 3 days per menu action (`TownMenu`), 26 × 4 days for a new expedition.
* **Treasure fleet / silver train** [C]: at start `slot = ((gEra&1)*2 + dayOfYear/15 − 18) mod 24` (fleet) and
  `… − 6` (train), i.e. half-month slots; slot < 15 → town `route[slot]`, else not in the Indies.
  Monthly (`0x12574`): slot += 1 or 2 (random), skipping non-Spanish towns; slot > 14 → gone. The fleet restarts
  in month `9 − (gEra&1)` (Oct/Sep), the train in month `3 − (gEra&1)` (Apr/Mar). On arrival: town prosperity +10;
  the fleet also takes the town's gold (`gold /= 4`). Soldiers +10 in the town where they lie. Capturing them: 4.7/3.7.

---------------------------------------------------------------------------------------------------

## 6. Difficulty (gDifficulty 0–3) [C]

| Effect | Formula |
|---|---|
| Captain's share of plunder | `(d+1)*5 %`, 2/4/6/8 officer's portions |
| Morale | `−d` |
| Tavern recruits | ×`(fame+7−d)/9`, minimum `(4−d)*6` when the crew is small |
| Gunnery hit window | player `500 − 75D`, enemy `64(D+1)`, `D = clamp(d + param − gunnery skill, 0, 4)` |
| Enemy speed | −1 speed step at D = 0 |
| Fencing | enemy level `clamp(enemy skill + d − fencing skill, 0, 4)` (AI lag, reach, speed; 3.6) |
| Voyage | skill `clamp(d − navigation skill, 0, 4)`: speed bonus `(5 − skill)/2`, storm radius `skill*64`, half-rate steering at 0 (5) |
| Field battle | defender muskets `2(d+1) + rnd(6)` /16 per man (3.7) |
| Pirate hunters | escape fails if `rnd(3) < d` |
| Lookout names the waters | only d < 2 |
| Governor's daughter | `+d` to the score |
| Evil Spaniards' monthly move | radius `rnd(d+5)²` (`0x12332 MoveVillains`) |
| Advance level | offered at each plunder division (CStr 89) |

Special skills (`gSpecialSkill` 1 fencing, 2 navigation, 3 gunnery, 4 wit & charm, 5 medicine): fencing −1 fencing
level; gunnery −1 battle level; wit & charm ×2 with daughters; medicine slower ageing; navigation −1 voyage skill (5).

**Navigation** acts only through the voyage engine's skill [C]. The program reads `gSpecialSkill` (0x3E4C1) in exactly
four places: 0x13368 `GovernorsDaughter` (== 4), 0x16CE4 `Retire` (== 5, health check), 0x17B6A `InitBattleStruct`
(== the caller's skill: 1 from MeleeSetup, 2 from SailVoyage, 3 from StartSeaBattle, 0 from SetupCoastalBattle), and
0x184B2 `HealthLevel` (== 5). It is written only at 0x1B020 (career setup); there is no A5-relative access. The
voyage block's skill (+0x92) is read only at 0x2AE68, 0x2AEDC and 0x2AF0A in MapVoyageEngine. So navigation does not
touch the sea battle (its skill comes from gunnery) or `0x1F9D8 TakeSunSight` (which uses gDifficulty only). By
difficulty, one step less voyage skill means:

| gDifficulty | skill without → with | speed bonus | storm radius | steering |
|---|---|---|---|---|
| 0 | 0 → 0 | +2 | none | half rate |
| 1 | 1 → 0 | +2 → +2 | 64 → none | full → half rate |
| 2 | 2 → 1 | +1 → +2 | 128 → 64 | full |
| 3 | 3 → 2 | +1 → +1 | 192 → 128 | full |
