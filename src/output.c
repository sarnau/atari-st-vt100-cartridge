/*
 *	output.c -- putting characters on the screen and down the line
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 */

#include "atari.h"
#include "vt100.h"
#include "linea.h"

/*
 *	print_char_with_doublewide -- send one character to the console
 *
 *	A double width or double height cell is 16 pixels wide, so it takes
 *	two console characters: the left half is the character itself, the
 *	right half is the same code with bit 7 set.  The generated fonts are
 *	laid out to match, with the right half of every glyph stored 128
 *	character positions further along.
 *
 *	While an escape sequence is being echoed the cell stays single
 *	width, otherwise the escape character itself would be doubled.
 */
print_char_with_doublewide(ch)
char	ch;
{
	if (VT100Vars->printWithEsc == YES) {
		if (VT100Vars->vt100_font == VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT) {
			device_send_byte(CON, ch);
		} else {
			device_send_byte(SCREEN, ch);
			device_send_byte(SCREEN, ch | 0x80);
		}
	} else if (VT100Vars->vt100_font == VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT ||
		   VT100Vars->escDetected != NO) {
		device_send_byte(CON, ch);
	} else {
		device_send_byte(SCREEN, ch);
		device_send_byte(SCREEN, ch | 0x80);
	}
}

/*
 *	print_string -- write a string to the screen
 */
print_string(str)
register char	*str;
{
	for (; *str != 0; str++)
		print_char_with_doublewide(*str);
}

/*
 *	VT100_send_str -- write a string to wherever the terminal is pointed
 *
 *	In local mode the emulator's "output" is its own screen, so the
 *	answerback message and the report sequences come out here.
 */
VT100_send_str(str)
register char	*str;
{
	for (; *str != 0; str++) {
		if (VT100Vars->device == CON)
			print_char_with_doublewide(*str);
		else
			device_send_byte(VT100Vars->device, *str);
	}
}

/*
 *	rs232_send_str -- write a string to the serial line, come what may
 */
rs232_send_str(str)
register char	*str;
{
	for (; *str != 0; str++)
		device_send_byte(AUX, *str);
}

/*
 *	print_with_ctrl_chars -- write a string showing the control codes
 *
 *	Anything outside the printable range is shown as the corresponding
 *	letter in reverse video, so that a function key definition holding
 *	an escape appears as a reverse video "[".  Used by the SET-UP C
 *	screen.
 */
print_with_ctrl_chars(str)
register char	*str;
{
	for (; *str != 0; str++) {
		if (*str < ' ' || *str > '~') {
			VT52_send_esc_p_reverse_video();
			device_send_byte(SCREEN, *str + '@');
			VT52_send_esc_q_normal_video();
		} else {
			device_send_byte(SCREEN, *str);
		}
	}
}

/*
 *	strcat -- append source to destination
 */
strcat(destination, source)
char	*destination;
char	*source;
{
	short	i;
	short	pos;
	char	ch;

	i = 0;
	for (pos = 0; destination[pos] != 0; pos++)
		;
	do {
		ch = source[i];
		destination[pos] = ch;
		i++;
		pos++;
	} while (ch != 0);
}

/*
 *	read_keyboard -- wait for a key and take it apart
 *
 *	Bconin() on the console returns the shift state in the top byte, the
 *	scan code in the next one and the ASCII code at the bottom.  The
 *	shift state is only there because the emulator sets the KBSHIFT bit
 *	in _conterm at start-up.
 */
read_keyboard()
{
	long	key;

	key = device_get_byte(CON);
	VT100Vars->keyKbshift  = (byte)(key >> 24);
	VT100Vars->keyScancode = (byte)(key >> 16);
	VT100Vars->keyASCII    = (char)key;
}

/*
 *	erase_line -- blank the message line of the SET-UP screens
 */
erase_line()
{
	VT52_send_esc_j_save_cursor_position();
	v_curaddress(VT100Vars->vdi_vhandle, 22, 1);
	print_string("                                           ");
	VT52_send_esc_k_restore_cursor_position();
}

/*
 *	print_123567890 -- the column ruler of the SET-UP A tab screen
 */
print_123567890()
{
	char	ch;

	for (ch = '1'; ch < ':'; ch++)
		device_send_byte(CON, ch);
	device_send_byte(CON, '0');
}
