# Status

Measured state. Numbers come from `make progress` (the linked ELF) and the
SHA-1 check in `make`; the README dashboard is generated from them.

## Build

- `make` rebuilds `build/SLPS_025.49` from `src/` and the header and data
  section of your executable, and compares it with `iso/SLPS_025.49` (SHA-1
  `c963181767813564e494bc3423de3b65ef6194e1`). A commit is pushed only when
  this check prints `OK`.
- Toolchain of the game: GCC 2.8.1 cc1 (`mipsel-unknown-ecoff`, built from GNU sources),
  `tools/maspsx.py` (ASPSX behaviour: gp-relative only for symbols defined in
  the same file, `move` as `addu`, trap-checked div/rem, load-delay nops),
  GNU as `-march=r3000 -O1 -no-pad-sections`, GNU ld with
  `slps_025.49.ld` (SUBALIGN(4); library objects keep their 16-byte padding).
- Toolchain of the libraries: GCC 2.7.2.3 cc1 with `tools/patches/`, maspsx
  with `-G0`, GNU as `-O2` ([docs/LIBS.md](docs/LIBS.md)).

## Memory map

| Region | Start | End |
| ------ | ----- | --- |
| rodata (game) | `0x80010100` | `0x80010AAC` |
| rodata (libs) | `0x80010AAC` | `0x8001164C` |
| text (game) | `0x8001164C` | `0x800502E0` |
| text (PsyQ libs) | `0x800502E0` | `0x80067164` |
| data | `0x80067164` | `0x8007F308` |
| bss | `0x8007F308` | `0x800BCB20` |

The file goes on with zeros up to `0x8007F900`, so it overlaps the first bytes of
bss. `main` is at `0x8001172C`, the entry point is the PsyQ `__SN_ENTRY_POINT` at
`0x800502E8`.

## State

- Game: 530 of 530 functions are matching C.
- PsyQ libraries: 415 of 415 C functions match; 63 functions that were
  assembly in the SDK have commented sources: 39 kernel calls as
  `BIOS_CALL` lines in the C files, the rest in `src/lib/asm/`,
  `src/lib/libsn/snstart.s` and `src/lib/libpress/vlc.s`.
- No function is included from the disassembly. The data section
  (`0x80067164`-`0x8007F900`) is still taken from the executable
  (`asm/data`), because it is game data; its variables are declared in the
  headers.

## Dreamcast port

- `make -C dreamcast` builds a bootable disc image from the same source ([dreamcast/README.md](dreamcast/README.md)).
  All game functions are used; graphics, sound, movies, disc, controller, timing and memory card have native code.
- In the emulator, the variables of the game are equal to those of the PlayStation version in every frame of the four
  demos and of 53 stages with recorded inputs.
- English texts, pictures in double resolution and the display of the VMU are parts of the port only; `LANGUAGE=ja` and
  `HD=0` build it without the first two.
- Not tested on a real console.

## Known limits

- Some details of the source have no effect at run time and can only be
  inferred from the generated code (an extra copy of a variable, a value stored
  twice). Such places have a comment.
- Fields and values whose meaning is not proven keep neutral names (`unk6E`) or
  plain numbers.
