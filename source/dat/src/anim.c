/*
 * anim.c - the scene animations (module 25, 0x234DA-0x23A25).
 *
 * Each animation group runs a little script of frame letters, repeat
 * counts, random alternatives "(a|b:3|c)" and scroll commands; AnimateScenes()
 * steps the running groups from the wait loops.
 */
#include <ctype.h>
#include "pirates.h"

#define ANIM_STEP	256	/* AnimGroup.accum: one script step */

static long gAnimLastTick = 0;	/* gVblCount at the last step */

/*
 * Steps the scene animations, at most every 6th VBL: each running group
 * advances by its speed and runs one script step per 256.
 */
AnimateScenes()
{
	register int i;
	register AnimGroup *group;

	if (gAnimsRunning && gAnimLastTick + 5 < gVblCount) {
		for (i = 0, group = gAnimGroups; i < gAnimGroupCount; i++, group++) {
			if (group->running == 1 && (group->accum += group->speed) > ANIM_STEP - 1) {
				group->accum -= ANIM_STEP;
				RunAnimScript(group);
			}
		}
		gAnimLastTick = gVblCount;
	}
}

/*
 * One step of group's script, up to the next frame drawn:
 *   N	 repeat the next command N times
 *   a-z draw frame (letter & 31) - 1 and end the step
 *   (	 pick one of the '|'-separated alternatives at random; ":N" gives
 *	 an alternative the weight N
 *   | ) end of the alternative (repeats the group while its count runs)
 *   > < scroll the image right / left, _ ^ down / up (one pixel, wrapping)
 *   NUL start again
 */
RunAnimScript(group)
register AnimGroup *group;
{
	char c;
	int total;
	char drawn;
	register int pos, n, scan, level;
	register unsigned char *script;

	level = group->level;
	drawn = 0;
	script = group->script;
	if (group->repeat[level]) {
		pos = group->pos[level];
		group->repeat[level]--;
	} else
		pos = group->pos[level] + 1;
	while (!drawn) {
		c = script[pos++];
		if (isdigit(c)) {
			n = c - '0';
			while (isdigit(script[pos]))
				n = n * 10 + script[pos++] - '0';
			group->repeat[level] = n - 1;
		} else if (isalpha(c)) {
			DrawAnimFrame(group, (c & 31) - 1);
			group->pos[level] = pos - 1;
			drawn = 1;
		} else switch (c) {
		case ':':
			while (isdigit(script[pos]))
				pos++;
			break;
		case '>':
			if (--group->scrollH == -1)
				group->scrollH = group->width - 1;
			break;
		case '<':
			if (++group->scrollH == group->width)
				group->scrollH = 0;
			break;
		case '_':
			if (--group->scrollV == -1)
				group->scrollV = group->height - 1;
			break;
		case '^':
			if (++group->scrollV == group->height)
				group->scrollV = 0;
			break;
		case '(':
			group->pos[level++] = pos - 1;
			total = 1;
			for (scan = pos; script[scan] != ')'; ) {
				c = script[scan++];
				switch (c) {
				case '|':
					total++;
					break;
				case '(':
					scan = SkipAnimParens(script, scan);
					break;
				case ':':
					n = 0;
					while (isdigit(script[scan]))
						n = n * 10 + script[scan++] - '0';
					total += n - 1;
					break;
				}
			}
			total = RANDOM(total);
			for (scan = pos; total > 0; ) {
				c = script[scan++];
				switch (c) {
				case '|':
					total--;
					break;
				case '(':
					scan = SkipAnimParens(script, scan);
					break;
				case ':':
					n = 0;
					while (isdigit(script[scan]))
						n = n * 10 + script[scan++] - '0';
					total -= n - 1;
					break;
				}
			}
			pos = scan;
			break;
		case ')':
		case '|':
			level--;
			if (group->repeat[level] == 0)
				pos = SkipAnimParens(script, group->pos[level] + 1);
			else {
				group->repeat[level]--;
				pos = group->pos[level];
			}
			break;
		case 0:
			level = 0;
			group->pos[0] = 0;
			group->repeat[0] = 0;
			pos = 0;
			break;
		}
	}
	group->level = level;
}

/*
 * Draws frame of group at its box. A scrolled frame is shown rotated with
 * wrap-around, in four pieces.
 */
DrawAnimFrame(group, frame)
register AnimGroup *group;
int frame;
{
	BitMap *src;
	GrafPort *dst;
	int dstH, dstV;

	src = gAnimFrames[group->firstFrame + frame];
	dst = gThePort;
	dstH = gScenePosH + group->x;
	dstV = gScenePosV + group->y;
	if (group->scrollH == 0 && group->scrollV == 0)
		CopyBits(src, 0, 0, &dst->portBits, dstH, dstV, group->width, group->height);
	else {
		CopyBits(src, 0, 0, &dst->portBits,
		    dstH + group->width - group->scrollH,
		    dstV + group->height - group->scrollV,
		    group->scrollH, group->scrollV);
		CopyBits(src, group->scrollH, 0, &dst->portBits, dstH,
		    dstV + group->height - group->scrollV,
		    group->width - group->scrollH, group->scrollV);
		CopyBits(src, 0, group->scrollV, &dst->portBits,
		    dstH + group->width - group->scrollH, dstV,
		    group->scrollH, group->height - group->scrollV);
		CopyBits(src, group->scrollH, group->scrollV, &dst->portBits, dstH, dstV,
		    group->width - group->scrollH, group->height - group->scrollV);
	}
}

/* Returns the index after the ')' that matches the '(' before pos. */
SkipAnimParens(script, pos)
register unsigned char *script;
register int pos;
{
	register int depth;

	depth = 1;
	do {
		if (script[pos] == '(')
			depth++;
		else if (script[pos] == ')')
			depth--;
		pos++;
	} while (depth > 0);
	return pos;
}
