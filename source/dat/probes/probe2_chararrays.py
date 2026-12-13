"""Probe 2: alignment of initialised char arrays in .prvd, where the strings of a
pointer-table initialiser go, and the register-save prologue/epilogue shapes.

  cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I \
      /Users/sarnau/Downloads/Pirates-AtariST-recon/source/dat/probes/probe2_chararrays.py
"""
import sys
sys.path.insert(0, '/Users/sarnau/Downloads/Pirates-AtariST-recon/source/tools')
import mwcenv

PC = r'''
char ca1[] = "abc";
char ca2[] = "de";
char ca3[] = "f";
int iv = 5;
char ca4[] = "gh";
char *tab[] = { "s1", "s22" };
static char ca5[] = "ijk";
char cb = 7;
int iv2 = 6;
f1()
{
	static char ca6[] = "loc";
	char *p = "lit1";
	g(p, ca6);
}
char ca7[] = "after";
f2()
{
	register int x;
	x = g("lit2");
	return x + g(x);
}
f3()
{
	register int x, y;
	register char *p;
	x = g(); y = g(); p = (char *)g();
	return x + y + *p;
}
f4()
{
	register char *p;
	p = (char *)g();
	return *p;
}
f5()
{
	register int a, b, c, d, e;
	a = g(); b = g(); c = g(); d = g(); e = g();
	return a + b + c + d + e;
}
'''


def main():
    t = mwcenv.Tree()
    t.put('src/PC.C', PC)
    log = t.batch(['cc -S -o c:\\obj\\pc.s c:\\src\\pc.c'])
    print(log[-800:])
    print((t.path / 'obj/PC.S').read_text())


main()
