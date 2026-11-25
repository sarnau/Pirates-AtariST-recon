/*
 * PiratesTypes.r: Rez type declarations for the resources of Pirates! (Atari ST, 1989), APIRATES.REZ and
 * BPIRATES.REZ. Written by extracted/analysis/tools/derez.py; the layouts are in docs/resources.md section 4.
 * All values are big-endian. Types not declared here (Anim, Font, Data) are written as 'data' statements.
 */

/* a message: one NUL-terminated string, Mac Roman; \n (0x0D) ends a line, a line starting with a space is a menu
   choice, %s %d %u %h %n %c are filled in, $0-$5 switch the pen colour (docs/resources.md 4.5) */
type 'CStr' {
	cstring;
};

/* a string list: a word count, then the strings (4.6) */
type 'CSt#' {
	integer = $$CountOf(Strings);
	array Strings {
		cstring;
	};
};

/* the towns of an era, ids 0 and 2-6 = gEra (4.7) */
type 'City' {
	array [16] { unsigned byte; };		/* treasureFleetRoute: town indices, 15 and up = away */
	array [16] { unsigned byte; };		/* silverTrainRoute */
	integer = $$CountOf(Towns);
	array Towns {
		hex unsigned byte;		/* flags: 0x01 cargo2 cheap, 0x02 goods cheap, 0x04 food cheap,
						   0x08 cargo2 dear, 0x10 goods dear, 0x20 food dear, 0x40 overland,
						   0x80 known */
		unsigned byte;			/* x (0-159) */
		unsigned byte;			/* y (0-199) */
		unsigned byte;			/* nation: 0 Spain, 1 England, 2 France, 3 Holland */
		unsigned byte;			/* forts */
		unsigned byte;			/* soldiers / 10 */
		unsigned byte;			/* citizens / 100 */
		unsigned byte;			/* gold / 1000 */
		unsigned byte;			/* prosperity (>> 6: struggling ... wealthy) */
		byte;				/* attitude (run time) */
		unsigned byte;			/* villainPresent (run time) */
		unsigned byte;			/* daughter (run time) */
		cstring[16];			/* name */
	};
};

/* a starting setup, ids 1-16, and the famous expeditions, 17-22 (4.8) */
type 'Char' {
	cstring[20];				/* name */
	unsigned integer;			/* crew */
	unsigned byte;				/* cannon */
	unsigned byte;				/* nation */
	unsigned integer;			/* gold / 10 */
	unsigned byte;				/* foodTons */
	unsigned byte;				/* goodsTons */
	unsigned byte;				/* cargo2Tons */
	unsigned byte;				/* unused */
	unsigned byte;				/* foodFrac */
	unsigned byte;				/* fleetPoints */
	unsigned byte;				/* shipCount */
	array [8] { hex unsigned byte; };	/* ships: type in bits 0-3, damage in bits 4-7 */
	unsigned byte;				/* pad */
	array [5] { byte; };			/* reputation: Spain, England, France, Holland, pirates */
	array [5] { byte; };			/* rank */
	array [4] { array [4] { byte; }; };	/* nationMatrix: -1 war, 0 peace, 1 alliance */
	array [4] { unsigned byte; unsigned byte; };	/* startPos: (x, y) */
	integer;				/* era (expeditions) */
	integer;				/* day (expeditions) */
	integer;				/* discontent (expeditions) */
};

/* the per-era tables, ids 0 and 2-6 (4.9) */
type 'Main' {
	array [8] { array [16] { byte; }; };	/* speed[ship type][point of sail]; -1 = cannot sail */
	array [4] { array [27] { unsigned byte; }; };	/* aiManoeuvre[range][27]: 0 close in, 1 broadside,
						   2 run; range row 3 is leftover bytes */
	hex string[12];				/* unusedEC */
	unsigned byte;				/* diplomacyVolatility */
	unsigned byte;				/* spanishEmbargo */
	hex string[6];				/* unusedFA */
	array [4] { array [5] {			/* nationShips[Spain, England, France, Holland][5] */
		unsigned byte; unsigned byte; unsigned byte; unsigned byte;	/* type, nation, crew / 4, guns */
		unsigned byte; unsigned byte; unsigned byte;		/* quality, gold, cargo */
	}; };
	unsigned byte; unsigned byte; unsigned byte; unsigned byte;	/* treasureGalleon: type, nation, crew/4, guns */
	unsigned byte; unsigned byte; unsigned byte;			/* quality, gold, cargo */
	hex string[7];				/* fortShip: scratch, filled at run time */
	array [16] { unsigned byte; };		/* tileEffect: land-battle terrain effect by tile & 15 */
	array [16] { unsigned byte; unsigned byte; };	/* coastStartPos: (x, y) */
	hex string[54];				/* unused1CA */
};

/* colour variations of the picture with the same id (4.4) */
type 'PalC' {
	integer = $$CountOf(TableA);
	array TableA {
		integer;			/* colour index */
		hex integer; hex integer; hex integer; hex integer; hex integer;	/* variants 1-5 */
	};
	integer = $$CountOf(TableB);
	array TableB {
		integer;
		hex integer; hex integer; hex integer; hex integer; hex integer;
	};
};

/* a sprite: a BitMap header, then the 4 planes interleaved and a 1-bit mask (4.2) */
type 'MSpr' {
	hex unsigned longint;			/* baseAddr (0) */
	integer;				/* rowBytes */
	integer; integer;			/* hotspot x, y */
	integer; integer;			/* width, height */
	hex string;				/* the image and the mask */
};
