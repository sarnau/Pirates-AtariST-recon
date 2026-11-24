/*
 * reopen.c - module 34, part 1 of 6 (0x28528-0x2857B): ReopenResFile.
 *
 * Module 34 of the map is the Resource Manager with the copy protection in
 * its middle.  The rebuild keeps it as six files, linked in this order:
 * reopen.c, tramp.s (the trampoline into the protection), closeres.c
 * (CloseResFileHandles), resprot.s (the protection, and the module's data),
 * resource.c (the rest of the Resource Manager) and trace.s.
 */
#include "pirates.h"

extern OpenResFileWithDiskPrompt(), open();

/*
 * Re-opens a resource file that CloseResFileHandles closed: asks for its
 * disk (A or B), opens it and keeps the GEMDOS handle in map->fileRef (-1 if
 * that fails).  Returns whether the file is open; the callers ignore it.
 */
ReopenResFile(map)
register ResMap *map;
{
	int index;

	index = map->fileIndex & 1;
	OpenResFileWithDiskPrompt(index);
	if ((map->fileRef = open(gResFileNames[index], OPEN_READ)) == -1)
		return 0;
	return 1;
}
