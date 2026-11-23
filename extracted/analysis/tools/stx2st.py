"""Convert a Pasti .STX disk image to a plain sector image (.ST).

Writes every track/side present in the STX in order (track 0 side 0, [side 1], track 1 ...),
sectors 1..N sorted by sector number, where N is the most common sector count of the disk.
Extra protection sectors (e.g. 245-247 on Pirates! disk A track 79) and unformatted tracks
are reported but not written (a .ST cannot hold them).

usage: python3 -I stx2st.py <in.stx> <out.st>
"""
import collections, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import stx  # analysis/stx.py


def convert(src, dst):
    r = stx.parse(src)
    tracks = [t for t in r['tracks'] if t['sectors']]
    spt = collections.Counter(len([s for s in t['sectors'] if 1 <= s['num'] <= 40]) for t in tracks).most_common(1)[0][0]
    sides = max(t['side'] for t in tracks) + 1
    ntracks = max(t['track'] for t in tracks) + 1
    by = {(t['track'], t['side']): t for t in tracks}
    out = bytearray()
    notes = []
    for tr in range(ntracks):
        for sd in range(sides):
            t = by.get((tr, sd))
            secs = {s['num']: s for s in t['sectors']} if t else {}
            extra = sorted(n for n in secs if not 1 <= n <= spt)
            if extra:
                notes.append(f'track {tr} side {sd}: extra sectors {extra} '
                             f'(FDC flags {[hex(secs[n]["fdc"]) for n in extra]}) not written')
            for n in range(1, spt + 1):
                s = secs.get(n)
                if s is None:
                    notes.append(f'track {tr} side {sd}: sector {n} missing, zero-filled')
                    out += bytes(512)
                else:
                    out += s['data'][:512].ljust(512, b'\0')
    unformatted = [t['track'] for t in r['tracks'] if not t['sectors']]
    if unformatted:
        notes.append(f'unformatted tracks not written: {unformatted}')
    open(dst, 'wb').write(out)
    return dict(tracks=ntracks, sides=sides, sectors=spt, size=len(out), notes=notes)


if __name__ == '__main__':
    info = convert(sys.argv[1], sys.argv[2])
    print(f"{sys.argv[2]}: {info['tracks']} tracks x {info['sides']} side(s) x {info['sectors']} sectors = {info['size']} bytes")
    for n in info['notes']:
        print('  ' + n)
