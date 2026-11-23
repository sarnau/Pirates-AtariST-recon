"""Dump the text and game-data resources of Pirates! (Atari ST) to readable files.

usage: python3 -I dump_text.py <extracted dir>
writes text/ and data/ under the extracted directory.

Formats (all big-endian, text in Mac Roman):
  CStr   one NUL-terminated string; '\\r' = line break; '$<digit>' = text colour code
  CSt#   word count, then that many NUL-terminated strings
  (city flag bits 0x04/0x02/0x01 make food/goods/cargo2 cheap, 0x10/0x08 goods/cargo2 expensive;
   0x20 is never tested; see analysis/open_data.md)
  City   per era: 16 city indices of the treasure-fleet route, 16 of the silver-train route,
         word count, then count x 28-byte records (copied to 0x39BB2 by 0x1B19C; the last two
         records are the 'Florida Channel' route waypoints). Fields from the City Information
         screen (0x11A72):
           +0 flags (0x80 known/visited, 0x40 approached overland, others not confirmed)
           +1 x  +2 y (map points, see render_map.py)  +3 nation  +4 forts
           +5 soldiers/10  +6 citizens/100  +7 gold/1000  +8 prosperity (>>6 = struggling,
           surviving, prospering, wealthy)  +9..+11 runtime  +12 name[16]
  Char   82-byte starting setups (0x1B3A2 / 0x1BBDE): name[20], party block (crew, cannon,
         nation, gold/10, food, goods, ...), ship list, reputation and rank per nation,
         nation relation matrix, 4 start positions, era, start day, discontent
  Data 3/4  map terrain (see render_map.py);  BPIRATES Data 2  112 hidden-site positions (all on land)
  HALL_O_F.AME  10 x 16 bytes: name[12], word a, word score
"""
import csv, glob, json, os, struct, sys

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
RES = os.path.join(ROOT, 'resources')
TEXT = os.path.join(ROOT, 'text'); DATA = os.path.join(ROOT, 'data')
os.makedirs(TEXT, exist_ok=True); os.makedirs(DATA, exist_ok=True)
ERAS = {0: 1560, 2: 1600, 3: 1620, 4: 1640, 5: 1660, 6: 1680}      # City/Main resource id -> year
NATION = {0: 'Spain', 1: 'England', 2: 'France', 3: 'Holland'}
ECONOMY = ['struggling', 'surviving', 'prospering', 'wealthy']      # CSt# 14
SHIPS = ['Pinnace', 'Sloop', 'Barque', 'Cargo fluyt', 'Merchantman', 'Frigate',
         'War galleon', 'Galleon', 'Fast galleon', 'Fort']           # CSt# 11
RANKS = ['Mr.', 'Ensign', 'Captain', 'Major', 'Colonel', 'Admiral', 'Baron', 'Count', 'Marquis', 'Duke']  # CSt# 4

def mr(b): return b.decode('mac_roman')
def rid(path): return int(os.path.basename(path)[:4])
def cstr(b): return mr(b.split(b'\0')[0])

def hexdump(b, width=16):
    return '\n'.join(f'{o:04x}: ' + ' '.join(f'{x:02x}' for x in b[o:o+width]) for o in range(0, len(b), width))

# --- CStr --------------------------------------------------------------------------
with open(os.path.join(TEXT, 'CStr.txt'), 'w', encoding='utf-8') as out:
    files = sorted(glob.glob(os.path.join(RES, 'APIRATES', 'CStr', '*.bin')))
    out.write(f'# {len(files)} CStr resources from APIRATES.REZ (Mac Roman; "$n" = colour code)\n')
    for f in files:
        s = cstr(open(f, 'rb').read()).replace('\r', '\n    ')
        out.write(f'\n[{rid(f):4d}] {s}\n')

# --- CSt# --------------------------------------------------------------------------
lists = {}
with open(os.path.join(TEXT, 'CSt_lists.txt'), 'w', encoding='utf-8') as out:
    files = sorted(glob.glob(os.path.join(RES, 'APIRATES', 'CSt_list', '*.bin')))
    out.write(f'# {len(files)} CSt# string lists from APIRATES.REZ\n')
    for f in files:
        b = open(f, 'rb').read()
        n = struct.unpack_from('>H', b, 0)[0]
        items = [mr(x) for x in b[2:].split(b'\0')[:n]]
        lists[rid(f)] = items
        out.write(f'\n[{rid(f):4d}] {n} strings\n')
        for i, s in enumerate(items):
            out.write(f'   {i:3d}  {s}\n'.replace('\r', ' / '))
json.dump(lists, open(os.path.join(TEXT, 'CSt_lists.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)

# --- City --------------------------------------------------------------------------
cities, routes = [], {}
for f in sorted(glob.glob(os.path.join(RES, 'APIRATES', 'City', '*.bin'))):
    b = open(f, 'rb').read(); era = ERAS[rid(f)]
    n = struct.unpack_from('>H', b, 32)[0]
    recs = []
    for i in range(n):
        r = b[34 + 28*i: 34 + 28*(i+1)]
        recs.append(dict(era=era, index=i, name=cstr(r[12:]), x=r[1], y=r[2],
                         nation=NATION.get(r[3], r[3]), forts=r[4],
                         soldiers=r[5] * 10, citizens=r[6] * 100, gold=r[7] * 1000,
                         prosperity=r[8], economy=ECONOMY[r[8] >> 6],
                         known=int(bool(r[0] & 0x80)), overland=int(bool(r[0] & 0x40)),
                         cheap=' '.join(k for b, k in ((4, 'food'), (2, 'goods'), (1, 'cargo2')) if r[0] & b),
                         expensive=' '.join(k for b, k in ((0x10, 'goods'), (8, 'cargo2')) if r[0] & b),
                         flags=f'0x{r[0]:02x}', waypoint=int(i >= n - 2)))
    cities += recs
    def route(h):                       # 16 stop slots; trailing zero bytes are padding
        return [recs[i]['name'] for i in bytes(h).rstrip(b'\0')]
    routes[era] = {'treasure_fleet': route(b[0:16]),
                   'silver_train': route(b[16:32]),
                   'raw_header': b[:32].hex(' ')}
with open(os.path.join(DATA, 'cities.csv'), 'w', newline='', encoding='utf-8') as out:
    w = csv.DictWriter(out, fieldnames=list(cities[0])); w.writeheader(); w.writerows(cities)
json.dump(routes, open(os.path.join(DATA, 'routes.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)

# --- Char: starting setups ---------------------------------------------------------------
# Applied by 0x1BBDE: +0x14..+0x20 -> party block 0x38012, +0x21..+0x28 -> ship list 0x38023,
# +0x2A..+0x2E -> reputation 0x3E4B2, +0x2F..+0x33 -> rank 0x3E4B7, +0x34..+0x43 -> 0x3E4EA,
# one of 4 start positions +0x44..+0x4B -> 0x38010/11, +0x4C era, +0x4E -> day 0x3D5AE, +0x50 -> 0x3E4B1
old = os.path.join(DATA, 'ships_and_captains.csv')
if os.path.exists(old):
    os.remove(old)
setups = []
for f in sorted(glob.glob(os.path.join(RES, 'APIRATES', 'Char', '*.bin'))):
    b = open(f, 'rb').read()
    crew, = struct.unpack_from('>H', b, 0x14)
    nships = b[0x20]
    era, day, disc = struct.unpack_from('>HhH', b, 0x4c)
    setups.append(dict(
        id=rid(f), name=cstr(b[:20]), nation=NATION.get(b[0x17], b[0x17]),
        era=ERAS.get(era, era) if day else 'any', start_year=round(ERAS.get(era, 0) + day / 360, 1) if day else '',
        crew=crew, cannon=b[0x16], gold=struct.unpack_from('>H', b, 0x18)[0] * 10,
        food=(b[0x1a] << 8) | b[0x1e], goods_tons=b[0x1b], cargo2_tons=b[0x1c],
        ships=' + '.join(SHIPS[x & 15] if (x & 15) < len(SHIPS) else hex(x) for x in b[0x21:0x21 + nships]),
        fleet_points=b[0x1f],
        reputation_spain_england_france_holland_pirates=' '.join(str(v) for v in struct.unpack('5b', b[0x2a:0x2f])),
        rank_per_nation=' / '.join(RANKS[v] if v < len(RANKS) else str(v) for v in b[0x2f:0x33]),
        nation_matrix=b[0x34:0x44].hex(' '),
        start_positions=' '.join(f'({b[0x44 + 2*i]},{b[0x45 + 2*i]})' for i in range(4)),
        start_day=day, discontent=disc))
with open(os.path.join(DATA, 'starting_setups.csv'), 'w', newline='', encoding='utf-8') as out:
    w = csv.DictWriter(out, fieldnames=list(setups[0])); w.writeheader(); w.writerows(setups)

# --- map terrain and hidden sites ------------------------------------------------------
grid = open(os.path.join(RES, 'APIRATES', 'Data', '0004.bin'), 'rb').read()
blocks = open(os.path.join(RES, 'APIRATES', 'Data', '0003.bin'), 'rb').read()
with open(os.path.join(DATA, 'terrain.txt'), 'w') as out:
    out.write('# 160 x 200 map points (GetTerrain 0x19FE8):  ~ sea   : shoals   # land   (towns are added per era)\n')
    for y in range(200):
        out.write(''.join('T:#~'[(blocks[grid[(y >> 3) * 40 + (x >> 2)] * 8 + (y & 7)] >> (6 - 2 * (x & 3))) & 3]
                          for x in range(160)) + '\n')
hs = open(os.path.join(RES, 'BPIRATES', 'Data', '0002.bin'), 'rb').read()
with open(os.path.join(DATA, 'hidden_sites.csv'), 'w', newline='') as out:
    w = csv.writer(out); w.writerow(['index', 'x', 'y'])
    for i in range(len(hs) // 2):
        w.writerow([i, hs[2 * i], hs[2 * i + 1]])

# --- Hall of fame ------------------------------------------------------------------
b = open(os.path.join(ROOT, 'files_DiskB', 'HALL_O_F.AME'), 'rb').read()
with open(os.path.join(DATA, 'hall_of_fame.txt'), 'w', encoding='utf-8') as out:
    out.write('# HALL_O_F.AME (Disk B): 10 x {name[12], word final title (CSt# 262), word score}\n')
    titles = lists.get(262, [])
    for i in range(len(b) // 16):
        r = b[16*i:16*(i+1)]
        a, s = struct.unpack_from('>HH', r, 12)
        out.write(f'{i+1:2d}. {cstr(r[:12]):<12}  {titles[a] if a < len(titles) else a:<20} {s:3d} points\n')

# --- binary tables: hex dumps ----------------------------------------------------------
for disk, typ in (('APIRATES', 'Main'), ('APIRATES', 'Data'), ('BPIRATES', 'Data'),
                  ('APIRATES', 'PalC'), ('BPIRATES', 'PalC')):
    with open(os.path.join(DATA, f'{typ}_{disk}_hexdump.txt'), 'w') as out:
        for f in sorted(glob.glob(os.path.join(RES, disk, typ, '*.bin'))):
            b = open(f, 'rb').read()
            note = f'  era {ERAS[rid(f)]}' if typ == 'Main' else ''
            out.write(f'== {os.path.basename(f)}  {len(b)} bytes{note}\n{hexdump(b)}\n\n')

# --- PalC: colour variations, decoded ------------------------------------------------
def st(w): return f'{w:03x}'
with open(os.path.join(DATA, 'PalC_decoded.txt'), 'w') as out:
    out.write('# PalC = two groups of colour variations for a picture. Each entry: colour index,\n'
              '# then 5 alternative ST colours (0RGB, 0-7 per gun). The game picks variant 1-5\n'
              '# per group (random when the caller passes 0) and Setcolor()s it (LoadPalC 0x24206).\n')
    for disk in ('APIRATES', 'BPIRATES'):
        for f in sorted(glob.glob(os.path.join(RES, disk, 'PalC', '*.bin'))):
            b = open(f, 'rb').read(); o = 0
            out.write(f'\n== {disk} {os.path.basename(f)}\n')
            for g in (1, 2):
                n = struct.unpack_from('>H', b, o)[0]; o += 2
                for _ in range(n):
                    w = struct.unpack_from('>6H', b, o); o += 12
                    out.write(f'   group {g}: colour {w[0]:2d} -> ' + ' '.join(st(x) for x in w[1:]) + '\n')
            if o != len(b): out.write(f'   ({len(b) - o} trailing bytes)\n')

print('text:', sorted(os.listdir(TEXT)))
print('data:', sorted(os.listdir(DATA)))
