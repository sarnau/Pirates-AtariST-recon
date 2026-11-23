"""Decode Pirates! 'Anim' resources (scene pictures with animation groups).

Resource = MPS LZW (see mpslzw.py). Decompressed layout (big-endian):
  +0x00 'CA'   +0x02 width  +0x04 height  +0x06 offset of the background bitmap
  +0x08 16 palette words (ST 0RGB, masked with 0x777)
  +0x2A field_2a  +0x2C number of groups  +0x2E group offsets (words)
group: frames, w, h, x, y, field_0a (timing), Pascal name (the animation script,
       e.g. 'abcabc'), padded to even, then one offset word per frame.
bitmap (background and frames): for each row, for each of the 4 planes, Mac PackBits of
       ((w + 15) // 16) * 2 bytes; plane p supplies bit p of the colour index.

Outputs per resource (into <out dir>):
  <id>_<NAME>.png              background (144x112)
  <id>_<NAME>_composite.png    background with frame 0 of every group drawn at (x, y)
  <id>_<NAME>_frames/gNN_<script>_fNN.png   every frame
  anim_index.json              header, palette and group table of every resource

usage: python3 -I anim.py <Anim resource dir> <out dir>
"""
import json, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mpslzw, pngio


def unpackbits(d, pos, n):
    out = bytearray()
    while len(out) < n:
        c = d[pos]; pos += 1
        if c < 128:
            out += d[pos:pos + c + 1]; pos += c + 1
        elif c > 128:
            out += bytes([d[pos]]) * (257 - c); pos += 1
    return bytes(out[:n]), pos


def decode_bitmap(d, pos, w, h):
    bpr = ((w + 15) // 16) * 2
    pix = []
    for _ in range(h):
        planes = []
        for _p in range(4):
            row, pos = unpackbits(d, pos, bpr)
            planes.append(row)
        pix.append([sum(((planes[p][x >> 3] >> (7 - (x & 7))) & 1) << p for p in range(4)) for x in range(w)])
    return pix


def parse(d):
    H = lambda o: struct.unpack_from('>H', d, o)[0]
    assert d[:2] == b'CA', 'not an Anim'
    a = dict(width=H(2), height=H(4), palette=[f'{H(8 + 2 * i) & 0x777:03x}' for i in range(16)],
             field_2a=H(0x2a), groups=[])
    bg = decode_bitmap(d, H(6), a['width'], a['height'])
    frames = []
    for i in range(H(0x2c)):
        go = H(0x2e + 2 * i)
        n, w, h, x, y, f = struct.unpack_from('>6H', d, go)
        nl = d[go + 12]
        name = d[go + 13:go + 13 + nl].decode('mac_roman')
        p = go + 13 + nl; p += p & 1
        a['groups'].append(dict(name=name, x=x, y=y, w=w, h=h, field_0a=f, frames=n))
        frames.append([decode_bitmap(d, H(p + 2 * k), w, h) for k in range(n)])
    return a, bg, frames


def fname(s):
    return re.sub(r'[^A-Za-z0-9_-]', '_', s)


def export(resdir, outdir):
    os.makedirs(outdir, exist_ok=True)
    index = {}
    for f in sorted(os.listdir(resdir)):
        if not f.endswith('.bin'):
            continue
        key = f[:-4]
        d = mpslzw.decompress(open(os.path.join(resdir, f), 'rb').read())
        a, bg, frames = parse(d)
        index[key] = a
        pal = [pngio.st_rgb(int(c, 16)) for c in a['palette']]
        pngio.write(os.path.join(outdir, key + '.png'), bg, pal)
        comp = [row[:] for row in bg]
        fdir = os.path.join(outdir, key + '_frames')
        os.makedirs(fdir, exist_ok=True)
        for gi, (g, fr) in enumerate(zip(a['groups'], frames)):
            for k, pix in enumerate(fr):
                pngio.write(os.path.join(fdir, f"g{gi:02d}_{fname(g['name'])}_f{k:02d}.png"), pix, pal)
            if fr:
                for yy, row in enumerate(fr[0]):
                    if 0 <= g['y'] + yy < a['height']:
                        for xx, v in enumerate(row):
                            if 0 <= g['x'] + xx < a['width']:
                                comp[g['y'] + yy][g['x'] + xx] = v
        pngio.write(os.path.join(outdir, key + '_composite.png'), comp, pal)
    json.dump(index, open(os.path.join(outdir, 'anim_index.json'), 'w'), indent=1)
    return index


if __name__ == '__main__':
    idx = export(sys.argv[1], sys.argv[2])
    print(f'{len(idx)} Anim resources, {sum(sum(g["frames"] for g in a["groups"]) for a in idx.values())} frames')
