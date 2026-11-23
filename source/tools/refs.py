"""Shared: every relocated long of PIRATES.DAT, with the function it sits in and its target."""
import bisect, struct
from pathlib import Path
import mwcobj
HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
B = 0x10000

def load():
    prg = mwcobj.read_prg((ROOT / 'extracted/files_DiskA/PIRATES.DAT').read_bytes())
    image = prg.text + prg.data
    funcs = []
    for line in (ROOT / 'extracted/analysis/decompiled/PIRATES_DAT.c').read_text(errors='replace').splitlines():
        if line.startswith('// ===== '):
            p = line.split()
            a = int(p[4], 16)
            if a < 0xF00000:
                funcs.append((a, p[2]))
    funcs.sort()
    names = {}
    for line in (HERE / 'names_dat.tsv').read_text().splitlines():
        n, a = line.split('\t'); names[int(a, 16)] = n
    starts = [a for a, _ in funcs]
    refs = []                       # (site, function name, target)
    for off in prg.reloc_offsets:
        if off >= len(prg.text):
            continue
        site = off + B
        i = bisect.bisect_right(starts, site) - 1
        fn = funcs[i][1] if i >= 0 else None
        tgt = struct.unpack('>I', image[off:off + 4])[0] + B
        refs.append((site, fn, tgt))
    return prg, image, funcs, names, refs
