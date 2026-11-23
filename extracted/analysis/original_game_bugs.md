# Pirates! (Atari ST) — bugs and quirks of the original game

Every original-game bug and quirk established in this project, in one list. Each entry was re-checked for this file
against the decompile (`decompiled/PIRATES_DAT.c`) and, where marked, the assembly (`decompiled/PIRATES_DAT.lst`,
or Ghidra's listing).

**How sure:** **[run]** reproduced in the Hatari emulator (`runtime_verification.md`); **[asm]** confirmed in the assembly; **[dec]** confirmed in the decompile; **[L]** the mechanism is
confirmed, but the effect in play is inferred. "Where" names the documentation that discusses the entry
(`mwc_library.md` sections are quoted by their headings).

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
* **Where:** game_rules.md 1.2; mwc_library.md "SackTown and TradeScreen", "UI library, formatting, heap and libc
  locals" (DrawTradeScreen).

### 1.2 Completing a mission lowers the governor's attitude — `0x1366E Missions` [dec]
* **What:** when a mission is reached, MissionReached (0x19A22) sets `type = −type`. On the report back the code does
  `fromTown.attitude += gMission.type`, with type still negative.
* **Effect:** the governor town's attitude drops by 1..4 (the mission type) instead of rising; the reputation +1 works.
  A failed mission also gives attitude −1, so success and failure both hurt the attitude.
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
* **Where:** mwc_library.md "Land battle, melee, voyage, sun sight and calendar locals".

### 1.4 Villains avoid towns with a large garrison — `0x12332 MoveVillains`, 0x12464 [asm]
* **What:** the score term `(gold1000 − soldiers10) / 8` is computed with `sub.w; lsr.w #3`. When soldiers10 >
  gold1000 the difference is negative, the logical shift makes it about 8,190, and the score falls below the start
  value −999.
* **Effect:** a town whose garrison (in tens) exceeds its gold (in thousands) can never be chosen as a villain's next
  town; the intended preference for well-guarded towns is reversed for the best-guarded ones.
* **Where:** mwc_library.md "MoveVillains and the villain trail".

### 1.5 villainPresent stays set after the evil Spaniard is beaten or flees — `0x10DD0 CheckEvilSpaniardInTown` [dec]
* **What:** when you meet a villain in town, his `town` becomes `Random() % gTownCount` before the duel, but the old
  town's `City.villainPresent` is not cleared. Only MoveVillains (for the town a villain leaves) and
  InitNewCareerRandomState clear it.
* **Effect:** that town keeps +128 defenders in a land fight, and no villain can move there, for the rest of the
  career (unless a villain later leaves it through MoveVillains, which cannot happen since none can enter).
* **Where:** mwc_library.md "CheckEvilSpaniardInTown, InquireAboutVillains and gNameListSel", "Villain fields";
  land_and_melee.md B.2 (the 128·villainPresent defenders).

### 1.6 Dividing the party wraps the crew and the food — `0x147E4 DivideParty`, 0x14912 / 0x14A64 [asm]
* **What:** `gParty.crew −= 8 × ships` is an unchecked `sub.w` (0x14912), and `gParty.foodTons −= party food` an
  unchecked `sub.b` (0x14A64).
* **Effect:** with fewer than 8 crew per departing ship the crew wraps to about 65,000; the capacity test then moves
  "the excess" to the land party, which has about 65,536 + crew − capacity men while the parties are apart.
  RejoinParty's word add wraps the total back. Without enough food the food byte wraps to about 255 tons.
* **Where:** mwc_library.md "DivideParty and RejoinParty".

### 1.7 A fort landing costs fame — `0x1E424 SeaBattle`, 0x1E832–0x1E858 [asm]
* **What:** outcome 5 runs `if (fort == 0 && Boarding(...)) → capture; else gTownAlert += 16, gFame −= 2`. Against a
  fort, outcome 5 is the successful landing, but it takes the "failed boarding" branch.
* **Effect:** each landing after a fort battle costs 2 fame and adds 16 town alert before the assault even starts
  [L: unintended is an inference; the code is certain].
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
* **Where:** mwc_library.md "Mac Toolbox types" (DrawWrappedLines), "AskFamilyName, SaveFileSelector, SaveReply".

### 1.10 CopyBitsLow never shields the cursor around the source — `0x2ED68 CopyBitsLow`, 0x2ED7A [asm]
* **What:** to choose which rectangle to shield, it compares the low word of `src` (a `BitMap *`) with the high word
  of `gCursorScreen` (a pixel address, 0x381DA). They never match, so the destination rectangle is always shielded.
* **Effect:** none visible: SaveScreenBits, the one caller that copies from the screen, hides the cursor itself.
* **Where:** mwc_library.md "Mac Toolbox types" (CopyBitsLow).

### 1.11 Every career starts in "January" — `0x1861A AdvanceDays` [dec] [run]
* **What:** a new career sets `gDay` (rnd(150) + 65, or the setup's day) but never `gMonth`. Only AdvanceDays writes
  `gMonth` (= gDay / 30), and only when a month boundary is crossed, so until then `gMonth` reads 0 (January).
* **Effect:** for the first weeks the merchant prices use the January factor ×2 (7 / 6 / 6 instead of 5 / 4 / 4 at
  gDay 171), a voyage started then gets wind strength 3 (4 storms), and the treasure-fleet / silver-train month
  checks see January. Seen in the emulator: gDay = 171 with gMonth = 0.
* **Where:** game_rules.md names table and 1.1; runtime_verification.md.

### 1.12 The crew's share overflows 16 bits — `0x10296 DividePlunder` [run]
* **What:** the share `amount` is a 16-bit int: int(0.8 · gold10 / crew + 0.5) above 32767 saturates to 0x8000.
* **Effect:** gold10 65000 with a crew of 1 gives a share of 52000, shown as "327680 gold"; sqrt of the negative
  value makes the crew "angry", and there is no fame gain. Needs a very large hoard per man.
* **Where:** game_rules.md 2.2; runtime_verification.md.

### 1.13 Fame wraps at the plunder division — `0x10296 DividePlunder`, `0x1919E ResetParty` [run]
* **What:** `gFame = (gFame + int(sqrt(share)) + 1) / 2` is stored into a signed byte without a clamp.
* **Effect:** fame 120 with gold10 30000 and crew 1 gives (120 + 154 + 1) / 2 = 137, stored as −119. ResetParty then
  sets the new crew to fame + 16 = −53 (it only checks for 0).
* **Where:** game_rules.md 2.2; runtime_verification.md.

## 2. Latent bugs

### 2.1 Save-file description lengths are not checked — `0x25710 ReadSaveFileInfo`, `0x24876 ReadSaveHeader` [dec]
* **What:** both read the description length word from the file and then `read(fh, desc, descLen)` into a 120-byte
  (ReadSaveFileInfo) or 256-byte (ReadSaveHeader) stack buffer, unchecked. ReadSaveFileInfo then copies line 1 up to
  the first CR into the 45-byte `line1` without a bound; a description without a CR leaves descLen = 0, so
  `descLen − 1 ≠ 0` gives a line-2 count of −2 and the 16-bit loop copies 65,534 bytes. ReadSaveHeader does not
  check the 'mPir' tag either.
* **Effect:** only foreign or corrupt .PIR files trigger it (the game's own descriptions are short and contain a CR):
  they overwrite `line2`, the list links and the stack, and can crash the load dialog.
* **Where:** mwc_library.md "File dialogs, disk prompts, critical-error handler", "Career setup, intro, log, Hall of
  Fame and save / load locals".

### 2.2 Resource lengths are cut to 16 bits — `0x28A0A LoadResource`, `0x28B36 LoadPreloadResource`, `0x285C6 OpenResFile` [dec]
* **What:** the 4-byte length in front of the resource data is read into a long `Size`, but `read()` (MWC: 16-bit
  `int` count) gets only its low word. OpenResFile likewise allocates `mapLength` but reads only its low 16 bits.
* **Effect:** a resource (or map) over 65,535 bytes would be read short. It never triggers with the shipped files:
  walking the data areas of APIRATES.REZ (373 resources) and BPIRATES.REZ (144) gives a largest resource of 15,451 bytes
  [checked against the files].
* **Where:** mwc_library.md "Leftover fixes", "Remaining struct fields" (ResHeader).

### 2.3 NearestTown returns garbage for an empty list — `0x1788E NearestTown` [dec]
* **What:** `best` is not initialised; with `count == 0` the loop never runs and the function returns stack garbage.
* **Effect:** none in a normal game, since the callers pass gTownCount (> 0).
* **Where:** mwc_library.md "Land battle, melee, voyage, sun sight and calendar locals", "Pointer types and indirect
  jumps".

### 2.4 CapturedByEnemy's home-town test uses `<=` — `0x216E0 CapturedByEnemy` [dec] [run]
* **What:** the party counts as "at home" when `town nation == gCityNation && gCurrentCityIndex <= gTownCount`.
  Index gTownCount is not a town but the first Florida Channel waypoint (cityCount − 2 = gTownCount).
* **Effect:** only if gCurrentCityIndex could be that waypoint would the escaped party be placed next to it; normal
  play does not produce that index [L]. Reproduced by poking the index (gTownCount = 39 in the 1660 career; record
  39 is the Florida Channel waypoint at (67, 51)): "You are imprisoned in Florida Channel", and the party is moved
  from (83, 117) to (67, 50). Index 40 takes the "away" branch as documented.
* **Where:** mwc_library.md "Town, governor, tavern and retirement locals" (CapturedByEnemy).

### 2.5 AddTreasureMapPiece ORs in an unset register — `0x192B8 AddTreasureMapPiece`, 0x1939E [asm]
* **What:** when site 0 already has all 5 pieces, the random-piece loop is skipped and `pieces |= D6` runs with D6
  never set in this function (the caller's value).
* **Effect:** none: TavernMapSeller only offers a piece while `pieces != 0x1F`.
* **Where:** mwc_library.md "Duel, AddTreasureMapPiece and HiddenSite".

### 2.6 Flagship crew can go negative — `0x2AAB6 InitBattleShips` [dec] [run]
* **What:** `playerCrew = min(crew + 8 − 8·shipCount, (type + 2)·32)` has no lower bound; `playerGuns` then uses
  `playerCrew >> 2` with a logical shift.
* **Effect:** with fewer than 8 men per ship besides the flagship (possible after desertion or mutiny) the battle
  starts with zero or negative flagship crew and the gun limit from the crew does not apply; a boarding uses that
  value as menP. Run time, crew 10 with 3 sloops: "We have −6 men and 8 cannon ready for battle", battle block crew
  0xFFFA (−6) and guns 8 (the crew limit is skipped), and the boarding starts with menP −6 ("Shaken", playerPoints 8).
  The first crew-roll loss clamps menP to 1.
* **Where:** sea_battle.md 4.

### 2.7 Unchecked buffers in the picture and sound code [dec]
* `0x23F68 AllocAnimBuffer`: a bump allocator; `gAnimBufFree` is decremented but never read, so blocks beyond the
  24,400-byte buffer overrun the NewPtr block. AllocBitmap's NULL check can only fire if InitAnimBuffer's NewPtr failed.
* `0x23E3E ParseAnimGroupHeader`: the Pascal script length (up to 255) is not checked against the 252-byte `script`
  buffer (the longest script in the data is 42).
* `0x23CCA DecodePackBitsPlanarBitmap`: `planeRows[4][40]` limits pictures to 320 pixels wide, unchecked; a full
  picture buffer is not detected.
* `0x303A0 LZW_Decompress`: the output is unbounded, and the first code after a (re)start adds an entry whose prefix
  is the uninitialised previous code.
* `0x2E47A MidiSend3`: copies 3 bytes into the 30-byte MIDI ring with no overflow check.
* **Effect:** none with the game's own data.
* **Where:** mwc_library.md "Mac Toolbox types" (picture buffer, animation groups), "ShowTitlePicture" (LoadAnimPicture
  details), "MIDI output driver".

## 3. Quirks

### 3.1 The sea-battle AI reads a fourth, garbage range row — `0x298BE SeaBattleStep`, 0x2A0E2–0x2A1C2 [asm]
* **What:** the AI's range row is `((d + d/4) >> 12)` in 16-bit unsigned arithmetic, with `d = range − 8·(frames &
  0x7F)`, evaluated when `frames & 0x3F == 0`. On every second evaluation d = range − 512; below 512 it wraps and
  gives row 3, so Main +0xD1…+0xEB (bytes that are not a table) are read as the stance.
* **Effect:** at close range the enemy's stance every 128 frames is whatever those bytes say.
* **Where:** open_data.md (Main +0x080 / +0x0D1); game_data.md; sea_battle.md 6; game_rules.md 3.5.

### 3.2 Defenders are fast on water — `0x15CC8 LandBattleStep` [dec]
* **What:** the move speed is `2·(9 / (u + 2))` with `u = effect + 1`, and `u &= 3` for defenders, so water (effect 3,
  u = 4) becomes u = 0: speed 8 instead of 2.
* **Effect:** defenders cross water faster than clear ground. They are drawn as a BOAT there, so this may be intended.
* **Where:** land_and_melee.md B.1; game_rules.md 3.7.

### 3.3 Missions of type 5 are rolled and dropped — `0x1366E Missions` [dec]
* **What:** `type = rnd(5) + 1`, but an offer needs `type != 5` (and `type ≤ rep >> 2`, attitude ≥ 0).
* **Effect:** one visit in five that qualifies offers nothing.
* **Where:** mwc_library.md "Town, governor, tavern and retirement locals", "Mission fields".

### 3.4 CaptureShip's free crew and unreduced cannon — `0x1DE5A CaptureShip` [dec]
* After storing the new ship in slot k, `if (crew < 8·k) crew = 8·k` tops the crew up for free.
* To fit the hold it reduces only food, goods and cargo2 in turn; the cannon entry (guns / 2, counted at half its
  value) is never reduced.
* **Where:** mwc_library.md "Sea battle, encounter and capture locals"; game_rules.md 3.8.

### 3.5 GovernorsDaughter re-enables the plunder division — `0x13192 GovernorsDaughter`, 0x13566 [asm]
* **What:** when she agrees to gather information, `andi.l #0xF7,gVisitFlags` clears VF_NO_DIVIDE.
* **Effect:** after sneaking into town, winning her as an informant makes "Divide up the plunder" available again.
* **Where:** mwc_library.md "Sea-battle panel layout and the visit flags".

### 3.6 Villain creation does not mark the start town — `0x12C0C LostRelativeNews` [dec]
* **What:** a new villain's `town` is set, but that town's `City.villainPresent` is not; only MoveVillains sets it.
* **Effect:** until his first move, that town lacks the +128 land-fight defenders (CheckEvilSpaniardInTown still finds
  him through `town`).
* **Where:** mwc_library.md "Villain fields".

### 3.7 "A few" uses the reduced distance — `0x1C040 SailingMasterAdvice` [dec]
* **What:** a minor axis below half the major one is zeroed first (pure N/S/E/W), and the "a few" test `|dx| + |dy| < 31`
  runs afterwards.
* **Effect:** the distance word can say "a few" for a town that is farther away diagonally.
* **Where:** mwc_library.md "Town, governor, tavern and retirement locals".

### 3.8 "%d0" prints "0", not "00" — `0x271C0 ExpandFormatArgs` [dec]
* **What:** `%d` / `%u` with value 0 followed by a literal '0' deletes the conversion; a NULL `%s` / `%h` argument is
  deleted too.
* **Effect:** gold shown as tens ("%d0") prints "0" for nothing, which reads correctly.
* **Where:** mwc_library.md "UI library, formatting, heap and libc locals", "Pointer types and indirect jumps".

### 3.9 Smaller ones
* **CStr 281** (DividePlunder) [run]: the text reads "As captain (journeyman) of the the party" (doubled "the").
* **SaveGameDialog** 0x243AA [dec]: `AddLogEntry(0x1B)` before WriteSaveGame and `gLogCount--` after, so the
  "game saved" entry exists only in the file. mwc_library.md "Career setup, … save / load locals".
* **OpenResFileWithDiskPrompt** [dec]: the prompt names `gDiskNames[fileIndex]` (2 = the boot disk) while the file
  searched is `gResFileNames[2 → 0]`. Same section.
* **ShowShipsLog** [dec]: `word` is 8 bytes; the header and captain names run into `entryText`, which is dead at
  those points. Same section.
* **SackTown** [dec]: `loot[4]` gets a `rnd(prosperity)` roll in the loop over 1..4 and is then overwritten with
  `forts · 6` (a wasted random number). mwc_library.md "Town, governor, …".
* **TavernRecruit** [dec]: returns 1 even when the offer is declined. Same section.
* **InquireAboutVillains** [dec]: sets bit 7 on a reported trail entry; every reader masks with `& 0x3F`.
  mwc_library.md "MoveVillains and the villain trail".
* **DrawShipDamage** 0x1ECB8 [asm]: the enemy's damage line is drawn only if the player's level is < 4; at ≥ 4 the
  player has sunk anyway. sea_battle.md 3.
* **InitBattleShips** [asm]: the flagship damage is taken as `ships[0] & 0xF8` but written back as `& 0xF0`; bit 3 of
  a ship byte is never set, so nothing changes. sea_battle.md 4.
* **SeaBattleStep** [asm]: on odd frames the steering code leaves one word on the A4 soft stack; A4 is reset at the
  top of every frame (`bra 0x298D4`), so it is harmless. sea_battle.md 3.
* **Right-click sails** [dec]: the sail input is read only on even frames, and a right click is a three-call pulse
  (up, up, down, `GetSteeringInput` 0x17E5C). Raising sail always works; lowering it works only when the click lands
  on an even frame, about half the time. sea_battle.md 5.
* **RemoveShip** [dec]: shifts `ships[index + 1]` down for index < 8 and so reads `ships[8]`, which is
  `gParty.spareShip`; by design. mwc_library.md "Sea battle, encounter and capture locals".
* **RunIntroScript** [dec]: HUnlock twice before HPurge. mwc_library.md "Career setup, …".
* **DrawNumberPadded**: only the low byte of the width word is used, so |width| ≤ 127. mwc_library.md "UI library, …".
* **FillRectLow / InvertRectLow**: top / bottom are not swapped when reversed, and 160-byte lines are assumed whatever
  the bitmap's rowBytes. mwc_library.md "Mac Toolbox types".
* **GetSteeringInput** [dec]: `heading` is pushed only in mode 2; the one-argument callers leave it as stack garbage,
  unused in those modes. mwc_library.md "Leftover fixes".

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
