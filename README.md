# Atari ST VT100 cartridge

Reverse engineering of **ST_TERM.TOS** — the *Atari ST Terminal Emulator /
Dec VT100, Version 1.8*, Copyright 1985,1986 Atari Corp. — a 64K ROM cartridge
that turns an Atari ST into a DEC VT100 terminal.

The repository holds the cartridge image, the Ghidra project in which it was
analysed, the documentation, and a reconstruction of the original C and 68000
assembler sources.

## The cartridge

`VT100.bin` is a 64K cartridge image based at `$FA0000`. Its directory entry
names it `ST_TERM.TOS`, dated 1986-08-05.

Getting it to run is the interesting part. TOS calls the cartridge's `CA_INIT`
while the system is still coming up — before GEMDOS exists — so `CA_INIT` only
carves a scratch block off the bottom of the TPA and steals a slot in the VBL
queue. From the VBL, once `trap #1` finally has a handler, the code unhooks
itself and chains onto GEMDOS instead. It then rewrites the very first
`Pexec()` the system makes so that a small launcher stub runs first; the stub
sets the resolution, `Pexec()`s the terminal, and on return replays the
`Pexec()` that was originally asked for. From the user's point of view
`ST_TERM.TOS` behaves like a program on a disk that never existed.

## Layout

| Path | |
|---|---|
| `VT100.bin` | The cartridge image |
| `src/`, `include/` | The reconstructed sources — see [src/README.md](src/README.md) |
| `src/verify.py` | Checks the reconstruction against the disassembly |
| `VT100.rep/`, `VT100.gpr` | The Ghidra project |
| `VT100.bin.c`, `.h`, `.txt` | Ghidra exports from July 2023, superseded by `src/` |
| `ST_VT100_manual.pdf` | Atari's manual for the emulator |
| `EK-VT100-UG-002 VT100 User Guide Jan79.pdf` | DEC's VT100 User Guide, January 1979 |
| `vt100_fonts.txt`, `print_fonts.py` | The ROM fonts, dumped and rendered as text |

## The reconstruction

All 122 functions in the cartridge are transcribed into a modular source tree:
period-appropriate K&R C for the compiled parts, vasm/devpac Motorola syntax
for the hand-written assembler (cartridge header, GEMDOS trap patch, MFP serial
interrupt handlers, trap glue, Line-A blitting, font doubling).

It has **not been compiled** — no m68k toolchain was involved — but it has been
checked mechanically against the disassembly: function coverage, string
literals, the call graph in both directions, GEMDOS/BIOS/XBIOS opcodes, and
exact case coverage for all eight of the ROM's jump tables. Details, results,
and the known limits of those checks are in [src/README.md](src/README.md),
along with a list of the quirks and outright bugs found in the ROM.

## Copyright

`VT100.bin` and `ST_TERM.TOS` are Copyright 1985,1986 Atari Corp.
`ST_VT100_manual.pdf` is Atari's. `EK-VT100-UG-002` is Digital Equipment
Corporation's. The reconstructed sources are a derivative work of Atari's ROM.

None of this is mine to license, so there is no LICENSE file. The material is
here for preservation, study, and documentation of a machine and a program
that are long out of production. If you hold rights in any of it and would
like something removed, open an issue.
