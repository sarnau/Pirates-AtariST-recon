# MWC 3.0.5: from instructions back to source

Established while matching the game modules, each by compiling with the real compiler. The tags in brackets say which groups found the same thing: [A] main/town/governor, [C] career/newgame, [D] system/voyage/seabtl, [E] sprite/trade/anim, [F] event/strbtn/savegame/filesel, [G] the assembly modules. This file will be merged with the other groups' findings.

## Evaluation order and operand placement
- **Binary operators** (`+ * | - < ==` and the double helpers): the **right operand is evaluated first** (into d1, or kept in memory), then the left into d0, then `op d1,d0`. So `move b,d0; add a,d0` came from `a + b`. Writing the decompile's operand order often comes out reversed: swap the operands in the source. [A][C][E]
  - When the left operand is a plain memory value the rule is not consistent. Try both orders. [C]
  - An `(An)` or register operand tends to become the source operand. [E]
- **Constants float to the end of a `+` chain.** `a + 1560 + b` compiles as `a + b + 1560`. To keep the constant before `b`, write `b + (a + 1560)`. [A]
- **Mixed signedness:** `int + unsigned` gives `ext.l`, `unsigned + int` gives swap/clr/swap. The left operand's type seems to decide. A cast also moves the operand order. [E]
- **Assignment inside a condition:** a store followed by reuse of d0 (`move d0,-6(a6); cmpi #28,d0`) is `if ((r = …) < 28)`. A reload means a separate statement. [A]
- **Chained stores:** `a = b = c = 0` stores the innermost first. [A][E][F]
- **`left != call()`** keeps the left operand in d3 across the call (a cc1 temp, saved with `move.l d3`): TrackButton, `gDriveMode != Dgetdrv()`. [F]
- **Size variables:** `n = 260; if (write(fd, p, n) != n)` reloads n from its slot; `write(fd, p, n = 260)` goes through d0. [F]
- **Assigned conditions:** `x = cond;` compiles as a materialised boolean (`moveq #1 / bra / clr`). [F]

## Control flow
- **`if (x) continue;`** puts the loop increment right after the test (`beq body; incr; bra top`). `if (!x) { … }` does not. [A]
- **if/else vs ternary, pointer form:** when each arm reloads the same pointer (two `movea`) the source was `if/else`; a single `movea` means `?:`. [F]
- **Two-case switch:** a compare chain with the keys sorted; the bodies follow source order. [F]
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
- **Enums are stored in the smallest type that holds their values** (0–4 → an unsigned byte: `.byte` data, `move.b` stores, `clr d0; move.b` loads). A variable kept as a word in the original was therefore not declared with such an enum type. Use an `enum` to name the values, and declare variables and parameters `int` (`enum SceneMode` / `gSceneMode`). Enumerators used as constants compile like `int` constants. [lead]
- **Testing a word field:** `x >= 1` gives `cmpi #1,mem; blt`; `> 0` and `!= 0` load the field into d0 first. No C form gives `tst mem` (CloseResFileHandles: hand edit). [res]
- **Returning a test:** `if ((r = f()) == -1) return 0; return 1;` gives `bne / clr / bra / moveq #1`; `return (r = f()) != -1;` the opposite order. [res]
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
- **`if (regptr)`** on an address-register variable goes through a frame temp (`move.l a4,-84(a6); move.l -84(a6),d0`) that adds 4 to `link`. `if (p = f())` gives `movea d0,aN; move.l aN,d0` instead. [C][F]
- **Pointer advance:** the cast lvalue `(char *)p += n` is accepted and gives `adda.l`; `p = (T *)((char *)p + n)` gives `add.l` + `movea`. [F]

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

## Traps for new C (found writing the C_CODE modules) [ccode]

These are places where MWC 3.0.5 compiles correct-looking C into code that does something else. They matter for C
written from scratch (the C_CODE versions of the assembly modules), not for the rebuild, which only had to match
bytes. Check the `cc -S` output for them.
- **`ptr + i` with i a 16-bit variable or struct field** is a long add: `adda.l field,an` takes the following word
  along, `movea.l dn,an` the register's high word. The subscript `p[i]` sign-extends correctly (`movea dn,an`).
- **A pointer difference is a 16-bit int:** `end - start` over more than 32 KB comes out negative or wrong. Write
  `(long)end - (long)start`.
- **`(unsigned)(a + b) >> n`** can lose the cast and shift with `asr`; `(unsigned)(x - 44) >> 3` did, other sums
  did not. Assign to an `unsigned` variable first, then shift.
- **`(char)ucharptr[i]`** is not sign-extended, and **`(unsigned char)charptr[i]`** still is: the cast on a byte
  load is lost. Read through a pointer of the wanted type: `((char *)p)[i]`, an `unsigned char *` base.
- **`(int)(unsigned expression)`** used as an index was zero-extended (`swap`/`clr`/`swap`), not sign-extended.
- **A store of 0 to a hardware register** compiles to `clr.b`, which reads the register first; store a variable
  holding 0 instead (sound.c, mididigi.c).

## Hand edits (no C form found; applied by tools/handedits.py)
- **ScanSaveFiles (filesel.c, 2 bytes):** the original loop is `trap Fsfirst; X: move.l d0,d0; bne out; body; trap Fsnext; bra X`, one test of d0 shared by both calls and no variable. Every C form tried gives `move.l d0,d0; beq body` after Fsnext, or a stored variable. The forms tried: do-while, `if (!Fsfirst()) for (;;) { …; if (Fsnext()) break; }`, gotos, long and register variables, a first-time flag. The build applies it as a hand edit (`tools/handedits.py`), like `CloseResFileHandles`'s `tst` + `nop`.

## The assembler (MWC 3.0.5 `as`) [G]
- **Absolute addresses:** a bare number or symbol is always abs.l. abs.w has no syntax (the manual's `e:s` is rejected): write those instructions as `.word` with the mnemonic in a comment.
- **Kept as written:**
  - `add $n,dn`, `cmp.b $n,dn` and `adda.l $n,an` keep the "immediate source" encodings (D07C, B63C …) rather than becoming addi/cmpi.
  - `x(pc)` and `x(pc,dn)` work, forward references included.
  - `0(an,dn)` is a word index; `dn.l` gives a long index.
- **Byte immediates:** a negative one is stored as 0xFFxx; write it unsigned (`$254`, not `$-2`).
- **Branches across files are not resolved:** a `bra`/`bsr` to a label in another module has to be a `.word` with the fixed displacement. [res]
- **Branches:** no relaxation. `bra` is always 16-bit, `bra.s` always 8-bit, and an 8-bit displacement of −128 is rejected.
- **movep:** only `movep.l dn,d(an)` encodes correctly. The other movep forms are wrong: use `.word`.
- **movem:** takes only `$mask`, and the mask is used raw for `-(a7)` too.
- **Syntax:** `;` ends a statement even inside a `/` comment. Lines over about 128 characters fail. The assembler writes an object even after errors, so check the console for `NNNN x:` lines.
- **objdump pitfalls when reading the listing:**
  - the 8-bit displacement of an indexed mode is printed in hex without `0x`;
  - runs of zero words collapse to `...`;
  - abs.w and abs.l look the same.
- **dis2mwc.py** (`source/tools/`) converts a range of the listing to MWC-as source. With `--refine` it assembles under Hatari and turns every instruction that does not reproduce into `.word`.

## Named constants [const]
- **Identical redefinitions are accepted:** cpp takes a second `#define` of a name silently when the tokens are the same (whitespace and comments do not count), so a module's local `#define CAREER_OVER 255` can stay next to the same define in pirates.h. A different value is an error (`"FOO" redefined`, no object), and `(-1)` vs `-1` are different tokens. [X]
- **Clearing a flag bit with its name:** `uchar &= ~CITY_KNOWN & 0xFF` compiles exactly like `&= 0x7F`; `(unsigned char)~CITY_KNOWN` does not. The same form works on int and long targets (`~LU_VISIBLE & 0xFF`, `gVisitFlags &= ~VF_NO_DIVIDE & 0xFF` for `0xF7`). [X]
- **Folded forms that compile the same:** `1 << TRAVEL_MAPS` for `0x10`, `&gCursors[CURSOR_ARROW]` for `gCursors`, `RETIRE_JOBS - 1` for `23`, `NATION_SPAIN + 1` for `1`. [X]
- **`sizeof` is a signed int constant:** `i < sizeof(VoyageState)` compiles like `i < 160` (signed compare), and `(long)sizeof(CityResource)` like `0x4BAL` (still a `pea`). [Y]
- **`-1` stored into a byte is not `0xFF`:** in `gTreasureFleetTown = v >= 15 ? -1 : route[v]` the ternary is computed as an int, so `0xFF` (ROUTE_AWAY) gives different code; keep `-1` there with a comment. A compare `uchar == 255` takes `ROUTE_AWAY` (`0xFF`) fine. [Y]
- **Tests against a 0 choice:** `f() == MENU_YES` (0) compiles like `!f()`, in an `if` and in a `return` (TavernRecruit, TavernMapSeller, ConfirmAction). But `if (AlertBox(...))` must not become `== ALERT_RIGHT` (1). [Z]
- **Folded constant expressions** also work in a static initializer (`gSysEvtMask = EVERY_EVENT & ~(1 << KEY_UP)` for `0xFFEF`) and in sizes: `(long)AH_SIZE` for `46L`, `count * (VARIANTS + 1) + 1`, `(long)SKILL_FENCING` for `1L`. `n = sizeof(gParty)` into an int is `n = 28`. [Z]
- **Shared names from group Z:** qdraw.h `MODE_NORMAL/MODE_OPAQUE/MODE_XOR` (GrafPort.mode, for `gThePort->mode = 1 / 0`) and `MP_LOCKED/MP_PURGEABLE/MP_RESOURCE` (master pointer flags); event.h `CHAR_CODE_MASK` (`message & 0xFF`); strbtn.h `NO_BUTTON` (-1); pirates.h `CURSOR_*`, `ONE_FLOPPY/TWO_FLOPPIES/HARD_DISK`, `RES_FILE_A/B/BOOT`, `OPEN_READ/WRITE/RDWR`, `SEEK_START`, `PLAYER_STATE_SIZE`. A frame "style" of DrawWindowFrame is a colour: `DrawWindowFrame(r, 9)` is `COLOR_TEXT`. [Z]
- **More forms that compile the same [L2]:** `while (state == CAREER_AT_SEA)` (0) like `while (!state)`; `x & (~LU_MERGE_MASK & 0xFF)` in an expression like `x & 0x8F` (keep the parentheses); `write(fd, &tag, sizeof(tag)) != sizeof(tag)` like `4`; `BlockMove(.., (long)sizeof(LandUnit))` like `16L`; `pos += sizeof(BitMap)` on a long like `14`; `i < sizeof(EngineBlock) / sizeof(long)` like `40`. But `i <= 3` must stay `<=` (`i <= LAST_PLAYER_UNIT`), not `i < FIRST_DEFENDER`. [const]
