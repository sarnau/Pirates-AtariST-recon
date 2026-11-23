"""PIRATES.DAT address range -> Mark Williams C 3.0.5 assembler source.

  python3 dis2mwc.py MODULE [-o out.s]          # a preset from MODULES below
  python3 dis2mwc.py --code 303a0:304d4 [--data lo:hi:fmt ...] [--shrd lo:hi] [--bssd lo:hi]

Inputs:
  * the objdump listing (extracted/analysis/decompiled/PIRATES_DAT.lst) for the
    instructions; the image bytes for the encodings;
  * the original relocation table (mwcobj.read_prg) for every relocated long;
  * names_dat.tsv for the names of functions and data, and the decompile
    (PIRATES_DAT.c) for the function header comments.

Output conventions (MWC as syntax: '/' comments, '$' immediates, C names + '_'):
  * branch and pc-relative targets inside the module get a label L<address>
    (the Ghidra address, so the source can be read next to the listing);
  * named functions are .globl Name_; named data is .globl when another module
    refers to it;
  * relocated longs become symbol expressions: own text/data by label, others by
    their Ghidra name + offset (externals are resolved by ld);
  * anything the assembler cannot express (absolute short addressing, forms
    whose encoding differs, data words) is written as .word with the
    mnemonic in a comment, relocated longs in it as .long SYMBOL.

Presets (MODULES) also give: data = data inside the text; fmts = row format of a
data label ('b'/'w'/'l', + 'd' decimal or 's' signed, values per row); force =
ranges always written as .word; decrypt = run-time patches of encrypted words
(resource.s: the comments then show the decrypted instruction, which needs
m68k-elf-objdump). --comments takes a TSV of Ghidra comments (address,
eol/pre/plate, text with \\n) and puts them into the source.

--refine (run under the hatari-mcp uv environment): assembles the output with a
label in front of every unit, compares each unit with the original bytes and
turns every unit that does not reproduce (or that the assembler rejects) into
.word, until the whole text matches. The fallback list is cached in
<out>.fallback so later conversions start from it.
"""
import argparse, bisect, re, struct, sys, os
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
sys.path.insert(0, str(HERE))
import mwcobj

B = 0x10000
LST = ROOT / 'extracted/analysis/decompiled/PIRATES_DAT.lst'
DEC = ROOT / 'extracted/analysis/decompiled/PIRATES_DAT.c'

# ---------------------------------------------------------------- module presets
# code: text range; data: data-in-text ranges (lo, hi, fmt) fmt = b/w/l;
# shrd / bssd: the module's own ranges in the shared region and the BSS.
MODULES = {
    'lzw':      dict(code=(0x303A0, 0x304D4), bssd=[(0x3835A, 0x39B5A)]),
    'asmutil':  dict(code=(0x2C7AE, 0x2C9D8), shrd=[(0x32130, 0x321BC)],
                     fmts={0x32130: ('wd', 6), 0x3213C: ('bd', 16)}),
    'mididigi': dict(code=(0x2E430, 0x2E686), shrd=[(0x322B0, 0x363CA)], bssd=[(0x3817C, 0x381B6)],
                     fmts={0x322B0: ('b', 12)}),
    'diskchk':  dict(code=(0x1F360, 0x1F5A8), data=[(0x1F46E, 0x1F47A, 'w'), (0x1F59C, 0x1F5A8, 'w')]),
    'resource': dict(code=(0x28528, 0x28D88), shrd=[(0x32012, 0x32018)], fmts={0x32012: ('l', 1)},
                     # words stored encrypted on disk (see DecryptOpenResFile): written as .word
                     force=[(0x28682, 0x28684), (0x28836, 0x28838), (0x28876, 0x28880), (0x288BC, 0x288BE),
                            (0x288D6, 0x288F8)],
                     # what DecryptOpenResFile does to them at run time (key 0x3E0F; 0xB083 = code CRC)
                     decrypt=[(0x28682, 0x28684, 0xB083), (0x28836, 0x28838, -0x3E0F),
                              (0x28876, 0x28880, 0x3E0F), (0x288BC, 0x288BE, -0x3E0F), (0x288D6, 0x288F8, -0x3E0F)]),
    'seaeng':   dict(code=(0x298BE, 0x2ADBC)),
    'mapeng':   dict(code=(0x2ADBC, 0x2BC96), bssd=[(0x38010, 0x38080)]),
    'meleeeng': dict(code=(0x2BC96, 0x2C7AE), shrd=[(0x32018, 0x32130)],
                     fmts={0x32018: ('bs', 8), 0x320A4: ('bs', 8)}),
    'sound':    dict(code=(0x2CA60, 0x2E430), shrd=[(0x321BC, 0x322B0)], bssd=[(0x38082, 0x3817C)],
                     data=[(0x2CBFA, 0x2CC5A, 'l'), (0x2D264, 0x2D312, 'w'), (0x2D328, 0x2E430, 'w')],
                     fmts={0x321C0: ('w', 12), 0x32280: ('w', 12)}),
    'gfxprim':  dict(code=(0x2E686, 0x2F082)),
    'ikbd':     dict(code=(0x2F082, 0x2FB0E), shrd=[(0x363CA, 0x368A0)], bssd=[(0x381B6, 0x3835A)],
                     fmts={0x363CA: ('bd', 10), 0x363D8: ('w', 4)}),
    'blit':     dict(code=(0x2FB0E, 0x303A0), shrd=[(0x368A0, 0x373F0)], data=[(0x300A0, 0x303A0, 'w')],
                     fmts={0x368A0: ('bd', 16), 0x369A0: ('b', 16), 0x371A0: ('w', 8), 0x371C0: ('w', 8),
                           0x371E0: ('w', 4), 0x37260: ('wd', 10)}),
}

# Object symbols are cut to 16 characters (name + '_'). These Ghidra names collide
# within that limit, so the source uses a shorter name (also add them to names_dat.tsv).
RENAME = {
    'VerifyLoaderVectors_A': 'VerifyVectorsA',
    'VerifyLoaderVectors_B': 'VerifyVectorsB',
    'MaybeMeleeShiftToPlayer': 'ShiftToPlayer',
    'MaybeMeleeShiftToEnemy': 'ShiftToEnemy',
    'DrawNumberPaddedReg': 'DrawNumPadReg',
    'SoundUpdateChannels': 'SoundUpdateAll',
    'SoundUpdateChannel': 'SoundUpdateChan',
    'StartSoundOnChannel0': 'StartSoundOnCh0',
    'StartSoundOnChannel1': 'StartSoundOnCh1',
    'StartSoundOnChannel2': 'StartSoundOnCh2',
    'PlayCannonSampleLow': 'PlayCannonLow',
}

# Functions of modules.tsv that names_dat.tsv does not name (the decompile's name is taken).
EXTRA_NAMES = {
    0x2CB94: 'MidiSend3Thunk',       # decompile: MidiSend3 (a JMP to the real one at 0x2E47A)
}

# ---------------------------------------------------------------- inputs

class Image:
    def __init__(self, patch=None):
        prg = mwcobj.read_prg((ROOT / 'extracted/files_DiskA/PIRATES.DAT').read_bytes())
        self.prg = prg
        self.img = prg.text + prg.data
        if patch:                           # {addr: word}
            img = bytearray(self.img)
            for a, w in patch.items():
                img[a - B:a - B + 2] = struct.pack('>H', w & 0xFFFF)
            self.img = bytes(img)
        self.relocs = set(o + B for o in prg.reloc_offsets)
        self.names = {}
        for line in (HERE / 'names_dat.tsv').read_text().splitlines():
            if '\t' in line:
                n, a = line.split('\t')
                self.names.setdefault(int(a, 16), n)
        for a, n in EXTRA_NAMES.items():
            self.names.setdefault(a, n)
        self.sorted_names = sorted(self.names)
        self.funcs = set()
        for line in (HERE.parent / 'dat/modules.tsv').read_text().splitlines()[1:]:
            p = line.split('\t')
            self.funcs.add(int(p[0], 16))

    def byte(self, a):
        return self.img[a - B]

    def word(self, a):
        return struct.unpack('>H', self.img[a - B:a - B + 2])[0]

    def long(self, a):
        return struct.unpack('>I', self.img[a - B:a - B + 4])[0]

    def bytes(self, a, n):
        return self.img[a - B:a - B + n]

    def name_before(self, t):
        i = bisect.bisect_right(self.sorted_names, t) - 1
        return self.sorted_names[i] if i >= 0 else None


def parse_listing(lo, hi, text=None):
    """addr -> (mnemonic, operand text, length) for the instruction lines in [lo, hi).

    The length counts the hex bytes of the line and of its continuation lines. objdump
    writes a run of zero words as '...', so the listing has gaps; units() fills them."""
    ins = {}
    pat = re.compile(r'^ *([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(\S+)\s*(.*)$')
    cont = re.compile(r'^ *([0-9a-f]+):\t([0-9a-f ]+?)\s*$')
    last = None
    for line in (text or LST.read_text()).splitlines():
        m = pat.match(line)
        if m:
            a = int(m.group(1), 16)
            last = None
            if lo <= a < hi:
                ins[a] = [m.group(3), m.group(4).strip(), len(m.group(2).replace(' ', '')) // 2]
                last = a
            continue
        m = cont.match(line)
        if m and last is not None:
            ins[last][2] += len(m.group(2).replace(' ', '')) // 2
        else:
            last = None
    return {a: tuple(v) for a, v in ins.items()}


def header_comments():
    """function address -> list of comment lines (the decompile's header comment + prototype)."""
    out = {}
    txt = DEC.read_text(errors='replace').split('\n')
    i = 0
    while i < len(txt):
        line = txt[i]
        if line.startswith('// ===== '):
            p = line.split()
            a = int(p[4], 16)
            j = i + 1
            body = []
            while j < len(txt) and not txt[j].startswith('// ===== '):
                body.append(txt[j]); j += 1
            # the /* ... */ block before the prototype, and the prototype line
            com, proto = [], None
            k = 0
            while k < len(body) and not body[k].strip():
                k += 1
            if k < len(body) and body[k].lstrip().startswith('/*'):
                while k < len(body):
                    com.append(body[k])
                    if '*/' in body[k]:
                        k += 1; break
                    k += 1
            while k < len(body) and not body[k].strip():
                k += 1
            if k < len(body) and '(' in body[k]:
                proto = body[k].strip()
            lines = []
            for c in com:
                c = c.strip()
                c = re.sub(r'^/\*\s?', '', c)
                c = re.sub(r'\s?\*/$', '', c)
                c = c.lstrip('* ').rstrip()
                lines.append(c)
            while lines and not lines[-1]:
                lines.pop()
            out[a] = (lines, proto)
            i = j
        else:
            i += 1
    return out

# ---------------------------------------------------------------- translation

REGS = {f'%d{i}': f'd{i}' for i in range(8)}
REGS.update({f'%a{i}': f'a{i}' for i in range(8)})
REGS.update({'%sp': 'a7', '%fp': 'a6', '%sr': 'sr', '%ccr': 'ccr', '%usp': 'usp', '%pc': 'pc'})

SIZED = {'move', 'movea', 'movem', 'movep', 'add', 'adda', 'addi', 'addq', 'addx', 'sub', 'suba',
         'subi', 'subq', 'subx', 'and', 'andi', 'or', 'ori', 'eor', 'eori', 'cmp', 'cmpa', 'cmpi',
         'cmpm', 'tst', 'clr', 'neg', 'negx', 'not', 'ext', 'lsl', 'lsr', 'asl', 'asr', 'rol', 'ror',
         'roxl', 'roxr', 'mulu', 'muls', 'divu', 'divs', 'link', 'chk'}
PLAIN = {'lea', 'pea', 'jsr', 'jmp', 'swap', 'exg', 'trap', 'rts', 'rte', 'rtr', 'nop', 'unlk',
         'bclr', 'bset', 'bchg', 'btst', 'moveq', 'stop', 'illegal', 'reset', 'trapv', 'tas', 'nbcd',
         'abcd', 'sbcd'}
CC = 'ra|sr|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le'
BRANCH = re.compile(rf'^b({CC})([sw])$')
DBCC = re.compile(r'^db(t|f|ra|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le)$')
SCC = re.compile(r'^s(t|f|hi|ls|cc|cs|ne|eq|vc|vs|pl|mi|ge|lt|gt|le)$')
NOSUFFIX_W = {'mulu', 'muls', 'divu', 'divs', 'link', 'chk'}


class Fail(Exception):
    pass


def split_ops(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur); cur = ''
        else:
            cur += ch
    if cur:
        out.append(cur)
    return [o.strip() for o in out]


def num(s):
    s = s.strip()
    neg = s.startswith('-')
    if neg:
        s = s[1:]
    v = int(s, 16) if s.startswith('0x') else int(s)
    return -v if neg else v


class Converter:
    def __init__(self, img, code, data=(), shrd=(), bssd=(), fallback=(), comments=None, force=()):
        self.img = img
        self.lo, self.hi = code
        self.data = sorted(data)
        self.shrd = list(shrd)
        self.bssd = list(bssd)
        self.fallback = set(fallback)       # unit addresses forced to .word
        self.force = list(force)            # ranges whose instructions are always written as .word
        self.plain = None                   # a converter over the decrypted image, for comments
        self.fmts = {}                      # data label -> (format, values per row)
        self.mark_short = False             # comments: write absolute operands that fit a word as X.w
        self.ins = parse_listing(self.lo, self.hi)
        self.heads = header_comments()
        self.labels = {}                    # addr -> label (text and own data)
        self.globls = set()
        self.externals = {}                 # symbol -> address
        self.comments = {}                  # addr -> {kind: text}
        if comments and Path(comments).exists():
            for line in Path(comments).read_text().splitlines():
                ad, kind, text = line.split('\t', 2)
                self.comments.setdefault(int(ad, 16), {})[kind] = text.replace('\\n', '\n').replace('\\\\', '\\')

    # ---- ownership
    def in_text(self, t):
        return self.lo <= t < self.hi

    def own_data(self, t):
        for lo, hi in self.shrd + self.bssd:
            if lo <= t < hi:
                return True
        return False

    def in_data_text(self, a):
        for lo, hi, fmt in self.data:
            if lo <= a < hi:
                return (lo, hi, fmt)
        return None

    def ext_refs(self):
        """Relocations outside this module that point into it: those targets must be global."""
        out = set()
        for site in self.img.relocs:
            if self.in_text(site) or self.own_data(site):
                continue
            t = self.img.long(site) + B
            if self.in_text(t) or self.own_data(t):
                out.add(t)
        return out

    def symname(self, n):
        return RENAME.get(n, n) + '_'

    def sym(self, t):
        """Symbol expression for an absolute target address t."""
        if self.in_text(t) or self.own_data(t):
            if t in self.img.names:
                self.labels.setdefault(t, self.symname(self.img.names[t]))
                return self.symname(self.img.names[t])
            if self.own_data(t):
                n = self.img.name_before(t)
                if n is not None and self.own_data(n):
                    return f'{self.symname(self.img.names[n])}+{t - n}'
            self.labels.setdefault(t, f'L{t:x}')
            return self.labels[t]
        n = self.img.name_before(t)
        if n is None:
            raise Fail(f'no name for {t:#x}')
        name = self.symname(self.img.names[n])
        self.externals[name] = n
        return name if t == n else f'{name}+{t - n}'

    def label_for_branch(self, t):
        if not self.in_text(t):
            raise Fail(f'branch out of module to {t:#x}')
        if t in self.img.names:
            self.labels.setdefault(t, self.symname(self.img.names[t]))
            return self.symname(self.img.names[t])
        self.labels.setdefault(t, f'L{t:x}')
        return self.labels[t]

    # ---- one instruction
    def operand(self, s, a, relvals):
        if s in REGS:
            return REGS[s]
        if s.startswith('#'):
            v = s[1:]
            n = num(v) & 0xFFFFFFFF
            if n in relvals:
                return '$' + self.sym(relvals.pop(n))
            if self.size == 'b' and num(v) < 0:
                return f'${num(v) & 0xFF}'       # the assembler would store a byte immediate as 0xFFxx
            if abs(num(v)) >= 0x1000:
                return f'${num(v) & (0xFFFFFFFF if self.size == "l" or self.size is None else 0xFFFF):#X}'.replace('0X', '0x')
            return '$' + v
        m = re.fullmatch(r'(%\w+)@', s)
        if m:
            return f'({REGS[m.group(1)]})'
        m = re.fullmatch(r'(%\w+)@\+', s)
        if m:
            return f'({REGS[m.group(1)]})+'
        m = re.fullmatch(r'(%\w+)@-', s)
        if m:
            return f'-({REGS[m.group(1)]})'
        m = re.fullmatch(r'%pc@\((0x[0-9a-f]+)\)', s)
        if m:
            return f'{self.label_for_branch(int(m.group(1), 16))}(pc)'
        m = re.fullmatch(r'%pc@\((0x[0-9a-f]+),(%\w+):([wl])\)', s)
        if m:
            x = REGS[m.group(2)] + ('.l' if m.group(3) == 'l' else '')
            return f'{self.label_for_branch(int(m.group(1), 16))}(pc,{x})'
        m = re.fullmatch(r'(%\w+)@\((-?(?:0x)?[0-9a-f]+)\)', s)
        if m:
            return f'{num(m.group(2))}({REGS[m.group(1)]})'
        m = re.fullmatch(r'(%\w+)@\((-?)(?:0x)?([0-9a-f]+),(%\w+):([wl])\)', s)
        if m:                               # objdump writes the 8-bit index displacement in hex
            x = REGS[m.group(4)] + ('.l' if m.group(5) == 'l' else '')
            d = int(m.group(3), 16) * (-1 if m.group(2) else 1)
            return f'{d}({REGS[m.group(1)]},{x})'
        m = re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', s)
        if m:
            n = num(s) & 0xFFFFFFFF
            if n in relvals:
                return self.sym(relvals.pop(n))
            if self.mark_short and (n < 0x8000 or n >= 0xFFFF8000):
                return f'{n & 0xFFFF:#x}.w'
            return s                       # absolute: the assembler makes it abs.l
        raise Fail(f'operand {s!r}')

    def translate(self, a, length):
        mn, ops = self.ins[a][:2]
        raw = self.img.bytes(a, length)
        rel = [a + k for k in range(0, length - 3, 2) if a + k in self.img.relocs]
        relvals = {self.img.long(r) + B: self.img.long(r) + B for r in rel}
        if mn.startswith('.'):
            raise Fail('data')
        m = BRANCH.match(mn)
        if m:
            cc, sz = m.groups()
            return f'b{cc}{".s" if sz == "s" else ""}\t{self.label_for_branch(int(ops, 16))}'
        m = DBCC.match(mn)
        if m:
            r, t = split_ops(ops)
            return f'{mn}\t{REGS[r]}, {self.label_for_branch(int(t, 16))}'
        if mn in ('moveml', 'movemw'):
            mask = self.img.word(a + 2)
            o = split_ops(ops)
            suffix = '.l' if mn == 'moveml' else ''
            regs = (o[1] if self.img.word(a) & 0x0400 else o[0]).replace('%', '').replace('sp', 'a7').replace('fp', 'a6')
            if self.img.word(a) & 0x0400:           # memory to registers
                return f'movem{suffix}\t{self.operand(o[0], a, relvals)}, ${mask:#x}\t/ {regs}'
            return f'movem{suffix}\t${mask:#x}, {self.operand(o[1], a, relvals)}\t/ {regs}'
        base, sfx = None, ''
        self.size = mn[-1] if mn[:-1] in SIZED else None
        if mn in PLAIN or SCC.match(mn) and mn not in ('sub', 'subq', 'subx'):
            base = mn
        elif mn[:-1] in SIZED and mn[-1] in 'bwl':
            base = mn[:-1]
            sfx = {'b': '.b', 'w': '', 'l': '.l'}[mn[-1]]
        elif mn == 'moveq':
            base = 'moveq'
        else:
            raise Fail(f'mnemonic {mn}')
        args = [self.operand(o, a, relvals) for o in split_ops(ops)] if ops else []
        if relvals:
            raise Fail('relocated long not matched to an operand')
        return f'{base}{sfx}' + ('\t' + ', '.join(args) if args else '')

    # ---- units
    def units(self):
        """List of (addr, length, kind) covering [lo, hi): kind 'ins', 'zero' or a data fmt."""
        out = []
        a = self.lo
        while a < self.hi:
            d = self.in_data_text(a)
            if d:
                out.append((a, d[1] - a, d[2])); a = d[1]; continue
            if a not in self.ins:
                # a gap in the listing: objdump's '...' (zero words), or the listing is out of step
                e = a
                while e < self.hi and e not in self.ins and not self.in_data_text(e) and self.img.word(e) == 0:
                    e += 2
                if e > a:
                    while a + 4 <= e:
                        out.append((a, 4, 'zero')); a += 4
                    if a < e:
                        out.append((a, 2, 'w')); a += 2
                    continue
                out.append((a, 2, 'w')); a += 2; continue
            n = self.ins[a][2]
            for lo, hi, fmt in self.data:
                if a < lo < a + n:
                    n = lo - a
            out.append((a, min(n, self.hi - a), 'ins'))
            a += n
        return out

    def comment_for(self, a, n):
        if a not in self.ins:
            return None
        if self.plain is not None and any(lo < a + n and a < hi for lo, hi in self.force):
            p = self.plain
            if a in p.ins:
                p.labels = self.labels
                return 'decrypts to: ' + p.comment_for(a, p.ins[a][2])
        mn, ops = self.ins[a][:2]
        self.mark_short = True
        saved = dict(self.labels)
        try:
            return self.translate(a, n).replace('\t', ' ', 1)
        except (Fail, ValueError, KeyError):
            return f'{mn} {ops}'.strip() + ' (objdump)'
        finally:
            self.mark_short = False
            self.labels = saved

    def words_split(self, a, n, cuts):
        """.word fallback for one instruction, split at labels that point inside it."""
        com = self.comment_for(a, n)
        out, s = [], a
        for c in list(cuts) + [a + n]:
            if s != a:
                out.append(f'{self.labels[s]}:')
            out += self.words_for(s, c - s, com if s == a else None)
            s = c
        return out

    def words_for(self, a, length, comment=None):
        """.word fallback for [a, a+length): relocated longs as .long SYMBOL."""
        lines = []
        k = 0
        cur = []
        def flush():
            if cur:
                lines.append('\t.word\t' + ', '.join(cur)); cur.clear()
        while k < length:
            if a + k in self.img.relocs and k + 4 <= length:
                flush()
                lines.append(f'\t.long\t{self.sym(self.img.long(a + k) + B)}')
                k += 4; continue
            if k + 2 <= length:
                cur.append(f'0x{self.img.word(a + k):04X}'); k += 2
                if len(cur) == 8:
                    flush()
            else:
                flush(); lines.append(f'\t.byte\t0x{self.img.byte(a + k):02X}'); k += 1
        flush()
        if comment and lines:
            lines[0] += '\t/ ' + comment
        return lines

    def data_rows(self, a, length, fmt, per=None):
        """Data rows with relocated longs as .long SYMBOL; labels are split out by the caller."""
        lines = []
        k = 0
        cur, curk = [], None
        style = fmt[1:]                     # '' hex, 'd' unsigned decimal, 's' signed decimal
        fmt = fmt[0]
        per = per or {'b': 16, 'w': 8, 'l': 4}[fmt]
        unit = {'b': 1, 'w': 2, 'l': 4}[fmt]
        directive = {'b': '.byte', 'w': '.word', 'l': '.long'}[fmt]
        def show(v, u):
            if style == 'd':
                return str(v)
            if style == 's':
                return str(v - (1 << 8 * u) if v >> (8 * u - 1) else v)
            return f'0x{v:0{2 * u}X}'
        def flush():
            if cur:
                lines.append(f'\t{directive}\t' + ', '.join(cur)); cur.clear()
        while k < length:
            if a + k in self.img.relocs and k + 4 <= length:
                flush()
                lines.append(f'\t.long\t{self.sym(self.img.long(a + k) + B)}')
                k += 4; continue
            u = unit if k + unit <= length and (a + k) % min(unit, 2) == 0 else 1
            if u != unit:
                flush()
                lines.append(f'\t.byte\t{show(self.img.byte(a + k), 1)}'); k += 1; continue
            v = int.from_bytes(self.img.bytes(a + k, u), 'big')
            cur.append(show(v, u))
            k += u
            if len(cur) == per:
                flush()
        flush()
        return lines

    # ---- whole module
    def text_lines(self, instrument=False):
        for _ in range(4):
            before = set(self.labels)
            self._text_lines(instrument)
            if set(self.labels) == before:
                break
        return self._text_lines(instrument)

    def _text_lines(self, instrument=False):
        units = self.units()
        body = []                           # (addr, [lines]) per unit, labels added afterwards
        self.unit_lines = {}
        for a, n, kind in units:
            if kind == 'ins':
                cuts = sorted(t for t in self.labels if a < t < a + n)
                if a in self.fallback or cuts or any(lo < a + n and a < hi for lo, hi in self.force):
                    ls = self.words_split(a, n, cuts)
                else:
                    try:
                        ls = ['\t' + self.translate(a, n)]
                    except (Fail, ValueError, KeyError):
                        ls = self.words_split(a, n, cuts)
            elif kind == 'zero':
                cuts = sorted(t for t in self.labels if a < t < a + n)
                ls = self.words_for(a, n) if cuts else ['\tori.b\t$0, d0']
                if cuts:
                    ls = self.words_split(a, n, cuts)
            else:
                ls = self.data_rows(a, n, kind)
            body.append((a, n, kind, ls))
        # second pass: labels (all targets are known now); data units are split at labels
        ext = self.ext_refs()
        for t in ext:
            if self.in_text(t):
                self.labels.setdefault(t, f'L{t:x}')
        out = []
        func_addrs = {a for a in self.img.funcs if self.in_text(a)}
        for a, n, kind, ls in body:
            if kind not in ('ins', 'zero'):
                # split at labels / names inside the data range
                cuts = sorted({t for t in list(self.labels) + list(func_addrs) + [x for x in self.img.names if self.in_text(x)] if a < t < a + n})
                pieces, s = [], a
                for c in cuts + [a + n]:
                    pieces.append((s, c - s)); s = c
                for s, m in pieces:
                    out.extend(self.label_lines(s, func_addrs, ext))
                    out.extend(self.data_rows(s, m, kind))
                continue
            out.extend(self.label_lines(a, func_addrs, ext))
            c = self.comments.get(a, {})
            if 'pre' in c:
                out.extend(('/ ' + l).rstrip() for l in c['pre'].split('\n'))
            if 'eol' in c and ls:
                ls = [ls[0] + ('; ' if '\t/ ' in ls[0] else '\t/ ') + c['eol'].replace('\n', ' ')] + ls[1:]
            if instrument:
                out.append(f'I{a:x}:')
            self.unit_lines[a] = len(out)
            out.extend(ls)
        return out

    def label_lines(self, a, func_addrs, ext):
        out = []
        if a in func_addrs:
            name = self.img.names[a]
            h = self.heads.get(a)
            if name in RENAME:
                h = (list(h[0]) if h else []) + [f'(Ghidra name {name}; renamed: 16-character symbol limit)'], (h[1] if h else None)
            out.append('')
            if not h and 'plate' in self.comments.get(a, {}):
                h = (self.comments[a]['plate'].split('\n'), None)
            if h:
                lines, proto = h
                out.append('/ ' + '-' * 70)
                if proto:
                    out.append(f'/ {proto}')
                    if lines:
                        out.append('/')
                for l in lines:
                    out.append(('/ ' + l).rstrip())
            out.append(f'\t.globl\t{self.symname(name)}')
            out.append(f'{self.symname(name)}:')
            self.globls.add(a)
        else:
            c = self.comments.get(a, {})
            if 'plate' in c:
                out.append('')
                out.extend(('/ ' + l).rstrip() for l in c['plate'].split('\n'))
            if a in self.img.names:
                if a in ext:
                    out.append(f'\t.globl\t{self.symname(self.img.names[a])}')
                out.append(f'{self.symname(self.img.names[a])}:')
            elif a in self.labels:
                out.append(f'{self.labels[a]}:')
        return out

    def data_section(self, seg, lo, hi):
        """Own data of the shared region (with contents) or the BSS (sizes only)."""
        ext = self.ext_refs()
        cuts = sorted({t for t in self.img.names if lo <= t < hi} |
                      {t for t in self.labels if lo <= t < hi} | {lo})
        out = [f'\t.{seg}']
        for i, c in enumerate(cuts):
            e = cuts[i + 1] if i + 1 < len(cuts) else hi
            com = self.comments.get(c, {})
            for kind in ('plate', 'pre'):
                if kind in com:
                    out.extend(('/ ' + l).rstrip() for l in com[kind].split('\n'))
            if c in self.img.names:
                n = self.img.names[c]
                if c in ext:
                    out.append(f'\t.globl\t{self.symname(n)}')
                out.append(f'{self.symname(n)}:')
            else:
                out.append(f'{self.labels.get(c, f"L{c:x}")}:')
            if seg == 'bssd':
                out.append(f'\t.blkb\t{e - c}')
            else:
                fmt = 'w' if c % 2 == 0 and (e - c) % 2 == 0 and e - c < 0x200 else 'b'
                fmt, per = self.fmts.get(c, (fmt, None))
                out.extend(self.data_rows(c, e - c, fmt, per))
            if 'eol' in com:
                out[-1] += '\t/ ' + com['eol'].replace('\n', ' ')
        return out

    def source(self, instrument=False, title=''):
        text = self.text_lines(instrument)
        out = []
        if title:
            out += [f'/ {l}'.rstrip() for l in title.splitlines()] + ['']
        out.append('\t.shri')
        self.text_offset = len(out)
        out += text
        for lo, hi in self.shrd:
            out += [''] + self.data_section('shrd', lo, hi)
        for lo, hi in self.bssd:
            out += [''] + self.data_section('bssd', lo, hi)
        # ';' separates statements even inside a comment: keep it out of comments
        for i, l in enumerate(out):
            k = l.find('/')
            if k >= 0 and ';' in l[k:]:
                out[i] = l[:k] + l[k:].replace(';', ',')
        return '\n'.join(out) + '\n'

# ---------------------------------------------------------------- refinement


def compare_text(conv, obj):
    """Units that differ from the original: (size differs, bytes differ with relocated longs masked)."""
    o = mwcobj.read_lout(obj)
    text = o.seg['shri']
    syms = {s.name: s.value for s in o.symbols if s.name.startswith('I') and (s.type & 0x0F) == 0}
    rel = {r.addr for r in o.relocs if r.size == 4 and r.addr < o.sizes[0]}
    units = [(a, n) for a, n, k in conv.units() if k in ('ins', 'zero')]
    starts = sorted(set(syms.values()) | {len(text)})
    size_bad, byte_bad = [], []
    for a, n in units:
        s = syms.get(f'I{a:x}'[:16])
        if s is None:
            size_bad.append(a); continue
        e = starts[bisect.bisect_right(starts, s)] if s < len(text) else s
        # data units between instructions have no label: measure to the next instruction label
        mine = text[s:s + n]
        if e - s < n:
            size_bad.append(a); continue
        orig = conv.img.bytes(a, n)
        mask = set()
        for r in rel:
            if s <= r < s + n:
                mask.update(range(r - s, r - s + 4))
        for k2 in range(0, n - 3, 2):
            if a + k2 in conv.img.relocs:
                mask.update(range(k2, k2 + 4))
        if any(mine[i] != orig[i] for i in range(n) if i not in mask):
            byte_bad.append(a)
    # a unit is too long if the next unit starts later than in the original
    pos = {a: syms.get(f'I{a:x}'[:16]) for a, n in units}
    base = None
    for a, n in units:
        if pos[a] is None:
            continue
        d = pos[a] - (a - conv.lo)
        if base is not None and d != base:
            size_bad.append(prev)
        base = d
        prev = a
    return sorted(set(size_bad)), byte_bad


def refine(conv, name, out):
    sys.path.insert(0, str(HERE))
    import mwcenv
    tree = mwcenv.Tree()
    for it in range(12):
        src = conv.source(instrument=True)
        lines = src.split('\n')
        tree.put(f'src/{name.upper()}.S', src)
        o = tree.path / 'obj' / (name + '.o')
        if o.exists():
            o.unlink()
        log = tree.batch([f'cc -c -o c:\\obj\\{name}.o c:\\src\\{name}.s'])
        errs = [int(m.group(1)) for m in re.finditer(r'^(\d{4}) \w: ', log, re.M)]
        new = set()
        if errs:
            starts = sorted((ln + conv.text_offset, a) for a, ln in conv.unit_lines.items())
            for e in errs:
                i = bisect.bisect_right(starts, (e - 1, 1 << 40)) - 1
                if i >= 0:
                    new.add(starts[i][1])
            print(f'pass {it}: {len(errs)} assembler errors:', log.strip().splitlines()[:3])
            new -= conv.fallback
            if not new:
                print(log); raise SystemExit('assembler errors outside the convertible units')
        elif not o.exists():
            print(log); raise SystemExit('no object')
        else:
            size_bad, byte_bad = compare_text(conv, o.read_bytes())
            bad = size_bad or byte_bad
            new = set(bad) - conv.fallback
            print(f'pass {it}: {len(size_bad)} units change size, {len(byte_bad)} differ')
            if not bad:
                break
        if not new:
            print('no progress; remaining:', [hex(a) for a in bad][:20])
            break
        conv.fallback |= new
    Path(str(out) + '.fallback').write_text('\n'.join(f'{a:x}' for a in sorted(conv.fallback)) + '\n')

# ---------------------------------------------------------------- main


def decrypted(cfg, conv):
    """A converter over the image with the encrypted words decrypted (objdump re-run on it)."""
    import subprocess, tempfile
    img = Image()
    patch = {}
    for lo, hi, d in cfg['decrypt']:
        for x in range(lo, hi, 2):
            patch[x] = img.word(x) + d
    img2 = Image(patch)
    lo, hi = cfg['code']
    code = bytearray(img2.img[lo - B:hi - B])
    for r in img2.relocs:                   # objdump sees the relocated image, like the listing
        if lo <= r < hi - 3:
            code[r - lo:r - lo + 4] = struct.pack('>I', img2.long(r) + B)
    with tempfile.NamedTemporaryFile(suffix='.bin') as f:
        f.write(bytes(code)); f.flush()
        lst = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k:68000',
                              f'--adjust-vma={lo:#x}', f.name], capture_output=True, text=True).stdout
    c = Converter(img2, cfg['code'], cfg.get('data', []), cfg.get('shrd', []), cfg.get('bssd', []))
    c.ins = parse_listing(lo, hi, lst)
    return c


def parse_range(s):
    p = s.split(':')
    return tuple(int(x, 16) for x in p[:2]) + tuple(p[2:])


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('module', nargs='?')
    ap.add_argument('--code')
    ap.add_argument('--data', action='append', default=[])
    ap.add_argument('--shrd', action='append', default=[])
    ap.add_argument('--bssd', action='append', default=[])
    ap.add_argument('-o', '--out')
    ap.add_argument('--refine', action='store_true')
    ap.add_argument('--instrument', action='store_true')
    ap.add_argument('--comments', help='Ghidra comments, TSV: address, eol/pre/plate, text (\\n for newlines)')
    a = ap.parse_args(argv)
    if a.module:
        cfg = dict(MODULES[a.module])
    else:
        cfg = dict(code=parse_range(a.code))
    cfg.setdefault('data', [])
    cfg['data'] = list(cfg['data']) + [parse_range(d) for d in a.data]
    cfg['shrd'] = list(cfg.get('shrd', [])) + [parse_range(d) for d in a.shrd]
    cfg['bssd'] = list(cfg.get('bssd', [])) + [parse_range(d) for d in a.bssd]
    name = a.module or 'module'
    out = Path(a.out or f'{name}.s')
    fb = Path(str(out) + '.fallback')
    fallback = [int(x, 16) for x in fb.read_text().split()] if fb.exists() else []
    conv = Converter(Image(), cfg['code'], cfg['data'], cfg['shrd'], cfg['bssd'], fallback, a.comments, cfg.get('force', ()))
    conv.fmts = cfg.get('fmts', {})
    if cfg.get('decrypt'):
        conv.plain = decrypted(cfg, conv)
        conv.ins = dict(conv.plain.ins)     # instruction boundaries of the decrypted code
    if a.refine:
        refine(conv, name, out)
    src = conv.source(instrument=a.instrument)
    out.write_text(src)
    print(f'{out}: {len(src.splitlines())} lines; fallbacks {len(conv.fallback)}; '
          f'externals: {" ".join(sorted(conv.externals))}')


if __name__ == '__main__':
    main()
