/*
 * closeres.c - module 34, part 3 of 6 (0x28580-0x285C5): CloseResFileHandles.
 *
 * It lies between the protection's trampoline (tramp.s) and OpenResFile
 * (resprot.s); see resprot.s for the module's files.
 */
#include "pirates.h"

extern int gDriveMode;		/* filesel.c: ONE_FLOPPY, TWO_FLOPPIES, HARD_DISK */
extern close();

/*
 * On floppies, closes every open resource file and marks it closed (-1):
 * ReopenResFile opens it again, with a disk prompt, when a resource is next
 * read from it.  On a hard disk the files stay open.
 *
 * Hand edit (tools/handedits.py): the original tests the handle with
 * `tst 20(a5); nop; ble`, in the bytes of the `cmpi $1, 20(a5); blt` that
 * `fileRef >= 1` compiles to.  No C form gives that tst.
 */
CloseResFileHandles()
{
	register ResMap *map;

	map = gResFileList;
	if (gDriveMode <= TWO_FLOPPIES)
		for (; map; map = map->next)
			if (map->fileRef >= 1) {
				close(map->fileRef);
				map->fileRef = -1;
			}
}
