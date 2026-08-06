*-----------------------------------------------------------------------------
*	rs232.s -- private RS232 interrupt handlers and BIOS device 6 vectors
*
*	Atari ST Terminal Emulator / Dec VT100, Version 1.8
*	Copyright 1985,1986 Atari Corp.
*
*	The BIOS gives device 6 no flow control worth the name, so we install
*	our own receiver and transmitter interrupt handlers together with our
*	own Bconstat/Bconin/Bcostat/Bconout vectors.  They work on a pair of
*	256 byte ring buffers described by the two IORECs at the front of
*	VT100VarStruct.
*
*	XON/XOFF is handled entirely down here so that it keeps working even
*	while the foreground is busy scrolling the screen.
*-----------------------------------------------------------------------------

		include	"atari.i"

		section	text

		xdef	rs232_setup_irqs
		xdef	_bcon6stat,_bcon6in,_bco6stat,_bcon6out,bcon6o0
		xdef	rcvrint,txrint

*-----------------------------------------------------------------------------
*	VT100VarStruct fields used from assembler.  The receive IOREC sits at
*	offset zero, which is why a0 can be handed straight to the ring
*	buffer primitives below.
*-----------------------------------------------------------------------------

RX_IOREC	equ	0		; IOREC, receive side
RX_rsr		equ	14		; last MFP receiver status
RX_tsr		equ	15		; last MFP transmitter status
RX_sentXOFF	equ	16		; we have told the host to stop
RX_gotXOFF	equ	17		; the host has told us to stop
RX_flowctl	equ	18		; bit 0: XON/XOFF enabled
RX_pending	equ	19		; flow control byte still to send
TX_IOREC	equ	20		; IOREC, transmit side

XON		equ	$11
XOFF		equ	$13

*-----------------------------------------------------------------------------
*	MFP registers, addressed relative to a2 = MFP_BASE
*-----------------------------------------------------------------------------

MFP_ISRB	equ	$0E		; $FFFFFA0F in-service register B
MFP_RSR		equ	$2A		; $FFFFFA2B receiver status
MFP_TSR		equ	$2C		; $FFFFFA2D transmitter status
MFP_UDR		equ	$2E		; $FFFFFA2F data register

MFP_ISRB_TXEMPTY equ	2		; transmit buffer empty
MFP_ISRB_RXFULL	 equ	4		; receive buffer full

*-----------------------------------------------------------------------------
*	rs232_setup_irqs -- claim the two MFP serial interrupts
*
*	    void rs232_setup_irqs(void)
*
*	Vector 12 is "receive buffer full", vector 10 is "transmit buffer
*	empty".  Jdisint/Jenabint are not needed: the BIOS has already
*	enabled both, we only redirect them.
*-----------------------------------------------------------------------------

rs232_setup_irqs:
		pea	rcvrint
		move.w	#12,-(sp)
		move.w	#13,-(sp)		; Setexc()
		trap	#14
		addq.l	#8,sp

		pea	txrint
		move.w	#10,-(sp)
		move.w	#13,-(sp)		; Setexc()
		trap	#14
		addq.l	#8,sp
		rts

*-----------------------------------------------------------------------------
*	_bcon6stat -- Bconstat(6): is a character waiting?
*
*	    long _bcon6stat(void)
*
*	Returns -1 when head and tail differ, 0 when the buffer is empty.
*-----------------------------------------------------------------------------

_bcon6stat:
		movea.l	VT100Vars,a0
		moveq	#-1,d0			; assume "yes"
		lea	RX_IOREC+IOREC_head(a0),a1
		lea	RX_IOREC+IOREC_tail(a0),a0
		cmpm.w	(a0)+,(a1)+
		bne.s	.ready
		moveq	#0,d0			; head == tail: nothing there
.ready:
		rts

*-----------------------------------------------------------------------------
*	_bcon6in -- Bconin(6): fetch the next character
*
*	    long _bcon6in(void)
*
*	After taking a byte out of the buffer, see whether the buffer has
*	drained far enough to let the host start sending again.  The XON is
*	not written to the MFP here; it is queued in RX_pending and sent by
*	bcon6o0 once the transmitter is free.
*-----------------------------------------------------------------------------

_bcon6in:
		movea.l	VT100Vars,a0
		bsr.w	iorecget
		move.w	d0,-(sp)		; hold on to the character

		tst.b	RX_flowctl(a0)
		beq.s	.done			; flow control switched off

		move.w	RX_IOREC+IOREC_head(a0),d0
		sub.w	RX_IOREC+IOREC_tail(a0),d0
		bpl.s	.nowrap
		add.w	RX_IOREC+IOREC_size(a0),d0	; unwrap the ring
.nowrap:
		cmp.w	RX_IOREC+IOREC_low(a0),d0
		bgt.s	.done			; still above the low water mark
		tst.b	RX_sentXOFF(a0)
		beq.s	.done			; we never sent an XOFF

		clr.b	RX_sentXOFF(a0)
		move.b	#XON,RX_pending(a0)
		bsr.s	bcon6o0			; try to get it out right away
.done:
		move.w	(sp)+,d0
		rts

*-----------------------------------------------------------------------------
*	_bco6stat -- Bcostat(6): is there room to send?
*
*	    long _bco6stat(void)
*
*	Room exists when advancing head by one would not run into tail.
*-----------------------------------------------------------------------------

_bco6stat:
		movea.l	VT100Vars,a0
		adda.l	#TX_IOREC,a0
		move.w	IOREC_head(a0),d1
		bsr.w	wrapin
		moveq	#-1,d0			; assume "yes"
		cmp.w	IOREC_tail(a0),d1
		bne.s	.room
		moveq	#0,d0			; buffer full
.room:
		rts

*-----------------------------------------------------------------------------
*	_bcon6out -- Bconout(6): queue a character for transmission
*
*	    void _bcon6out(short c)
*
*	Falls through into bcon6o0, which kicks the transmitter if it is
*	idle.  iorecput spins if the buffer is full, so this call blocks
*	until there is room.
*-----------------------------------------------------------------------------

_bcon6out:
		move.w	4(sp),d0		; c
		movea.l	VT100Vars,a0
		adda.l	#TX_IOREC,a0
		bsr.w	iorecput
		;			 fall through

*-----------------------------------------------------------------------------
*	bcon6o0 -- start the transmitter if it is not already running
*
*	    void bcon6o0(void)
*
*	Once the first byte has gone out the transmit-buffer-empty interrupt
*	keeps the queue moving on its own.
*-----------------------------------------------------------------------------

bcon6o0:
		lea	MFP_BASE,a2
		tst.b	MFP_TSR(a2)
		bpl.s	.busy			; transmitter still holding a byte
		move	sr,-(sp)
		ori	#$0700,sr		; do not race with txrint
		bsr.w	iorecout
		move	(sp)+,sr
.busy:
		rts

*-----------------------------------------------------------------------------
*	rcvrint -- MFP "receive buffer full" interrupt
*
*	Read the byte, act on XON/XOFF if flow control is enabled, otherwise
*	store it.  If storing it takes the buffer past the high water mark,
*	queue an XOFF so that the host stops before we lose anything.
*-----------------------------------------------------------------------------

rcvrint:
		movem.l	d0-d1/a0-a2,-(sp)
		movea.l	VT100Vars,a0
		lea	MFP_BASE,a2

		move.b	MFP_RSR(a2),RX_rsr(a0)	; keep the status for later
		move.b	MFP_UDR(a2),d0		; and take the character

		btst	#0,RX_flowctl(a0)
		beq.s	.store			; flow control switched off

		cmpi.b	#XOFF,d0
		bne.s	.notxoff
		move.b	#-1,RX_gotXOFF(a0)	; host asked us to stop
		bra.s	.exit
.notxoff:
		cmpi.b	#XON,d0
		bne.s	.store
		clr.b	RX_gotXOFF(a0)		; host let us go again
		bra.s	.kick

.store:
		move.w	RX_IOREC+IOREC_head(a0),d1
		bsr.w	wrapin
		cmp.w	RX_IOREC+IOREC_tail(a0),d1
		beq.s	.exit			; buffer full, drop the byte
		bsr.w	iorecput

		tst.b	RX_flowctl(a0)
		beq.s	.exit

		move.w	RX_IOREC+IOREC_head(a0),d0
		sub.w	RX_IOREC+IOREC_tail(a0),d0
		bpl.s	.nowrap
		add.w	RX_IOREC+IOREC_size(a0),d0	; unwrap the ring
.nowrap:
		cmp.w	RX_IOREC+IOREC_high(a0),d0
		blt.s	.exit			; below the high water mark
		tst.b	RX_sentXOFF(a0)
		bne.s	.exit			; already asked them to stop

		move.b	#-1,RX_sentXOFF(a0)
		move.b	#XOFF,RX_pending(a0)

.kick:
		tst.b	MFP_TSR(a2)
		bpl.s	.exit			; transmitter busy, send it later
		bsr.s	iorecout

.exit:
		bclr	#MFP_ISRB_RXFULL,MFP_ISRB(a2)
		movem.l	(sp)+,d0-d1/a0-a2
		rte

*-----------------------------------------------------------------------------
*	txrint -- MFP "transmit buffer empty" interrupt
*
*	Hand the transmitter its next byte, if any.
*-----------------------------------------------------------------------------

txrint:
		movem.l	d0-d1/a0-a2,-(sp)
		lea	MFP_BASE,a2
		bsr.s	iorecout
		bclr	#MFP_ISRB_TXEMPTY,MFP_ISRB(a2)
		movem.l	(sp)+,d0-d1/a0-a2
		rte

*-----------------------------------------------------------------------------
*	iorecout -- push the next byte out of the MFP
*
*	Expects a2 = MFP_BASE.  A queued flow control byte always jumps the
*	queue; ordinary output is suppressed entirely while the host has us
*	held off with an XOFF.
*-----------------------------------------------------------------------------

iorecout:
		movea.l	VT100Vars,a0
		move.b	RX_flowctl(a0),d0
		and.b	RX_gotXOFF(a0),d0
		bne.s	.blocked		; held off by the host

		move.b	RX_pending(a0),d0
		beq.s	.fromqueue
		clr.b	RX_pending(a0)		; send XON/XOFF first
		bra.s	.write

.fromqueue:
		movea.l	VT100Vars,a0
		adda.l	#TX_IOREC,a0
		move.w	IOREC_head(a0),d0
		cmp.w	IOREC_tail(a0),d0
		beq.s	.blocked		; nothing to send
		bsr.s	iorecget

.write:
		tst.b	MFP_TSR(a2)		; wait for the shift register
		bpl.s	.write
		movea.l	VT100Vars,a0
		move.b	MFP_TSR(a2),RX_tsr(a0)
		move.b	d0,MFP_UDR(a2)
.blocked:
		rts

*-----------------------------------------------------------------------------
*	iorecput -- store d0.b into the ring buffer at a0
*
*	Spins while the buffer is full.  Callers that must not block test
*	for room themselves before calling.
*-----------------------------------------------------------------------------

iorecput:
		move.w	IOREC_head(a0),d1
		bsr.s	wrapin
.wait:
		cmp.w	IOREC_tail(a0),d1
		beq.s	.wait			; full: wait for a reader
		move.w	IOREC_head(a0),d1
		movea.l	IOREC_buf(a0),a1
		move.b	d0,0(a1,d1.w)
		bsr.s	wrapin
		move.w	d1,IOREC_head(a0)
		rts

*-----------------------------------------------------------------------------
*	iorecget -- fetch the next byte of the ring buffer at a0 into d0
*
*	Spins while the buffer is empty.
*-----------------------------------------------------------------------------

iorecget:
		move.w	IOREC_tail(a0),d1
		cmp.w	IOREC_head(a0),d1
		beq.s	iorecget		; empty: wait for a writer
		movea.l	IOREC_buf(a0),a1
		moveq	#0,d0
		move.b	0(a1,d1.w),d0
		bsr.s	wrapin
		move.w	d1,IOREC_tail(a0)
		rts

*-----------------------------------------------------------------------------
*	wrapin -- advance d1 by one, wrapping at the end of the buffer at a0
*-----------------------------------------------------------------------------

wrapin:
		addq.w	#1,d1
		cmp.w	IOREC_size(a0),d1
		blt.s	.done
		moveq	#0,d1
.done:
		rts

		end
