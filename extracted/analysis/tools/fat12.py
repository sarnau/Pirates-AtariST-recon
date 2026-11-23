"""Extract all files from an Atari ST FAT12 floppy image (.ST), keeping the folder tree.

Reads the BIOS parameter block from the boot sector (bytes/sector, sectors/cluster,
reserved sectors, FAT count, root entries, total sectors, sectors/FAT); 8.3 names.

usage: python3 -I fat12.py <image.st> <out dir>
"""
import os, struct, sys


class Fat12:
    def __init__(self, img):
        self.d = img
        b = img
        self.bps = struct.unpack_from('<H', b, 11)[0]
        self.spc = b[13]
        self.res = struct.unpack_from('<H', b, 14)[0]
        self.nfat = b[16]
        self.nroot = struct.unpack_from('<H', b, 17)[0]
        self.nsec = struct.unpack_from('<H', b, 19)[0]
        self.spf = struct.unpack_from('<H', b, 22)[0]
        self.fat = b[self.res * self.bps:(self.res + self.spf) * self.bps]
        self.root = (self.res + self.nfat * self.spf) * self.bps
        self.data = self.root + self.nroot * 32

    def next(self, c):
        o = c * 3 // 2
        v = self.fat[o] | (self.fat[o + 1] << 8)
        return v >> 4 if c & 1 else v & 0xfff

    def chain(self, c):
        seen = set()
        while 2 <= c < 0xff0 and c not in seen:
            seen.add(c)
            yield c
            c = self.next(c)

    def read(self, cluster, size=None):
        cs = self.spc * self.bps
        out = b''.join(self.d[self.data + (c - 2) * cs: self.data + (c - 1) * cs] for c in self.chain(cluster))
        return out[:size] if size is not None else out

    def entries(self, raw):
        for o in range(0, len(raw) - 31, 32):
            e = raw[o:o + 32]
            if e[0] == 0:
                break
            if e[0] == 0xe5 or e[11] & 0x08:           # deleted / volume label
                continue
            name = e[0:8].decode('latin-1').rstrip()
            ext = e[8:11].decode('latin-1').rstrip()
            if name in ('.', '..'):
                continue
            yield dict(name=name + ('.' + ext if ext else ''), attr=e[11],
                       cluster=struct.unpack_from('<H', e, 26)[0], size=struct.unpack_from('<I', e, 28)[0])

    def walk(self, raw=None, path=''):
        if raw is None:
            raw = self.d[self.root:self.data]
        for e in self.entries(raw):
            p = path + e['name']
            if e['attr'] & 0x10:
                yield p + '/', None
                yield from self.walk(self.read(e['cluster']), p + '/')
            else:
                yield p, e


def extract(image, outdir):
    fs = Fat12(open(image, 'rb').read())
    files = []
    for p, e in fs.walk():
        target = os.path.join(outdir, p)
        if e is None:
            os.makedirs(target, exist_ok=True)
            continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        open(target, 'wb').write(fs.read(e['cluster'], e['size']))
        files.append((p, e['size']))
    return fs, files


if __name__ == '__main__':
    fs, files = extract(sys.argv[1], sys.argv[2])
    print(f'{sys.argv[1]}: {fs.bps} B/sector, {fs.spc} sectors/cluster, {fs.nsec} sectors, '
          f'{fs.nfat} FATs x {fs.spf} sectors, {fs.nroot} root entries')
    for p, n in files:
        print(f'  {p:<20} {n:7d}')
