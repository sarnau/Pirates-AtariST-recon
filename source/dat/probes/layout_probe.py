"""Probe: how MWC 3.0.5 cc/as/ld lay out shrd / link / prvd / strn / bssd / comm
across several modules (C and assembly).

  cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I \
      /Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/probes/layout_probe.py

Compiles PA.C, PB.C (C) and PS.S (assembly), links them in several orders, and
prints every symbol of the linked (unstripped) programs with its segment and
address, plus a hexdump of the data segment, so the order of the pieces can be
read off.  Results are written down in ../modules.md.
"""
import sys, struct
sys.path.insert(0, '/Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools')
import mwcenv, mwcobj

PA = r'''
int pa_init1 = 0x1111;
int zz_com;
char pa_combig[10];
int both_com;
static int pa_st1;
double pa_d;
pa_f(x) int x;
{
	static int pa_st2;
	char *p = "PA_S1";
	pa_d = pa_d * 0.8;
	switch (x) { case 1: return 1; case 5: return 2; case 9: return 3; case 13: return 4; }
	return "PA_S2"[0];
}
int pa_init2 = 0x2222;
static int pa_st3;
pa_g(x) int x;
{
	pa_d = pa_d * 0.3;
	pa_d = pa_d * 0.8;
	switch (x) { case 2: return 1; case 6: return 2; case 10: return 3; case 14: return 4; }
	return 0;
}
main()
{
	pa_f(1); pb_f(2); ps_f();
}
'''
PB = r'''
int pb_init1 = 0x3333;
int aa_com;
int both_com;
int pb_com2;
static int pb_st1;
extern double pa_d;
pb_f(x) int x;
{
	static int pb_st2;
	char *p = "PB_S1";
	pa_d = pa_d * 0.7;
	switch (x) { case 3: return 1; case 7: return 2; case 11: return 3; case 15: return 4; }
	return "PB_S2"[0];
}
int pb_init2 = 0x4444;
long _stksize = 0x5555;
'''
PS = r'''
	.shrd
	.globl ps_shrd_
ps_shrd_:
	.word	0x6666
	.prvd
	.globl ps_prvd_
ps_prvd_:
	.word	0x7777
	.bssd
	.globl ps_bssd_
ps_bssd_:
	.blkb	4
	.comm	ps_com_, 6
	.strn
ps_strn:
	.byte	80,83,0
	.shri
	.globl ps_f_
ps_f_:
	rts
'''

SEGN = {0: 'shri', 1: 'prvi', 2: 'bssi', 3: 'shrd', 4: 'prvd', 5: 'bssd', 6: 'strn?', 7: 'symt?'}


def syms(prg):
    s = prg.sym
    out = []
    pos = 0x30
    while pos + 22 <= len(s):
        name = s[pos:pos + 16].split(b'\0')[0].decode('latin-1')
        out.append((mwcobj._l(s, pos + 18), mwcobj._w(s, pos + 16), name))
        pos += 22
    return sorted(out)


def objsyms(path):
    o = mwcobj.read_lout(path.read_bytes())
    print(f'  {path.name}: sizes', o.sizes[:6])
    for s in o.symbols:
        print(f'     {s.type:#06x} {s.value:#06x} {s.name}')
    return o


def main():
    t = mwcenv.Tree()
    t.put('src/PA.C', PA); t.put('src/PB.C', PB); t.put('src/PS.S', PS)
    cmds = ['cc -S -o c:\\obj\\pa.s c:\\src\\pa.c', 'cc -S -o c:\\obj\\pb.s c:\\src\\pb.c',
            'cc -c -o c:\\obj\\pa.o c:\\src\\pa.c', 'cc -c -o c:\\obj\\pb.o c:\\src\\pb.c',
            'cc -c -o c:\\obj\\ps.o c:\\src\\ps.s',
            'cc -o c:\\obj\\t1.prg c:\\src\\pa.c c:\\src\\pb.c c:\\src\\ps.s',
            'cc -o c:\\obj\\t2.prg c:\\src\\ps.s c:\\src\\pb.c c:\\src\\pa.c',
            'cc -o c:\\obj\\t3.prg c:\\obj\\ps.o c:\\obj\\pa.o c:\\obj\\pb.o',
            ]
    log = t.batch(cmds)
    print(log[-3000:])
    for n in ('PA.O', 'PB.O', 'PS.O'):
        objsyms(t.path / 'obj' / n)
    for n in ('T1.PRG', 'T2.PRG', 'T3.PRG'):
        p = t.path / 'obj' / n
        if not p.exists():
            print(n, 'missing'); continue
        prg = mwcobj.read_prg(p.read_bytes())
        tl = len(prg.text)
        print(f'== {n}: text {tl:#x} data {len(prg.data):#x} bss {prg.bss:#x}')
        for v, ty, name in syms(prg):
            if v >= 0x100 or name.endswith('_') and not name.startswith('_'):
                print(f'   {v:#07x} {ty:#06x} {name}')
        d = prg.data
        # print data words with offsets (data starts at text length)
        for i in range(0, min(len(d), 0x300), 16):
            chunk = d[i:i + 16]
            print(f'   {tl + i:#07x}  ' + ' '.join(f'{b:02x}' for b in chunk) + '  ' +
                  ''.join(chr(b) if 32 <= b < 127 else '.' for b in chunk))


main()
