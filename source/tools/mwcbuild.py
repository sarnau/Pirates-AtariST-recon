"""Build a program with the real Mark Williams C toolchain, run under Hatari.

Usage (from the hatari-mcp checkout, which provides the emulator driver):
  cd /Users/sarnau/Downloads/Hatari/hatari-mcp
  uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools/mwcbuild.py prg

--no-protection builds without the copy protection (-DCOPY_PROTECTION=0, and
without the target's protection_files: vectors.s for the loader) into
source/build/noprot/, without comparing.

--c-code builds the target's C versions of its assembly files instead (for the
loader linea.c and vectors.c, see there) into source/build/ccode/, or with
--no-protection too into source/build/noprot_ccode/ (where linkdat.py --c-code
puts the C game), without comparing.

Target "prg" rebuilds PIRATES.PRG from source/prg and checks it against the
original on the disk (extracted/files_DiskA/AUTO/PIRATES.PRG).

The toolchain is installed into a fresh work tree each run, following
INSTALL.DAT of Mark Williams C 3.0.5, with one change: crts0.o comes from
MWC 2.1.7, the start-up code the game was linked with.
"""
import hashlib, os, shutil, sys, tempfile
from pathlib import Path
from hatari_mcp import server as h

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent                       # the Pirates folder
MWC = Path('/Users/sarnau/Hatari_C/Compiler/Mark Williams C')
MWC305 = MWC / 'Mark Williams C for the Atari ST, 3.0.5'
CRT0_217 = MWC / 'Mark Williams C 2.1.7 (Atari ST)/mark_williams_1/LIB/CRTS0.O'

TARGETS = {
    'prg': dict(src=HERE.parent / 'prg', files=['main.c', 'linea.s', 'vectors.s'], out='PIRATES.PRG',
                protection_files=['vectors.s', 'vectors.c'],
                c_code={'linea.s': 'linea.c', 'vectors.s': 'vectors.c'},
                orig=ROOT / 'extracted/files_DiskA/AUTO/PIRATES.PRG'),
}


def install(tree: Path) -> None:
    """Lay out C:\\bin, \\lib, \\include, \\tmp the way INSTALL.DAT does."""
    for line in (MWC305 / 'Disk 1/INSTALL.DAT').read_text(errors='replace').splitlines():
        parts = line.split()
        if len(parts) < 3 or not parts[0].isdigit():
            continue
        disk, name, directory = parts[0], parts[1], parts[2]
        found = [p for p in (MWC305 / f'Disk {disk}').rglob('*') if p.is_file() and p.name.lower() == name.lower()]
        if not found:
            continue
        dest = tree / directory.strip('\\').lower()
        dest.mkdir(parents=True, exist_ok=True)
        shutil.copy(found[0], dest / name.upper())
    (tree / 'tmp').mkdir(exist_ok=True)
    shutil.copy(CRT0_217, tree / 'lib/CRTS0.O')


def run(cmd: str) -> str:
    prog, _, args = cmd.partition(' ')
    reply = h.run_program(prog, args=args, wait=True, timeout_s=60)
    if 'still running' in reply:            # cc.ttp waits for Return at the end
        h.key_press('Return')
        h.wait(100)
    return reply


def main(target: str, protect: bool = True, ccode: bool = False) -> int:
    t = TARGETS[target]
    cflags = ('' if protect else '-DCOPY_PROTECTION=0 ') + ('-DC_CODE=1 ' if ccode else '')
    tree = Path(tempfile.mkdtemp(prefix='mwc_'))
    install(tree)
    files = [t['c_code'].get(f, f) if ccode else f for f in t['files']]
    files = [f for f in files if protect or f not in t.get('protection_files', ())]
    for f in files:
        shutil.copy(t['src'] / f, tree / f.upper())
    sources = ' '.join('c:\\' + f for f in files)
    out = 'c:\\' + t['out'].lower()
    h.start(); h.set_turbo(True); h.mount_gemdos(str(tree))
    try:
        print(run(f'C:\\BIN\\CC.TTP {cflags}-o {out} {sources}'))
        print(run(f'C:\\BIN\\STRIP.PRG {out}'))
    finally:
        h.quit()
    built = tree / t['out']
    variant = '_'.join(v for v, on in (('noprot', not protect), ('ccode', ccode)) if on)
    dest = ROOT / 'source/build' / variant / t['out']
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(built, dest)
    a, b = built.read_bytes(), t['orig'].read_bytes()
    print(f"{t['out']}: {len(a)} bytes, sha1 {hashlib.sha1(a).hexdigest()}  -> {dest}")
    if not protect or ccode:
        print(f'built {variant}: not compared with the original')
        return 0
    if a == b:
        print('BYTE-IDENTICAL to', t['orig'])
        return 0
    diff = sum(1 for x, y in zip(a, b) if x != y) + abs(len(a) - len(b))
    print(f'DIFFERS from the original: {diff} bytes')
    return 1


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    sys.exit(main(args[0] if args else 'prg', '--no-protection' not in sys.argv, '--c-code' in sys.argv))
