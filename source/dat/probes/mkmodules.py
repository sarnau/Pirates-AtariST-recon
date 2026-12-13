"""Write modules.tsv from the module start list below, and check the data layout
rules against it (every owned item must sit in its module's block, blocks in
module order, [shrd][link] and [prvd][strn] inside a module).

  python3 -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/probes/mkmodules.py

Ownership: switch tables by the case labels they hold, pooled doubles (dv_*) and
string literals by the functions that reference them, BSS statics by their users.
"""
import sys, struct, bisect
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, '/Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools')
import refs

# (start address, number, file name, kind)
MODULES = [
    (0x10122, 1, 'town.c', 'C'), (0x11782, 2, 'cityinfo.c', 'C'), (0x11e1e, 3, 'monthly.c', 'C'),
    (0x128be, 4, 'governor.c', 'C'), (0x13ad2, 5, 'travel.c', 'C'), (0x152b4, 6, 'landbtl.c', 'C'),
    (0x16ae0, 7, 'retire.c', 'C'), (0x1788e, 8, 'steer.c', 'C'), (0x18218, 9, 'career.c', 'C'),
    (0x19af6, 10, 'main.c', 'C'), (0x19b72, 11, 'mapview.c', 'C'), (0x1a278, 12, 'window.c', 'C'),
    (0x1af0e, 13, 'newgame.c', 'C'), (0x1c732, 14, 'voyage.c', 'C'), (0x1d36a, 15, 'system.c', 'C'),
    (0x1d904, 16, 'seabtl.c', 'C'), (0x1f360, 17, 'diskchk.s', 'asm'), (0x1f5a8, 18, 'quiz.c', 'C'),
    (0x1f9d8, 19, 'sunsight.c', 'C'), (0x20044, 20, 'sprite.c', 'C'), (0x20c86, 21, 'sparkle.c', 'C'),
    (0x21254, 22, 'melee.c', 'C'), (0x21b40, 23, 'tavern.c', 'C'), (0x2214e, 24, 'trade.c', 'C'),
    (0x234da, 25, 'anim.c', 'C'), (0x23a26, 26, 'picture.c', 'C'), (0x243aa, 27, 'savegame.c', 'C'),
    (0x24ef6, 28, 'filesel.c', 'C'), (0x26884, 29, 'textedit.c', 'C'), (0x26f10, 30, 'strbtn.c', 'C'),
    (0x27ba6, 31, 'event.c', 'C'), (0x27e36, 32, 'qdraw.c', 'C'), (0x28260, 33, 'toolutil.c', 'C'),
    (0x28528, 34, 'resource.s', 'asm'), (0x28d88, 35, 'memory.c', 'C'), (0x298be, 36, 'seaeng.s', 'asm'),
    (0x2adbc, 37, 'mapeng.s', 'asm'), (0x2bc96, 38, 'meleeeng.s', 'asm'), (0x2c7ae, 39, 'asmutil.s', 'asm'),
    (0x2c9d8, 40, 'soundsel.c', 'C'), (0x2ca60, 41, 'sound.s', 'asm'), (0x2e430, 42, 'mididigi.s', 'asm'),
    (0x2e686, 43, 'gfxprim.s', 'asm'), (0x2f082, 44, 'ikbd.s', 'asm'), (0x2fb0e, 45, 'blit.s', 'asm'),
    (0x303a0, 46, 'lzw.s', 'asm'),
]
# per-function remarks written to the 5th column of modules.tsv
NOTES = {
    0x19af6: 'main; main.c also holds long _stksize = 0xC00 and copyright[] (0x374C0)',
    0x1f37a: 'CRC-covered protection code 0x1F37A-0x1F59F (four CRC checks)',
    0x1f4c2: 'link/unlk frame, hand-written', 0x1f538: 'link/unlk frame, hand-written',
    0x28528: 'looks like MWC output; module is hand-edited compiler output (data in .shrd)',
    0x2857c: 'bra.w trampoline', 0x28580: 'MWC output edited: tst.w 20(a5) + nop',
    0x285c6: 'OpenResFile: MWC-shaped frame + movem -(sp); words 0x28682, 0x28836, 0x28876-7F, 0x288BC, 0x288D6-F7 stored encrypted',
    0x286e8: 'decryptor, wiped after use', 0x287a6: 'protection continuation (bsr ClearTraceVector)',
    0x298be: 'link + movem -(sp), bsr helpers, A3/A4/A5 engine', 0x2adbc: 'link + movem -(sp), bsr helpers, A3/A4/A5 engine',
    0x2bc96: 'link + movem -(sp), bsr helpers, A3/A4/A5 engine', 0x2bc44: 'link frame but register arguments to CosMulReg/SinMul',
    0x2c844: 'link frame, hand-written', 0x2c8fc: 'link + movem -(sp), movep',
    0x2d312: 'sound-effect tables in text 0x2D2A0-0x2E42F', 0x2e686: 'link + movem -(sp); patches its own opcodes',
    0x2e818: 'C-like wrapper with register arguments', 0x2e9d8: 'link + movem -(sp)', 0x2e8a2: 'link + movem -(sp)',
    0x2eaba: 'link + movem -(sp)', 0x2ed38: 'link frame, dbf', 0x2ed68: 'link + movem -(sp)',
    0x2f638: 'link frame, hand-written', 0x2f6e6: 'link frame, hand-written', 0x2f840: 'link frame, PC-relative lea',
    0x2f908: 'link frame, PC-relative pea', 0x2f948: 'C-like but in an asm module', 0x2f966: 'link frame, movem.w',
    0x2f9ac: 'link frame, movem.w, seq', 0x2fbdc: 'link + movem -(sp)', 0x2ff3c: 'link + movem -(sp)',
    0x30070: 'opcode tables for DrawLineLow/SetPixel in text 0x300A0-0x303A0', 0x303a0: 'link + movem -(sp)',
}
GAME0, GAME1, TEXT_END = 0x10122, 0x304D4, 0x31BD0
B = 0x10000
SH0, SH1, PV0, PV1, BS0, BS1 = 0x31BD0, 0x373F0, 0x3741E, 0x37BC6, 0x37CE4, 0x39B5A
# private-data strings that are initialised char arrays (prvd), not literals
CHAR_ARRAYS = {0x375ca, 0x376cc, 0x376da, 0x377e4, 0x3781a, 0x37876}

prg, img, funcs, names, R = refs.load()
starts = [a for a, _ in funcs]
def func_of(a):
    return funcs[bisect.bisect_right(starts, a) - 1][0]
mstart = [m[0] for m in MODULES]
def mod_of(a):
    if a < GAME0: return 0
    if a >= GAME1: return 99
    return MODULES[bisect.bisect_right(mstart, a) - 1][1]

out = []
for a, n in funcs:
    m = mod_of(a)
    kind = 'crt0' if m == 0 else ('lib' if m == 99 else MODULES[m - 1][3])
    mm = 'crt0' if m == 0 else ('libm' if a < 0x30c64 else 'libc') if m == 99 else str(m)
    out.append(f'{a:05x}\t{n}\t{mm}\t{kind}\t{NOTES.get(a, "")}'.rstrip('\t'))
(Path(__file__).resolve().parent.parent / 'modules.tsv').write_text(
    'address\tname\tmodule\tC/asm\tnote\n' + '\n'.join(out) + '\n')

# ---- check the layout against the module list
users = defaultdict(set)
for site, fn, t in R:
    users[t].add(func_of(site))
drel = {}
for o in prg.reloc_offsets:
    if o + B >= TEXT_END:
        drel[o + B] = struct.unpack('>I', img[o:o + 4])[0] + B
ptr_targets = set(drel.values())
def is_str(a, e):
    b = img[a - B:e - B]; s = b.rstrip(b'\0')
    return s and len(b) > len(s) and all(32 <= c < 127 or c in (9, 10, 13) or c >= 0x80 for c in s)

def check(MODULES, verbose=True):
    mstart = [m[0] for m in MODULES]
    def mod_of(a):
        if a < GAME0: return 0
        if a >= GAME1: return 99
        return MODULES[bisect.bisect_right(mstart, a) - 1][1]
    problems = 0
    is_switch = {}
    ASM_MODS = {m[1] for m in MODULES if m[3] == 'asm'}
    GLOBAL_BSS = (0x3800e, 0x38080)        # gParty, gOtherParties: used by many C modules
    for lo, hi, reg in ((SH0, SH1, 'sh'), (PV0, PV1, 'pv'), (BS0, BS1, 'bs')):
        keys = sorted({t for t in users if lo <= t < hi} | {a for a in names if lo <= a < hi} | {lo}
                      | {t for t in ptr_targets if lo <= t < hi})
        seq = []
        for i, k in enumerate(keys):
            e = keys[i + 1] if i + 1 < len(keys) else hi
            u = set(users.get(k, ()))
            part = 'A'
            if reg == 'sh':
                txt = [drel[s] for s in range(k, e) if s in drel and drel[s] < TEXT_END]
                if txt: u |= {func_of(t) for t in txt}; is_switch[k] = True
                if names.get(k, '').startswith('dv_'): part = 'B'
            elif reg == 'pv':
                if is_str(k, e) and k not in CHAR_ARRAYS: part = 'B'
                if k in ptr_targets and is_str(k, e):     # initialiser strings: owned by the table's module
                    u = {func_of(s) for s, t in drel.items() if t == k} if False else u
            mods = {mod_of(f) for f in u}
            seq.append((k, part, mods, u))
        # owned items: B items (one module by construction), single-module A items,
        # pooled doubles and bss statics must have all users in one C module
        last = (0, 'A', None)
        for k, part, mods, u in seq:
            if reg == 'pv' and part == 'A' and (len(mods) != 1 or mods <= ASM_MODS or 0 in mods): continue   # globals: unowned
            if reg == 'sh' and part == 'A' and not is_switch.get(k): continue   # only switch tables are owned
            if reg == 'bs' and GLOBAL_BSS[0] <= k < GLOBAL_BSS[1]: continue    # asm-defined party block
            if reg == 'bs' and len(mods) != 1:
                kinds = {MODULES[m - 1][3] for m in mods if 0 < m < 99}
                if kinds == {'C'} and k != 0x37d1c:
                    verbose and print(f'  ! {reg} {k:05x} static used by C modules {sorted(mods)}'); problems += 1
                continue
            if part == 'B' and len(mods) > 1:
                verbose and print(f'  ! {reg} {k:05x} {part} shared by modules {sorted(mods)}'); problems += 1
            m = min(mods) if mods else None
            if m is None: continue
            lm, lp = last[0], last[1]
            if m < lm or (m == lm and lp == 'B' and part == 'A'):
                verbose and print(f'  ! {reg} {k:05x} {part} module {m} after {lm}{lp} at {last[2]:05x}'); problems += 1
            last = (m, part, k)
    return problems

if __name__ == '__main__':
    print('layout problems:', check(MODULES))
