/*
 * memory.c - a Macintosh-style Memory Manager (module 35, 0x28D88-0x298BD).
 *
 * One heap, Malloc()ed at start-up.  Every block starts with an 8-byte
 * header: sizeFlags holds the block length (header included) in its low 24
 * bits and the flags in its top byte; master is the handle of a handle block.
 * A free block has a zero flags byte.  The block at gHeap->end is a 12-byte
 * sentinel.
 *
 * Flags byte of a block:	0x80 handle block, 0x40 pointer block,
 *				low nibble = pad bytes after the data.
 * Flags byte of a master pointer (the high byte of *h): MP_LOCKED,
 *				MP_PURGEABLE, MP_RESOURCE (qdraw.h).
 */
#include <osbind.h>
#include "qdraw.h"

typedef unsigned long Size;

typedef struct {
	Size	sizeFlags;	/* flags << 24 | length */
	Handle	master;		/* handle blocks: the master pointer's address */
} HeapBlock;

typedef struct {
	HeapBlock	*end;	/* the sentinel block */
	HeapBlock	first;	/* the first block of the heap */
} Heap;

#define SIZE_MASK	0xFFFFFFL
#define HANDLE_BLOCK	0x80
#define PTR_BLOCK	0x40
#define MOVED_BLOCK	0x40	/* marks a block being moved by ResizeHeapBlock */
#define PAD_MASK	0x0F
#define BLOCK_KIND	0xF0	/* the flags without the pad count */
#define MIN_SPLIT	12	/* smallest free block worth splitting off */
#define SENTINEL	12	/* bytes of the block at gHeap->end */
#define MASTERS		64	/* master pointers per MoreMasters block */
#define RESERVE		10000L	/* memory left to GEMDOS */

#define FLAGS(b)	(*(unsigned char *)(b))		/* flags byte of a block */
#define HFLAGS(h)	(*(unsigned char *)(h))		/* flags byte of a master pointer */
#define ADVANCE(b, n)	((char *)(b) += (n))	/* b moves n bytes on */
#define NEXTBLOCK(b)	ADVANCE(b, (b)->sizeFlags & SIZE_MASK)

extern int gMemSizeClass;	/* MEM_... */

/* gMemSizeClass: the free memory at start-up */
#define MEM_SMALL	0	/* below 512 KB */
#define MEM_MEDIUM	1	/* below 1 MB */
#define MEM_LARGE	2
extern BlockMove();

static Heap *gHeap;
static char *gMasterBlocks;	/* chain of MoreMasters blocks */
static Handle gFreeMasters;	/* chain of unused master pointers */

Size MergeFreeBlocks(), CompactHeap();
HeapBlock *FindFreeBlock();
Ptr AllocHeapBlock(), NewPtr();
Size GetHandleSize();

/* b absorbs the free blocks that follow it; returns its new length. */
Size
MergeFreeBlocks(b)
register HeapBlock *b;
{
	register Size size, n;
	register HeapBlock *next, *end;

	end = gHeap->end;
	size = b->sizeFlags;
	for (next = (HeapBlock *)((char *)b + size); next < end && !FLAGS(next); ADVANCE(next, n)) {
		n = next->sizeFlags;
		size += n;
	}
	b->sizeFlags = size;
	return size;
}

/*
 * First fit for size bytes of data.  The rest of the block is split off
 * when it is at least 12 bytes long; otherwise it becomes padding.
 * Returns the block with its pad count in the flags byte, or NULL.
 */
HeapBlock *
FindFreeBlock(size)
register Size size;
{
	register Size need, len;
	register HeapBlock *b, *end, *rest;
	unsigned char pad;

	b = &gHeap->first;
	end = gHeap->end;
	pad = size & 1;
	need = size + pad + sizeof(HeapBlock);
	for (; b < end; NEXTBLOCK(b))
		if (!FLAGS(b) && MergeFreeBlocks(b) >= need)
			break;
	if (b >= end)
		return 0;
	len = b->sizeFlags;
	size = len - need;
	if (size < MIN_SPLIT)
		pad += size;
	else {
		len -= size;
		rest = (HeapBlock *)((char *)b + len);
		b->sizeFlags = len;
		FLAGS(rest) = 0;
		rest->sizeFlags = size;
	}
	FLAGS(b) = pad;
	return b;
}

/* Marks b free and merges it with the free blocks after it. */
FreeBlock(b)
register HeapBlock *b;
{
	FLAGS(b) = 0;
	MergeFreeBlocks(b);
}

/* An unused master pointer (MoreMasters when there is none), or NULL. */
Handle
NewMasterPointer()
{
	Handle h;

	if (!(h = gFreeMasters)) {
		MoreMasters();
		h = gFreeMasters;
	}
	if (h)
		gFreeMasters = (Handle)*h;
	return h;
}

/*
 * A handle block of size bytes for master, compacting and then purging the
 * heap if need be.  Returns the data pointer, or NULL.
 */
Ptr
AllocHeapBlock(size, master)
register Size size;
Handle master;
{
	register HeapBlock *b;

	if (!(b = FindFreeBlock(size))) {
		if (CompactHeap(size) < size || !size) {
			PurgeHeap(size);
			CompactHeap(size);
		}
		b = FindFreeBlock(size);
	}
	if (b) {
		FLAGS(b) |= HANDLE_BLOCK;
		b->master = master;
		b++;
	}
	return (Ptr)b;
}

/*
 * Gives block b a data size of size bytes: in place when it shrinks or the
 * next block is free and big enough, else by moving it.  Returns the data
 * pointer, or NULL.
 */
Ptr
ResizeHeapBlock(b, size)
register HeapBlock *b;
Size size;
{
	register Size len, need, freeSize;
	register HeapBlock *other;
	int nextFree;
	unsigned char pad;
	unsigned char oldFlags;

	pad = size & 1;
	oldFlags = FLAGS(b) & BLOCK_KIND;
	len = b->sizeFlags & SIZE_MASK;
	need = size + pad + sizeof(HeapBlock);
	other = (HeapBlock *)((char *)b + len);
	if (nextFree = !FLAGS(other) && other < gHeap->end)
		freeSize = MergeFreeBlocks(other);
	if (need <= len) {
		len -= need;
		if (len < MIN_SPLIT && !nextFree) {
			pad += len;
			goto done;
		}
		if (nextFree)
			len += freeSize;
split:
		other = (HeapBlock *)((char *)b + need);
		FLAGS(other) = 0;
		other->sizeFlags = len;
setsize:
		b->sizeFlags = need;
	} else if (nextFree && len + freeSize >= need) {
		len = len + freeSize - need;
		if (len >= MIN_SPLIT)
			goto split;
		pad += len;
		need += len;
		goto setsize;
	} else {
		FLAGS(b) = MOVED_BLOCK;
		other = (HeapBlock *)AllocHeapBlock(size, b->master);
		if (other) {
			BlockMove(b + 1, other, len - sizeof(HeapBlock));
			FreeBlock(b);
			other--;
			pad = FLAGS(other) & PAD_MASK;
		}
		b = other;
	}
done:
	if (b) {
		FLAGS(b) = oldFlags | pad;
		b++;
	}
	return (Ptr)b;
}

/*
 * Slides unlocked handle blocks down over the free space, updating their
 * master pointers, until a free block of needed bytes exists.  Returns the
 * data size of the largest free block seen.
 */
Size
CompactHeap(needed)
Size needed;
{
	register Size n, len, want, largest;
	register char flags;
	register HeapBlock *b, *next, *end;

	end = gHeap->end;
	want = needed + 9 & 0xFFFFFEL;
	b = &gHeap->first;
	if (!FLAGS(b))
		largest = n = MergeFreeBlocks(b);
	else {
		largest = sizeof(HeapBlock);
		n = 0;
	}
	while (n < want && b < end) {
		if (!FLAGS(b)) {
			n = MergeFreeBlocks(b);
			next = (HeapBlock *)((char *)b + n);
			if (FLAGS(next) & HANDLE_BLOCK && !(HFLAGS(next->master) & MP_LOCKED)) {
				len = next->sizeFlags & SIZE_MASK;
				BlockMove(next, b, len);
				flags = HFLAGS(b->master);
				*b->master = (Ptr)(b + 1);
				HFLAGS(b->master) = flags;
				ADVANCE(b, len);
				FLAGS(b) = 0;
				b->sizeFlags = n;
				n = MergeFreeBlocks(b);
			} else
				b = next;
			if (n > largest)
				largest = n;
		} else
			NEXTBLOCK(b);
	}
	return largest - sizeof(HeapBlock);
}

/*
 * Empties unlocked purgeable handles (their master pointers become NULL)
 * until a free block of needed bytes exists.
 */
PurgeHeap(needed)
Size needed;
{
	register Size n, want;
	register HeapBlock *b, *next, *end;

	end = gHeap->end;
	want = needed + 9 & 0xFFFFFEL;
	b = &gHeap->first;
	if (!FLAGS(b))
		n = MergeFreeBlocks(b);
	else
		n = 0;
	while (n < want && b < end) {
		if (!FLAGS(b)) {
			n = MergeFreeBlocks(b);
			next = (HeapBlock *)((char *)b + n);
			if (FLAGS(next) & HANDLE_BLOCK && !(HFLAGS(next->master) & MP_LOCKED)
			    && HFLAGS(next->master) & MP_PURGEABLE) {
				*next->master = 0;
				FLAGS(next) = 0;
				n = MergeFreeBlocks(b);
			} else
				b = next;
		} else if (FLAGS(b) & HANDLE_BLOCK && !(HFLAGS(b->master) & MP_LOCKED)
		    && HFLAGS(b->master) & MP_PURGEABLE) {
			*b->master = 0;
			FLAGS(b) = 0;
			n = MergeFreeBlocks(b);
		} else
			NEXTBLOCK(b);
	}
}

/*
 * Compacts the heap, and purges it as well when that is not enough.  There
 * is no return statement: D0 holds needed when the first compaction was
 * enough, else CompactHeap's result.
 */
MaxMem(needed)
register Size needed;
{
	if (CompactHeap(needed) < needed || !needed) {
		PurgeHeap(needed);
		CompactHeap(needed);
	}
}

/* Allocates 64 master pointers: the first links the blocks, 63 go free. */
MoreMasters()
{
	register int i;
	register Ptr *p;

	p = (Ptr *)NewPtr((long)(MASTERS * sizeof(Ptr)));
	if (p) {
		for (i = 1; i < MASTERS - 1; i++)
			p[i] = (Ptr)&p[i + 1];
		p[MASTERS - 1] = (Ptr)gFreeMasters;
		gFreeMasters = &p[1];
		*p = gMasterBlocks;
		gMasterBlocks = (Ptr)p;
	}
}

/* A new handle of byteCount bytes. */
Handle
NewHandle(byteCount)
Size byteCount;
{
	register Handle master;

	if (master = NewMasterPointer())
		*master = AllocHeapBlock(byteCount, master);
	return master;
}

/* Frees h's block and returns its master pointer to the free chain. */
DisposeHandle(h)
Handle h;
{
	if (h) {
		if (*h) {
			HFLAGS(h) = 0;
			FreeBlock((HeapBlock *)(*h - sizeof(HeapBlock)));
		}
		*h = (Ptr)gFreeMasters;
		gFreeMasters = h;
	}
}

/* The data size of h's block: 0 for a nil or purged handle. */
Size
GetHandleSize(h)
register Handle h;
{
	register HeapBlock *b;

	if (h && *h) {
		b = (HeapBlock *)(*h - sizeof(HeapBlock));
		b = (HeapBlock *)((long)b & SIZE_MASK);
		return (b->sizeFlags & SIZE_MASK) - (FLAGS(b) & PAD_MASK) - sizeof(HeapBlock);
	}
	return 0L;
}

/* Resizes h's block, keeping the master pointer's flags. */
SetHandleSize(h, newSize)
Handle h;
Size newSize;
{
	char flags;

	if (h && *h) {
		flags = HFLAGS(h);
		HFLAGS(h) = 0;
		*h = ResizeHeapBlock((HeapBlock *)(*h - sizeof(HeapBlock)), newSize);
		HFLAGS(h) = flags;
	}
}

/* Gives h a new, empty block of byteCount bytes. */
ReallocHandle(h, byteCount)
Handle h;
Size byteCount;
{
	if (*h)
		EmptyHandle(h);
	*h = AllocHeapBlock(byteCount, h);
}

/* Frees h's block; the master pointer stays allocated and becomes NULL. */
EmptyHandle(h)
register Handle h;
{
	if (h && *h) {
		HFLAGS(h) = 0;
		FreeBlock((HeapBlock *)(*h - sizeof(HeapBlock)));
		*h = 0;
	}
}

/*
 * Moves an unlocked handle's block up the heap: first slides the unlocked
 * handle blocks above it down over the free space, then moves the block into
 * the free space that gathered above them (before HLock of a resource).
 */
MaybeMoveHHi(h)
Handle h;
{
	register Size size, len, n;
	register unsigned char pad;
	register HeapBlock *next, *b, *end;
	char flags;

	if (HFLAGS(h) & MP_LOCKED)
		return;
	end = gHeap->end;
	b = (HeapBlock *)(*h - sizeof(HeapBlock));
	b = (HeapBlock *)((long)b & SIZE_MASK);
	do {
		NEXTBLOCK(b);
		for (;;) {
			if (b >= end)
				goto moved;
			if (FLAGS(b))
				break;
			n = MergeFreeBlocks(b);
			next = (HeapBlock *)((char *)b + n);
			if (next >= end || !(FLAGS(next) & HANDLE_BLOCK) || HFLAGS(next->master) & MP_LOCKED)
				goto moved;
			len = next->sizeFlags & SIZE_MASK;
			BlockMove(next, b, len);
			flags = HFLAGS(b->master);
			*b->master = (Ptr)(b + 1);
			HFLAGS(b->master) = flags;
			ADVANCE(b, len);
			FLAGS(b) = 0;
			b->sizeFlags = n;
		}
	} while (FLAGS(b) & HANDLE_BLOCK && !(HFLAGS(b->master) & MP_LOCKED));
moved:
	size = GetHandleSize(h);
	pad = size & 1;
	len = size + pad + sizeof(HeapBlock);
	if (b < end && !FLAGS(b) && MergeFreeBlocks(b) >= len) {
		flags = HFLAGS(h);
		HFLAGS(h) = 0;
		next = (HeapBlock *)(*h - sizeof(HeapBlock));
		n = b->sizeFlags - len;
		if (n < MIN_SPLIT) {
			pad += n;
			size = len + n;
		} else {
			b->sizeFlags = n;
			ADVANCE(b, n);
			size = len;
		}
		BlockMove(next + 1, b + 1, len - sizeof(HeapBlock));
		b->sizeFlags = size;
		FLAGS(b) = FLAGS(next) & BLOCK_KIND;
		FLAGS(b) |= pad;
		b->master = h;
		FreeBlock(next);
		*h = (Ptr)(b + 1);
		HFLAGS(h) = flags;
	}
}

HLock(h)
register Handle h;
{
	if (h && *h)
		HFLAGS(h) |= MP_LOCKED;
}

HUnlock(h)
register Handle h;
{
	if (h && *h)
		HFLAGS(h) &= ~MP_LOCKED;
}

HPurge(h)
register Handle h;
{
	if (h && *h)
		HFLAGS(h) |= MP_PURGEABLE;
}

HNoPurge(h)
register Handle h;
{
	if (h && *h)
		HFLAGS(h) &= ~MP_PURGEABLE;
}

HSetRBit(h)
register Handle h;
{
	HFLAGS(h) |= MP_RESOURCE;
}

HClrRBit(h)
register Handle h;
{
	HFLAGS(h) &= ~MP_RESOURCE;
}

/* A non-relocatable block of size bytes, or NULL. */
Ptr
NewPtr(size)
register Size size;
{
	register HeapBlock *b;

	MaxMem(size);
	if (b = FindFreeBlock(size)) {
		FLAGS(b) |= PTR_BLOCK;
		b++;
	}
	return (Ptr)b;
}

DisposePtr(p)
Ptr p;
{
	FreeBlock((HeapBlock *)(p - sizeof(HeapBlock)));
}

/* The data size of p's block. */
Size
GetPtrSize(p)
Ptr p;
{
	register HeapBlock *b;

	if (p) {
		b = (HeapBlock *)(p - sizeof(HeapBlock));
		return (b->sizeFlags & SIZE_MASK) - (FLAGS(b) & PAD_MASK) - sizeof(HeapBlock);
	}
	return 0L;
}

/* Replaces *theHndl by a copy of itself. */
HandToHand(theHndl)
Handle *theHndl;
{
	Size size;
	Handle newH;

	size = GetHandleSize(*theHndl);
	if (newH = NewHandle(size)) {
		BlockMove(**theHndl, *newH, size);
		*theHndl = newH;
	}
}

/* *dstHndl = a new handle holding a copy of size bytes at srcPtr. */
PtrToHand(srcPtr, dstHndl, size)
Ptr srcPtr;
Handle *dstHndl;
Size size;
{
	if (*dstHndl = NewHandle(size))
		BlockMove(srcPtr, **dstHndl, size);
}

/* Appends size bytes at p to h. */
PtrAndHand(p, h, size)
Ptr p;
Handle h;
Size size;
{
	Size oldSize;

	oldSize = GetHandleSize(h);
	SetHandleSize(h, size + oldSize);
	BlockMove(p, *h + oldSize, size);
}

/* Appends the contents of aHndl to bHndl. */
HandAndHand(aHndl, bHndl)
Handle aHndl, bHndl;
{
	Size aSize, bSize;

	aSize = GetHandleSize(aHndl);
	bSize = GetHandleSize(bHndl);
	SetHandleSize(bHndl, aSize + bSize);
	BlockMove(*aHndl, *bHndl + bSize, aSize);
}

/*
 * Takes all free memory but 10000 bytes for the heap and creates the first
 * master pointers.  gMemSizeClass records how much there was.
 */
InitMemoryManager()
{
	long size;

	size = Malloc(-1L);
	size -= RESERVE;
	size &= 0xFFFFFEL;
	if (size >= 1024000L)
		gMemSizeClass = MEM_LARGE;
	else if (size >= 512000L)
		gMemSizeClass = MEM_MEDIUM;
	else
		gMemSizeClass = MEM_SMALL;
	gHeap = (Heap *)Malloc(size);
	gHeap->end = (HeapBlock *)((char *)gHeap + size - SENTINEL);
	FLAGS(gHeap->end) = 0;
	gHeap->end->sizeFlags = SENTINEL;
	FLAGS(&gHeap->first) = 0;
	gHeap->first.sizeFlags = size - SENTINEL - ((char *)&gHeap->first - (char *)gHeap);
	MoreMasters();
}

/* Returns the heap to GEMDOS. */
FreeHeapMemory()
{
	Mfree(gHeap);
}

#if C_CHECK
/* For the check build (ccheck.c): the heap's address, its first block and the end of its sentinel. */
ChkHeapRange(start, first, end)
char **start, **first, **end;
{
	*start = (char *)gHeap;
	*first = (char *)&gHeap->first;
	*end = (char *)gHeap->end + SENTINEL;
}
#endif
