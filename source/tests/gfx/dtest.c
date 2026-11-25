/*
 * dtest.c - differential test of gfxprim.s / ikbd.s (world A) against
 * gfxprim.c / ikbd.c (world C, renamed c...): the same operations from the
 * same state, the memory compared byte for byte. Writes c:\obj\dtest.out.
 * run.py generates tnames.h (C_<name>), the C side's cchk.h and ikbdvecr.s
 * (ikbdvec.s calling the renamed C). Built and run by source/tests/run.py gfx.
 */
#include <osbind.h>
#include "qdraw.h"
#include "event.h"
#include "tnames.h"

typedef struct {
	long	midivec, vkbderr, vmiderr, statvec, mousevec, clockvec, joyvec, midisys, ikbdsys;
} KbdVecs;

#define MARGIN	8192L
#define SCRSZ	32000L
#define BUFSZ	(SCRSZ + 2 * MARGIN)

/* world A: the assembly */
extern DrawLineLow(), PlotPixel(), FillRectLow(), InvertRectLow(), DrawText(), CharWidth(), TextWidth();
extern CopyBitsLow(), HideCursor(), ShowCursor(), SetCursor(), InitCursor(), GetCursorLevel();
extern UnshieldCursor(), ShieldCursor(), VblMouseHandler(), HandleMousePacket(), HandleJoystickPacket();
extern InstallKeyboardHandler(), GetKeys(), IsKeyInMap(), SetMousePosition(), DrawMouseCursor();
extern SaveUnderCursor(), RestoreUnderCursor(), IkbdSysHandler();
extern int gModifiers, gMouseButtons, gMouseKeysEnabled;
extern Point gMousePos;
extern unsigned long gVblCount;
extern Ptr gCursorScreen;
extern Cursor gCursors[];
/* world C */
extern C_DrawLineLow(), C_PlotPixel(), C_FillRectLow(), C_InvertRectLow(), C_DrawText(), C_CharWidth();
extern C_TextWidth(), C_CopyBitsLow(), C_HideCursor(), C_ShowCursor(), C_SetCursor(), C_InitCursor();
extern C_GetCursorLevel(), C_UnshieldCursor(), C_ShieldCursor(), C_VblMouseHandler();
extern KbdVecs *C_InstallKeyboardHandler();
extern C_GetKeys(), C_IsKeyInMap(), C_SetMousePosition();
extern MousePacketVec(), JoyPacketVec();
extern int C_gModifiers, C_gMouseButtons, C_gMouseKeysEnabled;
extern Point C_gMousePos;
extern unsigned long C_gVblCount;
extern Ptr C_gCursorScreen;
extern Cursor C_gCursors[];
/* tthunk.s */
extern long callA0(), callD1D2(), readHz();
extern fakeOld();
long gA0Out;
long gFakeD0;


typedef struct {
	char *buf, *scr, *off;		/* Malloc'd block, the screen in it, the offscreen bitmap */
	char *obuf;
	GrafPort port;
	BitMap sbm, obm;
	KbdVecs kv;
} World;

World wA, wC;
int fd;
char line[200];
long nOps, nBad;
int curW;			/* 0 = A, 1 = C (for PostEvent) */
long evLog[2][64];
int evN[2];

/* the event stub (both worlds call PostEvent) */
PostEvent(what, msg)
int what;
long msg;
{
	if (evN[curW] < 32) {
		evLog[curW][evN[curW] * 2] = what;
		evLog[curW][evN[curW] * 2 + 1] = msg;
		evN[curW]++;
	}
}

out(s)
char *s;
{
	register int n;
	for (n = 0; s[n]; n++)
		;
	Fwrite(fd, (long)n, s);
}

unsigned long seed = 12345L;
unsigned rnd()
{
	seed = seed * 1103515245L + 12345L;
	return (unsigned)(seed >> 16);
}
int rn(n)
int n;
{
	return (int)((long)rnd() % (long)n);
}

memcmpl(a, b, n)
register long *a, *b;
long n;
{
	register int k;

	k = (int)(n >> 5);
	while (--k >= 0) {
		if (*a++ != *b++) return 1;
		if (*a++ != *b++) return 1;
		if (*a++ != *b++) return 1;
		if (*a++ != *b++) return 1;
		if (*a++ != *b++) return 1;
		if (*a++ != *b++) return 1;
		if (*a++ != *b++) return 1;
		if (*a++ != *b++) return 1;
	}
	k = (int)(n & 31) >> 2;
	while (--k >= 0)
		if (*a++ != *b++) return 1;
	return 0;
}
long cmpLo = 0L, cmpHi = BUFSZ;	/* the part of buf compared */
int cmpOff = 0;			/* compare obuf too */

long firstDiff(a, b, n)
register char *a, *b;
long n;
{
	long i;
	for (i = 0; i < n; i++)
		if (a[i] != b[i])
			return i;
	return -1L;
}

copyb(d, s, n)
register char *d, *s;
long n;
{
	while (n-- > 0)
		*d++ = *s++;
}

char *tag = "";

check(what)
char *what;
{
	long i;
	int bad = 0;

	nOps++;
	if (memcmpl(wA.buf + cmpLo, wC.buf + cmpLo, cmpHi - cmpLo)) {
		i = firstDiff(wA.buf, wC.buf, BUFSZ);
		sprintf(line, "DIFF %s %s: buf +%ld (scr %ld) %02x/%02x\r\n", tag, what, i, i - MARGIN,
			wA.buf[i] & 255, wC.buf[i] & 255);
		out(line);
		bad = 1;
	}
	if (cmpOff && memcmpl(wA.obuf, wC.obuf, BUFSZ)) {
		i = firstDiff(wA.obuf, wC.obuf, BUFSZ);
		sprintf(line, "DIFF %s %s: off +%ld\r\n", tag, what, i);
		out(line);
		bad = 1;
	}
	if (wA.port.pnLoc.h != wC.port.pnLoc.h || wA.port.pnLoc.v != wC.port.pnLoc.v) {
		sprintf(line, "DIFF %s %s: pen %d,%d / %d,%d\r\n", tag, what, wA.port.pnLoc.h, wA.port.pnLoc.v,
			wC.port.pnLoc.h, wC.port.pnLoc.v);
		out(line);
		bad = 1;
	}
	if (GetCursorLevel() != C_GetCursorLevel()) {
		sprintf(line, "DIFF %s %s: level %d / %d\r\n", tag, what, GetCursorLevel(), C_GetCursorLevel());
		out(line);
		bad = 1;
	}
	if (gModifiers != C_gModifiers || gMouseButtons != C_gMouseButtons
	    || *(long *)&gMousePos != *(long *)&C_gMousePos || gVblCount != C_gVblCount) {
		sprintf(line, "DIFF %s %s: mod %x/%x btn %x/%x pos %d,%d/%d,%d vbl %ld/%ld\r\n", tag, what,
			gModifiers, C_gModifiers, gMouseButtons, C_gMouseButtons, gMousePos.h, gMousePos.v,
			C_gMousePos.h, C_gMousePos.v, gVblCount, C_gVblCount);
		out(line);
		bad = 1;
	}
	if (evN[0] != evN[1] || memcmpl(evLog[0], evLog[1], (long)evN[0] * 8)) {
		sprintf(line, "DIFF %s %s: events %d/%d first %ld,%lx / %ld,%lx\r\n", tag, what, evN[0], evN[1],
			evLog[0][0], evLog[0][1], evLog[1][0], evLog[1][1]);
		out(line);
		bad = 1;
	}
	evN[0] = evN[1] = 0;
	if (bad)
		nBad++;
	return bad;
}

initWorld(w)
register World *w;
{
	w->buf = (char *)Malloc(BUFSZ);
	w->obuf = (char *)Malloc(BUFSZ);
	w->scr = w->buf + MARGIN;
	w->off = w->obuf + MARGIN;
	w->sbm.baseAddr = w->scr;
	w->sbm.rowBytes = 160;
	w->obm.baseAddr = w->off;
	w->obm.rowBytes = 160;
	w->port.portBits = w->sbm;
}

/* the same random contents in both worlds */
randomize()
{
	register long *p;
	register long i;

	p = (long *)wA.buf;
	for (i = 0; i < BUFSZ / 4; i++)
		*p++ = (long)rnd() << 16 | rnd();
	p = (long *)wA.obuf;
	for (i = 0; i < BUFSZ / 4; i++)
		*p++ = (long)rnd() << 16 | rnd();
	copyb(wC.buf, wA.buf, BUFSZ);
	copyb(wC.obuf, wA.obuf, BUFSZ);
}

setPort(fg, bk, mode, h, v)
int fg, bk, mode, h, v;
{
	wA.port.fgColor = wC.port.fgColor = fg;
	wA.port.bkColor = wC.port.bkColor = bk;
	wA.port.mode = wC.port.mode = mode;
	wA.port.pnLoc.h = wC.port.pnLoc.h = h;
	wA.port.pnLoc.v = wC.port.pnLoc.v = v;
}

/* the cursor: shown (at a random place, random shape) or hidden in both worlds */
cursorState(show)
int show;
{
	int k;

	curW = 0; HideCursor(); curW = 1; C_HideCursor();
	while (GetCursorLevel() < -1) { ShowCursor(); }
	while (C_GetCursorLevel() < -1) { C_ShowCursor(); }
	while (GetCursorLevel() > -1) { HideCursor(); }
	while (C_GetCursorLevel() > -1) { C_HideCursor(); }
	gMousePos.h = C_gMousePos.h = rn(320);
	gMousePos.v = C_gMousePos.v = rn(200);
	k = rn(6);
	SetCursor(&gCursors[k]);
	C_SetCursor(&C_gCursors[k]);
	if (show) {
		ShowCursor();
		C_ShowCursor();
	}
}

char text[300];
char *bigText;		/* 66000 random bytes */

testPrims(n, cursorOn)
int n, cursorOn;
{
	int i, op, a, b, c, d, len, k, t;
	BitMap *s, *dd;
	long l1, l2;

	for (i = 0; i < n; i++) {
		if (rn(50) == 0)
			randomize();
		if (rn(8) == 0)
			cursorState(cursorOn && rn(4));
		op = rn(9);
		setPort(rn(16), rn(16), rn(4), rn(320), rn(200));
		switch (op) {
		case 0:		/* lines */
		case 1:
			a = rn(320); b = rn(200);
			if (rn(4) == 0) b = wA.port.pnLoc.v;
			if (rn(6) == 0) a = wA.port.pnLoc.h;
			if (rn(10) == 0) { a = wA.port.pnLoc.h + rn(3) - 1; b = wA.port.pnLoc.v + rn(3) - 1;
				if (a < 0) a = 0; if (b < 0) b = 0; if (a > 319) a = 319; if (b > 199) b = 199; }
			curW = 0; DrawLineLow(&wA.port, a, b);
			curW = 1; C_DrawLineLow(&wC.port, a, b);
			tag = "line"; break;
		case 2:
			a = rn(320); b = rn(200);
			curW = 0; PlotPixel(&wA.port, a, b);
			curW = 1; C_PlotPixel(&wC.port, a, b);
			tag = "pixel"; break;
		case 3:		/* fill */
		case 4:		/* invert */
			a = rn(320); c = rn(320);
			if (rn(3) == 0) c = a + rn(40) - 20;
			if (c < 0) c = 0; if (c > 319) c = 319;
			b = rn(200); d = rn(200);
			if (rn(3) == 0) d = b + rn(10) - 5;
			if (d < 0) d = 0; if (d > 199) d = 199;
			/* top + |top - bottom| must stay on the screen */
			if (b - d > 0 && b + (b - d) > 199) d = b - (199 - b);
			curW = 0;
			if (op == 3) FillRectLow(&wA.port, a, b, c, d); else InvertRectLow(&wA.port, a, b, c, d);
			curW = 1;
			if (op == 3) C_FillRectLow(&wC.port, a, b, c, d); else C_InvertRectLow(&wC.port, a, b, c, d);
			tag = op == 3 ? "fill" : "invert"; break;
		case 5:		/* text */
		case 6:
			len = rn(40);
			for (k = 0; k < len; k++)
				text[k] = rn(255) + 1;
			text[len] = 0;
			if (rn(5) == 0 && len > 2) text[rn(len)] = 0;
			t = rn(3) == 0 ? -1 : rn(len + 3);
			if (t > len) t = len;
			setPort(rn(16), rn(16), rn(4), rn(320), rn(193) + 6);
			if (rn(10) == 0) wA.port.pnLoc.v = wC.port.pnLoc.v = rn(7) - 1;
			curW = 0; DrawText(&wA.port, text, t);
			curW = 1; C_DrawText(&wC.port, text, t);
			tag = "text"; break;
		case 7:		/* widths */
			a = rn(400) - 50;
			if (CharWidth(a) != C_CharWidth(a)) {
				sprintf(line, "DIFF CharWidth(%d) %d/%d\r\n", a, CharWidth(a), C_CharWidth(a)); out(line); nBad++;
			}
			for (k = 0; k < 300; k++)
				text[k] = rnd();
			b = rn(30) - 5; c = rn(200);
			if (rn(50) == 0) {
				/* a negative count reads up to 64 KB: from a block of its own */
				c = -rn(3);
				l1 = TextWidth(bigText + 10, b, c); l2 = C_TextWidth(bigText + 10, b, c);
			} else {
				l1 = TextWidth(text, b, c); l2 = C_TextWidth(text, b, c);
			}
			if (l1 != l2) {
				sprintf(line, "DIFF TextWidth(%d,%d) %ld/%ld\r\n", b, c, l1, l2); out(line); nBad++;
			}
			tag = "width"; break;
		case 8:		/* CopyBitsLow */
			k = rn(4);
			wA.obm.rowBytes = wC.obm.rowBytes = k == 0 ? 160 : k == 1 ? 80 : k == 2 ? 48 : 200;
			s = rn(2) ? &wA.sbm : &wA.obm;
			dd = rn(2) ? &wA.sbm : &wA.obm;
			{
				int sw, sh, dw, dh, w, h;
				sw = s->rowBytes * 2; sh = (int)(SCRSZ / s->rowBytes);
				if (sw > 320) sw = 320; if (sh > 200) sh = 200;
				dw = dd->rowBytes * 2; dh = (int)(SCRSZ / dd->rowBytes);
				if (dw > 320) dw = 320; if (dh > 200) dh = 200;
				w = rn(rn(4) ? 64 : (sw < dw ? sw : dw)) + 1;
				h = rn(rn(4) ? 40 : (sh < dh ? sh : dh)) + 1;
				if (w > sw) w = sw; if (w > dw) w = dw; if (h > sh) h = sh; if (h > dh) h = dh;
				a = rn(sw - w + 1); b = rn(sh - h + 1);
				c = rn(dw - w + 1); d = rn(dh - h + 1);
				if (s == dd && rn(2)) { c = a + rn(33) - 16; d = b + rn(5) - 2;
					if (c < 0) c = 0; if (c > dw - w) c = dw - w; if (d < 0) d = 0; if (d > dh - h) d = dh - h; }
				curW = 0; CopyBitsLow(s, a, b, dd, c, d, w, h);
				curW = 1; C_CopyBitsLow(s == &wA.sbm ? &wC.sbm : &wC.obm, a, b,
					dd == &wA.sbm ? &wC.sbm : &wC.obm, c, d, w, h);
			}
			cmpOff = 1;
			tag = "copybits"; break;
		}
		k = check("op");
		cmpOff = 0;
		if (k) {
			sprintf(line, "  op %d port fg %d bk %d mode %d\r\n", op, wA.port.fgColor, wA.port.bkColor, wA.port.mode);
			out(line);
			if (nBad > 30) return;
			copyb(wC.buf, wA.buf, BUFSZ);
			copyb(wC.obuf, wA.obuf, BUFSZ);
		}
	}
}

/* every cursor at every place: show, then hide */
testCursorPlaces()
{
	int x, y, k;

	long n = 0;

	cursorState(0);
	for (k = 0; k < 6; k++) {
		SetCursor(&gCursors[k]);
		C_SetCursor(&C_gCursors[k]);
		for (y = 0; y < 200; y += (y < 12 || y > 186) ? 1 : 9) {
			for (x = 0; x < 320; x += (x < 20 || x > 298) ? 1 : 7) {
				gMousePos.h = C_gMousePos.h = x;
				gMousePos.v = C_gMousePos.v = y;
				if (++n % 64) {
					cmpLo = MARGIN + (long)(y < 12 ? 0 : y - 12) * 160L;
					cmpHi = MARGIN + (long)(y > 176 ? 200 : y + 24) * 160L;
				}
				ShowCursor(); C_ShowCursor();
				tag = "cursor shown"; check("place");
				HideCursor(); C_HideCursor();
				tag = "cursor hidden"; if (check("place")) { cmpLo = 0L; cmpHi = BUFSZ; return; }
				cmpLo = 0L; cmpHi = BUFSZ;
			}
		}
	}
}

/* random cursor operations */
testCursorOps(n)
int n;
{
	int i, op, k;
	Rect r;

	cursorState(1);
	for (i = 0; i < n; i++) {
		op = rn(9);
		switch (op) {
		case 0: HideCursor(); C_HideCursor(); break;
		case 1: case 2: ShowCursor(); C_ShowCursor(); break;
		case 3: k = rn(6); SetCursor(&gCursors[k]); C_SetCursor(&C_gCursors[k]); break;
		case 4: InitCursor(); C_InitCursor(); break;
		case 5:
			r.left = rn(340) - 10; r.right = rn(340) - 10; r.top = rn(220) - 10; r.bottom = rn(220) - 10;
			if (rn(2)) { r.right = r.left + rn(30); r.bottom = r.top + rn(30); }
			callA0(ShieldCursor, &r); C_ShieldCursor(&r); break;
		case 6: UnshieldCursor(); C_UnshieldCursor(); break;
		case 7:
			gMousePos.h = C_gMousePos.h = rn(320);
			gMousePos.v = C_gMousePos.v = rn(200);
			callA0(VblMouseHandler, 0L); callA0(C_VblMouseHandler, 0L);
			break;
		case 8:
			if (rn(20) == 0) randomize();
			break;
		}
		tag = "cursorop";
		if (check("cursor op")) {
			sprintf(line, "  cursor op %d\r\n", op); out(line);
			if (nBad > 60) return;
			copyb(wC.buf, wA.buf, BUFSZ);
		}
	}
}

/* keyboard, mouse, joystick and the VBL handler */
unsigned char pkt[8];

feedByte(d0)
long d0;
{
	gFakeD0 = d0;
	curW = 0; callA0(wA.kv.ikbdsys, 0L);
	curW = 1; callA0(wC.kv.ikbdsys, 0L);
}

testInput(n)
int n;
{
	int i, op, k, scan, a, b;
	long m;
	unsigned char keysA[16], keysC[16];
	static unsigned char special[] = { 0x1D, 0x2A, 0x36, 0x38, 0x3A, 0x47, 0x52, 0x48, 0x4B, 0x4D, 0x50 };

	wA.kv.ikbdsys = wC.kv.ikbdsys = (long)fakeOld;
	callA0(InstallKeyboardHandler, &wA.kv);
	if (gA0Out != (long)&wA.kv) { out("DIFF InstallKeyboardHandler A0\r\n"); nBad++; }
	if (C_InstallKeyboardHandler(&wC.kv) != &wC.kv) { out("DIFF C InstallKeyboardHandler result\r\n"); nBad++; }
	tag = "install"; check("install");
	cursorState(1);
	for (i = 0; i < n; i++) {
		op = rn(10);
		switch (op) {
		case 0: case 1: case 2:	/* a key make or break, as TOS leaves it */
			scan = rn(4) ? special[rn(sizeof(special))] : rn(128);
			if (rn(2)) {
				k = rn(3) == 0 ? 0 : rn(256);
				m = (long)scan << 16 | k;
				if (rn(10) == 0) m = scan;
				feedByte(m);
			} else
				feedByte((long)(scan | 0x80) | (rn(10) == 0 ? 0x12340000L : 0L));
			tag = "key"; break;
		case 3:			/* a packet header and its bytes */
			a = 0xF6 + rn(10);
			feedByte((long)a);
			for (k = rn(9); k > 0; k--)
				feedByte((long)rnd());
			tag = "packet"; break;
		case 4: case 5:		/* mouse packets */
			pkt[0] = rn(2) ? 0xF8 + rn(4) : (rn(2) ? 0x0A : 0x02) | (rn(4) == 0);
			pkt[1] = rn(2) ? rn(7) - 3 : rnd();
			pkt[2] = rn(2) ? rn(7) - 3 : rnd();
			curW = 0; callA0(HandleMousePacket, pkt);
			curW = 1; callA0(MousePacketVec, pkt);
			tag = "mouse"; break;
		case 6:			/* joystick */
			pkt[0] = 0xFF; pkt[1] = rnd(); pkt[2] = rnd();
			curW = 0; callA0(HandleJoystickPacket, pkt);
			curW = 1; callA0(JoyPacketVec, pkt);
			tag = "joy"; break;
		case 7: case 8:		/* VBLs */
			if (rn(10) == 0) {
				gMouseKeysEnabled = C_gMouseKeysEnabled = rn(2);
			}
			if (rn(20) == 0) {
				Point p;
				p.h = rn(320); p.v = rn(200);
				SetMousePosition(&p); C_SetMousePosition(&p);
			}
			if (rn(15) == 0) { k = rn(6); SetCursor(&gCursors[k]); C_SetCursor(&C_gCursors[k]); }
			if (rn(30) == 0) { HideCursor(); C_HideCursor(); }
			if (rn(25) == 0) { ShowCursor(); C_ShowCursor(); }
			if (rn(30) == 0) { InitCursor(); C_InitCursor(); }
			for (k = rn(6); k >= 0; k--) {
				curW = 0; callA0(VblMouseHandler, 0L);
				curW = 1; callA0(C_VblMouseHandler, 0L);
			}
			tag = "vbl"; break;
		case 9:			/* the key map */
			GetKeys(keysA); C_GetKeys(keysC);
			for (k = 0; k < 16; k++)
				if (keysA[k] != keysC[k]) {
					sprintf(line, "DIFF GetKeys byte %d %02x/%02x\r\n", k, keysA[k], keysC[k]); out(line); nBad++;
					break;
				}
			for (k = 0; k < 160; k++) {
				a = IsKeyInMap(keysA, k); b = C_IsKeyInMap(keysA, k);
				if (a != b) {
					sprintf(line, "DIFF IsKeyInMap %d %d/%d\r\n", k, a, b); out(line); nBad++;
					break;
				}
			}
			tag = "keys"; break;
		}
		if (check("input")) {
			sprintf(line, "  input op %d\r\n", op); out(line);
			if (nBad > 90) return;
			copyb(wC.buf, wA.buf, BUFSZ);
		}
	}
}

/* ---------------------------------------------------------------- timing */
long t0;
long hz()
{
	return Supexec(readHz);
}

timeIt(name, which, reps)
char *name;
int which, reps;
{
	long ta, tc;
	int i, k;
	World *w;
	int (*fn)();

	for (k = 0; k < 2; k++) {
		w = k ? &wC : &wA;
		seed = 777L;
		t0 = hz();
		for (i = 0; i < reps; i++) {
			w->port.fgColor = 9; w->port.bkColor = 15; w->port.mode = 0;
			switch (which) {
			case 0:	/* text, transparent */
				w->port.pnLoc.h = 4; w->port.pnLoc.v = 10 + (i & 127);
				if (k) C_DrawText(&w->port, "Welcome to Pirates! Return with us", -1); else DrawText(&w->port, "Welcome to Pirates! Return with us", -1);
				break;
			case 1:	/* text, opaque */
				w->port.mode = 1;
				w->port.pnLoc.h = 3; w->port.pnLoc.v = 10 + (i & 127);
				if (k) C_DrawText(&w->port, "Welcome to Pirates! Return with us", -1); else DrawText(&w->port, "Welcome to Pirates! Return with us", -1);
				break;
			case 2:	/* big fill */
				if (k) C_FillRectLow(&w->port, 5, 10, 300, 150); else FillRectLow(&w->port, 5, 10, 300, 150);
				break;
			case 3:	/* small fills */
				if (k) C_FillRectLow(&w->port, i & 127, 20, (i & 127) + 20, 30); else FillRectLow(&w->port, i & 127, 20, (i & 127) + 20, 30);
				break;
			case 4:	/* invert */
				if (k) C_InvertRectLow(&w->port, 5, 10, 300, 150); else InvertRectLow(&w->port, 5, 10, 300, 150);
				break;
			case 5:	/* lines */
				w->port.pnLoc.h = 0; w->port.pnLoc.v = i & 127;
				if (k) C_DrawLineLow(&w->port, 319, 199 - (i & 63)); else DrawLineLow(&w->port, 319, 199 - (i & 63));
				w->port.pnLoc.h = i & 255; w->port.pnLoc.v = 0;
				if (k) C_DrawLineLow(&w->port, 300 - (i & 127), 199); else DrawLineLow(&w->port, 300 - (i & 127), 199);
				break;
			case 11:	/* vertical and steep lines */
				w->port.pnLoc.h = i & 255; w->port.pnLoc.v = 0;
				if (k) C_DrawLineLow(&w->port, i & 255, 199); else DrawLineLow(&w->port, i & 255, 199);
				if (k) C_DrawLineLow(&w->port, (i & 255) + 40, 0); else DrawLineLow(&w->port, (i & 255) + 40, 0);
				break;
			case 6:	/* CopyBits aligned, screen size */
				if (k) C_CopyBitsLow(&w->obm, 0, 0, &w->sbm, 0, 0, 320, 200); else CopyBitsLow(&w->obm, 0, 0, &w->sbm, 0, 0, 320, 200);
				break;
			case 7:	/* CopyBits shifted */
				if (k) C_CopyBitsLow(&w->obm, 3, 0, &w->sbm, 10, 0, 300, 200); else CopyBitsLow(&w->obm, 3, 0, &w->sbm, 10, 0, 300, 200);
				break;
			case 8:	/* CopyBits small sprites, any shift */
				if (k) C_CopyBitsLow(&w->obm, i & 31, 0, &w->sbm, (i * 7) & 255, 50, 32, 24); else CopyBitsLow(&w->obm, i & 31, 0, &w->sbm, (i * 7) & 255, 50, 32, 24);
				break;
			case 9:	/* cursor show / hide */
				if (k) { C_ShowCursor(); C_HideCursor(); } else { ShowCursor(); HideCursor(); }
				break;
			case 10:	/* VBL with motion */
				{
					Point p;
					p.h = i & 255; p.v = 100;
					if (k) { C_SetMousePosition(&p); callA0(C_VblMouseHandler, 0L); }
					else { SetMousePosition(&p); callA0(VblMouseHandler, 0L); }
				}
				break;
			case 12:	/* VBL, nothing moves */
				if (k) callA0(C_VblMouseHandler, 0L); else callA0(VblMouseHandler, 0L);
				break;
			}
		}
		if (k) tc = hz() - t0; else ta = hz() - t0;
	}
	sprintf(line, "TIME %-24s reps %5d  asm %5ld  C %5ld ticks (200 Hz)  C/asm %ld%%\r\n", name, reps, ta, tc,
		ta ? tc * 100L / ta : 0L);
	out(line);
}

/*
 * bug 1.10: copy a screen area under the shown cursor to the offscreen
 * bitmap (dst far from the cursor), then the same area with the cursor
 * hidden; equal copies = the cursor was shielded around the source.
 */
fixCheck(w, k)
World *w;
int k;
{
	char *a, *b;
	long i, same;

	if (k) { C_gMousePos.h = 100; C_gMousePos.v = 100; C_InitCursor(); }
	else { gMousePos.h = 100; gMousePos.v = 100; InitCursor(); }
	/* source (90, 90) 48 x 32 on the screen; destination (0, 0) and (0, 100) of the offscreen bitmap */
	w->obm.rowBytes = 160;
	if (k) C_CopyBitsLow(&w->sbm, 90, 90, &w->obm, 0, 0, 48, 32);
	else CopyBitsLow(&w->sbm, 90, 90, &w->obm, 0, 0, 48, 32);
	if (k) C_HideCursor(); else HideCursor();
	if (k) C_CopyBitsLow(&w->sbm, 90, 90, &w->obm, 0, 100, 48, 32);
	else CopyBitsLow(&w->sbm, 90, 90, &w->obm, 0, 100, 48, 32);
	same = 1;
	for (i = 0; i < 32L * 160L; i++)
		if (i % 160 < 24 && w->off[i] != w->off[i + 100L * 160L]) { same = 0; break; }
	sprintf(line, "FIXCHECK %s: the copy from under the cursor %s\r\n", k ? "C" : "asm",
		same ? "has no cursor (shielded)" : "contains the cursor (not shielded)");
	out(line);
}

main()
{
	int i;

	fd = Fcreate("c:\\obj\\dtest.out", 0);
	initWorld(&wA);
	initWorld(&wC);
	gCursorScreen = wA.scr;
	C_gCursorScreen = wC.scr;
	/* the cursor data */
	if (memcmpl(gCursors, C_gCursors, 1224L)) { out("DIFF gCursors data\r\n"); nBad++; }
	randomize();
	bigText = (char *)Malloc(66000L);
	{ long q; for (q = 0; q < 66000L; q++) bigText[q] = rnd(); }
	/* the cursor starts at level 0 in both (BSS): hide it once (restores zeros at 0, 0) */
	curW = 0; HideCursor(); curW = 1; C_HideCursor();
	tag = "start"; check("start");
#ifndef QUICK
	sprintf(line, "cursor places (t %ld)\r\n", hz()); out(line);
	testCursorPlaces();
	sprintf(line, "cursor ops (t %ld, ops %ld, bad %ld)\r\n", hz(), nOps, nBad); out(line);
	testCursorOps(2000);
	sprintf(line, "prims, cursor hidden (t %ld, ops %ld, bad %ld)\r\n", hz(), nOps, nBad); out(line);
	cursorState(0);
	testPrims(2500, 0);
	sprintf(line, "prims, cursor shown (t %ld, ops %ld, bad %ld)\r\n", hz(), nOps, nBad); out(line);
	testPrims(2500, 1);
	sprintf(line, "input (t %ld, ops %ld, bad %ld)\r\n", hz(), nOps, nBad); out(line);
	testInput(2500);
	sprintf(line, "ops %ld, differences %ld\r\n", nOps, nBad);
	out(line);
#endif
	/* timing, cursor hidden */
	cursorState(0);
	timeIt("DrawText transparent", 0, 400);
	timeIt("DrawText opaque", 1, 400);
	timeIt("FillRect 296x141", 2, 100);
	timeIt("FillRect 21x11", 3, 1000);
	timeIt("InvertRect 296x141", 4, 100);
	timeIt("DrawLine x2", 5, 400);
	timeIt("DrawLine vertical+steep", 11, 400);
	timeIt("CopyBits 320x200 aligned", 6, 30);
	timeIt("CopyBits 300x200 shifted", 7, 30);
	timeIt("CopyBits 32x24 any shift", 8, 1000);
	gMousePos.h = C_gMousePos.h = 100; gMousePos.v = C_gMousePos.v = 100;
	timeIt("Show+HideCursor", 9, 1000);
	cursorState(1);
	timeIt("VblMouseHandler moving", 10, 1000);
	timeIt("VblMouseHandler idle", 12, 1000);
	HideCursor(); C_HideCursor();
	fixCheck(&wA, 0);
	fixCheck(&wC, 1);
	out("done\r\n");
	Fclose(fd);
	return 0;
}
