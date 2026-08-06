#
#	Makefile -- ST_TERM.TOS, the Atari ST VT100 terminal emulator cartridge
#
#	The original was built with the Alcyon C compiler and AS68 that came
#	with the Atari ST developer kit.  This file is written for vasm and a
#	68000 C compiler with the same calling convention; adjust CC, AS and
#	LD to whatever toolchain you have.
#
#	The result is a 64K image to be burned into a cartridge, based at
#	$FA0000.  cart.o must come first: its ORG places the cartridge
#	directory entry at the very start of the ROM.
#

CC	= cc68
AS	= vasmm68k_mot
LD	= ld68

INCLUDE	= ../include

CFLAGS	= -I$(INCLUDE) -O
ASFLAGS	= -I$(INCLUDE) -Fvobj -m68000 -quiet
LDFLAGS	= -T $(BASE)

BASE	= 0xFA0000

OBJS	= cart.o lowlevel.o gsx.o rs232.o lineablt.o \
	  main.o keyboard.o vt100.o vt100cmd.o vt52.o \
	  output.o status.o linea.o device.o vdibind.o \
	  settings.o setupa.o setupb.o setupc.o \
	  fonts.o

all:	VT100.bin

VT100.bin:	$(OBJS)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

.c.o:
	$(CC) $(CFLAGS) -c $<

.s.o:
	$(AS) $(ASFLAGS) -o $@ $<

clean:
	rm -f $(OBJS) VT100.bin

#
#	Header dependencies.
#
$(OBJS):	$(INCLUDE)/atari.h $(INCLUDE)/vt100.h

main.o keyboard.o vt100.o vt100cmd.o vt52.o linea.o status.o:	$(INCLUDE)/linea.h
main.o vt100.o vt100cmd.o vt52.o status.o vdibind.o:		$(INCLUDE)/vdi.h
setupa.o setupb.o setupc.o settings.o:				$(INCLUDE)/vdi.h

cart.o lowlevel.o gsx.o rs232.o lineablt.o:			$(INCLUDE)/atari.i
