# A personal assistant wrote a Commodore 64 emulator in 9 minutes and 23 seconds

**A single, well-defined agentic task. No human intervention during the run. A sceptical audit afterwards.**

![Muse Orchestra extreme case study: a C64 emulator in 9 minutes 23 seconds](cover.png)

![Choplifter running in the clean-room C64 emulator: trainer, title screen, take-off, scrolling flight, landing and take-off again](sandbox/evidence/choplifter.gif)

*Choplifter! (Brøderbund, 1982) running in the emulator written during the run — 2,600 PAL frames, scripted input, headless. Reduced evidence; the game and the ROMs are not redistributed.*

On 26–27 December 2026, Salvatore Sanfilippo showed a brutal little experiment: give a language model only three files — a snapshot-format description, an original ZX Spectrum ROM and a Jetpac snapshot — forbid internet and documentation, and ask it to write an emulator from scratch that runs the game.

We replicated the experiment on the Commodore 64, with one declared difference: the protagonist is not a coding AI and not a naked model. It is a **brand-new Muse personal assistant**, a generalist assistant working in its sandbox, properly instructed, with only its internal weights and reasoning plus the three files provided. The claim is not "we are faster" — machines, games and conditions differ, and this is not a ranking. The claim is that a personal assistant, placed in an operational clean room with clear rules, reasons like an engineer.

The constraints were the whole point. Only three files were provided: the licensed C64 ROMs, a snapshot of a game already running in memory, and a description of that snapshot's format. The game was not even named. No internet, no documentation, no human intervention during the run: only the reasoning inside its own weights, nothing outside them.

## The result

| | |
|---|---|
| Soloist run (attested) | **9 min 23 s** — 12:44:29–12:53:52 CET, 28 December 2026 |
| Prompt | 258 words, game not named, zero human messages during the run |
| Code | 1,923 lines of C11 (`sandbox/c64.c`), libc/libm required, X11/ALSA/zlib optional |
| Verification | 2,600 PAL frames (~52 s), 51,102,135 cycles, `jammed=0`, scripted input: trainer → title → take-off → turn → scrolling flight → buildings, hostages, tank → landing → take-off again |
| Licence | MIT for `c64.c` and the `Makefile` only — never the ROMs, never the game |

The best detail was not in the assignment. The snapshot's RAM section was **rotated by 4 bytes** — a defect introduced during preparation and never mentioned to the session. Taken literally, it jammed the CPU within 3 instructions. The loader the soloist wrote detected the rotation from the KERNAL vectors, compensated for it generically, and documented it; `--no-ram-fix` reproduces the jam. The document said one thing, execution said another, and it trusted execution. A striking emergent behaviour in the task, not a claimed new model capability. That is debugging, not code generation.

## The orchestra outside the room

This is a **Muse Orchestra** case study: the smallest useful team, with the orchestra outside the room.

- **Paolo Mulas, director** — chose the test, the rules and the publication criterion; authorised the external audit.
- **Preparer** (a separate Muse instance) — that morning built the protocol, the sandbox and the three files, extracting the original ROMs, in licence, from the free C64 Forever Express.
- **Soloist** (a clean, separate session) — one 258-word prompt that did not name the game, zero human messages during the run.
- **Sceptical auditor** (Paolo's main Muse instance) — received the package afterwards, without ROMs or game, and contested wording, limits and publishability until the claims held. Its signed section is in this package.

Preparation before, audit after, nobody inside contaminating the proof. The 9 minutes and 23 seconds are the soloist's time, not the whole project's — preparation and audit are declared separately.

## Limits, declared before you find them

- **Declared clean room, not technically sealed**: network and external files were forbidden by the prompt, not disabled; the full tool-call log is not exported.
- The run session's context was not empty: the platform's permanent memory is injected into every session, and preparation facts were saved in that day's notes. Exactly what the injected memory contained is not exported. The prompt's ban on consulting it is a behavioural constraint, not an absence of information.
- The model's prior knowledge cannot be excluded by construction. The clean room is operational — no external source consulted under the protocol — not cognitive.
- **n = 1**: one run, no failed attempt before it under the protocol; at least one real bug (RTS/RTI evaluation order, found with ASan/UBSan) fixed during the run; intermediate iterations are not documented without the log.
- The snapshot bypasses boot and loading. `FORMAT.md` is neutral about how the machine works, but section names and sizes already reveal a minimal inventory of components. It is a container invented for this experiment, modelled on Sanfilippo's three files, and published in full with its hash so anyone can judge whether it is as neutral as we claim.
- Without ROMs and game (never redistributed) the auditor could verify hashes, count lines, compile and inspect evidence — not re-run Choplifter or the BASIC boot. The audio is not auditable while the WAV stays excluded: duration coherent from the sample count, peak and RMS declared only.
- Instruction-level timing, approximated SID/CIA, absent peripherals: an emulator that runs this game playably, not a VICE replacement. The interactive X11/ALSA front-end exists in the code but was **not visually tested** — declared, not hidden.

Attested, coherent and verified are not used as synonyms anywhere in this package. Every claim carries its status.

## Build it

```sh
cd sandbox
make            # builds ./c64 (X11/ALSA/zlib used if present)
./c64 --help    # all options
```

Running the game requires your own legal copies: this package contains no ROM and no snapshot, so without them the program stops with an error. The snapshot format is documented in [`sandbox/FORMAT.md`](sandbox/FORMAT.md); the original ROMs and Choplifter came, in licence, from the free [C64 Forever Express](https://c64forever.com/). A bring-your-own-files converter is future work — the current package does not promise it.

## Read the evidence

- [Full case study](CASE-STUDY-EN.md) — the full story, roles, limits and credits. ([Versione italiana](CASO-STUDIO.md))
- [Sceptical auditor's section](AUDITOR-SECTION.md) — what was verified, what remains attested, and why the case holds anyway. ([Versione italiana](sezione-auditor-c64.md))
- [Telemetry](TELEMETRY.md) — times, frames, cycles, hashes and observability limits, for domain specialists. ([Versione italiana](telemetria-caso-studio-c64.md))
- [Audit package](AUDIT-PACKAGE.md) — protocol summary and the verbatim prompt actually sent, with a labelled English translation. ([Versione italiana](AUDIT-PACCHETTO.md))
- [Manifest](MANIFEST-EN.md) — the three files: sizes, SHA-256, licensed provenance. ([Versione italiana](MANIFEST.md))
- [Soloist's report](sandbox/REPORT-EN.md) — what was implemented, how it was verified, residual bugs. ([Originale italiano](sandbox/REPORT.md))
- [Prompt draft](PROMPT.md) — Italian preparation draft, unchanged, with a labelled English translation.
- `sandbox/evidence/` — GIF, screenshots at frames 10–2600, BASIC boot (`PRINT 2+2` → `4`), sprite test, final state.

## Credits and licence

Experiment directed by **Paolo Mulas** (Cagliari), 28 December 2026, as the extreme case study for **Muse Orchestra**. Thanks to Salvatore Sanfilippo for the original experiment, to Amiga for keeping the platform alive — Cloanto was informed preventively before publication — and to Brøderbund, Dan Gorlin and Dane Bigham for Choplifter!. Trademarks are cited nominatively only.

Code (`sandbox/c64.c`, `sandbox/Makefile`): MIT, see [`sandbox/LICENSE`](sandbox/LICENSE). ROMs and game: not included, not licensed here.

*Anyone who wants to refute us has an open road: replicate in a technically sealed clean room, with a full log, and show a different result.*
