/*
 * textedit.h - the one-line edit field of textedit.c (needs qdraw.h).
 * A cut-down TextEdit record, not Apple's 104-byte TERec.
 */
#ifndef TEXTEDIT_H
#define TEXTEDIT_H

typedef struct {
	Rect	viewRect;	/* +0: the field */
	Rect	selRect;	/* +8: top/bottom = the field; left = caret or
				 *     selection start x, right = selection end x */
	int	unused10[2];	/* +16: never accessed */
	int	selStart;	/* +20: selection start / caret, 0 .. teLength */
	int	selEnd;		/* +22: selection end (exclusive) */
	int	unused18[2];	/* +24: never accessed */
	long	caretTime;	/* +28: gVblCount of the next blink */
	int	caretState;	/* +32: 1 while the caret is drawn */
	int	caretMode;	/* +34: 1 insertion point, 0 selected range */
	int	teLength;	/* +36: characters in hText */
	Handle	hText;		/* +38: up to 40 characters + NUL */
} TERec;			/* 42 bytes */

typedef TERec **TEHandle;

extern TEHandle TENew();
extern Handle TEGetText();

#endif
