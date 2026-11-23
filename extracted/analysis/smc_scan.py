"""Static scan for writes into a program's TEXT segment (self-modifying code).
usage: smc_scan.py <relocated.bin> <text_start> <text_end>"""
import re, subprocess, sys
binf, TS, TE = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m', 'm68k:68000', '--adjust-vma=0x10000',
                      f'--start-address={TS:#x}', f'--stop-address={TE:#x}', binf], capture_output=True, text=True).stdout
ins = []
for l in out.splitlines():
    m = re.match(r'\s+([0-9a-f]+):\t[0-9a-f ]+\t(\S+)\s*(.*)', l)
    if m: ins.append((int(m.group(1), 16), m.group(2), m.group(3)))
def ops(s):
    r, d, cur = [], 0, ''
    for ch in s:
        if ch == '(' : d += 1
        if ch == ')' : d -= 1
        if ch == ',' and d == 0: r.append(cur); cur = ''
        else: cur += ch
    return r + ([cur] if cur else [])
def intext(v): return TS <= v < TE
NOWRITE = re.compile(r'^(cmp.*|tst.*|btst.*|chk.*|pea.*|jsr|jmp|lea.*|bra.*|bsr.*|b[a-z][a-z][sw]?|db.+|link.*|unlk|rts|rte|trap|nop|movem.*)$')
ONEOP = re.compile(r'^(clr|not|neg|negx|tas|s..|nbcd|bset|bclr|bchg)')
regs = {}           # 'aN' -> (address, exact?, set_at)
hits = []
for pc, mn, arg in ins:
    o = ops(arg)
    dst = o[-1] if o else ''
    # address-register loads
    m = re.fullmatch(r'%(a\d|fp|sp)', dst or '')
    if m and (mn.startswith('lea') or mn.startswith('movea') or mn.startswith('adda') or mn.startswith('suba') or mn.startswith('exg')):
        r = m.group(1)
        src = o[0]
        v = None
        mm = re.fullmatch(r'%pc@\((0x[0-9a-f]+)\)', src) or re.fullmatch(r'#?(0x[0-9a-f]+|\d+)', src)
        if mn.startswith('lea') or mn.startswith('movea'):
            if mm and (mn.startswith('lea') or src.startswith('#')):
                v = int(mm.group(1), 0)
                regs[r] = (v, True, pc) if intext(v) else None
            else:
                regs[r] = None
        elif regs.get(r):  # adda/suba on a tracked text pointer -> still near text
            a, _, s = regs[r]; regs[r] = (a, False, s)
        continue
    if NOWRITE.match(mn) and not (mn.startswith('movem') and '@' in dst): 
        if mn in ('rts', 'jmp') : regs = {}
        continue
    if mn.startswith('movem') and not re.search(r'%(a\d|fp)@', dst): continue
    targets = [dst] if (len(o) >= 2 or ONEOP.match(mn)) else []
    for t in targets:
        ma = re.fullmatch(r'(0x[0-9a-f]+)', t)
        if ma and intext(int(ma.group(1), 16)):
            hits.append((pc, mn, arg, int(ma.group(1), 16), 'absolute'))
        mr = re.search(r'%(a\d|fp)@', t)
        if mr and regs.get(mr.group(1)):
            a, exact, s = regs[mr.group(1)]
            hits.append((pc, mn, arg, a, f'via %{mr.group(1)} set at {s:#x}' + ('' if exact else ' (+offset)')))
for pc, mn, arg, a, how in hits:
    print(f'{pc:#07x}  {mn:8s} {arg:40s} -> {a:#07x}  {how}')
print(len(hits), 'hits')
