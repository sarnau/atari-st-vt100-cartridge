/*
 *	setupc.c -- the SET-UP C screen: function key definitions
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Not a DEC screen at all -- the VT100 has no programmable function
 *	keys.  This one lets the twenty ST function keys (F1 to F10, plain
 *	and shifted) each carry up to 64 characters, edited in place.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

#define SAVE_MODE_SETUP_MODE_C	3

#define SCANCODE_5		6
#define SCANCODE_0		11
#define SCANCODE_R		19
#define SCANCODE_A		30
#define SCANCODE_S		31
#define SCANCODE_UP		72
#define SCANCODE_DOWN		80
#define SCANCODE_UNDO		97
#define SCANCODE_HELP		98

#define FIRST_FKEY_LINE		5	/* screen line of F1		*/
#define LAST_FKEY_LINE		24	/* screen line of F20		*/
#define FKEY_TEXT_COLUMN	6	/* where the definition starts	*/

/*
 *	setup_mode_c_function_keys -- draw the screen and run its key loop
 */
setup_mode_c_function_keys()
{
	short	fkey;

	VT52_send_esc_E_clear_screen();

	VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
	display_setup_mode_X('C');
	VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
	display_setup_mode_X('C');
	setup_mode_to_exit_press_help();

	VT100Vars->exitSetupMode_C = NO;

	v_curaddress(VT100Vars->vdi_vhandle, 4, 1);
	print_string("FUNCTION KEY DEFINITIONS");

	/*
	 *	F1 to F9 -- the label is five characters wide, so the single
	 *	digit ones get a leading space to line up with the rest.
	 */
	for (fkey = 0; fkey < 9; fkey++) {
		v_curaddress(VT100Vars->vdi_vhandle, fkey + FIRST_FKEY_LINE, 1);
		VT52_send_esc_p_reverse_video();
		print_string(" F");
		print_char_with_doublewide(fkey + '1');
		print_string(": ");
		VT52_send_esc_q_normal_video();
		print_with_ctrl_chars(VT100Vars->fkeyTable[fkey]);
	}

	/*
	 *	F10 to F19.
	 */
	for (fkey = 0; fkey < 10; fkey++) {
		v_curaddress(VT100Vars->vdi_vhandle, fkey + 14, 1);
		VT52_send_esc_p_reverse_video();
		print_string("F1");
		print_char_with_doublewide(fkey + '0');
		print_string(": ");
		VT52_send_esc_q_normal_video();
		print_with_ctrl_chars(VT100Vars->fkeyTable[fkey + 9]);
	}

	/*
	 *	And F20 on the last line.
	 */
	v_curaddress(VT100Vars->vdi_vhandle, LAST_FKEY_LINE, 1);
	VT52_send_esc_p_reverse_video();
	print_string("F20: ");
	VT52_send_esc_q_normal_video();
	print_with_ctrl_chars(VT100Vars->fkeyTable[19]);

	v_curaddress(VT100Vars->vdi_vhandle, FIRST_FKEY_LINE, FKEY_TEXT_COLUMN);

	for (;;) {
		read_keyboard();

		switch (VT100Vars->keyScancode) {

		case SCANCODE_UNDO:
			VT100Vars->quitTerminal = YES;
			/* fall through */
		case SCANCODE_HELP:
			setup_mode_exit();
			break;

		case SCANCODE_UP:
			LINEA_get_cursor_position();
			if (VT100Vars->cursorLine > FIRST_FKEY_LINE)
				VT52_send_esc_A_cursor_up();
			break;

		case SCANCODE_DOWN:
			LINEA_get_cursor_position();
			if (VT100Vars->cursorLine < LAST_FKEY_LINE)
				VT52_send_esc_B_cursor_down();
			break;

		case SCANCODE_5:		/* back to SET-UP B	*/
			VT100Vars->exitSetupMode_B = YES;
			VT100Vars->exitSetupMode_C = YES;
			break;

		case SCANCODE_0:		/* reset		*/
			VT100Vars->resetEmulator = YES;
			setup_mode_exit();
			break;

		case SCANCODE_S:		/* save settings	*/
			if (VT100Vars->keyASCII == 'S' ||
			    VT100Vars->keyASCII == 0x13)
				save_settings(SAVE_MODE_SETUP_MODE_C);
			break;

		case SCANCODE_R:		/* recall settings	*/
			if (VT100Vars->keyASCII == 'R' ||
			    VT100Vars->keyASCII == 0x12)
				load_settings();
			setup_mode_exit();
			break;

		case SCANCODE_A:		/* edit this definition	*/
			if (VT100Vars->keyASCII == 'A') {
				LINEA_get_cursor_position();
				VT52_send_esc_K_erase_to_end_of_line();

				VT100Vars->setupC_fkeyIndex =
					VT100Vars->cursorLine - FIRST_FKEY_LINE;
				enter_answer_back_message(
					VT100Vars->fkeyTable[VT100Vars->setupC_fkeyIndex]);

				/*
				 *	Redraw the line, because the editor
				 *	echoed the control characters as
				 *	themselves rather than in reverse
				 *	video.
				 */
				v_curaddress(VT100Vars->vdi_vhandle,
					     VT100Vars->cursorLine,
					     FKEY_TEXT_COLUMN);
				VT52_send_esc_K_erase_to_end_of_line();
				print_with_ctrl_chars(
					VT100Vars->fkeyTable[VT100Vars->setupC_fkeyIndex]);
				v_curaddress(VT100Vars->vdi_vhandle,
					     VT100Vars->cursorLine,
					     FKEY_TEXT_COLUMN);
			}
			break;
		}

		if (VT100Vars->exitSetupMode_C != NO)
			return;
	}
}
