# Pirates! (Atari ST, 1989): a strategy guide from the code

This guide is for players of the Atari ST version who want to play well. Most Pirates! guides are built on
experience. This one is built on the program itself: every piece of advice comes from a formula, a table or an AI
rule in the reverse-engineered source, and says where to find it. Where the code gives you no edge, because the
outcome is a dice roll, the guide says so. The rules themselves are explained in [game.md](game.md); this document assumes you
know them and tells you what to do with them.

How to read the references: "game_rules.md 3.3" is section 3.3 of
[`../extracted/analysis/game_rules.md`](../extracted/analysis/game_rules.md). The other analysis files are
[`sea_battle.md`](../extracted/analysis/sea_battle.md),
[`land_and_melee.md`](../extracted/analysis/land_and_melee.md),
[`open_data.md`](../extracted/analysis/open_data.md),
[`original_game_bugs.md`](../extracted/analysis/original_game_bugs.md) and
[`runtime_verification.md`](../extracted/analysis/runtime_verification.md). Function names refer to the C source in
[`../source/dat/src/`](../source/dat/src/), for example `SeaEncounter` in `seabtl.c`.

Two conventions of the code appear throughout:
* The game keeps money as **gold ÷ 10** ("gold10"). This guide converts to gold pieces unless it says gold10.
* `d` is the difficulty: 0 apprentice, 1 journeyman, 2 adventurer, 3 swashbuckler. Many fights also use a
  **level** from 0 to 4, usually `clamp(enemy level + d − matching special skill, 0, 4)`. Higher is harder.

## Contents

1. [Choosing the start](#1-choosing-the-start)
2. [The first years](#2-the-first-years)
3. [Money](#3-money)
4. [Crew and morale](#4-crew-and-morale)
5. [Ships and the fleet](#5-ships-and-the-fleet)
6. [Sea battles](#6-sea-battles)
7. [Sword fights](#7-sword-fights)
8. [Land battles and attacking towns](#8-land-battles-and-attacking-towns)
9. [Career: reputation, rank, family](#9-career-reputation-rank-family)
10. [Ageing, retirement and the score](#10-ageing-retirement-and-the-score)
11. [Bugs and quirks that matter in play](#11-bugs-and-quirks-that-matter-in-play)
12. [Where to look](#12-where-to-look)

---------------------------------------------------------------------------------------------------

## 1. Choosing the start

### 1.1 The era

The era decides the ships you meet, how rich the treasure fleet is and how strict the Spanish are. All values come
from the era's `Main` and `City` resources (open_data.md 3; the numbers below were decoded from
[`../extracted/data/Main_APIRATES_hexdump.txt`](../extracted/data/Main_APIRATES_hexdump.txt) and
[`cities.csv`](../extracted/data/cities.csv)).

| Era | Towns | Treasure fleet / silver train bonus in a sack | Spanish embargo (prosperity above) | Monthly chance of a diplomatic change | Second cargo | Notes |
|---|---|---|---|---|---|---|
| 1560 | 30 (25 Spanish) | 51,000 gold | 105 | 28/150 = 19 % | hides | Spanish galleons and war galleons everywhere; no Dutch start |
| 1600 | 30 (26 Spanish) | 48,000 | 150 | 28/175 = 16 % | tobacco | most lenient embargo |
| 1620 | 36 (26 Spanish) | 46,000 | 135 | 28/140 = 20 % | tobacco | first Dutch towns |
| 1640 | 39 (24 Spanish) | 44,000 | 110 | 28/120 = 23 % | sugar | type 5 is now called "Frigate" and sails better (below) |
| 1660 | 39 (22 Spanish) | 32,000 | 115 | 28/105 = 27 % | sugar | the default when you pick no special period |
| 1680 | 39 (20 Spanish) | 20,000 | 145 | 28/145 = 19 % | sugar | Spain sails merchantmen and frigates, few galleons |

* **Embargo**: a Spanish merchant refuses to trade when the town's prosperity is above the limit + 25 × your Spanish
  rank (`VisitMerchant`, game_rules.md 1.1, verified in the emulator). The rich Spanish towns (Panama, Havana,
  Cartagena, Santiago, prosperity 160–210) are closed to you in most eras until you hold Spanish rank.
* **Diplomacy**: each month `DiplomacyEvent` draws `rnd(divisor)`; below 28 one pair of nations moves one step
  between war, peace and alliance (game_rules.md 1.5). In 1660 the political map changes most often, which makes
  long-term alliances unreliable.
* **Ships met**: each nation has five encounter "classes" per era (`gNationShipTable`, open_data.md 3). In 1560 a
  Spanish class-2 ship is a galleon with 280 men and gold factor 65; in 1680 the strongest Spanish record is a
  frigate with gold factor 30. Gold factors fall steadily from 1560 to 1680, so ship plunder is richest early.
* **The frigate** (type 5) gets +1 speed on four points of sail (columns 4, 5, 11, 12) from 1640 on. Before 1640 the
  same type is named "Fast galleon" (`ShipTypeName`, `seabtl.c`).

### 1.2 Nation and starting setup

Each era offers one setup per nationality (`gSetupChoices`, `newgame.c`; values from
[`starting_setups.csv`](../extracted/data/starting_setups.csv)). The start position is one of four per setup, chosen
at random (`ApplyStartingSetup`).

| Era | Setup | Ships | Men | Cannon | Gold | Reputation |
|---|---|---|---|---|---|---|
| 1560 | English Seahawk | fast galleon + pinnace | 156 | 20 | 1,000 | England 10, already Captain |
| 1560 | French Corsair | barque + pinnace | 80 | 6 | 4,000 | France 2 |
| 1600 | English Explorer | merchantman | 80 | 8 | 2,000 | England 1 |
| 1600 | French Adventurer | barque + pinnace | 40 | 8 | 5,000 | France 1 |
| 1600, 1640 | Dutch Trader | cargo fluyt | 20 | 6 | 8,000 | 1 with every nation |
| 1620 | English Adventurer (also 1640) | barque | 40 | 10 | 4,000 | England 2 |
| 1620 | French Huguenot | barque | 56 | 8 | 4,500 | 0 |
| 1620 | Dutch Privateer | fast galleon | 175 | 22 | 4,000 | Holland 2 |
| 1640 | French Privateer | 2 pinnaces | 48 | 10 | 3,000 | France 2 |
| 1660 | English / French / Dutch Buccaneer or Adventurer | sloop | 40–48 | 6–8 | 1,000–2,000 | own nation 2 |
| 1680 | English Pirate | sloop | 56 | 8 | 1,000 | 0 |
| 1680 | Dutch Adventurer | sloop | 40 | 8 | 4,000 | Holland 1 |
| 1680 | French Buccaneer (as in 1660) | sloop | 48 | 8 | 1,000 | France 2 |
| 1680 | Spanish Costa Garda | sloop | 50 | 8 | 2,000 | Spain 4, Ensign |
| 1560–1660 | Spanish Renegade | pinnace | 60 | 6 | 1,000 | 0 |

What follows from the numbers:
* **English Seahawk (1560)** is the strongest start: a 120-ton type-5 ship with 20 guns and 156 men, at war with
  Spain, in the era of the richest galleons. It is the natural privateer start.
* **Dutch Privateer (1620)** is the other "big ship" start (175 men, 22 guns).
* **Dutch Trader** has the most gold (8,000) and a fluyt with 80 tons of hold but only 20 men, too few to fight. It
  suits a trading start (section 3.1). Reputation 1 everywhere makes every fort friendly at first.
* **Spanish Costa Garda (1680)** starts as a Spanish Ensign with reputation 4: the only setup that can trade in the
  rich Spanish towns early (embargo 145 + 25 = 170), and the only one where the Spanish governors give promotions
  from the start.
* The **1660 sloops** are the weakest starts in men and guns, but the sloop is the best small fighting ship (section
  5).

### 1.3 Special skill

The program reads the special skill (`gSpecialSkill`) in exactly four places (game_rules.md 6). Nothing else uses
it.

| Skill | What changes in the code | Size of the effect |
|---|---|---|
| Fencing | every sword-fight level −1 (`InitBattleStruct` from `MeleeSetup`) | the opponent's reaction lag grows by 3 slots, each frame waits 3 VBL longer, and at level 0 the opponent loses its +8 reach (section 7) |
| Navigation | voyage level −1 (`SailVoyage`) | map speed bonus `(5 − level)/2` (+1 at most), storm radius 64 smaller; but at level 0 your ship turns at half rate on the map. No effect in sea battles |
| Gunnery | sea-battle level −1 (`StartSeaBattle`) | your hit window +75 units, the enemy's −64; at level 0 the enemy also loses one speed step (section 6.3) |
| Wit and charm | daughter affection ×2 (`GovernorsDaughter`) | proposals and informants need half the score (section 9.4) |
| Medicine | health falls one step every 4 years instead of 3 (`HealthLevel`) | the forced retirement comes after 12 career years instead of 9 (section 10) |

Gunnery acts in every sea battle and fencing in every sword fight (boardings, assaults, duels), so these two are the
strongest for a fighting career. Navigation is weak: at journeyman it removes storms but halves your steering on the
map (game_rules.md 6, the table at the end). Medicine is worth three more career years, but each year also costs 5 %
of the final points (section 10), so it pays only if you would otherwise be forced to stop. Wit and charm matters
only for the marriage, which is worth 1,000–4,000 score points.

### 1.4 Difficulty

| Effect | Apprentice | Journeyman | Adventurer | Swashbuckler | Source |
|---|---|---|---|---|---|
| Your share of each plunder division | 5 % | 10 % | 15 % | 20 % | `DividePlunder`, game_rules.md 2.2 |
| Morale | +0 | −1 | −2 | −3 | `ComputeMorale` |
| Towns known at the start | all | 75 % | 50 % | 25 % | `InitNewCareerRandomState` (`quiz.c`) |
| Sea battle (level 0 enemy): your hit window / enemy's | 500 / 64 | 425 / 128 | 350 / 192 | 275 / 256 | game_rules.md 3.4 |
| Escape from a named captain fails | never | 1 in 3 | 2 in 3 | always | `SeaEncounter` |
| Sword-fight level vs an ordinary opponent | 0 | 1 | 2 | 3 | `MeleeSetup` |
| Town defenders' muskets per man (/16) | 2–7 | 4–9 | 6–11 | 8–13 | `SetupCoastalBattle` |
| A treasure map is complete after | 1 piece | 5 pieces | 5 | 5 | `AddTreasureMapPiece` (`career.c`) |
| The lookout names the nation | yes | yes | no | no | `SeaEncounter` |

The first row is the one that decides the score: your personal gold, which is what counts at retirement, is four
times larger at swashbuckler than at apprentice for the same hoard. The game offers "advance to the next level" at
each division (`DividePlunder`); the new level applies from the next expedition, after your share has been paid.

### 1.5 The intro quiz

`InitNewCareerRandomState` (`quiz.c`) first lowers your reputation with all four nations by 16. A right answer to
the "when does the treasure fleet (or silver train) arrive" question gives the 16 back and an intro fight you cannot
lose (`CheckQuizAnswer`). A wrong answer keeps the −16, sets the difficulty to 4, takes all cannon, leaves 80 gold
and gives you **8 wounds**: −8,000 score points and a health index that forces retirement at the first division
(section 10). There is no way to recover such a career; start a new one. (open_data.md 1 mentions the +16 but not
the −16 that comes before it.)

### 1.6 Combinations by play style

* **Privateer for the score**: swashbuckler, gunnery, English Seahawk 1560 or Dutch Privateer 1620. The 20 %
  share is the reason for swashbuckler; gunnery buys back one sea-battle level.
* **Learning the game**: apprentice or journeyman, fencing, any 1660 sloop. Fights are slow and forgiving; the
  share is small, so the score will be low.
* **Merchant start**: journeyman, wit and charm, Dutch Trader 1600. Trade until you can afford a crew, then turn to
  plunder. Gold builds the daughter score directly (section 9.4).
* **Spanish career**: Costa Garda 1680. Spanish ranks open the embargo; you hunt pirates and the other nations.

### 1.7 Famous expeditions

The six famous expeditions (setups 17–22) start with large fleets and a fixed date, but the career ends at the
first plunder division (`CheckCareerOver`, `career.c`): one expedition, then the report. The report rates your
share with `min(personal gold10^0.7 / 40, 6)` (`ExpeditionReport`, `retire.c`), and the result never enters the Hall
of Fame (`Retire`). So the goal is a single large hoard before you divide.

| Expedition | Year | Fleet | Men | Notes |
|---|---|---|---|---|
| John Hawkins | 1569 | galleon, merchantman, 4 pinnaces | 308 | 240 tons of goods to sell |
| Francis Drake | 1572 | merchantman + pinnace | 73 | small; England reputation 6 |
| Piet Heyn | 1628 | 4 fast galleons, 2 sloops | 700 | Dutch Admiral, reputation 30 |
| L'Ollonais | 1666 | sloop + 5 pinnaces | 400 | all reef-safe ships, fast |
| Henry Morgan | 1670 | 7 ships | 600 | English Admiral, reputation 34 |
| De Pointis | 1697 | 5 frigates + sloop | 1,200 | French Baron |

All six have Spain at reputation −6, so Spanish forts fire and Spanish hunters chase you. With 1,200 men De Pointis
can storm any town without a field battle (section 8.1); Morgan's 600 men can do so up to 399 soldiers.

---------------------------------------------------------------------------------------------------

## 2. The first years

The opening problem is the same in every setup: few men, a small ship, little gold. In order:

1. **Sell your starting goods at once.** Every new career starts with the month counter at "January"
   (bug 1.11), so prices in the first weeks carry the ×2 winter factor (section 3.1). The English Seahawk's 50 tons
   and the Explorer's 30 tons are worth about half again as much before the first month boundary.
2. **Recruit in big towns.** The tavern offers `(citizens + rnd(citizens)) × (fame + 7 − d) / 9` men (citizens in
   hundreds; `TavernRecruit`, game_rules.md 2.1, verified). A town of 5,000 citizens gives about three times as many
   men as one of 1,500 (50–99 against 15–29 before the fame factor). With a small crew the offer is at least
   `(4 − d) × 6`.
3. **Take ships, not towns.** A capture brings gold, cargo, the ship itself (which you can sell), +1 fame and
   sailors who may join: `rnd((fame + 5) × crew record / 10)` men (`CaptureShip`). Pirate ships have the largest
   crews in every era, so they bring the most recruits.
4. **Get a better ship by capture.** The shipwright only buys and repairs; no town sells ships
   (`ShipPriceList`, `town.c`). Your upgrade path is boarding (section 6.4). Which ships you meet depends on your
   crew size (section 6.1): more men, bigger encounters.
5. **Keep the reputation of one nation at 2 or more** (Letter of Marque, section 9.1). From 2 upwards, attacks on
   that nation's enemies raise it further; below 2 they cannot.
6. **Divide the plunder within a year or so.** Discontent grows by 1 each month and lowers morale one for one
   (section 4); the division resets it.

Good first targets are pirate ships (no reputation loss, recruits, a prisoner to deliver; section 9.6) and the
class-0 and class-1 ships of a nation at war with yours (merchants, pinnaces, barques with quality 3–5 crews).

---------------------------------------------------------------------------------------------------

## 3. Money

Only your **personal share** counts for the score (section 10). It grows by `hoard × (d + 1) / 20` at each
division and by 5 gold per 50 acres of land each month (`MonthlyUpdate`). Everything in this section is about the
size of the hoard at the division.

### 3.1 Trade

The price formula (`VisitMerchant`, game_rules.md 1.1, verified in the emulator):

```
c          = prosperity × (6 + |6 − month|) / 6        ; ×1 in July, ×2 in January (month 0 = January)
food       = c/50 + 3        gold10 per ton
goods      = c/50 + 2
2nd cargo  = c/50 + 2
cheap town : price/2 + 1     dear town : price × 2     (goods and 2nd cargo only)
```

Buying and selling use the same price. So a margin exists only between a **cheap** and a **dear** town, and it
grows with the dear town's prosperity and with winter. Examples (gold per ton):

| Route | July | January |
|---|---|---|
| Goods: Curaçao (cheap, prosperity 150) → Vera Cruz (dear, 120), 1680 | 30 → 80 = **50** | 50 → 120 = **70** |
| 2nd cargo: Rio de Hacha (cheap, 100) → Barbados (dear, 150), 1660 | 30 → 100 = **70** | 40 → 160 = **120** |
| Goods: a cheap town (100) → Panama (dear, 200) | 30 → 120 = **90** | (Panama is under embargo) |

Limits that matter:
* **The embargo** closes most dear-goods towns, which are Spanish and prosperous. The usable ones are those below
  the limit: in 1680 Vera Cruz, Gran Granada, Campeche, Caracas, Pto. Bello, Maracaibo (embargo 145); in 1600
  Campeche, Gran Granada, Rio de Hacha, Maracaibo (150).
* **The merchant's purse** is `(citizens + 10) × c / 150` × (1 to 2) × 15 gold10, at most 25,000 gold. A town of
  2,500 citizens and prosperity 120 holds 4,200–8,250 gold in July: one full merchantman load is about the most
  it will buy.
* **Trading raises prosperity**: after a trade of more than 200 gold, `prosperity = prosperity × 19/20 + 12`
  (game_rules.md 1.4). Prices in both towns creep up, and a Spanish town can cross the embargo line.
* **Cannon** can be sold (25 gold each) but never bought.

Food bought in town costs about 50–110 gold per ton and feeds 256 men for a day (section 4.4).

Verdict: trade pays 30–120 gold per ton. A full merchantman (100 tons) earns 3,000–12,000 gold per round trip, less
the 3 days each town action costs. It is a good way to fund the start, not a way to get rich.

### 3.2 Plundering ships and selling prizes

After a capture (`CaptureShip`, game_rules.md 3.8):

```
gold    = rnd(((prosperity of the nearest town + 64) / 16) × gold factor)    gold10, uniform from 0
food    = crew record + rnd(crew record) tons
goods, 2nd cargo = each (r × r) × cargo factor, r uniform 0..1 (skewed low)
cannon  = the ship's guns
```

* The gold is **uniform from zero**: half the time you get less than half the maximum. Pure luck.
* The nearest town's prosperity multiplies it: the same galleon is worth almost three times as much next to a
  prosperity-200 town (factor 16) as next to a prosperity-40 one (factor 6). Hunt near rich towns.
* Each capture within `type + 5` map points of a town lowers that town's prosperity by 10, so the hunting ground
  slowly gets poorer.
* Sinking a ship gives nothing at all.

**Selling the prize** (`ShipPriceList`) pays `(10 − damage level) × (type + 1) × 50` gold: an undamaged galleon
4,000, war galleon 3,500, frigate 3,000, merchantman 2,500, fluyt 2,000, barque 1,500, sloop 1,000, pinnace 500.
You need at least two ships, and you must be in port. A prize is often worth more than its gold.

### 3.3 Ransoms, treasure maps and the Inca treasure

* **Ransom**: a named Spanish or pirate captain can be held prisoner (`CaptureShip`). At each governor visit one
  random prisoner slot of eight is checked (`OfferRansom`); if it holds a prisoner, his family offers
  `(rank + 1) × 50 × (1 to 3)` gold10, i.e. 500–12,000 gold. Each time you leave port one random slot is also
  checked, and a prisoner found there escapes (`LeaveTown`). So each prisoner has about a 1 in 8 chance per visit
  of being ransomed and per departure of escaping. Luck, but free money. Pirate prisoners are better delivered for
  reputation (section 9.6).
* **Buried treasure**: a tavern sells a map piece for 500 gold one visit in five (`TavernMapSeller`). Five pieces
  complete the map (one at apprentice). The chest holds 5,000–13,000 gold (`SearchForTreasure`, `travel.c`). You
  must stand on the exact map point; a search costs 3 days.
* **The Inca treasure**: each rescued relative adds one of four pieces of the Inca map. After all four, the site
  holds **100,000 gold**, the largest single sum in the game (`SearchForTreasure`).

### 3.4 Sacking towns: the town alert

The loot of a sack (`SackTown`, `landbtl.c`):

```
loot = town gold (in thousands) × 1,500 / (alert + 15)      gold10
     = the town's whole gold at alert 0, half at alert 15, a quarter at alert 45
+ 20 × treasure-fleet gold factor if the treasure fleet is in town (and the same again for the silver train)
```

The **alert** (`gTownAlert`) of the nearest town is the key number, and the code says exactly what raises it
(`mapeng.c`, `seabtl.c`, `voyage.c`, `landbtl.c`):

| Raises the alert | By |
|---|---|
| each 128 frames **at sea** within 8 map points of the town | 8 − distance |
| any sea battle within 12 map points | 24 − 2 × distance |
| ignoring a "Sail ho!" | 16 |
| a lost or fled boarding, and the landing after a fort battle (bug 1.7) | 16 |
| a field battle | frames / 99 |
| **walking on land** | nothing |

The alert drops to 0 whenever the nearest town changes. Attacking by sea therefore costs dearly: the fort battle
adds about 24, the landing another 16, so the alert is near 40 and you keep about 27 % of the gold. Attacking
overland, landing more than 8 points away and marching in, keeps the alert near 0 and the whole gold. The message
"some / much / most of the gold was hidden" appears from alert 12 on.

The treasure-fleet and silver-train bonus is added after the division by the alert, so it is never reduced.

Other effects of a sack: prosperity −40, the town's gold drops by the loot, its attitude −3, reputation −1 with its
nation (−3 if you took 1,000 gold or more, and then also fame +2). If your crew is at least `c + rnd(c)` with
`c = citizens / 10`, you may install a new governor of any nation (section 9.1).

Which towns pay: those with the most gold for the fewest soldiers. Panama (50,000–80,000 gold, one or two forts, 250–
450 soldiers) is the best target in every era; Gran Granada has no fort at all (25,000–30,000 from 1600); Santiago
(90,000 in 1560 and 1600) and Havana are rich but well defended. See section 8 for the fight itself.

### 3.5 The treasure fleet and the silver train

Both travel along 15 Spanish towns, one or two stops per month, then leave the Indies until they restart (fleet in
October, train in April; one month earlier in 1620 and 1660). Where they lie, the town has 100 more soldiers each
(`AttackTown`, `AdvanceTreasureRoute`). You learn where they are from a married daughter or informant, from a
captured Spanish captain, or by arriving in the town (game_rules.md 5).

Two ways to take them:
* **Sack the town where they lie**: +51,000 gold in 1560 down to +20,000 in 1680 for each of them, not reduced by
  the alert (section 3.4). This also removes them for the year.
* **Meet the galleon at sea**: near the fleet's current town, an encounter is the treasure galleon when `rnd(24) >
  alert` (`SeaEncounter`). Its gold is `rnd(((prosperity + 64)/16) × 255)` gold10 in 1560: up to 40,800 gold next to
  a prosperity-200 town. A capture at sea does **not** remove the fleet from the town (only a sack does,
  `SackTown`), so it can be met and taken again while the fleet is in port. Tested in the emulator (1660, Havana):
  three full galleons (24 guns, 216 men) in 22 days for 23,240 + 17,290 + 12,650 gold. The limit is the alert: a
  battle under 12 squares from the town adds `24 − 2 × distance` and costs the town 10 prosperity (a lower gold cap
  next time), so fight 9–12 squares out; once the alert reaches 23 no galleon comes, and it resets when another town
  becomes the nearest one. Each capture costs 1 reputation with Spain. The gold factor is 255 in 1560 and 160 in 1660
  (about 0–24,000 gold next to a prosperity-190 town).

### 3.6 What pays best per day

Time costs: each town action takes 3 days, a voyage `frames / 64 + 1` days, a division 104 days (game_rules.md 5).

| Source | Typical yield | Risk | Comment |
|---|---|---|---|
| Trade | 3,000–12,000 per round trip | none | steady, small, limited by purses and the embargo |
| A merchant capture | 0–6,500 gold (uniform) + a prize worth 1,500–2,500 | low | luck in the gold roll |
| A Spanish galleon (1560–1640) | 0–12,000 gold + 4,000 for the ship | medium | 230–280-man crews |
| The treasure galleon at sea | 0–40,000 gold (1560), 0–24,000 (1660) | medium | near the fleet's town; repeatable while it is in port |
| Sack of a rich town overland | 25,000–80,000 | high | alert near 0, one fight |
| Sack with the treasure fleet / silver train in town | +20,000–51,000 more | high | 100 extra soldiers each |
| Inca treasure | 100,000 | none | needs all four relatives |

The overland sack of a rich, lightly held town is by far the best yield per day, once you have the men for it.

---------------------------------------------------------------------------------------------------

## 4. Crew and morale

### 4.1 The morale formula

```
morale = int(2 × sqrt(gold10 / crew)) − discontent + 4 − d        (each month, ComputeMorale)
discontent: +1 each month, +2 while the hoard is above 327,670 gold; 0 after a division
```

So morale depends on **gold per man**, not on gold. A capture gives +1 (+2 for a quality-6+ ship), but the next
monthly recompute wipes it out (game_rules.md 2.3). Morale matters in four places:

| Where | Effect |
|---|---|
| leaving a town | `(3 − morale) × crew / 15` men desert (`LeaveTown`): none at 3+, 20 % at 0, 40 % at −3 |
| each month at sea | below −3: a mutineer duel, a third of the crew leaves, fame −4 (`AdvanceDays`) |
| sea battle reload | `|144 − 8 × q|` frames with `q = clamp(morale/2 + 4, 0, 16)`: 112 frames at morale 0, 80 at 8, 48 at 16, 16 at 24 and above (`InitBattleShips`, sea_battle.md 7) |
| town assault | your side's strength factor is `morale/2 + rnd(3) + 3` (`AttackTown`) |

The reload line deserves attention: a crew at morale 24 fires seven times as often as one at morale 0. Deserters
also take their share of the gold with them (`CrewLeaves`).

To keep morale at 3 or more when leaving a town, you need `2 × sqrt(gold10 / crew) ≥ discontent + d − 1`. At
swashbuckler after a year (discontent 12) that is 490 gold per man. This is the career clock: a large crew with
little gold turns angry within months; a small crew with a big hoard stays happy.

### 4.2 When to divide the plunder

A division (`DividePlunder`, `NewExpedition`, `ResetParty`, game_rules.md 2.2) does all of this:

* your share: `hoard × (d + 1) / 20`;
* fame becomes `(fame + sqrt(share per man) + 1) / 2`, with `share per man = 0.8 × gold10 / crew`;
* 104 days pass (four monthly updates: fame decay, town events, ageing);
* the new expedition keeps **only the flagship** (repaired), `type × 2 + 6` cannon, 15 tons of food, **one tenth of
  the old hoard** as working gold, and `fame + 16` men. All other ships and cargo are gone.

So: sell your other ships and cargo before you divide (section 3.2), and make sure the ship you want to keep is the
flagship. The flagship is the ship you chose for the last battle (`StartSeaBattle` swaps it into first place).
Divide when morale is about to fail, or when you want to retire (retirement is offered only here). The fame
formula rewards a large share per man, so a small crew at the division means more fame.

### 4.3 Crew size and capacity

| Ship type | Hold (tons) | Most men | Most guns in battle |
|---|---|---|---|
| Pinnace | 20 | 64 | 8 |
| Sloop | 40 | 96 | 12 |
| Barque | 60 | 128 | 16 |
| Cargo fluyt | 80 | 160 | 20 |
| Merchantman | 100 | 192 | 24 |
| Frigate / fast galleon | 120 | 224 | 28 |
| War galleon | 140 | 256 | 32 |
| Galleon | 160 | 288 | 36 |

The fleet's total limits recruiting (`TavernRecruit`, `CaptureShip`). In a battle only the flagship fights, with
`min(crew + 8 − 8 × ships, capacity)` men: **8 men stay on every other ship**. It fires `min(cannon, men / 4,
capacity)` guns, so you need 4 men per gun (`InitBattleShips`). Fewer than 8 men per ship and one is abandoned.

A large crew has costs besides food: it lowers gold per man (morale), it lowers the fort's welcome
(`reputation + attitude − crew/100`, `ArriveAtTown`), and it makes your encounters bigger (section 6.1). It also wins
boardings and town assaults. Grow the crew when you are ready to fight bigger targets, not before.

### 4.4 Food

Every party eats one ton per 256 man-days (game_rules.md 5). 200 men eat about 23 tons a month. Starvation costs a
third of the crew. Captured ships bring food (`crew record + rnd(crew record)` tons), which usually covers you while
you fight.

---------------------------------------------------------------------------------------------------

## 5. Ships and the fleet

### 5.1 Ship types compared

Speed on each of the 16 points of sail comes from `Main` +0x000 (identical in all eras except the frigate,
[`sailing_speed.txt`](../extracted/images/sea_battle/sailing_speed.txt)); column 0 is running before the wind,
column 8 is head to wind. Turn rate in battle is `3 − (type + 2)/4` (`InitBattleShips`).

| Type | Best speed | Head to wind (col. 8) | 2 points off the wind (col. 6) | Turn rate | Reefs | Sale price |
|---|---|---|---|---|---|---|
| Pinnace | 7 | 3 | 4 | 3 | safe | 500 |
| Sloop | 7 | 2 | 4 | 3 | safe | 1,000 |
| Barque | 6 | 1 | 3 | 2 | sinks | 1,500 |
| Cargo fluyt | 6 | −1 (drifts) | 1 | 2 | sinks | 2,000 |
| Merchantman | 6 | −1 | 1 | 2 | sinks | 2,500 |
| Frigate | 6 | −1 | 1 | 2 | sinks | 3,000 |
| War galleon | 5 | −1 | 1 | 1 | sinks | 3,500 |
| Galleon | 5 | −1 | 1 | 1 | sinks | 4,000 |

* **Sloop**: as fast as the pinnace, with 50 % more men and guns and double the hold. The best small ship.
* **Frigate**: the best large fighting ship. Turn rate 2, 28 guns, fast on a broad reach, and from 1640 better on a
  beam reach. In early eras it appears as the "fast galleon" of English, French and Dutch warships (class 4).
* **Galleon**: the biggest hold and crew, but turn rate 1 (a full circle takes about 40 seconds in battle) and no
  progress within two points of the wind.
* A ship's type also decides how much damage it takes (section 6.3): the larger, the less per hit.

### 5.2 How many ships

* **Speed**: on the map the whole fleet sails with the speed row of its **largest** ship type (`MapVoyageEngine`,
  `maxShipType`). One galleon in the fleet makes every voyage a galleon voyage. Days at sea cost food and age you.
* **Reefs**: a fleet with any ship of type barque or larger can lose a ship on a reef tile (`mapeng.c`). A fleet of
  pinnaces and sloops is immune.
* **Cargo**: each ship adds its hold; a captured ship's loot is limited to the prize's own hold (`CaptureShip`).
* **Losses on retreat**: escaping from an undamaged enemy costs you your largest other ship (section 6.5).
* At most 8 ships; a ninth capture means letting one go.

A good working fleet is one fast fighting ship plus at most one or two cargo ships, sold off before the division.

---------------------------------------------------------------------------------------------------

## 6. Sea battles

Engine: `SeaBattleStep` (`seaeng.s`), described in sea_battle.md. One frame lasts at least 4 VBL, so at most 12.5
frames per second.

### 6.1 What you meet

```
class = rnd(crew/50 + alert/6 − attitude of the nearest town) / 3, at most 4      (SeaEncounter)
40 % of encounters (always beyond 12 map points from a town): a random nation and class instead
```

Class 0 is the weakest record of the nation, class 4 its warship (quality 8–9). With a crew below 200, alert 0 and
a neutral town, the nation's own ships are always class 0; big ships then come only from the random 40 %. A large
crew, a high alert or a hostile town make warships likely. Ships of quality 6 or more whose nation you have
negative reputation with are **pirate hunters**: named captains with a level of 0–2 added to the battle level, and
an escape fails with chance `d / 3` (section 1.4). Every pirate ship is a named captain (the pirates' reputation is
fixed at −1, `ApplyStartingSetup`).

Attacking within 7 map points of a town lowers its attitude by 1. "Sail ho!" is most frequent about 4 points from a
town (chance 1 in `|distance + alert/4 − 4|` per 128 frames, `mapeng.c`).

### 6.2 Wind, sails and speed

```
v = speed table[type][point of sail]; enemy at level 0: v − 1
v = v × 4 − damage / 4;  full sails: v × 1.5
v = v × 8 / (8 − (3 − turn rate) × wind strength)        (wind strength 0–2: light, medium, strong)
```
(game_rules.md 3.3, verified in the emulator.)

**Wind strength helps only big ships**: pinnace and sloop are unaffected; barque to frigate gain ×8/7 and ×8/6;
the galleons ×8/6 and ×2. At full sail on their best point: in a light wind a sloop makes 42, a frigate 36, a
galleon 30; in a strong wind a sloop still 42, a frigate 48, a galleon 60. **Fight small ships in light wind; do not
try to outrun a galleon in a strong wind.** The panel shows the strength. Every 1024 frames the wind direction
shifts with chance 2 in 3, and only then can the strength move one step (up or down, each 1 in 4).

**Sails**: full sails give ×1.5 speed; battle sails halve the hull damage you take. A change takes 63 frames and
freezes your reload meanwhile. Battle sails are the default at the start. (Lowering sails with a right click works
only about half the time; use the keys or the joystick, section 11.)

**Upwind is your friend in a small ship.** Square riggers (fluyt to galleon) make 0–1 within two points of the wind
and drift backwards head to wind; a sloop makes 2–4 there. The enemy AI also never steers more than 80/256 of a
circle (113°) away from straight downwind when closing or fleeing (`SeaBattleStep`). A square-rigged enemy directly
downwind of you can only crawl towards you at 68° to the wind, where its table speed is 2.

### 6.3 The enemy AI and the broadside

**Steering.** Every 64 frames the enemy picks one of three stances from a table indexed by range, damage, guns and
crew compared with yours (`Main` +0x080, game_rules.md 3.5):
* **close in** (bow towards you, full sails): mostly when its crew × quality / 8 is more than twice yours: it wants
  to board you;
* **run** (stern towards you, full sails): when it has at most half your guns (+1) and is not much stronger in men,
  and at long range whenever it is weaker;
* **broadside** (beam towards you, battle sails): otherwise.

**Firing.** The enemy fires only when you are within 6/256 of a circle (8°) of its beam (sea_battle.md 7). A ship
closing in or running away has you at its bow or stern and does not fire at all. Approach from its bow or stern
quarter, never along its beam. After each of your hits it turns downwind until its next stance check, which you can
use to slip across its bow.

**Hitting.** Your shot flies from the beam that faces the enemy; you must turn your side to him. It hits if its
closest approach is under `500 − 75 × level`; the enemy's hits if under `64 × (level + 1)`:

| Level | Your window | Enemy's window |
|---|---|---|
| 0 | 500 | 64 |
| 1 | 425 | 128 |
| 2 | 350 | 192 |
| 3 | 275 | 256 |
| 4 | 200 | 320 |

Up to level 3 your gunnery is far more forgiving than the enemy's; at level 4 (a named captain at swashbuckler, for
example) the advantage reverses. Enemy reload is `144 − 8 × quality` frames: 120 for a quality-3 merchant, 80 for a
warship.

**Damage per hit** (game_rules.md 3.4):
```
hull   += 4 × guns / (target type + 2)          halved under battle sails; sunk at 80
crew   −= crew × guns / (16 × (target type + 3))     about
guns   −= guns × shooter guns / (16 × (target type + 3))   about
```
With 24 guns against a merchantman: 16 hull per hit (8 under battle sails), about 21 % of its crew and guns per
hit. A pinnace hit by a 24-gun frigate takes 48 (24 under battle sails): four hits sink it. Guns do everything here:
more guns mean more hull damage and more men killed per hit.

### 6.4 Surrender, boarding or sinking

* **Sinking** gives nothing (and no reputation change). Avoid it unless the ship is a pure threat.
* **Surrender**: the enemy strikes its colours, without a fight, when within range 1024 its stance index is 0:
  its damage is at least twice yours and at least 1 point, it has at most half your guns + 1, and its crew × quality
  / 8 is at most half your crew + 1. If you are undamaged, one hit is enough for the damage test. A well-manned ship
  with more guns gets most small merchants to strike after a single hit.
* **Boarding**: sail into the enemy (range under 500). The melee balance uses your flagship's men × `(7 − your
  damage/16)` against its men × `(quality − its damage/16)` (`Boarding`, game_rules.md 3.6). Each hit you landed
  first killed part of its crew (about a fifth with 24 guns against a merchantman) and lowered its morale factor; a
  few hits, then board, is the standard attack. Keep your own hull intact (battle sails) for the same reason.

The capture gives +1 fame, morale +1 or +2 until the month ends, reputation −1 with the victim's nation (none for
pirates), and the prize (section 3.2). If your crew is below `8 ×` your old ship count it is topped up for free
(quirk 3.4); that is one ship short of the new fleet, so it pays only with a full fleet: let the prize go from the
9-ship list and your 8 ships are manned again (up to 8 free men per capture, tested).

### 6.5 Escaping

The battle ends when the range exceeds 8,000, at sunset after 1,500 frames without a hit, or on contact. If you
escape while the enemy has less than 16 damage and is not running away, you lose your **largest non-flagship ship**
(captured; sea_battle.md 9). Land one hit before you run, or run with a single ship.

### 6.6 Fighting forts

An attack on a town from the harbour starts with a fort battle (`AttackTown`, sea_battle.md 8): the fort has `12 ×
forts` guns (12–48), a crew of about 2 men per 10 soldiers, quality 0. It never moves, always has you on its beam,
cannot be sunk, and reloads in 144 frames (11.5 seconds). Your hits kill its crew, and each man of the fort crew
killed now is a soldier less in the assault afterwards (soldiers then = half the old garrison + the surviving fort
crew). You land by touching the coast near it (range under 2,000) or by closing to 1,012.

The costs: the fort's broadsides (48 guns hit a sloop for 64 hull, 32 under battle sails), the landing bug
(fame −2, alert +16; bug 1.7), the alert of the battle itself, and only your flagship's men storm the town. Section
8 explains why the overland route is almost always better.

---------------------------------------------------------------------------------------------------

## 7. Sword fights

Engine: `MeleeStep` (`meleeeng.s`), described in land_and_melee.md A. The fight is decided by **balance points**:
the two sides share 47. You win by draining the opponent's points to zero and then landing one more hit, or by
pushing him off the left edge (x below 50).

### 7.1 Weapons

| Weapon | Your reach | Points per hit (slash ×2) |
|---|---|---|
| Rapier | 36 | 2 |
| Longsword | 32 | 3 |
| Cutlass | 28 | 4 |

The reach is shortened by 1 (high), 2 (middle) or 4 (low) for the line of the attack. The weapon changes nothing
else: not speed, not timing, not the moves (land_and_melee.md A.7). Opponents: in a duel (daughter's suitor, evil
Spaniard, town guard, mutineer) always a rapier with reach 28, or 36 from level 1; in a crew battle a longsword or a
cutlass at random, reach 24 / 20, or 32 / 28 from level 1. Parry range is 36 for everyone.

* **Duel at level 0**: the rapier outreaches him by 8. Stay at a distance of about 28–32 and thrust: your attacks
  arrive, his do not.
* **Duel at level 1 or more**: reaches are equal (36 against 36). The cutlass then moves twice the points per hit.
* **Crew battle**: the rapier outreaches every opponent weapon by at least 4 at any level. The crews' own rolls
  (below) move points as well, so a safe weapon is usually the right one.

### 7.2 Moves

Thrusts (forward, up-forward, down-forward) take 2 frames; slashes (the same with fire held) take 3–4 frames and
leave you open (guard 0) while they wind up, but move twice the points. An attack lands if the opponent's guard does
not cover its line (high guard covers high, en garde covers middle, low guard covers low). A blocked attack within
36 is parried and throws the attacker into a recoil. A hit knocks the target back 4 pixels, and the hitter cannot be
hit back in that frame. (land_and_melee.md A.2–A.3; animations in
[`../extracted/images/fencing/`](../extracted/images/fencing/).)

### 7.3 The opponent

The computer fencer has **no move logic of its own** (game_rules.md 3.6, verified in the emulator). It replays a
code that the move table stores for each of *your* states, read from a 16-slot history with a random lag of
`rnd(15 − 3 × level)` slots, drawn anew every frame. Looking at the table (`gFencingMoves`, decoded from `Data 1`):

| Your state | Code it later plays |
|---|---|
| en garde (middle guard) | up-forward / down-forward: high or low attacks |
| high guard, low guard | forward: a middle thrust |
| middle or low thrust | up-forward with the button: a high slash |
| high thrust | down-forward with the button: a low slash |
| retreating | forward with the button: a middle slash |

So the opponent answers each guard with an attack on a line that guard does not cover, a little later. At level 0 the
lag is 0–28 frames and jittered, so his moves look random; at level 4 it is 0–4 frames and he reacts almost at once.
That these codes were chosen as answers is an interpretation; the numbers are certain. Per fight he also gets a
button mode at random: 25 % always slashing, 25 % never, 50 % as recorded. More than 48 pixels away he just walks
forward. When you are exhausted his lag drops to 0–1 slots.

What level changes: the lag, his +8 reach from level 1, and the speed (each frame waits `3 × (6 − level)` VBL in a
crew battle, 3 VBL less in a duel). Level = the opponent's level + d − 1 if your skill is fencing. Ordinary
captains and towns have level 0; named captains 0–2; pirates 1; duels pass their own (guard 1, the others 0).

### 7.4 Crew strength

In a crew battle (boarding, town assault) the crews fight on their own every 16 frames:

```
you win the roll if rnd(points_E × (men_E + 8)/4) < rnd(points_P × (men_P + 8)/4)
the loser loses (men_E + men_P)/64 + 1 men and one point
```

and the starting points are `8 + 31 × men_P × morale_P / (men_E × morale_E + men_P × morale_P)`. A crew twice as
strong (men × morale) starts with about 28 points against 19 and wins most rolls; points then flow to you without a
single sword hit. With a weak crew the rolls drain you whatever you do with the sword. Men are lost **only** in these
rolls, never by sword hits.

### 7.5 What a loss costs

| Fight | Lost | Fled |
|---|---|---|
| boarding | captured (prison, months pass, a wound), then also fame −2, alert +16 | fame −2, alert +16 |
| town assault | captured, then also fame −1, reputation −1 | fame −1, reputation −1 |
| duel (suitor, Spaniard, guard) | "disgraced": fame is set to **−1** | the same |

A lost duel can throw away a lot of fame (worth 200 score points each). Fight the daughter's suitor and the evil
Spaniards with the rapier at a reach advantage, or with the fencing skill.

---------------------------------------------------------------------------------------------------

## 8. Land battles and attacking towns

### 8.1 The three routes into a town

`AttackTown` (`town.c`, game_rules.md 3.7) chooses the fight:

| Approach | Fight | Who fights |
|---|---|---|
| from the harbour, town has forts | fort battle, then the assault | the flagship's men only |
| overland, crew ≤ 1.5 × soldiers, forts, 100+ soldiers | field battle, then the assault | the whole crew |
| overland otherwise, or a town without forts | the assault at once | the whole crew |

The assault is a crew sword fight against `soldiers + 5` men with morale factor `forts + 5`; your factor is
`morale/2 + 3 + rnd(3)`. Each treasure fleet or silver train in town adds 100 soldiers.

**The recipe for a rich sack**: bring a crew of more than 1.5 times the garrison, land more than 8 map points
from the town (ideally where another town is the nearest, so the alert starts at 0), and march in. No field battle,
no fort battle, the whole crew in the assault, and the alert, which does not grow on land, keeps the loot near 100 %
(section 3.4). Panama in 1660 (400 soldiers, 1 fort) needs 601 men for this.

### 8.2 The field battle

If you must fight one (land_and_melee.md B):

* **Your units**: the crew is split into three: half, then half of the rest if that is over 100, then the remainder.
  Fire cycles the selected unit; holding fire moves all of them. Muskets 10–15 sixteenths per man.
* **Defenders**: units 7 to 4 take halves of `10 × soldiers + 5` (+128 if an evil Spaniard is flagged in town); unit 7
  is the **fort garrison** (never moves, never dies, takes a quarter of the damage), unit 4 is **cavalry** (no
  muskets, strength ×4, fast on clear ground).
* **Terrain**: woods and buildings halve damage taken and hide you (a hidden unit can only be targeted within 31);
  water doubles it. Speed: clear 6, cover 4, swamp and water 2 (defenders in water move 8, quirk 3.2).

**How the defenders decide** (each in its firing slot): infantry advances while you are more than 128 away, holds
and fires at 64–127, and falls back into the fort when you come closer than 64. Cavalry keeps 128–191 away. A
unit with more than twice the men of your nearest unit (cavalry: simply more men) charges. Infantry that is
outgunned (its musket power below yours) falls back from 128 (`LandBattleStep`, `landbtl.c`).

**How you win**: the battle is won the moment **a pirate unit fires at the fort garrison from closer than 32**
(the garrison can never be wiped out, so this is the only real way, game_rules.md 3.7). Each unit fires every 16
steps (about 5 seconds) at the nearest enemy unit, so the fort must be the nearest enemy when your unit's turn comes.
In practice: march the strongest unit through cover straight at the fort; the infantry in front of it falls back
into the fort as you come within 64 rather than standing in your way. Close combat (under 32) uses full strength,
musket fire only `strength × muskets / 16`, and at range 31 the hits are largest, so contact beats shooting.

**How you lose**: fewer than 2 men, or 1,000 steps (about 5 minutes) without any shot. A unit whose morale falls
below 16 with an enemy within 100 routs and stops obeying; morale recovers by 3 every 32 steps.

### 8.3 After the victory

The sack (section 3.4) and, if your crew is large enough, the choice of a new governor: rep +3 with the nation you
install and −2 (spread to its allies) with the old one, attitude 2 and a new daughter (`SackTown`). Installing your
own nation is one of the largest single reputation gains in the game. Sacking can complete a "rescue the governor's
son" mission (section 9.3).

---------------------------------------------------------------------------------------------------

## 9. Career: reputation, rank, family

### 9.1 How reputation moves

`ApplyRepChange(delta)` (`career.c`, game_rules.md 4.1) changes the victim nation by `delta` and every other nation
by `delta × relation` (+1 allied, −1 at war), **but an indirect change never crosses the line between 1 and 2**: it
stops at 1 going up and at 2 going down. Consequences:

* Attacking Spain while England is at war with Spain raises your English reputation only up to 1 ... unless it is
  already 2 or more. Then it rises without limit.
* Hence the first step of every privateer career: **buy a Letter of Marque**. It adds 2, capped at 2
  (`SellLetterOfMarque`), so from 0 or 1 it brings you to exactly 2. Price: 600 gold at reputation 1, 800 at 0,
  1,000 at −1, 2,400 at −2, 6,200 at −3 (verified). It also resets the town's attitude to 0. At −4 or below the
  governor offers nothing.
* Direct sources: capturing a ship −1 (pirates: none), sacking −1 or −3, a failed assault −1, a mission +1, a
  delivered pirate +1 to +4, installing a governor +3. Reputation is clamped to ±100 each month.
* When two nations ally, one of them offers an amnesty: your reputation with it is raised to at least −3.

### 9.2 Promotions and land

At a governor of the nation (`Promote`, verified):

```
next rank r needs reputation r² + 2:  Ensign 3, Captain 6, Major 11, Colonel 18, Admiral 27,
                                      Baron 38, Count 51, Marquis 66, Duke 83
the surplus above the threshold is taken away; land granted = surplus + the town's attitude (× 50 acres)
one step per visit
```

Each rank is worth 500 score points; each 50 acres 50 points and 5 gold a month. A surplus is not lost, it becomes
land, but at 50 points per reputation point it is worth less than the ranks it could have bought: going from rank r
to r + 1 costs `2r + 1` reputation for 500 points. **Visit the governor as soon as you cross a threshold.** Choose
the town with the best attitude for the promotion, because attitude adds to the land. The land counter wraps after
255 units (12,750 acres; verified as P5 in runtime_verification.md 3): stop collecting land near that size.

Each promotion, while one of the four slots is free, creates an evil Spaniard who holds a relative (section 9.5).

### 9.3 Missions

A governor offers a mission of type `t` if `t ≤ reputation / 4` and his town's attitude is at least 0
(`Missions`): letter (t 1), documents (2), pirate (3), rescue his son (4). The reward is reputation +1 with his
nation, nothing more, and because of bug 1.2 the town's attitude **drops** by `t` on success (and by 1 on failure).
That usually ends missions from this governor and lowers the land of later promotions there. Take missions only
when the target is on your way; the pirate mission at least brings a capture.

### 9.4 The governor's daughter

```
score = d + personal gold10 / 499 + 2 × rank with the governor's nation        (GovernorsDaughter, verified)
a = score / (class + 1) / 2;  wit and charm: a × 2
propose: a ≥ 4 → a duel with the suitor; won → married
converse: rnd(a) > 2 → she becomes an informant
```

Class 0 is the plainest (picture 1), class 3 the most beautiful (picture 4), and the marriage adds
**1,000 × (class + 1)** to the score: 4,000 for class 3. You can marry only once. Without wit and charm, class 3
needs a score of 32 (for example Admiral ×2 = 10, swashbuckler 3, and 95,000 gold of personal wealth); with it, 16.
So wait for the most beautiful daughter rather than marrying the first one; the class is random per town and changes
when the governor changes.

A married daughter or an informant reports the treasure fleet and the silver train at every later visit. Marriage
also adds 2 to the town's attitude and 1/8 to the retirement happiness.

### 9.5 Family, villains and treasure

* A promotion creates an evil Spaniard in a random Spanish town (`LostRelativeNews`). He moves each month
  (`MoveVillains`). Informants (citizens of a sacked town, tavern patrons, captured crews, travellers selling town
  information) tell you where he went (`InquireAboutVillains`).
* Meeting him in town (tavern, governor or sack) starts a duel; a win gives one piece of the relative's map
  (`CheckEvilSpaniardInTown`). If you lose, he flees to a random town and you are disgraced (fame −1). Four pieces
  complete the map; search the exact spot (3 days) to rescue the relative.
* Each rescue: +1,000 score, +1/8 happiness, a piece of the Inca map (four pieces → 100,000 gold, section 3.3), and
  **all villains vanish**. New ones appear only with new promotions. Four relatives can be rescued.
* Bug 1.4: a villain never moves to a town whose garrison in tens exceeds its gold in thousands. Bug 1.5: a town a
  villain moved into keeps +128 land defenders even after he is gone.

### 9.6 Pirates as a source of reputation

Every pirate ship is led by a named captain. Capturing it costs no reputation, and you can keep him prisoner
(`CaptureShip`). Delivered to a governor of the nation of the town where you caught him, he earns
`rank / 2 + 1` reputation (+1 to +4; `DeliverPirates`), every one at once at the next visit. This is the cleanest
reputation engine in the game: no enemies made, recruits from the large pirate crews, and no need for a war.

---------------------------------------------------------------------------------------------------

## 10. Ageing, retirement and the score

### 10.1 Health

```
health index = (wounds + career years) / (3 + medicine)      fine, good, fair, poor     (HealthLevel)
```

"Poor" (index 3: 9 years, or 12 with medicine, each wound counting as a year) forces retirement at the next
division (`CheckCareerOver`). Wounds come from prison (a lost boarding or assault) and from losing your flagship.

### 10.2 The score

`PiratePointsAndJob` (`retire.c`):

```
score  = personal gold10 + 50 × land units + 500 × Σ ranks + 200 × fame + 1,000 × wife (class + 1)
         + 1,000 × relatives rescued − 1,000 × wounds
points = score / 330 × (25 − career years) / 20
```

| Item | Score | Points (5-year career) |
|---|---|---|
| 3,300 gold of personal share | 330 | 1 |
| one rank with any nation | 500 | 1.5 |
| one fame point at retirement | 200 | 0.6 |
| the most beautiful wife | 4,000 | 12 |
| each relative | 1,000 | 3 |
| each wound | −1,000 | −3 |

The career-length factor is 1.25 at 0 years, 1.0 at 5, 0.8 at 9, 0.65 at 12 and 0.5 at 15. Each year costs 5 % of
everything. The job title is `19 − points / 5` from 95 points (King's advisor) downward; from 81 points the title
gets a noble suffix (baron at 81–119, count from 120, marquis from 140, duke from 160, prince from 180).

### 10.3 When to retire

You can retire only at a plunder division, and only then does your fame count at its fresh value `(fame +
sqrt(share per man) + 1) / 2` (section 4.2). The best moment:

* right after a very rich expedition (large personal share, high fame from a large share per man);
* while still married, with relatives rescued and ranks earned;
* before the next year's 5 % and before any new wound;
* in port: only a career that ends in port is offered the Hall of Fame (`Retire`).

The ranks are usually the largest item: 36 ranks are possible in theory (Duke with all four nations, 18,000 points),
but each nation you attack loses reputation, so a realistic career earns high ranks with one or two nations.

---------------------------------------------------------------------------------------------------

## 11. Bugs and quirks that matter in play

From original_game_bugs.md (numbers as there) and runtime_verification.md. "Run" means reproduced in the emulator.

| Bug | What happens | Use or avoid |
|---|---|---|
| 1.1 plunder wrap [run] | plundered gold is added in 16 bits: above 655,350 gold the hoard wraps to nearly nothing | **avoid**: divide or spend before a big sack when the hoard is above about 400,000 |
| 1.2 missions [dec] | a completed mission lowers the governor's town attitude by its type | **avoid** missions from towns where you want land grants |
| 1.5 villain flag [dec] | a town a villain moved into keeps +128 land defenders | **avoid** overland attacks on such a town |
| 1.6 dividing the party [run] | with fewer than 8 men per ship left behind, your party gets its ships' full capacity as crew and a wrapped gold value (0–655,350, seen 482,650); the ships left behind get the wrapped crew and starve the next day | **use, with care**: after a mutiny leaves under 8 men per ship, take a sun sight and divide from the travel menu; the trade screen shows the gold before you commit; rejoin at once to undo it. With under 1 t of food your food wraps to 255 t, and if it does not fit the trade screen never closes (soft-lock: save first) |
| 1.7 fort landing [asm] | each landing after a fort battle costs fame −2 and alert +16 | **avoid**: attack overland (section 8.1) |
| 1.11 January start [run] | the first weeks of every career use January prices (×2) and a strong voyage wind | **use**: sell starting goods at once |
| 1.12 / 1.13 share and fame overflow [run] | a share per man above 327,670 gold makes the crew angry and gives no fame; fame above 127 wraps to negative | **avoid**: never divide a huge hoard with a crew of one or two |
| 1.17 land-battle overflow [run] | units of about 250+ men (in close combat) or big cavalry produce wrapped hits: the hit unit's morale rises, or it even gains men | **avoid** relying on it; with a very large unit, shoot rather than charge |
| 2.6 negative flagship crew [run] | with fewer than 8 men per extra ship, the flagship enters battle with zero or negative men | **avoid**: 8 men per ship |
| 3.4 free crew [run] | a capture tops your crew up to 8 × your old ship count | **use** with a full fleet: let the prize go from the 9-ship list, up to 8 free men each time |
| 1.18 mutiny at sea [run] | a mutiny duel during a voyage step replaces the voyage event: a lost duel counts as a reef and can sink a ship | **avoid** mutinies: keep morale above −4 at month ends |
| 3.10 odd cannon [run] | every trade, plunder or division screen drops an odd cannon | keep an even number of guns |
| 3.5 informant [asm] | winning a daughter as informant re-enables the division after you sneaked in | **use**: divide in a town where you are not welcome |
| right-click sails [dec] | a right click lowers the sails only about half the time | use keys or joystick to go to battle sails |
| land counter wrap [run] | land grants are added in a byte: past 255 units the land wraps | **avoid** collecting more than 12,750 acres |
| 3.1 garbage AI row [asm] | at ranges 500–511 the enemy reads its stance from leftover bytes | no practical effect |

Two points that are not in the bug list: the opponent fencer does not copy you, whatever it looks like (section
7.3); and the treasure galleon can be met again at sea after a capture (section 3.5; tested: three galleons in 22
days).

What is pure luck, with no edge from the code: the 40 % random encounters, the gold of a capture (uniform from zero),
merchant stock, ransom offers and prisoner escapes (1 in 8 each), the duel opponent's button mode, the start
position, town events and diplomatic changes.

---------------------------------------------------------------------------------------------------

## 12. Where to look

Source ([`../source/dat/src/`](../source/dat/src/)):
* `seabtl.c` (`SeaEncounter`, `CaptureShip`, `SeaBattle`, `StartSeaBattle`, `Boarding`), `seaeng.s`
  (`SeaBattleStep`, `InitBattleShips`; `seaeng.c` is the C version)
* `melee.c` (`Melee`, `MeleeSetup`, `Duel`), `meleeeng.s` (`MeleeStep`)
* `town.c` (`ArriveAtTown`, `AttackTown`, `LeaveTown`, `DividePlunder`, `VisitMerchant`, `CheckEvilSpaniardInTown`),
  `tavern.c`, `landbtl.c` (`LandBattleStep`, `SackTown`)
* `governor.c` (`Promote`, `GovernorsDaughter`, `Missions`, `SellLetterOfMarque`, `DeliverPirates`)
* `career.c` (`ApplyRepChange`, `ResetParty`, `CheckCareerOver`, `AddTreasureMapPiece`), `retire.c`
  (`PiratePointsAndJob`), `monthly.c` (`MonthlyUpdate`), `mapeng.s` / `mapeng.c` (`MapVoyageEngine`), `voyage.c`
  (`SailVoyage`, `SetupCoastalBattle`), `travel.c` (`SearchForTreasure`), `quiz.c`, `newgame.c` (`gSetupChoices`)

Analysis ([`../extracted/analysis/`](../extracted/analysis/)):
* `game_rules.md`: every formula used here (trade 1, crew 2, combat 3, career 4, travel 5, difficulty 6)
* `sea_battle.md`, `land_and_melee.md`: the three fight engines in full
* `open_data.md`: the Main tables (speed, AI stances, ship records), the fencing table, the quiz
* `original_game_bugs.md`, `runtime_verification.md`: the bugs and what was checked in the emulator

Data ([`../extracted/data/`](../extracted/data/)): `cities.csv`, `starting_setups.csv`, the `Main` hexdump; the
sailing charts in [`../extracted/images/sea_battle/`](../extracted/images/sea_battle/) and the town maps of each
era in [`../extracted/images/map/`](../extracted/images/map/).
