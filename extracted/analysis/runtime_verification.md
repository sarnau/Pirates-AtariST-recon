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

---------------------------------------------------------------------------------------------------

## FIX_BUGS test (the rebuilt game, `source/build/noprot_fixed` against `noprot`)

Each fix of `original_game_bugs.md` was run in the emulator in the fixed build (`build/noprot_fixed`) and, where
that shows the difference, in the unfixed build (`build/noprot`), from the same kind of state with the same pokes.

Verdicts: **works** (the fix does what its `FIX_BUGS:` line says, and the game carries on normally), **works, with
a caveat**, **broken**, **not tested** (with the reason).

### Method

* **Emulator:** the patched Hatari driven through `hatari_mcp` (TOS 1.04 US, ST low, turbo). Both builds were run
  side by side, each from its own folder mounted as C: (PIRATES.PRG loader, the build's PIRATES.DAT, APIRATES.REZ,
  XPIRATES.REZ, BPIRATES.REZ, HALL_O_F.AME). A small socket REPL (`repl_server.py` / `repl.py` in the scratch
  folder) kept each emulator alive, so that save states (`h.save_state` / `h.restore_state`) could be reused across
  scripts.
* **Career:** start a new career → "No, thanks" (1660) → English → default name (Incognito) → Apprentice → fencing,
  quiz, duel, town menu. State `town` was saved there, `menu` at the main menu. The start town is random: Port
  Royale (index 22) in the fixed emulator, St. Kitts (index 33) in the unfixed one. gTownCount = 39 in both.
* **Addresses:** the text base was found by searching a RAM dump for 32 relocation-free bytes of the build's text:
  **0x13036** in both builds. Run-time address = 0x13036 + the symbol value from `pirates.unx`, e.g.:

  | Symbol | fixed | unfixed |
  |---|---|---|
  | gParty | 0x3AB40 | 0x3A960 |
  | gCityData | 0x3C6E2 | 0x3C502 |
  | gVillains | 0x3DAD6 | 0x3D8F6 |
  | gMission | 0x400D4 | 0x3FEF4 |
  | gVoyageState | 0x400E2 | 0x3FF02 |
  | gFame / gTownAlert | 0x40FDE / 0x3CFD0 | 0x40DFE / 0x3CDF0 |
  | gDisabledChoices (long) | 0x402C8 | 0x400E8 |
  | ShowPartyStatus | 0x16D6A | 0x16D04 |
  | Munger | 0x2B03A | 0x2AEB4 |

* **Reading / writing:** `savebin` of 0–0x80000 for reading; the debugger's `w` / `w w` / `w l` for writing. A `w`
  line with 200 byte values crashed the game (the line is cut off, so half a routine was written); 40 values per
  line work.
* **Calling a function in place ("stub"):** to reach a function without playing to it, ShowPartyStatus (TravelMenu
  choice 1) was overwritten in RAM with `movem.l d1-d7/a0-a6,-(sp)`; the pokes and calls (MWC convention: word /
  long arguments pushed right to left, `jsr abs.l`, `lea n(sp),sp`, result in d0 stored with `move.w/l d0,abs.l`);
  `movem.l (sp)+,…`; `rts`. It runs from the town menu with Check information (150, 180) → Party status
  (130, 59), or at sea with a left click (fire) → travel menu → Party status. The called function runs with the
  game's own code from there on (its windows, clicks and side effects), and returns to the travel menu.
* **Patched calls:** two tests replaced one `jsr` in RAM by `moveq #v,d0; nop; nop` to force a result
  (Duel in CheckEvilSpaniardInTown, SelectShipsToLeave in DivideParty); said so in the test.
* Screenshots: `images_runtime/fix_*.png` (left fixed, right unfixed where there are two of the same kind).

---------------------------------------------------------------------------------------------------

### 1.14 PlaceCastawayOnIsland — **works, but has no effect in play; the inlet would trap the ship**

Set-up: state `town`, leave town and sail south for 150 frames (at sea, `gVoyageState.initState` = 2). Fire →
travel menu → stub: `gParty.x, y = 79, 77`, then `RemoveShip(0, 0, 0)` (the last ship lost at sea). The game shows
"With your last ship gone, you are washed ashore on an uncharted island …", the months in prison, and "One day, a
small ship arrives …" ([dropped_fix_1.14_castaway](images_runtime/dropped_fix_1.14_castaway.png)).

| | fixed | unfixed |
|---|---|---|
| gParty after PlaceCastawayOnIsland | **(81, 79)** | (79, 77) (unchanged) |
| Continue travels: voyage after 60 frames | (83, 116), fine (21428, 14870) = where the ship sank | (140, 116) = where the ship sank |

* **The placement does not reach the voyage.** RemoveShip sets `gVoyageResume = RESUME_NEW`, but SailVoyage's new-voyage
  branch never resets `gVoyageState.initState`. MapVoyageEngine runs MapEngineInitPosition (which takes the position
  from gParty) only while initState is 0 or 1, and sets it to 2 after the first frame. initState is 0 only in a new
  career before its first voyage (state `town`: 0; after leaving town: 2); nothing else zeroes gVoyageState
  (newgame.c only). A castaway always happens during a voyage, so the engine always resumes at fineX / fineY and
  writes that back into gParty. The new ship therefore starts where the old one sank, in both builds; with the fix
  gParty holds (81, 79) only between RemoveShip and the next engine frame. The same was seen through the natural path
  (1.6 below: CheckCrewAndHold abandons the last ship, castaway, voyage resumes at (83, 116)).
* **If the engine did use it:** with `initState` poked to 0 before "Continue travels" (the intended new voyage), the
  ship starts at (81, 79), fine (20879, 10176). 64 headings (0, 4, … 252; heading poked and the mouse held in that
  direction, 80 frames each) were tried. **None leaves (81, 79) by sea:** headings 0–44 / 216–252 put the crew ashore
  at (81, 78), 80–180 at (81, 80), 168–212 at (80, 79) (`onLand` = 1), and 48–84 stop the ship at the east edge
  (fine x ≈ 20970, (82, 79) is land) without moving. The diagonal exits are never reached
  ([dropped_fix_1.14_inlet](images_runtime/dropped_fix_1.14_inlet.png): the ship in the inlet, the crew ashore).

**Verdict:** the function now computes the intended point (81, 79), and nothing breaks, because the voyage engine
ignores it. If the engine is ever made to honour it (initState reset on a new voyage), the castaway is trapped in the
inlet: the ship cannot sail out in any direction. Dropping the fix, or keeping it knowing it is inert, is the lead's
call.

### 1.7 A fort landing costs fame — **works**

Set-up: state `town` (in port, gPartyLocation = 2), stub `AttackTown()` → fort sea battle (fixed: Port Royale,
1 fort, "Fort 12 guns, 16 men"; unfixed: St. Kitts, 2 forts). The block was found in RAM by fort (+0x44) = 1,
enemyType (+0x78) = 8, partyOfs (+0x94) = 0x2F3: 0x42590 (fixed), 0x423B0 (unfixed). No input: the sloop sails
straight at the fort and lands.

| | before | at contact (event 5) | at "Your men scale the walls of the fort" |
|---|---|---|---|
| fixed | fame 0, alert 0 | range 995 | **fame 0, alert 24** |
| unfixed | fame 0, alert 0 | range 1010 | **fame −2, alert 40** |

The 24 is SeaBattle's `gTownAlert += 24 − 2·gNearestTownDist` (gNearestTownDist 0), in both builds; the unfixed
build adds the failed-boarding penalty (+16, −2 fame) on top. In the fixed build the landing follows as before:
the weapon menu, the melee (lost, no input), "imprisoned in Port Royale", back to the travel menu; fame −1 then comes
from the lost assault ([fix_1.7_fort_landing](images_runtime/fix_1.7_fort_landing.png)).

### 1.2 Completing a mission lowers the governor's attitude — **works**

Set-up: state `town`; `gMission` = {type −2 (documents, reached), fromTown = the current town, targetTown,
nation 1 (English), 0}. Visit the governor (150, 148).

| | attitude before → after | gReputation[English] | gMission.type after |
|---|---|---|---|
| fixed (Port Royale) | 0 → **+2** | 2 → 3 | 0 |
| unfixed (St. Kitts) | 0 → **−2** | 2 → 3 | 0 |

"I am greatly pleased that you have fulfilled the mission …", then the promotion to Ensign and the daughter follow
normally ([fix_1.2_mission](images_runtime/fix_1.2_mission.png)).

### 1.5 villainPresent follows the evil Spaniard — **works**

Set-up: state `town`; gVillains[0] = {nation+1 = 1, id 3, 6, town = current, trail 40 ×4}, the current town's
villainPresent = 1. The `jsr Duel` in CheckEvilSpaniardInTown patched to `moveq #1,d0` (won) or `moveq #−1,d0`
(lost, he gets away). Visit the governor: "You spot the evil Spaniard Admiral de Loyola …"
([fix_1.5_villain](images_runtime/fix_1.5_villain.png)).

| | outcome | villain after | towns flagged after |
|---|---|---|---|
| fixed | won | nation+1 0, town 0 | **none** |
| fixed | got away | nation+1 1, town 0 | **0 (Antigua)**; Port Royale cleared |
| unfixed | won | nation+1 0, town 29 | St. Kitts (stale) |
| unfixed | got away | nation+1 1, town 29 | St. Kitts (stale); 29 not flagged |

Rescue part (SearchForTreasure): stub with gHiddenSites[1] = {1 piece, at the party's x, y}, villains in towns
3 and 4, villainPresent on towns 3, 4, 10. "Your sister is rescued! …" ([fix_1.5_rescue](images_runtime/fix_1.5_rescue.png)).
Fixed: **no town flagged** afterwards; unfixed: 3, 4, 10 still flagged. Both free the villains (town = 40).

### 1.6 Dividing the party — **works, with a caveat**

Set-up: state `town`, fleet poked to 3 sloops (fleetPoints 12) before leaving (so that CheckCrewAndHold does not
interfere), sail south, fire → travel menu; then crew and food poked; the `jsr SelectShipsToLeave` patched to
`moveq #6,d0` (ships 2 and 3 leave); "Divide party" (130, 107). Values in the TRADE_PARTY screen:

| crew, food | | main party crew / gold10 / food | departing crew / gold10 / food |
|---|---|---|---|
| 10, 0 | fixed | **1** / 20 / 0 | **9** / 180 / 0 |
| 10, 0 | unfixed | 96 / 1920 / 2 | **65450 (−86)** / **63816** / **254** |
| 40, 14 | both | 24 / 120 / 13 | 16 / 80 / 1 (control: identical) |
| 40, 0 | fixed | 24 / 120 / **0** | 16 / 80 / 0 |
| 40, 0 | unfixed | 24 / 120 / **255** | 16 / 80 / 1 |

([dropped_fix_1.6_divide_crew](images_runtime/dropped_fix_1.6_divide_crew.png), [fix_1.6_divide_food](images_runtime/fix_1.6_divide_food.png).)
New in the unfixed run: the wrapped crew also wraps the **gold** split (the departing party gets 63,816 gold10 from
200, and the main party ends with 1,920).

**Caveat:** the fix gives the departing party up to crew − 1 men, so with 10 men the main party keeps **1** man for
its sloop. On "Continue travels" CheckCrewAndHold says "You do not have enough crewmen to man your last ship, so
regretfully you abandon it" (needs 8 per ship), and RemoveShip makes it a castaway: prison, months pass, a new
small ship as apprentice ([dropped_fix_1.6_abandon](images_runtime/dropped_fix_1.6_abandon.png)). No crash and no wrap, but
dividing with too few men now costs the last ship. Keeping 8 × (remaining ships) men in the main party (or refusing
the division) would avoid that; the lead decides.

### 1.1 Plunder gold cap — **works** (both paths)

Plunder path: stub `TradeScreen(TRADE_PLUNDER, amounts {loot, 0 …}, prices {0 …})`, gold10 poked:

| Run | gold10 + loot | fixed | unfixed |
|---|---|---|---|
| W0 | 1,000 + 1,000 | 2,000 | 2,000 |
| W1 | 65,000 + 1,000 | **65,535** ("Gold 655350 pieces") | 464 ("4640") |
| W2 | 65,535 + 1 | **65,535** | 0 |

Selling path: stub `TradeScreen(TRADE_MERCHANT, {1000, 10 …}, {1, 5 …})`, gold10 65,530, goods 20; three clicks
on the goods arrow (157, 37) sell 3 tons at 5: fixed 65,535 / 65,535 / 65,535; unfixed 65,535 / **4** / **9**
([fix_1.1_plunder](images_runtime/fix_1.1_plunder.png), [fix_1.1_selling](images_runtime/fix_1.1_selling.png)).
(At the cap, further sales pay nothing; that is the cap's design.)

### 1.12 / 1.13 Crew share and fame overflow — **works**

Town menu → "Divide up the plunder" → Yes (110, 171) → continue ×2 → "plan another expedition?" (100, 125) → the
careening. gParty.gold10, crew and gFame poked first.

| Run | gold10, crew, fame | | share text | fame after share | after the expedition (4 × 26 days): fame / crew |
|---|---|---|---|---|---|
| P2 | 65000, 1, 0 | fixed | **"327670 gold … quite happy"** | **91** | 55 / 71 |
| | | unfixed | "327680 gold … quite angry" | 0 | 0 / 16 |
| P1 | 30000, 1, 120 | fixed | "240000 … quite happy" | **127** | 76 / 92 |
| | | unfixed | | −119 | −69 / **65483 (−53)** |
| P3 | 0, 40, −128 | fixed | | −63 | −36 / **1** |
| | | unfixed | | −63 | −36 / **65516 (−20)** |

Both builds return to the town menu ([fix_1.12_share](images_runtime/fix_1.12_share.png)).

### 1.3 PlacePartyNextToTown — **works** (with the same voyage note as 1.14)

Stub: for each town, `gParty.x, y = 1, 1`, `PlacePartyNextToTown(&gCities[i])`, result and gParty stored.

| Town (x, y) | fixed | unfixed |
|---|---|---|
| Cumaná (137, 172) | **(136, 172)**, 0 | not moved, 1 |
| Gibraltar (108, 183) | **(107, 183)** | (107, 185) |
| Martinique (149, 134) | **(148, 134)** | (148, 136) |
| Trinidad (149, 172) | **(148, 172)** | (148, 174) |
| Panama (71, 189) | **not moved, 1** | (70, 191) |
| Port Royale (83, 110), Pto. Bello (70, 184) | (83, 111), (70, 183) | the same |
| Gran Granada, Pto. Príncipe, Villa Hermosa | not moved, 1 | the same |

Exactly the replay of runtime_verification.md (second campaign, 5). Panama now finds no square (it only had one
because of the bug).

Note: as in 1.14, the placement is overwritten at the next voyage. With `initState` 2 and the ship at (84, 112)
poked, then PlacePartyNextToTown(Gibraltar) + gVoyageResume = 0: gParty (107, 183), but "Leave town" starts the
voyage at (84, 112).

### 2.4 CapturedByEnemy index gTownCount — **works**

Stub: gCurrentCityIndex = 39 or 40, gCurrentCity = that record (both "Florida Channel", nation 0), gCityNation = 0,
then `CapturedByEnemy()`.

| Index | fixed | unfixed |
|---|---|---|
| 39 (= gTownCount) | **"imprisoned in the ship"**, party stays (83, 111) | "imprisoned in Florida Channel", party → (67, 50) |
| 40 | "imprisoned in the ship", stays | the same |

([fix_2.4_capture](images_runtime/fix_2.4_capture.png).) Prison, "former comrades" and the travel menu follow in both.

### 2.1 Save-file description lengths — **works**

Files made from a real save of the fixed build (`SaveGame.PIR`, description 61 bytes, "Incognito in Port Royale
(1660)\rApprentice; 200 gold pieces."): GOOD (as saved), LONG (length 200, CR at 30), NOCR (100, no CR), NEG
(0x9000), BIG (300), OK120 (120: 50 bytes, CR, 68 bytes), BADTAG ('xPir'). Main menu → "continue a saved game"
(120, 82).

| File | fixed | unfixed (with GOOD.PIR only besides it) |
|---|---|---|
| GOOD | listed, loads (Port Royale, gMonth 4) | listed |
| NOCR (100) | listed; line 1 cut to 44 chars | listed (no crash seen) |
| OK120 (120) | listed; lines cut to 44 / 45 chars | **crash to the desktop** |
| LONG (200) | **rejected** | **crash to the desktop** |
| BIG (300) | **rejected** | **crash to the desktop** |
| NEG (0x9000) | rejected | not listed (the read fails) |

ReadSaveHeader (stub: `open`, `ReadSaveHeader(fd)`, `close`): fixed GOOD 0, BADTAG **−2**, BIG **−2**; unfixed GOOD 0,
BADTAG **0** (tag not checked), BIG **crash to the desktop**.
([fix_2.1_load_dialog](images_runtime/fix_2.1_load_dialog.png): fixed list / unfixed desktop after LONG.PIR.)

Cosmetic, both builds: a 44-character line is wider than the "Game Information" box, so it is drawn past the frame
and wraps to the screen's left edge ([fix_2.1_long_lines](images_runtime/fix_2.1_long_lines.png)). The game's own
descriptions are short.

### 2.8 Munger after an unknown `%x` — **works**

Stub: `FormatCString("ab%d cd", 1234)` and `FormatCString("x%q y%d z", 5678)`, handles stored.

| | first | second |
|---|---|---|
| fixed | "ab1234 cd" | **"x%q y5678 z"**, returns to the travel menu |
| unfixed | "ab1234 cd" | **never returns**: PC stays in Munger (0x2AF0C … 0x2AF5C, inside 0x2AEB4–0x2B016), A3 = 0x54E0F unchanged over 800 frames |

### 1.9 DrawWrappedLines' fourth argument — **works**

Stub: `gDisabledChoices = 5` (a long), `AlertBox(20, 60, <4-line text>, 0, "Continue")`, then gDisabledChoices = 0.
Fixed: all lines black; unfixed: **lines 0 and 2 grey** ([fix_1.9_alert](images_runtime/fix_1.9_alert.png)). Both
close normally with Continue. AskFamilyName (the other call) was passed through in every career start of the fixed
build without a change; its stray word (3) could not grey anything in the original either, so there is no
difference to show.

### Further fixes tested

* **1.11** (January start): new career, in town: gDay 140, gMonth 4 (already confirmed). **Loaded game:** GOOD.PIR
  (gDay 140) gives gMonth **4** in the fixed build, **0** in the unfixed one. **Works.**
* **1.4** (villains avoid a big garrison): only one Spanish candidate town T (Caracas, villainPresent cleared, all
  other Spanish towns flagged, T moved onto the villain's town so dist = 0, gNationAlertTown[0] = T, attitude 0);
  villain 0 in Campeche; stub `MoveVillains()`. soldiers10 50, gold1000 1: fixed **moves to Caracas** (trail
  [3, 40 …], flags moved); unfixed **stays** in Campeche. Control soldiers10 1, gold1000 50: both move. **Works.**
* **2.3** (NearestTown, empty list): stub `NearestTown(10, 10, 0)`: fixed **0**, unfixed **4** (stack garbage);
  `NearestTown(83, 110, 39)` = 22 (Port Royale) in both. **Works.**
* **2.5** (map piece with an unset register): site 0 poked complete (0x1F, at (100, 100)), gDifficulty 1, d6 = −1
  before the stub's `AddTreasureMapPiece(0)`: fixed pieces stay **0x1F**; unfixed **0xFF**. The map is shown in both.
  **Works.**

### Not tested

* **2.2** and **2.7** need corrupted data; in this first test they were only regression-checked (every resource
  and picture loaded normally). They were tested later with crafted files: see "FIX_BUGS test with corrupted data"
  below.
* 1.10, 2.6 and the LZW / MIDI parts of 2.7 are assembly and not fixed.

### Summary

| Fix | Verdict | Key numbers (fixed vs unfixed) |
|---|---|---|
| 1.14 | (first build) works, but inert in play; inlet traps the ship. **Fix removed; re-test: original behaviour** | gParty (81, 79) vs (79, 77); voyage resumes at the sinking point in both; 0 of 64 headings leave the inlet |
| 1.7 | works | fame 0 / alert 24 vs −2 / 40 at the landing |
| 1.2 | works | attitude +2 vs −2 |
| 1.5 | works | flag follows the villain / cleared on win and rescue; stale in the original |
| 1.6 | (first build) works, caveat. **Reworked fix: works (re-test)** | crew 1 / 9 vs 96 / 65450; food 0 vs 255; with few men the main party then loses its last ship |
| 1.1 | works | 65,535 vs 464 (plunder), 65,535 vs 4 (selling) |
| 1.12 | works | "327670 … happy", fame 91 vs "327680 … angry", 0 |
| 1.13 | works | fame 127 vs −119; next crew 92 vs 65483; fame −36 → crew 1 vs 65516 |
| 1.3 | works (placement inert at the next voyage) | Cumaná (136, 172), Gibraltar (107, 183) …; Panama now none |
| 2.4 | works | "in the ship", not moved vs "in Florida Channel", (67, 50) |
| 2.1 | works | corrupt lengths rejected vs crash; long lines drawn past the box (cosmetic) |
| 2.8 | works | returns vs hangs in Munger |
| 1.9 | works | no grey lines vs lines 0 and 2 grey |
| 1.11 | works | loaded game gMonth 4 vs 0 |
| 1.4 | works | well-guarded town chosen vs never |
| 2.3 | works | 0 vs 4 |
| 2.5 | works | 0x1F vs 0xFF |
| 1.16 | works (fix added after the first test, see below) | voyage starts at (60, 63) after the Havana escape vs (140, 114), the old place |
| 1.17 | works (fix added later, see the end of this file) | r = 300: defenders' morale 16 → 0 vs 16 → 48; cavalry hit: pirates 50 → 0 vs 50 → 999 men |
| 2.2 | works (crafted REZ, see below) | padded 'Data' 0 / map: normal vs heap overrun, short read, crash |
| 2.7 | works after a repair in LoadAnimPicture (see below) | too wide / buffer full / negative size: rejected vs address error; long script cut vs spill |

---------------------------------------------------------------------------------------------------

### Re-test after the rebuild (noprot_fixed, 24 Nov 02:35)

Changes: fix 1.14 removed (PlaceCastawayOnIsland is the original code); fix 1.6 reworked: DivideParty returns 0 at
once, before SelectShipsToLeave, when `gParty.crew < 8 · gParty.shipCount`; the crew − 1 cap is gone, the food cap
stays. New emulator, new career (Port Royale, English, apprentice); the text base was found again: **0x13036**
(DivideParty +0x4866, PlaceCastawayOnIsland +0x514C). Same method as 1.6 above: fleet poked to 3 sloops before
leaving town, sail south 150 frames, fire → travel menu, crew poked, "Divide party" (130, 107); for (b) and (c) the
`jsr SelectShipsToLeave` is patched to `moveq #6,d0` (ships 2 and 3 leave), for (a) it is not patched.

### 1.6 (reworked) — **works**

| Run | crew / ships | After "Divide party" | After the trade screen (Continue) | "Continue travels", 200 frames |
|---|---|---|---|---|
| (a) | 10 / 3 | **nothing happens**: no ship list, no trade screen, straight back to the travel menu; gParty unchanged (crew 10, gold10 200, food 14, 3 ships, fleetPoints 12); gOtherParties[0] empty | — | the game's own CheckCrewAndHold asks "Your crew is too small to man all your ships! Which one will you abandon?" (10 < 24, the normal rule, not a castaway) |
| (b) | 40 / 3, 2 leave | main 24 men, gold10 120, food 13, 1 sloop; departing 16, 80, 2 sloops | departing food 1 | sails on, (82, 114), crew 24, 1 ship |
| (c) | 24 / 3, 2 leave | main **8** men, gold10 67, food 13, 1 sloop; departing 16, 133, 2 sloops | departing food 1 | sails on, (82, 114), crew 8, 1 ship; no abandon, no castaway (next event: an ordinary "Sail ho!") |

(b) equals the unfixed control run above (24 / 120 / 13 and 16 / 80 / 1). Screenshot
[fix_1_6_refuse](images_runtime/fix_1_6_refuse.png): left (a), the travel menu right after "Divide party" was
clicked; right (c), the trade screen of the division, 8 men in the main party and 16 leaving.

(Note: with the game's own rules a party at sea should not normally have fewer than 8 men per ship, since
CheckCrewAndHold enforces it at every voyage step; (a) needed the crew poked at the travel menu.)

### 1.14 (removed) — **back to the original behaviour**

Same stub as above: at sea, gParty = (79, 77), RemoveShip(0, 0, 0): gParty stays **(79, 77)** after the castaway
(as the unfixed build); "Continue travels" resumes the voyage at (83, 116), where the ship was. The 1.14 section and
`dropped_fix_1.14_*.png` above describe the removed fix, and `dropped_fix_1.6_divide_crew.png` (left pane) / `dropped_fix_1.6_abandon.png`
the old crew − 1 cap.

### 1.16 The voyage ignores later changes to the party's position — **works** (fix added after the re-test)

The fix: PlacePartyNextToTown, when it moves the party, also resets `gVoyageState.initState` to RESUME_NEW and
clears `onLand` and `arrivedByShip` (travel.c). Set-up:
* **Builds:** `--no-protection --fix-bugs` (PIRATES.DAT 168,021 bytes) against `noprot`. Text base 0x13036 in both;
  gVoyageState 0x400E4 (fixed) / 0x3FF02 (unfixed), gParty 0x3AB42 / 0x3A960.
* **Procedure:** state `town` (fixed: Port Royale, unfixed: St. Kitts), sail south for 150 frames (initState 2),
  fire → travel menu, a stub in ShowPartyStatus calls the function under test.
* **Fine positions:** x = map x × 256 + 128, y = map y × 128 + 64.

**Prison escape:** the stub sets gCurrentCity, gCurrentCityIndex and gCityNation, then calls `CapturedByEnemy()`;
three clicks, then "Continue travels".

| Town | Build | Before | After the escape | Voyage after 3 frames |
|---|---|---|---|---|
| Havana (60, 64) | fixed | (83, 116), fine (21428, 14855), initState 2 | gParty (60, 63), **initState 0**, resume 0 | **(60, 63)**, fine (15489, 8128) |
| Havana (60, 64) | unfixed | (140, 114), fine (36020, 14687) | gParty (60, 63), initState 2, resume 0 | (140, 114), fine (36020, 14690) |
| Gibraltar (108, 183) | fixed | (83, 116) | gParty **(107, 183)**, initState 0 | **(107, 183)**, fine (27521, 23488) |
| Gibraltar (108, 183) | unfixed | (140, 114) | gParty (107, 185) | (140, 114) |

The fixed build then sails south into Havana ("You have arrived at the lovely seaside town of Havana"); the unfixed
engine resumes south of St. Kitts and writes that position back into gParty. Screenshots: fix116_escape_havana_fixed /
_unfixed, fix116_escape_havana_arrival_fixed, fix116_escape_gibraltar_fixed.

**Escape on foot** (the onLand reset): from the saved game below, Leave town, so the crew is ashore at (83, 110),
onLand 1; the stub calls `CapturedByEnemy()` at Port Royale, and both builds place the party at (83, 111).
Fixed: onLand 0, initState 0, the voyage starts on board at fine (21377, 14272) and reaches (83, 112) after 43 frames.
Unfixed: still on foot at (83, 110), fine (21429, 14202). Screenshots: fix116_escape_on_foot_fixed / _unfixed.

**Last ship lost in port** (the arrivedByShip reset): the saved game, loaded in Port Royale after sailing in; the
engine is on the town square (83, 110), fine (21431, 14204), arrivedByShip 1. The stub calls `RemoveShip(0, 0, 1)`:
imprisoned in Port Royale, then apprentice captain (fix116_sunk_in_port_prison); then Leave town. Fixed: initState 0,
arrivedByShip 0, the voyage starts on board at fine (21376, 14272) = (83, 111) and sails south. Unfixed: initState 2,
arrivedByShip 1, the voyage resumes on the town square with the crew on foot. Screenshots: fix116_sunk_in_port_fixed /
_unfixed.

**Castaway at sea** (`RemoveShip(0, 0, 0)`), the same in both builds: "With your last ship gone, you are washed ashore
on an uncharted island …" (fix116_castaway_window). PlaceCastawayOnIsland does not move the party (1.14), so initState
stays 2 and the voyage resumes where the ship sank: fixed (83, 116), unfixed (140, 114). That is also gParty's
position, since the engine writes mapX / mapY into gParty every frame. Screenshots: fix116_castaway_fixed / _unfixed.

**Normal resumes (regression):** both builds were put at (83, 111) (initState 0 and gVoyageResume 0 poked) and sailed
north into Port Royale (arrival after 50 frames, fine (21431, 14204) in both).
* Into a town and out again: Sail into the harbor → town menu → Save game (SaveGame.PIR, 2,111 bytes) → Leave town.
  Both builds resume at fine (21431, 14206), (83, 110), the crew on foot beside the moored ship
  (fix116_town_leave_fixed).
* Loading a saved game: reboot → continue a saved game → "Incognito in Port Royale (1660) / Apprentice; 200 gold
  pieces"; loaded state initState 2, gVoyageResume 1, fine (21431, 14204). Leave town: both builds resume at fine
  (21431, 14204), (83, 110), onLand 1 (fix116_loaded_leave_fixed).

**Verdict:** works. A placement by PlacePartyNextToTown now carries into the next voyage, on board, after a prison
escape at sea or ashore and after the last ship is lost in port; saved games, town visits and castaways resume as
before. With 1.16 fixed, the dropped 1.14 search would now take effect, and put the ship in the (81, 79) inlet that
has no exit by sea, so 1.14 stays dropped.

---------------------------------------------------------------------------------------------------

## FIX_BUGS test with corrupted data (2.2, 2.7)

The shipped files never trigger 2.2 or 2.7, so this test used corrupted copies of APIRATES.REZ. Each copy ran in the
unfixed build (`noprot`), the first fixed build (`noprot_fixed`, 24 Nov 09:39) and the repaired fixed build (see 2.7).

### Method
* **Emulator:** as in the FIX_BUGS test. Each build ran from its own folder mounted as C:, holding the noprot
  PIRATES.PRG, the build's PIRATES.DAT, the original XPIRATES.REZ, BPIRATES.REZ and HALL_O_F.AME, and the corrupted
  APIRATES.REZ. The machine has 4 MB (phystop 0x400000); the text base is 0x13036 in all three builds.
* **Route:** main menu → start a new career → "No, thanks" → English → Return, Return → Apprentice → fencing → one
  "Click to continue". The first intro picture is Anim 55 (HEAD, at (80, 72)). RunIntroScript reads 'Data' 0 (the
  intro scripts; attributes 0x24, preload + purgeable).
* **Rebuilt files:** a small REZ writer puts the data at offset 0x10, pads each resource to an even length and puts
  the map after the data unless noted. The unchanged data rebuilt this way ran normally in all builds (control).
* **Pictures:** Anim 55 was re-packed with a literal-only LZW encoder (every byte one code, the code widths as the
  decoder expects). Every crafted picture was checked against `mpslzw.py` / `anim.py` and decompresses to under
  32,000 bytes, the size of the offscreen buffer the LZW output goes to.
* **Crash analysis:** TOS's post-mortem dump at 0x380 (magic 0x12345678, D0–A7, vector at 0x3C4, exception frame at
  0x3CC).

### 2.2 Resource and map lengths — **works**

| Case | Corruption | Unfixed | Fixed |
|---|---|---|---|
| a | 'Data' 0 (268 bytes) padded with zeros to 0x8100 bytes | count (int)0x8100 → 0xFFFF8100: reads from 0x555A to the end of the file, 128,459 bytes into a 33,024-byte block (a 95,435-byte heap overrun). Wrong intro text ("Impressed by your knowledge, the smugglers elect you Captain…" instead of "Young and poor…"), a stray "a few" box, no picture | normal intro, HEAD picture |
| b | 'Data' 0 padded to 0x10040 bytes (low word 0x40) | 0x40 bytes read, the rest uninitialised; "start a new career" → bus error in GetCStr+20 (access 0, A0 = 0), back to the desktop | normal |
| c | map (0x13ED bytes) padded to 0x10400 bytes (low word 0x400) | 0x400 bytes of the map read, the reference lists uninitialised: black screen, the title is never reached, the game's text segment in RAM is zeroed. A second run hung the emulator during start-up | normal |
| d | map in front of the data (mapOffset 0x10), padded to 0x8100 bytes | reads to the end of the file, a 112,436-byte overrun of the map block; address error in LoadPreloadResource+12 (access 0x51B7F) during OpenResFile, back to the desktop before the title | normal |
| e | as a / b, plus the master pointer of 'Data' 0 set to 0 at the main menu (a simulated purge), so RunIntroScript reloads it through LoadResource | crash (bus error in GetCStr+20); not isolated, since the preload already misreads | LoadResource reallocates the handle (0x53074 → 0x5DE08 for a, 0x65D48 for b) and reads all 0x8100 / 0x10040 bytes, identical to the file; normal intro |

Cases a–d gave the same result in both fixed builds. Screenshots (left fixed, right unfixed):
[fix22_data_overrun](images_runtime/fix22_data_overrun.png) (case a, the first intro text),
[fix22_data_short](images_runtime/fix22_data_short.png) (case b, after the first "Click to continue"),
[fix22_map_short](images_runtime/fix22_map_short.png) and [fix22_map_overrun](images_runtime/fix22_map_overrun.png)
(cases c and d, 25 s after the start).

### 2.7 Picture buffers — **works after a repair**

The repair: in the first fixed build, LoadAnimPicture returned early when a picture failed to decode, but
gAnimGroupCount was already set and a NULL entry sat in gAnimFrames, so the next animation step called
CopyBitsLow(NULL): a bus error at address 0. The fixed build now leaves through a `fail:` label that sets
gAnimGroupCount to 0 (picture.c, `#if FIX_BUGS`; the default build still matches).

Anim 55's own five groups use 11,346 of the 24,400-byte picture buffer.

| Case | Corruption | Unfixed | First fixed build | Repaired |
|---|---|---|---|---|
| w | 6th group, one frame 384 × 2 (planeBytes 48 > 40), plane 3 = 0x55 | plane 3 overwrites rowOut / bm (−0x114 / −0x110(A6)); gAnimFrames[15] = 0x55555555 → address error in CopyBitsLow+40 (A3 = 0x55555555) | frame rejected, but the group stays animated with gAnimFrames[15] = 0 → bus error in CopyBitsLow+40 (access 0) | gAnimGroupCount 0, the picture is not drawn, the intro goes on |
| b | 6th group, 4 frames of 144 × 112 (8,078 bytes each) | gAnimBufNext 0x565C6, 19,258 bytes past the end; frames at 0x5071C (partly), 0x526AA and 0x54638 lie beyond the buffer (0x4BB3C–0x51A8C) and overwrite the APIRATES.REZ map after it (gResFileList 0x51A94, `next` = 0xFFFFFFFF) → address error in GetResource+20 | NULL for the 2nd frame (used 19,424, free 4,976), then a bus error at NULL | rejected, no crash |
| n | 6th group, one frame 320 × 210 (33,600 bytes) | size −31,922: gAnimBufNext moves back from 0x4E78E to 0x46ADC (free 44,976); the pixels run 20,560 bytes past the buffer into the map (`next` = 0x0000FFFF) → address error in GetResource+20 | 33,614 refused (used stays 11,346), then a bus error at NULL | rejected, no crash |
| s | 6th group with a 255-character script ('a' × 254 + 'b') | 255 bytes copied, NUL at script[255]: gAnimGroups[6].x / y = 0x6161 / 0x6200 | script cut to 251 + NUL, gAnimGroups[6] untouched | same |
| t | 30 groups, the last with the 255-character script | the spill runs past gAnimGroups: gSpriteLoadedFrames (0x3FEE2) = 61 61 62 00 | — | unchanged; script 251 |

In s and t both builds look the same on screen. Only the last group's spill survives (the next header overwrites the
others), which is why case t needs all 30 groups. Screenshots (left repaired, middle first fixed build, right
unfixed): [fix27_wide_frame](images_runtime/fix27_wide_frame.png),
[fix27_buffer_full](images_runtime/fix27_buffer_full.png),
[fix27_negative_size](images_runtime/fix27_negative_size.png); [fix27_long_script](images_runtime/fix27_long_script.png)
is case t, left fixed, right unfixed.

**Not tested:** AllocAnimBuffer's "never allocated" branch (it needs a failed NewPtr at start-up), and
LZW_Decompress / MidiSend3 (assembly, not fixed).

---------------------------------------------------------------------------------------------------

## FIX_BUGS test of 1.17 (land-battle damage in 32 bits) — **works**

Builds `noprot` (unfixed) and `noprot_fixed` with fix 1.17, each from its own folder mounted as C:; text base 0x13036.
LandBattleStep 0x18CF2 / 0x18DC0, gLandUnits 0x40E7A / 0x410CA, XbiosRandom 0x2F2A4 / 0x2F4EC (unfixed / fixed).

**Set-up:** a stub in ShowPartyStatus (Check information (150, 180) → Party status (130, 59)) sets gPartyLocation 1,
puts the party beside the town, calls SetupCoastalBattle(blk, 0) on a 256-byte stack block, pokes gLandUnits[1..7]
(unit 4 at unit 1 + (16, 0): melee, distance 31; unused units flags 0) and calls LandBattle(blk). For identical rolls
in both builds XbiosRandom was patched to `move.l #K,d0; rts`. The mouse stays at (160, 100), so the selected unit
does not move. Trace breakpoints at the roll (`divu.w d3,d0`: D3 = the range; 0x1956C / 0x1967C) and after the
morale store (0x19602 / 0x19736) dump the shooter, the block (+0x1E r, +0x5C distance, +0x64 power, +0x68 the hit
unit) and gLandUnits. About 210 hits were recorded; every one matches its own build's formula.

**Same roll in both builds** (r = 300 forced): pirate unit 1, 999 men, morale 79, muskets 12; defender unit 4,
infantry, 999 men, morale 16; distance 31, clear terrain.

| Build | Shot | Power | Range | r | Men before → after | Morale before → after |
|---|---|---|---|---|---|---|
| fixed | P → D | 986 | 1018 | 300 | 999 → 742 | 16 → **0** |
| fixed | D → P | 27 | 28 | 20 | 999 → 988 | 79 → 77 |
| fixed | P → D | 950 | 981 | 300 | 742 → 518 | 3 → 0 |
| unfixed | P → D | 986 | 1018 | 300 | 999 → 848 | 16 → **48** |
| unfixed | D → P | 540 | 557 | 300 | 999 → 848 | 79 → **111** |
| unfixed | P → D | **1176** | **−899** (64637) | 300 | 848 → 697 | 51 → 89 |
| unfixed | D → P | 775 | 800 | 300 | 848 → 697 | 111 → 149 |
| unfixed | P → D | 390 | 403 | 300 | 395 → 244 | 147 → **255** |

In the fixed build the 0-morale rule then removes 1/8 of the men (999 − 151 = 848 → 742). In four random seeds the
fixed build's morale never rose and power stayed below 1024; in the unfixed build random hits raised morale
(16 → 59, 79 → 116), and one hit with a negative range rolled r = 61904 (−3632 as a word): **793 → 999 men**.

**Power ≥ 1024 directly:** defender cavalry, 300 men, morale 79 (power about 1170), against 50 pirates, morale 16.

| Build | Power | Range | r | Pirate men before → after | Morale before → after |
|---|---|---|---|---|---|
| fixed (4 seeds) | 1144–1172 | 1181–1210 | 241–1201 | 50 → 0 every time | 19 → 0 |
| unfixed | 1176 | −899 (64637) | 33087 (−32449) | **50 → 999** | 19 → 43 |
| unfixed | 1180 | −895 (64641) | 53113 (−12423) | **50 → 999** | 19 → 36 |
| unfixed | 1172 | −903 (64633) | 12432 | 50 → 0 | 19 → 0 |

In the same unfixed run the pirates then hit with r = 256 exactly: the defenders went 298 → 169 men, morale 79 →
**255** (256 · 128 = 0x8000).

**Regression:** with small units (40 pirates against 50 defenders, morale 79) and forced rolls K = 1000 and 12345,
all 12 + 7 hits are identical in both builds. A normal battle (crew 40, SetupCoastalBattle's own units, about 7,200
VBLs) gave 15 / 13 hits, each matching its build's formula. Over all runs, 187 hits had r < 256 and power < 1024; for
each, the 16-bit and the 32-bit formula give the same result.

**Notes:** the 0x7FFF cap cannot be reached in play (999 men, morale 255, cavalry and water give a range of about
26,293). A morale past the CSt#25 table shows a blank label, not stray text. Morale 255 lasts only until the next
recovery step clamps it to 79, about 2 battle frames later.

Screenshots (left fixed, right unfixed): [fix117_morale_rises](images_runtime/fix117_morale_rises.png) (r = 300,
after the first exchange: fixed 988 men "Strong" against 742 "Panic"; unfixed both 848, the defenders "Firm" at
morale 48, the pirates' label blank at 111), [fix117_men_gain](images_runtime/fix117_men_gain.png) (the cavalry case:
0 against 999 pirates); [fix117_blank_morale_unfixed](images_runtime/fix117_blank_morale_unfixed.png) (unfixed only:
both morale labels blank).

---------------------------------------------------------------------------------------------------

## Exploit tests (25 Nov)

Three exploits that the strategy guide (`docs/strategy.md` 11) had from the code only, run in the original game.
Pokes set up the situation; the part under test ran through the game's own menus, battles and screens.

### Bug 1.6, dividing the party — **works, as a gold and crew exploit**

Build: `source/build/noprot` (unfixed) through fx.py; new 1660 career at St. Kitts. Set-up pokes: 4 sloops
(fleetPoints 16), crew 32; at the sea travel menu `gDay` = 209 (last day of the month), `gDiscontent` = 13.

* **A natural route.** "Take sun sight" costs a day and runs AdvanceDays inside the travel menu. At a month change
  with morale ≤ −4 that brings a mutiny (a third of the crew leaves, the mutineer duel) and returns to the same menu
  with 22 men on 4 sloops: `CheckCrewAndHold` only runs between voyage steps, so nothing enforces 8 men per ship
  ([ex_divide_menu_after_mutiny](images_runtime/ex_divide_menu_after_mutiny.png)).
* **The split** ("Divide party", sloops 2-4 left behind): the party left behind is the one with the wrapped crew,
  a fleet that stays where it is; the player's party gets the full capacity of its ships as crew, and the gold split
  divides by the 16-bit crew sum, which wraps back to the old crew:

  | | Before | Player's party | Left behind |
  |---|---|---|---|
  | Crew | 22 | **96** (a sloop's capacity) | 65,462 (shown −74) |
  | gold10 | 138 | **48,265** (482,650 gold) | 17,409 |
  | Food | 13 t | 15 t | 254 t |

  The player's gold is `(G − G·(c + 65536 − j)/c) mod 65536` (G gold10, c crew before, j capacity kept): anything
  from 0 to 655,350 gold, shown on the trade screen before the player commits
  ([ex_divide_trade_screen](images_runtime/ex_divide_trade_screen.png)).
* **Rejoining at once** wraps crew and gold back exactly (22 men, gold10 138); the 254 t of food left behind are
  offered back (141 t taken, free). The next voyage step then asks to abandon ships.
* **Never rejoining:** the party left behind starves at the first daily food tick and disappears with its 3 sloops;
  the player keeps 96 men and 482,650 gold. A plunder division in St. Kitts then ran normally (share 4,020 per man,
  "quite happy", your share 24,130, fame −5 → 8).
* **Risks:** with under 1 t of food the player's food byte wraps to 255 t; if the holds cannot take it, the trade
  screen loops on "We don't have enough room" for ever (a soft-lock, [ex_divide_food_softlock](images_runtime/ex_divide_food_softlock.png)).
  Rejoining after the player's party lost men the same day gives 65,472 men; attacking a town with them showed
  "We have −88 men", the assault was fought with −88 and lost ([ex_divide_assault_minus88](images_runtime/ex_divide_assault_minus88.png)).
  A save written while divided keeps the wrapped party (not loaded back).
* **Not possible:** the oversized party cannot attack a town overland; it cannot move, and DivideParty only runs at
  sea.
* **New:** bug 1.18 (the mutiny duel at a voyage step replaces the voyage event), seen twice.

### Quirk 3.4, free crew from a capture — **works, small**

Original disks, states `capture_menu` and `boarding`.

* **Base case** (poked crew 10, 3 sloops): the prize went to slot 3, crew 10 → **24** (8 × 3), one ship short of the
  new fleet: the game then asked which ship to abandon.
* **Full fleet** (poked crew 10, 8 sloops): the 9-ship list showed the Frigate last; letting it go gave crew 10 →
  **64**, the fleet unchanged ([ex_capture_fullfleet_list](images_runtime/ex_capture_fullfleet_list.png)). Repeated
  after a second, real boarding: 59 → 64. The spare slot keeps the last prize; nothing reads it but CaptureShip.
* **Loot over the hold:** a prize with 231 t of food and 28 guns on a 120-ton hold; the loop cut food to 183 and
  goods to 0, the cannon stayed at 14 pairs, 190 tons in all ([ex_capture_loot_over_hold](images_runtime/ex_capture_loot_over_hold.png)).
  Nothing breaks: TradeLoop enforces the player's own hold.
* **New:** quirk 3.10, the trade screen drops an odd cannon (5 → 4 at the plunder screen).
* In real play the other ships keep 8 men each, so the top-up gives at most 8 men, and outside a full fleet a ship is
  abandoned anyway.

### The treasure galleon met again — **works**

Original disk A, state `townmenu`. Set-up pokes: the party at Havana's square, `gCurrentCityIndex` = 12, `gDay` 181,
`gTreasureFleetTown` = 12, `gTreasureFleetRoutePos` = 11, `gTownAlert` = 0; for each capture an easy win (enemy crew
216 → 8, enemy moved 200 units away; in the melee oppX → 40).

| | Day | Alert | Distance | Havana prosperity | Gold |
|---|---|---|---|---|---|
| 1 | 197 | 0 | 9 | 195 → 185 | 23,240 |
| 2 | 199 | 10 | 4 | 185 → 175 | 17,290 |
| 3 | 219 | 0 | 11 | 185 → 175 | 12,650 |

Each time `gEncounterShip` = Main+0x18C, "Galleon, 24 guns, 216 men" ([ex_fleet_galleon_sighted](images_runtime/ex_fleet_galleon_sighted.png),
[ex_fleet_encounter2_battle](images_runtime/ex_fleet_encounter2_battle.png), [ex_fleet_capture3_plunder](images_runtime/ex_fleet_capture3_plunder.png)).
A capture at sea leaves `gTreasureFleetTown` and `gTreasureFleetRoutePos` alone (only `SackTown` clears them). The
limits are the town alert (the galleon needs rnd(24) > alert; a battle under 12 squares from the town adds 24 − 2 ×
distance; the alert resets when another town becomes the nearest) and the fleet's stay of one or two months. Each
capture: Spain −1, fame +1, England +1 (at war with Spain), the town's prosperity −10 if under 12 squares. The log
gets "Captured a Spanish galleon", not LOG_FLEET_CAPTURED. The silver train has no counterpart.

## The loader in C (25 Nov)

`source/build/ccode/PIRATES.PRG` and `source/build/noprot_ccode/PIRATES.PRG` were built with `mwcbuild.py prg --c-code
[--no-protection]`. They were run in Hatari from a folder mounted as C:, with the REZ files. The protected runs had
the original disk A (STX) in drive A for the disk check. No pokes were used.

* **The protected C loader with the original PIRATES.DAT.** The loader is resident: all 79 of its relocation-free
  16-byte text chunks are found in RAM. The main menu appears
  ([prgc_protected_menu](images_runtime/prgc_protected_menu.png)). At 5, 15 and 30 seconds, the 14 vectors are
  exactly the values the original loader leaves:
  * bus error 0x10 = 0x50697261 ("Pira");
  * trap #0 0x80 = 0x5420636F;
  * traps #3–#12 = 0x70797269 … 0x6F667477;
  * trap #15 0xBC = 0x6172652F;
  * the trace vector 0x24 = 0, because the disk check clears it before check B.

  Every piece already ends in an odd byte, so setting bit 0 changes none of them. A new career went through the
  title (`VerifyLoaderVectors_A`), the intro, the quiz (`VerifyLoaderVectors_B`) and the duel for the ship. RAM was
  not wiped, and the vectors were unchanged at the end
  ([prgc_protected_after_quiz](images_runtime/prgc_protected_after_quiz.png): the duel was lost, which is the
  scripted clicks, not the loader).
* **The checks bite.** The unprotected loader with the original game gives a black screen within 5 seconds, and RAM
  from 0x800 reads as zeros.
* **RestoreVectors.** With MWC's `STRIP.PRG` as a stand-in PIRATES.DAT (it exits at once), all 14 vectors after the
  loader exits are TOS's own (0x04FC0B0A … 0x2FFC0B0A). This holds for the original loader, the C loader, and
  `STRIP.PRG` run with no loader.
* **The Line-A hide.** Line-A's base is at 0x2ADC (TOS 1.04). `M_HID_CNT` (base − 598) is 1 after the original
  loader, after the C loader, and after the unprotected C loader.
* **The full C build.** The unprotected C loader with `noprot_ccode/PIRATES.DAT` and no disk: the menu, then a new
  career to Port Royale ([prgc_allc_port_royale](images_runtime/prgc_allc_port_royale.png)). The vectors stay TOS's
  throughout.

## FIX_BUGS test of 1.18 and 3.10 (25 Nov)

`source/build/noprot_fixed` against `source/build/noprot`, both through fx.py with the same steps (a new career, the
first town, then the set-up below). Both fixes are under `#if FIX_BUGS`.

**3.10, the odd cannon.** Poked `gParty.cannon` = 5 in the first town, then "Trade with a merchant" and "Continue"
without trading.

| Build | Cannon shown | Cannon after |
|---|---|---|
| fixed | 5 ([fix310_fixed_merchant](images_runtime/fix310_fixed_merchant.png)) | 5 |
| unfixed | 4 | 4 |

**1.18, the mutiny duel.** Set-up pokes, as in the exploit test of 1.6: 4 sloops (fleetPoints 16, ships 1 1 1 1),
crew 32; then at sea, at the travel menu, `gDay` = 209 (the last day of the month) and `gDiscontent` = 13. "Continue
travels", then a click ends the voyage step (event 0, the travel menu); the month changes, so the mutiny comes:
crew 32 → 22, the duel against the mutineer is lost (no input).

| Build | Engine code after the duel | `gVoyageState.eventCode` | Next screen | Fleet |
|---|---|---|---|---|
| fixed | 3 | 0 | the travel menu ([fix118_fixed_menu_after_duel](images_runtime/fix118_fixed_menu_after_duel.png)) | 4 sloops, fleetPoints 16, cannon 8 |
| unfixed | 3 | 0 | "With a jarring crash…" ([fix118_unfixed_reef](images_runtime/fix118_unfixed_reef.png)) | ships 3, fleetPoints 14, cannon 8 → 7, gold 1,380 → 1,210, food 13 → 12 |

In both, the duel itself is unchanged: "disgraced in personal combat", the reputation penalty, crew 22. The unfixed
ship list still holds four entries after RemoveShip, as seen in the exploit test.

The default build stays byte-identical, and `fixed`, `noprot_fixed` and `noprot_ccode_fixed` link.

