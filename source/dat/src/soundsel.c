/*
 * soundsel.c - choosing the tune for a scene (module 40, 0x2C9D8-0x2CA5F).
 *
 * A tune is picked from a group (1-4) and an index (0-3) through a small
 * table of sound ids; PlaySelectedSound(TUNE_GROUP_KEEP, -1) replays the last choice.
 */
#include "pirates.h"

extern PlaySound();

/* sound id for [group - 1][index] */
static unsigned char tuneTable[4][4] = {	/* enum SoundId */
	SND_TUNE_TITLE, SND_TUNE_TITLE, SND_TUNE_TITLE, SND_TUNE_TITLE,	/* TUNE_GROUP_TITLE */
	SND_TUNE_13, SND_TUNE_16, SND_TUNE_18, SND_TUNE_19,	/* TUNE_GROUP_GOOD_NEWS */
	SND_TUNE_14, SND_TUNE_18, SND_TUNE_20, SND_TUNE_21,	/* TUNE_GROUP_TREASURE */
	SND_TUNE_15, SND_TUNE_FANFARE, SND_TUNE_15, SND_TUNE_FANFARE	/* TUNE_GROUP_HONOURS */
};

static int selectedSound;	/* enum SoundId; never cleared once a tune was chosen */

StopCurrentSound()
{
	if (selectedSound)
		PlaySound(SND_STOP_ALL);
}

SelectSound(group, index)
int group, index;	/* enum TuneGroup, 0..3 */
{
	if (selectedSound)
		StopCurrentSound();
	selectedSound = tuneTable[group - 1][index];
}

PlaySelectedSound(group, index)
int group, index;	/* enum TuneGroup (TUNE_GROUP_KEEP: replay), 0..3 */
{
	if (group != TUNE_GROUP_KEEP)
		SelectSound(group, index);
	PlaySound(selectedSound);
}
