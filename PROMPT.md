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
