"""Relocate a GEMDOS executable (.PRG/.DAT) to a fixed base address for Ghidra.

GEMDOS header: magic 0x601A, text, data, bss, symbol sizes (longs), 10 more bytes.
Relocation table after text+data+symbols: first long = offset of the first fixup
(0 = none), then bytes: 1 = advance 254, else advance by the byte value; 0 ends.
Every fixup adds the base address to a big-endian long. BSS is appended as zeros.

usage: python3 -I prg2bin.py <in.prg> <out.bin> [base, default 0x10000]
"""
import struct, sys


def relocate(d, base=0x10000):
    magic, tl, dl, bl, sl = struct.unpack_from('>HIIII', d, 0)
    assert magic == 0x601A, 'not a GEMDOS executable'
    img = bytearray(d[28:28 + tl + dl])
    r = 28 + tl + dl + sl
    n = 0
    off = struct.unpack_from('>I', d, r)[0] if r + 4 <= len(d) else 0
    if off:
        r += 4
        while True:
            v = struct.unpack_from('>I', img, off)[0]
            struct.pack_into('>I', img, off, (v + base) & 0xffffffff)
            n += 1
            while True:
                b = d[r]; r += 1
                if b == 0:
                    break
                if b == 1:
                    off += 254
                    continue
                off += b
                break
            if b == 0:
                break
    img += bytes(bl)
    return bytes(img), dict(text=tl, data=dl, bss=bl, sym=sl, relocs=n)


if __name__ == '__main__':
    base = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0x10000
    img, info = relocate(open(sys.argv[1], 'rb').read(), base)
    open(sys.argv[2], 'wb').write(img)
    print(f"{sys.argv[2]}: text {info['text']:#x} data {info['data']:#x} bss {info['bss']:#x} "
          f"sym {info['sym']:#x}, {info['relocs']} relocations, base {base:#x}")
