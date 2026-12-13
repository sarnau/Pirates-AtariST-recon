"""Compile game modules from source/dat/src with MWC 3.0.5 and compare them with PIRATES.DAT.

  cd /Users/sarnau/Downloads/Hatari/hatari-mcp
  uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/trymodule.py soundsel.c [more.c ...] [-S]

All files are compiled in one emulator boot. -S also writes the compiler's
assembly next to each object (build/tree/obj/NAME.S), which is the quickest way
to see what a statement turned into. Each object is then checked by objdiff.
"""
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import mwcenv, objdiff, handedits

SRC = HERE.parent / 'dat/src'


def main(args):
    want_s = '-S' in args
    files = [a for a in args if not a.startswith('-')]
    tree = mwcenv.Tree()
    for h in SRC.glob('*.h'):                 # headers are always installed
        tree.put(f'src/{h.name.upper()}', h.read_text())
    files = [f for f in files if not f.endswith('.h')]
    cmds = []
    for f in files:
        stem = Path(f).stem.lower()
        tree.put(f'src/{stem.upper()}{Path(f).suffix.upper()}', (SRC / f).read_text())
    edited = handedits.prepare(tree, files)       # cc -S + hand edit, see handedits.py
    for f in files:
        stem = Path(f).stem.lower()
        cmds.append(f'cc -c -o c:\\obj\\{stem}.o ' + edited.get(f, f'c:\\src\\{stem}{Path(f).suffix.lower()}'))
        if want_s and f.endswith('.c'):
            cmds.append(f'cc -S -o c:\\obj\\{stem}.s c:\\src\\{stem}.c')
    for f in files:
        o = tree.path / 'obj' / (Path(f).stem.lower() + '.o')
        if o.exists():
            o.unlink()
    log = tree.batch(cmds)
    log = '\n'.join(l for l in log.splitlines() if l.strip() not in ('', '$'))
    if log:
        print(log)
    status = 0
    for f in files:
        o = tree.path / 'obj' / (Path(f).stem.lower() + '.o')
        print(f'== {f}')
        if not o.exists():
            print('   no object (compile error)'); status = 1; continue
        status |= objdiff.main([str(o)])
    return status


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
