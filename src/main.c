/*
 *	main.c -- start-up, shut-down, and everything in between
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Grab memory, build the four double sized fonts, take over the
 *	screen, the serial line and the 200 Hz timer, run the terminal, and
 *	then put every single one of them back the way it was.  The whole
 *	function is one nest of "if the allocation worked" tests: if any of
 *	them fails we simply fall out of the bottom and return, and the
 *	cartridge stub calls Pterm0().
 */

#include "atari.h"
#include "vt100.h"
#include "vdi.h"
#include "linea.h"

/*
 *	The fonts in ROM.  Each is a GEM "form": 256 characters side by side
 *	in one strip, so a row of the form is 256 bits = 32 bytes... except
 *	that these are stored 128 bytes to the row, which is where the
 *	doubling code in lineablt.s gets its stride from.
 */
extern byte	FONT_16_ASCII[4096];
extern byte	FONT_16_GRAPHICS_AND_LINE[4096];
extern byte	FONT_8_ASCII[2048];
extern byte	FONT_8_GRAPHICS_AND_LINE[2048];

#define FONT16_SIZE	0x1000		/* one 8x16 font		*/
#define FONT8_SIZE	0x0800		/* one 8x8  font		*/

#define VDI_ARRAY_SIZE	1048L		/* contrl + the four arrays	*/
#define SCREENBUF_SIZE	0x7F00L		/* an off-screen page, aligned	*/
#define SERIALBUF_SIZE	0x200L		/* two 256 byte ring buffers	*/

#define ETV_TIMER	0x100		/* Setexc(): the 200 Hz timer	*/

main()
{
	LINEA	*linea;
	short	 i;
	short	 color0;
	short	 color3;
	short	 color15;
	short	 height;
	short	 reset;
	short	 vdi_attr[10];
	long	 rez;
	byte	*fontmem;
	byte	*serialbuf;
	char	*ptr;
	char	*saveSSP;

	/*
	 *	The state block and the VDI arrays.
	 */
	VT100Vars = (VT100VarStruct *)gemdos(0x48, (long)sizeof(VT100VarStruct));
	if (VT100Vars == 0)
		return;

	contrl_ptr = (short *)gemdos(0x48, VDI_ARRAY_SIZE);
	if (contrl_ptr == 0)
		return;

	intin_ptr  = contrl_ptr + 12;
	intout_ptr = contrl_ptr + 268;
	ptsin_ptr  = contrl_ptr + 140;
	ptsout_ptr = contrl_ptr + 396;

	/*
	 *	Open a workstation.  Launched from the cartridge there is no
	 *	AES, so the physical workstation has to be opened as well;
	 *	launched as a program under GEM there already is one and we
	 *	only need a virtual workstation on top of it.
	 */
	VT100Vars->vdiOpenFlag = 0;
	for (i = 0; i < 10; i++)
		VT100Vars->work_in[i] = 1;
	VT100Vars->work_in[10] = 2;			/* raster coordinates */

	if (PatchMemoryVars == 0) {
		sub_open_vwk();
	} else if (PatchMemoryVars->launch_via_init_Flag == 0) {
		sub_open_vwk();
	} else {
		VT100Vars->vdiOpenFlag = 1;
		v_opnwk(VT100Vars->work_in, &VT100Vars->vdi_handle,
			VT100Vars->work_out);
		VT100Vars->vdi_vhandle = VT100Vars->vdi_handle;
		v_opnvwk(VT100Vars->work_in, &VT100Vars->vdi_vhandle,
			 VT100Vars->work_out);
	}
	VT100Vars->width  = VT100Vars->work_out[0];
	VT100Vars->height = VT100Vars->work_out[1];

	/*
	 *	The single width fonts come straight out of ROM.  The five
	 *	entries correspond to the VT100 character sets; only the
	 *	line drawing set has a font of its own.
	 */
	VT100Vars->font8_0_single_width_single_height[0] = FONT_8_ASCII;
	VT100Vars->font8_0_single_width_single_height[1] = FONT_8_ASCII;
	VT100Vars->font8_0_single_width_single_height[2] = FONT_8_GRAPHICS_AND_LINE;
	VT100Vars->font8_0_single_width_single_height[3] = FONT_8_ASCII;
	VT100Vars->font8_0_single_width_single_height[4] = FONT_8_GRAPHICS_AND_LINE;

	VT100Vars->font16_0_single_width_single_height[0] = FONT_16_ASCII;
	VT100Vars->font16_0_single_width_single_height[1] = FONT_16_ASCII;
	VT100Vars->font16_0_single_width_single_height[2] = FONT_16_GRAPHICS_AND_LINE;
	VT100Vars->font16_0_single_width_single_height[3] = FONT_16_ASCII;
	VT100Vars->font16_0_single_width_single_height[4] = FONT_16_GRAPHICS_AND_LINE;

	/*
	 *	Six 8x16 fonts: double width, top half and bottom half, in
	 *	both the text and the line drawing character set.
	 */
	fontmem = (byte *)gemdos(0x48, 6L * FONT16_SIZE);
	VT100Vars->font16_double_width_single_height_ASCII = fontmem;
	if (fontmem == 0)
		return;

	VT100Vars->font16_double_width_single_height_GRAPHICS =
		VT100Vars->font16_double_width_single_height_ASCII + FONT16_SIZE;
	VT100Vars->font16_double_width_top_half_GRAPHICS =
		VT100Vars->font16_double_width_single_height_GRAPHICS + FONT16_SIZE;
	VT100Vars->font16_double_width_top_half_ASCII =
		VT100Vars->font16_double_width_top_half_GRAPHICS + FONT16_SIZE;
	VT100Vars->font16_double_width_bottom_half_GRAPHICS =
		VT100Vars->font16_double_width_top_half_ASCII + FONT16_SIZE;
	VT100Vars->font16_double_width_bottom_half_ASCII =
		VT100Vars->font16_double_width_bottom_half_GRAPHICS + FONT16_SIZE;

	/*
	 *	And the same six in 8x8, for medium resolution.
	 */
	fontmem = (byte *)gemdos(0x48, 6L * FONT8_SIZE);
	VT100Vars->font8_double_width_single_height_ASCII = fontmem;
	if (fontmem == 0)
		return;

	VT100Vars->font8_double_width_single_height_GRAPHICS =
		VT100Vars->font8_double_width_single_height_ASCII + FONT8_SIZE;
	VT100Vars->font8_double_width_top_half_ASCII =
		VT100Vars->font8_double_width_single_height_GRAPHICS + FONT8_SIZE;
	VT100Vars->font8_double_width_top_half_GRAPHICS =
		VT100Vars->font8_double_width_top_half_ASCII + FONT8_SIZE;
	VT100Vars->font8_double_width_bottom_half_ASCII =
		VT100Vars->font8_double_width_top_half_GRAPHICS + FONT8_SIZE;
	VT100Vars->font8_double_width_bottom_half_GRAPHICS =
		VT100Vars->font8_double_width_bottom_half_ASCII + FONT8_SIZE;

	/*
	 *	Stretch them.  Width first, because the double height fonts
	 *	are built from the already doubled width ones.
	 */
	font_convert_double_width(FONT_16_ASCII,
		VT100Vars->font16_double_width_single_height_ASCII, 16);
	font_convert_double_width(FONT_16_GRAPHICS_AND_LINE,
		VT100Vars->font16_double_width_single_height_GRAPHICS, 16);
	font_convert_double_height(
		VT100Vars->font16_double_width_single_height_ASCII,
		VT100Vars->font16_double_width_top_half_ASCII,
		VT100Vars->font16_double_width_bottom_half_ASCII, 16);
	font_convert_double_height(
		VT100Vars->font16_double_width_single_height_GRAPHICS,
		VT100Vars->font16_double_width_top_half_GRAPHICS,
		VT100Vars->font16_double_width_bottom_half_GRAPHICS, 16);

	font_convert_double_width(FONT_8_ASCII,
		VT100Vars->font8_double_width_single_height_ASCII, 8);
	font_convert_double_width(FONT_8_GRAPHICS_AND_LINE,
		VT100Vars->font8_double_width_single_height_GRAPHICS, 8);
	font_convert_double_height(
		VT100Vars->font8_double_width_single_height_ASCII,
		VT100Vars->font8_double_width_top_half_ASCII,
		VT100Vars->font8_double_width_bottom_half_ASCII, 8);
	font_convert_double_height(
		VT100Vars->font8_double_width_single_height_GRAPHICS,
		VT100Vars->font8_double_width_top_half_GRAPHICS,
		VT100Vars->font8_double_width_bottom_half_GRAPHICS, 8);

	/*
	 *	Wire the generated fonts into the character set tables.
	 *	Entries 0, 1 and 3 are text, 2 and 4 are line drawing.
	 */
	VT100Vars->font16_1_double_width_single_height[0] =
	VT100Vars->font16_1_double_width_single_height[1] =
	VT100Vars->font16_1_double_width_single_height[3] =
		VT100Vars->font16_double_width_single_height_ASCII;
	VT100Vars->font16_1_double_width_single_height[2] =
	VT100Vars->font16_1_double_width_single_height[4] =
		VT100Vars->font16_double_width_single_height_GRAPHICS;

	VT100Vars->font16_2_double_height_top_half[0] =
	VT100Vars->font16_2_double_height_top_half[1] =
	VT100Vars->font16_2_double_height_top_half[3] =
		VT100Vars->font16_double_width_top_half_ASCII;
	VT100Vars->font16_2_double_height_top_half[2] =
	VT100Vars->font16_2_double_height_top_half[4] =
		VT100Vars->font16_double_width_top_half_GRAPHICS;

	VT100Vars->font16_3_double_height_bottom_half[0] =
	VT100Vars->font16_3_double_height_bottom_half[1] =
	VT100Vars->font16_3_double_height_bottom_half[3] =
		VT100Vars->font16_double_width_bottom_half_ASCII;
	VT100Vars->font16_3_double_height_bottom_half[2] =
	VT100Vars->font16_3_double_height_bottom_half[4] =
		VT100Vars->font16_double_width_bottom_half_GRAPHICS;

	VT100Vars->font8_1_double_width_single_height[0] =
	VT100Vars->font8_1_double_width_single_height[1] =
	VT100Vars->font8_1_double_width_single_height[3] =
		VT100Vars->font8_double_width_single_height_ASCII;
	VT100Vars->font8_1_double_width_single_height[2] =
	VT100Vars->font8_1_double_width_single_height[4] =
		VT100Vars->font8_double_width_single_height_GRAPHICS;

	VT100Vars->font8_2_double_height_top_half[0] =
	VT100Vars->font8_2_double_height_top_half[1] =
	VT100Vars->font8_2_double_height_top_half[3] =
		VT100Vars->font8_double_width_top_half_ASCII;
	VT100Vars->font8_2_double_height_top_half[2] =
	VT100Vars->font8_2_double_height_top_half[4] =
		VT100Vars->font8_double_width_top_half_GRAPHICS;

	VT100Vars->font8_3_double_height_bottom_half[0] =
	VT100Vars->font8_3_double_height_bottom_half[1] =
	VT100Vars->font8_3_double_height_bottom_half[3] =
		VT100Vars->font8_double_width_bottom_half_ASCII;
	VT100Vars->font8_3_double_height_bottom_half[2] =
	VT100Vars->font8_3_double_height_bottom_half[4] =
		VT100Vars->font8_double_width_bottom_half_GRAPHICS;

	VT100Vars->font_base_8[0] = VT100Vars->font8_0_single_width_single_height;
	VT100Vars->font_base_8[1] = VT100Vars->font8_1_double_width_single_height;
	VT100Vars->font_base_8[2] = VT100Vars->font8_2_double_height_top_half;
	VT100Vars->font_base_8[3] = VT100Vars->font8_3_double_height_bottom_half;

	VT100Vars->font_base_16[0] = VT100Vars->font16_0_single_width_single_height;
	VT100Vars->font_base_16[1] = VT100Vars->font16_1_double_width_single_height;
	VT100Vars->font_base_16[2] = VT100Vars->font16_2_double_height_top_half;
	VT100Vars->font_base_16[3] = VT100Vars->font16_3_double_height_bottom_half;

	/*
	 *	Take over the screen.
	 */
	linea = LINEA_Initialization(&VT100Vars->fontHeader);
	VT100Vars->linea = linea;
	VT100Vars->printWithEsc = NO;

	VT100Vars->work_in[0] = 0;
	VT100Vars->work_in[1] = 0;
	VT100Vars->work_in[2] = VT100Vars->width;
	VT100Vars->work_in[3] = VT100Vars->height;
	vs_clip(VT100Vars->vdi_vhandle, 1, VT100Vars->work_in);
	v_hide_c(VT100Vars->vdi_vhandle);
	v_enter_cur(VT100Vars->vdi_vhandle);

	color0  = xbios(7, 0, 0);			/* Setcolor()	*/
	color3  = xbios(7, 3, 0x777);
	color15 = xbios(7, 15, 0x777);

	/*
	 *	Find out how big a character cell is, and then ask for the
	 *	system font that fills it: 6 point in medium resolution, 13
	 *	point in high.
	 */
	vqt_attributes(VT100Vars->vdi_vhandle, vdi_attr);
	VT100Vars->character_width	 = vdi_attr[6];
	VT100Vars->character_height	 = vdi_attr[7];
	VT100Vars->character_cell_width	 = vdi_attr[8];
	VT100Vars->character_cell_height = vdi_attr[9];

	height = 6;
	if (VT100Vars->character_height > 8)
		height = 13;
	vst_height(VT100Vars->vdi_vhandle, height,
		   &VT100Vars->character_width, &VT100Vars->character_height,
		   &VT100Vars->character_cell_width,
		   &VT100Vars->character_cell_height);

	/*
	 *	Remember the Line-A text settings and replace them with our
	 *	own: our font, our cell height, 24 lines and a screen that
	 *	is 1280 bytes to a text line.
	 */
	VT100Vars->linea_v_cel_my = LINEA_LOW(VT100Vars->linea).v_cel_my;
	VT100Vars->linea_v_cel_wr = LINEA_LOW(VT100Vars->linea).v_cel_wr;
	VT100Vars->linea_v_cel_ht = LINEA_LOW(VT100Vars->linea).v_cel_ht;
	VT100Vars->linea_v_fnt_ad = LINEA_LOW(VT100Vars->linea).v_fnt_ad;

	if (VT100Vars->character_height < 9) {
		LINEA_LOW(VT100Vars->linea).v_fnt_ad = FONT_8_ASCII;
		LINEA_LOW(VT100Vars->linea).v_cel_ht = 8;
		VT100Vars->font_base_table = VT100Vars->font_base_8;
	} else {
		LINEA_LOW(VT100Vars->linea).v_fnt_ad = FONT_16_ASCII;
		LINEA_LOW(VT100Vars->linea).v_cel_ht = 16;
		VT100Vars->font_base_table = VT100Vars->font_base_16;
	}
	LINEA_LOW(VT100Vars->linea).v_cel_my = 23;
	LINEA_LOW(VT100Vars->linea).v_cel_wr = 80 * 16;

	/*
	 *	Set the console's foreground colour: 15 in medium
	 *	resolution, 3 in high.  ESC c and ESC b are the ST's own
	 *	"set background" and "set foreground" sequences.
	 */
	rez = xbios(4);					/* Getrez()	*/
	print_string("\033c");
	device_send_byte(CON, 0);
	print_string("\033b");
	if ((short)rez == 0)
		device_send_byte(CON, 15);
	else
		device_send_byte(CON, 3);

	/*
	 *	An off-screen page, aligned to a 512 byte boundary because
	 *	the shifter needs it.
	 */
	ptr = (char *)gemdos(0x48, SCREENBUF_SIZE);
	VT100Vars->screenMem = (byte *)(((long)ptr + 0x200) & ~0x1FFL);
	if (VT100Vars->screenMem == 0)
		return;

	/*
	 *	Chain onto the 200 Hz timer for the BREAK timing and the
	 *	status line clock.
	 */
	VT100Vars->rs232BusyIRQ = (void *)bios(5, ETV_TIMER, -1L);
	bios(5, ETV_TIMER, RS232_Busy_IRQ);

	saveSSP = (char *)gemdos(0x20, 0L);
	VT100Vars->save_conterm = read_byte(&_conterm);
	VT100Vars->save_nflops  = _nflops;
	gemdos(0x20, saveSSP);

	/*
	 *	Our own serial buffers.  Note that the sizes here are 256
	 *	bytes apiece and the water marks 32 and 224, so the 4K
	 *	buffer the comments elsewhere promise is never allocated.
	 */
	VT100Vars->rs232rx.size = 0x100;
	VT100Vars->rs232rx.head = 0;
	VT100Vars->rs232rx.tail = 0;
	VT100Vars->rs232rx.low  = 0x20;
	VT100Vars->rs232rx.high = 0xE0;

	VT100Vars->rs232rx_rcv	     = 0;
	VT100Vars->rs232rx_wr5	     = 0;
	VT100Vars->rs232rx_highwater = 0;
	VT100Vars->rs232rx_xoff	     = 0;
	VT100Vars->rs232rx_ctr	     = 1;
	VT100Vars->rs232rx_xonoffc   = 0;

	VT100Vars->rs232tx.size = 0x100;
	VT100Vars->rs232tx.head = 0;
	VT100Vars->rs232tx.tail = 0;
	VT100Vars->rs232tx.low  = 0x20;
	VT100Vars->rs232tx.high = 0xE0;

	serialbuf = (byte *)gemdos(0x48, SERIALBUF_SIZE);
	if (serialbuf == 0)
		return;

	VT100Vars->rs232rx.buf = serialbuf;
	VT100Vars->rs232tx.buf = serialbuf + 0x100;

	saveSSP = (char *)gemdos(0x20, 0L);
	VT100Vars->rs232_rcv_buffer_error_irq =
		(void *)rs232_receiver_buffer_error_irq;
	VT100Vars->rs232_transmit_buffer_error_irq =
		(void *)rs232_transmit_buffer_error_irq;
	rs232_setup_irqs();
	gemdos(0x20, saveSSP);

	load_settings();

	print_string("  Atari ST Terminal Emulator\r\n");
	print_string("       Dec VT100 Version\r\n");
	print_string("Copyright 1985,1986 Atari Corp.\r\n");
	print_string("      All rights reserved\r\n");
	print_string("          Version 1.8\r\n");

	terminal_keyboard_loop();

	/*
	 *	Put everything back.
	 */
	saveSSP = (char *)gemdos(0x20, 0L);
	xbios(0x0D, 12, VT100Vars->rs232_rcv_buffer_error_irq);	 /* Mfpint() */
	xbios(0x0D, 10, VT100Vars->rs232_transmit_buffer_error_irq);
	gemdos(0x20, saveSSP);
	gemdos(0x49, serialbuf);				 /* Mfree()  */

	saveSSP = (char *)gemdos(0x20, 0L);
	write_byte(&_conterm, VT100Vars->save_conterm);
	gemdos(0x20, saveSSP);

	bios(5, ETV_TIMER, VT100Vars->rs232BusyIRQ);

	erase_status_line();

	LINEA_LOW(VT100Vars->linea).v_cel_my = VT100Vars->linea_v_cel_my;
	LINEA_LOW(VT100Vars->linea).v_cel_wr = VT100Vars->linea_v_cel_wr;
	LINEA_LOW(VT100Vars->linea).v_cel_ht = VT100Vars->linea_v_cel_ht;
	LINEA_LOW(VT100Vars->linea).v_fnt_ad = VT100Vars->linea_v_fnt_ad;

	VT52_send_esc_E_clear_screen();

	xbios(7, 0, color0);
	xbios(7, 3, color3);
	xbios(7, 15, color15);

	gemdos(0x49, VT100Vars->screenMem);
	gemdos(0x49, VT100Vars->font8_double_width_single_height_ASCII);
	fontmem = VT100Vars->font16_double_width_single_height_ASCII;
	gemdos(0x49, fontmem);

	/*
	 *	The "reset" argument of v_show_c is whatever the low word of
	 *	the font pointer happened to be -- a leftover, but harmless:
	 *	anything other than zero means "only if it was hidden once".
	 */
	reset = (short)fontmem;
	v_eeol(VT100Vars->vdi_vhandle);
	v_show_c(VT100Vars->vdi_vhandle, reset);

	v_clsvwk(VT100Vars->vdi_vhandle);
	if (VT100Vars->vdiOpenFlag != 0)
		v_clswk(VT100Vars->vdi_handle);

	gemdos(0x49, VT100Vars);
	gemdos(0x49, contrl_ptr);
}

/*
 *	sub_open_vwk -- find a free VDI handle and open a virtual workstation
 *
 *	There is no AES to ask, so handles 2 to 16 are simply tried in turn
 *	until v_opnvwk() hands one back.
 */
sub_open_vwk()
{
	short	handle;

	handle = 1;
	VT100Vars->vdi_vhandle = 0;
	while (VT100Vars->vdi_vhandle < 2 && handle < 16) {
		handle++;
		VT100Vars->vdi_vhandle = handle;
		v_opnvwk(VT100Vars->work_in, &VT100Vars->vdi_vhandle,
			 VT100Vars->work_out);
	}
}
