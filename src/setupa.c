/*
 *	setupa.c -- the SET-UP A screen, and the pieces all three screens share
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	SET-UP A is the tab stop ruler.  The three SET-UP screens are nested
 *	rather than chained: A calls B, B calls C, and each of them has its
 *	own exit flag so that HELP pressed three levels down unwinds all the
 *	way back to the terminal.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

#define SAVE_MODE_SETUP_MODE_A	1

/*
 *	Scan codes.  The digit keys select the SET-UP items, so they are
 *	spelled out here rather than being matched on their ASCII codes --
 *	that way SHIFT and CONTROL versions work too.
 */
#define SCANCODE_2		3
#define SCANCODE_3		4
#define SCANCODE_4		5
#define SCANCODE_5		6
#define SCANCODE_6		7
#define SCANCODE_7		8
#define SCANCODE_8		9
#define SCANCODE_9		10
#define SCANCODE_0		11
#define SCANCODE_BACKSPACE	14
#define SCANCODE_TAB		15
#define SCANCODE_R		19
#define SCANCODE_RETURN		28
#define SCANCODE_A		30
#define SCANCODE_S		31
#define SCANCODE_SPACE		57
#define SCANCODE_UP		72
#define SCANCODE_LEFT		75
#define SCANCODE_RIGHT		77
#define SCANCODE_DOWN		80
#define SCANCODE_UNDO		97
#define SCANCODE_HELP		98

/*
 *	display_setup_mode_X -- the "SET-UP x" banner
 *
 *	Called twice, once with the font set to the top half of a double
 *	height cell and once with the bottom half, which is how the VT100
 *	draws its own banner.
 */
display_setup_mode_X(setupMode)
char	setupMode;
{
	LINEA_set_monospace_font();
	print_string("SET-UP ");
	print_char_with_doublewide(setupMode);
	device_send_byte(CON, CR);
	VT100_cursor_down_scroll();
}

/*
 *	setup_mode_to_exit_press_help -- the reminder under the banner
 */
setup_mode_to_exit_press_help()
{
	VT100Vars->vt100_font = VT100_FONT_DOUBLE_WIDTH_SINGLE_HEIGHT;
	LINEA_set_monospace_font();
	print_string("TO EXIT PRESS 'HELP'");
	VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
	LINEA_set_monospace_font();
}

/*
 *	setup_mode_exit -- leave all three SET-UP screens at once
 */
setup_mode_exit()
{
	VT100Vars->exitSetupMode_A = YES;
	VT100Vars->exitSetupMode_B = YES;
	VT100Vars->exitSetupMode_C = YES;
}

/*
 *	enter_answer_back_message -- read the answerback message
 *
 *	The first character typed is the delimiter, exactly as on a real
 *	VT100: whatever it is, typing it again ends the message.  Control
 *	characters are echoed in reverse video so that they can be seen.
 *
 *	The loop runs to 64 characters but answerBackMessage only holds 20,
 *	so a long message writes past the end of it and into the tab stops
 *	that follow.
 */
enter_answer_back_message(answerBackMessage)
char	*answerBackMessage;
{
	byte	delimiter;
	byte	ch;
	short	i;

	print_string("= ");
	delimiter = (byte)device_get_byte(CON) & 0x7F;
	device_send_byte(CON, delimiter);

	for (i = 0; i < 64; i++) {
		ch = (byte)device_get_byte(CON) & 0x7F;
		if (ch == delimiter)
			break;
		answerBackMessage[i] = ch;
		if (answerBackMessage[i] < ' ' || answerBackMessage[i] == DEL) {
			VT52_send_esc_p_reverse_video();
			device_send_byte(CON, ch + '@');
			VT52_send_esc_q_normal_video();
		} else {
			device_send_byte(CON, answerBackMessage[i]);
		}
	}
	for (; i < 64; i++)
		answerBackMessage[i] = 0;
}

/*
 *	get_filename -- read a file name for buffer capture or file send
 *
 *	Line editing is just backspace; anything below a space other than
 *	backspace and DEL is ignored, and RETURN ends the name because the
 *	loop condition tests the character that was just stored.
 */
get_filename()
{
	short	i;

	print_string("Enter Filename: ");
	i = 0;
	do {
		VT100Vars->filename[i] = (byte)device_get_byte(CON) & 0x7F;

		if (VT100Vars->filename[i] < ' ' ||
		    VT100Vars->filename[i] == DEL) {
			if ((VT100Vars->filename[i] == DEL ||
			     VT100Vars->filename[i] == BS) && i != 0) {
				device_send_byte(CON, BS);
				device_send_byte(CON, ' ');
				device_send_byte(CON, BS);
				i--;
			}
		} else {
			device_send_byte(CON, VT100Vars->filename[i]);
			i++;
		}
	} while (i < 64 && VT100Vars->filename[i] != CR);

	for (; i < 64; i++)
		VT100Vars->filename[i] = 0;

	print_string("\r\n");
}

/*
 *	setup_mode_draw_tabs -- paint the SET-UP A screen
 *
 *	Line 23 carries a 'T' under every tab stop, line 24 is a ruler made
 *	of alternating normal and reverse video groups of ten digits.
 */
setup_mode_draw_tabs()
{
	short	i;

	VT52_send_esc_E_clear_screen();

	VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
	display_setup_mode_X('A');
	VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
	display_setup_mode_X('A');
	setup_mode_to_exit_press_help();

	v_curaddress(VT100Vars->vdi_vhandle, 23, 1);
	for (i = 1; i < 81; i++) {
		if (VT100Vars->tabs[i] != 0) {
			v_curaddress(VT100Vars->vdi_vhandle, 23, i);
			device_send_byte(CON, 'T');
		}
	}

	v_curaddress(VT100Vars->vdi_vhandle, 24, 1);
	for (i = 0; i < 4; i++) {
		VT52_send_esc_p_reverse_video();
		print_123567890();
		VT52_send_esc_q_normal_video();
		print_123567890();
	}
	VT52_send_esc_p_reverse_video();

	v_curaddress(VT100Vars->vdi_vhandle, 23, 1);
}

/*
 *	setup_mode_a_tabs -- the SET-UP A key loop
 */
setup_mode_a_tabs()
{
	short	i;
	BOOLs	eraseLineFlag;

	setup_mode_draw_tabs();
	eraseLineFlag = NO;
	VT100Vars->exitSetupMode_A = NO;

	for (;;) {
		read_keyboard();

		/*
		 *	Any key clears the message left by the previous one.
		 */
		if (eraseLineFlag != NO) {
			erase_line();
			eraseLineFlag = NO;
		}

		switch (VT100Vars->keyScancode) {

		case SCANCODE_UNDO:
			VT100Vars->quitTerminal = YES;
			/* fall through */
		case SCANCODE_HELP:
			VT100Vars->exitSetupMode_A = YES;
			break;

		case SCANCODE_UP:
		case SCANCODE_DOWN:
			/*
			 *	The VT100 uses these for screen brightness.
			 */
			VT52_send_esc_j_save_cursor_position();
			v_curaddress(VT100Vars->vdi_vhandle, 22, 1);
			print_string("USE THE MONITOR CONTROLS                  ");
			eraseLineFlag = YES;
			VT52_send_esc_k_restore_cursor_position();
			break;

		case SCANCODE_BACKSPACE:
		case SCANCODE_LEFT:
			VT52_send_esc_D_cursor_left();
			break;

		case SCANCODE_SPACE:
		case SCANCODE_RIGHT:
			VT52_send_esc_C_cursor_right();
			break;

		case SCANCODE_RETURN:
			device_send_byte(CON, CR);
			break;

		case SCANCODE_TAB:
			VT100_next_tab();
			break;

		case SCANCODE_2:		/* set or clear a tab	*/
			LINEA_get_cursor_position();
			VT100Vars->tabs[VT100Vars->cursorColumn] ^= 1;
			if (VT100Vars->tabs[VT100Vars->cursorColumn] == 0)
				device_send_byte(CON, ' ');
			else
				device_send_byte(CON, 'T');
			LINEA_get_cursor_position();
			v_curaddress(VT100Vars->vdi_vhandle,
				     VT100Vars->cursorLine,
				     VT100Vars->cursorColumn - 1);
			break;

		case SCANCODE_3:		/* clear all tabs	*/
			for (i = 0; i < 81; i++)
				VT100Vars->tabs[i] = 0;
			LINEA_get_cursor_position();
			print_string("\033l");	/* erase the line	*/
			v_curaddress(VT100Vars->vdi_vhandle,
				     VT100Vars->cursorLine,
				     VT100Vars->cursorColumn);
			break;

		case SCANCODE_4:		/* ONLINE / LOCAL	*/
			if (VT100Vars->device == AUX)
				VT100Vars->device = CON;
			else
				VT100Vars->device = AUX;
			if (VT100Vars->statusLineEnabled != NO)
				print_online_status();
			break;

		case SCANCODE_5:		/* on to SET-UP B	*/
			setup_mode_b_flags();
			if (VT100Vars->exitSetupMode_A == NO)
				setup_mode_draw_tabs();
			break;

		case SCANCODE_9:		/* toggle 80/132 columns */
			VT52_send_esc_j_save_cursor_position();
			v_curaddress(VT100Vars->vdi_vhandle, 22, 1);
			print_string("NOT SUPPORTED IN THIS VERSION");
			VT52_send_esc_k_restore_cursor_position();
			break;

		case SCANCODE_0:		/* reset		*/
			VT100Vars->resetEmulator   = YES;
			VT100Vars->exitSetupMode_A = YES;
			break;

		case SCANCODE_S:		/* save settings	*/
			if (VT100Vars->keyASCII == 'S' ||
			    VT100Vars->keyASCII == 0x13)
				save_settings(SAVE_MODE_SETUP_MODE_A,
					      &eraseLineFlag);
			break;

		case SCANCODE_R:		/* recall settings	*/
			if (VT100Vars->keyASCII == 'R' ||
			    VT100Vars->keyASCII == 0x12)
				load_settings();
			VT100Vars->exitSetupMode_A = YES;
			break;
		}

		if (VT100Vars->exitSetupMode_A != NO)
			return;
	}
}
