# MWC 3.0.5: from instructions back to source

Established while matching the game modules, each by compiling with the real compiler. The tags in brackets say which groups found the same thing: [A] main/town/governor, [C] career/newgame, [D] system/voyage/seabtl, [E] sprite/trade/anim. This file will be merged with the other groups' findings.

## Evaluation order and operand placement
- **Binary operators** (`+ * | - < ==` and the double helpers): the **right operand is evaluated first** (into d1, or kept in memory), then the left into d0, then `op d1,d0`. So `move b,d0; add a,d0` came from `a + b`. Writing the decompile's operand order often comes out reversed: swap the operands in the source. [A][C][E]
  - When the left operand is a plain memory value the rule is not consistent. Try both orders. [C]
  - An `(An)` or register operand tends to become the source operand. [E]
- **Constants float to the end of a `+` chain.** `a + 1560 + b` compiles as `a + b + 1560`. To keep the constant before `b`, write `b + (a + 1560)`. [A]
- **Mixed signedness:** `int + unsigned` gives `ext.l`, `unsigned + int` gives swap/clr/swap. The left operand's type seems to decide. A cast also moves the operand order. [E]
- **Assignment inside a condition:** a store followed by reuse of d0 (`move d0,-6(a6); cmpi #28,d0`) is `if ((r = …) < 28)`. A reload means a separate statement. [A]
- **Chained stores:** `a = b = c = 0` stores the innermost first. [A][E]

## Control flow
- **`if (x) continue;`** puts the loop increment right after the test (`beq body; incr; bra top`). `if (!x) { … }` does not. [A]
- **if/else vs ternary:** an assignment in both arms of an if/else gives a store in each arm. A ternary computes into d0 and stores once. A ternary used as a call argument pushes in each arm. [C]
- **cc2 moves case blocks and merges tails.** The original's block order can come from a different case order in the source: if a switch's tail merge is wrong, try permutations of the cases. [E] Big switch "goto webs" come out right when each case is written naturally, with its own duplicated tail. [C]
- **Shared tails:** when an else arm sits after the loop's back-branch, the shared tail was duplicated in both arms. [C]
- **A returning block at the far end of a function** is `goto done;` with the label after an infinite `for (;;)`. [E]
- **`switch (f())`** has no `tst`. Jump tables start at 0, and a dead `bra` follows the `jmp`. [A]
- **Compare against the constant the original uses:** `n <= 2` and `n < 3` compile differently. [D][E]
- **Duplicated tails:** write the tail out at each case or branch, and cc2's cross-jump and common-sequence passes merge them the way the original did (DrawSeaSparkles, SeaBattle, SetupCoastalBattle). [D]

## Types and casts
- **`unsigned char`** promotes to `unsigned` (mulu, lsr, bcc/bhi). Used directly as an array subscript it is signed (`muls #28`). `((int)type + 1) * 5` is needed to get muls. [A][C]
- **Casting to `unsigned char`:** `uc = (unsigned char)(expr)` gives two `andi #255`. `(unsigned char)intGlobal` reads the low byte (`moveq #0; move.b g+1; andi #255`). [A][C]
- **`(char)ucharfield`** gives `ext.w` twice. [C]
- **Discarded results:** `(void)f()` emits one `ext.w d0` after the call; `(char)f()` emits two. That explains the stray `ext.w d0` after DrawTextWindow, Duel, Melee and WordWrapText. [A][C]
  - A function that ends in `(void)f();` with **no return statement** "returns" that extended d0. StartSeaBattle does this, and its callers use the value. [D, settled by the lead]
- **Integer `x -= double`** converts first, then subtracts as integers. Match it with an explicit cast, e.g. `(unsigned)(…)`, or `(unsigned char)(unsigned)(…)` for a byte target (that gives udcvt + `and #255`). [C]
- **`x - 1` on an unsigned** gives `addi.w #-1`, not `subq`. [A]
- **`uchar &= ~0x80`** gives `andi.b #$FF7F`; the original wrote `0x7F`. `gVisitFlags &= 0xF7` on a long gives `andi.l #247`. [A]
- **`char` functions:** the result is never extended, by callee or caller. A `(char)` cast of an int gives `ext.w` twice. [D]
- **`uchar + (unsigned long)c`** zero-extends directly (`moveq #0; move.b`); `(unsigned long)uchar` goes through `uint` (swap/clr/swap). [D]
- **`x = expr - call()`** keeps `expr` in a register variable only when written as `v = expr; v -= call();`. [D]
- **RANDOM with a shifted result:** `n ? (int)((unsigned)XbiosRandom() % n) : 0` gives `asr` instead of `lsr` when the result is shifted later. [D]
- **Pointer differences** are 16-bit ints. `(long)p - (long)q` gives `sub.l`. [C]
- **Bitfields:** `unsigned x:1` fields are allocated from the LSB. Single-bit tests on bytes become `btst`, as do `reg & 1` and `gGameFlags & 4`. [C][E]

## Constants
- **The constant -1:**
  - A pushed `move.w #-1,-(sp)` comes from `0xFFFF` (event masks); `-1` gives `moveq #-1` + `move`.
  - Storing into an unsigned word gives `move.w #-1,mem`.
  - A `char` target with `moveq #-1` means `-1` was written. [A][C][E]
- **Long constants of 128 or more** are pushed with `pea` (`NewPtr(512L)`, `pea $416E696D` for `'Anim'` as `0x416E696DL`). [A][E]
- **Doubles:** used as operands they are pooled per module in first-use order, even when the low long is zero. An assigned constant is inlined. (modules.md)

## Frames and registers
- **Locals** get frame offsets in declaration order, the first declared nearest the frame pointer. A local that is set but never read still occupies its slot and must be declared. [E]
- **Spill slots:** cc1 spills into frame slots below the declared locals; these count in the `link` size. [C]
- **Register saves:** one saved register is `move.l Rn,-(sp)`, but `link` still reserves 4 bytes for it (frame = locals + 4). Several registers use `movem.l mask,(sp)` into the frame. MWC never emits `movem -(sp)`. [E] (modules.md)
- **Register variables:** up to five data registers, D7–D3 in declaration order (a register `char` got D3), then A5, A4, … Register parameters take D7 / A5 first. [C]
- **`if (regptr)`** on an address-register variable goes through a frame temp (`move.l a4,-84(a6); move.l -84(a6),d0`). [C]

## Library and system calls
- **osbind.h inlines the traps:** `Random()`, `Setpalette()`, `Setcolor()`, `Fsfirst()` → `trap #14` / `trap #1`; `Pterm(n)` → `trap #1`. [C][E]
- **RANDOM(n):** `#define RANDOM(n) ((n) ? XbiosRandom() % (n) : 0)` with `unsigned XbiosRandom()` reproduces `andi.l #$FFFF; divu` and the zero test. A constant `n` folds the test away. [A]
- **ABS(x):** `((x) < 0 ? -(x) : (x))` on an unsigned difference gives `sub; bcc`. [A]
- **MIN:** `x < y ? x : y` matches the min idiom. [E]
- **`isdigit` / `isalpha`** read `_ctype+1`. [E]

## Data
- **Small structs as results:** a 4-byte struct return uses the pointer form, not d0, so `GetSteeringInput` is declared `long` and read through a union. [D]
- **Assignment inside an argument** (`f(…, h = g())`) gives `move.l d0,local; move.l d0,-(sp)`. [D]
- **Struct copies:** an 8-byte struct assignment is two `move.l -(a1),-(a0)`; a 32-byte one is a `dbf` loop. A Point passed by value is one `move.l`. [A][E]
- **Odd sizes:** a 7-byte record (ShipRecord) cannot be a C struct, because MWC pads it to 8. Use `unsigned char [7]` with field offsets. [A]
- **`gTitleVersion` (0x375CA):** a file-scope `static char gTitleVersion[]` defined before `gThePort` reproduces the layout (open question 1, for system.c). [D]
- **Initialised data alignment:** file-scope initialised scalar `char`s are padded to even (each takes a word). Char arrays are not aligned. [E]
- **Engine base 0x37D1C:** it lies inside town.c's 84-byte static `gMerchantPictureVariants[42][2]`. Other modules reach it as a symbol plus a constant (melee.c: `gFencingMoves - &gEngineA5Base`; seabtl.c: `(char *)&gParty - 0x2F4`). [A][D][E]
- **Big globals that are single objects:** `gCityData` (CityResource, 1,210 bytes), `gPlayerState` (260 bytes), `gVoyageState` (160) and `gParty` (28). Many Ghidra names are fields inside these, which matters for ordering the commons. [C][E]
