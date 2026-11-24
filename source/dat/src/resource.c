/*
 * resource.c - module 34, part 5 of 6 (0x28982-0x28D77): a Macintosh-style
 * Resource Manager.
 *
 * The two resource files (APIRATES.REZ on disk A, BPIRATES.REZ on disk B)
 * are opened by OpenResFile (resprot.s), which reads each map into memory
 * and pushes it on gResFileList.  A resource is found by type and id and
 * read into a handle on first use; on floppies the files are closed between
 * uses (CloseResFileHandles) and re-opened with a disk prompt
 * (ReopenResFile, reopen.c).
 *
 * The reference list of a type starts refListOffset bytes after the map's
 * type list, which begins with the count at +28.
 */
#include "pirates.h"

extern CloseResFileHandles(), ReopenResFile(), OpenResFileWithDiskPrompt();
extern lseek(), read();
extern ReallocHandle(), HSetRBit(), HPurge(), MaybeMoveHHi(), HLock();
extern DisposeHandle(), EmptyHandle();

Handle LoadPreloadResource();
ResRefEntry *FindResRefByHandle();

/* the first reference of a type (the long sum keeps map + 28 before the offset) */
#define REFLIST(map, type) \
	((ResRefEntry *)((long)&(map)->numTypesMinus1 + (type)->refListOffset))

#if FIX_BUGS && !COPY_PROTECTION
/*
 * fix for bug 2.2 (original_game_bugs.md): read() takes a 16-bit count, so
 * a length of 32 KB or more is read in pieces of 16 KB.  Also used by
 * openres.c for the map.  Only without the protection: resprot.s branches
 * to EnsureResFileOpen and to trace.s with fixed displacements, so with it
 * this file must keep its size.
 */
ReadResLong(fd, buf, length)
int fd;
register char *buf;
long length;
{
	register int n;

	while (length > 0) {
		n = length > 0x4000L ? 0x4000 : (int)length;
		if (read(fd, buf, n) != n)
			return;
		buf += n;
		length -= n;
	}
}
#endif

/* Closes the resource files when playing from floppies. */
CloseResFiles()
{
	CloseResFileHandles();
}

/*
 * The resource theType / theID of the newest open file that has one, loaded
 * if it was not; NULL if there is none.
 */
Handle
GetResource(theType, theID)
long theType;
int theID;
{
	register unsigned t;
	register int i;
	register ResTypeEntry *type;
	register ResRefEntry *ref;
	register ResMap *map;

	for (map = gResFileList; map; map = map->next)
		for (t = 0, type = map->types; t <= map->numTypesMinus1; t++, type++)
			if (type->type == theType)
				for (i = 0, ref = REFLIST(map, type); i <= type->countMinus1; i++, ref++)
					if (ref->id == theID)
						return LoadPreloadResource(ref, map);
	return 0L;
}

/*
 * Reads a purged resource back into its handle (ReallocHandle), the way
 * LoadPreloadResource reads it.  Does nothing if the handle still holds its
 * data or is not a resource.
 */
LoadResource(theResource)
Handle theResource;
{
	long length;
	ResMap *map;
	register ResRefEntry *ref;

	ref = FindResRefByHandle(theResource, &map);
	if (ref && !*ref->handle) {
		if (map->fileRef == -1)
			ReopenResFile(map);
		lseek(map->fileRef, RES_DATAOFS(ref) + map->header.dataOffset, SEEK_START);
		read(map->fileRef, &length, 4);
		ReallocHandle(ref->handle, length);
		if (*ref->handle) {
#if FIX_BUGS && !COPY_PROTECTION
			/* fix for bug 2.2 (original_game_bugs.md): all of the length */
			ReadResLong(map->fileRef, *ref->handle, length);
#else
			/* only the low word of the length reaches read() */
			read(map->fileRef, *ref->handle, (int)length);
#endif
			HSetRBit(ref->handle);
			if (ref->attributes & RES_PURGEABLE)
				HPurge(ref->handle);
			if (ref->attributes & RES_LOCKED) {
				MaybeMoveHHi(ref->handle);
				HLock(ref->handle);
			}
		}
	}
}

/*
 * Disposes a resource's handle and forgets it, so that the next GetResource
 * reads it again.  A handle that is not a resource is left alone.
 */
ReleaseResource(theResource)
Handle theResource;
{
	register ResRefEntry *ref;

	if (ref = FindResRefByHandle(theResource, (ResMap **)0)) {
		DisposeHandle(theResource);
		ref->handle = 0L;
	}
}

/*
 * ref's handle, reading the resource first if it is not loaded: re-opens
 * the file if it is closed, seeks to the data, reads the 4-byte length, then
 * the data into a new handle, and marks the handle purgeable or locks it as
 * the attributes say.  GetResource loads every resource with it, and
 * OpenResFile the preloaded ones.
 */
Handle
LoadPreloadResource(ref, map)
register ResRefEntry *ref;
register ResMap *map;
{
	long length;

	if (!ref->handle) {
		if (map->fileRef == -1)
			ReopenResFile(map);
		lseek(map->fileRef, RES_DATAOFS(ref) + map->header.dataOffset, SEEK_START);
		read(map->fileRef, &length, 4);
		if (ref->handle = NewHandle(length)) {
			/*
			 * Only the low word of the length reaches read(), which
			 * sign-extends it: a resource of 32 KB or more would be
			 * read to the end of the file.
			 */
#if FIX_BUGS && !COPY_PROTECTION
			/* fix for bug 2.2 (original_game_bugs.md): all of the length */
			ReadResLong(map->fileRef, *ref->handle, length);
#else
			read(map->fileRef, *ref->handle, (int)length);
#endif
			HSetRBit(ref->handle);
			if (ref->attributes & RES_PURGEABLE)
				HPurge(ref->handle);
			if (ref->attributes & RES_LOCKED) {
				MaybeMoveHHi(ref->handle);
				HLock(ref->handle);
			}
		}
	}
	return ref->handle;
}

/* Disposes ref's handle, if it has one, and forgets it. */
ReleaseResourceRef(ref)
register ResRefEntry *ref;
{
	if (ref->handle) {
		DisposeHandle(ref->handle);
		ref->handle = 0L;
	}
}

/*
 * The reference of the open file that holds h, NULL if none does.  Its map
 * goes to *mapOut, unless mapOut is NULL.
 */
ResRefEntry *
FindResRefByHandle(h, mapOut)
Handle h;
ResMap **mapOut;
{
	register unsigned t;
	register int i;
	register ResTypeEntry *type;
	register ResRefEntry *ref;
	register ResMap *map;

	for (map = gResFileList; map; map = map->next)
		for (t = 0, type = map->types; t <= map->numTypesMinus1; t++, type++)
			for (i = 0, ref = REFLIST(map, type); i <= type->countMinus1; i++, ref++)
				if (ref->handle == h) {
					if (mapOut)
						*mapOut = map;
					return ref;
				}
	return 0L;
}

/*
 * Empties every loaded resource whose handle is unlocked and purgeable.
 * These are the master pointer's flags (HLock, HPurge), not the resource
 * attributes.
 */
PurgeResources()
{
	register unsigned t;
	register int i;
	register ResTypeEntry *type;
	register ResRefEntry *ref;
	register ResMap *map;

	for (map = gResFileList; map; map = map->next)
		for (t = 0, type = map->types; t <= map->numTypesMinus1; t++, type++)
			for (i = 0, ref = REFLIST(map, type); i <= type->countMinus1; i++, ref++)
				if (ref->handle && *ref->handle
				    && !(*(unsigned char *)ref->handle & MP_LOCKED)
				    && *(unsigned char *)ref->handle & MP_PURGEABLE)
					EmptyHandle(ref->handle);
}

/*
 * Makes sure the disk B file (an odd fileIndex) is open: re-opens it if it
 * was closed, or opens it with a disk prompt if it never was.  (The goto
 * keeps the re-open at the end of the function, where the original has it.)
 */
EnsureResFileOpen()
{
	register ResMap *map;

	map = gResFileList;
	for (;;) {
		if (map) {
			if (map->fileIndex & 1) {
				if (map->fileRef != -1)
					return;
				goto reopen;
			}
			map = map->next;
		} else {
			OpenResFileWithDiskPrompt(RES_FILE_B);
			return;
		}
	}
reopen:
	ReopenResFile(map);
}
