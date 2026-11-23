"""Minimal PNG writer/reader for 8-bit indexed images (no PIL needed) and ST colour helpers."""
import struct, zlib


def st_rgb(w):
    """Atari ST colour word 0x0RGB (3 bits per gun) -> 8-bit (r, g, b)."""
    def c(v): return (v << 5) | (v << 2) | (v >> 1)
    return (c((w >> 8) & 7), c((w >> 4) & 7), c(w & 7))


def write(path, pix, pal, transparent=None):
    """pix: list of rows of palette indices; pal: list of (r, g, b)."""
    h, w = len(pix), len(pix[0]) if pix else 0
    def chunk(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    raw = b''.join(b'\0' + bytes(r) for r in pix)
    out = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0))
    out += chunk(b'PLTE', b''.join(bytes(c) for c in pal))
    if transparent is not None:
        out += chunk(b'tRNS', bytes(255 if i != transparent else 0 for i in range(len(pal))))
    out += chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')
    open(path, 'wb').write(out)


def write_rgb(path, pix):
    """pix: list of rows of (r, g, b) tuples -> 8-bit RGB PNG."""
    h, w = len(pix), len(pix[0]) if pix else 0
    def chunk(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    raw = b''.join(b'\0' + b''.join(bytes(p) for p in r) for r in pix)
    out = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
    out += chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')
    open(path, 'wb').write(out)


def read(path):
    """Read an 8-bit indexed (or 8-bit gray/RGB(A)) PNG -> (pix rows, palette or None, color type)."""
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n'
    o, idat, pal = 8, b'', None
    while o < len(d):
        n = struct.unpack_from('>I', d, o)[0]; t = d[o + 4:o + 8]; body = d[o + 8:o + 8 + n]
        if t == b'IHDR': w, h, bd, ct = struct.unpack_from('>IIBB', body, 0)
        elif t == b'PLTE': pal = [tuple(body[i:i + 3]) for i in range(0, len(body), 3)]
        elif t == b'IDAT': idat += body
        o += 12 + n
    assert bd == 8, 'only 8-bit PNGs'
    bpp = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ct]
    raw = zlib.decompress(idat); stride = w * bpp
    rows, prev, p = [], bytearray(stride), 0
    for _ in range(h):
        f = raw[p]; line = bytearray(raw[p + 1:p + 1 + stride]); p += 1 + stride
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + b) & 255
            elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(list(line) if bpp == 1 else [tuple(line[i:i + bpp]) for i in range(0, stride, bpp)])
        prev = line
    return rows, pal, ct
