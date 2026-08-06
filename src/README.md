# ST_TERM.TOS — reconstructed sources

A reconstruction of the C and 68000 assembler sources of the **Atari ST
Terminal Emulator / Dec VT100, Version 1.8**, Copyright 1985,1986 Atari Corp.,
from the 64K cartridge image `VT100.bin` (`$FA0000`–`$FAFFFF`).

The C is written in the K&R style of the period (old-style function
definitions, no argument prototypes, byte-sized flags as `char` rather than
`enum`, since Alcyon C had no byte-sized enums). The assembler is in
vasm/devpac Motorola syntax.

This has **not been assembled or compiled** — no m68k toolchain was available.
It is a faithful transcription, not a verified build. The `Makefile` shows the
intended structure and is unverified.

## Layout

| File | Contents |
|---|---|
| `include/atari.h`, `include/atari.i` | Atari ST system types, low-memory variables, `PATCHMEM`, MFP registers |
| `include/vt100.h` | `VT100VarStruct`, `SETTINGS`, all emulator constants and prototypes |
| `include/linea.h` | The Line-A variable block, above and below the base pointer |
| `include/vdi.h` | VDI parameter block, opcodes, `MFDB` |
| `src/cart.s` | Cartridge header, `CA_RUN`, `CA_INIT`, the VBL hook, the GEMDOS trap patch, the launcher stub |
| `src/lowlevel.s` | `memmove_up/down`, `memcpy`, the trap trampolines, `ldiv` |
| `src/gsx.s` | `_gsx2`, `i_ptr`, `i_ptr2` |
| `src/rs232.s` | Private MFP serial interrupt handlers and BIOS device 6 vectors |
| `src/lineablt.s` | Line-A text blit and the font-doubling routines |
| `src/fonts.s` | The four ROM fonts (generated from the image) |
| `src/main.c` | Start-up, font generation, shutdown, `sub_open_vwk` |
| `src/keyboard.c` | The main polling loop and the whole keyboard map |
| `src/vt100.c` | `VT100_Parser`, `VT100_cursor_down_scroll`, reverse index / smooth scrolling |
| `src/vt100cmd.c` | One function per VT100 command, plus the CSI parameter machinery |
| `src/vt52.c` | The VT52 sequences the emulator *emits* to the ST console |
| `src/output.c` | Character and string output, `strcat`, `read_keyboard` |
| `src/status.c` | The 25th line: ONLINE/LOCAL, LEDs, clock, baud rate |
| `src/linea.c` | Cursor position, screen bottom and font, via Line-A |
| `src/device.c` | AUX/CON abstraction, the BREAK timer on the 200 Hz interrupt |
| `src/vdibind.c` | The emulator's private VDI bindings |
| `src/settings.c` | `ST_TERM.OPT` load and save, and the reset path |
| `src/setupa.c` | SET-UP A (tab stops) and the pieces all three screens share |
| `src/setupb.c` | SET-UP B (the twenty feature switches) |
| `src/setupc.c` | SET-UP C (function key definitions) |

All 122 functions in the image are accounted for. Two of them,
`Linea_Initialization` and `Linea_TextBlt` at `$C00000`, are ROM entry points
outside the cartridge and have no source here.

## How the cartridge gets to run

TOS calls `CA_INIT` while the system is still coming up, before GEMDOS exists.
`CA_INIT` therefore only carves a `PATCHMEM` block off the bottom of the TPA
and steals slot 7 of the VBL queue. From the VBL, once `trap #1` finally has a
handler, the code unhooks itself and chains onto GEMDOS instead. The trap patch
then rewrites the very first `Pexec()` the system makes so that a small
launcher stub runs first; the stub sets the resolution, `Pexec()`s `CA_RUN`,
and on return replays the `Pexec()` that was originally asked for. From the
user's point of view `ST_TERM.TOS` behaves like a program on disk that never
existed.

## Verification

The reconstruction has not been compiled, but it has been checked
mechanically against the disassembly:

| Check | Result |
|---|---|
| Every cartridge function has a definition | 122 / 122 |
| Every ROM string literal appears in the sources | 83 / 83 distinct |
| Every `jsr`/`bsr` in the disassembly has a matching call | 124 functions, 0 missing |
| No calls in the sources that the ROM does not make | 0 (2 hits were data labels) |
| GEMDOS/BIOS/XBIOS opcodes per function | 0 mismatches |
| Every dispatch-table case is handled | 8 tables, 100 cases, 0 missing |
| Cases sharing one ROM handler are grouped the same way | 10 groups, 0 mismatches |

A per-function comparison of numeric constants was also run. It reports 20
functions with constants that do not appear literally in the sources; all of
them were traced to the comparison method rather than to the code — Ghidra's
modelling of unrolled loops and stack offsets, `bclr #n` rendered as an AND
mask, values the sources compute rather than spell out (`6 * FONT16_SIZE` for
`0x6000`, `sizeof(VT100VarStruct)` for `0x988`), and byte-offset arithmetic
where the sources index a two-dimensional array.

The case-coverage check found one real transcription error, since fixed: in
SET-UP B the switch toggle is the **'6' key** (scan code 7) and SPACE moves
the cursor right, whereas SET-UP A really does use SPACE for cursor-right and
'2' for the toggle. SPACE had been given SET-UP A's meaning in SET-UP B and
scan code 7 was missing entirely.

## Findings worth knowing

Things in the ROM that are surprising, and are reproduced as-is:

- **`PATCHMEM` save slots are skewed.** The Pexec mode word is saved with a
  `move.l` rather than a `move.w` (`$215F` at `$FA0174`), so the save consumes
  24 bytes where the call occupies 22 and every slot from `save_pexec_mode` on
  straddles two arguments. The restore is skewed identically and rewrites
  `_gemdos_sp`, so the byte stream that goes back on the stack is still
  correct. Ghidra's `PATCHMEM` field names were off by one slot; corrected in
  the database.
- **`vsl_color()` writes its argument to `intout` instead of `intin`**, so the
  VDI never sees the colour index. Harmless here — only colour 1 is ever asked
  for, on a monochrome screen.
- **`fkeyTable` is `[20][64]`, not `[64][20]`.** Every index in the ROM is
  `n << 6`. Corrected in the reconstruction.
- **The serial buffers are 256 bytes each**, allocated as one 512-byte block,
  with water marks at 32 and 224 — not the 4K that the field naming suggests.
- **`_conterm` is masked, not bit-cleared.** Switching off auto repeat masks
  with 5, key click with 6, the margin bell with 3. All three also drop the
  `KBSHIFT` bit, after which `Bconin()` stops reporting the shift state until
  something sets it again.
- **`ESC [ 6 n` reports the cursor as raw bytes**, not as decimal digits, so a
  host asking for a cursor position report gets the ST's answer rather than the
  VT100's.
- **SET-UP B calls `Rsconf()` with five arguments** where six are required, so
  the `scr` value it passes is whatever the caller left on the stack.
  `load_settings()` passes all six.
- **The answerback editor reads up to 64 characters into a 20-byte field**, so
  a long message runs into the tab stop array that follows it.
- **`esc_sqbr_buf` has no bounds check**: a host that sends more than 129
  parameter bytes in one CSI runs off the end of it.
- **`ldiv` and `memcpy` have no callers** in the image. `ldiv` is the
  compiler's long-division helper, reached from generated code; `memcpy`
  appears to be dead.
- Two functions were misnamed in the Ghidra database and have been renamed
  there: `$FA0704` `VT52_send_esc_p_reverse_video` → `VT52_send_esc_q_normal_video`
  (it emits `ESC q`), and `$FA6824` `v_clswk` → `v_clsvwk` (opcode 101).

## Deviations from the ROM's own structure

- `VT100_reverse_index()` in `vt100.c` is a function here; in the ROM it is the
  body of the `ESC M` case, inline in `VT100_Parser()`.
- `send_cursor_key()` and `send_return()` in `keyboard.c` are likewise factored
  out of repeated inline code.
- The dispatch tables the Alcyon compiler generated for `switch` statements
  (a linear search over a value table with a parallel label table) are written
  back as ordinary `switch` statements, which is what the original source
  must have contained.
