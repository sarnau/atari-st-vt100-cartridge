/*
 *	settings.c -- ST_TERM.OPT, and putting the settings into effect
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	load_settings() is also the reset path: ESC c and ESC # 8 both come
 *	through here, and so does the RESET item in SET-UP.  That is why it
 *	does far more than read a file -- it puts the whole terminal back
 *	into a known state afterwards.
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

#define OPTFILE		"ST_TERM.OPT"
#define OPTFILE_SIZE	1402L		/* sizeof(SETTINGS)		*/

/*
 *	Which SET-UP screen asked for the save; SET-UP C does not want the
 *	"not completed" complaint because it has nowhere to put it.
 */
#define SAVE_MODE_0		0
#define SAVE_MODE_SETUP_MODE_A	1
#define SAVE_MODE_SETUP_MODE_B	2
#define SAVE_MODE_SETUP_MODE_C	3

/*
 *	load_settings -- read ST_TERM.OPT and reset the terminal
 */
load_settings()
{
	register VT100VarStruct	*vars;
	SETTINGS	 buf;
	short		 fhandle;
	short		 drive;
	uword		 drives;
	short		 i;
	short		 k;
	char		*saveSSP;
	byte		 flags;
	long		 conf;

	vars = VT100Vars;

	/*
	 *	Find the file.  Running as a cartridge, the current drive
	 *	may be a floppy that is not there, so drive C is tried
	 *	first and drive A is the fallback.
	 */
	if (PatchMemoryVars == 0) {
		fhandle = gemdos(0x3D, OPTFILE, 0);	/* Fopen()	*/
	} else if (VT100Vars->save_nflops != 0) {
		drive  = gemdos(0x19);			/* Dgetdrv()	*/
		drives = gemdos(0x0E, drive);		/* Dsetdrv()	*/
		if ((drives & 4) != 0)
			gemdos(0x0E, 2);		/* drive C	*/
		gemdos(0x3B, "\\");			/* Dsetpath()	*/
		fhandle = gemdos(0x3D, OPTFILE, 0);
		if ((uword)fhandle > 0x7FFF) {		/* an error code */
			gemdos(0x0E, 0);		/* drive A	*/
			gemdos(0x3B, "\\");
			fhandle = gemdos(0x3D, OPTFILE, 0);
		}
	}

	if (vars->save_nflops == 0 || (uword)fhandle > 0x7FFF) {
		/*
		 *	No file, or no disk at all: the factory settings.
		 */
		vars->smoothScrolling	       = NO;
		vars->autorepeat	       = YES;
		vars->lightBackground	       = NO;
		vars->blinkingCursor	       = YES;
		vars->marginBellOn	       = NO;
		vars->keyclickOn	       = YES;
		vars->VT100Mode		       = YES;
		vars->autoXONOFF	       = YES;
		vars->englishPound	       = NO;
		vars->wraparoundOn	       = NO;
		vars->newlineOn		       = NO;
		vars->interlaceMode	       = NO;
		vars->evenParity	       = NO;
		vars->parityEnabled	       = NO;
		vars->eightBits		       = YES;
		vars->powerSwitching	       = YES;
		vars->baudRate		       = B9600;
		vars->controlCharactersVisible = NO;
		vars->statusLineEnabled	       = YES;
		vars->bufferCaptureFlag	       = NO;
		vars->fastScrolling	       = YES;

		for (i = 0; i < 20; i++)
			vars->answerBackMessage[i] = 0;
		for (i = 0; i < 81; i++)
			vars->tabs[i] = 0;
		for (i = 0; i < 9; i++)			/* every 8 columns */
			vars->tabs[(i << 3) + 9] = 1;
	} else {
		gemdos(0x3F, fhandle, OPTFILE_SIZE, &buf);	/* Fread() */

		vars->smoothScrolling	       = buf.smoothScrolling;
		vars->autorepeat	       = buf.autorepeat;
		vars->lightBackground	       = buf.lightBackground;
		vars->blinkingCursor	       = buf.blinkingCursor;
		vars->marginBellOn	       = buf.marginBellOn;
		vars->keyclickOn	       = buf.keyclickOn;
		vars->VT100Mode		       = buf.VT100Mode;
		vars->autoXONOFF	       = buf.autoXONOFF;
		vars->englishPound	       = buf.englishPound;
		vars->wraparoundOn	       = buf.wraparoundOn;
		vars->newlineOn		       = buf.newlineOn;
		vars->interlaceMode	       = buf.interlaceMode;
		vars->evenParity	       = buf.evenParity;
		vars->parityEnabled	       = buf.parityEnabled;
		vars->eightBits		       = buf.eightBits;
		vars->powerSwitching	       = buf.powerSwitching;
		vars->baudRate		       = buf.baudRate;
		vars->controlCharactersVisible = buf.controlCharactersVisible;
		vars->statusLineEnabled	       = buf.statusLineEnabled;
		vars->bufferCaptureFlag	       = buf.bufferCaptureFlag;
		vars->fastScrolling	       = buf.fastScrolling;

		for (i = 0; i < 20; i++)
			vars->answerBackMessage[i] = buf.answerBackMessage[i];
		for (i = 0; i < 81; i++)
			vars->tabs[i] = buf.tabs[i];
		for (k = 0; k < NUM_FKEYS; k++)
			for (i = 0; i < FKEY_LENGTH; i++)
				vars->fkeyTable[k][i] = buf.fkeyTable[k][i];

		gemdos(0x3E, fhandle);			/* Fclose()	*/
	}

	/*
	 *	Now make the settings real.  The four that have a mode
	 *	sequence of their own go through it, so that there is only
	 *	one piece of code that knows how to switch each one on.
	 */
	if (vars->smoothScrolling == NO)
		VT100_ResetModes(4);
	else
		VT100_SetModes(4);

	if (vars->autorepeat == NO)
		VT100_ResetModes(8);
	else
		VT100_SetModes(8);

	if (vars->lightBackground == NO)
		VT100_ResetModes(5);
	else
		VT100_SetModes(5);

	if (vars->wraparoundOn == NO)
		VT100_ResetModes(7);
	else
		VT100_SetModes(7);

	/*
	 *	Key click and the system bell.  Switching either of them off
	 *	masks _conterm rather than clearing a single bit, so the
	 *	KBSHIFT bit goes with it and Bconin() stops reporting the
	 *	shift state until something sets it again.
	 */
	saveSSP = (char *)gemdos(0x20, 0L);
	flags = read_byte(&_conterm);
	if (vars->keyclickOn == NO)
		flags &= 6;
	else
		flags |= CONTERM_KEY_CLICK;
	if (vars->marginBellOn == NO)
		flags &= 3;
	else
		flags |= CONTERM_SYSTEM_BELL;
	write_byte(&_conterm, flags);
	gemdos(0x20, saveSSP);

	/*
	 *	Parity and word length go into the MFP's USART control
	 *	register; the flow control setting goes into Rsconf's
	 *	"ctrl" argument and into the interrupt handlers' own copy.
	 */
	conf = xbios(0x0F, -1, -1, -1, -1, -1, -1);	/* Rsconf(), read */
	vars->rs232Config = (byte)(conf >> 24);

	if (vars->evenParity == NO)
		vars->rs232Config &= ~0x02;
	else
		vars->rs232Config |= 0x02;

	if (vars->parityEnabled == NO)
		vars->rs232Config &= ~0x04;
	else
		vars->rs232Config |= 0x04;

	if (vars->eightBits == NO)
		vars->rs232Config |= 0x60;		/* 7 bit words	*/
	else
		vars->rs232Config &= ~0x60;		/* 8 bit words	*/

	xbios(0x0F, -1, (uword)vars->autoXONOFF, (uword)vars->rs232Config,
	      -1, -1, -1);
	VT100Vars->rs232rx_ctr = vars->autoXONOFF;

	xbios(0x1D, 0xE7);			/* Offgibit(): RTS, DTR	*/

	/*
	 *	set_baudrate() steps to the *next* line speed, so the value
	 *	is nudged one step forward first and comes back out of it
	 *	unchanged.
	 */
	vars->baudRate = vars->baudRate + 1;
	set_baudrate();

	/*
	 *	And finally the terminal state itself.
	 */
	vars->marginBellTriggered = YES;
	vars->originMode	  = NO;
	vars->cursorKeyMode	  = NO;
	vars->unused_0x6ac	  = NO;
	vars->state_saved_flag	  = NO;

	vars->charAttr_bold	  = NO;
	vars->charAttr_underscore = NO;
	vars->charAttr_blink	  = NO;
	vars->charAttr_reverse	  = NO;

	VT52_send_esc_E_clear_screen();

	vars->topLine	 = 1;
	vars->maxLine	 = 24;
	vars->bottonLine = 24;
	LINEA_set_max_cursor_line();

	for (i = 0; i < 4; i++)
		vars->leds[i] = NO;

	vars->device	  = AUX;
	vars->vt100_font  = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
	vars->keyboardFlowRunning = YES;
	vars->transmissionActiveFlag = NO;

	vars->vt100_character_set_g0_selected = YES;
	vars->vt100_character_set_g1	      = VT100_CHARACTER_SET_B_USASCII;
	vars->vt100_character_set_g0	      = VT100_CHARACTER_SET_B_USASCII;
	vars->vt100_charater_set_current      = VT100_CHARACTER_SET_B_USASCII;
	vars->unused_0x838		      = NO;
	vars->VT52NumericMode		      = YES;

	vars->vt100_state    = VT100_STATE_ESC;
	vars->escDetected    = NO;
	vars->lineClipping   = VT100_LINE_CLIPPING_NO;
	vars->scrollMode     = SCROLL_MODE_ACTIVE;
	vars->timeRedrawCounter = 24;
	vars->receiveActive  = NO;
	vars->resetEmulator  = NO;
	vars->lineAtATimePrinting = NO;

	if (vars->fastScrolling == NO)
		vars->internalFastScrollingFlag = NO;
	else
		vars->internalFastScrollingFlag = YES;

	if (vars->statusLineEnabled != NO)
		print_online_status_and_time();
}

/*
 *	save_settings -- write ST_TERM.OPT
 *
 *	*ret is set to 1 if the file could not be written, so that the
 *	caller knows to leave its complaint on the screen.
 */
save_settings(mode, ret)
short	mode;
short	*ret;
{
	register VT100VarStruct	*vars;
	SETTINGS	settings;
	short		fhandle;
	short		drive;
	uword		drives;
	short		i;
	short		k;

	vars = VT100Vars;

	if (PatchMemoryVars == 0) {
		fhandle = (short)gemdos(0x3C, OPTFILE, 0);	/* Fcreate() */
	} else if (VT100Vars->save_nflops != 0) {
		drive  = gemdos(0x19);
		drives = gemdos(0x0E, drive);
		if ((drives & 4) != 0)
			gemdos(0x0E, 2);
		gemdos(0x3B, "\\");
		fhandle = (short)gemdos(0x3C, OPTFILE, 0);
		if (fhandle < 0) {
			gemdos(0x0E, 0);
			gemdos(0x3B, "\\");
			fhandle = gemdos(0x3C, OPTFILE, 0);
		}
	}

	if (fhandle < 0 || VT100Vars->save_nflops == 0) {
		if (mode != SAVE_MODE_SETUP_MODE_C) {
			VT52_send_esc_j_save_cursor_position();
			v_curaddress(VT100Vars->vdi_vhandle, 22, 1);
			print_string("Parameter \"Save\" procedure not completed!\r\n");
			*ret = 1;
			VT52_send_esc_k_restore_cursor_position();
		}
		return;
	}

	settings.smoothScrolling	   = vars->smoothScrolling;
	settings.autorepeat		   = vars->autorepeat;
	settings.lightBackground	   = vars->lightBackground;
	settings.blinkingCursor		   = vars->blinkingCursor;
	settings.marginBellOn		   = vars->marginBellOn;
	settings.keyclickOn		   = vars->keyclickOn;
	settings.VT100Mode		   = vars->VT100Mode;
	settings.autoXONOFF		   = vars->autoXONOFF;
	settings.englishPound		   = vars->englishPound;
	settings.wraparoundOn		   = vars->wraparoundOn;
	settings.newlineOn		   = vars->newlineOn;
	settings.interlaceMode		   = vars->interlaceMode;
	settings.evenParity		   = vars->evenParity;
	settings.parityEnabled		   = vars->parityEnabled;
	settings.eightBits		   = vars->eightBits;
	settings.powerSwitching		   = vars->powerSwitching;
	settings.baudRate		   = vars->baudRate;
	settings.controlCharactersVisible  = vars->controlCharactersVisible;
	settings.statusLineEnabled	   = vars->statusLineEnabled;
	settings.bufferCaptureFlag	   = vars->bufferCaptureFlag;
	settings.fastScrolling		   = vars->fastScrolling;

	for (i = 0; i < 20; i++)
		settings.answerBackMessage[i] = vars->answerBackMessage[i];
	for (i = 0; i < 81; i++)
		settings.tabs[i] = vars->tabs[i];
	for (k = 0; k < NUM_FKEYS; k++)
		for (i = 0; i < FKEY_LENGTH; i++)
			settings.fkeyTable[k][i] = vars->fkeyTable[k][i];

	gemdos(0x40, fhandle, OPTFILE_SIZE, &settings);	/* Fwrite()	*/
	gemdos(0x3E, fhandle);				/* Fclose()	*/
}

/*
 *	set_baudrate -- step to the next line speed and program the MFP
 *
 *	The BAUDRATE codes run from 19200 down to 50, so "next" means one
 *	step slower, wrapping from 19200 round to 50.
 *
 *	Rsconf() cannot reach 75 and 50 baud on its own, because the MFP
 *	timer D prescaler it uses does not divide far enough.  Those two are
 *	programmed by hand: prescale by 200 and load the counter with the
 *	right divisor.
 */
set_baudrate()
{
	char	*saveSSP;
	byte	 ctrl;

	if (VT100Vars->baudRate == B19200)
		VT100Vars->baudRate = B50;
	else
		VT100Vars->baudRate = VT100Vars->baudRate - 1;

	xbios(0x0F, (short)VT100Vars->baudRate, -1, -1, -1, -1, -1);

	if (VT100Vars->baudRate == B75 || VT100Vars->baudRate == B50) {
		saveSSP = (char *)gemdos(0x20, 0L);
		ctrl = read_byte(&MFP_TIMER_CD_CTRL);
		write_byte(&MFP_TIMER_CD_CTRL, (ctrl & 0xF0) | 2);
		if (VT100Vars->baudRate == B50)
			write_byte(&MFP_TIMER_D_DATA, 0x9A);
		else
			write_byte(&MFP_TIMER_D_DATA, 0x66);
		gemdos(0x20, saveSSP);
	}
}
