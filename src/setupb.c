/*
 *	setupb.c -- the SET-UP B screen: the feature switches
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Twenty binary switches shown as a row of 0s and 1s on line 24, in
 *	five groups of four, exactly as on a VT100.  The cursor is parked on
 *	line 23 and its *column* selects which switch the SPACE bar toggles;
 *	line 23 also carries the plain English description of whichever
 *	switch the cursor is currently over, refreshed after every keypress.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

#define SAVE_MODE_SETUP_MODE_B	2

#define SCANCODE_4		5
#define SCANCODE_5		6
#define SCANCODE_6		7
#define SCANCODE_7		8
#define SCANCODE_8		9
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
 *	The column of each switch on line 24.  Group n starts at column
 *	8n + 3, so the four switches of a group are consecutive columns and
 *	there is a four column gap before the next group.
 */
#define SW_SMOOTH_SCROLL	3
#define SW_AUTOREPEAT		4
#define SW_LIGHT_BACKGROUND	5
#define SW_BLINKING_CURSOR	6
#define SW_MARGIN_BELL		11
#define SW_KEYCLICK		12
#define SW_VT100_MODE		13
#define SW_AUTO_XONOFF		14
#define SW_ENGLISH_POUND	19
#define SW_WRAPAROUND		20
#define SW_NEWLINE		21
#define SW_INTERLACE		22
#define SW_EVEN_PARITY		27
#define SW_PARITY_ENABLED	28
#define SW_EIGHT_BITS		29
#define SW_POWER_SWITCHING	30
#define SW_CONTROL_VISIBLE	35
#define SW_STATUS_LINE		36
#define SW_BUFFER_CAPTURE	37
#define SW_FAST_SCROLLING	38

setup_mode_b_flags()
{
	register VT100VarStruct	*vars;
	short	 eraseLineFlag;
	short	 i;
	byte	 flags;
	long	 conf;

	vars = VT100Vars;
	eraseLineFlag = 0;

	/*
	 *	Paint the screen.
	 */
	VT52_send_esc_E_clear_screen();

	vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
	display_setup_mode_X('B');
	vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
	display_setup_mode_X('B');
	setup_mode_to_exit_press_help();

	/*
	 *	The group numbers, one every eight columns.
	 */
	v_curaddress(vars->vdi_vhandle, 24, 1);
	for (i = 0; i < 5; i++) {
		device_send_byte(CON, i + '1');
		LINEA_get_cursor_position();
		v_curaddress(vars->vdi_vhandle, vars->cursorLine,
			     vars->cursorColumn + 7);
	}

	/*
	 *	And the switches themselves, in reverse video.
	 */
	VT52_send_esc_p_reverse_video();

	v_curaddress(vars->vdi_vhandle, 24, SW_SMOOTH_SCROLL);
	device_send_byte(CON, vars->smoothScrolling + '0');
	device_send_byte(CON, vars->autorepeat + '0');
	device_send_byte(CON, vars->lightBackground + '0');
	device_send_byte(CON, vars->blinkingCursor + '0');

	v_curaddress(vars->vdi_vhandle, 24, SW_MARGIN_BELL);
	device_send_byte(CON, vars->marginBellOn + '0');
	device_send_byte(CON, vars->keyclickOn + '0');
	device_send_byte(CON, vars->VT100Mode + '0');
	device_send_byte(CON, vars->autoXONOFF + '0');

	v_curaddress(vars->vdi_vhandle, 24, SW_ENGLISH_POUND);
	device_send_byte(CON, vars->englishPound + '0');
	device_send_byte(CON, vars->wraparoundOn + '0');
	device_send_byte(CON, vars->newlineOn + '0');
	device_send_byte(CON, vars->interlaceMode + '0');

	v_curaddress(vars->vdi_vhandle, 24, SW_EVEN_PARITY);
	device_send_byte(CON, vars->evenParity + '0');
	device_send_byte(CON, vars->parityEnabled + '0');
	device_send_byte(CON, vars->eightBits + '0');
	device_send_byte(CON, vars->powerSwitching + '0');

	v_curaddress(vars->vdi_vhandle, 24, SW_CONTROL_VISIBLE);
	device_send_byte(CON, vars->controlCharactersVisible + '0');
	device_send_byte(CON, vars->statusLineEnabled + '0');
	device_send_byte(CON, vars->bufferCaptureFlag + '0');
	device_send_byte(CON, vars->fastScrolling + '0');

	VT52_send_esc_q_normal_video();

	print_baudrate();
	v_curaddress(vars->vdi_vhandle, 23, 1);

	vars->exitSetupMode_B = NO;

	for (;;) {
		read_keyboard();

		if (eraseLineFlag != 0) {
			erase_line();
			eraseLineFlag = 0;
		}

		switch (vars->keyScancode) {

		case SCANCODE_UNDO:
			vars->quitTerminal = YES;
			/* fall through */
		case SCANCODE_HELP:
			vars->exitSetupMode_A = YES;
			vars->exitSetupMode_B = YES;
			break;

		case SCANCODE_UP:
		case SCANCODE_DOWN:
			VT52_send_esc_j_save_cursor_position();
			v_curaddress(vars->vdi_vhandle, 22, 1);
			print_string("USE THE MONITOR CONTROLS                    ");
			eraseLineFlag = 1;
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

		case SCANCODE_4:		/* ONLINE / LOCAL	*/
			if (vars->device == AUX) {
				vars->device = CON;
				xbios(0x1E, 0x10);	/* Ongibit(): DTR off */
			} else {
				vars->device = AUX;
				xbios(0x1D, 0xEF);	/* Offgibit(): DTR on */
			}
			break;

		case SCANCODE_5:		/* on to SET-UP C	*/
			setup_mode_c_function_keys();
			v_curaddress(vars->vdi_vhandle, 23, 1);
			break;

		case SCANCODE_6:
			/*
			 *	Toggle whichever switch the cursor is over.
			 *	The cursor is on line 23, the switches are on
			 *	line 24, so drop a line first and go back up
			 *	afterwards by addressing line 23 again.
			 *
			 *	Unlike SET-UP A, where SPACE moves the cursor
			 *	and '2' does the toggling, here SPACE still
			 *	moves the cursor and the toggle is on '6'.
			 */
			LINEA_get_cursor_position();
			v_curaddress(vars->vdi_vhandle, vars->cursorLine + 1,
				     vars->cursorColumn);
			VT52_send_esc_p_reverse_video();

			switch (vars->cursorColumn) {

			case SW_SMOOTH_SCROLL:
				vars->smoothScrolling ^= YES;
				if (vars->smoothScrolling == NO)
					VT100_ResetModes(4);
				else
					VT100_SetModes(4);
				device_send_byte(CON, vars->smoothScrolling + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_SMOOTH_SCROLL);
				break;

			case SW_AUTOREPEAT:
				vars->autorepeat ^= YES;
				if (vars->autorepeat == NO)
					VT100_ResetModes(8);
				else
					VT100_SetModes(8);
				device_send_byte(CON, vars->autorepeat + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_AUTOREPEAT);
				break;

			case SW_LIGHT_BACKGROUND:
				vars->lightBackground ^= YES;
				if (vars->lightBackground == NO)
					VT100_ResetModes(5);
				else
					VT100_SetModes(5);
				device_send_byte(CON, vars->lightBackground + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_LIGHT_BACKGROUND);
				break;

			case SW_BLINKING_CURSOR:
				/*
				 *	Not a toggle: the ST console has only
				 *	the one cursor shape, so the switch
				 *	simply snaps back to 1.
				 */
				vars->blinkingCursor = YES;
				device_send_byte(CON, vars->blinkingCursor + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_BLINKING_CURSOR);
				break;

			case SW_MARGIN_BELL:
				gemdos(0x20, 0L);
				flags = read_byte(&_conterm);
				vars->marginBellOn ^= YES;
				if (vars->marginBellOn == NO)
					flags &= 3;
				else
					flags |= CONTERM_SYSTEM_BELL;
				write_byte(&_conterm, flags);
				gemdos(0x20);
				device_send_byte(CON, vars->marginBellOn + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_MARGIN_BELL);
				break;

			case SW_KEYCLICK:
				gemdos(0x20, 0L);
				flags = read_byte(&_conterm);
				vars->keyclickOn ^= YES;
				if (vars->keyclickOn == NO)
					flags &= 6;
				else
					flags |= CONTERM_KEY_CLICK;
				write_byte(&_conterm, flags);
				gemdos(0x20);
				device_send_byte(CON, vars->keyclickOn + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_KEYCLICK);
				break;

			case SW_VT100_MODE:
				vars->VT100Mode ^= YES;
				device_send_byte(CON, vars->VT100Mode + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_VT100_MODE);
				break;

			case SW_AUTO_XONOFF:
				vars->autoXONOFF ^= YES;
				xbios(0x0F, -1, (uword)vars->autoXONOFF,
				      -1, -1, -1);
				VT100Vars->rs232rx_ctr = vars->autoXONOFF;
				device_send_byte(CON, vars->autoXONOFF + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_AUTO_XONOFF);
				break;

			case SW_ENGLISH_POUND:
				vars->englishPound ^= YES;
				device_send_byte(CON, vars->englishPound + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_ENGLISH_POUND);
				break;

			case SW_WRAPAROUND:
				vars->wraparoundOn ^= YES;
				device_send_byte(CON, vars->wraparoundOn + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_WRAPAROUND);
				break;

			case SW_NEWLINE:
				vars->newlineOn ^= YES;
				device_send_byte(CON, vars->newlineOn + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_NEWLINE);
				break;

			/*
			 *	The three serial line switches all read the
			 *	current USART control register back before
			 *	changing a bit in it.  Note that Rsconf() is
			 *	called with five arguments rather than six
			 *	here, so the "scr" value it sees is whatever
			 *	the C caller left on the stack.
			 */
			case SW_EVEN_PARITY:
				conf = xbios(0x0F, -1, -1, -1, -1, -1);
				vars->rs232Config = (byte)(conf >> 24);
				vars->evenParity ^= YES;
				if (vars->evenParity == NO)
					vars->rs232Config &= ~0x02;
				else
					vars->rs232Config |= 0x02;
				xbios(0x0F, -1, -1, (uword)vars->rs232Config,
				      -1, -1);
				device_send_byte(CON, vars->evenParity + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_EVEN_PARITY);
				break;

			case SW_PARITY_ENABLED:
				conf = xbios(0x0F, -1, -1, -1, -1, -1);
				vars->rs232Config = (byte)(conf >> 24);
				vars->parityEnabled ^= YES;
				if (vars->parityEnabled == NO)
					vars->rs232Config &= ~0x04;
				else
					vars->rs232Config |= 0x04;
				xbios(0x0F, -1, -1, (uword)vars->rs232Config,
				      -1, -1);
				device_send_byte(CON, vars->parityEnabled + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_PARITY_ENABLED);
				break;

			case SW_EIGHT_BITS:
				conf = xbios(0x0F, -1, -1, -1, -1, -1);
				vars->rs232Config = (byte)(conf >> 24);
				vars->eightBits ^= YES;
				if (vars->eightBits == NO)
					vars->rs232Config |= 0x60;
				else
					vars->rs232Config &= ~0x60;
				xbios(0x0F, -1, -1, (uword)vars->rs232Config,
				      -1, -1);
				device_send_byte(CON, vars->eightBits + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_EIGHT_BITS);
				break;

			case SW_CONTROL_VISIBLE:
				vars->controlCharactersVisible ^= YES;
				device_send_byte(CON,
					vars->controlCharactersVisible + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_CONTROL_VISIBLE);
				break;

			case SW_STATUS_LINE:
				vars->statusLineEnabled ^= YES;
				if (vars->statusLineEnabled == NO)
					erase_status_line();
				else
					print_online_status_and_time();
				v_curaddress(vars->vdi_vhandle, 24, SW_STATUS_LINE);
				VT52_send_esc_p_reverse_video();
				device_send_byte(CON, vars->statusLineEnabled + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_STATUS_LINE);
				break;

			case SW_BUFFER_CAPTURE:
				/*
				 *	Capture needs somewhere to put the
				 *	file, so it cannot be switched on at
				 *	all on a machine with no drives.
				 */
				if (VT100Vars->save_nflops == 0) {
					VT52_send_esc_p_reverse_video();
					VT52_send_esc_j_save_cursor_position();
					v_curaddress(vars->vdi_vhandle, 22, 1);
					print_string("No Disk Drives Attached");
					eraseLineFlag = 1;
					VT52_send_esc_k_restore_cursor_position();
					v_curaddress(vars->vdi_vhandle,
						     vars->cursorLine,
						     vars->cursorColumn);
				} else {
					vars->bufferCaptureFlag ^= YES;
					device_send_byte(CON,
						vars->bufferCaptureFlag + '0');
					v_curaddress(vars->vdi_vhandle,
						     vars->cursorLine,
						     SW_BUFFER_CAPTURE);
				}
				break;

			case SW_FAST_SCROLLING:
				vars->fastScrolling ^= YES;
				if (vars->fastScrolling == NO)
					vars->internalFastScrollingFlag = NO;
				else
					vars->internalFastScrollingFlag = YES;
				device_send_byte(CON, vars->fastScrolling + '0');
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     SW_FAST_SCROLLING);
				break;

			default:
				/*
				 *	Not over a switch at all; put the
				 *	cursor back where it was.
				 */
				v_curaddress(vars->vdi_vhandle, vars->cursorLine,
					     vars->cursorColumn);
				break;
			}
			VT52_send_esc_q_normal_video();
			break;

		case SCANCODE_7:		/* step the line speed	*/
		case SCANCODE_8:
			set_baudrate();
			print_baudrate();
			v_curaddress(vars->vdi_vhandle, 23, 1);
			break;

		case SCANCODE_0:		/* reset		*/
			vars->resetEmulator   = YES;
			vars->exitSetupMode_A = YES;
			vars->exitSetupMode_B = YES;
			break;

		case SCANCODE_S:		/* save settings	*/
			if (vars->keyASCII == 'S' || vars->keyASCII == 0x13)
				save_settings(SAVE_MODE_SETUP_MODE_B,
					      &eraseLineFlag);
			break;

		case SCANCODE_R:		/* recall settings	*/
			if (vars->keyASCII == 'R' || vars->keyASCII == 0x12)
				load_settings();
			vars->exitSetupMode_A = YES;
			vars->exitSetupMode_B = YES;
			break;

		case SCANCODE_A:		/* answerback message	*/
			if (vars->keyASCII == 'A') {
				v_curaddress(vars->vdi_vhandle, 23, 1);
				print_string("A");
				enter_answer_back_message(vars->answerBackMessage);
				print_string("\033l");	/* erase the line */
			}
			break;
		}

		/*
		 *	Whatever just happened, describe the switch the
		 *	cursor is now over.  Line 23 is erased first: ESC K to
		 *	the right of the cursor, ESC o to the left of it.
		 */
		LINEA_get_cursor_position();
		VT52_send_esc_K_erase_to_end_of_line();
		print_string("\033o");

		switch (vars->cursorColumn) {

		case SW_SMOOTH_SCROLL:
			if (vars->smoothScrolling == NO)
				print_string(" jump scrolling");
			else
				print_string(" smooth scrolling");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_SMOOTH_SCROLL);
			break;

		case SW_AUTOREPEAT:
			if (vars->autorepeat == NO)
				print_string(" no repeat");
			else
				print_string(" auto repeat");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_AUTOREPEAT);
			break;

		case SW_LIGHT_BACKGROUND:
			if (vars->lightBackground == NO)
				print_string(" dark background");
			else
				print_string(" light background");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_LIGHT_BACKGROUND);
			break;

		case SW_BLINKING_CURSOR:
			print_string(" Block shape only -- Underline not supported");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_BLINKING_CURSOR);
			break;

		case SW_MARGIN_BELL:
			if (vars->marginBellOn == NO)
				print_string(" margin bell off");
			else
				print_string(" margin bell on");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_MARGIN_BELL);
			break;

		case SW_KEYCLICK:
			if (vars->keyclickOn == NO)
				print_string(" keyclick off");
			else
				print_string(" keyclick on");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_KEYCLICK);
			break;

		case SW_VT100_MODE:
			if (vars->VT100Mode == NO)
				print_string(" VT52 mode");
			else
				print_string(" VT100 mode");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_VT100_MODE);
			break;

		case SW_AUTO_XONOFF:
			if (vars->autoXONOFF == NO)
				print_string(" no XON/XOFF");
			else
				print_string(" auto XON/XOFF");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_AUTO_XONOFF);
			break;

		case SW_ENGLISH_POUND:
			if (vars->englishPound == NO)
				print_string(" AMERICAN pound");
			else
				print_string(" ENGLISH pound");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_ENGLISH_POUND);
			break;

		case SW_WRAPAROUND:
			if (vars->wraparoundOn == NO)
				print_string(" wraparound off");
			else
				print_string(" wraparound on");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_WRAPAROUND);
			break;

		case SW_NEWLINE:
			if (vars->newlineOn == NO)
				print_string(" newline off");
			else
				print_string(" newline on");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_NEWLINE);
			break;

		case SW_INTERLACE:
			print_string(" non-interlaced always!");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_INTERLACE);
			break;

		case SW_EVEN_PARITY:
			if (vars->evenParity == NO)
				print_string("  odd parity");
			else
				print_string(" even parity");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_EVEN_PARITY);
			break;

		case SW_PARITY_ENABLED:
			if (vars->parityEnabled == NO)
				print_string(" parity disabled/none");
			else
				print_string(" parity enabled");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_PARITY_ENABLED);
			break;

		case SW_EIGHT_BITS:
			if (vars->eightBits == NO)
				print_string(" 7 bits per character");
			else
				print_string(" 8 bits per character");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_EIGHT_BITS);
			break;

		case SW_POWER_SWITCHING:
			print_string(" Power switching not necessary!");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_POWER_SWITCHING);
			break;

		case SW_CONTROL_VISIBLE:
			if (vars->controlCharactersVisible == NO)
				print_string(" Control characters executed");
			else
				print_string(" Control characters visible");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_CONTROL_VISIBLE);
			break;

		case SW_STATUS_LINE:
			if (vars->statusLineEnabled == NO)
				print_string(" Status line disabled");
			else
				print_string(" Status line enabled");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_STATUS_LINE);
			break;

		case SW_BUFFER_CAPTURE:
			if (vars->bufferCaptureFlag == NO)
				print_string(" Buffer capture/release disabled");
			else
				print_string(" Buffer capture/release enabled");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_BUFFER_CAPTURE);
			break;

		case SW_FAST_SCROLLING:
			if (vars->fastScrolling == NO)
				print_string(" Slow Scrolling");
			else
				print_string(" Fast Scrolling");
			v_curaddress(vars->vdi_vhandle, vars->cursorLine,
				     SW_FAST_SCROLLING);
			break;
		}

		if (vars->exitSetupMode_B != NO)
			return;
	}
}
