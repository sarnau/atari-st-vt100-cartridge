/*
 *	device.c -- character in and out, and the break timer
 *
 *	Atari ST Terminal Emulator / Dec VT100, Version 1.8
 *	Copyright 1985,1986 Atari Corp.
 *
 *	Everything that reads or writes a character funnels through the
 *	three device_ routines.  The AUX device is special: it does not go
 *	near the BIOS, it goes to the private handlers in rs232.s.  Those
 *	handlers need supervisor mode, so each call is bracketed with a
 *	Super() pair -- Super(0L) switches in and returns the old stack,
 *	Super(that) switches back.
 */

#include "atari.h"
#include "vt100.h"

extern long	_bcon6stat();
extern long	_bcon6in();
extern void	_bcon6out();

/*
 *	device_send_byte -- write one character to a device
 */
long
device_send_byte(dev, ch)
DEVICE	dev;
char	ch;
{
	char	*saveSSP;
	long	 ret;

	if (dev == AUX) {
		saveSSP = (char *)gemdos(0x20, 0L);	/* Super()	*/
		ret = _bcon6out((short)ch);
		gemdos(0x20, saveSSP);
	} else {
		ret = bios(3, dev, (short)ch);		/* Bconout()	*/
	}
	return (ret);
}

/*
 *	device_has_data -- is a character waiting?
 *
 *	While a file is being sent up the line, the answer is always "no":
 *	instead the console is polled so that the UNDO key (scan code $52
 *	in the high word of Bconin's result) can abort the transfer.
 */
long
device_has_data(dev)
DEVICE	dev;
{
	char	*saveSSP;
	long	 hasData;

	if (VT100Vars->transmissionActiveFlag == NO) {
		if (dev == AUX) {
			saveSSP = (char *)gemdos(0x20, 0L);
			hasData = _bcon6stat();
			gemdos(0x20, saveSSP);
		} else {
			hasData = bios(1, dev);		/* Bconstat()	*/
		}
	} else {
		hasData = bios(1, CON);
		if (hasData != 0) {
			hasData = bios(2, CON);		/* Bconin()	*/
			if (hasData == 0x00520000L)	/* UNDO		*/
				VT100Vars->transmissionActiveFlag = NO;
		}
		hasData = 0;
	}
	return (hasData);
}

/*
 *	device_get_byte -- read one character from a device
 */
long
device_get_byte(dev)
DEVICE	dev;
{
	char	*saveSSP;
	long	 ch;

	if (dev == AUX) {
		saveSSP = (char *)gemdos(0x20, 0L);
		ch = _bcon6in();
		gemdos(0x20, saveSSP);
	} else {
		ch = bios(2, dev);			/* Bconin()	*/
	}
	return (ch);
}

/*
 *	read_byte, write_byte -- peek and poke a hardware register
 *
 *	Written as functions so that the compiler cannot cache the value or
 *	reorder the access; the MFP registers they touch change underneath
 *	us.
 */
byte
read_byte(addr)
byte	*addr;
{
	return (*addr);
}

write_byte(addr, val)
byte	*addr;
byte	val;
{
	*addr = val;
}

/*
 *	RS232_Busy_IRQ -- chained onto the system 200 Hz timer handler
 *
 *	Two jobs.  It runs down the timer that decides how long a BREAK
 *	lasts: a plain BREAK holds the line for 12 ticks, SHIFT-BREAK for
 *	175 ticks, after which the line is released and the modem is hung
 *	up with Offgibit().  And it decrements the counter that tells the
 *	keyboard loop when to redraw the clock on the status line.
 *
 *	Calling the XBIOS from an interrupt means moving _savptr out of the
 *	way first, otherwise the register save area of whatever call we
 *	interrupted is overwritten.
 */
#define _savptr		(*(long *)0x04A2L)

#define BREAK_TICKS		12	/* BREAK			*/
#define LONG_BREAK_TICKS	175	/* SHIFT-BREAK, then hang up	*/

#define MFP_TSR_BREAK		0x08	/* transmitter status: send break */

RS232_Busy_IRQ(param)
short	param;
{
	byte	status;

	if (VT100Vars->scrollMode != SCROLL_MODE_ACTIVE) {
		if (VT100Vars->RS232_IRQ_count == 0) {
			VT100Vars->RS232_IRQ_count++;
			status = read_byte(&MFP_TRANSMITTER_STATUS);
			write_byte(&MFP_TRANSMITTER_STATUS,
				   status | MFP_TSR_BREAK);
		} else if ((VT100Vars->RS232_IRQ_count == BREAK_TICKS &&
			    VT100Vars->scrollMode == SCROLL_MODE_STOP) ||
			   (VT100Vars->RS232_IRQ_count == LONG_BREAK_TICKS &&
			    VT100Vars->scrollMode == SCROLL_MODE_STOP_FOR_BREAK)) {
			VT100Vars->RS232_IRQ_count = 0;
			VT100Vars->scrollMode = SCROLL_MODE_ACTIVE;

			_savptr -= 0x2E;
			xbios_from_IRQ(0x1D, 0xEF);	/* Offgibit(): DTR */
			_savptr += 0x2E;

			status = read_byte(&MFP_TRANSMITTER_STATUS);
			write_byte(&MFP_TRANSMITTER_STATUS,
				   status & ~MFP_TSR_BREAK);
		} else {
			VT100Vars->RS232_IRQ_count++;
		}
	}

	VT100Vars->timeRedrawCounter--;

	(*VT100Vars->rs232BusyIRQ)(param);	/* on to the old handler */
}
