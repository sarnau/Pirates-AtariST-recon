# How Pirates! for the Atari ST is built

This document is a map of the program for a programmer who wants to read the code: what is on the disks, how the
two programs start, where everything sits in memory, which source file holds which part, how the compiler shapes
the code, how a career flows through the functions, and how input, resources, the three assembly engines, the
interrupts, saved games and the copy protection work. Graphics, sound, music and the game rules have their own
documents ([graphics.md](graphics.md), [sound.md](sound.md), [music.md](music.md), [game.md](game.md)); here they
get a paragraph each.

All addresses are **Ghidra addresses**: the program image relocated to base 0x10000, as in the rest of the
repository. Sizes and coordinates are decimal, addresses and ids hex.

## Contents

1. [The two programs and the disks](#1-the-two-programs-and-the-disks)
2. [Start-up: from the loader to the title screen](#2-start-up-from-the-loader-to-the-title-screen)
3. [Memory map](#3-memory-map)
4. [The modules](#4-the-modules)
5. [Toolchain and calling convention](#5-toolchain-and-calling-convention)
6. [The flow of a career](#6-the-flow-of-a-career)
7. [Input, events and timing](#7-input-events-and-timing)
8. [Resources and the Mac-like toolbox](#8-resources-and-the-mac-like-toolbox)
9. [The three engines](#9-the-three-engines)
10. [Interrupts, vectors and self-modifying code](#10-interrupts-vectors-and-self-modifying-code)
11. [Graphics and sound in brief](#11-graphics-and-sound-in-brief)
12. [Saved games and the Hall of Fame](#12-saved-games-and-the-hall-of-fame)
13. [The copy protection](#13-the-copy-protection)
14. [Build variants and how to build](#14-build-variants-and-how-to-build)
15. [How to find things](#15-how-to-find-things)
16. [Where to look](#16-where-to-look)

---

## 1. The two programs and the disks

The game ships on two single-sided disks (80 tracks, 9 sectors). Disk A boots; disk B holds the bulk of the
pictures.

| Disk | File | Bytes | What it is |
|---|---|---|---|
| A | `AUTO/PIRATES.PRG` | 2,143 | The **loader**. TOS runs it from the AUTO folder at boot. It shows the MPS Labs logo, installs junk exception vectors and runs `PIRATES.DAT`. |
| A | `PIRATES.DAT` | 169,339 | The **game**, an ordinary GEMDOS executable with a different extension, so that the desktop does not offer it. |
| A | `APIRATES.REZ` | 117,667 | Resource file A: all text, towns, starting setups, game tables, map, fencing moves, sprites, 7 scenes. |
| A | `XPIRATES.REZ` | 48,840 | Not a resource file: a 4-byte offset, the logo's palette (32 bytes) and bitmap (18,432 bytes), then the LZW-packed title picture (30,372 bytes). |
| B | `BPIRATES.REZ` | 344,696 | Resource file B: 58 scenes, ship sprites, colour variants, the hidden-site table. |
| B | `HALL_O_F.AME` | 160 | The Hall of Fame: 10 entries of 16 bytes. |

Track 79 of disk A is the key track of the copy protection (12 sectors instead of 9, two with CRC errors; see
[section 13](#13-the-copy-protection)).

Both programs were built with Mark Williams C (MWC). Both rebuild **byte for byte** from the source in
[`../source/`](../source/): the loader from [`source/prg/`](../source/prg/), the game from
[`source/dat/src/`](../source/dat/src/). The files as extracted from the disks are in
`extracted/files_DiskA/` and `extracted/files_DiskB/`.

The GEMDOS headers of the two programs:

| | TEXT | DATA | BSS | Relocation table | Symbols |
|---|---|---|---|---|---|
| PIRATES.PRG | 0x70A (1,802) | 0xD6 (214) | 0x38 (56) | 51 bytes | 48 |
| PIRATES.DAT | 0x21BD0 (138,192) | 0x6114 (24,852) | 0x72EA (29,418) | 6,219 bytes | 48 |

The 48-byte symbol area is an empty object header left by `strip`.

---

## 2. Start-up: from the loader to the title screen

### 2.1 PIRATES.PRG, the loader

Source: [`source/prg/main.c`](../source/prg/main.c), [`linea.s`](../source/prg/linea.s),
[`vectors.s`](../source/prg/vectors.s); under `C_CODE`, [`linea.c`](../source/prg/linea.c) and
[`vectors.c`](../source/prg/vectors.c) replace the two `.s` files. `main` is at 0x10122 of the loader's own image.

1. `LineA_InitHideMouse`: Line-A init (opcode 0xA000) and hide the mouse (0xA00A). The mouse is never shown again
   by the loader.
2. Save the 16 colours with `Setcolor(i, 0)`, which also blacks each one out. Save `Getrez()` and switch to low
   resolution with `Setscreen(-1, -1, 0)`.
3. `Malloc(0x4800)` for the logo. If the current drive is a floppy (`Dgetdrv() < 2`), change to drive A: and the
   root folder.
4. Open `XPIRATES.REZ`, seek to offset 4, read the 32-byte palette and the 18,432-byte logo (192 x 192 pixels,
   4 planes, 96 bytes a row). Copy it to the screen at x = 64, y = 0 (`Physbase() + 32`, skipping 64 bytes per
   row), free the buffer.
5. `FadeInPalette`: fades from black to the logo palette in 7 steps, with a busy-wait of `step * 100` counts.
6. `InstallJunkVectors` (protected build only): 14 exception vectors get odd addresses taken from the copyright
   string (section 13).
7. `Pexec(0, "PIRATES.DAT", "", "")`: load and run the game, with an empty command tail and environment. The
   logo stays on the screen while the game loads.
8. When the game returns: `RestoreVectors`, the old palette and resolution, and the Pexec result as exit code.

Any failure in steps 3 and 4 ends in `Pterm(1)`. The logo image is
[`../extracted/images/XPIRATES/XPIRATES_title_192x192.png`](../extracted/images/XPIRATES/XPIRATES_title_192x192.png).

### 2.2 PIRATES.DAT: crt0 and main

`_start` (0x10000-0x10121) is the MWC 2.1.7 start-up code `crts0.o`. It builds the environment and argument
vectors after the BSS, puts the stack `_stksize` bytes above them, gives the rest of memory back with `Mshrink`,
clears A6 and calls `exit(main(argc, argv, envp))`. The game defines `long _stksize = 0xC00;` (3,072 bytes) as the
first item of `main.c`'s data, followed by the same copyright string as the loader.

`main` (0x19AF6, [`source/dat/src/main.c`](../source/dat/src/main.c)) is short:

```c
retireResult = RETIRE_NEW_GAME;
VerifyLoaderVectors_A();                 /* protected build: the loader's vectors are in place */
if (CRC16_Args(DiskProtectionCheck, ...) != 0xC613) Pterm(2);   /* the protection code is unchanged */
InitSystem();
do {
    if (retireResult < RETIRE_PLAY_ON) { TitleMenu(); retireResult = RETIRE_PLAY_ON; }
    PlayCareer();
    retireResult = Retire();             /* -1 new game, 0 play on, 1 quit */
} while (retireResult < RETIRE_QUIT);
QuitToDesktop();
```

### 2.3 InitSystem

`InitSystem` (0x1D36A, [`system.c`](../source/dat/src/system.c)) brings up every subsystem, in this order:

| Step | Call | What it does |
|---|---|---|
| 1 | `CRC16_Args(...) != 0x574C` → `Pterm(2)` | second tamper check of the protection code (protected build) |
| 2 | `gScreenBits` = `Physbase()`, 160 bytes a row, bounds 0,0-319,199 | the screen bitmap; `gThePort` (0x375D2) points at the static `gScreenPort` |
| 3 | `InitMemoryManager`, 5 x `MoreMasters` | the heap (section 3.4) and 6 x 64 master pointers |
| 4 | `InitSprites` | the 320 x 200 off-screen bitmap and the 16 sprite save buffers |
| 5 | `InitAnimBuffer` | the 24,400-byte picture buffer |
| 6 | `InitEventQueue` | links the 20 event records into a ring |
| 7 | `InitMouseDriver(screen, gCursors)` | hooks the keyboard, mouse and joystick vectors and the VBL queue |
| 8 | `Setexc(0x101, DiskErrorAlert)` | the GEMDOS critical-error handler becomes the game's disk alert box |
| 9 | `SoundInit` | the sound driver and its Timer A interrupt, MIDI output |
| 10 | `DetectDriveMode` | one floppy, two floppies (`_nflops` = 2) or hard disk (current drive C: or higher) |
| 11 | `ShowTitlePicture` | the title (below) |
| 12 | `OpenResFile(RES_FILE_A)` | APIRATES.REZ: reads its map and the preloaded resources (in the protected build, this is where the key-disk check runs) |
| 13 | dissolve the title away, clear the screen, `Setpalette(gStandardPalette)`, `MakeTune17PlayOnce`, `ShowCursor` | hand over to the title menu |

`ShowTitlePicture` (0x1D630) reads the offset at the start of `xpirates.rez`, reads the 30,372 packed bytes into
the off-screen bitmap and unpacks them with `LZW_Decompress` into a 39,000-byte `NewPtr` block: palette, picture
(BitMap header + pixels) and a credits overlay. It starts the title tune, dissolves the picture onto the screen,
waits 45 ticks, copies the overlay into the picture, draws the version number at (290, 197) and dissolves the
overlay's rectangle onto the screen. See
[`../extracted/images/XPIRATES/XPIRATES_screen_with_patch.png`](../extracted/images/XPIRATES/XPIRATES_screen_with_patch.png).

`QuitToDesktop` (0x1D53A) undoes all of this: closes the resource files and the Hall of Fame file, asks for disk
A again in floppy mode (so that the boot disk is back in the drive), frees the heap, restores the critical-error
handler, removes the mouse driver and the sound driver, and drains the keyboard.

---

## 3. Memory map

### 3.1 The image

```
Ghidra address
0x10000 ┌──────────────────────────────┐  TEXT 0x10000-0x31BCF (138,192 bytes)
        │ crt0 _start (MWC 2.1.7)      │  0x10000-0x10121
0x10122 ├──────────────────────────────┤
        │ game code, modules 1-35 (C,  │  0x10122-0x298BD
        │  with asm modules 17 and 34) │
0x298BE ├──────────────────────────────┤
        │ game code, modules 36-46     │  0x298BE-0x304D3 (asm; module 40 is C)
        │  (engines, sound, drawing,   │  incl. data in text: sound tables 0x2D2A0-0x2E42F,
        │   input, blits, LZW)         │  line-drawing opcode tables 0x300A0-0x303A0
0x304D4 ├──────────────────────────────┤
        │ libm 2.1.7 + libc 3.0.5      │  0x304D4-0x31BCF (81 functions)
0x31BD0 ├──────────────────────────────┤  DATA 0x31BD0-0x37CE3 (24,852 bytes)
        │ shared region (.shrd/.link)  │  0x31BD0-0x373F0: switch tables, double pools,
        │                              │  asm data (sound, fonts, cursors, samples)
        │ libc tables, crt0 data       │  0x373F0-0x3741E
        │ private region (.prvd/.strn) │  0x3741E-0x37BC6: initialised C data, strings
        │ libm / libc data             │  0x37BC6-0x37CE4
0x37CE4 ├──────────────────────────────┤  BSS 0x37CE4-0x3EFCD (29,418 bytes)
        │ module statics (.bssd)       │  0x37CE4-0x39B5A  (engine base 0x37D1C is in here)
        │ libc BSS (console line)      │  0x39B5A-0x39BAE
        │ commons: the global variables│  0x39BAE-0x3EFCE
0x3EFCE └──────────────────────────────┘
```

The game's own code is 0x10122-0x304D3: 374 C functions (101,756 bytes) and 163 assembly routines
(30,262 bytes).

**Data.** The compiler puts each module's data in two regions. The *shared* region (`.shrd`) gets the switch jump
tables and the pool of double constants (`.link`), module by module. The *private* region (`.prvd` + `.strn`) gets
initialised globals and string literals, again module by module. Assembly modules put their tables in `.shrd`
too: the sound driver's note periods, the digitised samples (0x322B0 onward), the cursors (`gCursors` 0x363D8),
the font (`gFontWidths` / `gFontGlyphs` 0x368A0 / 0x369A0) and the screen row table.

**BSS.** Static variables of each module come first, in module order (for example `gCareerJmpBuf` 0x37D3C of
career.c, the event queue `gEventQueue` 0x37E74 of event.c, the heap pointer `gHeap` 0x38004 of memory.c, the
party blocks `gParty` 0x38010 and `gOtherParties` 0x3802C, the LZW dictionary 0x3835A-0x39B5A). The global
variables of the game are *commons* (uninitialised globals), which the linker places after all BSS, in the order
of a hash of their names. The big ones are `gCityData` 0x39BB2 (1,210 bytes), `gMainTables` 0x3A4A4,
`gScreenBits` 0x3D79C, `gVoyageState` 0x3D5B2, `gPlayerState` 0x3E4A6 (260 bytes), `gEvent` 0x3E496,
`gScreenTiles` 0x3E5AA and `gEngineResult` 0x3E9BC.

The full data map, region by region and module by module, is in
[`../source/dat/modules.md`](../source/dat/modules.md) (section "Data map of the image").

### 3.2 The engine base 0x37D1C

The assembly engines address the game's globals relative to A5 = 0x37D1C (`gEngineA5Base`). That address lies in
the middle of the data, so a signed 16-bit offset from it reaches everything from 0x2FD1C to 0x3FD1B: all of DATA
and BSS. It falls inside town.c's 84-byte static table `gMerchantPictureVariants` (0x37CE4-0x37D37) and has no
symbol of its own; the source writes it as `ENGINE_BASE`, defined in [`pirates.h`](../source/dat/src/pirates.h)
as `(char *)&gParty - 0x2F4`. See [section 9](#9-the-three-engines).

### 3.3 Memory at run time

```
0x000000  exception vectors, TOS system variables (VBL queue 0x456, nvbls 0x454, _nflops 0x4A6 ...)
          TOS, GEMDOS buffers, the loader PIRATES.PRG (still resident as the parent process)
          PIRATES.DAT basepage (256 bytes)
          TEXT | DATA | BSS                       (the image of 3.1)
          crt0's environment/argument vectors and the 3 KB stack (_stksize), then Mshrink
          the game's heap: one Malloc of all free memory but 10,000 bytes
          10,000 bytes left free for GEMDOS
          the screen (32,000 bytes, Physbase), near the top of RAM
```

In the project's Hatari set-up the basepage of PIRATES.DAT was always at 0xB4FE, so TEXT starts at 0xB5FE and
**run-time address = Ghidra address − 0x4A02** for code, data and BSS alike (`gParty` 0x38010 → 0x3360E). The
offset depends on the TOS version and what else is loaded, so check it before setting breakpoints
([`runtime_verification.md`](../extracted/analysis/runtime_verification.md), "Address mapping").

### 3.4 The heap

[`memory.c`](../source/dat/src/memory.c) is a small Macintosh-style Memory Manager. `InitMemoryManager`
(0x297DC) asks GEMDOS for the size of the largest free block (`Malloc(-1)`), keeps 10,000 bytes back, and takes
the rest as one heap. How much it got is kept in `gMemSizeClass`: 0 below 512,000 bytes, 1 below 1,024,000, 2
above. With more memory, resources that are no longer needed are made purgeable (kept until space runs out)
instead of released.

Every block has an 8-byte header: the length (header included) in the low 24 bits, a flags byte (0x80 handle
block, 0x40 pointer block, low nibble = pad bytes), and for handle blocks the address of its master pointer. A
free block has flags 0. The heap ends in a 12-byte sentinel block. Relocatable blocks are reached through
**handles** (a pointer to a master pointer); the high byte of the master pointer carries `MP_LOCKED` 0x80,
`MP_PURGEABLE` 0x40 and `MP_RESOURCE` 0x20. When an allocation fails the manager merges free blocks, compacts
the heap (moving unlocked handle blocks) and purges purgeable ones (`CompactHeap`, `PurgeHeap`). The calls keep
their Macintosh names: `NewHandle`, `DisposeHandle`, `SetHandleSize`, `HLock`, `HUnlock`, `HPurge`, `HNoPurge`,
`NewPtr`, `DisposePtr`, `HandToHand`, `PtrToHand`, `MoreMasters` and so on.

What lives in the heap:

| Block | Size | Owner |
|---|---|---|
| master pointer blocks | 6 x 64 pointers | `MoreMasters` |
| `gSpriteOffscreen` (0x3D772), locked handle | 320 x 200 x 4 planes + 14 = 32,014 bytes | `InitSprites`, sprite.c: background for the sprites, also the title's work buffer |
| sprite save-under buffers | 8 x 72 + 8 x 512 bytes | `InitSprites` |
| picture buffer | 24,400 bytes (`ANIM_BUF_SIZE` 0x5F50) | `InitAnimBuffer`, picture.c: the bitmaps of the current scene; reset for every picture |
| resource maps | one pointer block per open .REZ | `OpenResFile` |
| resources | one handle each, loaded on first use | `GetResource` |
| short-lived blocks | title buffer 39,000 bytes, text handles, TextEdit records, the file list | various |

There is no second screen: the game draws into the physical screen and keeps one off-screen copy of it.

---

## 4. The modules

The linker put the object files one after another, so the program splits into **46 modules** (translation units)
in text order. Their boundaries were recovered from the data layout (each module's tables and strings sit in
their own block) and from changes of code style between C and assembly; 7 starts are certain, 12 likely, 27
guesses, and an unforced boundary does not change a byte of the image. [`modules.md`](../source/dat/modules.md)
has the evidence and [`modules.tsv`](../source/dat/modules.tsv) lists every function with its module.
modules.md counts 34 C and 12 assembly modules.

Module 34 is the Resource Manager with the copy protection edited into it (hand-edited compiler output). The
rebuild keeps it as six files in link order: `reopen.c`, `tramp.s`, `closeres.c`, `resprot.s`, `resource.c`,
`trace.s`. The uninitialised globals are defined in a 47th, generated file `commons.s`, linked after libc.

Grouped by subsystem (# = module number, link order):

| Subsystem | # | File | Lang | Contents |
|---|---|---|---|---|
| **Start and career** | 10 | [`main.c`](../source/dat/src/main.c) | C | `main`, `_stksize`, copyright, `gStandardPalette` |
| | 15 | [`system.c`](../source/dat/src/system.c) | C | `InitSystem`, `QuitToDesktop`, `ClearScreen`, `ShowTitlePicture` |
| | 13 | [`newgame.c`](../source/dat/src/newgame.c) | C | `TitleMenu`, era / nation / setup choice, family name, intro script, `SailingMasterAdvice` |
| | 18 | [`quiz.c`](../source/dat/src/quiz.c) | C | `InitNewCareerRandomState`, `LoadMapData`, the manual quiz `CheckQuizAnswer` |
| | 9 | [`career.c`](../source/dat/src/career.c) | C | `PlayCareer`, `GameMainLoop`, `AdvanceDays`, morale, ship's log, prison, `CheckCareerOver` |
| | 3 | [`monthly.c`](../source/dat/src/monthly.c) | C | `MonthlyUpdate`: town growth, wars and peace, governors, villains, treasure fleet and silver train |
| | 7 | [`retire.c`](../source/dat/src/retire.c) | C | `Retire`, retirement report, pirate points and final title |
| | 27 | [`savegame.c`](../source/dat/src/savegame.c) | C | saving, loading, the Hall of Fame |
| **Towns** | 1 | [`town.c`](../source/dat/src/town.c) | C | `ArriveAtTown`, `TownMenu`, merchant and shipwright, `DividePlunder`, `AttackTown` |
| | 4 | [`governor.c`](../source/dat/src/governor.c) | C | `VisitGovernor`: news, missions, promotions, ransom, the daughter, letters of marque |
| | 23 | [`tavern.c`](../source/dat/src/tavern.c) | C | `VisitTavern`: recruiting, rumours, map sellers |
| | 24 | [`trade.c`](../source/dat/src/trade.c) | C | `TradeScreen`: buying, selling, plunder and cargo division |
| | 2 | [`cityinfo.c`](../source/dat/src/cityinfo.c) | C | the "City Information" screen |
| **Voyage and map** | 5 | [`travel.c`](../source/dat/src/travel.c) | C | `TravelMenu` (status, log, maps, sun sight, save, treasure search, dividing the party) |
| | 14 | [`voyage.c`](../source/dat/src/voyage.c) | C | `SailVoyage`, `VoyageEvent`, `SetupCoastalBattle` |
| | 11 | [`mapview.c`](../source/dat/src/mapview.c) | C | the tiled map view: `BuildMapView`, `DrawScreenTiles`, `GetTerrain` |
| | 19 | [`sunsight.c`](../source/dat/src/sunsight.c) | C | `TakeSunSight`, the latitude reading |
| | 8 | [`steer.c`](../source/dat/src/steer.c) | C | `GetSteeringInput`, `InitBattleStruct`, `NearestTown`, `PauseGame` |
| | 37 | [`mapeng.s`](../source/dat/src/mapeng.s) | asm | `MapVoyageEngine`; BSS `gParty`, `gOtherParties[3]` |
| **Battles** | 16 | [`seabtl.c`](../source/dat/src/seabtl.c) | C | `SeaEncounter`, `StartSeaBattle`, `SeaBattle`, `CaptureShip`, `Boarding` |
| | 36 | [`seaeng.s`](../source/dat/src/seaeng.s) | asm | `SeaBattleStep` and its helpers |
| | 22 | [`melee.c`](../source/dat/src/melee.c) | C | `Duel`, `Melee`, `MeleeSetup`, `CapturedByEnemy` |
| | 38 | [`meleeeng.s`](../source/dat/src/meleeeng.s) | asm | `MeleeStep`, the sword-fight engine |
| | 6 | [`landbtl.c`](../source/dat/src/landbtl.c) | C | `LandBattle`, `LandBattleStep` (the land engine is C), `SackTown` |
| **Scenes and sprites** | 26 | [`picture.c`](../source/dat/src/picture.c) | C | `LoadAnimPicture`, `DrawPicture`, PackBits decoding, `PalC` colour variants |
| | 25 | [`anim.c`](../source/dat/src/anim.c) | C | `AnimateScenes`, `RunAnimScript`: the scene animation scripts |
| | 20 | [`sprite.c`](../source/dat/src/sprite.c) | C | the 16-sprite library, scene modes, `NewBitmap` |
| | 21 | [`sparkle.c`](../source/dat/src/sparkle.c) | C | glitter on the water, water colour cycling |
| | 46 | [`lzw.s`](../source/dat/src/lzw.s) | asm | `LZW_Decompress` |
| **Text and toolbox** | 12 | [`window.c`](../source/dat/src/window.c) | C | text windows and menus: `ShowCStrMenu`, `ShowTextWindow`, `WaitClickToContinue` |
| | 30 | [`strbtn.c`](../source/dat/src/strbtn.c) | C | `GetCStr`, string formatting, `GetNextEventHotkeys`, push buttons, resource helpers |
| | 29 | [`textedit.c`](../source/dat/src/textedit.c) | C | a one-line TextEdit field (the name entry) |
| | 28 | [`filesel.c`](../source/dat/src/filesel.c) | C | file selectors, disk prompts, alert boxes, drive mode |
| | 31 | [`event.c`](../source/dat/src/event.c) | C | the event queue |
| | 32 | [`qdraw.c`](../source/dat/src/qdraw.c) | C | QuickDraw-like ports, rectangles, pen |
| | 33 | [`toolutil.c`](../source/dat/src/toolutil.c) | C | `QuitGame`, `Munger`, `BlockMove`, `NumToString` |
| | 34 | `reopen.c` ... `trace.s` | C + asm | the Resource Manager and the copy protection inside it |
| | 35 | [`memory.c`](../source/dat/src/memory.c) | C | the Memory Manager |
| **Low level** | 39 | [`asmutil.s`](../source/dat/src/asmutil.s) | asm | sine / cosine scaling, `WaitTicks`, `XbiosRandom`, `RandomMod`, number drawing, `DrawTileString` |
| | 43 | [`gfxprim.s`](../source/dat/src/gfxprim.s) | asm | lines, pixels, rectangle fill and invert, `DrawText`, `CopyBitsLow` |
| | 44 | [`ikbd.s`](../source/dat/src/ikbd.s) | asm | keyboard, mouse, joystick, the mouse cursor, the VBL handler |
| | 45 | [`blit.s`](../source/dat/src/blit.s) | asm | `DissolveCopy`, masked sprite blit, colour replace, screen copy and fill; font and opcode tables |
| **Sound** | 40 | [`soundsel.c`](../source/dat/src/soundsel.c) | C | `PlaySelectedSound`: which tune for which scene |
| | 41 | [`sound.s`](../source/dat/src/sound.s) | asm | the PSG sound driver, Timer A tick, tunes and effects |
| | 42 | [`mididigi.s`](../source/dat/src/mididigi.s) | asm | MIDI output ring, digitised samples |
| **Protection** | 17 | [`diskchk.s`](../source/dat/src/diskchk.s) | asm | `DiskProtectionCheck`, the CRC routines, the loader-vector checks |
| | 34 | [`resprot.s`](../source/dat/src/resprot.s) | asm | the self-decrypting `OpenResFile` |

Shared headers: [`pirates.h`](../source/dat/src/pirates.h) (all game types, constants and globals),
[`qdraw.h`](../source/dat/src/qdraw.h) (Point, Rect, BitMap, GrafPort, Cursor, Ptr, Handle),
[`event.h`](../source/dat/src/event.h) (EventRecord, event codes, modifiers), `textedit.h`, `strbtn.h`.

Files used only by the variants of [section 14](#14-build-variants-and-how-to-build): `openres.c` (OpenResFile
without protection); the C versions of the ten assembly modules `seaeng.c`, `mapeng.c`, `meleeeng.c`,
`asmutil.c`, `sound.c`, `mididigi.c`, `gfxprim.c`, `ikbd.c`, `blit.c`, `lzw.c`, with the small assembly glue
`mapbss.s`, `ikbdvec.s`, `sndvec.s` and the bridges `xasmutil.s`, `xblit.s`; the check build's `ccheck.c` and
`ccheckv.s`.

---

## 5. Toolchain and calling convention

### 5.1 What built it

| Part | Version |
|---|---|
| Compiler `cc`, assembler `as`, linker `ld`, C library `libc.a` | Mark Williams C 3.0.5 (3.0.0 and 3.0.9 have identical library modules) |
| Start-up code `crts0.o`, maths library `libm.a` | MWC 2.1.7 |
| Options | a plain `cc` with no options: no optimiser, no PC-relative code |
| Post-processing | `strip` |

The link line was `ld -X -o pirates.dat crts0.o <46 modules in order> libm.a libc.a`. Library check: crt0 and all
81 library functions match the MWC archives byte for byte. No stdio and no `malloc` are linked; the game has its
own allocator and resource manager.

### 5.2 How compiled C looks

- **`int` is 16 bits**, `long` and pointers are 32 bits. The source is K&R C without prototypes, so every call
  pushes 16-bit ints unless the argument is a long or a pointer. That is why the source writes `NewPtr(72L)`,
  `WaitTicks(45L)` and `(long)` casts everywhere: without them the callee would read garbage in the high word.
  Overflow at 32,767 is a real source of bugs (see bugs 1.12, 1.13 and 1.17 in
  [`original_game_bugs.md`](../extracted/analysis/original_game_bugs.md)), and a pointer difference is a 16-bit
  int too.
- **Every C function** starts with `link a6,#-n` and saves the registers it uses: one register with
  `move.l Rn,-(a7)`, several with `movem.l mask,(a7)` into the frame. MWC never emits `movem.l ...,-(sp)`; that
  shape marks hand-written assembly.
- **Arguments** are pushed right to left, words for ints, and the **caller** pops them (`addq #n,a7` or
  `adda`). Calls are `jsr` to an absolute address. The **result** comes back in D0 (D0 also for longs and
  pointers). A 4-byte struct is returned through a pointer, so functions that return a Point (`GetSteeringInput`)
  are declared `long` in the source.
- **Register variables** take D7, D6, D5, D4, D3 in declaration order, then A5, A4. Locals get frame slots in
  declaration order.
- **Doubles** are in DEC format, not IEEE; arithmetic goes through helper calls (`pea constant; jsr dlmul`), and
  each module keeps its own pool of double constants. Ghidra shows −1.0 as −512.0 when it reads them as IEEE.
- **Symbol names** are significant to 15 characters plus the trailing `_` that the compiler appends to every C
  name. Names that would collide are aliased ([`tools/names_alias.tsv`](../source/tools/names_alias.tsv); for
  example `VerifyLoaderVectors_A` is `VerifyVectorsA`).

[`source/dat/idioms.md`](../source/dat/idioms.md) is the catalogue of instruction patterns and the C that
produces them: operand order, register allocation, casts, switch shapes. Read it before you try to change a C
module and keep it byte-identical.

### 5.3 The assembly modules

The ten assembly modules (and diskchk.s, resprot.s) follow no single convention:

- **Engine helpers** (seaeng.s, mapeng.s, meleeeng.s) have no frame. They are called with `bsr` from the engine
  loop and share A3 (the engine block), A4 (a soft expression stack) and A5 (the engine base 0x37D1C) without
  saving them ([section 9](#9-the-three-engines)).
- **Register arguments.** Many leaf routines take their arguments in D0-D3 or A0 (`WaitTicksReg` takes the tick
  count in D0, `SetCursorFromHeading`, `PlotPixel`, the sound starters). The header comment of each routine
  says which.
- **Interrupt handlers** (`SoundTimerAInterrupt`, `DigiSampleInterrupt`, the KBDVECS handlers, the VBL routine)
  save what they use and end in `rte` or `rts` as TOS expects.
- **Assembler quirks.** The MWC 3.0.5 assembler has no absolute-short addressing and mis-encodes a few forms
  (`movep` from memory, `movep.w`), so those instructions are written as `.word` with the real instruction in
  the comment, for example `.word 0x23F8, 0x0134  / move.l 0x134.w, gSoundOldTimerA_`. Comments start with `/`,
  immediates with `$`. A branch to another file must also be a `.word` with a fixed displacement.
- **Labels** are named after what the code does, and each carries its Ghidra address as a comment
  (`FrameLoop: / 0x298d4`), so a `.s` file reads side by side with the listing.

The assembly was converted from the listing with [`tools/dis2mwc.py`](../source/tools/dis2mwc.py) and edited by
hand until it assembled to the shipped bytes.

---

## 6. The flow of a career

### 6.1 The outer loop

```
main
 ├─ InitSystem ................................. section 2.3
 └─ loop until Retire() returns RETIRE_QUIT
     ├─ TitleMenu (only for a new game) ........ newgame.c
     │    ├─ New career: ChooseEraAndStart → LoadCities, LoadMainTables,
     │    │             ChooseStartingSetup (nation), ApplyStartingSetup
     │    ├─ Continue a saved game: LoadGameDialog → InitLoadedEra (skips the rest)
     │    ├─ Famous expedition: ChooseFamousExpedition (Char 17-22)
     │    ├─ Hall of Fame: HallOfFame(show only), back to the menu
     │    └─ then: InitSchedules, AskFamilyName, difficulty, special skill,
     │             InitNewCareerRandomState, RunIntroScript (story, the quiz
     │             CheckQuizAnswer, the intro duel); SailingMasterAdvice for a
     │             new career; the first time, OpenResFile(BPIRATES.REZ)
     ├─ PlayCareer ............................. career.c
     │    └─ GameMainLoop(state)   (setjmp gCareerJmpBuf)
     └─ Retire ................................. retire.c
          → RETIRE_PLAY_ON  "return to the pirate life": PlayCareer again
          → RETIRE_NEW_GAME: the title menu
          → RETIRE_QUIT: QuitToDesktop
```

`PlayCareer` (0x18218) first rebuilds the state a career does not store (`RestoreStateAfterLoad`: town count,
date from the last log entry, current town, morale). A new famous expedition starts in the travel menu at sea; every
other career, a loaded expedition included, starts in a town. A career continued after `Retire` begins with `NewExpedition`.

### 6.2 GameMainLoop: sea and town

`GameMainLoop` (0x183B4) is a two-state machine. `state` is `CAREER_AT_SEA` (0), `CAREER_IN_TOWN` (1) or
`CAREER_OVER` (255):

```
                     ┌───────────────────────────────────────────┐
                     ▼                                           │
            ┌──────────────────┐   VOYAGE_END    ┌─────────────────────────┐
  AT_SEA ──►│ SailVoyage       │────────────────►│ CheckCrewAndHold        │
            │  MapVoyageEngine │                 │ ArriveAtTown            │
            │  VoyageEvent     │                 │  enter / attack / sneak │
            └──────────────────┘                 │  / leave                │
                     ▲                           └───────────┬─────────────┘
                     │ leave (CAREER_AT_SEA)                 │ entered (CAREER_IN_TOWN)
                     │                                       ▼
            ┌──────────────────┐                 ┌─────────────────────────┐
            │ LeaveTown        │◄────────────────│ ShowTownArrival         │
            └──────────────────┘    leave        │ TownMenu                │
                                                 │  governor, tavern,      │
                                                 │  merchant, divide,      │
                                                 │  information, leave     │
                                                 └───────────┬─────────────┘
                                                             │ CAREER_OVER (retire)
                                                             ▼
                                                        return to main
```

`ArriveAtTown` (0x11294) returns `CAREER_AT_SEA` when the player sails on, loses a ship to the fort's guns,
attacked the town or was caught sneaking in, so the loop goes straight back to `SailVoyage`. `TownMenu` (0x10CD0) lets
three days pass for each choice except the information menu.

**Ending a career.** There are two ways out:
- `DividePlunder` (0x10296) returns `CAREER_OVER` when the player chooses to retire.
- `CheckCareerOver` (0x1942C) does `longjmp(gCareerJmpBuf, 255)` from any depth when a famous expedition ends or
  the player's health has become poor. It is called after dividing the plunder and on entering prison
  (`Imprisoned` 0x1995A). The `setjmp` in `GameMainLoop` catches it and the loop ends.

### 6.3 Inside a voyage

`SailVoyage` (0x1C91C, voyage.c) prepares the map engine's block `gVoyageState`, loads the sprites it needs
(clouds, boat, walking men), calls `MapVoyageEngine`, then takes the results back: the party's location and town,
the town alert, and `AdvanceDays(frames / 64 + 1)`, which runs `MonthlyUpdate` for each new month (and may bring
a crew warning or a mutiny). `VoyageEvent` then acts on the engine's exit code in `gEngineResult`:

| Exit code | Value | What happens |
|---|---|---|
| `VOYAGE_MENU` | 0 | `TravelMenu` (party and personal status, log, maps, city information, sun sight, save game, search for treasure, divide the party) |
| `VOYAGE_SAIL_HO` | 1 | `SeaEncounter`; if the player attacks, `StartSeaBattle` |
| `VOYAGE_FOOD` | 2 | food warning, or starving crew leave |
| `VOYAGE_REEF` | 3 | a ship is lost on a reef |
| `VOYAGE_END` | 4 | arrival at a town: the voyage ends |
| `VOYAGE_NONE` | 5 | nothing; sail on |

### 6.4 Encounters and battles

```
VoyageEvent ── SAIL_HO ──► SeaEncounter ──► StartSeaBattle ──► SeaBattle ──► SeaBattleStep (asm)
                                                                   │
                                                                   ├─ Boarding ──► Melee ──► MeleeStep (asm)
                                                                   └─ CaptureShip (plunder, TradeScreen)

ArriveAtTown ── attack ──► AttackTown ─┬─ from the sea, town has forts: StartSeaBattle(fort = 1)
                                       ├─ overland, strong garrison: SetupCoastalBattle, LandBattle
                                       │                                   └─ LandBattleStep (C)
                                       └─ Melee(crew battle) ──► won: SackTown (TradeScreen)
             ── sneak in, caught ──► Duel ──► Melee
AdvanceDays ── mutiny ──► Duel(mutineer)
TownMenu / CheckEvilSpaniardInTown ──► Duel(villain)
```

Each battle function follows the same pattern: set up a 160-byte engine block, load and lock the sprites,
draw the panel, then call the engine in a loop and handle each event it reports (section 9).

`StartSeaBattle` (0x1F23E) has no `return` statement: it discards `SeaBattle`'s result with a `(void)` cast,
which leaves that result sign-extended in D0, and the callers use D0. The source reproduces this exactly. It is a
good example of why the decompile can mislead: read the source.

---

## 7. Input, events and timing

### 7.1 From the hardware to the event queue

```
IKBD (keyboard processor) ─► ACIA interrupt ─► TOS ikbdsys
                                                 │ KBDVECS.ikbdsys = IkbdSysHandler (0x2F0B4)
                                                 │   runs TOS's handler first, then:
                                                 │   keys → gKeyMap (128-bit map), gModifiers,
                                                 │          PostEvent(KEY_DOWN / KEY_UP)
                                                 │   Insert / ClrHome → fake left / right button
                                                 ├─ KBDVECS.mousevec = HandleMousePacket
                                                 │   motion → gMouseDelta; buttons → gMouseButtons,
                                                 │   PostEvent(MOUSE_DOWN / MOUSE_UP / RIGHT_DOWN / RIGHT_UP)
                                                 └─ KBDVECS.joyvec = HandleJoystickPacket
                                                     gJoystick = packet[2]; PostEvent(14)
VBL interrupt ─► TOS VBL queue ─► VblMouseHandler (0x2F28C)
                                    gVblCount++; arrow keys move the mouse (3 px across,
                                    2 down per VBL, 1 with Shift); gMousePos += gMouseDelta,
                                    clamped to 0-319 / 0-199; hourglass cursors flip every
                                    4 VBLs; cursor redrawn with save-under
```

`InitMouseDriver` (0x2F840, ikbd.s) installs all of this; `RemoveMouseDriver` takes it out again. The joystick
packets are posted, but no game code reads `gJoystick` or event 14: steering comes from the mouse and the keys.

### 7.2 The event queue

[`event.c`](../source/dat/src/event.c) is a Macintosh-style Event Manager over a ring of 20 queue elements
(`gEventQueue` 0x37E74). Each holds an `EventRecord` ([`event.h`](../source/dat/src/event.h)):

| Offset | Field | Meaning |
|---|---|---|
| +0 | `what` | 0 null, 1 mouse down, 2 mouse up, 3 key down, 4 key up, 12 right button down, 13 right button up, 14 joystick |
| +2 | `message` | for keys: `(TOS high word) << 16 \| scan << 8 \| ASCII` |
| +6 | `when` | `gVblCount` when posted |
| +10 | `where` | mouse position (`Point` is {h, v}: x first, unlike the Mac) |
| +14 | `modifiers` | `gModifiers`: 0x0080 left button down, 0x0100 Control, 0x0200 Shift, 0x0400 Caps Lock, 0x0800 Alternate |

`PostEvent` appends (a full queue drops the oldest); `gSysEvtMask` lets every event but key-up through, so key-up
events never reach the queue. `GetOSEvent` / `GetNextEvent(mask)` remove events, `EventAvail` peeks, `Button`,
`StillDown`, `WaitMouseUp` and `GetMouse` read the mouse. On an empty queue `GetOSEvent` also drains the GEMDOS
key buffer, so TOS's own buffer never fills.

The game loops call **`GetNextEventHotkeys`** (0x275B4, strbtn.c), not `GetNextEvent` directly. It first steps the
scene animations (`AnimateScenes`), then reads an event and handles the two global keys: Alternate-Q quits to the
desktop, Alternate-M switches the music on and off. Steering in the voyage and the battles goes through
`GetSteeringInput` (0x17E5C, steer.c), which combines the mouse (screen zones, movement or heading, by mode), the
steering keys (`ReadSteeringKeys`, from `gKeyMap`), the fire button (`gFirePressed`), Space for pause and the
right button.

### 7.3 Timing

There is one clock: **`gVblCount`** (0x3820C), counted by the VBL handler, 50 times a second on a PAL machine and
60 on an NTSC one. Everything waits on it by busy-waiting:

| Use | Ticks |
|---|---|
| `WaitTicks(n)` (0x2C8D4), `WaitTicksReg` | waits until `gVblCount` reaches start + n |
| scene animation step (`AnimateScenes`) | every 6th VBL |
| hourglass cursor frame | every 4 VBLs |
| map voyage frame (`MapVoyageEngine`) | at least 3 VBLs |
| sea battle frame (`SeaBattleStep`) | at least 4 VBLs |
| land battle frame (`LandBattleStep`) | 15 VBLs |
| title: picture before credits | 45 |
| "Thank you" before quitting | 300 or a click |
| `WaitClickToContinue` | up to 420, then a reminder |

The sound driver has its own clock, Timer A at 60.24 Hz ([section 10](#10-interrupts-vectors-and-self-modifying-code)).
Random numbers come from XBIOS `Random()` through `XbiosRandom` (0x2C8F0, 16 bits), and `RANDOM(n)` in pirates.h
is `XbiosRandom() % n`. Because the game draws random numbers while it waits, a slower or faster run of the same
career diverges.

---

## 8. Resources and the Mac-like toolbox

### 8.1 The toolbox layer

The game was written against a cut-down copy of the Macintosh toolbox, implemented in C in the game itself. The
calls keep their Inside Macintosh names, but the layouts are the game's own:

| Mac manager | Here | Notes |
|---|---|---|
| Memory Manager | memory.c | handles and pointers, section 3.4 |
| Resource Manager | resource.c, resprot.s, reopen.c, closeres.c | below |
| QuickDraw | qdraw.c, gfxprim.s, blit.s | `GrafPort` is 32 bytes (bitmap, pen, fgColor, bkColor, mode, portRect); `Point` {h, v} and `Rect` {left, top, right, bottom} put x first; `gThePort` is the current port, `SetOrigin`, `GlobalToLocal`, `MoveTo`, `LineTo`, `FrameRect`, `InvertRect` |
| Event Manager | event.c | section 7.2 |
| TextEdit | textedit.c | one editable line: `TENew`, `TEKey`, `TEClick`, `TEIdle` ... |
| Standard File | filesel.c | `LoadFileSelector`, `SaveFileSelector`, with a reply record like the Mac's SFReply |
| Toolbox utilities | toolutil.c | `Munger`, `BlockMove`, `NumToString` |

Text never sits in the program: every message is a `CStr` resource read by `GetCStr` into a handle, every list
(names, ships, ranks, months) a `CSt#` resource read by `FormatIndString`. `FormatCString` / `FormatHandle` fill
in `%s`, `%u` and the game's own format codes; `ShowCStrMenu` / `ShowCStrWindow` (window.c) show them in a framed
text window and return the line clicked.

### 8.2 The resource files

APIRATES.REZ and BPIRATES.REZ are laid out like a Macintosh resource fork: a 16-byte header (data offset, map
offset, data length, map length), the data (each resource a 4-byte length plus its bytes), then the map: a type
list and, for each type, a list of 12-byte references (id, name offset or −1; Anim, MSpr, PalC and Font have names, which the game never reads; attributes, 24-bit data offset,
handle). All values are big-endian, text is Mac Roman.

| Type | A / B | Content |
|---|---|---|
| `Anim` | 7 / 58 | scene pictures with animation groups, LZW-packed |
| `MSpr` | 72 / 71 | sprites: 14-byte BitMap header, 4-plane bitmap, 1-bit mask |
| `Font` | 1 / 0 | the 72 map tiles (8 x 8) |
| `PalC` | 3 / 14 | colour variations for faces and clothes |
| `CStr` | 196 / 0 | messages |
| `CSt#` | 56 / 0 | string lists |
| `City` | 6 / 0 | towns per era (ids 0, 2-6) |
| `Char` | 22 / 0 | starting setups, 17-22 the famous expeditions |
| `Main` | 6 / 0 | 512 bytes of game tables per era |
| `Data` | 4 / 1 | intro and quiz scripts, fencing moves, the world map (A); hidden-site points (B) |

The types are `RT_...` constants in pirates.h (`RT_ANIM` = 0x416E696D = 'Anim'). The formats are in
[`../extracted/README.md`](../extracted/README.md) and [`game_data.md`](../extracted/analysis/game_data.md); the
extracted resources are in `extracted/resources/`.

### 8.3 The Resource Manager

- **`OpenResFile(n)`** (0x285C6) asks for the right disk, opens the file, reads the header and the whole map into
  a pointer block, links it at the head of `gResFileList` (0x32012) and loads every resource marked *preload*
  (attribute 0x04). The first preload from file A also starts a tune if none is playing.
  In the shipped game this function is encrypted on disk and is only repaired by the key-disk check
  ([section 13](#13-the-copy-protection)); `openres.c` is the same logic in plain C for the unprotected build.
- **`GetResource(type, id)`** (0x28990) walks the open files newest first, finds the reference and returns its
  handle, reading the data on first use (`LoadPreloadResource`). Resources marked *purgeable* (0x20) get a
  purgeable handle, *locked* ones (0x10) are moved high and locked.
- **`LoadResource`** reads a purged resource back into its handle; **`ReleaseResource`** frees it and forgets
  the handle. `PurgeResources` empties all unlocked purgeable ones. The helpers `LoadResourceNoPurge`,
  `ReleaseResourceById` and `PreloadResource` (strbtn.c) are what the game code mostly calls.
- **Floppies.** In floppy mode `CloseResFileHandles` closes both files between uses (`fileRef` = −1), and the
  next read re-opens the file through `ReopenResFile`, which asks for disk A or B. On a hard disk the files stay
  open.

### 8.4 LZW pictures

Scenes (`Anim`) and the title are packed with MPS Labs' LZW: 9- to 11-bit codes, no clear code, a dictionary of
2,048 entries (`gLzwPrefix` / `gLzwSuffix` in lzw.s's BSS). `LZW_Decompress` (0x303A0) unpacks into a buffer;
`LoadAnimPicture` (picture.c) then reads the 46-byte header (size, palette, background offset, groups), decodes
the background and every frame from planar PackBits into the 24,400-byte picture buffer, and applies a `PalC`
colour variant. `DrawPicture` shows it; `AnimateScenes` / `RunAnimScript` (anim.c) play each group's little
script of frame letters. Details in [graphics.md](graphics.md).

---

## 9. The three engines

The real-time parts of the game run in three hand-written assembly loops:

| Engine | Address | File | Called by | Runs until |
|---|---|---|---|---|
| `MapVoyageEngine` | 0x2ADBC | mapeng.s | `SailVoyage` | a voyage event (encounter, food, reef, town, menu) |
| `SeaBattleStep` | 0x298BE | seaeng.s | `SeaBattle` | a battle event (for example a hit, contact for boarding, sunset) |
| `MeleeStep` | 0x2BC96 | meleeeng.s | `Melee` | one step of the fight; `ENGINE_CONTINUE` means call again |

The land battle uses the same 160-byte block layout, but its engine `LandBattleStep` (0x15CC8) is C, in
landbtl.c.

### 9.1 The parameter block

Each engine gets one argument, a pointer to a **160-byte engine block**: `VoyageState` (`gVoyageState` 0x3D5B2,
saved with the game), the `SeaBattleBlock`, the melee block, `LandBattleBlock`. The structures are in
[`pirates.h`](../source/dat/src/pirates.h) and, field by field, in
[`sea_battle.md`](../extracted/analysis/sea_battle.md) and
[`land_and_melee.md`](../extracted/analysis/land_and_melee.md). The block holds the engine's whole state
(positions, headings, speeds, counters, the event code), so the engine can return to C and be called again
where it left off. The C side writes the inputs into the block, and the engine reports through
`gEngineResult` (0x3E9BC), whose first byte is the exit code.

The last 32 bytes (+0x80 to +0x9F) are a tail shared by all blocks, filled by `InitBattleStruct` (0x17AAC,
steer.c) with the **A5 offsets** of the tables the engines use:

| Field | Offset | Value | Global reached |
|---|---|---|---|
| `mainOfs` | +0x80 | 0x2788 | `gMainTables` 0x3A4A4 (speeds, AI tables) |
| `spriteFrameOfs` | +0x84 | 0x6772 | `gSpriteFrame` 0x3E48E |
| `moveHistoryOfs` | +0x86 | 0x680E | `gMoveHistory_gLandUnits` 0x3E52A |
| `resultOfs` | +0x8A | 0x6CA0 | `gEngineResult` 0x3E9BC |
| `citiesOfs` | +0x90 | 0x1EB8 | `gCities` 0x39BD4 |
| `skill` | +0x92 | | the enemy's level |
| `partyOfs` | +0x94 | 0x02F3 | `gParty` − 1 (0x3800F) |
| `hiddenSitesOfs` | +0x96 | 0x32AA | `gHiddenSites` 0x3AFC6 |

The callers add their own offsets in the per-engine part, for example `cityOfs` (+0x2E in the voyage block, +0x46
in the sea block) = `(char *)gCurrentCity - ENGINE_BASE`, and `tileMapOfs` = `gScreenTiles - ENGINE_BASE`.

### 9.2 Registers and the 16-bit offset scheme

On entry each engine does:

```
link    a6, $-76               / SeaBattleStep's frame
movem.l d6-d7/a3-a5, -(a7)
movea.l 8(a6), a3              / A3 = the block
move.l  a7, -4(a6)             / the stack pointer to return with
lea     gParty_-0x2F4, a5      / A5 = 0x37D1C, the engine base
lea     -4(a6), a4             / A4 = the soft stack, each frame
```

- **A3** is the block for the whole run; fields are read as `40(a3)` and so on.
- **A5** is the fixed engine base 0x37D1C. A global is reached as `0(a5,d0)` with D0 = an offset field from the
  block plus an index: `A5[block->spriteFrameOfs + i]`. The offset fields are 16-bit `int`s, and
  the base sits so that all of DATA and BSS lies within ±32 KB of it (section 3.2). In C the same thing is
  written `ENGINE_BASE + offset`, and `A5OFS(p)` gives an offset.
- **A4** is a **soft expression stack** inside the engine's frame, starting at fp − 4 and growing down. The
  code evaluates expressions the way a stack machine would: `move d0,-(a4)` pushes a word, `cmp (a4)+,d0` or
  `add (a4)+,d0` pops one. This is why the engines look nothing like MWC output, and why the decompile of them is
  hard to read.
- **Helpers** are called with `bsr` and inherit A3, A4 and A5; they have no frame and save nothing.
- **Exit.** `SeaBattleStepExit`, `MapVoyageEngineExit` and `MeleeStepExit` reload SP from −4(a6), pop the saved
  registers and return from the engine itself. Any helper at any depth can jump there to end the step, like a
  `longjmp`.
- The engines call C functions in the normal way (`jsr`, word arguments on A7, caller pops): `GetSteeringInput`,
  the sprite calls, `PlaySound`, `WaitTicksReg`.

Under `C_CODE` the engines are C (`seaeng.c`, `mapeng.c`, `meleeeng.c`) and keep the scheme: the offsets stay in
the blocks, because saved games hold them. That is why `gParty` must stay in the BSS of module 37 (`mapbss.s`) and
why `linkdat.py` checks after every C_CODE link that every global the engines reach is within the 16-bit range.
[`mwc_library.md`](../extracted/analysis/mwc_library.md) ("Engine A5 offset fields") lists all 67 A5-indexed
sites of the three loops.

---

## 10. Interrupts, vectors and self-modifying code

### 10.1 What the game hooks

| Hook | Installed by | Handler | Purpose |
|---|---|---|---|
| TOS VBL queue (`_vblqueue` 0x456, `nvbls` 0x454): first free slot | `InstallVblHandler` (Supexec) | `VblMouseHandler` 0x2F28C | the VBL counter, mouse position, cursor |
| KBDVECS `ikbdsys` | `InstallKeyboardHandler` | `IkbdSysHandler` 0x2F0B4 | keys, modifiers, key events |
| KBDVECS `mousevec` | `InitMouseDriver` | `HandleMousePacket` 0x2F786 | mouse motion and buttons |
| KBDVECS `joyvec` | `InitMouseDriver` | `HandleJoystickPacket` 0x2F824 | joystick packets (unused) |
| KBDVECS `midisys` (+28) | `MidiInstall` | `MidiSysHandler` 0x2E430 | drains the 30-byte MIDI output ring |
| MFP Timer A, vector 0x134 | `SoundInstallTimerA` | `SoundTimerAInterrupt` 0x2CD42 | the sound driver tick: data register 204, prescaler /200: 2,457,600 / 200 / 204 = 60.24 Hz |
| MFP Timer A, vector 0x134 (temporarily) | `StartDigiTimerA` 0x2E646 | `DigiSampleInterrupt` 0x2E518 | one sample byte per interrupt, at 7.3-15.4 kHz; at the end the 60 Hz tick is restored |
| GEMDOS critical error, `Setexc(0x101)` | `InitSystem` | `DiskErrorAlert` | the game's own disk error box |

Each installer saves the old vector and its remover restores it. Code that touches vectors runs in supervisor
mode through XBIOS `Supexec`. The protected loader adds 14 junk exception vectors (section 13).

### 10.2 Self-modifying code

Four kinds of writes into the code segment
([`self_modifying_code.md`](../extracted/analysis/self_modifying_code.md)):

| Where | What |
|---|---|
| copy protection (one-shot) | the trace vector stored into the code, the `BRA.W` patch at 0x28682, the decryption of `OpenResFile`, wiping the decryptor and `DiskProtectionCheck` afterwards |
| sound interrupt switch | the first words of `SoundUpdateAll` (0x2CD7E / 0x2CD80) are patched between `NOP` and `RTS`: a cheap lock, the interrupt keeps firing but returns at once while a sound is started or the sound is off |
| line drawing | `DrawLineLow` copies the plane-setting instructions for the current colour (`BSET`/`BCLR`/`BCHG`, from tables at 0x300A0 and 0x302A0) into its own inner loop before drawing |
| tune 17 | `MakeTune17PlayOnce` patches the tune's data so that it plays once instead of looping |

`SetPixel` (0x2E836) also jumps straight into the opcode table by pushing an address and executing `RTS`.

---

## 11. Graphics and sound in brief

**Graphics** ([graphics.md](graphics.md)). The screen is 320 x 200 in 16 colours, 4 interleaved bit planes, 160
bytes a row. `gfxprim.s` has the primitives (lines, pixels, rectangle fill and invert, the 8-pixel proportional
font `DrawText`, `CopyBitsLow`); `blit.s` the dissolve fade `DissolveCopy`, the masked sprite blit
`DrawMaskedBitmap`, colour replacement, screen copy and fill. On top of them: qdraw.c (ports), sprite.c (16
masked sprites drawn over the off-screen copy of the screen; slots 8-15 are moved by the engines through
`gSpriteFrame`), picture.c and anim.c (scenes), mapview.c (the map as 25 rows of 40 tiles of 8 x 8 pixels in
`gScreenTiles`), sparkle.c (glitter on the water), window.c (text windows). The six mouse cursors are 16 x 20
pixels in `gCursors`.

**Sound** ([sound.md](sound.md), [music.md](music.md)). `PlaySound(n)` (0x2CBD2) knows 24 sound numbers, among them ten
tunes (12-21), six synthesised effects and five digitised samples. The tunes are three-voice note lists played on the
YM2149 sound chip from the 60.24 Hz Timer A tick, and the same notes are sent to the MIDI port. The samples are 8
bits, played through the chip's three volume registers from a second Timer A handler. soundsel.c picks a tune for
a scene from a small table by group (1-4) and index (0-3).

**Game rules** ([game.md](game.md)). The formulas are in the C modules of the career, town and battle groups;
[`game_rules.md`](../extracted/analysis/game_rules.md) collects them.

---

## 12. Saved games and the Hall of Fame

### 12.1 SaveGame.PIR

`SaveGameDialog` (0x243AA, savegame.c) is reached from the travel menu in a town ("Save game"). It asks for a
name (default `SaveGame.PIR`), writes the header, adds a temporary `LOG_SAVED` entry to the ship's log, writes the
state and removes the entry again. The file is raw memory:

| Part | Address | Bytes | Content |
|---|---|---|---|
| tag | | 4 | `'mPir'` (0x6D506972) |
| length | | 2 | length of the description, with its NUL |
| description | | n | the text shown by the load menu, for example "Incognito in St. Kitts (1660) / Apprentice; 200 gold pieces." |
| 1 | 0x3E4A6 | 260 | `gPlayerState`: difficulty, gold, ranks, reputation, skill, era, name ... |
| 2 | 0x38010 | 28 | `gParty` |
| 3 | 0x3802C | 84 | `gOtherParties[3]` |
| 4 | 0x3AFC6 | 24 | `gHiddenSites` |
| 5 | 0x3D5A4 | 8 | the governor's mission |
| 6 | 0x3D758 | 24 | saved and loaded, never used |
| 7 | 0x3AFA6 | 32 | the villains |
| 8 | 0x3A484 | 8 | prisoners |
| 9 | 0x3D654 | 2 + 4 x count | the ship's log (`gLogCount`, up to 64 entries {day, type, param}) |
| 10 | 0x39BB2 | 1,210 | `gCityData`: the era's towns as changed by play |
| 11 | 0x3D5B2 | 160 | `gVoyageState`, the map engine's block |
| 12 | 0x3AFDE | 168 | 42 towns x 4 portrait variants |

The fixed part is 2,008 bytes plus 4 per log entry. `ReadSaveGame` (0x248D2) reads the same blocks back;
`InitLoadedEra` and `RestoreStateAfterLoad` rebuild what is not stored (date from the last log entry, the era's
`Main` table, the map). Because block 11 holds engine offsets and the blocks are raw memory, saves do not carry
over between the original and a `C_CODE` build. The load dialog lists the `*.PIR` files of the current folder
(`ScanSaveFiles`, filesel.c). [`extracted/analysis/tools/savegame.py`](../extracted/analysis/tools/savegame.py)
prints and edits saves. Field-level detail: [`game_data.md`](../extracted/analysis/game_data.md).

### 12.2 HALL_O_F.AME

Ten entries of 16 bytes: name (12 bytes), final title (word, an index into `CSt#` 262, from King's advisor down
to Beggar) and score in pirate points (word). `HallOfFame(title, score)` (0x24BDC) opens the file read-write,
creating it if needed (`ReadHallOfFame`, after making sure the disk-B file is open), inserts the player before
the first lower score, shows the table with the new entry highlighted, and writes it back if it changed. From the
title menu it is called with `HOF_SHOW_ONLY`. A decoded copy of the shipped table is
[`../extracted/data/hall_of_fame.txt`](../extracted/data/hall_of_fame.txt).

---

## 13. The copy protection

The full story is in [`disk_protection.md`](../extracted/analysis/disk_protection.md); in short, it has four
layers that depend on each other:

1. **The loader's junk vectors.** `InstallJunkVectors` (vectors.s) replaces 14 exception vectors (illegal
   instruction, trace, TRAP #0, #3-#12, #15) with odd values taken from the copyright string, so a debugger's
   breakpoint or single step ends in an address error. The game checks them: `VerifyLoaderVectors_A` and `_B`
   compute CRCs over the vectors (expected 0x64A5 and 0xB52C), called from main.c, system.c, monthly.c, quiz.c,
   town.c and tavern.c. A failed check fills memory from 0x800 with `$4ED0` and crashes.
2. **The key track.** `DiskProtectionCheck` (0x1F37A, diskchk.s) reads track 79 of disk A with `Floprd`,
   including the overlapping and wrap-around sectors 245-247, and folds them, its own code and the loader's trace
   vector into a CRC. The result is the key 0x3E0F. It is never compared with anything; it is used to decrypt.
   The routine returns 16 bytes past its return address, skipping a decoy comparison with 6969.
3. **The self-decrypting OpenResFile.** `OpenResFile` first adds a CRC of the protection code (0xB083) to the word
   at 0x28682, which turns a Line-A trap into the `BRA.W` that leads to the key-disk check. With the key,
   `DecryptOpenResFile` (0x286E8) repairs the words that read the resource map and link it into `gResFileList`.
   Then it wipes the decryptor and `DiskProtectionCheck`. With a wrong key, resources do not load. After showing
   the original disk once, the player may continue with a backup copy.
4. **Tamper checks.** CRCs over the protection code in `main` (0xC613), `InitSystem` (0x574C), over the CRC
   routine itself in `ShowShipsLog` (0x187C0, expects 0xBDC8) and `Melee` (0x2129E, expects 0x3FB5); a mismatch ends the game with `Pterm(2)`.

Besides the disk, the **manual quiz** in `RunIntroScript` asks a question from the manual. A wrong answer
(`CheckQuizAnswer`, quiz.c) does not stop the game: the career starts on the hardest level, broke, wounded, and in
an intro fight that cannot be won.

---

## 14. Build variants and how to build

### 14.1 The switches

The source compiles to the shipped game by default. Four preprocessor switches, defined in
[`pirates.h`](../source/dat/src/pirates.h) (and `COPY_PROTECTION` also in [`prg/main.c`](../source/prg/main.c)),
select variants. Each variant sits under `#if`, next to the original under `#else`, so the default build sees
exactly the original tokens.

| Switch | Default | With 1 (or 0) | Output |
|---|---|---|---|
| `COPY_PROTECTION` | 1 | 0: no key-disk check, no encrypted `OpenResFile` (diskchk.s, tramp.s, resprot.s and trace.s are left out, openres.c takes their place), no tamper or vector checks, every quiz answer counts as right; the loader installs no junk vectors (vectors.s left out). Runs from any folder or hard disk. Build loader and game with the same setting. | `build/noprot/` |
| `FIX_BUGS` | 0 | 1: the bugs of [`original_game_bugs.md`](../extracted/analysis/original_game_bugs.md) that lie in C are fixed, each under `#if FIX_BUGS` | `build/fixed/`, `build/noprot_fixed/` |
| `C_CODE` | 0 | 1: the ten assembly modules are replaced by C, with the same functions, names and data. Needs `COPY_PROTECTION` 0. With `FIX_BUGS` too, the bugs in the assembly are fixed as well. `--c-code=seaeng,asmutil` replaces only some modules (with bridges `x<stem>.s`). The loader: `mwcbuild.py prg --c-code` replaces `linea.s` and `vectors.s` with C; this one also builds with the protection. | `build/noprot_ccode/`, `build/ccode/` (the protected C loader) |
| `C_CHECK` | 0 | 1: a test build that links each assembly module with its C version; every call of 21 checked functions runs both from the same memory state and compares memory, stack and screens | `build/noprot_ccheck/` |

Only the default build is compared with the shipped files; the variants are not meant to match.

### 14.2 How to build

The build runs the real MWC 3.0.5 toolchain inside the Hatari emulator, driven by the `hatari_mcp` package. The
toolchain is not in the repository; it is read from the MWC installation outside it. From the hatari-mcp
checkout:

```bash
# the loader (about a minute); add --no-protection for the unprotected one
uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/mwcbuild.py prg

# the game (about 3 minutes); options --no-protection, --fix-bugs, --c-code[=list], --c-check[=list]
PIRATES_TREE=/Users/sarnau/Downloads/Pirates-AtariST-recon/source/build/tree_L \
    uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/linkdat.py
```

`linkdat.py` compiles all modules with `cc -c` in one emulator boot (filesel.c and closeres.c through `cc -S`,
a small hand edit by `handedits.py` and `as`, because no C form gives two of their instructions), links them in
module order with `crts0.o`, libm 2.1.7, libc 3.0.5 and `commons.o`, strips the result and compares it section by
section with `extracted/files_DiskA/PIRATES.DAT`. The output is `source/build/PIRATES.DAT`, plus `pirates.unx`
with symbols. `PIRATES_TREE` names the toolchain tree to use; give each parallel run its own.

To work on one module: `trymodule.py <name>.c -S` compiles it and diffs it function by function against the
shipped binary (`objdiff.py`); repeat until it prints `MATCH`. The facts that byte identity depends on are in
[`../source/README.md`](../source/README.md).

---

## 15. How to find things

**By name or address.**
- [`source/tools/names_dat.tsv`](../source/tools/names_dat.tsv): every named function and data label of
  PIRATES.DAT (1,237 rows: name, hex address without `0x`), exported from Ghidra. `names_prg.tsv` is the
  loader's. Example: `grep -w MapVoyageEngine source/tools/names_dat.tsv` gives `2adbc`.
- [`source/dat/modules.tsv`](../source/dat/modules.tsv): every function with its address, module number and C or
  asm; the module number leads to the file in section 4.
- In the source: a C function starts at the beginning of a line, `grep -n '^MapVoyageEngine(' source/dat/src/*.c`;
  an assembly routine is a label with a trailing underscore, `grep -n 'MapVoyageEngine_:' source/dat/src/*.s`.
  Every function has a header comment; file headers give the module's address range, assembly labels their
  address.

**The decompile and the listing** (`extracted/analysis/decompiled/`):
- `PIRATES_DAT.c`: the Ghidra decompile of all 653 functions, with names, types and the source comments. Each
  function starts with a line `// ===== Name @ 000xxxxx`. It is good for an overview, least reliable in the
  assembly parts and occasionally wrong in compiled C; the source wins.
- `PIRATES_DAT.lst`: an objdump disassembly of the relocated image, one instruction per line by address, without
  labels. Search for `   2adbc:` to land on an address.
- `PIRATES_PRG.c`: the loader's 36 functions.

**Ghidra.** The Ghidra project "Pirates" was built from `extracted/ghidra_input/` (both programs relocated to base
0x10000, BSS included) and annotated by the 174 scripts in `extracted/analysis/ghidra_scripts/` (names, types,
the source comments, library symbols, MWC doubles, engine offset comments, SMC bookmarks). The source and Ghidra
use the same names for functions, enums and constants; `ghidra_renames.tsv` lists the 93 cases where Ghidra's
name came first.

**References.** [`mwc_library.md`](../extracted/analysis/mwc_library.md) is the per-function and per-structure
reference of the whole program; search it, it is long. `source/tools/refs.py` lists every relocated long of
PIRATES.DAT with the function it sits in and what it points to, which answers "who refers to this address".

**The tools** in [`source/tools/`](../source/tools/):

| Tool | Use |
|---|---|
| `mwcbuild.py`, `linkdat.py` | build the loader and the game (section 14) |
| `trymodule.py`, `objdiff.py` | compile one module and compare it with the shipped binary |
| `mwcenv.py`, `mwcobj.py` | the toolchain under Hatari; readers for MWC objects and GEMDOS programs |
| `dis2mwc.py` | convert a range of the listing to MWC assembler source |
| `gencommons.py` | generate `commons.s` from the Ghidra labels |
| `handedits.py` | the two hand edits of compiler output |
| `libcheck.py` | compare the library functions of a test link with the game |
| `refs.py` | relocations with source function and target |
| `exportcomments.py` | export the source's function comments for Ghidra |
| `checkaddrs.py` | check every address written in the sources and docs against Ghidra |

The extraction tools (resources, pictures, sprites, sound, maps, saves) are in `extracted/analysis/tools/`;
[`../extracted/README.md`](../extracted/README.md) lists them.

**Running it.** To watch the program in the emulator, convert addresses with run-time = Ghidra − 0x4A02
(section 3.3). [`runtime_verification.md`](../extracted/analysis/runtime_verification.md) describes how the
formulas and bugs were checked that way.

---

## 16. Where to look

Source:
- [`source/README.md`](../source/README.md): the rebuild, the toolchain facts, the variants and their tests.
- [`source/dat/modules.md`](../source/dat/modules.md), [`modules.tsv`](../source/dat/modules.tsv): the module
  map, the data map, the layout rules of the linker.
- [`source/dat/idioms.md`](../source/dat/idioms.md): how MWC 3.0.5 turns C into instructions, and the
  assembler's quirks.
- [`source/dat/src/pirates.h`](../source/dat/src/pirates.h), [`qdraw.h`](../source/dat/src/qdraw.h),
  [`event.h`](../source/dat/src/event.h): types, constants, globals.
- [`source/prg/main.c`](../source/prg/main.c), [`source/dat/src/main.c`](../source/dat/src/main.c),
  [`system.c`](../source/dat/src/system.c), [`career.c`](../source/dat/src/career.c): start-up and the career
  loop.

Analysis:
- [`extracted/README.md`](../extracted/README.md): the files, the resource formats, the compiler identification.
- [`mwc_library.md`](../extracted/analysis/mwc_library.md): the reference for every function and structure.
- [`game_data.md`](../extracted/analysis/game_data.md): map, towns, setups, game state, save format.
- [`sea_battle.md`](../extracted/analysis/sea_battle.md), [`land_and_melee.md`](../extracted/analysis/land_and_melee.md):
  the engine blocks and battle logic.
- [`disk_protection.md`](../extracted/analysis/disk_protection.md),
  [`self_modifying_code.md`](../extracted/analysis/self_modifying_code.md): protection and code patching.
- [`runtime_verification.md`](../extracted/analysis/runtime_verification.md): what was checked in the emulator.
- [`original_game_bugs.md`](../extracted/analysis/original_game_bugs.md): the bugs and their fixes.

The other documents in this folder: [graphics.md](graphics.md), [sound.md](sound.md), [music.md](music.md),
[game.md](game.md).
