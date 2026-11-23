"""Find static doubles in PIRATES.DAT from the disassembly (objdump listing).

Simulates the argument stack between calls: every push is recorded, and a call
followed by `addq/addaw #n,sp` consumes the top n bytes as its arguments. For the
MWC floating-point helpers the parameter layout is known, so a pushed constant
address in a double* slot, or a long pair A / A+4 pushed into a double slot, marks
A as a static double. Also catches
  - lea A,a0/a1 before dadd/dsub/dmul/ddiv (register pointer arguments),
  - results stored as  move.l d0,A ; move.l d1,A+4.

usage: find_doubles_asm.py <listing> > doubles.txt     (lines: addr evidence...)
"""
import re, sys, collections

# helper -> list of (offset, kind) for its stack arguments; kind 'p' = double*, 'v' = double by value
D = 'v'
HELP = {
    0x304d4: ('pow', [(0, D), (8, D)]), 0x3072a: ('sqrt', [(0, D)]), 0x309e0: ('log10', [(0, D)]),
    0x30830: ('_two', [(0, D)]), 0x30baa: ('_pol', [(0, D), (8, 'p')]),
    0x3150c: ('frexp', [(0, D)]), 0x31578: ('ldexp', [(0, D)]), 0x315bc: ('modf', [(0, D), (8, 'p')]),
    0x318b0: ('idcvt', [(0, D)]), 0x318d2: ('udcvt', [(0, D)]), 0x318e4: ('vdcvt', [(0, D)]), 0x318f8: ('ldcvt', [(0, D)]),
    0x31534: ('ircmp', [(0, D), (8, D)]), 0x3153a: ('ilcmp', [(0, D), (8, 'p')]),
}
for base, nm in ((0x312fa, 'dl'), (0x31468, 'dr'), (0x3128a, 'ddl'), (0x312c2, 'ddr')):
    for i, op in enumerate(('add', 'sub', 'div', 'mul')):
        args = {'dl': [(0, D), (8, 'p')], 'dr': [(0, D), (8, D)],
                'ddl': [(0, 'p'), (4, 'p')], 'ddr': [(0, 'p'), (4, D)]}[nm]
        HELP[base + 8 * i] = (nm + op, args)
REGHELP = {0x3198e: 'dadd', 0x31984: 'dsub', 0x3132e: 'dmul', 0x31a74: 'ddiv'}
DS, DE = 0x31bd0, 0x3efce

ins = []
for l in open(sys.argv[1]):
    m = re.match(r'\s+([0-9a-f]+):\t[0-9a-f ]+\t(\S+)\s*(.*)', l)
    if m: ins.append((int(m.group(1), 16), m.group(2), m.group(3).strip()))
ins = [i for i in ins if i[0] < 0x300a0]                       # game code only
targets = set()
for pc, mn, ar in ins:
    if re.match(r'(b|db|j)', mn) and mn not in ('bset', 'bclr', 'btst', 'bchg'):
        m = re.search(r'0x([0-9a-f]+)$', ar)
        if m: targets.add(int(m.group(1), 16))

ev = collections.defaultdict(set)
def note(a, why):
    if DS <= a < DE: ev[a].add(why)

ABS = r'0x(3[0-9a-f]{4})'
stack = []      # list of (size, kind, value) ; kind: 'addr' (constant address), 'abs' (long loaded from abs addr), 'other'
regs = {}       # a0/a1 -> constant address
for k, (pc, mn, ar) in enumerate(ins):
    if mn == 'linkw':                       # function start; branches inside argument
        stack, regs = [], {}                # evaluation (?:) keep MWC's stack balanced
    ops = ar.split(',') if '(' not in ar else re.split(r',(?![^()]*\))', ar)
    dst = ops[-1] if ops else ''
    # pushes
    if mn == 'pea':
        m = re.fullmatch(ABS, ar)
        stack.append((4, 'addr', int(m.group(1), 16)) if m else (4, 'other', None))
        continue
    if dst == '%sp@-':
        size = 4 if mn.endswith('l') else 2
        src = ops[0]
        m1 = re.fullmatch('#' + ABS, src); m2 = re.fullmatch(ABS, src)
        if m1: stack.append((size, 'addr', int(m1.group(1), 16)))
        elif m2 and size == 4: stack.append((4, 'abs', int(m2.group(1), 16)))
        else: stack.append((size, 'other', None))
        continue
    if mn.startswith('lea') and re.fullmatch(r'%a[01]', dst):
        m = re.fullmatch(ABS, ops[0]); regs[dst[1:]] = int(m.group(1), 16) if m else None
        continue
    if mn == 'jsr':
        m = re.fullmatch(r'0x([0-9a-f]+)', ar); tgt = int(m.group(1), 16) if m else None
        nxt = ins[k + 1] if k + 1 < len(ins) else (0, '', '')
        mm = re.fullmatch(r'#(\d+|0x[0-9a-f]+),%sp', nxt[2]) if nxt[1] in ('addqw', 'addql', 'addaw', 'addal') else None
        n = int(mm.group(1), 0) if mm else 0
        # collect the top n bytes as (offset, item)
        args, off, i = [], 0, len(stack) - 1
        while off < n and i >= 0:
            args.append((off, stack[i])); off += stack[i][0]; i -= 1
        if tgt in HELP:
            name, layout = HELP[tgt]
            for o, kind in layout:
                items = {a: it for a, it in args}
                if kind == 'p' and o in items and items[o][1] == 'addr':
                    note(items[o][2], f'ptr>{name}@{pc:x}')
                if kind == 'v' and o in items and o + 4 in items and items[o][1] == 'abs' and items[o + 4][1] == 'abs' \
                        and items[o + 4][2] == items[o][2] + 4:
                    note(items[o][2], f'val>{name}@{pc:x}')
        if tgt in REGHELP:
            for r in ('a0', 'a1'):
                if regs.get(r): note(regs[r], f'reg>{REGHELP[tgt]}@{pc:x}')
        del stack[len(stack) - len(args):]
        regs = {}
        continue
    if mn in ('rts', 'jmp'):
        stack, regs = [], {}
        continue
    # result stores: move.l d0,A ; move.l d1,A+4
    if mn == 'movel' and ops[0] == '%d0':
        m = re.fullmatch(ABS, dst)
        if m and k + 1 < len(ins):
            n2 = ins[k + 1]
            m2 = re.fullmatch(r'%d1,' + ABS, n2[2]) if n2[1] == 'movel' else None
            if m2 and int(m2.group(1), 16) == int(m.group(1), 16) + 4:
                note(int(m.group(1), 16), f'store@{pc:x}')

for a in sorted(ev):
    print(f'{a:x} ' + ','.join(sorted(ev[a])))
