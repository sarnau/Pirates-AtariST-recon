# Pirates! (Atari ST, MicroProse / MPS Labs 1989) — extracted

Everything extracted from the two Pasti disk images (`../pirates!_microprose_software_(usa)/*.stx`).

The readable documentation built on this material (code structure, graphics, sound, music, the game, a strategy
guide) is in [`../docs/`](../docs/README.md).

## Folder map

| Folder | Contents |
|---|---|
| `disk_images/` | `DiskA.st`, `DiskB.st` — plain sector images (80 tracks × 9 sectors, single-sided) converted from STX |
| `files_DiskA/`, `files_DiskB/` | The FAT12 files as stored on disk (see *Files* below) |
| `resources/APIRATES/`, `resources/BPIRATES/` | Every resource of the two `.REZ` files, one `<id>_<name>.bin` per resource, grouped by type (`CSt#` is stored as `CSt_list`) |
| `resources/APIRATES.r`, `resources/BPIRATES.r`, `resources/PiratesTypes.r` | The same files as Rez source (Apple's DeRez / Rez format): texts, towns, setups, the per-era tables, colour tables and sprite headers as named fields (type declarations in `PiratesTypes.r`), the pictures, map font and data tables as hex; Rez compiles them back (`docs/resources.md` sections 7 and 8) |
| `images/Anim_*` | Pictures and animation frames: `<id>_<NAME>.png` (background), `_composite.png`, `<id>_<NAME>_frames/` (every frame), `anim_index.json`, and **`<id>_<NAME>.gif`** — the 38 scenes that move, played the way the game plays them (12 s, 2× scale) |
| `images/MSpr_*` | Sprites, 3× scale with transparency, plus `MSpr_*_sheet.png` contact sheets |
| `images/XPIRATES/` | MPS Labs logo (192×192), title screen (320×200), credits patch and the combined screen |
| `images/Font_mapfont_8x8_tiles.png` | The 72 map tiles (`Font` 16 "mapfont"), 4× scale |
| `images/fencing/` | Sword-fight moves from the fencing table: one GIF per joystick direction, a keypad grid, every pose of both fencers |
| `images/sea_battle/` | Sailing speed by course for every ship type and era (polar charts, table) and two ships turning in the wind |
| `images/land_battle/` | The land-battle field of every town that can be attacked overland, per era: coast template, random woods and swamps, town, starting units (`land_battles.json` lists side, template and unit sizes) |
| `images/cursors/cursors.png` | The six mouse cursors (`gCursors` 0x363D8): cutlass, blue cutlass (treasure map) and two animated hourglasses, drawn with their masks |
| `images/font/font_8px.png` | The 8-pixel proportional font of `DrawText` (`gFontWidths`/`gFontGlyphs` 0x368A0/0x369A0) as a 16 × 16 grid by character code; grey cells are not drawn |
| `atlas/` | The browsable atlas page (`index.html`) and its assets; published as a private Claude artifact |
| `images/palettes.png` | Game palette `0x37538` (top) and variant `0x37430` (bottom) |
| `images/map/` | The Caribbean: `caribbean_tiles.png` (5120×3200, drawn with the game's own tiles and rules), a quarter-size copy, `caribbean_terrain.png`, and `cities_<year>.svg` — towns by nation with the treasure-fleet and silver-train routes for each era |
| `sound/` | The ten tunes (`music_12`…`music_21`, WAV + MIDI), six synthesised effects and five digitised samples (WAV); `sounds.json` lists every sound number |
| `text/` | `CStr.txt` (196 messages), `CSt_lists.txt` / `.json` (56 string lists: names, ranks, ships, goods…) |
| `data/` | Decoded game data: `cities.csv` (forts, soldiers, citizens, gold, prosperity), `routes.json`, `starting_setups.csv`, `terrain.txt`, `hidden_sites.csv`, `hall_of_fame.txt`, `PalC_decoded.txt`, hex dumps of `Main`/`Data` |
| `ghidra_input/` | `PIRATES.DAT` / `PIRATES.PRG` relocated to base 0x10000 (both include their zeroed BSS; the PRG image is 2,072 bytes = TEXT 0x70A + DATA 0xD6 + BSS 0x38) — what the Ghidra project "Pirates" was built from |
| `analysis/` | Write-ups, scripts and Ghidra scripts (see below) |

## Files

| Disk | File | Size | What it is |
|---|---|---|---|
| A | `AUTO/PIRATES.PRG` | 2 143 | Loader: shows the logo, installs anti-debug vectors, runs `PIRATES.DAT` |
| A | `PIRATES.DAT` | 169 339 | The game (GEMDOS executable, Mark Williams C 3.0) |
| A | `APIRATES.REZ` | 117 667 | Mac-style resource file: text, cities, characters, sprites, scenes |
| A | `XPIRATES.REZ` | 48 840 | Logo + LZW-compressed title screen |
| B | `BPIRATES.REZ` | 344 696 | Resource file: scenes/animations, ship sprites, palette variations |
| B | `HALL_O_F.AME` | 160 | High-score table |

Disk A track 79 carries the copy protection (12 sectors incl. 245–247, two with CRC errors) — see `analysis/disk_protection.md`.

## Resource formats (short)

All big-endian; text is **Mac Roman** (curly quotes are 0xD2/0xD3); `$<digit>` in text is a colour code.

| Type | Count A / B | Format |
|---|---|---|
| `Anim` | 7 / 58 | LZW (9–11 bit, no clear code), then header `'CA'`, width, height, bitmap offset, 16-colour palette, groups of frames (x, y, w, h, speed, **script**); bitmaps are per-row/per-plane PackBits. Scripts: letters show a frame, a number repeats, `( \| )` picks at random (`:N` = weight), `> < _ ^` scroll the frame; one step each time the speed accumulator passes 256, ticked every 6 VBLs (`analysis/tools/anim_play.py`) |
| `MSpr` | 72 / 71 | 14-byte header (`rowBytes` +4, width +10, height +12), ST 4-plane interleaved bitmap, 1-bit mask (1 = opaque). No palette — drawn with the game palette `0x37538` |
| `Font` | 1 / – | 72 map tiles 8×8, 4 bytes per row (one byte per bitplane) |
| `PalC` | 3 / 14 | **Colour variations**, not a palette: two groups, each a count word + entries `{colour index, 5 alternative ST colours}`. The game picks variant 1–5 per group (random if 0) — e.g. faces and clothes of people in a scene |
| `CStr` | 196 / – | One NUL-terminated string (`\r` = line break; `%s`/`%u`/`%h` are filled in by the game) |
| `CSt#` | 56 / – | Word count, then NUL-terminated strings |
| `City` | 6 / – | One per era (ids 0, 2–6 = 1560 … 1680): treasure-fleet and silver-train schedules, then 28-byte town records — flags, x, y, nation, forts, soldiers/10, citizens/100, gold/1000, prosperity, name. Details in `analysis/game_data.md` |
| `Char` | 22 / – | Starting setups: crew, cannon, nation, gold, food, cargo, ships, reputation and rank per nation, start positions, start day. Ids 17–22 are the famous expeditions (Hawkins … De Pointis) |
| `Main` | 6 / – | 512 bytes of per-era game tables: sailing speeds by wind, battle AI, ships per nation, trade embargo, treasure galleon, tile effects, coastal-battle start positions |
| `Data` | 4 / 1 | A: 0 = intro story/quiz scripts, 1 = fencing move table, **3 and 4 = the world map** (block grid + 2-bit terrain blocks). B: 2 = 112 hidden-site positions |

`HALL_O_F.AME`: 10 × 16 bytes = name[12], final title (CSt# 262: King's advisor … Beggar) and pirate points.

City, setup, map, game-state and save-game formats are documented in `analysis/game_data.md`.

## Compiler and hand-written assembly

Both `PIRATES.PRG` and `PIRATES.DAT` were built with **Mark Williams C 3.0.x**.

**How it was identified:** `analysis/mwc_match.py` matches every module of MWC's library archives (`.A`, plus `CRTS0.O`) byte for byte against the programs, skipping the bytes that relocation changes. The results are in `mwc_symbols*.{json,txt}`, applied by `ghidra_scripts/ApplyMwcSymbols.java`.
- **C library:** matches 3.0.x. Releases 3.0.0, 3.0.5 and 3.0.9 are identical for every module used.
- **Math library and start-up code:** match the older **2.1.7** release.
- **Other signs:** 16-bit `int`, and DEC-style doubles rather than IEEE (`MWCDouble`; Ghidra shows −1.0 as −512.0).

**How the compiled C looks:**
- Every function opens with `link A6`, and saves registers with `movem`.
- Arguments are pushed as 16-bit ints, and the caller pops them with `addq` / `adda`.
- Results come back in D0.

**Hand-written assembly** linked in with the C:

| Part | How it shows |
|---|---|
| **Battle-engine helpers.** The three engine loops (`SeaBattleStep`, `MapVoyageEngine`, `MeleeStep`) call them with `bsr`. | No stack frame. They share A3 (the engine block), A4 (a soft expression stack at fp−4) and A5 (the fixed base 0x37D1C) without saving them. In Ghidra they take `block @A3`, `exprSp @A4` and `a5Base @A5` as register parameters. |
| **Sound driver.** YM2149 register helpers, the Timer A digitised-sample interrupt, and the MIDI transmit ring. | Arguments in D0–D3, code run at IPL 7, interrupt handlers. Ghidra needs custom prototype models for them (a compiler-spec extension). |
| **MWC floating-point helpers** (`ddiv`, `vdiv`, `vmul`, …). These are the compiler's own runtime library. | Called by `lea return,A0; bra helper` and return with `jmp (A0)`. Ghidra needs CALL / RETURN flow overrides for them. `ddiv` keeps its working values on the stack without a frame. |
| **Copy protection, keyboard handler, low-level graphics.** | Direct system traps, encrypted and self-modifying code, vector patching (`disk_protection.md`, `self_modifying_code.md`). |

The decompile is least reliable in the assembly parts, where values live in registers across routines in ways C never produces. It can also be wrong in compiled C: bug 1.8 in `original_game_bugs.md` was such a case, a loop counter kept in D7 that the decompiler merged with a struct field. So claims marked `[dec]` only are weaker than `[asm]` or `[run]`.

## Rebuildable source (`../source/`)

Both programs now rebuild **byte for byte** from C and assembly source, with the original toolchain (Mark Williams C 3.0.5, crt0 and libm from 2.1.7) run under Hatari:
- `PIRATES.PRG`: `source/prg/`;
- `PIRATES.DAT`: `source/dat/src/`, 34 C and 12 assembly modules.

`source/README.md` has the build commands and the facts that byte identity depended on.

## Program analysis (`analysis/`)

| File | Topic |
|---|---|
| `disk_protection.md` | Track-79 key-disk check, the CRC-keyed decryption of `OpenResFile`, tamper checks |
| `self_modifying_code.md` | All writes into code: protection, sound-interrupt switch, line-drawing opcode patching |
| `mwc_library.md` | The per-function and per-structure reference: Mark Williams C library, OS wrappers, every game module, structures, globals, and the notes for each `ghidra_scripts/Apply*.java` (the last sections list the re-run order) |
| `game_data.md` | World map, city and setup records, game-state globals, save-game format |
| `sea_battle.md` | The sea battle: engine block, StartSeaBattle → SeaBattle → SeaBattleStep, wind and sails, steering, broadsides, damage, boarding, the fort, outcomes |
| `land_and_melee.md` | The sword fight (engine block, opponent AI, hits, weapons, crew battles) and the land battle (battlefield, terrain, units, AI, combat) |
| `game_rules.md` | Formulas for trade, crew and morale, combat, career and retirement, travel, difficulty |
| `open_data.md` | Intro/quiz scripts, fencing table, `Main` layout, city flags, high-score titles, save blocks |
| `runtime_verification.md` | Run-time checks of the formulas and bugs in the patched Hatari emulator (address mapping, method, verdicts; screenshots in `images_runtime/`) |
| `original_game_bugs.md` | Every bug and quirk of the original game found in the code, with address, effect and evidence |
| `decompiled/` | Full Ghidra decompile (`PIRATES_DAT.c`, all 653 functions; `PIRATES_PRG.c`, the loader's 36 — both with names, types, typed locals and header comments) and objdump listing of PIRATES.DAT |
| `rules_function_names.txt`, `function_names_2.txt` | The function names applied in Ghidra, with the evidence for each (`ghidra_scripts/ApplyNameList.java` applies such a list) |
| `diskchk.py` | Reproduces the disk-check key 0x3E0F and all protection CRCs |
| `smc_scan.py` | Static scan for writes into the code segment |
| `mwc_match.py`, `mwc_symbols*.{json,txt}` | Library matcher and its results |
| `find_doubles_asm.py`, `mwc_doubles.txt` | Finds the static doubles (MWC/DEC-format) |
| `stx.py` | Pasti STX parser (used by `tools/stx2st.py` and `diskchk.py`) |
| `ghidra_scripts/*.java` | Annotations applied to the Ghidra project (names, comments, decryption, library symbols and prototypes, `MWCDouble` constants, game data); `DumpDecomp.java` / `DumpAllDecomp.java` decompile headlessly |

## Extraction tools (`analysis/tools/`)

Pure Python 3, no third-party packages.

| Script | Does |
|---|---|
| `extract_all.py` | Runs everything below: `python3 -I analysis/tools/extract_all.py <DiskA.stx> <DiskB.stx> <out dir>` |
| `stx2st.py` | Pasti STX → `.st` sector image (reports the extra protection sectors and unformatted tracks it cannot keep) |
| `fat12.py` | Extracts the files of a FAT12 `.st` image, with folders |
| `rez.py` | Splits a `.REZ` (Mac resource fork) into `<Type>/<id>[_<name>].bin` |
| `derez.py` | Writes a `.REZ` as Rez source (`.r`, with the type declarations `PiratesTypes.r`; `--hex` for hex only); `--check` compares a `.r` with its `.REZ`, `--clean` makes a fork compiled by Rez loadable by the game |
| `prg2bin.py` | Relocates a GEMDOS executable to base 0x10000 and appends BSS (Ghidra input) |
| `mpslzw.py` | The MPS LZW decompressor, ported from `PIRATES.DAT` 0x303A0 |
| `anim.py` | `Anim` → background, composite, every frame, `anim_index.json` |
| `anim_play.py` | Plays the `Anim` scripts like the game's scene player and writes animated GIFs (`gifio.py`) |
| `xpirates.py` | `XPIRATES.REZ` → logo, title screen, credits patch |
| `render_sprites.py` | `MSpr` sprites, sheets, map font and palette swatches (game palette `0x37538`) |
| `dump_text.py` | `text/` and `data/` |
| `sound.py` | Emulates the game's sound driver and a YM2149 to render music/effects to WAV, writes the tunes as MIDI, converts the digitised samples |
| `fencing.py` | Animates the sword-fight moves from the fencing move table and the YOU/HIM sprites |
| `sea_battle.py` | Speed charts from the `Main` table and sailing animations using the game's movement rules |
| `land_battle.py` | Rebuilds each town's land-battle field and starting units exactly as `SetupCoastalBattle` does (XBIOS random numbers, seeded per town) |
| `build_atlas.py` | Collects the atlas assets (images, MP3 via ffmpeg, JSON tables) |
| `savegame.py` | Prints a `SaveGame.PIR` as text or JSON; `--edit in out key=value …` changes name, gold, crew, cannon, food, cargo, morale, ships, rank, reputation, difficulty, skill, land and town fields (range-checked, writes a new file, keeps the load-menu text in step); `--make-sample` builds a test save from a starting setup |
| `render_map.py` | The world map with the game's tiles, the terrain overview and the per-era city maps |
| `pngio.py` | Indexed PNG writer/reader and ST colour conversion |

Running `extract_all.py` on the original images reproduces every file in this folder outside `analysis/` (binary files byte-for-byte, PNGs pixel-for-pixel).

## Sound

`PlaySound(n)` (0x2CBD2) knows 24 sound numbers; `sound/sounds.json` lists them all.

* **Music 12–21** — a 3-voice note driver on Timer A (60.24 Hz). Notes are stored as MIDI note numbers (the driver also sends them to the ST's MIDI port) and played on the YM2149 through a 12-tone period table; commands set volume, envelope, pitch slides, volume and noise modulation, mixer, loops. Rendered by emulating the driver and the chip (`music_NN.wav`) and written as MIDI (`music_NN.mid`, one track per voice). The game picks tunes from a table at 0x37BB6: 12 is the only "category 1" tune (title), 13/16/18/19 and 14/18/20/21 are chosen by nation, 15/17 alternate (17 plays while the disk loads, and loops).
* **Effects 3, 4, 7, 8, 22, 23** — the same driver with one to three voices (noise, slides, decays).
* **Samples 0, 1, 2, 5, 6** — 8-bit digitised sounds played at 7.3–15.4 kHz by driving all three YM volume registers from a 256-entry table (0x322B0); three different recordings (0 and 1 are the same sample at two speeds, 2 is a longer version).
