/*
 * event.c - the event queue (module 31, 0x27BA6-0x27E35).
 *
 * A Macintosh-style Event Manager: 20 queue elements linked into a ring.
 * gEventQHead is the next event to read, gEventQTail the next free element;
 * the queue is empty when they are equal.  The keyboard and mouse interrupt
 * handlers post events; the game reads them with GetNextEvent.
 */

#include <osbind.h>
#include "qdraw.h"
#include "event.h"

#define NUM_EVENTS	20
#define LEFT_BUTTON	2	/* gMouseButtons bit */


typedef struct qelem {
	struct qelem	*qLink;
	EventRecord	event;
} EventQElem;

extern Point gMousePos;		/* the mouse handler's screen position */
extern int gModifiers;
extern long gVblCount;
extern int gMouseButtons;
extern int gOriginH, gOriginV;	/* the current port's origin */

static EventQElem gEventQueue[NUM_EVENTS];

static EventQElem *gEventQHead = gEventQueue;
static EventQElem *gEventQTail = gEventQueue;
static int gSysEvtMask = 0xFFEF;	/* every event but keyUp */
int gGemdosKeyPoll = 1;			/* drain the GEMDOS key buffer while idle */

/* Links the 20 queue elements into a ring. */
InitEventQueue()
{
	register int i;

	for (i = 0; i < NUM_EVENTS - 1; i++)
		gEventQueue[i].qLink = &gEventQueue[i + 1];
	gEventQueue[NUM_EVENTS - 1].qLink = gEventQueue;
}

/* Empties the queue. */
FlushEvents()
{
	gEventQHead = gEventQTail;
}

/*
 * Appends an event with the current mouse position, modifiers and time,
 * if its type is enabled in gSysEvtMask.  A full queue loses its oldest event.
 */
PostEvent(eventNum, eventMsg)
int eventNum;
long eventMsg;
{
	register EventRecord *ev = &gEventQTail->event;

	if (1 << eventNum & gSysEvtMask) {
		if (gEventQTail->qLink == gEventQHead)
			gEventQHead = gEventQHead->qLink;
		ev->what = eventNum;
		ev->message = eventMsg;
		ev->where.h = gMousePos.h;
		ev->where.v = gMousePos.v;
		ev->modifiers = gModifiers;
		ev->when = gVblCount;
		gEventQTail = gEventQTail->qLink;
	}
}

/*
 * Removes the next event from the queue and returns 1; with an empty queue
 * it returns 0 and a null event holding the mouse position and time.
 */
GetOSEvent(theEvent)
register EventRecord *theEvent;
{
	if (gEventQHead == gEventQTail) {
		if (gGemdosKeyPoll && Cconis())
			Cnecin();
		theEvent->what = 0;
		theEvent->where.h = gMousePos.h;
		theEvent->where.v = gMousePos.v;
		theEvent->modifiers = gModifiers;
		theEvent->when = gVblCount;
		return 0;
	}
	*theEvent = gEventQHead->event;
	gEventQHead = gEventQHead->qLink;
	return 1;
}

/* Removes events until one matches eventMask; 0 if the queue runs dry. */
GetNextEvent(eventMask, theEvent)
int eventMask;
EventRecord *theEvent;
{
	register int hasEvent;

	while ((hasEvent = GetOSEvent(theEvent)) && !(1 << theEvent->what & eventMask))
		;
	return hasEvent;
}

/* Copies the first event matching eventMask without removing it. */
EventAvail(eventMask, theEvent)
int eventMask;
EventRecord *theEvent;
{
	register EventQElem *p, *tail;

	p = gEventQHead;
	tail = gEventQTail;
	while (p != tail && !(1 << p->event.what & eventMask))
		p = p->qLink;
	if (p == tail)
		return 0;
	*theEvent = p->event;
	return 1;
}

/* Non-zero while the left mouse button is down. */
Button()
{
	return gMouseButtons & LEFT_BUTTON;
}

/* The mouse position in the current port's local coordinates. */
GetMouse(mouseLoc)
Point *mouseLoc;
{
	mouseLoc->h = gMousePos.h + gOriginH;
	mouseLoc->v = gMousePos.v + gOriginV;
}

/* 1 while the button is down and no mouse-up is queued. */
StillDown()
{
	register EventQElem *p, *tail;

	p = gEventQHead;
	tail = gEventQTail;
	if (Button()) {
		while (p != tail && p->event.what != MOUSE_UP)
			p = p->qLink;
		if (p == tail)
			return 1;
	}
	return 0;
}

/*
 * Consumes a queued mouse-up (and every event before it) and returns 0;
 * otherwise returns Button().
 */
WaitMouseUp()
{
	register int down;
	register EventQElem *p, *tail;

	p = gEventQHead;
	tail = gEventQTail;
	down = Button();
	while (p != tail && p->event.what != MOUSE_UP)
		p = p->qLink;
	if (p != tail) {
		gEventQHead = p->qLink;
		return 0;
	}
	return down;
}
