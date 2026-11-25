# Pirates! (Atari ST) — bugs and quirks of the original game

Every original-game bug and quirk established in this project, in one list. Each entry was re-checked for this file
against the decompile (`decompiled/PIRATES_DAT.c`) and, where marked, the assembly (`decompiled/PIRATES_DAT.lst`,
or Ghidra's listing).

**How sure:** **[run]** reproduced in the Hatari emulator (`runtime_verification.md`); **[asm]** confirmed in the assembly; **[dec]** confirmed in the decompile; **[L]** the mechanism is
confirmed, but the effect in play is inferred. "Where" names the documentation that discusses the entry
(`mwc_library.md` sections are quoted by their headings). **FIX_BUGS:** says what the rebuild's `FIX_BUGS 1` switch
(`source/dat/src/pirates.h`) does about the entry.

Groups:
1. **Real bugs**: wrong behaviour that a normal game can reach.
2. **Latent bugs**: wrong code that a normal game does not (or cannot) reach; it needs foreign or corrupt files,
   or a state the rest of the game prevents.
3. **Quirks**: odd but harmless or arguably intended behaviour.
4. **Dead code and unused data.**

---------------------------------------------------------------------------------------------------------

## 1. Real bugs

### 1.1 Plundered gold wraps instead of capping — `0x22312 DrawTradeScreen`, 0x2247A [asm] [run]
* **What:** free gold (`TRADE_PLUNDER`, prices[0] = 0) is paid out with `move.w (A0),D0; add.w gParty.gold10,D0`,
  then zero-extended into a long and compared with 0xFFFF (0x2248A). The add is 16-bit, so the sum has already wrapped;
  the cap can never fire (Ghidra removes it as unreachable).
* **Effect:** a sack that takes gold10 past 65,535 (655,350 gold) leaves you with the remainder: you lose 655,360 gold.
* **FIX_BUGS:** the sum is formed in long (`(unsigned long)gParty.gold10 + …`), so the 65,535 cap works; the same wrapping add in TradeScreen's selling path (0x2214E) gets the same fix (trade.c).
* **Where:** game_rules.md 1.2; mwc_library.md "SackTown and TradeScreen", "UI library, formatting, heap and libc
  locals" (DrawTradeScreen).

### 1.2 Completing a mission lowers the governor's attitude — `0x1366E Missions` [dec] [asm]
* **What:** when a mission is reached, MissionReached (0x19A22) sets `type = −type` (0x19AEA `neg.w`). On the report
  back (type ≤ 0, 0x1369E) the code does `fromTown.attitude += gMission.type` with type still negative, an unclamped
  `add.b` (0x13744–0x1374C).
* **Effect:** the governor town's attitude drops by 1..4 (the mission type) instead of rising; the reputation +1 works.
  A failed mission also gives attitude −1, so success and failure both hurt the attitude. Since Missions only offers a
  mission while attitude ≥ 0 (0x1387C `blt`) and a new career starts at 0, a completed mission usually stops that
  governor's missions until something else raises his attitude.
* **FIX_BUGS:** subtracts the (negated) type, so a completed mission raises the attitude by 1..4 (governor.c).
* **Where:** mwc_library.md "Mission fields"; game_rules.md 4.5.

### 1.3 PlacePartyNextToTown tries the wrong squares — `0x151F8 PlacePartyNextToTown` [dec] [run]
* **What:** the candidates are changed cumulatively: (x, y − 1), (x, y + 1), then (x − 1, y + 2) and (x + 1, y + 2).
  The last two were evidently meant to be (x ∓ 1, y), beside the town. If all four are land it returns 1 and leaves
  gParty where it was.
* **Effect:** after an escape from prison (CapturedByEnemy) the party can be put two rows below the town, or, for a
  town whose only sea is to its left or right, not moved to sea at all (CapturedByEnemy then stores the 1 in
  gVoyageResume). **How often** (GetTerrain replayed on the map data dumped from RAM, 1660 career): 4 of the 39 towns
  are affected. Gibraltar, Martinique and Trinidad put the party two rows below the town although (x − 1, y) is sea;
  Cumaná, with sea only to its left, is not moved at all. Panama gets a sea square only because of the bug. Gran
  Granada, Pto. Príncipe and Villa Hermosa find no square either way. The other 31 have sea directly above or below.
* **FIX_BUGS:** tries (x, y − 1), (x, y + 1), (x − 1, y), (x + 1, y) (travel.c).
* **Where:** mwc_library.md "Land battle, melee, voyage, sun sight and calendar locals".

### 1.4 Villains avoid towns with a large garrison — `0x12332 MoveVillains`, 0x12464 [asm]
* **What:** the score term `(gold1000 − soldiers10) / 8` is computed with `sub.w; lsr.w #3`. When soldiers10 >
  gold1000 the difference is negative, the logical shift makes it about 8,190, and the score falls below the start
  value −999.
* **Effect:** a town whose garrison (in tens) exceeds its gold (in thousands) can never be chosen as a villain's next
  town; the intended preference for well-guarded towns is reversed for the best-guarded ones.
* **FIX_BUGS:** the difference is a signed int, shifted with `asr`, so a garrison larger than the gold raises the score as intended (monthly.c).
* **Where:** mwc_library.md "MoveVillains and the villain trail".

### 1.5 villainPresent stays set after the evil Spaniard is beaten or flees — `0x10DD0 CheckEvilSpaniardInTown` [dec] [asm]
* **What:** when you meet a villain in town, his `town` becomes `Random() % gTownCount` (any town, 0x10E68) before the
  duel; a win only clears `nationPlus1` (0x10E94). Nothing clears the old town's `City.villainPresent` (+0xA) or sets
  it on the new one. The flag is set and cleared only by MoveVillains (0x12538 clears the town left, 0x12550 sets the
  town entered) and cleared by InitNewCareerRandomState. So a town is flagged only if the villain arrived there
  through MoveVillains; creation does not set it (3.6), and neither does an earlier flee.
* **Effect:** if the villain had moved into this town, it keeps +128 defenders in a land fight (0x1CFE6–0x1CFEA) and
  is no MoveVillains target (0x12388). This lasts until a villain that got there another way (created there by
  LostRelativeNews, or fled there from CheckEvilSpaniardInTown, neither of which checks the flag) leaves it through
  MoveVillains, or until a new career.
  * The fled villain's new town is unflagged, so a second villain can move in; the fled villain's next MoveVillains
    step clears that town (trail[0]), which can remove the second villain's valid flag.
  * A rescue (SearchForTreasure) frees all villains without clearing their flags either.
* **FIX_BUGS:** CheckEvilSpaniardInTown clears the town's flag when the villain flees and sets it on the flee town if he got away (town.c); a rescue clears the flag of every town (SearchForTreasure, travel.c). Villain creation (3.6) is unchanged.
* **Where:** mwc_library.md "CheckEvilSpaniardInTown, InquireAboutVillains and gNameListSel", "Villain fields";
  land_and_melee.md B.2 (the 128·villainPresent defenders).

### 1.6 Dividing the party wraps the crew, the gold and the food — `0x147E4 DivideParty`, 0x14912 / 0x14A64 [asm] [run]
* **What:** `gParty.crew −= 8 × ships` is an unchecked `sub.w` (0x14912), and `gParty.foodTons −= party food` an
  unchecked `sub.b` (0x14A64).
* **Effect:** with fewer than 8 crew per ship left behind the player's crew wraps to about 65,000; the capacity test
  then moves "the excess" to the party left behind (a fleet that stays at sea where it is), which gets about
  65,536 + crew − capacity men, and the player's party keeps the full capacity of its ships as crew. The gold split
  divides by the crew sum as a 16-bit word, which wraps back to the old crew, so the player's gold becomes
  `(G − G·(c + 65536 − j)/c) mod 65536` gold10 (anything up to 655,350 gold). RejoinParty's word adds wrap crew and
  gold back exactly. Without enough food the player's food byte wraps to about 255 tons; if the holds cannot take
  it, the trade screen loops on "We don't have enough room" for ever.
* **Reproduced** (runtime_verification.md "Exploit tests"): 22 men on 4 sloops, three left behind: the player kept
  96 men and 482,650 gold; the party left behind (65,462 men, shown −74) starved at the next daily food tick. A player
  reaches this without pokes: a sun sight in the travel menu advances a day, and a mutiny at the month change leaves
  fewer than 8 men per ship while the menu is still open (`CheckCrewAndHold` only runs between voyage steps).
* **FIX_BUGS:** DivideParty does nothing unless the crew can man every ship (8 men each), and the departing party
  takes at most the food there is (travel.c). An earlier fix that kept crew − 1 men back was dropped after the
  emulator test: it left the main party with 1 man, which loses its last ship on the next voyage step. [run]
* **Where:** mwc_library.md "DivideParty and RejoinParty".

### 1.7 A fort landing costs fame — `0x1E424 SeaBattle`, 0x1E832–0x1E858 [asm]
* **What:** outcome 5 runs `if (fort == 0 && Boarding(...)) → capture; else gTownAlert += 16, gFame −= 2`. Against a
  fort, outcome 5 is the successful landing, but it takes the "failed boarding" branch.
* **Effect:** each landing after a fort battle costs 2 fame and adds 16 town alert before the assault even starts
  [L: unintended is an inference; the code is certain].
* **FIX_BUGS:** against a fort, outcome 5 skips the failed-boarding penalty; the landing follows as before (seabtl.c).
* **Where:** sea_battle.md 9.

### 1.8 (withdrawn) The title overlay is shown after all — `0x1D630 ShowTitlePicture`, 0x1D838 [asm] [run]
* **Not a bug.** This entry used to say that the overlay row loop counts with `overlay.bounds.top` itself, so the
  final DissolveCopy gets top 200 and copies nothing. That was a decompiler artefact: the loop loads the field into
  D7 (0x1D838 `move.w -0x38(A6),D7`), counts D7 to 200 (0x1D852 `addq.w #1,D7`) and never writes the field back.
  Ghidra merges D7 with the field and still prints `overlay.bounds.top = overlay.bounds.top + 1` (a comment at
  0x1D838 now warns about this, `FixTitleOverlayRow.java`).
* **Run time:** the final DissolveCopy 0x2FB0E gets 144, 123 .. 319, 199, and the credits block and "732.02" dissolve
  onto the title screen (`images_runtime/rt2_title_*.png`).
* The number is kept so that the later entries keep theirs.

### 1.9 DrawWrappedLines gets three of its four arguments — `AskFamilyName` 0x1B8FC, `AlertBox` 0x26416 [asm] [run]
* **What:** both push `lineCount`, `text`, `box` (10 bytes, `adda.w #10,SP`); `firstChoice` is read from whatever
  word lies above on the caller's stack.
* **Effect:** harmless as long as that stray word does not mark a line as a choice to be greyed out
  (gDisabledChoices). At run time the stray word is 0x0000 in AlertBox and 0x0003 in AskFamilyName, and
  gDisabledChoices is 0 at both calls (it is set only for a menu and cleared after it), so nothing changes. With
  gDisabledChoices poked to 5 inside an alert, lines 0 and 2 of the alert were drawn grey; AskFamilyName's 3 is past
  its 2 lines and could not grey anything.
* **FIX_BUGS:** both calls pass lineCount as firstChoice, i.e. no choice lines (newgame.c, filesel.c).
* **Where:** mwc_library.md "Mac Toolbox types" (DrawWrappedLines), "AskFamilyName, SaveFileSelector, SaveReply".

### 1.10 CopyBitsLow never shields the cursor around the source — `0x2ED68 CopyBitsLow`, 0x2ED7A [asm] [run]
* **What:** to choose which rectangle to shield, it compares the low word of `src` (a `BitMap *`) with the high word
  of `gCursorScreen` (a pixel address, 0x381DA). They never match, so the destination rectangle is always shielded.
* **Effect:** none visible: SaveScreenBits, the one caller that copies from the screen, hides the cursor itself.
* **FIX_BUGS:** with C_CODE only (CopyBitsLow is in gfxprim.s, which the assembler cannot make conditional):
  gfxprim.c shields the source rectangle too when `src->baseAddr == gCursorScreen`. Tested with a copy from under a
  shown cursor: the C copy has no cursor in it, the assembly's has [run].
* **Where:** mwc_library.md "Mac Toolbox types" (CopyBitsLow).

### 1.11 Every career starts in "January" — `0x1861A AdvanceDays` [dec] [run]
* **What:** a new career sets `gDay` (rnd(150) + 65, or the setup's day) but never `gMonth`. Only AdvanceDays writes
  `gMonth` (= gDay / 30), and only when a month boundary is crossed, so until then `gMonth` reads 0 (January).
* **Effect:** for the first weeks the merchant prices use the January factor ×2 (7 / 6 / 6 instead of 5 / 4 / 4 at
  gDay 171), a voyage started then gets wind strength 3 (4 storms), and the treasure-fleet / silver-train month
  checks see January. Seen in the emulator: gDay = 171 with gMonth = 0.
* **FIX_BUGS:** RestoreStateAfterLoad sets `gMonth = gDay / 30`; it runs for a new career, a famous expedition and a loaded game, so a loaded game (gMonth is not saved) gets the right month too (career.c).
* **Where:** game_rules.md names table and 1.1; runtime_verification.md.

### 1.12 The crew's share overflows 16 bits — `0x10296 DividePlunder` [run]
* **What:** the share `amount` is a 16-bit int: int(0.8 · gold10 / crew + 0.5) above 32767 saturates to 0x8000.
* **Effect:** gold10 65000 with a crew of 1 gives a share of 52000, shown as "327680 gold"; sqrt of the negative
  value makes the crew "angry", and there is no fame gain. Needs a very large hoard per man.
* **FIX_BUGS:** the share is formed as a double and capped at 32,767 (shown as 327,670 gold), so the mood and the fame use the capped value (town.c).
* **Where:** game_rules.md 2.2; runtime_verification.md.

### 1.13 Fame wraps at the plunder division — `0x10296 DividePlunder`, `0x1919E ResetParty` [run]
* **What:** `gFame = (gFame + int(sqrt(share)) + 1) / 2` is stored into a signed byte without a clamp.
* **Effect:** fame 120 with gold10 30000 and crew 1 gives (120 + 154 + 1) / 2 = 137, stored as −119. ResetParty then
  sets the new crew to fame + 16 = −53 (it only checks for 0).
* **FIX_BUGS:** the new fame is capped at 127 (town.c), and ResetParty gives at least one man for any fame below −15 (career.c).
* **Where:** game_rules.md 2.2; runtime_verification.md.

### 1.14 PlaceCastawayOnIsland never moves the party — `0x1509C PlaceCastawayOnIsland` [asm]
* **What:** the offsets are written `y = py + (i & 1) ? -d : d` without parentheses, which is
  `(py + (i & 1)) ? -d : d`: 0x150D0–0x150E8 (`andi.w #1; add.w py; beq`) gives y = −2(i + 1) whenever
  py + (i & 1) ≠ 0, so always for a real party. x is computed the same way (0x15100–0x15118) and from the outer index
  i (`move.w D7,D0` at 0x15100, D7 = i) instead of j (D6). x is then negative, `x < 6` (0x1511C) skips every
  candidate, and the function returns without moving the party. Intended: y = py ± 2(i + 1) and x = px ± 2(j + 1),
  alternating, for a sea point with land on all four sides (and y − 2x ≤ 64).
* **Effect:** after the last ship is lost at sea (RemoveShip, CStr 286 "washed ashore on an uncharted island") the new
  ship starts where the old one sank. With the intended search the result would rarely differ: replayed offline on
  `data/terrain.txt`, the map has only two sea points with land on all four sides, (81, 79) and (104, 160), each
  joined to the sea only diagonally; the fixed search reaches (81, 79) from 199 and (104, 160) from 176 of the
  25,302 sea points, and from all others it finds nothing either [L: offline replay, not played].
* **FIX_BUGS:** not fixed. A working search was tried and tested in the emulator: it moves the party to (81, 79)
  from (79, 77), but the next voyage started where the ship sank anyway (1.16, now fixed only for PlacePartyNextToTown), and when forced to start in that
  inlet the ship cannot get out by sea under any of the 64 headings. So the original code stays. [run]
* **Where:** found while rebuilding travel.c (`source/dat/src/travel.c`).

### 1.15 (not a bug) SearchForTreasure's "result" — `0x140E2 SearchForTreasure` [asm]
* **What:** the function has no return statement, so d0 at its exit is whatever its last call left there; Ghidra
  types it `short` and mwc_library.md describes that d0 as "1 if something was found, otherwise
  WaitClickToContinue's result".
* **Callers:** only TravelMenu's "search" case: `jsr 0x140E2; bra 0x13ADC` (0x13CB8), and the loop head at 0x13ADC
  reloads `choice` from −2(A6). Nothing reads the d0.
* **Effect:** none.
* **FIX_BUGS:** nothing to fix: no caller uses the value (travel.c is unchanged here).
* **Where:** mwc_library.md "ShowTreasureMap and SearchForTreasure".

### 1.16 The voyage ignores later changes to the party's position — `VoyageState.initState`, `0x2ADBC MapVoyageEngine` [run]
* **What:** the map engine takes the party's position from gParty only while `gVoyageState.initState` is 0 or 1, and
  sets it to 2 after the first frame. Nothing sets it back: only a new game clears the block, and RESUME_NEW does
  not touch it.
* **Effect:** a position that the code gives the party between voyages is overwritten when the next voyage starts.
  The voyage resumes where it was. This affects PlaceCastawayOnIsland (1.14) and PlacePartyNextToTown after a prison
  escape (1.3; without fix 1.16 the corrected square only lasts until the next voyage).
* **FIX_BUGS:** PlacePartyNextToTown, when it moves the party, also sets `gVoyageState.initState` to RESUME_NEW (0)
  and clears `onLand` and `arrivedByShip` (travel.c). Both callers (RemoveShip in port, CapturedByEnemy) then leave
  `gVoyageResume` at RESUME_NEW, so SailVoyage keeps initState 0 and the map engine starts the next voyage from gParty,
  on board. Everything else is unchanged: a loaded game, leaving a town, a castaway at sea (PlaceCastawayOnIsland never
  moves the party, 1.14, so gParty already holds the place where the ship sank) and a failed placement (which returns
  1, so the voyage resumes) still continue from fineX / fineY. [run]
* **Where:** found in the FIX_BUGS emulator test.

### 1.17 Land-battle damage overflows 16 bits — `0x15CC8 LandBattleStep`, 0x164DC–0x1659A [asm] [run]
* **What:** the hit on a unit is `t = power · 32` (`lsl.w #5`, 0x164E0; halved in cover, doubled in water, quartered
  for a fort), `r = rnd((t + 16) / dist)` (`divs.w` 0x16532, then `divu.w` 0x16542), `men −= r/2 + 1`, and
  `morale −= (r · 128) / men` with `r · 128` as a word (`lsl.w #7; ext.l; divs.w`, 0x1657C–0x16580).
  * For r ≥ 256 the word `r · 128` wraps (256 gives 0x8000), so the morale "loss" is negative: the hit unit's morale
    rises, clamped to 255 (0x16596). CSt#25 has 6 morale words, so a morale of 96 or more indexes past them: the
    panel's morale label stays blank.
  * r ≥ 256 needs `(t + 16) / dist ≥ 257`; in melee (dist 31) that is power ≥ about 249: a pirate unit of about 250+
    men (a crew of about 500+) or a defender cavalry unit of about 64+ men (strength × 4).
  * For power ≥ 1024 (≥ 512 against a unit in water) `t` itself goes negative; the quotient is then used as an
    unsigned divisor, so r can be up to about 65535, and r ≥ 32768 makes `r/2 + 1` negative: the unit gains men,
    clamped to 999.
* **Effect:** with a large crew, a hit makes the enemy unit braver instead of weaker; a braver unit has more power,
  so its own hits soon pass 1024 and can refill the target to 999 men. In the emulator a 999-man pirate unit's hit
  (r = 300) took the defenders' morale from 16 to 48 instead of 0, and a 300-man cavalry unit's hit raised a 50-man
  pirate unit to 999 men. The morale recovers to 79 within a few frames. [run]
* **FIX_BUGS:** LandBattleStep computes the hit in 32 bits (`long power`): `power · 32` no longer wraps, the roll
  range is capped at 0x7FFF (unreachable in play: at most about 26,293), and `r · 128 / men` is a long division
  (landbtl.c). Hits with r < 256 and power < 1024 give the same result as before. [run]
* **Where:** found in the formula audit of land_and_melee.md (B.3) against `source/dat/src/landbtl.c`.

### 1.18 A mutiny duel replaces the voyage event — `0x1C91C SailVoyage`, `0x1861A AdvanceDays`, `0x21254 Duel` [run]
* **What:** SailVoyage runs `MapVoyageEngine`, then `AdvanceDays`, then `VoyageEvent(gEngineResult.code)`. At a
  month change with morale ≤ −4, AdvanceDays runs the mutiny and its duel (`Duel` → `Melee`), which writes its own
  result into `gEngineResult.code` (voyage.c, career.c).
* **Effect:** the voyage event is replaced by the duel's code: a lost duel (3) is handled as a reef ("a jarring
  crash"), a won one would be "Sail ho!", a fled one a food message. Seen twice in the emulator: a lost duel on a
  4-sloop fleet ran RemoveShip with an index past the fleet: shipCount 4 → 3, fleetPoints 16 → 14, an eighth of the
  cargo lost.
* **FIX_BUGS:** SailVoyage passes the engine's own `gVoyageState.eventCode` to VoyageEvent; only the map engine
  writes it, and it is the byte the engine copied into `gEngineResult.code` (voyage.c). Tested in Hatari: after a
  lost mutiny duel the fixed build shows the travel menu with the fleet intact, the unfixed one the reef and a ship
  lost (runtime_verification.md, "FIX_BUGS test of 1.18 and 3.10") [run].
* **Where:** found in the exploit test of 1.6 (runtime_verification.md "Exploit tests").

## 2. Latent bugs

### 2.1 Save-file description lengths are not checked — `0x25710 ReadSaveFileInfo`, `0x24876 ReadSaveHeader` [dec] [asm]
* **What:** both read the description length word and then `read(fh, desc, descLen)` into a 120-byte
  (ReadSaveFileInfo, −0x84(A6), 0x257E4–0x257F8) or 256-byte (ReadSaveHeader, −0x106(A6), 0x248B2–0x248CA) stack
  buffer, unchecked. MWC read sign-extends the count (0x310C0), so a length ≥ 0x8000 reads the rest of the file.
* ReadSaveFileInfo then copies line 1 up to the first CR into the 45-byte heap `line1` (node + 0xF) without a bound.
  With no CR, or with length 0, the counter leaves the line-1 loop as −1 (decrement before the test, 0x25820), the CR
  skip makes it −2, and the line-2 loop copies 65,534 bytes (0x2581E–0x2584E). With a CR, line 2 gets one byte less
  than follows the CR; that is the NUL, which WriteSaveHeader counts in the length.
* ReadSaveHeader does not check the 'mPir' tag.
* **Effect:** only foreign or corrupt .PIR files trigger it (the game's own descriptions are short and contain a CR).
  * A long description overwrites `line2`, the node's prev / next (+0x6A / +0x6E; InsertFileSorted does not always
    rewrite both) and the heap after the 0x74-byte node.
  * A length over 120 / 256 overwrites the stack frame, including descLen itself (so the "ok" compare uses the
    overwritten value); over 132 / 262 it reaches the saved A6 and the return address, and can crash the load dialog.
* **FIX_BUGS:** ReadSaveFileInfo rejects a length outside 0..120 and cuts line 1 / line 2 to their 45 / 46 bytes (filesel.c); ReadSaveHeader checks the tag and rejects a length outside 0..256 (savegame.c).
* **Where:** mwc_library.md "File dialogs, disk prompts, critical-error handler", "Career setup, intro, log, Hall of
  Fame and save / load locals".

### 2.2 Resource lengths are cut to 16 bits — `0x28A0A LoadResource`, `0x28B36 LoadPreloadResource`, `0x285C6 OpenResFile` [dec] [asm]
* **What:** the 4-byte length in front of the resource data is read into a long `Size` and allocated in full, but
  `read()` (MWC: 16-bit `int` count) gets only its low word (0x28BA2, 0x28AA4). OpenResFile likewise allocates
  `mapLength` but reads only its low 16 bits (0x288B6; these words are not encrypted).
* **Effect:** a resource (or map) of 32,768 bytes or more is mishandled. If the low word is ≥ 0x8000, MWC read
  sign-extends the count (0x310C0) and Fread reads to the end of the file, overrunning the block; otherwise (≥ 65,536)
  it is read short. It never triggers with the shipped files:
  walking the data areas of APIRATES.REZ (373 resources) and BPIRATES.REZ (144) gives a largest resource of 15,451 bytes
  [checked against the files].
* **FIX_BUGS:** in the unprotected build only: LoadResource and LoadPreloadResource read the whole length in 16 KB pieces (a new ReadResLong, resource.c), and openres.c's OpenResFile reads the whole map with it. Not fixed with the protection: its OpenResFile is assembly (resprot.s), and resprot.s branches into resource.c (EnsureResFileOpen) and trace.s with fixed displacements, so resource.c must keep its size there. Tested in Hatari with padded resources and maps
  (runtime_verification.md, "FIX_BUGS test with corrupted data"). [run]
* **Where:** mwc_library.md "Leftover fixes", "Remaining struct fields" (ResHeader).

### 2.3 NearestTown returns garbage for an empty list — `0x1788E NearestTown` [dec] [asm]
* **What:** `best` (−2(A6)) is written only inside the loop (0x178FA); with `count ≤ 0` (signed `bge`, 0x178A6) the
  loop never runs and the function returns stack garbage (0x17906).
* **Effect:** none in a normal game: AddTreasureMapPiece and ApplyStartingSetup pass gTownCount, MapEngineNearestTown
  passes VoyageState.townCount (set from gTownCount), and gTownCount is > 0.
* **FIX_BUGS:** `best` starts at 0, so an empty list returns town 0 (steer.c).
* **Where:** mwc_library.md "Land battle, melee, voyage, sun sight and calendar locals", "Pointer types and indirect
  jumps".

### 2.4 CapturedByEnemy's home-town test uses `<=` — `0x216E0 CapturedByEnemy` [dec] [run]
* **What:** the party counts as "at home" when `town nation == gCityNation && gCurrentCityIndex <= gTownCount`.
  Index gTownCount is not a town but the first Florida Channel waypoint (cityCount − 2 = gTownCount).
* **Effect:** only if gCurrentCityIndex could be that waypoint would the escaped party be placed next to it; normal
  play does not produce that index [L]. Reproduced by poking the index (gTownCount = 39 in the 1660 career; record
  39 is the Florida Channel waypoint at (67, 51)): "You are imprisoned in Florida Channel", and the party is moved
  from (83, 117) to (67, 50). Index 40 takes the "away" branch as documented.
* **FIX_BUGS:** the test is `gCurrentCityIndex >= gTownCount` (melee.c).
* **Where:** mwc_library.md "Town, governor, tavern and retirement locals" (CapturedByEnemy).

### 2.5 AddTreasureMapPiece ORs in an unset register — `0x192B8 AddTreasureMapPiece`, 0x1939E [asm]
* **What:** when site 0 already has all 5 pieces, the random-piece loop is skipped and `pieces |= D6` runs with D6
  never set in this function (the caller's value).
* **Effect:** none: TavernMapSeller only offers a piece while `pieces != 0x1F`.
* **FIX_BUGS:** `piece` starts at 0, so a complete map stays as it is (career.c).
* **Where:** mwc_library.md "Duel, AddTreasureMapPiece and HiddenSite".

### 2.6 Flagship crew can go negative — `0x2AAB6 InitBattleShips` [dec] [run]
* **What:** `playerCrew = min(crew + 8 − 8·shipCount, (type + 2)·32)` has no lower bound; `playerGuns` then uses
  `playerCrew >> 2` with a logical shift.
* **Effect:** with fewer than 8 men per ship besides the flagship (possible after desertion or mutiny) the battle
  starts with zero or negative flagship crew and the gun limit from the crew does not apply; a boarding uses that
  value as menP. Run time, crew 10 with 3 sloops: "We have −6 men and 8 cannon ready for battle", battle block crew
  0xFFFA (−6) and guns 8 (the crew limit is skipped), and the boarding starts with menP −6 ("Shaken", playerPoints 8).
  The first crew-roll loss clamps menP to 1.
* **FIX_BUGS:** with C_CODE only (InitBattleShips is in seaeng.s): seaeng.c keeps at least one man on the flagship
  (none only when the party has no crew), so its gun limit applies; StartSeaBattle's menu (seabtl.c) shows the same
  number. Tested in Hatari with crew 10 and 3 sloops: crew 1, guns 0, the rest elsewhere, the written-back totals
  unchanged; without FIX_BUGS the C reproduces crew −6 and 8 guns [run].
* **Where:** sea_battle.md 4.

### 2.7 Unchecked buffers in the picture and sound code [dec] [asm]
* `0x23F68 AllocAnimBuffer`: a bump allocator; `gAnimBufFree` (0x3B086) is decremented (0x23F88) but never read, so
  blocks beyond the 24,400-byte buffer overrun the NewPtr block. AllocBitmap's NULL check can only fire if
  InitAnimBuffer's NewPtr failed. AllocBitmap also cuts the size to a signed word (`muls.w` + `ext.l`, 0x23FB0), so a
  bitmap over 32,767 bytes gets a negative size.
* `0x23E3E ParseAnimGroupHeader`: the Pascal script length (up to 255) is not checked against the 252-byte `script`
  (+0x40 of the 0x13C-byte AnimGroup). It copies len + 1 bytes when len is even and writes the NUL at script[len]
  (0x23ECC–0x23EFE), so up to 4 bytes spill into the next group's x / y. The longest script in the data is 42.
* `0x23CCA DecodePackBitsPlanarBitmap`: `planeRows[4][40]` (−0x1B4(A6)) limits pictures to 320 pixels wide, unchecked
  (0x23D32–0x23DCA); plane 3 then runs into rowOut, bm and the input window. A full picture buffer is not detected.
* `0x303A0 LZW_Decompress`: the output is unbounded (0x3042A), and the maximum code width (src[1], 0x30462) is not
  checked against the 2048-entry tables; over 11, prefix writes into suffix and suffix past 0x39B5A (the MWC
  console-read buffer). The first code after a start adds an entry whose prefix is the uninitialised previous code
  (0x30438); after a restart it is the previous round's last code.
* `0x2E47A MidiSend3`: copies 3 bytes into the 30-byte MIDI ring without comparing the tail with the head
  (0x2E48C–0x2E49E). The index wraps at 30, so nothing is written outside the ring, but with more than 29 bytes
  pending the tail overtakes the head and queued messages are lost.
* **Effect:** none with the game's own data. The MIDI loss depends on timing, not data [L].
* **FIX_BUGS:** the C parts are fixed (picture.c): AllocAnimBuffer returns NULL when the buffer is full (or was never allocated) and AllocBitmap passes the size as a long; ParseAnimGroupHeader cuts the script to 251 bytes and the NUL; DecodePackBitsPlanarBitmap rejects a picture wider than 320 pixels; LoadAnimPicture sets gAnimGroupCount to 0 when a picture fails to decode (without that, the half-loaded groups kept animating with a NULL frame: a bus error in CopyBitsLow, found in the emulator test). Tested in Hatari with crafted pictures (runtime_verification.md, "FIX_BUGS test with corrupted data") [run]. With C_CODE also the assembly parts: lzw.c stops a stream whose code width passes 11 bits, does not use an uninitialised previous code, bounds its string stack and its output (LZW_DecodeMax; LoadAnimPicture passes 32,000 bytes, ShowTitlePicture TITLE_SIZE), each returning −1 [run: valid data decodes the same, the title into 32,000 bytes fails without writing beyond]; mididigi.c drops a MIDI message that does not fit the ring whole [run: 20 messages back to back, none queued lost].
* **Where:** mwc_library.md "Mac Toolbox types" (picture buffer, animation groups), "ShowTitlePicture" (LoadAnimPicture
  details), "MIDI output driver".

### 2.8 Munger never advances after a partial match — `0x28272 Munger` [asm]
* **What:** the search scans for the first pattern byte (0x282BE–0x282D6), then compares the rest. On a mismatch after
  a partial match, 0x28310–0x2831E (`bcs 0x282be`) branches back with A3 unchanged, the first byte matches again at
  0x282C6, and the compare repeats for ever.
* **Trigger:** ExpandFormatArgs 0x271C0 is the only caller (0x27230, 0x273B8). Its four callers (FormatHandle,
  FormatCString, ShowCStrMenuFormatted, ShowCStrWindowFormatted) copy the format into `dst`, and each conversion calls
  `Munger(dst, pos, "%x", 2, text, len)` with `pos` past the text inserted by the previous one (0x283C6). So text from
  an argument is never searched again, and "%%" (table entry 0, 0x2742E) is safe. The only '%' that can lie between
  `pos` and the conversion being searched for is one the formatter skipped: an unknown `%x`, which the default entry
  of the table at 0x31FDC (0x271D4) passes over without a Munger call. A format with an unknown `%x` followed later by
  any known conversion (%c %d %h %l %n %s %u %%) therefore hangs.
* **Effect:** none seen; whether any game text contains an unknown `%x` before another conversion is not checked [L].
* **FIX_BUGS:** after a partial match the search goes on at the next byte, and a pattern cut off by the end of the data is no match (toolutil.c).
* **Where:** mwc_library.md "UI library, formatting, heap and libc locals" (Format expansion).

## 3. Quirks

### 3.1 The sea-battle AI reads a fourth, garbage range row — `0x298BE SeaBattleStep`, 0x2A0E2–0x2A1C2 [asm]
* **What:** the AI's range row is `((d + d/4) >> 12)` in 16-bit unsigned arithmetic, with `d = range − 8·(frames &
  0x7F)`, evaluated when `frames & 0x3F == 0`. On every second evaluation d = range − 512; below 512 it wraps and
  gives row 3, so Main +0xD1…+0xEB (bytes that are not a table) are read as the stance.
* **Effect:** at close range the enemy's stance every 128 frames is whatever those bytes say.
* **Intended?** No: a real row 3 needs a range of at least 9,831, but over 8,000 already ends the battle, so the
  wrap is the only way there, and the bytes read are leftover data. Only ranges 500–511 on one evaluation in two
  are affected (below 500 the same frame sets contact). Left as it is, like the other quirks.
* **Where:** open_data.md (Main +0x080 / +0x0D1); game_data.md; sea_battle.md 6; game_rules.md 3.5.

### 3.2 Defenders are fast on water — `0x15CC8 LandBattleStep`, 0x15EE4–0x15F02 [dec] [asm]
* **What:** the move speed is `2·(9 / (u + 2))` with `u = effect + 1`, and `u &= 3` for defenders (units 4..7), so
  water (effect 3, u = 4) becomes u = 0: speed 8 instead of 2. Clear ground (effect 0) gives 6, plus 4 for cavalry.
* **Effect:** defenders cross water at speed 8, faster than any terrain except clear ground for cavalry (10). They are
  drawn as a BOAT there, so this may be intended.
* **Where:** land_and_melee.md B.1; game_rules.md 3.7.

### 3.3 Missions of type 5 are rolled and dropped — `0x1366E Missions`, 0x13776 / 0x13868 [dec] [asm]
* **What:** `type = rnd(5) + 1`, but an offer needs `type != 5` (and `type ≤ rep >> 2`, attitude ≥ 0). Type 5 also
  goes through the target search before it is dropped.
* **Effect:** with reputation ≥ 20 and attitude ≥ 0, one visit in five offers nothing; at lower reputation type 5 is
  rejected by the reputation test as well.
* **Where:** mwc_library.md "Town, governor, tavern and retirement locals", "Mission fields".

### 3.4 CaptureShip's free crew and unreduced cannon — `0x1DE5A CaptureShip`, 0x1E068–0x1E078, 0x1E2C4–0x1E32A [dec] [asm]
* After storing the new ship in slot k (0..8), `if (crew < 8·k) crew = 8·k` tops the crew up for free. With a full
  fleet the menu lists 9 ships; letting the prize itself go (k = 8) writes it into ships[8] = spareShip, the fleet
  points net to 0, and the crew is still topped up to 64 [run]. The top-up reaches 8 × the old ship count, one ship
  short of the new fleet, so outside the full-fleet case a ship is abandoned anyway; in real play (8 men stay on
  each other ship) it gives at most 8 men per capture.
* To fit the hold it reduces only food, goods and cargo2 in turn; the cannon entry (guns / 2, counted at half its
  value) is never reduced. The loop counts down once per pass whether or not an entry could be reduced, so the total
  can stay above the capacity [run: 231 t of food and 28 guns on a 120-ton prize left 183 t and all 28 guns].
* **Where:** mwc_library.md "Sea battle, encounter and capture locals"; game_rules.md 3.8; runtime_verification.md
  "Exploit tests".

### 3.5 GovernorsDaughter re-enables the plunder division — `0x13192 GovernorsDaughter`, 0x13566 [asm]
* **What:** when she agrees to gather information, `andi.l #0xF7,gVisitFlags` clears VF_NO_DIVIDE.
* **Effect:** after sneaking into town, winning her as an informant makes "Divide up the plunder" available again.
* **Where:** mwc_library.md "Sea-battle panel layout and the visit flags".

### 3.6 Villain creation does not mark the start town — `0x12C0C LostRelativeNews`, 0x12D10–0x12D18 [dec] [asm]
* **What:** a new villain's `town` is set, but that town's `City.villainPresent` is not; only MoveVillains sets it
  (`lea 0x39bde` occurs only there, 0x12544 / 0x1255C).
* **Effect:** until his first move, that town lacks the +128 land-fight defenders (CheckEvilSpaniardInTown still finds
  him through `town`).
* **Where:** mwc_library.md "Villain fields".

### 3.7 "A few" uses the reduced distance — `0x1C040 SailingMasterAdvice`, 0x1C22C / 0x1C25A / 0x1C2F6 [dec] [asm]
* **What:** a minor axis with `2·minor < major` is zeroed first (pure N/S/E/W), and the "a few" test `|dx| + |dy| < 31`
  runs afterwards. The nearest-town choice before it uses the unreduced |dx| + |dy|.
* **Effect:** a town up to 44 squares away (e.g. dx 30, dy 14) can be called "a few".
* **Where:** mwc_library.md "Town, governor, tavern and retirement locals".

### 3.8 "%d0" prints "0", not "00" — `0x271C0 ExpandFormatArgs`, 0x27274–0x2728C / 0x272D4–0x272EC [dec] [asm]
* **What:** `%d` / `%u` with value 0 followed by a literal '0' deletes the conversion (Munger with ptr2 = −1 and
  len2 = 0); a NULL `%s` / `%h` argument is deleted too.
* **Effect:** gold shown as tens ("%d0") prints "0" for nothing, which reads correctly.
* **Where:** mwc_library.md "UI library, formatting, heap and libc locals", "Pointer types and indirect jumps".

### 3.9 Smaller ones
* **CStr 281** (DividePlunder) [run]: the text reads "As captain (journeyman) of the the party" (doubled "the").
* **SaveGameDialog** 0x243AA [dec] [asm]: `AddLogEntry(0x1B)` before WriteSaveGame and `gLogCount--` after
  (0x244B4–0x244D2), so the "game saved" entry exists only in the file. With a full log (64), AddLogEntry first drops
  the oldest 32 entries, so after the save memory holds 32 entries and the file 33; that compaction would have
  happened at the next entry anyway. mwc_library.md "Career setup, … save / load locals".
* **OpenResFileWithDiskPrompt** [dec] [asm] 0x2663C / 0x26762: the prompt names `gDiskNames[fileIndex]` (2 = the boot
  disk) while the file searched is `gResFileNames[2 → 0]`. Same section.
* **ShowShipsLog** [dec] [asm] 0x18802 / 0x188EE: `word` is 8 bytes; the header and captain names run into
  `entryText`, which is dead at those points. Same section.
* **SackTown** [dec] [asm] 0x159F6 / 0x15CA0: `loot[4]` gets a `rnd(prosperity)` roll in the loop over 1..4 and is
  then overwritten with `forts · 6` (a wasted random number). mwc_library.md "Town, governor, …".
* **TavernRecruit** [dec] [asm] 0x21EF4: returns 1 even when the offer is declined; the only caller (0x22046)
  ignores it. Same section.
* **InquireAboutVillains** 0x190C0 [dec] [asm]: sets bit 7 on the reported entry; when the villain is in that town,
  the entry is `villain.town` (+3) itself. Trail readers mask with `& 0x3F`, but MoveVillains 0x1235C takes `town`
  unmasked as its default best town while 0x1250E compares `town & 0x3F` with it. So a month without a candidate
  becomes a "move" to the same town: the trail gets a duplicate, `town` keeps bit 7, and villainPresent is cleared and
  set on that town; this repeats until a real move [L: reasoning from the code, not run].
  mwc_library.md "MoveVillains and the villain trail".
* **DrawShipDamage** 0x1ECB8 [asm]: the enemy's damage line is drawn only if the player's level is < 4; at ≥ 4 the
  player has sunk anyway. sea_battle.md 3.
* **InitBattleShips** [asm]: the flagship damage is taken as `ships[0] & 0xF8` but written back as `& 0xF0`; bit 3 of
  a ship byte is never set, so nothing changes. sea_battle.md 4.
* **SeaBattleStep** [asm]: on odd frames the steering code leaves one word on the A4 soft stack; A4 is reset at the
  top of every frame (`bra 0x298D4`), so it is harmless. sea_battle.md 3.
* **Right-click sails** [dec] [asm] 0x29978, 0x29998–0x299C8: the sail input is read only on even frames (on odd
  frames the top of the A4 stack is the turn word h, and a change would need h == 0 and −h ≠ 0), and a right click is
  a three-call pulse (up, up, down, `GetSteeringInput` 0x17E5C). Raising sail always works; lowering it works only
  when the click lands on an even frame, about half the time. sea_battle.md 5.
* **RemoveShip** [dec] [asm] 0x1961A–0x19634: shifts `ships[index + 1]` down for index < 8 and so reads `ships[8]`,
  which is `gParty.spareShip`; by design. mwc_library.md "Sea battle, encounter and capture locals".
* **RunIntroScript** [dec] [asm] 0x1C000 / 0x1C014: HUnlock twice before HPurge; HUnlock only clears a flag
  (`andi.b #0x7F`), so the second call does nothing. mwc_library.md "Career setup, …".
* **DrawNumberPadded** [asm] 0x2C858: only the low byte of the width word is used, so |width| ≤ 127; −128 (low byte
  0x80) gives no padding, and a width like 200 pads to 56. The pad character comes from the sign of the whole word.
  mwc_library.md "UI library, …".
* **FillRectLow / InvertRectLow** [asm] 0x2E8C6 / 0x2E9EA: only left / right are swapped when reversed; with bottom <
  top it fills |top − bottom| rows downwards from top. 160-byte lines are assumed whatever the bitmap's rowBytes
  (0x2E91E / 0x2EA42). mwc_library.md "Mac Toolbox types".
* **VisitTavern** [dec] 0x22030 (tavern.c): CheckEvilSpaniardInTown is called inside the info seller's re-roll loop,
  once per re-roll; a villain who escaped and was moved to a random town is met again if that is the current town
  [L: from the code, not run].
* **LandBattleStep** [dec] (landbtl.c): gCrew and soldiers10 are written back on every event > 1, including the panel
  events 4 and 5, not only victory or defeat; harmless, since the values are the same.
* **GetSteeringInput** [dec] [asm]: `heading` is pushed only in mode 2 (read only at 0x17F06 / 0x17FCA); the
  one-argument callers leave it as stack garbage, unused in those modes. mwc_library.md "Leftover fixes".

### 3.10 The trade screen drops an odd cannon — `0x22964 TradeLoop` [run]
* TradeLoop handles cannon in pairs (`have = gParty.cannon >> 1`) and stores `gParty.cannon = have × 2` when it closes
  (trade.c), so an odd number of cannon loses one gun at every trade, plunder or division screen. Seen in the
  emulator: 5 → 4 at a plunder screen.
* **FIX_BUGS:** fixed although it is a quirk, since losing a gun is plainly unintended. TradeLoop adds the odd gun
  back when it stores the cannon (`have × 2 + (gParty.cannon & 1)`), and DrawTradeAllValues shows it. The odd gun
  still takes no room in the hold, as everywhere in the game (`cannon >> 1` tons). The other side's odd gun
  (a plundered ship's `guns / 2`) is not offered, as before. Tested in Hatari: 5 cannon through the merchant screen
  stay 5 and are shown as 5; unfixed 5 → 4 [run].

## 4. Dead code and unused data

| Where | What | Doc |
|---|---|---|
| DrawTradeScreen 0x2248A | the gold cap (1.1) | mwc_library.md "Decompile clean-up, round 2" |
| StartSeaBattle | `oldFlagship` (fp−4) stored, never read | "Sea battle, encounter and capture locals" |
| AttackTown | `unused12` set to 0, never read | "ArriveAtTown and DividePlunder locals" area (AttackTown locals) |
| Retire | `unused6` set to 1, never read | "Retire and RetirementReport locals" |
| DrawPictureEx | `height` (121) written, never read | "Leftover fixes" |
| WriteHallOfFame | `seekPos` unused; LoadGameDialog / SaveGameDialog `pt` (GlobalToLocal on an unused Point) | "Career setup, …" |
| gSeaPanelLayout +16..+23 | four entries never read (an older panel layout?) | "Sea-battle panel layout and the visit flags" |
| VoyageState +0x64 / +0x66 | `unused64/66` set to −44 / −88 on a new voyage, saved, never read | "nearestTownDist, gNearestTownDist and unused64/66" |
| gAnimHeaderField2a 0x3A6A4 | written by LoadAnimPicture, never read | "ShowTitlePicture" (LoadAnimPicture) |
| AnimGroup +0x14 | `unused14` cleared, never read | "AnimGroup fields" |
| City.daughter bits 0–1, bit 0x20 | randomised / tested but never set | "City fields" |
| CharSetup +0x29, +0x1D | `pad29`, `unused1D`: 0 in all setups, never read | "Remaining struct fields", "The 'Char' resource" |
| Party +0x0B, +0x0F, +0x11, +0x12 | never accessed | "Party fields" |
| Main +0xEC…+0xF7, +0x1CA…+0x1FF | unused; +0xD1…+0xEB read only by 3.1 | open_data.md |
| ResMap typeListOffset / nameListOffset, ResRefEntry nameOffset, TERec unused10/18 | never read | "Remaining struct fields" |
| Engine blocks | the `unused…` bytes of SeaBattleBlock, LandBattleBlock, MeleeBlock, VoyageState | the four "… the remaining bytes" sections |
| ExpandFormatArgs / RunAnimScript | the `bra` after each switch `jmp` | "Pointer types and indirect jumps" |
