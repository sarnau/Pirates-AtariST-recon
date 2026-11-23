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
* the module's initialised data (PRVD) is compared against the original data at
  the base the data relocations imply.

Exit status 0 when text and data both match.
"""
import argparse, struct, sys
from pathlib import Path
import mwcobj

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
TEXT_BASE = 0x10000          # Ghidra / documentation addresses = image offset + 0x10000


def load_names(path):
    names = {}
    for line in Path(path).read_text().splitlines():
        if '\t' in line:
            n, a = line.split('\t')
            names[n] = int(a, 16)
    return names


def lookup(names, objname):
    """Object names are C names + '_', cut to 16 characters."""
    base = objname[:-1] if objname.endswith('_') else objname
    if base in names:
        return names[base]
    hits = [n for n in names if (n + '_')[:16] == objname]
    return names[hits[0]] if len(hits) == 1 else None


def be32(b, o):
    return struct.unpack('>I', b[o:o + 4])[0]


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('obj')
    ap.add_argument('--prg', default=str(ROOT / 'extracted/files_DiskA/PIRATES.DAT'))
    ap.add_argument('--names', default=str(HERE / 'names_dat.tsv'))
    ap.add_argument('-v', '--verbose', action='store_true')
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

    # 3. relocation targets: one base per segment, externals by name
    bases = {}
    for off, r in sorted(obj_rel.items()):
        where = off if off < tsize else off - tsize
        seg_bytes = text if off < tsize else obj.seg['prvd']
        if where + 4 > len(seg_bytes):
            continue
        objval = be32(seg_bytes, where)
        img_off = tbase + off if off < tsize else None
        if img_off is None:
            continue                                # data relocations: checked with the data
        origval = be32(image, img_off)
        if r.cls == 7:
            target = obj.symbols[r.sym]
            want = lookup(names, target.name)
            # objval is the addend: the original must hold symbol address + addend
            if want is None:
                problems.append(f'text +{off:#x}: external {target.name} is not in the name list '
                                f'(original points at {origval + TEXT_BASE:#x})')
            elif origval != want - TEXT_BASE + objval:
                problems.append(f'text +{off:#x}: {target.name} -> original {origval + TEXT_BASE:#x}, '
                                f'expected {want + objval:#x}')
        else:
            bases.setdefault(r.cls, set()).add(origval - objval)
    for cls, vals in bases.items():
        if len(vals) > 1:
            problems.append(f'segment {mwcobj.SEGS[cls]} relocations imply {len(vals)} different bases: '
                            + ', '.join(f'{v + TEXT_BASE:#x}' for v in sorted(vals)[:6]))

    # 4. initialised data
    data_ok = True
    prvd = obj.seg['prvd']
    if prvd:
        dbase_set = bases.get(4)
        if dbase_set and len(dbase_set) == 1:
            dbase = next(iter(dbase_set)) + tsize       # object data values are folded after the text
            orig_data = image[dbase:dbase + len(prvd)]
            dmask = set()
            for off in data_rel:
                dmask.update(range(off - tsize, off - tsize + 4))
            dbad = [i for i in range(len(prvd)) if i not in dmask and (i >= len(orig_data) or prvd[i] != orig_data[i])]
            data_ok = not dbad
            print(f'data: {len(prvd)} bytes at {dbase + TEXT_BASE:#x}: '
                  + ('match' if data_ok else f'{len(dbad)} bytes differ, first at +{dbad[0]:#x}'))
        else:
            print(f'data: {len(prvd)} bytes, base not determined (no single PRVD base from the text relocations)')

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
