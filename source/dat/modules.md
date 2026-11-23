# PIRATES.DAT: translation-unit map

Addresses are Ghidra addresses (image offset + 0x10000). The game code is 0x10122–0x304D3, between crt0 (0x10000–0x10121) and libm/libc (0x304D4–0x31BCF).

**Result:** 46 modules, 34 C and 12 assembly.
- **Functions:** 374 C functions (101,756 bytes) and 163 assembly routines (30,262 bytes).
- **Confidence of the module starts:** 7 certain, 12 likely, 27 guesses.
- **What the data layout forces:** at least 11 C boundaries. 7 more boundaries come from the switch between C and assembly code. The other boundaries come from content and the call graph.
- **Why the guesses do not hurt:** an unforced boundary does not change a single byte of the image (see "What matters for byte identity"). The rebuild needs any partition that keeps the forced ones.

Files:
- `modules.tsv`: one line per function, with the columns address, name, module (`crt0`, a module number, `libm`, `libc`), C/asm, and a note.
- `probes/`:
  - `layout_probe.py`, `probe2_chararrays.py`, `probe3_align.py`: the toolchain probes, run under Hatari.
  - `mkmodules.py`: the module list. It writes `modules.tsv` and checks every layout rule against the list. It currently reports 0 problems.
  - `forced.py`: derives the forced boundaries from the data alone, with no module list.
  - `ranges.py`: tests each boundary of the list for removal and movement.

## 1. Layout rules (verified with MWC 3.0.5 under Hatari)

Probe 1 (`layout_probe.py`) linked two C modules (`pa.c`, `pb.c`) and one assembly module (`ps.s`) in three orders. Each module had switch tables, pooled doubles, initialised data, literals, statics and commons. Probes 2 and 3 checked char arrays, alignment and the register-save shapes.

| Rule | Probe result |
|---|---|
| `cc` keeps the command-line order for both `.c` and `.s` files | `cc ps.s pb.c pa.c` puts `ps_f` first. The loader's "C first, then asm" was only the order of its own command line. |
| Text order = link order, and so is each data segment | Holds in all three orders |
| **Shared region:** per module, `[.shrd switch tables, in function order][.link double pool, in first-use order]` | T1: PA tables f, g → PA pool 0.8, 0.3 → PB table → PB pool 0.7 → PS `.shrd` → libc. `.link` is appended to the module's segment 3. It is not a separate global segment. |
| The pool is per module and deduplicated | 0.8 is used by `pa_f` and `pa_g` but stored once. Every function that uses a pooled constant is in the same module. |
| Which doubles are pooled | Constants used as an operand (`b * 0.8`, `a + 100.0`, comparisons: `pea Lx; jsr dlmul`) are pooled, even with a zero low long (100.0, and 0.5 = `dv_0_5` in the game). Only an *assigned* constant (`a = -1.0`) is inlined as two `move.l #`. The rule in the brief ("zero low long → inlined") is not the criterion. |
| **Private region:** per module, `[.prvd][.strn]` | PA: `pa_init1`, `pa_init2`, then "PA_S1" "PA_S2". The same holds for an assembly module (`ps_prvd`, then the `.strn` "PS"). |
| String literals | Never pooled. Emitted where they occur, in function order. The strings of a pointer-table initialiser go to `.strn` at the table's definition (probe 2: `tab[] = {"s1","s22"}`). |
| Initialised char arrays | File scope: `.prvd`, **not aligned** (`ca1` "abc", `ca2` "de", `ca3` "f" are back to back). Function-local `static char x[] = "..."`: `.prvd`, emitted when the function is compiled, with **`.even`** in front. |
| Alignment | The 3.0.5 assembler word-aligns `.word`/`.long` itself (probe 3: `int w1` after "de" lands on +8, not +7). Each object's segment is padded to an even size. A pad byte before word data is therefore no module evidence. A pad byte before *char* data means a module end or a function-local static. |
| **BSS:** `.bssd` statics per module, in source order. File-scope and function-local statics are interleaved as declared. | `pa_st1`, (local `pa_st2`), `pa_st3`, then PB's, then PS's `.bssd` |
| **Commons** (uninitialised non-static globals, C or assembly `.comm`) | Allocated by ld after *all* `.bssd`, including the library's. They are **not** in module order: the order is ld's hash bucket order, `sum(name bytes, max 16) % 64` ascending. Probe 1 got `pa_combig_` (0), `pb_com2_` (1), `ps_com_` (32), `both_com_` (42), `zz_com_` (49), `pa_d_` (51), `aa_com_` (63), identical for all three link orders. This matches `hash()`/`docommon()` in the 1.0.4 LD reconstruction (`LD/ld.c`). Inside a bucket the chain is newest-first; that part was not probed. |
| Register saves (probe 2) | 1 register: `move.l Rn,-(a7)` … `move.l (a7)+,Rn`. 2 or more: `movem.l mask,(a7)` … `movem.l (a7),mask`, with the space reserved by `link`. **MWC never emits `movem -(sp)`.** |

Not verified: the order of names inside one hash bucket, and whether `ld` supports a `bsr` across modules (PC-relative relocation).

### Data map of the image

| Range | Contents |
|---|---|
| 0x31BD0–0x373F0 | Game shared region (`.shrd` + `.link` per module) |
| 0x373F0–0x37418 | libc `_getfhtype` switch table and modf constants (40 bytes, as in the test link) |
| 0x37418–0x3741E | crt0 `.prvd`: `errno`, `environ` (`gEnvp`) |
| 0x3741E–0x37BC6 | Game private region (`.prvd` + `.strn` per module) |
| 0x37BC6–0x37C36 | libm 2.1.7 `.prvd` (`_two`, then `log10` polynomials, 0x70 bytes, matching the test link's libm data) |
| 0x37C36–0x37CE4 | libc `.prvd` (`_ctype` … `_iovector`, `_etv_term_jbp`, `_cmdname`) |
| 0x37CE4–0x39B5A | Game `.bssd` (statics of C modules, BSS of assembly modules) |
| 0x39B5A–0x39BAE | libc `.bssd`: `read`'s console line buffer (`gConsoleLine`, 0x54 bytes, the same size as in the test link) |
| 0x39BAE–0x3EFCE | **Commons**, in hash order (about 185 referenced items, 34 at odd addresses) |

## 2. C or assembly

- **C (MWC):** `link a6,#-n`; then nothing, `move.l Rn,-(a7)` (one register) or `movem.l mask,(a7)`. It ends with the matching restore, `unlk a6; rts`. Arguments are pushed as words. Calls are `jsr` absolute, with no `bsr`, no PC-relative addressing, no `dbf`/`tst`/`bset`/`asl`/`scc`/`exg`/`movep`/`movem.w`.

  Two of these do occur in plain C: `tst.w d0` after a load in a switch (`AnimateSprites` 0x2072E), and `dbf` in a structure copy (`TradeScreen` 0x2214E).
- **Assembly:** everything else. Most of it has no frame and passes values in registers. The reliable sign in framed routines is `movem.l …,-(sp)` after `link` (`SeaBattleStep`, `MapVoyageEngine`, `MeleeStep`, `DrawTileString`, `DrawLineLow`, `FillRectLow`, `InvertRectLow`, `DrawText`, `CopyBitsLow`, `DrawMaskedBitmap`, `ReplaceColorInRect`, `LZW_Decompress`, and `OpenResFile`).

  Other framed routines are hand-written by other signs:
  - register arguments (`SetCursorFromHeading`, `PlotPixel`);
  - PC-relative `lea`/`pea` (`InitMouseDriver`, `RemoveMouseDriver`);
  - `movem.w` (`ShowCursor`, `SetCursor`);
  - `dbf` (`TextWidth`, `SaveUnderCursor`, `RestoreUnderCursor`).
- **Classification is per module.** `HideCursor` (0x2F948) would compile from C, but it sits inside the assembly mouse module.
- **Module 34 is C with the protection edited into it.** Its plain functions are MWC output (`ReopenResFile`, `CloseResFileHandles`, `CloseResFiles` … `EnsureResFileOpen`) and are C again. The rest is compiler output edited by hand and stays assembly:
  - the protection code (`OpenResFile` with `movem -(sp)`, `.short`, `bsr`, the 4-byte `ori.b #0,d0` fillers and the encrypted words, `DecryptOpenResFile`, `AfterDiskCheck_WipeProtection`);
  - a 4-byte `bra.w` trampoline at 0x2857C;
  - `ClearTraceVector` (an abs.w store after `jsr SupexecRestOfCaller`);
  - its two variables `gResFileList` (0x32012) and `gKeyDiskRetried` (0x32016) in **`.shrd`**. C would put them in `.prvd`.

  The rebuild keeps the module as six files, in link order: `reopen.c` (ReopenResFile), `tramp.s` (the trampoline), `closeres.c` (CloseResFileHandles), `resprot.s` (OpenResFile … AfterDiskCheck_WipeProtection, plus the `.shrd` data), `resource.c` (CloseResFiles … EnsureResFileOpen) and `trace.s` (ClearTraceVector). The C files have no data of their own, so the split gives the same layout as one module. Two consequences:
  - `CloseResFileHandles` tests the file handle with `tst.w 20(a5)` + `nop` where `fileRef >= 1` compiles to `cmpi.w #1,20(a5)` + `blt.s` (the same 8 bytes). No C form gives that `tst`, so the build applies it as a hand edit (`tools/handedits.py`, `cc -S` then `as`, like filesel.c).
  - The branches between the files (tramp.s → OpenResFile's `diskcheck_retry`, OpenResFile's decoy `ble EnsureResFileOpen`, `bsr ClearTraceVector`) are `.word` with their fixed displacement: `as` resolves a branch only within its own file.

## 3. Module table

The confidence is for the module's **start** boundary:
- **certain:** fixed by the data, or by a change of code style.
- **likely:** the data forces a boundary in a small range, and the content picks the position.
- **guess:** content and call graph only.

Regions: sh = shared, pv = private (prvd | strn), bss = statics. "–" = none.

| # | File (suggested) | First function | Last function | C/asm | sh | pv | bss | Evidence | Conf. |
|---|---|---|---|---|---|---|---|---|---|
| 1 | town.c | ShowTownArrival 0x10122 | ArriveAtTown 0x11294 | C | 31BD0–31C38: switches TownMenu, ArriveAtTown; pool of 8 doubles (DividePlunder, VisitMerchant, ArriveAtTown) | – | 37CE4–37D38 (VisitMerchant's 84-byte picture-variant static; holds the A5 base 0x37D1C) | Directly after crt0. The pool comes after both switch tables, so 10296–11294 share one module. | certain |
| 2 | cityinfo.c | CityInformationScreen 0x11782 | CityListColumnFromX 0x11DF8 | C | – | 3741E–37430 (gCityListColumnX, column table, gCityListNationColors) | – | Forced: town's pool → next switch table, so a boundary is in 0x11782…0x12214. Cluster called from TravelMenu. | likely |
| 3 | monthly.c | TownGrowth 0x11E1E | DrawCaptionBox 0x1280E | C | 31C38–31C4C (TownEvent) | – | – | All called from MonthlyUpdate | guess |
| 4 | governor.c | GovernorWarNews 0x128BE | VisitGovernor 0x139AE | C | – | – | 37D38–37D3C (gTownPortraitVariants, a static shared by Promote, GovernorsDaughter, VisitGovernor: certain they are together) | All called from VisitGovernor | guess |
| 5 | travel.c | TravelMenu 0x13AD2 | PlacePartyNextToTown 0x151F8 | C | 31C4C–31C88 (TravelMenu ×3, SearchForTreasure) | 37430–37450 (gTravelMenuPalette) | – | TravelMenu and its sub-screens | guess |
| 6 | landbtl.c | LandBattle 0x152B4 | LandBattleInitSelection 0x16AA0 | C | 31C88–31C9C | 37450–37464 (land battle sprites/colours) | – | Content | guess |
| 7 | retire.c | Retire 0x16AE0 | PiratePointsAndJob 0x1751C | C | 31C9C–31CDC: pool of 8 doubles | – | – | `dv_20` is used by Retire and PiratePointsAndJob, so 16AE0–1751C share one module. 6.0 and 100.0 are pooled again (module 1 has its own). | guess |
| 8 | steer.c | NearestTown 0x1788E | IsFireButton 0x18208 | C | 31CDC–31D20 (GetSteeringInput ×2) | 37464–374B4 (gRightClickPulse, gSteerKeys) | – | Forced: retire's pool → steering switch, so a boundary is in 0x1788E…0x17E5C | likely |
| 9 | career.c | PlayCareer 0x18218 | MissionReached 0x19A22 | C | 31D20–31DB8 (ShowShipsLog ×3; pool 0.5 used by RemoveShip) | strn 374B4–374C0 (BuildShipListText, InquireAboutVillains) | 37D3C–37D68 (gCareerJmpBuf, used by GameMainLoop and CheckCareerOver: certain they are together) | Start: content | guess |
| 10 | **main.c** | **main 0x19AF6** | main 0x19AF6 | C | – | prvd 374C0–3755C: **`long _stksize = 0xC00`**, copyright[] (the loader's text), gNextFrameStyle, gStandardPalette, gCareerEndInPort, gWrapWidth | – | Forced: career's strings → `_stksize` (prvd) → map-view prvd. The boundary is in 0x197C6…0x19B72 (shared region: pool → TitleMenu switch). main + `_stksize` + copyright, as in the loader's main.c. | likely |
| 11 | mapview.c | SelectTileTable 0x19B72 | DrawBorderQuadrant 0x1A17E | C | – | 3755C–375A4 (tile tables, gTileTable → gTileTableMap, gTerrainTileBase) | 37D68–37D7A (gCoastAbove, gCoastLeft: BuildMapView and DrawMapCell together) | Content | guess |
| 12 | window.c | ShowCStrMenu 0x1A278 | WaitClickToContinue 0x1AE1C | C | – | – | – | Content (text windows and menus) | guess |
| 13 | newgame.c | TitleMenu 0x1AF0E | GetMonthCellRect 0x1C6E6 | C | 31DB8–31DC8 (TitleMenu) | prvd 375A4–375C2 (gTitleShown, gSetupChoices), strn 375C2–375CA (ChooseStartingSetup, SailingMasterAdvice) | – | Content; TitleMenu calls the rest | guess |
| 14 | voyage.c | VoyageEvent 0x1C732 | Sign 0x1D34C | C | 31DC8–31DD8 (VoyageEvent) | – | – | Forced: newgame's strings → system's prvd, so a boundary is in 0x1C3F2…0x1D36A. AskMonth … GetMonthCellRect are called only from newgame. | likely |
| 15 | system.c | InitSystem 0x1D36A | ShowTitlePicture 0x1D630 | C | – | prvd 375CA–375D6 (ShowTitlePicture's static char[] version, gThePort = &screenPort), strn 375D6–375E4 ("xpirates.rez") | 37D7A–37D9E (screenPort 32 bytes, gOldCriticHandler) | screenPort is static and only gThePort's initialiser points to it, so it is this module's BSS. gOldCriticHandler (InitSystem, QuitToDesktop) comes after it, so InitSystem is in this module. The 14/15 split is content. | guess |
| 16 | seabtl.c | ShipTypeName 0x1D904 | StartSeaBattle 0x1F23E | C | 31DD8–31E44 (CaptureShip, SeaBattle, SeaBattleStatusMessage) | prvd 375E4–37606 (gNationFlagColors, gSeaPanelLayout, panel data), strn 37606 | – | Forced: "xpirates.rez" → gNationFlagColors (prvd), so a boundary is in 0x1D904…0x1E424 | likely |
| 17 | diskchk.s | CRC16_Args 0x1F360 | SupexecRestOfCaller 0x1F592 (ends 0x1F5A8) | asm | – | – | – (writes the trace vector into its own text at 0x1F5A4) | C → asm and back; bsr web inside. CRC-covered 0x1F37A–0x1F59F. | certain |
| 18 | quiz.c | InitNewCareerRandomState 0x1F5A8 | CheckQuizAnswer 0x1F894 | C | – | 37608–3760A (gMapDataLoaded) | – | asm → C. Forced in any case: sea strings → gMapDataLoaded. | certain |
| 19 | sunsight.c | TakeSunSight 0x1F9D8 | SunSightLoop 0x1FDBA | C | 31E44–31E4C (pool 0.24) | – | – | Content | guess |
| 20 | sprite.c | CopyBitsClipped 0x20044 | DisposeBitmap 0x20C72 | C | – | 3760A–37696 (gSpriteClip …, gSceneMode, gAttachOffsets, gWindIndicatorPos) | – | Forced: TakeSunSight's pool → DrawSeaSparkles switch, so a boundary is in 0x1FDBA…0x20C86 | likely |
| 21 | sparkle.c | InitSeaSparkles 0x20C86 | CycleWaterColors 0x211C8 | C | 31E4C–31EA0 (DrawSeaSparkles) | 37696–376B6 (gSparklesOn, water colours) | 37D9E–37DEA (sparkle statics shared by 20C86, 20D06, 20D98: certain they are together) | Content | guess |
| 22 | melee.c | Duel 0x21254 | MeleeSetup 0x21802 | C | – | prvd 376B6 (gMeleeWeaponColors, MeleeSetup), strn 376BC (Melee) | – | prvd of MeleeSetup before the string of Melee, so 2129E–21802 share one module | guess |
| 23 | tavern.c | TavernTellExploits 0x21B40 | VisitTavern 0x22030 | C | 31EA0–31F08 | – | 37DEA–37E3E (gTavernPictureVariants) | Forced: Melee's string → trade's prvd, so a boundary is in 0x21B40…0x2227C (23 or 24) | likely |
| 24 | trade.c | TradeScreen 0x2214E | FormatSigned4 0x2344A | C | – | 376BE–376C2 (trade-arrow glyphs) | 37E3E–37E40 (gTradeNoFreeGold, a static of 22312…23284) | as 23 | likely |
| 25 | anim.c | AnimateScenes 0x234DA | SkipAnimParens 0x239EA | C | 31F08–31F74 (RunAnimScript tables) | 376C2–376C6 (gAnimLastTick) | – | Content | guess |
| 26 | picture.c | LoadAnimPicture 0x23A26 | UnpackBitsRow 0x2431C | C | 31F74–31FAC (DrawPictureEx) | 376C6–376CC (gAnimBufAllocated, gLastVariantA/B) | – | Content (may be one module with 25) | guess |
| 27 | savegame.c | SaveGameDialog 0x243AA | WriteHallOfFame 0x24C64 | C | 31FAC–31FBC (FileErrorAlert) | prvd 376CC–376F2 (static char "HALL_O_F.AME" of ReadHallOfFame, `.even` pad, static char "Pirates! Hall of Fame" of WriteHallOfFame, gHallOfFameFile), strn 376F2–377E4 | 37E40–37E50 (gSaveFileName, Save- and LoadGameDialog) | Content | guess |
| 28 | filesel.c | DrawLoadDialog 0x24EF6 | DiskErrorAlert 0x26830 | C | 31FBC–31FDC | prvd 377E4–378D0 (ScanSaveFiles' static "*.PIR", gDriveNames, gDiskNames, gResFileNames, gKeyDiskPrompt, gBackupDiskPrompt, gKeyDiskPromptArgs, gDriveMode, DiskErrorAlert's two static messages), strn 378D0–37B74 (initialiser strings, then the literals of 24EF6 … 26830) | – | Forced to exactly 0x24EF6. SaveGame's last literal → "*.PIR" (prvd). The strings of DrawLoadDialog come after ScanSaveFiles' "*.PIR", so 24EF6–25932 share one module. The Hall-of-Fame statics come before SaveGameDialog's literals, so 243AA–24C64 share one module. | certain |
| 29 | textedit.c | TEHideCaret 0x26884 | TEDispose 0x26EEA | C | – | – | – | Forced: DiskErrorAlert's last literal → gButtonCount (prvd), so a boundary is in 0x26884…0x26FF8 | likely |
| 30 | strbtn.c | GetCStr 0x26F10 | FindAndTrackButton 0x27B50 | C | 31FDC–32012 (ExpandFormatArgs sparse switch) | prvd 37B74 (gButtonCount), strn 37B76–37B9E (FormatCaptainName, ExpandFormatArgs) | 37E50–37E74 (single-button statics, gButtonList) | gButtonCount is defined here and used by the button-list functions, so the buttons are taken to be in this module. It may be 2–3 files (strings / misc / buttons). | guess |
| 31 | event.c | InitEventQueue 0x27BA6 | WaitMouseUp 0x27DF2 | C | – | 37B9E–37BAA (gEventQHead/Tail = &gEventQueue, gSysEvtMask, gGemdosKeyPoll) | 37E74–38004 (gEventQueue 380 bytes + 20) | Forced: ExpandFormatArgs' literals → event prvd, so a boundary is in 0x2744E…0x27BF8. gEventQueue is static and initialises gEventQHead, so InitEventQueue is in this module. 0x27BA6 if the buttons are in 30. | likely |
| 32 | qdraw.c | OpenPort 0x27E36 | SysBeep 0x28248 | C | – | – | – | Content (QuickDraw-like) | guess |
| 33 | toolutil.c | QuitGame 0x28260 | NumToString 0x28482 | C | – | 37BAA–37BB6 (gPowersOf10) | – | Content (Munger, BlockMove, NumToString) | guess |
| 34 | reopen.c, tramp.s, closeres.c, resprot.s, resource.c, trace.s | ReopenResFile 0x28528 | ClearTraceVector 0x28D78 | C (ReopenResFile, CloseResFileHandles with a hand edit, CloseResFiles … EnsureResFileOpen) + asm (trampoline, OpenResFile … AfterDiskCheck_WipeProtection, ClearTraceVector) | 32012–32018 (gResFileList, gKeyDiskRetried in .shrd, defined in resprot.s) | – | – | The protection is edited cc output inside the module (0x2857C–0x28981). The bsr from AfterDiskCheck to ClearTraceVector keeps 287A6–28D78 together. The start can be 0x28528 or 0x2857C. Split into six files, see section 2. | likely |
| 35 | memory.c | MergeFreeBlocks 0x28D88 | FreeHeapMemory 0x298A8 | C | – | – | 38004–38010 (gHeap, gMasterBlocks, gFreeMasters) | asm → C; statics shared by the whole heap manager | likely |
| 36 | seaeng.s | SeaBattleStep 0x298BE | SeaBattleStepExit 0x2ADB0 | asm | – | – | – | C → asm; bsr helpers | certain |
| 37 | mapeng.s | MapVoyageEngine 0x2ADBC | SetCursorFromHeading 0x2BC44 | asm | – | – | **38010–38080: gParty (28 bytes) + gOtherParties[3]** (placement guessed, see open questions) | Content | guess |
| 38 | meleeeng.s | MeleeStep 0x2BC96 | MeleeStepExit 0x2C7A2 | asm | 32018–32130 (sword-fight sprite offsets) | – | – | Content | guess |
| 39 | asmutil.s | SinMulThunk 0x2C7AE | DrawTileString 0x2C8FC | asm | 32130–321BC (gPowersOf10W used by IntToPString, gSineTable used by SinMul: one module, because the data order is the reverse of the code order) | – | – | Content | guess |
| 40 | soundsel.c | StopCurrentSound 0x2C9D8 | PlaySelectedSound 0x2CA32 | C | – | 37BB6–37BC6 (gTuneSelectTable) | 38080–38082 (gSelectedSound) | asm → C → asm | certain |
| 41 | sound.s | IsSoundPlaying 0x2CA60 | MakeTune17PlayOnce 0x2D312 (data to 0x2E42F) | asm | 321BC–322B0 (gMusicOn, gSoundInstalled, note periods) | – | 38082–3817C | C → asm | certain |
| 42 | mididigi.s | MidiSysHandler 0x2E430 | StartDigiTimerA 0x2E646 | asm | 322B0–363CA (digi volume table, 4 samples) | – | 3817C–381B6 | The sound driver reaches MIDI only through `jmp` absolute. The digi and MIDI BSS are interleaved, so they are one module. | guess |
| 43 | gfxprim.s | DrawLineLow 0x2E686 | CopyBitsLow 0x2ED68 | asm | – (its fonts and masks lie after module 44's data, so they cannot be its own) | – | – | Content | guess |
| 44 | ikbd.s | GetKeys 0x2F082 | UnshieldCursor 0x2FAFA | asm | 363CA–368A0 (IKBD packet lengths, gCursors 6×204) | – | 381B6–3835A (key map, keyboard tables, mouse and cursor state, save-under buffer) | Content. Keyboard and mouse share gKeyMap/gModifiers, and the IKBD handler `jmp`s to the mouse packet handler. | guess |
| 45 | blit.s | DissolveCopy 0x2FB0E | FillScreenColor 0x30070 (opcode tables 0x300A0–0x303A0) | asm | 368A0–373F0 (gFontWidths, gFontGlyphs, edge masks, gColourPlanes, gScreenRowOffset) | – | – | These tables are used by modules 39 and 43–45 and lie after module 44's data, so they belong to a module ≥ 44 | guess |
| 46 | lzw.s | LZW_Decompress 0x303A0 | LZW_Decompress (ends 0x304D4) | asm | – | – | 3835A–39B5A (gLzwPrefix, gLzwSuffix) | Content | guess |

## 4. The forced boundaries

From `probes/forced.py --strong`, which takes an initialised variable used by a single C function as defined in that function's module. Without `--strong` the ranges are wider: see the script.

1. **0x11782…0x12214:** town pool (0x31C30) before the TownEvent switch (0x31C38).
2. **0x1788E…0x17E5C:** retire pool before the GetSteeringInput switch.
3. **0x197C6…0x19B72:** career strings (0x374BC) before `_stksize`, and the pool 0.5 of RemoveShip (0x31DB0) before the TitleMenu switch.
4. **0x1C3F2…0x1D36A:** "\323\r" of SailingMasterAdvice before the system module's prvd. The upper end comes from the BSS argument of module 15.
5. **0x1D904…0x1E424:** "xpirates.rez" before gNationFlagColors.
6. **0x1EFB2…0x1F66E:** sWindSpace before gMapDataLoaded. The protection module takes care of it.
7. **0x1FDBA…0x20C86:** pool 0.24 of TakeSunSight before the DrawSeaSparkles switch.
8. **0x21B40…0x2227C:** " " of Melee before the trade glyphs.
9. **0x24EF6 exactly:** see module 28.
10. **0x26884…0x26FF8:** "Continue" of DiskErrorAlert before gButtonCount.
11. **0x2744E…0x27BF8:** ExpandFormatArgs' "%" before gEventQHead.

Plus the changes of code style: 0x1F360, 0x1F5A8, 0x28528 or 0x2857C, 0x28D88, 0x298BE, 0x2C9D8, 0x2CA60.

The same-module constraints, each certain:
- 10296–11294 (module 1's pool after its switch tables);
- 12F14–139AE (gTownPortraitVariants);
- 16AE0–1751C (`dv_20`);
- 183B4–1942C (gCareerJmpBuf);
- 19DC8–19EA6 (coast statics);
- 1D36A–1D53A (gOldCriticHandler);
- 20C86–20D98 (sparkle statics);
- 2129E–21802 (melee prvd before strn);
- 22312–23284 (gTradeNoFreeGold);
- 243AA–24C64 and 24EF6–25932 (string and static order);
- 2783A–278AE, 27ADC–27B50 (button statics);
- 28D88–298A8 (heap statics).

`probes/mkmodules.py` checks every rule against the table above and reports 0 problems.

## 5. What matters for byte identity and the link

- **Unforced boundaries do not change the image.**
  - *Why:* two adjacent modules A and B lay out as sh `[A.shrd A.link B.shrd B.link]` and pv `[A.prvd A.strn B.prvd B.strn]`. Merged, they give `[A.shrd B.shrd pool]` and `[A.prvd B.prvd A.strn B.strn]`. That is identical whenever A has no pool or B no switch table, and A no strings or B no prvd, which is exactly what "unforced" means.
  - *Exceptions:* a double that both modules pool (deduplicated when merged; only modules 1/7/9 share values, and they are in different forced segments), and a module-end pad byte before char data (none found).
  - *So:* the guessed boundaries can follow the source structure that is most convenient, but the forced ones must be kept.
- **Link line:** `crts0.o` (2.1.7), the 46 modules in the order of the table (`.c` and `.s` mixed, as `cc` keeps the order), then libm 2.1.7 and libc 3.0.5.
  - The libm members come out as pow, sqrt, `_two`, log10, `_pol`. The existing library test link (`build/tree/obj/libt.prg`) pulled log10 first, because its main calls log10 directly. Archive scan order follows the references, so check this in the full link.
- **`main` and `_stksize`:** `main` (0x19AF6) is module 10. Its first prvd item is `long _stksize = 0xC00;` (0x374C0), followed by the same copyright[] as the loader (112 characters + NUL + pad), then the game's initialised globals gNextFrameStyle (−1), gStandardPalette, gCareerEndInPort, gWrapWidth. So it follows the loader's main.c pattern.
- **Commons (0x39BAE–0x3EFCE):** all uninitialised game globals.
  - Their order is ld's hash order, so the rebuild has to choose names whose `sum(bytes) % 64` reproduces it. Ghidra's names will not, and the true names are lost.
  - An alternative that was not tested: define them in a `.bssd`-only object placed after libc on the link line.
  - Assembly modules reference 26 of them.
- **The party block 0x38010–0x38080 is not a common.** `gParty` and `gOtherParties[3]` are used by 16 C modules but lie in the `.bssd` area between memory.c (38004–38010) and soundsel.c (38080). They must be defined in an assembly module between those two: modules 36–39.
- **Engine A5 base 0x37D1C:**
  - C code computes `&global − base` (for example `move.l #0x3A4A4,d0; subi.l #0x37D1C,d0`, and `&gParty − 1` = 0x3800F in InitBattleStruct). The engines do `lea 0x37D1C,a5`.
  - The address is inside town.c's static VisitMerchant array (0x37CE4 + 56), which no other module can name. So the original wrote it as some *global* symbol + constant: `edata` + 0x38 is one candidate, `&gParty − 0x2F4` another.
  - Only the value reaches the image, so any expression giving 0x37D1C works.
- **Protection:**
  - The CRCs cover module 17's bytes 0x1F37A–0x1F59F. They are checked in `main` (0x19B06, which also reads the code word at 0x1F59E), in `InitSystem` (0x1D36E) and by `OpenResFile`.
  - `OpenResFile` (module 34, `resprot.s`) holds, as on the disk, the encrypted words: 0x28682 stored as `BRA.W − 0xB083` = 0xAF7D, and the ±0x3E0F words listed in `extracted/analysis/disk_protection.md`.
  - The prompts and file-name tables that the protection uses (gKeyDiskPrompt, gResFileNames …) are initialised data of the C module filesel.c, not of the assembly.
- **Data in text:**
  - sound-effect tables 0x2D2A0–0x2E42F (module 41);
  - the colour-specific opcode tables 0x300A0–0x303A0 (module 45), patched into and jumped to by `DrawLineLow`/`SetPixel` (module 43) through relocated absolute addresses.

## 6. Open questions

1. **Six code-referenced strings read as initialised char arrays, not literals:** 0x375CA, 0x376CC, 0x376DA, 0x377E4, 0x3781A, 0x37876. The layout needs them in `.prvd`, and the `.even` pads before 0x376DA and 0x37876 fit function-local `static char x[] = "…"`. Confirm by compiling savegame.c, filesel.c and system.c.
2. **Which assembly module holds gParty/gOtherParties** (36–39, guessed 37), and which modules own the shared-region globals that C also uses: gMusicOn and gSoundInstalled (41), gCursors (44), the fonts, masks and row offsets (45, or a data-only module after 44).
3. **Is 0x37D1C–0x37D38 really the tail of an 84-byte static in town.c** (42 towns × 2), or another module's BSS between modules 1 and 4? Nothing but the A5 base points into it.
4. **Exact positions of the unforced boundaries.** These are the 27 "guess" rows; several C modules could be one file (25/26, 29/30, 31–33, 11/12/13). The same goes for the assembly split: seaeng/mapeng/meleeeng/asmutil could be one `engine.s`, and gfxprim/ikbd/blit/lzw one low-level file.
5. **Module 34:** its plain functions compile from C (reopen.c, closeres.c, resource.c), so the protection (resprot.s) is edited `cc -S` output inside a C module. Why are gResFileList/gKeyDiskRetried in `.shrd`? It could be a `readonly` declaration, or a hand move. Does the module start at ReopenResFile (0x28528) or at the trampoline (0x2857C)?
6. **Commons:** the in-bucket order (newest first?) is not probed, and the common names must be chosen to fit the hash order. Do any of the 34 odd-address items come from `.comm` sizes that the compiler does not round?
7. The cross-module `bsr` question (it would constrain the assembly boundaries) and the `jmp`-to-MIDI hint (module 42) are not tested.
