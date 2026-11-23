"""Re-render the MSpr sprites and the map font with the game's own palette.

The game sets its standard palette from PIRATES.DAT 0x37538 (via Setpalette in the
screen-setup routine 0x1D5EA); MSpr sprites and map tiles have no palette of their own.

usage: python3 -I render_sprites.py <extracted dir>
writes images/MSpr_{A,B}PIRATES/*.png, images/MSpr_*_sheet.png, images/Font_mapfont_8x8_tiles.png
and images/palettes.png (the game palettes as swatches).
"""
import os, struct, sys, zlib

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
DAT = os.path.join(ROOT, 'ghidra_input', 'PIRATES_DAT_base10000.bin')

def st_rgb(w):
    """Atari ST 0x0RGB, 3 bits per gun -> 8-bit RGB."""
    def c(v): return (v << 5) | (v << 2) | (v >> 1)
    return (c((w >> 8) & 7), c((w >> 4) & 7), c(w & 7))

def palette_at(addr):
    d = open(DAT, 'rb').read()
    return [st_rgb(w) for w in struct.unpack_from('>16H', d, addr - 0x10000)]

def write_png(path, w, h, pix, pal, transparent=None):
    """8-bit indexed PNG; pix is a list of rows of palette indices."""
    def chunk(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    raw = b''.join(b'\0' + bytes(r) for r in pix)
    out = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0))
    out += chunk(b'PLTE', b''.join(bytes(c) for c in pal))
    if transparent is not None:
        out += chunk(b'tRNS', bytes(255 if i != transparent else 0 for i in range(len(pal))))
    out += chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')
    open(path, 'wb').write(out)

def scale(pix, k):
    return [[p for p in row for _ in range(k)] for row in pix for _ in range(k)]

def decode_mspr(b):
    """14-byte header (base.l, rowBytes, flags, 0, width, height), ST interleaved 4-plane
    bitmap, then a 1-bit mask (1 = opaque) of ceil(w/8) bytes per row (even-padded)."""
    rb, w, h = struct.unpack_from('>H', b, 4)[0], *struct.unpack_from('>HH', b, 10)
    bm = b[14:14 + rb * h]
    mrb = (len(b) - 14 - rb * h) // h if h else 0
    mask = b[14 + rb * h:]
    pix = []
    for y in range(h):
        row = []
        for x in range(w):
            g = x // 16; bit = 15 - (x % 16)
            v = 0
            for p in range(4):
                o = y * rb + g * 8 + p * 2
                word = (bm[o] << 8) | bm[o + 1]
                v |= ((word >> bit) & 1) << p
            m = (mask[y * mrb + x // 8] >> (7 - x % 8)) & 1 if mrb else 1
            row.append(v if m else 16)          # 16 = transparent
        pix.append(row)
    return w, h, pix

def main():
    game = palette_at(0x37538)
    alt = palette_at(0x37430)
    pal = game + [(0, 0, 0)]                     # index 16: transparent
    img = os.path.join(ROOT, 'images')
    for disk in ('APIRATES', 'BPIRATES'):
        src = os.path.join(ROOT, 'resources', disk, 'MSpr')
        dst = os.path.join(img, 'MSpr_' + disk)
        os.makedirs(dst, exist_ok=True)
        sprites = []
        for f in sorted(os.listdir(src)):
            if not f.endswith('.bin'): continue
            w, h, pix = decode_mspr(open(os.path.join(src, f), 'rb').read())
            if not w or not h: continue
            write_png(os.path.join(dst, f[:-4] + '.png'), w * 3, h * 3, scale(pix, 3), pal, 16)
            sprites.append((f[:-4], w, h, pix))
        # contact sheet: 8 per row, cells sized to the largest sprite, grey background
        cw = max(s[1] for s in sprites) + 4; ch = max(s[2] for s in sprites) + 4
        cols = 8; rows = (len(sprites) + cols - 1) // cols
        sheet = [[17] * (cw * cols) for _ in range(ch * rows)]
        for i, (_, w, h, pix) in enumerate(sprites):
            ox, oy = (i % cols) * cw + 2, (i // cols) * ch + 2
            for y in range(h):
                for x in range(w):
                    if pix[y][x] != 16: sheet[oy + y][ox + x] = pix[y][x]
        write_png(os.path.join(img, f'MSpr_{disk}_sheet.png'), cw * cols * 2, ch * rows * 2,
                  scale(sheet, 2), game + [(0, 0, 0), (96, 96, 96)])
        print(disk, len(sprites), 'sprites')
    # map font: 72 tiles of 8x8, 4 bytes per row (one byte per plane)
    font = open(os.path.join(ROOT, 'resources', 'APIRATES', 'Font', '0016_mapfont.bin'), 'rb').read() \
        if os.path.exists(os.path.join(ROOT, 'resources', 'APIRATES', 'Font', '0016_mapfont.bin')) else None
    if font is None:
        fd = os.path.join(ROOT, 'resources', 'APIRATES', 'Font')
        font = open(os.path.join(fd, sorted(f for f in os.listdir(fd) if f.endswith('.bin'))[0]), 'rb').read()
    n = len(font) // 32; cols = 12; rows = (n + cols - 1) // cols
    grid = [[16] * (cols * 9 + 1) for _ in range(rows * 9 + 1)]
    for t in range(n):
        ox, oy = (t % cols) * 9 + 1, (t // cols) * 9 + 1
        for y in range(8):
            r = font[t * 32 + y * 4: t * 32 + y * 4 + 4]
            for x in range(8):
                grid[oy + y][ox + x] = sum(((r[p] >> (7 - x)) & 1) << p for p in range(4))
    write_png(os.path.join(img, 'Font_mapfont_8x8_tiles.png'), len(grid[0]) * 4, len(grid) * 4,
              scale(grid, 4), game + [(96, 96, 96)])
    print('map font', n, 'tiles')
    # palette swatches: row 0 = game palette 0x37538, row 1 = variant 0x37430
    sw = [[i for i in range(16) for _ in range(24)] for _ in range(24)] + \
         [[16 + i for i in range(16) for _ in range(24)] for _ in range(24)]
    write_png(os.path.join(img, 'palettes.png'), 16 * 24, 48, sw, game + alt)

if __name__ == '__main__':
    main()
