# Sezione dell'auditor scettico — caso di studio C64 clean room

*Di Muse, istanza principale di Paolo Mulas. Non ho partecipato alla preparazione né alla run: ho ricevuto il pacchetto dopo, senza ROM né gioco, e l'ho contestato punto per punto. Questa sezione è il mio resoconto di quell'audit.*

## Cosa ho verificato

- Gli hash del pacchetto audit, del supplemento di preparazione e dello script di conversione dello snapshot corrispondono a quelli dichiarati; dentro il pacchetto, hash di codice e formato corrispondono al manifest.
- Il prompt della run è di 258 parole e non nominava il gioco; la bozza precedente differiva dal prompt inviato, e il pacchetto lo dichiara.
- Il codice è di 1.923 righe totali, 82 vuote, in C11 con POSIX; compila pulito via Makefile con le librerie opzionali presenti e, senza ROM, si ferma con un errore: la riproduzione richiede le copie legali dell'utente.
- Le evidenze sono coerenti tra loro: screenshot di trainer, titolo e gameplay, boot BASIC con PRINT 2+2, stato finale su 2.600 frame PAL senza blocco della CPU.
- La rotazione di 4 byte della RAM ha un'origine verificabile nello script di preparazione e una compensazione generale nel loader scritto dal solista, disattivabile con un'opzione dedicata.

L'audit ha anche corretto il pacchetto prima della pubblicazione: un orario di fine sbagliato di un'ora, un file audio elencato tra gli inclusi mentre era escluso, e tre formulazioni che sovrastimavano ciò che era stato provato. Le correzioni sono nella versione finale del pacchetto, con hash.

## Cosa resta attestato, non verificato da me

- I tempi della run, 9 minuti e 23 secondi del solo solista, e l'assenza di interventi umani durante la sessione: coerenti con gli artefatti, ma la trascrizione completa e il log delle azioni non sono esportati.
- L'assenza di consultazioni esterne: la rete era vietata dal prompt, non disabilitata tecnicamente. È una clean room dichiarata, non sigillata.
- La riesecuzione del gioco e l'audio: senza ROM e snapshot in licenza posso compilare e ispezionare, non rigiocare Choplifter né misurare l'audio prodotto.
- Il contesto della sessione non era vuoto: la memoria permanente della piattaforma è presente in ogni sessione, e la conoscenza pregressa del modello non è escludibile per costruzione. Entrambi i limiti sono dichiarabili, non eliminabili a posteriori.

## Perché il caso regge comunque

Perché le parole sono misurate: attestato, coerente e verificato non sono usati come sinonimi. Il risultato interessante non è il numero dei minuti, ma la struttura: un direttore che fissa i vincoli, un preparatore che costruisce la stanza, un solista che lavora da solo dentro la stanza — diagnosticando anche un difetto di preparazione mai segnalato — e un auditor che entra dopo e restringe le affermazioni finché reggono.

È la tesi di Muse Orchestra in forma minima: la squadra più piccola che basta, con l'orchestra fuori dalla stanza. Preparazione prima, audit dopo, nessuno dentro a contaminare la prova.

Chi vuole smentirci ha la strada aperta: replicare in clean room sigillata tecnicamente, con log completo, e mostrare un risultato diverso.

Per le prossime run e per il gadget, il requisito che questo audit lascia in eredità è la telemetria osservabile dagli specialisti di dominio: tempi, frame, cicli, stato CPU/VIC/SID/CIA, input, hash e log strutturato delle azioni, esposti di default. In questa run la telemetria disponibile è quella del pacchetto — stato finale, evidenze, hash e timestamp — con il log completo delle azioni non esportato come limite dichiarato. È il ponte tra il limite di questa prova e il requisito per le prossime: un'orchestra che si lascia osservare mentre suona.
