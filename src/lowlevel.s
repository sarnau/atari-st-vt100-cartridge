*-----------------------------------------------------------------------------
*	lowlevel.s -- trap glue, block moves and the long division helper
*
*	Atari ST Terminal Emulator / Dec VT100, Version 1.8
*	Copyright 1985,1986 Atari Corp.
*
*	Everything in here is called from C with the ordinary stack calling
*	convention: arguments are pushed right to left, the caller cleans up,
*	the result comes back in d0.  None of these routines build a frame,
*	so the first argument sits at 4(sp).
*-----------------------------------------------------------------------------

		include	"atari.i"

		section	text

		xdef	memmove_up,memmove_down,memcpy
		xdef	gemdos,bios,xbios,xbios_from_IRQ
		xdef	ldiv

*-----------------------------------------------------------------------------
*	memmove_up -- copy or clear whole screen lines, working upwards
*
*	    void memmove_up(long *src, long *dst, short lines)
*
*	One iteration moves twenty longs, which is exactly one 640 pixel
*	monochrome scan line (80 bytes).  A NULL source means "clear"
*	instead of "copy" and is how the scroller blanks the lines it
*	exposes.  Note that "lines" is a repeat count, so the caller asks
*	for lines*80 bytes and at least one line is always moved.
*-----------------------------------------------------------------------------

memmove_up:
		movea.l	8(sp),a3		; a3 = destination
		move.w	12(sp),d7		; d7 = number of lines
		subq.w	#1,d7			; dbf counts to -1
		movea.l	4(sp),a2		; a2 = source
		cmpa.l	#0,a2
		beq.s	.clear

.copy:
		move.l	(a2)+,(a3)+		; 20 longs = 80 bytes = 1 line
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		move.l	(a2)+,(a3)+
		dbf	d7,.copy
		rts

.clear:
		move.l	a2,(a3)+		; a2 is zero here
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		dbf	d7,.clear
		rts

*-----------------------------------------------------------------------------
*	memmove_down -- the same, working downwards
*
*	    void memmove_down(long *src, long *dst, short lines)
*
*	Used when source and destination overlap and the destination is the
*	higher address.  Both pointers must therefore point just past the
*	end of their respective areas.  The clear path is shared code with
*	memmove_up and still runs upwards -- it does not matter, since a
*	cleared area cannot overlap itself in a way that shows.
*-----------------------------------------------------------------------------

memmove_down:
		movea.l	8(sp),a3		; a3 = end of destination
		move.w	12(sp),d7		; d7 = number of lines
		subq.w	#1,d7
		movea.l	4(sp),a2		; a2 = end of source
		cmpa.l	#0,a2
		beq.s	.clear

.copy:
		move.l	-(a2),-(a3)		; 20 longs = 80 bytes = 1 line
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		move.l	-(a2),-(a3)
		dbf	d7,.copy
		rts

.clear:
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		move.l	a2,(a3)+
		dbf	d7,.clear
		rts

*-----------------------------------------------------------------------------
*	memcpy -- byte copy with the interrupts held off
*
*	    void memcpy(byte *src, byte *dst, long len)
*
*	The status register is pushed first, so all the argument offsets are
*	two bytes higher than usual.  Only the low word of len is used by
*	dbf, and the count is again a repeat count: len+1 bytes are moved.
*-----------------------------------------------------------------------------

memcpy:
		move	sr,-(sp)
		ori	#$0700,sr		; no interrupts while we copy
		move.l	14(sp),d7		; d7 = length
		movea.l	10(sp),a4		; a4 = destination
		movea.l	6(sp),a3		; a3 = source
.loop:
		move.b	(a3)+,(a4)+
		dbf	d7,.loop
		move	(sp)+,sr
		rts

*-----------------------------------------------------------------------------
*	Trap glue
*
*	    long gemdos(short code, ...)
*	    long bios(short code, ...)
*	    long xbios(short code, ...)
*	    long xbios_from_IRQ(short code, ...)
*
*	The C caller has already pushed the opcode and the arguments in the
*	right order; all that is missing is the return address sitting on
*	top of them.  Stash it away, execute the trap, put it back.
*
*	xbios_from_IRQ is a duplicate of xbios that keeps its return address
*	in a separate cell, so that an XBIOS call made from an interrupt
*	handler cannot clobber the one an interrupted foreground call is
*	using.
*-----------------------------------------------------------------------------

gemdos:
		move.l	(sp)+,_trap_sp
		trap	#1
		move.l	_trap_sp,-(sp)
		rts

bios:
		move.l	(sp)+,_trap_sp
		trap	#13
		move.l	_trap_sp,-(sp)
		rts

xbios:
		move.l	(sp)+,_trap_sp
		trap	#14
		move.l	_trap_sp,-(sp)
		rts

xbios_from_IRQ:
		move.l	(sp)+,_xbios_irq_sp
		trap	#14
		move.l	_xbios_irq_sp,-(sp)
		rts

*-----------------------------------------------------------------------------
*	ldiv -- signed 32 by 32 bit division
*
*	    long ldiv(long a, long b)		returns a / b
*	    long _ldivr				remainder, set as a side effect
*
*	The 68000 has no 32 bit divide, so this is the compiler's runtime
*	helper.  Small divisors go through a single divu.w; anything larger
*	falls back to shift-and-subtract.  Dividing by zero deliberately
*	executes a divs.w #0 so that the machine takes the divide-by-zero
*	exception, and leaves $80000000 behind in both the result and the
*	remainder.
*-----------------------------------------------------------------------------

ldiv:
		link	a6,#-2
		movem.l	d2-d7,-(sp)
		clr.w	d3			; d3 = sign counter
		clr.l	d5			; d5 = quotient
		move.l	8(a6),d7		; d7 = a, becomes the remainder
		move.l	12(a6),d6		; d6 = b
		bne.s	.nonzero

		move.l	#$80000000,_ldivr
		move.l	#$80000000,d0
		divs.w	#0,d0			; raise the exception
		bra.w	.done

.nonzero:
		bge.s	.bpos
		neg.l	d6
		addq.w	#1,d3
.bpos:
		tst.l	d7
		bge.s	.apos
		neg.l	d7
		addq.w	#1,d3
.apos:
		cmp.l	d7,d6
		bgt.s	.sign			; |b| > |a|: quotient is zero
		bne.s	.notequal
		moveq	#1,d5			; |b| == |a|: quotient is one
		clr.l	d7
		bra.s	.sign

.notequal:
		cmp.l	#$10000,d7
		bge.s	.long
		divu.w	d6,d7			; both fit in 16 bits
		move.w	d7,d5
		swap	d7
		ext.l	d7
		bra.s	.sign

*
*	Shift the divisor left until it is larger than the dividend, then
*	subtract it back down one bit at a time.
*
.long:
		moveq	#1,d4			; d4 = current quotient bit
.shiftup:
		cmp.l	d6,d7
		bcs.s	.subtract
		asl.l	#1,d6
		asl.l	#1,d4
		bra.s	.shiftup

.subtract:
		tst.l	d4
		beq.s	.sign
		cmp.l	d6,d7
		bcs.s	.nextbit
		or.l	d4,d5
		sub.l	d6,d7
.nextbit:
		lsr.l	#1,d4
		lsr.l	#1,d6
		bra.s	.subtract

.sign:
		cmp.w	#1,d3			; exactly one negative operand?
		bne.s	.positive
		neg.l	d7
		move.l	d7,_ldivr
		move.l	d5,d0
		neg.l	d0
		bra.s	.done
.positive:
		move.l	d7,_ldivr
		move.l	d5,d0
.done:
		tst.l	(sp)+			; discard the saved d2
		movem.l	(sp)+,d3-d7
		unlk	a6
		rts

		end
