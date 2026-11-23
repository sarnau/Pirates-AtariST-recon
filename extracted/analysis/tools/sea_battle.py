"""Sea-battle sailing model of Pirates! (Atari ST): speed charts and a sailing animation.

From SeaBattleStep (0x298BE) and InitBattleShips (0x2AAB6):
  heading h, wind direction w: 0..255 = full circle, 0 = north (up), 64 = east
  turn rate      t = 3 - (type + 2) // 4      (pinnace/sloop 3, barque..frigate 2, galleons 1)
                 every second frame  h += t * steering (-1, 0, +1)
  speed table    Main[(type * 16) + ((h + 8 - w) >> 4 & 15)]   (one row per ship type, 16 points
                 of sail; column 0 = running before the wind, 8 = head to wind; -1 = can't sail)
  speed          s = table * 4 - damage / 4;  * 1.5 with full sails;  s = s * 8 / (8 - (3 - t) * wind)
                 (wind strength 0..2: strong wind helps the slow-turning big ships most)
                 clamped to -24..80; a negative s drifts the ship downwind at |s|
  position       x += s * sin(h) ;  y -= s * cos(h)   (SinMul 0x2C7C4: table 0x3213C = sin * 255,
                 unsigned; screen: x >> 5, y >> 6)
  sprite         BARQnn (MSpr 0..15) or, for types > 2, GALLnn (MSpr 48..63), nn = (h + 8) >> 4
  wind           every 1024 frames the direction may shift by 16 and the strength by 1

usage: python3 -I sea_battle.py <extracted dir>   ->  images/sea_battle/
"""
import math, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gifio, pngio, render_sprites as rs

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
SHIPS = ['Pinnace', 'Sloop', 'Barque', 'Cargo fluyt', 'Merchantman', 'Frigate', 'War galleon', 'Galleon']
ERAS = {0: 1560, 2: 1600, 3: 1620, 4: 1640, 5: 1660, 6: 1680}


def sb(b): return b - 256 if b > 127 else b


def speed_table(era_id):
    m = open(os.path.join(ROOT, 'resources', 'APIRATES', 'Main', f'{era_id:04d}.bin'), 'rb').read()
    return [[sb(m[16 * t + c]) for c in range(16)] for t in range(8)]


def polar_svg(path, table, year):
    """8 polar plots: radius = table value, angle = course relative to the wind (wind from the top)."""
    cell, r0 = 220, 80
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {cell * 4} {cell * 2 + 40}" '
           f'font-family="Helvetica, Arial, sans-serif"><rect width="100%" height="100%" fill="#0d1a33"/>',
           f'<text x="12" y="26" font-size="18" fill="#e7b53c">Sailing speed by course, {year} — wind blows from the top</text>']
    for t, row in enumerate(table):
        cx, cy = (t % 4) * cell + cell / 2, (t // 4) * cell + cell / 2 + 40
        for k in range(1, 8):
            out.append(f'<circle cx="{cx}" cy="{cy}" r="{r0 * k / 7:.1f}" fill="none" stroke="#24355a" stroke-width="1"/>')
        pts = []
        for c in range(16):
            # column c = (heading - wind) >> 4, column 0 = sailing downwind (down on the chart)
            ang = math.radians(c * 22.5)
            v = max(row[c], 0)
            pts.append((cx + r0 * v / 7 * math.sin(ang), cy + r0 * v / 7 * math.cos(ang)))
        out.append('<polygon points="' + ' '.join(f'{x:.1f},{y:.1f}' for x, y in pts) +
                   '" fill="#e7b53c" fill-opacity="0.35" stroke="#e7b53c" stroke-width="2"/>')
        for c in range(16):
            if row[c] < 0:
                ang = math.radians(c * 22.5)
                out.append(f'<circle cx="{cx + 12 * math.sin(ang):.1f}" cy="{cy + 12 * math.cos(ang):.1f}" r="3" fill="#c8372d"/>')
        out.append(f'<line x1="{cx}" y1="{cy - r0 - 14}" x2="{cx}" y2="{cy - r0 + 2}" stroke="#95a3bd" stroke-width="2" '
                   f'marker-end="url(#a)"/>')
        out.append(f'<text x="{cx}" y="{cy + r0 + 24}" font-size="15" fill="#e3e9f4" text-anchor="middle">{SHIPS[t]}</text>')
    out.insert(1, '<defs><marker id="a" viewBox="0 0 10 10" refX="5" refY="5" markerWidth="5" markerHeight="5" orient="auto">'
                  '<path d="M0,0 L10,5 L0,10 z" fill="#95a3bd"/></marker></defs>')
    out.append('</svg>')
    open(path, 'w').write('\n'.join(out))


def sail(table, ship_type, wind_dir=0, wind=1, full_sails=True, frames=520, steer=1):
    """Simulate the player's ship steering a constant turn; yields (x, y, heading)."""
    # 0x3213C: sin(0..180 deg) * 255 as unsigned bytes; SinMul (0x2C7C4) negates r for 180..360 deg
    sine = list(open(os.path.join(ROOT, 'ghidra_input', 'PIRATES_DAT_base10000.bin'), 'rb')
                .read()[0x3213C - 0x10000:0x3213C - 0x10000 + 128])

    def sinmul(a, r):
        a &= 255
        if a & 0x80:
            r = -r; a &= 0x7f
        return (sine[a] * r) >> 8

    t = 3 - (ship_type + 2) // 4
    h, x, y = 0, 0, 0
    for f in range(frames):
        if f % 2 == 0:
            h = (h + t * steer) & 255
        s = table[ship_type][((h + 8 - wind_dir) >> 4) & 15] * 4
        if full_sails:
            s += s >> 1
        s = int(s * 8 / (8 - (3 - t) * wind))
        s = max(-24, min(80, s))
        course = h if s >= 0 else wind_dir
        s = abs(s)
        x += sinmul(course, s)
        y -= sinmul(course + 64, s)
        yield x, y, h


def animate(path, table, ship_type, pal, spr, wind_dir=0):
    """One full turn at constant helm. The frame is cropped to the track; the arrow shows where the
    wind blows to (wind_dir 0 = towards the top). Frame rate assumed 50 Hz (one step per VBL)."""
    scale, margin = 3, 22
    track = list(sail(table, ship_type, wind_dir=wind_dir))
    xs = [p[0] >> 5 for p in track]; ys = [p[1] >> 6 for p in track]
    W, H = max(xs) - min(xs) + 2 * margin, max(ys) - min(ys) + 2 * margin
    ox, oy = margin - min(xs), margin - min(ys)
    base = 48 if ship_type > 2 else 0
    arrow = [(0, -6), (0, -5), (0, -4), (0, -3), (0, -2), (0, -1), (0, 0), (0, 1), (0, 2), (0, 3), (0, 4), (0, 5),
             (-1, -5), (1, -5), (-2, -4), (2, -4), (-3, -3), (3, -3)]
    ang = math.radians(wind_dir * 360 / 256)
    frames, delays = [], []
    for i in range(0, len(track), 4):
        x, y, h = track[i]
        img = [[1] * W for _ in range(H)]                       # sea (palette 1)
        for j in range(max(0, i - 240), i, 3):                  # wake
            wx, wy = (track[j][0] >> 5) + ox, (track[j][1] >> 6) + oy
            if 0 <= wx < W and 0 <= wy < H:
                img[wy][wx] = 6
        for ax, ay in arrow:                                    # wind arrow, rotated to wind_dir
            rx = round(ax * math.cos(ang) - ay * math.sin(ang)) + 10
            ry = round(ax * math.sin(ang) + ay * math.cos(ang)) + 10
            if 0 <= rx < W and 0 <= ry < H:
                img[ry][rx] = 6
        w, hgt, pix, _ = spr[base + (((h + 8) >> 4) & 15)]
        x0, y0 = (x >> 5) + ox - w // 2, (y >> 6) + oy - hgt // 2
        for yy in range(hgt):
            for xx in range(w):
                v = pix[yy][xx]
                if v != 16 and 0 <= y0 + yy < H and 0 <= x0 + xx < W:
                    img[y0 + yy][x0 + xx] = v
        frames.append([[v for v in r for _ in range(scale)] for r in img for _ in range(scale)])
        delays.append(8)
    gifio.write(path, frames, pal, delays)


def main():
    out = os.path.join(ROOT, 'images', 'sea_battle'); os.makedirs(out, exist_ok=True)
    rs.ROOT = ROOT
    pal = rs.palette_at(0x37538)
    spr = {}
    d = os.path.join(ROOT, 'resources', 'BPIRATES', 'MSpr')
    for f in os.listdir(d):
        if f.endswith('.bin'):
            b = open(os.path.join(d, f), 'rb').read()
            w, h, pix = rs.decode_mspr(b)
            spr[int(f[:4])] = (w, h, pix, struct.unpack_from('>hh', b, 6))
    tables = {y: speed_table(e) for e, y in ERAS.items()}
    for y, t in tables.items():
        polar_svg(os.path.join(out, f'sailing_speed_{y}.svg'), t, y)
    changes = [(y, SHIPS[s], tables[1560][s], tables[y][s]) for y in tables for s in range(8) if tables[y][s] != tables[1560][s]]
    with open(os.path.join(out, 'sailing_speed.txt'), 'w') as f:
        f.write('# Main[0..0x7F]: speed by point of sail (column 0 = before the wind ... 8 = head to wind), -1 = no way\n')
        for y, t in tables.items():
            f.write(f'\n{y}\n' + '\n'.join(f'  {SHIPS[s]:<12} ' + ' '.join(f'{v:2d}' for v in t[s]) for s in range(8)) + '\n')
    animate(os.path.join(out, 'sloop_turning.gif'), tables[1660], 1, pal, spr)
    animate(os.path.join(out, 'galleon_turning.gif'), tables[1660], 7, pal, spr)
    print('sea battle:', sorted(os.listdir(out)), '| rows that change by era:', sorted({(y, s) for y, s, _, _ in changes}))


if __name__ == '__main__':
    main()
