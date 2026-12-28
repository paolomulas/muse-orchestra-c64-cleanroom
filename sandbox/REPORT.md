# Report — emulatore Commodore 64 clean-room

## Risultato

L'emulatore è completo e il gioco gira in modo giocabile, con grafica,
audio e input funzionanti.

Lo snapshot contiene **Choplifter!** (Brøderbund, 1982) fermo alla prima
domanda di un trainer ("Unlimited helicopters? [Y/N]"), dentro una chiamata
GETIN del KERNAL. Con input simulato l'emulatore:

1. risponde `Y` alle quattro domande del trainer;
2. arriva alla schermata del titolo;
3. avvia la partita con il fire del joystick in **porta 1** (come indica la
   documentazione del gioco presente nella RAM dello snapshot:
   "Plug joystick into control port #1");
4. decolla, si gira con una pressione lunga del fire, vola verso sinistra
   con scrolling del mondo, raggiunge gli edifici e gli ostaggi, atterra
   vicino a un tank/ostaggi e ridecolla.

Evidenza in `evidence/`:

- `contact_sheet.png` — sei momenti della sequenza (trainer, titolo,
  volo, edifici/ostaggi);
- `shot_0010.png` … `shot_2600.png` — screenshot PNG ai frame
  10/100/300/650/900/1400/1800/2200/2600 della run di verifica;
- `choplifter.gif` — registrazione animata dell'intera sequenza
  (un frame ogni 5, riprodotta a 10 fps);
- `choplifter.wav` — audio SID della sequenza: 51,9 s, 44,1 kHz mono,
  picco 13276/32767, RMS 1725 (rotore e effetti; silenzio durante il
  trainer, come atteso). **Escluso dal pacchetto pubblico**: valori dichiarati,
  non auditabili;
- `basic_print.png` — boot a freddo in BASIC V2 con `PRINT 2+2` → `4`
  digitato da tastiera simulata;
- `sprite_test.png` — test sintetico di uno sprite hardware VIC-II;
- `final_state.txt`, `final_stderr.txt` — stato finale e log della run.

## Come compilare ed eseguire

```sh
make            # compila ./c64 (X11/ALSA/zlib usati se presenti)
./c64           # finestra X11 se DISPLAY è impostato, altrimenti headless
make demo       # riproduce la run di evidenza headless (2600 frame)
./c64 --help    # tutte le opzioni
```

Controlli interattivi: frecce + Ctrl destro = joystick porta 1,
tastierino numerico = joystick porta 2, tastiera mappata sulla matrice
C64 (Esc = RUN/STOP), F12 = screenshot, F10 = esci.

Modalità headless con input scriptato, es.:

```sh
./c64 --headless --frames 2600 \
  --script "30:key=y;90:key=y;150:key=y;210:key=y;400:joy1=fire;415:joy1=none;500:joy1=up;900:joy1=left" \
  --shots 300,900 --shot-prefix evidence/shot_ --wav evidence/choplifter.wav
```

## Anomalia trovata nello snapshot (importante)

La sezione RAM di `GAME.c64snap` è **ruotata di 4 byte** rispetto agli
indirizzi veri: il byte che appartiene all'indirizzo *A* si trova nella
sezione all'offset *A+4* (con wrap a 64K). Prove indipendenti:

- i vettori KERNAL a $0314/$0316/$0318 valgono $484C/$3100/$EA66 letti
  alla lettera, ma $EA31/$FE66/$FE47 (i valori impostati dal KERNAL)
  leggendo a +4;
- la prompt del trainer sullo schermo a $0400 inizia con quattro byte
  nulli e il testo a $0404; a +4 il testo è allineato a $0400;
- la subroutine del trainer è chiamata con `JSR $C180` ma il suo codice
  coerente inizia a $C184, e i suoi riferimenti auto-modificanti
  ($C188) tornano solo con la rotazione;
- il PC dello snapshot è $F155 (CLC prima di RTS in GETIN): l'indirizzo
  di ritorno sullo stack letto alla lettera è $A000, cioè RTS salta a
  $A001 dentro i vettori della ROM BASIC e la CPU va in JAM
  (opcode $42 a $A005) entro 3 istruzioni; a +4 il ritorno è $C19B,
  esattamente dopo la `JSR $FFE4` del trainer.

Il loader quindi rileva la rotazione in modo generico (cerca l'offset
costante a cui i tre vettori KERNAL corrispondono ai valori noti, se non
corrispondono a offset 0), la compensa e lo segnala su stderr.
`--no-ram-fix` disattiva la compensazione e riproduce il JAM immediato,
a dimostrazione che senza correzione lo snapshot non è eseguibile.

Seconda ambiguità del formato: la maschera ICR dei CIA non è leggibile
sull'hardware reale, quindi un dump di registri non può contenerla
(nello snapshot vale 0, ma il timer A del CIA1 è in funzione e la
scansione tastiera via IRQ del KERNAL ne ha bisogno). Se il timer A del
CIA1 è attivo e la maschera salvata è 0, il loader assume il default del
KERNAL (IRQ timer A abilitata). Analogamente i registri VIC-II nello
snapshot sono valori "letti" (bit inutilizzati a 1, es. $D01A=$F0) e
vengono mascherati al caricamento.

## Cosa è implementato (`c64.c`, ~1900 righe, C11)

- **CPU 6510**: tutti gli opcode ufficiali, modi di indirizzamento,
  conteggio cicli con page-crossing, modo decimale ADC/SBC, IRQ/NMI/BRK,
  bug del JMP indiretto a confine di pagina, opcode illegali comuni
  (SLO/RLA/SRE/RRA/DCP/ISC/LAX/SAX/ANC/ALR/ARR/SBX, NOP illegali, JAM).
- **Memoria/banking**: porta processore $00/$01 (LORAM/HIRAM/CHAREN),
  ROM BASIC/KERNAL/CHARGEN dai file forniti, RAM sotto le ROM, color RAM,
  area I/O $D000–$DFFF, cartuccia opzionale 8K/16K/Ultimax dalla sezione
  CART_ROM, banco VIC-II da CIA2 e ROM caratteri visibile al VIC-II.
- **VIC-II**: timing PAL 63×312 (NTSC 65×263 con `--ntsc`), testo
  standard/ECM/multicolore, bitmap hires/multicolore, 8 sprite
  (multicolore, espansione X/Y, priorità), IRQ raster, flag e IRQ di
  collisione sprite-sprite e sprite-sfondo, scrolling fine X/Y, finestre
  38/40 colonne e 24/25 righe, bordi, furto di cicli bad-line e DMA
  sprite approssimato. Rendering linea per linea, 384×272 con bordi.
- **CIA 6526 ×2**: timer A/B (ingressi phi2, underflow timer A; one-shot
  e continuo, force load), clock TOD con allarme, ICR, matrice tastiera
  scansionata in entrambe le direzioni, entrambi i joystick, selezione
  banco VIC da CIA2.
- **SID 6581 approssimato**: 3 voci, forme d'onda triangolo/sega/
  quadra/rumore e combinate, ring modulation, hard sync, inviluppi ADSR,
  filtro state-variable LP/BP/HP con routing, volume master. Uscita WAV
  headless e ALSA interattiva.
- **Front-end**: headless scriptabile (tasti, joystick, screenshot PNG,
  registrazione frame, WAV, dump di stato) e finestra X11 con tastiera
  e joystick. Nessuna dipendenza obbligatoria oltre libc/libm;
  X11/ALSA/zlib sono opzionali e rilevati dal Makefile.

## Come ho verificato

- Compilazione pulita con gcc `-O2 -Wall -Wextra` e con clang, senza
  warning; run completa anche con AddressSanitizer + UBSan (questo ha
  trovato e fatto correggere un vero bug: ordine di valutazione non
  specificato in `pull() | (pull() << 8)` in RTS/RTI, che con un
  compilatore diverso invertiva l'indirizzo di ritorno).
- Boot a freddo (`--snapshot none`): schermata BASIC V2 corretta,
  `PRINT 2+2` digitato via matrice tastiera simulata → `4`.
- Test sintetico sprite: snapshot costruito dal solo FORMAT.md con uno
  sprite solido abilitato → blocco bianco alla posizione attesa.
- Run di evidenza sullo snapshot originale (2600 frame PAL, 51.102.135
  cicli circa): trainer → titolo → gameplay con scrolling, edifici,
  tank, ostaggi in movimento, atterraggio e ridecollo; screenshot,
  GIF in `evidence/` (WAV prodotto nella run ma escluso dal pacchetto
  pubblico). Lo stato finale è in `final_state.txt`.
- `--no-ram-fix`: la CPU va in JAM al frame 0, come previsto
  dall'analisi dell'anomalia RAM.
- Boot NTSC verificato; il gioco è stato verificato in PAL.

## Bug residui, approssimazioni, parti non implementate

- **Timing a granularità di istruzione**, non di ciclo: gli effetti VIC-II
  a metà linea (split di colore/modo entro la stessa linea, apertura dei
  bordi, FLD/AGSP, sprite multiplexing a metà linea) sono resi al più
  alla linea successiva. Il furto di cicli bad-line/DMA sprite è
  approssimato (40 cicli per bad-line, 2 per sprite attivo).
- **Collisioni sprite** calcolate per linea renderizzata, incluse
  approssimazioni ai bordi; niente light pen.
- **SID approssimato**: filtro, inviluppi, rumore e forme d'onda
  combinate non sono modelli circuitali del 6581/8580; niente paddle,
  niente lettura esatta di oscillatore/inviluppo voce 3.
- **CIA**: pin CNT e shift register seriale non implementati (timer con
  ingresso CNT non contano), linee seriali IEC/user port solo come
  livelli statici; TOD senza comportamento esatto di latch in ogni caso
  limite.
- **Periferiche assenti**: datasette, drive/IEC, REU, mouse/paddle,
  stampante. La cartuccia è supportata solo nei modi base 8K/16K/Ultimax.
- **CPU**: flag N/V/Z in modo decimale approssimati rispetto alle
  quirks NMOS; opcode illegali instabili (XAA, LAX immediato, SHA/SHX/
  SHY/TAS) approssimati.
- **Palette** approssimata (valori tipo Colodore), niente artefatti
  PAL/CRT, niente deinterlacciamento.
- **Front-end X11/ALSA compilato ma non provato visivamente** in questo
  ambiente (nessun DISPLAY): la logica di input è la stessa provata in
  headless, ma finestra e audio live restano da verificare su una
  macchina con display.
- Il rilevamento della rotazione RAM si basa sui vettori KERNAL di
  default: uno snapshot con vettori personalizzati *e* RAM ruotata non
  verrebbe rilevato (in quel caso serve correggere il file).
