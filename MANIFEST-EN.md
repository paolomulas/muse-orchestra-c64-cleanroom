# Manifest of the three files

| File | Status | Size | SHA-256 |
| --- | --- | ---: | --- |
| `sandbox/FORMAT.md` | ready | 2644 | `356953da584558ef08cb79ca5600389601dd1a8d7d6c440f0da92ee468442375` |
| `sandbox/ROM.c64rom` | ready (2026-12-28) | 20560 | `c2f709922233f96276a90e285b262ca45c6598f8d560443d549022b70c491572` |
| `sandbox/GAME.c64snap` | ready (2026-12-28): Choplifter | 66880 | `dced17316b51b60fbc4347ceb0e25498d698c622402eccb9abaf1aaca60257ea` |

## ROM provenance (2026-12-28)

Original licensed Commodore ROMs, extracted from the official free C64 Forever Express Edition package downloaded from c64forever.com (installer `c64-forever-11-setup.msi`, SHA-256 `345b02f4d7d6b282aabf233ed73a4ab57d719fa261b10720305cd46aa8e64a2c`). Extracted without installation with msiextract in a preparation environment separate from the sandbox; installer and extracted tree deleted after packaging, so as not to contaminate the clean room with the emulator included in the package, which was never consulted.

Sections of `ROM.c64rom`:

| Section | Origin | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| BASIC | `c-64-basic.rom` | 8192 | `89878cea0a268734696de11c4bae593eaaa506465d2029d619c0e0cbccdfa62d` |
| KERNAL | `c-64-kernal.rom` | 8192 | `83c60d47047d7beab8e5b7bf6f67f80daa088b7a6a27de0d7e016f6484042721` |
| CHARGEN | `c-64-chargen.rom` | 4096 | `fd0d53b8480e86163ac98998976c72cc58d5dd8eb824ed7b829774e74213b420` |

## Snapshot provenance (2026-12-28)

Choplifter (Brøderbund, dated 1982 in the package), included with permission in C64 Forever Express. Snapshot created during preparation with an existing emulator used as a black box, without consulting its code: game loaded and started to the trainer options screen ("Unlimited helicopters? Y/N"), CPU/RAM/color RAM/register state converted into the `GAME.c64snap` format. The version used in the run is the release with intro and trainer; the session navigated the options and documents screen with simulated input to reach the game.
