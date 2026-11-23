"""Render the Pirates! Caribbean map.

Terrain (PIRATES.DAT GetTerrain 0x19FE8): 160 x 200 points, 2 bits each:
  value = (Data3[Data4[(y>>3)*40 + (x>>2)]*8 + (y&7)] >> (6 - 2*(x&3))) & 3
  0 town (stamped in at every city position when the map is loaded, 0x1F66E)
  1 shoals / reefs   2 land   3 open sea
Tiles (0x19DC8 / 0x19EA6): every point becomes 4 x 2 tiles of the 'mapfont' (8x8, chars from 'P'):
  base = 'P' | table_375A0[terrain]  ->  town 0x50, shoal 0x5C, land 0x54, sea 0x58,
  each of the 8 tiles + MWC rand() % 4 with srand((2x+1)*0x3001 + (2y+1)*0x4200) per point;
  when water/non-water differs from the point above, the first tile row uses base ^ 0x30,
  when it differs from the point to the left, the first tile of each row is base | 0x31 (| 0x30 on an edge row).
One point is therefore 32 x 16 pixels, which is why the raw terrain looks squashed 2:1.

usage: python3 -I render_map.py <extracted dir>
writes images/map/: caribbean_tiles.png (game tiles, 5120x3200), caribbean_tiles_quarter.png,
caribbean_terrain.png (overview), cities_<year>.svg (cities, nations and routes per era)
"""
import base64, csv, json, os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pngio

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
OUT = os.path.join(ROOT, 'images', 'map')
W, H = 160, 200
TBL = [0x00, 0x0c, 0x04, 0x08]          # PIRATES.DAT 0x375A0: town, shoal, land, sea


def load():
    res = os.path.join(ROOT, 'resources', 'APIRATES')
    grid = open(os.path.join(res, 'Data', '0004.bin'), 'rb').read()
    blocks = open(os.path.join(res, 'Data', '0003.bin'), 'rb').read()
    font = open(os.path.join(res, 'Font', '0016_mapfont.bin'), 'rb').read()
    terr = [[(blocks[grid[(y >> 3) * 40 + (x >> 2)] * 8 + (y & 7)] >> (6 - 2 * (x & 3))) & 3
             for x in range(W)] for y in range(H)]
    return terr, font


class MwcRand:
    def __init__(self): self.seed = 1
    def srand(self, n): self.seed = n & 0xffff
    def rand(self):
        self.seed = (self.seed * 1664525 + 907633387) & 0xffffffff
        s = self.seed - (1 << 32) if self.seed & 0x80000000 else self.seed
        return (s >> 17) & 0x7fff


def tile_chars(terr):
    """640 x 400 tile characters, as the game's view builder produces them."""
    rows = [[0] * (W * 4) for _ in range(H * 2)]
    rng = MwcRand()
    water = lambda t: TBL[t] & 8
    for y in range(H):
        for x in range(W):
            t = terr[y][x]
            bit = water(t)
            c = TBL[t] | 0x50
            above = water(terr[y - 1][x]) if y > 0 else bit
            left = water(terr[y][x - 1]) if x > 0 else bit
            if bit != above:
                c ^= 0x30
            rng.srand((x * 2 + 1) * 0x3001 + (y * 2 + 1) * 0x4200)
            for r in range(2):
                row = rows[y * 2 + r]
                for k in (3, 2, 1, 0):
                    row[x * 4 + k] = (c + rng.rand() % 4) & 0xff
                if bit != left:
                    row[x * 4] = c | (1 if c & 0x10 else 0) | 0x30
                c = (c & 0x0f) | 0x50
    return rows


def glyphs(font):
    """char -> 8 rows of 8 colour indices (4 bytes per row, one per bitplane)."""
    g = {}
    for i in range(len(font) // 32):
        g[0x50 + i] = [[sum(((font[i * 32 + y * 4 + p] >> (7 - x)) & 1) << p for p in range(4)) for x in range(8)]
                       for y in range(8)]
    return g


def game_palette():
    d = open(os.path.join(ROOT, 'ghidra_input', 'PIRATES_DAT_base10000.bin'), 'rb').read()
    return [pngio.st_rgb(w) for w in struct.unpack_from('>16H', d, 0x37538 - 0x10000)]


NATION_COL = {'Spain': '#f0c020', 'England': '#e03030', 'France': '#3060ff', 'Holland': '#ff8020'}


def main():
    os.makedirs(OUT, exist_ok=True)
    terr, font = load()
    pal = game_palette()
    g = glyphs(font)
    chars = tile_chars(terr)
    blank = [[0] * 8] * 8
    pix = []
    for row in chars:
        for y in range(8):
            line = []
            for c in row:
                line.extend(g.get(c, blank)[y])
            pix.append(line)
    pngio.write(os.path.join(OUT, 'caribbean_tiles.png'), pix, pal)
    pngio.write(os.path.join(OUT, 'caribbean_tiles_quarter.png'), [r[::4] for r in pix[::4]], pal)
    # terrain overview at the game's aspect (2 pixels per point across, 1 down), x2
    tcol = [(255, 255, 255), (60, 170, 200), (70, 150, 60), (20, 50, 150)]
    pngio.write(os.path.join(OUT, 'caribbean_terrain.png'),
                [[v for v in r for _ in range(4)] for r in terr for _ in range(2)], tcol)
    # per-era SVG: terrain overview + cities + routes
    img = base64.b64encode(open(os.path.join(OUT, 'caribbean_tiles_quarter.png'), 'rb').read()).decode()
    cities = list(csv.DictReader(open(os.path.join(ROOT, 'data', 'cities.csv'), encoding='utf-8')))
    routes = json.load(open(os.path.join(ROOT, 'data', 'routes.json'), encoding='utf-8'))
    S = 8                                    # svg units per map x; y uses 4 (2:1 points)
    for era in sorted({c['era'] for c in cities}):
        cs = [c for c in cities if c['era'] == era]
        pos = {c['name']: (int(c['x']) * S + S / 2, int(c['y']) * S / 2 + S / 4) for c in cs}
        out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W * S} {H * S // 2}" '
               f'font-family="Helvetica, Arial, sans-serif">',
               f'<title>Pirates! Caribbean {era}</title>',
               f'<image href="data:image/png;base64,{img}" width="{W * S}" height="{H * S // 2}" '
               f'preserveAspectRatio="none" style="image-rendering:pixelated"/>']
        for key, col, dash in (('treasure_fleet', '#ffe060', ''), ('silver_train', '#e0e0e0', ' stroke-dasharray="8 6"')):
            pts = []
            for n in routes[era][key]:
                if n in pos and (not pts or pts[-1] != pos[n]):
                    pts.append(pos[n])
            out.append(f'<polyline points="{" ".join(f"{x:.0f},{y:.0f}" for x, y in pts)}" fill="none" '
                       f'stroke="{col}" stroke-width="4" opacity="0.85"{dash}/>')
        for c in cs:
            x, y = pos[c['name']]
            if c['waypoint'] == '1':
                out.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="5" fill="#ffe060"/>')
                continue
            out.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="{6 + min(int(c["forts"]), 4) * 2}" '
                       f'fill="{NATION_COL.get(c["nation"], "#ccc")}" stroke="#000" stroke-width="2"/>')
            out.append(f'<text x="{x + 12:.0f}" y="{y + 6:.0f}" font-size="18" fill="#fff" stroke="#000" '
                       f'stroke-width="4" paint-order="stroke">{c["name"]}</text>')
        lx, ly = 20, H * S // 2 - 150
        out.append(f'<rect x="{lx - 10}" y="{ly - 30}" width="300" height="170" fill="#000" opacity="0.6"/>')
        out.append(f'<text x="{lx}" y="{ly}" font-size="24" fill="#fff">Pirates! — {era}</text>')
        for i, (n, col) in enumerate(NATION_COL.items()):
            out.append(f'<circle cx="{lx + 10}" cy="{ly + 28 + i * 24}" r="8" fill="{col}" stroke="#000"/>'
                       f'<text x="{lx + 26}" y="{ly + 34 + i * 24}" font-size="18" fill="#fff">{n}</text>')
        out.append(f'<line x1="{lx + 140}" y1="{ly + 28}" x2="{lx + 180}" y2="{ly + 28}" stroke="#ffe060" stroke-width="4"/>'
                   f'<text x="{lx + 186}" y="{ly + 34}" font-size="16" fill="#fff">treasure fleet</text>')
        out.append(f'<line x1="{lx + 140}" y1="{ly + 52}" x2="{lx + 180}" y2="{ly + 52}" stroke="#e0e0e0" stroke-width="4" '
                   f'stroke-dasharray="8 6"/><text x="{lx + 186}" y="{ly + 58}" font-size="16" fill="#fff">silver train</text>')
        out.append('</svg>')
        open(os.path.join(OUT, f'cities_{era}.svg'), 'w', encoding='utf-8').write('\n'.join(out))
    print('map:', sorted(os.listdir(OUT)))


if __name__ == '__main__':
    main()
