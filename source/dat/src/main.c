/*
 * main.c - the game's entry point (module 10, main 0x19AF6).
 *
 * Holds the stack size for crt0 and the copyright string, as the loader's
 * main.c does, then the game's initialised globals that no other module
 * defines: the next text-window frame style, the standard palette, the
 * career-ended-in-port flag and the text wrap width.
 */
#include <osbind.h>
#include "pirates.h"

#define PROTECT_CRC_INIT	0x1234
#define PROTECT_CRC_POLY	0x4321
#define PROTECT_CRC		0xC613

long _stksize = 0xC00;		/* 3 KB stack for crt0 */

char copyright[] = "Pirates! ST copyright 1989 MPS Labs / Microprose Software.Portions of this code copyright Mark Williams Company.";

int gNextFrameStyle = -1;	/* frame style of the next text window; -1 = random */

int gStandardPalette[16] = {
	0x047, 0x006, 0x050, 0x065, 0x700, 0x606, 0x777, 0x555,
	0x333, 0x000, 0x373, 0x377, 0x745, 0x747, 0x770, 0x630
};

char gCareerEndInPort = 1;	/* the career ended in port; a char takes a word */

int gWrapWidth = 270;		/* text window wrap width in pixels */

#if COPY_PROTECTION
extern VerifyLoaderVectors_A();
extern unsigned CRC16_Args();
extern DiskProtectionCheck();
#endif
extern InitSystem();
extern TitleMenu();
extern PlayCareer();
extern Retire();
extern QuitToDesktop();

/*
 * Checks the loader's vectors and the CRC of the protection code
 * (CRC16 of 0x1F37A, protect_code_words - 8 words, must be 0xC613), then
 * runs careers: the title menu first and whenever Retire() returns
 * RETIRE_NEW_GAME, until it returns RETIRE_QUIT. Then back to the desktop.
 */
main()
{
	int retireResult;	/* RETIRE_... */

	retireResult = RETIRE_NEW_GAME;
#if COPY_PROTECTION
	VerifyLoaderVectors_A();
	if (CRC16_Args(DiskProtectionCheck, protect_code_words - 8,
	    PROTECT_CRC_INIT, PROTECT_CRC_POLY) != PROTECT_CRC)
		Pterm(2);
#endif
#if C_CHECK
	ChkInit();	/* the check build's buffers, before the heap takes the memory (ccheck.c) */
#endif
	InitSystem();
	do {
		if (retireResult < RETIRE_PLAY_ON) {
			TitleMenu();
			retireResult = RETIRE_PLAY_ON;
		}
		PlayCareer();
		retireResult = Retire();
	} while (retireResult < RETIRE_QUIT);
	QuitToDesktop();
}
