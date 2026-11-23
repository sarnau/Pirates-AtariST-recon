"""Readers for Mark Williams C object files (l.out) and GEMDOS PRG executables.

l.out layout (see the MWC 1.0.4 reconstruction, LD/xout-format.md; 3.0.5 objects
use the same format):
  header 0x30 bytes: magic 0x0107, flags, machine, hdrlen, size[9], entry
  segments in file order: SHRI, PRVI, SHRD, PRVD, DEBUG, then SYM, REL
  longs are PDP-11 middle-endian (each 16-bit half little-endian, high half first)
  symbol: name[16], word type, long value; relocation: byte type, long addr
  [, word symbol index when class == 7]
"""
import struct
from dataclasses import dataclass, field

SEGS = ['shri', 'prvi', 'bssi', 'shrd', 'prvd', 'bssd', 'debug', 'sym', 'rel']
FILE_SEGS = [0, 1, 3, 4, 6]          # segments that occupy file space, in order


def _w(b, o):
    return b[o] | b[o + 1] << 8


def _l(b, o):
    return _w(b, o) << 16 | _w(b, o + 2)


@dataclass
class Symbol:
    name: str
    type: int
    value: int

    @property
    def seg(self):
        """Segment index for a defined symbol, None for an undefined (external) one."""
        t = self.type & 0x0F
        return None if t == 0x0A or self.type & 0x0F > 8 else t

    @property
    def defined(self):
        return (self.type & 0x0F) != 0x0A


@dataclass
class Reloc:
    type: int
    addr: int
    sym: int | None

    @property
    def size(self):
        return {0x00: 1, 0x20: 2, 0x40: 4}[self.type & 0xE0]

    @property
    def cls(self):
        return self.type & 0x0F

    @property
    def pcrel(self):
        return bool(self.type & 0x10)


@dataclass
class LOut:
    sizes: list
    seg: dict = field(default_factory=dict)       # name -> bytes
    symbols: list = field(default_factory=list)
    relocs: list = field(default_factory=list)


def read_lout(data: bytes) -> LOut:
    magic, flags, mach, hdrlen = (_w(data, i) for i in (0, 2, 4, 6))
    if magic != 0x0107:
        raise ValueError(f'not an l.out object (magic {magic:#06x})')
    sizes = [_l(data, 8 + 4 * i) for i in range(9)]
    o = LOut(sizes)
    pos = hdrlen
    for i in FILE_SEGS:
        o.seg[SEGS[i]] = data[pos:pos + sizes[i]]
        pos += sizes[i]
    end = pos + sizes[7]
    while pos < end:
        name = data[pos:pos + 16].split(b'\0')[0].decode('latin-1')
        o.symbols.append(Symbol(name, _w(data, pos + 16), _l(data, pos + 18)))
        pos += 22
    end = pos + sizes[8]
    while pos < end:
        t = data[pos]
        addr = _l(data, pos + 1)
        sym = None
        if t & 0x0F == 7:
            sym = _w(data, pos + 5)
            pos += 7
        else:
            pos += 5
        o.relocs.append(Reloc(t, addr, sym))
    return o


@dataclass
class Prg:
    text: bytes
    data: bytes
    bss: int
    sym: bytes
    reloc_offsets: list           # text-relative offsets of relocated longs


def read_prg(data: bytes) -> Prg:
    if data[:2] != b'\x60\x1a':
        raise ValueError('not a GEMDOS PRG')
    t, d, b, s = struct.unpack('>IIII', data[2:18])
    o = 28
    text, dat, sym = data[o:o + t], data[o + t:o + t + d], data[o + t + d:o + t + d + s]
    rel = data[o + t + d + s:]
    offs = []
    if len(rel) >= 4:
        cur = struct.unpack('>I', rel[:4])[0]
        if cur:
            offs.append(cur)
            for x in rel[4:]:
                if x == 0:
                    break
                if x == 1:
                    cur += 254
                else:
                    cur += x
                    offs.append(cur)
    return Prg(text, dat, b, sym, offs)
