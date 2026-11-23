"""Compare a compiled MWC object against the same code in the original program.

  python3 objdiff.py MODULE.O [--prg PIRATES.DAT] [--names names.tsv] [-v]

The module's text (SHRI) is matched to the original at the address of its first
global function, found by name (names.tsv: "name<TAB>hex address", from the
Ghidra dump; see mkname.py). Then:

* text bytes are compared with every relocated long masked on both sides;
* the relocation positions must agree (object relocations against the
  original's relocation table);
* each relocated long is checked: for segment-relative items the difference
  original - object must be one constant per segment (the module's base); for
  external items the original must hold the named symbol's address;
* the module's shared data (SHRD: switch tables, double pool) and initialised
  data (PRVD) are compared at the address their relocations imply (or the
  --shrd / --prvd given), including the relocations inside them; the BSS
  address and size are printed.

Exit status 0 when text and data both match.
"""
import argparse, struct, sys
from pathlib import Path
import mwcobj

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
TEXT_BASE = 0x10000          # Ghidra / documentation addresses = image offset + 0x10000


def load_names(path):
    """name -> address; also reads names_alias.tsv next to the list (source names that differ
    from Ghidra's, e.g. renamed to stay unique within 15 characters)."""
    names = {}
    for p in (Path(path), Path(path).with_name('names_alias.tsv')):
        if not p.exists():
            continue
        for line in p.read_text().splitlines():
            if '\t' in line and not line.startswith('#'):
                n, a = line.split('\t')[:2]
                names[n] = int(a, 16)
    return names


def candidates(names, objname):
    """Object names are C names + '_', cut to 16 characters: every name that fits."""
    base = objname[:-1] if objname.endswith('_') else objname
    if base in names:
        return [names[base]]
    return sorted({names[n] for n in names if (n + '_')[:16] == objname})


def lookup(names, objname):
    c = candidates(names, objname)
    return c[0] if len(c) == 1 else None


def be32(b, o):
    return struct.unpack('>I', b[o:o + 4])[0]


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('obj')
    ap.add_argument('--prg', default=str(ROOT / 'extracted/files_DiskA/PIRATES.DAT'))
    ap.add_argument('--names', default=str(HERE / 'names_dat.tsv'))
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--shrd', help='Ghidra address of the module\'s shared data, when no text relocation reaches it')
    ap.add_argument('--prvd', help='Ghidra address of the module\'s private data')
    ap.add_argument('--bss', help='Ghidra address of the module\'s BSS')
    a = ap.parse_args(argv)

    obj = mwcobj.read_lout(Path(a.obj).read_bytes())
    prg = mwcobj.read_prg(Path(a.prg).read_bytes())
    names = load_names(a.names)
    image = prg.text + prg.data                    # loaded image, offset 0 = text start
    tsize = obj.sizes[0]
    text = obj.seg['shri']

    funcs = sorted((s for s in obj.symbols if s.type == 0x10), key=lambda s: s.value)
    anchor = next(((s, lookup(names, s.name)) for s in funcs if lookup(names, s.name) is not None), None)
    if anchor is None:
        print('no function of this module is in the name list'); return 2
    sym, addr = anchor
    tbase = addr - TEXT_BASE - sym.value           # image offset of the module's text
    orig_relocs = set(prg.reloc_offsets)

    # relocations of the object, split into text and data items
    obj_rel = {}
    for r in obj.relocs:
        if r.size == 4 and not r.pcrel:
            obj_rel[r.addr] = r
    text_rel = {k: v for k, v in obj_rel.items() if k < tsize}
    data_rel = {k: v for k, v in obj_rel.items() if k >= tsize}

    problems = []
    # 1. relocation positions in the text
    orig_in_text = {o - tbase for o in orig_relocs if tbase <= o < tbase + tsize}
    for off in sorted(orig_in_text - set(text_rel)):
        problems.append(f'text +{off:#x}: original has a relocated long, object does not')
    for off in sorted(set(text_rel) - orig_in_text):
        problems.append(f'text +{off:#x}: object has a relocation, original does not')

    # 2. text bytes with relocated longs masked
    mask = set()
    for off in set(text_rel) | orig_in_text:
        mask.update(range(off, off + 4))
    orig_text = image[tbase:tbase + tsize]
    bad = [i for i in range(tsize) if i not in mask and (i >= len(orig_text) or text[i] != orig_text[i])]

    # 3. segment layout inside the object: text, shrd, prvd, bss are folded one after another
    ssize, psize, bsize = obj.sizes[3], obj.sizes[4], obj.sizes[5]
    folded = {0: 0, 3: tsize, 4: tsize + ssize, 5: tsize + ssize + psize}
    segdata = {3: obj.seg['shrd'], 4: obj.seg['prvd']}
    M = 0xFFFFFFFF

    def where(addr):
        """object relocation address -> (segment, offset in it)"""
        for k in (5, 4, 3, 0):
            if addr >= folded[k] and (k != 5):
                return k, addr - folded[k]
        return 0, addr

    # image offset of each segment: from overrides, else from the text relocations
    bases = {}
    seg_img = {0: tbase}
    for k, opt in ((3, a.shrd), (4, a.prvd), (5, a.bss)):
        if opt:
            seg_img[k] = int(opt, 16) - TEXT_BASE

    def check_reloc(label, objval, origval, r):
        if r.cls == 7:
            target = obj.symbols[r.sym]
            want = candidates(names, target.name)
            if not want:
                problems.append(f'{label}: external {target.name} is not in the name list '
                                f'(original points at {(origval + TEXT_BASE) & M:#x})')
            elif not any(origval == (w - TEXT_BASE + objval) & M for w in want):
                problems.append(f'{label}: {target.name} -> original {(origval + TEXT_BASE) & M:#x}, '
                                f'expected {(want[0] + objval) & M:#x}')
        elif r.cls in folded:
            bases.setdefault(r.cls, set()).add((origval - objval) & M)

    for off, r in sorted(text_rel.items()):
        check_reloc(f'text +{off:#x}', be32(text, off), be32(image, tbase + off), r)
    for k in (3, 4, 5):
        if k not in seg_img and len(bases.get(k, ())) == 1:
            seg_img[k] = (next(iter(bases[k])) + folded[k]) & M

    # 4. shared and private data: bytes, relocation positions and targets
    data_ok = True
    for k, label in ((3, 'shrd'), (4, 'prvd')):
        seg = segdata[k]
        if not seg:
            continue
        if k not in seg_img:
            data_ok = False
            print(f'{label}: {len(seg)} bytes, base not determined (give --{label} ADDR)')
            continue
        img = seg_img[k]
        rel = {}
        for off, r in obj_rel.items():
            kk, o = where(off)
            if kk == k:
                rel[o] = r
        orig_rel = {o - img for o in orig_relocs if img <= o < img + len(seg)}
        dmask = set()
        for o in set(rel) | orig_rel:
            dmask.update(range(o, o + 4))
        for o in sorted(orig_rel - set(rel)):
            problems.append(f'{label} +{o:#x}: original has a relocated long, object does not')
        for o in sorted(set(rel) - orig_rel):
            problems.append(f'{label} +{o:#x}: object has a relocation, original does not')
        for o, r in sorted(rel.items()):
            check_reloc(f'{label} +{o:#x}', be32(seg, o), be32(image, img + o), r)
        orig_seg = image[img:img + len(seg)]
        dbad = [i for i in range(len(seg)) if i not in dmask and (i >= len(orig_seg) or seg[i] != orig_seg[i])]
        data_ok &= not dbad
        print(f'{label}: {len(seg)} bytes at {img + TEXT_BASE:#x}: '
              + ('match' if not dbad else f'{len(dbad)} bytes differ, first at +{dbad[0]:#x}'))
    if bsize:
        print(f'bss: {bsize} bytes at ' + (f'{seg_img[5] + TEXT_BASE:#x}' if 5 in seg_img else 'an undetermined address'))

    for cls, vals in bases.items():
        if len(vals) > 1:
            problems.append(f'segment {mwcobj.SEGS[cls]} relocations imply {len(vals)} different bases: '
                            + ', '.join(f'{(v + TEXT_BASE) & M:#x}' for v in sorted(vals)[:6]))
    # data relocations made each base agree with the text's too
    for k in (3, 4, 5):
        if k in seg_img and k in bases and len(bases[k]) == 1 and (next(iter(bases[k])) + folded[k]) & M != seg_img[k]:
            problems.append(f'segment {mwcobj.SEGS[k]}: relocations put it at '
                            f'{(next(iter(bases[k])) + folded[k] + TEXT_BASE) & M:#x}, not {seg_img[k] + TEXT_BASE:#x}')
    if 0 in bases and (len(bases[0]) > 1 or next(iter(bases[0])) != tbase):
        problems.append('text relocations do not point into this module at its anchored address')

    # report per function
    edges = [s.value for s in funcs] + [tsize]
    print(f'text: {tsize} bytes at {tbase + TEXT_BASE:#x} (anchored on {sym.name})')
    for i, s in enumerate(funcs):
        lo, hi = edges[i], edges[i + 1]
        nbad = sum(1 for x in bad if lo <= x < hi)
        expect = lookup(names, s.name)
        place = '' if expect is None or expect == tbase + lo + TEXT_BASE else f'  (name list says {expect:#x})'
        print(f'  {"OK  " if nbad == 0 else "DIFF"} {s.name:18} {tbase + lo + TEXT_BASE:#07x} {hi - lo:5} bytes'
              + (f'  {nbad} differ, first at {tbase + next(x for x in bad if lo <= x < hi) + TEXT_BASE:#x}' if nbad else '') + place)
    for p in problems[:40 if not a.verbose else None]:
        print('  !', p)
    ok = not bad and not problems and data_ok
    print('MATCH' if ok else 'MISMATCH')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
