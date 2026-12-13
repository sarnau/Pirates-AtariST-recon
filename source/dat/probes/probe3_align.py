"""Probe 3: does the 3.0.5 assembler word-align .word/.long items that follow an
odd-length char array in .prvd?  Compiles probe 2's PC.C to an object and dumps
its PRVD bytes and symbols.

  cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I \
      /Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/probes/probe3_align.py
"""
import sys
sys.path.insert(0, '/Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools')
import mwcenv, mwcobj

PD = r'''
char a1[] = "abc";
char a2[] = "de";
int w1 = 0x1111;
char a3[] = "f";
long l1 = 0x22223333;
char a4[] = "ghi";
char *p1 = "zz";
struct { char c; int i; } s1 = { 1, 0x4444 };
char a5[] = "j";
char b1 = 0x55;
int w2 = 0x6666;
'''

def main():
    t = mwcenv.Tree()
    t.put('src/PD.C', PD)
    t.batch(['cc -S -o c:\\obj\\pd.s c:\\src\\pd.c', 'cc -c -o c:\\obj\\pd.o c:\\src\\pd.c'])
    print((t.path / 'obj/PD.S').read_text())
    o = mwcobj.read_lout((t.path / 'obj/PD.O').read_bytes())
    print('sizes', o.sizes[:6])
    print('prvd', o.seg['prvd'].hex())
    for s in sorted(o.symbols, key=lambda s: s.value):
        print(f'  {s.type:#06x} {s.value:#06x} {s.name}')

main()
