/*
 * event.h - the Macintosh-style event record of event.c (needs qdraw.h).
 */
#ifndef EVENT_H
#define EVENT_H

/* EventRecord.what; bit n of an event mask selects code n */
#define NULL_EVENT	0
#define MOUSE_DOWN	1
#define MOUSE_UP	2
#define KEY_DOWN	3
#define KEY_UP		4
#define RIGHT_DOWN	12	/* the right mouse button (posted by ikbd.s, or ikbd.c with C_CODE) */
#define RIGHT_UP	13

#define EVERY_EVENT	0xFFFF	/* event mask: all events */

#define CHAR_CODE_MASK	0xFF	/* EventRecord.message of a key: the character */

/* EventRecord.modifiers (gModifiers) */
#define MOD_BUTTON_DOWN	0x0080
#define MOD_CONTROL	0x0100
#define MOD_SHIFT	0x0200
#define MOD_CAPS_LOCK	0x0400
#define MOD_ALTERNATE	0x0800

typedef struct {
	int	what;		/* +0: event code */
	long	message;	/* +2: keys: the character in the low byte */
	unsigned long when;	/* +6: gVblCount when posted */
	Point	where;		/* +10: mouse position (screen coordinates) */
	int	modifiers;	/* +14: gModifiers when posted */
} EventRecord;			/* 16 bytes */

extern EventRecord gEvent;	/* the event the game loops read into */
extern unsigned long gVblCount;	/* vertical blanks since start-up */

#endif
