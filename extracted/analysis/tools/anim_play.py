"""Play Pirates! 'Anim' scenes the way the game does and save them as animated GIFs.

Port of the scene player in PIRATES.DAT:
  tick (0x234DA): runs when the VBL counter (50 Hz) has advanced more than 5, i.e. every
       6 frames = 8 1/3 Hz = 12 centiseconds. Each group adds its speed (header +0x0A) to an
       accumulator; when it exceeds 255, 256 is subtracted and the group takes one step.
  step (0x2354E): interprets the group's script (the 'name' string) until a frame is drawn:
       a..z     draw frame (c & 31) - 1 and end the step
       N        (decimal) repeat the next element N times
       ( | )    choose one alternative at random; ':N' inside an alternative gives it weight N
                (at ')' or '|' the group ends, or repeats if it had a count)
       > <      scroll the frame right / left by one pixel (wrapping)   _ ^  scroll down / up
       end      restart at the beginning
  draw (0x23898): the frame is copied over its rectangle; with scroll (sx, sy) the pixel at
       (u, v) is frame[(v + sy) % h][(u + sx) % w].
Random choices use a seeded generator (the game uses XBIOS Random), so output is reproducible.

usage: python3 -I anim_play.py <Anim resource dir> <out dir> [seconds, default 12] [scale, default 2]
"""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim, gifio, mpslzw, pngio

TICK_CS = 12                               # 6 VBLs at 50 Hz


def palc_groups(palc_path):
    """PalC (LoadPalC 0x24206): two groups of {colour index, 5 alternative ST colours}."""
    if not palc_path or not os.path.exists(palc_path):
        return []
    b = open(palc_path, 'rb').read(); o = 0; groups = []
    for _ in range(2):
        n = int.from_bytes(b[o:o + 2], 'big'); o += 2
        groups.append([[int.from_bytes(b[o + 2 * k:o + 2 * k + 2], 'big') for k in range(6)]
                       for o in range(o, o + 12 * n, 12)])
        o += 12 * n
    return groups


def apply_palc(palette_words, groups, variants):
    """Set the colours of each PalC group to variant 1..5 (the game picks at random when 0)."""
    pal = list(palette_words)
    for g, v in zip(groups, variants):
        for e in g:
            pal[e[0]] = e[v] & 0x777
    return pal


def find_palc(resdir, key):
    d = os.path.join(os.path.dirname(resdir), 'PalC')
    if os.path.isdir(d):
        for f in os.listdir(d):
            if f[:4] == key[:4] and f.endswith('.bin'):
                return os.path.join(d, f)
    return None


class Group:
    def __init__(self, g, frames, rng):
        self.x, self.y, self.w, self.h, self.speed = g['x'], g['y'], g['w'], g['h'], g['field_0a']
        self.script = g['name'].encode('mac_roman') + b'\0'
        self.frames, self.rng = frames, rng
        self.acc = 0
        self.sx = self.sy = 0
        self.depth = 0
        self.rep = [0] * 20
        self.pos = [0] * 20
        self.rep[0] = 1                    # as ParseAnimGroupHeader: first step starts at 0
        self.frame = None

    def _number(self, p):
        n = 0
        while p < len(self.script) and 48 <= self.script[p] <= 57:
            n = n * 10 + self.script[p] - 48; p += 1
        return n, p

    def _skip_group(self, p):              # 0x239EA: p just after '(' -> just after matching ')'
        level = 1
        while level > 0 and p < len(self.script):
            c = self.script[p]
            if c == 40: level += 1
            elif c == 41: level -= 1
            p += 1
        return p

    def step(self):
        s = self.script
        d = self.depth
        if self.rep[d]:
            p = self.pos[d]; self.rep[d] -= 1
        else:
            p = self.pos[d] + 1
        for _ in range(10000):             # guard against malformed scripts
            c = s[p]; p += 1
            if 48 <= c <= 57:                       # count
                n, p = self._number(p - 1)
                self.rep[d] = (n - 1) & 0xff
            elif 65 <= c <= 90 or 97 <= c <= 122:   # frame
                self.frame = (c & 31) - 1
                self.pos[d] = p - 1
                break
            elif c == 0:                            # end: restart
                d = 0; self.pos[0] = 0; self.rep[0] = 0; p = 0
            elif c == 40:                           # '(' random alternative
                self.pos[d] = p - 1
                d += 1
                count, q = 1, p
                while s[q] != 41:
                    ch = s[q]; q += 1
                    if ch == 40: q = self._skip_group(q)
                    elif ch == 58:
                        n, q = self._number(q); count += n - 1
                    elif ch == 124: count += 1
                r = self.rng.randrange(count) if count else 0
                q = p
                while r > 0:
                    ch = s[q]; q += 1
                    if ch == 40: q = self._skip_group(q)
                    elif ch == 58:
                        n, q = self._number(q); r -= n - 1
                    elif ch == 124: r -= 1
                p = q
            elif c in (41, 124):                    # ')' or '|': leave the group
                d -= 1
                if self.rep[d] == 0:
                    p = self._skip_group(self.pos[d] + 1)
                else:
                    self.rep[d] -= 1
                    p = self.pos[d]
            elif c == 58:                           # ':N' weight while executing: skip
                _, p = self._number(p)
            elif c == 62:                           # '>'
                self.sx = self.w - 1 if self.sx == 0 else self.sx - 1
            elif c == 60:                           # '<'
                self.sx = 0 if self.sx + 1 == self.w else self.sx + 1
            elif c == 95:                           # '_'
                self.sy = self.h - 1 if self.sy == 0 else self.sy - 1
            elif c == 94:                           # '^'
                self.sy = 0 if self.sy + 1 == self.h else self.sy + 1
        self.depth = d

    def tick(self):
        self.acc += self.speed
        if self.acc > 0xff:
            self.acc -= 0x100
            self.step()
            return True
        return False

    def draw(self, screen):
        if self.frame is None or self.frame >= len(self.frames):
            return
        f = self.frames[self.frame]
        for v in range(self.h):
            yy = self.y + v
            if not 0 <= yy < len(screen):
                continue
            src = f[(v + self.sy) % self.h]
            row = screen[yy]
            for u in range(self.w):
                xx = self.x + u
                if 0 <= xx < len(row):
                    row[xx] = src[(u + self.sx) % self.w]


def play(data, seconds=12, seed=1):
    a, bg, frames = anim.parse(data)
    rng = random.Random(seed)
    groups = [Group(g, fr, rng) for g, fr in zip(a['groups'], frames)]
    screen = [row[:] for row in bg]
    # pre-roll until every group has drawn its first frame, so a looping GIF does not
    # flash the bare background (the game starts from it once)
    for _ in range(200):
        if all(g.frame is not None for g in groups):
            break
        for g in groups:
            if g.tick():
                g.draw(screen)
    out, delays = [], []
    for t in range(int(seconds * 100 / TICK_CS)):
        for g in groups:
            if g.tick():
                g.draw(screen)
        if not out or screen != out[-1]:
            out.append([row[:] for row in screen]); delays.append(TICK_CS)
        else:
            delays[-1] += TICK_CS
    return a, out, delays


def variant_sheet(path, data, groups, scale=1):
    """All PalC colour combinations of a scene's composite (rows: group 1 variant, cols: group 2)."""
    a, bg, frames = anim.parse(data)
    comp = [row[:] for row in bg]
    for g, fr in zip(a['groups'], frames):
        if fr:
            for v, row in enumerate(fr[0]):
                if 0 <= g['y'] + v < len(comp):
                    for u, c in enumerate(row):
                        if 0 <= g['x'] + u < len(comp[0]):
                            comp[g['y'] + v][g['x'] + u] = c
    base = [int(c, 16) for c in a['palette']]
    rows = 5 if groups and groups[0] else 1
    cols = 5 if len(groups) > 1 and groups[1] else 1
    h, w = len(comp), len(comp[0])
    grey = (64, 64, 64)
    sheet = [[grey] * (cols * (w + 4)) for _ in range(rows * (h + 4))]
    for r in range(rows):
        for c in range(cols):
            pal = [pngio.st_rgb(x) for x in apply_palc(base, groups, (r + 1, c + 1))]
            ox = c * (w + 4) + 2
            for y in range(h):
                sheet[r * (h + 4) + 2 + y][ox:ox + w] = [pal[v] for v in comp[y]]
    pngio.write_rgb(path, sheet)


def export(resdir, outdir, seconds=12, scale=2):
    os.makedirs(outdir, exist_ok=True)
    made = []
    for f in sorted(os.listdir(resdir)):
        if not f.endswith('.bin'):
            continue
        data = mpslzw.decompress(open(os.path.join(resdir, f), 'rb').read())
        groups = palc_groups(find_palc(resdir, f))
        if groups:
            variant_sheet(os.path.join(outdir, f[:-4] + '_colour_variants.png'), data, groups)
        a, frames, delays = play(data, seconds)
        if len(frames) < 2:
            continue                                   # still picture (single frame, no script)
        words = [int(c, 16) for c in a['palette']]
        if groups:
            words = apply_palc(words, groups, (1, 1))  # the game always applies a PalC variant
        pal = [pngio.st_rgb(w) for w in words]
        if scale > 1:
            frames = [[[p for p in r for _ in range(scale)] for r in fr for _ in range(scale)] for fr in frames]
        gifio.write(os.path.join(outdir, f[:-4] + '.gif'), frames, pal, delays)
        made.append((f[:-4], len(frames)))
    return made


if __name__ == '__main__':
    secs = float(sys.argv[3]) if len(sys.argv) > 3 else 12
    scale = int(sys.argv[4]) if len(sys.argv) > 4 else 2
    m = export(sys.argv[1], sys.argv[2], secs, scale)
    print(f'{len(m)} animated scenes: ' + ', '.join(f'{n} ({k})' for n, k in m))
