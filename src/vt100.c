/*
 *	vt100.c -- the terminal parser and the scrolling engine
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Every character that arrives from the host passes through
 *	VT100_Parser().  Printable characters are handed straight to the
 *	console driver; control codes and escape sequences are decoded here
 *	and turned into calls into vt100cmd.c.
 *
 *	The parser is a state machine with one character of history plus the
 *	escDetected flag.  It is deliberately flat: there is no lookahead
 *	and no buffering except for the parameter string of a CSI sequence,
 *	which is collected in esc_sqbr_buf until the final character
 *	arrives.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

#define MARGIN_BELL_COLUMN	72	/* the bell rings crossing this	*/

/*
 *	Smooth scrolling
 *
 *	The console driver can only scroll a whole character cell at a time,
 *	so smooth scrolling is done by hand: the scrolling region is moved
 *	up (or down) one or two scan lines at a time with memmove_up() and
 *	memmove_down(), and the line that comes into view is cleared.
 *
 *	Everything is measured in scan lines of 80 bytes.  In medium
 *	resolution that is one of the two bit planes, so the plane count
 *	multiplies both the line height and the step.
 */

/*
 *	VT100_cursor_down_scroll -- line feed, scrolling if we are at the end
 *
 *	Above or below the scrolling region a line feed is just a cursor
 *	movement; the console driver would scroll the whole screen, which is
 *	not what the scrolling region means.
 */
VT100_cursor_down_scroll()
{
	short	 step;			/* scan lines to move at a time	*/
	short	 lineHeight;		/* scan lines to a character	*/
	short	 planes;
	short	 regionLines;		/* scan lines in the region	*/
	short	 maxLine;
	short	 topLine;
	long	*dst;
	long	 screen;
	short	 i;

	VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
	LINEA_set_monospace_font();
	VT100_check_line_clipping();

	if (VT100Vars->lineClipping == VT100_LINE_CLIPPING_BOTTOM ||
	    VT100Vars->lineClipping == VT100_LINE_CLIPPING_TOP) {
		VT52_send_esc_B_cursor_down();
	} else if (VT100Vars->cursorLine == VT100Vars->maxLine) {
		VT52_send_esc_f_cursor_off();

		if (VT100Vars->smoothScrolling == NO) {
			v_curaddress(VT100Vars->vdi_vhandle,
				     VT100Vars->topLine, 1);
			print_string("\033M");
		} else {
			if (VT100Vars->internalFastScrollingFlag == YES)
				step = 2;
			else
				step = 1;

			regionLines = (VT100Vars->maxLine -
				       VT100Vars->topLine + 1) * 16 - step * 2;
			planes = 2;
			lineHeight = 8;
			if (xbios(4) == 2) {		/* Getrez(): high */
				planes = 1;
				lineHeight = 16;
				regionLines += step;
			}
			screen = xbios(2);		/* Physbase()	*/
			dst = (long *)(screen +
				       (VT100Vars->topLine - 1) *
				       lineHeight * planes * 80);

			maxLine = VT100Vars->maxLine;
			topLine = VT100Vars->topLine;

			for (i = 0; i < lineHeight; i += step) {
				memmove_up(dst + step * planes * 20, dst,
					   regionLines);
				if (i == 0)
					memmove_up(0L,
						   dst +
						   (maxLine - topLine + 1) *
						       lineHeight * planes * 20 -
						   step * planes * 20,
						   planes * step);
			}
		}
		VT52_send_esc_e_cursor_on();
	} else {
		device_send_byte(CON, LF);
	}
	VT100_check_line_clipping();
}

/*
 *	VT100_reverse_index -- ESC M, move up one line, scrolling if needed
 *
 *	The mirror image of VT100_cursor_down_scroll().  In the ROM this is
 *	not a function at all: it is the body of the ESC M case, inline in
 *	VT100_Parser().  It is pulled out here only so that the switch below
 *	stays readable.
 */
static
VT100_reverse_index()
{
	short	 step;
	short	 lineHeight;
	short	 planes;
	short	 regionLines;
	long	*top;
	long	*src;
	long	 screen;
	short	 i;

	print_string("\033f");			/* cursor off		*/
	VT100_check_line_clipping();

	if (VT100Vars->cursorLine == VT100Vars->topLine) {
		VT52_send_esc_j_save_cursor_position();

		if (VT100Vars->smoothScrolling == NO) {
			print_string("\033L");	/* insert a line	*/
		} else {
			if (VT100Vars->internalFastScrollingFlag == YES)
				step = 2;
			else
				step = 1;

			regionLines = (VT100Vars->maxLine -
				       VT100Vars->topLine + 1) * 16 - step * 2;
			planes = 2;
			lineHeight = 8;
			if (xbios(4) == 2) {
				planes = 1;
				lineHeight = 16;
				regionLines += step;
			}
			screen = xbios(2);
			top = (long *)(screen +
				       (VT100Vars->topLine - 1) *
				       lineHeight * planes * 80);
			src = top + regionLines * 20;

			for (i = 0; i < lineHeight; i += step) {
				memmove_down(src, src + step * planes * 20,
					     regionLines);
				if (i == 0)
					memmove_down(0L, top, planes * step);
			}
		}
		VT52_send_esc_Y_direct_cursor_address(VT100Vars->topLine,
						      VT100Vars->cursorColumn);
		VT52_send_esc_k_restore_cursor_position();
	} else if (VT100Vars->cursorLine > 1) {
		print_string("\033I");		/* cursor up, scroll	*/
	}

	print_string("\033e");			/* cursor on		*/
	VT100_check_line_clipping();
	VT100Vars->escDetected = NO;
}

/*
 *	VT100_Parser -- one character from the host
 */
VT100_Parser(ch)
char	ch;
{
	short	count;
	short	i;
	short	j;

	/*
	 *	CAN and SUB abort whatever sequence is in progress, wherever
	 *	we happen to be.  The console is sent a CAN so that it drops
	 *	any half finished sequence of its own.
	 */
	if (ch == CAN || ch == SUB) {
		VT100_print_controlCharacter(ch);
		device_send_byte(CON, CAN);
		VT100Vars->escDetected = NO;
		return;
	}

	if (ch == ESC) {
		VT100_print_controlCharacter(ESC);
		VT100Vars->escDetected = YES;
		VT100Vars->vt100_state = VT100_STATE_ESC;
		return;
	}

	if (VT100Vars->escDetected == NO) {
		/*
		 *	Ordinary text and the control codes.
		 */
		switch (ch) {
		case CR:
			VT100_print_controlCharacter(ch);
			device_send_byte(CON, CR);
			if (VT100Vars->lineAtATimePrinting != NO)
				device_send_byte(PRINTER, ch);
			break;

		case LF:
		case VT:
		case FF:
			VT100_print_controlCharacter(ch);
			VT100_cursor_down_scroll();
			if (VT100Vars->lineAtATimePrinting != NO)
				device_send_byte(PRINTER, ch);
			break;

		case HT:
			VT100_print_controlCharacter(ch);
			VT100_next_tab();
			if (VT100Vars->lineAtATimePrinting != NO)
				device_send_byte(PRINTER, ch);
			break;

		case ENQ:
			VT100_print_controlCharacter(ch);
			VT100_send_str(VT100Vars->answerBackMessage);
			break;

		case SO:			/* shift out: use G1	*/
			VT100_print_controlCharacter(ch);
			VT100Vars->vt100_character_set_g0_selected = NO;
			VT100Vars->vt100_charater_set_current =
				VT100Vars->vt100_character_set_g1;
			LINEA_set_monospace_font();
			break;

		case SI:			/* shift in: use G0	*/
			VT100Vars->vt100_character_set_g0_selected = YES;
			VT100Vars->vt100_charater_set_current =
				VT100Vars->vt100_character_set_g0;
			LINEA_set_monospace_font();
			/* fall through */
		case NUL:
		case DEL:
			VT100_print_controlCharacter(ch);
			break;

		case BS:
			/*
			 *	Backspacing back over the margin bell
			 *	column rings the bell again, so that a host
			 *	that overtypes the end of a line does not
			 *	silence it.  Then fall through and let the
			 *	console driver do the backspace itself.
			 */
			VT100_print_controlCharacter(ch);
			if (VT100Vars->marginBellTriggered == NO &&
			    VT100Vars->cursorColumn < MARGIN_BELL_COLUMN + 1)
				device_send_byte(CON, BEL);
			/* fall through */
		default:
			/*
			 *	The UK pound sign is not in the ST character
			 *	set, so it is borrowed from the line drawing
			 *	font for the length of one character.
			 */
			if (ch == '#' && VT100Vars->englishPound != NO) {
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
				print_char_with_doublewide(ch);
			}
			if (VT100Vars->lineAtATimePrinting != NO)
				device_send_byte(PRINTER, ch);
			break;
		}

		/*
		 *	The margin bell rings once, on the way past column
		 *	72, and re-arms once the cursor is back inside it.
		 */
		if (VT100Vars->marginBellOn != NO) {
			LINEA_get_cursor_position();
			if (VT100Vars->marginBellTriggered != NO &&
			    VT100Vars->cursorColumn > MARGIN_BELL_COLUMN)
				device_send_byte(CON, BEL);
			if (VT100Vars->cursorColumn < MARGIN_BELL_COLUMN + 1)
				VT100Vars->marginBellTriggered = YES;
			else
				VT100Vars->marginBellTriggered = NO;
		}
		return;
	}

	if (VT100Vars->escDetected != YES)
		return;

	switch (VT100Vars->vt100_state) {

	/*
	 *	ESC -- the character after the escape decides everything.
	 */
	case VT100_STATE_ESC:
		switch (ch) {
		case NUL:
			break;			/* stay where we are	*/

		case '[':
			VT100Vars->vt100_state = VT100_STATE_ESC_OPEN_SQBRACKET;
			VT100Vars->inputLen = 0;
			break;

		case '#':
			VT100Vars->vt100_state = VT100_STATE_ESC_HASH;
			break;

		case '(':
			VT100Vars->vt100_state = VT100_STATE_ESC_OPEN_BRACKET;
			break;

		case ')':
			VT100Vars->vt100_state = VT100_STATE_ESC_CLOSE_BRACKET;
			break;

		case '=':			/* application keypad	*/
			VT100Vars->VT52NumericMode = NO;
			VT100Vars->escDetected = NO;
			break;

		case '>':			/* numeric keypad	*/
			VT100Vars->VT52NumericMode = YES;
			VT100Vars->escDetected = NO;
			break;

		case '7':			/* save cursor		*/
			VT100_save_cursor_and_attr();
			VT100Vars->escDetected = NO;
			break;

		case '8':			/* restore cursor	*/
			VT100_restore_cursor_and_attr();
			VT100Vars->escDetected = NO;
			break;

		case 'E':			/* next line		*/
			device_send_byte(CON, CR);
			/* fall through */
		case 'D':			/* index		*/
			VT100_cursor_down_scroll();
			VT100Vars->escDetected = NO;
			break;

		case 'H':			/* set a tab stop	*/
			LINEA_get_cursor_position();
			VT100Vars->tabs[VT100Vars->cursorColumn] = 1;
			VT100Vars->escDetected = NO;
			break;

		case 'M':			/* reverse index	*/
			VT100_reverse_index();
			break;

		case 'Z':			/* identify		*/
			rs232_send_str("\033[?1;0c");
			VT100Vars->escDetected = NO;
			break;

		case 'c':			/* reset		*/
			load_settings();
			/* fall through */
		default:
			VT100Vars->escDetected = NO;
			break;
		}
		break;

	/*
	 *	ESC # -- line size, and the screen alignment pattern.
	 */
	case VT100_STATE_ESC_HASH:
		switch (ch) {
		case '3':
			VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
			LINEA_set_monospace_font();
			break;
		case '4':
			VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
			LINEA_set_monospace_font();
			break;
		case '5':
			VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
			LINEA_set_monospace_font();
			break;
		case '6':
			VT100Vars->vt100_font = VT100_FONT_DOUBLE_WIDTH_SINGLE_HEIGHT;
			LINEA_set_monospace_font();
			break;
		case '8':			/* fill the screen with E */
			load_settings();
			VT52_send_esc_E_clear_screen();
			for (VT100Vars->cursorLine = 1;
			     VT100Vars->cursorLine < 25;
			     VT100Vars->cursorLine++) {
				for (VT100Vars->cursorColumn = 1;
				     VT100Vars->cursorColumn < 81;
				     VT100Vars->cursorColumn++) {
					v_curaddress(VT100Vars->vdi_vhandle,
						     VT100Vars->cursorLine,
						     VT100Vars->cursorColumn);
					device_send_byte(CON, 'E');
				}
			}
			VT52_send_esc_H_home();
			break;
		}
		VT100Vars->escDetected = NO;
		break;

	/*
	 *	ESC ( -- designate the G0 character set.
	 */
	case VT100_STATE_ESC_OPEN_BRACKET:
		switch (ch) {
		case 'A':
			VT100Vars->vt100_character_set_g0 =
				VT100_CHARACTER_SET_A_UK;
			LINEA_set_monospace_font();
			break;
		case 'B':
			VT100Vars->vt100_character_set_g0 =
				VT100_CHARACTER_SET_B_USASCII;
			LINEA_set_monospace_font();
			break;
		case '0':
			VT100Vars->vt100_character_set_g0 =
				VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
			LINEA_set_monospace_font();
			break;
		case '1':
			VT100Vars->vt100_character_set_g0 =
				VT100_CHARACTER_SET_1;
			LINEA_set_monospace_font();
			break;
		case '2':
			VT100Vars->vt100_character_set_g0 =
				VT100_CHARACTER_SET_2;
			LINEA_set_monospace_font();
			break;
		}
		VT100Vars->escDetected = NO;
		break;

	/*
	 *	ESC ) -- designate the G1 character set.
	 */
	case VT100_STATE_ESC_CLOSE_BRACKET:
		switch (ch) {
		case 'A':
			VT100Vars->vt100_character_set_g1 =
				VT100_CHARACTER_SET_A_UK;
			LINEA_set_monospace_font();
			break;
		case 'B':
			VT100Vars->vt100_character_set_g1 =
				VT100_CHARACTER_SET_B_USASCII;
			LINEA_set_monospace_font();
			break;
		case '0':
			VT100Vars->vt100_character_set_g1 =
				VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
			LINEA_set_monospace_font();
			break;
		case '1':
			VT100Vars->vt100_character_set_g1 =
				VT100_CHARACTER_SET_1;
			LINEA_set_monospace_font();
			break;
		case '2':
			VT100Vars->vt100_character_set_g1 =
				VT100_CHARACTER_SET_2;
			LINEA_set_monospace_font();
			break;
		}
		VT100Vars->escDetected = NO;
		break;

	/*
	 *	ESC [ -- a control sequence.  Anything that is not one of the
	 *	final characters below is a parameter byte and is collected.
	 */
	case VT100_STATE_ESC_OPEN_SQBRACKET:
		switch (ch) {

		case 'A':			/* cursor up		*/
			LINEA_get_cursor_position();
			if (VT100Vars->cursorLine != VT100Vars->topLine) {
				VT100Vars->vt100_callback_ptr =
					VT52_send_esc_A_cursor_up;
				VT100_process_callback();
				VT100_check_line_clipping();
			}
			break;

		case 'B':			/* cursor down		*/
			LINEA_get_cursor_position();
			if (VT100Vars->cursorLine != VT100Vars->maxLine) {
				VT100Vars->vt100_callback_ptr =
					VT52_send_esc_B_cursor_down;
				VT100_process_callback();
				VT100_check_line_clipping();
			}
			break;

		case 'C':			/* cursor right		*/
			VT100Vars->vt100_callback_ptr =
				VT52_send_esc_C_cursor_right;
			VT100_process_callback();
			break;

		case 'D':			/* cursor left		*/
			VT100Vars->vt100_callback_ptr =
				VT52_send_esc_D_cursor_left;
			VT100_process_callback();
			break;

		case 'H':			/* direct addressing	*/
		case 'f':
			LINEA_get_cursor_position();
			VT100Vars->saved_cursorLine = VT100Vars->cursorLine;

			if (VT100Vars->inputLen == 0) {
				VT100Vars->cursorLine = 1;
				VT100Vars->cursorColumn = 1;
			} else {
				VT100_parse_number();
				VT100Vars->cursorLine   = VT100Vars->numberBuf[0];
				VT100Vars->cursorColumn = VT100Vars->numberBuf[1];
			}
			if (VT100Vars->cursorLine < 1)
				VT100Vars->cursorLine = 1;
			if (VT100Vars->cursorColumn < 1)
				VT100Vars->cursorColumn = 1;

			/*
			 *	Moving to a different line always drops back
			 *	to a single width cell.
			 */
			if (VT100Vars->saved_cursorLine != VT100Vars->cursorLine) {
				VT100Vars->vt100_font =
					VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
				LINEA_set_monospace_font();
			}

			if (VT100Vars->cursorLine > VT100Vars->maxLine) {
				if (VT100Vars->originMode == NO) {
					VT100Vars->bottonLine = VT100Vars->maxLine;
					VT100Vars->maxLine = 24;
					LINEA_set_max_cursor_line();
					v_curaddress(VT100Vars->vdi_vhandle,
						     VT100Vars->cursorLine,
						     VT100Vars->cursorColumn);
				} else {
					v_curaddress(VT100Vars->vdi_vhandle,
						     VT100Vars->maxLine,
						     VT100Vars->cursorColumn);
				}
			} else if (VT100Vars->originMode == NO ||
				   VT100Vars->cursorLine >= VT100Vars->topLine) {
				v_curaddress(VT100Vars->vdi_vhandle,
					     VT100Vars->cursorLine,
					     VT100Vars->cursorColumn);
			} else {
				v_curaddress(VT100Vars->vdi_vhandle,
					     VT100Vars->topLine,
					     VT100Vars->cursorColumn);
			}
			VT100_check_line_clipping();
			VT100Vars->escDetected = NO;
			break;

		case 'J':			/* erase in display	*/
			VT100Vars->vt100_callback_ptr = VT100_Erase_J;
			VT100_cmd_with_mode();
			break;

		case 'K':			/* erase in line	*/
			VT100Vars->vt100_callback_ptr = VT100_Erase_K;
			VT100_cmd_with_mode();
			break;

		case 'c':			/* what are you?	*/
			VT100_parse_number();
			if (VT100Vars->numberBuf[0] == 0)
				rs232_send_str("\033[?1;0c");
			VT100Vars->escDetected = NO;
			break;

		case 'g':			/* clear tab stops	*/
			count = VT100_parse_number();
			for (i = 0; i < count; i++) {
				if (VT100Vars->numberBuf[i] == 0) {
					LINEA_get_cursor_position();
					VT100Vars->tabs[VT100Vars->cursorColumn] = 0;
				} else if (VT100Vars->numberBuf[i] == 3) {
					for (j = 0; j < 81; j++)
						VT100Vars->tabs[j] = 0;
				}
			}
			VT100Vars->escDetected = NO;
			break;

		case 'h':			/* set mode		*/
			VT100Vars->vt100_callback_ptr = VT100_SetModes;
			VT100_cmd_with_mode();
			break;

		case 'l':			/* reset mode		*/
			VT100Vars->vt100_callback_ptr = VT100_ResetModes;
			VT100_cmd_with_mode();
			break;

		case 'm':			/* character attributes	*/
			VT100Vars->vt100_callback_ptr =
				VT100_Character_Attributes;
			VT100_cmd_with_mode();
			break;

		case 'n':			/* status report	*/
			VT100Vars->vt100_callback_ptr = VT100_Reports;
			VT100_cmd_with_mode();
			break;

		case 'q':			/* programmable LEDs	*/
			VT100Vars->vt100_callback_ptr = VT100_Programmable_LEDs;
			VT100_cmd_with_mode();
			break;

		case 'r':			/* scrolling region	*/
			if (VT100Vars->inputLen == 0) {
				VT100Vars->topLine = 1;
				VT100Vars->maxLine = 24;
			} else {
				VT100_parse_number();
				VT100Vars->topLine = VT100Vars->numberBuf[0];
				VT100Vars->maxLine = VT100Vars->numberBuf[1];
			}
			if (VT100Vars->topLine < 1)
				VT100Vars->topLine = 1;
			if (VT100Vars->maxLine < 1)
				VT100Vars->maxLine = 24;
			if (VT100Vars->maxLine - VT100Vars->topLine < 2)
				VT100Vars->maxLine = VT100Vars->topLine + 2;

			VT100Vars->bottonLine = VT100Vars->maxLine;
			LINEA_set_max_cursor_line();
			VT52_send_esc_H_home();
			LINEA_get_cursor_position();
			VT100_check_line_clipping();
			VT100Vars->escDetected = NO;
			break;

		case 'x':			/* terminal parameters	*/
			VT100_parse_number();
			if (VT100Vars->numberBuf[0] == 0 ||
			    VT100Vars->numberBuf[0] == 1) {
				if (VT100Vars->numberBuf[0] == 0)
					VT100Vars->unused_0x6ac = YES;
				else
					VT100Vars->unused_0x6ac = NO;

				VT100_send_str("\033[");
				device_send_byte(VT100Vars->device,
						 VT100Vars->numberBuf[0] + '2');
				device_send_byte(VT100Vars->device, ';');
				if (VT100Vars->parityEnabled == YES)
					device_send_byte(VT100Vars->device,
							 VT100Vars->evenParity + '4');
				else
					device_send_byte(VT100Vars->device, '1');
				device_send_byte(VT100Vars->device, ';');
				if (VT100Vars->eightBits == NO)
					device_send_byte(VT100Vars->device, '2');
				else
					device_send_byte(VT100Vars->device, '1');
				device_send_byte(VT100Vars->device, ';');
				device_send_byte(VT100Vars->device,
						 'x' - VT100Vars->baudRate * 8);
				device_send_byte(VT100Vars->device, ';');
				device_send_byte(VT100Vars->device,
						 'x' - VT100Vars->baudRate * 8);
				VT100_send_str(";1;0x");
			}
			/* fall through */
		case 'y':			/* invoke confidence test */
			VT100Vars->escDetected = NO;
			break;

		default:
			/*
			 *	A parameter byte.  There is no bounds check:
			 *	esc_sqbr_buf holds 129 characters and a host
			 *	that sends more than that will run off the
			 *	end of it.
			 */
			VT100Vars->esc_sqbr_buf[VT100Vars->inputLen] = ch;
			VT100Vars->inputLen++;
			break;
		}
		break;
	}
}
