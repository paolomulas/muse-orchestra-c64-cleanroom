# Report — clean-room Commodore 64 emulator

*English translation of `REPORT.md`, the soloist's original report. The Italian original remains the evidence; numbers, claims and limits are unchanged.*

## Result

The emulator is complete and the game runs playably, with working graphics, audio and input.

The snapshot contains **Choplifter!** (Brøderbund, 1982) stopped at the first question of a trainer ("Unlimited helicopters? [Y/N]"), inside a KERNAL GETIN call. With simulated input the emulator:

1. answers `Y` to the trainer's four questions;
2. reaches the title screen;
3. starts the game with the joystick fire in **port 1** (as indicated by the game documentation present in the snapshot RAM: "Plug joystick into control port #1");
4. takes off, turns with a long fire press, flies left with world scrolling, reaches the buildings and hostages, lands near a tank/hostages and takes off again.

Evidence in `evidence/`:

- `contact_sheet.png` — six moments of the sequence (trainer, title, flight, buildings/hostages);
- `shot_0010.png` … `shot_2600.png` — PNG screenshots at frames 10/100/300/650/900/1400/1800/2200/2600 of the verification run;
- `choplifter.gif` — animated recording of the whole sequence (one frame in 5, played at 10 fps);
- `choplifter.wav` — SID audio of the sequence: 51.9 s, 44.1 kHz mono, peak 13276/32767, RMS 1725 (rotor and effects; silence during the trainer, as expected). **Excluded from the public package**: declared values, not auditable;
- `basic_print.png` — cold boot into BASIC V2 with `PRINT 2+2` → `4` typed from a simulated keyboard;
- `sprite_test.png` — synthetic test of a VIC-II hardware sprite;
- `final_state.txt`, `final_stderr.txt` — final state and log of the run.

## How to build and run

```sh
make            # builds ./c64 (X11/ALSA/zlib used if present)
./c64           # X11 window if DISPLAY is set, otherwise headless
make demo       # reproduces the headless evidence run (2600 frames)
./c64 --help    # all options
```

Interactive controls: arrows + right Ctrl = joystick port 1, numeric keypad = joystick port 2, keyboard mapped onto the C64 matrix (Esc = RUN/STOP), F12 = screenshot, F10 = quit.

Headless mode with scripted input, e.g.:

```sh
./c64 --headless --frames 2600 \
  --script "30:key=y;90:key=y;150:key=y;210:key=y;400:joy1=fire;415:joy1=none;500:joy1=up;900:joy1=left" \
  --shots 300,900 --shot-prefix evidence/shot_ --wav evidence/choplifter.wav
```

## Anomaly found in the snapshot (important)

The RAM section of `GAME.c64snap` is **rotated by 4 bytes** relative to the true addresses: the byte belonging to address *A* sits in the section at offset *A+4* (with 64K wrap). Independent proofs:

- the KERNAL vectors at $0314/$0316/$0318 read $484C/$3100/$EA66 taken literally, but $EA31/$FE66/$FE47 (the values set by the KERNAL) when read at +4;
- the trainer prompt on screen at $0400 starts with four null bytes and the text at $0404; at +4 the text is aligned at $0400;
- the trainer subroutine is called with `JSR $C180` but its coherent code starts at $C184, and its self-modifying references ($C188) only add up with the rotation;
- the snapshot PC is $F155 (CLC before RTS in GETIN): the return address on the stack read literally is $A000, i.e. RTS jumps to $A001 inside the BASIC ROM vectors and the CPU jams (opcode $42 at $A005) within 3 instructions; at +4 the return is $C19B, exactly after the trainer's `JSR $FFE4`.

The loader therefore detects the rotation generically (it looks for the constant offset at which the three KERNAL vectors match the known values, if they do not match at offset 0), compensates for it and reports it on stderr. `--no-ram-fix` disables the compensation and reproduces the immediate JAM, demonstrating that without the correction the snapshot is not executable.

Second format ambiguity: the CIA ICR mask is not readable on real hardware, so a register dump cannot contain it (in the snapshot it is 0, but the CIA1 timer A is running and the KERNAL IRQ keyboard scan needs it). If the CIA1 timer A is active and the saved mask is 0, the loader assumes the KERNAL default (timer A IRQ enabled). Similarly the VIC-II registers in the snapshot are "read" values (unused bits set to 1, e.g. $D01A=$F0) and are masked on loading.

## What is implemented (`c64.c`, ~1900 lines, C11)

- **CPU 6510**: all official opcodes, addressing modes, cycle counting with page-crossing, ADC/SBC decimal mode, IRQ/NMI/BRK, the indirect JMP page-boundary bug, common illegal opcodes (SLO/RLA/SRE/RRA/DCP/ISC/LAX/SAX/ANC/ALR/ARR/SBX, illegal NOPs, JAM).
- **Memory/banking**: processor port $00/$01 (LORAM/HIRAM/CHAREN), BASIC/KERNAL/CHARGEN ROMs from the supplied files, RAM under the ROMs, color RAM, I/O area $D000–$DFFF, optional 8K/16K/Ultimax cartridge from the CART_ROM section, VIC-II bank from CIA2 and character ROM visible to the VIC-II.
- **VIC-II**: PAL timing 63×312 (NTSC 65×263 with `--ntsc`), standard/ECM/multicolor text, hires/multicolor bitmap, 8 sprites (multicolor, X/Y expansion, priority), raster IRQ, sprite-sprite and sprite-background collision flags and IRQs, fine X/Y scrolling, 38/40-column and 24/25-row windows, borders, approximated bad-line cycle stealing and sprite DMA. Line-by-line rendering, 384×272 with borders.
- **CIA 6526 ×2**: timers A/B (phi2 inputs, timer A underflow; one-shot and continuous, force load), TOD clock with alarm, ICR, keyboard matrix scanned in both directions, both joysticks, VIC bank selection from CIA2.
- **Approximated SID 6581**: 3 voices, triangle/sawtooth/square/noise and combined waveforms, ring modulation, hard sync, ADSR envelopes, state-variable LP/BP/HP filter with routing, master volume. Headless WAV output and interactive ALSA.
- **Front-end**: scriptable headless (keys, joystick, PNG screenshots, frame recording, WAV, state dump) and X11 window with keyboard and joystick. No mandatory dependency beyond libc/libm; X11/ALSA/zlib are optional and detected by the Makefile.

## How I verified

- Clean compilation with gcc `-O2 -Wall -Wextra` and with clang, without warnings; full run also with AddressSanitizer + UBSan (this found and got fixed a real bug: unspecified evaluation order in `pull() | (pull() << 8)` in RTS/RTI, which with a different compiler inverted the return address).
- Cold boot (`--snapshot none`): correct BASIC V2 screen, `PRINT 2+2` typed via the simulated keyboard matrix → `4`.
- Synthetic sprite test: snapshot built from FORMAT.md alone with one solid sprite enabled → white block at the expected position.
- Evidence run on the original snapshot (2600 PAL frames, about 51,102,135 cycles): trainer → title → gameplay with scrolling, buildings, tank, moving hostages, landing and take-off again; screenshots, GIF in `evidence/` (WAV produced in the run but excluded from the public package). The final state is in `final_state.txt`.
- `--no-ram-fix`: the CPU jams at frame 0, as predicted by the RAM-anomaly analysis.
- NTSC boot verified; the game was verified in PAL.

## Residual bugs, approximations, unimplemented parts

- **Instruction-granularity timing**, not cycle granularity: mid-line VIC-II effects (color/mode splits within the same line, border opening, FLD/AGSP, mid-line sprite multiplexing) are rendered at most on the next line. Bad-line/sprite DMA cycle stealing is approximated (40 cycles per bad line, 2 per active sprite).
- **Sprite collisions** computed per rendered line, including border approximations; no light pen.
- **Approximated SID**: filter, envelopes, noise and combined waveforms are not circuit models of the 6581/8580; no paddles, no exact voice-3 oscillator/envelope readout.
- **CIA**: CNT pin and serial shift register not implemented (timers with CNT input do not count), IEC/user-port serial lines only as static levels; TOD without exact latch behaviour in every edge case.
- **Absent peripherals**: datasette, drive/IEC, REU, mouse/paddle, printer. The cartridge is supported only in the basic 8K/16K/Ultimax modes.
- **CPU**: N/V/Z flags in decimal mode approximated relative to the NMOS quirks; unstable illegal opcodes (XAA, immediate LAX, SHA/SHX/SHY/TAS) approximated.
- **Palette** approximated (Colodore-type values), no PAL/CRT artefacts, no deinterlacing.
- **X11/ALSA front-end compiled but not visually tested** in this environment (no DISPLAY): the input logic is the same as tested headless, but live window and audio remain to be verified on a machine with a display.
- RAM-rotation detection relies on the default KERNAL vectors: a snapshot with customised vectors *and* rotated RAM would not be detected (in that case the file must be corrected).
