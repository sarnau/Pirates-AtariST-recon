/*
 * soundsel.c - choosing the tune for a scene (module 40, 0x2C9D8-0x2CA5F).
 *
 * A tune is picked from a group (1-4) and an index (0-3) through a small
 * table of sound ids; PlaySelectedSound(-1, -1) replays the last choice.
 */

#define SND_STOP_ALL	9

extern PlaySound();

/* sound id for [group - 1][index] */
static unsigned char tuneTable[4][4] = {
	12, 12, 12, 12,
	13, 16, 18, 19,
	14, 18, 20, 21,
	15, 17, 15, 17
};

static int selectedSound;	/* never cleared once a tune was chosen */

StopCurrentSound()
{
	if (selectedSound)
		PlaySound(SND_STOP_ALL);
}

SelectSound(group, index)
int group, index;
{
	if (selectedSound)
		StopCurrentSound();
	selectedSound = tuneTable[group - 1][index];
}

PlaySelectedSound(group, index)
int group, index;
{
	if (group != -1)
		SelectSound(group, index);
	PlaySound(selectedSound);
}
