/*
 * event.h - the event record of event.c (needs qdraw.h).
 */

/* EventRecord.what */
#define NULL_EVENT	0
#define MOUSE_DOWN	1
#define MOUSE_UP	2
#define KEY_DOWN	3
#define KEY_UP		4

#define EVERY_EVENT	0xFFFF

/* EventRecord.modifiers */
#define CONTROL_KEY	0x0100
#define SHIFT_KEY	0x0200
#define ALTERNATE_KEY	0x0800

typedef struct {
	int	what;		/* event type */
	long	message;	/* keys: the character in the low byte */
	long	when;		/* gVblCount when posted */
	Point	where;		/* mouse position (screen coordinates) */
	int	modifiers;	/* gModifiers */
} EventRecord;
