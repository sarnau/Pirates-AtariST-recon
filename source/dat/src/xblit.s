/ xblit.s - the bridge of blit.c (C_CODE 1) for a mixed build in which
/ gfxprim.s is still assembly (linked only then, see tools/linkdat.py).
/
/ gfxprim.s runs and copies machine code that lies in blit.s's text: the
/ pixel-plot routines gPixelPlotOps (SetPixel runs an entry in place,
/ DrawLineLow copies 14 bytes of one over its own code) and the line-plot
/ templates gLinePlotRegOps (DrawLineLow copies the 8 bytes of a colour over
/ its own code). blit.c has no counterpart (the C gfxprim does its own
/ plotting), so this file carries them, copied unchanged from blit.s
/ (0x300A0-0x303A0). Nothing here is called with stack arguments; it only
/ needs the layout: 32 entries of 16 bytes, then 32 templates of 8 bytes.

	.shri

/ Pixel-plot routines, one per colour: four bit operations on the plane bytes
/ (a0 = plane 0, then +2, +4, +6; d0 = the bit), then rts. 0-15 set colour c
/ (bset where bit p of c is 1, bclr where it is 0); 16-31 are the XOR mode
/ (bchg where bit p of c is 1, nops elsewhere, so the entry stays 16 bytes).
/ SetPixel (gfxprim.s) runs an entry in place (pea UnshieldCursor; pea entry;
/ rts), and DrawLineLow copies 14 bytes of one (all but the rts) over its own
/ code at SteepPlotOps (0x2e7de) for steep lines: self-modifying code.
	.globl	gPixelPlotOps_
gPixelPlotOps_:			/ PlotOps_Set0: colour 0
	bclr	d0, (a0)
	bclr	d0, 2(a0)
	bclr	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set1_:
	bset	d0, (a0)
	bclr	d0, 2(a0)
	bclr	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set2_:
	bclr	d0, (a0)
	bset	d0, 2(a0)
	bclr	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set3_:
	bset	d0, (a0)
	bset	d0, 2(a0)
	bclr	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set4_:
	bclr	d0, (a0)
	bclr	d0, 2(a0)
	bset	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set5_:
	bset	d0, (a0)
	bclr	d0, 2(a0)
	bset	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set6_:
	bclr	d0, (a0)
	bset	d0, 2(a0)
	bset	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set7_:
	bset	d0, (a0)
	bset	d0, 2(a0)
	bset	d0, 4(a0)
	bclr	d0, 6(a0)
	rts
PlotOps_Set8_:
	bclr	d0, (a0)
	bclr	d0, 2(a0)
	bclr	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Set9_:
	bset	d0, (a0)
	bclr	d0, 2(a0)
	bclr	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Set10_:
	bclr	d0, (a0)
	bset	d0, 2(a0)
	bclr	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Set11_:
	bset	d0, (a0)
	bset	d0, 2(a0)
	bclr	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Set12_:
	bclr	d0, (a0)
	bclr	d0, 2(a0)
	bset	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Set13_:
	bset	d0, (a0)
	bclr	d0, 2(a0)
	bset	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Set14_:
	bclr	d0, (a0)
	bset	d0, 2(a0)
	bset	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Set15_:
	bset	d0, (a0)
	bset	d0, 2(a0)
	bset	d0, 4(a0)
	bset	d0, 6(a0)
	rts
PlotOps_Xor0_:
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	rts
PlotOps_Xor1_:
	bchg	d0, (a0)
	nop
	nop
	nop
	nop
	nop
	nop
	rts
PlotOps_Xor2_:
	nop
	bchg	d0, 2(a0)
	nop
	nop
	nop
	nop
	rts
PlotOps_Xor3_:
	bchg	d0, (a0)
	bchg	d0, 2(a0)
	nop
	nop
	nop
	nop
	rts
PlotOps_Xor4_:
	nop
	nop
	nop
	bchg	d0, 4(a0)
	nop
	nop
	rts
PlotOps_Xor5_:
	bchg	d0, (a0)
	nop
	nop
	bchg	d0, 4(a0)
	nop
	nop
	rts
PlotOps_Xor6_:
	nop
	bchg	d0, 2(a0)
	bchg	d0, 4(a0)
	nop
	nop
	rts
PlotOps_Xor7_:
	bchg	d0, (a0)
	bchg	d0, 2(a0)
	bchg	d0, 4(a0)
	nop
	nop
	rts
PlotOps_Xor8_:
	nop
	nop
	nop
	nop
	nop
	bchg	d0, 6(a0)
	rts
PlotOps_Xor9_:
	bchg	d0, (a0)
	nop
	nop
	nop
	nop
	bchg	d0, 6(a0)
	rts
PlotOps_Xor10_:
	nop
	bchg	d0, 2(a0)
	nop
	nop
	bchg	d0, 6(a0)
	rts
PlotOps_Xor11_:
	bchg	d0, (a0)
	bchg	d0, 2(a0)
	nop
	nop
	bchg	d0, 6(a0)
	rts
PlotOps_Xor12_:
	nop
	nop
	nop
	bchg	d0, 4(a0)
	bchg	d0, 6(a0)
	rts
PlotOps_Xor13_:
	bchg	d0, (a0)
	nop
	nop
	bchg	d0, 4(a0)
	bchg	d0, 6(a0)
	rts
PlotOps_Xor14_:
	nop
	bchg	d0, 2(a0)
	bchg	d0, 4(a0)
	bchg	d0, 6(a0)
	rts
PlotOps_Xor15_:
	bchg	d0, (a0)
	bchg	d0, 2(a0)
	bchg	d0, 4(a0)
	bchg	d0, 6(a0)
	rts

/ Line-plot templates, 4 one-word instructions per colour for the plane words
/ held in d1..d4 (d0 = the bit). DrawLineLow copies the 8 bytes of the pen
/ colour over its own code at FlatPlotOps (0x2e75a) for flat lines (self-modifying code);
/ they are never executed here. 0-15: bset / bclr per bit of the colour;
/ 16-31: bchg / nop (XOR mode).
	.globl	gLinePlotRegOps_
gLinePlotRegOps_:
	bclr	d0, d1	/ colour 0
	bclr	d0, d2
	bclr	d0, d3
	bclr	d0, d4
	bset	d0, d1	/ colour 1
	bclr	d0, d2
	bclr	d0, d3
	bclr	d0, d4
	bclr	d0, d1	/ colour 2
	bset	d0, d2
	bclr	d0, d3
	bclr	d0, d4
	bset	d0, d1	/ colour 3
	bset	d0, d2
	bclr	d0, d3
	bclr	d0, d4
	bclr	d0, d1	/ colour 4
	bclr	d0, d2
	bset	d0, d3
	bclr	d0, d4
	bset	d0, d1	/ colour 5
	bclr	d0, d2
	bset	d0, d3
	bclr	d0, d4
	bclr	d0, d1	/ colour 6
	bset	d0, d2
	bset	d0, d3
	bclr	d0, d4
	bset	d0, d1	/ colour 7
	bset	d0, d2
	bset	d0, d3
	bclr	d0, d4
	bclr	d0, d1	/ colour 8
	bclr	d0, d2
	bclr	d0, d3
	bset	d0, d4
	bset	d0, d1	/ colour 9
	bclr	d0, d2
	bclr	d0, d3
	bset	d0, d4
	bclr	d0, d1	/ colour 10
	bset	d0, d2
	bclr	d0, d3
	bset	d0, d4
	bset	d0, d1	/ colour 11
	bset	d0, d2
	bclr	d0, d3
	bset	d0, d4
	bclr	d0, d1	/ colour 12
	bclr	d0, d2
	bset	d0, d3
	bset	d0, d4
	bset	d0, d1	/ colour 13
	bclr	d0, d2
	bset	d0, d3
	bset	d0, d4
	bclr	d0, d1	/ colour 14
	bset	d0, d2
	bset	d0, d3
	bset	d0, d4
	bset	d0, d1	/ colour 15
	bset	d0, d2
	bset	d0, d3
	bset	d0, d4
	nop	/ XOR 0
	nop
	nop
	nop
	bchg	d0, d1	/ XOR 1
	nop
	nop
	nop
	nop	/ XOR 2
	bchg	d0, d2
	nop
	nop
	bchg	d0, d1	/ XOR 3
	bchg	d0, d2
	nop
	nop
	nop	/ XOR 4
	nop
	bchg	d0, d3
	nop
	bchg	d0, d1	/ XOR 5
	nop
	bchg	d0, d3
	nop
	nop	/ XOR 6
	bchg	d0, d2
	bchg	d0, d3
	nop
	bchg	d0, d1	/ XOR 7
	bchg	d0, d2
	bchg	d0, d3
	nop
	nop	/ XOR 8
	nop
	nop
	bchg	d0, d4
	bchg	d0, d1	/ XOR 9
	nop
	nop
	bchg	d0, d4
	nop	/ XOR 10
	bchg	d0, d2
	nop
	bchg	d0, d4
	bchg	d0, d1	/ XOR 11
	bchg	d0, d2
	nop
	bchg	d0, d4
	nop	/ XOR 12
	nop
	bchg	d0, d3
	bchg	d0, d4
	bchg	d0, d1	/ XOR 13
	nop
	bchg	d0, d3
	bchg	d0, d4
	nop	/ XOR 14
	bchg	d0, d2
	bchg	d0, d3
	bchg	d0, d4
	bchg	d0, d1	/ XOR 15
	bchg	d0, d2
	bchg	d0, d3
	bchg	d0, d4
