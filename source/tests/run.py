"""Run the differential tests of the C_CODE modules under Hatari.

  cd /Users/sarnau/Downloads/Hatari/hatari-mcp
  uv run python -I /Users/sarnau/Downloads/Pirates-AtariST-recon/source/tests/run.py <test>... [options]

Tests: util, gfx, blit, melee, or all. Each test links an assembly module of the game
(source/dat/src/*.s) with its C version (*.c, its functions renamed), calls both with the
same inputs and compares the results. The game sources are taken from source/dat/src as
they are now; nothing of them is copied into source/tests.

Options:
  --fix        compile the C with FIX_BUGS 1 (util, gfx; the other modules have no fixes)
  --quick      gfx: only the timing and the FIX_BUGS check, no differential part
  --only=...   util: the parts to run, as letters (default lipdrmts: LZW, IntToPString,
               DrawNumberPadded, SDiv, Random, BlockMoveBackward, DrawTileString, SinMul)
  --bench      melee: the speed benchmark (-DBENCH=3000) instead of the test

Each test has its own toolchain tree, source/build/tree_tests_<test>. The data the tests
read (the LZW pictures, the fencing moves table) is extracted at run time from the game's
resource files in extracted/files_DiskA and files_DiskB. Results are copied to
source/build/tests/<test>.txt.

Prints the checks and differences of each test; exits with 1 if any test found a
difference or did not finish.
"""
import re, struct, sys, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent                       # the Pirates folder
SRC = HERE.parent / 'dat/src'
BUILD = HERE.parent / 'build'
DISK_A = ROOT / 'extracted/files_DiskA'
DISK_B = ROOT / 'extracted/files_DiskB'
sys.path.insert(0, str(HERE.parent / 'tools'))
sys.path.insert(0, str(ROOT / 'extracted/analysis/tools'))
import mwcenv, linkdat

C_FLAGS = '-DCOPY_PROTECTION=0 -DC_CODE=1'


def tree_for(name):
    tree = mwcenv.Tree(BUILD / f'tree_tests_{name}')
    for h in SRC.glob('*.h'):
        tree.put(f'src/{h.name.upper()}', h.read_bytes())
    return tree


def put_files(tree, folder, names):
    for n in names:
        tree.put(f'src/{Path(n).name.upper()}', (folder / n).read_bytes())


def clear(tree, *names):
    for n in names:
        p = tree.path / 'obj' / n
        if p.exists():
            p.unlink()


def read_result(tree, name):
    p = tree.path / 'obj' / name
    return p.read_text(errors='replace') if p.exists() else None


def console(log):
    keep = [l for l in log.splitlines() if l.strip() not in ('', '$')
            and 'Strict:' not in l and 'outdated ranlib' not in l and 'promoted to long' not in l]
    return '\n'.join(keep)


# ---------------------------------------------------------------- util: asmutil + lzw

def lzw_data():
    """LZWDATA.BIN: every LZW block the game decompresses (the 65 'Anim' resources of APIRATES.REZ
    and BPIRATES.REZ, and the title block of XPIRATES.REZ, with the length the game passes), each
    with the output length and checksum that mpslzw.py gives.
    Record: name[8], srcLen.l, outLen.l, sum.l (sum of bytes * (i % 251 + 1)), data padded to even."""
    import rez, mpslzw
    blobs = []
    for f in (DISK_A / 'APIRATES.REZ', DISK_B / 'BPIRATES.REZ'):
        for typ, rid, name, attr, body in rez.resources(f.read_bytes()):
            if typ == 'Anim':
                blobs.append((f'{f.name[0]}A{rid:04d}', body))
    x = (DISK_A / 'XPIRATES.REZ').read_bytes()
    off = struct.unpack_from('>I', x, 0)[0]
    blobs.append(('XTITLE', x[off:off + 30372]))
    out = bytearray(struct.pack('>H', len(blobs)))
    for name, b in blobs:
        o = mpslzw.decompress(b, len(b))
        s = sum(v * (i % 251 + 1) for i, v in enumerate(o)) & 0xFFFFFFFF
        out += name.encode().ljust(8, b'\0') + struct.pack('>III', len(b), len(o), s) + b + (b'\0' if len(b) & 1 else b'')
    return bytes(out), len(blobs)


def util_bridge():
    """bxasmut.s: xasmutil.s with its entries renamed b<name> and its calls going to the test's
    renamed C functions (casmutil.c), so that it links beside asmutil.s."""
    s = (SRC / 'xasmutil.s').read_text(encoding='latin-1')
    for n in ('CosMulReg', 'SinMul', 'DrawNumPadReg', 'WaitTicksReg', 'RandomMod', 'SDiv'):
        s = re.sub(r'(\.globl\t|^)' + n + r'_', r'\1b' + n + '_', s, flags=re.M)
    for a, b in (('CosMul', 'cCosMul'), ('SinMulThunk', 'cSinMul'), ('DrawNumberPadded', 'cDrawNumPad'),
                 ('WaitTicks', 'cWaitTicks'), ('RandomModThunk', 'cRandomMod'), ('SDivThunk', 'cSDiv')):
        s = s.replace('jsr\t' + a + '_', 'jsr\t' + b + '_')
    return s


def test_util(opts):
    tree = tree_for('util')
    put_files(tree, SRC, ['asmutil.c', 'lzw.c', 'asmutil.s', 'lzw.s'])
    put_files(tree, HERE / 'util', ['utest.c', 'casmutil.c', 'clzw.c', 'tglue.s'])
    tree.put('src/BXASMUT.S', util_bridge())
    tree.put('src/CCHK.H', '/* empty: casmutil.c and clzw.c rename the C functions */\n')
    data, n = lzw_data()
    tree.put('src/LZWDATA.BIN', data)
    print(f'LZWDATA.BIN: {n} blocks, {len(data)} bytes')
    fl = '-DFIX_BUGS=1 -DFIXT ' if opts['fix'] else ''
    clear(tree, 'RESULT.TXT', 'UTEST.PRG')
    cmds = [f'cc {fl}-c -o c:\\obj\\utest.o c:\\src\\utest.c',
            f'cc {fl}-c -o c:\\obj\\casmutil.o c:\\src\\casmutil.c',
            f'cc {fl}-c -o c:\\obj\\clzw.o c:\\src\\clzw.c',
            'cc -c -o c:\\obj\\asmutil.o c:\\src\\asmutil.s',
            'cc -c -o c:\\obj\\lzw.o c:\\src\\lzw.s',
            'cc -c -o c:\\obj\\tglue.o c:\\src\\tglue.s',
            'cc -c -o c:\\obj\\bxasmut.o c:\\src\\bxasmut.s',
            'cc -o c:\\obj\\utest.prg c:\\obj\\utest.o c:\\obj\\casmutil.o c:\\obj\\clzw.o c:\\obj\\asmutil.o '
            'c:\\obj\\lzw.o c:\\obj\\tglue.o c:\\obj\\bxasmut.o',
            'c:\\obj\\utest.prg ' + opts['only']]
    log = tree.batch(cmds, timeout_s=7200)
    res = read_result(tree, 'RESULT.TXT')
    m = res and re.search(r'done in (\d+) ticks: (\d+) checks, (\d+) FAILS', res)
    return log, res, (int(m.group(2)), int(m.group(3))) if m else None


# ---------------------------------------------------------------- gfx: gfxprim + ikbd

def gfx_names():
    """The C side's renames: every global of gfxprim.s and ikbd.s, as c + the first 14 characters."""
    names = set()
    for f in ('gfxprim.s', 'ikbd.s'):
        for l in (SRC / f).read_text(encoding='latin-1').splitlines():
            m = re.match(r'\s*\.globl\s+(\w+)_\s*$', l.split('/')[0])
            if m:
                names.add(m.group(1))
    ren, used = {}, set()
    for n in sorted(names):
        v = 'c' + n[:14]
        assert v not in used, v
        used.add(v)
        ren[n] = v
    return ren


def test_gfx(opts):
    tree = tree_for('gfx')
    ren = gfx_names()
    put_files(tree, SRC, ['gfxprim.s', 'ikbd.s', 'blit.s', 'gfxprim.c', 'ikbd.c'])
    put_files(tree, HERE / 'gfx', ['dtest.c', 'tthunk.s'])
    tree.put('src/CCHK.H', '\n'.join(['/* generated by tests/run.py: the C side of the gfx test */', '#ifdef CCODE_FILE']
                                     + [f'#define {n}\t{v}' for n, v in ren.items()] + ['#endif', '']))
    tree.put('src/TNAMES.H', '\n'.join(f'#define C_{n}\t{v}' for n, v in ren.items()) + '\n')
    # ikbdvec.s with its calls going to the renamed C functions
    vec = (SRC / 'ikbdvec.s').read_text(encoding='latin-1')
    vec = re.sub(r'\b(\w+)_\b', lambda m: ren[m.group(1)] + '_' if m.group(1) in ren else m.group(0), vec)
    tree.put('src/IKBDVECR.S', vec)
    clear(tree, 'DTEST.OUT', 'DTEST.TOS')
    cf = C_FLAGS + ' -DC_CHECK=0' + (' -DFIX_BUGS=1' if opts['fix'] else '')
    cmds = ['cc -c -o c:\\obj\\gfxa.o c:\\src\\gfxprim.s', 'cc -c -o c:\\obj\\ikbda.o c:\\src\\ikbd.s',
            'cc -c -o c:\\obj\\blita.o c:\\src\\blit.s',
            f'cc -c {cf} -o c:\\obj\\gfxc.o c:\\src\\gfxprim.c', f'cc -c {cf} -o c:\\obj\\ikbdc.o c:\\src\\ikbd.c',
            'cc -c -o c:\\obj\\vecc.o c:\\src\\ikbdvecr.s', 'cc -c -o c:\\obj\\thunk.o c:\\src\\tthunk.s',
            ('cc -DQUICK ' if opts['quick'] else 'cc ') + '-o c:\\obj\\dtest.tos c:\\src\\dtest.c c:\\obj\\gfxa.o '
            'c:\\obj\\ikbda.o c:\\obj\\blita.o c:\\obj\\gfxc.o c:\\obj\\ikbdc.o c:\\obj\\vecc.o c:\\obj\\thunk.o',
            'c:\\obj\\dtest.tos']
    log = tree.batch(cmds, timeout_s=7200)
    res = read_result(tree, 'DTEST.OUT')
    ok = res and 'done' in res
    m = res and re.search(r'ops (\d+), differences (\d+)', res)
    if m:
        return log, res, (int(m.group(1)), int(m.group(2)))
    if ok and opts['quick']:
        return log, res, 'timing only'
    return log, res, None


# ---------------------------------------------------------------- blit

def test_blit(opts):
    tree = tree_for('blit')
    put_files(tree, SRC, ['blit.c', 'blit.s'])
    put_files(tree, HERE / 'blit', ['tblit.c', 'cchk.h'])
    clear(tree, 'RESULT.TXT', 'RESULTG.TXT', 'TBLIT.PRG', 'TBLITG.PRG')
    cf = C_FLAGS + ' -DC_CHECK=1'
    cmds = [f'cc -c {cf} -o c:\\obj\\blitc.o c:\\src\\blit.c',
            f'cc -c {cf} -DBLIT_GENERIC=1 -o c:\\obj\\blitg.o c:\\src\\blit.c',
            'cc -c -o c:\\obj\\blits.o c:\\src\\blit.s',
            'cc -c -o c:\\obj\\tblit.o c:\\src\\tblit.c',
            'cc -o c:\\obj\\tblit.prg c:\\obj\\tblit.o c:\\obj\\blitc.o c:\\obj\\blits.o',
            'cc -o c:\\obj\\tblitg.prg c:\\obj\\tblit.o c:\\obj\\blitg.o c:\\obj\\blits.o',
            'c:\\obj\\tblit.prg c:\\obj\\result.txt',
            'c:\\obj\\tblitg.prg c:\\obj\\resultg.txt']
    log = tree.batch(cmds, timeout_s=3600)
    a, g = read_result(tree, 'RESULT.TXT'), read_result(tree, 'RESULTG.TXT')
    res = (a or 'no result.txt\n') + '\n---- BLIT_GENERIC=1 (the dbf-exact fallback loop of DrawMaskedBitmap)\n' + (g or 'no resultg.txt\n')
    counts = [re.search(r'END (\d+) tests, (\d+) failed', r) if r else None for r in (a, g)]
    if not all(counts):
        return log, res, None
    return log, res, (sum(int(m.group(1)) for m in counts), sum(int(m.group(2)) for m in counts))


# ---------------------------------------------------------------- melee

def fencing_moves():
    """The fencing moves table the game loads: resource Data 1 of APIRATES.REZ (1,024 bytes)."""
    import rez
    for typ, rid, name, attr, body in rez.resources((DISK_A / 'APIRATES.REZ').read_bytes()):
        if typ == 'Data' and rid == 1:
            assert len(body) == 1024
            return body
    raise SystemExit('APIRATES.REZ has no Data 1')


def test_melee(opts):
    tree = tree_for('melee')
    put_files(tree, SRC, ['meleeeng.c', 'meleeeng.s'])
    put_files(tree, HERE / 'melee', ['mtest.c', 'mtstub.s'])
    moves = fencing_moves()
    tree.put('src/MMOVES.H', '/* generated by tests/run.py from APIRATES.REZ, resource Data 1 */\n'
             'unsigned char realMoves[1024] = {\n'
             + ',\n'.join('\t' + ', '.join(str(b) for b in moves[i:i + 16]) for i in range(0, 1024, 16)) + '\n};\n')
    tree.put('src/CCHK.H', linkdat.check_header(['meleeeng.s']))
    tree.put('src/MCHECK.C', '#define COPY_PROTECTION 0\n#define C_CODE 1\n#define C_CHECK 1\n#include "meleeeng.c"\n')
    clear(tree, 'MTEST.TXT', 'MBENCH.TXT', 'MTEST.PRG')
    bench = '-DBENCH=3000 ' if opts['bench'] else ''
    cmds = ['cc -c -o c:\\obj\\meleec.o c:\\src\\mcheck.c',
            'cc -c -o c:\\obj\\meleeeng.o c:\\src\\meleeeng.s',
            'cc -c -o c:\\obj\\mtstub.o c:\\src\\mtstub.s',
            f'cc {bench}-c -o c:\\obj\\mtest.o c:\\src\\mtest.c',
            'cc -o c:\\obj\\mtest.prg c:\\obj\\mtest.o c:\\obj\\meleeeng.o c:\\obj\\meleec.o c:\\obj\\mtstub.o',
            'c:\\obj\\mtest.prg']
    log = tree.batch(cmds, timeout_s=3600)
    res = read_result(tree, 'MBENCH.TXT' if bench else 'MTEST.TXT')
    if bench:
        return log, res, 'benchmark only' if res and 'DONE' in res else None
    m = res and 'DONE' in res and re.search(r'trials (\d+), failed (\d+)', res)
    return log, res, (int(m.group(1)), int(m.group(2))) if m else None


TESTS = {'util': (test_util, 'checks'), 'gfx': (test_gfx, 'operations'), 'blit': (test_blit, 'blits'),
         'melee': (test_melee, 'trials')}


def main(argv):
    names = [a for a in argv if not a.startswith('--')]
    if names == ['all']:
        names = list(TESTS)
    if not names or any(n not in TESTS for n in names):
        print(__doc__)
        return 2
    opts = {'fix': '--fix' in argv, 'quick': '--quick' in argv, 'bench': '--bench' in argv,
            'only': next((a.split('=', 1)[1] for a in argv if a.startswith('--only=')), '')}
    (BUILD / 'tests').mkdir(parents=True, exist_ok=True)
    summary, bad = [], False
    for n in names:
        fn, unit = TESTS[n]
        print(f'==== {n}')
        t0 = time.time()
        log, res, counts = fn(opts)
        secs = time.time() - t0
        shown = set((res or '').splitlines())
        print('\n'.join(l for l in console(log).splitlines() if l not in shown))   # compiler messages
        print(res if res else 'no result file')
        (BUILD / 'tests' / f'{n}.txt').write_text(res or console(log))
        if counts is None:
            row = f'{n}: DID NOT FINISH ({secs:.0f} s)'
            bad = True
        elif isinstance(counts, str):
            row = f'{n}: {counts}, no differential part ({secs:.0f} s)'
        else:
            row = f'{n}: {counts[0]} {unit}, {counts[1]} differences ({secs:.0f} s)'
            bad |= counts[1] != 0
        summary.append(row)
    print('==== summary' + (' (FIX_BUGS 1)' if opts['fix'] else ''))
    print('\n'.join(summary))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
