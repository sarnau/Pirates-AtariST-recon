# Pirates! (Atari ST) — rebuildable source

C and assembly source that the original compiler turns back into the shipped binaries, **byte for byte**.

| Program | Status | Source |
|---|---|---|
| `PIRATES.PRG` (loader, 2,143 bytes) | **byte-identical** (SHA-1 `89554392f4440fc963b39c24de20521168694348`) | `prg/main.c`, `prg/vectors.s` |
| `PIRATES.DAT` (the game, 169,339 bytes) | crt0 and the library reproduced by the link. **45 of 46 game modules byte-identical**, and `filesel.c` matches 22 of 23 functions (`ScanSaveFiles`, 2 bytes). Not yet linked as a whole. | `dat/src/` (34 C + 12 assembly), module map `dat/modules.md`, idioms `dat/idioms.md` |

## Building

The build runs the real Mark Williams C toolchain inside the Hatari emulator, driven by the `hatari_mcp` package:

```bash
cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I /Users/sarnau/Downloads/Pirates/source/tools/mwcbuild.py prg
```

`tools/mwcbuild.py`:
1. Installs MWC 3.0.5 into a fresh temporary tree, following its `INSTALL.DAT`.
2. Mounts that tree as drive C: and runs `cc -o pirates.prg main.c vectors.s`, then `strip pirates.prg`.
3. Copies the result to `build/` and compares it with `extracted/files_DiskA/AUTO/PIRATES.PRG`.

A build takes about a minute. The toolchain itself is not in this repository: it is read from `/Users/sarnau/Hatari_C/Compiler/Mark Williams C/`.

## The toolchain, as established by the rebuild

- **Compiler, assembler, linker and libc:** Mark Williams C **3.0.5**. Its code generator matched every test function instruction for instruction (`GetTerrain`, `SetPt` and `SubPt` from the game, and the whole loader).
- **Start-up code:** `crts0.o` from MWC **2.1.7**. The 3.0.5 one differs.
- **Driver:** a plain `cc` with no options. The default flags (`D220000000000000`) are enough: no `-O`, no `-VPEEP` and no PC-relative addressing.
- **Link order:** `crts0.o`, then the C modules, then the assembly modules, then `libc.a` (the order `cc` passes them to `ld`).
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
| `mwcbuild.py` | Builds a target (now `prg`) from a fresh toolchain tree, strips it and compares it with the original. |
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

## Converting a game module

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

## Plan for PIRATES.DAT

The same method, scaled up. In order:
1. **Module map:** find the translation-unit boundaries. Each C module's string literals (`.strn`) and data sit together in the data segment, in link order, so the data segment shows where modules start and end. Then work out the C / assembly split (see the main README's "Compiler and hand-written assembly").
2. **Libraries:** check which modules come from MWC 3.0.5 `libc.a` and which from the 2.1.7 `libm.a` (the static analysis matched the math library to 2.1.7).
3. **Per-function matching:** write C for each function and compile it. Compare its code with the original, with relocated words masked, and iterate until the bytes match. The harness compiles one module in under a minute.
4. **Assembly modules:** the battle-engine helpers, the sound driver, the animation handlers and the protection code.
5. **The copy protection:** `OpenResFile` is stored encrypted on disk, and the CRC checks cover the code. The build therefore needs a post-link step that encrypts the routine with key 0x3E0F, the way the shipped binary was produced (`analysis/disk_protection.md`, `analysis/diskchk.py`).
6. **Link, strip, compare** with `extracted/files_DiskA/PIRATES.DAT`.
