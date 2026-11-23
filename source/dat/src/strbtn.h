/*
 * strbtn.h - the push buttons of strbtn.c (needs qdraw.h).
 */

/* Button.flags */
#define BTN_DEFAULT	1	/* drawn with a double frame */
#define BTN_DIMMED	2
#define BTN_HIDDEN	4

typedef struct {
	Rect	rect;		/* +0 */
	int	id;		/* +8: FindAndTrackButton's result */
	int	flags;		/* +10 */
	char	title[20];	/* +12 */
} Button;			/* 32 bytes */
