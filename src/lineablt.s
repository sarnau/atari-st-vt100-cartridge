*-----------------------------------------------------------------------------
*	lineablt.s -- Line-A text output and the font doubling routines
*
*	Atari ST Terminal Emulator / Dec VT100, Version 1.8
*	Copyright 1985,1986 Atari Corp.
*
*	The double width and double height character cells the VT100 needs
*	do not exist in the ST system fonts, so they are generated into RAM
*	at start-up by stretching the 8x8 and 8x16 fonts.  Both fonts are
*	stored in the standard GEM "form" layout: one long strip 256
*	characters wide, so consecutive scan lines of the same character are
*	128 bytes (8x8) or 256 bytes (8x16) apart.
*-----------------------------------------------------------------------------

		include	"atari.i"

		section	text

		xdef	font_convert_double_width,font_convert_double_height
		xdef	LINEA_Text_block_transfer,LINEA_Initialization

*-----------------------------------------------------------------------------
*	font_convert_double_width -- stretch a font horizontally
*
*	    void font_convert_double_width(byte *in, byte *out, short height)
*
*	Every input byte becomes two output bytes: the high nibble expands
*	into the byte at out, the low nibble into the byte 128 further on.
*	Since a form row is 256 bytes wide and the source is only 128, the
*	two halves of the doubled character land side by side, which is
*	exactly what a 16 pixel wide cell looks like.
*-----------------------------------------------------------------------------

font_convert_double_width:
		movem.l	d0-d4/a0-a1,-(sp)
		movea.l	32(sp),a0		; a0 = source font
		movea.l	36(sp),a1		; a1 = destination font
		move.w	40(sp),d0		; d0 = scan lines
		moveq	#$0F,d4
		bra.s	.newrow

.pixel:
		move.b	(a0)+,d2
		move.b	d2,d3
		lsr.b	#4,d2			; d2 = high nibble
		and.b	d4,d3			; d3 = low nibble
		move.b	doubleBits(pc,d3.w),128(a1)
		move.b	doubleBits(pc,d2.w),(a1)+
.innerdbf:
		dbf	d1,.pixel

		lea	128(a0),a0		; skip the half row we consumed
		lea	128(a1),a1		; and the half row we filled in
.newrow:
		move.w	#128,d1			; 128 bytes to a source row
		dbf	d0,.innerdbf		; start the next row through dbf

		movem.l	(sp)+,d0-d4/a0-a1
		rts

*
*	Every nibble value, with each bit doubled.
*
doubleBits:
		dc.b	%00000000,%00000011,%00001100,%00001111
		dc.b	%00110000,%00110011,%00111100,%00111111
		dc.b	%11000000,%11000011,%11001100,%11001111
		dc.b	%11110000,%11110011,%11111100,%11111111

*-----------------------------------------------------------------------------
*	font_convert_double_height -- stretch a font vertically
*
*	    void font_convert_double_height(long *in, long *top,
*					    long *bottom, short height)
*
*	Each source scan line is written twice, so half the source produces
*	a full sized cell.  The first pass fills the top half font from the
*	upper half of every character, the second pass fills the bottom half
*	font from where the first pass left off.
*-----------------------------------------------------------------------------

font_convert_double_height:
		movem.l	d0-d4/a0-a2,-(sp)
		movea.l	36(sp),a0		; a0 = source font
		movea.l	40(sp),a1		; a1 = top half font
		movea.l	44(sp),a2		; a2 = bottom half font
		move.w	48(sp),d0
		lsr.w	#1,d0			; d0 = half the scan lines
		move.w	d0,d2
		moveq	#1,d3			; two passes to make
		bra.s	.newrow

.copy:
		move.l	(a0)+,d4
		move.l	d4,256(a1)		; the same line, twice
		move.l	d4,(a1)+
.innerdbf:
		dbf	d1,.copy

		lea	256(a1),a1		; skip the row we duplicated
.newrow:
		moveq	#64,d1			; 64 longs to a row
		dbf	d2,.innerdbf		; start the next row through dbf

		movea.l	a2,a1			; second pass: the bottom half
		move.w	d0,d2
		dbf	d3,.newrow

		movem.l	(sp)+,d0-d4/a0-a2
		rts

*-----------------------------------------------------------------------------
*	LINEA_Text_block_transfer -- draw a string with the Line-A blitter
*
*	    void LINEA_Text_block_transfer(short font, char *str,
*					   short destX, short destY,
*					   LINEA *linea, FONT_HDR **fontHeader)
*
*	Used for the SET-UP screens and the status line, where proportional
*	system text is wanted rather than the terminal font.  "font" is a
*	byte offset into the fontHeader table, not an index.
*-----------------------------------------------------------------------------

LINEA_Text_block_transfer:
		movea.l	14(sp),a0		; a0 = Line-A variables
		move.w	#$10,36(a0)		; wrt_mode
		clr.w	90(a0)			; style
		clr.w	102(a0)			; scale
		move.w	#15,106(a0)		; text_fg

		movea.l	18(sp),a1		; a1 = font header table
		move.w	4(sp),d0		; d0 = byte offset of the font
		movea.l	0(a1,d0.w),a1		; a1 = FONT_HDR *

		move.l	76(a1),84(a0)		; fbase  = font->dat_table
		move.w	#256,88(a0)		; fwidth = one form row
		move.w	10(sp),76(a0)		; destx
		move.w	12(sp),78(a0)		; desty

		movea.l	6(sp),a2		; a2 = the string
.next:
		moveq	#0,d0
		movea.l	14(sp),a0
		move.b	(a2)+,d0
		beq.s	.done

		movea.l	72(a1),a3		; a3 = font->off_table
		sub.w	36(a1),d0		; ... minus font->first_ade
		lsl.w	#1,d0
		move.w	0(a3,d0.w),72(a0)	; sourcex = off_table[c]
		move.w	2(a3,d0.w),d0
		sub.w	72(a0),d0
		move.w	d0,80(a0)		; delx = width of the glyph
		clr.w	74(a0)			; sourcey
		move.w	82(a1),82(a0)		; dely = font->form_height

		movem.l	a1-a2,-(sp)
		dc.w	$A008			; Line-A TEXTBLT
		movem.l	(sp)+,a1-a2
		bra.s	.next
.done:
		rts

*-----------------------------------------------------------------------------
*	LINEA_Initialization -- open Line-A
*
*	    LINEA *LINEA_Initialization(FONT_HDR **fontHeader)
*
*	The Line-A init opcode returns the variable block in a0 and the
*	three entry system font header chain in a1; both are what we want.
*-----------------------------------------------------------------------------

LINEA_Initialization:
		movea.l	4(sp),a3		; a3 = where to put the fonts
		movem.l	d1-d2/a0-a2,-(sp)
		dc.w	$A000			; Line-A INIT
		move.l	a0,d0			; return the variable block
		move.l	a1,(a3)			; and hand back the font chain
		movem.l	(sp)+,d1-d2/a0-a2
		rts

		end
