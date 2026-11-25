/* asmutil.c with its functions renamed for utest.c */
#define COPY_PROTECTION 0
#define C_CODE 1
#define SinMulThunk cSinMul
#define CosMul cCosMul
#define IntToPString cIntToPStr
#define BlockMoveBackward cBlkMove
#define DrawNumberPadded cDrawNumPad
#define RandomModThunk cRandomMod
#define SDivThunk cSDiv
#define WaitTicks cWaitTicks
#define XbiosRandom cXbiosRandom
#define DrawTileString cDrawTiles
#include "asmutil.c"
