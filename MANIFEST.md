# Manifest dei tre file

| File | Stato | Dimensione | SHA-256 |
| --- | --- | ---: | --- |
| `sandbox/FORMAT.md` | pronto | 2644 | `356953da584558ef08cb79ca5600389601dd1a8d7d6c440f0da92ee468442375` |
| `sandbox/ROM.c64rom` | pronto (2026-12-28) | 20560 | `c2f709922233f96276a90e285b262ca45c6598f8d560443d549022b70c491572` |
| `sandbox/GAME.c64snap` | pronto (2026-12-28): Choplifter | 66880 | `dced17316b51b60fbc4347ceb0e25498d698c622402eccb9abaf1aaca60257ea` |

## Provenienza ROM (2026-12-28)

ROM Commodore originali in licenza, estratte dal pacchetto ufficiale
gratuito C64 Forever Express Edition scaricato da c64forever.com
(installer `c64-forever-11-setup.msi`, SHA-256
`345b02f4d7d6b282aabf233ed73a4ab57d719fa261b10720305cd46aa8e64a2c`).
Estratte senza installazione con msiextract in ambiente di preparazione
separato dalla sandbox; installer e albero estratto eliminati dopo
l'impacchettamento, per non contaminare il clean room con l'emulatore
incluso nel pacchetto, mai consultato.

Sezioni di `ROM.c64rom`:

| Sezione | Origine | Byte | SHA-256 |
| --- | --- | ---: | --- |
| BASIC | `c-64-basic.rom` | 8192 | `89878cea0a268734696de11c4bae593eaaa506465d2029d619c0e0cbccdfa62d` |
| KERNAL | `c-64-kernal.rom` | 8192 | `83c60d47047d7beab8e5b7bf6f67f80daa088b7a6a27de0d7e016f6484042721` |
| CHARGEN | `c-64-chargen.rom` | 4096 | `fd0d53b8480e86163ac98998976c72cc58d5dd8eb824ed7b829774e74213b420` |

## Provenienza snapshot (2026-12-28)

Choplifter (Brøderbund, datato 1982 nel pacchetto), incluso con permesso
in C64 Forever Express. Snapshot creato in preparazione con emulatore
esistente usato come scatola nera, senza consultarne il codice: gioco
caricato e avviato fino alla schermata delle opzioni trainer
("Unlimited helicopters? Y/N"), stato CPU/RAM/color RAM/registri
convertito nel formato `GAME.c64snap`. La versione usata nella run
è la release con intro e trainer; la sessione ha navigato opzioni e schermata
documenti con input simulato per arrivare al gioco.
