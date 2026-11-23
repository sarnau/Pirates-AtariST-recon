"""Compare the library functions of a linked test program with PIRATES.DAT, by name.

  python3 libcheck.py LINKED.PRG
The PRG must be unstripped: its symbol area holds an l.out header and the symbols.
"""
import sys
from pathlib import Path
import mwcobj, refs

def prg_symbols(prg):
    s = prg.sym
    out = []
    pos = 0x30
    while pos + 22 <= len(s):
        name = s[pos:pos + 16].split(b'\0')[0].decode('latin-1')
        out.append((name, mwcobj._w(s, pos + 16), mwcobj._l(s, pos + 18)))
        pos += 22
    return out

def main(path):
    new = mwcobj.read_prg(Path(path).read_bytes())
    orig, image, funcs, names, R = refs.load()
    byname = {n: a for a, n in names.items()}
    syms = sorted((v, n) for n, t, v in prg_symbols(new) if t == 0x10)
    nrel, orel = set(new.reloc_offsets), set(orig.reloc_offsets)
    libstart = 0x304D4
    lib = sorted((a, n) for a, n in names.items() if libstart <= a < 0x31BD0)
    ok = bad = 0
    for i, (v, n) in enumerate(syms):
        base = n[:-1] if n.endswith('_') else n
        if base not in byname or byname[base] < libstart:
            continue
        a = byname[base] - 0x10000
        end = syms[i + 1][0] if i + 1 < len(syms) else len(new.text)
        size = end - v
        mask = set()
        for k in range(size):
            if v + k in nrel or a + k in orel:
                mask.update(range(k, k + 4))
        diff = [k for k in range(size) if k not in mask and new.text[v + k] != orig.text[a + k]]
        if diff:
            bad += 1
            print(f'DIFF {base:16} {byname[base]:#x} {size} bytes, {len(diff)} differ at +{diff[0]:#x}')
        else:
            ok += 1
    print(f'{ok} library functions match, {bad} differ')
    missing = [n for a, n in lib if not n.startswith(('k', 'switchD', 'caseD', 'default', 'Maybe')) and
               (n + '_') not in {s for _, s in syms} and n not in {s for _, s in syms}]
    print('not linked in the test:', ' '.join(missing))

if __name__ == "__main__":
    main(sys.argv[1])
