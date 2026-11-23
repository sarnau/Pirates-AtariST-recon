"""Export the Pirates! (Atari ST) music and sound effects as WAV (and the music as MIDI).

Sound driver (PIRATES.DAT): PlaySound(n) 0x2CBD2 dispatches 24 numbers through the table at
0x2CBFA. Two engines:

1. Note driver, Timer A at 2.4576 MHz / 200 / 204 = 60.24 Hz (0x2CCA2), 3 voices (state at
   0x38086 / 0x380D6 / 0x38126, tick 0x2CDA2). Each voice reads 16-bit words:
     duration, pitch          a note: pitch with bit 15 = MIDI status<<8 | note (PSG period from
                              the 12-tone table 0x321C0, C1 = 3822), positive = raw PSG period,
                              0xFFFF = rest
     FFE0 v       volume       FFDE p s   hardware envelope period / shape (volume 16)
     FFFF d       pitch slide d per tick     FFFE   slide off
     FFFD n s     every n ticks volume += s  FFFC   off
     FFFB n a     every n ticks noise period += a   FFFA  off
     FFBF p       noise period FFDF m     mixer bits for this voice (rotated by voice number)
     FFF8 r       MIDI note-off r ticks before the note ends
     FFF9 0 / n   loop start / jump back n times     FFC0  restart (music loops)   0000  end
   The driver also sends the notes to the MIDI port (0x2E47A).
2. Sample player (0x2E5AE..0x2E684): Timer A at 2.4576 MHz / 4 / count; every sample byte
   selects 3 PSG volumes from the table at 0x322B0 (256 x 3 bytes).

Sound numbers: 0-2, 5, 6 samples; 3, 4, 7, 8, 22, 23 effects; 9-11 driver control (silence,
off, on); 12-21 music. Music for situations comes from the table at 0x37BB6 (category x 4):
1 -> 12 | 2 -> 13 16 18 19 | 3 -> 14 18 20 21 | 4 -> 15 17 15 17 (17 plays while loading).

usage: python3 -I sound.py <extracted dir>   ->  sound/  (WAV, MIDI, sounds.json)
"""
import json, math, os, struct, sys, wave

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
IMG = None
BASE = 0x10000
CLOCK = 2_000_000                 # YM2149 clock on the ST
TICK_HZ = 2457600 / 200 / 204     # 60.235 Hz
RATE = 44100
VOL = [0.0, 0.00999, 0.01445, 0.02105, 0.03070, 0.04555, 0.06450, 0.10736,
       0.12659, 0.20482, 0.29247, 0.37225, 0.49041, 0.63044, 0.80020, 1.0]


def w16(a): return struct.unpack_from('>H', IMG, a - BASE)[0]
def s16(a): return struct.unpack_from('>h', IMG, a - BASE)[0]


# ---------------------------------------------------------------- YM2149 ----------
class YM:
    def __init__(self, rate=RATE):
        self.r = [0] * 16
        self.r[7] = 0x3f
        self.rate = rate
        self.tph = [0.0] * 3; self.tout = [0] * 3
        self.nph = 0.0; self.lfsr = 1; self.nout = 0
        self.eph = 0.0; self.estep = 0; self.ehold = False; self.eatt = 0
        self.shape_written = False

    def write(self, reg, val):
        reg &= 15
        self.r[reg] = val & 0xff
        if reg == 13:
            self.estep = 0; self.ehold = False; self.eph = 0.0
            self.eatt = 15 if val & 4 else 0

    def read(self, reg):
        return self.r[reg & 15]

    def env_level(self):
        s = self.r[13] & 15
        att = 1 if s & 4 else 0
        if self.ehold:
            return self.ehold_level
        lvl = self.estep if att else 15 - self.estep
        return lvl

    def _env_advance(self):
        s = self.r[13] & 15
        self.estep += 1
        if self.estep > 15:
            cont, att, alt, hold = s & 8, s & 4, s & 2, s & 1
            if not cont:
                self.ehold, self.ehold_level = True, 0
            elif hold:
                end = 15 if att else 0
                self.ehold, self.ehold_level = True, (15 - end) if alt else end
            else:
                self.estep = 0
                if alt:
                    self.r[13] ^= 4

    def render(self, n):
        out = []
        r = self.r
        inc_t = [CLOCK / 16 / max(1, ((r[2 * c + 1] & 15) << 8 | r[2 * c]) or 1) / self.rate * 2 for c in range(3)]
        np_ = (r[6] & 31) or 1
        inc_n = CLOCK / 16 / np_ / self.rate
        ep = (r[12] << 8 | r[11]) or 1
        inc_e = CLOCK / 16 / ep / self.rate
        mix = r[7]
        for _ in range(n):
            for c in range(3):
                self.tph[c] += inc_t[c]
                if self.tph[c] >= 1.0:
                    k = int(self.tph[c]); self.tph[c] -= k
                    self.tout[c] ^= (k & 1)
            self.nph += inc_n
            while self.nph >= 1.0:
                self.nph -= 1.0
                bit = (self.lfsr ^ (self.lfsr >> 3)) & 1
                self.lfsr = (self.lfsr >> 1) | (bit << 16)
                self.nout = self.lfsr & 1
            self.eph += inc_e
            while self.eph >= 1.0:
                self.eph -= 1.0
                if not self.ehold:
                    self._env_advance()
            env = None
            acc = 0.0
            for c in range(3):
                t_on = self.tout[c] | ((mix >> c) & 1)
                n_on = self.nout | ((mix >> (c + 3)) & 1)
                if t_on & n_on:
                    v = r[8 + c]
                    if v & 16:
                        if env is None:
                            env = self.env_level()
                        acc += VOL[env]
                    else:
                        acc += VOL[v & 15]
            out.append(acc / 3.0)
        return out


# ---------------------------------------------------------------- note driver ------
class Voice:
    def __init__(self, idx, start):
        self.v = idx
        self.start = self.loop = self.ptr = start
        self.counter = 1
        self.note = 0; self.vel = 0
        self.slide = 0; self.volacc = 0; self.volstep = 0; self.volcnt = 0; self.volint = 0
        self.noiseadd = 0; self.noisecnt = 0; self.noiseint = 0
        self.loopcnt = 0; self.volume = 0; self.art = 0
        self.restarts = 0; self.done = False


class Driver:
    def __init__(self, ym):
        self.ym = ym
        self.voices = []
        self.events = []           # MIDI: (tick, voice, on/off, status, note)
        self.tick_no = 0

    def start(self, idx, addr):
        self.voices = [v for v in self.voices if v.v != idx] + [Voice(idx, addr)]

    def _mixer_off(self, v):
        self.ym.write(7, self.ym.read(7) | (9 << v.v))

    def _commands(self, v):
        ym = self.ym
        while w16(v.ptr) > 0xF000:
            c = w16(v.ptr); v.ptr += 2
            if c == 0xFFFF: v.slide = s16(v.ptr); v.ptr += 2
            elif c == 0xFFFE: v.slide = 0
            elif c == 0xFFFD:
                v.volint = v.volcnt = w16(v.ptr); v.ptr += 2
                v.volstep = v.volacc = s16(v.ptr); v.ptr += 2
            elif c == 0xFFFC: v.volacc = 0
            elif c == 0xFFFB:
                v.noiseint = v.noisecnt = w16(v.ptr); v.ptr += 2
                v.noiseadd = s16(v.ptr); v.ptr += 2
            elif c == 0xFFFA: v.noiseadd = 0
            elif c == 0xFFE0:
                v.volume = w16(v.ptr); v.ptr += 2
                ym.write(8 + v.v, v.volume)
            elif c == 0xFFDE:
                p = w16(v.ptr); v.ptr += 2
                ym.write(11, p & 0xff); ym.write(12, p >> 8)
                ym.write(13, w16(v.ptr)); v.ptr += 2
                v.volume = 16; ym.write(8 + v.v, 16)
            elif c == 0xFFF9:
                n = w16(v.ptr); v.ptr += 2
                if n == 0:
                    v.loop = v.ptr
                elif v.loopcnt == 0:
                    v.loopcnt = n; v.ptr = v.loop
                else:
                    v.loopcnt -= 1
                    if v.loopcnt == 0:
                        v.loop = v.ptr
                    else:
                        v.ptr = v.loop
            elif c == 0xFFC0:
                v.slide = 0; v.volacc = 0; v.noiseadd = 0
                v.ptr = v.start; v.loop = v.ptr
                v.restarts += 1
            elif c == 0xFFBF:
                ym.write(6, w16(v.ptr)); v.ptr += 2
            elif c == 0xFFDF:
                self._mixer_off(v)
                m = w16(v.ptr) & 0xff; v.ptr += 2
                m = ((m << v.v) | (m >> (8 - v.v))) & 0xff
                ym.write(7, ym.read(7) & m)
            elif c == 0xFFF8:
                v.art = w16(v.ptr); v.ptr += 2
            else:
                return                     # unknown command: the driver stops the voice

    def _next_note(self, v):
        ym = self.ym
        if w16(v.ptr) == 0:
            self._stop(v); return
        self._commands(v)
        if w16(v.ptr) > 0xF000:
            self._stop(v); return
        v.counter = w16(v.ptr); v.ptr += 2
        p = w16(v.ptr); v.ptr += 2
        if p == 0xFFFF:                        # rest
            v.volacc = 0
            ym.write(8 + v.v, 0)
            return
        if p & 0x8000:                         # MIDI note
            if v.vel:
                self.events.append((self.tick_no, v.v, 0, v.note >> 8, v.note & 0xff))
            v.note, v.vel = p, 0x40
            self.events.append((self.tick_no, v.v, 1, p >> 8, p & 0xff))
            n = (p & 0xff) - 24
            p = w16(0x321C0 + 2 * n) if 0 <= n < 120 else 0
        p &= 0xfff
        ym.write(2 * v.v, p & 0xff); ym.write(2 * v.v + 1, p >> 8)
        v.volacc = v.volstep
        ym.write(8 + v.v, v.volume)

    def _stop(self, v):
        if v.vel:
            self.events.append((self.tick_no, v.v, 0, v.note >> 8, v.note & 0xff)); v.vel = 0
        self._mixer_off(v)
        self.ym.write(8 + v.v, 0)
        v.counter = 0; v.done = True

    def tick(self):
        ym = self.ym
        for v in self.voices:
            if v.counter == 0:
                continue
            v.counter -= 1
            if v.counter == 0:
                self._next_note(v); continue
            if v.art == v.counter and v.vel:
                self.events.append((self.tick_no, v.v, 0, v.note >> 8, v.note & 0xff)); v.vel = 0
            if v.slide:
                p = ((ym.read(2 * v.v + 1) << 8) | ym.read(2 * v.v)) + v.slide
                ym.write(2 * v.v, p & 0xff); ym.write(2 * v.v + 1, (p >> 8) & 0xff)
            if v.noisecnt or v.noiseint:
                v.noisecnt -= 1
                if v.noisecnt == 0:
                    v.noisecnt = v.noiseint
                    ym.write(6, (ym.read(6) + v.noiseadd) & 31)
            if v.volcnt or v.volint:
                v.volcnt -= 1
                if v.volcnt == 0:
                    v.volcnt = v.volint
                    ym.write(8 + v.v, (ym.read(8 + v.v) + v.volacc) & 15)
        self.tick_no += 1

    def finished(self):
        return all(v.done or v.restarts > 0 for v in self.voices)


def voice_starts(entry):
    """Follow the PlaySound handler at `entry`: lea data,a2 ; bsr/bra start-voice-N."""
    starts, a = [], entry
    targets = {0x2CF00: 0, 0x2CF0C: 1, 0x2CF18: 2, 0x2CE62: 'free'}
    for _ in range(8):
        if w16(a) != 0x45F9:                       # lea abs.l,a2
            break
        data = struct.unpack_from('>I', IMG, a + 2 - BASE)[0]
        op = w16(a + 6)
        if a + 6 in targets:                       # falls straight into a start-voice routine
            starts.append((0 if targets[a + 6] == 'free' else targets[a + 6], data))
            break
        tgt = a + 8 + s16(a + 8)
        starts.append((0 if targets.get(tgt) == 'free' else targets.get(tgt), data))
        a += 10
        if op == 0x6000:                           # bra: last voice
            break
    return starts


def render_driver(starts, max_seconds=240, tail=1.0):
    ym = YM(); drv = Driver(ym)
    for i, d in starts:
        drv.start(i, d)
    pcm = []
    spt = RATE / TICK_HZ; acc = 0.0
    max_ticks = int(max_seconds * TICK_HZ)
    while drv.tick_no < max_ticks:
        drv.tick()
        acc += spt; n = int(acc); acc -= n
        pcm += ym.render(n)
        if drv.finished():
            break
    pcm += ym.render(int(tail * RATE)) if not all(v.done for v in drv.voices) else ym.render(int(0.3 * RATE))
    return pcm, drv


def write_wav(path, pcm, rate=RATE):
    peak = max(1e-9, max(abs(x - 0.5 * 0) for x in pcm))
    mean = sum(pcm) / len(pcm) if pcm else 0
    with wave.open(path, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
        w.writeframes(b''.join(struct.pack('<h', max(-32767, min(32767, int((x - mean) / peak * 30000))))
                               for x in pcm))


def write_midi(path, events, ticks_per_beat=60):
    """One track per voice, 1 MIDI tick = 1 driver tick (tempo set so 60 ticks = 0.996 s)."""
    tempo = int(1_000_000 * ticks_per_beat / TICK_HZ)
    tracks = []
    conductor = b'\x00\xff\x51\x03' + tempo.to_bytes(3, 'big') + b'\x00\xff\x2f\x00'
    tracks.append(conductor)
    for v in range(3):
        ev = sorted([e for e in events if e[1] == v], key=lambda e: (e[0], e[2]))
        if not ev:
            continue
        data, last = bytearray(), 0
        for t, _, on, status, note in ev:
            delta = t - last; last = t
            vb = []
            vb.insert(0, delta & 0x7f); delta >>= 7
            while delta:
                vb.insert(0, 0x80 | (delta & 0x7f)); delta >>= 7
            ch = v                                   # one channel per voice
            data += bytes(vb) + bytes([(0x90 if on else 0x80) | ch, note & 0x7f, 0x60 if on else 0])
        data += b'\x00\xff\x2f\x00'
        tracks.append(bytes(data))
    out = b'MThd' + struct.pack('>IHHH', 6, 1, len(tracks), ticks_per_beat)
    for t in tracks:
        out += b'MTrk' + struct.pack('>I', len(t)) + t
    open(path, 'wb').write(out)


# ---------------------------------------------------------------- samples ----------
SAMPLE_HANDLERS = {0: (0x34225, 0x363C9, 0x0154), 1: (0x34225, 0x363C9, 0x0140),
                   2: (0x33836, 0x363C9, 0x0140), 5: (0x325B0, 0x32F76, 0x0144),
                   6: (0x32F78, 0x33834, 0x0128)}


def render_sample(start, end, timer):
    ctrl, data = timer >> 8, timer & 0xff
    prescale = {1: 4, 2: 10, 3: 16, 4: 50, 5: 64, 6: 100, 7: 200}[ctrl]
    rate = round(2457600 / prescale / data)
    pcm = []
    for a in range(start, end + 1):
        b = IMG[a - BASE]
        t = IMG[0x322B0 - BASE + 3 * b: 0x322B0 - BASE + 3 * b + 3]
        pcm.append(sum(VOL[x & 15] for x in t) / 3)
    return pcm, rate


def main():
    global IMG
    IMG = open(os.path.join(ROOT, 'ghidra_input', 'PIRATES_DAT_base10000.bin'), 'rb').read()
    out = os.path.join(ROOT, 'sound'); os.makedirs(out, exist_ok=True)
    table = [struct.unpack_from('>I', IMG, 0x2CBFA - BASE + 4 * i)[0] for i in range(24)]
    info = []
    for n, entry in enumerate(table):
        if n in SAMPLE_HANDLERS:
            s, e, t = SAMPLE_HANDLERS[n]
            pcm, rate = render_sample(s, e, t)
            name = f'sample_{n:02d}.wav'
            write_wav(os.path.join(out, name), pcm, rate)
            info.append(dict(number=n, kind='sample', file=name, data=f'{s:#x}-{e:#x}', rate=rate,
                             seconds=round(len(pcm) / rate, 2)))
            continue
        starts = voice_starts(entry)
        if not starts:
            info.append(dict(number=n, kind='control', handler=f'{entry:#x}'))
            continue
        kind = 'music' if 12 <= n <= 21 else 'effect'
        pcm, drv = render_driver(starts, max_seconds=300 if kind == 'music' else 20)
        name = f'{kind}_{n:02d}'
        write_wav(os.path.join(out, name + '.wav'), pcm)
        rec = dict(number=n, kind=kind, file=name + '.wav', voices=[f'{v}:{d:#x}' for v, d in starts],
                   seconds=round(len(pcm) / RATE, 1), loops=any(v.restarts for v in drv.voices))
        if kind == 'music' and drv.events:
            write_midi(os.path.join(out, name + '.mid'), drv.events)
            rec['midi'] = name + '.mid'
        info.append(rec)
        print(f'{name}: {rec["seconds"]} s', flush=True)
    json.dump(info, open(os.path.join(out, 'sounds.json'), 'w'), indent=1)
    print('sound:', len([i for i in info if i['kind'] != 'control']), 'files')


if __name__ == '__main__':
    main()
