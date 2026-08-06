/*
 *	vdi.h -- the slice of the VDI the terminal emulator uses
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	The emulator does not link against the full AES/VDI binding library.
 *	It carries its own copy of the handful of calls it needs, and keeps
 *	the five VDI arrays in low memory so that they survive the Pexec()
 *	shuffling the cartridge performs.
 */

#ifndef VDI_H
#define VDI_H

/*
 *	The parameter block trap #2 is handed, and the five arrays it points
 *	at.  All of them live at fixed addresses in the $800 page.
 */
typedef struct {
	short	*contrl;
	short	*intin;
	short	*ptsin;
	short	*intout;
	short	*ptsout;
} VDIPB;

#define pblock		(*(VDIPB *)0x0814L)

#define intin_ptr	(*(short **)0x082CL)
#define intout_ptr	(*(short **)0x0830L)
#define ptsin_ptr	(*(short **)0x0834L)
#define ptsout_ptr	(*(short **)0x0838L)
#define contrl_ptr	(*(short **)0x083CL)

/*
 *	contrl[] slots, by name.
 */
#define C_OPCODE	0
#define C_PTSIN_CNT	1
#define C_PTSOUT_CNT	2
#define C_INTIN_CNT	3
#define C_INTOUT_CNT	4
#define C_SUBOPCODE	5
#define C_HANDLE	6
#define C_SRC_MFDB	7		/* contrl[7], contrl[8]  */
#define C_DST_MFDB	9		/* contrl[9], contrl[10] */

/*
 *	Opcodes, so that the bindings below read like the VDI manual.
 */
#define VDI_V_OPNWK		1
#define VDI_V_CLSWK		2
#define VDI_V_ESCAPE		5
#define VDI_V_GTEXT		8
#define VDI_VST_HEIGHT		12
#define VDI_VSL_COLOR		22
#define VDI_VSWR_MODE		32
#define VDI_VQT_ATTRIBUTES	38
#define VDI_V_OPNVWK		100
#define VDI_V_CLSVWK		101
#define VDI_VRO_CPYFM		109
#define VDI_VR_RECFL		114
#define VDI_V_SHOW_C		122
#define VDI_V_HIDE_C		123
#define VDI_VS_CLIP		129

/* sub-opcodes of v_escape */
#define ESC_V_EEOL		2
#define ESC_V_ENTER_CUR		3
#define ESC_V_CURADDRESS	11

/*
 *	Memory form definition block, as passed to vro_cpyfm().
 */
typedef struct {
	void	*fd_addr;
	short	 fd_w;
	short	 fd_h;
	short	 fd_wdwidth;
	short	 fd_stand;
	short	 fd_nplanes;
	short	 fd_r1;
	short	 fd_r2;
	short	 fd_r3;
} MFDB;

/*
 *	Glue in gsx.s.
 */
extern void	_gsx2();		/* trap #2 with pblock		*/
extern void	i_ptr();		/* contrl[7..8]  = pointer	*/
extern void	i_ptr2();		/* contrl[9..10] = pointer	*/

/*
 *	Bindings in vdibind.c.
 */
extern void	v_opnwk();
extern void	v_opnvwk();
extern void	v_clswk();
extern void	v_clsvwk();
extern void	vst_height();
extern void	v_curaddress();
extern void	vro_cpyfm();
extern void	vqt_attributes();
extern short	vsl_color();
extern void	v_enter_cur();
extern void	v_eeol();
extern void	v_hide_c();
extern void	v_show_c();
extern void	vr_recfl();
extern void	v_gtext();
extern short	vswr_mode();
extern void	vs_clip();

#endif	/* VDI_H */
