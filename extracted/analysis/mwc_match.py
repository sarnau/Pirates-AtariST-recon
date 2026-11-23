"""Match Mark Williams C (Atari ST) library modules against a relocated program image.

usage: mwc_match.py <image.bin> <text_start> <text_end> <data_end> <lib.a|crts0.o> ...
Image base is 0x10000. Prints JSON with every matched module, the names of the
symbols it defines (text and data) and the externals it references.

Archive: Coherent ar (magic 0xFF5D), 28-byte member headers, no padding.
Object (l.out, 68000): 48-byte header, 9 segment sizes as PDP-11 longs,
segments in order SHRI PRVI (BSSI) SHRD PRVD (BSSD) DEBUG SYM REL.
Symbols: name[16], type (LE short: 0x10 global, low nibble = segment, 10 = undefined), value.
Relocation: opcode byte (0x40 long / 0x20 word, 0x10 PC-rel, low nibble = segment, 7 = symbol),
PDP long address, then a LE short symbol index for symbol-based entries.
"""
import json, struct, sys

BASE = 0x10000

def pl(b, o):
    hi, lo = struct.unpack_from('<HH', b, o)
    return hi << 16 | lo

def members(path):
    d = open(path, 'rb').read()
    if d[:2] == b'\x07\x01':                        # bare object file
        yield path.rsplit('/', 1)[-1], d
        return
    assert d[:2] == b'\x5d\xff', path
    o = 2
    while o + 28 <= len(d):
        name = d[o:o+14].split(b'\0')[0].decode('latin-1')
        size = pl(d, o + 24)
        yield name, d[o+28:o+28+size]
        o += 28 + size

def parse_obj(m):
    if len(m) < 48 or m[:2] != b'\x07\x01':
        return None
    seg = [pl(m, 8 + 4*i) for i in range(9)]
    p = 48
    parts = {}
    for i, s in enumerate(seg):
        if i in (2, 5):           # BSS: no file data
            continue
        parts[i] = m[p:p+s]; p += s
    syms = []
    sd = parts[7]
    for k in range(0, len(sd) - 21, 22):
        name = sd[k:k+16].split(b'\0')[0].decode('latin-1')
        typ = struct.unpack_from('<H', sd, k + 16)[0]
        val = pl(sd, k + 18)
        syms.append((name, typ, val))
    rel = []
    rd = parts[8]; q = 0
    while q < len(rd):
        op = rd[q]; addr = pl(rd, q + 1); q += 5
        sym = None
        if op & 0x0f == 7:
            sym = struct.unpack_from('<H', rd, q)[0]; q += 2
        rel.append((op, addr, sym))
    text = parts[0] + parts[1]
    return dict(seg=seg, text=text, data=parts[3] + parts[4], syms=syms, rel=rel)

def cname(n):
    return n[:-1] if n.endswith('_') else n

def main():
    img = open(sys.argv[1], 'rb').read()
    ts, te, de = (int(x, 16) for x in sys.argv[2:5])
    text = img[ts-BASE:te-BASE]
    out = []
    for lib in sys.argv[5:]:
        for mname, m in members(lib):
            o = parse_obj(m)
            if not o or len(o['text']) < 6:
                continue
            t = bytearray(o['text']); mask = bytearray(b'\xff' * len(t))
            for op, addr, sym in o['rel']:
                if addr < len(t):                      # text relocations only
                    n = 4 if op & 0x40 else 2
                    for k in range(n):
                        if addr + k < len(t): mask[addr + k] = 0
            # anchor on the longest unmasked run
            best, run, start = (0, 0), 0, 0
            for i, mk in enumerate(mask + b'\0'):
                if mk: run += 1
                else:
                    if run > best[1] - best[0]: best = (i - run, i)
                    run = 0
            a0, a1 = best
            if a1 - a0 < 4:
                continue
            anchor = bytes(t[a0:a1]); hits = []
            p = text.find(anchor)
            while p >= 0:
                s = p - a0
                if s >= 0 and s + len(t) <= len(text) and s % 2 == 0 and \
                   all(mask[i] == 0 or text[s+i] == t[i] for i in range(len(t))):
                    hits.append(ts + s)
                p = text.find(anchor, p + 1)
            for h in hits:
                names = {}
                tlen = len(o['text']); dlen = len(o['data'])
                for name, typ, val in o['syms']:
                    segno = typ & 0x0f
                    if segno in (0, 1) and typ & 0x10:
                        names[h + val] = cname(name)
                ext = {}
                # data/symbol references from relocated longs
                dbase = None
                for op, addr, sym in o['rel']:
                    if addr + 4 > tlen or not op & 0x40:
                        continue
                    v = struct.unpack_from('>I', img, h - BASE + addr)[0]
                    stored = struct.unpack_from('>I', o['text'], addr)[0]
                    if op & 0x0f == 7 and sym is not None and sym < len(o['syms']):
                        sn, st, sv = o['syms'][sym]
                        if st & 0x0f == 10 or st & 0x0f not in (0, 1):   # external or data symbol
                            ext[cname(sn)] = v - stored
                    elif op & 0x0f in (3, 4) and dbase is None:
                        # stored value is relative to the start of this module's data, after text
                        dbase = v - (stored - tlen) if stored >= tlen else v - stored
                if dbase is not None:
                    for name, typ, val in o['syms']:
                        if typ & 0x0f in (3, 4, 5) and typ & 0x10:
                            names[dbase + val - tlen] = cname(name)
                out.append(dict(lib=lib.rsplit('/', 1)[-1], module=mname, addr=h, size=len(t),
                                names={f'{k:#x}': v for k, v in sorted(names.items())},
                                externals={k: f'{v:#x}' for k, v in sorted(ext.items())}))
    json.dump(out, sys.stdout, indent=1)

if __name__ == '__main__':
    main()
