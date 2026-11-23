"""Minimal animated GIF89a writer (8-bit palette, LZW), no third-party packages.

write(path, frames, palette, delays_cs, loop=0)
  frames: list of full images (rows of palette indices, all the same size)
  Each frame after the first is stored as the bounding box of the pixels that changed
  (disposal 'do not dispose'), which keeps animated scenes small.
"""
import struct


def _lzw(pixels, min_size):
    clear, eoi = 1 << min_size, (1 << min_size) + 1
    out = bytearray(); acc = nbits = 0
    size = min_size + 1
    def emit(code):
        nonlocal acc, nbits
        acc |= code << nbits; nbits += size
        while nbits >= 8:
            out.append(acc & 255); acc >>= 8; nbits -= 8
    table = {}
    nxt = eoi + 1
    emit(clear)
    w = None
    for p in pixels:
        if w is None:
            w = p; continue
        k = (w, p)
        if k in table:
            w = table[k]; continue
        emit(w)
        if nxt < 4096:
            table[k] = nxt; nxt += 1
            if nxt > (1 << size) and size < 12:
                size += 1
        else:
            emit(clear); table.clear(); nxt = eoi + 1; size = min_size + 1
        w = p
    if w is not None:
        emit(w)
    emit(eoi)
    if nbits:
        out.append(acc & 255)
    return bytes(out)


def _sub_blocks(b):
    return b''.join(bytes([len(b[i:i + 255])]) + b[i:i + 255] for i in range(0, len(b), 255)) + b'\0'


def write(path, frames, palette, delays_cs, loop=0):
    h, w = len(frames[0]), len(frames[0][0])
    n = 1
    while (1 << n) < max(len(palette), 2):
        n += 1
    pal = list(palette) + [(0, 0, 0)] * ((1 << n) - len(palette))
    out = bytearray(b'GIF89a' + struct.pack('<HHBBB', w, h, 0x80 | (n - 1), 0, 0))
    out += b''.join(bytes(c) for c in pal)
    out += b'\x21\xff\x0bNETSCAPE2.0\x03\x01' + struct.pack('<H', loop) + b'\0'
    prev = None
    for f, d in zip(frames, delays_cs):
        if prev is None:
            x0, y0, x1, y1 = 0, 0, w, h
        else:
            ys = [y for y in range(h) if f[y] != prev[y]]
            if not ys:                       # identical frame: 1x1 patch keeps the timing
                x0, y0, x1, y1 = 0, 0, 1, 1
            else:
                xs = [x for y in ys for x in range(w) if f[y][x] != prev[y][x]]
                x0, y0, x1, y1 = min(xs), ys[0], max(xs) + 1, ys[-1] + 1
        out += b'\x21\xf9\x04' + bytes([1 << 2]) + struct.pack('<H', d) + b'\0\0'
        out += b'\x2c' + struct.pack('<HHHHB', x0, y0, x1 - x0, y1 - y0, 0)
        ms = max(n, 2)
        out += bytes([ms]) + _sub_blocks(_lzw([v for r in f[y0:y1] for v in r[x0:x1]], ms))
        prev = f
    out += b'\x3b'
    open(path, 'wb').write(out)
