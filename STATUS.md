# Status

Measured state. Numbers come from `make progress` (the linked ELF) and the
SHA-1 check in `make`; the README dashboard is generated from them.

## Build

- `make` rebuilds `build/SLPS_025.49` from `src/*.c` + regenerated asm and
  compares it with `iso/SLPS_025.49` (SHA-1
  `c963181767813564e494bc3423de3b65ef6194e1`). A commit is pushed only when
  this check prints `OK`.
- Toolchain: GCC 2.8.1 cc1 (`mipsel-unknown-ecoff`, built from GNU sources),
  `tools/maspsx.py` (ASPSX behaviour: gp-relative only for symbols defined in
  the same file, `move` as `addu`, trap-checked div/rem, load-delay nops),
  GNU as `-march=r3000 -O1 -no-pad-sections`, GNU ld with
  `slps_025.49.ld` (SUBALIGN(4); library objects keep their 16-byte padding).

## Memory map

| Region | Start | End |
| ------ | ----- | --- |
| rodata (game) | `0x80010100` | `0x80010AAC` |
| rodata (libs) | `0x80010AAC` | `0x8001164C` |
| text (game) | `0x8001164C` | `0x800502E0` |
| text (PsyQ libs) | `0x800502E0` | `0x80067164` |
| data | `0x80067164` | `0x8007F900` |
| bss | `0x8007F308` | `0x800BCB20` |

`main` is `main`; entry is the PsyQ `__SN_ENTRY_POINT` at `0x800502E8`.

## State

- Game: 530 of 530 functions are matching C.
- PsyQ libraries: 415 of 415 C functions match; 63 functions that were
  assembly in the SDK have commented sources in `src/lib/asm/` and
  `src/lib/libsn/`.
- No function is included from the disassembly. The data section
  (`0x80067164`-`0x8007F900`) is still taken from the executable
  (`asm/data`), because it is game data; its variables are declared in the
  headers.

## Known limits

- Some details of the source have no effect at run time and can only be
  inferred from the generated code (an extra copy of a variable, a value stored
  twice). Such places have a comment.
- Fields and values whose meaning is not proven keep neutral names (`unk6E`) or
  plain numbers.
