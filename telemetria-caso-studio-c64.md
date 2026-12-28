# Telemetria del caso di studio C64 clean room

Dati osservabili per gli specialisti, estratti dal pacchetto audit,
dal supplemento di preparazione e dalla verifica dell'auditor. Nessun dato personale,
nessuna ROM, nessun gioco. Statuto di ogni dato dichiarato.

## Tempi (attestati, coerenti con timestamp dei file)
- Preparazione: FORMAT.md 10:25, ROM impacchettate 10:53,
  PROTOCOLLO.md 12:02, prove VICE 12:33-12:43, snapshot 12:44:15,
  MANIFEST.md 12:44:26 CET del 28 dicembre 2026.
- Run solista: 12:44:29-12:53:52 CET, 9 minuti e 23 secondi.
- Ultimo minuto ricostruito da mtime: codice 12:52:56, stato finale
  12:53:06, GIF 12:53:13, Makefile 12:53:24, report 12:53:43,
  screenshot finali 12:53:48-49, risposta 12:53:52.
- Token generati: non esposti dalla piattaforma.

## Prompt e input (verificati nel pacchetto)
- Prompt run: 258 parole, 1.666 caratteri, gioco non nominato.
- Script di verifica nel Makefile: risposte Y al trainer ai frame
  30/90/150/210, fire porta 1 a 400, decollo a 500, virata a 750,
  volo a sinistra da 900, atterraggio 1500-2000, ridecollo 2100-2500.
- Screenshot ai frame 10/100/300/650/900/1400/1800/2200/2600.

## Codice (verificato dall'auditor)
- c64.c: 1.923 righe totali, 82 vuote, circa 1.673 nette, 79.818 byte.
- SHA-256 c64.c:
  a059775be27c60ad127be50b73791a5d2deff4efabd308b1cdf0a3efd2f12018
- C11 con POSIX; dipendenze obbligatorie libc/libm su Linux/POSIX,
  X11/ALSA/zlib opzionali. Build via Makefile pulita verificata;
  gcc nudo con solo -lm: un warning use_audio.
- Senza ROM il programma esce con errore: riproduzione BYO-file.

## Esecuzione dichiarata (report del solista, evidenze ispezionate)
- 2.600 frame PAL, circa 52 secondi, 51.102.135 cicli, jammed=0.
- Stato finale: PC $8CCA, raster 0, joystick a riposo.
- Audio: 2.287.347 campioni a 44,1 kHz, 51,9 secondi; picco e RMS
  solo dichiarati, WAV escluso e non auditabile.
- Bug corretto in corsa: ordine di valutazione RTS/RTI trovato con
  ASan/UBSan, secondo il report.

## Snapshot e anomalia (verificati script e codice)
- GAME.c64snap: 66.880 byte; RAM 65.536 e color RAM 1.024 estratte
  da VICE 3.7.1; registri osservati dal monitor e trascritti; SID
  azzerato coerente con l'osservazione; raster 0x37 contro LIN 000
  del dump, discrepanza dichiarata.
- RAM ruotata di 4 byte: origine nella riga di pack_snapshot.py che
  prende i primi 65.536 byte del modulo senza saltarne 4; loader con
  rilevamento sui vettori KERNAL $EA31/$FE66/$FE47 e opzione
  --no-ram-fix presente nel codice.

## Hash dei pacchetti (verificati)
- Audit v3: 383e8c393af916ddd9093a7d9dc0a957592a428f278cd01a528d8429e7506bab
- Supplemento preparazione VICE:
  1a6f1bed9368e9a2b45025cba3be633e6ba68f14e6faf386dc73bf95d3616f46
- pack_snapshot.py:
  50f0cabf2ee582d853404152b358f29c3c6023a6c1de5eb58bc8cddc722a0328

## Limiti di osservabilità
Log completo delle tool call non esportato; trascrizione della run non
inclusa; contesto esatto iniettato nella sessione non esportato; audio
non auditabile; riesecuzione del gioco non possibile per l'auditor
senza ROM e snapshot in licenza.
