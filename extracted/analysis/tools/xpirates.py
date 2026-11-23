"""Decode XPIRATES.REZ: the MPS Labs logo, the title screen and the credits patch.

Layout:
  +0x00 long  offset of the compressed block (0x4824)
  +0x04 16 palette words for the logo
  +0x24 logo: 192x192, ST low-res interleaved (96 bytes per row), shown by the loader at x=64
  +0x4824 MPS LZW block -> 16 palette words, then two bitmaps, each
          {base.l, rowBytes.w, left, top, right, bottom (inclusive)} + raw ST interleaved rows:
          the 320x200 title screen and a 176x77 credits patch at (144, 123).

usage: python3 -I xpirates.py <XPIRATES.REZ> <out dir>
"""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mpslzw, pngio


def st_interleaved(d, pos, w, h, rowbytes):
    pix = []
    for y in range(h):
        row = []
        base = pos + y * rowbytes
        for x in range(w):
            g = base + (x >> 4) * 8; bit = 15 - (x & 15)
            row.append(sum((((d[g + 2 * p] << 8 | d[g + 2 * p + 1]) >> bit) & 1) << p for p in range(4)))
        pix.append(row)
    return pix


def palette(d, pos):
    return [pngio.st_rgb(w & 0x777) for w in struct.unpack_from('>16H', d, pos)]


def bitmap(d, pos):
    rb, l, t, r, b = struct.unpack_from('>5H', d, pos + 4)
    w, h = r - l + 1, b - t + 1
    return dict(x=l, y=t, w=w, h=h, pix=st_interleaved(d, pos + 14, w, h, rb), end=pos + 14 + rb * h)


def export(path, outdir):
    os.makedirs(outdir, exist_ok=True)
    x = open(path, 'rb').read()
    off = struct.unpack_from('>I', x, 0)[0]
    pngio.write(os.path.join(outdir, 'XPIRATES_title_192x192.png'), st_interleaved(x, 0x24, 192, 192, 96), palette(x, 4))
    t = mpslzw.decompress(x[off:])
    open(os.path.join(outdir, 'XPIRATES_tail_decompressed.bin'), 'wb').write(t)
    pal = palette(t, 0)
    scr = bitmap(t, 0x20)
    patch = bitmap(t, scr['end'])
    pngio.write(os.path.join(outdir, f"XPIRATES_screen_{scr['w']}x{scr['h']}.png"), scr['pix'], pal)
    pngio.write(os.path.join(outdir, f"XPIRATES_patch_{patch['w']}x{patch['h']}_at_{patch['x']}_{patch['y']}.png"),
                patch['pix'], pal)
    comb = [row[:] for row in scr['pix']]
    for yy, row in enumerate(patch['pix']):
        comb[patch['y'] + yy][patch['x']:patch['x'] + patch['w']] = row
    pngio.write(os.path.join(outdir, 'XPIRATES_screen_with_patch.png'), comb, pal)
    return scr, patch, len(t)


if __name__ == '__main__':
    s, p, n = export(sys.argv[1], sys.argv[2])
    print(f"logo 192x192, LZW block -> {n} bytes: screen {s['w']}x{s['h']}, patch {p['w']}x{p['h']} at ({p['x']},{p['y']})")
