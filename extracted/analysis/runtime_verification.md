# Pirates! (Atari ST) — run-time verification of the game rules

The formulas in `game_rules.md`, `original_game_bugs.md`, `sea_battle.md` and `land_and_melee.md` were worked out
by static analysis. This file checks them against the real game running in an emulator.

Verdicts: **verified** (the emulator produced exactly the documented values), **contradicted** (it did not),
**not tested** (with the reason). "New" marks a run-time finding that the docs do not mention yet.

## Method

* **Emulator:** the patched Hatari from `/Users/sarnau/Downloads/Hatari`, driven through the `hatari_mcp` Python
  package (TOS 1.04 US, ST low, 1 MB, turbo on). The original copy-protected STX images were used: Disk A, and
  Disk B when the game asked for it. The protection passes in this Hatari build.
* **Driving:** a small socket REPL kept one emulator alive across many scripts. Input was mouse clicks and keys.
  Values were read with the debugger `m` / `savebin` commands and written with `w`.
* **Breakpoints:** a Hatari breakpoint cannot stop the machine here. Every breakpoint was therefore set as
  `b pc = <addr> :trace :file <cmds>`; on each hit, the command file ran `r` (and `m …` / `w …` where needed)
  at that exact instruction. A register write from such a file (`r d0=…`) does **not** take effect. Where a
  random value had to be forced, the `andi.l #$ffff,d0` after the `XbiosRandom` call was patched in emulator
  RAM to `moveq #v,d0; nop; nop`. This patch was used only for the info-seller price and the daughter
  informant roll, and it is gone after each state restore.
* **States:** `townmenu` (Port Royale, town menu), `town0` (Port Royale, before the governor), `sailho`, `battle0`,
  `boarding` and `meleelosing`. Each test restored a state, poked its set-up values and ran the action. The
  saved `.sav` files are in `hatari_states/` (git-ignored: they contain the TOS ROM).
* **Career used:** "No special period" (1660, `gEra` = 5), English, Mr. Incognito, Journeyman (`gDifficulty` = 1),
  fencing skill. Start: Port Royale, 40 men, 8 cannon, 2,000 gold, one sloop, `gDay` = 171.

### Address mapping

TOS loads PIRATES.PRG, which runs `Pexec(0, "PIRATES.DAT")`. The PIRATES.DAT basepage is at **0xB4FE**. Its
fields read back as tbase **0xB5FE** (tlen 0x21BD0), dbase **0x2D1CE** (dlen 0x6114) and bbase **0x332E2**
(blen 0x72EA), the same lengths as the file header.

```
run-time address = Ghidra address − 0x10000 + 0xB5FE  =  Ghidra − 0x4A02
```

The same offset holds for text, data and BSS (e.g. `VisitMerchant` 0x10602 → 0xBC00, `TradeScreen` 0x2214E →
0x1D74C, `gParty` 0x38010 → 0x3360E, `gCities` 0x39BD4 → 0x351D2). The load address was the same on every
boot and restore.

How the mapping was checked:
* The 64 bytes at text +0x602 (VisitMerchant), +0x247A and +0x10000 match PIRATES.DAT exactly. The two
  other copies of the MWC start-up code in RAM (0x5CAC, 0xAA56) do not.
* `gCurrentCity` → city record 22, "Port Royale": nation 1, 1 fort, 8 (80 soldiers), 15 (1,500 citizens),
  4 (4,000 gold), prosperity 110 ("surviving"). This matches the town window on screen
  ([rt_m0](images_runtime/rt_m0.png)).
* `gParty`: crew 40, cannon 8, gold10 200, food 14 t, one ship (type 1 sloop). This matches the trade screen and
  the battle panel. `gDifficulty` = 1, `gReputation` = {0, 2, 0, 0, −1}.

### Intro quiz (set-up, also a check of `CheckQuizAnswer`)

At the quiz, `gQuizIndex` = 25 (silver train, "Panama in 1660"). `route[25]` = 19 ≠ `route[24]` = 5, so the slot
stays 25. Then `correct = (25 & 15) − 2·(gEra & 1) + 6 = 13`, and the right answer is `gSetupId = 19`, which is July
(month 6) + "late" (`(6+2)·2 + 1 + 2`). A click on the wrong month had to be corrected: `gSetupId` was poked to 17
before the early/late menu, and "early" then gave 19. The game accepted it: `gDifficulty` stayed 1 (a wrong
answer sets 4), and the intro fight was the easy one, which the crew won without input
([rt_j3](images_runtime/rt_j3.png)). **Verified** (mwc_library.md CheckQuizAnswer).

---------------------------------------------------------------------------------------------------

## 1. Merchant prices and stock — game_rules.md 1.1 (`VisitMerchant` 0x10602)

Breakpoint at `TradeScreen` entry (0x1D74C). The `amounts[5]` / `prices[8]` pointers came from the stack (0x3B130
/ 0x3B13A). Each run restored `townmenu`, poked the city byte(s), `gMonth`, `gCityNation` or `gRank[0]`, and
clicked "Trade with a merchant". Expected values come from the doc formula. Stock is a range because of `rnd`: the
base `b` up to `2b − 1`, and the purse ×15 capped at 2,500.

| Run | Set-up (flags, citizens100, prosperity, gMonth) | Expected c; stock range; prices | Emulator amounts / prices | Verdict |
|---|---|---|---|---|
| A | 0x80, 15, 110, 0 (as found) | c = 220; 36–71, purse 540–1065; 7 6 6 | 1005/58/47/71 (2nd run 1020/48/52/70); 7 6 6, cannon 5, cannon stock 0 | verified |
| B | 0x94 (food cheap, goods dear), 40, 200, 6 | c = 200; 66–131, purse 990–1965; 4 12 6 | 1185/70/113/101; 4 12 6 | verified |
| C | 0xBF (all trade bits + 0x20), 100, 255, 11 | c = 467.5; 342–683, purse capped 2500; food 12/2+1 = 7, goods (11/2+1)·2 = 12, cargo2 12 | 2500/652/605/431; 7 12 12 | verified (cap, both bits, 0x20 no effect) |
| D | 0x89 (cargo2 cheap + dear), 3, 60, 3 | c = 90; 7–13, purse 105–195; 4 3 4 | 135/8/8/9; 4 3 4 | verified |
| E | Spain (`gCityNation` 0), prosperity 115 = limit | trade | trade screen, 795/44/73/51, 7 6 6 | verified |
| F | Spain, prosperity 116 | "We do not trade with pirates!" | refused ([rt_merch_F](images_runtime/rt_merch_F.png)) | verified |
| G | Spain, `gRank[0]` = 1, prosperity 140 = 115 + 25 | trade | trade, 8 7 7 | verified |
| H | Spain, rank 1, prosperity 141 | refused | refused | verified |

* `gMainTables.spanishEmbargo` (Main+0xF9) read **115** for gEra 5 (1660). This is the 5th of the documented
  values "105, 150, 135, 110, 115, 145". So the list is for Main ids 0, 2, 3, 4, 5, 6 = 1560, 1600, 1620, 1640, 1660,
  1680; `LoadMainTables` skips id 1.
* "Space in hold: 22 tons" = 4·10 − 14 food − 8/2 cannon, which matches the 1.2 `hold_free` formula
  ([rt_merch_A](images_runtime/rt_merch_A.png), [rt_merch_C](images_runtime/rt_merch_C.png)).
* **New: `gMonth` is stale at the start of a career.** At `gDay` = 171 (June) `gMonth` read **0**. `gMonth` is
  written only inside `AdvanceDays` when a month boundary is crossed, so until the first boundary it stays 0
  (January). Run A shows its effect: prices 7/6/6 and stock base 36 are the January values (×2). With
  `gMonth = 171/30 = 5` they would have been c = 128.3 → 5/4/4 and base 21. `SailVoyage`'s wind strength
  `(|gMonth − 5| + 1)/2` is affected the same way. game_rules.md lists `gMonth` as "`gDay / 30`"; that is true only
  after the first month change.

## 2. Tavern — game_rules.md 2.1 (`TavernRecruit` 0x21DAC, `VisitTavern` 0x22030, `TavernInfoSeller` 0x21EFE)

Breakpoints after the `rnd(citizens)` (0x21DDA, D0), after the `/9` (0x21E14, D0 = raw n) and before the `n < 3`
test (0x21E68, D7 = final n).

| Run | Set-up (fame, diff, citizens100, crew, fleetPts, ships) | rnd | Expected raw / final | Emulator raw / final | Verdict |
|---|---|---|---|---|---|
| T1 | 0, 1, 15, 40, 4, 1 | 7 | 22·6/9 = 14 → min 18 (crew 40 < 72) | 14 / 18 | verified |
| T2 | 10, 1, 30, 80, 20, 3 | 22 | 52·16/9 = 92; cap (26·16) − 80 = 336 | 92 / 92 (screen "92 men", [rt_tav_T2](images_runtime/rt_tav_T2.png)) | verified |
| T3 | 10, 1, 30, 80, 4, 1 | 22 | 92 → cap 96 − 80 = 16 | 92 / 16 | verified |
| T4 | 0, 1, 15, 95, 4, 1 | 7 | 14 (crew 95 ≥ 72: no minimum) → cap 96 − 95 = 1 → no offer | 14 / 1, no offer | verified |
| T5 | −3, 3, 40, 10, 20, 3 | 2 | 42·1/9 = 4 → min 6 | 4 / 6 | verified |

`gFame` is read as a **signed byte** (`move.b 0x3E4AE; ext.w`). The min/cap compares are unsigned (`bls`).

**Information seller.** The price came from the `TavernInfoSeller(town, price)` stack arguments. The RNG is
deterministic after a restore, so the natural roll was always 12, for town 5, "Cartagena", shown as
"120 gold pieces" ([rt_info_1](images_runtime/rt_info_1.png)). Forcing `R` gave 3 → 8, 9 → 14 and 25 → 10. With
`R % 10 = 0` (price 5) **no seller appeared**: `VisitTavern`'s loop stops on price 5, and `TavernInfoSeller`
returns 0 for price 5 ([rt_info_R0](images_runtime/rt_info_R0.png) shows the tavern news instead).
**Verified**, with a precision: price `rnd(10) + 5` gold10, but 5 means "no seller", so a seller asks 6–14
(60–140 gold) and appears 9 times in 10.

## 3. Governor: letter of marque, daughter, promotion — game_rules.md 4.2–4.4

Breakpoints at `SellLetterOfMarque` (0x135C0; the price is the stack argument) and `GovernorsDaughter` (0x13192).
State `town0`, with `gReputation[England]` poked.

| rep | Doc cost (gold10) | Emulator | Verdict |
|---|---|---|---|
| 1 | 60 (600 gold) | SellLetterOfMarque(60), "English Letter of Marque for 600 pieces of gold" ([rt_gov_rep1](images_runtime/rt_gov_rep1.png)) | verified |
| 0 | 80 | 80 | verified |
| −1 | 100 | 100, amnesty text | verified |
| −2 | 240 | 240 | verified |
| −3 | 620 | 620, "forgive your piratical offenses for 6200 pieces of gold" ([rt_gov_rep-3](images_runtime/rt_gov_rep-3.png)) | verified |
| −4 | nothing | neither function called | verified |
| 2 | cost −80 < 10 → daughter | GovernorsDaughter called | verified |

Buying (favour poked to 3, gold10 200): rep 1 → 2 (capped from 3), favour → 0, gold10 200 → 140. Rep 0 → 2,
gold10 → 120 ([rt_gov_buy1](images_runtime/rt_gov_buy1.png)). **Verified.**

**Promotion** (`Promote`):

| Run | rep, rank, favour, land | Expected | Emulator | Verdict |
|---|---|---|---|---|
| P1 | 5, 0, 3, 0 | Ensign, rep 3, acres 3+2 = 5 (250 acres) | rank 1, rep 3, land 5, "grant you 250 acres" ([rt_prom_P1_b](images_runtime/rt_prom_P1_b.png)) | verified |
| P2 | 3, 0, −5, 0 | rank 1, excess 0, acres −5 → none | rank 1, rep 3, land 0 | verified |
| P3 | 90, 8, 0, 0 | Duke (threshold 83), rep 83, acres 7 | rank 9, rep 83, land 7 | verified |
| P4 | 120, 9, 0, 0 | next = 10 > 9: nothing | unchanged | verified |
| P5 | 5, 0, 10, 250 | acres 12, byte add wraps: 262 → 6 | land 6 | verified (wrap) |

**Governor's daughter.** City byte +11 = 0x09 (class 2) or 0x01 (class 0). `gRank[England]` and
`gPersonalGold10` poked, "propose" or "converse" clicked. The affection `a/2` was read from the frame at the
`rnd(a)` compare (0x13560).

| Run | score = diff + pers/499 + 2·rank; class | a → affection | Expected | Emulator | Verdict |
|---|---|---|---|---|---|
| default | 1 + 0 + 0 = 1; class 2 | 0 | no scene | called, nothing shown | verified |
| D1 propose | 1+2+6 = 9; class 2 | 3 → 1 | CStr 267 "What cheek" | "What cheek!" ([rt_dau_D1_b](images_runtime/rt_dau_D1_b.png)) | verified |
| D2 propose, wit & charm | 9; class 2 | 3 → 1 → ×2 = 2 | CStr 268 | "Oh! That's so very nice … but my suitor …" ([rt_dau_D2_b](images_runtime/rt_dau_D2_b.png)) | verified |
| D3 propose | 9; class 0 | 9 → 4 | CStr 269, duel offer | "You have captured my heart … Fight the duel / Retract" ([rt_dau_D3_b](images_runtime/rt_dau_D3_b.png)) | verified |
| D4 propose | 1+2+0 = 3; class 0 | 3 → 1 | CStr 267 | "What cheek!" | verified |
| D6 converse | 21; class 0 | 21 → 10, rnd = 0 | no informant | none | verified |
| D7 converse | 9; class 0 | 4, rnd = 2 | no informant (needs > 2) | none | verified |
| DW converse, wit & charm | 9; class 0 | 4 → 8, rnd = 6 | informant | byte 0x01 → 0x81, `gInformants` 1 | verified |
| D8 converse, forced rnd 3 | 9; class 0 | 4 | informant | 0x81, informants 1 | verified |
| D5 | byte 0x21 | — | (doc: only 0x40 / 0x80 lead to the informant news) | informant news shown | precision, see below |

* The code tests `daughter & 0xE0`, not 0xC0: bit 0x20 also leads to the "visit your informant" branch (D5).
  `InitNewCareerRandomState` sets the byte to `Random & 0xF`, so bit 0x20 never occurs in play. This is a precision
  for 4.4, not a bug in play.
* "Not married" in 4.4 means the global `gWife` (0x3E4BE) is 0, i.e. not married in **any** town.

## 4. Trade-screen plunder gold wrap — original_game_bugs.md 1.1 (`DrawTradeScreen` 0x22312, add at 0x2247A)

The game's own call to `TradeScreen` from `VisitMerchant` was turned into a plunder call. The breakpoint command
file at `TradeScreen` entry wrote mode = 3 (`TRADE_PLUNDER`, stack word at 0x3B110), `amounts[0]` = plunder and
`prices[0]` = 0. `gGold10` had been poked before. Everything after that was the game's own code.

| Run | gold10 before | plunder | Cap (intended) | Emulator gold10 after | Verdict |
|---|---|---|---|---|---|
| W0 | 1,000 | 1,000 | 2,000 | 2,000 | control |
| W1 | 65,000 | 1,000 | 65,535 | **464** ("10000 gold pieces plundered!", "Gold 4640 pieces", [rt_plunder_W1](images_runtime/rt_plunder_W1.png)) | **bug verified** |
| W2 | 65,535 | 1 | 65,535 | **0** | **bug verified** |

The 16-bit add wraps (65,000 + 1,000 = 66,000 − 65,536 = 464), and the cap never fires. The player goes from
650,000 gold to 4,640 gold.

## 5. Sea battle: speed, wind, turning — game_rules.md 3.2 / 3.3, sea_battle.md 2–4

A "Sail ho!" was forced at sea. A breakpoint at `SailVoyage` 0x1CC06 wrote `gEngineResult` = 1; the ship was a
Dutch frigate. The block address came from `SeaBattleStep`'s argument: **0x3B0BC** (StartSeaBattle's local). The
block was then sampled every few frames, with the machine paused between steps. Wind 224, `windStrength` 1,
D (+0x92) = 1. The Main speed table read from memory is the same as the doc's rows (e.g. sloop
`5 6 7 7 6 5 4 2 2 2 4 5 6 7 7 6`, frigate `5 6 6 5 4 3 1 0 −1 0 1 3 4 5 6 6`).

| Claim | Emulator | Verdict |
|---|---|---|
| Setup: player men = min(40 + 8 − 8, 96) = 40, guns = min(8, 10, 12) = 8; enemy rec {5, 3, 47, 27, 9, …}, town favour −1 → `\|−1\| & ~1` = 0 → 27 guns, 188 men | panel "8 guns, 40 men" / "27 guns, 188 men"; block 27 / 188 ([rt_bat1](images_runtime/rt_bat1.png)) | verified |
| Turn rate 3 − (type+2)/4: sloop 3, frigate 2 | block +0x18 = 3, +0x5E = 2 | verified |
| Player, heading 0, battle sails: sector ((0+8−224)>>4)&15 = 2 → 7·4 = 28 → 28·8/8 = 28; move = CosMul(0, 28) = 27 per frame | y −27 per frame (15973 → 15919 in 2 frames) | verified |
| Player full sails: 28 + 14 = 42 → 41 per frame | y −41 per frame after the change; speed word 42 | verified |
| Enemy heading 128, battle sails: sector 10 → 1 → 4 → (4<<3)/(8 − 1·1) = 32/7 = 4 | y +4 per frame; speed word 4 | verified (the ÷7 wind-strength divisor for turn rate 2) |
| Enemy heading 136: sector 11 → 3 → 96/7 = 13; heading 152/158: sector 12 → 4 → 128/7 = 18 | speed word 13, then 18 | verified |
| Sail change takes 64 frames | sailChange counted 5 … 63, sails = +1 at frame 74 (started about frame 10), event 11 | verified |
| Player turn: heading ± turnRate every other frame | 0 → 253 → 250 → 247 → 244 … while turning | verified |
| Enemy turn: ± turnRate every other frame towards a multiple of 16 | 128 → 130 → 132 … (target 224) | verified |
| Wind change every 1024 frames | not reached (the battle ended in contact at about frame 394) | not tested here; verified in the second campaign, test 1 |

## 6. Dividing the plunder — game_rules.md 2.2 (`DividePlunder` 0x10296)

From `townmenu`, with `gGold10`, `gCrew`, `gDifficulty` and `gFame` poked. Then "Divide up the plunder" → Yes.

| Run | gold10, crew, diff, fame | Expected share / mood / fame / captain | Emulator | Verdict |
|---|---|---|---|---|
| V1 | 5000, 40, 1, 0 | 100 (1000 gold) / 3 happy / 5 / 500 (5000 gold), personal 20 → 520 | "1000 gold … quite happy"; fame 5; "4 officer's portions, totaling 5000 gold"; personal 520 ([rt_div_V1_a](images_runtime/rt_div_V1_a.png)) | verified |
| V2 | 200, 40, 1, 0 | 4 / 0 angry / 1 / 20 | "40 gold … quite angry"; fame 1; "200 gold" | verified |
| V3 | 60000, 7, 3, 20 | 6857 / 3 / (20+82+1)/2 = 51 / 12000, 8 portions | "68570 gold … happy"; fame 51; "8 officer's portions, totaling 120000" ([rt_div_V3_b](images_runtime/rt_div_V3_b.png)) | verified |
| V5 | 30000, 1, 1, 0 | 24000 / 3 / 77 / 3000 | fame 77, personal 3020 | verified |
| V4 | 65000, 1, 1, 0 | share 52000 | **"327680 gold … quite angry"**, fame 0 ([rt_div_V4_a](images_runtime/rt_div_V4_a.png)) | **new bug** (below) |
| V6 | 30000, 1, 1, 120 | fame (120 + 154 + 1)/2 = 137 | **fame −119**; after the new expedition crew = fame + 16 = **−53** | **new bug** (below) |

New expedition after V1 (`NewExpedition` / `ResetParty`): gold10 5000 → 500 (a tenth), crew = fame + 16 = 21, cannon
= 1·2 + 6 = 8, food 15 t, goods / cargo2 0, one sloop, discontent 0. **Verified.** In V6, 104 days later `gFame`
had gone from −119 to −69, which is four monthly `gFame −= gFame >> 3` steps: −119 → −104 → −91 → −79 → −69.
This matches 2.3.

* **New bug: share overflow.** `amount = idcvt(0.8·gold10/crew + 0.5)` is a 16-bit int. Shares above 32,767 gold10
  saturate to 0x8000 (−32,768). That is printed `%u` as "327680 gold", and `sqrt` of the negative value gives a mood
  of 0 ("angry") and no fame. It needs gold10/crew > 40,959, e.g. a one-man crew with a big hoard.
* **New bug: fame overflow.** `gFame` is a signed byte, and `(gFame + int(sqrt(share)) + 1)/2` is stored without a
  clamp. With high fame and a big share it wraps (120 → −119). The next expedition then starts with
  `gCrew = gFame + 16` = −53 (`ResetParty` only checks crew == 0).
* Cosmetic: the officer's-portion text reads "As captain (journeyman) of the the party" (doubled "the" in CStr 281).

## 7. PlacePartyNextToTown drift — original_game_bugs.md 1.3 (0x151F8)

The function is reached through a lost crew melee: `CapturedByEnemy` calls it when `gCurrentCity->nation ==
gCityNation`. State `meleelosing`: a boarding fight against the Dutch frigate that the player is losing, with
`gCityNation` poked to 1 so that Port Royale counts as home. To get different geography, Port Royale's x/y
bytes were poked. Breakpoints after each `GetTerrain` (0x15234 / 0x15250 / 0x15272 / 0x1528E) logged the square
tried (frame locals) and the result (3 = sea).

| Town x, y | Squares tried (terrain) | Party placed at | Verdict |
|---|---|---|---|
| 83, 110 (real) | (83, 109) 2, (83, 111) **3** | (83, 111) | as documented |
| 84, 109 | (84, 108) 2, (84, 110) 2, **(83, 111) 3** | **(83, 111): two rows below, one left** | **bug verified** |
| 82, 109 | (82, 108) 2, (82, 110) 2, (81, 111) 3 | (81, 111) | bug verified |
| 84, 110 | (84, 109) 2, (84, 111) 2, (83, 112) 3 | (83, 112) | bug verified |
| 83, 109 | (83, 108) 2, (83, 110) 0, (82, 111) 2, (84, 111) 2 | unchanged (83, 117), returns 1 | bug verified (no square found, party left where it was) |

The candidates are cumulative, exactly as documented: (x, y−1), (x, y+1), (x−1, y+2), (x+1, y+2).

## 8. Sword fight AI replay (aiDelay) — game_rules.md 3.6, land_and_melee.md A.3

State `boarding`: the Dutch captain (rec.skill 0), Rapier. Breakpoints at 0x2C132 (D0 = n passed to `RandomMod`,
a register argument) and 0x2C150 (D0 = the final aiDelay after the `exhaustedSide == 3` test). The block (A3) was
at 0x3AEC2. The player sent left / up / down / right taps.

| Claim | Emulator | Verdict |
|---|---|---|
| skill = clamp(rec.skill 0 + gDifficulty 1 − fencing 1) = 0 | block +0x92 = 0 | verified |
| aiDelay = RandomMod(15 − 3·skill) → 0..14 | n = 15 on every frame; 74 values seen, all in 0..14 (0 … 14 all occur) | verified |
| exhaustedSide == 3 → aiDelay &= 1 | after menP reached 1 (exhausted 3): 0/1 only (25 values) | verified |
| Crew roll: menP −= ((menP + menE) >> 6) + 1 | 15 → 11 → 7 → 3 → 1 (−4 each, (15+188)>>6 = 3, +1; clamp 1); menE 188 never fell | verified |
| Crew battle: enemy weapon Longsword or Cutlass | "Cutlass" ([rt_mel1](images_runtime/rt_mel1.png)) | consistent |

The opening balance: menP 23, moraleP = 7 − 18/16 = 6, menE 188, moraleE 9 → pointsP = 8 + 4278/1830 = 10 →
"Shaken". The enemy's 37 → "Strong" ([rt_mel1](images_runtime/rt_mel1.png)). **Verified.**

---------------------------------------------------------------------------------------------------

## Summary

| # | Topic | Verdict |
|---|---|---|
| 1 | Merchant prices / stock / embargo | verified (8 runs); new: `gMonth` is 0 until the first month boundary |
| 2 | Tavern recruits (5 runs), info-seller price | verified; precision: price 5 = no seller (effective 6–14) |
| 3 | Letter of marque price (7 reps), purchase, daughter (9 runs), promotion and land (5 runs, incl. byte wrap) | verified; precision: daughter mask is 0xE0 |
| 4 | Plunder gold wrap | bug verified (65000 + 1000 → 464; 65535 + 1 → 0) |
| 5 | Sea-battle speed, sails, turning, wind-strength divisor, setup | verified; wind change every 1024 frames: second campaign, test 1 |
| 6 | Divide plunder share / mood / fame / captain / new expedition | verified; new bugs: share overflow, fame overflow → negative crew |
| 7 | PlacePartyNextToTown | bug verified |
| 8 | Sword-fight aiDelay and crew roll | verified |
| – | CheckQuizAnswer | verified (slot 25, 1660 → gSetupId 19) |

---------------------------------------------------------------------------------------------------

## Second campaign

Same method as `runtime_verification.md`: the patched Hatari driven through `hatari_mcp` (TOS 1.04 US, ST low, turbo),
the original STX Disk A (copied to a path without "!"), the same career (1660, English, Mr. Incognito, Journeyman).
Breakpoints as `b pc = <addr> :trace :file <cmds>`; values written with `w` from the command file or between steps
with the machine paused. **Run-time address = Ghidra − 0x4A02**; both are given (rt / Gh). The engine A5 base in the
sea battle is 0x3331A (rt), so `partyOfs` 0x2F3 → gParty − 1 and `enemyShipOfs` 0x290D → 0x35C27.

Verdicts: **verified**, **contradicted**, **not tested** (with the reason). "New" = not in the docs yet.

Screenshots: `images_runtime/rt2_*.png`. States: `hatari_states/` (old ones plus `frigate1`, `dutch`, `negcrew_battle`,
`negcrew_melee`, `familyname`, `capture_menu`).

---------------------------------------------------------------------------------------------------

### 1. Sea-battle wind change every 1024 frames — sea_battle.md 5, game_rules.md 3.3

Set-up: state `battle0` (Dutch frigate, wind 224, strength 1, frame 11). The test at rt 0x2564E (Gh 0x2A050) reads
`frames & 0x3FF`. Breakpoints after the two `RandomMod` calls: rt 0x25664 (Gh 0x2A066, D0 = rnd(3)) and rt 0x25698
(Gh 0x2A09A, D0 = rnd(4)). The battle naturally ends in contact at about frame 400, so the frame counter (block +0x28,
block at 0x3B0BC) was poked to `k·1024 − 2` and the game ran about 2 frames; this was repeated for k = 1 … 25 in one
battle, so each change starts from the previous wind.

| Frame | Wind / strength before | rnd(3) | rnd(4) | After | Event | Expected |
|---|---|---|---|---|---|---|
| 1024 | 224 / 1 | 2 | 0 | 240 / 0 | 4 | +16; (0−1)>>1 = −1 → 0 ✓ |
| 2048 | 240 / 0 | 0 | 1 | 224 / 0 | 4 | −16; 0 → 0 ✓ |
| 3072, 4096 | 224 / 0 | 1, 1 | — | unchanged | 0 | no change, no 2nd roll ✓ |
| 5120 | 224 / 0 | 0 | 2 | 208 / 0 | 4 | (2−1)>>1 = 0 ✓ |
| 6144 | 208 / 0 | 2 | 0 | 224 / 0 | 4 | −1 clamped to 0 ✓ |
| 7168, 8192 | 224 / 0 | 1, 1 | — | unchanged | 0 | ✓ |
| 9216 | 224 / 0 | 0 | 0 | 208 / 0 | 4 | clamp 0 ✓ |
| 10240–12288 | 208 / 0 | 1, 1, 1 | — | unchanged | 0 | ✓ |
| 13312 | 208 / 0 | 0 | 3 | 192 / 1 | 4 | (3−1)>>1 = +1 ✓ |
| 14336–16384 | 192 / 1 | 1, 1, 1 | — | unchanged | 0 | ✓ |
| 17408 | 192 / 1 | 2 | 3 | 208 / 2 | 4 | +1 ✓ |
| 18432 | 208 / 2 | 1 | — | unchanged | 0 | ✓ |
| 19456 | 208 / 2 | 0 | 1 | 192 / 2 | 4 | 0 ✓ |
| 20480 | 192 / 2 | 1 | — | unchanged | 0 | ✓ |
| 21504 | 192 / 2 | 0 | 0 | 176 / 1 | 4 | −1 ✓ |
| 22528 | 176 / 1 | 0 | 3 | 160 / 2 | 4 | +1 ✓ |
| 24576 | 160 / 2 | 0 | 1 | 144 / 2 | 4 | 0 ✓ |

(Frames 23552 and 25600: the poll paused the machine before the check ran; no roll logged.)

* 23 checks, 10 changes, every one matches `w' = (w + (rnd(3) − 1)·16) & 0xFF`, then, only if w' ≠ w,
  `strength = clamp(strength + ((rnd(4) − 1) >> 1), 0, 2)` and event 4. The strength roll is skipped when the
  direction does not change (no second RandomMod call). The clamp at 0 (6144, 9216) and the cap at 2 (19456, 24576)
  were both hit. The panel shows the new wind ([rt2_wind_1024](images_runtime/rt2_wind_1024.png): the status line starts "Light …" after
  strength 0; [rt2_wind_144_str2](images_runtime/rt2_wind_144_str2.png): strength 2).
* Caveat: the counter was poked; a natural battle lasting 1024 frames was not played.

**Verdict: verified.**

### 2. Bug 2.4 — CapturedByEnemy home-town test uses `<=` (rt 0x1CCDE, Gh 0x216E0)

Run-time globals: `gCurrentCity` rt 0x39FC2 (Gh 0x3E9C4), `gCurrentCityIndex` rt 0x3566A (Gh 0x3A06C),
`gTownCount` rt 0x35A98 (Gh 0x3A49A) = **39**, `gCityNation` rt 0x35A9A (Gh 0x3A49C). City records (rt 0x351D2,
28 bytes): index 39 = "Florida Channel" (67, 51), nation 0; index 40 = "Florida Channel" (71, 33), nation 0. So index
gTownCount is the first Florida Channel waypoint, as documented.

State `meleelosing`. A breakpoint at the entry of CapturedByEnemy wrote `gCityNation` = 0, `gCurrentCityIndex` and
`gCurrentCity` = the waypoint record; a second breakpoint logged PlacePartyNextToTown (rt 0x107F6).

| Run | Index / record | `<=` test | Observed | Verdict |
|---|---|---|---|---|
| WP39 | 39 = gTownCount, 0x35616 | 39 <= 39 → "home" | PlacePartyNextToTown called; text "**You are imprisoned in Florida Channel**"; party moved from (83, 117) to **(67, 50)**, the sea square above the waypoint ([rt2_cap_wp39](images_runtime/rt2_cap_wp39.png)) | **bug reproduced** |
| WP40 (control) | 40, 0x35632 | 40 > 39 → "away" | not called; "imprisoned in the ship"; party stays at (83, 117) ([rt2_cap_wp40](images_runtime/rt2_cap_wp40.png)) | as documented |

The edge case behaves as documented: with index gTownCount the waypoint is treated as a home town, its name is printed
as the prison, and the party is placed next to the waypoint in the Florida Channel. Whether normal play can produce
that index was not tested (it needs the doc's [L] claim, a static question).

**Verdict: verified (bug reproduced by poking the index).** Side note: after "Your former comrades take pity …" the
career continues as an "apprentice captain" with `gDifficulty` 1 → 0.

### 3. Bug 2.6 — flagship crew can go negative (InitBattleShips rt 0x260B4, Gh 0x2AAB6)

State `dutch` (the "flying Dutch colors" menu). Poked `gParty.crew` (rt 0x33610) = 10, `shipCount` (rt 0x3361C) = 3,
ships 0–2 = sloop. Then "close for battle".

* Expected: `playerCrew = min(10 + 8 − 8·3, 3·32) = −6`; `playerGuns = min(8, (uint)−6 >> 2 = 16382, 12) = 8` (the crew
  limit does not apply).
* The ship-choice window already says "**We have −6 men and 8 cannon ready for battle**"
  ([rt2_crew_neg6_choose](images_runtime/rt2_crew_neg6_choose.png)).
* Sea-battle block: `playerCrew` (+0x0A) = 0xFFFA = **−6**, `playerGuns` (+0x08) = **8**. Panel "Sloop 8 guns, −6 men"
  ([rt2_crew_neg6_battle](images_runtime/rt2_crew_neg6_battle.png)).
* Contact → boarding. MeleeSetup (rt 0x1CE00) rec at 0x3B010: `menP` = **−6**, moraleP 7, menE 188, moraleE 9.
  Melee block (0x3AEC2) +0x08 menP = −6, +0x0A playerPoints = 8 (31·(−42)/(1692 − 42) truncates to 0, so 8 + 0).
  Screen: "Incognito −6 men", morale "Shaken" ([rt2_crew_neg6_melee](images_runtime/rt2_crew_neg6_melee.png)).
* On the first crew-volley loss the clamp of the crew roll sets menP to 1 (−6 − 3 − 1 → clamp 1); the player lost
  and was imprisoned (no input given).

**Verdict: verified** (negative crew, the crew gun limit is skipped, the negative value reaches the melee as menP).

### 4. Bug 1.9 — DrawWrappedLines gets three of its four arguments (rt 0x1616C, Gh 0x1AB6E)

A breakpoint at DrawWrappedLines logged `m a7 16` (return address, box, text, lineCount and the stray 4th word at
A7+14) and `gDisabledChoices` (rt 0x38D96, Gh 0x3D798).

| Caller (return address) | How reached | lineCount | Stray `firstChoice` | gDisabledChoices | Visible effect |
|---|---|---|---|---|---|
| AlertBox (rt 0x21A26, Gh 0x26428) | townmenu → disk ejected → tavern → "This drive is not responding …" (DiskErrorAlert) | 3 | **0x0000** | 0 | none ([rt2_alert_drive](images_runtime/rt2_alert_drive.png)) |
| AskFamilyName (rt 0x16F0E, Gh 0x1B910) | main menu → new career → English → name box | 2 | **0x0003** | 0 | none ([rt2_askfamilyname](images_runtime/rt2_askfamilyname.png)) |
| (for comparison: normal menus, ret rt 0x15BD8) | | 2, 1, 5, 6 | proper argument 2, 0, 3, 2 | 0 | |

* `gDisabledChoices` is only set right before a menu and cleared by ShowTextMenu after it, so it was 0 at both calls.
  With 0 the stray word cannot change anything.
* Provoked case: a breakpoint at AlertBox entry (rt 0x218CC) wrote `gDisabledChoices` = 5. The stray word was 0
  again, so lines 0 and 2 of the alert text were drawn grey ([rt2_alert_greyed_poked](images_runtime/rt2_alert_greyed_poked.png)).
  AskFamilyName's stray 3 is ≥ its 2 lines, so it could not grey anything even then.

**Verdict: verified** (garbage 4th argument confirmed: 0 in AlertBox, 3 in AskFamilyName; no visible effect in play;
the hazard is real only if an alert appears while gDisabledChoices ≠ 0).

### 5. Bug 1.3 — how often PlacePartyNextToTown picks the wrong square

The map arrays were dumped from RAM (state `meleelosing`) and GetTerrain (rt 0x155E6, Gh 0x19FE8) was replayed
offline: `blocks[grid[(y>>3)·40 + (x>>2)]·8 + (y&7)] >> (6 − 2(x&3)) & 3`, grid rt 0x3A1C6 (Gh 0x3EBC8), blocks
rt 0x38DAC (Gh 0x3D7AE). The replay reproduces the first campaign's Port Royale probes ((83, 109) land, (83, 111) sea).
Result for the 39 towns (city table of this career):

| Outcome | Towns |
|---|---|
| sea directly above or below (correct) | 31 towns |
| **"two rows below" (x ∓ 1, y + 2)** where the intended (x − 1, y) is sea | Gibraltar (108, 183) → (107, 185); Martinique (149, 134) → (148, 136); Trinidad (149, 172) → (148, 174) |
| two rows below, and (x ± 1, y) is land too | Panama (71, 189) → (70, 191) (the bug happens to find sea here) |
| **no square found** although (x − 1, y) is sea | Cumaná (137, 172): only sea is to the left |
| no square found, none of the intended squares is sea either | Gran Granada (44, 160) (shoals only), Pto. Príncipe (78, 79), Villa Hermosa (17, 104) |

So the bug changes the outcome for 4 of 39 towns (3 misplaced, Cumaná left unmoved); Panama gets a sea square only
because of it. It only matters when the party is captured near a town of the encounter nation (CapturedByEnemy's home
branch). Offline replay of the game's own map data, not played for each town.

**Verdict: estimate done** (4/39 towns affected).

### 6. Disk-protection crack notes — disk_protection.md "Caller: OpenResFile" and "Cracking implications"

Each run: fresh emulator, cold boot from the original STX; a `:once` breakpoint at OpenResFile entry (rt 0x23BC4,
Gh 0x285C6) applied the RAM patch (disk images never written). In RAM at that moment:
`rt 0x23CC0: jsr $1A978 (DiskProtectionCheck) / addq #4,a7 / jsr $1AB36 (check B) / cmp.w #$1B39,d0 / ble $24328 /
move.l d0,d0 / ble …` — 0x1B39 = 6969.

| Run | Patch | Observed | Verdict |
|---|---|---|---|
| base | none | DiskProtectionCheck (rt 0x1A978) returns to **rt 0x23CD6** (Gh 0x286D8) = return address + 16, with **D0 = 0x3E0F**; the decoy at rt 0x23CC6 never runs; game reaches the main menu | verified (key 0x3E0F, return + 16, decoy) |
| nopcmp | `cmp #6969 / ble` (rt 0x23CCE, Gh 0x286D0) → 4 × NOP | identical to base: return to 0x23CD6, D0 0x3E0F, title, main menu ([rt2_prot_nopcmp_menu](images_runtime/rt2_prot_nopcmp_menu.png)) | **verified: does nothing** |
| nopjsr | `jsr DiskProtectionCheck` (rt 0x23CC0, Gh 0x286C2) → 3 × NOP | the decoy runs: `addq`, then check B (rt 0x1AB36, Gh 0x1F538). Check B Supexecs a CRC over the vectors $10, $24, $80, $8C–$B4, $BC; the trace vector still holds `'s! S'`, the CRC ≠ 0xB52C, and the failure branch (rt 0x1AB7A, Gh 0x1F57C) fills RAM from 0x800 upwards with $4ED0 for ever. Result: bus error at PC **0x4ED04ED0**, address-error cascade, program killed; the screen stays on the MPS Labs logo | **precision**: not "nothing" — it crashes the machine (check B's RAM wipe) |
| crcbyte | one byte inside the protection code, rt 0x1AB9C (Gh 0x1F59E) 0x01 → 0x02 | the self-CRC added at rt 0x23C80 (Gh 0x28682) is **0x0439** instead of 0xB083, so 0xAF7D becomes 0xB3B6 (an `eor.l` with a 68020 addressing mode) instead of `BRA.W`; DiskProtectionCheck is never called and the game drops back to the **GEM desktop** ([rt2_prot_crcbyte_desktop](images_runtime/rt2_prot_crcbyte_desktop.png)) | verified ("patched protection code leaves a crash here") |
| regen | `regen/DiskA.st` (no 12-sector track 79) | after long disk retries: "Please insert your **original Pirates! key disk** (Disk A) into drive A:" over the title ([rt2_prot_keydisk_prompt](images_runtime/rt2_prot_keydisk_prompt.png)) | verified (result ≤ 0 → key-disk prompt) |

Also seen: in normal play, after the check, the word at rt 0x23C80 reads `6000 FEF8` = `BRA.W` to rt 0x23B7A
(Gh 0x2857C), and OpenResFile's body is wiped to `ORI.B #0,D0` no-ops (decryptor wiped), as documented.

**Verdict: verified**, with one precision: NOP-ing the call is not harmless — the decoy's check B fails with the trace
vector still set and wipes RAM.

### 7. Ship record field names — game_rules.md 3.1 (Main +0x100, 7 bytes)

Main +0x100 is rt 0x35BA2 (Gh 0x3A5A4). The engine's `enemyShipOfs` 0x290D → rt 0x35C27 = record 19 =
gNationShipTable[3 Dutch][4] = **{5, 3, 47, 27, 9, 25, 10}**. To get a capture, state `boarding` was used and the
opponent's x in the melee block (+0x68, block 0x3AEC2) was poked to 40, which ends the fight as a win (event 1).
Breakpoints at CaptureShip (rt 0x19458, Gh 0x1DE5A) and TradeScreen (rt 0x1D74C, Gh 0x2214E).

| Field | Value | Where seen in the game | Verdict |
|---|---|---|---|
| +0 type | 5 | "Frigate" in the panel and on the picture; "captured a … frigate of **120 tons**" = 5·20 + 20 | ✓ |
| +1 nation | 3 | "flying Dutch colors" | ✓ |
| +2 crew/4 | 47 | 188 men in battle (first campaign); **plunder food** = 47 + rnd(47): 92 tons | ✓ name, plus a second use |
| +3 guns | 27 | 27 guns in battle; CaptureShip(5, 0, **28**) = (27 + 1) & ~1 → "a **28 gun** frigate", 28 cannon to plunder (amounts[4] = 14) | ✓ |
| +4 quality | 9 | `gParty.morale` 6 → **8** (+1 + (9 > 5)) | ✓ (morale bonus) |
| +5 gold factor | 25 | gold10 200 → 441: **2,410 gold** plundered; limit ((prosperity 101 + 64) >> 4)·25 = 250 gold10 | ✓ |
| +6 cargo factor | 10 | goods 6, sugar 0 tons (both < 10) | ✓ |

Second run from the saved menu (`capture_menu`) with the record poked to {5, 3, **10**, 27, **3**, **100**, **50**}:
food **11** (in 10…19), gold **991** gold10 (< 10·100), goods **33**, sugar 0 (< 50), morale 6 → **7** (quality 3 gives
only +1). Each field moved the matching plunder value, so the names are right.
Screens: [rt2_capture_frigate](images_runtime/rt2_capture_frigate.png), [rt2_plunder_frigate](images_runtime/rt2_plunder_frigate.png),
[rt2_plunder_poked_record](images_runtime/rt2_plunder_poked_record.png).

* Precision: the town's prosperity −10 (attack within type + 5 of a town) is applied **before** the gold roll, so the
  gold limit uses the lowered prosperity (111 → 101 here).
* "crew/4" is also the base of the plunder **food** (`crew + rnd(crew)` tons) and of the recruits
  (`rnd((fame + 5)·crew / 10)`); "quality" is the morale bonus at capture as well as the pirate-hunter test.

**Verdict: verified** (names confirmed; the [L] can go).

---------------------------------------------------------------------------------------------------

### New finding: bug 1.8 (title overlay never shown) is contradicted

original_game_bugs.md 1.8 / mwc_library.md "ShowTitlePicture" say the overlay copy loop counts with
`overlay.bounds.top`, so the final DissolveCopy gets top 200 and copies nothing. At run time the credits block and
"732.02" **are** shown: boot screenshots every 10 frames show the ship picture without credits
([rt2_title_before_overlay](images_runtime/rt2_title_before_overlay.png)), then the credits dissolving in
([rt2_title_overlay_dissolving](images_runtime/rt2_title_overlay_dissolving.png)) and the full title
([rt2_title_after_overlay](images_runtime/rt2_title_after_overlay.png)).

The second DissolveCopy (rt 0x2B10C, Gh 0x2FB0E) got the rect pointer rt 0x3B176, which held
**144, 123, 319, 199** (left, top, right, bottom) — top is 123, not 200. The assembly shows why: the loop at
rt 0x18E36 (Gh 0x1D838) loads `move.w -0x38(a6),d7` (bounds.top) into **D7** and counts D7 to 200; the field itself
is never written. The decompiler merged D7 with the field. The call is at rt 0x18EF0 (Gh 0x1D8F2) with
`pea -0x3A(a6)` (overlay.bounds). So 1.8 is a decompiler artefact, not a bug.

### Other notes

* `gTownCount` = 39 in this 1660 career; the two Florida Channel waypoints are records 39 and 40.
* Engine A5 base in the sea battle: rt 0x3331A (the block's `*Ofs` fields are relative to it, not to the basepage).
* Hatari: after `eject_floppy` the debug log offsets restarted (the log is rotated or replaced), so log parsing had to
  start from 0; and a crash with an exception cascade (run "nopjsr") hangs the `wait` call until the 30 s timeout.

### Summary

| # | Test | Verdict |
|---|---|---|
| 1 | Wind change every 1024 frames | verified (23 checks, 10 changes, clamp 0 and cap 2 hit; frame counter poked) |
| 2 | Bug 2.4 CapturedByEnemy `<=` | bug reproduced by poking index 39: "imprisoned in Florida Channel", party → (67, 50); index 40 → away branch |
| 3 | Bug 2.6 negative flagship crew | verified: "−6 men and 8 cannon", block crew −6 / guns 8, melee menP −6 |
| 4 | Bug 1.9 DrawWrappedLines 4th argument | verified: stray word 0 (AlertBox) / 3 (AskFamilyName), no visible effect; greying shown only with gDisabledChoices poked |
| 5 | Bug 1.3 frequency | 4 of 39 towns affected (Gibraltar, Martinique, Trinidad misplaced; Cumaná not moved); Panama only finds sea because of it |
| 6 | Protection crack notes | verified (key 0x3E0F, return + 16, decoy, cmp NOP harmless, byte patch → desktop, no key track → prompt); precision: NOP of the call crashes via check B's RAM wipe |
| 7 | Ship record fields | verified for all 7 fields (two captures, one with a poked record) |
| new | Bug 1.8 title overlay | contradicted: the overlay is shown; the loop counts in D7 |
