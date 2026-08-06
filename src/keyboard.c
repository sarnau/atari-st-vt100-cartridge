/*
 *	keyboard.c -- the main loop
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Poll the line, poll the keyboard, repeat.  Nothing is interrupt
 *	driven at this level: the serial interrupt handlers in rs232.s fill
 *	the receive buffer behind our back, and everything else happens here
 *	one character at a time.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

#define IOBUFSIZE	512

/*
 *	Scan codes.  The ST keyboard is laid out nothing like a VT100's, so
 *	the numeric keypad is remapped by hand below.
 */
#define SCANCODE_RETURN		28
#define SCANCODE_Q		16
#define SCANCODE_R		19
#define SCANCODE_S		31
#define SCANCODE_F1		59
#define SCANCODE_F10		68
#define SCANCODE_CLEAR_HOME	71
#define SCANCODE_UP		72
#define SCANCODE_NUM_MINUS	74
#define SCANCODE_LEFT		75
#define SCANCODE_RIGHT		77
#define SCANCODE_NUM_PLUS	78
#define SCANCODE_DOWN		80
#define SCANCODE_INSERT		82
#define SCANCODE_SHIFT_F1	84
#define SCANCODE_SHIFT_F10	93
#define SCANCODE_UNDO		97
#define SCANCODE_HELP		98
#define SCANCODE_NUM_BRA_OPEN	99
#define SCANCODE_NUM_BRA_CLOSE	100
#define SCANCODE_NUM_DIV	101
#define SCANCODE_NUM_MUL	102
#define SCANCODE_NUM_7		103
#define SCANCODE_NUM_8		104
#define SCANCODE_NUM_9		105
#define SCANCODE_NUM_4		106
#define SCANCODE_NUM_5		107
#define SCANCODE_NUM_6		108
#define SCANCODE_NUM_1		109
#define SCANCODE_NUM_2		110
#define SCANCODE_NUM_3		111
#define SCANCODE_NUM_0		112
#define SCANCODE_NUM_DOT	113
#define SCANCODE_NUM_ENTER	114

#define KBSHIFT_CTRL		0x04

#define SCREEN_SCANLINES	400	/* a whole high resolution screen */

/*
 *	send_cursor_key -- ESC [ A, or ESC O A in application cursor mode
 *
 *	In VT52 mode there is no intermediate character at all, which is
 *	what makes ESC A a VT52 cursor key.
 */
static
send_cursor_key(final)
char	final;
{
	device_send_byte(VT100Vars->device, ESC);
	if (VT100Vars->VT100Mode != NO) {
		if (VT100Vars->cursorKeyMode == NO)
			device_send_byte(VT100Vars->device, '[');
		else
			device_send_byte(VT100Vars->device, 'O');
	}
	device_send_byte(VT100Vars->device, final);
}

/*
 *	send_return -- RETURN, honouring newline mode
 */
static
send_return()
{
	if (VT100Vars->keyASCII == CR) {
		device_send_byte(VT100Vars->device, CR);
		if (VT100Vars->newlineOn != NO)
			device_send_byte(VT100Vars->device, LF);
	} else if (VT100Vars->keyASCII == LF) {
		device_send_byte(VT100Vars->device, LF);
		if (VT100Vars->newlineOn != NO)
			device_send_byte(VT100Vars->device, CR);
	}
}

/*
 *	terminal_keyboard_loop -- run until UNDO is pressed
 */
terminal_keyboard_loop()
{
	char	buf[IOBUFSIZE];			/* file being sent	*/
	byte	receiveBuf[IOBUFSIZE];		/* file being captured	*/
	short	receiveBufCount;
	short	fhandleW;
	uword	fhandleR;
	long	byteCount;
	short	i;
	short	planes;
	char	previous;
	byte	ch;

	VT100Vars->quitTerminal = NO;

	do {
		/*
		 *	Anything from the host?  Take one character per turn
		 *	round the loop, so that a fast line cannot lock the
		 *	keyboard out.
		 */
		do {
			if (device_has_data(VT100Vars->device) != 0) {
				ch = (byte)device_get_byte(VT100Vars->device) & 0x7F;
				if (ch != DEL) {
					if (VT100Vars->receiveActive != NO &&
					    VT100Vars->bufferCaptureFlag != NO) {
						receiveBuf[receiveBufCount++] = ch;
						if (receiveBufCount > IOBUFSIZE - 1) {
							gemdos(0x40, fhandleW,
							       (long)IOBUFSIZE,
							       receiveBuf);
							receiveBufCount = 0;
						}
					}

					if (VT100Vars->VT100Mode == NO) {
						/*
						 *	VT52 mode: pass
						 *	everything through to
						 *	the ST's own console.
						 */
						if (ch == ESC)
							VT100Vars->escDetected = YES;
						else if (VT100Vars->escDetected == YES)
							VT52_Esc(ch);
						else
							device_send_byte(CON, ch);
					} else {
						VT100_Parser(ch);
					}
				}
			}

			if (VT100Vars->statusLineEnabled != NO &&
			    VT100Vars->timeRedrawCounter == 0)
				print_time();

		} while (device_has_data(CON) == 0);

		/*
		 *	A key is waiting.  Wait for any BREAK in progress to
		 *	finish before acting on it.
		 */
		while (VT100Vars->scrollMode != SCROLL_MODE_ACTIVE)
			;

		read_keyboard();

		switch (VT100Vars->keyScancode) {

		case SCANCODE_Q:
			/*
			 *	CTRL-Q only means anything if CTRL-S stopped
			 *	us first; otherwise it would let the host
			 *	restart a transfer we never suspended.
			 */
			if (VT100Vars->keyASCII == DC1) {
				if (VT100Vars->keyboardFlowRunning == NO) {
					VT100Vars->keyboardFlowRunning = YES;
					device_send_byte(VT100Vars->device,
							 VT100Vars->keyASCII);
				}
			} else {
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyASCII);
			}
			break;

		case SCANCODE_R:
			/*
			 *	ALTERNATE-R starts and stops buffer capture.
			 */
			if (VT100Vars->keyASCII == 0 &&
			    VT100Vars->bufferCaptureFlag != NO) {
				VT100Vars->receiveActive ^= YES;
				if (VT100Vars->receiveActive == NO) {
					gemdos(0x40, fhandleW,
					       (long)receiveBufCount, receiveBuf);
					gemdos(0x3E, fhandleW);
					print_string("FILE CLOSED!!\r\n");
				} else {
					get_filename();
					fhandleW = gemdos(0x3C,
							  VT100Vars->filename, 0);
					receiveBufCount = 0;
					print_string("READY to RECEIVE\r\n");
				}
			} else {
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyASCII);
			}
			break;

		case SCANCODE_S:
			/*
			 *	ALTERNATE-S sends a file up the line.  A line
			 *	feed that follows a carriage return is
			 *	dropped, so that a TOS text file arrives as
			 *	the host expects it.
			 */
			if (VT100Vars->keyASCII == 0 &&
			    VT100Vars->bufferCaptureFlag != NO) {
				get_filename();
				fhandleR = gemdos(0x3D, VT100Vars->filename, 0);
				if (fhandleR < 0x8000) {
					previous = 0xA7;	/* not a CR */
					print_string("TRANSMITTING...\r\n");
					do {
						byteCount = gemdos(0x3F, fhandleR,
								   (long)IOBUFSIZE,
								   buf);
						for (i = 0; i < (short)byteCount; i++) {
							if (previous != CR ||
							    buf[i] != LF)
								device_send_byte(
									VT100Vars->device,
									buf[i]);
							previous = buf[i];
						}
					} while ((short)byteCount > 0);
					gemdos(0x3E, fhandleR);
					print_string("FILE TRANSFER FINISHED!!\r\n");
				} else {
					print_string("FILENAME ERROR!! MAKE SURE FILE EXISTS!\r\n");
				}
			} else {
				if (VT100Vars->keyASCII == DC3)
					VT100Vars->keyboardFlowRunning = NO;
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyASCII);
			}
			break;

		case SCANCODE_RETURN:
			send_return();
			break;

		case SCANCODE_F1: case SCANCODE_F1+1: case SCANCODE_F1+2:
		case SCANCODE_F1+3: case SCANCODE_F1+4: case SCANCODE_F1+5:
		case SCANCODE_F1+6: case SCANCODE_F1+7: case SCANCODE_F1+8:
		case SCANCODE_F10:
			VT100_send_str(VT100Vars->fkeyTable[
				VT100Vars->keyScancode - SCANCODE_F1]);
			break;

		case SCANCODE_SHIFT_F1: case SCANCODE_SHIFT_F1+1:
		case SCANCODE_SHIFT_F1+2: case SCANCODE_SHIFT_F1+3:
		case SCANCODE_SHIFT_F1+4: case SCANCODE_SHIFT_F1+5:
		case SCANCODE_SHIFT_F1+6: case SCANCODE_SHIFT_F1+7:
		case SCANCODE_SHIFT_F1+8: case SCANCODE_SHIFT_F10:
			VT100_send_str(VT100Vars->fkeyTable[
				VT100Vars->keyScancode - SCANCODE_SHIFT_F1 + 10]);
			break;

		case SCANCODE_CLEAR_HOME:
			if (VT100Vars->keyASCII == 0)
				VT52_send_esc_H_home();
			else
				VT52_send_esc_E_clear_screen();
			break;

		case SCANCODE_UP:
			send_cursor_key('A');
			break;
		case SCANCODE_DOWN:
			send_cursor_key('B');
			break;
		case SCANCODE_RIGHT:
			send_cursor_key('C');
			break;
		case SCANCODE_LEFT:
			send_cursor_key('D');
			break;

		case SCANCODE_INSERT:
			/*
			 *	INSERT is the BREAK key.  With CONTROL held
			 *	it is the long break, which also drops DTR;
			 *	the 200 Hz interrupt releases both again.
			 *	Plain INSERT with the '0' key is a short
			 *	break, and on its own it aborts a file send.
			 */
			if (VT100Vars->keyASCII == '0') {
				VT100Vars->scrollMode = SCROLL_MODE_STOP;
			} else if ((VT100Vars->keyKbshift & KBSHIFT_CTRL) == 0) {
				VT100Vars->transmissionActiveFlag = YES;
			} else {
				xbios(0x1E, 0x10);	/* Ongibit(): DTR off */
				VT100Vars->scrollMode = SCROLL_MODE_STOP_FOR_BREAK;
			}
			break;

		case SCANCODE_UNDO:
			VT100Vars->quitTerminal = YES;
			break;

		case SCANCODE_HELP:
			/*
			 *	SET-UP.  The whole screen is copied into the
			 *	off-screen page, SET-UP A takes over, and the
			 *	screen is copied back afterwards.  XOFF is
			 *	sent to the console driver first and XON at
			 *	the end so that nothing arrives underneath.
			 */
			device_send_byte(CON, DC3);
			VT100_save_cursor_and_attr();

			print_string("\033f");		/* cursor off	*/
			memmove_up((long *)xbios(2), (long *)VT100Vars->screenMem,
				   SCREEN_SCANLINES);
			print_string("\033e");		/* cursor on	*/

			VT100Vars->save_maxLine = VT100Vars->maxLine;
			VT100Vars->maxLine = 24;
			LINEA_set_max_cursor_line();
			VT100Vars->printWithEsc = YES;

			if (VT100Vars->wraparoundOn != NO)
				print_string("\033w");	/* wrap off	*/
			if (VT100Vars->charAttr_reverse != NO)
				VT52_send_esc_q_normal_video();

			setup_mode_a_tabs();

			if (VT100Vars->wraparoundOn != NO)
				print_string("\033v");	/* wrap on	*/
			if (VT100Vars->charAttr_reverse != NO)
				VT52_send_esc_p_reverse_video();

			VT100Vars->printWithEsc = NO;
			VT100Vars->maxLine = VT100Vars->save_maxLine;
			LINEA_set_max_cursor_line();

			print_string("\033f");
			/*
			 *	If the status line is switched off, blank
			 *	line 25 in the saved image before putting it
			 *	back -- otherwise SET-UP's own status line
			 *	would reappear.
			 */
			if (VT100Vars->statusLineEnabled == NO) {
				if (xbios(4) == 2)
					planes = 1;
				else
					planes = 2;
				memmove_up(0L,
					   (long *)(VT100Vars->screenMem +
						    VT100Vars->character_cell_height *
						    planes * 1920),
					   VT100Vars->character_cell_height * planes);
			}
			memmove_up((long *)VT100Vars->screenMem,
				   (long *)xbios(2), SCREEN_SCANLINES);

			if (VT100Vars->statusLineEnabled != NO) {
				print_online_status();
				print_time();
			}
			print_string("\033e");
			VT100_restore_cursor_and_attr();

			if (VT100Vars->resetEmulator != NO)
				load_settings();
			device_send_byte(CON, DC1);
			break;

		/*
		 *	The numeric keypad.  In numeric mode the keys send
		 *	what is printed on them; in application mode they send
		 *	the VT100 keypad sequences.  The arithmetic below maps
		 *	the ST scan codes onto both.
		 */
		case SCANCODE_NUM_BRA_OPEN:
		case SCANCODE_NUM_BRA_CLOSE:
		case SCANCODE_NUM_DIV:
		case SCANCODE_NUM_MUL:
			VT100_send_str("\033O");	/* PF1 to PF4	*/
			device_send_byte(VT100Vars->device,
					 VT100Vars->keyScancode - 19);	/* 'P'..'S' */
			break;

		case SCANCODE_NUM_7:
		case SCANCODE_NUM_8:
		case SCANCODE_NUM_9:
			if (VT100Vars->VT52NumericMode == YES) {
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyScancode - 48);	/* '7'..'9' */
			} else {
				VT100_send_str("\033O");
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyScancode + 16);	/* 'w'..'y' */
			}
			break;

		case SCANCODE_NUM_4:
		case SCANCODE_NUM_5:
		case SCANCODE_NUM_6:
			if (VT100Vars->VT52NumericMode == YES) {
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyScancode - 54);	/* '4'..'6' */
			} else {
				VT100_send_str("\033O");
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyScancode + 10);	/* 't'..'v' */
			}
			break;

		case SCANCODE_NUM_1:
		case SCANCODE_NUM_2:
		case SCANCODE_NUM_3:
			if (VT100Vars->VT52NumericMode == YES) {
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyScancode - 60);	/* '1'..'3' */
			} else {
				VT100_send_str("\033O");
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyScancode + 4);	/* 'q'..'s' */
			}
			break;

		case SCANCODE_NUM_0:
			if (VT100Vars->VT52NumericMode == YES)
				device_send_byte(VT100Vars->device, '0');
			else
				VT100_send_str("\033Op");
			break;

		case SCANCODE_NUM_DOT:
			if (VT100Vars->VT52NumericMode == YES)
				device_send_byte(VT100Vars->device, '.');
			else
				VT100_send_str("\033On");
			break;

		case SCANCODE_NUM_MINUS:
			if (VT100Vars->VT52NumericMode == YES)
				device_send_byte(VT100Vars->device, '-');
			else
				VT100_send_str("\033Om");
			break;

		case SCANCODE_NUM_PLUS:
			/*
			 *	The VT100 keypad has a comma where the ST has
			 *	a plus, and the emulator follows the VT100.
			 */
			if (VT100Vars->VT52NumericMode == YES)
				device_send_byte(VT100Vars->device, ',');
			else
				VT100_send_str("\033Ol");
			break;

		case SCANCODE_NUM_ENTER:
			if (VT100Vars->VT52NumericMode == YES)
				send_return();
			else
				VT100_send_str("\033OM");
			/*
			 *	CONTROL-ENTER toggles printer echo.
			 */
			if (VT100Vars->keyASCII == LF)
				VT100Vars->lineAtATimePrinting ^= YES;
			break;

		default:
			/*
			 *	An ordinary key.  In local mode the UK pound
			 *	is borrowed from the line drawing font, the
			 *	same way the parser does it.
			 */
			if (VT100Vars->device == CON &&
			    VT100Vars->keyASCII == '#' &&
			    VT100Vars->englishPound == YES) {
				VT100Vars->vt100_character_set_g0_selected = NO;
				VT100Vars->vt100_character_set_g1 =
					VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
				VT100Vars->vt100_charater_set_current =
					VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
				LINEA_set_monospace_font();
				print_char_with_doublewide('}');
				VT100Vars->vt100_character_set_g0_selected = YES;
				VT100Vars->vt100_charater_set_current =
					VT100Vars->vt100_character_set_g0;
				LINEA_set_monospace_font();
			} else {
				device_send_byte(VT100Vars->device,
						 VT100Vars->keyASCII);
			}
			break;
		}
	} while (VT100Vars->quitTerminal == NO);
}
