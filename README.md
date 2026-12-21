# Umihara Kawase Shun: Second Edition (PlayStation) decompilation

**Do be aware; this is all vibeslop. If you do not agree with the usage of AI, move along.**

**Matching decompilation** of *Umihara Kawase Shun: Second Edition*
(TNN / Xing Entertainment, 2000) for the Sony PlayStation. The goal is C source
that compiles back to the original executable byte for byte, one function at a
time.

The repository contains **no game code, assets or disc data**. You need your
own legally dumped disc; the tooling regenerates the disassembly it needs from
your executable.

## Target

| Version | Serial | Executable | SHA-1 |
| ------- | ------ | ---------- | ----- |
| `jp` — Umihara Kawase Shun: Second Edition (Japan) | `SLPS-02549` | `SLPS_025.49` | `c963181767813564e494bc3423de3b65ef6194e1` |

Other releases (the *Kanzenban* reissue, PS one Books) are not configured yet.

## Current state (see [STATUS.md](STATUS.md))

- Executable split → rebuild is **byte-identical** to the original
  `SLPS_025.49` (MIPS R3000A, little endian, load address `0x80010100`,
  entry `0x800502E8`, `$gp` = `0x8007F228`).
- Game code: 24 translation units in `src/` (one `.c` per original object,
  boundaries recovered from rodata/text ordering), 529 game functions,
  ~257 KB of code. PsyQ library code (about SDK 4.2/4.3: libapi, libgpu,
  libcd, libspu, libsnd, libetc, libpress, libc, …) follows from
  `0x800502E0`: 476 functions in 194 objects under `src/lib/`
  ([docs/LIBS.md](docs/LIBS.md)).
- Compilers identified:
  - game: **GCC 2.8.1** (`cc1psx` equivalent) with
    `-O2 -G8 -mgas -msplit-addresses -mgpopt -msoft-float -mips1`;
  - libraries: **GCC 2.7.2** with `-O2 -G0 -mgas -mips1`, objects padded
    to 16 bytes.

  Both are assembled through an ASPSX emulation layer (`tools/maspsx.py`)
  on GNU as, and rebuilt from the pristine GNU source releases by
  `tools/build_gcc.sh`.
- Functions not yet in C are pulled in with `INCLUDE_ASM`; each such function
  leaves a `.NON_MATCHING` marker symbol, so progress is measured from the
  linked ELF, not from reports.

<!-- dashboard:start -->

_Verified progress, updated 2026-12-21 22:49:04Z (`python3 tools/dashboard.py`)._

| Module | Matched code | Bytes | Functions | Remaining |
| ------ | ------------ | ----- | --------- | --------- |
| game code | `███████████████████░` 94.30% | 242,516 / 257,172 | 528 / 530 | 2 |
| PsyQ libraries (C) | `████████████████████` 100.00% | 90,900 / 90,900 | 415 / 415 | 0 |
| **Total C** | `███████████████████░` 95.79% | 333,416 / 348,072 | 943 / 945 | 2 |
| Hand-written assembly | `████████████████████` 100.00% | 2,740 / 2,740 | 62 / 62 | 0 |

Functions count as matched only when they are compiled from C and the linked executable is byte-identical to the original. Functions that were hand-written assembly in the original PsyQ libraries (kernel call stubs, kernel patches, startup code, setjmp, the VLC decoder) have commented sources in `src/lib/asm/` and are listed on their own row, never as C.

- Executable SHA-1 (`build/SLPS_025.49`): **OK** — 2026-12-21 22:49:04Z

<!-- dashboard:end -->

## Layout

```
src/               game translation units (code_<address>.c), C + INCLUDE_ASM
src/lib/           PsyQ library objects (<lib>_<address>.c), link order in libs.txt
include/           common.h, types.h (PsyQ structs), variables.h, functions.h,
                   macro.inc / include_asm.h for INCLUDE_ASM
splat/             splat config for SLPS_025.49
config/            asm_templates.txt: asm layout without instruction bytes
                   (filled in from your executable by tools/asm_pack.py)
ref/               symbol table (syms.txt) and translation unit layout
funcs.txt tus.txt  function list (name, address, size) and object order
tools/             build (cc.py, buildcfg.py, maspsx.py, mkld.py, elf2exe.py),
                   matching (fdiff.py, promote.py, split_tu.py),
                   progress (progress.py, dashboard.py, report.py)
docs/              DECOMP_GUIDE.md (workflow, compiler tricks), PsyQ symbols
iso/               your SLPS_025.49 (gitignored)
asm/ build/        regenerated disassembly and build output (gitignored)
```

## Quick start

Linux with `gcc-multilib`, `binutils-mips-linux-gnu`, `make`, `curl` and
Python 3. Copy the executable `SLPS_025.49` off your own disc and run

```sh
sh tools/bootstrap.sh /path/to/SLPS_025.49   # deps, compiler, asm, build, SHA-1 check
```

Manual steps:

```sh
python3 -m pip install -r requirements.txt
sh tools/build_gcc.sh                     # GCC 2.8.1 + 2.7.2 cc1 -> tools/gcc-*/cc1
cp /path/to/SLPS_025.49 iso/
python3 tools/asm_pack.py unpack          # splat + asm/ from your executable
make                                      # build and compare SHA-1
make progress && python3 tools/dashboard.py
```

Working on a function:

```sh
python3 tools/fdiff.py func_8001172C src/code_8001164C.c   # byte diff of one function
python3 tools/promote.py src/code_8001164C.c               # NON_MATCHING -> matched when exact
python3 tools/asm_pack.py pack                             # after changing asm/ layout
```

Workflow and compiler notes: [docs/DECOMP_GUIDE.md](docs/DECOMP_GUIDE.md).

## Acknowledgements

Tooling: [splat](https://github.com/ethteck/splat),
[spimdisasm](https://github.com/Decompollaborate/spimdisasm),
[rabbitizer](https://github.com/Decompollaborate/rabbitizer); ASPSX handling
after [maspsx](https://github.com/mkst/maspsx). Project structure informed by
[Xeeynamo/sotn-decomp](https://github.com/Xeeynamo/sotn-decomp) and other
PlayStation decompilations. Hardware reference:
[psx-spx](https://psx-spx.consoledev.net/).
