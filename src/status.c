/*
 *	status.c -- the 25th line
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	The status line is not part of the terminal screen, so it is not
 *	drawn through the console driver.  It is painted straight onto the
 *	bottom of the display with the Line-A text blitter using the small
 *	system font, which is why it can hold more than 80 characters worth
 *	of information.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

/*
 *	The baud rate names, six bytes apiece so that the SET-UP code can
 *	index them arithmetically.  The order matches the BAUDRATE codes.
 */
char	baudRateNames[16][6] = {
	"19200", " 9600", " 4800", " 3600", " 2400", " 2000", " 1800",
	" 1200", "  600", "  300", "  200", "  150", "  134", "  110",
	"   75", "   50"
};

/*
 *	print_online_status_and_time -- repaint the whole status line
 */
print_online_status_and_time()
{
	print_online_status();
	print_time();
}

/*
 *	print_online_status -- the left hand end of the status line
 *
 *	"ONLINE" or "LOCAL", followed by the four programmable LEDs.  A lit
 *	LED is a filled rectangle drawn in XOR mode over its label, which
 *	turns it into reverse video.
 */
print_online_status()
{
	short	rect[4];
	short	i;

	if (VT100Vars->device == AUX)
		LINEA_Text_block_transfer(VT100Vars->character_cell_height / 2,
					  "ONLINE    L1  L2  L3  L4    ", 0,
					  VT100Vars->height -
					      VT100Vars->character_cell_height + 1,
					  VT100Vars->linea,
					  VT100Vars->fontHeader);
	else
		LINEA_Text_block_transfer(VT100Vars->character_cell_height / 2,
					  "LOCAL     L1  L2  L3  L4    ", 0,
					  VT100Vars->height -
					      VT100Vars->character_cell_height + 1,
					  VT100Vars->linea,
					  VT100Vars->fontHeader);

	for (i = 0; i < 4; i++) {
		if (VT100Vars->leds[i] != NO) {
			vswr_mode(VT100Vars->vdi_vhandle, 3);	/* XOR */
			rect[0] = VT100Vars->character_cell_width * i * 4 +
				  VT100Vars->character_cell_width * 9;
			rect[1] = VT100Vars->height -
				  VT100Vars->character_cell_height + 1;
			rect[2] = rect[0] + VT100Vars->character_cell_width * 4;
			rect[3] = VT100Vars->height;
			vr_recfl(VT100Vars->vdi_vhandle, rect);
			vswr_mode(VT100Vars->vdi_vhandle, 1);	/* replace */
		}
	}
}

/*
 *	print_time -- the clock and the buffer capture state
 *
 *	Tgetdate returns the time packed as hhhhhmmmmmmsssss, with the
 *	seconds in units of two.  Redrawing is rate limited by
 *	timeRedrawCounter, which the 200 Hz interrupt runs down.
 */
print_time()
{
	short	time;
	char	str[80];

	time = gemdos(0x2C);				/* Tgettime() */

	str[0] = ((time >> 11) & 0x1F) / 10 + '0';
	str[1] = ((time >> 11) & 0x1F) % 10 + '0';
	str[2] = ':';
	str[3] = ((time >> 5) & 0x3F) / 10 + '0';
	str[4] = ((time >> 5) & 0x3F) % 10 + '0';
	str[5] = ':';
	str[6] = ((time & 0x1F) << 1) / 10 + '0';
	str[7] = ((time & 0x1F) << 1) % 10 + '0';
	str[8] = '\0';

	if (VT100Vars->bufferCaptureFlag == NO)
		strcat(str, "      Buffer Capture OFF                     ");
	else
		strcat(str, "      Buffer Capture ON                      ");

	LINEA_Text_block_transfer(VT100Vars->character_cell_height / 2, str,
				  VT100Vars->character_cell_width * 27,
				  VT100Vars->height -
				      VT100Vars->character_cell_height + 1,
				  VT100Vars->linea, VT100Vars->fontHeader);

	VT100Vars->timeRedrawCounter = 24;
}

/*
 *	print_baudrate -- show the line speed in the corner of SET-UP B
 */
print_baudrate()
{
	VT52_send_esc_j_save_cursor_position();
	v_curaddress(VT100Vars->vdi_vhandle, 24, 45);
	print_string("BAUD RATE = ");
	print_string(baudRateNames[VT100Vars->baudRate]);
	VT52_send_esc_k_restore_cursor_position();
}
