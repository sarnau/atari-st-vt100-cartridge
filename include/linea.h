/*
 *	linea.h -- the Line-A variable block
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	The Line-A initialisation opcode returns a pointer to v_planes.
 *	Everything the text cursor needs lives in the 46 bytes below that
 *	pointer, everything the blitter needs lives above it.  We keep the
 *	pointer the way Line-A hands it to us and reach the lower half by
 *	indexing backwards, which is why LINEA_NEG has to be exactly 46
 *	bytes long.
 */

#ifndef LINEA_H
#define LINEA_H

#include "atari.h"

/*
 *	Below the Line-A pointer: the text cursor and the system font.
 */
typedef struct {
	short	 v_cel_ht;		/* -46  cell height in pixels	*/
	short	 v_cel_mx;		/* -44  highest column		*/
	short	 v_cel_my;		/* -42  highest line		*/
	short	 v_cel_wr;		/* -40  bytes per text line	*/
	short	 v_col_bg;		/* -38  background colour	*/
	short	 v_col_fg;		/* -36  foreground colour	*/
	byte	*v_cur_ad;		/* -34  cursor address		*/
	short	 v_cur_off;		/* -30  cursor offset		*/
	short	 v_cur_x;		/* -28  cursor column		*/
	short	 v_cur_y;		/* -26  cursor line		*/
	byte	 v_period;		/* -24  cursor blink rate	*/
	byte	 v_cur_ct;		/* -23  cursor blink timer	*/
	byte	*v_fnt_ad;		/* -22  monospaced font data	*/
	short	 v_fnt_nd;		/* -18  last character		*/
	short	 v_fnt_st;		/* -16  first character		*/
	short	 v_fnt_wd;		/* -14  font form width		*/
	short	 v_rez_hz;		/* -12  horizontal resolution	*/
	short	*v_off_ad;		/* -10  offset table		*/
	short	 reserved;		/*  -6				*/
	short	 v_rez_vt;		/*  -4  vertical resolution	*/
	short	 bytes_lin;		/*  -2  bytes per scan line	*/
} LINEA_NEG;

/*
 *	At and above the Line-A pointer: the blitter parameters.
 */
typedef struct {
	short	 v_planes;		/*   0				*/
	short	 v_lin_wr;		/*   2				*/
	short	*contrl;		/*   4				*/
	short	*intin;			/*   8				*/
	short	*ptsin;			/*  12				*/
	short	*intout;		/*  16				*/
	short	*ptsout;		/*  20				*/
	short	 fg_bp_1;		/*  24				*/
	short	 fg_bp_2;		/*  26				*/
	short	 fg_bp_3;		/*  28				*/
	short	 fg_bp_4;		/*  30				*/
	short	 lstlin;		/*  32				*/
	uword	 ln_mask;		/*  34				*/
	short	 wrt_mode;		/*  36				*/
	short	 x1;			/*  38				*/
	short	 y1;			/*  40				*/
	short	 x2;			/*  42				*/
	short	 y2;			/*  44				*/
	void	*patptr;		/*  46				*/
	uword	 patmsk;		/*  50				*/
	short	 multifill;		/*  52				*/
	short	 clip;			/*  54				*/
	short	 xmn_clip;		/*  56				*/
	short	 ymn_clip;		/*  58				*/
	short	 xmx_clip;		/*  60				*/
	short	 ymx_clip;		/*  62				*/
	short	 xacc_dda;		/*  64				*/
	short	 dda_inc;		/*  66				*/
	short	 t_sclsts;		/*  68				*/
	short	 mono_status;		/*  70				*/
	short	 sourcex;		/*  72				*/
	short	 sourcey;		/*  74				*/
	short	 destx;			/*  76				*/
	short	 desty;			/*  78				*/
	short	 delx;			/*  80				*/
	short	 dely;			/*  82				*/
	void	*fbase;			/*  84				*/
	short	 fwidth;		/*  88				*/
	short	 style;			/*  90				*/
	uword	 litemask;		/*  92				*/
	uword	 skewmask;		/*  94				*/
	short	 weight;		/*  96				*/
	short	 r_off;			/*  98				*/
	short	 l_off;			/* 100				*/
	short	 scale;			/* 102				*/
	short	 chup;			/* 104				*/
	short	 text_fg;		/* 106				*/
	void	*scrtchp;		/* 108				*/
	short	 scrpt2;		/* 112				*/
	short	 text_bg;		/* 114				*/
	short	 copy_tran;		/* 116				*/
	void	*fill_abort;		/* 118				*/
} LINEA;

/*
 *	Reaching the variables below the Line-A pointer.
 */
#define LINEA_LOW(p)	(((LINEA_NEG *)(p))[-1])

/*
 *	In lineablt.s.
 */
extern LINEA	*LINEA_Initialization();
extern void	 LINEA_Text_block_transfer();
extern void	 font_convert_double_width();
extern void	 font_convert_double_height();

/*
 *	In linea.c.
 */
extern void	LINEA_get_cursor_position();
extern void	LINEA_set_max_cursor_line();
extern void	LINEA_set_monospace_font();

#endif	/* LINEA_H */
