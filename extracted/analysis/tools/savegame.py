"""Read (and, for testing, create) Pirates! save files (SaveGame.PIR).

Format (WriteSaveHeader 0x2454E, WriteSaveGame 0x245C4 / ReadSaveGame 0x248D2):
  'mPir', word length n, n bytes description (CStr 90: name, town, year, difficulty, gold), then
  raw memory blocks, in this order:
     0x3E4A6  260  player state            0x3D758   24  saved, never used (open_data.md)
     0x38010   28  party (gParty)          0x3AFA6   32  4 villains who know where a relative is
     0x3802C   84  3 more party blocks     0x3A484    8  prisoner list
     0x3AFC6   24  hidden sites (3 x 8)    0x3D654  2+4n captain's log {day.w, type, param}
     0x3D5A4    8  governor's mission      0x39BB2 1210  the era's City table, as changed by play
                                           0x3D5B2  160  map-sailing engine state
                                           0x3AFDE  168  42 towns x 4 portrait variants
The log's last entry carries the date (days since the era began, 360-day years).
See analysis/open_data.md.
All values big-endian.

usage: python3 -I savegame.py <SaveGame.PIR> [--json]
       python3 -I savegame.py --edit <in.PIR> <out.PIR> key=value ...             (see EDITABLE; --edit
                                                                                  --help lists the keys)
       python3 -I savegame.py --make-sample <out.PIR> <extracted dir> [Char id]   (synthetic test save)
There is no checksum: ReadSaveGame only checks that every block has its full length, so the editor
patches bytes in place and keeps every block's size. With no edits the output is byte-identical.
"""
import json, os, struct, sys

BLOCKS = [('player', 0x3E4A6, 260), ('party', 0x38010, 28), ('other_parties', 0x3802C, 84),
          ('hidden_sites', 0x3AFC6, 24), ('mission', 0x3D5A4, 8), ('unused_3d758', 0x3D758, 24),
          ('villains', 0x3AFA6, 32), ('prisoners', 0x3A484, 8), ('log', 0x3D654, None),
          ('cities', 0x39BB2, 1210), ('voyage_state', 0x3D5B2, 160), ('portraits', 0x3AFDE, 168)]
NATION = ['Spain', 'England', 'France', 'Holland', 'pirates']
SHIPS = ['Pinnace', 'Sloop', 'Barque', 'Cargo fluyt', 'Merchantman', 'Frigate',
         'War galleon', 'Galleon', 'Fast galleon', 'Fort']
RANKS = ['Mr.', 'Ensign', 'Captain', 'Major', 'Colonel', 'Admiral', 'Baron', 'Count', 'Marquis', 'Duke']
DIFFICULTY = ['Apprentice', 'Journeyman', 'Adventurer', 'Swashbuckler']
SKILL = {1: 'fencing', 2: 'navigation', 3: 'gunnery', 4: 'wit and charm', 5: 'medicine'}
RELATIVE = ['sister', 'father', 'mother', 'uncle']
ECONOMY = ['struggling', 'surviving', 'prospering', 'wealthy']
MISSION = {1: 'deliver a letter', 2: 'deliver secret documents', 3: 'capture a pirate', 4: "free the governor's son"}
MONTHS = ['January', 'February', 'March', 'April', 'May', 'June', 'July', 'August', 'September',
          'October', 'November', 'December']
LOG_TYPES = {1: 'visited', 2: 'promoted', 3: 'plundered', 4: 'captured ship', 5: 'sank ship', 6: 'engaged ship',
             7: 'Inca treasure', 8: 'buried treasure', 9: 'villain sighted', 10: 'war declared', 0x16: 'captured town',
             0x17: 'failed attack', 0x18: 'captured treasure fleet', 0x19: 'captured silver train',
             0x1A: 'rescued relative', 0x1B: 'saved game', 0x24: 'mission failed'}
ERA = {0: 1560, 2: 1600, 3: 1620, 4: 1640, 5: 1660, 6: 1680}


def parse(data):
    assert data[:4] == b'mPir', 'not a Pirates! save (missing "mPir")'
    n = struct.unpack_from('>H', data, 4)[0]
    desc = data[6:6 + n].split(b'\0')[0].decode('mac_roman')
    pos, blocks = 6 + n, {}
    for name, addr, size in BLOCKS:
        if size is None:
            count = struct.unpack_from('>H', data, pos)[0]
            size = 2 + 4 * count
        blocks[name] = data[pos:pos + size]
        pos += size
    return desc, blocks, len(data) - pos


def party(b):
    if len(b) < 28:
        return None
    n = b[0x0e]
    return dict(x=b[0], y=b[1], crew=struct.unpack_from('>H', b, 2)[0], cannon=b[4],
                nation=NATION[b[5]] if b[5] < 5 else b[5], gold=struct.unpack_from('>H', b, 6)[0] * 10,
                food=(b[8] << 8) | b[0x0c], goods_tons=b[9], cargo2_tons=b[10], fleet_points=b[0x0d],
                ship_count=n, morale=b[0x10],
                ships=[dict(type=SHIPS[s & 15] if (s & 15) < len(SHIPS) else s & 15, damage=s >> 4)
                       for s in b[0x13:0x13 + min(n, 8)]])


def decode(desc, blocks):
    p = blocks['player']
    s = lambda a: a - 0x3E4A6
    name = p[s(0x3E4FA):s(0x3E4FA) + 16].split(b'\0')[0].decode('mac_roman')
    era = p[s(0x3E4C4)]
    out = dict(
        description=desc,
        player=dict(
            name=name, difficulty=DIFFICULTY[p[s(0x3E4A7)]] if p[s(0x3E4A7)] < 4 else p[s(0x3E4A7)],
            setup_id=p[s(0x3E4AA)], era=ERA.get(era, era),
            personal_gold=struct.unpack_from('>H', p, s(0x3E4AC))[0] * 10,
            land_acres=p[s(0x3E4AF)] * 50,
            relatives_rescued=p[s(0x3E4B0)],
            next_relative=RELATIVE[p[s(0x3E4B0)]] if p[s(0x3E4B0)] < 4 else None,
            married=bool(p[s(0x3E4BE)]),
            discontent=p[s(0x3E4B1)],
            reputation={NATION[i]: struct.unpack('b', p[s(0x3E4B2) + i:s(0x3E4B2) + i + 1])[0] for i in range(5)},
            rank={NATION[i]: RANKS[v] if v < len(RANKS) else v
                  for i, v in enumerate(p[s(0x3E4B7):s(0x3E4B7) + 4])},
            years_elapsed=p[s(0x3E4BD)], special_skill=SKILL.get(p[s(0x3E4C1)], p[s(0x3E4C1)]),
            nation_matrix=[list(p[s(0x3E4EA) + 4 * r:s(0x3E4EA) + 4 * r + 4]) for r in range(4)]),
        party=party(blocks['party']),
        other_parties=[q for q in (party(blocks['other_parties'][28 * i:28 * i + 28]) for i in range(3))
                       if q and q['ship_count']],
        hidden_sites=[dict(flags=f'0x{b[0]:02x}', x=b[1], y=b[2], nearest_town=b[3])
                      for b in (blocks['hidden_sites'][8 * i:8 * i + 8] for i in range(3))],
        prisoners=[f'0x{v:02x}' for v in blocks['prisoners'] if v])
    m = blocks['mission']
    mt = struct.unpack('b', m[:1])[0]
    out['mission'] = None if mt == 0 else dict(type=MISSION.get(abs(mt), abs(mt)), done=mt < 0,
                                               issuing_town=m[1], target_town=m[2], nation=NATION[m[3] & 3], pirate=m[4])
    out['villains'] = [dict(nation=NATION[(b[0] - 1) & 3], id=b[1], town=b[3] & 63,
                            trail=[t & 0x7f for t in b[4:8]], revealed=[bool(t & 0x80) for t in b[4:8]])
                       for b in (blocks['villains'][8 * i:8 * i + 8] for i in range(4)) if b[0]]
    lg = blocks['log']; n = struct.unpack_from('>H', lg, 0)[0]
    log = []
    for i in range(n):
        day, typ, par = struct.unpack_from('>HBB', lg, 2 + 4 * i)
        log.append(dict(year=ERA.get(era, 1560) + day // 360, month=MONTHS[(day % 360) // 30],
                        event=LOG_TYPES.get(typ, f'type 0x{typ:02x}'), param=par))
    out['log'] = log
    if log:
        out['date'] = f"{log[-1]['month']} {log[-1]['year']}"
    out['portrait_variants'] = blocks['portraits'].hex()
    c = blocks['cities']
    count = struct.unpack_from('>H', c, 32)[0]
    towns = []
    for i in range(count - 2):
        r = c[34 + 28 * i:34 + 28 * (i + 1)]
        towns.append(dict(name=r[12:].split(b'\0')[0].decode('mac_roman'), nation=NATION[r[3]] if r[3] < 5 else r[3],
                          forts=r[4], soldiers=r[5] * 10, citizens=r[6] * 100, gold=r[7] * 1000,
                          economy=ECONOMY[r[8] >> 6], known=bool(r[0] & 0x80), flags=f'0x{r[0]:02x}'))
    out['towns'] = towns
    out['raw_blocks'] = {k: blocks[k].hex() for k in ('unused_3d758', 'voyage_state')}
    return out


def report(d):
    p, q = d['player'], d['party']
    lines = [d['description'].replace('\r', '\n'), '',
             f"Captain {p['name']} ({p['difficulty']}, {p['special_skill']}), era {p['era']}, "
             f"{p['years_elapsed']} years at sea",
             f"Personal wealth {p['personal_gold']} gold, land {p['land_acres']} acres, "
             f"{p['relatives_rescued']} relatives rescued" + (', married' if p['married'] else '')
             + (f", date {d['date']}" if d.get('date') else ''),
             'Rank:       ' + ', '.join(f'{n} {r}' for n, r in p['rank'].items()),
             'Reputation: ' + ', '.join(f'{n} {v:+d}' for n, v in p['reputation'].items()), '',
             f"Party at ({q['x']},{q['y']}): {q['crew']} crew, {q['cannon']} cannon, {q['gold']} gold, "
             f"food {q['food']}, goods {q['goods_tons']} t, morale {q['morale']}",
             '  ships: ' + ', '.join(f"{s['type']}" + (f" (damage {s['damage']})" if s['damage'] else '')
                                     for s in q['ships'])]
    for i, o in enumerate(d['other_parties']):
        lines.append(f"Other party {i + 1}: {o['crew']} crew, {o['ship_count']} ships")
    if d['mission']:
        m = d['mission']
        lines.append(f"Mission: {m['type']} (town {m['issuing_town']} -> {m['target_town']})" + (' - done' if m['done'] else ''))
    for v in d['villains']:
        lines.append(f"Villain {v['id']} in town {v['town']}, trail {v['trail']}")
    if d['log']:
        lines += ['', "Captain's log:"] + [f"  {e['month']} {e['year']}: {e['event']} ({e['param']})" for e in d['log'][-12:]]
    lines += ['', 'Towns:']
    for t in d['towns']:
        lines.append(f"  {t['name']:<16} {t['nation']:<8} forts {t['forts']}  soldiers {t['soldiers']:4}  "
                     f"citizens {t['citizens']:5}  gold {t['gold']:6}  {t['economy']:<10}"
                     + ('  known' if t['known'] else ''))
    return '\n'.join(lines)


def make_sample(path, root, char_id=17):
    """Build a save from a starting setup and its era's City table, as the game state looks
    right after ApplyStartingSetup (0x1BBDE). For testing the reader."""
    res = os.path.join(root, 'resources', 'APIRATES')
    ch = open(os.path.join(res, 'Char', f'{char_id:04d}.bin'), 'rb').read()
    era = struct.unpack_from('>H', ch, 0x4c)[0]
    city = open(os.path.join(res, 'City', f'{era:04d}.bin'), 'rb').read()
    player = bytearray(260); s = lambda a: a - 0x3E4A6
    player[s(0x3E4A7)] = 1
    player[s(0x3E4AA)] = char_id
    player[s(0x3E4B1)] = struct.unpack_from('>H', ch, 0x50)[0] & 0xff
    player[s(0x3E4B2):s(0x3E4B2) + 5] = ch[0x2a:0x2f]
    player[s(0x3E4B7):s(0x3E4B7) + 5] = ch[0x2f:0x34]
    player[s(0x3E4C1)] = 2
    player[s(0x3E4C4)] = era
    player[s(0x3E4EA):s(0x3E4EA) + 16] = ch[0x34:0x44]
    player[s(0x3E4FA):s(0x3E4FA) + 6] = b'Sample'
    party = bytearray(28)
    party[0:2] = ch[0x44:0x46]
    party[2:0x0f] = ch[0x14:0x21]
    party[0x13:0x1b] = ch[0x21:0x29]
    desc = b'Sample in somewhere (1569)\rJourneyman; 0 gold pieces.\0'
    day = struct.unpack_from('>h', ch, 0x4e)[0]
    logblk = struct.pack('>HHBBHBB', 2, max(day, 0), 1, 0, max(day, 0), 0x1B, 0)
    out = bytearray(b'mPir' + struct.pack('>H', len(desc)) + desc)
    for name, addr, size in BLOCKS:
        blk = {'player': player, 'party': party, 'cities': city[:1210].ljust(1210, b'\0'),
               'log': logblk}.get(name, bytes(size or 0))
        out += blk
    open(path, 'wb').write(out)


# ---- editing -------------------------------------------------------------------------------------
P = lambda a: a - 0x3E4A6          # offset in the player block
# key: (block, offset, kind, min, max, scale)    kind: B byte, b signed byte, H word
EDITABLE = {
    'difficulty':     ('player', P(0x3E4A7), 'B', 0, 3, 1),
    'special_skill':  ('player', P(0x3E4C1), 'B', 1, 5, 1),
    'personal_gold':  ('player', P(0x3E4AC), 'H', 0, 655350, 10),
    'land_acres':     ('player', P(0x3E4AF), 'B', 0, 12750, 50),
    'discontent':     ('player', P(0x3E4B1), 'B', 0, 255, 1),
    'relatives_rescued': ('player', P(0x3E4B0), 'B', 0, 4, 1),
    'crew':           ('party', 2, 'H', 0, 9999, 1),
    'cannon':         ('party', 4, 'B', 0, 255, 1),
    'gold':           ('party', 6, 'H', 0, 655350, 10),
    'goods':          ('party', 9, 'B', 0, 255, 1),
    'cargo2':         ('party', 10, 'B', 0, 255, 1),
    'morale':         ('party', 0x10, 'B', 0, 255, 1),
}
for _i, _n in enumerate(NATION):
    EDITABLE[f'reputation.{_n}'] = ('player', P(0x3E4B2) + _i, 'b', -128, 127, 1)
    if _i < 4:
        EDITABLE[f'rank.{_n}'] = ('player', P(0x3E4B7) + _i, 'B', 0, len(RANKS) - 1, 1)
TOWN_FIELDS = {'nation': (3, 0, 4, 1), 'forts': (4, 0, 255, 1), 'soldiers': (5, 0, 2550, 10),
               'citizens': (6, 0, 25500, 100), 'gold': (7, 0, 255000, 1000)}


def edit(data, changes):
    """changes: list of 'key=value'. Returns the new file bytes."""
    desc, blocks, extra = parse(data)
    blocks = {k: bytearray(v) for k, v in blocks.items()}
    name = None
    touched = set()
    for ch in changes:
        key, _, val = ch.partition('=')
        touched.add(key)
        if key == 'name':
            raw = val.encode('mac_roman')
            if not 0 < len(raw) <= 15:
                raise ValueError('name: 1..15 characters')
            o = P(0x3E4FA); blocks['player'][o:o + 16] = raw.ljust(16, b'\0'); name = val
            continue
        if key == 'food':
            v = int(val); assert 0 <= v <= 0xffff, 'food: 0..65535'
            blocks['party'][8], blocks['party'][0x0c] = v >> 8, v & 0xff
            continue
        if key.startswith('ship.'):                     # ship.N.type / ship.N.damage, N = 1..8
            _, n, field = key.split('.'); n = int(n)
            b = blocks['party']
            if not 1 <= n <= 8 or n > b[0x0e] + 1:
                raise ValueError(f'{key}: ship 1..{min(b[0x0e] + 1, 8)} (one past the last adds a ship)')
            o = 0x13 + n - 1
            if field == 'type':
                t = SHIPS.index(val) if val in SHIPS else int(val)
                assert 0 <= t <= 8, 'ship type 0..8'
                b[o] = (b[o] & 0xf0) | t
                b[0x0e] = max(b[0x0e], n)
            elif field == 'damage':
                v = int(val); assert 0 <= v <= 15, 'damage 0..15'
                b[o] = (b[o] & 0x0f) | v << 4
            else:
                raise ValueError(key)
            continue
        if key.startswith('town.'):                     # town.<name>.<field>
            tname, field = key[5:].rsplit('.', 1)         # town names may contain '.'
            c = blocks['cities']; count = struct.unpack_from('>H', c, 32)[0]
            for i in range(count - 2):
                o = 34 + 28 * i
                if c[o + 12:o + 28].split(b'\0')[0].decode('mac_roman').lower() == tname.lower():
                    break
            else:
                raise ValueError(f'no town {tname!r}')
            off, lo, hi, scale = TOWN_FIELDS[field]
            v = NATION.index(val) if field == 'nation' and val in NATION else int(val)
            if not lo <= v <= hi:
                raise ValueError(f'{key}: {lo}..{hi}')
            c[o + off] = v // scale
            continue
        if key not in EDITABLE:
            raise ValueError(f'unknown key {key!r}; editable: name, food, ship.N.type, ship.N.damage, '
                             f'town.<name>.{{{",".join(TOWN_FIELDS)}}}, ' + ', '.join(EDITABLE))
        blk, off, kind, lo, hi, scale = EDITABLE[key]
        if key.startswith('rank.') and not val.lstrip('-').isdigit():
            v = RANKS.index(val)
        else:
            v = int(val)
        if not lo <= v <= hi:
            raise ValueError(f'{key}: {lo}..{hi}')
        struct.pack_into('>' + kind, blocks[blk], off, v // scale)
    # keep the load-menu text in step ("<name> in <town> (<year>)\r<difficulty>; <gold> gold pieces.")
    import re
    p = blocks['player']; q = blocks['party']
    desc2 = desc
    if 'gold' in touched:
        desc2 = re.sub(r'\d+ gold pieces', f"{struct.unpack_from('>H', q, 6)[0] * 10} gold pieces", desc2)
    d = p[P(0x3E4A7)]
    if 'difficulty' in touched and d < 4:
        desc2 = re.sub(r'(\r)(' + '|'.join(DIFFICULTY) + ')', lambda m: m.group(1) + DIFFICULTY[d], desc2)
    if name:
        desc2 = re.sub(r'^[^\r]*? in ', name + ' in ', desc2, count=1)
    raw = desc2.encode('mac_roman') + b'\0' if desc2 != desc else data[6:6 + struct.unpack_from('>H', data, 4)[0]]
    out = bytearray(b'mPir' + struct.pack('>H', len(raw)) + raw)
    for nm, _, _ in BLOCKS:
        out += blocks[nm]
    out += data[len(data) - extra:] if extra else b''
    return bytes(out)


if __name__ == '__main__':
    if sys.argv[1] == '--edit':
        if len(sys.argv) < 4 or '--help' in sys.argv:
            print('keys: name, food, ship.N.type (name or 0..8), ship.N.damage (0..15), town.<name>.<'
                  + '|'.join(TOWN_FIELDS) + '>, ' + ', '.join(EDITABLE))
            sys.exit()
        src, dst = sys.argv[2], sys.argv[3]
        if os.path.abspath(src) == os.path.abspath(dst):
            sys.exit('write to a new file; keep the original save')
        new = edit(open(src, 'rb').read(), sys.argv[4:])
        open(dst, 'wb').write(new)
        print('wrote', dst)
        sys.exit()
    if sys.argv[1] == '--make-sample':
        make_sample(sys.argv[2], sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else 17)
        print('wrote', sys.argv[2])
        sys.exit()
    desc, blocks, extra = parse(open(sys.argv[1], 'rb').read())
    d = decode(desc, blocks)
    if extra:
        d['trailing_bytes'] = extra
    print(json.dumps(d, indent=1, ensure_ascii=False) if '--json' in sys.argv else report(d))
