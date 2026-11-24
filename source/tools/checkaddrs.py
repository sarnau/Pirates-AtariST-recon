"""Check the addresses written in the sources and docs against Ghidra.

  python3 checkaddrs.py extract > cands.tsv
  (run extracted/analysis/ghidra_scripts/CheckAddrs.java on PIRATES.DAT with "cands.tsv dat.tsv",
   and on PIRATES.PRG with "cands.tsv prg.tsv")
  python3 checkaddrs.py merge dat.tsv prg.tsv

extract lists every 5-digit address 0x10000..0x3EFFF in source/dat/src, source/prg, the READMEs and
extracted/analysis/*.md, with the identifier just before and just after it (TSV: file, line, addr, before, after,
rangeEnd, text). CheckAddrs.java flags an address when a symbol named next to it is neither at it nor contains
it (NAMED), when a bare TEXT address falls inside an instruction (MID), and says when it fits as a run-time
address, Ghidra - 0x4A02 (RUNTIME, MID/RT?). merge drops what is right as a loader address (0x10000..0x10817
and not flagged on PIRATES.PRG) and prints the rest.

Expect false alarms: a name next to an address that is not its name (`Supexec`, a call site "GetTerrain
(0x15234)"), and the run-time addresses of other builds in runtime_verification.md. On 24 Nov the C_CODE files
had 26 wrong function addresses (fixed); the rest of the 3,065 mentions had two (fixed).
"""
import re, glob, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
GLOBS = ['source/dat/src/*.c', 'source/dat/src/*.s', 'source/dat/src/*.h', 'source/prg/*.c', 'source/prg/*.s',
         'source/*.md', 'source/dat/*.md', 'extracted/analysis/*.md']
A = re.compile(r'(?<![\w$])0x([0-9A-Fa-f]{5})(?![0-9A-Fa-f])')
LOADER_END = 0x10817


def extract():
    for g in GLOBS:
        for f in sorted(ROOT.glob(g)):
            for n, line in enumerate(f.open(encoding='utf-8', errors='replace'), 1):
                for m in A.finditer(line):
                    if not 0x10000 <= int(m.group(1), 16) <= 0x3EFFF:
                        continue
                    pre, post = line[:m.start()], line[m.end():]
                    b = re.search(r'([A-Za-z_]\w*)[`\'"]?(?:\(\))?\s*[:/(@=,]?\s*(?:at|is|@)?\s*[(`]?\s*$', pre)
                    a = re.match(r'\s*[:)`,]?\s*\(?`?([A-Za-z_]\w*)', post)
                    rng = 1 if re.search(r'0x[0-9A-Fa-f]{4,6}\s*(?:-|\.\.|–|—|to|\.\.\.|…)\s*$', pre) else 0
                    print('\t'.join([str(f.relative_to(ROOT)), str(n), '0x' + m.group(1).lower(),
                                     b.group(1) if b else '', a.group(1) if a else '', str(rng),
                                     line.strip().replace('\t', ' ')[:200]]))


def merge(dat, prg):
    flagged = {tuple(l.split('\t')[1:3]) for l in open(prg)}
    for l in open(dat):
        p = l.split('\t')
        if int(p[2], 16) <= LOADER_END and (p[1], p[2]) not in flagged:
            continue
        sys.stdout.write(l)


if __name__ == '__main__':
    merge(*sys.argv[2:4]) if sys.argv[1:2] == ['merge'] else extract()
