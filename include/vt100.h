/*
 *	vt100.h -- the emulator's own data structures
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Everything the emulator remembers lives in one big structure that is
 *	Malloc()ed once by main() and reached through the VT100Vars pointer
 *	at $828.  Keeping it in one block means the RS232 interrupt handlers
 *	in rs232.s can find the receive IOREC with a single indirection --
 *	it is deliberately the first member.
 */

#ifndef VT100_H
#define VT100_H

#include "atari.h"

#define SCREEN_COLUMNS	80
#define SCREEN_LINES	24		/* plus the status line */
#define STATUS_LINE	24

#define RXBUFSIZE	256		/* receive ring buffer		*/
#define TXBUFSIZE	256		/* transmit ring buffer		*/
#define RX_LOW_WATER	32
#define RX_HIGH_WATER	224

#define NUM_FKEYS	20		/* F1 to F20			*/
#define FKEY_LENGTH	64		/* bytes in one definition	*/

/*
 *	Line speeds, in the order the SET-UP B screen steps through them,
 *	which is also the numbering Rsconf() wants.
 */
typedef char	BAUDRATE;

#define B19200	0
#define B9600	1
#define B4800	2
#define B3600	3
#define B2400	4
#define B2000	5
#define B1800	6
#define B1200	7
#define B600	8
#define B300	9
#define B200	10
#define B150	11
#define B134	12
#define B110	13
#define B75	14
#define B50	15

/*
 *	Where the parser is between an ESC and the character that finishes
 *	the sequence.
 */
typedef short	VT100_STATE;

#define VT100_STATE_ESC			0	/* nothing pending	*/
#define VT100_STATE_1			1	/* ESC seen		*/
#define VT100_STATE_ESC_HASH		2	/* ESC #		*/
#define VT100_STATE_ESC_OPEN_BRACKET	3	/* ESC (  select G0	*/
#define VT100_STATE_ESC_CLOSE_BRACKET	4	/* ESC )  select G1	*/
#define VT100_STATE_ESC_OPEN_SQBRACKET	5	/* ESC [  collecting	*/

typedef short	VT100_CHARACTER_SET;

#define VT100_CHARACTER_SET_A_UK		0
#define VT100_CHARACTER_SET_B_USASCII		1
#define VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE	2
#define VT100_CHARACTER_SET_1			3
#define VT100_CHARACTER_SET_2			4

typedef short	VT100_FONT;

#define VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT	0
#define VT100_FONT_DOUBLE_WIDTH_SINGLE_HEIGHT	1
#define VT100_FONT_DOUBLE_HEIGHT_TOP_HALF	2
#define VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF	3

/*
 *	Smooth scrolling state machine, driven from the keyboard loop.
 */
typedef char	SCROLL_MODE;

#define SCROLL_MODE_ACTIVE		0
#define SCROLL_MODE_STOP		1
#define SCROLL_MODE_STOP_FOR_BREAK	2

/*
 *	Whether the line being drawn is the top or the bottom half of a
 *	double height pair, and so which half of the cell to clip away.
 */
typedef char	VT100_LINE_CLIPPING;

#define VT100_LINE_CLIPPING_NO		0
#define VT100_LINE_CLIPPING_TOP		1
#define VT100_LINE_CLIPPING_BOTTOM	2

/*
 *	The part of the state that SET-UP saves to ST_TERM.OPT.  It is a
 *	prefix-compatible copy of the corresponding run of fields inside
 *	VT100VarStruct, so saving and loading is a straight block move.
 */
typedef struct {
	BOOL	smoothScrolling;
	BOOL	autorepeat;
	BOOL	lightBackground;
	BOOL	blinkingCursor;
	BOOL	marginBellOn;
	BOOL	keyclickOn;
	BOOL	VT100Mode;		/* NO selects VT52 mode		*/
	BOOL	autoXONOFF;
	BOOL	englishPound;
	BOOL	wraparoundOn;
	BOOL	newlineOn;
	BOOL	interlaceMode;
	BOOL	evenParity;
	BOOL	parityEnabled;
	BOOL	eightBits;
	BOOL	powerSwitching;
	BAUDRATE baudRate;
	BOOL	controlCharactersVisible;
	BOOL	statusLineEnabled;
	BOOL	bufferCaptureFlag;
	BOOL	fastScrolling;
	char	answerBackMessage[20];
	char	tabs[SCREEN_COLUMNS + 1];
	char	fkeyTable[NUM_FKEYS][FKEY_LENGTH];
} SETTINGS;

/*
 *	The emulator's world.
 *
 *	The layout matters: rs232rx has to be the first member so that the
 *	interrupt handlers can use the VT100Vars pointer unchanged as an
 *	IOREC pointer, and the run of flags from smoothScrolling to
 *	fkeyTable has to match SETTINGS above.
 */
typedef struct vt100vars {
	/*
	 *	Serial line.  The six bytes following the receive IOREC are
	 *	the flow control state; rs232.s knows their offsets.
	 */
	IOREC	rs232rx;
	byte	rs232rx_rcv;		/* last MFP receiver status	*/
	byte	rs232rx_wr5;		/* last MFP transmitter status	*/
	byte	rs232rx_highwater;	/* we have sent an XOFF		*/
	byte	rs232rx_xoff;		/* the host has sent us an XOFF	*/
	byte	rs232rx_ctr;		/* bit 0: XON/XOFF enabled	*/
	byte	rs232rx_xonoffc;	/* flow control byte to send	*/
	IOREC	rs232tx;
	void	*rs232_rcv_buffer_error_irq;
	void	*rs232_transmit_buffer_error_irq;

	/*
	 *	Fonts.  The ROM carries a plain 8x8 and 8x16 font plus the
	 *	graphics/line drawing set; the double width and double
	 *	height variants are generated at start-up into RAM.
	 */
	byte	*font8_double_width_single_height_ASCII;
	byte	*font8_double_width_single_height_GRAPHICS;
	byte	*font8_double_width_top_half_ASCII;
	byte	*font8_double_width_top_half_GRAPHICS;
	byte	*font8_double_width_bottom_half_ASCII;
	byte	*font8_double_width_bottom_half_GRAPHICS;
	byte	*font16_double_width_single_height_ASCII;
	byte	*font16_double_width_single_height_GRAPHICS;
	byte	*font16_double_width_top_half_ASCII;
	byte	*font16_double_width_top_half_GRAPHICS;
	byte	*font16_double_width_bottom_half_ASCII;
	byte	*font16_double_width_bottom_half_GRAPHICS;

	/*
	 *	Five entry tables indexed by VT100_CHARACTER_SET.
	 */
	byte	*font8_1_double_width_single_height[5];
	byte	*font8_2_double_height_top_half[5];
	byte	*font8_3_double_height_bottom_half[5];
	byte	*font16_1_double_width_single_height[5];
	byte	*font16_2_double_height_top_half[5];
	byte	*font16_3_double_height_bottom_half[5];

	/*
	 *	Indexed by VT100_FONT, then by VT100_CHARACTER_SET.
	 */
	byte	**font_base_8[4];
	byte	**font_base_16[4];
	byte	*font8_0_single_width_single_height[5];
	byte	*font16_0_single_width_single_height[5];

	/*
	 *	Line-A, used for the raw character cell blitting.
	 */
	struct linea	*linea;
	byte	***font_base_table;	/* font_base_8 or font_base_16	*/
	void	*linea_v_fnt_ad;
	short	linea_v_cel_ht;
	short	linea_v_cel_my;
	short	linea_v_cel_wr;

	byte	timeRedrawCounter;	/* VBLs until the clock ticks	*/
	SCROLL_MODE scrollMode;
	short	RS232_IRQ_count;
	void	*rs232BusyIRQ;

	char	filename[64];		/* buffer capture / send file	*/
	char	fkeyTable[NUM_FKEYS][FKEY_LENGTH];
	short	setupC_fkeyIndex;	/* the line SET-UP C is editing	*/

	BOOL	receiveActive;
	BOOL	lineAtATimePrinting;
	BOOLs	internalFastScrollingFlag;
	BOOL	keyboardFlowRunning;	/* CTRL-S has not stopped us	*/
	BOOL	marginBellTriggered;

	/*
	 *	Parser state.
	 */
	void	(*vt100_callback_ptr)();
	VT100_CHARACTER_SET vt100_character_set_g0;
	VT100_CHARACTER_SET vt100_character_set_g1;
	VT100_CHARACTER_SET vt100_charater_set_current;
	BOOLs	vt100_character_set_g0_selected;
	BOOLs	VT52NumericMode;
	VT100_FONT vt100_font;
	BOOLs	leds[4];		/* ESC [ q programmable LEDs	*/

	BOOLs	charAttr_bold;
	BOOLs	charAttr_underscore;
	BOOLs	charAttr_blink;
	BOOLs	charAttr_reverse;

	/*
	 *	Scrolling region and cursor.
	 */
	short	topLine;
	short	maxLine;
	short	bottonLine;
	short	saveMaxLine;
	short	save_maxLine;
	short	cursorLine;
	short	cursorColumn;
	BOOL	cursorKeyMode;		/* ESC [ ? 1 h  -- application	*/
	BOOL	originMode;		/* ESC [ ? 6 h			*/
	BOOL	unused_0x6ac;
	byte	pad_0x6ad;
	BOOLs	escDetected;
	VT100_STATE vt100_state;
	char	inputLen;
	char	esc_sqbr_buf[129];	/* the CSI parameter string	*/
	short	numberBuf[128];		/* ... parsed into numbers	*/

	/*
	 *	Saved by ESC 7, restored by ESC 8.
	 */
	short	saved_vt100_charater_set_current;
	short	saved_unused_0x838;
	BOOLs	unused_0x838;
	short	saved_font;
	short	saved_vt100_character_set_g0_selected;

	DEVICE	device;			/* AUX or MIDI			*/
	BOOL	quitTerminal;
	BOOL	exitSetupMode_A;
	BOOL	exitSetupMode_B;
	BOOL	exitSetupMode_C;
	BOOL	resetEmulator;

	byte	keyKbshift;		/* Kbshift() at the last keypress */
	byte	keyScancode;
	char	keyASCII;
	VT100_LINE_CLIPPING lineClipping;
	byte	pad_0x849;

	short	saved_cursorLine;
	short	saved_cursorLine2;
	short	saved_cursorColumn;
	BOOL	state_saved_flag;
	byte	rs232Config;		/* ucr byte for Rsconf()	*/

	/*
	 *	The SET-UP settings.  These 122 bytes are the head of what
	 *	ST_TERM.OPT holds; the 1280 bytes of function key strings
	 *	that complete the file are copied separately, from the
	 *	fkeyTable above.  See SETTINGS.
	 */
	BOOL	smoothScrolling;
	BOOL	autorepeat;
	BOOL	lightBackground;
	BOOL	blinkingCursor;
	BOOL	marginBellOn;
	BOOL	keyclickOn;
	BOOL	VT100Mode;
	BOOL	autoXONOFF;
	BOOL	englishPound;
	BOOL	wraparoundOn;
	BOOL	newlineOn;
	BOOL	interlaceMode;
	BOOL	evenParity;
	BOOL	parityEnabled;
	BOOL	eightBits;
	BOOL	powerSwitching;
	BAUDRATE baudRate;
	BOOL	controlCharactersVisible;
	BOOL	statusLineEnabled;
	BOOL	bufferCaptureFlag;
	BOOL	fastScrolling;
	char	answerBackMessage[20];
	char	tabs[SCREEN_COLUMNS + 1];

	/*
	 *	Screen geometry, as reported by the VDI.
	 */
	short	character_height;
	short	character_width;
	short	character_cell_width;
	short	character_cell_height;

	short	vdi_handle;
	short	vdiOpenFlag;
	short	vdi_vhandle;
	short	work_in[11];
	short	work_out[67];

	byte	*screenMem;
	short	width;
	short	height;
	BOOLs	transmissionActiveFlag;
	FONT_HDR **fontHeader;

	BOOL	printWithEsc;
	byte	save_conterm;		/* _conterm as we found it	*/
	short	save_nflops;		/* _nflops  as we found it	*/
} VT100VarStruct;

#define VT100Vars	(*(VT100VarStruct **)0x0828L)

/*
 *	Character constants the parser cares about.
 */
#define NUL	0x00
#define ENQ	0x05
#define BEL	0x07
#define BS	0x08
#define HT	0x09
#define LF	0x0A
#define VT	0x0B
#define FF	0x0C
#define CR	0x0D
#define SO	0x0E
#define SI	0x0F
#define DC1	0x11			/* XON  */
#define DC3	0x13			/* XOFF */
#define CAN	0x18
#define SUB	0x1A
#define ESC	0x1B
#define DEL	0x7F

/*
 *	The emulator's own entry points, by module.  Old style declarations
 *	without argument lists, the way the compiler of the period wants
 *	them; the argument types are documented at each definition.
 */

/* device.c */
extern long	device_send_byte();
extern long	device_has_data();
extern long	device_get_byte();
extern byte	read_byte();
extern void	write_byte();
extern void	RS232_Busy_IRQ();

/* rs232.s */
extern void	rs232_setup_irqs();

/* vt52.c */
extern void	VT52_send_esc_A_cursor_up();
extern void	VT52_send_esc_B_cursor_down();
extern void	VT52_send_esc_C_cursor_right();
extern void	VT52_send_esc_D_cursor_left();
extern void	VT52_send_esc_E_clear_screen();
extern void	VT52_send_esc_H_home();
extern void	VT52_send_esc_K_erase_to_end_of_line();
extern void	VT52_send_esc_Y_direct_cursor_address();
extern void	VT52_send_esc_j_save_cursor_position();
extern void	VT52_send_esc_k_restore_cursor_position();
extern void	VT52_send_esc_p_reverse_video();
extern void	VT52_send_esc_q_normal_video();
extern void	VT52_send_esc_f_cursor_off();
extern void	VT52_send_esc_e_cursor_on();
extern void	set_maxline_25();
extern void	reset_maxline();
extern void	erase_status_line();

/* output.c */
extern void	print_char_with_doublewide();
extern void	print_string();
extern void	VT100_send_str();
extern void	rs232_send_str();
extern void	print_with_ctrl_chars();
extern void	strcat();
extern void	read_keyboard();
extern void	erase_line();
extern void	print_123567890();

/* status.c */
extern void	print_online_status_and_time();
extern void	print_online_status();
extern void	print_time();
extern void	print_baudrate();
extern char	baudRateNames[16][6];

/* vt100.c */
extern void	VT100_cursor_down_scroll();
extern void	VT100_Parser();

/* vt100cmd.c */
extern void	VT52_Esc();
extern void	VT100_Programmable_LEDs();
extern void	VT100_Erase_J();
extern void	VT100_Erase_K();
extern void	VT100_Character_Attributes();
extern void	VT100_Reports();
extern void	VT100_SetModes();
extern void	VT100_ResetModes();
extern void	VT100_save_cursor_and_attr();
extern void	VT100_restore_cursor_and_attr();
extern short	VT100_parse_number();
extern void	VT100_process_callback();
extern void	VT100_cmd_with_mode();
extern void	VT100_print_controlCharacter();
extern void	VT100_next_tab();
extern void	VT100_check_line_clipping();

/* settings.c */
extern void	load_settings();
extern void	save_settings();
extern void	set_baudrate();

/* setupa.c */
extern void	display_setup_mode_X();
extern void	setup_mode_to_exit_press_help();
extern void	setup_mode_exit();
extern void	enter_answer_back_message();
extern void	get_filename();
extern void	setup_mode_draw_tabs();
extern void	setup_mode_a_tabs();

/* setupb.c, setupc.c */
extern void	setup_mode_b_flags();
extern void	setup_mode_c_function_keys();

/* keyboard.c, main.c */
extern void	terminal_keyboard_loop();
extern void	sub_open_vwk();
extern void	main();

#endif	/* VT100_H */
