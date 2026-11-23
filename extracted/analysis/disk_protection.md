# Pirates! (Atari ST) – track-79 key-disk check

Addresses are PIRATES.DAT relocated to base 0x10000. `diskchk.py` in this folder reproduces every value below from the STX image and the program file.

## Track 79 on Disk A

12 sectors instead of 9 (6258 bytes). In physical order:

| Sector | Byte pos | Notes |
|---|---|---|
| 1, 6, 2, 7, 3, 8, 4 | 90 … 3595 | normal; 6–8 and 4–5 filled with $E6 |
| **247** | 4177 | ID only 90 bytes before sector 9: its data field contains sector 9's ID header (`A1 A1 A1 FE 4F 00 09 02`) and data. Reads with a CRC error. |
| 9 | 4267 | starts `F0…FF "HLS DUPLICATION"` (made by the HLS duplicator), then $F7 |
| 5 | 4849 | |
| 245 | 5432 | normal, $E6 |
| **246** | 6015 | last sector; its 512 bytes run past the index into the start of the track. Reads with a CRC error. |

## DiskProtectionCheck (0x1F37A)

1. Malloc 0x1200. Write `"HLS "` into the last long of each of 9 sector slots.
2. Floprd track 79 sectors 1–9. Fail (−16) if a sector contains `$A1A1` followed by `$FE`/`$FB` (a copier that dumped raw track bytes), or if a slot still ends in `"HLS "` (sector not delivered).
3. Floprd 247 → buf+0, 245 → buf+0x400, 246 → buf+0x600. Each must return 0 or E_CRC (−4).
4. Copy sector 9 to buf+0x200, giving `247 | 9 | 245 | 246`.
5. Save the trace vector ($24), which the loader set to `'s! S'` = 0x73212053.
6. `key = CRC16(code 0x1F37A..0x1F59F, 275 words, init 0x7321, poly 0x2053)` = **0xD14F**
7. `result = CRC16(buffer, 841 words, init 0x2053, poly key)` = **0x3E0F**
8. Return the result to the **return address + 16**.

CRC16 is MSB-first over big-endian words (0x1F51A). So the result depends on the exact bytes of the overlapped sector 247, the wrap-around sector 246, the protection code itself and the loader's vector. It is never compared with a constant. It is used as a decryption key.

## Caller: OpenResFile (0x285C6)

The first call opens APIRATES.REZ. The zero runs in this function are `ORI.B #0,D0`, used as 4-byte no-ops to break up the code.

1. `CRC16(protection code, init 0xFFFF, poly 0x8005)` = 0xB083 is added to the word at 0x28682. That turns 0xAF7D (a Line-A trap) into `BRA.W`, which leads through 0x2857C to 0x2869C. Patched protection code leaves a crash here instead.
2. Check A (vector CRC 0x64A5), then `jsr DiskProtectionCheck`. The `addq / jsr checkB / cmp #6969 / ble` after the call is a **decoy** that never runs, because the routine returns 16 bytes later.
3. Result ≤ 0: show "insert your original Pirates! key disk (Disk A) in A:" and retry.
4. Result > 0: run `DecryptOpenResFile` (0x286E8, supervisor mode). It applies the key to the function's own code: 0x28836 −= key, 0x288BC −= key, 0x28876…0x2887E += key, 0x288D6…0x288F6 −= key. With 0x3E0F this produces clean code: the Fread of the resource header and map, and linking the file into the list at 0x32012. With any other key, resource loading is broken.
5. Wipe the decryptor (zeroes 0x286E8–0x2877B).
6. If the key disk had to be requested, ask for "a backup copy of Disk A" and loop until the check fails. So you can play from a backup after showing the original once.
7. Fill 0x1F37A–0x1F515 with `$4ED0`, clear the trace vector, run check B (expects 0xB52C; over the loader's original vector values, with the trace vector still set, the same CRC gives 0x7038).

## Other tamper checks on the protection code

* 0x19B06: `CRC16(0x1F37A, 267 words, init 0x1234, poly 0x4321)` must be 0xC613, else Pterm(2).
* 0x1D36E: `CRC16(0x1F37A, 275 words, init 0x8005, poly 0x0FFF)` must be 0x574C, else Pterm(2).

Both values match the shipped file.

## Cracking implications

A crack has to supply the key 0x3E0F, or pre-decrypt OpenResFile. NOP-ing the `cmp #6969` does nothing, and patching 0x1F37A–0x1F59F breaks four CRCs. Anything that patches this function also has to account for the runtime add at 0x28682 and for check B, which needs the trace vector cleared.

Tested in Hatari with patches in RAM only (`runtime_verification.md`, second campaign):
- **Normal boot:** DiskProtectionCheck returns to its return address + 16 (0x286D8) with D0 = 0x3E0F; the decoy never runs.
- **`cmp #6969` / `ble` NOP-ed:** no effect; the game reaches the main menu.
- **The `jsr` NOP-ed (0x286C2):** not harmless. The decoy then runs check B with the trace vector still set, the vector CRC is not 0xB52C, and the failure branch (0x1F57C) fills RAM from 0x800 with $4ED0. The machine crashes with a bus error at PC 0x4ED04ED0.
- **One byte changed in the protection code (0x1F59E):** the self-CRC becomes 0x0439 instead of 0xB083, so the word at 0x28682 turns into 0xB3B6 instead of `BRA.W`, and the game falls back to the GEM desktop.
- **A disk image without the key track:** the game asks for the "original Pirates! key disk".

## Encrypted code: complete list

Only 25 words (50 bytes) of PIRATES.DAT are stored encrypted, all in OpenResFile. Nothing in PIRATES.PRG is encrypted.

Every other part of the code segment disassembles cleanly, apart from the sound-effect tables at 0x2D2A0–0x2E42F, which are plain data. The REZ resource files hold no code.

| Words | Stored as | Decryption | Decrypted |
|---|---|---|---|
| 0x28682–83 | `AF7D` (Line-A trap) | + 0xB083 (CRC of protection code) | `BRA.W 0x2857C` (skips an exit) |
| 0x28836 | plain + key | − 0x3E0F | `LSL.L #2,D0` (index into file-name table) |
| 0x28876–7F | plain − key | + 0x3E0F | `MOVEQ #16,D0 / MOVE.W D0,-(SP) / PEA -16(A6) / MOVE.W D5,-(SP)`: Fread of the 16-byte resource header |
| 0x288BC | plain + key | − 0x3E0F | `MOVE.L A3,-(SP)`: buffer argument of the Fread of the resource map |
| 0x288D6–F7 | plain + key | − 0x3E0F | copy header (data/map offsets and lengths), file handle and file index into the file record; `MOVEQ #0,D7` |

The disk key is never stored. It only appears as the result of the track-79 CRC, and the decrypted bytes survive only in RAM.
