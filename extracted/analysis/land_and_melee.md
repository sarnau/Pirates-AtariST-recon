# Pirates! (Atari ST) — the sword fight and the land battle engines

Source: `decompiled/PIRATES_DAT.c` and `PIRATES_DAT.lst` (base 0x10000). Constants are as in the code.
Confidence: **[C]** confirmed by the code, **[L]** likely (the mechanism is certain, the meaning is
inferred), **[?]** unknown.

**Scope.** This file covers the structures and the engine mechanics: the engine blocks, registers and frame
layout, the move table, the per-frame order of operations and the unit records. The player-facing rules (what
the weapons, skill and morale do, how a fight is won, the field battle's tactics) are summarised in
`game_rules.md` **3.6** (sword fight) and **3.7** (town attack and field battle); this file is their "full
detail". The sea-battle engine, which shares the conventions of section 0, is in `sea_battle.md`. Original-game
bugs and quirks found here are collected in `original_game_bugs.md`.

Note on the listing: objdump prints word displacements (`a3@(104)`) and immediates in decimal, but
**the 8-bit displacement of indexed modes in hex** (`moveb %a5@(14,%d0:w)` = byte +0x14 = +20; check the
opcode word `1035 0014`). Reading those as decimal gives wrong state-record fields.

Shared globals:

| Address | Ghidra name | Use |
|---|---|---|
| 0x3820C | `gVblCount` | +1 per VBL (VBL queue slot installed at 0x2F8F8, handler 0x2F28C) [C] |
| 0x381B4 | `gSamplePlaying` | set while a digitised sample plays (Timer A at 0x2E5xx). The melee and sea-battle frame waits are skipped while it is set; the land battle always waits [C] |
| 0x3E9BC | `gEngineResult` | result/event byte written by the engines (block +0x8A `resultOfs` = A5 offset 0x6CA0) [C] |
| 0x3E52A | `gMoveHistory_gLandUnits` (typed `LandUnit[8]`) | 16 bytes: the fencing move history. The land battle uses the same area as 8 × 16-byte `LandUnit` records (index 1–7). InitBattleStruct clears 0x80 bytes of it [C] |
| 0x3D776 / 0x3D786 | `gSpriteX[8]` / `gSpriteY[8]` | actor positions, drawn at x − 24, y − 50 (x = 0 hides the actor) [C] |
| 0x3E48E | `gSpriteFrame[8]` | actor image (MSpr id, 0xFF none) [C] |
| 0x3A48E | `gSpriteAttr[8]` | actor attribute bits (1 XOR, 8 frame / selection box, 0x30 attachment kind, 0x40/0x80 tint), cleared after use [C] |
| 0x3A63E | `gMainTables.tileEffect` | = `gMainTables` 0x3A4A4 + 0x19A (the runtime copy of Main+0x19A, zero in the image) [C] |
| 0x37D1C | `gEngineA5Base` | the engine base A5; every `...Ofs` block field is an offset from it [C] |

---------------------------------------------------------------------------------------------------------

## 0. Engine conventions [C]

The fencing, sea-battle and voyage engines (`0x2BC96 MeleeStep`, `0x298BE SeaBattleStep`, `0x2ADBC MapVoyageEngine`)
are written like hand-coded assembly on top of the MWC C frame. The land battle (`0x15CC8 LandBattleStep`) is
**not**: it is an ordinary C function that keeps its block in A5 as a normal register variable.

**Prologue** (same in all three engines):
```
link   A6,#-0x4C
movem.l D6-D7/A3-A5,-(SP)
movea.l (8,A6),A3          ; A3 = block (the engine block, 0xA0 bytes)
move.l SP,(-4,A6)          ; savedSp: SP after the save, for the Exit stub
lea    0x37D1C,A5          ; A5 = gEngineA5Base
lea    (-4,A6),A4          ; A4 = soft expression stack, grows down from fp-4
```
* **A5 base.** Globals are reached as `(ofs,A5,Dn)` with the offsets the block holds (`mainOfs`, `spriteFrameOfs`,
  `moveHistoryOfs`/`unitsOfs`, `resultOfs`, `partyOfs`, `cityOfs`, `moveTableOfs`, …). InitBattleStruct (0x17AAC)
  fills the shared tail (A.1). The decompile shows these as `(&gEngineA5Base)[block->xxxOfs + …]`; Ghidra cannot
  type them as pointers because the block holds 16-bit offsets set at run time.
* **A4 soft stack.** Intermediate values are pushed with `move.w Dn,-(A4)` and popped with `(A4)+`, like an
  expression stack. Its slots are the frame words below fp−4, so they appear in Ghidra as frame locals.
* **Exit.** Every engine leaves through a shared stub (`MeleeStepExit` 0x2C7A2, `SeaBattleStepExit` 0x2ADB0,
  `MapVoyageEngineExit` 0x2BC38) that reloads SP from fp−4, pops D6–D7/A3–A5 and returns from the *engine*. Nested
  code reaches it with `bra`/`jsr`, like a longjmp. The decompile shows the call as a no-return call.
* **bsr helpers** inherit A3/A4/A5 without saving them. In Ghidra they are now custom-storage parameters
  (ApplyEngineA5Context.java; mwc_library.md "Engine registers A4 / A5"):

| Helper | Registers |
|---|---|
| `MeleeInitPositions` 0x2C71A, `MaybeMeleeShiftToPlayer` 0x2C69E, `MaybeMeleeShiftToEnemy` 0x2C6DC | `block @A3`, `ushort *exprSp @A4` |
| `MeleePlayPendingSound` 0x2C76E | `block @A3` only |
| `SeaBattleRecenterOrEscape` 0x2A932, `InitBattleShips` 0x2AAB6 | `battle @A3`, `exprSp @A4`, `byte *a5Base @A5` |
| `SeaBattleDrawStatusNumbers` 0x2AA2E | `battle @A3`, `a5Base @A5` |
| `MapEngineInitPosition` 0x2BA2C, `MapPlaceOtherParties` 0x2BBD0 | `block @A3`, `exprSp @A4`, `a5Base @A5` |
| `MapFindPartyAtPosition` 0x2BB8A | `block @A3`, `a5Base @A5` |
| `MapToScreenCoords` 0x2BB42 | `block @A3`, `exprSp @A4` |
| `SeaBattlePlayPendingSound` 0x2A91C, `MapEngineNearestTown` 0x2BB20 | `block @A3` only |

  The callers pass `&savedSp` / `&exprTop` / `&exprNext` (whatever A4 points at, at that depth) and `&gEngineA5Base`.

**Frame slots** (the A4 stack, names as in Ghidra):

| fp offset | MeleeStep | SeaBattleStep | MapVoyageEngine |
|---|---|---|---|
| −0x4 `byte *` | `savedSp` (A4 at entry) | `savedSp` | `savedSp` |
| −0x6 `ushort` | `exprTop` = exprSp[−1] | `exprTop` | `exprTop` |
| −0x8 `ushort` | `exprNext` = exprSp[−2] | `exprNext` | `exprNext` |
| −0xA `ushort` | `aiDelay` (the 3rd push slot, also used as the AI lag) | `expr3` | `expr3` |
| −0xC `ushort` | `expr4` | `expr4` | – |

No instruction addresses fp−0xA / fp−0xC directly; they are reached only by pushes at depth 3 / 4. The old Ghidra
frame variables at −0x62 / −0x64 were outgoing call-argument pushes below the movem area and have been removed.

**Example: MapToScreenCoords through the soft stack.** The caller pushes the fine map x, then y
(`exprTop = fineX; exprNext = fineY`, so A4 → fineY) and calls `MapToScreenCoords(block, &exprNext)`. The helper
replaces them in place, leaving A4 unchanged:
```
exprSp[0] (was fineY) := screenX = fineX/8 − viewX + 16   (0 if outside 0..360)
exprSp[1] (was fineX) := screenY = fineY/8 − viewY + 44   (0 if outside 0..255)
```
so the caller then reads `gSpriteX[4] = exprNext; gSpriteY[4] = exprTop`. Before the A4 parameter existed, the
decompile showed the inputs as the results (`gSpriteX[4] = fineY`), which was wrong.

---------------------------------------------------------------------------------------------------------

## A. The sword fight

### A.0 Call chain

```
Duel(anim, captain, nation, skill)  0x21254   builds {1, 9, 1, 9, captain, nation, skill, mode=1} -> Melee
Melee(anim, rec)                     0x2129E   CRC tamper check, weapon menu, picture, panel text, MeleeSetup, outcome
MeleeSetup(rec, weapon)              0x21802   builds the 0xA0 engine block on the stack, fills the 16-byte move
                                               history with 5 (no command), loops MeleeStep while result == 4
MeleeStep(block)                     0x2BC96   runs frames until an event (block+0x34 != 0), writes it to gEngineResult
  MeleeInitPositions(block, exprSp)  0x2C71A   (frame 0)
  MaybeMeleeShiftToPlayer/Enemy(block, exprSp)  0x2C69E / 0x2C6DC  move one "balance point"
  MeleePlayPendingSound(block)       0x2C76E
  MeleeStepExit                      0x2C7A2   shared exit (section 0): restores SP from fp-4, returns from MeleeStep
```
MeleeStep follows the engine conventions of section 0 (A3 block, A4 soft stack, A5 = gEngineA5Base).

Record `rec` (12 bytes, words then bytes): `+0 menP, +2 moraleP, +4 menE, +6 moraleE, +8 captain id,
+9 nation (0xFF = named captain), +10 enemy skill, +11 mode`. [C]

In Ghidra this is `struct MeleeRecord` (`ghidra_scripts/ApplyMeleeRecord.java`): `menP`, `moraleP`, `menE`, `moraleE`,
`opponent` (CSt#24 role 0 Guard, 1 Suitor, 2 Mutineer, 3 Enemy captain, 4 Captain — or a `CaptainId` when `nation` is 0xFF),
`nation` (CSt#9 adjective, 5 unknown = not shown, 0xFF named captain), `skill` and `mode` (enum `MeleeMode`: `MELEE_CREW` 0,
`MELEE_DUEL` 1, `MELEE_INTRO` −1), with `short Melee(short anim, MeleeRecord *rec)` (1 won, 0 fled, −1 lost) and
`short MeleeSetup(MeleeRecord *rec, short weapon)`. The callers (`AttackTown`, `Boarding`, `Duel`, `RunIntroScript`) build
it as a local `rec`. The title shows the nation adjective only in crew battles; for a named non-pirate captain the panel
drops the rank word.

Mode (+11, block +0x2E): **0 = crew battle** (boarding, town assault), **1 = one-to-one duel** (`Duel`),
**−1 (0xFF) = intro fight**, set by `CheckQuizAnswer` 0x1F894 (the copy-protection quiz in the intro script,
command `'a'`). In that case there is no weapon menu and no panel, and the fight is 100 men/32 against
20/16 for a right answer, or 10/16 against 200/32 with `gDifficulty = 4` for a wrong one. [C]

### A.1 Engine block (Ghidra struct `MeleeBlock`; MeleeSetup local `block`, 0xA0 bytes, A3 inside MeleeStep)

`InitBattleStruct(block, specialSkill = 1 (fencing), level = rec.skill)` 0x17AAC zeroes the block (0x28 longs), clears
the move history and sets the shared tail. All fields are words. [C]

| Off | Ghidra field | Meaning | Set / used by |
|---|---|---|---|
| +0x02 / +0x04 | `playerX` / `playerY` | player x / y (init 200 / 182) | MeleeInitPositions, movement |
| +0x06 | `playerWeapon` | 0 Rapier, 1 Longsword, 2 Cutlass (menu CStr 160 → CSt#32). 0 in mode −1 | MeleeSetup param 2 |
| +0x08 | `menP` | player men (crew) | rec.menP, written back |
| +0x0A | `playerPoints` | **player balance points** (0–47): 8 + 31·menP·moraleP/(menE·moraleE + menP·moraleP) | MeleeSetup |
| +0x0C | `stateBaseOfs` | A5 offset of state 0 (= `moveTableOfs` + 16; the 16 bytes before it are the joystick table) | MeleeInitPositions |
| +0x0E | `hitFlash` | bit 0 player was hit, bit 1 opponent was hit (cleared after drawing) | hit code |
| +0x10 / +0x14 | `playerPose` / `playerPoseOfs` | pose index (state byte +9) / its A5 offset | draw |
| +0x12 / +0x16 | `playerState` / `playerStateOfs` | **state index / state A5 offset** (`state·0x18 + stateBaseOfs`) | state machine |
| +0x18 | `inputBits` | (bits ^ 0x1F) + 0x60: bit 4 clear = fire held, bit 2 clear = pushing left (forward) | input |
| +0x1A | `command` | current command 1–9 (player, then reused for the AI) | input / AI |
| +0x1E | `scratch` | part offset, sound id | |
| +0x20 | `attack` | attack byte of the state just entered (player, then opponent) | hit code |
| +0x22 | `distance` | playerFrontX − (oppFrontX + 24) | each frame |
| +0x24 | `farFlag` | distance > 48 for the side being processed | movement |
| +0x26 / +0x7C | `playerFrontX` / `oppFrontX` | "front" x (part 2 position, x ∓ dx, before the pose correction) | draw |
| +0x28 | `frameCounter` | 0 = not initialised | |
| +0x2A / +0x2C | `joyY` / `joyX` | −1, 0, 1 from `GetSteeringInput(-1)` | |
| +0x2E | `mode` | `MeleeMode` −1 intro / 0 crew / 1 duel | MeleeSetup |
| +0x34 | `event` | 1 player won, 2 player left the field, 3 player lost, 4 redraw the morale labels | |
| +0x36 | `exhaustedSide` | 1 = opponent out of points/men, 3 = player out of points/men; never cleared | Shift helpers, crew roll |
| +0x38 / +0x3A | `guardP` / `guardE` | **guard masks** (state byte +22; 0 while attacking, 7 after landing a hit) | hit test |
| +0x3C | `aiButtonMode` | 1 − rnd(4) ∈ {1, 0, −1, −2} | MeleeInitPositions |
| +0x3E | `queuedSound` | 0xFF none; 4 SND_SWING, 5 SND_BLOW_PLAYER (the player's hit lands), 6 SND_BLOW_OPPONENT, 7 SND_PARRY, 22/23 crew volleys | |
| +0x40 / +0x42 | `delayedSound1` / `delayedSound2` | delay line, 0 = empty (0 is SND_CANNON_ENEMY, never queued here): sound 5 goes into slot 2 and plays at the end of the same frame, after AnimateSprites has drawn the hit; sound 6 goes into slot 1 and plays one frame later | MeleePlayPendingSound, MeleeStep |
| +0x50 / +0x52 / +0x54 | `textXEnemy` / `textXPlayer` / `textY` | 96, 192, 172 | MeleeSetup |
| +0x68 / +0x6C | `oppX` / `oppY` | opponent x / y (init 141 / 182) | |
| +0x6A / +0x78 | `oppPose` / `oppPoseOfs` | | |
| +0x70 | `menE` | enemy men | rec.menE, written back |
| +0x72 | `enemyPoints` | **enemy balance points** = 47 − playerPoints | |
| +0x74 / +0x76 | `oppState` / `oppStateOfs` | | |
| +0x7E | `enemyWeapon` | crew battle: `(Random() & 1) + 1`, Longsword or Cutlass at random; duel and intro: 0 Rapier. Shown as CSt#32, its colour from `gMeleeWeaponColors` | MeleeSetup |
| +0x80 | `mainOfs` | 0x2788 → Main tables 0x3A4A4 | InitBattleStruct |
| +0x84 | `spriteFrameOfs` | 0x6772 → gSpriteFrame 0x3E48E (slots 0–2 opponent, 3–5 player) | |
| +0x86 | `moveHistoryOfs` | 0x680E → move history 0x3E52A | |
| +0x8A | `resultOfs` | 0x6CA0 → gEngineResult 0x3E9BC | |
| +0x90 / +0x94 / +0x96 | `citiesOfs` / `partyOfs` / `hiddenSitesOfs` | 0x1EB8, 0x02F3, 0x32AA (other engines' pointers, unused here) | |
| +0x92 | `skill` | clamp(rec.skill + gDifficulty − (gSpecialSkill == 1 fencing), 0, 4) | InitBattleStruct |
| +0x9C | `moveTableOfs` | 0x235C → the move table 0x3A078 (`gFencingMoves`, Data 1) | MeleeSetup |

The other bytes (+0x00, +0x1C, +0x30, +0x44, +0x56, +0x6E, +0x7A, +0x82, +0x88, +0x8C, +0x98, +0x9E) are unused and
named `unused…` (mwc_library.md "MeleeBlock: the remaining bytes").

### A.2 The move table and the input

`Data 1` = `gFencingMoves` (layout in `open_data.md` §2). Joystick → command (`MeleeStep` 0x2BCDA):

```
bits = (x>0 ? 8:0) | (x<0 ? 4:0) | (y>0 ? 2:0) | (y<0 ? 1:0) | (fire ? 0x10:0)
cmd  = table[(bits ^ 0x1F) & 15]          ; table = 05 05 05 05 05 07 01 04 05 09 03 06 05 08 02 05
```

So, in the **fencer's own frame** (forward = towards the opponent = screen-left for the player):
`6 forward, 4 back, 2 up, 8 down, 3 up-forward, 9 down-forward, 1 up-back, 7 down-back, 5 none` [C].
(`tools/fencing.py` now uses this mapping: 2/8 are up/down, 1/3 are the *up* diagonals.)

Transition: `n = state[9+cmd]`. If bit 7 is set and the button is held (player: fire; AI: bit 7 of the
replayed code), the next state is `state[19]` instead. `state = n & 0x3F` [C].

State roles (from walking the table; transitions and numbers [C], names [L]: the code has only state numbers and
attack / guard bits, so words like "thrust" or "slash" are our reading of the poses):

| States | Role | guard | attack | x step/frame (+ = forward) |
|---|---|---|---|---|
| 7 ↔ 13 | en garde, middle (no input toggles 7 ↔ 13: the sword bobs) | 2 | – | 0 |
| 0 | high guard (up) | 1 | – | 0 |
| 21 | low guard (down) | 4 | – | 0 |
| 11 → **12** | forward: thrust, middle line | 0 / – | **2** | 4, 8 |
| 1 → 19 → **20** | up-forward: thrust, high line | 0 | **1** | 0, 4, 8 |
| 17 → **18** | down-forward (from 13): thrust, low line | 0 | **4** | 4, 8 |
| 8 → 9 → 10 → **30** | forward + fire: slash, middle line, double | 0 | **0x0A** | 0,0,2,6 |
| 2 → 3 → **5** | up-forward + fire: slash, high, double | 0 | **0x09** | 0,2,6 |
| 14 → 15 → 16 → **31** | down-forward + fire: slash, low, double | 0 | **0x0C** | 0,0,2,6 |
| 22, 23, 24, 25 | back (walking away; alternates with 13/7 → 8 px per 2 frames) | 1, 3, 6, 4 | – | −8 |
| 26–29 → 36/37 | parried-attack recoil (forced) | 0 | – | 4, then −2 |
| 38 → 32 → 33 → 34 | disarmed → falling → down (34 is terminal) | 0 | – | 0 |

The step byte (+20) is "forward" magnitude, with bit 7 = backwards. Player `dx = bit7 ? +(b&0x7F) : −b`,
opponent mirrored (`bit7 ? −(b&0x7F) : +b`) [C]. Thrusts are fast (2 frames, reach − (attack&7)). Slashes
take 3–4 frames, have the double-damage bit 3, and the windup states have guard 0 (open).

### A.3 Frame logic (MeleeStep 0x2BC96), in order [C]

Field names as in A.1. The only true locals are the A4 slots of section 0: `exprTop` (joystick bits, far flag,
x step, the AI's replayed code), `exprNext`, `aiDelay` (fp−0xA) and `expr4`. Frame 0 runs MeleeInitPositions,
clears the delay line, draws the men counts and skips the rest of the frame.

```
frame++
dist = playerFrontX - (oppFrontX + 24)                     ; start: 220 - (121 + 24) = 75
--- player ---
cmd = joystick command (A.2)
if dist > 48 and pushing forward (x<0):  cmd -= 2 ; far = 1    ; 6->4, 3->1, 9->7 = walking poses
state = next(state, cmd, fire)
guardP = state.guard ; atk = state.attack
if atk:
    guardP = 0 ; sound 4
    if (guardE & atk) == 0:                                    ; not blocked by the opponent's guard
        if dist < 36 - 4*weaponP - (atk & 7):                  ; reach
            HIT on opponent: flag, sound 5, guardP = 7, oppX -= 4
            repeat weaponP+2 times: ShiftToPlayer() (twice per step if atk & 8)
            if exhausted == 1: oppState = 38 (disarmed)
    elif dist < 36:                                            ; blocked and in range: parried
        sound 7 ; state = 0x1A + ((atk & 0x0C) >> 2) ; atk = 0
draw the 3 player parts (slots 3-5)
dx = step(state) ; if far: dx -= 8 ; if dist < 17 and dx < 0: dx = 0
playerX += dx ; if playerX > 296: event = 2                   ; walked off the right edge
history[(frame>>1) & 15] = state.code (byte +23)             ; 16 slots = 32 frames
--- opponent (AI) ---
dist recomputed
aiDelay = RandomMod(15 - 3*skill) ; if exhaustedSide == 3: aiDelay &= 1
cmd = history[((frame>>1) - aiDelay) & 15]                    ; aiDelay 0 = the code written just above
if ctrl (+0x3C) == 0: cmd &= 0x7F ; if ctrl > 0: cmd |= 0x80      ; ctrl < 0: keep the recorded button bit
if dist > 48: cmd = 4 ; far = 1
oppState = next(oppState, cmd & 15, cmd & 0x80)
guardE = state.guard ; atk = state.attack
if atk:
    guardE = 0 ; sound 4
    if (guardP & atk) == 0:
        if dist < 28 + 8*(skill > 0) - 4*weaponE - (atk & 7):
            HIT on player: flag, sound 6, guardE = 7, playerX += 4
            repeat weaponE+2 times: ShiftToEnemy() (twice if atk & 8)
            if exhausted == 3: playerState = 38
    elif dist < 36: parried (as above, opponent side)
draw the opponent parts (slots 0-2)
if oppPose < 32:                                               ; not falling
    dx = step ; if oppX < 80: dx = clamp(dx, 0, 99)              ; cannot retreat further
    if far: dx += 8
    oppX += dx
if oppX < 50: event = 1                                        ; opponent driven off the left edge
AnimateSprites ; delayed sounds
if (frame & 15) == 0:
    if mode == 0: crew roll (A.4)
    draw men counts: player +0x08 at (0xC0,0xAC), enemy +0x70 at (0x60,0xAC), 3 digits
if (frame & 31) == 0:
    if playerState == 34: event = 3 ; if oppState == 34: event = 1
wait (A.6)
if event: gEngineResult = event ; return
```

The guard check of the player's attack uses the opponent's guard from the *previous* frame. The
opponent's check uses the player's guard of this frame, which is 7 right after the player has landed a
hit, so both cannot hit each other in the same frame.

### A.4 Points, crew losses, the end [C]

* **Balance points** (+0x0A player, +0x72 enemy, together 47). `MaybeMeleeShiftToPlayer`: if enemy > 0,
  then player += 1 (event 4 every 8th point) and enemy −= 1; if enemy < 1, then `exhausted = 1`. `…ToEnemy`
  is the mirror (sets 3). Hits move `weapon + 2` points (Rapier 2, Longsword 3, Cutlass 4), doubled by
  attack bit 3 (slashes).
* **Crew roll** (mode 0 only, every 16 frames):
  ```
  a = rnd(pointsP * ((menP + 8) >> 2)) ; b = rnd(pointsE * ((menE + 8) >> 2))
  if b < a: menE = clamp(menE - ((menE + menP) >> 6) - 1, 1, 9999) ; sound 23 ; if menE == 1: exhausted = 1 ; ShiftToPlayer()
  else:     menP = clamp(menP - ((menP + menE) >> 6) - 1, 1, 9999) ; sound 22 ; if menP == 1: exhausted = 3 ; ShiftToEnemy()
  ```
* **Morale labels**: on event 4, MeleeSetup redraws `CSt#25[points/8]` (0 Panic, 1 Shaken, 2 Angry,
  3 Firm, 4 Strong, 5 Wild): enemy at (0x60,0xB4), player at (0xC0,0xB4). The **two numbers** at
  (0x60/0xC0, 0xAC) are the **men counts** (enemy left, player right), redrawn every 16 frames. They show
  "1" in a duel. All of this is in the bottom panel; nothing is drawn at the top during the fight.
* **End**: once a side is exhausted, the next hit it takes puts it in state 38 (disarmed) → 32 → 33 → 34,
  and the 32-frame check turns state 34 into event 3 (player down) or 1 (opponent down). The other
  ways out: opponent x < 50 (pushed back by the 4-pixel knockbacks) → 1. Player x > 296 → 2 (fled or
  pushed out).
* `MeleeSetup` returns `2 − event`: **1 won, 0 fled, −1 lost**. It also writes the men left back to
  rec+0 and rec+4.
* `Melee` (mode ≠ −1): if the result is 1, or the mode is 0: −1 → `CapturedByEnemy` 0x216E0 (CStr 302,
  imprisoned) and the result becomes 0. Otherwise, in mode 0, `gCrew −= menP_start − menP_left`. In a
  **duel**, a result of 0 or −1 → CStr 301 "disgraced" and `gFame` (0x3E4AE) = −1. The callers use the
  return value (AttackTown: 0 → gFame −1 and ApplyRepChange(−1); 1 → SackTown).

### A.5 How difficulty works [C]

`skill` (+0x92) is 0–4 (higher = harder): enemy captain level + `gDifficulty` − 1 when the special skill
is fencing.

The rules view of this is in `game_rules.md` 3.6; the engine detail:

* **The AI replay** [C]. The opponent has no move logic of its own. Each frame the player's new state writes its
  byte +23 (low nibble a command 1–9, bit 7 a button) into `history[(frame >> 1) & 15]` (gMoveHistory, 16 slots,
  one per 2 frames, pre-filled with 5 = no command by MeleeSetup). The opponent then reads
  `history[((frame >> 1) − aiDelay) & 15]` with a fresh `aiDelay = RandomMod(15 − 3·skill)` every frame:
  0–14 slots (0–28 frames) at skill 0 and 0–2 slots at skill 4; 0–1 when the player is exhausted. Because the
  delay is drawn anew each frame, the opponent does not play back a clean delayed copy but a jittered sample of
  the last up to 15 slots. `aiButtonMode` then forces bit 7 off (0) or on (> 0), or keeps it (< 0). More than 48
  px apart, the command is overridden with 4. The +23 codes are "answers", not copies (a middle thrust, state 12,
  records 0x83 = up-forward + button) [C for the values; L for the intent, which the table data cannot show].
* There is no random command apart from the delay and the per-fight button mode +0x3C (25 % always
  button, 25 % never, 50 % as recorded).
* Opponent reach +8 when skill ≥ 1.
* Frame period (A.6) is shorter at higher skill.
* Distance > 48 forces command 4 plus an 8-pixel forward step: walking poses alternating with en garde, a
  net 8 px per 2 frames towards the player.

### A.6 Timing [C]

At the end of each frame: `wait until gVblCount >= now + 3 * (6 − skill − (mode != 0))` VBLs, with `now` read
just before the wait. That is 18…6 VBL in a crew battle and 15…3 VBL in a duel or the intro, plus the drawing time
(unlike the sea and land battles, which take `now` at the start of the frame). The wait is
skipped while a digitised sample plays (`0x381B4`). At 50 Hz, a skill-0 crew fight runs at about
2.8 frames/s and a skill-4 duel at up to about 16 frames/s.

### A.7 Weapons [C]

The choice comes from `ShowCStrMenu(0x60,0x90,160)` in `Melee`. It is passed as MeleeSetup param 2 and
kept only in block +0x06 for that one fight, with no persistent global. The enemy weapon is +0x7E: in a crew
battle MeleeSetup sets `(Random() & 1) + 1`, a Longsword or a Cutlass with equal chance; in a duel or the intro
fight it is the Rapier (0). The weapon changes only **reach** (−4 per index) and **damage** (weapon + 2 points
per hit). It does not change speed, states or frame timing.

| Weapon | player reach (thrust/slash: − (atk&7)) | points per hit (×2 slash) |
|---|---|---|
| 0 Rapier | 36 | 2 |
| 1 Longsword | 32 | 3 |
| 2 Cutlass | 28 | 4 |
| enemy, duel / intro (Rapier) | 28, or 36 at skill ≥ 1 | 2 |
| enemy, crew battle, Longsword (50 %) | 24, or 32 at skill ≥ 1 | 3 |
| enemy, crew battle, Cutlass (50 %) | 20, or 28 at skill ≥ 1 | 4 |

Parry range is 36 for everyone.

---------------------------------------------------------------------------------------------------------

## B. The land battle (assault on a town over land)

The rules (setup numbers, combat formulas, AI, end conditions) are summarised in `game_rules.md` 3.7; this part
documents the structures and the engine in full.

### B.0 Call chain [C]

```
AttackTown 0x10FC0   (one stack block, EngineBlockU battle: .sea for the fort battle, .land for the field battle)
  soldiers10 += 10 per silver train / treasure fleet in town (capped 255, written back)
  in port (gPartyLocation == LOC_IN_PORT) and forts: fort sea battle StartSeaBattle(&battle.sea, 1, 0)
      (SeaBattle draws the coast with SetupCoastalBattle(block, 1); see sea_battle.md); 0 → return
  by land: if gCrew <= soldiers10*15 and forts != 0 and soldiers10 > 9:
      SetupCoastalBattle(&battle.land, 0) 0x1CC2A ; r = LandBattle(&battle.land) 0x152B4
      r == 0: AddLogEntry(0x17 "failed to capture"), gCrew < 2 → CapturedByEnemy, else CheckCrewAndHold; return
  CStr 318 ("scale the walls…", forts) / 337 ("armed band of citizens", no forts)
  Melee(anim, {gCrew - crewElsewhere, rnd(3)+morale/2+3, soldiers10*10+5, forts+5, opponent 4, nation, skill 0, mode 0})
      crewElsewhere = the fort battle's men not on the flagship, else 0
  0 → gFame -= 1, ApplyRepChange(-1) ;  1 → soldiers10 = (menE_left + 9)/10, SackTown 0x15830, InquireAboutVillains
LandBattle 0x152B4: panel, sprites, loop { LandBattleStep 0x15CC8 ; handle event }
```

`LandBattleStep` is an ordinary C function (section 0): the block is in A5 as a register variable, there is no
soft stack and no Exit stub; it returns when `event` is set. Its locals (ApplyLandVoyageLocals.java):

| Local | Meaning |
|---|---|
| `startVbl` (frame slot `nextVbl` = gVblCount + 15) | frame pacing: the step waits until gVblCount ≥ startVbl + 15 |
| `unitIdx` (register) | unit 1..7; bit 2 set = defender |
| `slot` / `unitPtr` | `&gLandUnits[unitIdx]`, the 16-byte record copied to and from `block->unit` |
| `steer`, `input` | GetSteeringInput(3): −1/0/+1 per axis |
| `lastEnemy` / `enemyEnd` | the last index of the opposing side (`first | 3`) for the target search |
| `savedSpriteAttr[8]` | gSpriteAttr kept around the 4 explosion frames (MSpr 29–32) and restored after each |

### B.1 The battlefield (SetupCoastalBattle 0x1CC2A, PlaceRandomTerrainTile 0x1D240) [C]

1. `dx = sign(party.x − town.x)`, `dy = sign(party.y − town.y)`. In land mode only one axis is kept, and a
   vertical approach is turned into a horizontal one (`dx = dy, dy = 0`), so the attack always comes from
   the left or the right.
2. A 4-bit mask is built from the approach side and which of the town's 4 neighbouring map points are
   land (`GetTerrain == 2`). It selects one of 16 **canned coastal locations** `gCoastStartPos` (Main+0x1AA,
   e.g. (97,82), (68,46) …). `BuildMapView((sx + 4dx − 5)·64, (sy + 4dy − 5)·32)` copies the real Caribbean
   coastline of *that* spot into `gScreenTiles` (0x3E5AA, 40 × 25 tile chars, DrawMapCell 4×2 tiles per
   map point). The battlefield's coast shape is therefore a template chosen to match the town's situation,
   not the town's real surroundings. [C]
   The mask bits (SetupCoastalBattle 0x1CC2A, then `GetTerrain(neighbour) == TERRAIN_LAND`), in the frame of the
   (possibly rotated) approach:
   * horizontal approach, or mode 1: approach bits (mode 0 only) 4 for dx > 0, 2 for dx < 0; then land at
     y + 1 → 8, x + 1 → 4, x − 1 → 2, y − 1 → 1;
   * vertical approach turned horizontal (mode 0): 4 / 2 from the new dx (= the old dy); then land at x − 1 → 8,
     y + 1 → 4, y − 1 → 2, x + 1 → 1 (the same neighbours rotated by 90°).
   The approach bits are ORed onto the same bits as the neighbours, so the 16 templates do not separate the two.
3. Every tile `< 'X'` (land/town, not the coast edge tiles `^0x30`) becomes `'T'` (clear).
4. 9–24 (`(rnd & 15) + 8 + 1`) clusters, each of 21 tiles at a random centre (x rnd 40, y 3 + rnd 18).
   Tile = base + (k & 1), with base `'V'` (woods, 2/3) or `'T'` (1/3, giving T/U = clear/swamp
   speckle). `PlaceRandomTerrainTile`: `x = cx + rnd(6) − 3` (clamped 0..39), `y = cy + ((rnd(6) − 3) >> 1)`
   (asr: −2..1), y clamped 0..21 − mode, only on land tiles.
5. The town: centre tile (20 − 16dx, 11 − 8dy), spread `(town+6 >> 2) + 3` (town byte +6, population),
   `spread²/2 + 1` tiles `'P'/'Q'` (buildings).
6. `DrawScreenTiles`. The battle area is the top 0x9B lines (19 tile rows). The panel is below.

**Terrain effect** = `gTileEffect[tileChar & 15]` (Main+0x19A, identical in all eras):

| char & 15 | 0 P | 1 Q | 2 R | 3 S | 4 T | 5 U | 6 V | 7 W | 8–15 (sea, shoal) |
|---|---|---|---|---|---|---|---|---|---|
| effect | 1 | 1 | 1 | 0 | 0 | 2 | 1 | 1 | 3 |

Names (CSt#141): 0 clear, 1 cover, 2 swamp, 3 water. Coast-edge tiles (0x6x) keep their low nibble.

Effects [C]:

* **Speed**: `speed = 2 · (9 / (u + 2))` with `u = effect + 1`, and `u &= 3` for enemy units. That
  gives clear 6, cover 4, swamp 2, water 2 for the player; enemies in water get 8 (the `& 3` turns u = 4
  into 0). Defenders on water are drawn as MSPR_BOAT (LandBattleStep 0x15CC8 picks it when the effect is 3 and bit 2 of the
  unit index is set) [C], so fast boats may be intended; the code cannot tell whether the `& 3` is deliberate [L]; see
  `original_game_bugs.md`. Cavalry gets +4 on clear (10). Units with morale > 16 move ×1.5.
* **Defence**: incoming damage is halved in cover and doubled in water.
* **Concealment**: a unit not in cover gets the "visible" bit 0x80 every frame. Hidden enemy units are
  not drawn. Hidden units of either side cannot be targeted beyond distance 31.

### B.2 Units [C]

Units are `LandUnit` records (16 bytes) in `gMoveHistory_gLandUnits[1..7]` (0x3E52A + 16·i), i = 1–3 player,
4–7 defenders. Each is copied to `block->unit` (+0x68) for processing and back:

| Off (rec / block) | Field | Meaning |
|---|---|---|
| +0 / +0x68 | `x` | 0…0x4FF (1/4 pixel: sprite x = x/4 + 14, tile = x >> 5) |
| +2 / +0x6A | `y` | 0…0x25F (sprite y = y/4 + 40) |
| +4 / +0x6C | `men` | |
| +6 / +0x6E | `flags` | `LandUnitFlags`, below. 0 = dead |
| +8 / +0x70 | `muskets` | musket factor in 1/16 (muskets = men·f/16): pirates 10–15, defenders (gDifficulty+1)·2 + rnd 6, cavalry 0 |
| +0xA / +0x72 | `morale` | 0…79 (start 0x4F). Shown as CSt#25[morale/16] |
| +0xC,+0xE / +0x74,+0x76 | `targetX`, `targetY` | movement target (0 = none) |

`LandUnitFlags` (2-byte enum, ApplyLandUnitFields.java):

| Member | Value | Meaning |
|---|---|---|
| LU_NONE | 0 | dead / empty slot |
| LU_PIRATES | 1 | the player's men (units 1–3) |
| LU_INFANTRY | 2 | defending infantry |
| LU_FORT | 3 | the fort garrison: FORT sprite, always visible, never dies, damage against it / 4 |
| LU_CAVALRY | 4 | unit 4: no muskets, strength × 4, +4 speed on clear ground |
| LU_TYPE_MASK | 7 | bits 0–2 |
| LU_MERGE_MASK | 0x70 | bits 4–6: the unit to merge into on arrival (`garrisonUnit << 4`) |
| LU_VISIBLE | 0x80 | bit 7 |

Where the code tests bit 2 alone, the decompile prints `flags & LU_CAVALRY`; that is exact, since cavalry is the only
type with bit 2 set. The merge-target store `flags & 0x8F` stays hex (bit 3 is not a member).

Setup (SetupCoastalBattle, `param_2 == 0`):

* **Player**, `rem = gCrew`, centre tile (20 + 8dx, 10 + 4dy). Unit 1 = (rem + 1)/2. Unit 2 = the rest,
  or half of it when it is > 100. Unit 3 = what is left. Each is placed at ±2 tiles x / ±1 tile y around
  the centre.
* **Defenders**, `rem = 128·villainPresent(town+10) + 10·soldiers + 5`, units 7 → 4. Each gets rem/2,
  or all of rem if that is < 50 (unit 4 always gets all of it).
  * The first unit placed that has men (unit 7, unless its share is 0) is **LU_FORT, the fort garrison**,
    with half that share, when the town has forts (always the case in AttackTown). Sprite 36 FORT, always visible, never dies, damage against it /4.
  * Unit 4 is **cavalry** (type 4, no muskets).
  * The others are infantry (type 2).
  * All are placed on the first clear tile of a 48-step spiral around the town centre, so they start
    stacked.
* A unit with 0 men is dead.

Block fields of the land engine (`LandBattleBlock`, 0xA0 bytes; fields used by both the setup and the engine carry
both names):

| Off | Ghidra field | Meaning |
|---|---|---|
| +0x00 | `counter` | setup: loop counter for PlaceRandomTerrainTile |
| +0x04 | `selectedUnit_crewLeft` | selected player unit (1–3); setup: crew still to place |
| +0x06 / +0x08 | `tileEffect_defendersLeft` / `speed_fortsLeft` | terrain effect / speed of the unit being processed; setup: defenders / forts left |
| +0x0A | `event` | 1 redraw the player morale, 2 victory, 3 defeat, 4 redraw the enemy morale, 5 redraw the terrain |
| +0x0C / +0x2A | `panelMoraleSel` / `panelMoraleEnemy` | morale of the selected / displayed enemy unit (panel) |
| +0x0E | `frames` | frame counter |
| +0x14 | `targetUnit` | displayed enemy unit (nearest target of the selected unit) |
| +0x16 | `fireLatch` | fire latch |
| +0x18 | `aggressive` | AI "aggressive" flag |
| +0x1E | `scratch` | setup: coast mask × 2 |
| +0x20…+0x26 | `cx`, `cy`, `spread`, `tileBase` | setup: cluster / town centre, spread, tile base |
| +0x28 | `moved` | moved this frame (\|dx\|+\|dy\|; −1 after firing); GetUnitTileEffect result in the setup |
| +0x2C | `queuedSound` | queued shot sound (23 SND_VOLLEY_PIRATES, 22 SND_VOLLEY_DEFENDERS), 0xFF each frame |
| +0x2E | `cityOfs` | gCurrentCity − A5 |
| +0x30 / +0x32 | `garrisonX` / `garrisonY` | garrison position (setup: town map x / y, then centre tile << 5) |
| +0x34 | `explosion_approachDx` | explosion pending; setup: sign(party.x − town.x) |
| +0x36 | `fireButton_approachDy` | fire button; setup: sign(party.y − town.y) |
| +0x3E | `framesSinceShot` | frames since the last shot |
| +0x40 / +0x44 | `tileEffectSel` / `tileEffectEnemy` | terrain effect under the selected / enemy unit |
| +0x42 / +0x46 | `lastTileSel_mode` / `lastTileEnemy` | last tile char under them; setup: the mode parameter |
| +0x48 / +0x4A | `musketsXP` / `musketsXE` | x of the musket numbers (XE = XP + 160) |
| +0x56 | `garrisonUnit` | garrison unit index |
| +0x5A | `scratch2` | scratch |
| +0x5C / +0x5E | `nearestDist` / `nearestUnit` | nearest target distance / index |
| +0x60 / +0x62 | `visPlayers_x` / `enemies_y` | every 16 frames: 54 per visible player unit / per living defender (only the ratio matters); then attacker / target x / y |
| +0x64 | `playerMen_firepower` | every 16 frames: player men (< 2 → defeat); then firepower = strength·muskets/16 |
| +0x66 | `strength` | attacker strength men·morale/80 (cavalry ×4); after a shot the target men |
| +0x68 | `unit` | the LandUnit work copy |
| +0x80… | shared tail | as in A.1; +0x86 is `unitsOfs` (= gLandUnits − A5), +0x92 `skill` (0 here) |

The remaining bytes are unused (mwc_library.md "LandBattleBlock: the remaining bytes").

**Sprites** (LandBattle loads MSpr 16, 26, 27, 46, 47, 36 and 29–34):

* Infantry MEN26, alternating with MEN27 while moving.
* Pirates +20 → MEN46/47.
* Cavalry +7 → CAVALRY0/1 (33/34).
* A defender on water → 16 BOAT.
* The fort → 36 FORT.
* The selected pirate unit gets attribute bit 8.

[C]

**Player control** (each frame):

* Fire on a press edge cycles the selected unit 1 → 2 → 3 (skipping dead ones) and selects it.
* A player unit follows the joystick (`GetSteeringInput(3)`: keys/mouse zone, −1/0/1 per axis) when
  `fire + (unit == selected) − unit.targetX > 0`. That means the selected unit moves alone, and **all**
  units move together while fire is held, unless they are routing (B.3).
* Joystick step: `x += speed·jx/2`, `y += speed·jy/2`.
* A unit that leaves 0…0x4FF / 0…0x25F is removed.

**Automatic movement** (all defenders, routing pirates; `targetX > 0`):

* Heading = `Atan2(tx − x, ty − y)/2 + 8 − 16·(i & 1)` (256 = full circle: ±11° veer for odd/even units).
* Move `sin/cos·speed/2`.
* On arrival (|dx|+|dy| < 16) the target is cleared. If merge bits are set, the unit's men are added to
  that unit and this unit disappears (defenders falling back into the garrison).

**Enemy AI** (evaluated in the unit's combat slot, B.3; d = distance to the nearest visible pirate unit):

```
c = cavalry ? 2 : 1
if 2*target.men < (cavalry ? 2*men : men):  c = -1                 ; much stronger → charge
if not cavalry: fire = ((men*f>>4) * morale) / 65 ; if target in cover: fire /= 2
                if fire < target.firepower: c = 2
if not aggressive: c = 99                       ; aggressive (every 64 frames) = enemyUnitsAlive > visiblePlayerUnits/2
if (d >> 6) > c:  target = nearest pirate position     ; advance
elif (d >> 6) == c: target = none                       ; hold and fire
else: target = garrison position, merge into garrison   ; fall back into the town
```

Infantry therefore tries to stand 64–127 units (2–4 tiles) from the pirates and fires. Units closer than
that, or outnumbered, fall back to the fort. The fort itself never moves. [C for the distances (`d >> 6` against c = 1 gives the 64–127 band) and the fort
(in its slot a defender's `targetX` is cleared, and an LU_FORT unit only records its position as the garrison
position and skips the AI and the rout, LandBattleStep 0x15CC8); the tactical intent behind it is our reading [L]]

### B.3 Combat, morale, rout, victory [C]

Each unit fires once every 16 frames, in its own slot (`(frame & 15) == 2·i`):

```
strength  = men * morale / 80 ; if cavalry: strength *= 4
firepower = strength * f >> 4                                   ; cavalry: 0
target    = nearest live opposing unit by d = max(|dx|,|dy|) + min(|dx|,|dy|)/2,
            hidden (bit 7 clear) units only if d <= 31
fire if d < 128 and (d < 32 or the unit did not move by joystick this frame)
    (AI-moved units always may fire)
    sound 23 (pirates) / 22 (defenders); explosion (MSpr 29–32) at the target; frames-since-shot = 0
    if d < 32: d = 31 ; power = strength                         ; melee: full strength
    else:      power = firepower                                 ; musketry
    p = power * 32 ; target in cover: p /= 2 ; target in water: p *= 2
    if target is the fort: p /= 4 ; if d < 32: event = 2        ; a pirate unit reaching the fort wins
    r = rnd((p + 16) / d)                                       ; 0 if the quotient is 0
    target.men -= r/2 + 1                                       ; clamp 0..999
    target.morale -= r*128 / target.men                         ; clamp 0..255 (0 if no men)
                                    ; p = power*32 and r*128 are 16-bit (lsl.w): they wrap for power ≥ 1024 / r ≥ 256
    if target.morale == 0: target.men -= target.men / 8          ; desertion
    if target.men == 0 and not fort: target dead
rout: if own morale < 16 and d < 100 and not fort:
          target = 2*pos - enemyPos, merge bits cleared          ; run straight away (pirates lose control)
morale recovery: in slot (frame & 31) == i: morale += 3 (max 79), visible bit cleared
```

Every 16 frames:

* No live defender unit → **event 2** (victory).
* Pirate men total < 2 → **event 3** (defeat).
* Every 64 frames: more than 999 frames without any shot → **event 3** ("Your men are scattered and
  exhausted", CStr 317).

When `LandBattleStep` returns with an event ≥ 2:

* `gCrew = Σ pirate men` (at least 1).
* `town.soldiers (+5) = Σ defender men / 10`.

`LandBattle` (0x152B4):

* Event 2 → returns 1. Event 3 → CStr 317 (if gCrew > 1) and returns 0.
* Either way `gAlert` (0x3A4A0) += frames / 99.
* Events 1/4/5 redraw the panel (CSt#25 morale, CSt#141 terrain) and continue.

After a win, the sword fight with the commander follows (B.0). Its enemy side is the *remaining*
soldiers·10 + 5.

### B.4 Timing [C]

* One step = `startVbl + 15`, with startVbl read at the start of the step and a busy-wait at its end, so a step
  lasts at least 15 VBL (the drawing time is included): 0.3 s at 50 Hz, about 3.3 steps/s. There is no
  `gSamplePlaying` bypass here.
* Each unit fires every 16 steps (about 4.8 s).
* Morale +3 every 32 steps.
* The idle-defeat limit of 1000 steps is about 5 minutes without combat.
* Movement on clear ground: 3 units = 0.75 px per step; 4 units = 1 px with morale > 16 (speed 9, `9·1/2`).

---------------------------------------------------------------------------------------------------------

## Names (status)

The names this file once suggested are now applied in Ghidra:

| Address | Ghidra name | Note |
|---|---|---|
| 0x2C7A2 | `MeleeStepExit` | the shared exit stub of MeleeStep (section 0) |
| 0x17AAC | `InitBattleStruct` | kept; shared by the melee, land, sea and sailing engines |
| 0x1D302 | `GetUnitTileEffect` | also used for land units (+0x68/+0x6A → +0x28) |
| 0x3A078 | `gFencingMoves` | move table (`FencingMoveTable`, ApplyFencingMoves.java) |
| 0x3E52A | `gMoveHistory_gLandUnits` | dual use, typed `LandUnit[8]` |
| 0x3E9BC / 0x3820C / 0x381B4 | `gEngineResult` / `gVblCount` / `gSamplePlaying` | |
| 0x3D776 / 0x3D786 / 0x3E48E / 0x3A48E | `gSpriteX` / `gSpriteY` / `gSpriteFrame` / `gSpriteAttr` | |
| tools/fencing.py | NAMES | 1 up_back, 2 up, 3 up_forward, 7 down_back, 8 down, 9 down_forward (y < 0 → index 14 → command 2) |
