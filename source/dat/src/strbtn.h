/*
 * strbtn.h - the push buttons of strbtn.c (needs qdraw.h).
 *
 * Only the dialog modules include it: the type name Button would hide
 * event.c's function Button() (is the mouse button down?).
 */
#ifndef STRBTN_H
#define STRBTN_H

/* Button.flags */
#define BTN_DEFAULT	1	/* drawn with a double frame */
#define BTN_DIMMED	2
#define BTN_HIDDEN	4

#define NO_BUTTON	(-1)	/* FindAndTrackButton: no button chosen */

typedef struct {
	Rect	rect;		/* +0 */
	int	id;		/* +8: FindAndTrackButton's result */
	int	flags;		/* +10: BTN_... */
	char	title[20];	/* +12: centred C string */
} Button;			/* 32 bytes */

#endif
