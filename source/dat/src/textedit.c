/*
 * textedit.c - a one-line TextEdit field (module 29, 0x26884-0x26F0F).
 *
 * A cut-down Macintosh TextEdit that keeps the Mac call names, for a single
 * line of at most 40 characters: the captain's name (AskFamilyName) and
 * the name of a saved game (SaveFileSelector).  The callers cap the length.
 */
#include <ctype.h>
#include "qdraw.h"
#include "textedit.h"

#define MAX_TEXT	40	/* characters a field holds */
#define BLINK_VBLS	30	/* caret blink period */
#define TEXT_COLOR	9
#define BACKSPACE	8


extern GrafPort *gThePort;
extern long gVblCount;

extern Handle NewHandle();
extern HLock(), DisposeHandle();
extern MoveTo(), LineTo(), InvertRect(), FillRectColor();
extern DrawText(), CharWidth(), TextWidth();
extern char *strncpy();

/* Erases the caret line at selRect.left in the background colour. */
TEHideCaret(te)
register TERec *te;
{
	int oldColor;

	oldColor = gThePort->fgColor;
	gThePort->fgColor = gThePort->bkColor;
	MoveTo(te->selRect.left, te->viewRect.top);
	LineTo(te->selRect.left, te->viewRect.bottom);
	gThePort->fgColor = oldColor;
	te->caretState = 0;
}

/* Draws the caret line at selRect.left. */
TEShowCaret(te)
register TERec *te;
{
	int oldColor;

	oldColor = gThePort->fgColor;
	gThePort->fgColor = TEXT_COLOR;
	MoveTo(te->selRect.left, te->viewRect.top);
	LineTo(te->selRect.left, te->viewRect.bottom);
	gThePort->fgColor = oldColor;
	te->caretState = 1;
}

/* Shows the caret, or inverts the selected range. */
TEShowSelection(te)
register TERec *te;
{
	if (te->caretMode)
		TEShowCaret(te);
	else
		InvertRect(&te->selRect);
}

/* Hides the caret, or inverts the selected range back. */
TEHideSelection(te)
register TERec *te;
{
	if (te->caretMode)
		TEHideCaret(te);
	else
		InvertRect(&te->selRect);
}

/*
 * Works out selRect from selStart and selEnd.  A selection that runs past
 * the last character extends to the right edge of the field.
 */
TECalcSelection(te)
register TERec *te;
{
	te->selRect.right = te->selRect.left =
	    TextWidth(*te->hText, 0, te->selStart) + te->viewRect.left - 1;
	te->caretMode = 1;
	if (te->selStart != te->selEnd) {
		te->caretMode = 0;
		if (te->teLength + 1 == te->selEnd)
			te->selRect.right = te->viewRect.right;
		else
			te->selRect.right += TextWidth(*te->hText, te->selStart,
			    te->selEnd - te->selStart);
	}
}

/* A new, empty field in rect, with its record and text locked. */
TEHandle
TENew(rect)
Rect *rect;
{
	TEHandle hTE;
	register TERec *te;

	hTE = (TEHandle)NewHandle((long)sizeof(TERec));
	HLock(hTE);
	te = *hTE;
	te->viewRect = *rect;
	te->selRect.top = te->viewRect.top;
	te->selRect.bottom = te->viewRect.bottom;
	te->selStart = te->selEnd = te->caretState = te->teLength = 0;
	te->hText = NewHandle((long)(MAX_TEXT + 1));
	HLock(te->hText);
	te->caretTime = gVblCount;
	return hTE;
}

/* Replaces the text with the first length (at most 40) characters of text. */
TESetText(text, length, hTE)
char *text;
long length;
TEHandle hTE;
{
	register TERec *te;
	int n;

	te = *hTE;
	n = length < MAX_TEXT ? (int)length : MAX_TEXT;
	strncpy(*te->hText, text, n);
	te->teLength = te->selStart = te->selEnd = n;
	TECalcSelection(te);
}

/* Draws the whole text.  rUpdate is not used. */
TEUpdate(rUpdate, hTE)
Rect *rUpdate;
TEHandle hTE;
{
	register TERec *te;

	te = *hTE;
	MoveTo(te->viewRect.left, te->viewRect.bottom - 1);
	DrawText(gThePort, *te->hText, te->teLength);
}

TEActivate(hTE)
TEHandle hTE;
{
	TEShowSelection(*hTE);
}

/* Selects selStart .. selEnd; selEnd is cut to one past the last character. */
TESetSelect(selStart, selEnd, hTE)
int selStart, selEnd;
TEHandle hTE;
{
	register TERec *te;

	te = *hTE;
	te->selStart = selStart;
	te->selEnd = te->teLength + 1 < selEnd ? te->teLength + 1 : selEnd;
	TECalcSelection(te);
}

/* Blinks the caret every 30 VBLs. */
TEIdle(hTE)
TEHandle hTE;
{
	register TERec *te;
	unsigned long now;

	te = *hTE;
	if (te->caretMode && (now = gVblCount) >= te->caretTime) {
		if (te->caretState)
			TEHideCaret(te);
		else
			TEShowCaret(te);
		te->caretTime = now + BLINK_VBLS;
	}
}

/* Removes the characters selStart .. selEnd - 1. */
TEDeleteSelection(te)
register TERec *te;
{
	register int count, n;
	register char *dst, *src;

	count = te->selEnd - te->selStart;
	n = te->teLength - te->selEnd;
	dst = *te->hText + te->selStart;
	src = dst + count;
	te->teLength -= count;
	while (n--)
		*dst++ = *src++;
}

/*
 * Inserts ch at the caret, or replaces the selected range by ch.
 */
TEInsertChar(ch, te)
int ch;
register TERec *te;
{
	register int count, n;
	register char *dst, *src;

	count = te->selEnd - te->selStart;
	n = te->teLength - te->selEnd;
	if (count--) {
		dst = *te->hText + te->selStart;
		*dst++ = ch;
		if (count) {
			src = dst + count;
			while (n--)
				*dst++ = *src++;
			te->teLength -= count;
		}
	} else {
		dst = *te->hText + te->teLength;
		src = dst - 1;
		while (n--)
			*dst-- = *src--;
		*dst = ch;
		te->teLength++;
	}
}

/* Clears the field from the caret to its right edge. */
TEEraseFromCaret(te)
register TERec *te;
{
	Rect area;

	area = te->viewRect;
	area.left = te->selRect.left;
	FillRectColor(&area, gThePort->bkColor);
}

/* Draws the text from the caret on. */
TEDrawFromCaret(te)
register TERec *te;
{
	MoveTo(te->selRect.left + 1, te->viewRect.bottom - 1);
	DrawText(gThePort, *te->hText + te->selStart, te->teLength - te->selStart);
}

/*
 * Handles a key: letters, digits, '_' and ' ' are inserted, backspace
 * deletes.  Leaves 1 in D0 when the key was taken (there is no return
 * statement: the callers read the caretMode store's register).
 */
TEKey(key, hTE)
register int key;
TEHandle hTE;
{
	register TERec *te;

	te = *hTE;
	if (isalnum(key) || key == BACKSPACE || key == '_' || key == ' ') {
		te->selEnd = te->selEnd < te->teLength ? te->selEnd : te->teLength;
		if (key == BACKSPACE) {
			if (te->caretMode && te->selStart)
				te->selStart--;
			TEDeleteSelection(te);
			te->selEnd = te->selStart;
			TECalcSelection(te);
			TEEraseFromCaret(te);
			TEDrawFromCaret(te);
		} else {
			TEInsertChar(key, te);
			te->selEnd = te->selStart + 1;
			TECalcSelection(te);
			TEEraseFromCaret(te);
			TEDrawFromCaret(te);
			te->selStart = te->selEnd;
			te->selRect.left = te->selRect.right;
		}
		TEShowCaret(te);
		te->caretMode = 1;
	}
}

/* The character index under the screen column x. */
TEPixelToChar(x, te)
register int x;
register TERec *te;
{
	register char *p;
	register int pos, i, len;

	p = *te->hText;
	pos = CharWidth(*p++) + te->viewRect.left - 3;
	for (i = 0, len = te->teLength; i < len && pos <= x; i++)
		pos += CharWidth(*p++);
	return i;
}

/* Puts the caret under the click.  extend is not used. */
TEClick(pt, extend, hTE)
Point pt;
int extend;
TEHandle hTE;
{
	register TERec *te;

	te = *hTE;
	if (te->teLength) {
		TEHideSelection(te);
		te->selStart = te->selEnd = TEPixelToChar(pt.h, te);
		TECalcSelection(te);
		TEShowCaret(te);
	}
}

Handle
TEGetText(hTE)
TEHandle hTE;
{
	return (*hTE)->hText;
}

TEDeactivate(hTE)
TEHandle hTE;
{
	TEHideSelection(*hTE);
}

TEDispose(hTE)
TEHandle hTE;
{
	DisposeHandle((*hTE)->hText);
	DisposeHandle(hTE);
}
