*-----------------------------------------------------------------------------
*	cart.s -- ROM cartridge header, entry points and GEMDOS trap patch
*
*	Atari ST Terminal Emulator / Dec VT100, Version 1.8
*	Copyright 1985,1986 Atari Corp.
*
*	Reconstructed from the cartridge image; assembles with vasm/devpac.
*
*	The cartridge lives at $FA0000.  It has two jobs:
*
*	  1. CA_INIT runs while TOS is still booting.  It steals a slot in
*	     the VBL queue so that it gets a chance to run once GEMDOS has
*	     installed its own trap #1 handler -- at CA_INIT time that
*	     handler does not exist yet.
*
*	  2. From the VBL it chains itself in front of trap #1 and watches
*	     for the three GEMDOS calls it cares about, so that "ST_TERM.TOS"
*	     can be launched as if it were a program on disk even though it
*	     only ever exists in ROM.
*-----------------------------------------------------------------------------

		include	"atari.i"

*-----------------------------------------------------------------------------
*	Cartridge directory entry
*-----------------------------------------------------------------------------

CA_MAGIC_VALUE	equ	$ABCDEF42
STACK_SIZE	equ	$1400			; 5120 bytes of stack for main()

* Flags in the top byte of CA_INIT
CA_BEFORE_BOOT	equ	$01		; run before the disk boot sector
CA_AFTER_GEMDOS	equ	$02		; run once GEMDOS is up
CA_DESK_ACC	equ	$04		; entry is a desk accessory
CA_DIAGNOSTIC	equ	$08		; entry is a diagnostic cartridge

		section	text
		org	$FA0000

		dc.l	CA_MAGIC_VALUE			; CA_MAGIC
		dc.l	0				; CA_NEXT, last entry
		dc.l	(CA_AFTER_GEMDOS<<24)|CA_INIT	; CA_INIT
		dc.l	CA_RUN				; CA_RUN
		dc.w	$6800				; CA_TIME  13:00:00
		dc.w	$0D05				; CA_DATE  1986-08-05
		dc.l	$00010000			; CA_SIZE  64K
		dc.b	"ST_TERM.TOS",0			; CA_NAME

*-----------------------------------------------------------------------------
*	CA_RUN -- the emulator proper, entered as if it were a TOS program
*
*	    void CA_RUN(BASEPAGE *basepage)
*
*	Reached through Pexec(): the basepage pointer sits at 4(sp).  We
*	shrink the TPA down to the basepage, grab 5K for our own stack and
*	then hand control to main().
*-----------------------------------------------------------------------------

CA_RUN:
		movea.l	sp,a5
		movea.l	4(a5),a5		; a5 = basepage

		move.l	#$100,d0		; keep the basepage only
		move.l	d0,-(sp)
		move.l	a5,-(sp)
		move.w	#0,-(sp)
		move.w	#$4A,-(sp)		; Mshrink()
		trap	#1
		adda.w	#12,sp
		tst.l	d0
		bne.s	.leave			; could not shrink -- give up

		move.l	#STACK_SIZE,-(sp)
		move.w	#$48,-(sp)		; Malloc()
		trap	#1
		addq.w	#6,sp
		tst.l	d0
		beq.s	.leave			; no memory -- give up

		add.w	#STACK_SIZE,d0		; stacks grow downwards
		movea.l	d0,sp

		jsr	main

		movea.l	PatchMemoryVars,a0
		clr.w	PM_launch_via_init(a0)	; we came back by ourselves

.leave:
		move.l	#0,-(sp)		; Pterm0()
		trap	#1
		illegal				; never reached

*-----------------------------------------------------------------------------
*	CA_INIT -- called by TOS while the system is coming up
*
*	Carve a PATCHMEM block off the bottom of the TPA (_membot) and hook
*	ourselves into the VBL queue.  GEMDOS does not exist yet at this
*	point, which is why the real work is deferred to PATCHED_VBL_IRQ.
*-----------------------------------------------------------------------------

CA_INIT:
		movem.l	a0/a1,-(sp)

		movea.l	_membot,a0
		move.l	a0,PatchMemoryVars	; our variables live at membot
		adda.l	#PM_SIZEOF,a0
		move.l	a0,_membot		; ... and TPA starts above them

		movea.l	PatchMemoryVars,a0
		move.w	#1,PM_launchFlag(a0)	; "launch ST_TERM.TOS next"
		move.w	#1,PM_launch_via_init(a0)

		movea.l	_vblqueue,a1
		adda.l	#7*4,a1			; slot 7 of the VBL queue
		move.l	(a1),PM_savedFunction(a0)
		move.l	#PATCHED_VBL_IRQ,(a1)

		movem.l	(sp)+,a0/a1
		rts

*-----------------------------------------------------------------------------
*	PATCHED_VBL_IRQ -- runs from the VBL queue during the boot
*
*	Wait until trap #1 has a handler, then unhook ourselves from the VBL
*	queue and hook the GEMDOS trap instead.  PM_savedFunction is reused:
*	first it holds the VBL slot we displaced, afterwards the GEMDOS
*	handler we displaced.
*-----------------------------------------------------------------------------

PATCHED_VBL_IRQ:
		tst.l	trap_gemdos
		beq.s	.notyet			; GEMDOS not installed yet

		movem.l	a0/a1,-(sp)
		movea.l	PatchMemoryVars,a1

		movea.l	_vblqueue,a0
		adda.l	#7*4,a0
		move.l	PM_savedFunction(a1),(a0)	; restore the VBL slot

		move.l	trap_gemdos,PM_savedFunction(a1)
		move.l	#PATCHED_GEMDOS_TRAP,trap_gemdos

		movem.l	(sp)+,a0/a1
.notyet:
		rts

*-----------------------------------------------------------------------------
*	PATCHED_GEMDOS_TRAP -- our trap #1 front end
*
*	Three calls are intercepted, everything else falls through to the
*	handler we displaced:
*
*	  Fsetdta ($1A?)   -- see below, the opcode compared is $000E
*	  Fopen   ($3B)    -- a filename starting with 'c'
*	  Pexec   ($4B)    -- the actual launch mechanism
*
*	On entry we are in supervisor mode with an exception frame of
*	sr.w/pc.l on the supervisor stack.  The GEMDOS arguments however
*	live on whichever stack the caller used, so d0 is set up as the
*	offset that skips the frame: 6 when the caller was already in
*	supervisor mode, 0 after switching sp to the user stack.
*-----------------------------------------------------------------------------

PATCHED_GEMDOS_TRAP:
		move.l	sp,_gemdos_sp		; remember the supervisor frame
		moveq	#6,d0			; skip sr.w + pc.l
		btst	#5,(sp)			; caller already supervisor?
		bne.s	.stackok
		move	usp,sp			; no -- arguments are on the USP
		clr.w	d0
.stackok:
		cmpi.w	#$0E,0(sp,d0.w)		; Dsetdrv()
		bne.s	.notsetdrv
		cmpi.w	#$16,2(sp,d0.w)		; (result never tested)
		andi.w	#$0F,2(sp,d0.w)		; clamp the drive to A..P
		bra.w	.chain

.notsetdrv:
		cmpi.w	#$3B,0(sp,d0.w)		; Dsetpath()
		bne.s	.notsetpath
		movea.l	2(sp,d0.w),a1
		cmpi.b	#'c',(a1)		; path on drive "c"?
		beq.w	.fail			; ... report an error
		bra.w	.chain

.notsetpath:
		cmpi.w	#$4B,0(sp,d0.w)		; Pexec()
		bne.w	.chain

		movea.l	PatchMemoryVars,a0
		tst.w	PM_launchFlag(a0)
		beq.w	.chain			; nothing to launch
		cmpi.w	#2,PM_launchFlag(a0)
		beq.s	.relaunch

*
*	launchFlag == 1: the first Pexec() the system makes is rewritten so
*	that it loads our launcher stub instead.  The caller's arguments are
*	copied into PATCHMEM, and a fresh argument block is built in their
*	place:
*
*	    Pexec(5, "", PATCH_NEW_PEXEC, 0L)	-- create a basepage only
*
*	The mode word is saved with a move.l rather than a move.w, so every
*	slot from PM_save_mode on holds a value straddling two arguments and
*	the save consumes 24 bytes where the call only occupies 22.  The
*	restore below is skewed by exactly the same amount, so the byte
*	stream that goes back on the stack is still correct -- it just ends
*	up two bytes lower, which is why _gemdos_sp is rewritten afterwards.
*
		clr.w	PM_launchFlag(a0)
		movea.l	_gemdos_sp,sp
		move.w	(sp)+,PM_save_sr(a0)
		move.l	(sp)+,PM_save_pc(a0)
		move.w	(sp)+,PM_save_fn(a0)		; $4B
		move.l	(sp)+,PM_save_mode(a0)		; mode.w, name high word
		move.l	(sp)+,PM_save_name(a0)		; name low, cmdline high
		move.l	(sp)+,PM_save_cmdline(a0)	; cmdline low, env high
		move.l	(sp)+,PM_save_env(a0)		; env low, two bytes over

		clr.l	-(sp)				; env    = NULL
		move.l	#sEmptyString,-(sp)		; cmdline = ""
		clr.l	-(sp)				; name   = NULL
		move.w	#5,-(sp)			; mode 5, basepage only
		move.w	#$4B,-(sp)			; Pexec()
		move.l	#PATCH_NEW_PEXEC,-(sp)		; return here instead
		move.w	PM_save_sr(a0),-(sp)
		move.l	sp,_gemdos_sp
		bra.s	.chain

*
*	launchFlag == 2: the launcher stub has finished, so put the original
*	Pexec() arguments back on the stack and let the system carry on as
*	if nothing had happened.
*
.relaunch:
		clr.w	PM_launchFlag(a0)
		movea.l	_gemdos_sp,sp
		adda.w	#22,sp				; drop the rewritten call
		move.l	PM_save_env(a0),-(sp)
		move.l	PM_save_cmdline(a0),-(sp)
		move.l	PM_save_name(a0),-(sp)
		move.l	PM_save_mode(a0),-(sp)
		move.w	PM_save_fn(a0),-(sp)
		move.l	PM_save_pc(a0),-(sp)
		move.w	PM_save_sr(a0),-(sp)
		move.l	sp,_gemdos_sp

.chain:
		movea.l	_gemdos_sp,sp
		movea.l	PatchMemoryVars,a2
		movea.l	PM_savedFunction(a2),a2
		jmp	(a2)			; on to the real GEMDOS
		illegal

.fail:
		movea.l	_gemdos_sp,sp
		moveq	#-1,d0			; EERROR
		rte

*-----------------------------------------------------------------------------
*	PATCH_NEW_PEXEC -- return address planted in the rewritten Pexec()
*
*	d0 holds the basepage GEMDOS just created for us.  Point its text
*	base at the launcher stub and start it with a mode 4 Pexec().
*-----------------------------------------------------------------------------

PATCH_NEW_PEXEC:
		movea.l	d0,a0
		move.l	#app_launcher_app,BP_tbase(a0)

		clr.l	-(sp)			; env
		move.l	a0,-(sp)		; basepage
		move.l	a0,-(sp)		; unused for mode 4
		move.w	#4,-(sp)		; "just go"
		move.w	#$4B,-(sp)		; Pexec()
		trap	#1
		illegal				; never reached

*-----------------------------------------------------------------------------
*	app_launcher_app -- runs as an ordinary TOS program
*
*	Its only purpose is to load the cartridge as if it had come off a
*	disk: shrink to 512 bytes, force 80 column monochrome-ish text,
*	create a basepage, point it at CA_RUN and go.  When CA_RUN returns
*	we set launchFlag = 2 so that the trap patch above replays the very
*	first Pexec() the system originally wanted to make.
*-----------------------------------------------------------------------------

app_launcher_app:
		movea.l	sp,a5
		movea.l	4(a5),a5		; a5 = our basepage

		move.l	#$100,d0
		add.l	#$100,d0		; 512 bytes: basepage + stack
		move.l	d0,-(sp)
		move.l	a5,-(sp)
		adda.w	d0,a5			; new top of our stack
		clr.w	-(sp)
		move.w	#$4A,-(sp)		; Mshrink()
		trap	#1
		movea.l	a5,sp

		move.w	#4,-(sp)		; Getrez()
		trap	#14
		addq.w	#2,sp
		cmpi.w	#2,d0			; already high resolution?
		beq.s	.rezok

		move.w	#1,-(sp)		; medium resolution
		move.l	#-1,-(sp)		; keep the physical base
		move.l	#-1,-(sp)		; keep the logical base
		move.w	#5,-(sp)		; Setscreen()
		trap	#14
		adda.w	#12,sp
.rezok:
		clr.l	-(sp)			; env     = NULL
		clr.l	-(sp)			; cmdline = NULL
		clr.l	-(sp)			; name    = NULL
		move.w	#5,-(sp)		; basepage only
		move.w	#$4B,-(sp)		; Pexec()
		trap	#1
		adda.w	#16,sp

		movea.l	d0,a0
		move.l	#CA_RUN,BP_tbase(a0)	; run the cartridge

		clr.l	-(sp)
		move.l	a0,-(sp)
		move.l	a0,-(sp)
		move.w	#4,-(sp)		; "just go"
		move.w	#$4B,-(sp)		; Pexec()
		trap	#1
		adda.w	#16,sp

		movea.l	PatchMemoryVars,a0
		move.w	#2,PM_launchFlag(a0)	; replay the original Pexec()

		move.l	#sEmptyString,-(sp)	; env
		move.l	#sEmptyString,-(sp)	; cmdline
		move.l	#sEmptyString,-(sp)	; name
		move.w	#5,-(sp)
		move.w	#$4B,-(sp)		; Pexec()
		trap	#1
		illegal				; never reached

		end
