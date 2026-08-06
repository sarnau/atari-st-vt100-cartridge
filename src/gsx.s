*-----------------------------------------------------------------------------
*	gsx.s -- the trap #2 gateway into the VDI, and two contrl[] helpers
*
*	Atari ST Terminal Emulator / Dec VT100, Version 1.8
*	Copyright 1985,1986 Atari Corp.
*-----------------------------------------------------------------------------

		include	"atari.i"

		section	text

		xdef	_gsx2,i_ptr,i_ptr2

*-----------------------------------------------------------------------------
*	_gsx2 -- hand pblock to the VDI
*
*	    void _gsx2(void)
*
*	contrl is refreshed on every call because the bindings are free to
*	repoint the other four arrays at a caller supplied buffer and then
*	put them back again.  d0 = $73 selects the VDI, d1 points at the
*	parameter block.
*-----------------------------------------------------------------------------

_gsx2:
		move.l	contrl_ptr,pblock+PB_contrl
		move.l	#pblock,d1
		moveq	#$73,d0
		trap	#2
		rts

*-----------------------------------------------------------------------------
*	i_ptr -- store a pointer in contrl[7] and contrl[8]
*
*	    void i_ptr(void *p)
*
*	vro_cpyfm() passes its source MFDB this way.  It cannot be written
*	from C as a single assignment because contrl[] is an array of words.
*-----------------------------------------------------------------------------

i_ptr:
		movea.l	contrl_ptr,a0
		move.l	4(sp),7*2(a0)
		rts

*-----------------------------------------------------------------------------
*	i_ptr2 -- store a pointer in contrl[9] and contrl[10]
*
*	    void i_ptr2(void *p)
*
*	The destination MFDB of vro_cpyfm().
*-----------------------------------------------------------------------------

i_ptr2:
		movea.l	contrl_ptr,a0
		move.l	4(sp),9*2(a0)
		rts

		end
