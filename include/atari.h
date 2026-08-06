/*
 *	atari.h -- Atari ST system definitions used by the terminal emulator
 *
 *	Reconstructed from the ST_TERM.TOS cartridge image (VT100.bin),
 *	"Atari ST Terminal Emulator / Dec VT100, Version 1.8",
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Nothing in this file is specific to the emulator; it is the
 *	system-wide vocabulary the sources are written against.
 */

#ifndef ATARI_H
#define ATARI_H

/*
 *	Basic types.  The compilers of the period had no <stdint.h>, so the
 *	sizes below are the ones the 68000 ABI gives us: short is 16 bits,
 *	int is 16 bits, long is 32 bits.
 */
typedef unsigned char	byte;
typedef unsigned short	uword;
typedef unsigned long	ulong;

/*
 *	Truth values.  Two flavours, because the emulator's state block
 *	mixes byte sized and word sized flags and the layout of that block
 *	is fixed by the ST_TERM.OPT file format.
 */
typedef char	BOOL;
typedef short	BOOLs;

#define NO	0
#define YES	1

/*
 *	System variables in low memory.  They are addressed absolutely; the
 *	emulator runs in supervisor mode for most of its life and pokes them
 *	directly rather than going through Setexc()/Supexec().
 */
#define trap_gemdos	(*(long *)0x0084L)	/* trap #1 vector	*/
#define trap_2		(*(long *)0x0088L)	/* trap #2 vector (GEM)	*/
#define trap_bios	(*(long *)0x00B4L)	/* trap #13 vector	*/
#define trap_xbios	(*(long *)0x00B8L)	/* trap #14 vector	*/

#define rs232_transmit_buffer_error_irq	(*(long *)0x0128L)
#define rs232_receiver_buffer_error_irq	(*(long *)0x0130L)

#define _membot		(*(char **)0x0432L)	/* bottom of TPA	*/
#define _vblqueue	(*(long ***)0x0456L)	/* VBL handler slots	*/
#define _nflops		(*(short *)0x04A6L)	/* number of floppies	*/
#define _conterm	(*(byte *)0x0484L)	/* keyboard/bell flags	*/

/*
 *	_conterm bits, as poked by the SET-UP screens.
 */
#define CONTERM_KEY_CLICK	0x01
#define CONTERM_KEY_REPEAT	0x02
#define CONTERM_SYSTEM_BELL	0x04
#define CONTERM_KBSHIFT		0x08

/*
 *	GEMDOS/BIOS device numbers (Bconin/Bconout/Bconstat).
 */
typedef short	DEVICE;

#define PRINTER		0
#define AUX		1
#define CON		2
#define MIDI		3
#define KEYBOARD	4
#define SCREEN		5

/*
 *	BIOS serial input/output record.  The emulator keeps its own pair of
 *	them inside VT100VarStruct rather than using the BIOS ones, so that
 *	its interrupt handlers can do XON/XOFF the way the VT100 wants.
 */
typedef struct {
	byte	*buf;			/* ring buffer			*/
	short	 size;			/* size of the buffer		*/
	short	 head;			/* index of the next byte read	*/
	short	 tail;			/* index of the next byte free	*/
	short	 low;			/* XON  water mark		*/
	short	 high;			/* XOFF water mark		*/
} IOREC;

/*
 *	The scratch area CA_INIT carves out below the TPA.  It holds the
 *	arguments of the first Pexec() the system makes, so that the trap
 *	patch in cart.s can replay it after the emulator has run.  The save
 *	slots are skewed by two bytes from save_pexec_mode on; see cart.s.
 */
typedef struct {
	char	*saved_functionPtr;
	short	 launchFlag;
	short	 save_pexec_sr;
	short	 save_pexec_pc_hi;
	short	 save_pexec_pc_lo;
	short	 save_pexec_gemdos_fn;
	short	 save_pexec_mode;
	long	 save_pexec_name;
	long	 save_pexec_cmdline;
	long	 save_pexec_env;
	short	 launch_via_init_Flag;
} PATCHMEM;

#define PatchMemoryVars	(*(PATCHMEM **)0x0800L)

/*
 *	The GEMDOS basepage, as handed to CA_RUN and to the launcher stub.
 */
typedef struct basepage {
	char		*p_lowtpa;
	char		*p_hitpa;
	char		*p_tbase;
	long		 p_tlen;
	char		*p_dbase;
	long		 p_dlen;
	char		*p_bbase;
	long		 p_blen;
	char		*p_dta;
	struct basepage	*p_parent;
	long		 p_resrvd0;
	char		*p_env;
	char		 p_resrvd1[80];
	char		 p_cmdlin[128];
} BASEPAGE;

/*
 *	GDOS/VDI font header.  Only the fields the emulator touches are
 *	interesting: it steals dat_table and the cell metrics so it can blit
 *	the 8x8 and 8x16 fonts by hand.
 */
typedef struct font_hdr {
	short	 font_id;
	short	 point;
	char	 name[32];
	uword	 first_ade;
	uword	 last_ade;
	uword	 top;
	uword	 ascent;
	uword	 half;
	uword	 descent;
	uword	 bottom;
	uword	 max_char_width;
	uword	 max_cell_width;
	uword	 left_offset;
	uword	 right_offset;
	uword	 thicken;
	uword	 ul_size;
	uword	 lighten;
	uword	 skew;
	uword	 flags;
	byte	*hor_table;
	uword	*off_table;
	uword	*dat_table;
	uword	 form_width;
	uword	 form_height;
	struct font_hdr *next_font;
} FONT_HDR;

/*
 *	MFP 68901 registers touched by the RS232 code.
 */
#define MFP_BASE		((volatile byte *)0xFFFFFA01L)
#define MFP_TIMER_CD_CTRL	(*(volatile byte *)0xFFFFFA1DL)
#define MFP_TIMER_D_DATA	(*(volatile byte *)0xFFFFFA25L)
#define MFP_TRANSMITTER_STATUS	(*(volatile byte *)0xFFFFFA2DL)

/*
 *	GEMDOS, BIOS and XBIOS entry points.  These are the hand written
 *	trampolines in lowlevel.s; they push a variable argument list and
 *	execute the appropriate trap.  Declared without prototypes, the way
 *	the compiler of the day wanted them.
 */
extern long	gemdos();
extern long	bios();
extern long	xbios();
extern long	xbios_from_IRQ();

/*
 *	Helpers, also in lowlevel.s.
 */
extern long	ldiv();				/* 32/32 divide, rem in _ldivr */
extern long	_ldivr;				/* remainder of the last ldiv  */

extern void	memcpy();
extern void	memmove_up();
extern void	memmove_down();

extern byte	read_byte();			/* supervisor byte peek  */
extern void	write_byte();			/* supervisor byte poke  */

#endif	/* ATARI_H */
