/*
 * openres.c - OpenResFile without the copy protection (COPY_PROTECTION 0).
 *
 * Only built when COPY_PROTECTION is 0, in place of tramp.s, resprot.s and
 * trace.s (tools/linkdat.py --no-protection). It is the function the
 * shipped game runs after DecryptOpenResFile has repaired it: the same
 * steps, written as plain C, without the track-79 key-disk check, the
 * run-time patch, the decryption, the backup-disk prompt, the wiping of the
 * protection code and the loader vector checks.
 *
 * In the shipped game gResFileList is a variable of the protection module
 * (resprot.s, in its shared data); here it is defined with the function.
 */
#include "pirates.h"

#if !COPY_PROTECTION

extern OpenResFileWithDiskPrompt(), PurgeResources(), IsSoundPlaying();
extern PlaySelectedSound();
extern open(), close(), read();
extern long lseek();
extern Handle LoadPreloadResource();
#if FIX_BUGS
extern ReadResLong();
#endif

ResMap *gResFileList = 0;	/* the open resource files, newest first */

/*
 * Opens APIRATES.REZ (0) or BPIRATES.REZ (1), asking for its disk first:
 * reads the 16-byte header and the map, links the map into gResFileList,
 * then loads every resource marked preload. The first of those from file 0
 * also starts the title tune. Returns 1, or 0 when the file cannot be read.
 */
OpenResFile(fileIndex)
int fileIndex;
{
	ResHeader hdr;
	register ResMap *map;
	register ResTypeEntry *type;
	register ResRefEntry *ref;
	register unsigned t;
	register int i;
	int fd;

	OpenResFileWithDiskPrompt(fileIndex);
	if ((fd = open(gResFileNames[fileIndex], OPEN_READ)) == -1)
		return 0;
	PurgeResources();
	read(fd, &hdr, sizeof(hdr));
	if (!(map = (ResMap *)NewPtr(hdr.mapLength))) {
		close(fd);
		return 0;
	}
	lseek(fd, hdr.mapOffset, SEEK_START);
#if FIX_BUGS
	/* fix for bug 2.2 (original_game_bugs.md): all of the map length */
	ReadResLong(fd, (char *)map, hdr.mapLength);
#else
	/* as in the original, only the low word of the map length reaches read() */
	read(fd, map, (int)hdr.mapLength);
#endif
	map->next = gResFileList;
	gResFileList = map;
	map->header = hdr;
	map->fileRef = fd;
	map->fileIndex = fileIndex;
	type = map->types;
	for (t = 0; t <= map->numTypesMinus1; t++, type++) {
		ref = (ResRefEntry *)((long)&map->numTypesMinus1 + type->refListOffset);
		for (i = 0; i <= type->countMinus1; i++, ref++) {
			if (!(ref->attributes & RES_PRELOAD))
				continue;
			if (fileIndex == RES_FILE_A && !IsSoundPlaying()) {
				fileIndex = -1;		/* only once */
				PlaySelectedSound(TUNE_GROUP_HONOURS, 1);
			}
			LoadPreloadResource(ref, map);
		}
	}
	return 1;
}

#endif /* !COPY_PROTECTION */
