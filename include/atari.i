*-----------------------------------------------------------------------------
*	atari.i -- assembler counterpart of atari.h / vt100.h
*
*	Atari ST Terminal Emulator / Dec VT100, Version 1.8
*	Copyright 1985,1986 Atari Corp.
*-----------------------------------------------------------------------------

		ifnd	ATARI_I
ATARI_I		set	1

*-----------------------------------------------------------------------------
*	Exception vectors and system variables
*-----------------------------------------------------------------------------

trap_gemdos	equ	$0084		; trap #1  vector
trap_2		equ	$0088		; trap #2  vector (GEM/VDI)
trap_bios	equ	$00B4		; trap #13 vector
trap_xbios	equ	$00B8		; trap #14 vector

rs232_txerr_irq	equ	$0128		; MFP transmit error vector
rs232_rxerr_irq	equ	$0130		; MFP receive error vector

_membot		equ	$0432		; bottom of the TPA
_vblqueue	equ	$0456		; VBL handler table
_conterm	equ	$0484		; key click / repeat / bell flags
_nflops		equ	$04A6		; number of attached floppies

CONTERM_KEY_CLICK	equ	1
CONTERM_KEY_REPEAT	equ	2
CONTERM_SYSTEM_BELL	equ	4
CONTERM_KBSHIFT		equ	8

*-----------------------------------------------------------------------------
*	The emulator's own scratch area, carved out of low memory at $800.
*	It survives the Pexec() dance that the trap patch performs, which is
*	why it cannot live in the program's own bss.
*-----------------------------------------------------------------------------

PatchMemoryVars	equ	$0800		; PATCHMEM *
_gemdos_sp	equ	$0804		; sp inside PATCHED_GEMDOS_TRAP
_trap_sp	equ	$0808		; return address across trap glue
_xbios_irq_sp	equ	$080C		; ... for the interrupt-safe variant
_ldivr		equ	$0810		; remainder of the last ldiv()
pblock		equ	$0814		; VDIPB handed to trap #2
VT100Vars	equ	$0828		; VT100VarStruct *
intin_ptr	equ	$082C
intout_ptr	equ	$0830
ptsin_ptr	equ	$0834
ptsout_ptr	equ	$0838
contrl_ptr	equ	$083C

*	VDI parameter block (pblock)
PB_contrl	equ	0
PB_intin	equ	4
PB_ptsin	equ	8
PB_intout	equ	12
PB_ptsout	equ	16

*-----------------------------------------------------------------------------
*	PATCHMEM -- allocated below the TPA by CA_INIT
*
*	The seven save slots hold the arguments of the very first Pexec()
*	the system performs, so that it can be replayed once the emulator
*	has run.  Their boundaries are skewed by two bytes from the third
*	slot on; see the commentary in cart.s.
*-----------------------------------------------------------------------------

PM_savedFunction	equ	0	; displaced VBL slot, then GEMDOS trap
PM_launchFlag		equ	4	; 0 idle, 1 divert Pexec, 2 replay it
PM_save_sr		equ	6
PM_save_pc		equ	8
PM_save_fn		equ	12
PM_save_mode		equ	14
PM_save_name		equ	16
PM_save_cmdline		equ	20
PM_save_env		equ	24
PM_launch_via_init	equ	28
PM_SIZEOF		equ	40

*-----------------------------------------------------------------------------
*	GEMDOS basepage
*-----------------------------------------------------------------------------

BP_lowtpa	equ	0
BP_hitpa	equ	4
BP_tbase	equ	8
BP_tlen		equ	12
BP_dbase	equ	16
BP_dlen		equ	20
BP_bbase	equ	24
BP_blen		equ	28
BP_dta		equ	32
BP_parent	equ	36
BP_env		equ	44
BP_cmdlin	equ	128
BP_SIZEOF	equ	256

*-----------------------------------------------------------------------------
*	BIOS serial input/output record
*-----------------------------------------------------------------------------

IOREC_buf	equ	0
IOREC_size	equ	4
IOREC_head	equ	6
IOREC_tail	equ	8
IOREC_low	equ	10
IOREC_high	equ	12
IOREC_SIZEOF	equ	14

*-----------------------------------------------------------------------------
*	MFP 68901
*-----------------------------------------------------------------------------

MFP_BASE		equ	$FFFFFA01
MFP_TIMER_CD_CTRL	equ	$FFFFFA1D
MFP_TIMER_D_DATA	equ	$FFFFFA25
MFP_TRANSMITTER_STATUS	equ	$FFFFFA2D

		endc
