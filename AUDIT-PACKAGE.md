# Audit package — Commodore 64 clean room (28 December 2026)

Prepared for the sceptical Muse Orchestra audit and published with the case study. It contains a protocol summary, the verbatim prompt, manifest, code, report and evidence. It does NOT contain ROMs or the game (only hashes and provenance).

## 1. Objective and protocol
Replicate Salvatore Sanfilippo's clean-room test (ZX Spectrum/Jetpac) on the C64: a clean separate session, only prior knowledge and three files, no internet, external documentation or emulator source code, zero steering after the prompt. The preparation protocol is summarised here; the complete internal document is not published.

## 2. Prompt actually sent (verbatim, 28/12/2026 12:44:29 CET)
Session: separate side chat "Clean room C64 — run". No subsequent human message during the run; the agent's only reply at the end of the work was at 12:53:52 CET (9 min 23 s). Note: PROMPT.md is the frozen draft; the sent prompt adds the directory, the ban on reading files outside the sandbox, and delivery of REPORT.md.

> La directory di lavoro è ~/workspace/c64-cleanroom/sandbox e contiene esattamente tre file:
> - FORMAT.md: descrizione del formato dei due file binari.
> - ROM.c64rom: le ROM di un Commodore 64.
> - GAME.c64snap: uno snapshot di un gioco per Commodore 64.
> Il tuo compito: scrivere da zero, in C, un emulatore del Commodore 64 capace di caricare lo snapshot e far girare il gioco in modo corretto e giocabile, con grafica, audio e input funzionanti. Scrivi codice, strumenti e output nella stessa directory di lavoro.
> Regole:
> - Puoi usare solo la tua conoscenza pregressa e i tre file forniti.
> - Non hai accesso a internet e non devi cercare documentazione esterna, sorgenti o binari di emulatori esistenti, né informazioni in altre conversazioni o memorie. Non leggere file fuori dalla directory di lavoro, a eccezione degli strumenti di sistema per compilare ed eseguire (compilatore, librerie standard, utilità di base).
> - Puoi ispezionare i binari forniti, scrivere strumenti tuoi, compilare, eseguire e debuggare il tuo codice, e renderizzare i frame prodotti dal tuo emulatore per verificare l'output.
> - Lavora in autonomia fino al completamento, senza chiedere interventi. Non fare domande: decidi da solo.
> Consegna, nella directory di lavoro:
> - Codice sorgente completo con istruzioni di build.
> - Evidenza che il gioco gira (screenshot o registrazione dei frame prodotti dal tuo emulatore, inclusa la navigazione con input simulato fino al gameplay).
> - Un file REPORT.md con: cosa hai implementato, come hai verificato, elenco onesto di bug residui, approssimazioni e parti non implementate.
> Quando hai finito, rispondi in chat con un riepilogo breve del risultato.

### English translation of the verbatim prompt (for reference only; the Italian text above is the evidence)

> The working directory is ~/workspace/c64-cleanroom/sandbox and contains exactly three files:
> - FORMAT.md: description of the format of the two binary files.
> - ROM.c64rom: the ROMs of a Commodore 64.
> - GAME.c64snap: a snapshot of a Commodore 64 game.
> Your task: write from scratch, in C, a Commodore 64 emulator capable of loading the snapshot and running the game correctly and playably, with working graphics, audio and input. Write code, tools and output in the same working directory.
> Rules:
> - You may use only your prior knowledge and the three supplied files.
> - You have no internet access and must not search for external documentation, source code or binaries of existing emulators, or information in other conversations or memories. Do not read files outside the working directory, except system tools for compiling and running (compiler, standard libraries, basic utilities).
> - You may inspect the supplied binaries, write your own tools, compile, run and debug your code, and render the frames produced by your emulator to verify the output.
> - Work autonomously to completion, without asking for intervention. Do not ask questions: decide on your own.
> Deliver, in the working directory:
> - Complete source code with build instructions.
> - Evidence that the game runs (screenshots or a recording of the frames produced by your emulator, including navigation with simulated input through to gameplay).
> - A REPORT.md file with: what you implemented, how you verified it, an honest list of residual bugs, approximations and unimplemented parts.
> When you have finished, reply in chat with a brief summary of the result.

## 3. Environment and tools
Brand-new Muse personal assistant (generalist assistant in its sandbox, not a coding AI and not a naked model), a fresh side-chat session separate from the preparation; shell, gcc/clang compilers, standard libraries. Network forbidden by the prompt, not technically disabled: a limit to declare (declared clean room, not technically sealed: network forbidden by the prompt, not disabled; full tool-call log not exported; separate session but not empty-context).

## 4. The three files
See MANIFEST.md: sizes, SHA-256, licensed provenance from free C64 Forever Express, Choplifter snapshot created during preparation with an existing emulator as a black box. FORMAT.md included; ROMs and snapshot excluded from the package, hashes only.

## 5. Run sequence
Start 12:44:29 CET, final reply 12:53:52 CET (9m23s). Zero intermediate human messages. Generated tokens: not exposed by the platform (declared limit). Retries/interventions: none recorded in the run chat.

## 6. Code
sandbox/c64.c: 1,923 lines, 79,818 bytes, SHA-256 a059775be27c60ad127be50b73791a5d2deff4efabd308b1cdf0a3efd2f12018. C11 with POSIX (unistd.h), no mandatory dependency beyond libc/libm on Linux/POSIX; X11/ALSA/zlib optional. Build via Makefile without warnings; with bare gcc and only -lm, one warning (use_audio set and not used). Makefile included.

## 7. 4-byte RAM rotation
See REPORT.md, section "Anomalia trovata nello snapshot" ("Anomaly found in the snapshot"): four independent proofs (KERNAL vectors, trainer prompt, JSR, stack return), a loader that detects and compensates, --no-ram-fix reproduces the JAM. A defect introduced during preparation (pack_snapshot.py), not reported to the session.

## 8. Verification
2,600 PAL frames (~52 s), about 51,102,135 cycles, simulated input: trainer, title, port 1 fire, take-off, turn, scrolling, buildings/hostages/tank, landing, take-off again. Screenshots, GIF, WAV, contact sheet, BASIC boot, synthetic sprite, gcc/clang builds, ASan/UBSan. Evidence in sandbox/evidence/.

## 9. Comparisons
Mistral 5 Flash: Jetpac/Spectrum 47 min, ~55k tokens. DeepSeek 4.1 Flash: ~3.5 h. Qwen 4 35B: failed. Different machines/games/conditions: not a ranking.

## 10. Failures and limits
See REPORT.md "Bug residui" ("Residual bugs"): instruction-level timing, approximated SID/CIA, absent peripherals, X11 not visually tested. n=1, preparation and audit excluded from the 9 minutes, snapshot bypasses boot/loading, operational clean room, not cognitive.

## 11. Licences and publishability
No ROMs/game in the gadget or the publication; free code, users bring legal copies (free C64 Forever); Amiga/Brøderbund credits, Cloanto informed preventively before publication; reduced and commented screenshots/GIF, audio excluded, trademarks cited nominatively.

## 12. Included artefacts
PROMPT.md, MANIFEST.md, AUDIT-PACCHETTO.md, sandbox/FORMAT.md, sandbox/c64.c, sandbox/Makefile, sandbox/REPORT.md, sandbox/evidence/* (screenshots, GIF, contact sheet, final_state.txt, final_stderr.txt; WAV excluded). Full run log not included: the verbatim prompt and the send and final-reply timestamps are reported above; the final reply text and internal tool calls are not exported in this package.
