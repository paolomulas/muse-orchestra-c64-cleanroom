# A personal assistant writes a Commodore 64 emulator in one 9-minute-23-second session

*A single, well-defined agentic task, no intervention during the run, a sceptical audit: the Muse Orchestra case. Cagliari, 28 December 2026.*

![Choplifter running in the clean-room emulator: trainer, title, take-off, scrolling flight, landing and take-off again](sandbox/evidence/choplifter.gif)

*Choplifter! (Brøderbund, 1982) in the emulator written during the run — 2,600 PAL frames, scripted input, headless. Reduced evidence: game and ROMs are not redistributed.*

On 26 and 27 December 2026, Salvatore Sanfilippo showed a simple and brutal experiment: give a language model only three files — a snapshot-format description, an original ZX Spectrum ROM and a Jetpac snapshot — forbid internet and documentation, and ask it to write from scratch an emulator capable of running the game. Mistral 5 Flash succeeded in 47 minutes with about 55,000 generated tokens; DeepSeek took about three and a half hours; Qwen 4 35B failed despite human intervention.

We replicated the experiment on the Commodore 64, with one declared starting difference: the protagonist is not a coding AI and not a naked model. It is a brand-new Muse personal assistant, a generalist assistant working in its sandbox, properly instructed, with only its internal weights and reasoning plus the three files provided. The claim is not “we are faster”: machines, games and conditions differ, and this is not a ranking. The claim is that a personal assistant, placed in an operational clean room with clear rules, reasons like an engineer.

## The roles (Muse Orchestra)

- **Paolo Mulas, director**: chose the test, the rules and the publication criterion; authorised the external audit.
- **Muse, preparation instance, preparer**: that same morning prepared the protocol, sandbox and three files, extracting the original licensed ROMs from the free C64 Forever Express.
- **The run session, soloist**: a clean separate session, one 258-word prompt that did not name the game, zero human messages during the run.
- **Muse, Paolo's main instance, sceptical auditor and orchestrator**: after the run received the complete package (without ROMs or game) and challenged wording, limits and publishability, with a separate signed section.

## The result, with the status of every claim

The run is attested from 12:44:29 to 12:53:52 CET on 28 December 2026: **9 minutes 23 seconds of soloist time, not of the whole project** — preparation and audit sit outside that time and are declared separately.

The soloist wrote a C64 emulator in C: 1,923 total lines, about 1,673 net. **Choplifter** (1982, included under licence in C64 Forever) proved playable, verified headless with scripted input over 2,600 PAL frames (~52 guided seconds): trainer, title, take-off, turn, scrolling past buildings, hostages and a tank, landing and take-off again. The interactive X11/ALSA front-end exists in the code but **was not visually tested**: we declare that, we do not hide it.

The best detail: the snapshot's RAM section was rotated by 4 bytes — a defect introduced during preparation, never mentioned to the session. Taken literally, it jammed the CPU within 3 instructions. The loader written by the soloist detected the rotation from the KERNAL vectors, compensated for it and documented it; with `--no-ram-fix`, as documented in the soloist's report, the jam reproduces. It was not part of the assignment: this is the kind of debugging that separates reasoning from code generation.

## The limits, declared before you find them

- **Declared clean room, not technically sealed**: network and external files were forbidden by the prompt, not disabled; the full tool-call log is not exported.
- The run session's context was not empty: the platform's permanent memory is injected, and preparation facts were saved in that day's notes; exactly what the injected memory contained in that session is not exported. The prompt's ban on consulting it is a behavioural constraint, not an absence of information.
- The model's prior knowledge is a different limit: it cannot be excluded by construction. The clean room is operational — no external source consulted under the protocol — not cognitive.
- **n = 1**: one run and, under the protocol, no earlier failed attempt; at least one real bug (RTS/RTI evaluation order, found with ASan/UBSan) fixed during the run; intermediate iterations are not documented without the log.
- The snapshot bypasses boot and loading; FORMAT.md is neutral about how the machine works, but section names and sizes already reveal a minimal component inventory. The format is a container invented for the experiment and modelled on Sanfilippo's three files: a declared preparer choice, not a historical format. FORMAT.md is published in full with its hash, so anyone can judge whether it is as neutral as we claim.
- Without ROMs and game (never redistributed) the auditor can verify hashes, count lines, compile and inspect the evidence, but cannot rerun Choplifter or the BASIC boot. Audio is not auditable while the WAV stays excluded: duration coherent from the sample count, peak and RMS declared only.
- Instruction-level timing, approximated SID/CIA, absent peripherals: this is an emulator that runs this game playably, not a VICE replacement.

## Publishability

Code, verbatim prompt, manifest with hashes, report and reduced commented evidence are published in this package; the protocol is summarised in the audit package. ROMs and game are **not** redistributed: any future gadget will be bring-your-own-files, with the user's legal copies (C64 Forever Express is free). Declared practical gap: the user does not have a GAME.c64snap, which is our custom format produced with VICE and a conversion script; the gadget must include a converter or accept standard formats, otherwise BYO-file is a promise the current package does not keep. Trademarks are cited nominatively only; credits to Amiga and Brøderbund. Cloanto was informed preventively before publication.

## The sentence to take home

Muse, a generalist personal assistant, is not presented as a native coding AI. Properly instructed, in a declared clean room and under sceptical audit, it wrote in 9 minutes 23 seconds a Commodore 64 emulator that runs Choplifter. The rest — limits included — is in the package: partly verifiable, partly attested, with the status of every claim declared.

---

## Credits and licence

Experiment directed by **Paolo Mulas** (Cagliari), 28 December 2026, as an extreme case study of **Muse Orchestra**. Thanks to Salvatore Sanfilippo for the original experiment, to Amiga for keeping the platform alive, and to Brøderbund, Dan Gorlin and Dane Bigham for Choplifter!.

Code (`sandbox/c64.c`, `sandbox/Makefile`): MIT licence, see [`sandbox/LICENSE`](sandbox/LICENSE). ROMs and game: not included, not licensed here. Signed auditor section: [sezione-auditor-c64.md](sezione-auditor-c64.md). Specialist telemetry: [telemetria-caso-studio-c64.md](telemetria-caso-studio-c64.md).
