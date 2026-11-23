"""Rebuild the land-battle field of every town, as SetupCoastalBattle (0x1CC2A) does.

  1. approach side: dx = sign(party.x - town.x), dy = sign(party.y - town.y); in a land attack only
     one axis is kept and a vertical approach becomes a horizontal one (dx = dy, dy = 0)
  2. a 4-bit mask from the approach side and which neighbours of the town are land picks one of 16
     canned spots gCoastStartPos (Main +0x1AA); BuildMapView copies the coastline there
     (40 x 25 tile chars, from map point (sx + 4dx - 5, sy + 4dy - 5))
  3. every tile < 'X' (land, town) becomes 'T' (clear ground)
  4. 9..24 clusters of 21 tiles: 'V'/'W' woods (2/3) or 'T'/'U' clear/swamp (1/3), each tile at
     cx + rnd(6) - 3, cy + (rnd(6) - 3) / 2 (PlaceRandomTerrainTile 0x1D240), only on land
  5. the town: spread = (citizens/100 >> 2) + 3, spread^2/2 + 1 'P'/'Q' tiles around
     (20 - 16dx, 11 - 8dy)
  6. units: 3 pirate bands around (20 + 8dx, 10 + 4dy); defenders 7..4 from
     128 * villain + 10 * soldiers/10 + 5 men, halving; unit 7 = fort garrison, unit 4 = cavalry;
     all stacked on the first clear tile of a 48-step spiral round the town centre
The random numbers are XBIOS Random() >> 8 (seeded here per town so the pictures are reproducible;
the game seeds from the clock, so every attack looks different). The party is put on the first
land neighbour of the town, preferring left/right.

usage: python3 -I land_battle.py <extracted dir>   ->  images/land_battle/
"""
import csv, os, struct, sys, unicodedata
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pngio, render_map as rm, render_sprites as rs

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
ERAS = {1560: 0, 1600: 2, 1620: 3, 1640: 4, 1660: 5, 1680: 6}
ROWS = 20                                  # battle area: 0x9B lines = 19.4 tile rows


class XbiosRandom:
    """XBIOS Random(): seed = seed * 3141592621 + 1, returns bits 8..31 (24 bits); the game takes >> 8."""
    def __init__(self, seed): self.s = seed & 0xffffffff
    def __call__(self):
        self.s = (self.s * 3141592621 + 1) & 0xffffffff
        return ((self.s >> 8) & 0xffffff) >> 8


def sign(v): return (v > 0) - (v < 0)


def build(terr, chars, town, party, main, rnd, forts, soldiers, citizens, villain=0):
    tx, ty = town
    get = lambda x, y: terr[y][x] if 0 <= x < rm.W and 0 <= y < rm.H else 3
    dx, dy = sign(party[0] - tx), sign(party[1] - ty)
    if dx:
        dy = 0
    m = 0
    if dx == 0:                                   # vertical approach turned horizontal
        dx, dy = dy, 0
        m = 4 if dx > 0 else 2 if dx < 0 else 0
        m |= 8 * (get(tx - 1, ty) == 2) | 4 * (get(tx, ty + 1) == 2) | 2 * (get(tx, ty - 1) == 2)
        m |= 1 * (get(tx + 1, ty) == 2)
    else:
        m = 4 if dx > 0 else 2
        m |= 8 * (get(tx, ty + 1) == 2) | 4 * (get(tx + 1, ty) == 2) | 2 * (get(tx - 1, ty) == 2)
        m |= 1 * (get(tx, ty - 1) == 2)
    sx, sy = main[0x1AA + 2 * m], main[0x1AB + 2 * m]
    px, py = sx + 4 * dx - 5, sy + 4 * dy - 5
    view = [[chars[py * 2 + r][px * 4 + c] for c in range(40)] for r in range(25)]
    for row in view:
        for c in range(40):
            if row[c] < 0x58:
                row[c] = 0x54

    def drop(cx, cy, spread, base, k):
        x = max(0, min(39, cx + (rnd() % spread if spread else 0) - (spread >> 1)))
        r = rnd() % spread if spread else 0
        y = max(0, min(21, cy + ((r - (spread >> 1)) >> 1)))
        if view[y][x] < 0x58:
            view[y][x] = base + (k & 1)

    for _ in range((rnd() & 15) + 9):
        base = 0x56
        if rnd() % 3 == 0:
            base = 0x54
        cx, cy = rnd() % 40, rnd() % 18 + 3
        for k in range(21):
            drop(cx, cy, 6, base, k)
    cx, cy = 20 - 16 * dx, 11 - 8 * dy
    spread = (citizens >> 2) + 3
    for k in range(spread * spread // 2 + 1):
        drop(cx, cy, spread, 0x50, k)
    effect = lambda x, y: main[0x19A + (view[(y >> 5)][(x >> 5)] & 15)] if 0 <= x >> 5 < 40 and 0 <= y >> 5 < 25 else 3

    units = []                                    # (kind, x, y, men) in quarter pixels
    ux, uy = (20 + 8 * dx) * 32, (10 + 4 * dy) * 32
    crew = party[2]
    for i in (1, 2, 3):
        men = (crew + 1) >> 1 if i == 1 else ((crew >> 1) if crew > 100 and i != 3 else crew)
        if men >= 1:
            x = ux + 0x40 - (rnd() & 0x7f)
            y = uy + 0x20 - (rnd() & 0x3f)
            rnd()                                 # musket factor
            units.append(('pirates', x, y, men)); crew -= men
    rem = villain * 128 + soldiers * 10 + 5
    fx, fy = cx * 32, cy * 32
    for i in (7, 6, 5, 4):
        men = rem if i == 4 else rem >> 1
        if men < 50:
            men = rem
        if men < 1:
            continue
        rnd()                                     # musket factor
        kind = 'infantry'
        if forts >= 1:
            kind, forts, men = 'fort', 0, men >> 1
        elif i == 4:
            kind = 'cavalry'
        for u in range(48):
            ox = ((u & 7) + 1) >> 1
            ox = -ox if u & 1 else ox
            oy = ((u >> 3) + 1) >> 1
            oy = -oy if u & 8 else oy
            x, y = fx + ox * 32, fy + oy * 32
            if effect(x, y) < 1:
                break
        units.append((kind, x, y, men)); rem -= men
    return view, units, (dx, dy), m


def first_land_neighbour(terr, x, y):
    for ddx, ddy in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, -1), (-1, 1), (1, 1)):
        if 0 <= x + ddx < rm.W and 0 <= y + ddy < rm.H and terr[y + ddy][x + ddx] == 2:
            return x + ddx, y + ddy
    return None


def main():
    out = os.path.join(ROOT, 'images', 'land_battle'); os.makedirs(out, exist_ok=True)
    rm.ROOT = rs.ROOT = ROOT
    terr0, font = rm.load()
    g = rm.glyphs(font)
    pal = rm.game_palette()
    spr = {}
    d = os.path.join(ROOT, 'resources', 'BPIRATES', 'MSpr')
    for f in os.listdir(d):
        if f.endswith('.bin'):
            b = open(os.path.join(d, f), 'rb').read()
            w, h, pix = rs.decode_mspr(b)
            spr[int(f[:4])] = (w, h, pix, struct.unpack_from('>hh', b, 6))
    SPR = {'pirates': 46, 'infantry': 26, 'cavalry': 33, 'fort': 36}
    towns = list(csv.DictReader(open(os.path.join(ROOT, 'data', 'cities.csv'), encoding='utf-8')))
    blank = [[0] * 8] * 8
    index = []
    for year, era_id in ERAS.items():
        main_res = open(os.path.join(ROOT, 'resources', 'APIRATES', 'Main', f'{era_id:04d}.bin'), 'rb').read()
        cs = [t for t in towns if int(t['era']) == year and not int(t['waypoint'])]
        terr = [r[:] for r in terr0]
        for t in cs:                              # LoadMapData stamps every town in as terrain 0
            terr[int(t['y'])][int(t['x'])] = 0
        chars = rm.tile_chars(terr)
        for t in cs:
            forts, soldiers = int(t['forts']), int(t['soldiers']) // 10
            if not forts or soldiers <= 9:
                continue                          # AttackTown only fights a land battle here
            tx, ty = int(t['x']), int(t['y'])
            p = first_land_neighbour(terr, tx, ty)
            if p is None:
                continue
            rnd = XbiosRandom(int(t['index']) * 7919 + year)
            view, units, (dx, dy), m = build(terr, chars, (tx, ty), (p[0], p[1], 120), main_res, rnd,
                                             forts, soldiers, int(t['citizens']) // 100)
            pix = []
            for row in view[:ROWS]:
                for y in range(8):
                    line = []
                    for c in row:
                        line.extend(g.get(c, blank)[y])
                    pix.append(line)
            H, W = len(pix), len(pix[0])
            for kind, x, y, men in sorted(units, key=lambda u: u[0] != 'fort'):
                w, h, sp, (hx, hy) = spr[SPR[kind]]
                x0, y0 = (x >> 2) + 14 - 24 + hx, (y >> 2) + 40 - 50 + hy
                for yy in range(h):
                    for xx in range(w):
                        v = sp[yy][xx]
                        if v != 16 and 0 <= y0 + yy < H and 0 <= x0 + xx < W:
                            pix[y0 + yy][x0 + xx] = v
            ascii_name = unicodedata.normalize('NFKD', t['name']).encode('ascii', 'ignore').decode()
            name = f"{year}_{ascii_name.replace(' ', '_').replace('.', '')}.png"
            pngio.write(os.path.join(out, name), [[v for v in r for _ in range(2)] for r in pix for _ in range(2)], pal)
            index.append(dict(era=year, town=t['name'], file=name, side='left' if dx < 0 else 'right',
                              coast=m, units=[dict(kind=k, men=n) for k, _, _, n in units]))
    import json
    json.dump(index, open(os.path.join(out, 'land_battles.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
    print('land battle:', len(index), 'fields')


if __name__ == '__main__':
    main()
