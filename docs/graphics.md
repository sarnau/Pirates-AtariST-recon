# How Pirates! draws: the graphics of the Atari ST version

This document explains how Pirates! (MicroProse / MPS Labs, Atari ST, 1989) puts pixels on the screen. It starts
with the hardware picture (320 × 200 pixels, 16 colours, four interleaved bitplanes), then goes up through the small
QuickDraw-like drawing library the game carries, the compressed scene pictures and their animation scripts, the
masked sprites, the tile-based Caribbean map, the battle screens, and the user interface (text windows, menus,
buttons, the mouse cursor, the title screen). Every number here comes from the rebuildable source in
[`source/dat/src/`](../source/dat/src/) or the analysis files; the extracted images are linked where they show the
thing being described. How the program is put together as a whole is in [code_structure.md](code_structure.md); the
game rules behind the battles are in [game.md](game.md); sound and music are in [sound.md](sound.md) and
[music.md](music.md).

Addresses are Ghidra addresses of PIRATES.DAT (image base 0x10000), as everywhere in the repository. Coordinates,
widths and heights are decimal; offsets, ids and masks are hex.

## Contents

1. [The display](#1-the-display)
2. [The drawing library](#2-the-drawing-library)
3. [Scene pictures and their animations](#3-scene-pictures-and-their-animations)
4. [Sprites](#4-sprites)
5. [The map](#5-the-map)
6. [The battle screens](#6-the-battle-screens)
7. [Windows, menus and the mouse cursor](#7-windows-menus-and-the-mouse-cursor)
8. [The logo and the title screen](#8-the-logo-and-the-title-screen)
9. [Where to look](#9-where-to-look)

---

## 1. The display

### 1.1 Low resolution and bitplanes

The game runs only in the ST's low resolution: 320 × 200 pixels, 16 colours out of 512. The loader
`PIRATES.PRG` switches to it with `Setscreen(-1, -1, 0)` and switches back on exit
([`source/prg/main.c`](../source/prg/main.c)).

The ST stores a pixel's 4-bit colour index in four *bitplanes*. The planes are interleaved in 16-pixel groups
(this document calls such a group a *chunk*): one chunk is four 16-bit words, one word per plane, and the leftmost
pixel is the most significant bit of each word. A line is 20 chunks = 160 bytes; the screen is 200 lines =
32,000 bytes.

```
one line (160 bytes)                         one chunk (8 bytes, 16 pixels)
+-------+-------+-- ... --+-------+          +--------+--------+--------+--------+
|chunk 0|chunk 1|         |chunk19|          | plane0 | plane1 | plane2 | plane3 |
+-------+-------+-- ... --+-------+          +--------+--------+--------+--------+
 x 0-15  x16-31            x304-319            bit 15 of each word = leftmost pixel

pixel (x, y): byte offset y*160 + (x >> 4)*8, bit 15 - (x & 15) of each plane word;
              colour = plane0bit | plane1bit << 1 | plane2bit << 2 | plane3bit << 3
```

Two tables in `blit.s` turn that into lookups. `gScreenRowOffset[200]` holds y × 160. `gColourPlanes[16][4]` holds
the four plane words of each colour: 0xFFFF in plane p if bit p of the colour is set, else 0. A fill in colour c is
then "write `gColourPlanes[c]` through a mask", and most routines handle planes 0/1 and 2/3 as one 32-bit long each.

The hardware palette has 16 entries of the form 0x0RGB, 3 bits per gun (0–7). The game sets it only through the
XBIOS calls `Setpalette` (all 16) and `Setcolor` (one), which take effect at the next vertical blank.

### 1.2 Screens and buffers

There is no double buffering. The game draws on the one physical screen that TOS set up (`Physbase()`, stored in
`gScreenBits` by `InitSystem` 0x1D36A) and never calls `Setscreen`. A second full-screen bitmap is used as an
all-purpose scratch area.

| Buffer | Size | Where | What it is for |
|---|---|---|---|
| Physical screen | 32,000 bytes | `Physbase()`, `gScreenBits` 0x3D79C | Everything visible. The mouse cursor is drawn into it from the VBL interrupt. |
| Sprite offscreen bitmap | 32,000 + 14-byte header | heap handle `gSpriteOffscreen` 0x3D772, `NewBitmap(320, 200)` in `InitSprites` | A copy of the screen without sprites, on which sprites are composed (section 4). Also: the LZW input of the title picture, the LZW output of every scene picture, the save-under area of alert boxes and "click to continue" windows, and the page on which treasure maps are composed. These uses never overlap in time. |
| Picture buffer | 24,400 bytes (0x5F50) | `NewPtr` in `InitAnimBuffer` 0x23F28, `gAnimBufBase` | The decoded background and animation frames of the current scene picture (section 3). Reset, not freed, for each new picture. |
| Title buffer | 39,000 bytes | `NewPtr` in `ShowTitlePicture` 0x1D630 | The unpacked title screen; freed after the title. |
| Sprite save buffers | 8 × 72 + 8 × 512 bytes | `NewPtr` in `InitSprites` | The background under each of the 16 sprites. |
| Cursor save-under | 320 bytes | `gCursorSaveBuf` (BSS of `ikbd.s`) | 20 rows × 2 chunks under the mouse cursor. |

Copies between the screen and the offscreen bitmap happen at fixed moments:

- `CopyScreenToOffscreen` (`CopyScreen` 0x3004E, screen to offscreen) after every full redraw: after the map view is
  drawn, and whenever the sprite library is reset (`ResetSprites` → `InitSprites`).
- A treasure map is drawn into the offscreen bitmap and copied to the screen in one `CopyScreen`.
- During sprite animation only the changed rectangles go from the offscreen bitmap to the screen (section 4.3).

### 1.3 Palettes

The game has a handful of fixed palettes, and every scene picture brings its own.

| Palette | Address | Used for |
|---|---|---|
| `gStandardPalette` | 0x37538 (`main.c`) | Text screens and menus; restored by `ClearScreen` 0x1D5EA. Top row of [palettes.png](../extracted/images/palettes.png). |
| `gTravelMenuPalette` | 0x37430 (`travel.c`) | The travel menu. Bottom row of [palettes.png](../extracted/images/palettes.png). |
| `gTileTableMap` | 0x3755C (`mapview.c`) | The map, and the sea and land battles (they are drawn with map tiles). |
| `gTileTableTreasure` | 0x3757C (`mapview.c`) | Treasure maps (picture id 1002, chosen by `SelectTileTable`). |
| Scene palette | in each `Anim` resource | Set colour by colour by `LoadAnimPicture` (section 3). |
| Title and logo palettes | in `XPIRATES.REZ` | Section 8. |

```
gStandardPalette   047 006 050 065 700 606 777 555 333 000 373 377 745 747 770 630
gTileTableMap      000 006 050 006 700 333 430 456 123 047 373 006 000 320 770 777
```

Several colour indexes have a fixed job in the user interface, and the scene palettes keep them: every `Anim`
palette has 0x047, 0x700, 0x777 and 0x000 in slots 0, 4, 6 and 9, and all but the three sword-fight backgrounds
also 0x006 and 0x050 in slots 1 and 2.

| Index | Name in the source | Standard colour | Job |
|---|---|---|---|
| 0 | `COLOR_BLACK` | 0x047 light blue | The screen background (black only in the map palette); text code `$3` |
| 1 | `COLOR_BLUE` | 0x006 | Window frames, the clicked menu line |
| 4 | `COLOR_HILITE` | 0x700 red | The menu line under the mouse |
| 6 | `COLOR_BACKGROUND` | 0x777 white | Window and panel fill (`bkColor`) |
| 7 | `COLOR_DIM` | 0x555 grey | Disabled menu lines and buttons |
| 9 | `COLOR_TEXT` | 0x000 black | Normal text |

Because the whole picture shares one palette, a scene picture recolours the windows drawn next to it in the slots it
changes. The map palette moves black and white to slots 0 and 15, so the battle panels, which sit on a map-palette
screen, draw with foreground 0 and background 15. Single colours are also changed on purpose:

- **Nation colours.** Colour 13 (`COLOR_FLAG`) or 3 is set from `gNationFlagColors` = 0x067 Spain, 0x600 England,
  0x007 France, 0x050 Holland, 0x000 pirates (`seabtl.c`) for the flag on a ship picture or the enemy ship in a sea
  battle; 0x777 turns it into a white flag of surrender. In a land battle colour 3 takes the defenders' colour from
  `gLandBattleNationColors` (0x067, 0x400, 0x004, 0x030).
- **Weapons.** In a sword fight colour 10 shows the opponent's weapon: 0x373 rapier, 0x537 longsword, 0x773 cutlass
  (`gMeleeWeaponColors`).
- **Water.** On the map, colours 5 and 11 cycle to make the sea shimmer (section 5.4).

**`PalC` colour variations.** A `PalC` resource with the same id as a picture holds two groups of alternative
colours. Each group is a count word, then per entry the colour index and five alternative ST colours
(6 words = 12 bytes):

```
+0  count A
+2  count A × { index, variant1, variant2, variant3, variant4, variant5 }
    count B
    count B × { index, variant1 … variant5 }
```

`LoadPalC` 0x24206 picks variant A for the first group and variant B for the second; 0 means "pick 1–5 at random"
(`ApplyPalCVariant` 0x24298). This is how one governor picture shows many different governors: the tavern table
(`0050_tavern`) recolours colour 13 in group 1 and colours 10 and 11 in group 2, the governor (`0051_governor`)
recolours 5 and 8 in group 1 and 11, 13 and 14 in group 2. The picked variants are kept per town, so a town's governor,
daughter, tavern and merchant look the same on every visit: `gPortraitVariants[42][4]` (also written into the saved
game), `gTavernPictureVariants`, `gMerchantPictureVariants`. A new governor clears his town's entries. All decoded
tables are in [PalC_decoded.txt](../extracted/data/PalC_decoded.txt); the `*_colour_variants.png` sheets show
them, for example [0051_GOVERNOR_colour_variants.png](../extracted/images/Anim_APIRATES/0051_GOVERNOR_colour_variants.png).

### 1.4 Fades and dissolves

PIRATES.DAT never fades a palette. It has one transition effect, the dissolve, and uses it only around the title
(section 8): `DissolveCopy` 0x2FB0E copies a rectangle from one bitmap to another one pixel at a time in a
pseudo-random order (section 2.7).

A palette trick hides the switch from the title to the game. `InitSystem` fills the offscreen bitmap with colour 15,
sets colour 15 to 0x047 (the standard light-blue background), and dissolves the offscreen bitmap over the whole
title screen, so the title breaks up into light blue. Then it sets colour 0 to 0x047 as well, fills the screen with
colour 0 and loads `gStandardPalette`: the screen does not change visibly.

The only real fade is in the loader: `FadeInPalette` in `PIRATES.PRG` raises the MPS Labs logo from black in
seven steps. At step s (7 down to 1) every gun whose target value is at least s goes up by one, so the brightest
components start first and each gun ends on its target.

---

## 2. The drawing library

### 2.1 A small QuickDraw

The ST version is built on Macintosh-style programming interfaces (Mac resource files, handles, events; a comment
in `sprite.c` even mentions a "Mac sprite library"), and it carries a small imitation of Apple's QuickDraw
([`qdraw.h`](../source/dat/src/qdraw.h), [`qdraw.c`](../source/dat/src/qdraw.c)), with the low-level work done in
hand-written assembly ([`gfxprim.s`](../source/dat/src/gfxprim.s), [`blit.s`](../source/dat/src/blit.s); C
versions of both, used by the `C_CODE` build, are `gfxprim.c` and `blit.c`).

| Type | Size | Layout |
|---|---|---|
| `Point` | 4 | `h` (x), `v` (y). Unlike the Mac, x comes first. |
| `Rect` | 8 | `left, top, right, bottom`. Fills and frames include the right and bottom edges. |
| `BitMap` | 14 | `baseAddr` (long), `rowBytes` = ((width + 15) & ~15) / 2, `bounds` (Rect). Also the header of an `MSpr` sprite. |
| `GrafPort` | 32 | `portBits` (BitMap), `pnLoc` (the pen, a Point), `fgColor`, `bkColor`, `mode`, `portRect`. Not the Mac layout. |

`gThePort` points at the current port. There is one origin for all drawing, `gOriginH`/`gOriginV`, set by
`SetOrigin`; the C calls in `qdraw.c` (`MoveTo`, `LineTo`, `Line`, `FillRectColor`, `FrameRect`, `InvertRect`,
`RecolorRect`) subtract it and pass screen coordinates to the assembly. `mode` has two bits: `MODE_OPAQUE` (1) draws
text on `bkColor`, `MODE_XOR` (2) XORs lines into the picture. `OpenPort` sets a port on the whole screen with
foreground 9 (text) and background 6 (white). To draw into another bitmap, a routine opens a temporary port and calls
`SetPortBits` on it; that is how sprites, sparkles and treasure maps reach the offscreen bitmap.

Every primitive keeps the mouse cursor out of its way. Lines, pixels, fills and copies call `ShieldCursor` with their
rectangle, which hides the cursor only if the rectangle comes near it (section 7.6); text and inversion simply hide
the cursor.

### 2.2 Lines and the self-modifying plot code

`DrawLineLow` 0x2E686 draws from the pen to (h, v) in `fgColor`. A single point goes to `SetPixel` 0x2E836 and a
horizontal line to the rectangle fill. Every other line is a Bresenham line drawn from its left end: *flat* when
|dy| < dx (one pixel per column), *steep* otherwise (one pixel per row). The error term starts at −(n + 1) / 2 for n
= the longer axis.

Setting one pixel in four planes means setting or clearing one bit in each plane word, depending on the colour's
bits. Instead of testing those bits for every pixel, the routine copies four ready-made bit instructions for the
colour over its own inner loop before it starts. That is self-modifying code; the 68000 has no instruction cache, so
the new instructions run at once.

| Line type | Table | Entry | Copied to | Instructions |
|---|---|---|---|---|
| Flat | `gLinePlotRegOps` 0x302A0 | 8 bytes | `FlatPlotOps` 0x2E75A | 4 × `bset/bclr d0,dN`: the chunk's four plane words are kept in D1–D4 and written back when the line leaves the chunk or the row |
| Steep | `gPixelPlotOps` 0x300A0 | 16 bytes (14 copied) | `SteepPlotOps` 0x2E7DE | `bset/bclr d0,(a0)`, `…,2(a0)`, `…,4(a0)`, `…,6(a0)` on the plane bytes in memory |

Each table has 32 entries. The entry is `fgColor`, plus 16 in XOR mode. Entries 0–15 use `bset` where the colour's
plane bit is 1 and `bclr` where it is 0. Entries 16–31 use `bchg` where the bit is 1 and a `nop` elsewhere. Because
`bset`/`bclr` on memory work on a byte, the steep loop adds 1 to the address while the bit lies in the low byte of the
word. `SetPixel` does not copy anything: it pushes the address of `UnshieldCursor` and of the table entry and
executes `rts`, which jumps into the entry; the entry's own `rts` then lands in `UnshieldCursor`. Details:
[self_modifying_code.md](../extracted/analysis/self_modifying_code.md) section 3.

### 2.3 Rectangles, inversion and recolouring

- **`FillRectLow`** 0x2E8A2 fills (left, top)–(right, bottom), edges included, with `fgColor`. The first and last
  chunk of each row go through the edge masks `gLeftEdgeMask[n]` = 0xFFFF >> n and `gRightEdgeMask[n]` =
  0xFFFF << (15 − n); the chunks between are stored whole. `FillRectColor` sets the colour for one call.
- **`FrameRect`** draws four lines with the pen saved and restored.
- **`InvertRectLow`** 0x2E9D8 XORs all four planes, so colour c becomes 15 − c. It shows a pressed button.
- **`ReplaceColorInRect`** 0x2FF3C turns every pixel of colour *from* into colour *to* inside a rectangle. Per chunk
  it builds the mask of matching pixels by ANDing the four plane words, each XORed with 0xFFFF where *from* has a
  0 bit, and writes *to* through that mask. The menus use it to highlight the line under the mouse (9 → 4) and to
  flash a clicked line (4 → 1); the sprite library uses it to tint sprites (section 4.3).

### 2.4 CopyBits

`CopyBitsLow` 0x2ED68 copies a width × height rectangle between any two 4-plane bitmaps, each with its own
`rowBytes`. If the source and destination x differ in their position inside a chunk, each destination word is cut
out of two neighbouring source words: the low 16 bits of (left word << 16 | right word) >> r, where r is the bit
offset between the two. An aligned copy (r = 0) moves words directly. The first and last chunk of each row go
through the edge masks. Rows are copied top to bottom, chunks left to right and planes in order, so a copy within one
bitmap behaves predictably when the areas overlap. The C wrapper `CopyBits` 0x24108 skips empty rectangles.

The routine was meant to shield the cursor around the *source* when the source is the screen, but it compares the
wrong halves of two pointers, so it always shields the destination (bug 1.10 in
[original_game_bugs.md](../extracted/analysis/original_game_bugs.md); fixed in the `FIX_BUGS` C build).

### 2.5 Whole screens

`CopyScreen` 0x3004E copies 32,000 bytes with 1,000 runs of eight long moves. `FillScreenColor` 0x30070 fills a
screen with a colour by storing the colour's two plane longs alternately.

### 2.6 The 8-pixel font and DrawText

All text, from menus to the battle panels, uses one proportional font with glyphs 8 pixels high
([font_8px.png](../extracted/images/font/font_8px.png), a 16 × 16 grid by character code). It is stored in two
tables in `blit.s`:

- `gFontWidths` 0x368A0, 256 bytes: the pixel width of each character (Mac Roman codes), 0 for "not drawn".
  Capitals are 5–8 pixels wide, lower case 4–8, and the ten digits are all 7, so numbers line up in columns.
- `gFontGlyphs` 0x369A0, 8 × 256 bytes: row r of character c is the byte at r × 256 + c, the leftmost pixel in
  bit 7.

`DrawText` 0x2EABA draws a string at the pen in `fgColor`. The glyph's top row is 6 rows above the pen, so the
pen's y is the baseline and row 7 holds descenders. After each character the pen moves right by its width + 1 (the
gap column); at x ≥ 320 it wraps back by 320 and down 8 rows. In opaque mode the background colour is painted behind
each glyph (8 columns, or width + 1 for the 8-pixel-wide glyphs), so new text overwrites old text without a separate
clear; the battle panels draw their numbers this way. `CharWidth` 0x2ED24 and `TextWidth` 0x2ED38 measure with the
same rule.

A few special glyphs matter: 0xCA is a blank 7 pixels wide, which `DrawNumberPadded` 0x2C83C uses to right-align a
number in a field of digits; 0xB0–0xB5 are tiny digits and a dot that write the version number on the title screen;
0xFC–0xFF are the boxed left and right arrows of the trade screen and their bottom edge.

### 2.7 DissolveCopy and its pattern

`DissolveCopy(src, dst, area)` 0x2FB0E copies the pixels of a rectangle of two 160-byte-line bitmaps one at a time,
in the order of a 17-bit Galois linear feedback shift register:

```
state = 1
loop:
    y = state & 0xFF          (bits 0-7)
    x = state >> 8            (bits 8-16)
    if y < height and x < width:  copy pixel (left + x, top + y)   -- all 4 planes, through a 1-bit mask
    if state & 1:  state = (state >> 1) ^ 0x12000
    else:          state =  state >> 1
until the sequence has come round (the routine runs it to its end once more)
finally copy (left, top), the pixel that state 0 would name
```

The feedback value 0x12000 (taps at bits 16 and 13) gives the maximal period of 131,071 states, so every pixel of a
rectangle up to 512 × 256 is visited exactly once, in an order that looks random. For the full screen
(320 × 200 = 64,000 pixels), a little under half of the states fall inside the rectangle; the others cost only the
two comparisons.

---

## 3. Scene pictures and their animations

Nearly every illustration in the game (towns, the tavern, the governor and his daughter, ships, the retirement jobs)
is an `Anim` resource: a 144 × 112 background plus up to 30 small *groups* of animation frames, each played by a
tiny script. 7 are in `APIRATES.REZ` and 58 in `BPIRATES.REZ`. The repository plays all the moving ones as GIFs, the
way the game plays them: for example the tavern [0050_TAV.gif](../extracted/images/Anim_APIRATES/0050_TAV.gif), the
merchant [0013_MERCH.gif](../extracted/images/Anim_BPIRATES/0013_MERCH.gif), a sailing ship
[0025_GALLEON.gif](../extracted/images/Anim_BPIRATES/0025_GALLEON.gif), the wedding
[0036_WEDDING.gif](../extracted/images/Anim_BPIRATES/0036_WEDDING.gif) or the sun sight
[0030_SUNSIGHT.gif](../extracted/images/Anim_BPIRATES/0030_SUNSIGHT.gif). Each picture also has a still background
(`<id>_<NAME>.png`), a composite with frame 0 of every group, and every frame under `<id>_<NAME>_frames/`.
`anim_index.json` in each folder lists the header and groups.

### 3.1 The Anim resource

The resource is compressed with MPS Labs' LZW (`LZW_Decompress` 0x303A0): codes of 9 to 11 bits, read
least-significant bit first from big-endian words, with no clear code; when the code width would pass the maximum
(the low byte of the first word, 11 in this game) the dictionary starts again from the 256 literals. The unpacked
data, up to about 19 KB, starts with a 46-byte header (all words big-endian):

| Offset | Word | Meaning |
|---|---|---|
| 0x00 | 0 | `'CA'`, the magic |
| 0x02 | 1 | Width of the background (144 for every picture) |
| 0x04 | 2 | Height (112; 111 for `CREW`) |
| 0x06 | 3 | Offset of the background bitmap |
| 0x08 | 4–19 | 16 palette words, masked with 0x777 |
| 0x28 | 20 | Always 4 (the plane count, presumably); not read |
| 0x2A | 21 | The largest frame count of any group |
| 0x2C | 22 | Number of groups |
| 0x2E | 23… | One offset per group |

Each group starts with a 12-byte header, followed by its script and its frame offsets:

| Offset | Meaning |
|---|---|
| +0 | Number of frames |
| +2, +4 | Width, height of the group's box |
| +6, +8 | x, y of the box inside the background |
| +10 | Speed (see 3.3) |
| +12 | The script as a Pascal string (length byte, then text), padded to an even length |
| then | One offset word per frame |

A bitmap (the background or one frame) is stored row by row. Each row holds its four plane rows one after the other,
each compressed with Apple's PackBits (a control byte n of 0–127 copies n + 1 bytes, −1 to −127 repeats the next
byte −n + 1 times, −128 does nothing) to ((width + 15) / 16) × 2 bytes. `DecodePackBitsPlanarBitmap` 0x23CCA
unpacks the four plane rows of a row and interleaves them word by word into the ST layout. It reads the packed data
through a 256-byte window that it refills as it goes.

### 3.2 Loading a picture

`DrawPicture(x, y, id)` and `DrawPictureEx(x, y, id, variantA, variantB)` 0x24034 frame a picture: a box 153 × 121
(a 154 × 122 rectangle with its edges), moved up if it would pass line 199, with the picture at (x + 5, y + 5). The
alley, fort and deck pictures used for sword fights are *two-panel* pictures: the box is 297 wide (x at most 31) and
the background is drawn twice side by side, the second copy 144 pixels to the right. Picture 91 is the town picture
90 in colour variant 2.

`LoadAnimPicture` 0x23A26 then does this:

1. Resets the picture buffer (`InitAnimBuffer`).
2. Unpacks the LZW data into the sprite offscreen bitmap.
3. Sets all 16 colours from the header with `Setcolor`, then applies the `PalC` variants (section 1.3).
4. Decodes the background into the picture buffer as frame 0 of `gAnimFrames` 0x3E9C8 (128 pointers), then each
   group's header into `gAnimGroups` 0x3B08A (30 × 316 bytes) and its frames after the background. A bitmap in
   the buffer is a 14-byte `BitMap` header followed by its pixels.
5. Fills the box with the background colour, draws a black window frame around it (section 7.3), and copies the
   background to the screen.
6. Sets `gAnimsRunning`, which starts the animation.

The buffer is a simple bump allocator. In the original nothing checks that a picture fits; the `FIX_BUGS` build adds
the checks (bug 2.7).

### 3.3 Timing: ticks and the speed accumulator

`AnimateScenes` 0x234DA is called from every place where the game waits: the event poll
`GetNextEventHotkeys`, button tracking, "click to continue", resource loading. It does nothing unless more than 5
VBLs (vertical blanks) have passed since its last tick, so it ticks at most every 6 VBLs: 8⅓ times a second on a
50 Hz screen, 10 on a 60 Hz one. On each tick every running group adds its speed to its accumulator; when the
accumulator passes 255, 256 is taken off and the group runs one script step. A group therefore steps
speed / 256 times per tick, never more than once:

| Speed | Steps per tick | Steps per second at 50 Hz |
|---|---|---|
| 250 | 0.98 | 8.1 |
| 100 | 0.39 | 3.3 |
| 30 | 0.12 | 1.0 |

### 3.4 The scripts

`RunAnimScript` 0x2354E reads the group's script until it draws one frame. The script language:

| Text | Meaning |
|---|---|
| `a`–`z` | Draw frame (letter & 31) − 1 (`a` = the group's first frame) and end the step |
| digits N | Repeat the next item N times: a frame stays for N steps, a `( … )` group is played N times |
| `( x \| y \| z )` | Pick one alternative at random |
| `:N` inside an alternative | Give that alternative the weight N (default 1) |
| `\|` or `)` reached | The chosen alternative ends; repeat the group if a count is pending, else continue after `)` |
| `>` / `<` | Scroll the frame one pixel right / left inside its box (with wrap-around) |
| `_` / `^` | Scroll the frame one pixel down / up |
| end of the string | Start again from the beginning |
| anything else | Ignored |

Alternatives can be nested up to 20 levels deep (`repeat[20]` and `pos[20]` in `AnimGroup`); `SkipAnimParens`
0x239EA finds the matching `)`. In the compiled code the cases are three MWC switch tables, searched linearly:
`gAnimCmdTable` 0x31F38 (the commands), `gAnimWeightTable` 0x31F08 (summing the weights) and `gAnimPickTable`
0x31F20 (walking to the chosen alternative).

Some scripts from the pictures, with their speeds:

- Governor, group 1, speed 190: `25a(:5a|b15cb)(:15a|5d)`. Frame a for 25 steps; then five times in six frame a
  again, else b, c for 15 steps, b; then fifteen times in sixteen frame a, else d for 5 steps. The result is a man
  who mostly sits still and now and then gestures.
- Question, group 2, speed 100: `(25b|25a)`. Every 25 steps (7.7 s) a coin toss between two poses.
- Merchant ship, waves, speed 50: `a>b>c>d>e>`. Five wave frames, 144 × 14, each step a new frame scrolled one
  more pixel to the right.
- Sun sight, swell, speed 70: `a<a<_a<a<a<a<_a^<`. One frame that drifts left and bobs up and down.
- Tavern, group 0, speed 250: `10a5cd15e5e90e60ed30a5b10c`. A long fixed sequence with long holds (90 steps of
  frame e is 11 s).

### 3.5 Drawing a frame, scrolling, stopping

`DrawAnimFrame` 0x23898 copies the frame to the group's box with `CopyBits`. If the group is scrolled by
(sh, sv), the frame is drawn rotated in four pieces, so that screen pixel (u, v) of the box shows frame pixel
((u + sh) mod width, (v + sv) mod height). That is how a single frame becomes rolling waves or drifting clouds.

When a window is drawn over a picture, `StopAnimsInRect` 0x24146 stops every group whose box overlaps the window
(for good: the group stays stopped until the next picture), so the animation never paints over the window.
`ClearScreen` and the battle screens clear `gAnimsRunning`.

---

## 4. Sprites

### 4.1 The MSpr resource

A sprite is an `MSpr` resource: 72 in `APIRATES.REZ` (the sword fighters and the steering arrows of the fight), 71
in `BPIRATES.REZ` (ships, boats, people, explosions, clouds, the sun-sight gauge, the wind arrow). They have no
palette; the contact sheets [MSpr_APIRATES_sheet.png](../extracted/images/MSpr_APIRATES_sheet.png) and
[MSpr_BPIRATES_sheet.png](../extracted/images/MSpr_BPIRATES_sheet.png) show them in the standard palette, which is
not always the palette they are drawn in.

```
+0   long   baseAddr     (0 in the file; set when loaded)
+4   word   rowBytes     8 per 16 pixels of width
+6   word   left         hotspot x (signed): added to the position
+8   word   top          hotspot y (signed)
+10  word   right        width in pixels
+12  word   bottom       height in pixels
+14         image        height rows of rowBytes: ST interleaved, 4 planes
     then   mask         height rows of rowBytes / 4 bytes: one word per chunk, 1 = draw the image pixel
```

For example `BARQ00` (id 0, the small ship heading north) is 16 × 13 with hotspot (4, −1): 14 + 13 × 8 +
13 × 2 = 144 bytes.

| Ids | Sprites | Used in |
|---|---|---|
| 0–15, 48–63 | `BARQ00`–`0F`, `GALL00`–`0F`: small and large ship, 16 headings | Map, sea battle |
| 16 | `BOAT` | Land battle |
| 17, 22 | `CANNON`, `CANNON_SHADOW`: the ball and its shadow | Sea battle |
| 22–25 | Splash frames | Sea battle |
| 18, 19, 28, 44, 45 | `GAUGE`, `POLE`, `SUN`, `CLOUD0`, `CLOUD1` | Sun sight |
| 20, 21 | `PERSON`, `CHEST` | Treasure-map search |
| 26, 27, 46, 47 | `MEN`: soldiers, pirates | Land battle; 46/47 also the party walking on the map |
| 29–32 | `EXPLODE0`–`3` | Sea and land battles |
| 33, 34 | `CAVALRY0`, `1` | Land battle |
| 36 | `FORT` | Sea battle against a fort, land battle |
| 37–40 | `cld1`–`3`, `stormcld` | Storms on the map |
| 43 | `PTYBOAT` | Other parties on the map |
| 128–159, 160–191 | `YOU00`–`1F`, `HIM00`–`1F`: parts of the two fencers | Sword fight |
| 256 | `compass`: the heading marker | Map, sea battle |
| 257–266 | Small arrows, 256 + steering bits (1 left, 2 right, 4 up, 8 down) | Land battle, walking on the map |
| 513–522 | Large arrows, 512 + steering bits | Sword fight |
| 1100 | `wind`: the "W" wind indicator | Sea battle |

### 4.2 The masked blit

`DrawMaskedBitmap` 0x2FBDC draws an image through its mask at any x into a 160-byte-line bitmap, clipped to a
rectangle. For an x that is not a multiple of 16, every image and mask word is shifted right by x & 15 and filled
from the left with the spill of the word before, so a row covers one screen chunk more than it has source chunks. On
the clipped sides whole 16-pixel chunks are skipped by stepping the source, and the remaining pixels are cut by the
edge masks. In XOR mode the image is drawn inverted where the mask is set.

### 4.3 The sprite library

`sprite.c` keeps 16 `Sprite` records (`gSprites` 0x3DFAE, 78 bytes each: image, mask and save bitmaps, the
rectangles, hotspot, flags, tint). They are drawn into the sprite offscreen bitmap, which holds the screen without
sprites, and only the changed rectangles are copied to the screen:

1. `EraseSprites` 0x201EA copies each drawn sprite's saved background back into the offscreen bitmap.
2. The engine moves the sprites (`SpriteSetPosition` clips each to `gSpriteClip`, default 0, 0, 319, 199, and adds
   the new rectangle to the sprite's *dirty* rectangle).
3. `DrawSprites` 0x204BC saves the offscreen background under every visible sprite, draws the sprites from slot 15
   down to slot 0 (so slot 0 is on top), applies tints and frames, and copies each sprite's dirty rectangle (the
   union of its old and new place) from the offscreen bitmap to the screen. The dirty rectangle then becomes the
   current place.

Nothing waits for the vertical blank before the copy; the engines instead pace themselves with `gVblCount`. A flag
`gSpriteFullCopy` would copy the whole clip area instead, but nothing sets it.

Slots 0–7 have 72-byte save buffers and hold small sprites; slots 8–15 have 512-byte buffers (32 × 32 pixels at
most) and follow the engines' tables `gSpriteX[8]`, `gSpriteY[8]`, `gSpriteFrame[8]`, `gSpriteAttr[8]`.
`AnimateSprites` 0x2072E, called once per engine frame, loads a new `MSpr` when an engine changes the frame number,
places engine sprite i at (gSpriteX − 24, gSpriteY − 50) plus its hotspot (an x or y of 0 hides it), then draws the
sea sparkles and all sprites.

`gSpriteAttr` bits:

| Bit | Meaning |
|---|---|
| 0x01 | Draw in XOR mode |
| 0x08 | Draw a white frame around the sprite, 23 pixels wide (the selected unit in a land battle) |
| 0x30 | Attachment in the small slot i − 8: 0x10 small arrow (256 + steering), 0x20 large arrow (512 + steering), 0x30 the heading marker (256). The source calls them wake, splash and flag. |
| 0x40, 0x80 | Tint 1 / tint 2: recolour the sprite's rectangle after drawing |

The arrows show the direction the player is steering and appear only while a direction is held. The heading marker
sits about 22 pixels from the sprite's centre in the direction of the mouse heading (`gAttachOffsets`, 16
directions); it is the small diamond in front of the ship on the map and in a sea battle. Slot 7 is the sea battle's
wind arrow (`DrawWindIndicator`), placed on the edge of the sea view by wind direction.

The tints depend on the scene (`SetSceneMode`):

| Scene | Tint 1 (0x40) | Tint 2 (0x80) |
|---|---|---|
| Sword fight | colour 6 → 4: the player's white shirt flashes red when hit | colour 10 → 4: the opponent's shirt flashes red |
| Sea battle | colour 3 → 0 on the player's ship | colour 0 → 13 on the enemy ship |
| Map and others | colour 3 → 0 on the player's ship, at sea and at anchor | – |

Which engine slot shows what:

| Engine | Slots (`gSpriteX` index) |
|---|---|
| Map voyage (`mapeng.s`) | 0–3 storm clouds (37–40); 4 the ship (heading / 16, +48 for a large ship); 6 the party ashore (46/47, alternating every two frames); 7, 5, 3 the other parties (43) |
| Sea battle (`seaeng.s`) | 1 player ship, 3 enemy ship or fort; 4/6 player's ball and shadow, then splash in 4 or explosion in 2 on the enemy; 5/7 the enemy's ball and shadow, explosion in 0 |
| Sword fight (`meleeeng.s`) | 0–2 the opponent's three parts (`HIM`), 3–5 the player's (`YOU`) |
| Land battle (`landbtl.c`) | 1–3 the pirate units, 4–7 the defenders, 0 musket fire (explosions) |
| Sun sight (`sunsight.c`) | gauge, pole, sun and clouds |

---

## 5. The map

### 5.1 The 72 tiles

The map is not a bitmap. It is drawn from 72 tiles of 8 × 8 pixels, the resource `Font` 16 "mapfont"
([Font_mapfont_8x8_tiles.png](../extracted/images/Font_mapfont_8x8_tiles.png)), loaded once into `gMapTiles`
0x3A6A6 by `LoadMapData` 0x1F66E. A tile is 32 bytes: 8 rows of 4 bytes, one byte per plane for the 8 pixels.
Tiles are addressed like characters, tile n being character 0x50 + n:

| Characters | Tiles | Contents |
|---|---|---|
| 0x50–0x53 (`P`–`S`) | 0–3 | Town |
| 0x54–0x57 (`T`–`W`) | 4–7 | Land (0x56 woods) |
| 0x58–0x5B | 8–11 | Sea |
| 0x5C–0x5F | 12–15 | Shoals and reefs |
| 0x60–0x6F | 16–31 | The same with a coast edge along the top |
| 0x70–0x7F | 32–47 | The same with a coast edge along the left |
| 0x80–0x97 | 48–71 | Treasure-map border: 4 corners, then 5 variants each of top, bottom, left and right |

`DrawTileString` 0x2C8FC draws a row of tile characters at x (rounded down to a multiple of 8) and line y. Because a
tile is half a chunk, it writes the four plane bytes of each tile row to the even or the odd bytes of the chunk
(`movep.l` in the assembly) and steps 1 or 7 bytes to the next tile. A transparent variant leaves the screen
showing where all four planes of the tile are set (colour 15).

### 5.2 The world data

The Caribbean is a grid of 160 × 200 *map points*, 2 bits each: 0 town, 1 shoals, 2 land, 3 sea. `GetTerrain`
0x19FE8 reads it from two `Data` resources:

```
block = Data4[(y >> 3) * 40 + (x >> 2)]          40 x 25 grid of block numbers, one per 4 x 8 points
bits  = Data3[block * 8 + (y & 7)]               256 blocks of 8 rows; one byte = 4 points, high bits first
terrain(x, y) = (bits >> (6 - 2 * (x & 3))) & 3
```

The data has no towns: `LoadMapData` clears the two bits at each town of the current era. The format and the town
records are in [game_data.md](../extracted/analysis/game_data.md).

One map point is drawn as 4 × 2 tiles, 32 × 16 pixels, so the whole map would be 5,120 × 3,200 pixels. The render
[caribbean_tiles.png](../extracted/images/map/caribbean_tiles.png) (and a quarter-size
[caribbean_tiles_quarter.png](../extracted/images/map/caribbean_tiles_quarter.png)) is drawn with the game's own
tiles and rules; [caribbean_terrain.png](../extracted/images/map/caribbean_terrain.png) shows the raw 2-bit grid, and
`cities_<year>.svg` the towns of each era.

### 5.3 Building and scrolling the view

The screen shows 40 × 25 tiles, kept as characters in `gScreenTiles` 0x3E5AA. `BuildMapView` 0x19DC8 fills it from
a window of 10 × 13 map points (40 × 26 tiles; 25 rows are drawn), and `DrawMapCell` 0x19EA6 turns one point into its
4 × 2 tiles:

- The tile class comes from the terrain: town `P`, shoal `\`, land `T`, sea `X`.
- Each of the 8 tiles adds `rand() % 4` for variety. The MWC random generator is first seeded with
  (2y + 1) × 0x4200 + (2x + 1) × 0x3001, so the same point always gets the same tiles.
- Where water meets non-water, coast tiles are used: if the point above differs, the top row uses the edge tiles
  (class XOR 0x30); if the point to the left differs, the first tile of each row becomes a left-edge tile
  (OR 0x30).

`DrawScreenTiles` 0x19B96 sets the map palette and draws the 25 rows. The map does not scroll smoothly. The voyage
engine (`MapVoyageEngine` 0x2ADBC) keeps the ship's position in fine units (map x × 256, map y × 128; 8 fine units
per pixel). Each frame it checks the ship's screen position; when it leaves x 48–270 or y 26–173, the view jumps.
The new view is centred on the ship, pushed 48 pixels ahead horizontally or 32 vertically when the ship is heading
that way, snapped to whole map points and clamped to the map (point 0–150 across, 0–188 down). Then the engine
erases the sprites, rebuilds and redraws the tiles, copies the screen to the offscreen bitmap and places new
sparkles.

### 5.4 Sea sparkles and water colours

`DrawSeaSparkles` 0x20D98 runs once per sprite frame. On the full map 12 sparkles exist; in the battles (18 tile
rows) 6. A sparkle is placed on a random tile (column 2–36, row 1–23); if the tile is not open sea (0x58–0x5D) it
tries again next frame. It then counts a phase down from 19 and at phases 10, 8, 6, 3, 1 and 0 draws a small star of
1–5 pixels with single-pixel lines, on the screen and in the offscreen bitmap, so the sprite library restores around
it correctly.

On the full map `CycleWaterColors` 0x211C8 also changes colours 5 and 11 every second call, through
`gWaterColorsA` = 006 035 006 333 006 333 and `gWaterColorsB` = 035 006 333 006 035 006. At one sprite frame per
3 VBLs this is a new colour about every 0.12 s. A land battle sets both colours to plain 0x006.

### 5.5 Treasure maps

A treasure map (`DrawScreenTiles` with a piece mask) is the same tile view, drawn into the offscreen bitmap in the
treasure palette: random border tiles along the edges, and for each of the four quarters the player has not found,
an inner border, a black 144 × 88 area and the word for "missing" centred in it. The finished page goes to the
screen with one `CopyScreen`, and the cursor turns into the blue cutlass.

### 5.6 Sprites on the map

The ship is slot 4: frame heading / 16 of the 16 small-ship or large-ship sprites, plus the heading marker. Ashore,
the ship stays where it was moored and slot 6 shows the walking party with a small arrow. The clouds use slots 0 to
the wind strength, which is (|month − 5| + 1) / 2 = 0–3, so there are one to four clouds and the dark storm cloud
(slot 3) appears only in the windiest months; each drifts downwind, the higher slots faster, and re-enters at the
upwind edge of the view when it leaves it. Other parties split off from the player's appear in slots 7, 5 and 3.
The engine converts fine positions to sprite positions with `MapToScreenCoords` 0x2BB42 (x / 8 − view x + 16,
y / 8 − view y + 44).

---

## 6. The battle screens

### 6.1 Sea battle

![Sea battle](../extracted/analysis/images_runtime/rt_bat1.png)

`SeaBattle` 0x1E424 fills `gScreenTiles` with sea tiles and draws them, or for an attack on a fort builds the coast
around the town with `SetupCoastalBattle`. It draws the panel with `DrawSeaBattlePanel` 0x1EA36: a white box from
(0, 147) to (319, 199) with a black window frame, the two ship type names at x 14 and 166, y 168, and three label
lines at y 176, 184 and 192 ("guns, men", damage, guns loaded / sails). The wind line is centred on (160, 160). Sprites
are clipped to 0, 0, 319, 147.

The engine (`SeaBattleStep` 0x298BE) runs one frame per 4 VBLs at least. Its world units are 32 per pixel across and
64 per pixel down, so the sea view is squashed 2:1 like the map. A ship that leaves the view (x outside 32–312, y
outside 52–178 for the player) re-centres the view on the midpoint of the two ships. The ship sprites use 16
headings (rounded: (heading + 8) / 16), the large-ship set for types above 2. A cannonball flies above its shadow at
a height of ||t + 24| − 24| pixels for its timer t (at most range / 128), so it rises and falls, then ends in a
splash or, on a hit, an explosion on the target. The panel's numbers are drawn with `DrawNumberPadded` in opaque
mode at positions computed from the label widths (`gSeaPanelLayout`): guns and men on the second line, and each
ship's speed / 4 next to its name. The damage lines are cleared with `FillRectColor` and redrawn. The rules are in
[sea_battle.md](../extracted/analysis/sea_battle.md); the turning ships in
[galleon_turning.gif](../extracted/images/sea_battle/galleon_turning.gif) and
[sloop_turning.gif](../extracted/images/sea_battle/sloop_turning.gif) are drawn with the game's movement rules.

### 6.2 Sword fight

![Sword fight](../extracted/analysis/images_runtime/rt_mel1.png)

`Melee` 0x2129E draws a two-panel picture (deck, alley or fort) at (11, 24), whose animation is switched off, a title
window centred at the top ("Name vs. Opponent"), and, except for the intro fight, a panel from (24, 148) to
(296, 196) with a green frame: labels at x 36 (y 172, 180, 188) and the two sides' values at x 96 and 192. Sprites are
clipped to the picture.

Each fencer is three sprites from the `YOU` or `HIM` set (head and body, sword arm, legs, positioned from a pose
table), so the 32 sprites per fencer combine into many poses. When a fencer is hit his shirt colour flashes red
through the sprite tint; the opponent's shirt colour is his weapon colour (colour 10). While the player holds a
direction a large arrow sprite shows it. One engine frame lasts 3 × (6 − skill) VBLs, or 3 less outside crew
fights (see [land_and_melee.md](../extracted/analysis/land_and_melee.md)). The moves of the fencing table are
animated in [images/fencing/](../extracted/images/fencing/), for example
[moves_keypad.gif](../extracted/images/fencing/moves_keypad.gif), with every pose in
[poses_player.png](../extracted/images/fencing/poses_player.png).

### 6.3 Land battle

The battlefield is built from map tiles by `SetupCoastalBattle` 0x1CC2A: a view of the coast around the town (a
canned start position chosen by which neighbours are land), all land turned into plain land tiles, 9 to 24 random
clusters of woods and clearings, and the town as a cluster of town tiles whose size grows with the number of
citizens. [images/land_battle/](../extracted/images/land_battle/) has the field of every town that can be attacked
overland, per era, rebuilt the same way, for example
[1560_Havana.png](../extracted/images/land_battle/1560_Havana.png).

The panel is a white box from (0, 155) to (319, 199): "Pirates" at x 72 and "Defenders" at x 168 on y 168, then
the men and muskets (y 176), morale (y 184) and terrain (y 192) lines (`DrawLandBattlePanel` 0x1564C). Units are
sprites in slots 1–7 (soldiers, pirates, cavalry, the fort), the selected unit framed in white and its steering
shown by a small arrow; colour 3 is the defenders' nation colour. A frame lasts at least 15 VBLs.

### 6.4 Sun sight

The sun sight draws the `SUNSIGHT` picture (sky and moving swell) and moves the gauge, pole, sun and cloud sprites
over it, clipped to the picture.

---

## 7. Windows, menus and the mouse cursor

![A town screen with text windows and a menu](../extracted/analysis/images_runtime/rt_gov_buy1.png)

### 7.1 Text windows

Almost all text comes from `CStr` resources and is shown by `DrawTextWindow` 0x1A446 (`window.c`):

1. `WordWrapText` measures the lines (separated by CR, at most 24).
2. The box is the widest line + 20 pixels wide and lines × 8 + 14 high, at (x, y); x = −1 centres it. It is moved
   back inside the screen if it would stick out on the right or at the bottom.
3. Animation groups under the box are stopped, the box is filled with the background colour and framed.
4. Line i is drawn at (10, 14 + 8i) from the box's corner, in colour 9.

Inside the text, `$n` (a digit) changes the pen colour: `$0` returns to the text colour 9, `$3` gives colour 0 (the
screen's light blue, used for Spain), other digits are the colour index itself. `TextWidthNoCodes` skips the codes
when measuring.

### 7.2 Word wrap

The texts are stored with few line breaks, and the game wraps them itself, in place (spaces become CRs). Only text
whose widest line is wider than 190 pixels is wrapped:

- Without menu choices, the whole text is wrapped at `gWrapWidth`, normally 270 pixels. A caller can set a narrower
  width for one window (144 and 192 occur), and every window resets it to 270.
- With menu choices, only the lines above the choices are wrapped, at 1.5 × the widest choice, kept between 116 and
  190 pixels, so the question stays about as wide as its answers.

For each line the wrapper walks forward until the width reaches the limit, then back to the last space.

### 7.3 Frames

`DrawWindowFrameEx` 0x1A8DA draws the frame in one colour: a solid block in each corner (6 × 6 pixels with a 3 × 3
step diagonally inside it), then three outlines next to each other and a fourth after a one-pixel gap. A narrow
variant (used on the retirement screen) draws thinner, stepped outlines. A text window's frame colour is
`gNextFrameStyle` if a caller set it, else random: a number 1–5 with 3 replaced by 1, so blue (1) comes up 40 % of
the time and green (2), red (4) and colour 5 20 % each.

### 7.4 Menus

A menu is a text window whose choice lines start with a space. `TrackMenuChoice` 0x1AC94 follows the mouse: the
row under it (8 pixels high, 16 in the double-row variant) is recoloured from 9 to 4, and back when the mouse leaves;
a click recolours it 4 → 1 and returns the row. Rows whose bit is set in `gDisabledChoices` are drawn in grey
(colour 7) and cannot be picked.

`WaitClickToContinue` 0x1AE1C waits up to 420 VBLs (8.4 s at 50 Hz) for a click. If none comes, it opens a "click to
continue" window, saving the screen under it in the offscreen bitmap, waits for the click and restores the screen.

### 7.5 Buttons and alert boxes

Dialogs (save, load, disk prompts) use push buttons, 32-byte `Button` records (`strbtn.h`): a rectangle, an id,
flags (default, dimmed, hidden) and a title of up to 19 characters. `DrawButton` 0x2791C fills the rectangle, draws
an outline with cut corners and, for the default button, a second frame inside, and centres the title. While the
mouse is held on a button, `TrackButton` 0x27A60 inverts it.

`AlertBox` 0x262CE is a modal box: max(text width, 160) + 20 wide, lines × 8 + 38 high, with the text, one or two
78 × 16 buttons 8 pixels above its bottom edge, and the right button as the default (Return picks it). It saves the
screen under itself into the offscreen bitmap, pauses the animations, keeps the caller's button list, beeps on a
click outside, and restores everything when it closes.

### 7.6 The mouse cursor

The cursor is drawn by the program, not by TOS ([cursors.png](../extracted/images/cursors/cursors.png) shows all
six in order). Each `Cursor` record is 204 bytes: 20 rows of four plane words (a 16 × 20 image), 20 mask words, and
the hotspot. The six are at `gCursors` 0x363D8:

| Index | Cursor | Used |
|---|---|---|
| 0 | Cutlass | The normal pointer (`InitCursor`) |
| 1 | Blue cutlass | On a treasure map |
| 2, 3 | Hourglass, two frames | Game paused (`PauseGame`), except in a sword fight or sun sight |
| 4, 5 | Second hourglass, two frames | Saving and loading; game paused in a sword fight or sun sight |

Drawing happens in the VBL interrupt (`VblMouseHandler` 0x2F28C, in the TOS VBL queue): it counts `gVblCount`, moves
the mouse by the motion of the IKBD packets (or by the arrow keys: 3 pixels across and 2 down per VBL, 1 with
Shift), clamps it to the screen, and if the cursor is shown, restores the old background, saves the new one and
draws the cursor. The save-under buffer holds 2 chunks (32 pixels) of each of the 20 rows, 1 chunk at the left and
right screen edges (`SaveUnderCursor` 0x2F638, `RestoreUnderCursor` 0x2F6E6). `DrawMouseCursor` 0x2F442 shifts each
image and mask row by x & 15 across two chunks and clips at all four screen edges.

`HideCursor` / `ShowCursor` keep a hide level: the first hide erases the cursor, and the cursor reappears only when
the level is back at 0. `ShowCursor` stores the new level only after drawing, so the interrupt never draws over a
half-drawn cursor. `ShieldCursor` 0x2FA8E is the cheaper guard the primitives use: it hides the cursor only if the
area being drawn comes within 16 pixels of the cursor's chunks, and `UnshieldCursor` shows it again.

`SetCursor` to cursor 2 or 4 starts the hourglass animation: every 4 VBLs the interrupt swaps 2 and 3 (or 4 and 5).

On the map and in a sea battle the mouse also steers: `SetCursorFromHeading` 0x2BC44 places the pointer on a circle
of radius 100 pixels around the screen centre (160, 100) in the ship's heading.

---

## 8. The logo and the title screen

`XPIRATES.REZ` holds both start-up pictures (unpacked in
[images/XPIRATES/](../extracted/images/XPIRATES/)):

```
+0x00     long   offset of the compressed block (0x4824)
+0x04     16 palette words of the logo
+0x24     the MPS Labs logo: 192 x 192 pixels, 96 bytes per row, uncompressed
+0x4824   MPS LZW block (30,372 bytes), unpacked:
            16 palette words of the title
            BitMap header (14 bytes) + 32,000 bytes: the title screen, 320 x 200
            BitMap header (14 bytes) + 77 rows of 88 bytes: the credits block, 176 x 77 at (144, 123)
```

**The loader** (`PIRATES.PRG`) blacks out the palette, copies the logo
([XPIRATES_title_192x192.png](../extracted/images/XPIRATES/XPIRATES_title_192x192.png)) to the screen at x 64
(32 bytes into each line), fades it in (section 1.4) and starts PIRATES.DAT.

**The game** shows the title in `ShowTitlePicture` 0x1D630
([XPIRATES_screen_320x200.png](../extracted/images/XPIRATES/XPIRATES_screen_320x200.png)):

1. Reads the compressed block into the offscreen bitmap and unpacks it into a 39,000-byte buffer.
2. Copies the picture into the offscreen bitmap, starts the title tune (see [music.md](music.md)), sets the title
   palette and dissolves the picture onto the screen.
3. Waits 45 VBLs, copies the credits rows right-aligned into the picture (88 bytes at offset 72 of each line from
   line 123), and writes the version "732.02" in the tiny digit glyphs at (290, 197) in colour 7.
4. Dissolves only the credits rectangle onto the screen
   ([XPIRATES_screen_with_patch.png](../extracted/images/XPIRATES/XPIRATES_screen_with_patch.png)).

`InitSystem` then opens the main resource file and dissolves the title away into the light-blue background, as
described in section 1.4. The run-time screenshots
[rt2_title_before_overlay.png](../extracted/analysis/images_runtime/rt2_title_before_overlay.png),
[rt2_title_overlay_dissolving.png](../extracted/analysis/images_runtime/rt2_title_overlay_dissolving.png) and
[rt2_title_after_overlay.png](../extracted/analysis/images_runtime/rt2_title_after_overlay.png) show the three
stages in the emulator.

---

## 9. Where to look

Source (`source/dat/src/`; the assembly modules have C twins of the same name used by the `C_CODE` build):

| File | Contents |
|---|---|
| [qdraw.h](../source/dat/src/qdraw.h), [qdraw.c](../source/dat/src/qdraw.c) | Types, ports, rectangle and pen calls |
| [gfxprim.s](../source/dat/src/gfxprim.s) / [gfxprim.c](../source/dat/src/gfxprim.c) | Lines (with the self-modifying plot code), pixels, fills, inversion, `DrawText`, `CopyBitsLow` |
| [blit.s](../source/dat/src/blit.s) / [blit.c](../source/dat/src/blit.c) | `DissolveCopy`, `DrawMaskedBitmap`, `ReplaceColorInRect`, `CopyScreen`, `FillScreenColor`; the font, edge masks, colour planes, row offsets and plot opcode tables |
| [lzw.s](../source/dat/src/lzw.s) / [lzw.c](../source/dat/src/lzw.c) | The MPS LZW decompressor |
| [picture.c](../source/dat/src/picture.c), [anim.c](../source/dat/src/anim.c) | Scene pictures, PackBits, `PalC`, the animation scripts |
| [sprite.c](../source/dat/src/sprite.c), [sparkle.c](../source/dat/src/sparkle.c) | The sprite library; sea sparkles and water colours |
| [mapview.c](../source/dat/src/mapview.c), [asmutil.s](../source/dat/src/asmutil.s) | The tile map view, treasure maps; `DrawTileString`, `DrawNumberPadded` |
| [mapeng.s](../source/dat/src/mapeng.s), [seaeng.s](../source/dat/src/seaeng.s), [meleeeng.s](../source/dat/src/meleeeng.s) (and their `.c` twins) | The engines that move the sprites |
| [seabtl.c](../source/dat/src/seabtl.c), [melee.c](../source/dat/src/melee.c), [landbtl.c](../source/dat/src/landbtl.c), [voyage.c](../source/dat/src/voyage.c) | Battle screens and panels, the coastal battlefield |
| [window.c](../source/dat/src/window.c), [strbtn.c](../source/dat/src/strbtn.c), [filesel.c](../source/dat/src/filesel.c) | Text windows, word wrap, menus, frames, buttons, `AlertBox` |
| [ikbd.s](../source/dat/src/ikbd.s) / [ikbd.c](../source/dat/src/ikbd.c) | Mouse, VBL handler, cursor drawing, hide levels, `ShieldCursor` |
| [system.c](../source/dat/src/system.c), [main.c](../source/dat/src/main.c), [source/prg/main.c](../source/prg/main.c) | Start-up, title, standard palette; the loader and its logo fade |

Analysis and data:

- [extracted/README.md](../extracted/README.md): the resource formats in short, and the extraction tools
  (`anim.py`, `anim_play.py`, `render_sprites.py`, `render_map.py`, `xpirates.py`).
- [self_modifying_code.md](../extracted/analysis/self_modifying_code.md): the line opcode patching.
- [game_data.md](../extracted/analysis/game_data.md): the world map data and the town records.
- [mwc_library.md](../extracted/analysis/mwc_library.md): per-function notes (search for `RunAnimScript`,
  `AlertBox`, `DrawMaskedBitmap`, `gCursors`).
- [original_game_bugs.md](../extracted/analysis/original_game_bugs.md): bugs 1.9 (`DrawWrappedLines`), 1.10
  (`CopyBitsLow` cursor shield), 2.7 (picture buffer and LZW bounds).
- [sea_battle.md](../extracted/analysis/sea_battle.md), [land_and_melee.md](../extracted/analysis/land_and_melee.md):
  what the battle engines compute.
- [source/dat/modules.md](../source/dat/modules.md): which module holds which address range.
