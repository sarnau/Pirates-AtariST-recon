/*
 * PIRATES.PRG - the loader.
 * Hides the mouse, blacks out the palette, switches to low resolution,
 * shows the logo from XPIRATES.REZ, fades it in, then runs PIRATES.DAT.
 */
#include <osbind.h>

/*
 * COPY_PROTECTION 1 (the default) builds the shipped loader, byte for byte.
 * 0 (cc -DCOPY_PROTECTION=0, tools/mwcbuild.py prg --no-protection) leaves
 * out the junk exception vectors installed while PIRATES.DAT runs (vectors.s
 * is then not linked at all); build the game with the same setting (see
 * source/dat/src/pirates.h).
 */
#ifndef COPY_PROTECTION
#define COPY_PROTECTION	1
#endif

#define LOGOSIZE	0x4800
#define LOGOH		192
#define LOGOW		96

long _stksize = 640;		/* stack for crt0 (the library default is 2 KB) */

char copyright[] = "Pirates! ST copyright 1989 MPS Labs / Microprose Software.Portions of this code copyright Mark Williams Company.";

extern LineA_InitHideMouse();
#if COPY_PROTECTION
extern InstallJunkVectors();
extern RestoreVectors();
#endif

main()
{
	int savedPalette[16];
	int rez;
	int logoPalette[16];
	char *buf;
	int fd;
	int unused = 0;
	register int row, x, h, w;
	register char *src, *dst;

	LineA_InitHideMouse();
	for (row = 0; row < 16; row++)
		savedPalette[row] = Setcolor(row, 0);
	rez = Getrez();
	Setscreen(-1L, -1L, 0);
	if ((buf = Malloc((long)LOGOSIZE)) == 0)
		Pterm(1);
	if (Dgetdrv() < 2) {
		if (Dgetdrv())
			Dsetdrv(0);
		Dsetpath("\\");
	}
	if ((fd = Fopen("XPIRATES.REZ", 0)) < 0)
		Pterm(1);
	Fseek(4L, fd, 0);
	if (Fread(fd, 32L, logoPalette) != 32)
		Pterm(1);
	if (Fread(fd, (long)LOGOSIZE, buf) != LOGOSIZE)
		Pterm(1);
	if (Fclose(fd))
		Pterm(1);
	src = buf;
	dst = Physbase();
	dst += 32;
	for (row = 0, h = LOGOH; row < h; row++, dst += 64)
		for (x = 0, w = LOGOW; x < w; x++)
			*dst++ = *src++;
	Mfree(buf);
	FadeInPalette(logoPalette);
	Setpalette(logoPalette);
#if COPY_PROTECTION
	InstallJunkVectors();
#endif
	fd = Pexec(0, "PIRATES.DAT", "", "");
#if COPY_PROTECTION
	RestoreVectors();
#endif
	Setpalette(savedPalette);
	Setscreen(-1L, -1L, rez);
	return fd;
}

FadeInPalette(pal)
int *pal;
{
	int work[16];
	int step, j, tmp, cnt, lim;
	int *p, *q;

	for (step = 0, p = work; step < 16; step++, p++)
		*p = 0;
	for (step = 7; step > 0; step--) {
		for (j = 0, p = work, q = pal; j < 16; j++, p++, q++) {
			if (((*q & 0x700) >> 8) >= step) {
				tmp = (*p & 0x700) >> 8;
				tmp++;
				*p = *p & 0x077 | tmp << 8;
			}
			if (((*q & 0x070) >> 4) >= step) {
				tmp = (*p & 0x070) >> 4;
				tmp++;
				*p = *p & 0x707 | tmp << 4;
			}
			if ((*q & 0x007) >= step) {
				tmp = *p & 0x007;
				tmp++;
				*p = *p & 0x770 | tmp;
			}
			Setpalette(work);
			lim = step * 100;
			for (cnt = 0; cnt < lim; cnt++)
				;
		}
	}
}
