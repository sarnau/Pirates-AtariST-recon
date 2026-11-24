# Pirates! — open data questions (Data 0, Data 1, Main, city flags, Hall of Fame, save blocks)

Addresses are PIRATES.DAT at base 0x10000 (see `game_data.md`). "Confirmed" = read directly from code and
checked against the resource bytes; "likely" = consistent with code and data but the meaning is inferred;
"guess" = plausible, not proven. `A5` below means the small-data base **0x37D1C**: the engine modules
(fencing, sea battle, map sailing) address globals through `lea 0x37d1c,%a5` plus 16-bit offsets, which is
why some tables have no absolute references (e.g. Data 1 is only reachable as A5 offset 0x235C).

---------------------------------------------------------------------------------------------------------

## 1. `Data 0` (APIRATES, 268 bytes): the intro story / quiz script

Interpreter: **`RunIntroScript` (= `RunIntroStory(cityAndKind)`)**, called from the new-game code
`TitleMenu` after the difficulty and special-skill menus with the argument from `InitNewCareerRandomState`
(city index in bits 0–5, bit 6 picks the subject: bit6 set → CStr 64 "Silver Train", clear → CStr 65
"Treasure Fleet"). Return value 1 = "start over", 0 = continue into the game.

**Container:** 17 scripts separated by `0xFF`. The interpreter skips `gSetupId` scripts if
`gSetupId < 17` (`cmpib #-1,%a5@+` loop at 0x1bde4), so

| Script | Used by |
|---|---|
| 0 | famous expeditions (setups 17–22: "On the eve of a great expedition, the leader falls ill!") |
| 1–16 | the ordinary starting setups 1–16 (checked: 7 → CStr 32 Spanish Renegade story, 9 → CStr 31 Huguenot, 16 → CStr 24 "governor of San Juan… Costa Garda") |

**Opcodes** (one signed byte each; `c = |byte|`). Confirmed by code:

| Byte | Action |
|---|---|
| `0x00` | end of script, return 0 (game starts) |
| `0x06` | menu CStr 6 ("unpromising start… start over? / continue"), return `answer == 0` (1 = start over) |
| `0x29` `')'` | quiz part 1: `AskMonth` = 12-month menu (CSt# 31 "January"… with CStr 41 "You carefully consult your notes and reply:"); `gSetupId = (month + 2) * 2` |
| `0x2A` `'*'` | quiz part 2: menu CStr 42 ("early / late in the month") → `gSetupId += half + 2`; then `LoadMapData`, `CheckQuizAnswer(fight)` checks the answer. **If wrong, `gDifficulty` is set to 4 and the interpreter skips to the next `0x00`**, so every script is `… ) * <right-answer branch> 00 <wrong-answer branch>`; then the screen is cleared (`ClearScreen`) |
| `±0x32…0x37` (50–55) | picture: `Anim` id `c` (52 is remapped to 22) drawn at (80, 72) by `DrawPicture`; the *next* byte (a text id) is pre-loaded as CStr but **not** consumed. Negative = clear/fade screen first. For Anim 22 the colour register 13 is set to the player's nation colour (XBIOS Setcolor, table 0x375E4) |
| `0x61` `'a'` | sword fight on deck: `Melee(103 = Anim "DECK", fightSetup)` with the 12-byte setup built by `CheckQuizAnswer` |
| anything else | text: CStr `c` shown with `ShowCStrWindowFormatted(-1,2,c, %h, %s=city name, %u=1560+20·era, %s=gPlayerName)`; sign is ignored. Each text waits for a key (`WaitClickToContinue`) |

Anim ids used: 50 TAV, 51 GOVERNOR, 53 QUESTION, 54 BODY, 55 HEAD, 22 MERCHMAN (via 52), 103 DECK.

Example, script 1 (English Seahawk):
`01 | 33 02 | 29 2A | CC 2B 61 CB 0A 00 | 04 61 05 06 00 FF` =
text 1, picture 51 + text 2 ("Do you know when the %h arrives at %s in %u, Mr. %s?"), month, early/late,
**right:** clear + picture 22 + text 43 (rival challenges you), fight, clear + picture 53 + text 10 ("Victorious…"), end;
**wrong:** text 4, fight, text 5 ("Defeated…"), start-over menu.

The quiz answer (`CheckQuizAnswer`): answer index = `2·month + half`; correct index =
`(slot & 0xF) − 2·(era & 1) + (slot & 0x10 ? 6 : 18)) mod 24`, where `slot` is the last header index
(searching down from `gQuizIndex`) whose city differs from the previous one in the City header
(fleet/train schedule). Note that **`gSetupId` (0x3E4AA) is reused as the answer register**.
The 12-byte fight setup it writes:

| | right answer | wrong answer |
|---|---|---|
| words +0..+6 (player men, player factor, enemy men, enemy factor) | 100, 32, 20, 16 (easy win) | 10, 16, 200, 32 (hopeless) |
| other effects | reputation +16 with all four nations (unless `gGameFlags & GF_LOADED_GAME`), which only undoes the −16 of `InitNewCareerRandomState`: a right answer leaves the reputation as it was, a wrong one 16 lower | `gDifficulty = 4` (flag), `gCannon = 0`, `gGold10 = 8`, `gWounds = 8` |
| bytes +8..+11 | 3, 5, 0, 0xFF | same |

Same 12-byte layout is used for all `Melee(103, …)` fights (see §7). Confidence: **confirmed**.

---------------------------------------------------------------------------------------------------------

## 2. `Data 1` (1024 bytes at 0x3A078 `gMapData1`): the fencing move table

Loaded by `BlockMove` at 0x1F71A (`LoadMapData`, `pea 0x3a078`). The only other reference is
`MeleeSetup` (the duel/fencing screen) at 0x219d0:
`movel #0x3a078,d0; subil #0x37d1c,d0` → A5 offset **0x235C** stored in the engine block +0x9C.
The fencing engine `MeleeStep` (init `MeleeInitPositions`: `+0x0C = [+0x9C] + 16`) then reads it A5-relative.
Not map data — the existing name `gMapData1` is misleading; suggest `gFenceMoves`.

Layout (**confirmed** from `MeleeStep`; all accesses are `gEngineA5Base+k[stateBase]` = byte k of a state):

| Off | Size | Content |
|---|---|---|
| 0x000 | 16 | joystick → command: index = inverted direction bits (8 down/4 up/2 right/1 left), value = numeric-keypad style command 1–9 (5 = no input). Bytes: `05 05 05 05 05 07 01 04 05 09 03 06 05 08 02 05` |
| 0x010 | 39 × 24 | fencer states 0–38 (state n at 0x10 + 24·n) |
| 0x3B8 | 72 | unused padding/garbage |

State record (24 bytes):

| Off | Meaning | Evidence |
|---|---|---|
| +0..+2 | sprite frame for 3 body parts (+0x80 player bank, +0xA0 opponent bank, written to the sprite list at `[+0x84]`) | `cVar8 + -0x80`, `cVar8 + 0xa0` |
| +3..+5 | x offsets of the 3 parts (signed) | `37d1f` |
| +6..+8 | y offsets of the 3 parts (signed) | `37d22` |
| +9 | pose to display (= own index for 0–34; 35–38 alias 0x1B, 0x03, 0x10, 0x20) | `+0x10 = byte[+9]` |
| +10..+18 | next state for command 1..9 (`byte[+9+cmd]`); bit 7 = "conditional": with the button in the other state the alternative at +19 is taken | `37d25` |
| +19 | alternative next state | `37d2f` |
| +20 | x step per frame, sign-magnitude (bit 7 set = +, else −) | `37d30` |
| +21 | attack descriptor: 0 = no attack; bits 0–2 reduce reach, bit 3 = double hit, bits 2–3 → parried-reaction state 0x1A + n | `37d31` |
| +22 | guard mask (an attack lands if `opponentGuard & attack == 0`) | `37d32` |
| +23 | move code written into the 16-entry move history `0x3E52A` (initialised to 5); the computer opponent replays the player's history with a random delay | `37d33`, `+0x86` |

Special states set by code (`MeleeStep` 0x2BC96): 0x1A–0x1D are entered only when an attack is **parried**: the
attacker goes to `0x1A + ((attack & 0xC) >> 2)`. A hit sets no reaction state, except that a side with no points
left that is hit goes to 38 (`+0x390`). From 38 every command leads to 0x20 → 0x21 → 0x22, and state 0x22 = 34
(FS_DOWN), checked every 32 frames, ends the duel. Confidence: layout and these transitions confirmed (code and the
`Data 1` bytes). The part and pose names (falling, disarmed, …) are still likely: they describe what the sprite frames
show, which the code doesn't settle.

---------------------------------------------------------------------------------------------------------

## 3. `Main` (512 bytes per era → `gMainTables` 0x3A4A4; Ghidra: `struct MainTables`, ApplyMainTables.java)

| Offset | Size | Content | Same in all eras? | Users | Confidence |
|---|---|---|---|---|---|
| 0x000 | 8 × 16 | **sailing speed** `[shipType 0–7][point of sail]` signed bytes, column = `((heading + 8 − wind) >> 4) & 15` (col 0 = wind from astern, col 8 = head to wind), −1 = cannot sail | yes, except row 5 (cols 4,5,11,12) which is better from era 4 (1640) on | sea battle `SeaBattleStep` (via engine block +0x80 = A5 offset 0x2788), map sailing module (`0x3D650` = 0x2788) | confirmed |
| 0x080 | 81 | **battle AI manoeuvre table**, index `27·range + 9·a + 3·b + c` (range from distance, a/b/c ∈ 0–2 from crew, guns and hull comparisons); value v = 0–2 is the enemy's stance (`aiStance`): target heading = `bearing + v·0x40`, where `bearing` = Atan2 from the enemy to the player's lead point. So 0 = close in, 2 = run away (both clamped to at most 80 off the wind), 1 = broadside (beam-on, the nearer beam and not into the wind). `enemySails = (v & 1) ^ 1`, so stance 1 takes in sail. Index 0 at range < 1024 is exit event 9 (the enemy strikes). The range formula can overflow into a fourth row (see 0x0D1) | yes | `SeaBattleStep` 0x298BE (`[(+0x80)+0x80+idx]`) | confirmed (index and values, `SeaBattleStep`) |
| 0x0D1 | 27 | **row "range 3" of the AI table, reached only by an overflow**: `range = (d + d/4) >> 12` is unsigned 16-bit with `d = dist − 8·(frame & 0x7F)`, evaluated when `frame & 0x3F == 0` (0x2a0e2–0x2a0fc), so on every second tick `d = dist − 512`. With `dist < 512` it wraps and gives range 3 → bytes 0xD1…0xEB are read (0x2a1c2). Positive distances never get there (range 3 needs `dist ≥ 9831`, but `dist > 8000` ends the battle, 0x2a0c0). The bytes are not 0–2 but garbage: `02 78 00 DA 09 24 08 2B 03 00 00 08 00 BF 83 02 00 00 00 00 00 00 08 00 01 E5 A4` (1560–1660), ASCII `"000\0…8435:…"` in 1680. Only `v & 3`, `v & 1` and `v == 1` matter. Below 500 units the same tick also sets the close-range exit code 5, so this steers the enemy only at 500 ≤ dist < 512 | 1560–1660 yes, 1680 differs | `SeaBattleStep` 0x2a1c2 (overflow only) | confirmed (read path); content is leftover data |
| 0x0EC | 12 | rest of a "range 4" row; never reached (range 4 needs `dist ≥ 13108`; the wrap gives at most 3). `00 E6 F2 3A F2 20 00 00 00 00 22 00` (1560–1660), ASCII `"590:\x8921000\0\xFD"` in 1680 | 1560–1660 yes | – | confirmed unused |
| 0x0F8 | 1 | **diplomacy volatility**: `r = rand() % Main[0xF8]`; if `r < 28` the relation between nations `r&3` and `(r>>2)&3` moves by ±1 (bit 3 of r), logged as events 0x10–0x12 → war/peace changes. 150/175/140/120/105/145 for 1560/1600/1620/1640/1660/1680 | no | `DiplomacyEvent` | confirmed |
| 0x0F9 | 1 | **Spanish trade embargo threshold**: in a Spanish town (`gCityNation == 0`), if `Main[0xF9] + 25·gRank[Spain] < prosperity` the merchant refuses ("We do not trade with pirates!", CStr 147). 105/150/135/110/115/145 | no | `VisitMerchant` (trade) | confirmed |
| 0x0FA | 6 | zero | – | – | unused |
| 0x100 | 4 × 5 × 7 | `gNationShipTable`: ships each nation sails (Spain, England, France, Holland) | no | `SeaEncounter` | confirmed |
| 0x18C | 7 | **treasure-fleet galleon** (e.g. 1560: Galleon, Spain, crew byte 72 (crew / 4: InitBattleShips sets (72 + t) × 4 men), 26 guns, class 5, gold 255, cargo 90); used when `gCurrentCityIndex == gTreasureFleetTown` (fleet's current port) | no | `SeaEncounter` | confirmed |
| 0x193 | 7 | **scratch record for a town fort** (filled at runtime: type 8, nation, soldiers/2, 12·forts guns); file content is garbage | – | town attack `AttackTown` (0x110d6) | confirmed |
| 0x19A | 16 | `gTileEffect` (by tile char & 15) | yes | 0x15ec8 etc. | known |
| 0x1AA | 32 | `gCoastStartPos` 16 × (x, y) | yes | 0x1ce0a | known |
| 0x1CA | 54 | **not referenced.** The highest absolute reference into Main is 0x3A64F (+0x1AB). The indexed readers all stop below 0x1CA: `gCoastStartPos` uses a 4-bit index (+0x1C9 at most), `gTileEffect` uses `& 15`, the ship-record pointer `0x3A5A4 + 35·nation + 7·k` reaches +0x1B2 at most even with nation 4, and the speed table reaches +0x8F at most. Content: `0C 03 02 03`, then little-endian words 760, 600, 400, 200, 0, 10, 20, 30, 39, 239, 439, 639, 799, 790, then bytes `08 0A 07 0A 07 08 0A 07 08 08 08 0A 0A 0F 0F 09`, then 6 bytes `22 26 88 81 C1 FE` (1680: `AA 37 2C A5 4C 42`). Little-endian words in a big-endian program suggest data from another platform's version (guess: nothing reads the bytes, so the code can't show where they came from) | yes except the last 6 bytes | – | confirmed unused (origin: guess) |

**7-byte ship record** (`gNationShipTable` entries, +0x18C, +0x193; pointer `gEncounterShip`,
passed to the battle engine as block +0x98):

| Byte | Meaning | Evidence | Conf. |
|---|---|---|---|
| 0 | ship type (CSt# 11 order: 0 Pinnace … 7 Galleon; 5 is shown as Fast galleon before era 4 by `ShipTypeName`; 8 = fort) — also the speed-table row | `ShipTypeName`, battle +0x78 | confirmed |
| 1 | flag: nation 0–3, 4 = pirate | `gCityNation = rec[1]`, pirate test `== 4` | confirmed |
| 2 | crew base (battle crew = (rec[2] + town alert)·4; men who may join after capture ∝ rec[2]) | `InitBattleShips` battle setup, `CaptureShip` | confirmed |
| 3 | cannon | battle +0x74 | confirmed |
| 4 | crew/captain quality, 3–9 in all eras (>5: hunters/warships, which attack if your reputation with their nation is negative; beating one gives morale +1 extra). In battle it becomes `enemyQuality`: enemy reload `0x90 − 8·q`, AI crew strength `enemyCrew·q/8`. In the boarding melee it is the enemy's per-man factor `moraleE = q − enemyDamage/16` (not a fencing skill), against the player's `7 − playerDamage/16` | `SeaEncounter` 0x1D93A, `CaptureShip` 0x1DE5A (morale), `InitBattleShips` 0x2AAB6, `SeaBattleStep`, `Boarding` (rec.moraleE) | confirmed |
| 5 | gold factor (loot gold = rand % ((prosperity+64)/16 · rec[5])) | `CaptureShip` (after a won sea fight) | confirmed |
| 6 | cargo factor: goods and second cargo each = `rec[6]·(r/65536)²`, with a fresh r = `XbiosRandom() & 0xFFFF` for each (`((r·r) >> 16)·rec[6] >> 16`); then the loot is trimmed to `20·type + 20` | `CaptureShip` 0x1DE5A | confirmed |

---------------------------------------------------------------------------------------------------------

## 4. City record: flag bits +0 and runtime fields +9…+11

### Flags (+0)

The only test of bits 0–4 is the price calculation in the trade screen `VisitMerchant`
(line ~456 of the decompile), loop over rows i = 0..3 (row 0 Gold, 1 Food, 2 Goods, 3 second cargo =
CStr 75 Hides (era < 2) / 76 Tobacco (era 2–3) / 77 Sugar (era ≥ 4), `gCargo2Name`):

```
if (flags & (1 << (3-i)))            price[i] = price[i]/2 + 1;
if (i >= 2 && flags & (1 << (6-i)))  price[i] *= 2;
```

The `i >= 2` test (0x10a46) excludes row 0, whose doubling bit would be 0x40 (the "overland" flag), and also row 1,
whose doubling bit would be **0x20**. So 0x20 is a "food expensive" flag that is still in the data but has no effect.

| Bit | Effect | Examples (1560 / 1680) | Conf. |
|---|---|---|---|
| 0x01 | second cargo (hides/tobacco/sugar) cheap | Gibraltar, Isabella, Yaguana | confirmed |
| 0x02 | goods cheap | Barbados, Curaçao, St. Eustatius (1680) | confirmed |
| 0x04 | food cheap | Santa Marta, Pto. Príncipe | confirmed |
| 0x08 | second cargo expensive (would also halve "gold", but that price is forced to 1) | Havana, San Juan, Santo Domingo, Santiago | confirmed |
| 0x10 | goods expensive | Campeche, Panama, Vera Cruz, Maracaibo | confirmed |
| 0x20 | **"food expensive", switched off by the code.** This is the bit the doubling test would use for row 1: `1 << (6−1)`. The halving test uses 0x04 for that row. The loop at 0x10a46 skips the doubling for rows 0 and 1 (`cmpiw #1,%d7; bles 0x10a72`), so the bit has no effect. There is no other reader anywhere (see "Closing the open questions"). It is set on small, poor outposts, and never together with 0x04 (food cheap). 1560: Nassau, Eleuthera, Grand Bahama, Florida Keys, St. Augustine, Trinidad; 1600: Eleuthera, Grand Bahama, Grenada, St. Lucia, St. Augustine, Trinidad; 1620: Florida Keys, Grand Bahama, St. Augustine; 1640: Bermuda, Florida Keys; 1660: Bermuda, Eleuthera, Santa Catalina, St. Augustine; 1680: St. Augustine only. These towns belong to all four nations, so the bit is not "English" or "pirate haven" | St. Augustine (all eras) | likely (meaning: the bit is never applied, so "food expensive" is what it would do, which the code can't confirm); no reader: confirmed |
| 0x40 | approached overland (known) | | |
| 0x80 | known/visited (known) | | |

### Runtime fields

| Off | Meaning | Evidence | Conf. |
|---|---|---|---|
| +9 | signed **town attitude toward the player**: added to the nation reputation when the fort decides to let you in (`ArriveAtTown` case 0, CStr 152 "the fort opens fire"); added to the governor's land grant; +2 on marrying the daughter, −1 on failed missions/refusals, −3 after sacking, 2 for a new governor, 0 when the governor changes; `|+9| & 0xFE` is added to crew and guns of ships met near the town (battle setup `InitBattleShips` 0x2AAB6). Higher = friendlier in every reader: the fort lets you in when `(attitude + reputation − crew/c)·rand > −0.5` (`ArriveAtTown`), sneaking in succeeds when `−rnd(50) < gFame·attitude`, and `SeaEncounter` 0x1D93A picks stronger ships from `gTownAlert/6 + crew/50 − attitude` | many | confirmed (sign and uses) |
| +10 | **villain present**: 1 while one of the "evil Spaniards" (0x3AFA6) is in this town, 0 when he leaves (`MoveVillains` 0x12332); adds 128 defenders in a land fight (`SetupCoastalBattle`: `param[3] = +10·0x80 + soldiers·10`) | | confirmed |
| +11 | **governor's daughter**: bits 2–3 = which daughter picture (Anim DAUGHT1–4 = local+2), bit 6 = married to the player (`gMarried` = index+1), bit 7 = she agreed to act as informant (CStr 271), bits 5–7 nonzero = no more courting; low bits random. Re-randomised (`rand & 15`) when the governor changes unless married | `GovernorsDaughter` (daughter), `NewGovernor` (governor change), town capture | confirmed |

---------------------------------------------------------------------------------------------------------

## 5. `HALL_O_F.AME`

Code: `HallOfFame(title, score)` → `ReadHallOfFame` (open, `creat` if missing) → `WriteHallOfFame`
(read 160 bytes, insert, draw "Pirates! Hall of Fame", write back only when an entry was inserted).
Called from the retirement code `Retire` with the result of `PiratePointsAndJob`, and
from the main menu (case 3 of `TitleMenu`) with `-99, -99` = view only.

| Off | Field |
|---|---|
| +0 | name[12] (`strcpy` of `gPlayerName`; empty name = free slot) |
| +12 | **word `a` = final position/title index 0–23 into CSt# 262**: 0 King's advisor, 1 Governor, 2 Lt. governor, 3 Fleet admiral, 4 Rich banker, 5 Plantation owner, … 18 Sailor, 19 Farm hand, 20 Rogue, 21 Scoundrel, 22 Pauper, 23 Beggar |
| +14 | word score (shown with 3 digits) |

Table is kept sorted by descending score. `PiratePointsAndJob` computes
`points = 1000·gLostRelative (relatives rescued) + 1000·gMarried (the bride's class + 1, so 1000–4000) + 200·gFame + 500·Σranks +
50·gLand50Acres + gPersonalGold10 − 1000·gWounds`, scaled by `(25 − years)` and constants; then
title = `19 − score/5` (score > 0, min 0) or `20 − score/10` (max 23). So the sample file reads
"Sidbeard, Fleet admiral, 83". Confidence: **confirmed**.

---------------------------------------------------------------------------------------------------------

## 6. The unidentified save-file blocks

### 0x3D5A4 (8): governor's mission

Written by `Missions` (governor audience), `MissionReached` (mission completed),
cleared on new game / capture.

| Off | Meaning |
|---|---|
| +0 | mission type: 1 deliver a letter to his cousin (CStr 327), 2 deliver secret documents (328), 3 capture the pirate %n near %s (329), 4 free his son by capturing %s (330); 0 none; **negative = done, collect the reward** (set to −type by `MissionReached`; −3 shows CStr 258) |
| +1 | issuing town (reward/failure handled when you are back there; failure: CStr 325, rep −1, town +9 −1) |
| +2 | target town |
| +3 | nation of the issuing governor |
| +4 | pirate id for type 3: `0x80 | nation<<5 | rand(4)<<3`; becomes the encountered captain (`gEncounterCaptain`) |
| +5..+7 | unused |

Confidence: confirmed.

### 0x3D758 (24): unused

The only references in PIRATES.DAT are the `write` and `read` in the save functions (0x24684, 0x24992).
A raw scan of text and data for any 32-bit value 0x3D758…0x3D76F finds only these two. No A5-relative
access reaches A5 offset 0x5A3C…0x5A53. The neighbours are not arrays that could run into the block:
- the captain's log 0x3D656 + 4·n stops at 0x3D755, because `AddLogEntry` drops 32 entries once the count is ≥ 64 (0x18c4c);
- 0x3D756 and 0x3D770 are single words, a window origin used at 0x238c2–0x2418a.

`ClearGameState` does not clear the block, and nothing else writes it. PIRATES.PRG cannot touch it either (§ "Closing the open questions").

In a game started after boot the block is therefore 24 zero bytes (the BSS is cleared at load). After a
save is loaded, its 24 bytes stay in memory unchanged, survive "new game", and are written into every
later save. Confidence: **confirmed unused** (dead storage, value passed through).

### 0x3AFA6 (32 = 4 × 8): the "evil Spaniards" who know where your family is (Ghidra: `struct Villain`, `Villain gVillains[4]`, `ghidra_scripts/ApplyVillainStruct.java`)

Created by `LostRelativeNews` (governor tells you, CStr 262/263), moved each period by
`MoveVillains` 0x12332, confronted in town by `CheckEvilSpaniardInTown` ( CStr 256 "You spot the evil Spaniard %n…",
duel `Duel`, win → Anim 28 SPANIARD + CStr 257 map piece), reported by informants
(`InquireAboutVillains`). All four are wiped when a relative is rescued (`SearchForTreasure`).

| Off | Meaning | Conf. |
|---|---|---|
| +0 | active: nation+1 (always 1 = Spain); 0 = free slot | confirmed |
| +1 | villain id (`group·8 + rand(8)`, group 0–3 unique), used to build the name %n (`FormatCaptainName`) | confirmed |
| +2 | constant 6, written only on creation (0x12d84 `moveq #6; moveb %d0,%a5@(2)`). The wipe at 0x14352 leaves it alone. Its single read is incidental: `InquireAboutVillains` scans the trail backwards with `d7 = 3 … −1`, so `%a5@(4,d7)` covers +7…+3, and on a match it reads the newer slot `%a5@(3,d7)` (0x190a6). For d7 = −1 that is +2, read when the villain is in the town you ask about. In that case `d6 = −1` selects CStr 0x8F ("is now in %s") with the asked town, and the value read from +2 is discarded. The other loops never index below +3: the trail shift (0x12524, d6 = 3…0) and the presence test (0x18f04, `0x3AFAA + d6`, d6 = −1…3). So the byte has no effect | confirmed dead (meaning unknown) |
| +3 | current town (bits 0–5) | confirmed |
| +4..+7 | trail: the 4 previous towns (newest first; `gTownCount+1` = empty); bit 7 = already revealed to the player | confirmed |

### 0x3D654 (2 + 4·n): the captain's log / event history

`AddLogEntry(type, param)` appends `{word absoluteDay = gDay + 360·gYearsInEra, byte type, byte param}`;
max 64 entries (when full, the oldest 32 are dropped with `BlockMove`). On load the date of the last entry
restores `gYearsInEra`/`gDay`, and a trailing type 0x1B ("saved game" marker) is removed.
Read back by `TavernTellExploits` ("remember …" text, CSt# 142) and the career summary (last 19 entries).

| Type | Param | CSt# 142 text / meaning |
|---|---|---|
| 1 | town | "your recent visit to %s" |
| 2 | rank + 64·nation | "your pride at being made …" (promotion) |
| 3 | town | plundered %s |
| 4/5/6 | ship type + 16·flag | capture / sinking / engagement of a ship. `SeaBattle` 0x1E424 writes only 4 (captured) and 6 (all other outcomes, an enemy sunk included; 0x1E72E / 0x1E9CA). No call writes 5, so "Sank …" never appears |
| 7, 8 | – | Inca treasure, buried treasure |
| 9 | town + 64·villain | villain sighting (informant) |
| 10 | nation | "%s offers pirate amnesty!" (CSt# 128): logged by `DiplomacyEvent` 0x12074 after nation r&3 becomes allied with another, which also raises your reputation with it to at least −3 |
| 0x0B–0x0F | town | random town events (`TownEvent`, `rnd(5) + 0x0B`): Indians attack, new gold mine, malaria, new governor, pirates plunder (CSt# 128) |
| 0x10–0x12 | nations pair (`r & 15`: A = param >> 2, B = param & 3) | the pair's new relation −1 / 0 / +1 + 0x11: at war / make peace / allies (`DiplomacyEvent`) |
| 0x13 | nation + 4·town | "%s captures %s": a nation takes a town by force (`TownConquest` 0x11F1C, which also calls `NewGovernor`) |
| 0x16 | nation + 4·town | captured %s for the %s crown |
| 0x17 | town | failed attack on %s |
| 0x18, 0x19 | – | captured the treasure fleet / silver train |
| 0x1A | relative | rescued your %s |
| 0x1B | – | save marker |
| 0x1C–0x1F | target | mission given, `type + 0x1B` (`Missions` 0x1366E): letter, papers, pirate, rescue. The pirate mission (0x1E) carries the nation in type bits 6–7 and the pirate's name in param bits 6–7 |
| 0x20–0x23 | target | mission reached, `type + 0x1F` (`MissionReached` 0x19A22): delivered letter, delivered papers, captured the pirate (0x22, encoded like 0x1E), rescued the prisoner |
| 0x24 | 0 | mission failed |

Types 0x14/0x15 ("Treasure fleet in %s", "Silver train in %s") have strings but no writer. The `ShowShipsLog` 0x187C0
news modes show only types 10–0x13, plus 3 shown as 0x0F and 0x16 as 0x13.
Confidence: confirmed. Every `AddLogEntry` 0x18C46 call was traced to its writer, and the texts were checked against
CSt# 128 (`ShowShipsLog`) and CSt# 142 (`TavernTellExploits` 0x21B40, types 1–8 and 0x16–0x1A only).

### 0x3D5B2 (160): `gVoyageState`, persistent state block of the map-sailing engine (Ghidra struct `VoyageState`)

A 0xA0-byte engine parameter block like the fencing/battle ones, initialised by `InitBattleStruct(0x3D5B2,…)`
and run by `MapVoyageEngine` from `SailVoyage` (the voyage loop); saved so a voyage resumes exactly.
Known fields (offsets from 0x3D5B2): +0x02/+0x04 `fineX`/`fineY`, the position (x·256 + 0x80, y·128 + 0x40; both 0 → re-initialise),
+0x08 `townAlert` ↔ `gTownAlert` 0x3A4A0 (alert level of the nearest town), +0x0A `onLand` → `gPartyLocation`,
+0x10 wind direction (passed to battles), +0x16 food days (CStr 161 "only %u days of food", capped 20),
+0x18 season wind strength `(|month−5|+1)/2`, +0x28 frame counter (/64 = days), +0x2C `gTownCount`,
+0x2E current town as A5 offset, +0x34 `nearestTownDist` → `gNearestTownDist` 0x3A496, +0x4E other-party index+1, +0x52 A5 offset of
the screen tile map 0x3E5AA, +0x80…+0x96 the standard engine pointers, +0x9E A5 offset of `Main`
(speed table). Confidence: confirmed. Each field was checked against its readers and writers in `SailVoyage` 0x1C91C and
`MapVoyageEngine` 0x2ADBC (Ghidra struct `VoyageState`, ApplyVoyageState.java / ApplyVoyageStateFields.java).

### 0x3AFDE (168 = 42 × 4): per-town portrait variants

`gPortraitVariants` (0x3AFDE, 42 × 4 bytes); governor.c points `gTownPortraitVariants` (0x37D38) at entry `gCurrentCityIndex`. Bytes +0,+1 = picture variant of the governor's daughter,
+2,+3 = variant of the governor portrait (Anim 51), passed to `DrawPictureEx → LoadAnimPicture` and stored
back by `GetLastPictureVariants` so the same faces reappear; all four cleared when the governor changes (line ~1434).
Confidence: confirmed.

---------------------------------------------------------------------------------------------------------

## 7. Other things named along the way

| Address | Name / meaning | Conf. |
|---|---|---|
| 0x37D1C | A5 base for engine modules; engine blocks are 0xA0 bytes built by `InitBattleStruct`: +0x80 Main, +0x84 sprite list 0x3E48E, +0x86 move history 0x3E52A, +0x8A result byte 0x3E9BC, +0x90 gCities, +0x92 skill 0–4 (= difficulty + level − (special skill matches)), +0x94 gParty−1, +0x96 gHiddenSites, +0x98 ship record (sea battle: enemyShipOfs = gEncounterShip − A5), +0x9C engine-specific (sea battle: panelOfs 0xF8D2 = −0x72E → gSeaPanelLayout; melee: moveTableOfs 0x235C → gFencingMoves = Data 1), +0x9E voyage mainOfs2 (→ gMainTables). See mwc_library.md "Engine offset comments" | confirmed |
| `MeleeSetup` | fencing screen (params: 12-byte fight setup, enemy name) | confirmed |
| `MeleeStep` | fencing engine loop | confirmed |
| `SeaBattleStep` | sea-battle engine loop | confirmed |
| `MapVoyageEngine` | map-sailing engine 0x2ADBC: run on `gVoyageState` by `SailVoyage` 0x1C91C, its only caller | confirmed |
| `SeaEncounter` | "ship sighted" encounter (picks a 7-byte record) | confirmed |
| `AddLogEntry` | `LogEvent(type, param)` | confirmed |
| `PiratePointsAndJob` | retirement title/score | confirmed |
| `HallOfFame` | Hall of Fame | confirmed |
| 12-byte fight setup `MeleeRecord` (`Melee(103, p)`) | words: player men, player factor (`moraleP`), enemy men, enemy factor (`moraleE`); bytes +8 opponent (CSt#24 role, or a CaptainId when +9 is 0xFF), +9 nation (0xFF = named captain), +10 enemy skill, +11 mode (0 crew battle, 1 one-to-one duel, 0xFF intro fight). Corrected: 0xFF is the intro fight, not the duel. Writers: `AttackTown`/`Boarding` mode 0, `Duel` mode 1, `CheckQuizAnswer` 0x1F894 bytes {3, 5, 0, 0xFF} | confirmed |
| 0x3E52A | 16-byte fencing move history (AI) | confirmed |
| 0x3EFCA | pointer to the current encounter ship record | confirmed |
| 0x3A478 | `gEncounterCaptain`, a word holding a CaptainId: 0 none; `nation·32 + rnd(32)` for a hunter/warship captain (`SeaEncounter` 0x1D93A); with bit 7 set a pirate, e.g. the mission pirate `0x80 \| nation << 5 \| rnd(4) << 3` | confirmed |
| 0x3E4A8 / 0x3E4A9 | town where the silver train / treasure fleet is now (0xFF none) | confirmed |
| 0x3E4C5 | `gTreasureFleetRoutePos`: the stop index on the treasure-fleet route, +1 or +2 every month (`AdvanceTreasureRoute` 0x12574 from `MonthlyUpdate` 0x1262A), restarted in month 9 − (era & 1), > 14 = end of the route, 0x10 after capture. Corrected: it is not a half-month slot (0x3E4C6 is the silver-train counterpart) | confirmed |
| 0x3A498 | years since the era's start year (date = 1560 + 20·era + this) | confirmed |
| 0x3A072 | month index (`gDay / 30`) | confirmed |
| 0x3A49C | nation of the current town / encountered ship | confirmed |
| 0x3A47E | handle of the second-cargo name (Hides/Tobacco/Sugar) | confirmed |
| 0x3E4B0 `gLostRelative` | index of the *next* relative to find = number already rescued (×1000 in the score) | confirmed |
| 0x3E4BE | married: daughter picture index + 1 | confirmed |
| 0x3E4C0 | `gWounds`: +1 in `CapturedByEnemy` 0x216E0 and when your flagship sinks (`SeaBattle` 0x1E7C4), 8 after a failed quiz (`CheckQuizAnswer` 0x1F894), 0 in `InitSchedules`; −1000 score points each (`PiratePointsAndJob`), −1/6 happiness, and added to the years in `HealthLevel` 0x184AA and in `Retire`'s test for continuing a career | confirmed |

Still unknown: nothing that the program uses. Four items are closed but have no gameplay meaning:
- city flag 0x20 is "food expensive", which the trade loop switches off;
- Main +0x0D1…+0x0EB is garbage, read only through an overflow of the AI range;
- Main +0x0EC…+0x0F7, Main +0x1CA…+0x1FF and save block 0x3D758 are dead;
- villain byte +2 is read once, and the value is discarded.

All four have their place in the program pinned down, but the original meaning of the unused bytes is not known.

---------------------------------------------------------------------------------------------------------

## 8. Closing the open questions

**Method.** Each search was run over everything that can execute.

1. *Raw scans* of the relocated PIRATES.DAT text and data (0x10000–0x37CE4) for every even-aligned 32-bit
   value inside each target range. This finds absolute addresses, `#imm` operands and pointer tables,
   whatever the listing prints them as.
2. *A5 scans* of the three small-data engines, the only functions that load `lea 0x37d1c,%a5`:
   `SeaBattleStep` 0x298be, `MapVoyageEngine` 0x2adbc and `MeleeStep` 0x2bc96.
   - Every indexed `%a5@(d,%dn:w)` access (about 100) was traced back to its engine-block field.
   - Main is reached only through block +0x80 (0x29a44, 0x2a1b4, 0x2a2d6), voyage +0x9E (0x2aebc) and the 7-byte ship-record pointer +0x98 (record bytes 0–4; the pointer is Main+0x100…+0x1B2 at most, or the fleet/fort records).
   - Cities are reached only through +0x2E/+0x90, and only bytes +1/+2 are read there.
3. *A pointer-taint pass* over the listing (registers, frame slots and stack arguments propagated into
   callees).
   - Sources are `gCurrentCity` 0x3E9C4, `#0x39BD4+k` and `lea 0x39BD4`.
   - It finds 15 accesses to city byte +0. They are the 0x80/0x40 tests and sets and the two `moveb %a0@,%d3` of the trade loop (0x10a16, 0x10a54).
   - A grep of the decompile for bit-5 masks (`& 0x20`, `>> 5`, `<< 2` sign tests, mixed masks) on any city pointer found nothing more.
   - The same pass on the villain table gives the +2 result above.
4. *Encrypted code.* The 25 encrypted words of `OpenResFile` were decrypted with key 0x3E0F and disassembled
   (0x28836, 0x28876–7F, 0x288BC, 0x288D6–F7). They are the resource-header Fread and the file-record setup,
   with no game-data access. No other code is generated or patched with data addresses (`self_modifying_code.md`).
5. *PIRATES.PRG* (2 KB, AUTO-folder loader), disassembled in full. It does the following:
   - sets the protection vectors (0x10, 0x24, 0x80, 0x8C–0xB0, 0xBC = table values | 1);
   - reads palette and title picture from XPIRATES.REZ, copies the picture to the screen and sets the palette;
   - starts `Pexec(0, "PIRATES.DAT")`, then restores the vectors and the palette.

   Because GEMDOS relocates PIRATES.DAT and Pexec mode 0 returns only an exit code, the loader has no way to
   address the game's BSS. It contains no reference to any of these structures.

**Outcome.**

| Item | Result | Evidence | Conf. |
|---|---|---|---|
| City flag 0x20 | "food expensive", disabled: the doubling bit for row 1, but the loop starts the doubling at row 2. No other reader in DAT, the engines, the encrypted code or PRG | 0x10a46 `cmpiw #1,%d7; bles`; mask `1 << (6−i)` at 0x10a56–0x10a60 | no reader: confirmed; meaning: likely (the effect is never applied, so the intended meaning can't be read from the code) |
| Main +0x0D1…+0x0EB | read by `SeaBattleStep` as AI row 3 when `dist < 512` on a `frame & 0x7F == 64` tick: `(dist − 512)` wraps and `(d + d/4) >> 12 = 3`. The bytes are garbage | 0x2a0e2–0x2a1c2 | confirmed |
| Main +0x0EC…+0x0F7 | unreachable (range ≥ 4 would need dist ≥ 13108; the battle ends above 8000) | 0x2a0c0 `#8000` | confirmed unused |
| Main +0x1CA…+0x1FF | no reader; all indexed Main readers are bounded below +0x1CA | §3 | confirmed unused |
| Save block 0x3D758 | only the save `write`/`read`; zero in a game that never loaded a save, otherwise the loaded bytes passed through | 0x24684, 0x24992 | confirmed unused |
| Villain +2 | written once (6); one incidental read whose value is discarded | 0x12d84, 0x190a6 | confirmed dead |
