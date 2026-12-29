# Pacchetto audit — clean room Commodore 64 (28 dicembre 2026)

Preparato per l'audit scettico di Muse Orchestra e pubblicato con il caso di
studio. Contiene riassunto del protocollo, prompt verbatim, manifest, codice,
report ed evidenze. NON contiene ROM né gioco (solo hash e provenienza).

## 1. Obiettivo e protocollo
Replicare sul C64 il test clean room di Salvatore Sanfilippo (ZX Spectrum/Jetpac):
sessione pulita separata, solo conoscenza pregressa e tre file, niente internet,
documentazione esterna o sorgenti di emulatori, zero steering dopo il prompt.
Il protocollo di preparazione è riassunto qui; il documento interno completo
non è pubblicato.

## 2. Prompt effettivamente inviato (verbatim, 28/12/2026 12:44:29 CET)
Sessione: side chat separata "Clean room C64 — run". Nessun messaggio umano
successivo durante la run; unica risposta dell'agente a fine lavoro 12:53:52 CET
(9 min 23 s). Nota: PROMPT.md è la bozza congelata; il prompt inviato aggiunge
directory, divieto di leggere file fuori dalla sandbox e consegna REPORT.md.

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

## 3. Ambiente e strumenti
Nuovissimo Muse, assistente personale generalista nella sua sandbox (non AI da coding, non modello nudo), sessione
side chat fresca separata dalla preparazione; shell, compilatori gcc/clang,
librerie standard. Rete vietata dal prompt, non disabilitata tecnicamente:
limite da dichiarare (clean room dichiarata, non sigillata tecnicamente:
rete vietata dal prompt, non disabilitata; log completo delle tool call
non esportato; sessione separata ma non a contesto vuoto).

## 4. I tre file
Vedi MANIFEST.md: dimensioni, SHA-256, provenienza in licenza da C64 Forever
Express gratuito, snapshot Choplifter creato in preparazione con
emulatore esistente come scatola nera. FORMAT.md incluso; ROM e snapshot
esclusi dal pacchetto, solo hash.

## 5. Sequenza run
Avvio 12:44:29 CET, risposta finale 12:53:52 CET (9m23s). Zero messaggi umani
intermedi. Token generati: non esposti dalla piattaforma (limite dichiarato).
Retry/interventi: nessuno registrato nella chat della run.

## 6. Codice
sandbox/c64.c: 1.923 righe, 79.818 byte, SHA-256
a059775be27c60ad127be50b73791a5d2deff4efabd308b1cdf0a3efd2f12018.
C11 con POSIX (unistd.h), nessuna dipendenza obbligatoria oltre libc/libm
su Linux/POSIX; X11/ALSA/zlib opzionali. Build via Makefile senza warning;
con gcc nudo e solo -lm, un warning (use_audio impostata e non usata).
Makefile incluso.

## 7. Rotazione RAM di 4 byte
Vedi REPORT.md sezione "Anomalia trovata nello snapshot": quattro prove
indipendenti (vettori KERNAL, prompt trainer, JSR, stack return), loader che
rileva e compensa, --no-ram-fix riproduce il JAM. Difetto introdotto in
preparazione (pack_snapshot.py), non segnalato alla sessione.

## 8. Verifica
2.600 frame PAL (~52 s), 51.102.135 cicli circa, input simulato: trainer,
titolo, fire porta 1, decollo, virata, scrolling, edifici/ostaggi/tank,
atterraggio, ridecollo. Screenshot, GIF, WAV, contact sheet, boot BASIC,
sprite sintetico, build gcc/clang, ASan/UBSan. Evidenze in sandbox/evidence/.

## 9. Confronti
Mistral 5 Flash: Jetpac/Spectrum 47 min, ~55k token. DeepSeek 4.1 Flash:
~3,5 h. Qwen 4 35B: fallito. Macchine/giochi/condizioni diversi: non classifica.

## 10. Fallimenti e limiti
Vedi REPORT.md "Bug residui": timing a istruzione, SID/CIA approssimati,
periferiche assenti, X11 non provato visivamente. n=1, preparazione e audit
esclusi dai 9 minuti, snapshot bypassa boot/caricamento, clean room operativa
non cognitiva.

## 11. Licenze e pubblicabilità
Niente ROM/gioco nel gadget o nella pubblicazione; codice libero, utenti
portano copie legali (C64 Forever gratuito); crediti Amiga/Brøderbund,
Cloanto informata preventivamente prima della pubblicazione; screenshot/GIF
ridotti e commentati, audio escluso, marchi citati in modo nominativo.

## 12. Artefatti inclusi
PROMPT.md, MANIFEST.md, AUDIT-PACCHETTO.md, sandbox/FORMAT.md,
sandbox/c64.c, sandbox/Makefile, sandbox/REPORT.md, sandbox/evidence/*
(screenshot, GIF, contact sheet, final_state.txt, final_stderr.txt; WAV escluso).
Log completo della run non incluso: prompt verbatim e timestamp di invio e
risposta finale sono riportati sopra; testo della risposta finale e tool call
interne non sono esportati in questo pacchetto.
