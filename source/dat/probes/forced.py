"""Derive the module boundaries the data layout forces, independent of any
module list: 'cut' constraints (a boundary must lie in (a, b]) and 'nocut'
constraints (functions a..b must share a module).

  python3 -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/probes/forced.py

A boundary at function x means x starts a module. Rules used (see ../modules.md):
* per module the shared region is [switch tables][double pool] and the private
  region [prvd][strings]; modules follow text order in every region;
* a pooled double, a string literal and a BSS static of a C module belong to the
  module of every function using it.
"""
# --strong: treat an initialised variable used by a single C function as defined in that function's module
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import mkmodules as mk

fl = [a for a, _ in mk.funcs if mk.GAME0 <= a < mk.GAME1]
name = dict(mk.funcs)
ASM = [(0x1f360, 0x1f5a8), (0x28528, 0x28d88), (0x298be, 0x2c9d8), (0x2ca60, 0x304d4)]
def is_asm(f): return any(a <= f < b for a, b in ASM)

STRONG = '--strong' in sys.argv     # also take a prvd item used by one C function as that function's
cuts, nocuts = [], []
for lo, hi, reg in ((mk.SH0, mk.SH1, 'sh'), (mk.PV0, mk.PV1, 'pv'), (mk.BS0, mk.BS1, 'bs')):
    keys = sorted({t for t in mk.users if lo <= t < hi} | {a for a in mk.names if lo <= a < hi} | {lo}
                  | {t for t in mk.ptr_targets if lo <= t < hi})
    seq = []
    for i, k in enumerate(keys):
        e = keys[i + 1] if i + 1 < len(keys) else hi
        u = {f for f in mk.users.get(k, ()) if mk.GAME0 <= f < mk.GAME1}
        part, owned = 'A', False
        if reg == 'sh':
            txt = [mk.drel[s] for s in range(k, e) if s in mk.drel and mk.drel[s] < mk.TEXT_END]
            if txt: u |= {mk.func_of(t) for t in txt}; owned = True
            if mk.names.get(k, '').startswith('dv_'): part, owned = 'B', True
        elif reg == 'pv':
            if mk.is_str(k, e) and k not in mk.CHAR_ARRAYS and k not in mk.ptr_targets: part, owned = 'B', True
            elif k in mk.ptr_targets: part = 'B'          # initialiser string: in the table's module, owner unknown
            elif STRONG and len(u) == 1 and not is_asm(next(iter(u))): owned = True
        else:
            owned = bool(u) and not any(is_asm(f) for f in u) and not (0x3800e <= k < 0x38080) and k != 0x37d1c
        if owned and u:
            if len(u) > 1: nocuts.append((min(u), max(u), f'{reg} {k:05x}'))
        seq.append((k, part, owned, u))
    # sweep: after a B item, the next A item (owned or not) needs a cut between the
    # B item's owners and the next owned item's owners
    lastB = None
    for idx, (k, part, owned, u) in enumerate(seq):
        if part == 'B' and owned and u:
            # owned B after owned A of a later function: same module needed
            lastB = (k, max(u))
        elif part == 'A' and lastB:
            nxt = next(((kk, uu) for kk, pp, oo, uu in seq[idx:] if oo and uu), None)
            if nxt:
                cuts.append((lastB[1], min(nxt[1]), f'{reg} B@{lastB[0]:05x} -> A@{k:05x} (next owned {nxt[0]:05x})'))
            lastB = None
    # owned items out of text order must be in one module
    owned_seq = [(k, part, u) for k, part, o, u in seq if o and u]
    for i in range(len(owned_seq)):
        for j in range(i + 1, len(owned_seq)):
            k1, p1, u1 = owned_seq[i]; k2, p2, u2 = owned_seq[j]
            if min(u2) < max(u1):
                nocuts.append((min(u2), max(u1), f'{reg} order {k1:05x}/{k2:05x}'))

def allowed(x):          # can a module start at function x?
    return not any(a < x <= b for a, b, _ in nocuts)
res = []
for a, b, why in cuts:
    pos = [x for x in fl if a < x <= b and allowed(x)]
    res.append((min(pos) if pos else None, max(pos) if pos else None, len(pos), a, b, why))
# drop constraints implied by a narrower one inside them
res.sort()
final = []
for r in res:
    if r[0] is None: final.append(r); continue
    if any(o is not r and o[0] is not None and r[0] <= o[0] and o[1] <= r[1] and (o[0], o[1]) != (r[0], r[1]) for o in res):
        continue
    if any((f[0], f[1]) == (r[0], r[1]) for f in final): continue
    final.append(r)
print('forced boundaries (a module starts at one of the listed functions):')
for lo, hi, n, a, b, why in final:
    if lo is None: print('  CONTRADICTION', why); continue
    cand = [x for x in fl if lo <= x <= hi and allowed(x)]
    print(f'  {lo:05x}..{hi:05x} ({n} positions: {" ".join(name[x] for x in cand)})\n      because {why}')
print('same-module constraints (no boundary inside):')
for a, b, why in sorted(set(nocuts)):
    print(f'  {a:05x}..{b:05x} {why}')
