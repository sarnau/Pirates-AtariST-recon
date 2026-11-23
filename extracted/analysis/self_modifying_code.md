# Self-modifying code in Pirates! (Atari ST)

Found by `smc_scan.py`, a static scan for writes into TEXT. It covers absolute destinations, plus `LEA`/`MOVEA #` of a code address followed by a write through that register. Every hit was then read by hand.

- **PIRATES.PRG (loader):** none.
- **PIRATES.DAT:** 4 groups, plus 2 that only write data tables stored in the code segment.

Every site is bookmarked in Ghidra (categories `SMC`, `SMC target` and `data-in-text`) by `ghidra_scripts/SmcAnnot.java`.

## 1. Copy protection (all one-shot)

| Writer | Target | What |
|---|---|---|
| 0x1F482 | 0x1F5A4 | SaveTraceVector stores vector $24 into the code area; the disk-check CRC reads it back |
| 0x28670 | 0x28682 | adds CRC(protection code) = 0xB083: 0xAF7D (Line-A trap) becomes 0x6000 `BRA.W` |
| 0x2872C, 0x28746, 0x2875C, 0x28772 | 0x28836, 0x288BC, 0x28876–7E, 0x288D6–F6 | decrypt OpenResFile with the disk-check result 0x3E0F (±key per word) |
| 0x287AE | 0x286E8–0x2877B | zero the decryptor after use |
| 0x28806 | 0x1F37A–0x1F515 | overwrite DiskProtectionCheck with `$4ED0` (`JMP (A0)`) |
| 0x1F50E, 0x1F586 | $800 → end of RAM | failed vector check: endless `$4ED0` fill that destroys all code |

## 2. Sound interrupt on/off switch

The Timer A handler (0x2CD42) calls 0x2CD7E. The first instruction there is a `NOP` that is patched to `RTS` (0x4E75) and back (0x4E71):

| Writer | Target | Purpose |
|---|---|---|
| 0x2CA86 / 0x2CA98 | 0x2CD80 | RTS during driver re-initialisation, then NOP |
| 0x2CB3E / 0x2CBAA | 0x2CD80 | sound off / on (skipped if already in that state) |
| 0x2CF26 / 0x2CF34 | 0x2CD7E | lock out the interrupt while a sound is started on a channel |

This works as a cheap mutex: the interrupt keeps firing but returns at once.

## 3. Line drawing with colour-specific opcodes

The 4-bitplane Bresenham routine patches its own pixel-plotting instructions for the current colour before the loop:

| Writer | Source table | Target | Size |
|---|---|---|---|
| 0x2E74C | 0x302A0 + colour×8 | 0x2E75A | 4 × `BSET/BCLR Dn,Dn` (x-major lines, register-buffered) |
| 0x2E7CA | 0x300A0 + colour×16 | 0x2E7DE | `BSET/BCLR Dn,(A0)` + 3 × `…,d(A0)` (y-major lines) |

Each table has 32 entries:
- entries 0–15 set or clear each plane for colours 0–15;
- entries 16–31 are XOR mode, with `BCHG` for the planes that are set and `NOP` for the others.

Related trick, which is not a write: SetPixel (0x2E836) pushes 0x2FAFA and then 0x300A0+colour×16, and executes `RTS`. That jumps straight into the opcode table. Each entry ends in `RTS`, which returns into 0x2FAFA.

## Not code: data tables inside TEXT

- 0x2CEAC–0x2CEE0 write per-channel parameters into sound-effect records at 0x2D2AE–0x2D2DA.
- 0x2D314–0x2D320 clear one word in records at 0x2DABE/0x2DB36/0x2DB9A.

The records (0x2D2A0 onward) are only ever reached by `LEA` and passed to the sound starter 0x2CF18; nothing jumps into them.

## Code-integrity checks (reads of code, related)

| At | Range | init / poly | Expect |
|---|---|---|---|
| 0x19B06 | 0x1F37A, 267 words | 0x1234 / 0x4321 | 0xC613 |
| 0x1D36E | 0x1F37A, 275 words | 0x8005 / 0x0FFF | 0x574C |
| 0x187CA | 0x1F51A (CRC routine), 66 words | 0x0110 / 0x1964 | 0xBDC8 |
| 0x212BC | 0x1F51A (CRC routine), 66 words | 0x01D8 / 0x07A9 | 0x3FB5 |
| 0x28666 | 0x1F37A, 275 words | 0xFFFF / 0x8005 | (added to 0x28682) |
| 0x1F426 | 0x1F37A, 275 words | trace vector | (disk-check key) |

All expected values match the shipped file. A failure calls Pterm(2).

## Limits

The scan is static. It would miss writes through pointers computed at runtime or passed in from elsewhere, and code built in RAM. As a check:
- All 34 indirect `JMP/JSR (An)` were reviewed. They are compiler switch tables, a hook pointer at 0x381C8 and C-library callbacks; none goes to generated code.
- Every code address used as data (`PEA`) was reviewed too.
