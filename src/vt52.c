/*
 *	vt52.c -- driving the ST's own VT52 console
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	The emulator does not paint characters itself.  It hands them to the
 *	ST's built-in VT52 console driver, which is fast because it goes
 *	through Line-A.  Everything the emulator wants the screen to do is
 *	therefore expressed as a VT52 escape sequence, sent with Bconout()
 *	to the CON: device.
 *
 *	Do not confuse these with the VT52 sequences the emulator *accepts*
 *	from the host -- those are handled by the parser in vt100.c.  These
 *	are the ones it *emits*, downwards, to the hardware.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

/*
 *	Cursor movement.
 */
VT52_send_esc_A_cursor_up()
{
	print_string("\033A");
}

VT52_send_esc_B_cursor_down()
{
	print_string("\033B");
}

VT52_send_esc_C_cursor_right()
{
	print_string("\033C");
}

VT52_send_esc_D_cursor_left()
{
	print_string("\033D");
}

VT52_send_esc_E_clear_screen()
{
	print_string("\033E");
}

VT52_send_esc_H_home()
{
	print_string("\033H");
}

VT52_send_esc_K_erase_to_end_of_line()
{
	print_string("\033K");
}

/*
 *	ESC Y takes the row and the column biased by a space, and they have
 *	to go out raw rather than through the double width filter.
 */
VT52_send_esc_Y_direct_cursor_address(x, y)
short	x;
short	y;
{
	print_string("\033Y");
	device_send_byte(CON, (char)x);
	device_send_byte(CON, (char)y);
}

VT52_send_esc_j_save_cursor_position()
{
	print_string("\033j");
}

VT52_send_esc_k_restore_cursor_position()
{
	print_string("\033k");
}

/*
 *	ESC p turns reverse video on, ESC q turns it off again.  The two
 *	are always used in pairs, so the second one carries the name of the
 *	first: whichever one is called, the effect is "toggle".
 */
VT52_send_esc_p_reverse_video()
{
	print_string("\033p");
}

VT52_send_esc_q_normal_video()
{
	print_string("\033q");
}

/*
 *	Hiding the cursor also parks it, so that turning it back on later
 *	puts it where it was.
 */
VT52_send_esc_f_cursor_off()
{
	VT52_send_esc_j_save_cursor_position();
	print_string("\033f");
}

VT52_send_esc_e_cursor_on()
{
	VT52_send_esc_k_restore_cursor_position();
	print_string("\033e");
}

/*
 *	The 25th line
 *
 *	The console driver will not let the cursor onto the status line, so
 *	the emulator lifts the limit for as long as it needs to write there
 *	and puts it straight back afterwards.
 */
set_maxline_25()
{
	VT100Vars->saveMaxLine = VT100Vars->maxLine;
	VT100Vars->maxLine = 25;
	LINEA_set_max_cursor_line();
}

reset_maxline()
{
	VT52_send_esc_e_cursor_on();
	VT100Vars->maxLine = VT100Vars->saveMaxLine;
	LINEA_set_max_cursor_line();
}

/*
 *	erase_status_line -- blank the 25th line
 */
erase_status_line()
{
	set_maxline_25();
	VT52_send_esc_f_cursor_off();
	v_curaddress(VT100Vars->vdi_vhandle, 25, 1);
	VT52_send_esc_K_erase_to_end_of_line();
	reset_maxline();
}
