# Pirates! — map, game data and save format

All addresses are PIRATES.DAT at base 0x10000; names are applied by `ghidra_scripts/ApplyGameData.java`.
Data files are produced by `tools/dump_text.py`, map images by `tools/render_map.py`.

## World map

The Caribbean is a grid of **160 × 200 map points**, 2 bits each (`GetTerrain` 0x19FE8):

```
terrain(x, y) = (Data3[Data4[(y>>3)*40 + (x>>2)] * 8 + (y & 7)] >> (6 - 2*(x & 3))) & 3
```

* `Data 4` (1024 bytes, 1000 used): 40 × 25 grid of block numbers, one block per 4 × 8 points.
* `Data 3` (2048 bytes): 256 blocks × 8 rows; each row byte holds 4 points (high bits first).
* Values: **0 town, 1 shoals/reefs, 2 land, 3 sea** (enum `Terrain`; `GetTerrain` returns a short). The resource contains no towns; `LoadMapData`
  (0x1F66E) clears the two bits at every city position of the current era.

City coordinates (`x`, `y` in `cities.csv`) are map points. One point is drawn as **4 × 2 tiles**
of the 8×8 `mapfont` (`BuildMapView` 0x19DC8 / `DrawMapCell` 0x19EA6), i.e. 32 × 16 pixels, so the
raw grid looks squashed 2:1 and the full map is 640 × 400 tiles (5120 × 3200 pixels):

* Tile character = `'P'` | base[terrain] (base table 0x375A0: town 0x00, shoal 0x0C, land 0x04, sea 0x08)
  + `rand() % 4` for variety, with MWC `srand((2x+1)*0x3001 + (2y+1)*0x4200)` per point.
* Where water/non-water differs from the point above, the top tile row uses `base ^ 0x30`
  (coast edge); where it differs from the point to the left, the first tile of each row is
  `base | 0x31` (`| 0x30` on an edge row).
* Tiles are drawn as "text" by `DrawTileString` (0x2C8FC): tile *n* is character `0x50 + n`.

`Data 1` (1024 bytes, loaded to 0x3A078) is not map data: it is the **fencing move table** (`gFencingMoves`, see `open_data.md`; how the duel engine and its AI use it: `land_and_melee.md`).
`BPIRATES Data 2` is 112 (x, y) map points, all on land: candidate **hidden sites** — the game draws up to
three of them into `gHiddenSites` (0x3AFC6, 3 × 8 bytes: flags, x, y, nearest town), presumably the
buried treasure and lost-family locations of the story.

Outputs: `images/map/caribbean_tiles.png` (game tiles, full size), `caribbean_tiles_quarter.png`,
`caribbean_terrain.png`, `cities_<year>.svg` (towns by nation, treasure fleet, silver train),
`data/terrain.txt`, `data/hidden_sites.csv`.

## City records (`City`, 28 bytes; `ShowCityInfo` 0x11A72; Ghidra: `struct City`, the whole resource is `CityResource gCityData` at 0x39BB2 with `cities[42]` at 0x39BD4, `ApplyCityStruct.java` / `ApplyCityResource.java`)

| Off | Field |
|---|---|
| +0 | flags: **0x80 known** (info shown, else "(no info)"), **0x40 approached overland**; trade modifiers 0x04 food cheap, 0x02 goods cheap, 0x01 second cargo cheap, 0x10 goods expensive, 0x08 second cargo expensive; 0x20 food expensive, but the price loop skips doubling for food, so it has no effect (small outposts). The trade bits are confirmed by `VisitMerchant` 0x10602: cheap = `price/2 + 1` for bit `1 << (3 − i)`, dear = `price × 2` for bit `1 << (6 − i)`, i = 2 goods / 3 cargo2 only (game_rules.md 1.1) |
| +1, +2 | x, y (map points) |
| +3 | nation 0 Spain, 1 England, 2 France, 3 Holland |
| +4 | forts (0 none, 1 "One fort", n "%s forts") |
| +5 | soldiers ÷ 10 |
| +6 | citizens ÷ 100 |
| +7 | gold ÷ 1000 |
| +8 | prosperity 0–255; `>> 6` → struggling / surviving / prospering / wealthy (CSt# 14) |
| +9 | town's attitude to the player (signed; fort, land grants) |
| +10 | 1 while an evil Spaniard is in town |
| +11 | governor's daughter: bits 2–3 picture, 0x40 married to you, 0x80 informant |
| +12 | name[16] |

The era header holds 16 + 16 city indices: the treasure-fleet and silver-train schedules
(the questions "when does the %h arrive at %s in %u?"). The last two records are the
"Florida Channel" waypoints; the town count is `count − 2` (`gTownCount` 0x3A49A).

## Starting setups (`Char`, 82 bytes; `ApplyStartingSetup` 0x1BBDE; Ghidra: `struct CharSetup`, ApplyCharSetup.java)

| Off | → | Field |
|---|---|---|
| +0x00 | | name[20] |
| +0x14 | `gCrew` 0x38012 | crew (word) |
| +0x16 | `gCannon` 0x38014 | cannon |
| +0x17 | `gPlayerNation` 0x38015 | nation |
| +0x18 | `gGold10` 0x38016 | gold ÷ 10 (word) |
| +0x1A / +0x1E | 0x38018 / 0x3801C | food high / low byte |
| +0x1B | 0x38019 | goods (tons) |
| +0x1C | 0x3801A | second cargo (tons) |
| +0x1F | 0x3801D | fleet points = Σ (ship type & 7)·2 + 2 |
| +0x20 | `gShipCount` 0x3801E | number of ships |
| +0x21…+0x28 | `gShips` 0x38023 | ships: `Ship gShips[8]`, one byte each, `type:4` (`ShipType`, CSt# 11: Pinnace … Fast galleon) and `damage:4` |
| +0x2A…+0x2E | `gReputation` 0x3E4B2 | signed standing with Spain, England, France, Holland, pirates |
| +0x2F…+0x33 | `gRank` 0x3E4B7 | rank per nation (CSt# 4: Mr. … Duke) |
| +0x34…+0x43 | `gNationMatrix` 0x3E4EA | 4 × 4 bytes between the nations |
| +0x44…+0x4B | 0x38010/11 | 4 possible start positions (x, y); one is picked at random |
| +0x4C | `gEra` | era (City/Main id) — famous expeditions only |
| +0x4E | `gDay` 0x3D5AE | start day within the era (360-day years) |
| +0x50 | `gDiscontent` 0x3E4B1 | crew discontent |

Ids 1–16 are the ordinary starts (offered four at a time from `gSetupChoices` 0x375A6); ids 17–22 are
the famous expeditions, and their start days give exactly the historical years: Hawkins 1569, Drake 1572,
Heyn 1628, L'Ollonais 1666, Morgan 1670, De Pointis 1697. See `data/starting_setups.csv`.

## `Main` (512 bytes per era → `gMainTables` 0x3A4A4)

+0x000 sailing speed by ship type × 16 points of sail; +0x080 battle-AI steering table;
+0xF8 diplomacy volatility; +0xF9 Spanish trade-embargo threshold; +0x100 `gNationShipTable`
(4 nations × 5 records {type, nation, crew/4, cannon, quality, gold factor, cargo factor});
+0x18C treasure-fleet galleon record; +0x193 scratch record; +0x19A `gTileEffect`;
+0x1AA `gCoastStartPos`. +0xD1–0xEB is read only by accident (AI range row 3 when an unsigned distance wraps, at 500–511 units); +0xEC–0xF7 and +0x1CA–0x1FF are unused. Details in `open_data.md`.

## Game state

| Address | Name | Meaning |
|---|---|---|
| 0x38010 | `gParty` | `Party` (28 bytes): x, y, crew, cannon, nation, gold10, foodTons (+8), goodsTons, cargo2Tons, foodFrac (+0xC), fleetPoints, shipCount, morale (+0x10), ships[8] (+0x13), spareShip (+0x1B, the 9th slot while you choose a ship to let go); +0xB, +0xF, +0x11, +0x12 unused |
| 0x3802C | `gOtherParties` | `Party gOtherParties[3]`: land parties split off by `DivideParty` (shipCount 0 = free) |
| 0x3E4A7 | `gDifficulty` | 0–3 apprentice … swashbuckler |
| 0x3E4AA | `gSetupId` | `Char` id |
| 0x3E4AC | `gPersonalGold10` | personal share ÷ 10 ("You accumulated the sum of %u0 gold pieces") |
| 0x3E4AF | `gLand50Acres` | land ÷ 50 acres |
| 0x3E4B0 | `gLostRelative` | sister / father / mother / uncle |
| 0x3E4B1 | `gDiscontent` | grows with time, lowers morale |
| 0x3E4B2 | `gReputation[5]` | per nation + pirates |
| 0x3E4B7 | `gRank[5]` | per nation |
| 0x3E4BD | `gYearsElapsed` | `gDay / 360` |
| 0x3E4C1 | `gSpecialSkill` | 1 fencing, 2 navigation, 3 gunnery, 4 wit & charm, 5 medicine |
| 0x3E4C4 | `gEra` | era id |
| 0x3E4EA | `gNationMatrix[16]` | |
| 0x3E4FA | `gPlayerName` | |
| 0x3D5AE | `gDay` | days since the era began |
| 0x3E9C4 | `gCurrentCity` | pointer into `gCities` |

Party status (`ShowPartyStatus` 0x13CDA, CStr 139): crew `gCrew`, cannon `gCannon`, gold `gGold10`×10,
food days = food ÷ crew, morale word = CSt# 10 [`gMorale`/4 + 1] (angry … happy), goods and second cargo.

## Save game (`SaveGame.PIR`; `WriteSaveGame` 0x245C4 / `ReadSaveGame` 0x248D2)

A header (`WriteSaveHeader` 0x2454E: 4-byte tag, word length, that many bytes), then raw memory:

| # | Address | Bytes | Content |
|---|---|---|---|
| 1 | 0x3E4A6 | 260 | player state (`gDifficulty` … `gPlayerName` …) |
| 2 | 0x38010 | 28 | `gParty` |
| 3 | 0x3802C | 84 | `gOtherParties` |
| 4 | 0x3AFC6 | 24 | `gHiddenSites` |
| 5 | 0x3D5A4 | 8 | governor's mission |
| 6 | 0x3D758 | 24 | saved and loaded but never used (also not in PIRATES.PRG); not cleared by a new game |
| 7 | 0x3AFA6 | 32 | 4 villains who know where a relative is |
| 8 | 0x3A484 | 8 | prisoner list: `CaptainId gPrisoners[8]` (rank:3 → CSt#4[rank+2], name:2, nation:2, pirate:1; 0 = empty) |
| 9 | 0x3D654 | 2 + 4n | captain's log {day, type, param}; its last entry restores the date |
| 10 | 0x39BB2 | 1210 | the whole era City table as changed by play |
| 11 | 0x3D5B2 | 160 | map-sailing engine state |
| 12 | 0x3AFDE | 168 | 42 towns × 4 portrait variants |

Read with `tools/savegame.py`. Game rules (trade, crew, combat, career, time) are in `game_rules.md`;
`Data 0` (intro/quiz scripts), `Data 1` (fencing) and the rest of the open questions in `open_data.md`.
