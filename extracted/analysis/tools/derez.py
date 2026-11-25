"""Write a Pirates! .REZ file (a classic Macintosh resource fork) as Rez source, the text format of Apple's
DeRez / Rez tools, and check such a file against the .REZ it came from.

  python3 -I derez.py <file.REZ> <out.r>        write the .r file
  python3 -I derez.py --check <file.REZ> <in.r> parse the .r file back and compare every resource
  python3 -I derez.py --clean <file.REZ>        make a fork that Rez wrote loadable by the game (below)

Each resource becomes one statement, in the order of the file's map:

  data 'MSpr' (160, "HIM00", locked, preload) {
      $"0000 0000 0008 0003 0000 0010 0012 ..."            /* ............ */
  };

16 bytes per line, as DeRez writes them, with the printable characters (Mac Roman) in a comment. The attributes
are Rez's keywords (purgeable 0x20, locked 0x10, preload 0x04; the files use no others). Rez can compile the file
back into a resource fork; the game only needs the types, ids, attributes and data of such a fork (docs/resources.md
section 8). Above each statement a comment says what the resource holds: the text of a CStr, the strings of a
CSt#, the header of a sprite, the unpacked header and the scripts of a picture, and so on. The file starts with a
comment on the .REZ file itself: the header, the counts, and the Mac file record in the 240 bytes the game does
not read (docs/resources.md section 1.1).

The .r file is UTF-8: names and data are ASCII and hex; only the comments carry Mac Roman text, converted.

To put changed data back: `Rez -useDF -o APIRATES.REZ APIRATES.r` (macOS, Xcode command-line tools), then
`derez.py --clean APIRATES.REZ`. Rez writes a running number into the 4-byte handle field of every reference (and
the header and file fields into the map's first 24 bytes); the game takes a nonzero handle for "already loaded"
and uses the number as a handle, so it crashes or quits at once. --clean zeroes those fields, as in the shipped
files. Rez lays the data out in map order, unlike the original APIRATES.REZ; the game finds every resource through
the map and does not mind.
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rez, mpslzw

ATTRS = [(0x40, 'sysheap'), (0x20, 'purgeable'), (0x10, 'locked'), (0x08, 'protected'), (0x04, 'preload'),
         (0x02, 'changed')]
DATA_NOTES = {  # (file letter, id) -> what the Data resource is (docs/resources.md section 4.10)
    ('A', 0): 'DATA_INTRO_SCRIPTS: the 17 intro scripts, each ended by 0xFF',
    ('A', 1): 'DATA_FENCING_MOVES: the joystick map (16 bytes), 39 fencer states of 24 bytes, 72 unused bytes',
    ('B', 2): 'DATA_HIDDEN_SITE_POINTS: 112 (x, y) map points',
    ('A', 3): 'DATA_MAP_BLOCKS: 256 terrain blocks of 8 rows (2 bits per map point)',
    ('A', 4): 'DATA_MAP_BLOCK_GRID: 40 x 25 block numbers (1,000 used, 24 zero)',
}


def mac(b):
    return b.decode('mac_roman')


def comment_text(s):
    """s made safe inside /* */: control characters as '.', and no '*/'"""
    s = ''.join(c if c >= ' ' and c != '\x7f' else '.' for c in s)
    return s.replace('*/', '*.')


def cstrings(b):
    return [mac(x) for x in b.split(b'\0')]


def describe(letter, typ, rid, body):
    """comment lines on what the resource holds"""
    H = lambda o: struct.unpack_from('>H', body, o)[0]
    h = lambda o: struct.unpack_from('>h', body, o)[0]
    if typ == 'CStr':
        text = cstrings(body)[0]
        return ['text (\\r = new line):'] + ['  ' + line for line in text.split('\r')]
    if typ == 'CSt#':
        n = H(0)
        strs = cstrings(body[2:])[:n]
        return [f'{n} strings:'] + [f'  {i}: {s}' for i, s in enumerate(strs)]
    if typ == 'MSpr':
        return [f'sprite: BitMap rowBytes {H(4)}, hotspot ({h(6)}, {h(8)}), {H(10)} x {H(12)} pixels; '
                f'4 planes interleaved, then a 1-bit mask']
    if typ == 'Font':
        return [f'{len(body) // 32} map tiles of 8 x 8 pixels, 32 bytes each (8 rows of 4 bytes, one per plane)']
    if typ == 'PalC':
        a = H(0)
        b = H(2 + 12 * a)
        return [f'colour variations: table A {a} entries, table B {b} entries '
                f'(colour index, variants 1-5)']
    if typ == 'City':
        n = H(32)
        names = [mac(body[34 + 28 * i + 12:34 + 28 * i + 28].split(b'\0')[0]) for i in range(n)]
        return [f'the towns of an era: 16 treasure-fleet stops, 16 silver-train stops, {n} records of 28 bytes:']\
            + ['  ' + ', '.join(names[i:i + 8]) for i in range(0, n, 8)]
    if typ == 'Char':
        return ['starting setup: ' + mac(body[:20].split(b'\0')[0])]
    if typ == 'Main':
        return ['the per-era tables (512 bytes)']
    if typ == 'Data':
        return [DATA_NOTES.get((letter, rid), 'data')]
    if typ == 'Anim':
        u = mpslzw.decompress(body)
        g = struct.unpack_from('>H', u, 0x2C)[0]
        scripts = []
        for i in range(g):
            go = struct.unpack_from('>H', u, 0x2E + 2 * i)[0]
            n = u[go + 12]
            scripts.append(mac(u[go + 13:go + 13 + n]))
        w, ht = struct.unpack_from('>HH', u, 2)
        lines = [f'picture: MPS LZW (maximum code width {body[1]}), unpacks to {len(u)} bytes: '
                 f"'CA', {w} x {ht}, {g} animation groups"]
        if scripts:
            lines.append('  scripts: ' + ' | '.join(scripts))
        return lines
    return []


def hexlines(body):
    out = []
    for i in range(0, len(body), 16):
        chunk = body[i:i + 16]
        hx = ' '.join(chunk[j:j + 2].hex().upper() for j in range(0, len(chunk), 2))
        txt = comment_text(''.join(mac(bytes([c])) if c >= 0x20 else '.' for c in chunk))
        out.append(f'\t$"{hx}"'.ljust(54) + f' /* {txt} */')
    return out


def rez_string(s):
    out = ''
    for c in s:
        if c in '"\\':
            out += '\\' + c
        elif ' ' <= c < '\x7f':
            out += c
        else:
            out += '\\0x%02X' % c.encode('mac_roman')[0]
    return '"' + out + '"'


def header_comment(path, d, res):
    do, mo, dl, ml = struct.unpack_from('>IIII', d, 0)
    counts = {}
    for typ, *_ in res:
        counts[typ] = counts.get(typ, 0) + 1
    rec = d[0x30:0x80]
    name = mac(rec[1:1 + rec[0]])
    ftype, creator, flags, v, hh = struct.unpack_from('>4s4sHhh', d, 0x42)
    date, length = struct.unpack_from('>I4xI', d, 0x72)
    import datetime
    when = datetime.datetime(1904, 1, 1) + datetime.timedelta(seconds=date)
    return [
        f'/*',
        f' * {os.path.basename(path)}: {len(d)} bytes, a Macintosh resource fork (docs/resources.md).',
        f' * Written by extracted/analysis/tools/derez.py; Rez source, in the order of the resource map.',
        f' *',
        f' * header: dataOffset 0x{do:X}, mapOffset 0x{mo:X}, dataLength {dl}, mapLength {ml}',
        f' * {len(res)} resources: ' + ', '.join(f"{t} {n}" for t, n in counts.items()),
        f' * Mac file record at 0x30 (not read by the game): name "{name}", type \'{mac(ftype)}\', '
        f'creator \'{mac(creator)}\',',
        f' *   Finder flags 0x{flags:04X}, icon at ({v}, {hh}), date {when:%d %b %Y %H:%M:%S}, file length {length}',
        f' */',
        '',
    ]


def derez(path):
    d = open(path, 'rb').read()
    letter = os.path.basename(path)[0].upper()
    res = list(rez.resources(d))
    out = header_comment(path, d, res)
    for typ, rid, name, attr, body in res:
        for line in describe(letter, typ, rid, body):
            out.append('/* ' + comment_text(line) + ' */')
        args = [str(rid)] + ([rez_string(name)] if name is not None else [])
        args += [kw for bit, kw in ATTRS if attr & bit]
        if attr & ~sum(b for b, _ in ATTRS):
            args.append('$%02X' % attr)
        out.append(f"data '{typ}' ({', '.join(args)}) {{")
        out += hexlines(body)
        out.append('};')
        out.append('')
    return '\n'.join(out)


STMT = re.compile(r"^data '(.{4})' \((-?\d+)((?:, [^,)]+)*)\) \{\n(.*?)^\};", re.M | re.S)


def parse_r(text):
    """the data statements of a .r file: (type, id, name, attributes, bytes)"""
    for m in STMT.finditer(text):
        typ, rid, rest, body = m.group(1), int(m.group(2)), m.group(3), m.group(4)
        name, attr = None, 0
        for a in [x.strip() for x in rest.split(',') if x.strip()]:
            if a.startswith('"'):
                s = a[1:-1]
                name = re.sub(r'\\0x([0-9A-Fa-f]{2})', lambda k: bytes([int(k.group(1), 16)]).decode('mac_roman'),
                              s).replace('\\"', '"').replace('\\\\', '\\')
            elif a.startswith('$'):
                attr |= int(a[1:], 16)
            else:
                attr |= dict((kw, bit) for bit, kw in ATTRS)[a]
        hx = ''.join(re.findall(r'\$"([0-9A-Fa-f ]*)"', body)).replace(' ', '')
        yield typ, rid, name, attr, bytes.fromhex(hx)


def check(path, rpath):
    want = list(rez.resources(open(path, 'rb').read()))
    got = list(parse_r(open(rpath, encoding='utf-8').read()))
    bad = sum(1 for a, b in zip(want, got) if a != b) + abs(len(want) - len(got))
    print(f'{rpath}: {len(got)} resources, {bad} differ from {path}')
    return bad


def clean(path):
    """zero the map fields the game fills in itself: map +0..+23 and the handle of every reference"""
    d = bytearray(open(path, 'rb').read())
    do, mo, dl, ml = struct.unpack_from('>IIII', d, 0)
    d[mo:mo + 24] = bytes(24)
    tl = struct.unpack_from('>H', d, mo + 24)[0]
    ntypes = struct.unpack_from('>H', d, mo + tl)[0] + 1
    n = 0
    for i in range(ntypes):
        typ, cnt, ref = struct.unpack_from('>4sHH', d, mo + tl + 2 + 8 * i)
        for j in range(cnt + 1):
            at = mo + tl + ref + 12 * j + 8
            d[at:at + 4] = bytes(4)
            n += 1
    open(path, 'wb').write(d)
    print(f'{path}: map header and {n} handle fields zeroed')


if __name__ == '__main__':
    if sys.argv[1] == '--check':
        sys.exit(1 if check(sys.argv[2], sys.argv[3]) else 0)
    if sys.argv[1] == '--clean':
        sys.exit(clean(sys.argv[2]))
    open(sys.argv[2], 'w', encoding='utf-8').write(derez(sys.argv[1]))
    print(f'{sys.argv[1]} -> {sys.argv[2]}')
