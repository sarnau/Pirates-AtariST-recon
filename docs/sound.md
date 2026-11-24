# Sound in Pirates! (Atari ST)

This document explains how PIRATES.DAT makes sound. It covers the three chips involved (the YM2149 sound chip, the
MFP timer and the MIDI interface), the driver that steps three voices through sound data 60 times a second, the 24
sound numbers the game can play, the sea noise, the digitised samples and the MIDI output to an external
synthesiser. The tunes themselves, their data in detail and their tuning are in [music.md](music.md). How the
program is split into modules is in [code_structure.md](code_structure.md); the game situations that trigger the
sounds are in [game.md](game.md).

## Contents

1. [Overview](#1-overview)
2. [The hardware](#2-the-hardware)
3. [The 24 sound numbers](#3-the-24-sound-numbers)
4. [Install and shutdown](#4-install-and-shutdown)
5. [The 60 Hz tick and the channel records](#5-the-60-hz-tick-and-the-channel-records)
6. [The sound data format](#6-the-sound-data-format)
7. [The sound effects](#7-the-sound-effects)
8. [The sea noise](#8-the-sea-noise)
9. [Stop, off and on: the self-modifying switches](#9-stop-off-and-on-the-self-modifying-switches)
10. [Digitised samples](#10-digitised-samples)
11. [MIDI output](#11-midi-output)
12. [The C version](#12-the-c-version)
13. [The extracted sound files](#13-the-extracted-sound-files)
14. [Where to look](#14-where-to-look)

All addresses are Ghidra addresses (image base 0x10000). The driver is module 41, `sound.s` (0x2CA60–0x2E42F),
and module 42, `mididigi.s` (0x2E430–0x2E685), in [source/dat/src](../source/dat/src/). Module 40, `soundsel.c`,
picks the tune for a scene.

## 1. Overview

The driver has two engines that share the MFP's Timer A:

- a **note driver**: a 60.2 Hz Timer A interrupt steps three voices, one per YM2149 channel, through lists of
  16-bit words (notes and commands). Every tune and every synthesised effect runs on it. Tune notes also go out of
  the MIDI port.
- a **sample player**: while a digitised sample plays, Timer A is reprogrammed to 7.3–15.4 kHz and each interrupt
  writes one sample byte to the chip as three channel volumes. The note driver is silent during that time.

```
 game code                     PlaySound(id)  (sound.s, 0x2CBD2)
   |                             | Supexec(gSoundStartTable[id])
   |                             v
   |        +---------------- starter routine ------------------+
   |        | tune / effect: set up 1-3 channel records         |  sample: PlayDigiSample
   |        | control: stop / off / on                          |  (mididigi.s)
   |        +---------------------------------------------------+
   |                 |                                                  |
   | PlayNoiseBurst  v                                                  v
   +-----------> gSoundChannels[3]  (0x38086, 3 x 80 bytes)     Timer A -> DigiSampleInterrupt
                     |                                          (one byte -> PSG volumes 8, 9, 10)
   Timer A 60.2 Hz -> SoundTimerAInterrupt -> SoundUpdateAll
                     |                       |
                     v                       v
              YM2149 registers         MidiSend3 -> 30-byte ring -> MIDI ACIA (31250 baud)
```

## 2. The hardware

### 2.1 The YM2149 sound chip (PSG)

The ST's sound chip is a Yamaha YM2149, a version of the General Instrument AY-3-8910 "programmable sound generator"
(PSG). It has three square-wave tone channels (A, B, C), one noise generator shared by all three, a mixer, a 4-bit
volume per channel and one hardware envelope. The ST clocks it at 2 MHz. Software selects a register by writing its
number to 0xFF8800 and then writes the value to 0xFF8802; reading 0xFF8800 returns the selected register.
`YMWriteReg` 0x2CAD0 and `YMReadReg` 0x2CAE4 do exactly this with the interrupt mask raised to 7, so that no
interrupt can change the selected register between the two accesses.

| Register | Meaning | How the game uses it |
|---|---|---|
| 0–1, 2–3, 4–5 | 12-bit tone period of channels A, B, C; frequency = 2,000,000 / (16 × period) = 125,000 / period Hz | note pitches from the period table ([music.md](music.md#5-note-numbers-and-the-period-table)), raw periods in the effects, pitch slides |
| 6 | 5-bit noise period; noise rate = 125,000 / period Hz | effects and sea noise (command FFBF), noise steps (FFFB) |
| 7 | mixer: bits 0–2 tone off for A–C, bits 3–5 noise off for A–C (a set bit switches a source off); bits 6–7 set the direction of the chip's I/O ports | command FFDF; always read-modify-write, so bits 6–7 are kept |
| 8, 9, 10 | volume of A, B, C: 0–15, or 16 = follow the hardware envelope | command FFE0, the volume steps, the sample player |
| 11–12, 13 | envelope period and shape | only command FFDE, which no sound data uses |
| 14, 15 | I/O ports A and B (on the ST: floppy drive and side select, printer data) | never touched |

The I/O ports explain two details of `ResetSoundChip` 0x2CA9E: it zeroes registers 13 down to 0 but skips register
7, and then sets only the six sound bits of the mixer (mixer |= 0x3F, all tone and noise off). Clearing the mixer's
port bits or register 14 would disturb the floppy drive.

### 2.2 The MFP 68901 and Timer A

The ST's MFP (multi-function peripheral, a Motorola 68901) has four timers clocked at 2.4576 MHz. Timer A's
interrupt vector is at 0x134; the timer counts down from its data register (TADR, 0xFFFA1F) with a prescaler chosen by
its control register (TACR, 0xFFFA19). The game uses two settings:

| Use | TACR | Prescaler | TADR | Rate |
|---|---|---|---|---|
| note driver tick | 7 | ÷200 | 204 (0xCC) | 2,457,600 / 200 / 204 = 60.235 Hz |
| samples | 1 | ÷4 | 40–84 | 2,457,600 / 4 / TADR = 7,314–15,360 Hz ([section 10](#10-digitised-samples)) |

The ST runs the MFP in "software end of interrupt" mode, so every Timer A handler ends by clearing bit 5 of the
in-service register ISRA (`bclr #5, 0xFFFA0F`) before `rte`. To enable the timer the driver sets bit 5 in IERA
(0xFFFA07) and IMRA (0xFFFA13). The tick is not tied to the 50 Hz display, so tunes play at the same speed on any
monitor.

### 2.3 The MIDI ACIA

The ST has two Motorola 6850 ACIAs (serial interfaces): one for the keyboard, one for the MIDI ports. The MIDI ACIA
has its control/status register at 0xFFFC04 and its data register at 0xFFFC06. The game writes three control values:

| Value | Meaning |
|---|---|
| 0x03 | master reset |
| 0x95 | clock ÷16 (500 kHz / 16 = 31,250 baud, the MIDI rate), 8 data bits, no parity, 1 stop bit, receive interrupt on, transmit interrupt off |
| 0xB5 | the same with the transmit interrupt on |

Both ACIAs share one MFP interrupt. TOS's handler calls the routine in the `midisys` slot of its KBDVECS table
(offset 28, found with XBIOS `Kbdvbase`), and the game puts its own handler there ([section 11](#11-midi-output)).

## 3. The 24 sound numbers

`PlaySound(id)` 0x2CBD2 ignores ids above 23 (so `SND_NONE` = 0xFF, "no sound queued", is harmless). Otherwise it
calls XBIOS `Supexec` on `gSoundStartTable[id]` (0x2CBFA), saving D1–D3/A0–A3. Supexec runs the starter in supervisor
mode, which the ST needs for any access to the PSG, MFP or ACIA registers. The names are the `SoundId` enum in
[pirates.h](../source/dat/src/pirates.h).

| Id | Name | Kind | Starter | Voice(s) | Played by |
|---|---|---|---|---|---|
| 0 | `SND_CANNON_ENEMY` | sample | `PlayCannonSampleLow` 0x2E5CC | – | the enemy fires a broadside (`SeaBattleStep`, seaeng.c) |
| 1 | `SND_CANNON` | sample | `PlayCannonSample` 0x2E5C0 | – | the player fires a broadside (`SeaBattleStep`) |
| 2 | `SND_SHIP_HIT` | sample | `PlayShipHitSample` 0x2E5AE | – | a broadside hits either ship (`SeaBattleStep`) |
| 3 | `SND_SHOT_MISS` | effect | `PlayShotMissSound` 0x2D232 | first free | a broadside misses (`SeaBattleStep`) |
| 4 | `SND_SWING` | effect | `PlaySwingSound` 0x2D246 | 0 | a sword swing (`MeleeStep`, meleeeng.c) |
| 5 | `SND_BLOW_PLAYER` | sample | `PlayBlowPlayerSample` 0x2E5FC | – | the player's blow lands (`MeleeStep`) |
| 6 | `SND_BLOW_OPPONENT` | sample | `PlayBlowOpponentSample` 0x2E5E4 | – | the opponent's blow lands (`MeleeStep`) |
| 7 | `SND_PARRY` | effect | `PlayParrySound` 0x2D23C | 1 | a parry (`MeleeStep`) |
| 8 | `SND_NOISE_BURST` | effect | `ReplayNoiseBurst` 0x2CEE6 | 2, 1, 0 | not called through PlaySound; the sea noise enters here ([section 8](#8-the-sea-noise)) |
| 9 | `SND_STOP_ALL` | control | `StopAllSounds` 0x2CA80 | – | `SoundInit`, `SoundShutdown`, `StopCurrentSound`, the end of a voyage (voyage.c) |
| 10 | `SND_OFF` | control | `SoundOff` 0x2CB32 | – | `PauseGame` (steer.c) |
| 11 | `SND_ON` | control | `SoundOn` 0x2CB9C | – | `PauseGame` on resume |
| 12–21 | `SND_TUNE_TITLE` … `SND_TUNE_21` | music | `PlayTune12` 0x2D110 … `PlayTune21` 0x2D214 | 0, 1, 2 (tune 14: 0, 1) | `PlaySelectedSound`; see [music.md](music.md#2-where-each-tune-plays) |
| 22 | `SND_VOLLEY_DEFENDERS` | effect | `PlayVolleyDefendersSound` 0x2D250 | 2 | land battle: a defender unit fires (`LandBattleStep`, landbtl.c); crew melee: the defenders win a round (`MeleeStep`) |
| 23 | `SND_VOLLEY_PIRATES` | effect | `PlayVolleyPiratesSound` 0x2D25A | 2 | the same for your units and your crew |

The battle engines do not call PlaySound directly from their logic. They store the id in a `queuedSound` field and
play it at a fixed point of the frame (`SeaBattlePlayPendingSound` 0x2A91C, `MeleePlayPendingSound` 0x2C76E). The
melee puts the two blow samples into a two-slot delay line instead: the player's blow plays at the end of the
frame, after the hit is drawn, the opponent's blow one frame later.

## 4. Install and shutdown

`InitSystem` (system.c) calls `SoundInit` 0x2CC5A once; `gSoundInstalled` (0x321BE) guards it. It:

1. runs `SoundSaveConterm` 0x2CD58 under Supexec: saves the TOS console flags byte `conterm` (0x484) in
   `gSavedConterm` and sets key click off (bit 0), key repeat off (bit 1) and the bell on (bit 2). TOS makes the key
   click with the PSG, so a click would probably disturb the driver's registers;
2. clears the channel records (`ClearSoundChannels` 0x2CAF6, 0xF4 bytes from 0x38082);
3. installs the MIDI handler (`MidiInstall` 0x2E4BE);
4. plays sound 9 (stop everything, reset the chip);
5. runs `SoundInstallTimerA` 0x2CCA2 under Supexec: interrupts off, saves vector 0x134 in `gSoundOldTimerA`,
   installs `SoundTimerAInterrupt` 0x2CD42, enables Timer A with TADR 204 / TACR 7, interrupt mask back to 3.

`QuitToDesktop` calls `SoundShutdown` 0x2CCDE, which undoes this in reverse: sound 9, `SoundRemoveTimerA`
(restores the vector, disables and masks Timer A), `SoundRestoreConterm`, then `MidiRemove` (ACIA reset, old
`midisys` handler back).

## 5. The 60 Hz tick and the channel records

`SoundTimerAInterrupt` saves all registers and calls `SoundUpdateAll` 0x2CD7E (Ghidra: `SoundUpdateChannels`).
Its first two words are the switches of [section 9](#9-stop-off-and-on-the-self-modifying-switches); then it calls
`SoundUpdateChannel` 0x2CDA2 for channels 0, 1 and 2 (A0 = record, D3 = channel number).

Each voice has an 80-byte `SoundChannel` record; `gSoundChannels[3]` is at 0x38086 (PSG A, B, C). The layout
(field names from [sound.c](../source/dat/src/sound.c)):

| Offset | Field | Meaning |
|---|---|---|
| +0x00 | `midiNote` | MIDI status byte and key of the current note (0x90kk); bit 15 set while a MIDI note is on |
| +0x02 | `midiVelocity` | 0x4000 for note on (velocity 0x40), 0 for note off; bytes +0..+2 are the 3-byte MIDI message |
| +0x04 | `pitchSlide` | added to the tone period every tick (FFFF) |
| +0x06 | `volStep` | added to the volume every `volStepPeriod` ticks |
| +0x08 | `volStepPerNote` | `volStep` is reloaded from this at every note (rests set `volStep` to 0) |
| +0x0A / +0x0C | `volStepCount` / `volStepPeriod` | the volume-step counter and its reload value (FFFD) |
| +0x0E | `noiseStep` | added to the noise period every `noiseStepPeriod` ticks (FFFB) |
| +0x10 / +0x12 | `noiseStepCount` / `noiseStepPeriod` | counter and reload |
| +0x14 | `loopCount` | FFF9 repeats left |
| +0x16 | `loopStart` | where FFF9 jumps back to |
| +0x1A | `dataPtr` | the next word to read |
| +0x1E | `dataStart` | the start of the data, for FFC0 |
| +0x22 | `volume` | the volume set by FFE0 (16 = envelope); every note starts at this volume |
| +0x24 | `midiOffTime` | when `ticksLeft` reaches this value, the MIDI note-off is sent (FFF8) |
| +0x26 | `ticksLeft` | ticks until the next note; 0 = channel idle |
| +0x28 | – | 40 unused bytes |

One tick of one channel (`SoundUpdateChannel`):

1. If `ticksLeft` is 0 the channel is idle: return.
2. Decrement `ticksLeft`. If it is now 0, read the next note ([section 6](#6-the-sound-data-format)) and return.
3. If `ticksLeft` equals `midiOffTime`: send the MIDI note-off (velocity 0).
4. If `pitchSlide` ≠ 0: tone period += `pitchSlide`.
5. Noise step: count down; at 0 reload, noise period = (noise period + `noiseStep`) & 31.
6. Volume step: count down; at 0 reload, volume = (volume + `volStep`) & 15.

The volume is masked to 4 bits, so a step below 0 would wrap round to 15. A simulation of all ten tunes shows that
none reaches that point.

Starting a sound (`StartChannelSound` 0x2CF3A) only sets `dataStart`, `loopStart` and `dataPtr` to the data and
`ticksLeft` to 1, so the first note is read on the next tick. `StartSoundOnChannel0/1/2` (0x2CF00 / 0x2CF0C /
0x2CF18) pick a fixed channel; `StartSoundOnFreeChannel` 0x2CE62 takes the first idle one and drops the sound if all
three are busy. A new sound simply replaces what the channel was playing. These routines touch only RAM, which is
why `PlayNoiseBurst` can call them without Supexec.

`IsSoundPlaying` 0x2CA60 ORs the three `ticksLeft` words: non-zero while any channel plays.

## 6. The sound data format

A channel's data is a list of big-endian 16-bit words. Words above 0xF000 are commands (`ParseSoundCommands`
0x2CFDA runs them one after another); anything else starts a note, which is a pair of words:

```
  ticks, note
```

- **ticks** (1 … 0xF000) is the length in 60.235 Hz ticks. A ticks word of 0 ends the channel.
- **note** decides what is played:
  - 0xFFFF: a rest. The channel's volume is set to 0 and the volume step to 0.
  - bit 15 set: a MIDI note, status byte in the high byte (always 0x90 in the data), key in the low byte. It is
    always sent to the MIDI port with velocity 0x40. If `gMusicOn` (0x321BC) is −1 the PSG plays it too, with tone
    period `gNotePeriods[key − 0x18]` (no range check); if `gMusicOn` is 0 the PSG channel rests.
  - otherwise: a raw 12-bit tone period for the PSG, nothing goes to MIDI. All effects use this form.

  At every note (not rest) the volume is reset to `volume` and `volStep` to `volStepPerNote`, so each note starts
  loud and decays again.

The commands:

| Command | Arguments | Effect |
|---|---|---|
| FFFF | s | pitch slide: s (signed) is added to the tone period every tick |
| FFFE | – | pitch slide off |
| FFFD | p, s | volume step: every p ticks the volume changes by s (signed); also sets `volStepPerNote` |
| FFFC | – | volume step off for the current note (the next note reloads it) |
| FFFB | p, s | noise step: every p ticks the noise period changes by s |
| FFFA | – | noise step off |
| FFF9 | n | n = 0: mark the loop start here. n > 0: on the first arrival set the loop counter to n and jump back to the loop start; on later arrivals count down, and at 0 go on (and mark the loop start here). So the section plays n + 1 times |
| FFF8 | t | MIDI note-off time: the note-off is sent when `ticksLeft` reaches t, i.e. t ticks before the note ends |
| FFE0 | v | volume v, written to the channel's volume register at once |
| FFDF | m | mixer: this channel's tone and noise off, then mixer &= (m rotated left by the channel number). 0xFE = tone only, 0xF7 = noise only, 0xF6 = both |
| FFDE | p, s | hardware envelope: period p to registers 11–12, shape s to register 13, volume 16. No data uses it |
| FFC0 | – | restart: slide, volume step and noise step off, jump to `dataStart` (the channel loops for ever) |
| FFBF | n | noise period n (register 6) |
| other > 0xF000 | – | unknown: the channel is silenced and cleared |

When a channel ends (ticks word 0, or an unknown command), the driver switches its tone and noise off, sets its
volume to 0 and clears its whole record. It does not send a MIDI note-off there; the tunes have already sent it
`midiOffTime` ticks before the end.

The loop start is initialised to the start of the data, so an FFF9 with n > 0 before any FFF9 0 repeats from the
very beginning, commands included (tune 18 does this). How the tunes use the format is in
[music.md](music.md#4-the-tune-format).

## 7. The sound effects

The six synthesised effects are short records in the text segment (0x2D264–0x2D311): 24 bytes each, the noise
burst three records of 18 bytes. Each is a command header and one note. Decoded:

| Id | Record | Voice | Volume | Mixer | Steps | Noise period | Note | Length |
|---|---|---|---|---|---|---|---|---|
| 3 shot miss | `gSndShotMiss` 0x2D27C | first free | 12 | noise | volume −1 every 9 ticks | 1 | period 0 | 90 ticks (1.49 s) |
| 4 swing | `gSndSwing` 0x2D264 | 0 | 14 | tone + noise | volume −1 every 2 ticks | 1 | period 20 (6,250 Hz) | 18 ticks (0.30 s) |
| 7 parry | `gSndParry` 0x2D294 | 1 | 11 | noise | noise period +10 every tick | 0 | period 0 | 4 ticks (0.07 s) |
| 8 noise burst | `gSndNoiseBurst` 0x2D2AC, three records | 2, 1, 0 | patched | noise | – | patched (0x1F on disk) | period 0 | 30 ticks (0.50 s) |
| 22 defenders' volley | `gSndVolleyDefenders` 0x2D2E2 | 2 | 15 | tone + noise | volume −1 every 4 ticks | 31 | period 0 | 59 ticks (0.98 s) |
| 23 pirates' volley | `gSndVolleyPirates` 0x2D2FA | 2 | 13 | noise | volume −1 every 4 ticks | 26 | period 0 | 50 ticks (0.83 s) |

As an example, `gSndSwing` reads: FFE0 000E (volume 14), FFDF 00F6 (tone and noise on), FFFD 0002 FFFF (volume −1
every 2 ticks), FFBF 0001 (noise period 1), then the pair 0012 0014 (18 ticks at tone period 20), then 0000 (end).
A noise period of 1 gives the brightest hiss the chip can make; the two volleys use the deepest noise (26 and 31).

## 8. The sea noise

While the party sails, `MapVoyageEngine` (mapeng.s, C version mapeng.c) calls `PlayNoiseBurst(noiseLevel)`
0x2CE88 once per frame. It is not a PlaySound id and does not use Supexec. The level runs from 0 (loudest) to 252
(silent):

- At the start of a voyage `noiseLevel` = 252.
- At sea the target is a quarter of `nearestStormDist`, the distance to the nearest storm, capped at 252. The level
  moves towards it by at most 6 per frame, so the rumble swells as a storm approaches.
- Ashore (`onLand`) the level rises by 4 per frame up to 248 and stays at least there, so the noise fades to a
  whisper.

`StartNoiseBurst` 0x2CE9C turns the level into sound by patching the three `gSndNoiseBurst` records:

- **noise period** = max(5, level >> 3): 5 (bright, 25 kHz noise rate) for levels up to 47, up to 31 (dull, 4 kHz)
  at 248–252. It is written into the FFBF argument of all three records (`NoisePeriod0..2`, 0x2D2B6 / 0x2D2C8 /
  0x2D2DA). The 30-tick length stays as it is.
- **volumes** = `gDigiVolumeTable[level]` ([section 10](#10-digitised-samples)), one byte per record, into the FFE0
  arguments (`NoiseVol0..2`, 0x2D2AE / 0x2D2C0 / 0x2D2D2). Level 0 gives volumes 14, 13, 12; level 252 gives 2, 1, 0.

It then falls into `ReplayNoiseBurst`, which starts the three records on channels 2, 1 and 0. Because the engine
restarts the bursts every frame and each lasts 30 ticks, the noise never stops while sailing; the three channels
share the chip's single noise generator, so they add up to one louder noise. `SailVoyage` (voyage.c) sends sound 9
when the engine returns.

## 9. Stop, off and on: the self-modifying switches

The driver switches the tick off and on by patching its own code (see
[self_modifying_code.md](../extracted/analysis/self_modifying_code.md), section 2). The first two words of
`SoundUpdateAll` are normally `nop` (0x4E71); either can become `rts` (0x4E75):

| Word | Becomes rts | Written by |
|---|---|---|
| 0x2CD7E | while a sound is being started, so the interrupt never sees a half-written record | `StartSoundOnChannel0/1/2`, `StartSoundOnFreeChannel` (shared tail 0x2CF20) |
| 0x2CD80 `SoundOffSwitch` | while the sound is off | `SoundOff`, `SoundOn`, `StopAllSounds` |

- **Sound 9, `StopAllSounds`**: switch off, MIDI note-off on all three channels (`AllChannelsMidiNoteOff`
  0x2CB70), `ResetSoundChip` (records cleared, registers 0–13 except 7 zeroed, mixer |= 0x3F), switch on again.
  `StopCurrentSound` in soundsel.c sends it before every new tune once any tune has been chosen.
- **Sound 10, `SoundOff`**: unless already off, switch off, save the volume registers 8–10 in `gSavedVolumes`
  (0x38083), zero them, and send the MIDI note-offs. The channel records stay as they are.
- **Sound 11, `SoundOn`**: unless already on, switch on and restore the three volumes. The tune continues where it
  stopped; held MIDI notes are not sent again.

`PauseGame` (steer.c) uses 10 and 11, so a pause freezes the music. A separate switch is the Alt+M hot key in
`GetNextEventHotkeys` (strbtn.c): it toggles `gMusicOn` between −1 and 0. With 0 the tunes go only to MIDI and the
PSG stays silent for them; effects and samples are unaffected, because they do not use MIDI notes.

## 10. Digitised samples

The game has four recordings, stored as 8-bit bytes in the data segment right after `gDigiVolumeTable`, and plays
them as five sound ids:

| Id | Data | Bytes | `gDigiTimerA` | Rate | Length |
|---|---|---|---|---|---|
| 0 enemy broadside | `gSampleCannon` 0x34225–0x363C9 | 8,613 | 0x154 (TACR 1, TADR 84) | 7,314 Hz | 1.18 s |
| 1 player broadside | `gSampleCannon` | 8,613 | 0x140 (TADR 64) | 9,600 Hz | 0.90 s |
| 2 ship hit | `gSampleShipHit` 0x33836, running on into `gSampleCannon`, to 0x363C9 | 11,156 | 0x140 | 9,600 Hz | 1.16 s |
| 5 player's blow | `gSampleBlowPlayer` 0x325B0–0x32F76 | 2,503 | 0x144 (TADR 68) | 9,035 Hz | 0.28 s |
| 6 opponent's blow | `gSampleBlowOpponent` 0x32F78–0x33834 | 2,237 | 0x128 (TADR 40) | 15,360 Hz | 0.15 s |

The enemy's broadside is the same recording as the player's, played slower, so it sounds deeper and longer. The
ship hit is a 2,543-byte impact followed by the whole cannon sample.

**Starting a sample.** Each starter sets `gDigiTimerA` (high byte TACR, low byte TADR) and the first and last byte,
then calls `PlayDigiSample` 0x2E610. If a sample is already playing, it sets `gDigiPtr` to `gDigiEnd` and waits until
the interrupt has ended it. Then it sets `gSamplePlaying` (0x381B4) to 0xFF and runs `StartDigiTimerA` 0x2E646:
interrupts off, the current Timer A vector (the note driver's) saved in `gDigiOldTimerA`, `DigiSampleInterrupt`
installed, the timer stopped and reloaded from `gDigiTimerA`, and `StopAllSounds` called, so any tune or effect is
cut off and the three volume registers are free.

**Playing.** `DigiSampleInterrupt` 0x2E518 runs once per sample. It takes the next byte b and writes the three bytes
of `gDigiVolumeTable[b]` to volume registers 8, 9 and 10. It does this in two instructions: a `movep.l` of
0x08vv09ww to 0xFF8800 (the register select and data addresses repeat every 4 bytes, so this selects register 8,
writes volume A, selects 9, writes volume B), then a `movep.w` for register 10. All tone and noise sources are off
after `StopAllSounds`, so each channel outputs a constant level set by its volume, and the chip's analogue sum of
the three channels follows the sample.

**The volume table.** `gDigiVolumeTable` (0x322B0, 256 × 3 bytes) maps an 8-bit level to three channel volumes. A
single 4-bit volume gives only 16 steps; three summed channels give many more. The table runs from loud to silent:
entry 0 is (14, 13, 12), entry 128 is (12, 11, 9), entry 192 is (10, 9, 6), entry 255 is (0, 0, 0). It is not
strictly ordered (entries 1–6 are (15, 3, 0), quieter than entry 7), but close. Because 0 is loud, the samples are
stored with inverted polarity, which the ear cannot tell. The sea noise uses the same table for its volumes.

**Ending.** When `gDigiPtr` passes `gDigiEnd`, the interrupt restores the saved vector, reloads TADR 204 / TACR 7
(the 60.2 Hz tick) and clears `gSamplePlaying`. The note driver runs again, with empty channels.

A sample interrupt every 65–137 µs costs much of the 8 MHz CPU. The sea battle and melee engines therefore skip
their frame-rate wait while `gSamplePlaying` is set (seaeng.c, meleeeng.c); see
[sea_battle.md](../extracted/analysis/sea_battle.md) and [land_and_melee.md](../extracted/analysis/land_and_melee.md).

## 11. MIDI output

Every tune note is also a MIDI message, so a synthesiser on the ST's MIDI OUT port plays the music along with the
PSG (or instead of it, after Alt+M). The format and channel use:

- **Messages:** only note-on, 3 bytes: 0x90, key, velocity. The note-on has velocity 0x40 (64). The note-off is the
  same message with velocity 0, sent `midiOffTime` ticks (1–4) before the note's end, which leaves a short gap
  between notes. Rests send nothing.
- **Channel:** status 0x90 is MIDI channel 1. All three voices use it; the synth must play three notes at once on
  one channel.
- **No set-up:** the game sends no program change, controller or all-notes-off message. The synth plays whatever
  sound it is set to. `SoundOff` and `StopAllSounds` send note-offs for the notes still sounding.
- **Input:** received bytes are read and thrown away.

**The transmit ring.** `MidiSend3` 0x2E47A copies the 3 bytes at A0 (the first 3 bytes of the channel record) into
the 30-byte ring `gMidiQueue` (0x38194) at `gMidiQueueTail`, wrapping at 30, and writes ACIA control 0xB5 to switch
the transmit interrupt on. `MidiSysHandler` 0x2E430, the `midisys` routine, checks the ACIA status: if bit 7 (IRQ)
is clear it returns; if bit 1 (transmit register empty) is set it sends `gMidiQueue[gMidiQueueHead]` and advances the
head, or, with the ring empty, writes 0x95 to switch the transmit interrupt off again; otherwise it reads and drops
a received byte. `MidiInstall` 0x2E4BE empties the ring, resets the ACIA (`MidiAciaReset` 0x2E4B0: 0x03, then 0x95)
and puts the handler into KBDVECS; `MidiRemove` 0x2E4FA restores the old one. Because of this, MIDI input through
TOS does not work while the game runs.

`MidiSend3` never compares the tail with the head. With more than 29 bytes pending, the tail would overtake the head
and the queued messages would be lost (bug 2.7 in [original_game_bugs.md](../extracted/analysis/original_game_bugs.md)).
In practice the ring cannot fill: the three voices queue at most 9 bytes per tick, and at 31,250 baud the ACIA sends
about 52 bytes in one 60 Hz tick.

## 12. The C version

With `C_CODE` the build uses [sound.c](../source/dat/src/sound.c), [mididigi.c](../source/dat/src/mididigi.c)
and [sndvec.s](../source/dat/src/sndvec.s) instead of sound.s and mididigi.s (see
[source/README.md](../source/README.md) and [code_structure.md](code_structure.md)). The logic and the data are the
same; the differences are in form:

- The two patched words are the flags `sndStarting` and `sndOff`. The sound data, including the words that
  `StartNoiseBurst` and `MakeTune17PlayOnce` patch, is a set of C arrays generated from sound.s.
- The register-argument entries take C arguments; the PSG is reached through `YMSET` / `YMGET` macros.
- `sndvec.s` keeps what C cannot express: the two Timer A entries `SndTimerAIntr` and `SndDigiIntr`, which end in
  `rte` after clearing the in-service bit, and two helpers to read and set the status register.
- With `FIX_BUGS`, `MidiSend3` drops a message that does not fit into the ring whole.

The C build was checked against the assembly by logging the YM register writes of all 24 sounds per Timer A tick and
the MIDI bytes; they were identical except where timing decides where a sample is cut off by the next one.

## 13. The extracted sound files

[extracted/sound](../extracted/sound/) holds one file per sound id, and
[sounds.json](../extracted/sound/sounds.json) lists them all (kind, data addresses, voices, rate, length, loop flag).
They were made by [sound.py](../extracted/analysis/tools/sound.py) (run by `extract_all.py`, see
[extracted/README.md](../extracted/README.md)). The script reads the game image, emulates the note driver tick by
tick and a YM2149 at 44.1 kHz, and writes 16-bit mono WAV files normalised to their peak:

| Files | Contents |
|---|---|
| [sample_00.wav](../extracted/sound/sample_00.wav), [sample_01.wav](../extracted/sound/sample_01.wav), [sample_02.wav](../extracted/sound/sample_02.wav), [sample_05.wav](../extracted/sound/sample_05.wav), [sample_06.wav](../extracted/sound/sample_06.wav) | the five sample ids at their own rates, each byte converted through `gDigiVolumeTable` and a YM volume curve |
| [effect_03.wav](../extracted/sound/effect_03.wav), [effect_04.wav](../extracted/sound/effect_04.wav), [effect_07.wav](../extracted/sound/effect_07.wav), [effect_08.wav](../extracted/sound/effect_08.wav), [effect_22.wav](../extracted/sound/effect_22.wav), [effect_23.wav](../extracted/sound/effect_23.wav) | the six effects; effect 8 is the noise burst as stored on disk (level as in the unpatched records) |
| `music_12.wav` … `music_21.wav`, `music_12.mid` … `music_21.mid` | the ten tunes, see [music.md](music.md#9-listening-the-extracted-files) |

The WAV files include up to a second of silence or release after the last note, so their lengths in sounds.json are
a little longer than the driver times given here.

## 14. Where to look

- [source/dat/src/sound.s](../source/dat/src/sound.s): the driver, effects, tunes, `gNotePeriods`, `gMusicOn`.
- [source/dat/src/mididigi.s](../source/dat/src/mididigi.s): MIDI ring and handler, sample player, `gDigiVolumeTable`,
  the four samples.
- [source/dat/src/sound.c](../source/dat/src/sound.c), [mididigi.c](../source/dat/src/mididigi.c),
  [sndvec.s](../source/dat/src/sndvec.s): the C version.
- [source/dat/src/soundsel.c](../source/dat/src/soundsel.c): tune selection; `SoundId` and `TuneGroup` in
  [pirates.h](../source/dat/src/pirates.h).
- Callers: [seaeng.c](../source/dat/src/seaeng.c), [meleeeng.c](../source/dat/src/meleeeng.c),
  [landbtl.c](../source/dat/src/landbtl.c), [mapeng.c](../source/dat/src/mapeng.c) (sea noise),
  [steer.c](../source/dat/src/steer.c) (pause), [strbtn.c](../source/dat/src/strbtn.c) (Alt+M),
  [system.c](../source/dat/src/system.c) (install, shutdown).
- [mwc_library.md](../extracted/analysis/mwc_library.md), sections "PSG / MIDI sound driver", "Tune selection",
  "MakeTune17PlayOnce", "gNotePeriods and its users", "gDigiVolumeTable and its users".
- [self_modifying_code.md](../extracted/analysis/self_modifying_code.md) section 2, and
  [original_game_bugs.md](../extracted/analysis/original_game_bugs.md) bug 2.7.
- [music.md](music.md): the tunes.
