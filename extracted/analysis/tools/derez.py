"""Write a Pirates! .REZ file (a classic Macintosh resource fork) as Rez source, the text format of Apple's
DeRez / Rez tools, and check such a file against the .REZ it came from.

  python3 -I derez.py <file.REZ> <out.r>          write the .r file, and PiratesTypes.r next to it
  python3 -I derez.py --hex <file.REZ> <out.r>    every resource as hex ('data' statements, DeRez -useDF style)
  python3 -I derez.py --check <file.REZ> <in.r>   compile the .r file with Rez (or, for a --hex file, parse it)
                                                  and compare every resource with the .REZ
  python3 -I derez.py --clean <file.REZ>          make a fork that Rez wrote loadable by the game (below)

The resources come in the order of the file's map. Seven types are written as fields, with the type declarations
in PiratesTypes.r (the .r file includes it), so their text and numbers can be read and changed as text:

  CStr   the string, split at its line ends (\\n is 0x0D in Rez) and wrapped
  CSt#   the strings, numbered
  City   the two routes, then one line per town: flags, x, y, nation, forts, ... name
  Char   one field per line: name, crew, cannon, ..., the ships, reputation, rank, the nation matrix, start points
  Main   the speed table, the AI table, the era values, the ships per nation, the galleon, ...
  PalC   the two tables: colour index and five variants
  MSpr   the BitMap header (rowBytes, hotspot, width, height), then the image as hex

The others (Anim: LZW-packed pictures; Font; Data, whose layout differs by id) are 'data' statements: 16 bytes per
line, as DeRez writes them, with the printable characters (Mac Roman) in a comment. A comment above each says what
the resource holds. The attributes are Rez's keywords (purgeable 0x20, locked 0x10, preload 0x04; the files use no
others). The file starts with a comment on the .REZ file itself: the header, the counts, and the Mac file record in
the 240 bytes the game does not read (docs/resources.md section 1.1). Layouts: docs/resources.md section 4.

Strings: bytes 0x20-0x7E as they are, '"' and '\\' escaped, 0x0D as \\n, all others as \\0xNN (Mac Roman); a line
with such escapes has its text in UTF-8 in a comment. The .r file is UTF-8, but only its comments use more than
ASCII.

To put changed data back (macOS, Xcode command-line tools):
  Rez -useDF -i <folder of PiratesTypes.r> -o APIRATES.REZ APIRATES.r
  python3 -I derez.py --clean APIRATES.REZ
Rez writes a running number into the 4-byte handle field of every reference (and the header and file fields into
the map's first 24 bytes); the game takes a nonzero handle for "already loaded" and uses the number as a handle, so
it quits at once. --clean zeroes those fields, as in the shipped files. Rez lays the data out in map order, unlike
the original APIRATES.REZ; the game finds every resource through the map and does not mind.
"""
import datetime, os, re, shutil, struct, subprocess, sys, tempfile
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
ERAS = {0: 1560, 2: 1600, 3: 1620, 4: 1640, 5: 1660, 6: 1680}
NATIONS = ['Spain', 'England', 'France', 'Holland']
TYPES_FILE = 'PiratesTypes.r'

TYPES = r"""/*
 * PiratesTypes.r: Rez type declarations for the resources of Pirates! (Atari ST, 1989), APIRATES.REZ and
 * BPIRATES.REZ. Written by extracted/analysis/tools/derez.py; the layouts are in docs/resources.md section 4.
 * All values are big-endian. Types not declared here (Anim, Font, Data) are written as 'data' statements.
 */

/* a message: one NUL-terminated string, Mac Roman; \n (0x0D) ends a line, a line starting with a space is a menu
   choice, %s %d %u %h %n %c are filled in, $0-$5 switch the pen colour (docs/resources.md 4.5) */
type 'CStr' {
	cstring;
};

/* a string list: a word count, then the strings (4.6) */
type 'CSt#' {
	integer = $$CountOf(Strings);
	array Strings {
		cstring;
	};
};

/* the towns of an era, ids 0 and 2-6 = gEra (4.7) */
type 'City' {
	array [16] { unsigned byte; };		/* treasureFleetRoute: town indices, 15 and up = away */
	array [16] { unsigned byte; };		/* silverTrainRoute */
	integer = $$CountOf(Towns);
	array Towns {
		hex unsigned byte;		/* flags: 0x01 cargo2 cheap, 0x02 goods cheap, 0x04 food cheap,
						   0x08 cargo2 dear, 0x10 goods dear, 0x20 food dear, 0x40 overland,
						   0x80 known */
		unsigned byte;			/* x (0-159) */
		unsigned byte;			/* y (0-199) */
		unsigned byte;			/* nation: 0 Spain, 1 England, 2 France, 3 Holland */
		unsigned byte;			/* forts */
		unsigned byte;			/* soldiers / 10 */
		unsigned byte;			/* citizens / 100 */
		unsigned byte;			/* gold / 1000 */
		unsigned byte;			/* prosperity (>> 6: struggling ... wealthy) */
		byte;				/* attitude (run time) */
		unsigned byte;			/* villainPresent (run time) */
		unsigned byte;			/* daughter (run time) */
		cstring[16];			/* name */
	};
};

/* a starting setup, ids 1-16, and the famous expeditions, 17-22 (4.8) */
type 'Char' {
	cstring[20];				/* name */
	unsigned integer;			/* crew */
	unsigned byte;				/* cannon */
	unsigned byte;				/* nation */
	unsigned integer;			/* gold / 10 */
	unsigned byte;				/* foodTons */
	unsigned byte;				/* goodsTons */
	unsigned byte;				/* cargo2Tons */
	unsigned byte;				/* unused */
	unsigned byte;				/* foodFrac */
	unsigned byte;				/* fleetPoints */
	unsigned byte;				/* shipCount */
	array [8] { hex unsigned byte; };	/* ships: type in bits 0-3, damage in bits 4-7 */
	unsigned byte;				/* pad */
	array [5] { byte; };			/* reputation: Spain, England, France, Holland, pirates */
	array [5] { byte; };			/* rank */
	array [4] { array [4] { byte; }; };	/* nationMatrix: -1 war, 0 peace, 1 alliance */
	array [4] { unsigned byte; unsigned byte; };	/* startPos: (x, y) */
	integer;				/* era (expeditions) */
	integer;				/* day (expeditions) */
	integer;				/* discontent (expeditions) */
};

/* the per-era tables, ids 0 and 2-6 (4.9) */
type 'Main' {
	array [8] { array [16] { byte; }; };	/* speed[ship type][point of sail]; -1 = cannot sail */
	array [4] { array [27] { unsigned byte; }; };	/* aiManoeuvre[range][27]: 0 close in, 1 broadside,
						   2 run; range row 3 is leftover bytes */
	hex string[12];				/* unusedEC */
	unsigned byte;				/* diplomacyVolatility */
	unsigned byte;				/* spanishEmbargo */
	hex string[6];				/* unusedFA */
	array [4] { array [5] {			/* nationShips[Spain, England, France, Holland][5] */
		unsigned byte; unsigned byte; unsigned byte; unsigned byte;	/* type, nation, crew / 4, guns */
		unsigned byte; unsigned byte; unsigned byte;		/* quality, gold, cargo */
	}; };
	unsigned byte; unsigned byte; unsigned byte; unsigned byte;	/* treasureGalleon: type, nation, crew/4, guns */
	unsigned byte; unsigned byte; unsigned byte;			/* quality, gold, cargo */
	hex string[7];				/* fortShip: scratch, filled at run time */
	array [16] { unsigned byte; };		/* tileEffect: land-battle terrain effect by tile & 15 */
	array [16] { unsigned byte; unsigned byte; };	/* coastStartPos: (x, y) */
	hex string[54];				/* unused1CA */
};

/* colour variations of the picture with the same id (4.4) */
type 'PalC' {
	integer = $$CountOf(TableA);
	array TableA {
		integer;			/* colour index */
		hex integer; hex integer; hex integer; hex integer; hex integer;	/* variants 1-5 */
	};
	integer = $$CountOf(TableB);
	array TableB {
		integer;
		hex integer; hex integer; hex integer; hex integer; hex integer;
	};
};

/* a sprite: a BitMap header, then the 4 planes interleaved and a 1-bit mask (4.2) */
type 'MSpr' {
	hex unsigned longint;			/* baseAddr (0) */
	integer;				/* rowBytes */
	integer; integer;			/* hotspot x, y */
	integer; integer;			/* width, height */
	hex string;				/* the image and the mask */
};
"""

STRUCTURED = {'CStr', 'CSt#', 'City', 'Char', 'Main', 'PalC', 'MSpr'}


def mac(b):
    return b.decode('mac_roman')


def comment_text(s):
    """s made safe inside /* */: control characters as '.', and no '*/'"""
    s = ''.join(c if c >= ' ' and c != '\x7f' else '.' for c in s)
    return s.replace('*/', '*.')


def describe(letter, typ, rid, body):
    """comment lines on what a resource written as hex holds"""
    if typ == 'Font':
        return [f'{len(body) // 32} map tiles of 8 x 8 pixels, 32 bytes each (8 rows of 4 bytes, one per plane)']
    if typ == 'Data':
        return [DATA_NOTES.get((letter, rid), 'data')]
    if typ == 'Anim':
        u = mpslzw.decompress(body)
        g = struct.unpack_from('>H', u, 0x2C)[0]
        scripts = []
        for i in range(g):
            go = struct.unpack_from('>H', u, 0x2E + 2 * i)[0]
            scripts.append(mac(u[go + 13:go + 13 + u[go + 12]]))
        w, ht = struct.unpack_from('>HH', u, 2)
        lines = [f'picture: MPS LZW (maximum code width {body[1]}), unpacks to {len(u)} bytes: '
                 f"'CA', {w} x {ht}, {g} animation groups"]
        if scripts:
            lines.append('  scripts: ' + ' | '.join(scripts))
        return lines
    return []


def hexlines(body, indent='\t'):
    out = []
    for i in range(0, len(body), 16):
        chunk = body[i:i + 16]
        hx = ' '.join(chunk[j:j + 2].hex().upper() for j in range(0, len(chunk), 2))
        txt = comment_text(''.join(mac(bytes([c])) if c >= 0x20 else '.' for c in chunk))
        out.append(f'{indent}$"{hx}"'.ljust(53 + len(indent)) + f' /* {txt} */')
    return out


def esc(b):
    """one byte as it goes into a Rez string"""
    if b == 0x22:
        return '\\"'
    if b == 0x5C:
        return '\\\\'
    if b == 0x0D:
        return '\\n'
    if 0x20 <= b < 0x7F:
        return chr(b)
    return '\\0x%02X' % b


def literals(b, width=72):
    """a byte string (without its NUL) as Rez string literals: one per line end, long ones wrapped at spaces.
    A list of (literal, comment): the comment is the UTF-8 text if the literal needs escapes, else None"""
    pieces = []
    for k, part in enumerate(b.split(b'\r')):
        last = k == len(b.split(b'\r')) - 1
        words = re.split(rb'(?<= )', part) if part else [b'']
        line = b''
        for w in words:
            if line and len(line) + len(w) > width:
                pieces.append(line)
                line = b''
            line += w
        pieces.append(line + (b'' if last else b'\r'))
    out = []
    for p in pieces:
        lit = '"' + ''.join(esc(c) for c in p) + '"'
        cmt = comment_text(mac(p.replace(b'\r', b''))) if any(not (0x20 <= c < 0x7F) and c != 0x0D for c in p) \
            else None
        out.append((lit, cmt))
    return out


def lit_line(lit, cmt, sep='', col=0):
    """a literal with its separator, and its comment (at column col, or after two spaces)"""
    t = lit + sep
    return t if cmt is None else t.ljust(col) + '  /* ' + cmt + ' */'


def field(value, comment, last=False):
    """one field of a structured resource: the value, its comma, and a comment at column 44 (or later)"""
    t = '\t' + value + ('' if last else ',')
    return t + ' ' * max(2, 44 - len(t) - 3) + '/* ' + comment + ' */'


def rez_string(s):
    return '"' + ''.join(esc(c) for c in s.encode('mac_roman')) + '"'


def nums(vals, sep='; '):
    return sep.join(str(v) for v in vals)


def structured(letter, typ, rid, body):
    """the body of a resource statement for a declared type, as lines (without the braces)"""
    B = lambda o: body[o]
    H = lambda o: struct.unpack_from('>H', body, o)[0]
    h = lambda o: struct.unpack_from('>h', body, o)[0]
    sb = lambda o: struct.unpack_from('>b', body, o)[0]
    if typ == 'CStr':
        return ['\t' + lit_line(l, c, '', 78) for l, c in literals(body[:body.index(b'\0')])]
    if typ == 'CSt#':
        n = H(0)
        strs = body[2:].split(b'\0')[:n]
        out = [f'\t{{\t/* {n} strings */']
        for i, s in enumerate(strs):
            lits = literals(s)
            sep = ';' if i < n - 1 else ''
            for k, (l, c) in enumerate(lits):
                lead = f'\t\t/* {i} */ ' if k == 0 else '\t\t' + ' ' * len(f'/* {i} */ ')
                out.append(lead + lit_line(l, c, sep if k == len(lits) - 1 else ''))
        out.append('\t}')
        return out
    if typ == 'City':
        n = H(32)
        out = [f'\t{{ {nums(body[0:16])} }},\t/* treasure fleet route (town indices; 15 and up = away) */',
               f'\t{{ {nums(body[16:32])} }},\t/* silver train route */',
               f'\t{{\t/* {n} towns: flags, x, y, nation, forts, soldiers/10, citizens/100, gold/1000, prosperity, '
               f'attitude, villainPresent, daughter, name */']
        for i in range(n):
            o = 34 + 28 * i
            name = body[o + 12:o + 28].split(b'\0')[0]
            vals = [f'${body[o]:02X}'] + [str(x) for x in body[o + 1:o + 9]] + [str(sb(o + 9))] + \
                [str(x) for x in body[o + 10:o + 12]]
            l, c = literals(name)[0]
            out.append(f'\t\t/* {i:2} */ ' + ', '.join(vals) + ', ' + lit_line(l, c, ';' if i < n - 1 else ''))
        out.append('\t}')
        return out
    if typ == 'Char':
        f = []
        l, c = literals(body[:20].split(b'\0')[0])[0]
        f.append((l, 'name' + (f': {c}' if c else '')))
        f.append((str(H(20)), 'crew'))
        f.append((str(B(22)), 'cannon'))
        f.append((str(B(23)), 'nation (0 Spain, 1 England, 2 France, 3 Holland)'))
        f.append((str(H(24)), 'gold / 10'))
        for o, nm in ((26, 'foodTons'), (27, 'goodsTons'), (28, 'cargo2Tons'), (29, 'unused'), (30, 'foodFrac'),
                      (31, 'fleetPoints'), (32, 'shipCount')):
            f.append((str(B(o)), nm))
        f.append(('{ ' + nums([f'${x:02X}' for x in body[33:41]]) + ' }', 'ships: type in bits 0-3, damage in 4-7'))
        f.append((str(B(41)), 'pad'))
        f.append(('{ ' + nums(struct.unpack_from('>5b', body, 42)) + ' }',
                  'reputation: Spain, England, France, Holland, pirates'))
        f.append(('{ ' + nums(struct.unpack_from('>5b', body, 47)) + ' }', 'rank'))
        m = struct.unpack_from('>16b', body, 52)
        f.append(('{ ' + '; '.join('{ ' + nums(m[4 * r:4 * r + 4]) + ' }' for r in range(4)) + ' }',
                  'nationMatrix: -1 war, 0 peace, 1 alliance'))
        f.append(('{ ' + '; '.join(f'{body[68 + 2 * k]}, {body[69 + 2 * k]}' for k in range(4)) + ' }',
                  'startPos: (x, y)'))
        f.append((str(h(76)), 'era (expeditions)'))
        f.append((str(h(78)), 'day (expeditions)'))
        f.append((str(h(80)), 'discontent (expeditions)'))
        return [field(v, c, i == len(f) - 1) for i, (v, c) in enumerate(f)]
    if typ == 'Main':
        sp = struct.unpack_from('>128b', body, 0)
        out = ['\t{\t/* speed[ship type][point of sail]; -1 = cannot sail */']
        out += [f'\t\t/* {r} */ {{ {nums(sp[16 * r:16 * r + 16])} }}' + (';' if r < 7 else '') for r in range(8)]
        out += ['\t},', '\t{\t/* aiManoeuvre[range][27]: 0 close in, 1 broadside, 2 run; row 3 is leftover bytes */']
        out += [f'\t\t/* {r} */ {{ {nums(body[128 + 27 * r:155 + 27 * r])} }}' + (';' if r < 3 else '')
                for r in range(4)]
        out += ['\t},',
                f'\t$"{body[0xEC:0xF8].hex().upper()}",'.ljust(44) + '/* unusedEC */',
                f'\t{B(0xF8)},'.ljust(44) + '/* diplomacyVolatility */',
                f'\t{B(0xF9)},'.ljust(44) + '/* spanishEmbargo */',
                f'\t$"{body[0xFA:0x100].hex().upper()}",'.ljust(44) + '/* unusedFA */',
                '\t{\t/* nationShips: type, nation, crew/4, guns, quality, gold, cargo */']
        for nat in range(4):
            out.append(f'\t\t{{\t/* {NATIONS[nat]} */')
            for k in range(5):
                r = body[0x100 + 35 * nat + 7 * k:0x107 + 35 * nat + 7 * k]
                out.append('\t\t\t' + ', '.join(str(x) for x in r) + (';' if k < 4 else ''))
            out.append('\t\t}' + (';' if nat < 3 else ''))
        out += ['\t},',
                f'\t{", ".join(str(x) for x in body[0x18C:0x193])},'.ljust(44) +
                '/* treasureGalleon: type, nation, crew/4, guns, quality, gold, cargo */',
                f'\t$"{body[0x193:0x19A].hex().upper()}",'.ljust(44) + '/* fortShip: scratch, filled at run time */',
                f'\t{{ {nums(body[0x19A:0x1AA])} }},'.ljust(44) + '/* tileEffect */',
                '\t{ ' + '; '.join(f'{body[0x1AA + 2 * k]}, {body[0x1AB + 2 * k]}' for k in range(16)) + ' },'
                '\t/* coastStartPos: (x, y) */',
                '\t$"' + body[0x1CA:0x200].hex().upper() + '"\t/* unused1CA */']
        return out
    if typ == 'PalC':
        out = []
        o = 0
        for t in 'AB':
            n = H(o)
            o += 2
            out.append(f'\t{{\t/* table {t}: colour index, variants 1-5 */')
            for k in range(n):
                v = struct.unpack_from('>6H', body, o)
                o += 12
                out.append('\t\t' + ', '.join([str(v[0])] + [f'${x:04X}' for x in v[1:]]) + (';' if k < n - 1 else ''))
            out.append('\t}' + (',' if t == 'A' else ''))
        return out
    if typ == 'MSpr':
        return [f'\t${struct.unpack_from(">I", body, 0)[0]:08X},'.ljust(44) + '/* baseAddr */',
                f'\t{h(4)},'.ljust(44) + '/* rowBytes */',
                f'\t{h(6)}, {h(8)},'.ljust(44) + '/* hotspot x, y */',
                f'\t{h(10)}, {h(12)},'.ljust(44) + '/* width, height */',
                '\t/* the 4 planes interleaved, then the 1-bit mask */'] + hexlines(body[14:])
    raise ValueError(typ)


def header_comment(path, d, res, hexonly):
    do, mo, dl, ml = struct.unpack_from('>IIII', d, 0)
    counts = {}
    for typ, *_ in res:
        counts[typ] = counts.get(typ, 0) + 1
    rec = d[0x30:0x80]
    name = mac(rec[1:1 + rec[0]])
    ftype, creator, flags, v, hh = struct.unpack_from('>4s4sHhh', d, 0x42)
    date, length = struct.unpack_from('>I4xI', d, 0x72)
    when = datetime.datetime(1904, 1, 1) + datetime.timedelta(seconds=date)
    base = os.path.basename(path)
    out = [
        '/*',
        f' * {base}: {len(d)} bytes, a Macintosh resource fork (docs/resources.md).',
        f' * Written by extracted/analysis/tools/derez.py; Rez source, in the order of the resource map.',
        ' *',
        f' * header: dataOffset 0x{do:X}, mapOffset 0x{mo:X}, dataLength {dl}, mapLength {ml}',
        f' * {len(res)} resources: ' + ', '.join(f"{t} {n}" for t, n in counts.items()),
        f' * Mac file record at 0x30 (not read by the game): name "{name}", type \'{mac(ftype)}\', '
        f'creator \'{mac(creator)}\',',
        f' *   Finder flags 0x{flags:04X}, icon at ({v}, {hh}), date {when:%d %b %Y %H:%M:%S}, file length {length}',
        ' *',
        ' * To build the file again (macOS, Xcode command-line tools), then make it loadable by the game:',
        f' *   Rez -useDF {"" if hexonly else "-i <this folder> "}-o {base} {os.path.splitext(base)[0]}.r',
        f' *   python3 -I extracted/analysis/tools/derez.py --clean {base}',
        ' */',
        '',
    ]
    if not hexonly:
        out += [f'#include "{TYPES_FILE}"', '']
    return out


def derez(path, hexonly=False):
    d = open(path, 'rb').read()
    letter = os.path.basename(path)[0].upper()
    res = list(rez.resources(d))
    out = header_comment(path, d, res, hexonly)
    for typ, rid, name, attr, body in res:
        args = [str(rid)] + ([rez_string(name)] if name is not None else [])
        args += [kw for bit, kw in ATTRS if attr & bit]
        if attr & ~sum(b for b, _ in ATTRS):
            args.append('$%02X' % attr)
        if hexonly or typ not in STRUCTURED:
            for line in describe(letter, typ, rid, body):
                out.append('/* ' + comment_text(line) + ' */')
            out.append(f"data '{typ}' ({', '.join(args)}) {{")
            out += hexlines(body)
        else:
            era = f'\t/* {ERAS[rid]} */' if typ in ('City', 'Main') and rid in ERAS else ''
            out.append(f"resource '{typ}' ({', '.join(args)}) {{{era}")
            out += structured(letter, typ, rid, body)
        out.append('};')
        out.append('')
    return '\n'.join(out)


STMT = re.compile(r"^data '(.{4})' \((-?\d+)((?:, [^,)]+)*)\) \{\n(.*?)^\};", re.M | re.S)


def unesc(s):
    return re.sub(r'\\(0x[0-9A-Fa-f]{2}|n|"|\\)',
                  lambda k: {'n': '\r', '"': '"', '\\': '\\'}.get(k.group(1)) or
                  bytes([int(k.group(1)[2:], 16)]).decode('mac_roman'), s)


def parse_r(text):
    """the data statements of a --hex .r file: (type, id, name, attributes, bytes)"""
    for m in STMT.finditer(text):
        typ, rid, rest, body = m.group(1), int(m.group(2)), m.group(3), m.group(4)
        name, attr = None, 0
        for a in [x.strip() for x in rest.split(',') if x.strip()]:
            if a.startswith('"'):
                name = unesc(a[1:-1])
            elif a.startswith('$'):
                attr |= int(a[1:], 16)
            else:
                attr |= dict((kw, bit) for bit, kw in ATTRS)[a]
        hx = ''.join(re.findall(r'\$"([0-9A-Fa-f ]*)"', body)).replace(' ', '')
        yield typ, rid, name, attr, bytes.fromhex(hx)


def compile_r(rpath):
    """the resources of a .r file, compiled with Apple's Rez"""
    if not shutil.which('Rez'):
        sys.exit('derez.py --check: a .r file with resource statements needs Apple\'s Rez (macOS)')
    with tempfile.TemporaryDirectory() as t:
        out = os.path.join(t, 'out.rsrc')
        subprocess.run(['Rez', '-useDF', '-i', os.path.dirname(os.path.abspath(rpath)), '-o', out, rpath],
                       check=True)
        return list(rez.resources(open(out, 'rb').read()))


def check(path, rpath):
    want = list(rez.resources(open(path, 'rb').read()))
    text = open(rpath, encoding='utf-8').read()
    got = compile_r(rpath) if re.search(r"^resource '", text, re.M) else list(parse_r(text))
    bad = [a[:2] for a, b in zip(want, got) if a != b]
    n = len(bad) + abs(len(want) - len(got))
    print(f'{rpath}: {len(got)} resources, {n} differ from {path}' + (f': {bad[:8]}' if bad else ''))
    return n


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


def write(path, rpath, hexonly=False):
    open(rpath, 'w', encoding='utf-8').write(derez(path, hexonly))
    if not hexonly:
        open(os.path.join(os.path.dirname(os.path.abspath(rpath)), TYPES_FILE), 'w', encoding='utf-8').write(TYPES)
    print(f'{path} -> {rpath}')


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == '--check':
        sys.exit(1 if check(a[1], a[2]) else 0)
    if a[0] == '--clean':
        sys.exit(clean(a[1]))
    if a[0] == '--hex':
        write(a[1], a[2], True)
    else:
        write(a[0], a[1])
