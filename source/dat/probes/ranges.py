"""For every module boundary of mkmodules.MODULES: can the data layout do without
it (merge the module into the previous one), and over which function starts can
it move (the other boundaries fixed) without breaking a layout rule?

  python3 -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/probes/ranges.py
"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import mkmodules as mk

M = mk.MODULES
fstarts = [a for a, _ in mk.funcs if mk.GAME0 <= a < mk.GAME1]
for i in range(1, len(M)):
    a, n, f, k = M[i]
    merged = M[:i] + M[i + 1:]
    removable = mk.check(merged, verbose=False) == 0
    lo, hi = M[i - 1][0], M[i + 1][0] if i + 1 < len(M) else mk.GAME1
    ok = [x for x in fstarts if lo < x < hi and
          mk.check(M[:i] + [(x, n, f, k)] + M[i + 1:], verbose=False) == 0]
    rng = f'{min(ok):05x}..{max(ok):05x}' if ok else 'none'
    print(f'{n:2} {f:12} {a:05x}  {"unforced" if removable else "FORCED  "}  feasible starts {rng} ({len(ok)} of '
          f'{sum(1 for x in fstarts if lo < x < hi)})')
