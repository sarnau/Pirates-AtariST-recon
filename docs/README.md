# Pirates! (Atari ST, 1989): documentation

These documents describe Pirates! (MicroProse / MPS Labs, Atari ST, 1989) as the program actually is. Everything in
them comes from the reverse-engineered code: both programs (the loader `PIRATES.PRG` and the game `PIRATES.DAT`)
rebuild byte for byte from the C and assembly in [`../source/`](../source/README.md). Formulas, tables and timings
are taken from that source, and many were checked in the emulator.

| Document | For | What it covers |
|---|---|---|
| [game.md](game.md) | players who want the exact rules | starting a career, eras, nations, skills and difficulty; the Caribbean, towns, the treasure fleet; sailing, ships, crew and morale; towns, the governor, tavern and merchant; encounters, sea battles, sword fights, land battles and sacking; reputation, ranks, the daughter, family and treasure; ageing, retirement and the score |
| [strategy.md](strategy.md) | players who want to do well | a strategy guide where every tip follows from the code: start choices, money, crew, ships, battle tactics against the actual AI, fencing, land battles, career, when to retire, and the bugs that matter in play |
| [code_structure.md](code_structure.md) | programmers | the two programs and the boot, the memory map, the 46 modules, the toolchain and calling convention, the career flow, input and timing, the resource manager and the Mac-like toolbox, the three engines, interrupts, save games, the protection, the build variants, and how to find things |
| [graphics.md](graphics.md) | programmers, graphics fans | the display and palettes, the QuickDraw-like drawing library, scene pictures and their animation scripts, sprites, the map tiles and view, the battle screens, windows, menus and the mouse cursor, the logo and title |
| [resources.md](resources.md) | modders, programmers | the three REZ files byte by byte, how the game opens and searches them, every resource type's layout and use (pictures, sprites, map tiles, colour variations, texts, string lists, towns, starting setups, the per-era tables, the intro scripts, fencing table and world map), a complete inventory, and what to watch when changing the data |
| [sound.md](sound.md) | programmers, sound fans | the YM2149, Timer A and MIDI hardware; the driver and its 24 sound ids; the sound data format; the effects, the sea noise, the digitised samples and MIDI output |
| [music.md](music.md) | musicians, sound fans | the ten tunes and where they play, the tune format, the note table and its tuning, a decoding example, and the extracted WAV / MIDI files |

## Conventions

* Addresses are Ghidra addresses (image base 0x10000). In the emulator, PIRATES.DAT runs 0x4A02 lower.
* Coordinates, sizes, widths and heights are decimal. Addresses, offsets, ids and masks are hex.
* Function and file names link into [`../source/dat/src/`](../source/dat/src/), where every function has a header
  comment.
* The original Atari ST release has bugs. The documents describe the game as it behaves. The full list is in
  [`../extracted/analysis/original_game_bugs.md`](../extracted/analysis/original_game_bugs.md), and the `FIX_BUGS`
  build fixes most of them ([`../source/README.md`](../source/README.md)).

## Further material

* [`../extracted/README.md`](../extracted/README.md): the files on the disks, the extracted resources (pictures,
  sprites, sounds, texts, data) and the analysis write-ups.
* [`../extracted/analysis/`](../extracted/analysis/): the detailed analysis these documents are built on
  (`game_rules.md`, `sea_battle.md`, `land_and_melee.md`, `game_data.md`, `open_data.md`, `mwc_library.md`,
  `runtime_verification.md`).
* [`../source/README.md`](../source/README.md): how to rebuild the game, and the variants.
