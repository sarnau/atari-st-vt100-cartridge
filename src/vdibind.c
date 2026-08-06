/*
 *	vdibind.c -- the emulator's private VDI bindings
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Ordinary GEM bindings, with one twist: the calls that need an array
 *	of their own (work_out, the clipping rectangle, the fill rectangle)
 *	point pblock at the caller's array for the duration of the call and
 *	put the standard arrays back afterwards.  That way the emulator only
 *	has to keep one set of VDI arrays around.
 */

#include "atari.h"
#include "vdi.h"

/*
 *	v_opnwk -- open the physical workstation
 *
 *	work_out is split the way the VDI expects it: 45 integers followed
 *	by 12 coordinate pairs.
 */
v_opnwk(work_in, handle, work_out)
short	*work_in;
short	*handle;
short	*work_out;
{
	pblock.intin  = work_in;
	pblock.intout = work_out;
	pblock.ptsout = &work_out[45];

	contrl_ptr[C_OPCODE]    = VDI_V_OPNWK;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 11;
	_gsx2();
	*handle = contrl_ptr[C_HANDLE];

	pblock.intin  = intin_ptr;
	pblock.intout = intout_ptr;
	pblock.ptsout = ptsout_ptr;
	pblock.ptsin  = ptsin_ptr;
}

/*
 *	v_opnvwk -- open a virtual workstation on the physical one
 *
 *	*handle is both the input (the physical handle) and the output (the
 *	new virtual handle).
 */
v_opnvwk(work_in, handle, work_out)
short	*work_in;
short	*handle;
short	*work_out;
{
	pblock.intin  = work_in;
	pblock.intout = work_out;
	pblock.ptsout = &work_out[45];

	contrl_ptr[C_OPCODE]    = VDI_V_OPNVWK;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 11;
	contrl_ptr[C_HANDLE]    = *handle;
	_gsx2();
	*handle = contrl_ptr[C_HANDLE];

	pblock.intin  = intin_ptr;
	pblock.intout = intout_ptr;
	pblock.ptsout = ptsout_ptr;
	pblock.ptsin  = ptsin_ptr;
}

/*
 *	v_clswk -- close the physical workstation
 */
v_clswk(handle)
short	handle;
{
	contrl_ptr[C_OPCODE]    = VDI_V_CLSWK;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();
}

/*
 *	v_clsvwk -- close a virtual workstation
 */
v_clsvwk(handle)
short	handle;
{
	contrl_ptr[C_OPCODE]    = VDI_V_CLSVWK;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();
}

/*
 *	vst_height -- set the character cell height, in pixels
 *
 *	Returns the resulting character and cell metrics through the four
 *	pointers.  The emulator uses this to find out how big the 8x8 and
 *	8x16 system fonts really are.
 */
vst_height(handle, height, char_width, char_height, cell_width, cell_height)
short	handle;
short	height;
short	*char_width;
short	*char_height;
short	*cell_width;
short	*cell_height;
{
	ptsin_ptr[0] = 0;
	ptsin_ptr[1] = height;

	contrl_ptr[C_OPCODE]    = VDI_VST_HEIGHT;
	contrl_ptr[C_PTSIN_CNT] = 1;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();

	*char_width  = ptsout_ptr[0];
	*char_height = ptsout_ptr[1];
	*cell_width  = ptsout_ptr[2];
	*cell_height = ptsout_ptr[3];
}

/*
 *	v_curaddress -- park the alpha cursor at row, column
 */
v_curaddress(handle, row, column)
short	handle;
short	row;
short	column;
{
	intin_ptr[0] = row;
	intin_ptr[1] = column;

	contrl_ptr[C_OPCODE]     = VDI_V_ESCAPE;
	contrl_ptr[C_PTSIN_CNT]  = 0;
	contrl_ptr[C_INTIN_CNT]  = 2;
	contrl_ptr[C_SUBOPCODE]  = ESC_V_CURADDRESS;
	contrl_ptr[C_HANDLE]     = handle;
	_gsx2();
}

/*
 *	vro_cpyfm -- raster copy, opaque
 *
 *	This is the workhorse behind scrolling and behind the double width
 *	and double height character cells.
 */
vro_cpyfm(handle, mode, points, src, dst)
short	handle;
short	mode;
short	*points;
MFDB	*src;
MFDB	*dst;
{
	intin_ptr[0] = mode;
	i_ptr(src);
	i_ptr2(dst);
	pblock.ptsin = points;

	contrl_ptr[C_OPCODE]    = VDI_VRO_CPYFM;
	contrl_ptr[C_PTSIN_CNT] = 4;
	contrl_ptr[C_INTIN_CNT] = 1;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();

	pblock.ptsin = ptsin_ptr;
}

/*
 *	vqt_attributes -- read back the current text attributes
 *
 *	attributes[] is six integers followed by two coordinate pairs.
 */
vqt_attributes(handle, attributes)
short	handle;
short	*attributes;
{
	pblock.intout = attributes;
	pblock.ptsout = &attributes[6];

	contrl_ptr[C_OPCODE]    = VDI_VQT_ATTRIBUTES;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();

	pblock.intout = intout_ptr;
	pblock.ptsout = ptsout_ptr;
}

/*
 *	vsl_color -- set the polyline colour, returns the colour actually used
 *
 *	The colour index is written to intout rather than to intin, so the
 *	VDI never sees it and the value read back afterwards is simply the
 *	one just written.  Harmless here: the emulator only ever asks for
 *	colour 1 on a monochrome screen.
 */
short
vsl_color(handle, color)
short	handle;
short	color;
{
	intout_ptr[0] = color;

	contrl_ptr[C_OPCODE]    = VDI_VSL_COLOR;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 1;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();

	return (intout_ptr[0]);
}

/*
 *	v_enter_cur -- enter alpha (text) mode and home the cursor
 */
v_enter_cur(handle)
short	handle;
{
	contrl_ptr[C_OPCODE]    = VDI_V_ESCAPE;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_SUBOPCODE] = ESC_V_ENTER_CUR;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();
}

/*
 *	v_eeol -- erase from the alpha cursor to the end of the line
 */
v_eeol(handle)
short	handle;
{
	contrl_ptr[C_OPCODE]    = VDI_V_ESCAPE;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_SUBOPCODE] = ESC_V_EEOL;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();
}

/*
 *	v_hide_c -- hide the mouse pointer
 */
v_hide_c(handle)
short	handle;
{
	contrl_ptr[C_OPCODE]    = VDI_V_HIDE_C;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();
}

/*
 *	v_show_c -- show the mouse pointer
 *
 *	reset == 0 forces it visible however deeply it was hidden.
 */
v_show_c(handle, reset)
short	handle;
short	reset;
{
	intin_ptr[0] = reset;

	contrl_ptr[C_OPCODE]    = VDI_V_SHOW_C;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 1;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();
}

/*
 *	vr_recfl -- fill a rectangle with the current fill attributes
 */
vr_recfl(handle, points)
short	handle;
short	*points;
{
	pblock.ptsin = points;

	contrl_ptr[C_OPCODE]    = VDI_VR_RECFL;
	contrl_ptr[C_PTSIN_CNT] = 2;
	contrl_ptr[C_INTIN_CNT] = 0;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();

	pblock.ptsin = ptsin_ptr;
}

/*
 *	v_gtext -- draw a graphic text string at x, y
 */
v_gtext(handle, x, y, string)
short	handle;
short	x;
short	y;
char	*string;
{
	register short	i;
	register short	c;

	ptsin_ptr[0] = x;
	ptsin_ptr[1] = y;

	i = 0;
	do {
		c = *string & 0xFF;
		intin_ptr[i] = c;
		string++;
		i++;
	} while (c != 0);

	contrl_ptr[C_OPCODE]    = VDI_V_GTEXT;
	contrl_ptr[C_PTSIN_CNT] = 1;
	contrl_ptr[C_INTIN_CNT] = --i;		/* without the terminator */
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();
}

/*
 *	vswr_mode -- set the writing mode, returns the mode actually used
 */
short
vswr_mode(handle, mode)
short	handle;
short	mode;
{
	intin_ptr[0] = mode;

	contrl_ptr[C_OPCODE]    = VDI_VSWR_MODE;
	contrl_ptr[C_PTSIN_CNT] = 0;
	contrl_ptr[C_INTIN_CNT] = 1;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();

	return (intout_ptr[0]);
}

/*
 *	vs_clip -- set or clear the clipping rectangle
 */
vs_clip(handle, flag, points)
short	handle;
short	flag;
short	*points;
{
	pblock.ptsin = points;
	intin_ptr[0] = flag;

	contrl_ptr[C_OPCODE]    = VDI_VS_CLIP;
	contrl_ptr[C_PTSIN_CNT] = 2;
	contrl_ptr[C_INTIN_CNT] = 1;
	contrl_ptr[C_HANDLE]    = handle;
	_gsx2();

	pblock.ptsin = ptsin_ptr;
}
