# Differential tests of the `C_CODE` modules

Each test links an assembly module of the game (`source/dat/src/*.s`) with its C version (`*.c`, built with
`C_CODE 1`). The C functions are renamed, so both versions sit in one program. The program calls both with the
same inputs, from the same memory state, and compares the results, the memory they wrote and, where it matters,
the registers. Like the game, the test program is built with the real Mark Williams C 3.0.5 inside Hatari, and it
runs there.

The tests build from the current files in `source/dat/src`: nothing of the game's source is copied here. See
`../README.md` ("Building with C instead of assembly") for what `C_CODE` is.

## Running

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tests/run.py all
```

Or one test, or several: `run.py util`, `run.py gfx blit`, `run.py melee`.

`run.py` prints each test's result file and a summary, one line per test: the number of checks and of
differences, and the time. It exits with 1 if a test found a difference or did not finish. The result files are
also copied to `source/build/tests/<test>.txt`. `all` takes about 11 minutes, 8 of them for blit.

| Option | What it does |
|---|---|
| `--fix` | compiles the C with `FIX_BUGS 1`. Only `lzw.c` and `gfxprim.c` have fixes; see "With `--fix`" below |
| `--quick` | gfx: only the timing and the 1.10 check, not the differential part |
| `--only=lipdrmts` | util: the parts to run, one letter each: LZW, IntToPString, DrawNumberPadded, SDiv, Random, BlockMoveBackward, DrawTileString, SinMul |
| `--bench` | melee: the speed benchmark (`-DBENCH=3000`, 6 fights) instead of the test |

**Toolchain trees:** each test installs MWC into its own tree, `source/build/tree_tests_<test>` (git-ignored),
and boots its own Hatari. So the tests can run in parallel, from separate shells:

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp
for t in util gfx blit melee; do uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tests/run.py $t > /tmp/test_$t.log 2>&1 & done; wait
```

**Data:** the LZW pictures and the fencing moves come from the game's resource files, which are copyrighted. They
are not stored here: `run.py` extracts them at run time from `extracted/files_DiskA/APIRATES.REZ`, `XPIRATES.REZ`
and `extracted/files_DiskB/BPIRATES.REZ`, with `extracted/analysis/tools/rez.py` and `mpslzw.py`.

## The tests

| Test | Assembly | C | Files here | Generated at run time |
|---|---|---|---|---|
| `util` | `asmutil.s`, `lzw.s` | `asmutil.c`, `lzw.c`, and the bridge `xasmutil.s` | `utest.c`, `tglue.s`, `casmutil.c`, `clzw.c` | `BXASMUT.S` (`xasmutil.s` renamed), `LZWDATA.BIN` |
| `gfx` | `gfxprim.s`, `ikbd.s` (and `blit.s`, which they call) | `gfxprim.c`, `ikbd.c`, `ikbdvec.s` | `dtest.c`, `tthunk.s` | `CCHK.H`, `TNAMES.H` (the renames), `IKBDVECR.S` (`ikbdvec.s` calling the renamed C) |
| `blit` | `blit.s` | `blit.c` | `tblit.c`, `cchk.h` | — |
| `melee` | `meleeeng.s` | `meleeeng.c` | `mtest.c`, `mtstub.s` | `MMOVES.H` (resource Data 1), `CCHK.H` (from `linkdat.check_header`) |

### util: the utilities and LZW

`casmutil.c` and `clzw.c` include `asmutil.c` and `lzw.c` with their functions renamed `c...`. The bridge
`xasmutil.s` is linked too, renamed `b...`, so that the register entries the engines call can be compared with the
assembly's. `tCallReg` (tglue.s) calls a register entry with sentinels in d2-d7 / a2-a5 and stores every register
after it.

- **SinMulThunk / CosMul:** every angle from −256 to 511, with r from −600 to 600 and 55 edge values.
- **SinMul / CosMulReg:** the bridge against the assembly entries, with d0.w and the kept registers compared.
- **IntToPString:** all 65,536 values; the buffer byte for byte, and against `sprintf`.
- **DrawNumberPadded:** 75 values × 296 widths. A stub `DrawText` records port, count and text. `DrawNumPadReg`:
  the bridge against the assembly, registers too.
- **SDiv:** 650 divisors × 355 dividends, including −32768 / −1 and division by 0; the bridge with its registers.
- **XbiosRandom / RandomMod:** trap #14 is hooked, so that `Random` returns fixed 24-bit values: 18 values × 656
  moduli; the bridge too. `WaitTicksReg`: the registers the bridge keeps.
- **BlockMoveBackward:** counts 0 to 32,767, −32,768, −1, −2, −100 (the dbf semantics), overlapping both ways.
- **DrawTileString:** 4,000 random calls (x 0 to 335, y 0 to 199, 0 to 41 tiles, transparent 0, 1, 2 or −1).
  The buffers are compared after every 32nd call and at the end (126 checks). `tDrawTiles` clears the upper words
  of d0 and d6, as the game's call sites leave them.
- **LZW_Decompress:** all 66 LZW blocks of the game (65 `Anim` resources and the title), against the assembly and
  against the checksums of `mpslzw.py`. Then corrupt copies of every 4th block: truncated, other maximum code
  widths, flipped bytes. For the last two a difference is printed but not counted, because corrupt data can reach
  the previous code, which both versions leave uninitialised (see `lzw.c`). None was printed on 25 Nov.

It also prints the speed of the title decompression, DrawTileString and SinMulThunk.

### gfx: drawing and input

Two worlds, A (the assembly) and C (the C, renamed `c...`). Each has its own 48 KB screen block (32,000 bytes and
8 KB margins on both sides) and offscreen bitmap. After each operation `dtest.c` compares both blocks, the pen, the
cursor level, `gModifiers`, `gMouseButtons`, `gMousePos`, `gVblCount` and the events posted.

- **The cursor at every place:** x 0 to 19 and 299 to 319 (every 7th between), y 0 to 11 and 187 to 199 (every
  9th between), all 6 cursors, shown then hidden.
- **2,000 cursor operations:** Hide, Show, SetCursor, InitCursor, ShieldCursor with random rectangles, Unshield,
  VBL.
- **2 × 2,500 primitives,** with the cursor hidden, then shown: lines (vertical, horizontal, single points; all
  colours and modes), pixels, fills and inverts at every alignment, text (random bytes, embedded NULs, counts −1 and
  0 to the length, the top clip), CharWidth, TextWidth (negative counts too), CopyBitsLow between screen and
  offscreen with row widths 160, 80, 48 and 200, overlapping copies.
- **2,500 input operations:** key makes and breaks as TOS leaves them, the special keys, IKBD packet headers 0xF6 to
  0xFF, mouse and joystick packets through the `ikbdvec.s` entries, VBLs (keys moving the mouse, SetMousePosition,
  the hourglass), GetKeys and IsKeyInMap.

Then the speed of each primitive, and `FIXCHECK`: a copy from under the shown cursor (bug 1.10).

### blit

`blit.c` is compiled with `C_CHECK 1`, which leaves out its tables (blit.s has them), and `cchk.h` renames its
five functions. Each buffer has 8 KB guards on both sides; the whole 48 KB is compared after each call.

- **CopyScreen, FillScreenColor:** 20 each (colours 0 to 15, and 16 to 60, which read past `gColourPlanes`).
- **ReplaceColorInRect:** 400 (full screen, random, within one chunk including right < left, aligned).
- **DrawMaskedBitmap:** 1,500 tried: widths 0 to 100, heights 0 to 40, x −120 to 400, y −50 to 230, at the clip
  edges, many clip rectangles, XOR 0 to 3, all kinds of masks. Calls for which the assembly's dbf counters would
  wrap (65,536 rows or chunks, which trashes memory) are skipped: 24 of them.
- **DissolveCopy:** 18 (full screen, random, empty, touching the borders, one pixel).

The program runs twice: once as built, and once with `-DBLIT_GENERIC=1`, which sends every DrawMaskedBitmap call
through the fallback loop that copies the assembly's dbf counting exactly. The counts add up both runs.

### melee: the sword-fight engine

`mtest.c` links MeleeStep (`meleeeng.s`) and cMeleeStep (`meleeeng.c`). `mtstub.s` has the register entries of
other modules that the engine calls, and `gParty` with the arena behind it, so that every A5 offset is real. The
other calls are stubs in `mtest.c`: GetSteeringInput is scripted (including x and y of ±2 and ±300, and fire
values 0x80 and 0xFF); XbiosRandom is an LCG; AnimateSprites, PlaySound, MoveTo and DrawNumberPadded log their
arguments.

- **580 trials:** 200 with the real moves table (resource Data 1), 200 with it mutated, 180 with random tables
  (poses kept below 35). A quarter start in the middle of a fight, with random states and frame counters
  (above 0x7FFF too). Random offsets of the sprite frames, move history and result. Skills −3 to 8, weapons −1 to
  6, odd crew sizes.
- **36 timing trials:** with no sample playing and a real VBL counter, for the frame delay at every skill and mode.
- **Compared:** a snapshot at every AnimateSprites call and every return (the block, the sprites, the frames, the
  history, the result, `gFirePressed`), every logged call, and the whole arena at the end.

The VBLs per frame of the timing trials are printed, not compared: they depend on where a VBL falls.

## Last results (25 Nov 2026)

On the sources of commit `2e1cf5d`, the four tests run in parallel on one Mac (times are real time):

| Test | Checked | Differences | Time |
|---|---|---|---|
| util | 2,323,196 checks (SinMulThunk / CosMul 1,929,216; SDiv 247,312; IntToPString 65,536; the bridges 28,160; DrawNumberPadded 27,750; Random 23,635; BlockMoveBackward 934; LZW 527; DrawTileString 126) | 0 | 1 min |
| gfx | 47,902 operations | 0 | 45 s |
| blit | 3,868 blits (1,934 as built, 1,934 with `BLIT_GENERIC=1`; 24 skipped in each) | 0 | 8 min |
| melee | 616 trials (269,480 log entries, 18,862,556 bytes compared, 58,216 frames) | 0 | 1 min |

The counts are the same as in the first runs, on 24 Nov, when the modules were converted. The sources have
changed since (comments, FIX_BUGS code, corrected addresses), and the C still matches the assembly.

- **melee:** "timing asm-c sum 6": the frame delays of the timing trials differ by 6 VBLs in all, from where the
  VBLs fall. They are not counted.
- **Speed** (200 Hz ticks, assembly / C), printed by the tests: the LZW title 803 / 1,123; DrawTileString 20
  screens 212 / 333 (transparent 899 / 1,404); 20,000 SinMulThunk 136 / 231; DissolveCopy full screen 740 / 889;
  DrawMaskedBitmap 32 × 32, 320 calls 289 / 344; lines 711 / 980; shifted CopyBits 765 / 1,140; text, fills and
  aligned copies 568 / 403. `--bench` for melee: 2,208 / 2,130 VBLs for 6 × 3,000 frames.

### With `--fix`

| Test | Checked | Differences | Why |
|---|---|---|---|
| util | 2,323,199 checks | 0 | The three extra checks are LZW_DecodeMax's bound (bug 2.7): the title (38,836 bytes) into 32,000 bytes gives −1 and writes nothing past them; into 38,836 gives 0; into 38,835 gives −1. 5 corrupt blocks decode differently from the assembly (printed, not counted): the fix stops where the assembly runs on. |
| gfx | 47,902 operations | 2 | Both are CopyBitsLow from the screen with the cursor over the source: the fixed C hides the cursor around the copy (bug 1.10), the assembly copies it along. `FIXCHECK C` says "has no cursor (shielded)". These 2 are expected; `run.py` still exits with 1. |

`--quick` (gfx) takes 11 s; `--bench` (melee) 9 s.
