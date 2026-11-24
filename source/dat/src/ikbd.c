/*
 * ikbd.c - keyboard, mouse, joystick and the mouse cursor (C_CODE 1): the C
 * version of ikbd.s, module 44 (0x2F082-0x2FB0E).
 *
 * InitMouseDriver hooks the KBDVECS vectors ikbdsys, mousevec and joyvec and
 * puts VblMouseHandler into the VBL queue. The keyboard handler keeps the
 * key-down map gKeyMap (Mac GetKeys order) and gModifiers and posts key
 * events; the mouse handler posts button events and collects the motion in
 * gMouseDelta, which the VBL handler applies to gMousePos (clamped to the
 * screen) and the cursor. The cursor (16 x 20, gCursors) is drawn into
 * gCursorScreen with a save-under buffer (gCursorSaveBuf: 2 chunks per row, 1
 * at the screen edges); HideCursor / ShowCursor nest, ShieldCursor hides it
 * only when a drawing area comes near it.
 *
 * What stays in assembly (ikbdvec.s): the three KBDVECS entries. TOS calls
 * ikbdsys with no arguments, and the old handler is to be called with the
 * registers TOS left (the received byte comes back in D0); mousevec and
 * joyvec get their packet in A0. The entries are IkbdSysVec (ikbd.s's
 * IkbdSysHandler), MousePacketVec and JoyPacketVec; their C parts are
 * IkbdSysByte, HandleMousePacket and HandleJoystickPacket. VblMouseHandler sits in the VBL
 * queue directly and InstallVblHandler / RemoveVblHandler run under
 * Supexec: TOS saves the registers around both.
 *
 * Form, compared with the assembly:
 * - The register-argument entries (InstallKeyboardHandler, RemoveKeyboard-
 *   Handler: A0; DrawMouseCursor, SaveUnderCursor: D1 / D2; ShieldCursor:
 *   A0) take stack arguments.
 * - DrawMouseCursor shifts each image word on its own (word >> s for the
 *   left chunk, word << 16 - s for the right one) where the assembly shifts
 *   a 32-bit window with the neighbouring row's word in it: those bits fall
 *   outside the mask there, so the screen gets the same pixels.
 * - Not carried over: the unreferenced Line-A init / hide / show stubs after
 *   RemoveKeyboardHandler, and the unreferenced stack-argument entry in
 *   front of DrawMouseCursor (screen, cursor, x, y).
 * - The module's private state is static here, but gOldIkbdSys, which the
 *   glue reads. The flags the assembly sets with st / seq on the high byte of
 *   a word (gCursorShielded, gMouseSetPending, gCursorAnimate) are only ever
 *   tested for non-zero; here they are a char or an int set to non-zero.
 */
#define CCODE_FILE	1		/* see ccheck.c: the check build renames this file's functions */
#include <osbind.h>
#include "pirates.h"
#if C_CODE

/* blit.s's shared tables (blit.c under C_CODE) */
extern unsigned gLeftEdgeMask[];	/* [16]: 0xFFFF >> n */
extern unsigned gRightEdgeMask[];	/* [16]: 0xFFFF << (15 - n) */
extern int gScreenRowOffset[];		/* [200]: y * 160 */

/*
 * ikbdvec.s: the KBDVECS entries (see there). Their names are not ikbd.s's,
 * so a check build can link both.
 */
extern IkbdSysVec(), MousePacketVec(), JoyPacketVec();
/* this file's VBL queue routine and Supexec routines */
extern VblMouseHandler(), InstallVblHandler(), RemoveVblHandler();

/* the KBDVECS table of Kbdvbase() */
typedef struct {
	long	midivec;	/* +0 */
	long	vkbderr;	/* +4 */
	long	vmiderr;	/* +8 */
	long	statvec;	/* +12 */
	long	mousevec;	/* +16: mouse packets (A0) */
	long	clockvec;	/* +20 */
	long	joyvec;		/* +24: joystick packets (A0) */
	long	midisys;	/* +28 */
	long	ikbdsys;	/* +32: the IKBD ACIA byte handler */
} KbdVecs;

#define NVBLS		0x454L	/* word: number of VBL queue slots */
#define VBLQUEUE	0x456L	/* long: the VBL queue */

#define JOYSTICK_EVENT	14	/* PostEvent code of a joystick packet */

/* scan codes the keyboard handler treats on its own (bit 7 = break) */
#define SC_CONTROL	0x1D
#define SC_LSHIFT	0x2A
#define SC_RSHIFT	0x36
#define SC_ALTERNATE	0x38
#define SC_CAPS_LOCK	0x3A
#define SC_CLR_HOME	0x47	/* the right mouse button */
#define SC_INSERT	0x52	/* the left mouse button */

/* gModifiers: the two Shift keys, each toggled by its make and break */
#define MOD_LSHIFT	0x4000
#define MOD_RSHIFT	0x8000

/* gMouseButtons / IKBD mouse packet bits */
#define BTN_RIGHT	1
#define BTN_LEFT	2

/* the cursor: 20 rows, the save buffer covers up to 2 chunks of each */
#define CURSOR_ROWS	20
#define CURSOR_LAST_TOP	180	/* a top row past this clips rows at the bottom */
#define CURSOR_EDGE_X	304	/* a left edge at or past this: one chunk */
#define ROW_BYTES	160
#define SCREEN_W	320
#define SCREEN_H	200

#if !C_CHECK
int gModifiers = 0;		/* EventRecord.modifiers: Control 0x100, Shift 0x200, Caps 0x400, Alt 0x800,
				   left button 0x80, left / right Shift key 0x4000 / 0x8000 */
Ptr gCursorScreen = 0;		/* the screen the cursor is drawn into (InitMouseDriver) */
Point gMousePos = { 0 };	/* the mouse position, 0..319 / 0..199 */
int gMouseButtons = 0;		/* the IKBD button bits: 2 left, 1 right */
unsigned long gVblCount = 0;	/* vertical blanks since InitMouseDriver */
int gMouseKeysEnabled = 0;	/* non-zero: the arrow keys move the mouse */
/*
 * gCursors[6] (Cursor: 20 rows of 4 plane words, 20 mask words, hot spot):
 * from ikbd.s (0x2FB18) by gencursors.py in the conversion's scratch folder.
 */
Cursor gCursors[6] = {
	{	/* 0: the cutlass (CURSOR_ARROW) */
		{
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0x0C00, 0x0000, 0x0380, 0x0C00 },
			{ 0x0000, 0x0000, 0x0F80, 0x0000 },
			{ 0x0000, 0x0000, 0x0C40, 0x0000 },
			{ 0x0000, 0x0000, 0x0B00, 0x0000 },
			{ 0x0000, 0x0000, 0x0B00, 0x0000 },
			{ 0x0000, 0x0000, 0x0180, 0x0000 },
			{ 0x0000, 0x0000, 0x0180, 0x0000 }
		},
		{
			0x4000, 0x4000, 0xE000, 0xE000, 0xE000,
			0xF000, 0x7000, 0x7000, 0x7800, 0x3800,
			0x3C00, 0x1C00, 0x1C00, 0x0F80, 0x0F80,
			0x0C40, 0x0B00, 0x0B00, 0x0180, 0x0180
		},
		1, 2	/* hot spot */
	},
	{	/* 1: the blue cutlass of the treasure maps (CURSOR_MAP) */
		{
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0380, 0x0000 },
			{ 0x0000, 0x0000, 0x0F80, 0x0000 },
			{ 0x0000, 0x0000, 0x0C40, 0x0000 },
			{ 0x0000, 0x0000, 0x0B00, 0x0000 },
			{ 0x0000, 0x0000, 0x0B00, 0x0000 },
			{ 0x0000, 0x0000, 0x0180, 0x0000 },
			{ 0x0000, 0x0000, 0x0180, 0x0000 }
		},
		{
			0x4000, 0x4000, 0xE000, 0xE000, 0xE000,
			0xF000, 0x7000, 0x7000, 0x7800, 0x3800,
			0x3C00, 0x1C00, 0x1C00, 0x0F80, 0x0F80,
			0x0C40, 0x0B00, 0x0B00, 0x0180, 0x0180
		},
		1, 2	/* hot spot */
	},
	{	/* 2: hourglass, orange sand, frame 1 (CURSOR_HOURGLASS) */
		{
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0 },
			{ 0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0 },
			{ 0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0 },
			{ 0x0FE0, 0x0100, 0x0100, 0x0100 },
			{ 0x0FE0, 0x0000, 0x0000, 0x0000 },
			{ 0x07C0, 0x0000, 0x0000, 0x0000 },
			{ 0x0380, 0x0000, 0x0000, 0x0000 },
			{ 0x0100, 0x0000, 0x0000, 0x0000 },
			{ 0x0380, 0x0280, 0x0280, 0x0280 },
			{ 0x07C0, 0x07C0, 0x07C0, 0x07C0 },
			{ 0x0FE0, 0x0EE0, 0x0EE0, 0x0EE0 },
			{ 0x0FE0, 0x0FE0, 0x0FE0, 0x0FE0 },
			{ 0x1FF0, 0x1C70, 0x1C70, 0x1C70 },
			{ 0x1FF0, 0x0000, 0x0000, 0x0000 },
			{ 0x1FF0, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 }
		},
		{
			0xFFFE, 0x7FFC, 0x7FFC, 0x7FFC, 0x7FFC,
			0x5FF4, 0x5FF4, 0x4FE4, 0x47C4, 0x4384,
			0x47C4, 0x4FE4, 0x5FF4, 0x5FF4, 0x7FFC,
			0x7FFC, 0x7FFC, 0x7FFC, 0xFFFE, 0x0000
		},
		7, 9	/* hot spot */
	},
	{	/* 3: hourglass, orange sand, frame 2 */
		{
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0 },
			{ 0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0 },
			{ 0x1FF0, 0x1FF0, 0x1FF0, 0x1FF0 },
			{ 0x0FE0, 0x0380, 0x0380, 0x0380 },
			{ 0x0FE0, 0x0000, 0x0000, 0x0000 },
			{ 0x07C0, 0x0000, 0x0000, 0x0000 },
			{ 0x0380, 0x0000, 0x0000, 0x0000 },
			{ 0x0100, 0x0000, 0x0000, 0x0000 },
			{ 0x0380, 0x0380, 0x0380, 0x0380 },
			{ 0x07C0, 0x06C0, 0x06C0, 0x06C0 },
			{ 0x0FE0, 0x0FE0, 0x0FE0, 0x0FE0 },
			{ 0x0FE0, 0x0EE0, 0x0EE0, 0x0EE0 },
			{ 0x1FF0, 0x1EF0, 0x1EF0, 0x1EF0 },
			{ 0x1FF0, 0x0000, 0x0000, 0x0000 },
			{ 0x1FF0, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 },
			{ 0x0000, 0x0000, 0x0000, 0x0000 }
		},
		{
			0xFFFE, 0x7FFC, 0x7FFC, 0x7FFC, 0x7FFC,
			0x5FF4, 0x5FF4, 0x4FE4, 0x47C4, 0x4384,
			0x47C4, 0x4FE4, 0x5FF4, 0x5FF4, 0x7FFC,
			0x7FFC, 0x7FFC, 0x7FFC, 0xFFFE, 0x0000
		},
		7, 9	/* hot spot */
	},
	{	/* 4: hourglass, white / blue sand, frame 1 (CURSOR_BUSY) */
		{
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xE00F, 0x1FF0, 0x1FF0, 0xE00F },
			{ 0xE00F, 0x1FF0, 0x1FF0, 0xE00F },
			{ 0xE00F, 0x1FF0, 0x1FF0, 0xE00F },
			{ 0xFEFF, 0x0100, 0x0100, 0xF01F },
			{ 0xFFFF, 0x0000, 0x0000, 0xF01F },
			{ 0xFFEF, 0x0000, 0x0000, 0xF82F },
			{ 0xF7CF, 0x0000, 0x0000, 0xF44F },
			{ 0xF38F, 0x0000, 0x0000, 0xF28F },
			{ 0xF54F, 0x0280, 0x0280, 0xF44F },
			{ 0xF82F, 0x07C0, 0x07C0, 0xF82F },
			{ 0xF11F, 0x0EE0, 0x0EE0, 0xF01F },
			{ 0xF01F, 0x0FE0, 0x0FE0, 0xF01F },
			{ 0xE38F, 0x1C70, 0x1C70, 0xE00F },
			{ 0xFFFF, 0x0000, 0x0000, 0xE00F },
			{ 0xFFFF, 0x0000, 0x0000, 0xE00F },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0x0000, 0x0000, 0x0000, 0x0000 }
		},
		{
			0xFFFE, 0x7FFC, 0x7FFC, 0x7FFC, 0x7FFC,
			0x5FF4, 0x5FF4, 0x4FE4, 0x47C4, 0x4384,
			0x47C4, 0x4FE4, 0x5FF4, 0x5FF4, 0x7FFC,
			0x7FFC, 0x7FFC, 0x7FFC, 0xFFFE, 0x0000
		},
		7, 9	/* hot spot */
	},
	{	/* 5: hourglass, white / blue sand, frame 2 */
		{
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xE00F, 0x1FF0, 0x1FF0, 0xE00F },
			{ 0xE00F, 0x1FF0, 0x1FF0, 0xE00F },
			{ 0xE00F, 0x1FF0, 0x1FF0, 0xE00F },
			{ 0xFC7F, 0x0380, 0x0380, 0xF01F },
			{ 0xFFFF, 0x0000, 0x0000, 0xF01F },
			{ 0xFFEF, 0x0000, 0x0000, 0xF82F },
			{ 0xF7CF, 0x0000, 0x0000, 0xF44F },
			{ 0xF38F, 0x0000, 0x0000, 0xF28F },
			{ 0xF44F, 0x0380, 0x0380, 0xF44F },
			{ 0xF92F, 0x06C0, 0x06C0, 0xF82F },
			{ 0xF01F, 0x0FE0, 0x0FE0, 0xF01F },
			{ 0xF11F, 0x0EE0, 0x0EE0, 0xF01F },
			{ 0xE10F, 0x1EF0, 0x1EF0, 0xE00F },
			{ 0xFFFF, 0x0000, 0x0000, 0xE00F },
			{ 0xFFFF, 0x0000, 0x0000, 0xE00F },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0xFFFF, 0x0000, 0x0000, 0xFFFF },
			{ 0x0000, 0x0000, 0x0000, 0x0000 }
		},
		{
			0xFFFE, 0x7FFC, 0x7FFC, 0x7FFC, 0x7FFC,
			0x5FF4, 0x5FF4, 0x4FE4, 0x47C4, 0x4384,
			0x47C4, 0x4FE4, 0x5FF4, 0x5FF4, 0x7FFC,
			0x7FFC, 0x7FFC, 0x7FFC, 0xFFFE, 0x0000
		},
		7, 9	/* hot spot */
	}
};
#else
extern int gModifiers;
extern Ptr gCursorScreen;
extern Point gMousePos;
extern int gMouseButtons;
extern unsigned long gVblCount;
extern int gMouseKeysEnabled;
#endif /* !C_CHECK */
/* mouse button packets for Insert / ClrHome (see HandleMousePacket) */
static unsigned char gFakeButtonPackets[4] = {
	0x0A, 0x02,		/* Insert make / break: left button down / up */
	0x09, 0x01		/* ClrHome make / break: right button down / up */
};
/* the bytes of the IKBD packets with the headers 0xF6..0xFF */
static unsigned char gIkbdPacketLen[10] = { 8, 6, 3, 3, 3, 3, 7, 3, 2, 2 };

/* the module's private state */
long (*gOldIkbdSys)() = 0;		/* the TOS ikbdsys handler (global: ikbdvec.s calls it) */
static long gKeyMap[4];			/* 128 key-down bits: scan code k is bit k & 7 of byte k >> 3 */
static unsigned char gIkbdSkip;		/* IKBD packet bytes still to skip */
static unsigned char *gKeytblNormal;	/* the TOS key tables (Keytbl): unshifted */
static unsigned char *gKeytblShift;	/* Shift */
static unsigned char *gKeytblCaps;	/* Caps Lock */
static Cursor *gCursor;			/* the cursor drawn (SetCursor / InitCursor) */
static Point gMouseDelta;		/* mouse motion since the last VBL (packets, arrow keys) */
static Point gCursorTopLeft;		/* the drawn cursor's top left (position - hot spot) */
static long gMouseSetPos;		/* SetMousePosition's point, for the VBL handler */
static int gMouseSetPending;		/* non-zero while gMouseSetPos waits */
static long gOldJoyVec;			/* the TOS joyvec */
static long gOldMouseVec;		/* the TOS mousevec */
static KbdVecs *gKbdVecs;		/* Kbdvbase() */
static int gCursorHideLevel;		/* HideCursor + 1, ShowCursor - 1; drawn at 0 */
static char gCursorShielded;		/* non-zero: ShieldCursor hid the cursor */
static int gJoystick;			/* the last joystick 1 state */
static long *gVblSlot;			/* the VBL queue slot of VblMouseHandler */
static int gCursorAnimate;		/* non-zero: the VBL flips the hourglass frames */
static unsigned long gCursorAnimNext;	/* gVblCount of the next frame */
static long gCursorSaveBuf[CURSOR_ROWS * 4];	/* the screen under the cursor: 16 bytes per row */

/*
 * 0x2F082: GetKeys (Mac): copies the 128-bit key-down map to *keys.
 */
GetKeys(keys)
long *keys;
{
	register long *d, *s;

	d = keys;
	s = gKeyMap;
	*d++ = *s++;
	*d++ = *s++;
	*d++ = *s++;
	*d = *s;
}

/*
 * 0x2F096: 0xFF if bit 7 - (key & 7) of byte key >> 3 of *keys is set, else
 * 0. The keyboard handler keeps scan code k in bit k & 7, so callers flip the
 * low 3 bits of a scan code first.
 */
IsKeyInMap(keys, key)
unsigned char *keys;
int key;
{
	return keys[(unsigned)key >> 3] & 1 << 7 - (key & 7) ? 0xFF : 0;
}

/*
 * 0x2F0B4: the C part of the kv->ikbdsys handler IkbdSysVec (ikbdvec.s),
 * which first runs the TOS handler: b is what that left in D0, the received
 * byte (for a key TOS leaves ASCII << 16 | scan code). Skips the bytes of
 * IKBD packets (headers 0xF6..0xFF). Keys (bit 7 = break): Control and Alt
 * toggle their gModifiers bit on make and break, Caps Lock on make, the
 * Shift keys toggle MOD_LSHIFT / MOD_RSHIFT and keep MOD_SHIFT while either
 * is down, Insert / ClrHome act as the left / right mouse button. Other keys
 * set or clear their gKeyMap bit and post KEY_DOWN / KEY_UP with the message
 * (b's high word) << 16 | scan << 8 | ASCII; the ASCII comes from TOS, or
 * from the key tables if TOS gave none or Control is down.
 */
IkbdSysByte(b)
register long b;
{
	register int make;		/* 1 = make, 0 = break */
	register int scan;
	register int ascii;
	register unsigned char *tbl;

	if (gIkbdSkip != 0) {
		gIkbdSkip--;
		return;
	}
	if ((scan = (int)b & 0xFF) >= 0xF6) {
		/* a packet header: skip the packet (the byte through an int: the compiler drops (unsigned char) casts) */
		gIkbdSkip = gIkbdPacketLen[scan - 0xF6];
		gIkbdSkip--;
		return;
	}
	if ((unsigned long)b > 0xFFFF)		/* swap the words */
		b = b << 16 | (unsigned long)b >> 16;
	make = !(b & 0x80);
	b &= ~0x80L;
	switch (scan = (int)b & 0xFF) {
	case SC_ALTERNATE:
		gModifiers ^= MOD_ALTERNATE;
		return;
	case SC_CONTROL:
		gModifiers ^= MOD_CONTROL;
		return;
	case SC_CAPS_LOCK:
		if (make)
			gModifiers ^= MOD_CAPS_LOCK;
		return;
	case SC_LSHIFT:
	case SC_RSHIFT:
		gModifiers ^= scan == SC_LSHIFT ? MOD_LSHIFT : MOD_RSHIFT;
		if (gModifiers & (MOD_LSHIFT | MOD_RSHIFT))
			gModifiers |= MOD_SHIFT;
		else
			gModifiers &= ~MOD_SHIFT;
		return;
	case SC_CLR_HOME:
		HandleMousePacket(&gFakeButtonPackets[make ? 2 : 3]);
		return;
	case SC_INSERT:
		HandleMousePacket(&gFakeButtonPackets[make ? 0 : 1]);
		return;
	}
	if (make)
		((unsigned char *)gKeyMap)[scan >> 3] |= 1 << (scan & 7);
	else
		((unsigned char *)gKeyMap)[scan >> 3] &= ~(1 << (scan & 7));
	ascii = (unsigned)((unsigned long)b >> 16) & 0xFF;
	if ((gModifiers & MOD_CONTROL) || ascii == 0) {
		if (gModifiers & MOD_SHIFT)
			tbl = gKeytblShift;
		else if (gModifiers & MOD_CAPS_LOCK)
			tbl = gKeytblCaps;
		else
			tbl = gKeytblNormal;
		ascii = tbl[scan];
	}
	PostEvent(make ? KEY_DOWN : KEY_UP, b & 0xFFFF0000L | (unsigned)(scan << 8 | ascii));
}

/*
 * 0x2F222: installs the keyboard handler in kv (Kbdvbase()), clears the
 * modifiers, the key map and the packet state and fetches the TOS key
 * tables. Returns kv (the assembly takes and returns it in A0).
 */
KbdVecs *
InstallKeyboardHandler(kv)
register KbdVecs *kv;
{
	register long *p;
	register long *t;

	gOldIkbdSys = (long (*)())kv->ikbdsys;
	kv->ikbdsys = (long)IkbdSysVec;
	gModifiers = 0;
	p = gKeyMap;
	*p++ = 0;
	*p++ = 0;
	*p++ = 0;
	*p = 0;
	gIkbdSkip = 0;
	t = (long *)Keytbl(-1L, -1L, -1L);
	gKeytblNormal = (unsigned char *)*t++;
	gKeytblShift = (unsigned char *)*t++;
	gKeytblCaps = (unsigned char *)*t;
	return kv;
}

/*
 * 0x2F278: puts the TOS keyboard handler back into kv. Returns kv (A0 in
 * the assembly).
 */
KbdVecs *
RemoveKeyboardHandler(kv)
KbdVecs *kv;
{
	kv->ikbdsys = (long)gOldIkbdSys;
	return kv;
}

/*
 * 0x2F28C: the VBL queue routine. Counts the VBL, lets the arrow keys move
 * the mouse when gMouseKeysEnabled, then takes a position queued by
 * SetMousePosition, or adds gMouseDelta to gMousePos (clamped to the screen)
 * when the mouse moved or the cursor is animated (the hourglass frames flip
 * every 4 VBLs). Then gMouseDelta is cleared and, unless the cursor is
 * hidden, the cursor is redrawn there.
 */
VblMouseHandler()
{
	register int x, y;
	register long pos;

	gVblCount++;
	if (gMouseKeysEnabled)
		MoveCursorByKeys();
	if (gMouseSetPending) {
		pos = gMouseSetPos;
		*(long *)&gMousePos = pos;
		y = pos;
		x = pos >> 16;
		*(long *)&gMouseDelta = 0;
		gMouseSetPending = 0;
	} else {
		if (gCursorAnimate) {
			if (gCursorAnimNext <= gVblCount) {
				if (gCursor == &gCursors[CURSOR_BUSY])
					gCursor = &gCursors[CURSOR_BUSY + 1];
				else if (gCursor == &gCursors[CURSOR_BUSY + 1])
					gCursor = &gCursors[CURSOR_BUSY];
				else if (gCursor == &gCursors[CURSOR_HOURGLASS])
					gCursor = &gCursors[CURSOR_HOURGLASS + 1];
				else
					gCursor = &gCursors[CURSOR_HOURGLASS];
				gCursorAnimNext = gVblCount;
				gCursorAnimNext += 4;
			}
		} else if (*(long *)&gMouseDelta == 0)
			return;
		if ((x = gMousePos.h + gMouseDelta.h) < 0)
			x = 0;
		if (x >= SCREEN_W)
			x = SCREEN_W - 1;
		gMousePos.h = x;
		if ((y = gMousePos.v + gMouseDelta.v) < 0)
			y = 0;
		if (y >= SCREEN_H)
			y = SCREEN_H - 1;
		gMousePos.v = y;
		*(long *)&gMouseDelta = 0;
	}
	if (gCursorHideLevel == 0) {
		RestoreUnderCursor();
		SaveUnderCursor(x, y);
		DrawMouseCursor(x, y);
	}
}

/*
 * 0x2F3BA: the arrow keys (scan codes 0x48 up, 0x4B left, 0x4D right, 0x50
 * down) add to gMouseDelta: 3 pixels across and 2 down per VBL, 1 with
 * Shift.
 */
MoveCursorByKeys()
{
	register unsigned char *k;
	register int bits;

	k = (unsigned char *)gKeyMap + 9;
	bits = *k++;
	if (gModifiers & MOD_SHIFT) {
		if (bits & 1)
			gMouseDelta.v -= 1;
		if (bits & 8)
			gMouseDelta.h -= 1;
		if (bits & 0x20)
			gMouseDelta.h += 1;
		if (*k & 1)
			gMouseDelta.v += 1;
	} else {
		if (bits & 1)
			gMouseDelta.v -= 2;
		if (bits & 8)
			gMouseDelta.h -= 3;
		if (bits & 0x20)
			gMouseDelta.h += 3;
		if (*k & 1)
			gMouseDelta.v += 2;
	}
}

/*
 * 0x2F442: draws the cursor gCursor into gCursorScreen with its hot spot at
 * (x, y): 20 rows (clipped at the top and bottom of the screen) of 1 or 2
 * chunks, the image where the mask is set; the edge masks clip it at the
 * left and right of the screen. (The assembly takes x, y in D1 / D2.)
 */
DrawMouseCursor(x, y)
int x, y;
{
	register unsigned *sp;		/* a5: the screen chunk */
	register unsigned *ip;		/* a4: the image row */
	register unsigned *mp;		/* a3: the mask row */
	register unsigned m;		/* d7: a chunk's mask */
	register int s;			/* d6: x & 15 */
	register int t;			/* d5: 16 - s */
	register int rows;		/* d4: rows - 1, counted down to -1 */
	Cursor *c;
	unsigned lm, rm;
	int skip;

	c = gCursor;
	x -= c->hotH;
	y -= c->hotV;
	ip = c->image[0];
	mp = c->mask;
	rows = CURSOR_ROWS - 1;
	if (y < 0) {
		/* clipped at the top: skip -y rows */
		rows += y;
		mp -= y;
		ip -= y << 2;
		y = 0;
	} else if (y - CURSOR_LAST_TOP >= 0)
		rows -= y - CURSOR_LAST_TOP;
	lm = rm = 0xFFFF;
	if (x < 0)
		lm = gLeftEdgeMask[-x];
	else if (x - CURSOR_EDGE_X >= 0)
		rm = gRightEdgeMask[SCREEN_W - 1 - x];
	sp = (unsigned *)(gCursorScreen + gScreenRowOffset[y]);
	(char *)sp += (x & -16) >> 1;
	s = x & 15;
	t = 16 - s;
	skip = s ? ROW_BYTES - 16 : ROW_BYTES - 8;
	do {
		if (s == 0) {
			if ((m = *mp & lm & rm) != 0) {
				sp[0] ^= (sp[0] ^ ip[0]) & m;
				sp[1] ^= (sp[1] ^ ip[1]) & m;
				sp[2] ^= (sp[2] ^ ip[2]) & m;
				sp[3] ^= (sp[3] ^ ip[3]) & m;
			}
			sp += 4;
		} else {
			if ((m = (*mp & lm) >> s) != 0) {
				sp[0] ^= (sp[0] ^ ip[0] >> s) & m;
				sp[1] ^= (sp[1] ^ ip[1] >> s) & m;
				sp[2] ^= (sp[2] ^ ip[2] >> s) & m;
				sp[3] ^= (sp[3] ^ ip[3] >> s) & m;
			}
			if ((m = (*mp & rm) << t) != 0) {
				sp[4] ^= (sp[4] ^ ip[0] << t) & m;
				sp[5] ^= (sp[5] ^ ip[1] << t) & m;
				sp[6] ^= (sp[6] ^ ip[2] << t) & m;
				sp[7] ^= (sp[7] ^ ip[3] << t) & m;
			}
			sp += 8;
		}
		mp++;
		ip += 4;
		(char *)sp += skip;
	} while (--rows != -1);
}

/*
 * 0x2F638: gCursorTopLeft = (x, y) - the hot spot, and copies the screen
 * there into gCursorSaveBuf: 2 chunks (16 bytes) per row, 1 at the left or
 * right screen edge, up to 20 rows clipped to the screen. (The assembly
 * takes x, y in D1 / D2.)
 */
SaveUnderCursor(x, y)
register int x, y;
{
	register long *sp;		/* the screen */
	register long *bp;		/* the save buffer */
	register int n;			/* row pairs, counted like dbf */
	int rows;

	x -= gCursor->hotH;
	gCursorTopLeft.h = x;
	y -= gCursor->hotV;
	gCursorTopLeft.v = y;
	rows = CURSOR_ROWS;
	if (y < 0) {
		rows += y;
		y = 0;
	} else if (y - CURSOR_LAST_TOP >= 0)
		rows -= y - CURSOR_LAST_TOP;
	bp = gCursorSaveBuf;
	sp = (long *)(gCursorScreen + gScreenRowOffset[y]);
	if (x < 0)
		sp += 2;
	(char *)sp += x >> 1 & -8;
	n = rows >> 1;
	if (x < 0 || x - CURSOR_EDGE_X >= 0) {
		if (rows & 1)
			goto oddEdge;
		while (--n != -1) {
			*bp++ = *sp++;
			*bp++ = *sp++;
			(char *)sp += ROW_BYTES - 8;
		oddEdge:
			*bp++ = *sp++;
			*bp++ = *sp++;
			(char *)sp += ROW_BYTES - 8;
		}
	} else {
		if (rows & 1)
			goto odd;
		while (--n != -1) {
			*bp++ = *sp++;
			*bp++ = *sp++;
			*bp++ = *sp++;
			*bp++ = *sp++;
			(char *)sp += ROW_BYTES - 16;
		odd:
			*bp++ = *sp++;
			*bp++ = *sp++;
			*bp++ = *sp++;
			*bp++ = *sp++;
			(char *)sp += ROW_BYTES - 16;
		}
	}
}

/*
 * 0x2F6E6: copies gCursorSaveBuf back to the screen at gCursorTopLeft (the
 * reverse of SaveUnderCursor): erases the cursor.
 */
RestoreUnderCursor()
{
	register long *sp;		/* the screen */
	register long *bp;		/* the save buffer */
	register int n;			/* row pairs, counted like dbf */
	register int x, y;
	int rows;

	y = gCursorTopLeft.v;
	x = gCursorTopLeft.h;
	rows = CURSOR_ROWS;
	if (y < 0) {
		rows += y;
		y = 0;
	} else if (y - CURSOR_LAST_TOP >= 0)
		rows -= y - CURSOR_LAST_TOP;
	bp = gCursorSaveBuf;
	sp = (long *)(gCursorScreen + gScreenRowOffset[y]);
	if (x < 0)
		sp += 2;
	(char *)sp += x >> 1 & -8;
	n = rows >> 1;
	if (x < 0 || x - CURSOR_EDGE_X >= 0) {
		if (rows & 1)
			goto oddEdge;
		while (--n != -1) {
			*sp++ = *bp++;
			*sp++ = *bp++;
			(char *)sp += ROW_BYTES - 8;
		oddEdge:
			*sp++ = *bp++;
			*sp++ = *bp++;
			(char *)sp += ROW_BYTES - 8;
		}
	} else {
		if (rows & 1)
			goto odd;
		while (--n != -1) {
			*sp++ = *bp++;
			*sp++ = *bp++;
			*sp++ = *bp++;
			*sp++ = *bp++;
			(char *)sp += ROW_BYTES - 16;
		odd:
			*sp++ = *bp++;
			*sp++ = *bp++;
			*sp++ = *bp++;
			*sp++ = *bp++;
			(char *)sp += ROW_BYTES - 16;
		}
	}
}

/*
 * 0x2F786: the C part of the kv->mousevec handler MousePacketVec (ikbdvec.s)
 * and the target of Insert / ClrHome. A relative mouse packet (header bit 7)
 * adds its motion to gMouseDelta; its button bits, or those of a fake packet
 * (0x0A left down, 0x02 left up, 0x09 right down, 0x01 right up), update
 * gMouseButtons. A change posts RIGHT_DOWN / RIGHT_UP for the right button
 * or else MOUSE_DOWN / MOUSE_UP (and sets / clears MOD_BUTTON_DOWN) for the
 * left; when both change in one packet only the right one is posted.
 */
HandleMousePacket(packet)
register unsigned char *packet;
{
	register int b;			/* the new button bits */
	register int changed;
	register int what;

	b = *packet;
	if (b & 0x80) {
		/* the motion bytes are signed (a (char) cast of the unsigned byte is lost by the compiler) */
		gMouseDelta.h += ((char *)packet)[1];
		gMouseDelta.v += ((char *)packet)[2];
	} else {
		what = gMouseButtons;
		if (b & 8)
			what |= b & 1 ? BTN_RIGHT : BTN_LEFT;
		else
			what &= b & 1 ? ~BTN_RIGHT : ~BTN_LEFT;
		b = what;
	}
	b &= BTN_RIGHT | BTN_LEFT;
	if ((changed = gMouseButtons ^ b) == 0)
		return;
	gMouseButtons = b;
	if (changed & BTN_RIGHT)
		what = b & BTN_RIGHT ? RIGHT_DOWN : RIGHT_UP;
	else {
		gModifiers |= MOD_BUTTON_DOWN;
		what = MOUSE_DOWN;
		if (!(b & BTN_LEFT)) {
			gModifiers &= ~MOD_BUTTON_DOWN;
			what = MOUSE_UP;
		}
	}
	PostEvent(what, 0L);
}

/*
 * 0x2F824: the C part of the kv->joyvec handler JoyPacketVec (ikbdvec.s):
 * gJoystick = packet[2] (joystick 1: bits 0-3 the directions, bit 7 fire),
 * posted as event 14.
 */
HandleJoystickPacket(packet)
unsigned char *packet;
{
	register int state;

	gJoystick = state = packet[2];
	PostEvent(JOYSTICK_EVENT, (long)state);
}

/*
 * 0x2F840: hooks joyvec, mousevec and the keyboard handler (InstallKeyboard-
 * Handler), sets the cursor's screen and image, clears the counters and the
 * mouse state with the cursor hidden (level 1) and puts VblMouseHandler into
 * the VBL queue (Supexec).
 */
InitMouseDriver(screen, c)
Ptr screen;
Cursor *c;
{
	register KbdVecs *kv;

	kv = (KbdVecs *)Kbdvbase();
	gOldJoyVec = kv->joyvec;
	kv->joyvec = (long)JoyPacketVec;
	gOldMouseVec = kv->mousevec;
	kv->mousevec = (long)MousePacketVec;
	gKbdVecs = InstallKeyboardHandler(kv);
	gCursorScreen = screen;
	gCursor = c;
	gVblCount = 0;
	*(long *)&gMouseDelta = 0;
	*(long *)&gMousePos = 0;
	*(long *)&gCursorTopLeft = 0;
	gMouseButtons = 0;
	gJoystick = 0;
	gMouseSetPending = 0;
	gMouseKeysEnabled = 0;
	gCursorAnimate = 0;
	gCursorShielded = 0;
	gCursorAnimNext = 0;
	gCursorHideLevel = 1;
	Supexec(InstallVblHandler);
}

/*
 * 0x2F8E4 (supervisor, Supexec): puts VblMouseHandler into the first empty
 * slot of the TOS VBL queue and remembers the slot. Like the assembly's dbf
 * it looks at nvbls + 1 slots.
 */
InstallVblHandler()
{
	register long *slot;
	register int n;

	n = *(int *)NVBLS;
	slot = *(long **)VBLQUEUE;
	do {
		if (*slot == 0) {
			*slot = (long)VblMouseHandler;
			gVblSlot = slot;
			return;
		}
		slot++;
	} while (--n != -1);
}

/*
 * 0x2F908: takes VblMouseHandler out of the VBL queue, hides the cursor and
 * puts the TOS keyboard, mouse and joystick handlers back.
 */
RemoveMouseDriver()
{
	register KbdVecs *kv;

	Supexec(RemoveVblHandler);
	HideCursor();
	kv = RemoveKeyboardHandler(gKbdVecs);
	kv->joyvec = gOldJoyVec;
	kv->mousevec = gOldMouseVec;
}

/*
 * 0x2F93E (supervisor, Supexec): clears the VBL queue slot of VblMouseHandler.
 */
RemoveVblHandler()
{
	*gVblSlot = 0;
}

/*
 * 0x2F948: one more level of hiding; the first (0 -> 1) erases the cursor.
 * The level is raised before, so the VBL handler no longer draws.
 */
HideCursor()
{
	if (gCursorHideLevel++ == 0)
		RestoreUnderCursor();
}

/*
 * 0x2F966: one level of hiding less (never below 0); at 0 the cursor is
 * drawn at gMousePos. The level is stored only after the drawing, so the
 * VBL handler never draws over a half-drawn cursor.
 */
ShowCursor()
{
	register int level;
	register int x, y;

	if ((level = gCursorHideLevel - 1) < 0)
		level = 0;
	else if (level == 0) {
		x = gMousePos.h;
		y = gMousePos.v;
		SaveUnderCursor(x, y);
		DrawMouseCursor(x, y);
	}
	gCursorHideLevel = level;
}

/*
 * 0x2F9A2: -(the hide level): 0 shown, < 0 hidden.
 */
GetCursorLevel()
{
	return -gCursorHideLevel;
}

/*
 * 0x2F9AC: selects the cursor c, redrawn at once if it is shown; the two
 * hourglasses (gCursors[2] and [4]) start the VBL's animation.
 */
SetCursor(c)
Cursor *c;
{
	register int x, y;

	if (gCursorHideLevel == 0) {
		gCursorHideLevel++;
		RestoreUnderCursor();
		gCursor = c;
		x = gMousePos.h;
		y = gMousePos.v;
		SaveUnderCursor(x, y);
		DrawMouseCursor(x, y);
		gCursorHideLevel = 0;
	} else
		gCursor = c;
	gCursorAnimate = gCursor == &gCursors[CURSOR_BUSY] || gCursor == &gCursors[CURSOR_HOURGLASS];
}

/*
 * 0x2FA22: selects the cutlass gCursors[0], stops the animation and shows
 * the cursor: a hidden cursor is drawn and its level set to 0 (whatever it
 * was), a shown one redrawn unless it already is the cutlass.
 */
InitCursor()
{
	register int x, y;

	gCursorAnimate = 0;
	if (gCursorHideLevel == 0) {
		if (gCursor == &gCursors[CURSOR_ARROW])
			return;
		gCursorHideLevel++;
		RestoreUnderCursor();
	}
	gCursor = &gCursors[CURSOR_ARROW];
	x = gMousePos.h;
	y = gMousePos.v;
	SaveUnderCursor(x, y);
	DrawMouseCursor(x, y);
	gCursorHideLevel = 0;
}

/*
 * 0x2FA7C: queues *pt as the new mouse position; the VBL handler takes it
 * (without clamping).
 */
SetMousePosition(pt)
Point *pt;
{
	gMouseSetPos = *(long *)pt;
	gMouseSetPending = -1;
}

/*
 * 0x2FA8E: hides the cursor if the screen rectangle *r comes near it: the
 * cursor's chunks (32 x 20 pixels from gCursorTopLeft, x rounded down to a
 * chunk) and 16 pixels around them, edges touching counting. Nothing if the
 * cursor is hidden already. Pair it with UnshieldCursor. (The assembly takes
 * r in A0.)
 */
ShieldCursor(r)
register Rect *r;
{
	register int a, b;

	if (gCursorHideLevel != 0)
		return;
	a = gCursorTopLeft.h & -16;
	b = a + 16 + 16;
	a -= 16;
	b += 16;
	if (a < r->left)
		a = r->left;
	if (b > r->right)
		b = r->right;
	if (b < a)
		return;
	a = gCursorTopLeft.v;
	b = a + CURSOR_ROWS;
	a -= 16;
	b += 16;
	if (a < r->top)
		a = r->top;
	if (b > r->bottom)
		b = r->bottom;
	if (b < a)
		return;
	HideCursor();
	gCursorShielded = -1;
}

/*
 * 0x2FAFA: shows the cursor again if ShieldCursor hid it.
 */
UnshieldCursor()
{
	if (gCursorShielded) {
		gCursorShielded = 0;
		ShowCursor();
	}
}

#endif /* C_CODE */
