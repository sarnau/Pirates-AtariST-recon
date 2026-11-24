# The music of Pirates! (Atari ST)

Pirates! has ten short tunes, sound ids 12 to 21. This document says where each one plays, how long it is and how
it is built, explains the data format of the tunes note by note, works out the tuning of the note table from the
ST's 2 MHz sound chip clock, and describes how the same tunes reach a MIDI synthesiser. The driver that plays them
(the 60 Hz tick, the channel records, the full command list, the hardware) is in [sound.md](sound.md). The game
situations are described in [game.md](game.md).

## Contents

1. [The ten tunes at a glance](#1-the-ten-tunes-at-a-glance)
2. [Where each tune plays](#2-where-each-tune-plays)
3. [Tune 17: the start-up loop and MakeTune17PlayOnce](#3-tune-17-the-start-up-loop-and-maketune17playonce)
4. [The tune format](#4-the-tune-format)
5. [Note numbers and the period table](#5-note-numbers-and-the-period-table)
6. [A worked example](#6-a-worked-example)
7. [Timing and tempo](#7-timing-and-tempo)
8. [The tunes on a MIDI synthesiser](#8-the-tunes-on-a-midi-synthesiser)
9. [Listening: the extracted files](#9-listening-the-extracted-files)
10. [Where to look](#10-where-to-look)

Ghidra addresses (image base 0x10000) as everywhere in the repository. The tune data lies in the text segment of
module 41, [sound.s](../source/dat/src/sound.s), from 0x2D328 to 0x2E42F: 4,360 bytes for all ten tunes.

## 1. The ten tunes at a glance

Every tune is a set of independent voices, one per PSG channel, started together by `PlayTuneNN` (0x2D110 …
0x2D214). The note counts are notes actually played, with repeats expanded; "length" is the longest voice. One tick
is 1/60.235 s (16.6 ms).

| Tune | Data | Bytes | Voices | Notes per voice | Length | Commonest note value | Range | Repeats |
|---|---|---|---|---|---|---|---|---|
| 12 | `gTune12_ch0..2` 0x2D328 | 420 | 0, 1, 2 | 38 / 19 / 33 | 720 ticks, 11.95 s | 14 ticks (232 ms) | A2–G5 | – |
| 13 | `gTune13_ch0..2` 0x2D4CC | 308 | 0, 1, 2 | 23 / 8 / 29 | 348 ticks, 5.78 s | 9 ticks (149 ms) | D3–B5 | – |
| 14 | `gTune14_ch0..1` 0x2D600 | 444 | 0, 1 | 58 / 47 | 736 ticks, 12.22 s | 12 ticks (199 ms) | D4–E6 | FFF9 |
| 15 | `gTune15_ch0..2` 0x2D7BC | 400 | 0, 1, 2 | 23 / 29 / 31 | 590 ticks, 9.79 s | 9 ticks (149 ms) | D3–C6 | – |
| 16 | `gTune16_ch0..2` 0x2D94C | 252 | 0, 1, 2 | 14 / 17 / 13 | 424 ticks, 7.04 s | 18 ticks (299 ms) | B2–G6 | – |
| 17 | `gTune17_ch0..2` 0x2DA48 | 340 | 0, 1, 2 | 25 / 25 / 20 | 672 ticks, 11.16 s per pass | 14 ticks (232 ms) | C3–C6 | FFC0 loop, see [section 3](#3-tune-17-the-start-up-loop-and-maketune17playonce) |
| 18 | `gTune18_ch0..2` 0x2DB9C | 1,160 | 0, 1, 2 | 144 / 117 / 78 | 1,712 ticks, 28.42 s | 14 ticks (232 ms) | C2–C7 | FFF9 |
| 19 | `gTune19_ch0..2` 0x2E024 | 412 | 0, 1, 2 | 47 / 15 / 25 | 552 ticks, 9.16 s | 8 and 16 ticks (133 / 266 ms) | A2–B5 | – |
| 20 | `gTune20_ch0..2` 0x2E1C0 | 268 | 0, 1, 2 | 31 / 4 / 15 | 524 ticks, 8.70 s | 8 ticks (133 ms) | G3–F7 | – |
| 21 | `gTune21_ch0..2` 0x2E2CC | 356 | 0, 1, 2 | 57 / 17 / 7 | 700 ticks, 11.62 s | 8 ticks (133 ms) | G2–G5 | FFF9 |

In most tunes channel 0 carries the melody and the last channel the bass. Tune 18 is the exception: its channel 2
is a third, higher voice (E4–C7) that rests for 448 ticks at the start and again in the middle. Tune 14 is the only
two-voice tune; `PlayTune14` starts channels 0 and 1 and leaves channel 2 alone. Tune 18 is by far the longest, more
than twice any other. Tune 20's melody opens with a fast run down from F7 (key 0x65), the highest note in any tune.

The voices of a tune do not all end on the same tick: in tune 12 channel 0 runs 20 ticks longer than the other two,
in tune 20 the spread is 12 ticks. Only tune 17 has exactly the same length (672 ticks) in all three voices, which it
needs to loop in step.

One note in tune 18 looks like a data slip: in channel 0, at tick 1,190, a 7-tick note is E3 (word 0x9034), between
G5 and F5, more than two octaves below everything around it. The game plays it as stored, and so do the extracted
files.

## 2. Where each tune plays

The game never plays a tune id directly. `SelectSound(group, index)` (soundsel.c, module 40) looks the id up in a
4 × 4 table at 0x37BB6 and remembers it; `PlaySelectedSound(group, index)` selects and plays, and
`PlaySelectedSound(TUNE_GROUP_KEEP, -1)` plays the tune selected earlier. Selecting a new tune first stops all sound
(sound 9), once any tune has ever been chosen. The usual pattern is: select, draw the picture and the text window,
then play, so the tune starts with the scene.

| Group | Index 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| 1 `TUNE_GROUP_TITLE` | 12 | 12 | 12 | 12 |
| 2 `TUNE_GROUP_GOOD_NEWS` | 13 | 16 | 18 | 19 |
| 3 `TUNE_GROUP_TREASURE` | 14 | 18 | 20 | 21 |
| 4 `TUNE_GROUP_HONOURS` | 15 | 17 | 15 | 17 |

The calls:

| Situation | Function (file) | Selection | Tune |
|---|---|---|---|
| title picture at start-up | `ShowTitlePicture` (system.c) | (1, 0) | 12 |
| retirement: the final score and your new life | `PiratePointsAndJob` (retire.c) | (1, 0) | 12 |
| loading the game's resources at start-up | `OpenResFile` (openres.c / resprot.s) | (4, 1) | 17, looping |
| promotion by a governor | `Promote` (governor.c) | (4, 1) | 17 |
| marrying the governor's daughter | `GovernorsDaughter` (governor.c) | (4, random 0–1) | 15 or 17 |
| a lost relative found | `SearchForTreasure` (travel.c) | (3, `gLostRelative`) | 14, 18, 20, 21 for the 1st … 4th relative |
| dividing the plunder | `DividePlunder` (town.c) | (2, random 0–7) | good news |
| a town sacked | `SackTown` (landbtl.c) | (2, random 0–7) | good news |
| a ship captured | `CaptureShip` (seabtl.c) | (2, random 0–7) | good news |
| the evil Spaniard beaten in a duel | `CheckEvilSpaniardInTown` (town.c) | (2, random 0–7) | good news |
| buried treasure or the Inca treasure dug up | `SearchForTreasure` (travel.c) | (2, random 0–7) | good news |
| the career's opening story: first text, second text | `RunIntroScript` (newgame.c) | (2, 1), (2, 2) | 16, then 18 |
| the opening story: after its sword fight | `RunIntroScript` (newgame.c) | (2, 2) | 18 |

"Good news" uses an index of 0–7 (`XbiosRandom() & 7`) on a group of four entries, so indexes 4–7 run on into group
3. The eight equally likely results are 13, 16, 18, 19, 14, 18, 20, 21: tune 18 plays with probability 1/4, the other
six with 1/8 each. Tunes 13, 16 and 19 are heard only as good news (and 16 in the opening story); 20 and 21 also
mark the 3rd and 4th relative.

## 3. Tune 17: the start-up loop and MakeTune17PlayOnce

On disk, each of tune 17's three voices ends with the command FFC0 (restart) instead of the end word 0. So tune 17
plays for ever: FFC0 jumps back to the start of the voice and runs its header again. Because all three voices are 672
ticks long, they stay in step pass after pass.

The game uses this once, while it loads. `InitSystem` (system.c) runs:

1. `SoundInit`, then `ShowTitlePicture`, which starts tune 12;
2. `OpenResFile(RES_FILE_A)`. While it preloads resources, it checks before each preloaded resource whether any
   sound is playing (`IsSoundPlaying`). The first time nothing plays, it starts tune 17 once with
   `PlaySelectedSound(4, 1)`. So tune 17 begins when the title tune has finished, and loops until loading is done.
   If loading ends while tune 12 still plays, tune 17 is not heard at all;
3. `StopCurrentSound` (sound 9) stops it, and `MakeTune17PlayOnce` 0x2D312 writes 0 over the three FFC0 words
   (`gTune17_ch0_end` 0x2DABE, `gTune17_ch1_end` 0x2DB36, `gTune17_ch2_end` 0x2DB9A).

From then on tune 17 ends after one pass, and serves as the promotion and wedding fanfare. Nothing writes FFC0 back.
`MakeTune17PlayOnce` is code placed in the middle of the sound data, just before `gTune12_ch0`.

## 4. The tune format

A voice is a list of big-endian 16-bit words: a short header of commands, then (ticks, note) pairs, then a 0. The
full command list is in [sound.md](sound.md#6-the-sound-data-format); the tunes use only a few of them.

**The header.** Every voice of every tune starts with the same four commands, only the numbers differ:

| Words | Meaning | Values in the tunes |
|---|---|---|
| FFF8 t | MIDI note-off t ticks before each note ends | channel 0: 1 or 2; others: 2, sometimes 3 or 4 (tunes 15, 16) |
| FFE0 000A | volume 10 (of 15) at the start of each note | 10 in all tunes |
| FFDF 00FE | mixer: tone on, noise off for this channel | all tunes |
| FFFD p FFFF | volume −1 every p ticks | p = 9; 10 in tune 20; 13 in tune 21's channels 1 and 2 |

So every note is a plucked, decaying square wave: it starts at volume 10 and loses one step (about 3 dB on the
YM2149) every 9 ticks, 150 ms. A 14-tick note ends at volume 8 or 9, a 54-tick note at 4 or 5. The hardware envelope
(FFDE) is never used.

**A note** is two words, `ticks, note`:

- `ticks`: the length in ticks, 3 to 0x1C0 (448) in the tunes. There are no fixed note values: any length can be
  written, and the endings use that (see [section 7](#7-timing-and-tempo)).
- `note` = 0x90kk: high byte 0x90, the MIDI "note on, channel 1" status byte, low byte the MIDI key number kk.
  The driver sends the 3-byte message 0x90 kk 0x40 to the MIDI port and, unless music is switched off with Alt+M,
  plays the key on the PSG with the tone period `gNotePeriods[kk − 0x18]`.
- `note` = 0xFFFF: a rest of `ticks` ticks. The channel's volume is set to 0. Tunes 13–16, 18–21 open some voices
  with a rest so that they enter later.

The driver reads one pair when the previous note's ticks have run out; there is no separate tempo or note-off
event in the data.

**Repeats** use FFF9 n:

- FFF9 0000 marks the start of a repeated section.
- FFF9 n (n ≥ 1) at the end of the section jumps back to the mark, until the section has played n + 1 times. Then
  the position after it becomes the new mark, so the next FFF9 n repeats the part since the previous one.
- Before the first FFF9 0000, the mark is the voice's very start, header included (channels 0 and 1 of tune 18 repeat
  their opening this way).

Tunes 14, 18 and 21 use repeats. Tune 14 plays three short figures twice each; tune 21's first voice has seven FFF9
commands and plays its figures two or three times. In the data, an FFF9 stands where a ticks word would be, between two pairs.

**The end** of a voice is a ticks word of 0: the driver switches the channel off and clears its record. Tune 17's
FFC0 instead restarts the voice ([section 3](#3-tune-17-the-start-up-loop-and-maketune17playonce)).

## 5. Note numbers and the period table

The keys are standard MIDI note numbers: 60 (0x3C) is middle C (C4), 69 (0x45) is A4. The tunes use keys 0x24 to
0x65, C2 to F7.

The PSG needs a tone period instead: frequency = 2,000,000 Hz / (16 × period) = 125,000 / period. The table
`gNotePeriods` (0x321C0, in the shared data of sound.s) holds 96 periods for keys 0x18 to 0x77 (C1 to B8), one
octave per row of 12. Every entry is 125,000 / f truncated to an integer, where f is the equal-tempered frequency
with A4 = 440 Hz: A4 is 125,000 / 440 = 284.09, stored as 284 (0x11C). The C1 entry is 0xEEE = 3,822 (exact value
3,822.3).

Truncating makes every period a little too small, so every note is a little sharp, and more so the higher it is,
because one period step is a larger fraction of a small period. In cents (1/100 of a semitone):

| Octave | C period | A period | A frequency | Error of the octave's notes |
|---|---|---|---|---|
| 1 | 3,822 | 2,272 | 55.02 Hz | +0.0 to +0.7 cents |
| 2 | 1,911 | 1,136 | 110.04 Hz | +0.1 to +1.3 |
| 3 | 955 | 568 | 220.07 Hz | +0.6 to +2.8 |
| 4 | 477 | 284 | 440.14 Hz | +0.6 to +5.7 |
| 5 | 238 | 142 | 880.28 Hz | +0.6 to +9.5 |
| 6 | 119 | 71 | 1,760.56 Hz | +0.6 to +15.7 |
| 7 | 59 | 35 | 3,571.43 Hz | +6.7 to +37.8 |
| 8 | 29 | 17 | 7,352.94 Hz | +7.6 to +92.0 |

Up to octave 6 the A notes stay at +0.6 cents, because 284 halves exactly to 142 and 71. Over the range the tunes
use, the worst note is their highest, F7: period 44, 2,840.9 Hz instead of 2,793.8 Hz, +28.9 cents. In the middle
range (octaves 4 and 5), where the melodies lie, the error is below 10 cents, too little to hear on its own. Rounding
instead of truncating would have halved it. In short: the table is equal temperament at A = 440 Hz, slightly sharp.

After the 96 entries come 24 more words (`gNotePeriodsTail` 0x32280) that repeat values from octave 8 and lower;
nothing reads them. The driver does not check the key range, but no tune leaves the table.

## 6. A worked example

The first voice of tune 12, the title tune, at 0x2D328. Its first 25 words:

```
FFF8 0001   MIDI note-off 1 tick before each note ends
FFE0 000A   volume 10
FFDF 00FE   tone on, noise off (channel 0: mixer bits 0 and 3 set, then bit 0 cleared)
FFFD 0009 FFFF   volume -1 every 9 ticks
001C 904A   note 1
002A 904A   note 2
000E 904A   note 3
000E 904B   note 4
000E 904D   note 5
000E 904F   note 6
000E 904B   note 7
000E 904D   note 8
```

Decoded with the period table:

| Note | Ticks | Duration | Key | Name | Period | PSG frequency | Equal temperament |
|---|---|---|---|---|---|---|---|
| 1 | 0x1C = 28 | 465 ms | 0x4A | D5 | 212 | 589.6 Hz | 587.3 Hz |
| 2 | 0x2A = 42 | 697 ms | 0x4A | D5 | 212 | 589.6 Hz | |
| 3 | 0x0E = 14 | 232 ms | 0x4A | D5 | 212 | 589.6 Hz | |
| 4 | 14 | 232 ms | 0x4B | D♯5 | 200 | 625.0 Hz | 622.3 Hz |
| 5 | 14 | 232 ms | 0x4D | F5 | 178 | 702.2 Hz | 698.5 Hz |
| 6 | 14 | 232 ms | 0x4F | G5 | 159 | 786.2 Hz | 784.0 Hz |
| 7 | 14 | 232 ms | 0x4B | D♯5 | 200 | 625.0 Hz | |
| 8 | 14 | 232 ms | 0x4D | F5 | 178 | 702.2 Hz | |

Taking 14 ticks as an eighth note, this is a quarter, a dotted quarter and six eighths, at about 129 quarter notes per
minute. For note 1 the driver writes period 212 (0x0D4) to registers 0 and 1 and volume 10 to register 8, and queues
the MIDI bytes 90 4A 40. Over the note the volume falls to 9, 8 and 7. When 1 tick is left it queues 90 4A 00 (the
note-off), and on the next tick it reads note 2, which starts again at volume 10. The rest of the tune can be heard
in the extracted files ([section 9](#9-listening-the-extracted-files)).

## 7. Timing and tempo

There is no tempo command. The driver steps every voice once per Timer A tick, 2,457,600 / 200 / 204 = 60.235 times a
second, independent of the 50 or 60 Hz display, and each note says how many ticks it lasts. The tempo is therefore
written into the tick counts. The commonest note values (section 1) give the pulse: 14 ticks (4.3 notes per second)
in tunes 12, 17 and 18, 12 ticks in tune 14, 9 ticks in tunes 13 and 15, 18 in tune 16 and 8 in tunes 19–21.

Because lengths are free numbers, most tunes slow down at the end by stretching their last notes: tune 12's melody
ends 14, 14, 16, 16, 18, 54 ticks, tune 13's 9, 9, 10, 10, 11, 17, 48, tune 21's 9, 9, 11, 11, 13, 21, 96. In some tunes
the lower voices stretch with the melody (tune 13's bass ends 18, 18, 20, 22, 48), in others they keep their pace.

Two things can change the timing in the game. A digitised sample takes over Timer A and stops all sound, so a sea
battle's cannon cuts a tune off; in practice tunes play in calm scenes where no sample fires. And a pause
(`SoundOff`) freezes the voices where they are; `SoundOn` continues them.

## 8. The tunes on a MIDI synthesiser

Every tune note is sent to the ST's MIDI OUT port while it plays on the PSG (the details of the transmit ring are in
[sound.md](sound.md#11-midi-output)):

- All voices play on **MIDI channel 1** (status byte 0x90 in every note word). A synth must be set to receive on
  channel 1 and must play up to three notes at once.
- **Note on** is 0x90, key, velocity 64 (0x40). **Note off** is the same message with velocity 0, sent 1–4 ticks
  (17–66 ms) before the note's end, so repeated notes are re-struck cleanly.
- **No program change** or other set-up is sent. The synth uses whatever sound is selected on it.
- The keys are the standard MIDI numbers the PSG plays, so the synth plays in the same octave and, within a few
  cents, in tune with the ST.
- **Alt+M** toggles `gMusicOn`. Switched off, the PSG rests during tune notes and only the synth is heard; the MIDI
  stream continues. Effects and samples always play on the ST.
- The MIDI bytes go out even when no synth is connected.

Rests send nothing, and the volume decay is not sent: on the synth every note has the same velocity and the synth's
own envelope shapes it.

## 9. Listening: the extracted files

[extracted/sound](../extracted/sound/) has every tune as a WAV and a MIDI file:

| Tune | WAV | MIDI |
|---|---|---|
| 12 | [music_12.wav](../extracted/sound/music_12.wav) | [music_12.mid](../extracted/sound/music_12.mid) |
| 13 | [music_13.wav](../extracted/sound/music_13.wav) | [music_13.mid](../extracted/sound/music_13.mid) |
| 14 | [music_14.wav](../extracted/sound/music_14.wav) | [music_14.mid](../extracted/sound/music_14.mid) |
| 15 | [music_15.wav](../extracted/sound/music_15.wav) | [music_15.mid](../extracted/sound/music_15.mid) |
| 16 | [music_16.wav](../extracted/sound/music_16.wav) | [music_16.mid](../extracted/sound/music_16.mid) |
| 17 | [music_17.wav](../extracted/sound/music_17.wav) | [music_17.mid](../extracted/sound/music_17.mid) |
| 18 | [music_18.wav](../extracted/sound/music_18.wav) | [music_18.mid](../extracted/sound/music_18.mid) |
| 19 | [music_19.wav](../extracted/sound/music_19.wav) | [music_19.mid](../extracted/sound/music_19.mid) |
| 20 | [music_20.wav](../extracted/sound/music_20.wav) | [music_20.mid](../extracted/sound/music_20.mid) |
| 21 | [music_21.wav](../extracted/sound/music_21.wav) | [music_21.mid](../extracted/sound/music_21.mid) |

[sound.py](../extracted/analysis/tools/sound.py) made them from the game image by emulating the note driver and a
YM2149 ([sound.md](sound.md#13-the-extracted-sound-files)):

- The **WAV** files are what the ST's chip plays, at 44.1 kHz mono, normalised. Tune 17 is rendered for one pass.
- The **MIDI** files hold the notes the game sends, with exact timing: format 1, 60 ticks per quarter and a tempo
  of 996,098 µs per quarter, so one MIDI tick is one driver tick. They differ from the game's own MIDI stream in
  two ways: each voice has its own track and its own channel (voice 0 on channel 1, voice 1 on 2, voice 2 on 3), and
  note-ons have velocity 96 with explicit note-off (0x80) messages.

## 10. Where to look

- [source/dat/src/sound.s](../source/dat/src/sound.s): `gTune12_ch0` … `gTune21_ch2`, `PlayTune12` … `PlayTune21`,
  `MakeTune17PlayOnce`, `gNotePeriods`, `gMusicOn`, and the note path of `SoundUpdateChannel` (`ChanReadNote`).
  The same data as C arrays in [sound.c](../source/dat/src/sound.c).
- [source/dat/src/soundsel.c](../source/dat/src/soundsel.c): the tune table and `SelectSound` /
  `PlaySelectedSound`; `TuneGroup` in [pirates.h](../source/dat/src/pirates.h).
- Callers: [system.c](../source/dat/src/system.c), [openres.c](../source/dat/src/openres.c),
  [governor.c](../source/dat/src/governor.c), [travel.c](../source/dat/src/travel.c),
  [town.c](../source/dat/src/town.c), [landbtl.c](../source/dat/src/landbtl.c),
  [seabtl.c](../source/dat/src/seabtl.c), [newgame.c](../source/dat/src/newgame.c),
  [retire.c](../source/dat/src/retire.c), [strbtn.c](../source/dat/src/strbtn.c) (Alt+M).
- [mwc_library.md](../extracted/analysis/mwc_library.md), sections "Tune selection", "MakeTune17PlayOnce",
  "gNotePeriods and its users".
- [sound.md](sound.md): the driver, the hardware, the effects and samples.
