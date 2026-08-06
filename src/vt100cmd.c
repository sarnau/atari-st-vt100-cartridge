/*
 *	vt100cmd.c -- the individual VT100 commands
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	One function per escape sequence, plus the three helpers that take
 *	the numeric parameters of a CSI apart and call the right one of them
 *	the right number of times.  The parser in vt100.c does the dispatch.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

/*
 *	VT52_Esc -- an escape sequence arrived while in VT52 mode
 *
 *	ESC < is the one sequence VT52 mode handles itself: it switches the
 *	terminal into ANSI mode.  Everything else is passed up the line
 *	unchanged, which makes the emulator behave as a transparent VT52.
 *	ESC Z (identify) is answered with an extra '/' so that the host sees
 *	the DEC "VT52 without copier" response.
 */
VT52_Esc(ch)
char	ch;
{
	if (ch == '<') {
		VT100Vars->VT100Mode = YES;
	} else {
		device_send_byte(AUX, ESC);
		if (ch == 'Z')
			device_send_byte(AUX, '/');
		device_send_byte(AUX, ch);
	}
	VT100Vars->escDetected = NO;
}

/*
 *	VT100_Programmable_LEDs -- ESC [ Ps q
 *
 *	Ps 0 turns all four off, 1 to 4 turn one on.  The LEDs are drawn on
 *	the status line, so there is nothing to do when it is switched off.
 */
VT100_Programmable_LEDs(led)
short	led;
{
	short	i;

	switch (led) {
	case 0:
		for (i = 0; i < 4; i++)
			VT100Vars->leds[i] = NO;
		break;
	case 1:
	case 2:
	case 3:
	case 4:
		VT100Vars->leds[led - 1] = YES;
		break;
	}
	if (VT100Vars->statusLineEnabled != NO)
		print_online_status();
}

/*
 *	VT100_Erase_J -- ESC [ Ps J, erase in display
 *
 *	The console driver's ESC J only ever clears to the bottom of the
 *	screen it knows about, so maxLine is dropped to 24 first to keep the
 *	status line out of the way.
 */
VT100_Erase_J(mode)
short	mode;
{
	short	maxline;

	if (mode == 0) {			/* cursor to end of screen */
		maxline = VT100Vars->maxLine;
		VT100Vars->maxLine = 24;
		LINEA_set_max_cursor_line();
		print_string("\033J");
		VT100Vars->maxLine = maxline;
		LINEA_set_max_cursor_line();
	} else if (mode == 1) {			/* start of screen to cursor */
		print_string("\033d");
	} else if (mode == 2) {			/* the whole screen */
		LINEA_get_cursor_position();
		maxline = VT100Vars->maxLine;
		VT100Vars->maxLine = 24;
		LINEA_set_max_cursor_line();
		VT52_send_esc_E_clear_screen();
		VT100Vars->maxLine = maxline;
		LINEA_set_max_cursor_line();
		v_curaddress(VT100Vars->vdi_vhandle, VT100Vars->cursorLine,
			     VT100Vars->cursorColumn);
		VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
		LINEA_set_monospace_font();
	}
}

/*
 *	VT100_Erase_K -- ESC [ Ps K, erase in line
 */
VT100_Erase_K(mode)
short	mode;
{
	if (mode != 0) {
		if (mode == 1) {		/* start of line to cursor */
			print_string("\033o");
			return;
		}
		if (mode != 2)
			return;
		device_send_byte(CON, CR);	/* the whole line	*/
	}
	VT52_send_esc_K_erase_to_end_of_line();
}

/*
 *	VT100_Character_Attributes -- ESC [ Ps m
 *
 *	Only reverse video actually reaches the screen; the ST console has
 *	no bold, underline or blink, so those are merely remembered.  They
 *	still matter, because a saved cursor restores them.
 */
VT100_Character_Attributes(mode)
short	mode;
{
	switch (mode) {
	case 0:					/* all attributes off	*/
		VT100Vars->charAttr_bold       = NO;
		VT100Vars->charAttr_underscore = NO;
		VT100Vars->charAttr_blink      = NO;
		VT100Vars->charAttr_reverse    = NO;
		VT52_send_esc_q_normal_video();
		break;
	case 1:
		VT100Vars->charAttr_bold = YES;
		break;
	case 4:
		VT100Vars->charAttr_underscore = YES;
		break;
	case 5:
		VT100Vars->charAttr_blink = YES;
		break;
	case 7:
		VT100Vars->charAttr_reverse = YES;
		VT52_send_esc_p_reverse_video();
		break;
	}
}

/*
 *	VT100_Reports -- ESC [ Ps n, device status report
 *
 *	Ps 5 answers "ready".  Ps 6 answers with the cursor position -- as
 *	raw bytes rather than as decimal digits, so a host that asks for it
 *	gets the ST's own idea of a cursor report rather than the VT100's.
 */
VT100_Reports(report)
short	report;
{
	VT100_send_str("\033[");
	if (report == 5) {
		VT100_send_str("0n");
	} else if (report == 6) {
		LINEA_get_cursor_position();
		device_send_byte(VT100Vars->device, (char)VT100Vars->cursorLine);
		device_send_byte(VT100Vars->device, ';');
		device_send_byte(VT100Vars->device, (char)VT100Vars->cursorColumn);
		device_send_byte(VT100Vars->device, 'R');
	}
}

/*
 *	VT100_SetModes -- ESC [ Ps h
 */
VT100_SetModes(mode)
short	mode;
{
	char	*saveSSP;
	byte	 flags;

	switch (mode) {
	case 1:					/* cursor key mode	*/
		VT100Vars->cursorKeyMode = YES;
		break;
	case 4:					/* smooth scroll	*/
		VT100Vars->smoothScrolling = YES;
		break;
	case 5:					/* screen mode: light	*/
		VT100Vars->lightBackground = YES;
		xbios(7, 0, 0x777);		/* Setcolor()		*/
		xbios(7, 3, 0);
		xbios(7, 15, 0);
		break;
	case 6:					/* origin mode		*/
		VT100Vars->originMode = YES;
		break;
	case 7:					/* auto wrap		*/
		print_string("\033v");
		VT100Vars->wraparoundOn = YES;
		break;
	case 8:					/* auto repeat		*/
		saveSSP = (char *)gemdos(0x20, 0L);
		flags = read_byte(&_conterm);
		write_byte(&_conterm, flags | CONTERM_KEY_REPEAT);
		gemdos(0x20, saveSSP);
		VT100Vars->autorepeat = YES;
		break;
	case 20:				/* newline mode		*/
		VT100Vars->newlineOn = YES;
		break;
	}
}

/*
 *	VT100_ResetModes -- ESC [ Ps l
 *
 *	Switching auto repeat off masks _conterm with 5 rather than with the
 *	complement of CONTERM_KEY_REPEAT, so it also drops the KBSHIFT bit
 *	the emulator needs; read_keyboard() then reports a shift state of
 *	zero until something sets the bit again.
 */
VT100_ResetModes(mode)
short	mode;
{
	char	*saveSSP;
	byte	 flags;

	switch (mode) {
	case 1:
		VT100Vars->cursorKeyMode = NO;
		break;
	case 2:					/* leave ANSI mode	*/
		VT100Vars->VT100Mode = NO;
		break;
	case 3:					/* 80 columns		*/
		VT52_send_esc_E_clear_screen();
		break;
	case 4:
		VT100Vars->smoothScrolling = NO;
		break;
	case 5:					/* screen mode: dark	*/
		VT100Vars->lightBackground = NO;
		xbios(7, 0, 0);
		xbios(7, 3, 0x777);
		xbios(7, 15, 0x777);
		break;
	case 6:
		VT100Vars->originMode = NO;
		break;
	case 7:
		print_string("\033w");
		VT100Vars->wraparoundOn = NO;
		break;
	case 8:
		saveSSP = (char *)gemdos(0x20, 0L);
		flags = read_byte(&_conterm);
		write_byte(&_conterm, flags & 5);
		gemdos(0x20, saveSSP);
		VT100Vars->autorepeat = NO;
		break;
	case 20:
		VT100Vars->newlineOn = NO;
		break;
	}
}

/*
 *	VT100_save_cursor_and_attr -- ESC 7
 */
VT100_save_cursor_and_attr()
{
	VT100Vars->state_saved_flag = YES;
	VT100Vars->saved_font = VT100Vars->vt100_font;
	VT100Vars->saved_vt100_character_set_g0_selected =
		VT100Vars->vt100_character_set_g0_selected;
	VT100Vars->saved_vt100_charater_set_current =
		VT100Vars->vt100_charater_set_current;
	VT100Vars->saved_unused_0x838 = VT100Vars->unused_0x838;

	LINEA_get_cursor_position();
	VT100Vars->saved_cursorLine2  = VT100Vars->cursorLine;
	VT100Vars->saved_cursorColumn = VT100Vars->cursorColumn;
}

/*
 *	VT100_restore_cursor_and_attr -- ESC 8
 *
 *	Does nothing at all if no cursor was ever saved, and clears the flag
 *	afterwards, so a second ESC 8 has no effect either.
 */
VT100_restore_cursor_and_attr()
{
	if (VT100Vars->state_saved_flag != NO) {
		VT100Vars->state_saved_flag = NO;
		VT100Vars->vt100_font = VT100Vars->saved_font;
		VT100Vars->vt100_character_set_g0_selected =
			VT100Vars->saved_vt100_character_set_g0_selected;
		VT100Vars->vt100_charater_set_current =
			VT100Vars->saved_vt100_charater_set_current;
		VT100Vars->unused_0x838 = VT100Vars->saved_unused_0x838;

		LINEA_set_monospace_font();
		v_curaddress(VT100Vars->vdi_vhandle,
			     VT100Vars->saved_cursorLine2,
			     VT100Vars->saved_cursorColumn);
		VT100_check_line_clipping();
	}
}

/*
 *	VT100_parse_number -- split the collected CSI parameters into numbers
 *
 *	Returns how many numbers came out.  Anything that is not a digit
 *	ends the current number, so ';' works as the separator and so does
 *	'?' -- which is why the private "ESC [ ? Ps h" sequences fall out of
 *	the same code with an empty first parameter.
 */
short
VT100_parse_number()
{
	short	j;
	short	i;

	for (i = 0; i < 128; i++)
		VT100Vars->numberBuf[i] = 0;

	j = 0;
	for (i = 0; i < VT100Vars->inputLen; i++) {
		if (VT100Vars->esc_sqbr_buf[i] < '0' ||
		    VT100Vars->esc_sqbr_buf[i] > '9') {
			j++;
		} else {
			VT100Vars->numberBuf[j] = VT100Vars->numberBuf[j] * 10 +
						  VT100Vars->esc_sqbr_buf[i] - '0';
			if (i + 1 == VT100Vars->inputLen)
				j++;
		}
	}
	return (j);
}

/*
 *	VT100_process_callback -- "do this Pn times"
 *
 *	Used by the cursor movement sequences, where ESC [ 5 A means "up
 *	five lines".  With no parameter at all the action is performed once.
 *	The callback is handed the VDI handle, which is what the cursor
 *	movement helpers want.
 */
VT100_process_callback()
{
	short	count;
	short	i;
	short	n;

	if (VT100Vars->inputLen == 0) {
		(*VT100Vars->vt100_callback_ptr)(VT100Vars->vdi_vhandle);
	} else {
		count = VT100_parse_number();
		for (n = 0; n < count; n++)
			for (i = 0; i < VT100Vars->numberBuf[n]; i++)
				(*VT100Vars->vt100_callback_ptr)(VT100Vars->vdi_vhandle);
	}
	VT100Vars->escDetected = NO;
}

/*
 *	VT100_cmd_with_mode -- "do this once for each Ps"
 *
 *	Used where the parameters are selectors rather than repeat counts,
 *	as in ESC [ 1 ; 4 ; 7 m.  With no parameter the callback is invoked
 *	once with zero, which is the "default" every such sequence wants.
 */
VT100_cmd_with_mode()
{
	short	count;
	short	i;

	if (VT100Vars->inputLen == 0) {
		(*VT100Vars->vt100_callback_ptr)(0);
	} else {
		count = VT100_parse_number();
		for (i = 0; i < count; i++)
			(*VT100Vars->vt100_callback_ptr)(VT100Vars->numberBuf[i]);
	}
	VT100Vars->escDetected = NO;
}

/*
 *	VT100_print_controlCharacter -- show a control code as reverse video
 *
 *	Only when SET-UP B has control characters switched to "visible".
 *	The reverse video is a toggle, so which way round it goes depends on
 *	whether reverse video is already on.
 */
VT100_print_controlCharacter(ch)
char	ch;
{
	if (VT100Vars->controlCharactersVisible != NO) {
		if (VT100Vars->charAttr_reverse != NO) {
			VT52_send_esc_q_normal_video();
			device_send_byte(CON, ch + '@');
			VT52_send_esc_p_reverse_video();
		} else {
			VT52_send_esc_p_reverse_video();
			device_send_byte(CON, ch + '@');
			VT52_send_esc_q_normal_video();
		}
	}
}

/*
 *	VT100_next_tab -- move the cursor to the next tab stop
 *
 *	Walking off the right hand edge simply stops at column 81, which the
 *	console driver clamps back to 80.
 */
VT100_next_tab()
{
	short	column;

	LINEA_get_cursor_position();
	column = VT100Vars->cursorColumn;
	do {
		column++;
		if (column > SCREEN_COLUMNS)
			break;
	} while (VT100Vars->tabs[column] == 0);

	VT100Vars->cursorColumn = column;
	v_curaddress(VT100Vars->vdi_vhandle, VT100Vars->cursorLine,
		     VT100Vars->cursorColumn);
}

/*
 *	VT100_check_line_clipping -- work out how the current line is drawn
 *
 *	Inside the scrolling region everything is normal.  Above or below it
 *	the line belongs to a double height pair, and the caller has to clip
 *	away the half of the cell that does not belong to this line.
 */
VT100_check_line_clipping()
{
	LINEA_get_cursor_position();

	if (VT100Vars->cursorLine < VT100Vars->topLine) {
		VT100Vars->lineClipping = VT100_LINE_CLIPPING_TOP;
	} else if (VT100Vars->cursorLine > VT100Vars->bottonLine) {
		VT100Vars->lineClipping = VT100_LINE_CLIPPING_BOTTOM;
	} else {
		VT100Vars->lineClipping = VT100_LINE_CLIPPING_NO;
		VT100Vars->maxLine = VT100Vars->bottonLine;
		LINEA_set_max_cursor_line();
	}
}
