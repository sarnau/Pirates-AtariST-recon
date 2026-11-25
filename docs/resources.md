# The resource files of Pirates! for the Atari ST

This document is the reference for the game's data files: the two Macintosh-style resource files `APIRATES.REZ`
(disk A) and `BPIRATES.REZ` (disk B), and `XPIRATES.REZ` with the logo and the title screen. It gives the file
layout byte by byte, how the game opens, searches, loads and purges resources, the format and the users of each of
the ten resource types, a complete inventory of what is in each file, where the extraction tools put everything,
and what a modder has to watch when putting changed data back. It is written for someone who wants to read,
extract, change or replace the game's data. The pictures and sprites themselves are described in
[graphics.md](graphics.md); the toolbox around the Resource Manager in [code_structure.md](code_structure.md#8-resources-and-the-mac-like-toolbox).

Addresses are Ghidra addresses (image base 0x10000). Offsets, ids, attributes and masks are hex; sizes and counts
are decimal. All multi-byte values in the files are **big-endian**, and all text is **Mac Roman**. Every count and
size below was taken from the files in [`../extracted/files_DiskA/`](../extracted/files_DiskA/) and
[`../extracted/files_DiskB/`](../extracted/files_DiskB/) with a script, and every layout from the source in
[`../source/dat/src/`](../source/dat/src/).

## Contents

1. [The three files](#1-the-three-files)
   1.1 [Two container formats, six encodings](#11-two-container-formats-six-encodings)
2. [The layout of a REZ file](#2-the-layout-of-a-rez-file)
3. [How the game uses the files](#3-how-the-game-uses-the-files)
4. [The resource types](#4-the-resource-types)
5. [Inventory](#5-inventory)
6. [XPIRATES.REZ](#6-xpiratesrez)
7. [The extracted files](#7-the-extracted-files)
8. [Changing the data](#8-changing-the-data)
9. [Where to look](#9-where-to-look)

---

## 1. The three files

| File | Disk | Size | Holds | Read by |
|---|---|---|---|---|
| `APIRATES.REZ` | A | 117,667 | 373 resources of 10 types: all text, the towns, the starting setups, the per-era tables, the map, the fencing table, the fencing sprites, 7 scene pictures | `OpenResFile(RES_FILE_A)` in `InitSystem` |
| `BPIRATES.REZ` | B | 344,696 | 144 resources of 4 types: 58 scene pictures, 71 sprites, 14 colour-variation tables, the hidden-site points | `OpenResFile(RES_FILE_B)` at the end of `TitleMenu` |
| `XPIRATES.REZ` | A | 48,840 | the MPS Labs logo and the LZW-packed title screen; **not** a resource file | the loader `PIRATES.PRG` and `ShowTitlePicture` (section 6) |

The split follows the order in which the game needs things. Disk B is only asked for after the title menu, once a
career has been set up. Everything needed before that point is on disk A: the title menu, the intro story and quiz,
and the intro sword fight with its pictures (`TAV`, `GOVERNOR`, `QUESTION`, `BODY`, `HEAD`, `MERCHMAN`, `DECK`) and
its sprites (the 72 `MSpr` of the two fencers and the large steering arrows).

### 1.1 Two container formats, six encodings

The three files share a name pattern but not a format. `APIRATES.REZ` and `BPIRATES.REZ` have the same format, a
Macintosh resource fork (section 2). `XPIRATES.REZ` is something else: a plain file with two pictures at fixed
places (section 6). The `.REZ` name says nothing about the layout.

| | APIRATES.REZ, BPIRATES.REZ | XPIRATES.REZ |
|---|---|---|
| Container | Mac resource fork: 16-byte header, 240 bytes not read, data area, resource map | none: a long, then raw data |
| First 16 bytes | dataOffset 0x100, mapOffset, dataLength, mapLength | 0x00004824 (the offset of the title block), then the logo palette |
| Directory | the map: types, ids, attributes, names | none; the reader knows the offsets |
| Found by | type and id (`GetResource`), never by name | fixed offsets (0x4 for the loader, the long at 0x0 for the game) |
| Read by | the Resource Manager of PIRATES.DAT (resource.c) | the loader PIRATES.PRG and `ShowTitlePicture` |

A tool that takes XPIRATES.REZ for a resource fork reads a "dataOffset" of 0x4824 and a "mapOffset" of 0x10, just
after the header: it should check that `dataOffset` is 0x100 and that `mapOffset + mapLength` is the file size.

**A and B differ only in their contents** and in the bytes the game does not read. Both files were written by a Mac
tool, with ResEdit as their creator, and the unread area holds that tool's file record:

| Offset | APIRATES.REZ | BPIRATES.REZ | What |
|---|---|---|---|
| 0x30 | `\x0DaPirates.rsrc` | `\x0DbPirates.rsrc` | the Mac file name, a Pascal string |
| 0x42, again at 0x52 | `rsrc` `RSED` 0x0100, (14, 192) | `rsrc` `RSED` 0x0100, (77, 64) | Finder info: type, creator, flags (inited), the icon's position (v, h) |
| 0x72 | 0xA0555A4C | 0xA0555A6B | Mac date: 28 Mar 1989, 15:50:36 and 15:51:07 |
| 0x7A | 0x0001CBA3 = 117,667 | 0x00054278 = 344,696 | the length of the file itself |

The two files were saved 31 seconds apart.

**Inside the containers** the data comes in six encodings, one for each kind of data:

| Encoding | Used by | Details |
|---|---|---|
| Text, Mac Roman, NUL-terminated | `CStr`; `CSt#` (a word count, then the strings) | section 4.5, 4.6 |
| Fixed-layout binary records, big-endian | `City`, `Char`, `Main`, `PalC`, `Data` | sections 4.4, 4.7–4.10 |
| Raw planar bitmap with a `BitMap` header and a 1-bit mask | `MSpr` | section 4.2 |
| Raw planar tiles, one byte per plane, no header | `Font` 16 | section 4.3 |
| Raw planar bitmap, no header, no mask | the logo in XPIRATES.REZ | section 6 |
| MPS LZW (code width 9 to 11 bits), unpacking to a header and PackBits planar bitmaps | all 65 `Anim`; unpacked to raw data, the title block in XPIRATES.REZ | section 4.1, 6 |

An LZW block is easy to spot: its first word's low byte is the maximum code width, 0x0B. All 65 `Anim` resources
start with 0x43 0x0B: 0x43 is the first byte of the unpacked `'CA'` signature. The title block starts with
0x00 0x0B, because its unpacked data begins with the palette. Only the `Anim` pictures use PackBits, inside the
unpacked data. Nothing else in the three files is compressed.

---

## 2. The layout of a REZ file

The two REZ files are copies of a classic Macintosh resource fork, written by a Mac tool. The area at 0x30 still
holds the Mac file record: the names `aPirates.rsrc` and `bPirates.rsrc`, ResEdit's creator code `RSED`, and the
date (section 1.1). The game reads only the parts marked `*`.

```
file offset
0x000  header *          16 bytes: dataOffset, mapOffset, dataLength, mapLength (4 longs)
0x010  reserved           240 bytes, never read (zeros, and the Mac file record at 0x30)
0x100  data area *       dataLength bytes: for each resource a 4-byte length, then its bytes
mapOffset  map *         mapLength bytes:
         +0   16  copy of the header (zeros in the file; the game writes its own copy here)
         +16   4  next map    (zero in the file; the game links the open files here)
         +20   2  file ref    (zero in the file; the GEMDOS handle)
         +22   2  attributes  (zero in the file; the game keeps the file index here)
         +24   2  type list offset, from the map   = 28 in both files
         +26   2  name list offset, from the map
         +28   2  number of types − 1 *                     <- the type list starts here
         +30   8 × n  type entries * {type[4], count − 1, reference list offset}
               12 × m reference entries * {id, name offset, attributes + data offset, handle}
               name list: Pascal strings (length byte, then the text)
```

The two files:

| | APIRATES.REZ | BPIRATES.REZ |
|---|---|---|
| dataOffset | 0x100 | 0x100 |
| dataLength | 0x1B6B6 (112,310) | 0x5368E (341,646) |
| mapOffset = dataOffset + dataLength | 0x1B7B6 | 0x5378E |
| mapLength | 0x13ED (5,101) | 0xAEA (2,794) |
| file size = mapOffset + mapLength | 117,667 | 344,696 |
| types | 10 | 4 |
| references (12 bytes each) | 373 (4,476 bytes, map +110 to +4,585) | 144 (1,728 bytes, map +62 to +1,789) |
| name list | map +4,586, 515 bytes | map +1,790, 1,004 bytes |
| largest resource | 12,112 (`Anim` 50 `TAV`) | 15,451 (`Anim` 27 `SINKING`) |

The data area is packed without gaps: the resources follow each other, each a long length plus its bytes, and the
last one ends exactly at the map. Data may start at an odd offset (CSt# 4 in file A is at data offset 0x2AB5).

### 2.1 The type list

`ResTypeEntry` in [pirates.h](../source/dat/src/pirates.h), 8 bytes each:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| +0 | 4 | `type` | four characters, the `RT_...` constants: `RT_ANIM` = 0x416E696D = `'Anim'` |
| +4 | 2 | `countMinus1` | resources of this type − 1 |
| +6 | 2 | `refListOffset` | offset of the first reference, counted from the type list (map +28) |

### 2.2 A reference

`ResRefEntry`, 12 bytes:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| +0 | 2 | `id` | the resource id |
| +2 | 2 | `nameOffset` | offset into the name list, or −1 (0xFFFF) for no name |
| +4 | 1 | `attributes` | `resPreload` 0x04, `resLocked` 0x10, `resPurgeable` 0x20 |
| +5 | 3 | `dataOffset24` | offset of the resource from `dataOffset`, 24 bits |
| +8 | 4 | `handle` | zero in the file; the game stores the handle here once the resource is loaded |

The attribute byte and the 24-bit offset share one long, as on the Mac. `RES_DATAOFS(r)` reads the long at +4 and
masks it: `*(long *)&r->attributes & 0xFFFFFF`. The resource's length is the long at file offset
`dataOffset + RES_DATAOFS(r)`, and its bytes follow.

Two references from file A as an example:

```
00 01  FF FF  20  00 00 00  00 00 00 00     CStr 1: no name, purgeable, data at 0x100 + 0:   length 0xC4 (196), the text
00 A0  00 08  14  00 BD CF  00 00 00 00     MSpr 160: name at +8 ("\x05HIM00"), preload + locked, data at 0x100 + 0xBDCF
```

The attributes in use:

| Value | Meaning | File A | File B |
|---|---|---|---|
| 0x14 | preload + locked | 150 CStr, all 56 CSt#, all 72 MSpr, PalC 50 and 51, Anim 22, 50, 51, 103 | 42 MSpr (the 32 ships, the 8 small arrows, `compass`, `wind`) |
| 0x24 | preload + purgeable | Data 0, 1, 3, 4; all 6 Main; Font 16 | – |
| 0x20 | purgeable | 46 CStr (1–29, 31–40, 43, 44, 129, 131, 133, 136, 137), all 22 Char, all 6 City, PalC 53, Anim 53, 54, 55 | Data 2, 29 MSpr, all 14 PalC, all 58 Anim |

The game never reads names (there is no `GetNamedResource`). The pictures, sprites, colour tables and the map font
have names (`TAV`, `BARQ00`, `governor`, `mapfont`); text, tables and data do not. The names are as typed, with a few
slips: `MSpr` 182 is called `HIM1f` (it is the 23rd opponent part, `HIM16`), and some others mix case (`YOU0f`,
`YOU1d`, `GALL0d`).

### 2.3 Differences from a Mac resource fork

- The game takes the type list at map +28 and ignores the offsets at +24 and +26.
- The map's +16 to +23 hold the game's own fields (`ResMap` in pirates.h): the link to the next open file, the GEMDOS
  handle (−1 while closed) and the file index (0 = A, 1 = B) where the Mac keeps its map attributes.
- Only three attribute bits mean anything: 0x04, 0x10 and 0x20. The Mac's system-heap (0x40), protected (0x08) and
  changed (0x02) bits are not used.
- The handle field of a reference is the "loaded" flag: zero means "not read yet".

---

## 3. How the game uses the files

The Resource Manager is module 34 of PIRATES.DAT, split into six source files: [reopen.c](../source/dat/src/reopen.c)
(`ReopenResFile` 0x28528), `tramp.s`, [closeres.c](../source/dat/src/closeres.c) (`CloseResFileHandles` 0x28580),
[resprot.s](../source/dat/src/resprot.s) (`OpenResFile` 0x285C6 with the copy protection),
[resource.c](../source/dat/src/resource.c) (`CloseResFiles` 0x28982 to `EnsureResFileOpen` 0x28D2A) and `trace.s`.
[openres.c](../source/dat/src/openres.c) is `OpenResFile` as plain C, built in place of the protected one when
`COPY_PROTECTION` is 0. An overview of the toolbox is in [code_structure.md, section 8](code_structure.md#83-the-resource-manager).

### 3.1 Opening a file

`OpenResFile(fileIndex)` 0x285C6:

1. `OpenResFileWithDiskPrompt(fileIndex)` (filesel.c, 0x26636) waits until `gResFileNames[fileIndex]`
   (`"APIRATES.REZ"`, `"BPIRATES.REZ"`, 0x377FE) exists in the current folder, asking for the disk (section 3.4).
2. Opens the file, empties all purgeable resources (`PurgeResources`), reads the 16-byte header.
3. Allocates a pointer block of `mapLength` bytes, seeks to `mapOffset` and reads the whole map into it.
4. Links the map at the head of `gResFileList` (0x32012) and stores the header copy, the GEMDOS handle and the file
   index in it.
5. Walks every type and reference and loads each resource with `resPreload` through `LoadPreloadResource`. If no
   tune is playing, the first preload from file A starts one (`PlaySelectedSound(TUNE_GROUP_HONOURS, 1)`), so there
   is music during the load.

Opening file A preloads 295 resources (77,630 bytes); opening file B preloads its 42 locked sprites (5,888 bytes).

The two calls: `InitSystem` (system.c) opens file A right after the title picture; `TitleMenu` (newgame.c) opens
file B once, guarded by `gTitleShown`, after the player has started a career, loaded a game or picked an expedition.
In the shipped game the first call also runs the key-disk check, and the bytes that read the map and link it into
the list are encrypted until the disk key repairs them ([code_structure.md, section 13](code_structure.md#13-the-copy-protection)).
The REZ files themselves are not checked: the protection's CRCs cover only code in PIRATES.DAT.

### 3.2 Finding and loading a resource

`GetResource(type, id)` 0x28990 walks `gResFileList` from the newest file, then each type list and reference list,
and returns `LoadPreloadResource(ref, map)` for the first match, or NULL if there is none. **File B is searched
before file A** once it is open. No id is used in both files today, so the order changes nothing; a resource added to
file B would hide the one with the same type and id in file A, but only after file B is open.

`LoadPreloadResource` 0x28B36 does nothing if the reference already has a handle. Otherwise it re-opens the file if
it is closed, seeks to `dataOffset + RES_DATAOFS(ref)`, reads the length, allocates a handle of that size, reads the
data into it and marks the handle as a resource (`HSetRBit`). Then `resPurgeable` makes the handle purgeable
(`HPurge`), and `resLocked` moves it to the top of the heap and locks it (`MaybeMoveHHi`, `HLock`).

A purgeable handle can be emptied at any time by the Memory Manager when it needs room ([code_structure.md,
section 3.4](code_structure.md#34-the-heap)), and by `PurgeResources` 0x28CA2. The reference keeps the empty handle,
so `GetResource` returns it without reading anything; every caller therefore checks `*h` and calls `LoadResource`:

| Function | Address | File | Does |
|---|---|---|---|
| `GetResource(type, id)` | 0x28990 | resource.c | the handle, loaded if it never was; may be empty |
| `LoadResource(h)` | 0x28A0A | resource.c | reads a purged resource back into its handle (`ReallocHandle`), with the same purge and lock rules |
| `ReleaseResource(h)` | 0x28B06 | resource.c | disposes the handle and clears the reference, so the next `GetResource` reads it again |
| `PurgeResources()` | 0x28CA2 | resource.c | empties every loaded resource whose handle is purgeable and not locked |
| `FindResRefByHandle(h, &map)` | 0x28C2C | resource.c | the reference that owns a handle |
| `PreloadResource(type, id)` | 0x276E6 | strbtn.c | `GetResource`, and `LoadResource` if empty; used to read a picture and its text before the screen changes |
| `LoadResourceNoPurge(type, id)` | 0x27718 | strbtn.c | the same, then `HNoPurge`; the battle screens pin their sprites with it |
| `ReleaseResourceById(type, id)` | 0x2775C | strbtn.c | `HUnlock` and `HPurge`: lets the Memory Manager take it back |
| `GetCStr(id)` | 0x26F10 | strbtn.c | the `CStr` handle, loaded |
| `FormatIndString(buf, list, i)` | 0x26F46 | strbtn.c | string `i` of a `CSt#` list into `buf`; `""` and NULL when the list or the index does not exist |

The tables that are copied or read once (`City`, `Main`, `Data` 0 and 3, the setups not chosen) are released after
use when the heap is smaller than 512,000 bytes, and only made purgeable when it is larger (`gMemSizeClass` 0x3D796, set by
`InitMemoryManager` in memory.c), so a larger machine keeps them cached.

### 3.3 Reading sizes

The 4-byte length is allocated in full, but MWC's `read()` takes a 16-bit `int` count, so only the low word reaches
it, sign-extended. The same holds for the map in `OpenResFile`. A resource or map of 32,768 bytes or more is
therefore read wrongly (bug 2.2 in [original_game_bugs.md](../extracted/analysis/original_game_bugs.md)). The shipped
files never come close (largest 15,451 bytes). The `FIX_BUGS` build without the protection reads in 16 KB pieces
(`ReadResLong`, resource.c).

### 3.4 Disks and drives

`DetectDriveMode` (filesel.c, 0x265E0) sets `gDriveMode` 0x37816 at start-up: `HARD_DISK` (2) when the game was
started from drive C: or higher, `TWO_FLOPPIES` (1) when TOS reports two drives, otherwise `ONE_FLOPPY` (0).
`OpenResFileWithDiskPrompt(index)` then loops until the file exists:

| Mode | What it does |
|---|---|
| Hard disk | shows an alert that the file must be copied to the folder of PIRATES.PRG, and quits |
| Two floppies | switches to drive A: for file A and B: for file B; asks for the disk only if the file is still missing |
| One floppy | stays on drive A: and asks for "the Pirates! game disk A" or "... B" (`PromptInsertDisk`, `gDiskNames` 0x377F2) |

`RES_FILE_BOOT` (2) asks for "the disk that you booted from" and checks for file A; `QuitToDesktop` uses it so the
player ends with the boot disk in the drive.

On floppies, `PromptInsertDisk` first calls `CloseResFileHandles` 0x28580, which closes every open resource file and
sets its `fileRef` to −1. The maps stay in memory. The next load from a closed file calls `ReopenResFile` 0x28528,
which asks for that file's disk and opens it again. So a disk swap for a saved game or for the Hall of Fame never
leaves a stale handle behind. On a hard disk the files stay open. `EnsureResFileOpen` 0x28D2A, called by
`ReadHallOfFame` because `HALL_O_F.AME` lives on disk B, re-opens file B, or only asks for disk B if file B was never
opened (the Hall of Fame can be shown from the title menu).

Nearly every resource of file A that is used during play is preloaded and locked (section 2.2), which is presumably
why a one-drive player rarely has to put disk A back once the career has started.

---

## 4. The resource types

The type constants are in pirates.h:

| Type | Constant | Value | A / B | Section |
|---|---|---|---|---|
| `Anim` | `RT_ANIM` | 0x416E696D | 7 / 58 | 4.1 |
| `MSpr` | `RT_MSPR` | 0x4D537072 | 72 / 71 | 4.2 |
| `Font` | `RT_FONT` | 0x466F6E74 | 1 / 0 | 4.3 |
| `PalC` | `RT_PALC` | 0x50616C43 | 3 / 14 | 4.4 |
| `CStr` | `RT_CSTR` | 0x43537472 | 196 / 0 | 4.5 |
| `CSt#` | `RT_CSTL` | 0x43537423 | 56 / 0 | 4.6 |
| `City` | `RT_CITY` | 0x43697479 | 6 / 0 | 4.7 |
| `Char` | `RT_CHAR` | 0x43686172 | 22 / 0 | 4.8 |
| `Main` | `RT_MAIN` | 0x4D61696E | 6 / 0 | 4.9 |
| `Data` | `RT_DATA` | 0x44617461 | 4 / 1 | 4.10 |

### 4.1 `Anim`: scene pictures

An LZW-packed 144 × 112 background with up to 30 animation groups, each with a small script. The unpacked header
(46 bytes: `'CA'`, size, background offset, 16 palette words, group count, group offsets), the group headers, the
PackBits bitmaps and the script language are in [graphics.md, section 3](graphics.md#31-the-anim-resource).
`LoadAnimPicture` 0x23A26 (picture.c) unpacks a picture into the 32,000-byte sprite offscreen bitmap with
`LZW_Decompress` 0x303A0, decodes it into the 24,400-byte picture buffer, sets the palette and applies the `PalC`
of the same id. `DrawPicture` / `DrawPictureEx` 0x24034 frame it; 100 `ALLEY`, 101 `FORT` and 103 `DECK` are drawn as
two-panel pictures, and id 91 is picture 90 in colour variant 2. The ids are the `ANIM_...` constants of pirates.h;
the full list is in section 5.3.

### 4.2 `MSpr`: sprites

A 14-byte `BitMap` header (`rowBytes` at +4, signed hotspot at +6 and +8, width and height at +10 and +12), the
4-plane image in the ST's interleaved layout, then a 1-bit mask, one word per 16 pixels. No palette. Details in
[graphics.md, section 4](graphics.md#41-the-mspr-resource). `SpriteSetImage` 0x20258 (sprite.c) gets the resource
by id each time an engine changes a sprite frame, locks it and points the sprite into it. It does not reload a
purged handle, so every sprite must be in memory when it is used: the ships, arrows and fencers are preloaded and
locked, and the screens that use the purgeable ones (sea battle, land battle, sun sight, the voyage on the map) pin
them first with `LoadResourceNoPurge` and let them go with `ReleaseResourceById` afterwards. The treasure search
draws `PERSON` and `CHEST` itself and reloads them if needed. Inventory in section 5.4.

### 4.3 `Font`: the map tiles

One resource, `Font` 16 `mapfont` (`FONT_MAP_TILES`), 2,304 bytes: 72 tiles of 8 × 8 pixels, 32 bytes each (8 rows
of 4 bytes, one byte per bitplane). Tile n is drawn as character 0x50 + n by `DrawTileString`. `LoadMapData` 0x1F66E
(quiz.c) copies it once into `gMapTiles` 0x3A6A6, a 2,304-byte buffer, and releases the resource. The tile set is in
[graphics.md, section 5.1](graphics.md#51-the-72-tiles). (The 8-pixel text font is not a resource; it is in
PIRATES.DAT, see [graphics.md, section 2.6](graphics.md#26-the-8-pixel-font-and-drawtext).)

### 4.4 `PalC`: colour variations

Not a palette but two tables of alternative colours for a picture of the same id:

```
+0                    count A
+2                    count A x { colour index, variant 1, variant 2, variant 3, variant 4, variant 5 }   (6 words)
+2 + 12 x count A     count B
                      count B x { colour index, variant 1 ... variant 5 }
```

`LoadPalC(id, variantA, variantB)` 0x24206 (picture.c) applies variant A of the first table and variant B of the
second through `ApplyPalCVariant` 0x24298; 0 means a random variant 1–5, and the variants used are remembered so a
town's governor and daughter look the same on every visit. Size = 4 + 12 × (entries A + entries B); `spainard` (16
bytes) has one entry and an empty second table. How the variants are used is in
[graphics.md, section 1.3](graphics.md#13-palettes); every table is decoded in
[PalC_decoded.txt](../extracted/data/PalC_decoded.txt). Inventory in section 5.5.

### 4.5 `CStr`: messages

One NUL-terminated string. Most are shown by `ShowCStrWindow` / `ShowCStrMenu` (window.c) or their `...Formatted`
versions (strbtn.c), which copy the string, fill in the arguments and draw it in a framed, word-wrapped window
([graphics.md, section 7](graphics.md#71-text-windows)). The conventions:

- **Lines.** `\r` (0x0D) ends a line. A line that starts with a space is a menu choice: `ShowTextMenu` lets the player
  pick one and returns its number, counted from the first choice. CStr 144, for example, is
  `"Are you sure you want to %h?\r  Yes\r  No"`.
- **Arguments.** `ExpandFormatArgs` 0x271C0 replaces each conversion in place (with `Munger`), taking the arguments
  in order from the caller's stack:

  | Code | Argument | Note |
  |---|---|---|
  | `%s` | C string | NULL removes the `%s` |
  | `%d`, `%u` | int, unsigned | if the value is 0 and a literal `0` follows, the conversion is dropped: `%u0 gold pieces` (gold / 10, then a 0) shows 0, not 00 |
  | `%l` | long | not used by any text |
  | `%h` | handle to a C string, usually another `CStr` | an empty or NULL handle removes it |
  | `%n` | captain id | `FormatCaptainName`: rank and family name from the `CSt#` name lists |
  | `%c` | character | |
  | `%%` | a `%` | |

  The texts use `%s` 188 times, `%u` 35, `%h` 26, `%n` 17, `%d` 16, `%c` and `%%` once each. An unknown `%x`
  followed by any known conversion hangs the game (bug 2.8).
- **Colours.** `$` and a digit switch the pen colour (`DrawWrappedLines`, window.c): `$0` back to the text colour 9,
  `$3` to colour 0 (the light blue the game uses for Spain), any other digit to that colour index. Width measuring
  (`TextWidthNoCodes`) skips the codes. `$0`, `$1`, `$2`, `$3`, `$4` and `$5` occur.
- **Characters.** Mac Roman: besides ASCII the texts use 0x9C (ú), 0xA1 (°), 0xAA (™), 0xCA (non-breaking space),
  0xD1 (em dash), 0xD2 / 0xD3 (curly double quotes) and 0xD5 (curly apostrophe). The game font is indexed by the same
  codes.

The 196 texts are in [CStr.txt](../extracted/text/CStr.txt); section 5.6 lists them by id.

### 4.6 `CSt#`: string lists

A word with the number of strings, then that many NUL-terminated strings, with the same codes as `CStr`.
`FormatIndString(buf, listId, index)` 0x26F46 walks to the string and copies it; an index outside the list gives an
empty string. The ids are the `CSTL_...` constants in pirates.h. The 56 lists are in
[CSt_lists.txt](../extracted/text/CSt_lists.txt) and [CSt_lists.json](../extracted/text/CSt_lists.json); section 5.7
lists them.

### 4.7 `City`: the towns of an era

One resource per era: ids 0 and 2–6, the value of `gEra` (year = 1560 + 20 × era). There is no `City` 1 and no
`Main` 1: era 1 (1580) has no data, and `ChooseEraAndStart` skips it (menu choice n > 0 becomes era n + 1).
`LoadCities(era)` 0x1B19C (newgame.c) copies `sizeof(CityResource)` = 1,210 bytes into `gCityData` 0x39BB2 and sets
`gTownCount = cityCount − 2`.

```
+0    16  treasureFleetRoute[16]   town indices, the treasure fleet's stops
+16   16  silverTrainRoute[16]     town indices, the silver train's stops
+32    2  cityCount                records that follow: the towns, then two waypoints
+34   28 x cityCount               City records
```

| Id | Year | Era (CStr 131) | Records | Towns | Bytes |
|---|---|---|---|---|---|
| 0 | 1560 | The Silver Empire | 32 | 30 | 930 |
| 2 | 1600 | Merchants and Smugglers | 32 | 30 | 930 |
| 3 | 1620 | The New Colonists | 38 | 36 | 1,098 |
| 4 | 1640 | War for Profit | 41 | 39 | 1,182 |
| 5 | 1660 | The Buccaneer Heroes | 41 | 39 | 1,182 |
| 6 | 1680 | Pirates' Sunset | 41 | 39 | 1,182 |

The last two records of every era are the "Florida Channel" waypoints at map points (67, 51) and (71, 33), where the
fleet leaves the Caribbean. The copy always moves 1,210 bytes (room for 42 records, `MAX_CITIES`), so for a shorter
resource it also copies whatever lies behind it in the heap; the records beyond `cityCount` are never used.

The town record (`City`, 28 bytes):

| Offset | Size | Field | Meaning |
|---|---|---|---|
| +0 | 1 | `flags` | `CITY_CARGO2_CHEAP` 0x01, `CITY_GOODS_CHEAP` 0x02, `CITY_FOOD_CHEAP` 0x04, `CITY_CARGO2_DEAR` 0x08, `CITY_GOODS_DEAR` 0x10, `CITY_FOOD_DEAR` 0x20 (no effect: the price loop skips food), `CITY_OVERLAND` 0x40, `CITY_KNOWN` 0x80 |
| +1, +2 | 2 | `x`, `y` | map point (0–159, 0–199) |
| +3 | 1 | `nation` | 0 Spain, 1 England, 2 France, 3 Holland |
| +4 | 1 | `forts` | 0 none, n forts |
| +5 | 1 | `soldiers10` | soldiers / 10 |
| +6 | 1 | `citizens100` | citizens / 100 |
| +7 | 1 | `gold1000` | treasury / 1,000 |
| +8 | 1 | `prosperity` | 0–255; `>> 6` is the CSt# 14 word (struggling … wealthy) |
| +9 | 1 | `attitude` | run time: the town's attitude to the player (signed) |
| +10 | 1 | `villainPresent` | run time: 1 while an evil Spaniard is in town |
| +11 | 1 | `daughter` | run time: bits 2–3 her picture (`ANIM_DAUGHT1` + class), 0x40 married, 0x80 informant |
| +12 | 16 | `name` | NUL-terminated |

The run-time bytes are 0 in the files; `InitNewCareerRandomState` (quiz.c) sets +9 and +10 to 0 and +11 to a random
0–15, and marks towns known at random by difficulty. No town has `CITY_KNOWN` in the files; 3–4 per era have
`CITY_OVERLAND`. `LoadMapData` writes terrain 0 (town) into the map at each town's point, because the map data has
no towns. The meaning of the flags is in [open_data.md, section 4](../extracted/analysis/open_data.md).

The routes: stops 0–14 (`ROUTE_STOPS` = 15) are town indices; a position of 15 or more means the fleet or train is
away (`ROUTE_AWAY`, shown as Spain or Peru, CSt# 135). `InitSchedules` places both by the date, and
`AdvanceTreasureRoute` 0x12574 (monthly.c) moves each one or two stops a month and skips stops whose town is no longer
Spanish. The intro quiz (`InitNewCareerRandomState`, `CheckQuizAnswer` 0x1F894) reads the 32 bytes as one table:
`slot` 0–13 or 16–30 (bytes 14, 15 and 31 are never asked about), the answer is derived from the slot and the era.
The rules are in [game.md, sections 1.5 and 4.5](game.md#45-the-treasure-fleet-and-the-silver-train); all routes
are listed by name in [routes.json](../extracted/data/routes.json), all towns in
[cities.csv](../extracted/data/cities.csv).

### 4.8 `Char`: starting setups

22 resources of 82 bytes: ids 1–16 are the ordinary starts, 17–22 the famous expeditions. The struct is `CharSetup`
in [newgame.c](../source/dat/src/newgame.c):

| Offset | Size | Field | Copied to |
|---|---|---|---|
| +0 | 20 | `name` | the nationality menu (`ChooseStartingSetup` 0x1B48E appends the names to CStr 254) |
| +20 | 2 | `crew` | `gParty.crew`; +20 to +32 are copied as one 13-byte block |
| +22 | 1 | `cannon` | `gParty.cannon` |
| +23 | 1 | `nation` | `gParty.nation` |
| +24 | 2 | `gold10` | `gParty.gold10` (gold / 10) |
| +26 | 1 | `foodTons` | food = foodTons × 256 + foodFrac |
| +27 | 1 | `goodsTons` | |
| +28 | 1 | `cargo2Tons` | hides, tobacco or sugar |
| +29 | 1 | `unused1D` | 0, never read |
| +30 | 1 | `foodFrac` | |
| +31 | 1 | `fleetPoints` | Σ (type & 7) × 2 + 2, the hold |
| +32 | 1 | `shipCount` | |
| +33 | 8 | `ships` | `gParty.ships`: type in bits 0–3, damage in bits 4–7 |
| +41 | 1 | `pad29` | 0, never read |
| +42 | 5 | `reputation` | `gReputation` (Spain, England, France, Holland, pirates; the pirate value is then set to −1) |
| +47 | 5 | `rank` | `gRank`, CSt# 4 index |
| +52 | 16 | `nationMatrix[4][4]` | `gNationMatrix`: −1 war, 0 peace, +1 alliance |
| +68 | 8 | `startPos[4]` | four (x, y) map points; one is picked at random, the career starts at its nearest town |
| +76 | 2 | `era` | expeditions only |
| +78 | 2 | `day` | expeditions only: `gDay`, days into the era (360-day years) |
| +80 | 2 | `discontent` | expeditions only: `gDiscontent` |

`ApplyStartingSetup` 0x1BBDE copies the setup; `ChooseFamousExpedition` 0x1B3A2 also takes era, day and
discontent. Which setups an era offers is not in the resources but in `gSetupChoices` 0x375A6 (newgame.c), one row
of four per era:

| Era | Setups offered |
|---|---|
| 1560 | 1 English Seahawk, 2 French Corsair, 7 Spanish Renegade |
| 1580 | none |
| 1600 | 4 English Explorer, 5 French Adventurer, 6 Dutch Trader, 7 Spanish Renegade |
| 1620 | 8 English Adventurer, 9 French Huguenot, 3 Dutch Privateer, 7 Spanish Renegade |
| 1640 | 8 English Adventurer, 10 French Privateer, 6 Dutch Trader, 7 Spanish Renegade |
| 1660 | 12 English Buccaneer, 13 French Buccaneer, 14 Dutch Adventurer, 7 Spanish Renegade |
| 1680 | 15 English Pirate, 13 French Buccaneer, 11 Dutch Adventurer, 16 Spanish Costa Garda |

The expeditions (`CHAR_JOHN_HAWKINS` = 17 is the first; the menu is CStr 129):

| Id | Name | Era | Day | Year | Discontent |
|---|---|---|---|---|---|
| 17 | John Hawkins | 0 | 3,241 | 1569 | 3 |
| 18 | Francis Drake | 0 | 4,500 | 1572 | 0 |
| 19 | Piet Heyn | 3 | 2,906 | 1628 | 1 |
| 20 | L'Ollonais | 5 | 2,251 | 1666 | 3 |
| 21 | Henry Morgan | 5 | 3,834 | 1670 | 0 |
| 22 | De Pointis | 6 | 6,223 | 1697 | 3 |

The values of every setup are in [game.md, section 1.3](game.md#13-starting-setups) and
[starting_setups.csv](../extracted/data/starting_setups.csv).

### 4.9 `Main`: the per-era tables

Six resources of 512 bytes, ids 0 and 2–6 like `City`. `LoadMainTables(era)` 0x1B224 (newgame.c) copies the era's
table into `gMainTables` 0x3A4A4 (struct `MainTables` in pirates.h) and releases or purges the other five.

| Offset | Size | Field | Content | Read by |
|---|---|---|---|---|
| 0x000 | 128 | `speed[8][16]` | sailing speed by ship type (CSt# 11 order) and point of sail, `((heading + 8 − wind) >> 4) & 15`; signed, −1 = cannot sail | `MapVoyageEngine` (mapeng.s), `SeaBattleStep` (seaeng.s), through the engine block's offset to the table |
| 0x080 | 108 | `aiManoeuvre[4][3][3][3]` | the enemy's stance in a sea battle (0 close in, 1 broadside, 2 run), index 27·range + 9·a + 3·b + c. Range row 3 (0x0D1–0x0EB) is reached only by an unsigned overflow and holds leftover bytes | `SeaBattleStep` |
| 0x0EC | 12 | `unusedEC` | never read | – |
| 0x0F8 | 1 | `diplomacyVolatility` | `rand() % this < 28` moves a relation between two nations | `DiplomacyEvent` (monthly.c) |
| 0x0F9 | 1 | `spanishEmbargo` | a Spanish merchant refuses to trade when `25 × gRank[Spain] + this < prosperity` | `VisitMerchant` (town.c) |
| 0x0FA | 6 | `unusedFA` | zero | – |
| 0x100 | 140 | `nationShips[4][5][7]` | the five ship records each nation sails (Spain, England, France, Holland) | `SeaEncounter` (seabtl.c) |
| 0x18C | 7 | `treasureGalleon` | the treasure fleet's galleon; its gold byte also sets the extra loot when a town that holds the fleet or the train is sacked | `SeaEncounter`, `SackTown` (landbtl.c) |
| 0x193 | 7 | `fortShip` | scratch record for a town's fort, filled at run time; the file bytes are garbage | `AttackTown` (town.c) |
| 0x19A | 16 | `tileEffect[16]` | land battle terrain effect by tile & 15 | `LandBattleStep`, `UpdateLandBattlePanel` (landbtl.c), `GetUnitTileEffect` (voyage.c) |
| 0x1AA | 32 | `coastStartPos[16]` | 16 (x, y) start positions for coastal battles | `SetupCoastalBattle` (voyage.c) |
| 0x1CA | 54 | `unused1CA` | never read (little-endian words, presumably from another version) | – |

A ship record is 7 bytes, read with the `SR_...` offsets of pirates.h:

| Byte | Constant | Meaning |
|---|---|---|
| 0 | `SR_TYPE` | ship type 0–7 (CSt# 11), 8 = fort; also the row of the speed table |
| 1 | `SR_NATION` | 0–3, 4 = pirate |
| 2 | `SR_CREW` | crew / 4 |
| 3 | `SR_GUNS` | cannon |
| 4 | `SR_QUALITY` | 3–9; above 5 a hunter or warship |
| 5 | `SR_GOLD` | gold factor of the loot |
| 6 | `SR_CARGO` | cargo factor of the loot |

Only these fields differ between the eras (besides the ship lists, row 5 of the speed table from 1640 on, and the
1680 leftover bytes):

| Era | `diplomacyVolatility` | `spanishEmbargo` | `treasureGalleon` (type, nation, crew/4, guns, quality, gold, cargo) |
|---|---|---|---|
| 1560 | 150 | 105 | 7, 0, 72, 26, 5, 255, 90 |
| 1600 | 175 | 150 | 7, 0, 68, 24, 5, 240, 75 |
| 1620 | 140 | 135 | 7, 0, 64, 28, 5, 230, 80 |
| 1640 | 120 | 110 | 7, 0, 59, 26, 5, 220, 50 |
| 1660 | 105 | 115 | 7, 0, 54, 24, 5, 160, 60 |
| 1680 | 145 | 145 | 7, 0, 50, 24, 4, 100, 80 |

`tileEffect` is 1, 1, 1, 0, 0, 2, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3 in every era. The formulas behind each field are in
[open_data.md, section 3](../extracted/analysis/open_data.md), [game.md, sections 6.2 and 9.3](game.md#93-ships-per-nation-and-era)
and [sea_battle.md](../extracted/analysis/sea_battle.md); the hex dump is
[Main_APIRATES_hexdump.txt](../extracted/data/Main_APIRATES_hexdump.txt).

### 4.10 `Data`: scripts, fencing, map, hidden sites

| File | Id | Constant | Bytes | Attr | Content | Loaded by |
|---|---|---|---|---|---|---|
| A | 0 | `DATA_INTRO_SCRIPTS` | 268 | 0x24 | 17 intro scripts | `RunIntroScript` 0x1BD10 (newgame.c) |
| A | 1 | `DATA_FENCING_MOVES` | 1,024 | 0x24 | the fencing move table | `LoadMapData`, into `gFencingMoves` 0x3A078 (1,024 bytes) |
| B | 2 | `DATA_HIDDEN_SITE_POINTS` | 224 | 0x20 | 112 (x, y) map points | `AddTreasureMapPiece` 0x192B8 (career.c) |
| A | 3 | `DATA_MAP_BLOCKS` | 2,048 | 0x24 | 256 terrain blocks of 8 rows | `LoadMapData`, into `gMapBlocks` 0x3D7AE (2,048 bytes) |
| A | 4 | `DATA_MAP_BLOCK_GRID` | 1,024 | 0x24 | 40 × 25 block numbers (1,000 used, 24 zero) | `LoadMapData`, into `gMapBlockGrid` 0x3EBC8 (1,000 bytes + 24 pad) |

**Data 0, the intro scripts.** 17 scripts, each ended by 0xFF. `RunIntroScript` skips `gSetupId` scripts for the
setups 1–16 and uses script 0 for the expeditions. Each byte is a signed opcode; `c` is its absolute value:

| Byte | Meaning |
|---|---|
| 0x00 | end; the career starts |
| 0x06 | CStr 6, the "start over?" menu; ends the script |
| 0x29 `)` | the month menu (`AskMonth`, CSt# 31 under CStr 41) |
| 0x2A `*` | the "early / late" menu (CStr 42), then `LoadMapData` and `CheckQuizAnswer`; a wrong answer skips to the byte after the next 0x00 |
| 0x32–0x37 (`2`–`7`) | picture `c` at (80, 72); `4` (52) means picture 22 `MERCHMAN`, in the player's flag colour. Negative clears the screen first (for a text the sign is ignored). The next byte is preloaded as a CStr but read as the next opcode |
| 0x61 `a` | the sword fight on deck, `Melee(ANIM_DECK, ...)` |
| anything else | CStr `c` in a window, with the arguments fleet word (`%h`, CStr 64 or 65), town, year and player name; waits for a click |

So every script reads *story, quiz, right branch, 0x00, wrong branch*. The scripts (pictures in capitals, texts by
CStr id):

| Script | Setup | Story | Right answer | Wrong answer |
|---|---|---|---|---|
| 0 | expeditions | 40 | MERCHMAN, 3 | 4, fight, 5, menu |
| 1 | English Seahawk | 1, GOVERNOR, 2 | MERCHMAN, 43, fight, QUESTION, 10 | 4, fight, 5, menu |
| 2 | French Corsair | 7, TAV, 8 | 3, MERCHMAN, 44, fight, QUESTION, 23 | 11, 12, fight, 5, menu |
| 3 | Dutch Privateer | 36, HEAD, 37 | 3, MERCHMAN, 26, fight, GOVERNOR, 17 | 28, fight, 29, menu |
| 4 | English Explorer | 7, TAV, 8 | 9, fight, BODY, 10 | 11, 12, fight, 5, menu |
| 5 | French Adventurer | 21, GOVERNOR, 22, 14 | 20, fight, BODY, 23 | 16, 12, fight, 5, menu |
| 6 | Dutch Trader | 34, GOVERNOR, 2 | MERCHMAN, 35, fight, QUESTION, 27 | 4, fight, 5, menu |
| 7 | Spanish Renegade | 32, QUESTION, 33 | 15, fight, BODY, 23 | 20, fight, 29, menu |
| 8 | English Adventurer | 13, QUESTION, 14 | 15, fight, GOVERNOR, 17 | 16, 12, fight, 5, menu |
| 9 | French Huguenot | 31, GOVERNOR, 2 | 9, fight, BODY, 10 | 4, fight, 5, menu |
| 10 | French Privateer | 36, HEAD, 37 | MERCHMAN, 3, 26, fight, GOVERNOR, 17 | 28, fight, 29, menu |
| 11 | Dutch Adventurer | 39, GOVERNOR, 8 | 35, fight, QUESTION, 23 | 4, fight, 5, menu |
| 12 | English Buccaneer | 18, HEAD, 19 | 20, fight, BODY, 10 | 16, 20, fight, 5, menu |
| 13 | French Buccaneer | 38, HEAD, 37 | 26, fight, GOVERNOR, 17 | 12, fight, 29, menu |
| 14 | Dutch Adventurer | 7, TAV, 37 | 26, fight, MERCHMAN, 27 | 28, fight, 29, menu |
| 15 | English Pirate | 21, GOVERNOR, 22, 14 | 15, fight, BODY, 23 | 20, fight, 5, menu |
| 16 | Spanish Costa Garda | 24, GOVERNOR, 25 | 26, fight, QUESTION, 27 | 28, fight, 29, menu |

The month and early/late menus sit between story and right answer in every script. Without `COPY_PROTECTION`
`CheckQuizAnswer` counts every answer as right. More in [open_data.md, section 1](../extracted/analysis/open_data.md)
and [game.md, section 1.5](game.md#15-the-intro-story-and-the-quiz).

**Data 1, the fencing table.** 16 bytes that map the joystick bits to a keypad-style command (1–9, 5 = none), 39
fencer states of 24 bytes (sprite parts, offsets, next state per command, step, attack and guard bits, move code)
from 0x010, and 72 unused bytes from 0x3B8. `MeleeStep` (meleeeng.s) reads it through the engine base. Layout in
[open_data.md, section 2](../extracted/analysis/open_data.md), the fight in
[land_and_melee.md](../extracted/analysis/land_and_melee.md).

**Data 2, the hidden-site points** (file B). 112 pairs of bytes (x, y), all on land (`NUM_SITE_POINTS` in career.c).
When a site gets its first map piece, `AddTreasureMapPiece` draws points at random until the nearest town is neither
the current town nor another site's town. List: [hidden_sites.csv](../extracted/data/hidden_sites.csv); rules:
[game.md, section 4.6](game.md#46-hidden-sites).

**Data 3 and 4, the world map.** 160 × 200 map points of 2 bits (0 town, 1 shoals, 2 land, 3 sea):
`terrain(x, y) = (Data3[Data4[(y >> 3) × 40 + (x >> 2)] × 8 + (y & 7)] >> (6 − 2 × (x & 3))) & 3`
(`GetTerrain` 0x19FE8). The block numbers in Data 4 run up to 254. See [graphics.md, section 5.2](graphics.md#52-the-world-data).
`LoadMapData` copies Data 1 and 4 once and Data 3 on every call (it stamps the towns of the era into it).

---

## 5. Inventory

### 5.1 APIRATES.REZ

In the order of the type list:

| Type | Count | Ids | Bytes | Attributes |
|---|---|---|---|---|
| `CStr` | 196 | 1–29, 31–44, 64–67, 71, 72, 75–80, 85–90, 94–96, 104, 128–131, 133–167, 192–201, 254–295, 298–337 | 23,007 | 0x14; 0x20 for 46 |
| `CSt#` | 56 | 0–33, 128–142, 256–262 | 6,372 | 0x14 |
| `Char` | 22 | 1–22 | 1,804 | 0x20 |
| `City` | 6 | 0, 2–6 | 6,504 | 0x20 |
| `Data` | 4 | 0, 1, 3, 4 | 4,364 | 0x24 |
| `Main` | 6 | 0, 2–6 | 3,072 | 0x24 |
| `Font` | 1 | 16 | 2,304 | 0x24 |
| `MSpr` | 72 | 128–191, 513, 514, 516–518, 520–522 | 19,728 | 0x14 |
| `PalC` | 3 | 50, 51, 53 | 132 | 0x14, 0x14, 0x20 |
| `Anim` | 7 | 22, 50, 51, 53, 54, 55, 103 | 43,531 | 0x14; 0x20 for 53–55 |

### 5.2 BPIRATES.REZ

| Type | Count | Ids | Bytes | Attributes |
|---|---|---|---|---|
| `Data` | 1 | 2 | 224 | 0x20 |
| `MSpr` | 71 | 0–34, 36–40, 43–63, 256–258, 260–262, 264–266, 1100 | 14,704 | 0x14 for 0–15, 48–63, 256–266, 1100; 0x20 for the rest |
| `PalC` | 14 | 0, 2–5, 7, 10, 12, 13, 16, 17, 28, 32, 90 | 632 | 0x20 |
| `Anim` | 58 | 0–5, 7, 10, 12–21, 23–28, 30, 32, 33, 36, 38, 56–79, 90, 92, 93, 100, 101 | 325,510 | 0x20 |

### 5.3 `Anim`

Packed sizes in bytes. The constants are in pirates.h unless a file is named.

| Id | Name | File | Bytes | Constant | Shown by |
|---|---|---|---|---|---|
| 0 | AWARD | B | 7,729 | `ANIM_AWARD` | `Promote` (governor.c): a title from the governor |
| 1 | BOARDING | B | 6,202 | `ANIM_BOARDING` | `Boarding` (seabtl.c) |
| 2–5 | DAUGHT1–DAUGHT4 | B | 5,168, 7,835, 7,962, 6,457 | `ANIM_DAUGHT1` + class | governor.c: the governor's daughter, by `City.daughter` bits 2–3 |
| 7 | CREW | B | 10,242 | `ANIM_CREW` | tavern.c: recruiting |
| 10 | HAPPY | B | 7,364 | `ANIM_HAPPY` | `SackTown` (landbtl.c) |
| 12 | MAP | B | 9,693 | `ANIM_MAP` | tavern.c: the pirate who sells a map piece |
| 13 | MERCH | B | 11,475 | `ANIM_MERCH` | town.c: the merchant |
| 14 | PLUNDER | B | 6,971 | `ANIM_PLUNDER` | `CaptureShip` (seabtl.c) |
| 15 | PRISON | B | 5,687 | `ANIM_PRISON` | `RemoveShip` (career.c), `CapturedByEnemy` (melee.c) |
| 16, 17 | REUNIONF, REUNIONM | B | 4,041, 4,949 | `ANIM_REUNIONF` + (relative & 1) | travel.c: a relative found |
| 18–21, 23–26 | PINNACE2, SLOOP, BARQUE, FLUYT, FRIGATE, WAR, GALLEON, FAST | B | 4,187, 4,750, 7,610, 6,817, 5,465, 5,195, 6,787, 6,091 | `ANIM_PINNACE2` + ship type | seabtl.c: the ship you meet, by CSt# 11 index |
| 22 | MERCHMAN | **A** | 5,606 | `ANIM_MERCHMAN` (newgame.c) | the merchantman (ship type 4) at sea, and intro opcode `4` |
| 27 | SINKING | B | 15,451 | `ANIM_SINKING` | `SeaBattle` (seabtl.c) |
| 28 | SPANIARD | B | 7,814 | `ANIM_SPANIARD` | `LostRelativeNews` (governor.c), town.c: the evil Spaniard |
| 30 | SUNSIGHT | B | 1,063 | `ANIM_SUNSIGHT` | sunsight.c |
| 32 | INFORMAN | B | 4,925 | `ANIM_INFORMAN` | `TavernInfoSeller` (tavern.c) |
| 33 | CHEST | B | 8,764 | `ANIM_CHEST` | `SearchForTreasure` (travel.c) |
| 36 | WEDDING | B | 8,511 | `ANIM_WEDDING` | governor.c |
| 38 | CAST | B | 10,430 | `ANIM_CAST` | `RemoveShip` (career.c): marooned after the last ship |
| 50 | TAV | **A** | 12,112 | `ANIM_TAV` | tavern.c, intro opcode `2` |
| 51 | GOVERNOR | **A** | 7,143 | `ANIM_GOVERNOR` | governor.c, intro opcode `3` |
| 53 | QUESTION | **A** | 6,827 | – | intro opcode `5` |
| 54 | BODY | **A** | 4,225 | – | intro opcode `6` |
| 55 | HEAD | **A** | 4,500 | – | intro opcode `7` |
| 56–79 | ADVISOR, GOV, LTGOV, ADMIRAL, BANKER, PLANTN, WMERCH, GENERAL, SUGER, CAPTAIN, COUNCIL, COLONEL, SHOP, MAJOR, TAVKEEP, SAILING, SERGEANT, BARTEND, SEAMAN, FARMHAND, ROGUE, SCOUNDRL, PAUPER, BEGGER | B | 2,845–6,018 | `ANIM_ADVISOR` + job | retire.c: the retirement job, CSt# 262 index = id − 56 |
| 90 | TOWN2 | B | 4,381 | `ANIM_TOWN2`; 91 `ANIM_TOWN2_B` | `ArriveAtTown` (town.c); 91 = the same picture in variant 2, when arriving overland |
| 92 | TOWN1 | B | 5,240 | `ANIM_TOWN1` | `ShowTownArrival` (town.c), by sea |
| 93 | TOWN3 | B | 5,148 | `ANIM_TOWN3` | `ShowTownArrival`, overland |
| 100 | ALLEY | B | 4,375 | `ANIM_ALLEY` | duels in town (town.c, governor.c); two panels |
| 101 | FORT | B | 2,001 | `ANIM_FORT` | `AttackTown` (town.c): the fight on the fort; two panels |
| 103 | DECK | **A** | 3,118 | `ANIM_DECK` | the intro fight, boarding (`Boarding`), the mutiny duel (`AdvanceDays`, career.c); two panels |

### 5.4 `MSpr`

| Ids | Names | File | Attr | Used for |
|---|---|---|---|---|
| 0–15 | `BARQ00`–`BARQ0F` | B | 0x14 | the small ship, 16 headings (map, sea battle) |
| 16 | `BOAT` | B | 0x20 | land battle |
| 17 | `CANNON` | B | 0x20 | cannon ball (`MSPR_CANNON`, seabtl.c) |
| 18, 19 | `GAUGE`, `POLE` | B | 0x20 | sun sight (sunsight.c) |
| 20, 21 | `PERSON`, `CHEST` | B | 0x20 | treasure search (travel.c) |
| 22 | `CANNON_SHADOW` | B | 0x20 | the ball's shadow (`MSPR_CANNON_SHADOW`) |
| 23–25 | `SPLASH0`–`SPLASH2` | B | 0x20 | splashes |
| 26, 27 | `MEN26`, `MEN27` | B | 0x20 | land battle units (`MSPR_MEN26`, landbtl.c) |
| 28 | `SUN` | B | 0x20 | sun sight |
| 29–32 | `EXPLODE0`–`EXPLODE3` | B | 0x20 | `MSPR_EXPLODE0` …: sea and land battles |
| 33, 34 | `CAVALRY0`, `CAVALRY1` | B | 0x20 | land battle |
| 36 | `FORT` | B | 0x20 | `MSPR_FORT`: the fort in a sea battle and a land battle |
| 37–40 | `cld1`, `cld2`, `cld3`, `stormcld` | B | 0x20 | clouds and storm on the map (`MSPR_CLD1`, voyage.c) |
| 43 | `PTYBOAT` | B | 0x20 | other parties on the map |
| 44, 45 | `CLOUD0`, `CLOUD1` | B | 0x20 | sun sight |
| 46, 47 | `MEN46`, `MEN47` | B | 0x20 | land battle; the party walking on the map |
| 48–63 | `GALL00`–`GALL0F` | B | 0x14 | the large ship, 16 headings |
| 128–159 | `YOU00`–`YOU1F` | A | 0x14 | the player's fencer, three parts per pose (meleeeng.s) |
| 160–191 | `HIM00`–`HIM1F` | A | 0x14 | the opponent's fencer |
| 256 | `compass` | B | 0x14 | heading marker (`MSPR_COMPASS`, sprite.c) |
| 257, 258, 260, 261, 262, 264, 265, 266 | `sm_w`, `sm_e`, `sm_n`, `sm_nw`, `sm_ne`, `sm_s`, `sm_sw`, `sm_se` | B | 0x14 | small steering arrow: 256 + steering bits (1 left, 2 right, 4 up, 8 down) |
| 513, 514, 516, 517, 518, 520, 521, 522 | `big_w`, `big_e`, `big_n`, `big_nw`, `big_ne`, `big_s`, `big_sw`, `big_se` | A | 0x14 | large steering arrow in the sword fight: 512 + steering bits |
| 1100 | `wind` | B | 0x14 | wind indicator (`MSPR_WIND`) |

Ids 35, 41 and 42 do not exist. Which engine slot shows which sprite is in [graphics.md, section 4.3](graphics.md#43-the-sprite-library).

### 5.5 `PalC`

| Id | Name | File | Bytes | For picture |
|---|---|---|---|---|
| 0 | `award` | B | 64 | AWARD |
| 2–5 | `daught1`–`daught4` | B | 64, 88, 76, 52 | DAUGHT1–4 |
| 7 | `crew` | B | 40 | CREW |
| 10 | `happy` | B | 40 | HAPPY |
| 12 | `map` | B | 40 | MAP |
| 13 | `merchant` | B | 28 | MERCH |
| 16, 17 | `reunionF`, `reunionM` | B | 28, 28 | REUNIONF, REUNIONM |
| 28 | `spainard` | B | 16 | SPANIARD |
| 32 | `informant` | B | 40 | INFORMAN |
| 50 | `tavern` | A | 40 | TAV |
| 51 | `governor` | A | 64 | GOVERNOR |
| 53 | `question` | A | 28 | QUESTION |
| 90 | `town2` | B | 28 | TOWN2 (variant 1 by sea, 2 overland) |

### 5.6 `CStr`

Ids 1–44 are the intro story (section 4.10) and have no constants: 1–5 the merchant captain and his patron (2 is
also the question of two other scripts, 3–5 shared endings), 6 the start-over menu, 7–12 the tavern tale, the
colony and the junior officer, 13–17 the shipwreck, the plantation and the smugglers, 18–20 the indentured man and
the buccaneers, 21–23 the transported thief, 24–29 the Costa Garda ensign, the convoy fight and its endings, 31 the
Huguenot, 32–33 the renegade, 34–35 the trader, 36–37 the sailor's son and the famous captain, 38 the runaway, 39
the merchant heir, 40 the expedition, 41 and 42 the quiz menus, 43 and 44 two right-answer texts. There
is no CStr 30. The other constants are defined in the C file named (pirates.h for the shared ones):

| Id | Constant (file) | What |
|---|---|---|
| 64, 65 | `CSTR_SILVER_TRAIN`, `CSTR_TREASURE_FLEET` (pirates.h) | the `%h` words of the quiz |
| 66 | `CSTR_INCOGNITO` (newgame.c) | default family name in the name field |
| 67 | `CSTR_CONTINUE` (pirates.h) | button title |
| 71, 72 | `CSTR_A_FEW`, `CSTR_MANY` (newgame.c) | distance words of the sailing master's advice |
| 75–77 | `CSTR_HIDES`, `CSTR_TOBACCO`, `CSTR_SUGAR` (career.c) | the second cargo by era |
| 78 | `CSTR_FMT_INDENT_NAME_PAIR` (travel.c) | `"%s %s"` |
| 79 | `CSTR_MARRIED` (travel.c) | status tag |
| 80 | `CSTR_SHIPS` (travel.c) | label |
| 85 | `CSTR_FMT_INDENT_NAME_NUMBER` (monthly.c) | month and year box |
| 86 | `CSTR_NOT_ENOUGH_GOLD` (town.c) | |
| 87–89 | `CSTR_DIVIDE_PLUNDER`, `CSTR_END_GAME`, `CSTR_ADVANCE_LEVEL` (town.c) | phrases for the confirm box 144 |
| 90 | `CSTR_SAVE_DESCRIPTION` (savegame.c) | saved-game description line |
| 94 | `CSTR_FMT_NAME_AND` (seabtl.c) | `"%n and"` |
| 95, 96 | `CSTR_LATITUDE_N`, `CSTR_DEAD_RECKONING_LONGITUDE_W` (sunsight.c) | sun sight readings |
| 104 | `CSTR_HUNTER` (seabtl.c) | name suffix |
| 128 | `CSTR_WELCOME_PIRATES_RETURN_US` (newgame.c) | the title menu |
| 129 | `CSTR_SELECT_EXPEDITION` | the six expeditions |
| 130, 131 | `CSTR_DO_WISH_SELECT_SPECIAL`, `CSTR_SELECT_TIME_PERIOD` | era choice |
| 133–135 | `CSTR_WHAT_FAMILY_NAME`, `CSTR_MR_WHICH_DIFFICULTY_LEVEL`, `CSTR_WHICH_SPECIAL_ABILITY_DO` | name, difficulty, skill |
| 136, 137 | `CSTR_SAILING_MASTER_TAKES_ASIDE`, `CSTR_CLOSEST_CITY_WHICH_LIES` | the sailing master's advice |
| 138–140 | `CSTR_FMT_DATE`, `CSTR_PARTY_OF`, `CSTR_PERSONAL_STATUS` (travel.c) | travel menu, party and personal status |
| 141 | `CSTR_BUSTLING_ACTIVITY_WHAT_WILL` (town.c) | the town menu |
| 142, 143 | `CSTR_LEFT_FOR_MONTHS_AGO`, `CSTR_NOW_IN` (career.c) | a villain's whereabouts |
| 144 | `CSTR_SURE_WANT` (strbtn.c) | yes / no confirmation |
| 145, 146 | `CSTR_ROLL_CALL_REVEALS_CREW`, `CSTR_JUMPS_OVERBOARD_ESCAPES` (town.c) | desertion, an escaping prisoner |
| 147 | `CSTR_WE_DO_NOT_TRADE` (town.c) | the Spanish embargo |
| 148, 149 | `CSTR_CREW_TOO_SMALL_MAN`, `CSTR_MORE_CARGO_THAN_WILL` (career.c) | abandon a ship, throw cargo overboard |
| 150–153 | `CSTR_ARRIVED_LOVELY`, `CSTR_WHAT_WILL_DO`, `CSTR_APPROACH_TOWN_FORT_OPENS`, `CSTR_ONE_SHIPS_SUNK` (town.c) | arriving at a town |
| 154–159 | `CSTR_SAIL_HO_LOOKOUT_REPORTS` … `CSTR_WE_MEN_CANNON_READY` (seabtl.c) | sighting, identifying and engaging a ship |
| 160 | `CSTR_WHICH_WEAPON_WILL_USE` (melee.c) | weapon menu |
| 161 | `CSTR_CAPTAIN_WE_ONLY_DAYS` (voyage.c) | food warning |
| 162 | `CSTR_TAVERNKEEPER_LISTENS_INTEREST_DESCRIBE` (tavern.c) | telling of your exploits |
| 163 | `CSTR_HES_OVERTAKING_US_CAPTAIN` (seabtl.c) | forced battle |
| 164 | `CSTR_DO_NOT_ENOUGH_CREWMEN` (career.c) | last ship abandoned |
| 165, 166 | `CSTR_SELECT_SHIPS_WANT_LEAVE`, `CSTR_WE_DONT_ENOUGH_ROOM` (travel.c) | dividing the party |
| 167 | `CSTR_DO_NOT_ENOUGH_LIEUTENANTS` (pirates.h) | too many ships |
| 192–201 | `CSTR_LURE_SEA_STRONG_MAY` … `CSTR_THANK_GOODBYE` (retire.c) | retirement: continue?, Hall of Fame?, the report lines, points, play again, goodbye |
| 254 | `CSTR_WHICH_NATIONALITY_WILL_CHOOSE` (newgame.c) | the nationality menu |
| 255 | `CSTR_CLICK_CONTINUE` (window.c) | |
| 256, 257 | `CSTR_SPOT_EVIL_SPANIARD_SNEAKING`, `CSTR_SKILLED_ABLE_SWORDSMAN_I` (town.c) | the evil Spaniard |
| 258–263 | `CSTR_SO_BROUGHT_ME_DESPICABLE` … `CSTR_HE_WAS_LAST_SEEN` (governor.c) | pirate delivered, promotion, land grant, ransom, news of a relative |
| 264, 265 | `CSTR_LIEUTENANT_CONFRONTS_QUARTERDECK_CAPTAIN`, `CSTR_SAILING_MASTER_WARNS_MEN` (career.c) | mutiny |
| 266–271 | `CSTR_GOVERNOR_INTRODUCES_HIS_YOUNG` … `CSTR_GOVERNORS_DAUGHTER_OVERWHELMED_CHARM` (governor.c) | the daughter: introduction, her answers (267 + affection / 2, so 268 has no constant), the rival duel, the wedding, the informant |
| 272–274 | `CSTR_OVER_DELICIOUS_DINNER_GOVERNOR`, `CSTR_THOUGH_OFFENDED_CROWN_WE`, `CSTR_CONVERSE_GOVERNOR_ABOUT_VARIOUS` (governor.c) | letter of marque, amnesty, small talk |
| 275 | – | "nothing happens" in the tavern; no reference in the code |
| 276–278 | `CSTR_LOOK_ITS_SEA_DOG`, `CSTR_TRAVELLER_FROM_OFFERS_SELL`, `CSTR_DARK_CORNER_TAVERN_SCRUFFY` (tavern.c) | recruits, information, a map piece |
| 279 | `CSTR_QUITE_FAMILIAR_RECENT_COMINGS` (career.c) | the informant's news |
| 280–283 | `CSTR_AMID_GREAT_ANTICIPATION_PLUNDER` … `CSTR_SHIP_CAREENED_REFITTED_PROVISIONS` (town.c) | dividing the plunder, a new expedition |
| 284–287 | `CSTR_CREW_RUSHES_OFF_SQUANDER` … `CSTR_ONE_DAY_SMALL_SHIP` (career.c) | the crew leaves, marooned, rescued |
| 288 | `CSTR_SNEAK_INTO_TOWN_RECOGNIZED` (town.c) | |
| 289–300 | `CSTR_CAPTAIN_WEVE_CAPTURED_GUN` … `CSTR_BEACH_SHIP_FAR_FROM` (seabtl.c) | the outcomes of a sea battle and boarding (no 296, 297) |
| 301, 302 | `CSTR_DISGRACED_YOURSELF_PERSONAL_COMBAT` (melee.c), `CSTR_MEN_FLEE_PANIC_TIDE` (pirates.h) | a lost fight, captured |
| 303–306 | `CSTR_MONTHS_PASS_QUICKLY_SEARCH` (career.c) + health level | months in prison, by health |
| 307, 308 | `CSTR_CREW_STARVING_SURLY_GROUP`, `CSTR_JARRING_CRASH_ONE_SHIPS` (voyage.c) | starvation, a reef |
| 309–311, 314, 315 | `CSTR_DIGGING_UNCOVERS_CHEST_SOLID` … `CSTR_AFTER_THREE_DAYS_FRUITLESS` (travel.c) | treasure found, relative rescued, the Inca treasure and its legend, nothing found |
| 312, 313 | `CSTR_CAPTURED_ROYAL_SPANISH_TREASURE`, `CSTR_CAPTURED_SILVER_TRAIN_BEARING` (landbtl.c) | fleet or train captured |
| 316 | `CSTR_FORMER_COMRADES_TAKE_PITY` (pirates.h) | released from prison |
| 317, 319–321 | `CSTR_MEN_SCATTERED_EXHAUSTED_ATTACK`, `CSTR_ONCE_PROUD_TOWN_MERCY`, `CSTR_LOCAL_GOVERNOR_FLEES_SIGHT`, `CSTR_TOWN_HAD_WARNING_PARTYS` (landbtl.c) | a town attack: failed, won, new governor, hidden gold |
| 318 | `CSTR_MEN_SCALE_WALLS_FORT` (town.c) | the fort commander's duel |
| 322–324 | `CSTR_ACCURATE_SALVO_CANNON_FIRE` … `CSTR_USING_FULL_SAILS_SKILLFUL` (seabtl.c) | a battle broken off |
| 325, 326, 329, 335 | `CSTR_I_AM_DISAPPOINTED_FAILED`, `CSTR_I_URGENT_MISSION_GOVERNOR`, `CSTR_PIRATE_AGAIN_ROAMING_SEAS`, `CSTR_I_AM_GREATLY_PLEASED` (governor.c) | missions |
| 327–330 | `CSTR_I_URGENT_MISSION_GOVERNOR` + mission type | the brief of mission 1–4 |
| 331–334 | `CSTR_MISSION_REACHED` (career.c, = 330) + mission type | the mission's goal reached |
| 336 | `CSTR_SAILING_MASTER_WARNS_WEVE` (career.c) | long voyage warning |
| 337 | `CSTR_MEN_ENTER_TOWN_ENCOUNTER` (town.c) | armed citizens |

### 5.7 `CSt#`

All constants are in pirates.h; the count is the word at the start of the list.

| Id | Constant | Strings | What |
|---|---|---|---|
| 0–3 | `CSTL_NAMES_0` + `gNameListSel` | 16 each | family names of captains, four per nation; `gNameListSel` 0x3E4C7 picks the list |
| 4 | `CSTL_RANK_TITLES` | 10 | Mr. … Duke |
| 5 | `CSTL_MONTHS_SHORT` | 12 | Jan … Dec |
| 6 | `CSTL_FAME_WORDS` | 6 | reputation adjectives |
| 7 | `CSTL_DIFFICULTY` | 5 | the four levels, and the fifth for a failed quiz |
| 8 | `CSTL_HEALTH` | 4 | |
| 9 | `CSTL_NATION_ADJ` | 6 | Spanish … pirate, unknown, with colour codes (`$3Spanish`) |
| 10 | `CSTL_ATTITUDE` | 4 | a town's attitude |
| 11 | `CSTL_SHIP_TYPES` | 11 | nine ship types, Fort, (damaged) |
| 12 | `CSTL_NATION_NAMES` | 4 | |
| 13 | `CSTL_RELATIVES` | 4 | the lost relatives |
| 14 | `CSTL_PROSPERITY` | 4 | |
| 15 | `CSTL_NUMBER_WORDS` | 6 | plural s, One … Five |
| 16 | `CSTL_NATION_ADJ_ARTICLE` | 5 | with a / an |
| 17 | `CSTL_DIFFICULTY_ARTICLE` | 5 | with a / an |
| 18 | `CSTL_TRADE_LABELS` | 12 | the trade screen |
| 19 | `CSTL_SHIP_TYPES_ARTICLE` | 9 | with a / an |
| 20 | `CSTL_TIMES` | 3 | once, twice, %s times |
| 21 | `CSTL_WIND_STRENGTH` | 3 | |
| 22 | `CSTL_COMPASS_POINTS` | 16 | S … SSE |
| 23 | `CSTL_SHIP_DAMAGE` | 3 | |
| 24 | `CSTL_OPPONENT_KINDS` | 5 | the sword-fight opponents |
| 25 | `CSTL_MORALE` | 6 | |
| 26 | `CSTL_QUANTITY` | 3 | some, much, most |
| 27 | `CSTL_DIRECTIONS` | 4 | north … west |
| 28 | `CSTL_INFORMANT_GROUPS` | 4 | |
| 29 | `CSTL_DIVIDE_DESTINATIONS` | 5 | |
| 30 | `CSTL_LOG_HEADERS` | 4 | log, tavern news, ship's news, (no entries) |
| 31 | `CSTL_MONTHS_QUOTED` | 12 | the quiz months |
| 32 | `CSTL_WEAPONS` | 3 | |
| 33 | `CSTL_PARTY_MENU` | 4 | the party's on-foot menu |
| 128 | `CSTL_LOG_ENTRIES` | 37 | the log formats, by `enum LogType` |
| 129 | `CSTL_GOVERNOR_STATUS` | 4 | |
| 130 | `CSTL_STATUS_LISTS` | 4 | prisoners and ships in the status screen |
| 131 | `CSTL_CITY_INFO_LINES` | 4 | city information |
| 132 | `CSTL_CITY_INFO_TITLES` | 3 | |
| 133 | `CSTL_GOVERNOR_WAR_NEWS` | 9 | the governor's war and alliance sentence |
| 134 | `CSTL_INFORMANT_NEWS` | 3 | |
| 135 | `CSTL_TREASURE_LOCATION` | 3 | where the fleet or train is; Spain, Peru |
| 136 | `CSTL_SHIPWRIGHT` | 7 | |
| 137 | `CSTL_TOWN_ARRIVAL_LINES` | 10 | forts, fleet in harbour … |
| 138 | `CSTL_SEA_BATTLE_LABELS` | 11 | |
| 139 | `CSTL_MELEE_LABELS` | 6 | |
| 140 | `CSTL_TREASURE_MAP_TITLES` | 5 | |
| 141 | `CSTL_LAND_BATTLE_LABELS` | 10 | |
| 142 | `CSTL_TAVERN_EXPLOITS` | 27 | the exploits told in the tavern |
| 256–261 | `CSTL_RETIRE_RANK`, `_WEALTH`, `_REPUTATION`, `_BRIDE`, `_MOOD`, `_NOBILITY` | 12, 9, 9, 6, 7, 6 | the retirement report |
| 262 | `CSTL_RETIRE_JOBS` | 24 | the jobs (King's advisor … Beggar); also the Hall of Fame titles |

---

## 6. XPIRATES.REZ

Despite its name this file has no resource map. It holds two pictures in fixed places:

```
+0x0000   long        offset of the packed title block = 0x4824
+0x0004   16 words    palette of the logo
+0x0024   18,432      the MPS Labs logo: 192 rows of 96 bytes (192 pixels, ST interleaved, 4 planes), not packed
+0x4824   30,372      MPS LZW block; unpacked (38,836 bytes):
            +0       16 words      palette of the title
            +32      BitMap (14)   bounds 0, 0, 319, 199 (inclusive), rowBytes 160
            +46      32,000        the title screen
            +32,046  BitMap (14)   bounds 144, 123, 319, 199, rowBytes 88
            +32,060  6,776         the credits block: 77 rows of 88 bytes
file size = 0x4824 + 30,372 = 48,840
```

Two programs read it, each in its own way:

- **The loader** ([source/prg/main.c](../source/prg/main.c)) opens `XPIRATES.REZ`, seeks to 4 and reads 32 bytes of
  palette and `LOGOSIZE` = 0x4800 bytes of logo. It ignores the offset word. It copies each 96-byte row 32 bytes into
  a screen line (x 64), fades the palette in and starts PIRATES.DAT.
- **The game**, `ShowTitlePicture` 0x1D630 (system.c), opens `xpirates.rez`, reads the offset word, seeks there and
  reads exactly `TITLE_LZW_SIZE` = 30,372 bytes into the sprite offscreen bitmap (any shorter read and it gives up
  quietly). It unpacks them with `LZW_Decompress` into a `NewPtr(TITLE_SIZE)` block of 39,000 bytes, takes the
  palette and the picture, dissolves the picture onto the screen, and 45 ticks later copies the overlay rows into the
  picture right-aligned (from line `bounds.top` to 199, 72 bytes into each line; `bounds.left` is not read), draws the
  version string and dissolves the overlay's rectangle.

The pictures are in [images/XPIRATES/](../extracted/images/XPIRATES/); the screens are described in
[graphics.md, section 8](graphics.md#8-the-logo-and-the-title-screen).

---

## 7. The extracted files

[`extract_all.py`](../extracted/analysis/tools/extract_all.py) rebuilds everything from the two STX disk images. The
first step, [`rez.py`](../extracted/analysis/tools/rez.py), splits each REZ file into one file per resource:
`resources/<disk>PIRATES/<Type>/<id:04d>[_<name>].bin`, the bytes of the resource without its length; `CSt#` becomes
the folder `CSt_list`. It reads the map like the game, except that it takes the type list offset from map +24 (28 in both
files, the value the game assumes) and decodes the names the game ignores. It does not write the attributes. Run on the shipped files it
gives the counts of section 5 (373 and 144).

The second step, [`derez.py`](../extracted/analysis/tools/derez.py), writes each file as Rez source, the text
format of Apple's DeRez and Rez: [`resources/APIRATES.r`](../extracted/resources/APIRATES.r) and
[`resources/BPIRATES.r`](../extracted/resources/BPIRATES.r), one statement per resource in map order, with the
attributes as keywords (`purgeable`, `locked`, `preload`). The file starts with the header and the Mac file record
of section 1.1.

Seven types are written as fields, with Rez type declarations in
[`resources/PiratesTypes.r`](../extracted/resources/PiratesTypes.r), which the `.r` files include. Their text and
numbers can be read and changed as text:

| Type | Written as |
|---|---|
| `CStr` | the string, split at its line ends (`\n` is 0x0D in Rez) and wrapped at 72 characters |
| `CSt#` | the strings, numbered from 0 |
| `City` | the two routes, then one line per town: flags (hex), x, y, nation, forts, soldiers/10, citizens/100, gold/1000, prosperity, the three run-time bytes, name |
| `Char` | one field per line, each with its name: crew, cannon, nation, gold/10, …, the ships (hex), reputation, rank, the nation matrix, the start points, era, day, discontent |
| `Main` | the speed table (8 rows of 16), the AI table (4 rows of 27), the era values, the 20 ships of the four nations one per line, the galleon, the terrain effects, the coastal start points; the unused bytes as hex |
| `PalC` | the two tables: colour index, then the five variants in hex |
| `MSpr` | the BitMap header (rowBytes, hotspot, width, height), then the image and mask as hex |

In strings, ASCII is written as it is; `"` and `\` are escaped, 0x0D is `\n`, and every other byte is `\0xNN`
(Mac Roman). A line with such escapes has its text in UTF-8 in a comment: `"Cuman\0x87";  /* Cumaná */`.

The other types are `data 'Type' (id, …) { $"…" };` statements: the bytes as hex, 16 to a line as DeRez writes them,
with the printable characters in a comment. These are the LZW-packed `Anim` pictures, the `Font`, and `Data`, whose
layout differs by id. A comment above each says what it holds: a picture's unpacked size and animation scripts, the
use of a `Data` table. `derez.py --hex` writes every resource this way. Without the comments, that output is line
for line what Apple's `DeRez -useDF` prints; the comments are UTF-8, where DeRez writes Mac Roman.

`derez.py --check` compares a `.r` file with its REZ file resource by resource. It compiles a file with field
statements with Rez, and parses a `--hex` file itself. On 25 Nov both files gave 0 differences in both forms.

| Type | Raw resources | Decoded | Tool |
|---|---|---|---|
| `Anim` | `resources/*/Anim/` | `images/Anim_APIRATES/`, `images/Anim_BPIRATES/`: background, composite, every frame, `anim_index.json`; the GIFs and `*_colour_variants.png` | `anim.py`, `anim_play.py` (with `mpslzw.py`, `gifio.py`) |
| `MSpr` | `resources/*/MSpr/` | `images/MSpr_*/*.png`, `MSpr_*_sheet.png` (standard palette) | `render_sprites.py` |
| `Font` | `resources/APIRATES/Font/` | `images/Font_mapfont_8x8_tiles.png` | `render_sprites.py` |
| `PalC` | `resources/*/PalC/` | `data/PalC_decoded.txt`, `data/PalC_*_hexdump.txt` | `dump_text.py` |
| `CStr`, `CSt#` | `resources/APIRATES/CStr/`, `CSt_list/` | `text/CStr.txt`, `text/CSt_lists.txt`, `text/CSt_lists.json` | `dump_text.py` |
| `City` | `resources/APIRATES/City/` | `data/cities.csv`, `data/routes.json`; `images/map/cities_<year>.svg` | `dump_text.py`, `render_map.py` |
| `Char` | `resources/APIRATES/Char/` | `data/starting_setups.csv` | `dump_text.py` |
| `Main` | `resources/APIRATES/Main/` | `data/Main_APIRATES_hexdump.txt`; speed charts in `images/sea_battle/`; land-battle fields in `images/land_battle/` | `dump_text.py`, `sea_battle.py`, `land_battle.py` |
| `Data` 0, 1 | `resources/APIRATES/Data/` | `data/Data_APIRATES_hexdump.txt`; the fencing moves as GIFs in `images/fencing/` | `dump_text.py`, `fencing.py` |
| `Data` 2 | `resources/BPIRATES/Data/` | `data/hidden_sites.csv`, `data/Data_BPIRATES_hexdump.txt` | `dump_text.py` |
| `Data` 3, 4 | `resources/APIRATES/Data/` | `data/terrain.txt`, `images/map/caribbean_*.png` | `dump_text.py`, `render_map.py` |
| XPIRATES.REZ | `files_DiskA/XPIRATES.REZ` | `images/XPIRATES/`: logo, title, credits, combined, the unpacked block | `xpirates.py` |

All tools are in [`../extracted/analysis/tools/`](../extracted/analysis/tools/), pure Python 3. The sounds, the
mouse cursors and the 8-pixel text font are not resources: they come from PIRATES.DAT (`sound.py` reads the
sounds from the Ghidra input image).

---

## 8. Changing the data

The rebuild in [`../source/`](../source/README.md) produces PIRATES.PRG and PIRATES.DAT only; the REZ files on the
disks are the shipped ones. The repository has no LZW packer, so a changed picture has to be packed elsewhere.

**Rebuilding a REZ file from the `.r` files.** Edit `resources/APIRATES.r` (or B): a text, a town, a setup or a
table is a plain text edit (section 7). Then compile it with Apple's Rez (macOS, Xcode command-line tools), with
`-i` pointing at the folder of `PiratesTypes.r`, and clean the result:

```bash
Rez -useDF -i extracted/resources -o APIRATES.REZ extracted/resources/APIRATES.r
```

```bash
python3 -I extracted/analysis/tools/derez.py --clean APIRATES.REZ
```

The clean step is needed. Rez writes a running number into the handle field of every reference, and the game takes
a nonzero handle for a loaded resource: with Rez's file as it is, PIRATES.DAT quits to the desktop at once.
`--clean` zeroes the handles and the map's first 24 bytes. Tested on 25 Nov: both files compiled unchanged hold the
same resources as the originals; BPIRATES.REZ comes out byte-identical apart from the 240 unread bytes, APIRATES.REZ
with its data in map order (the original's data is in another order, which the game does not need). The
unprotected game ran on the two rebuilt files from the title to a new career in Port Royale and the merchant
screen. The protected game was not tried.

An edit, also tested: in a copy of `APIRATES.r`, the first line of CStr 141 was changed to "%s was rebuilt with
Rez." and, in every era, the town records of St. Kitts and Port Royale got a new name and a gold value of 99. After
`Rez` and `--clean`, a new career in the unprotected game arrived in "St. Kitts Rez" with 99,000 gold and the new
town menu ([rez_mod_town.png](../extracted/analysis/images_runtime/rez_mod_town.png)). Strings must keep the limits
of section 8. A town name has at most 15 characters: for a longer one, Rez only warns ("C string too large")
and writes it without its NUL, so watch Rez's warnings.

**Rebuilding a REZ file by other means.**


- The header must give the right `dataOffset`, `mapOffset` and `mapLength`. The game does not read `dataLength`,
  the 240 reserved bytes or the map's first 24 bytes; the data can start anywhere, 0x100 is just the Mac custom.
- The type list must start at map +28: the game ignores the offset at +24. The reference lists must start at even
  map offsets, because the attributes and the data offset are read as one long, and a long read at an odd address is
  an address error on the 68000.
- The handle field of every reference must be zero, or the game takes the resource for loaded.
- Names are optional (−1). Each resource is a long length followed by its bytes; lengths and the map must stay below
  32,768 bytes (section 3.3).
- Keep the attributes of the shipped files. A sprite must be in memory when an engine uses it (section 4.2), so a
  sprite that no screen pins with `LoadResourceNoPurge` must stay preload + locked; and the preloads are what keep
  one-floppy play from asking for disk A.

**Which file.** Everything that the title menu, the intro and its sword fight use must be in file A, because file B
is opened only afterwards (section 1). A resource put into file B replaces one with the same type and id in file A
from then on.

**Sizes the code depends on.**

| Resource | Limit |
|---|---|
| `Font` 16 | exactly 2,304 bytes: copied with its own size into the 2,304-byte `gMapTiles` |
| `Data` 1 | at most 1,024 bytes (`gFencingMoves`) |
| `Data` 3 | at most 2,048 bytes (`gMapBlocks`) |
| `Data` 4 | at most 1,024 bytes (`gMapBlockGrid` 1,000 + 24 pad); the grid is fixed at 40 × 25 |
| `Data` 2 | at least 224 bytes: 112 points (`NUM_SITE_POINTS`) are drawn from |
| `Data` 0 | 17 scripts, one per setup 1–16 and script 0 for the expeditions, each ended by 0xFF |
| `City` | at most 42 records including the two waypoints (`MAX_CITIES`; 1,210 bytes are always copied); the route bytes are town indices |
| `Main` | 512 bytes (copied with `sizeof(MainTables)`) |
| `Char` | 82 bytes; ids 1–22 are fixed by `gSetupChoices` and the expedition menu (CStr 129 lists six) |
| `Anim` | unpacked at most 32,000 bytes (the offscreen bitmap) and its decoded frames at most 24,400 bytes (the picture buffer); at most 30 groups, 128 frames, scripts of at most 251 characters, width at most 320. The original checks none of this (bug 2.7) |
| `CStr`, `CSt#` | only the conversions of section 4.5, in the order the code passes its arguments; at most 24 lines per window; only characters the game font has |
| XPIRATES.REZ | the logo stays 0x4800 bytes at +0x24 (the loader's offsets are fixed); at least 30,372 bytes must follow the offset word's target, and the unpacked title at most 39,000 bytes |

**LZW.** `Anim` resources and the title block must be packed exactly the way `LZW_Decompress` 0x303A0 unpacks:
big-endian words read least significant bit first, the low byte of the first word is the maximum code width (11), codes
start at 9 bits, no clear code, and the dictionary starts over at the 256 literals when the width would pass the
maximum. The decoder also makes a dictionary entry for the first code after every start, so a packer has to number
its first real entry one higher than standard LZW. [`mpslzw.py`](../extracted/analysis/tools/mpslzw.py) is an exact
port of the decoder to test a packer against. The bitmap and script format inside is in
[graphics.md, section 3.1](graphics.md#31-the-anim-resource).

**The copy protection.** The REZ files are not checksummed; the protection's CRCs cover only PIRATES.DAT's code, and
nothing in OpenResFile needs to change for new data. The shipped game still reads the key track of the original disk
A on the first `OpenResFile`. A modified file on a copy of disk A therefore works after the original has been shown
once ("a backup copy of Disk A" is accepted after that). The unprotected build (`COPY_PROTECTION` 0, see
[code_structure.md, section 14](code_structure.md#14-build-variants-and-how-to-build)) runs from any folder: the
three REZ files and `HALL_O_F.AME` must then be in the folder of PIRATES.PRG, as the hard-disk message says.

---

## 9. Where to look

- Source, in [`../source/dat/src/`](../source/dat/src/):
  [pirates.h](../source/dat/src/pirates.h) (`ResHeader`, `ResMap`, `ResRefEntry`, `RES_DATAOFS`, the `RT_`, `ANIM_`,
  `CSTL_`, `DATA_` constants, `City`, `CityResource`, `MainTables`), [resource.c](../source/dat/src/resource.c),
  [openres.c](../source/dat/src/openres.c), [resprot.s](../source/dat/src/resprot.s),
  [reopen.c](../source/dat/src/reopen.c), [closeres.c](../source/dat/src/closeres.c),
  [filesel.c](../source/dat/src/filesel.c) (`gResFileNames`, `OpenResFileWithDiskPrompt`, `DetectDriveMode`),
  [strbtn.c](../source/dat/src/strbtn.c) (`GetCStr`, `FormatIndString`, `ExpandFormatArgs`, the preload helpers),
  [window.c](../source/dat/src/window.c) (lines, menus, colour codes), [newgame.c](../source/dat/src/newgame.c)
  (`CharSetup`, `LoadCities`, `LoadMainTables`, `RunIntroScript`), [quiz.c](../source/dat/src/quiz.c)
  (`LoadMapData`, the quiz), [picture.c](../source/dat/src/picture.c) (`LoadAnimPicture`, `LoadPalC`),
  [system.c](../source/dat/src/system.c) (`InitSystem`, `ShowTitlePicture`), [commons.s](../source/dat/src/commons.s)
  (the buffers the tables are copied into), and the loader [source/prg/main.c](../source/prg/main.c).
- Analysis: [game_data.md](../extracted/analysis/game_data.md) (map, City, Char, Main),
  [open_data.md](../extracted/analysis/open_data.md) (Data 0, Data 1, Main, city flags),
  [original_game_bugs.md](../extracted/analysis/original_game_bugs.md) (2.2 resource lengths, 2.7 picture buffers,
  2.8 Munger), [disk_protection.md](../extracted/analysis/disk_protection.md),
  [mwc_library.md](../extracted/analysis/mwc_library.md) (search for "Resource Manager" and "Remaining struct
  fields").
- Other documents: [graphics.md](graphics.md) (Anim, MSpr, Font, PalC, the title), [game.md](game.md) (what the
  tables mean in play), [code_structure.md](code_structure.md) (the toolbox, the heap, the protection).
- Tools and data: [`../extracted/README.md`](../extracted/README.md), [`../extracted/analysis/tools/`](../extracted/analysis/tools/),
  [`../extracted/resources/`](../extracted/resources/), [`../extracted/text/`](../extracted/text/),
  [`../extracted/data/`](../extracted/data/).
