# C64 clean-room case-study telemetry

Observable data for specialists, extracted from the audit package, the preparation supplement and the auditor's verification. No personal data, no ROMs, no game. The status of every datum is declared.

## Times (attested, coherent with file timestamps)
- Preparation: FORMAT.md 10:25, ROMs packaged 10:53, PROTOCOLLO.md 12:02, VICE trials 12:33-12:43, snapshot 12:44:15, MANIFEST.md 12:44:26 CET on 28 December 2026.
- Soloist run: 12:44:29-12:53:52 CET, 9 minutes and 23 seconds.
- Last minute reconstructed from mtimes: code 12:52:56, final state 12:53:06, GIF 12:53:13, Makefile 12:53:24, report 12:53:43, final screenshots 12:53:48-49, reply 12:53:52.
- Generated tokens: not exposed by the platform.

## Prompt and input (verified in the package)
- Run prompt: 258 words, 1,666 characters, game not named.
- Verification script in the Makefile: Y answers to the trainer at frames 30/90/150/210, port 1 fire at 400, take-off at 500, turn at 750, flight to the left from 900, landing 1500-2000, take-off again 2100-2500.
- Screenshots at frames 10/100/300/650/900/1400/1800/2200/2600.

## Code (verified by the auditor)
- c64.c: 1,923 total lines, 82 blank, about 1,673 net, 79,818 bytes.
- SHA-256 c64.c: a059775be27c60ad127be50b73791a5d2deff4efabd308b1cdf0a3efd2f12018
- C11 with POSIX; mandatory dependencies libc/libm on Linux/POSIX, X11/ALSA/zlib optional. Clean Makefile build verified; bare gcc with only -lm: one use_audio warning.
- Without ROMs the program exits with an error: BYO-file reproduction.

## Declared execution (soloist's report, evidence inspected)
- 2,600 PAL frames, about 52 seconds, 51,102,135 cycles, jammed=0.
- Final state: PC $8CCA, raster 0, joystick at rest.
- Audio: 2,287,347 samples at 44.1 kHz, 51.9 seconds; peak and RMS declared only, WAV excluded and not auditable.
- Bug fixed during the run: RTS/RTI evaluation order found with ASan/UBSan, according to the report.

## Snapshot and anomaly (script and code verified)
- GAME.c64snap: 66,880 bytes; RAM 65,536 and color RAM 1,024 extracted from VICE 3.7.1; registers observed from the monitor and transcribed; SID zeroed, coherent with the observation; raster 0x37 against the dump's LIN 000, a declared discrepancy.
- RAM rotated by 4 bytes: origin in the pack_snapshot.py line that takes the first 65,536 bytes of the module without skipping 4; loader with detection on the KERNAL vectors $EA31/$FE66/$FE47 and a --no-ram-fix option present in the code.

## Package hashes (verified)
- Audit v3: 383e8c393af916ddd9093a7d9dc0a957592a428f278cd01a528d8429e7506bab
- VICE preparation supplement: 1a6f1bed9368e9a2b45025cba3be633e6ba68f14e6faf386dc73bf95d3616f46
- pack_snapshot.py: 50f0cabf2ee582d853404152b358f29c3c6023a6c1de5eb58bc8cddc722a0328

## Observability limits
Full tool-call log not exported; run transcript not included; exact context injected into the session not exported; audio not auditable; re-running the game not possible for the auditor without licensed ROMs and snapshot.
