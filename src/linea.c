/*
 *	linea.c -- talking to the Line-A text cursor
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Ordinary characters are printed with Bconout() so that the fast
 *	Line-A text output in the ROM does the work.  That means the cursor
 *	position, the bottom line of the screen and the font in use all have
 *	to be poked into the Line-A variables directly -- there is no BIOS
 *	call for any of it.
 */

#include "atari.h"
#include "linea.h"
#include "vt100.h"

/*
 *	LINEA_get_cursor_position -- read the text cursor back out of Line-A
 *
 *	Line-A counts from zero, the emulator counts from one.
 */
LINEA_get_cursor_position()
{
	VT100Vars->cursorColumn = LINEA_LOW(VT100Vars->linea).v_cur_x + 1;
	VT100Vars->cursorLine   = LINEA_LOW(VT100Vars->linea).v_cur_y + 1;
}

/*
 *	LINEA_set_max_cursor_line -- tell Line-A where the screen ends
 *
 *	Raising this to 25 is how the status line is made reachable; see
 *	set_maxline_25() in vt52.c.
 */
LINEA_set_max_cursor_line()
{
	LINEA_LOW(VT100Vars->linea).v_cel_my = VT100Vars->maxLine - 1;
}

/*
 *	LINEA_set_monospace_font -- point Line-A at the font we want
 *
 *	font_base_table is font_base_8 or font_base_16 depending on the
 *	character cell height; indexing it by the current double width /
 *	double height mode and then by the active character set gives the
 *	bitmap Line-A should draw from.
 */
LINEA_set_monospace_font()
{
	VT100_CHARACTER_SET	character_set;

	if (VT100Vars->vt100_character_set_g0_selected == NO)
		character_set = VT100Vars->vt100_character_set_g1;
	else
		character_set = VT100Vars->vt100_character_set_g0;

	LINEA_LOW(VT100Vars->linea).v_fnt_ad =
		VT100Vars->font_base_table[VT100Vars->vt100_font][character_set];
}
