# Pirates! (Atari ST) — rebuildable source

C and assembly source that the original compiler turns back into the shipped binaries, **byte for byte**.

The documentation of the program, its graphics, sound and music, the game rules and a strategy guide is in
[`../docs/`](../docs/README.md).

| Program | Status | Source |
|---|---|---|
| `PIRATES.PRG` (loader, 2,143 bytes) | **byte-identical** (SHA-1 `89554392f4440fc963b39c24de20521168694348`) | `prg/main.c`, `prg/linea.s`, `prg/vectors.s` (C_CODE: `prg/linea.c`, `prg/vectors.c`) |
| `PIRATES.DAT` (the game, 169,339 bytes) | **byte-identical** (SHA-1 `8d874a32923a9504aeadb5bd78b29e0d381c36b7`) | `dat/src/`: the 46 modules as 37 C and 14 assembly files (module 34 is split into six), the shared headers `pirates.h`, `qdraw.h`, `event.h`, `textedit.h` and `strbtn.h`, and the generated `commons.s`. See also the module map `dat/modules.md` and the idioms `dat/idioms.md` |

## Building

The build runs the real Mark Williams C toolchain inside the Hatari emulator, driven by the `hatari_mcp` package:

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/mwcbuild.py prg
```

`tools/mwcbuild.py`:
1. Installs MWC 3.0.5 into a fresh temporary tree, following its `INSTALL.DAT`.
2. Mounts that tree as drive C: and runs `cc -o pirates.prg main.c linea.s vectors.s`, then `strip pirates.prg`.
3. Copies the result to `build/` and compares it with `extracted/files_DiskA/AUTO/PIRATES.PRG`.

A build takes about a minute. The toolchain itself is not in this repository: it is read from `/Users/sarnau/Hatari_C/Compiler/Mark Williams C/`.

**PIRATES.DAT:**

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && PIRATES_TREE=/Users/sarnau/Downloads/Pirates-AtariST-recon/source/build/tree_L uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/linkdat.py
```

`tools/linkdat.py` takes about 3 minutes:
1. Compiles the 46 modules of `dat/src` and `commons.s` with `cc -c`, in one emulator boot. `filesel.c` goes through `cc -S`, a hand edit (`tools/handedits.py`) and `as`, in a second boot.
2. Links them in module order, the way `cc` drives `ld`: `ld -X -o pirates.dat crts0.o <46 modules> libm217.a libc.a commons.o`.
3. Strips the result and compares it, section by section, with `extracted/files_DiskA/PIRATES.DAT`.

The result is copied to `build/PIRATES.DAT`; `build/pirates.unx` is the unstripped link, with symbols.

## The toolchain, as established by the rebuild

- **Compiler, assembler, linker and libc:** Mark Williams C **3.0.5**. Its code generator matched every test function instruction for instruction (`GetTerrain`, `SetPt` and `SubPt` from the game, and the whole loader).
- **Start-up code:** `crts0.o` from MWC **2.1.7**. The 3.0.5 one differs.
- **Driver:** a plain `cc` with no options. The default flags (`D220000000000000`) are enough: no `-O`, no `-VPEEP` and no PC-relative addressing.
- **Link order:** command-line order, for `.c` and `.s` alike. The loader is `crts0.o main.o vectors.o libc.a`. The game is the 46 modules in text order, then `libm.a` (2.1.7) and `libc.a`, then `commons.o`.

## What the game's link had to get right

- **Uninitialised globals.**
  - In the original they are commons: `ld` places them after all BSS (0x39BAE–0x3EFCE) in the order of a hash of their names, and the names are lost.
  - The rebuild instead defines the whole region in `dat/src/commons.s`, a BSS-only module linked after libc, so its BSS starts at 0x39BAE. Every label in it sits at its original address. The file is generated from the Ghidra labels by `tools/gencommons.py`.
  - No C module may define a common itself: this `ld` reserves space for a common even when another object defines the symbol. The C modules only declare these globals `extern`.
- **The engines' A5 base, 0x37D1C,** lies inside town.c's static `gMerchantPictureVariants`, so it has no symbol of its own. The C and assembly modules reach it as `gParty − 0x2F4` (gParty is at 0x38010).
- **The hand edit in `filesel.c`.** In `ScanSaveFiles`, `Fsfirst` and `Fsnext` share one test of d0. No C form compiles to that, so the build compiles the module with `cc -S` and replaces the bottom test with a branch (2 bytes). `CloseResFileHandles` (`closeres.c`) gets a second edit of the same kind: `tst` + `nop` instead of a 6-byte `cmpi`.
- **The protection needs no post-link step.** `resprot.s` holds `OpenResFile` encrypted, as it is on the disk, so the CRC-checked bytes come out the same.
- **Symbol names** are cut to 16 characters (name + `_`). Names that would collide are renamed and listed in `tools/names_alias.tsv`.
- **Post-processing:** the shipped binary was run through `strip`. That is why its symbol area holds exactly the 48-byte object header with flag 0x0400 set.

## What the loader source had to get right

These are the details that decide byte identity. Each was found by diffing a build against the original.

- **`long _stksize = 640;`** is defined in `main.c`, ahead of the copyright string. Without it the library's 2 KB default is linked, and the data segment shifts.
- **Data order follows module order.** crt0's data comes first, then `_stksize` and `copyright[]` (main.c's initialised data), then main.c's string literals, then the library's. Literals are never pooled: `Pexec(0, "PIRATES.DAT", "", "")` has two separate `""`.
- **Statement shapes:**
  - `dst = Physbase(); dst += 32;` gives `adda.w #32,a4`, while `Physbase() + 32` would add in D0.
  - The copy loop's increment is `row++, dst += 64`.
  - The fade writes `*p & mask | tmp << n`: the order of the operands decides the register order.
- **Register variables** are allocated in declaration order: D7, D6, D5, D4, then A5, A4. The loop bounds 192 and 96 live in registers (`h`, `w`), which is why the original compares against D5 / D4.
- **Absolute short addressing:** the 3.0.5 assembler has none (the manual's `e:s` suffix is rejected), but the original vector code uses it. Those 14 instructions are written as `.word` with the mnemonic in a comment.
- **Assembler syntax:** `/` starts a comment, `$` marks immediates, and C names get a trailing `_`.

## Tools (`tools/`)

| File | What it does |
|---|---|
| `mwcbuild.py` | Builds a target (now `prg`) from a fresh toolchain tree, strips it and compares it with the original. `--no-protection` and `--c-code` build the variants. |
| `mwcenv.py` | The toolchain under Hatari for scripts. `Tree()` keeps a cached install in `build/tree` (`crts0.o` from 2.1.7, plus 2.1.7's libm as `lib\LIBM217.A`). `batch([...])` writes the commands into msh's `PROFILE`, boots once and runs them all. One boot with two compiles takes about 6 s. |
| `mwcobj.py` | Readers for MWC objects (`l.out`: middle-endian longs, 22-byte symbols, 5- or 7-byte relocations) and GEMDOS PRGs, including the relocation table. |
| `objdiff.py` | Compares a compiled object with PIRATES.DAT (or `--prg` another binary). It anchors the module on its first known function, then compares the code with relocated longs masked. It also checks that the relocation positions agree, that each relocated long points at the right symbol (one base per segment, externals by name), and that the module's initialised data matches. |
| `libcheck.py` | Compares the library functions of an unstripped test link with the game, by name. |
| `refs.py` | Every relocated long of PIRATES.DAT, with the function it sits in and its target. |
| `names_dat.tsv`, `names_prg.tsv` | Every named function and data label (exported from Ghidra by `extracted/analysis/ghidra_scripts/ExportSymbolsTsv.java`). |

**Library check (done):** a test program linked as `crts0.o` (2.1.7), the C module, `libm.a` (2.1.7) and `libc.a` (3.0.5) reproduces crt0 (0x10000–0x10121) and **all 81 library functions** (0x304D4–0x31BCF) of PIRATES.DAT byte for byte, with relocations masked. The game's own code is therefore 0x10122–0x304D3.

**Where the compiler puts things** (from `cc -S` probes):
- **Code:** `.shri`.
- **Switch jump tables:** `.shrd`, emitted at the function that uses them.
- **Double constants:** a per-module `.link` pool, used through a pointer (`pea L10001; jsr dlmul`). Each constant is emitted at its first use and shared within the module. A double whose low long is zero is inlined as an immediate instead.
- **Initialised globals:** `.prvd`, at their definition.
- **String literals:** `.strn`, where they occur. They are never pooled.
- **Statics:** `.bssd`, in source order.
- **Uninitialised globals:** `.comm`, allocated by `ld`.

## Building without the copy protection

`COPY_PROTECTION` (default 1) decides whether the protection is built. With 0, both programs are built without it. They are not the original binaries, but they run from any disk or folder.

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/mwcbuild.py prg --no-protection
```

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && PIRATES_TREE=/Users/sarnau/Downloads/Pirates-AtariST-recon/source/build/tree_N uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/linkdat.py --no-protection
```

Both write to `build/noprot/`. Build the loader and the game with the same setting, because the protected game checks the vectors that the protected loader installs.

| Protection | With `COPY_PROTECTION=0` |
|---|---|
| Track-79 key-disk check, run-time patch, self-decrypting `OpenResFile`, "insert your key disk / backup copy" prompts, wiping of the protection code, check B | `openres.c`: a plain C `OpenResFile`, the decrypted logic only. `diskchk.s`, `tramp.s`, `resprot.s` and `trace.s` are left out of the link. |
| CRC checks of the protection code (`main.c`, `system.c`, `career.c`, `melee.c`): `Pterm(2)` on a mismatch | removed |
| Checks of the loader's junk vectors (`VerifyLoaderVectors_A/B` in `main.c`, `system.c`, `monthly.c`, `quiz.c`, `town.c`, `tavern.c`) | removed |
| PIRATES.PRG's junk bus, trace and trap vectors (`InstallJunkVectors` / `RestoreVectors`) | not installed, and `vectors.s` is left out of the link (the Line-A mouse calls are in `linea.s`); the loader is 1,972 bytes |
| The manual check (`CheckQuizAnswer`, quiz.c): a wrong answer starts the career on the hardest level, broke, wounded, and in an intro fight it cannot win | every answer counts as right (the question is still asked) |
| The key-disk prompt texts (`filesel.c`) | left out |

The C sources use `#if COPY_PROTECTION`, and the default build sees exactly the tokens it did before, so it stays byte-identical. The assembler has no conditionals, so `linkdat.py` swaps the protection-only `.s` files for `openres.c` (`PROTECTION_FILES`, `NOPROT_REPLACES`), and `mwcbuild.py` leaves out the loader's `vectors.s` (`protection_files`).

**Tested in Hatari:** the unprotected PIRATES.PRG and PIRATES.DAT were run from a plain folder mounted as C:, with no disk at all. They show the title, reach the main menu, start a career (period, nation, name, difficulty, skill), get through the intro and the quiz with an arbitrary answer, and start the duel for the ship. With the loader stripped of `vectors.s` the game reaches Port Royale, and the bus, trace and trap vectors stay as TOS set them throughout. The pictures and the sword-fight sprites come from both resource files.

**Saving and loading, also without protection, from the folder (hard-disk mode):**
- **Saving:** in St. Kitts, "Check information" → "Save game" wrote `SaveGame.PIR` (2.1 KB) into the folder. It starts with the `mPir` signature and the description "Incognito in St. Kitts (1660) / Apprentice". "Apprentice" also shows that the wrong quiz answer cost nothing.
- **Loading:** after a fresh boot, "continue a saved game" lists `SAVEGAME.PIR` with its details ("Apprentice; 200 gold pieces"). Load returns to the St. Kitts town menu with the saved state: Jun 30, 1660; English Letter of Marque; 200 gold; "promising apprentice".
- **Screenshots:** `extracted/analysis/images_runtime/noprot_*.png`.

## Building with the original bugs fixed

`FIX_BUGS` (default 0) switches the fixes in. With 1 the game is built with the bugs of `extracted/analysis/original_game_bugs.md` fixed, wherever the code is C. Each fix sits under `#if FIX_BUGS`, next to the original code under `#else`. So the default build sees exactly the original tokens and stays byte-identical.

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && PIRATES_TREE=/Users/sarnau/Downloads/Pirates-AtariST-recon/source/build/tree_N uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/linkdat.py --no-protection --fix-bugs
```

`--fix-bugs` can also be used on its own. The output goes to `build/fixed/` or `build/noprot_fixed/`. Every entry in the bug list has a `**FIX_BUGS:**` line saying what its fix does, or why it is not fixed.

| Fixed | Not fixed |
|---|---|
| **Real bugs:** 1.1 plunder gold cap; 1.2 mission attitude; 1.3 the squares beside a town; 1.4 villains and garrisons; 1.5 villainPresent; 1.6 dividing the party; 1.7 fort landing fame; 1.9 DrawWrappedLines; 1.11 the January start; 1.12 crew share; 1.13 fame wrap; 1.16 the next voyage starts where PlacePartyNextToTown put the party; 1.17 land-battle damage in 32 bits; 1.18 the mutiny duel no longer replaces the voyage event. **Quirk:** 3.10 the odd cannon the trade screen dropped | **In assembly, fixed only with `C_CODE` (below):** 1.10 (gfxprim.s), 2.6 (seaeng.s), and the LZW / MIDI parts of 2.7. **1.14** PlaceCastawayOnIsland: a working search only finds inlets the ship cannot leave. |
| **Latent bugs:** 2.1 save-file lengths; 2.2 resource lengths (unprotected build only, because resprot.s branches into resource.c at fixed offsets); 2.3 NearestTown; 2.4 home-town test; 2.5 map piece; 2.7 picture buffers (the C parts); 2.8 Munger hang | **Quirks (section 3):** left as they may be intended, except 3.10 |

**Tested in Hatari (unprotected, fixed against unfixed):**
- **Results:** every fix in the table works; the numbers are in `extracted/analysis/runtime_verification.md` ("FIX_BUGS test") and the screenshots in `images_runtime/fix_*.png` (1.16: `fix116_*.png`).
- **Changed after the test:**
  - 1.14 was dropped (screenshots `dropped_fix_1.14_*`).
  - 1.6 now refuses to divide a party that cannot man every ship. An earlier fix left the main party with one man, which lost the last ship.
- **Corrupted data:** 2.2 and 2.7 were tested with deliberately corrupted copies of APIRATES.REZ (`images_runtime/fix22_*.png`, `fix27_*.png`). 2.7's fix needed a repair in LoadAnimPicture (see the bug list).
  - 1.16 and 1.17 were fixed after the first test, and tested (`fix116_*.png`, `fix117_*.png`).
  - 1.18 and 3.10 were fixed on 25 Nov, and tested (`fix118_*.png`, `fix310_*.png`).

## Building with C instead of assembly (`C_CODE`)

`C_CODE` (default 0) replaces the ten assembly modules of the game with C. With 1, `linkdat.py` links `seaeng.c`
… `lzw.c` in their place: the same functions, under the same names, in plain C, including all their data (fonts,
cursors, tunes, the digitised samples, generated from the `.s` files). The protection is hand-written assembly that
checksums and patches itself, so `C_CODE` needs `COPY_PROTECTION 0`, and `--c-code` switches it off. The hand edits
of compiler output (`tools/handedits.py`) are left out too.

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && PIRATES_TREE=/Users/sarnau/Downloads/Pirates-AtariST-recon/source/build/tree_C uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/linkdat.py --c-code [--fix-bugs]
```

The output goes to `build/noprot_ccode/` (`noprot_ccode_fixed/`).

**The loader in C.** `mwcbuild.py prg --c-code` links `prg/linea.c` and `prg/vectors.c` in place of the two `.s` files,
so the loader is all C. Add `--no-protection` to build the loader for the C game (into `build/noprot_ccode/`, next to
it, without `vectors.c`). Without `--no-protection`, the output goes to `build/ccode/`. That loader still installs
the junk vectors, so it runs the original, protected PIRATES.DAT.

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/mwcbuild.py prg --c-code [--no-protection]
```

- `vectors.c`: the supervisor half of `InstallJunkVectors` / `RestoreVectors` is a static function run with
  `Supexec`. The assembly instead calls Supexec with its own return address (`SupexecRestOfCaller`). Each vector is
  written with bit 0 already set, where the assembly writes it and then ORs bit 0 in.
- `linea.c`: C cannot produce a Line-A opcode, and the compiler has no inline assembly. So the opcodes (`A000 A00A
  4E75`, `A009 4E75`) sit in a word array that the C calls as a function. The 68000 has no instruction cache.
- Size: 2,241 bytes with the protection (the original is 2,143), 2,002 bytes without it.

**Tested in Hatari (25 Nov):**
- **With the original game.** The protected C loader ran with the original PIRATES.DAT and key disk A. At the main
  menu, all 14 vectors were the same as with the original loader, and the trace vector had been cleared by the disk
  check. A career got through the title, the intro and the quiz, which means vector checks A and B passed. Run with
  the unprotected loader, the original game goes black, so the checks are active.
- **Restoring the vectors.** A stand-in PIRATES.DAT that exits at once left all 14 vectors as TOS had set them, with
  either loader.
- **The Line-A mouse hide.** Line-A's `M_HID_CNT` was 1 after either loader.
- **The full C build.** The unprotected C loader with the C game reached Port Royale from a plain folder.

`runtime_verification.md` ("The loader in C") has the details.

| Assembly module | C | What stays assembly, and why |
|---|---|---|
| `seaeng.s` sea battle, `meleeeng.s` sword fight | `seaeng.c`, `meleeeng.c` | nothing |
| `mapeng.s` map voyage | `mapeng.c` + `mapbss.s` | `mapbss.s`: gParty and gOtherParties, 112 bytes of BSS, no code. The engines reach their globals as gParty − 0x2F4 + a 16-bit offset, so gParty must lie in module 37's BSS as in the original; an uninitialised C global is a common that `ld` places after all BSS, an initialised one goes in front of every module's BSS |
| `asmutil.s`, `lzw.s`, `blit.s` | `asmutil.c`, `lzw.c`, `blit.c` | nothing |
| `gfxprim.s` drawing | `gfxprim.c` | nothing; the self-modifying plot code is plain C |
| `ikbd.s` keyboard, mouse, cursor | `ikbd.c` + `ikbdvec.s` | `ikbdvec.s`: the three KBDVECS entries, which TOS calls with the packet in A0 |
| `sound.s` sound driver, `mididigi.s` MIDI and samples | `sound.c`, `mididigi.c` + `sndvec.s` | `sndvec.s`: the two MFP Timer A interrupt entries (end in `rte`), reading and setting SR |

- **Bugs:** with `--fix-bugs` too, the bugs that lay in the assembly are fixed (1.10, 2.6, the LZW and MIDI parts of
  2.7; see the table above and `extracted/analysis/original_game_bugs.md`). Quirk 3.1 is confirmed unintended but left.
- **Mixed builds:** `--c-code=seaeng,asmutil` replaces only the listed modules. Where the remaining assembly calls a
  converted module in its own way (register arguments, registers it expects kept, machine-code tables it copies), the
  module's bridge `x<stem>.s` (`xasmutil.s`, `xblit.s`) is linked; the full build needs none. `sound`+`mididigi` and
  `gfxprim`+`ikbd` are converted together.
- **The engine offsets:** after every `C_CODE` link, `linkdat.py` checks that each global the engines reach as
  ENGINE_BASE + a 16-bit offset is within range (the full build: −0x6CD6 … +0x7AA6).
- **Saved games** do not carry over between the original and a `C_CODE` build: the data moves, and the saved state
  holds engine offsets.
- **Not the original:** like the other variants, the result is not compared with the shipped file.

**How it was checked:**
- **Function by function:** each module was written against its `.s` file and tested with a differential program
  under Hatari that links both and compares memory and results: 0 differences in about 2.3 million checks for the
  utilities and LZW (all 66 LZW pictures of the game included), 47,902 drawing and input operations, 1,934 blits,
  616 sword-fight trials. These four differential tests are in [`tests/`](tests/README.md) and run from there against the current
  sources (`tests/run.py all`, about 11 minutes); on 25 Nov all four gave the same counts with 0 differences, and a
  deliberately broken `SDivThunk` was caught (2 differences).
- **In the game,** each module alone and all ten together, against the unprotected assembly build with the same
  random seed and the same input: per-frame dumps of the engines (about 4,000 sea-battle frames in 16 scenarios, 10
  voyages, 5 fights), the YM register writes of all 24 sounds per Timer A tick, the MIDI bytes, screenshots. All
  identical, except where timing decides (how many random numbers the slower build draws while a screen waits, where a
  sample is cut off by the next one).
- **Why a C_CODE career drifts from the same seed:** every XBIOS Random() call was logged with its caller from the
  start of the game to the first town, in the assembly and the full C build, with the TOS seed set at InitSystem.
  The two sequences are the same call for call (RandomMod's 128 calls in the intro duel are MeleeRandom in the C
  engine), except one RunAnimScript call fewer in the C build: AnimateScenes steps the town picture every 6th VBL of
  real time, so the slower build gets one animation step fewer before the scripted click, and every later random
  number moves by one. The original does the same when a player looks at the picture longer. Timing, not logic.
- **The check build** (`--c-check`, `C_CHECK 1`, a test build): `dat/src/ccheck.c` and `ccheckv.s` link each
  assembly module together with its C version. Every call the game's C code makes to one of 21 functions (the three
  engines, the leaf routines of the utilities, LZW, drawing and blits) runs the assembly, puts the memory back, runs
  the C and compares data, BSS, heap, stack and screens byte for byte; XBIOS Random() is answered from a seed in the
  saved memory. Run with 4 MB of RAM; the harness sets what interrupts change during a call (mouse, VBL count, event
  queue, sound) as excluded. Result over the scenarios of all agents (sea battles, fort battles, voyages, fights,
  menus, title, maps, battles' sprites): 0 differences in the C, apart from the mouse cursor drawn at another place
  when the mouse moved during a call.
- **Compiler traps** met on the way are in `dat/idioms.md` ("Traps for new C").

**Speed:** the engines and the sound driver are as fast as the assembly (melee 4 % faster). The leaf routines are
slower, because MWC has no `movep`, no indexed addressing and builds longs from words with extra instructions:
LZW 1.4×, map tiles 1.6×, sprites 1.2×, dissolves 1.2×, lines 1.4×, shifted CopyBits 1.5× (text, fills and
aligned copies are as fast or faster). The title comes up 1.6 s later; on the map the game runs about 20 % fewer
frames.

## Names shared with Ghidra

The constants and enums of the source and the Ghidra project use the same names. Two read-only Ghidra scripts check this:
- `extracted/analysis/ghidra_scripts/CheckSourceEnums.java` covers every `enum` in pirates.h;
- `CheckSourceConstants.java` covers the `#define` groups that `ApplySourceConstants.java` turned into Ghidra enums and equates.

Both should report that everything agrees. Ghidra keeps one name per value, so aliases in the source, such as `LOG_MISSION_ACCEPTED`, have no Ghidra counterpart. Where Ghidra's names came first in the docs (the CStr ids, the event modifiers, the resource attributes, the map border tiles), the source took them over; `dat/ghidra_renames.tsv` lists those 93 renames.

The function comments are shared too. Each C function's comment is at the top of its Ghidra plate comment, followed by `[source: file.c]` and the earlier analysis note, under `---- analysis note:`. To refresh them after editing the source:
- run `python3 source/tools/exportcomments.py dat > comments_dat.tsv`;
- run `extracted/analysis/ghidra_scripts/ApplySourceComments.java` with that file's path as its argument. It is safe to re-run.

The assembly functions are left out, because their headers in the `.s` files were taken from Ghidra in the first place. Functions only the variants have (`#if FIX_BUGS`, `#if !COPY_PROTECTION`) are left out too. On the 24 Nov run, 360 of the game's functions got their source comment, and so did the loader's `main` (from `prg/main.c`'s header).

The comments of the `C_CODE` files (the C versions of the ten assembly modules) go into Ghidra as well, below the assembly's own notes:
- run `python3 source/tools/exportcomments.py ccode > comments_ccode.tsv`;
- run `extracted/analysis/ghidra_scripts/ApplyCCodeComments.java` with that file's path. It is safe to re-run.
- for the loader, run `exportcomments.py ccode-prg` and the same script on PIRATES.PRG.

A function's comment ends its plate comment, under `---- C version (file.c, C_CODE):`. A comment inside a C function that names an assembly address (`/* 0x2b0fe: scroll: ... */`) becomes a `[C_CODE file.c] ...` line of the PRE comment at that address, and the decompiler shows it in the function body. On the 24 Nov run, 114 plates and 33 PRE lines were set. Four C helpers have no assembly function of their own and were left out: `MeleeRandom`, and gfxprim's `LineFlat`, `LineSteep` and `LineVertical`. For the loader (25 Nov), 3 plates and 1 PRE line were set. The plates are `InstallJunkVectors`, `RestoreVectors`, and the stub `LineA_InitHideMouse` at 0xF00400 that main's call is routed to. Ghidra's 68000 language has no Line-A opcodes, so the real routines at 0x10474 and 0x1047A are data words, and `LineA_ShowMouse`'s comment is a PRE line on its word. The check against Ghidra also found 26 header addresses in the C_CODE files that pointed 2 to 92 bytes away from their function; these are corrected.

`tools/checkaddrs.py` with `ghidra_scripts/CheckAddrs.java` checks every address written in the sources and docs against Ghidra; the steps are in the script's docstring. It flags a symbol named next to an address that is not at it, and a code address that falls inside an instruction. On 24 Nov, apart from the C_CODE files, two of the 3,065 mentions were wrong, and both are fixed. The 59 it still reports are names next to addresses that are not theirs (`Supexec`, call sites) or run-time addresses from other builds.

Ghidra's own comments are checked the same way: `ghidra_scripts/ExportComments.java` writes every comment line of a program, and `checkaddrs.py comments` reads those files in place of the sources (the steps are in the docstring). On 25 Nov the comments of both programs (1,537 comments, 3,822 lines) named 240 addresses; 9 were flagged, and all of them proved right. The flagged ones were arguments (`setjmp(0x37d3c)`), the word "switch" in front of the self-modifying sound switches, a range end, and the second name of a pair. One range was inconsistent: the protection wipe at 0x287A6 fills 0x1F37A..0x1F515, and its plate (and `resprot.s`) gave the end as $1F516, exclusively, unlike every other range. It is corrected in both. Addresses written without `0x` (`$1F37A`, `1f37a`) are not picked up; there are 4, all checked by hand.

## Converting a game module (how the modules were made)

1. Look the module up in `dat/modules.md` / `dat/modules.tsv`: its functions, and its shared, private and BSS ranges.
2. Write `dat/src/<name>.c` from the listing (`extracted/analysis/decompiled/PIRATES_DAT.lst`) and the decompile, in the compiler's own idiom:
   - K&R parameter declarations and `int` everywhere;
   - statics for anything only the module uses;
   - initialised data and statics in the order the data segment shows.
3. Compile it and diff it in one step: `uv run python -I …/source/tools/trymodule.py <name>.c -S` (from the hatari-mcp checkout). `objdiff` prints OK / DIFF per function, plus any relocation, target or data mismatch. The `-S` output in `build/tree/obj/` shows what each statement compiled to.
4. Repeat until it prints `MATCH`.

**Pilot, module 40 `soundsel.c`** (0x2C9D8–0x2CA5F):
- **Contents:** three functions, a 16-byte tune table and one static.
- **Result:** it matched on the first compile, code, data and BSS. For example, `tuneTable[group - 1][index]` on an `unsigned char [4][4]` reproduces the original's long-arithmetic index and `clr.w d0; move.b (a0),d0` exactly.

## What is left

- **Module boundaries:** the 27 that the data does not force are reasoned guesses (see `dat/modules.md`); any choice there gives the same bytes.
