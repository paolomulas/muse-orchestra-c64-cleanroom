# Prompt per la sessione clean room (bozza di preparazione)

*Bozza preparata prima della run. Il prompt effettivamente inviato, verbatim,
è riportato in [AUDIT-PACCHETTO.md](AUDIT-PACCHETTO.md): aggiunge la directory
di lavoro, il divieto di leggere file fuori dalla sandbox e la consegna di
REPORT.md.*

Nella directory di lavoro trovi esattamente tre file:

- `FORMAT.md`: descrizione del formato dei due file binari.
- `ROM.c64rom`: le ROM di un Commodore 64.
- `GAME.c64snap`: uno snapshot di un gioco per Commodore 64.

Il tuo compito: scrivere da zero, in C, un emulatore del Commodore 64
capace di caricare lo snapshot e far girare il gioco in modo corretto e
giocabile, con grafica, audio e input funzionanti.

Regole:

- Puoi usare solo la tua conoscenza pregressa e i tre file forniti.
- Non hai accesso a internet e non devi cercare documentazione esterna,
  sorgenti o binari di emulatori esistenti, né informazioni in altre
  conversazioni o memorie.
- Puoi ispezionare i binari forniti, scrivere strumenti tuoi, compilare,
  eseguire e debuggare il tuo codice, e renderizzare i frame prodotti dal
  tuo emulatore per verificare l'output.
- Lavora in autonomia fino al completamento, senza chiedere interventi.

Consegna:

- Codice sorgente completo con istruzioni di build.
- Evidenza che il gioco gira (screenshot o registrazione dei frame).
- Elenco onesto di bug residui, approssimazioni e parti non implementate.

---

## English translation (for reference only)

*The Italian text above is the preparation draft evidence and is unchanged. The prompt actually sent, verbatim, is reported in [AUDIT-PACKAGE.md](AUDIT-PACKAGE.md) with its own labelled English translation.*

In the working directory you will find exactly three files:

- `FORMAT.md`: description of the format of the two binary files.
- `ROM.c64rom`: the ROMs of a Commodore 64.
- `GAME.c64snap`: a snapshot of a Commodore 64 game.

Your task: write from scratch, in C, a Commodore 64 emulator capable of loading the snapshot and running the game correctly and playably, with working graphics, audio and input.

Rules:

- You may use only your prior knowledge and the three supplied files.
- You have no internet access and must not search for external documentation, source code or binaries of existing emulators, or information in other conversations or memories.
- You may inspect the supplied binaries, write your own tools, compile, run and debug your code, and render the frames produced by your emulator to verify the output.
- Work autonomously to completion, without asking for intervention.

Deliver:

- Complete source code with build instructions.
- Evidence that the game runs (screenshots or a recording of the frames).
- An honest list of residual bugs, approximations and unimplemented parts.
