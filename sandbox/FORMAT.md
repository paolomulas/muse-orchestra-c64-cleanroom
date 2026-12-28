# File formats supplied for this task

This document describes only the structure of the two binary files supplied
alongside it. It contains no description of the machine, its processor, or
its hardware.

All multi-byte integers are unsigned and little-endian.

## Common container structure

Both binary files use the same container structure:

| Offset | Size | Field |
| --- | ---: | --- |
| 0 | 8 | Magic bytes (see below) |
| 8 | 2 | Format version (= 1) |
| 10 | 2 | Header length in bytes (= 32) |
| 12 | 4 | Number of sections |
| 16 | 16 | Reserved, zero |

Immediately after the header there is a section table with one 16-byte entry
per section:

| Offset within entry | Size | Field |
| --- | ---: | --- |
| 0 | 4 | Section type |
| 4 | 4 | Offset of the section data from the start of the file |
| 8 | 4 | Length of the section data in bytes |
| 12 | 4 | Reserved, zero |

Section data follows the section table. Sections may appear in any order in
the table. Unknown section types must be ignored.

## ROM file (`ROM.c64rom`)

Magic bytes: `C64ROM01`

| Type | Name | Length |
| ---: | --- | ---: |
| 1 | BASIC | 8192 |
| 2 | KERNAL | 8192 |
| 3 | CHARGEN | 4096 |

Each section contains the raw bytes of the named ROM.

## Game snapshot file (`GAME.c64snap`)

Magic bytes: `C64SNAP1`

| Type | Name | Length |
| ---: | --- | ---: |
| 1 | CPU | 16 |
| 2 | RAM | 65536 |
| 3 | COLOR_RAM | 1024 |
| 4 | VIC2_REGS | 64 |
| 5 | SID_REGS | 32 |
| 6 | CIA1_REGS | 16 |
| 7 | CIA2_REGS | 16 |
| 8 | MACHINE_STATE | 16 |
| 9 | CART_ROM | 16384 (optional) |

### CPU section (16 bytes)

| Offset | Size | Field |
| --- | ---: | --- |
| 0 | 2 | PC |
| 2 | 1 | A |
| 3 | 1 | X |
| 4 | 1 | Y |
| 5 | 1 | SP |
| 6 | 1 | P |
| 7 | 1 | PORT_00 |
| 8 | 1 | PORT_01 |
| 9 | 7 | Reserved, zero |

### RAM section (65536 bytes)

The full contents of the machine's RAM at the moment the snapshot was taken,
in address order starting from address 0.

### COLOR_RAM section (1024 bytes)

One byte per cell, in address order. Only the low nibble of each byte is
meaningful.

### Register sections

`VIC2_REGS`, `SID_REGS`, `CIA1_REGS`, and `CIA2_REGS` contain the register
values of the named device at the moment the snapshot was taken, in register
order starting from the device's first register.

### MACHINE_STATE section (16 bytes)

| Offset | Size | Field |
| --- | ---: | --- |
| 0 | 2 | RASTER_LINE |
| 2 | 2 | CYCLE_IN_LINE |
| 4 | 1 | EXROM |
| 5 | 1 | GAME |
| 6 | 10 | Reserved, zero |

### CART_ROM section (16384 bytes, optional)

Present when the snapshot was taken with a cartridge inserted. Contains
the raw bytes of the cartridge ROM.
