/* the test's renames of blit.c's functions (the check build generates its own cchk.h) */
#ifdef CCODE_FILE
#define DissolveCopy	cDissolveCopy
#define DrawMaskedBitmap	cDrawMaskedBmp
#define ReplaceColorInRect	cReplaceColor
#define CopyScreen	cCopyScreen
#define FillScreenColor	cFillScreen
#endif
