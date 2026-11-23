"""Split a Pirates! .REZ file (a classic Macintosh resource fork) into one file per resource.

Layout: header {dataOffset, mapOffset, dataLength, mapLength} (4 longs);
map: +24 type-list offset, +26 name-list offset; type list: count-1, then
{type[4], count-1, ref-list offset (from type list)}; refs (12 bytes):
{id, name offset (-1 = none), attributes:8 + data offset:24, handle}.
Each resource's data is a long length followed by the bytes.

Output: <out>/<Type>/<id:04d>[_<name>].bin   ('#' in a type name becomes '_list', so CSt# -> CSt_list)

usage: python3 -I rez.py <file.REZ> <out dir>
"""
import os, struct, sys


def resources(d):
    data_off, map_off, data_len, map_len = struct.unpack_from('>IIII', d, 0)
    m = d[map_off:map_off + map_len]
    tl, nl = struct.unpack_from('>HH', m, 24)
    ntypes = struct.unpack_from('>H', m, tl)[0] + 1
    for i in range(ntypes):
        typ, cnt, ref = struct.unpack_from('>4sHH', m, tl + 2 + 8 * i)
        for j in range(cnt + 1):
            rid, noff, ad, _ = struct.unpack_from('>hhII', m, tl + ref + 12 * j)
            attr, doff = ad >> 24, ad & 0xffffff
            name = None
            if noff != -1:
                n = m[nl + noff]
                name = m[nl + noff + 1:nl + noff + 1 + n].decode('mac_roman')
            length = struct.unpack_from('>I', d, data_off + doff)[0]
            body = d[data_off + doff + 4:data_off + doff + 4 + length]
            yield typ.decode('mac_roman'), rid, name, attr, body


def safe(s):
    return ''.join(c if c.isalnum() or c in '-_.' else '_' for c in s)


def split(path, outdir):
    d = open(path, 'rb').read()
    count = {}
    for typ, rid, name, attr, body in resources(d):
        folder = os.path.join(outdir, safe(typ.replace('#', '_list')))
        os.makedirs(folder, exist_ok=True)
        fn = f'{rid:04d}' + (f'_{safe(name)}' if name else '') + '.bin'
        open(os.path.join(folder, fn), 'wb').write(body)
        count[typ] = count.get(typ, 0) + 1
    return count


if __name__ == '__main__':
    c = split(sys.argv[1], sys.argv[2])
    print(sys.argv[1] + ': ' + ', '.join(f'{t} {n}' for t, n in sorted(c.items())))
