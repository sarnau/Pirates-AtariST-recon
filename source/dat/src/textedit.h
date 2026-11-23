/*
 * textedit.h - the one-line edit field of textedit.c (needs qdraw.h).
 */

typedef struct {
	Rect	viewRect;	/* +0:  the field */
	Rect	selRect;	/* +8:  top/bottom = the field; left = caret or selection start x,
				 *      right = selection end x */
	int	unused10[2];	/* +16 */
	int	selStart;	/* +20 */
	int	selEnd;		/* +22 */
	int	unused18[2];	/* +24 */
	long	caretTime;	/* +28: gVblCount of the next blink */
	int	caretState;	/* +32: 1 while the caret is drawn */
	int	caretMode;	/* +34: 1 insertion point, 0 selected range */
	int	teLength;	/* +36 */
	Handle	hText;		/* +38: MAX_TEXT + 1 bytes */
} TERec;			/* 42 bytes */

typedef TERec **TEHandle;

extern TEHandle TENew();
extern Handle TEGetText();
