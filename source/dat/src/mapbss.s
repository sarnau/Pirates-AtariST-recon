/ mapbss.s - the party blocks gParty and gOtherParties[3] for the C version of
/ mapeng.s (C_CODE 1; see mapeng.c). BSS only, no code.
/
/ The engines reach the globals as ENGINE_BASE + a 16-bit offset, and
/ ENGINE_BASE is gParty - 0x2F4 (pirates.h). So gParty must lie where all
/ those offsets fit in -0x8000..0x7FFF: in module 37's BSS, between
/ memory.c's and soundsel.c's statics, as in the original. C cannot put a
/ global there: an uninitialised C global is a common, which ld places after
/ all BSS in the hash order of the names, and an initialised one goes to the
/ data, in front of every module's BSS. This file is linked in mapeng.s's
/ place instead, and holds the same labels as the end of mapeng.s.

	.bssd
/ gParty: the player's fleet (Party, 28 bytes). The old field labels (gCrew, gGold10, gShips, ...) stay as labels inside it.
	.globl	gParty_
gParty_:
	.blkb	1	/ party block, 28 bytes (saved): x, y, crew.w, cannon, nation, gold/10.w, ...
	.globl	gPartyY_
gPartyY_:
	.blkb	1
	.globl	gCrew_
gCrew_:
	.blkb	2
	.globl	gCannon_
gCannon_:
	.blkb	1
	.globl	gPlayerNation_
gPlayerNation_:
	.blkb	1
	.globl	gGold10_
gGold10_:
	.blkb	2
	.globl	gFoodHi_
gFoodHi_:
	.blkb	1
	.globl	gGoodsTons_
gGoodsTons_:
	.blkb	1
	.globl	gCargo2Tons_
gCargo2Tons_:
	.blkb	2
	.globl	gFoodLo_
gFoodLo_:
	.blkb	1
	.globl	gFleetPoints_
gFleetPoints_:
	.blkb	1
	.globl	gShipCount_
gShipCount_:
	.blkb	2
	.globl	gMorale_
gMorale_:
	.blkb	3
	.globl	gShips_
gShips_:
	.blkb	9
/ gOtherParties: up to 3 land parties split off by DivideParty (Party, shipCount 0 = free slot).
	.globl	gOtherParties_
gOtherParties_:
	.blkb	84	/ 3 more 28-byte party blocks (saved)
