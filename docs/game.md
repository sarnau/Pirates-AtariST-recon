# Pirates! (Atari ST, 1989): the game, exactly

This document describes the game as a player meets it, from the title menu to the Hall of Fame, with the rules
read out of the rebuilt source code. Where the box manual gives a feeling, this gives the formula: the tables of
ships and towns, the chances, and how each number is computed. Gold is given in gold pieces as the game shows them
(the program counts in tens of gold, so every amount is a multiple of 10). "rnd(n)" means a random whole number
from 0 to n − 1. Function names point into the source in [`../source/dat/src/`](../source/dat/src/); the analysis
documents in [`../extracted/analysis/`](../extracted/analysis/) hold the derivations. How to use these rules to
play well is the subject of [strategy.md](strategy.md).

![Title screen](../extracted/analysis/images_runtime/rt2_title.png)

## Contents

1. [Starting a game](#1-starting-a-game)
2. [Difficulty levels](#2-difficulty-levels)
3. [Special skills](#3-special-skills)
4. [The world](#4-the-world)
5. [Time and travel](#5-time-and-travel)
6. [Ships](#6-ships)
7. [Crew](#7-crew)
8. [Towns](#8-towns)
9. [Encounters at sea](#9-encounters-at-sea)
10. [The sea battle](#10-the-sea-battle)
11. [Boarding and the sword fight](#11-boarding-and-the-sword-fight)
12. [Captured ships, cargo and prisoners](#12-captured-ships-cargo-and-prisoners)
13. [Attacking towns](#13-attacking-towns)
14. [Career](#14-career)
15. [Retirement and the final score](#15-retirement-and-the-final-score)
16. [Where the Atari ST release surprises](#16-where-the-atari-st-release-surprises)
17. [Where to look](#17-where-to-look)

---

## 1. Starting a game

### 1.1 The title menu

`TitleMenu` ([newgame.c](../source/dat/src/newgame.c)) offers four choices: start a new career, continue a saved
game, command a famous expedition, or view the Hall of Fame. A new career and an expedition both go on to the
family name (at most 11 characters, "Incognito" if you just press Return), the difficulty level (section 2), the
special skill (section 3) and the intro story with its quiz (1.5).

![New career menus](../extracted/analysis/images_runtime/noprot_new_career.png)

### 1.2 New career: era and nationality

You are first asked whether you want a special historical period. "No" gives 1660. "Yes" offers six eras; each
uses its own town list, ship lists and price constants (the `City` and `Main` resources of that era).

| Era | Name in the menu | Nationalities offered (setup id) | Second cargo |
|---|---|---|---|
| 1560 | The Silver Empire | English Seahawk (1), French Corsair (2), Spanish Renegade (7) | Hides |
| 1600 | Merchants and Smugglers | English Explorer (4), French Adventurer (5), Dutch Trader (6), Spanish Renegade (7) | Tobacco |
| 1620 | The New Colonists | English Adventurer (8), French Huguenot (9), Dutch Privateer (3), Spanish Renegade (7) | Tobacco |
| 1640 | War for Profit | English Adventurer (8), French Privateer (10), Dutch Trader (6), Spanish Renegade (7) | Sugar |
| 1660 | The Buccaneer Heroes (default) | English Buccaneer (12), French Buccaneer (13), Dutch Adventurer (14), Spanish Renegade (7) | Sugar |
| 1680 | Pirates' Sunset | English Pirate (15), French Buccaneer (13), Dutch Adventurer (11), Spanish Costa Garda (16) | Sugar |

There is a hidden era 1580 in the data (era id 1) that no menu offers. The year shown is `1560 + 20 × era id +
years elapsed`, so the ids run 0, 2, 3, 4, 5, 6 for the six eras.

What else changes between eras:

* **Towns.** 30 towns in 1560 (25 Spanish, 2 English, 3 French, no Dutch), 36 in 1620, 39 from 1640 on (1680: 20
  Spanish, 10 English, 6 French, 3 Dutch). Section 4.3.
* **Ships met at sea**: each nation has five ship records per era (9.3).
* **The frigate**: ship type 5 is called "Fast galleon" before 1640 and "Frigate" from 1640 on, and from 1640 it sails
  a little closer to the wind (6.2).
* **Price and politics constants** (`Main` +0xF8, +0xF9, +0x18C):

| Era | Diplomacy divisor (lower = more changes) | Spanish embargo threshold | Treasure-fleet gold factor |
|---|---|---|---|
| 1560 | 150 | 105 | 255 |
| 1600 | 175 | 150 | 240 |
| 1620 | 140 | 135 | 230 |
| 1640 | 120 | 110 | 220 |
| 1660 | 105 | 115 | 160 |
| 1680 | 145 | 145 | 100 |

* **Treasure fleet and silver train**: their routes differ, and in 1620 and 1660 (odd era ids) both run one month
  earlier (4.5).

### 1.3 Starting setups

A setup (`Char` resource, [starting_setups.csv](../extracted/data/starting_setups.csv)) gives the party, the
reputation and the war/peace table. `ApplyStartingSetup` copies it, sets your personal fortune to 200 gold and your
standing with the pirates to −1, and picks one of four start points at random; the career begins in port at the
nearest town. `TitleMenu` draws day 65 + rnd(150) of the era's first year; the career then resumes from the date of
the last of six opening log entries, a little earlier, so it starts between late February and mid-July.

| Id | Setup | Ships | Crew | Cannon | Gold | Food (tons) | Goods | Reputation (S/E/F/D) | At war / allied at start |
|---|---|---|---|---|---|---|---|---|---|
| 1 | English Seahawk | Frigate, Pinnace | 156 | 20 | 1000 | 20 | 50 | 0/10/0/0, Captain (England) | Spain–England, Spain–France |
| 2 | French Corsair | Barque, Pinnace | 80 | 6 | 4000 | 30 | 0 | 0/0/2/0 | Spain–England, Spain–France |
| 3 | Dutch Privateer | Frigate | 175 | 22 | 4000 | 20 | 0 | 0/0/0/2 | Spain–Holland; England+Holland |
| 4 | English Explorer | Merchantman | 80 | 8 | 2000 | 20 | 30 | 0/1/0/0 | England+Holland |
| 5 | French Adventurer | Barque, Pinnace | 40 | 8 | 5000 | 10 | 10 | 0/0/1/0 | Spain–France; England+Holland |
| 6 | Dutch Trader | Cargo fluyt | 20 | 6 | 8000 | 20 | 25 | 1/1/1/1 | England+Holland |
| 7 | Spanish Renegade | Pinnace | 60 | 6 | 1000 | 10 | 0 | 0/0/0/0 | Spain–France |
| 8 | English Adventurer | Barque | 40 | 10 | 4000 | 18 | 0 | 0/2/0/0 | Spain–England; England+Holland |
| 9 | French Huguenot | Barque | 56 | 8 | 4500 | 12 | 10 | 0/0/0/0 | Spain–Holland, England–France |
| 10 | French Privateer | Pinnace, Pinnace | 48 | 10 | 3000 | 12 | 0 | 0/0/2/0 | Spain–France, Spain–Holland; England+Holland |
| 11 | Dutch Adventurer | Sloop | 40 | 8 | 4000 | 15 | 15 | 0/0/0/1 | England–France |
| 12 | English Buccaneer | Sloop | 40 | 8 | 2000 | 14 | 0 | 0/2/0/0 | Spain–England, England–Holland |
| 13 | French Buccaneer | Sloop | 48 | 8 | 1000 | 13 | 0 | 0/0/2/0 | Spain–England, Spain–France, England–France |
| 14 | Dutch Adventurer | Sloop | 40 | 6 | 2000 | 20 | 0 | 0/0/0/2 | England–Holland |
| 15 | English Pirate | Sloop | 56 | 8 | 1000 | 12 | 0 | all 0 | none |
| 16 | Spanish Costa Garda | Sloop | 50 | 8 | 2000 | 12 | 0 | 4/0/0/0, Ensign (Spain) | Spain–France |

The famous expeditions (ids 17–22) are in 1.6. The 4 × 4 relation table holds −1 war, 0 peace, +1 alliance.

### 1.4 Name, difficulty and special skill

After the setup the game asks for the family name, then "which difficulty level" (Apprentice, Journeyman,
Adventurer, Swashbuckler = 0–3, section 2), then the special ability (fencing, navigation, gunnery, wit and charm,
medicine = 1–5, section 3). `InitNewCareerRandomState` ([quiz.c](../source/dat/src/quiz.c)) then:

* lowers the reputation with all four nations by 16 (the quiz gives it back, 1.5);
* marks each town "known" (its details visible) with a chance that depends on the difficulty:
  100 % / 75 % / 50 % / 25 % for levels 0–3;
* clears every town's attitude and villain flag and draws a new governor's daughter for each town;
* picks a stop of the treasure fleet or the silver train for the quiz.

### 1.5 The intro story and the quiz

`RunIntroScript` plays a short story for your setup (script `Data 0`, one per setup; [open_data.md](../extracted/analysis/open_data.md) §1).
In it your patron asks: "Do you know when the treasure fleet (or silver train) arrives at *town* in *year*?" You
pick a month and then "early" or "late" in the month. The answer is a half-month slot: for a stop `s` of the
treasure-fleet route it is `(s + 18 − 2·(era & 1)) mod 24`, for the silver train `(s + 6 − 2·(era & 1)) mod 24`
(slot 0 = early January).

| | Right answer | Wrong answer |
|---|---|---|
| Reputation | +16 with all four nations (back to the setup's values) | stays 16 below the setup's values with every nation |
| Party | unchanged | no cannon, 80 gold, 8 wounds |
| Difficulty | as chosen | set to the hidden level 4 (section 2) |
| Intro sword fight | 100 men against 20, an easy win | 10 men against 200, hopeless |

After a wrong answer the story offers to start over (menu "rather unpromising start"). This quiz is the manual
check of the copy protection; the rebuild without `COPY_PROTECTION` counts every answer as right.

Before the first town menu of a new career the sailing master names the nearest town of each other nation, "a
few" or "many" days away in a compass direction (`SailingMasterAdvice`). "A few" means |dx| + |dy| ≤ 30 map points,
measured after a small axis has been dropped (3.7 in the bug list).

### 1.6 Famous expeditions

Six fixed scenarios, each in its own era and on a historical date. They go through the same name, difficulty,
skill and quiz steps, start in the travel menu at sea instead of a town, and **end at the first division of the
plunder** (`CheckCareerOver`). The result is the personal share and a reputation word
`min(int(share^0.7 / 40), 6)` (share in tens of gold); there is no Hall of Fame entry.

| Id | Expedition | Leader, year | Ships | Crew | Cannon | Gold | Food | Reputation (S/E/F/D), rank |
|---|---|---|---|---|---|---|---|---|
| 17 | Battle of San Juan de Ulúa | John Hawkins, 1569 | Galleon, Merchantman, 4 Pinnaces | 308 | 36 | 5000 | 75 | −6/4/0/0, Captain (Eng) |
| 18 | The Silver Train Ambush | Francis Drake, 1572 (menu: 1573) | Merchantman, Pinnace | 73 | 18 | 2500 | 30 | −6/6/0/0, Captain (Eng) |
| 19 | The Treasure Fleet | Piet Heyn, 1628 | 4 Frigates, 2 Sloops | 700 | 48 | 5000 | 200 | −6/0/0/30, Admiral (Hol) |
| 20 | The Sack of Maracaibo | L'Ollonais, 1666 | Sloop, 5 Pinnaces | 400 | 10 | 3000 | 60 | −6/0/1/0 |
| 21 | The King's Pirate | Henry Morgan, 1670 (menu: 1671) | Frigate, 2 Merchantmen, Barque, 2 Sloops, Pinnace | 600 | 30 | 3000 | 60 | −6/34/2/0, Admiral (Eng) |
| 22 | The Last Expedition | Baron de Pointis, 1697 | 5 Frigates, Sloop | 1200 | 40 | 2500 | 200 | −6/0/40/0, Baron (Fra) |

### 1.7 Saved games

You can save only in a town: "Check information" opens the travel menu, whose last item in port is "Save game"
(`SaveGameDialog`). The file holds the player state, the party, the towns as changed by play, the log, the voyage
state and the rest (layout in [game_data.md](../extracted/analysis/game_data.md)). A loaded game starts in that
town's menu.

---

## 2. Difficulty levels

`gDifficulty` is 0 Apprentice, 1 Journeyman, 2 Adventurer, 3 Swashbuckler. A wrong quiz answer sets a fifth level
4, which the status screen still calls "apprentice" (the fifth entry of the word list) but which is the hardest of
all. The difficulty rises by one when you accept "advance to the next level" at a plunder division (offered below
level 3) and falls by one each time you are imprisoned (not from level 4, which `& 3` turns into 0).

| Effect | Formula | Level 0 | 1 | 2 | 3 | 4 |
|---|---|---|---|---|---|---|
| Towns known at start | chance per town | 100 % | 75 % | 50 % | 25 % | – |
| Captain's share of the plunder | `(d+1) × 5 %` | 5 % | 10 % | 15 % | 20 % | 25 % |
| Morale | `− d` | 0 | −1 | −2 | −3 | −4 |
| Tavern recruits | factor `(fame + 7 − d) / 9`, minimum `(4 − d) × 6` | min 24 | 18 | 12 | 6 | 0 |
| Sea battle level D | `clamp(level + d − gunnery, 0, 4)` | 0 | 1 | 2 | 3 | 4 |
| Your broadside hits within | `500 − 75·D` | 500 | 425 | 350 | 275 | 200 |
| Enemy broadside hits within | `64·(D + 1)` | 64 | 128 | 192 | 256 | 320 |
| Enemy ship speed | one step slower at D = 0 | yes | – | – | – | – |
| Sword fight skill (11.5) | `clamp(opponent + d − fencing, 0, 4)` | +0 | +1 | +2 | +3 | +4 |
| Voyage skill (5.2) | `clamp(d − navigation, 0, 4)` | 0 | 1 | 2 | 3 | 4 |
| Voyage speed bonus | `(5 − skill) / 2` | +2 | +2 | +1 | +1 | 0 |
| Storm radius | `skill × 64` | none | 64 | 128 | 192 | 256 |
| Pirate hunter forces a fight | `rnd(3) < d` | never | 1/3 | 2/3 | always | always |
| Lookout names the waters | `d < 2` | yes | yes | – | – | – |
| Field-battle defender muskets | `2(d+1) + rnd(6)` per 16 men | 2–7 | 4–9 | 6–11 | 8–13 | 10–15 |
| Governor's daughter | `+ d` to her score | +0 | +1 | +2 | +3 | +4 |
| Evil Spaniard's move radius, at most | `rnd(d + 5)²` map points | 16 | 25 | 36 | 49 | 64 |
| Treasure map | one piece shows the whole map | yes | – | – | – | – |
| Sun sight | also gives longitude | yes | – | – | – | – |
| Return from retirement | offered | yes | yes | yes | yes | never |

---

## 3. Special skills

`gSpecialSkill` is read in only four places in the whole program, so each skill does exactly this:

| Skill | Effect in the code |
|---|---|
| 1 Fencing | Sword-fight skill −1 (`InitBattleStruct` from `MeleeSetup`): a longer and more random opponent lag, a slower fight, and at skill 0 no +8 reach for the opponent (11.5). |
| 2 Navigation | Voyage skill −1 (`SailVoyage`): higher map speed bonus, smaller storms, and at skill 0 half-rate steering (5.2). It does **not** touch the sea battle or the sun sight. |
| 3 Gunnery | Sea-battle level D −1 (`StartSeaBattle`): your hit window +75, the enemy's −64, and at D = 0 the enemy sails one speed step slower (10.3). |
| 4 Wit and charm | The governor's daughter's affection ×2 (14.6). |
| 5 Medicine | Health falls one step every 4 years instead of 3, and the same divisor decides whether you may return from retirement (14.8, 15.1). |

---

## 4. The world

### 4.1 The map

The Caribbean is a grid of 160 × 200 map points with four kinds of terrain: town, shoals/reefs, land and sea
(`GetTerrain`, [game_data.md](../extracted/analysis/game_data.md)). Each point is drawn as 32 × 16 pixels of map
tiles, so the whole map is 5120 × 3200 pixels. Towns are stamped into the terrain from the era's town list.

![The Caribbean in game tiles, quarter size](../extracted/images/map/caribbean_tiles_quarter.png)

Town maps by era, with the routes of the treasure fleet and silver train:
[1560](../extracted/images/map/cities_1560.svg), [1600](../extracted/images/map/cities_1600.svg),
[1620](../extracted/images/map/cities_1620.svg), [1640](../extracted/images/map/cities_1640.svg),
[1660](../extracted/images/map/cities_1660.svg), [1680](../extracted/images/map/cities_1680.svg).

### 4.2 Nations, war and peace

Four nations: Spain, England, France, Holland. Each pair is at war (−1), at peace (0) or allied (+1); the start
values come from the setup. Every month `DiplomacyEvent` ([monthly.c](../source/dat/src/monthly.c)) draws
`r = rnd(divisor)` with the era's divisor (1.2). If `r < 28`, the pair `(r & 3, (r >> 2) & 3)` moves one step,
towards war for r < 16 and towards alliance for r ≥ 16; draws with both nations equal (7 of the 28) or a relation
already at the end do nothing. So at most 21 / divisor per month, about 1 in 5 in 1660. When an alliance forms, the
first nation of the pair "offers pirate amnesty": your reputation with it rises to at least −3.

The governor tells you his nation's wars and alliances at each visit. With at least one war and your reputation ≥ 2
he adds "I charge you to seek out and destroy our enemy's ships and towns!"

### 4.3 Towns

Each town record (`City`, 28 bytes, [cities.csv](../extracted/data/cities.csv)) holds the nation, forts (0–4),
soldiers, citizens, gold, prosperity (0–255; shown as struggling / surviving / prospering / wealthy by
`prosperity >> 6`), trade flags, the town's attitude to you, a villain flag and the governor's daughter. The town
list ends with two "Florida Channel" waypoints of the treasure fleet, which are not towns. Towns with fewer than
600 citizens have no governor to visit. Three towns per era (four in 1600 and 1620) are inland and are reached
on foot only.

| Era | Towns | Spain | England | France | Holland | With forts |
|---|---|---|---|---|---|---|
| 1560 | 30 | 25 | 2 | 3 | 0 | 17 |
| 1600 | 30 | 26 | 2 | 2 | 0 | 17 |
| 1620 | 36 | 26 | 4 | 3 | 3 | 20 |
| 1640 | 39 | 24 | 7 | 5 | 3 | 24 |
| 1660 | 39 | 22 | 8 | 6 | 3 | 29 |
| 1680 | 39 | 20 | 10 | 6 | 3 | 31 |

The towns of 1660, the default era, at the start of a career (gold in gold pieces; "cheap"/"dear" are the merchant
flags of 8.5):

| Town | Nation | Forts | Soldiers | Citizens | Gold | Prosp. | Trade |
|---|---|---|---|---|---|---|---|
| Antigua | England | 0 | 60 | 1200 | 2000 | 80 | |
| Barbados | England | 2 | 150 | 2900 | 18000 | 150 | sugar dear |
| Bermuda | England | 0 | 30 | 700 | 1000 | 70 | |
| Campeche | Spain | 3 | 250 | 2000 | 20000 | 120 | goods dear |
| Caracas | Spain | 2 | 250 | 2800 | 12000 | 120 | goods dear |
| Cartagena | Spain | 4 | 400 | 5000 | 55000 | 180 | goods dear |
| Cumaná | Spain | 2 | 180 | 2100 | 10000 | 85 | goods cheap, sugar dear |
| Curaçao | Holland | 2 | 180 | 2200 | 15000 | 150 | |
| Eleuthera | England | 0 | 20 | 600 | 1000 | 35 | |
| Gran Granada (inland) | Spain | 0 | 200 | 2000 | 25000 | 130 | goods dear |
| Gibraltar | Spain | 0 | 50 | 1400 | 1000 | 80 | sugar cheap |
| Guadeloupe | France | 2 | 160 | 1900 | 10000 | 110 | sugar dear |
| Havana | Spain | 4 | 450 | 6500 | 60000 | 195 | goods and sugar dear |
| Léogâne | France | 0 | 60 | 800 | 2000 | 60 | |
| Maracaibo | Spain | 2 | 120 | 1800 | 15000 | 130 | goods dear |
| Margarita | Spain | 0 | 80 | 900 | 6000 | 75 | |
| Martinique | France | 2 | 160 | 1900 | 10000 | 110 | sugar dear |
| Montserrat | England | 1 | 60 | 1200 | 2000 | 80 | |
| Nevis | England | 1 | 80 | 2000 | 2000 | 110 | |
| Panama | Spain | 1 | 400 | 6000 | 80000 | 200 | goods dear |
| Petit-Goâve | France | 0 | 80 | 1300 | 5000 | 90 | |
| Port-de-Paix | France | 1 | 90 | 1600 | 8000 | 110 | food cheap |
| Port Royale | England | 1 | 80 | 1500 | 4000 | 110 | |
| Pto. Bello | Spain | 2 | 250 | 2500 | 15000 | 120 | goods dear |
| Pto. Príncipe (inland) | Spain | 2 | 220 | 3000 | 10000 | 130 | food cheap |
| Rio de Hacha | Spain | 1 | 120 | 1800 | 18000 | 100 | sugar cheap |
| San Juan | Spain | 3 | 250 | 2400 | 4000 | 110 | goods dear |
| Santa Catalina | Spain | 1 | 70 | 600 | 0 | 40 | |
| Santa Marta | Spain | 1 | 80 | 1600 | 10000 | 80 | food and sugar cheap |
| Santiago | Spain | 3 | 300 | 4000 | 40000 | 170 | goods and sugar dear |
| Santo Domingo | Spain | 3 | 280 | 3100 | 8000 | 120 | goods dear |
| St. Augustine | Spain | 1 | 80 | 1000 | 0 | 55 | |
| St. Eustatius | Holland | 2 | 80 | 1500 | 12000 | 160 | goods cheap, sugar dear |
| St. Kitts | England | 2 | 100 | 2500 | 6000 | 130 | sugar dear |
| St. Martin | Holland | 1 | 60 | 1300 | 3000 | 100 | |
| Tortuga | France | 1 | 70 | 1300 | 5000 | 90 | |
| Trinidad | Spain | 0 | 50 | 1000 | 0 | 80 | |
| Vera Cruz | Spain | 4 | 300 | 2500 | 35000 | 130 | goods dear |
| Villa Hermosa (inland) | Spain | 0 | 150 | 1600 | 15000 | 100 | goods dear |

A town's **attitude** to you (signed, 0 at the start) counts in many places: it is added to your reputation when
the fort decides whether to let you in (8.1), it is part of your land grant (14.4), and its absolute value (rounded
down to even) is added to the guns and the crew/4 of every ship met near it (10.1). It rises +2 when you marry the
daughter and is set to 0 by a letter of marque, 2 by a new governor you install, and 0 by any change of governor. It
falls −1 for an attack on a ship within 7 map points of the town, −1 for a failed mission, −3 for a sack.

### 4.4 How towns change

Monthly (`MonthlyUpdate`): each town grows with chance 1/4 (`TownGrowth`):

```
prosperity += rnd(255 − prosperity) / 32
r = rnd(prosperity)
citizens(in 100s) += (r + 24·month) / 256
g = r · citizens / 512, halved in Spanish towns;  gold(in 1000s) += g   (a byte: may wrap)
soldiers(in 10s) moves one step towards (g + citizens)/2
```

Then one random town may conquer another (`TownConquest`): two towns are drawn; if their nations are at war, the
attacker's garrison is more than twice the target's and they are less than 150 map points apart (|dx| + |dy|),
the target changes nation and gets a new governor. Your current town and, while a mission runs, the town that gave
it are never taken.

Then one event, in town number `Random() & 63` if that is a town (`TownEvent`), with equal chance:

| Event | Effect |
|---|---|
| Indians attack | soldiers halved |
| New gold mine | prosperity +64 (max 255), gold +12 000 (max 255 000) |
| Malaria | soldiers and citizens halved |
| New governor | attitude 0, a new daughter (unless she married you) |
| Pirates plunder | gold 0, prosperity −25 % |

The town also becomes "unknown" again. Trading for more than 200 gold moves prosperity to `prosperity·19/20 + 12`
(towards 240); a capture or sinking near the town costs it 10 prosperity, a sack 40.

### 4.5 The treasure fleet and the silver train

Each era's town list carries two 15-stop routes ([routes.json](../extracted/data/routes.json)); the fleet ends at the
two Florida Channel waypoints. 1660 example:

* Treasure fleet: Caracas, Maracaibo, Rio de Hacha, Santa Marta, Pto. Bello, Pto. Bello, Cartagena, Cartagena,
  Campeche, Vera Cruz, Vera Cruz, Havana, Havana, Florida Channel, Florida Channel.
* Silver train: Cumaná, Caracas, Gibraltar, Maracaibo, Rio de Hacha, Rio de Hacha, Santa Marta, Cartagena,
  Cartagena, Panama, Panama, Panama, Pto. Bello, Pto. Bello, Pto. Bello.

At the start of a career each is placed by the schedule (`InitSchedules`): stop = half-month of the year − 18
(fleet) or − 6 (train), + 2 in odd eras, mod 24; stops 15–23 mean "not in the Indies". After that
`AdvanceTreasureRoute` moves it each month **one or two stops at random** (on average 1.5 a month, so it falls
behind the printed schedule), skipping towns that are no longer Spanish. In October (September in 1620 and 1660)
the fleet starts again at stop 0 or 1; the train in April (March). Each town reached gains 10 prosperity; the fleet
also carries off three quarters of the town's gold. While either lies in a town, an attack there faces 100 more
soldiers each (13.1) and a sack adds `gold factor × 200` gold each: 51 000 in 1560 down to 20 000 in 1680. After a
capture the route is closed until its next restart.

Informants, married daughters and captured Spanish captains can tell you where both are (14.6, 12).

### 4.6 Hidden sites

`Data 2` holds 112 land points ([hidden_sites.csv](../extracted/data/hidden_sites.csv)). Up to three sites are used: a
pirate treasure (5 map pieces), your lost relative (4 pieces) and the lost Inca treasure (4 pieces). The first
piece of a site picks a random point whose nearest town is neither your current town nor another site's town.
`SearchForTreasure` (travel menu, on foot) spends 3 days and finds a site only if you stand **exactly** on its map
point; any number of pieces is enough, the pieces only show more of the map. One of the five treasure-map pieces
(they come in random order) adds "Somewhere near *town*"; the relative's map shows the town once complete.

| Site | Pieces come from | Found |
|---|---|---|
| Pirate treasure | a scruffy pirate in a tavern, 1 in 5 visits, 500 gold a piece (all at Apprentice) | 5000–13 000 gold (`(rnd(9)+5) × 1000`) |
| Lost relative | each evil Spaniard you beat in a duel (14.7) | the relative is rescued; one Inca piece; all villains vanish |
| Inca treasure | one piece per rescued relative | 100 000 gold |

---

## 5. Time and travel

### 5.1 The calendar

A year has 12 months of 30 days. Days pass at sea (one per 64 frames of the map engine, 5.2), 3 per town menu
action, 3 per search for treasure, 1 per sun sight, 104 for a new expedition and months in prison. At each new
month `AdvanceDays` ([career.c](../source/dat/src/career.c)) runs the monthly update: land income (5 gold per 50
acres), crew discontent +1 (+2 if you carry more than 327 670 gold), fame −1/8, reputations clamped to ±100,
the town changes of 4.4, the villains and the treasure routes; then morale is recomputed and, at sea, low morale
warns or mutinies (7.3). Your age is 25 + the years since the career began.

### 5.2 Sailing the map

`MapVoyageEngine` ([mapeng.c](../source/dat/src/mapeng.c)) steers the ship in 16 directions (the mouse, keys or
joystick turn the heading by one point on every other frame; half a point at voyage skill 0). Fire (or a click)
opens the travel menu. The fleet sails at the speed of its **largest** ship type, from the speed table of 6.2:

```
point of sail = ((heading + 8 − wind) >> 4) & 15        ; 0 = wind from astern, 8 = head to wind
target  = (Speed[largest type][point] + (5 − skill)/2) × 3
          × 2 if a storm is less than 700 away, then ÷ 2 if you are inside it
speed  += 2 per frame towards the target ; you move speed/2 units per frame
skill   = clamp(difficulty − (navigation skill), 0, 4)  ; bonus (5 − skill)/2 = 2, 2, 1, 1, 0
```

A map point is 256 units wide and 128 high, so a target of 18 (a galleon on a broad reach at skill 2) covers
2.25 points east-west per day. A frame lasts at least 3 VBL (60 ms at 50 Hz).

The map wind (`windDir`, the direction it blows towards) starts from the east at the start of a career and drifts every
128 frames by `((rnd(7) + 10 − wind/16) >> 1)` points, which pulls it back to blowing from the east to
east-south-east, the trade wind. Its strength for the voyage is fixed when you set sail:
`(|month − 5| + 1) / 2`, i.e. 0 in June, 3 in December and January.

### 5.3 Storms

`strength + 1` storms (1 in June, 4 from November to January) drift down-wind and re-enter at the up-wind edge of
the view. Distance is `max(dx, dy) + min/2`. Within 700 units your target speed doubles; inside a storm (closer than
`skill × 64`) it halves again and your heading is pulled one point towards the wind's direction every other frame,
so you are blown down-wind. At voyage skill 0 the storm radius is 0: you can never be caught.

### 5.4 Food

Food is counted in tons and 256ths of a ton. Every 64 frames (one day) each party eats one 256th of a ton per man:
one ton feeds 256 man-days, and "days of food" is food ÷ crew. With 20 days or less left, the master warns every 4
days. At 0, a third of the crew deserts (taking their share of the gold) and the food is set to 5 tons
(`VoyageEvent`). A party you divided off (5.8) that runs out of food disappears.

### 5.5 Reefs

Every 16 frames at sea the tile under the ship is checked; a reef tile wrecks a ship if the fleet's largest type is
a barque or bigger. The ship lost is the last one in the list of type barque or larger, with its share of the
cargo; the crew is cut to what the remaining ships can carry. A fleet of pinnaces and sloops is safe.

### 5.6 Going ashore and walking

Steering onto land puts the party ashore; the ship waits where you left it. On foot you move 2 units per frame on
each axis: half a map point east-west and one point north-south per day. Walking back into the sea takes you on
board only within 130 units of the ship; elsewhere the coast stops you. Entering a town square ends the voyage
(8.1); arriving on foot is "March into town", by ship "Sail into the harbor". On foot the travel menu offers
"Search" (4.6).

### 5.7 Sighting ships and the town alert

The nearest town is recomputed every 128 frames. Its **alert** (`gTownAlert`) starts at 0 whenever the nearest
town changes and grows:

| Cause | Alert |
|---|---|
| every 128 frames within 8 map points of the town | + (8 − distance) |
| declining or avoiding an encounter | +16 |
| a lost or fled boarding, and every landing after a fort battle | +16 |
| any sea battle within 12 points of the town | + (24 − 2 × distance) |
| a field battle | + frames / 99 |

Every 128 frames at sea, "Sail ho!" comes with chance `1 / |distance + alert/4 − 4|` (certain when that is 0 or 1),
unless you have fewer than 8 men per ship. The alert makes the town's ships bigger (9.1), hides its gold before a
sack (13.4) and steers the evil Spaniards away (14.7).

### 5.8 The travel menu

Fire at sea (or "Check information" in town) opens the travel menu with the date: continue, party status
(crew, cannon, gold, days of food, morale word, cargo, prisoners, ships), personal status (wife, title or
standing with each nation, age, health, wealth, land, fame, difficulty), the ship's log, maps (if you have a piece),
the cities you know, the sun sight, and one item by place: save game (in town), search (on foot), divide party (at
sea, with more than one ship and a free party slot), or rejoin party (when you meet one).

* **Standing words** without a title: reputation ≥ 2 "Letter of Marque", 0–1 "(no title)", −1 to −3 "wary",
  ≤ −4 "hostile".
* **Sun sight** (`TakeSunSight`): one day; you hold the gauge on the sun to read your latitude. At Apprentice the
  box also gives a dead-reckoning longitude `96.7 − 0.24 × x` degrees west.
* **Divide party** leaves the chosen ships at your position with 8 men each (and any men the remaining ships cannot
  hold), a share of the gold in proportion to the men, `crew × 7 / 256 + 1` tons of food and the cargo you assign.
  Up to three such parties wait on the map; sailing into one lets you rejoin it (a fleet over 8 ships must let
  ships go).

---

## 6. Ships

### 6.1 Ship types

A ship is one byte: type (0–7) and damage (0–15, in steps of 16 damage points). The formulas below are from
`CheckCrewAndHold`, `TavernRecruit`, `InitBattleShips` and `ShipPriceList`.

| Type | Ship | Hold (tons) `20t+20` | Max crew `(t+2)·32` | Max guns in battle `(t+2)·4` | Turn rate | Sale price (undamaged) `(t+1)·500` | Reef-safe |
|---|---|---|---|---|---|---|---|
| 0 | Pinnace | 20 | 64 | 8 | 3 | 500 | yes |
| 1 | Sloop | 40 | 96 | 12 | 3 | 1000 | yes |
| 2 | Barque | 60 | 128 | 16 | 2 | 1500 | no |
| 3 | Cargo fluyt | 80 | 160 | 20 | 2 | 2000 | no |
| 4 | Merchantman | 100 | 192 | 24 | 2 | 2500 | no |
| 5 | Fast galleon (before 1640) / Frigate | 120 | 224 | 28 | 2 | 3000 | no |
| 6 | War galleon | 140 | 256 | 32 | 1 | 3500 | no |
| 7 | Galleon | 160 | 288 | 36 | 1 | 4000 | no |

![Pinnace](../extracted/images/Anim_BPIRATES/0018_PINNACE2.png)
![Sloop](../extracted/images/Anim_BPIRATES/0019_SLOOP.png)
![Barque](../extracted/images/Anim_BPIRATES/0020_BARQUE.png)
![Cargo fluyt](../extracted/images/Anim_BPIRATES/0021_FLUYT.png)
![Frigate](../extracted/images/Anim_BPIRATES/0023_FRIGATE.png)
![War galleon](../extracted/images/Anim_BPIRATES/0024_WAR.png)
![Galleon](../extracted/images/Anim_BPIRATES/0025_GALLEON.png)
![Fast galleon](../extracted/images/Anim_BPIRATES/0026_FAST.png)

* **Hold.** The fleet's capacity is the sum of `20t + 20` tons. Food, goods and the second cargo take a ton per ton,
  cannon half a ton each; each cargo is capped at 255 tons.
* **Crew.** The fleet can hold `Σ (t + 2) × 32` men (recruits and joining sailors are cut to this). Each ship needs 8
  men: with fewer than 8 per ship you must abandon one (`CheckCrewAndHold`), and the last ship lost this way is a
  shipwreck.
* **Guns.** All cannon are counted together, but only the flagship fights: in battle it carries at most
  `(t + 2) × 4` guns and one gun per 4 men aboard.
* **Turn rate** in the sea battle: heading points per two frames (10.2).
* **Pictures.** On the map and in battle the three small types use the BARQ sprites, the five large ones the GALL
  sprites (MSpr 0–15 and 48–63 in [MSpr_BPIRATES](../extracted/images/MSpr_BPIRATES/)).

### 6.2 Speed by point of sail

`Main` +0x00 ([sailing_speed.txt](../extracted/images/sea_battle/sailing_speed.txt)); column 0 = wind from astern,
4 = wind on the beam, 8 = head to wind; columns 9–15 mirror the other side. −1 means the ship drifts backwards.

| Ship | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|---|
| Pinnace | 4 | 5 | 6 | 7 | 7 | 6 | 4 | 3 | 3 |
| Sloop | 5 | 6 | 7 | 7 | 6 | 5 | 4 | 2 | 2 |
| Barque | 4 | 5 | 5 | 6 | 5 | 4 | 3 | 2 | 1 |
| Cargo fluyt | 5 | 6 | 5 | 4 | 3 | 2 | 1 | 0 | −1 |
| Merchantman | 4 | 5 | 6 | 4 | 3 | 2 | 1 | 0 | −1 |
| Frigate (to 1620) | 5 | 6 | 6 | 5 | 3 | 2 | 1 | 0 | −1 |
| Frigate (from 1640) | 5 | 6 | 6 | 5 | 4 | 3 | 1 | 0 | −1 |
| War galleon | 4 | 5 | 5 | 4 | 3 | 2 | 1 | 0 | −1 |
| Galleon | 4 | 4 | 5 | 3 | 3 | 2 | 1 | 0 | −1 |

The table is the same in all eras except the frigate. The fore-and-aft rigged pinnace, sloop and barque still make
way head to wind; the square riggers are fastest with the wind on the quarter. Polar charts:
[1560](../extracted/images/sea_battle/sailing_speed_1560.svg), [1660](../extracted/images/sea_battle/sailing_speed_1660.svg).

### 6.3 Damage and repair

Damage is taken only in sea battles (10.3). The damage level (`damage / 16`) shows as "Sail damage" (1), "Lost a
mast" (2), "Hull leaking" (3 and 4); at 80 the ship sinks. Each 4 points of damage cost a quarter speed step in
battle (10.2). The level is stored with the ship and stays until repaired.

At the merchant, in port only (not when you walked in), the shipwright first buys ships if you have more than one:
`(10 − level) × (t + 1) × 50` gold, and then repairs: `level × (t + 1) × 50` gold, which clears all damage of that
ship. A captured ship keeps its damage only if it is level 2 or more.

### 6.4 The fleet and the flagship

Up to 8 ships. The first ship is the flagship. Before each sea battle with more than one ship you choose which ship
to command ("We have *n* men and *m* cannon ready"): `n = crew − 8 × (ships − 1)`, since 8 men stay on every other
ship. Losing a ship (`RemoveShip`) costs the fraction `(2t + 2) / fleet points` of your gold, food, goods, second
cargo and cannon, except when you sell it or abandon it for lack of men. Losing the last ship ends in prison or
castaway (14.8).

---

## 7. Crew

### 7.1 Recruiting

Each tavern visit offers recruits once (`TavernRecruit`, [tavern.c](../source/dat/src/tavern.c)):

```
c = citizens / 100
n = (c + rnd(c)) × (fame + 7 − difficulty) / 9
if crew < 4 × (4 − difficulty) × 6 and n < (4 − difficulty) × 6:  n = (4 − difficulty) × 6
n = min(n, fleet capacity − crew)          ; capacity Σ (t + 2) × 32
offered only if n ≥ 3 (and not after sneaking in)
```

Men also come from captured ships (12), from a new expedition (`fame + 16` men) and as a free top-up when you keep a
prize (12).

### 7.2 Morale

`ComputeMorale` runs every month and on loading:

```
morale = int(2 × sqrt(gold / 10 / crew)) − discontent + 4 − difficulty
```

`discontent` grows by 1 a month (2 above 327 670 gold) and is reset to 0 by a new expedition or prison. The word
shown is angry (morale ≤ −4), unhappy (−3 to 3), pleased (4–7), happy (≥ 8). Each captured ship adds +1 (+2 for a
quality-6+ ship) until the next monthly recalculation. In a sea battle morale sets your gun crew's quality
`clamp(morale/2 + 4, 0, 16)`, i.e. your reload time (10.3); in a town assault it sets your fighting factor (13.3).

### 7.3 Desertion, starvation and mutiny

| When | What happens |
|---|---|
| Leaving a town | `(3 − morale) × crew / 15` men desert if that is more than 1 (never the last man). |
| Each new month at sea, morale ≤ −4 | Mutiny: a third of the crew leaves, you duel the mutineer (skill 1), fame −4. |
| Each new month at sea, morale −3 to −1 | The sailing master warns you. |
| Food runs out | A third of the crew deserts; 5 tons of food. |

Men who leave always take their share of the ship's gold: `gold × n / crew`.

### 7.4 Dividing the plunder and the new expedition

"Divide up the plunder" in a town (`DividePlunder`, [town.c](../source/dat/src/town.c)):

```
share  = int(0.8 × gold / crew + 0.5)                  ; each man's share, as shown
mood   = min(3, int(sqrt(share/10) / 2.3))             ; angry, unhappy, pleased, happy
fame   = (fame + int(sqrt(share/10)) + 1) / 2
yours  = gold × (difficulty + 1) / 20                  ; "officer's portions": 2, 4, 6, 8
```

Your share goes into your personal fortune. Then the career may end by force (a famous expedition always ends here;
so does a career whose health has become "poor", 14.8), or you choose: plan another expedition, retire, or (below
Swashbuckler) advance a difficulty level. A new expedition (`NewExpedition`, `ResetParty`) passes 104 days and
starts again with **one ship** of the old flagship's type (repaired), `2t + 6` cannon, 15 tons of food, no cargo,
`fame + 16` men and a tenth of the hoard as working gold. The other ships are gone.

---

## 8. Towns

### 8.1 Arriving: enter, attack, sneak in, leave

`ArriveAtTown` shows the town, its forts and whether the treasure fleet or the silver train is there, and offers:
sail into the harbor (or march into town), attack the town, sneak into town, leave.

**Entering.** A town without a fort always lets you in. Otherwise:

```
x = (reputation with its nation + town attitude − crew / 100) × U,   U uniform in [0, 1)
x > −0.5  → welcome
else the fort opens fire; if x ≤ −1 and you came by ship, one random ship is sunk and you are back at sea
```

So with a negative base `b`, you are let in with chance `0.5 / |b|` and lose a ship with chance `1 − 1/|b|` (for
`b ≤ −1`). If no ship is sunk, the menu comes back and you may try again.

**Sneaking in** succeeds if `attitude × fame > −rnd(50)`. If it fails, a guard recognises you and you fight a duel
(skill 1); win or lose you are back outside. After sneaking in you cannot divide the plunder or recruit.

### 8.2 The town menu

Visit the governor, visit a tavern, trade with a merchant, divide up the plunder, check information (the travel
menu, with "Save game"), leave town. Every choice except "check information" costs 3 days. The governor can be seen
once per stay and not in towns under 600 citizens. The visit flags are reset when you come to a different town and
at each month at sea.

![Town menu with the town's details](../extracted/analysis/images_runtime/fixbugs_town.png)

### 8.3 The governor

`VisitGovernor` ([governor.c](../source/dat/src/governor.c)) runs in this order:

1. War and alliance news (4.2).
2. An evil Spaniard in town is spotted (14.7).
3. Missions: a running mission from this governor is judged, or a new one may be offered (14.5).
4. Pirate prisoners of this nation are handed over: reputation `+ rank/2 + 1` each.
5. Promotion, if your reputation is high enough, with a land grant and maybe news of a lost relative (14.4).
6. A random prisoner's family may offer ransom: `(rank + 1) × 500 × (1 to 3)` gold.
7. Depending on your reputation `r` with his nation: nothing at `r ≤ −4`; at `r ≥ 2` you meet his daughter (14.6);
   otherwise he offers a Letter of Marque (`r ≥ 0`) or an amnesty (`r < 0`) for `(4 − r³) × 200` gold: 600 at r = 1,
   800 at 0, 1000 at −1, 2400 at −2, 6200 at −3. Paying sets the town's attitude to 0 and your reputation +2 (to at
   most 2).

![Governor offers a Letter of Marque](../extracted/analysis/images_runtime/rt_gov_rep1.png)

### 8.4 The tavern

`VisitTavern` in this order:

1. The tavern keeper listens to the story of your last deed from the log.
2. Recruits (7.1).
3. An evil Spaniard may be spotted (14.7).
4. A traveller may sell news of a town you do not know: price `rnd(10) + 5` tens of gold, where 50 means no
   traveller; so 60–140 gold. Paying marks the town known and shows it.
5. A letter or secret documents for this town complete your mission (14.5).
6. One visit in five a scruffy pirate sells a piece of a treasure map for 500 gold (4.6).
7. Tavern news (the log's news since your last news) if more than 30 days have passed.
8. Patrons tell where any villain who passed through went (14.7).

![Tavern recruits](../extracted/analysis/images_runtime/rt_tav_T2.png)

### 8.5 The merchant and the shipwright

In a Spanish town the merchant refuses ("We do not trade with pirates!") when the town's prosperity exceeds the
era's embargo threshold (1.2) + 25 × your Spanish rank. Otherwise the shipwright comes first (6.3), then trade
(`VisitMerchant`):

```
c       = prosperity × (6 + |6 − month|) / 6          ; ×1 in July, ×2 in January
stock   = (citizens/100 + 10) × c / 150, + rnd(stock)    ; for each of gold, food, goods, second cargo
price   = int(c/50) + 3 for food, int(c/50) + 2 for goods and second cargo (tens of gold per ton)
cheap   : price/2 + 1      (flags: food, goods, second cargo)
dear    : price × 2        (goods, second cargo; the "food dear" flag has no effect)
purse   = min(15 × gold stock, 2500) tens of gold (at most 25 000 gold); kept while you stay
cannon  : sold only, 50 gold a pair; the merchant has none
```

Buying and selling use the same price. A deal is limited by your gold, the hold space and the merchant's purse.
Clicking and holding an arrow moves one unit at a time; a quick click moves as much as possible.

![Merchant](../extracted/analysis/images_runtime/rt_merch_A.png)

### 8.6 Leaving

Leaving town costs deserters (7.3). In port a random prisoner slot is drawn; if it holds a captain, he jumps
overboard and escapes. Then the crew and hold are checked (6.1).

---

## 9. Encounters at sea

### 9.1 Which ship you meet

`SeaEncounter` ([seabtl.c](../source/dat/src/seabtl.c)) chooses a ship record from the era's table for the nation
of the nearest town:

```
v = crew/50 + alert/6 − town attitude
class = v > 0 ? min(rnd(v)/3, 4) : 0              ; 0 small … 4 the nation's warship
with 40 % (always more than 12 points from a town): any of the 20 records at random
mission "capture the pirate" near its town: 50 % the pirate
nearest town holds the treasure fleet and rnd(24) > alert: the treasure galleon
```

A bigger crew and a higher alert therefore bring bigger ships. The battle strength of the ship is the record's crew
and guns plus `|attitude of the nearest town|` rounded down to even (10.1).

### 9.2 Your choices

1. "Sail ho! … investigate / continue our voyage?" (at Apprentice and Journeyman the master names whose waters you
   are in).
2. The ship's picture: "She looks like a *type*… investigate / sail away?"
3. Her colours: "close for battle / hail for news / sail away?"

Any choice that avoids the fight adds 16 to the town alert. Hailing shows the ship's news if your reputation with
her nation is above −4; at −4 or worse the hail is treated as an attack. Attacking within 7 map points of a town
lowers that town's attitude by 1.

**Named captains.** A ship of quality 6 or more whose nation you have a negative reputation with carries a named
captain: a pirate hunter, or a pirate. Your standing with the pirates is fixed at −1, so **every pirate ship has a
named pirate captain**. You cannot sail away at step 2, and at step 3 he forces the fight with chance `d/3`
(difficulty d; always from Swashbuckler). His level `rank/3` (0–2; the mission pirate 1) is added to the battle
level and the sword-fight skill.

### 9.3 Ships per nation and era

`Main` +0x100, five records per nation, from small (class 0) to the warship (class 4). Each cell: ship, flag (S, E,
F, D; P = pirate), men in battle (`crew byte × 4`), guns, quality q (3–9). Quality sets the enemy's reload, its
fighting factor in a boarding and the morale bonus for capturing it. Gold and cargo factors are in
[open_data.md](../extracted/analysis/open_data.md) §3.

| Era, waters | Class 0 | Class 1 | Class 2 | Class 3 | Class 4 |
|---|---|---|---|---|---|
| 1560 Spain | Barque S 36/4 q3 | Merchantman S 52/8 q4 | Galleon S 280/20 q5 | Pinnace P 48/4 q7 | War galleon S 320/32 q8 |
| 1560 England | Pinnace E 24/2 q5 | Barque E 28/4 q5 | Barque P 120/10 q7 | Galleon S 200/18 q5 | Frigate E 216/24 q8 |
| 1560 France | Pinnace F 28/2 q5 | Pinnace P 64/8 q7 | Barque P 160/16 q7 | Galleon S 240/20 q5 | Frigate F 224/24 q8 |
| 1560 Holland | Pinnace S 28/2 q3 | Merchantman S 48/8 q4 | Galleon S 260/22 q6 | Merchantman P 180/16 q7 | War galleon S 280/28 q6 |
| 1600 Spain | Merchantman S 48/6 q4 | Pinnace S 24/2 q3 | Galleon S 264/22 q5 | Pinnace P 60/6 q7 | War galleon S 292/30 q8 |
| 1600 England | Pinnace E 20/2 q4 | Merchantman E 36/6 q5 | Pinnace P 56/4 q7 | Barque E 24/4 q5 | Frigate E 192/24 q8 |
| 1600 France | Pinnace F 24/2 q4 | Barque F 28/4 q4 | Merchantman P 140/12 q7 | Merchantman F 40/6 q5 | Frigate F 196/24 q8 |
| 1600 Holland | Fluyt D 24/4 q4 | Merchantman D 36/6 q5 | Barque P 120/8 q7 | Barque D 20/4 q4 | Frigate D 192/24 q9 |
| 1620 Spain | Pinnace S 20/2 q4 | Merchantman S 44/6 q3 | Barque P 120/10 q7 | Galleon S 248/24 q5 | War galleon S 268/28 q8 |
| 1620 England | Pinnace E 16/2 q4 | Fluyt E 24/4 q4 | Merchantman E 36/6 q5 | Barque P 120/10 q7 | Frigate E 160/26 q8 |
| 1620 France | Fluyt F 28/4 q4 | Merchantman F 40/6 q4 | Barque F 24/4 q5 | Pinnace P 60/6 q7 | Frigate F 160/26 q8 |
| 1620 Holland | Fluyt D 20/4 q3 | Merchantman D 32/6 q4 | Fluyt D 20/4 q4 | Barque P 120/10 q7 | Frigate D 152/26 q8 |
| 1640 Spain | Pinnace S 16/4 q3 | Merchantman S 48/8 q4 | Barque P 100/12 q7 | Galleon S 232/24 q5 | War galleon S 248/28 q8 |
| 1640 England | Fluyt E 20/6 q4 | Pinnace E 12/4 q5 | Barque E 16/6 q5 | Merchantman P 152/12 q7 | Frigate E 184/26 q8 |
| 1640 France | Pinnace F 12/4 q5 | Merchantman F 40/8 q4 | Pinnace P 52/6 q7 | Barque F 20/6 q5 | Frigate F 168/24 q8 |
| 1640 Holland | Fluyt D 16/4 q4 | Barque D 12/6 q5 | Merchantman D 28/8 q5 | Pinnace P 60/4 q7 | Sloop D 96/12 q8 |
| 1660 Spain | Barque S 20/6 q4 | Pinnace P 60/4 q7 | Merchantman S 48/10 q3 | Sloop P 88/8 q7 | War galleon S 216/24 q6 |
| 1660 England | Merchantman E 32/8 q5 | Sloop P 96/8 q7 | Fluyt E 20/6 q5 | Barque P 124/14 q7 | Frigate E 188/26 q9 |
| 1660 France | Pinnace F 12/4 q5 | Merchantman F 32/8 q4 | Merchantman P 148/12 q7 | Barque F 20/6 q6 | Frigate F 184/26 q8 |
| 1660 Holland | Sloop D 12/6 q5 | Fluyt D 16/6 q3 | Merchantman D 28/8 q4 | Sloop P 92/8 q7 | Frigate D 188/27 q9 |
| 1680 Spain | Sloop S 16/4 q4 | Barque S 100/14 q7 | Merchantman S 32/12 q3 | Merchantman S 200/24 q5 | Frigate S 180/22 q6 |
| 1680 England | Fluyt E 16/4 q4 | Sloop E 92/12 q9 | Merchantman E 28/6 q5 | Sloop P 96/8 q7 | Frigate E 192/28 q9 |
| 1680 France | Merchantman F 32/6 q4 | Barque F 20/4 q4 | Sloop F 16/4 q6 | Barque P 116/18 q7 | Frigate F 196/27 q8 |
| 1680 Holland | Sloop D 8/2 q5 | Fluyt D 12/4 q4 | Merchantman D 24/6 q5 | Sloop P 80/10 q7 | Frigate D 184/26 q9 |

The treasure galleon (`Main` +0x18C) is a Galleon of 200–288 men and 24–28 guns depending on the era, with the gold
factor of 1.2.

---

## 10. The sea battle

![Sea battle](../extracted/analysis/images_runtime/rt_bat1.png)

The battle engine is `SeaBattleStep` ([seaeng.c](../source/dat/src/seaeng.c) / `seaeng.s`); the full mechanics are in
[sea_battle.md](../extracted/analysis/sea_battle.md). A frame lasts at least 4 VBL (12.5 frames per second at 50 Hz).

### 10.1 Setup

```
your men   = min(crew − 8 × (ships − 1), (t + 2) × 32)
your guns  = min(cannon, men / 4, (t + 2) × 4)
your gun-crew quality = clamp(morale/2 + 4, 0, 16)
enemy guns = record guns + (|town attitude| rounded down to even)
enemy men  = (record crew + same) × 4
start      : 2000 + rnd(3000) apart (4000 for a fort), head on, the enemy towards the nearest town
wind       : direction from the map, strength rnd(3) = light, medium, strong
level D    = clamp(captain level + difficulty − gunnery skill, 0, 4)
```

You start under battle sails. The men and guns not on the flagship stay out of the fight and are added back
afterwards.

### 10.2 Sailing, wind and sails

```
point of sail = ((heading + 8 − wind) >> 4) & 15
v = Speed[type][point] (enemy: −1 at D = 0) × 4 − damage / 4
full sails: v × 1.5
speed = clamp(v × 8 / (8 − (3 − turn rate) × wind strength), −24, 80)     ; panel shows speed / 4
```

The wind divisor leaves pinnaces and sloops unchanged, makes the turn-rate-2 ships up to 8/6 faster in a strong wind
and the galleons up to twice as fast. A negative speed drifts you down-wind. On every other frame you turn by your
turn rate (in 256ths of a circle); the enemy turns the same way towards its target. Pushing up or down without
turning asks for full or battle sails; the change takes 63 frames and stops your reload meanwhile. Battle sails halve
the hull damage you take. Every 1024 frames the wind may shift one point; only if it does, its strength changes by
−1 (25 %), 0 (50 %) or +1 (25 %), within light to strong.

![Sloop turning](../extracted/images/sea_battle/sloop_turning.gif)

### 10.3 Gunnery and damage

You fire the broadside that faces the enemy when your guns are loaded. Reload time is `|144 − 8 × quality|` frames
(112 at morale 0, 16 at morale 24 or more); the enemy's is `144 − 8 × q` (72–120). The enemy fires when you are within
6 points of its beam. A ball flies 128 units a frame; it resolves at its closest approach:

```
your ball hits    if closest approach < 500 − 75·D
enemy ball hits   if closest approach < 64·(D + 1)
on a hit:
  target damage += 4 × guns / (target type + 2)              ; halved under battle sails; never for a fort
  target men    −= ((men × guns / (type + 3)) × 4 + rnd(64)) / 64
  target guns   −= (4 × guns × shooter guns / (type + 3) + rnd(64)) / 64
```

A hit also turns the enemy down-wind until its next decision. Damage 80 sinks a ship.

### 10.4 The enemy's tactics and surrender

Every 64 frames the enemy computes an index into a stance table (`Main` +0x80):

```
s = 27 × range row + 9 × a + 3 × b + c
a = (enemy damage < your damage/2 + 1) + (enemy damage < 2 × your damage)
b = (enemy guns > your guns/2 + 1) + (enemy guns > 2 × your guns)
c = (enemy men × q/8 > your men/2 + 1) + (enemy men × q/8 > 2 × your men)
```

The range row is `((d + d/4) >> 12)` with `d` the range less a small varying offset (0 below about 3300). The
stance is 0 (close in, full sails), 1 (turn broadside on, battle sails) or 2 (run, full sails); stances 0 and 2 stay
within 80 points (of 256) of the wind. If `s = 0` and the range is under 1024, **the enemy strikes its colours**: its
damage is at least twice yours (and at least 1), its guns are at most half yours plus one, its men × quality / 8 at
most half your men plus one, and you are close.

### 10.5 How a battle ends

| Ending | Result |
|---|---|
| The ships touch (range < 500) | Boarding (11). |
| The enemy strikes | Capture without a fight (12). |
| Range > 8000 | The battle is over. If the enemy was undamaged (below 16) and not running, the enemy takes the largest of your other ships. |
| 1500 frames (2 minutes) without a hit | "After a long chase the sun sets." |
| Enemy sunk | No loot; the nearest town loses 10 prosperity. Sinking a ship costs no reputation. |
| Your flagship sunk | The ship and its share of the cargo are lost; one wound. With no ship left: castaway (14.8). |

After any battle within 12 map points of a town the alert rises (5.7). The log records a capture or an
"engagement"; the "sank" log entry is never written.

---

## 11. Boarding and the sword fight

![Sword fight on deck](../extracted/analysis/images_runtime/rt_mel1.png)

### 11.1 Setup

All hand-to-hand fights use `Melee` and `MeleeSetup` ([melee.c](../source/dat/src/melee.c)) with a record of men and
a fighting factor for each side. You first choose a weapon.

| Fight | Your men × factor | Their men × factor | Opponent level |
|---|---|---|---|
| Boarding | flagship's men × (7 − your damage level) | enemy men × (q − enemy damage level) | named captain `rank/3`, mission pirate 1, else 0 |
| Town assault | men × (morale/2 + rnd(3) + 3) | (soldiers + 5) × (forts + 5) | 0 |
| Duel (suitor, villain, mutineer, guard) | 1 × 9 | 1 × 9 | villain, suitor 0; mutineer, guard 1 |
| Intro fight | 100 × 32 or 10 × 16 | 20 × 16 or 200 × 32 | 0 |

The two sides share 47 **balance points**: you get `8 + 31 × yours / (yours + theirs)` (8–39), shown as Panic,
Shaken, Angry, Firm, Strong, Wild (one word per 8 points). The skill of the fight is
`clamp(opponent level + difficulty − (fencing skill), 0, 4)`.

### 11.2 Controls

You stand on the right; forward is to the left. The moves come from the table `Data 1`
([land_and_melee.md](../extracted/analysis/land_and_melee.md) A.2).

| Input | Without fire | With fire held |
|---|---|---|
| none | en garde, middle guard | – |
| up / down | high guard / low guard | – |
| forward | thrust, middle line | slash, middle |
| up + forward | thrust, high line | slash, high |
| down + forward | thrust, low line | slash, low |
| back (or back diagonals) | retreat 8 pixels per 2 frames | – |

A thrust takes 2 frames; a slash 3–4, with an open guard while you wind up, but it scores double. An attack is
blocked if the target's guard covers its line (high, middle, low); a blocked attack within 36 pixels is parried and
throws the attacker into a recoil. More than 48 pixels apart, "forward" walks.

![Fencing moves](../extracted/images/fencing/moves_keypad.gif)

### 11.3 Weapons

The weapon changes only reach and the points a hit takes. Reach is reduced further by the attack line (1 high, 2
middle, 4 low pixels).

| Weapon | Your reach | Points per hit (slash ×2) |
|---|---|---|
| Rapier | 36 | 2 |
| Longsword | 32 | 3 |
| Cutlass | 28 | 4 |

The opponent uses a rapier in duels and the intro, and a longsword or a cutlass (even chance) in crew fights; its
reach is `28 − 4 × weapon`, +8 from skill 1 upwards. A hit knocks the target back 4 pixels.

### 11.4 The crews fight

In boardings and town assaults the crews fight in the background every 16 frames:

```
a = rnd(your points × (your men + 8)/4) ;  b = rnd(their points × (their men + 8)/4)
b < a : they lose (men_total/64 + 1) men, you gain a point
else  : you lose (men_total/64 + 1) men, they gain a point
```

Men are lost only in these rolls, never by sword hits. A side is **exhausted** when its points reach 0 or its men
reach 1.

### 11.5 Winning, losing, and how the opponent fights

* **Won**: the exhausted opponent takes one more hit and falls, or is pushed off the left edge.
* **Fled**: you walk (or are pushed) off the right edge.
* **Lost**: you are exhausted and take one more hit.

The opponent has no move logic of its own: it replays codes recorded from your own recent states, with a random lag
of `rnd(15 − 3 × skill)` half-steps (0–14 at skill 0, 0–2 at skill 4; at most 1 once you are exhausted), and a fixed
habit per fight for the fire button (always, never, or as recorded). Each frame waits `3 × (6 − skill)` VBL in a crew
fight and `3 × (5 − skill)` in a duel, so higher skill also means a faster fight.

**Results.** A lost crew fight means capture and prison (14.8); a won or fled one costs the men lost. A duel that is
fled or lost (suitor, villain, mutineer, guard) "disgraces" you: fame is set to −1.

### 11.6 Duels

Duels are one man each at factor 9: the daughter's suitor (14.6), an evil Spaniard (14.7), a mutineer (7.3) and a
town guard after a failed sneak (8.1).

---

## 12. Captured ships, cargo and prisoners

A won boarding or a surrender runs `CaptureShip` ([seabtl.c](../source/dat/src/seabtl.c)):

* **Keep her or sink her.** Keeping her adds the ship (with a full fleet you must let one go). If your crew is
  below `8 × slot` it is topped up to that for free.
* **Fame +1**, morale +1 (+2 for quality 6+). Reputation −1 with her nation (spread to its allies and enemies, 14.1),
  not for a pirate. Within `type + 5` points of a town that town loses 10 prosperity, and her crew may tell where a
  villain went.
* **Named captain** of a Spanish or pirate ship: ask about the treasure fleet, the silver train, or hold him for
  ransom (he joins your prisoners). The mission pirate completes your mission instead.
* **Loot**, in the exchange screen:

```
gold   = rnd(((prosperity of nearest town + 64) / 16) × gold factor) × 10
food   = crew byte + rnd(crew byte) tons
goods, second cargo = each cargo factor × (R / 65536)², R a fresh random 16-bit number   ; skewed towards little
cannon = her guns
cut down to the prize's hold (20t + 20) by removing food, goods, cargo in turn
```

* **Sailors who wish to join**: `rnd((fame + 5) × crew byte / 10)`, offered if more than 1 and they fit.

**Prisoners** (up to 8): a governor of the pirate's nation pays reputation for pirates (8.3); any governor may
relay a ransom offer; a prisoner may escape when you leave a port (8.6); all are lost if you are imprisoned.

---

## 13. Attacking towns

"Attack the town" from the arrival menu (`AttackTown`, [town.c](../source/dat/src/town.c)). If the treasure fleet
or the silver train is in town, 100 soldiers each are added first, for good.

### 13.1 From the sea: the fort battle

Arriving by ship at a town with forts, you first fight the fort as a sea battle: the fort has guns `forts × 12`
and men `(soldiers/10 + 1)/2 × 4`, never moves, always has you on its beam, and cannot be damaged or sunk (its guns
and men can be shot away). Touching the coast within 2000 of the fort, or coming within 1012, is the landing;
touching it farther away runs you aground; sailing out of the view ends the attack. Afterwards the garrison is
`half the soldiers + the fort's surviving men`, and only the flagship's men storm the town. The landing itself
costs 2 fame and 16 alert (bug 1.7).

### 13.2 Overland: the field battle

Marching on a fortified town with at least 100 soldiers and no more than 1.5 men per soldier
(`crew ≤ soldiers × 1.5`) starts a field battle first (`LandBattle`, [landbtl.c](../source/dat/src/landbtl.c);
[land_and_melee.md](../extracted/analysis/land_and_melee.md) B). The coast is a template chosen by your approach side
and the town's neighbours, dotted with 9–24 patches of woods and swamp. You always attack from the left or right.

![Field battle at Cartagena, 1660](../extracted/images/land_battle/1660_Cartagena.png)

| Terrain | Your speed | Defence |
|---|---|---|
| clear | 6 (cavalry 10) | – |
| cover (woods, buildings) | 4 | hits halved |
| swamp | 2 | – |
| water | 2 (defenders 8) | hits doubled |

Units with morale above 16 move 1.5 × faster.

* **Your men**: three units (half the crew, then up to half the rest, then the rest), 10–15 muskets per 16 men,
  morale 79. Fire cycles the selected unit; holding fire moves all of them.
* **Defenders**: `soldiers + 5` men (+128 if an evil Spaniard is in town) in four units: a fort garrison
  (never moves, never dies, takes a quarter damage), cavalry (no muskets, four times the strength in melee) and
  infantry. Muskets: section 2.
* **Firing**: each unit fires every 16 steps at the nearest enemy within 128 (hidden units only within 31);
  closer than 32 it is melee at full strength. Damage `r = rnd((power × 32 + 16)/distance)` (halved in cover, doubled
  in water, quartered on the fort): men −`r/2 + 1`, morale −`r × 128 / men`. A unit at morale 0 loses an eighth of its
  men; below 16 within 100 it routs.
* **Victory**: one of your units reaches the fort garrison (fires on it from within 32). **Defeat**: fewer than 2 men,
  or 1000 steps (about 5 minutes) without a shot. A step is 15 VBL (0.3 s).

After a victory the soldiers left are the survivors / 10 and the assault (13.3) follows; after a defeat the attack is
over ("Failed to capture").

### 13.3 The assault

Without forts, or after a won fort or field battle, your men fight the garrison as a crew sword fight (11.1, with
`soldiers + 5` defenders at factor `forts + 5`). Fleeing costs 1 fame and 1 reputation; losing means prison.

### 13.4 Sacking

A won assault sacks the town (`SackTown`):

```
prosperity −20, twice (−40)
loot gold = town gold × 15 / (alert + 15)              ; all of it at alert 0
          + 51 000 … 20 000 each for the treasure fleet / silver train in town (4.5)
town gold −= 2 × loot                                  ; so the treasury is usually emptied
food, goods, second cargo: rnd(prosperity) tons each ; cannon: 12 per fort
```

With alert 12 or more the town warns "Some" (12–26), "Much" (27–41) or "Most" (42+) of its gold was hidden. A sack
costs reputation −1 with the town's nation, −3 if the loot is 1000 gold or more (with fame +2), and town attitude −3.
A villain in town is met (14.7), and a "rescue the governor's son" mission for this town is completed.

**Taking the town.** If `crew ≥ c + rnd(c)` with `c = citizens / 10`, the governor flees and you install a new one of
any nation: town attitude 2, a new daughter, and if you choose another nation, +3 reputation with it and a further
−2 with the old one.

---

## 14. Career

### 14.1 Reputation

Each nation keeps a reputation, clamped to ±100 monthly. Most changes go through `ApplyRepChange(delta)`
([career.c](../source/dat/src/career.c)): the nation concerned gets `delta`, and each other nation gets `delta ×
relation` (its allies also lose, its enemies gain). A side effect never carries a reputation across the line
between 1 and 2: from below it stops at 1, from above at 2.

| Event | Reputation |
|---|---|
| Capturing a ship (not a pirate) | −1, spread |
| Sacking a town | −1, −3 with 1000+ gold loot, spread |
| Fleeing a town assault | −1, spread |
| Installing a new governor of another nation | +3 new nation, −2 old (spread) |
| Letter of Marque / amnesty | +2, to at most 2 |
| Delivering a pirate prisoner | `+ rank/2 + 1` with his nation |
| Mission completed / failed | +1 / −1 |
| Alliance with amnesty | raised to at least −3 |
| New career | the setup's values; a wrong quiz answer leaves all 16 lower |

### 14.2 Fame

Fame is a signed number shown as cowardly (≤ −4), promising (−3 to 3), well known (4–7), famous (8–11),
notorious (12–15), infamous (16+). It rises +1 per capture and +2 per rich sack, is averaged with the plunder share
at each division (7.4), falls −1/8 each month, −1 for a fled assault, −2 for a failed boarding or a fort landing,
−4 for a mutiny, and is set to −1 by a lost duel (which still reads "promising"). It multiplies recruits, joining sailors and sneaking, sets the
crew of a new expedition and the length of a prison term, and counts 200 points each at retirement.

### 14.3 Letters of marque and amnesty

See 8.3. A letter is the only way to push your reputation to 2 when side effects cannot.

### 14.4 Promotions and land

At a governor of a nation (`Promote`), the next rank r is granted when your reputation with it reaches `r² + 2`:

| Rank | Ensign | Captain | Major | Colonel | Admiral | Baron | Count | Marquis | Duke |
|---|---|---|---|---|---|---|---|---|---|
| Reputation | 3 | 6 | 11 | 18 | 27 | 38 | 51 | 66 | 83 |

One step per visit. Your reputation is cut back to the threshold, and the excess plus the town's attitude, if
positive, is granted as land: 50 acres per point. Land brings 5 gold per 50 acres a month and counts at retirement.
After a promotion (not in a famous expedition) you may hear of a lost relative (14.7).

![Promotion and land grant](../extracted/analysis/images_runtime/rt_prom_P1_b.png)

### 14.5 Missions

`Missions` ([governor.c](../source/dat/src/governor.c)) offers one mission at a time, if the town's attitude is ≥ 0
and your reputation is at least 4 × the mission type:

| Type | Mission | Target | Reputation | Done when |
|---|---|---|---|---|
| 1 | Deliver a letter | a town of his nation or one at peace with it | 4 | you visit the target's tavern |
| 2 | Deliver secret documents | an enemy town | 8 | you visit the target's tavern |
| 3 | Capture a pirate | an allied or own coastal town | 12 | you capture him near that town (half the encounters there are him) |
| 4 | Rescue the governor's son | an enemy town | 16 | you sack that town |

A fifth type is rolled one time in five and dropped. Report back to the governor who gave it: success brings +1
reputation with his nation; visiting him before it is done counts as a failure (−1 reputation, −1 attitude). In the
original, success also **lowers** his attitude by the mission type (bug 1.2), which usually stops his further
missions. Prison cancels the mission.

### 14.6 The governor's daughter

With reputation ≥ 2 the governor introduces his daughter (`GovernorsDaughter`). Each town's daughter has a class k
from 0 (plain) to 3 (beautiful), redrawn with each new governor.

```
score = (2 × rank with his nation + personal fortune / 4990 + difficulty) / (k + 1)
nothing happens if score < 1 or you are already married (anywhere)
a = score / 2, × 2 with wit and charm
propose:   a < 4 → refused;  a ≥ 4 → duel with a rival suitor; win → married, attitude +2
converse:  rnd(a) > 2 → she becomes an informant      ; chance (a − 3)/a for a ≥ 4
```

A wife or an informant reports the position of the treasure fleet and the silver train at every later visit. The
wife's class counts at retirement: `1000 × (k + 1)` points.

![Proposal refused](../extracted/analysis/images_runtime/rt_dau_D1_b.png)

### 14.7 The lost family, the evil Spaniards and the maps

Your sister, father, mother and uncle (in this order) are lost. After a promotion, while fewer than 4 are rescued
and a villain slot is free, a governor names a new **evil Spaniard** who knows where the next relative is; he starts
in a random Spanish town (`LostRelativeNews`). Up to 4 villains roam at once. Each month each one moves to the best
Spanish town without another villain within a random radius `rnd(difficulty + 5)²`: far from the last town that saw
a high alert, friendly to you, and with much garrison for its gold (`MoveVillains`).

Tavern patrons, travellers, the crews of ships you capture near a town and the town you sack tell you which villains
passed through and where they went. When you visit a governor or tavern, or sack the town, where a villain is, you
spot him and duel (skill 0). He then flees to a random town; if you won, you get one piece of the relative's map.
Rescuing a relative (4.6) removes all villains and gives a piece of the Inca map.

### 14.8 Wounds, prison, age and health

**Wounds**: +1 for a lost crew fight and for a sunk flagship; 8 after a wrong quiz answer.

**Prison** (`CapturedByEnemy`, `Imprisoned`): after a lost crew fight, or when your last ship is lost in port; a
castaway at sea goes through the same months. `fame/2 + 7` periods of 27 days pass. You lose a tenth of your
personal fortune and start again with one ship of your old flagship's type, `fame + 16` men, a tenth of your
fortune as gold, 15 tons of food; the mission and the prisoners are lost, and the difficulty drops one level.

**Health** (`HealthLevel`):

```
h = min((years of career + wounds) / (3 + medicine), 3)     → fine, good, fair, poor
```

So without wounds health turns "poor" after 9 years (12 with medicine). When it is poor at a plunder division or at
the start of a prison term, the crew scatters and the career ends.

---

## 15. Retirement and the final score

### 15.1 Ending a career

A career ends when you choose "retire" at a plunder division, when health forces it (14.8), or at the end of a
famous expedition. If it ended in port, was not an expedition and the difficulty is not 4, and
`(years + wounds) / (3 + medicine) < 4`, you may "return to the pirate life" (a new expedition) instead.

### 15.2 The retirement report

`RetirementReport` ([retire.c](../source/dat/src/retire.c)) prints:

* **Standing**: your titles, and "an undistinguished / an average / a greatly admired / an extremely important member
  of your community" for a sum of rank numbers of 0 / 1 / 2 / 3 or more (`min(Σrank × 5/2 + 4, 11)`).
* **Wealth**: `w = min(int(sqrt((fortune + land × 20) / 5000)), 6)` with fortune in gold and land in acres:
  under 5000 gold a pauper, then very poor (5000), average (20 000), somewhat prosperous (45 000), rather wealthy
  (80 000), very wealthy (125 000), extremely wealthy (180 000). 50 acres count as 1000 gold.
* **Reputation as a captain**: `clamp(fame/4 + 1, 0, 6)`, from "cautious and cowardly" to "brave, bold, and fearless".
* **Age, bride, rescued relatives, wounds**, and your mood: `hp = (1 + wife/8 − wounds/6 + relatives/8) ×
  (25 − years)/20` (at least −1), shown as `clamp(int(3 × hp), 0, 5)`: sad and bitter … happy and fun-loving.
  "wife" is the bride's class + 1.

### 15.3 Pirate points and the final title

`PiratePointsAndJob`:

```
score  = fortune/10 + 50 × land(50-acre units) + 500 × Σ ranks + 200 × fame
         + 1000 × (bride class + 1, or 0) + 1000 × relatives rescued − 1000 × wounds
points = int(score / 330 × (25 − years) / 20)
job    = points > 0 ? max(19 − points/5, 0) : min(20 − points/10, 23)
noble  = (points − 100) / 20, truncated, at most 4 → baron, count, marquis, duke, prince
```

A career of 5 years counts in full; each further year costs a twentieth. Because the division truncates towards
zero, 81–99 points already make you a baron.

| Points | Job | Points | Job | Points | Job |
|---|---|---|---|---|---|
| 95+ | King's advisor | 60–64 | General | 25–29 | Tavernkeeper |
| 90–94 | Governor | 55–59 | Sugar planter | 20–24 | Sailing master |
| 85–89 | Lt. governor | 50–54 | Merchant captain | 15–19 | Sergeant |
| 80–84 | Fleet admiral | 45–49 | Council member | 10–14 | Bartender |
| 75–79 | Rich banker | 40–44 | Colonel | 5–9 | Sailor |
| 70–74 | Plantation owner | 35–39 | Shop owner | 1–4 | Farm hand |
| 65–69 | Wealthy merchant | 30–34 | Major | 0 to −9 | Rogue |
| | | | | −10 to −19 | Scoundrel |
| | | | | −20 to −29 | Pauper |
| | | | | −30 and less | Beggar |

The shipped Hall of Fame bears this out: 83 points "Fleet admiral", 58 "Sugar planter", 0 "Rogue". The 24 job names
are CSt#262 in [CSt_lists.txt](../extracted/text/CSt_lists.txt), each with its own portrait (`ANIM_ADVISOR` …).

### 15.4 The Hall of Fame

At the end of a career that ended in port (not an expedition, and not a forced end in prison after a defeat at sea)
with 0 or more points you may record it in `HALL_O_F.AME`: ten
entries of name, title and points, sorted by points ([hall_of_fame.txt](../extracted/data/hall_of_fame.txt) is the
shipped file, led by "Sidbeard, Fleet admiral, 83").

---

## 16. Where the Atari ST release surprises

The game as shipped has a few bugs a player can meet. The full list with evidence is
[original_game_bugs.md](../extracted/analysis/original_game_bugs.md); the rebuild can fix them with `FIX_BUGS`.

| Bug | What you notice |
|---|---|
| 1.1 | Plunder that takes you past 655 350 gold wraps round to a small sum. |
| 1.2 | A completed mission lowers the governor's attitude. |
| 1.3, 1.14, 1.16 | After prison or shipwreck you restart where the voyage was, not next to the town or on an island. |
| 1.4 | Villains never go to a town whose garrison (in tens) exceeds its gold (in thousands). |
| 1.6 | Dividing the party with under 8 men per ship left behind gives your party a full crew and a wrapped gold value; the ships left behind starve. Too little food wraps to 255 t and can lock the trade screen. |
| 1.7 | A successful landing after a fort battle costs 2 fame and 16 alert. |
| 1.11 | Until the first month ends the game thinks it is January (double prices, 4 storms). |
| 1.12, 1.13 | A huge share per man overflows: angry crew, wrapped fame. |
| 1.17 | With a crew of about 500 or more a field-battle hit can make the enemy braver. |
| 1.18 | A mutiny during a voyage step replaces the voyage event: a lost mutiny duel is handled as a reef and can cost a ship. |
| 2.6 | With under 8 men per extra ship the flagship fights with a negative crew. |
| 3.4, 3.5 | Keeping a prize can top up your crew for free; winning an informant re-enables the plunder division after sneaking in. |
| 3.10 | Every trade, plunder or division screen drops an odd cannon. |
| – | Capturing the treasure galleon at sea does not end the fleet's stay: it can be met and taken again ([strategy.md 3.5](strategy.md#35-the-treasure-fleet-and-the-silver-train)). |

Also by design rather than by bug: hailing a ship of a nation that hates you (reputation ≤ −4) starts a battle; the
Personal status age counts from the era's first year, so in a famous expedition it is older than the age at
retirement; and the hidden level 4 shows as "apprentice".

---

## 17. Where to look

* Source ([`../source/dat/src/`](../source/dat/src/)): [newgame.c](../source/dat/src/newgame.c) and
  [quiz.c](../source/dat/src/quiz.c) (start, quiz), [career.c](../source/dat/src/career.c) (days, morale, health,
  reputation, ships lost, prison), [monthly.c](../source/dat/src/monthly.c) (towns, diplomacy, villains, treasure
  routes), [town.c](../source/dat/src/town.c) (arrival, merchant, plunder, attack),
  [governor.c](../source/dat/src/governor.c), [tavern.c](../source/dat/src/tavern.c),
  [travel.c](../source/dat/src/travel.c) (travel menu, treasure, dividing the party),
  [voyage.c](../source/dat/src/voyage.c) and [mapeng.c](../source/dat/src/mapeng.c) (sailing the map),
  [seabtl.c](../source/dat/src/seabtl.c) and [seaeng.c](../source/dat/src/seaeng.c) (encounters, sea battle, capture),
  [melee.c](../source/dat/src/melee.c) and [meleeeng.c](../source/dat/src/meleeeng.c) (sword fight),
  [landbtl.c](../source/dat/src/landbtl.c) (field battle, sack), [retire.c](../source/dat/src/retire.c) (score),
  [trade.c](../source/dat/src/trade.c) (exchange screen), [pirates.h](../source/dat/src/pirates.h) (types, constants).
* Analysis ([`../extracted/analysis/`](../extracted/analysis/)): [game_rules.md](../extracted/analysis/game_rules.md)
  (all formulas), [sea_battle.md](../extracted/analysis/sea_battle.md),
  [land_and_melee.md](../extracted/analysis/land_and_melee.md), [game_data.md](../extracted/analysis/game_data.md)
  (map, records, save format), [open_data.md](../extracted/analysis/open_data.md) (quiz, fencing table, `Main`,
  log types), [original_game_bugs.md](../extracted/analysis/original_game_bugs.md),
  [runtime_verification.md](../extracted/analysis/runtime_verification.md).
* Data ([`../extracted/data/`](../extracted/data/)): [cities.csv](../extracted/data/cities.csv),
  [starting_setups.csv](../extracted/data/starting_setups.csv), [routes.json](../extracted/data/routes.json),
  [hidden_sites.csv](../extracted/data/hidden_sites.csv), [hall_of_fame.txt](../extracted/data/hall_of_fame.txt);
  texts in [CStr.txt](../extracted/text/CStr.txt) and [CSt_lists.txt](../extracted/text/CSt_lists.txt).
