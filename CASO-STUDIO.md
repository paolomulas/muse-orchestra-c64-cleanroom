# Un assistente personale scrive un emulatore Commodore 64 in una sessione di 9 minuti e 23 secondi

*Un solo prompt, nessun intervento durante la run, audit scettico: il caso Muse Orchestra. Cagliari, 28 dicembre 2026.*

![Choplifter in esecuzione nell'emulatore clean room: trainer, titolo, decollo, volo con scrolling, atterraggio e ridecollo](sandbox/evidence/choplifter.gif)

*Choplifter! (Brøderbund, 1982) nell'emulatore scritto durante la run — 2.600 frame PAL, input simulato, headless. Evidenza ridotta: gioco e ROM non vengono ridistribuiti.*

Salvatore Sanfilippo ha mostrato, il 26 e 27 dicembre 2026, un esperimento
semplice e brutale: dare a un modello linguistico solo tre file — la
descrizione di un formato snapshot, la ROM originale di uno ZX Spectrum e
uno snapshot di Jetpac — vietargli internet e documentazione, e chiedergli
di scrivere da zero un emulatore capace di far girare il gioco. Mistral 5
Flash ci è riuscito in 47 minuti con circa 55.000 token generati; DeepSeek
ha impiegato circa 3 ore e mezza; Qwen 4 35B ha fallito nonostante
l'intervento umano.

Abbiamo replicato l'esperimento sul Commodore 64, con una differenza di
partenza dichiarata: il protagonista non è un'AI da coding e non è un modello nudo. È un nuovissimo Muse, assistente personale generalista nella sua sandbox,
l'assistente personale di Meta, opportunamente istruito. La tesi non è
"siamo più veloci": macchine, giochi e condizioni sono diversi e il
confronto non è una classifica. La tesi è che un assistente personale,
messo in una clean room operativa con regole chiare, mostra un reasoning
da ingegnere.

## I ruoli (Muse Orchestra)
- **Paolo Mulas, direttore**: ha scelto il test, le regole e il criterio di
  pubblicazione; ha autorizzato l'audit esterno.
- **Muse, istanza di preparazione, preparatore**: la stessa mattina ha preparato
  protocollo, sandbox e i tre file, estraendo le ROM originali in licenza
  dal C64 Forever Express gratuito.
- **La sessione run, solista**: sessione pulita e separata, un solo prompt
  di 258 parole che non nominava il gioco, zero messaggi umani durante la
  run.
- **Muse, istanza principale di Paolo, auditor scettico e orchestratore**: dopo la run ha ricevuto il pacchetto
  completo (senza ROM né gioco) e ha contestato wording, limiti e
  pubblicabilità, con sezione firmata separata.

## Il risultato, con lo statuto delle affermazioni
La run è attestata dalle 12:44:29 alle 12:53:52 CET del 28 dicembre 2026:
**9 minuti e 23 secondi del solista, non dell'intero progetto** —
preparazione e audit sono fuori da quel tempo e dichiarati a parte.

Il solista ha scritto un emulatore C64 in C: 1.923 righe totali, circa
1.673 nette. **Choplifter** (1982, incluso in licenza in C64 Forever) è
risultato giocabile, verificato headless con input simulato su 2.600 frame
PAL (~52 secondi guidati): trainer, titolo, decollo, virata, scrolling
oltre edifici, ostaggi e tank, atterraggio e ridecollo. Il frontend
interattivo X11/ALSA esiste nel codice ma **non è stato provato
visivamente**: lo dichiariamo, non lo nascondiamo.

Il dettaglio più bello: la sezione RAM dello snapshot era ruotata di
4 byte — un difetto introdotto in preparazione, mai segnalato alla
sessione. Presa alla lettera, mandava la CPU in blocco entro 3 istruzioni.
Il loader scritto dal solista ha rilevato la rotazione dai vettori KERNAL,
l'ha compensata e l'ha documentata; con `--no-ram-fix`, come documentato nel report del solista, il blocco si
riproduce. Non era nel compito: è il tipo di debugging che distingue un
ragionamento da una generazione di codice.

## I limiti, dichiarati prima che li troviate voi
- **Clean room dichiarata, non sigillata tecnicamente**: rete e file esterni
  erano vietati dal prompt, non disabilitati; il log completo delle tool
  call non è esportato.
- Il contesto della sessione run non era vuoto: la memoria permanente della
  piattaforma viene iniettata, e fatti della preparazione risultano salvati
  nelle note del giorno; cosa contenesse esattamente la memoria iniettata
  in quella sessione non è esportato. Il divieto nel prompt di consultarla
  è un vincolo comportamentale, non un'assenza di informazione.
- La conoscenza pregressa del modello è un limite diverso: non è
  escludibile per costruzione. La clean room è operativa — nessuna fonte
  esterna consultata secondo il protocollo — non cognitiva.
- **n = 1**: una sola run e, secondo il protocollo, nessun tentativo fallito precedente; almeno un
  bug reale (ordine di valutazione RTS/RTI, trovato con ASan/UBSan) corretto
  durante la run; le iterazioni intermedie non sono documentate senza log.
- Lo snapshot bypassa boot e caricamento; FORMAT.md è neutro sul
  funzionamento ma i nomi e le dimensioni delle sezioni rivelano già un
  inventario minimo dei componenti. Il formato è un contenitore inventato
  per l'esperimento e modellato sui tre file di Sanfilippo: una scelta
  dichiarata del preparatore, non un formato storico. FORMAT.md è
  pubblicato integralmente con hash, perché chiunque possa giudicare se è
  neutro come dichiariamo.
- Senza ROM e gioco (mai ridistribuiti) l'auditor può verificare hash,
  contare le righe, compilare e ispezionare le evidenze, ma non rieseguire
  Choplifter né il boot BASIC. L'audio non è auditabile finché il WAV resta
  escluso: durata coerente dai campioni, picco e RMS solo dichiarati.
- Timing a livello di istruzione, SID/CIA approssimati, periferiche assenti:
  è un emulatore che fa girare questo gioco in modo giocabile, non un
  sostituto di VICE.

## Pubblicabilità
Codice, prompt verbatim, manifest con hash, report ed evidenze ridotte e
commentate sono pubblicati in questo pacchetto; il protocollo è riassunto nel
pacchetto audit. ROM e gioco **non** vengono
ridistribuiti: un eventuale gadget sarà bring-your-own-files, con le copie
legali dell'utente (C64 Forever Express è gratuito). Attenzione, buco
pratico dichiarato: l'utente non ha un GAME.c64snap, che è il nostro
formato custom prodotto con VICE e uno script di conversione; il gadget
deve includere un convertitore o accettare formati standard, altrimenti
BYO-file è una promessa che il pacchetto attuale non mantiene. Marchi citati solo in modo nominativo; crediti ad Amiga e Brøderbund.
Cloanto è stata informata preventivamente prima della pubblicazione.

## La frase da portare a casa
Muse, assistente personale generalista, non è presentato come AI per coding nativa. Opportunamente
istruito, in clean room dichiarata e sotto audit scettico, ha scritto in
9 minuti e 23 secondi un emulatore Commodore 64 che fa girare Choplifter.
Il resto — limiti inclusi — è nel pacchetto: verificabile in parte, attestato in parte, con lo statuto di ogni affermazione dichiarato.


---

## Crediti e licenza

Esperimento diretto da **Paolo Mulas** (Cagliari), 28 dicembre 2026, come caso
di studio estremo di **Muse Orchestra**. Grazie a Salvatore Sanfilippo per
l'esperimento originale, ad Amiga per aver tenuto viva la piattaforma, e a
Brøderbund, Dan Gorlin e Dane Bigham per Choplifter!.

Codice (`sandbox/c64.c`, `sandbox/Makefile`): licenza MIT, vedi
[`sandbox/LICENSE`](sandbox/LICENSE). ROM e gioco: non inclusi, non licenziati
qui. Sezione firmata dell'auditor: [sezione-auditor-c64.md](sezione-auditor-c64.md).
Telemetria per gli specialisti: [telemetria-caso-studio-c64.md](telemetria-caso-studio-c64.md).
