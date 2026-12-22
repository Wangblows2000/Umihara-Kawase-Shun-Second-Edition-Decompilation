# Umihara Kawase Shun: Second Edition (PlayStation) decompilation

**Do be aware; this is all vibeslop. If you do not agree with the usage of AI, move along.**

**Matching decompilation** of *Umihara Kawase Shun: Second Edition*
(TNN / Xing Entertainment, 2000) for the Sony PlayStation. The goal is C source
that compiles back to the original executable byte for byte. It is complete:
every game and library function that was C in the original is matching C here.

The repository contains **no game code, assets or disc data**. You need your
own legally dumped disc; the tooling regenerates the disassembly it needs from
your executable.

**[Dreamcast port](dreamcast/README.md)**: the same source also builds as a native
Dreamcast program (KallistiOS, 640x480), in English ([docs/TRANSLATION.md](docs/TRANSLATION.md)), with pictures in
double resolution and its own display on the VMU.

## Target

| Version | Serial | Executable | SHA-1 |
| ------- | ------ | ---------- | ----- |
| `jp` — Umihara Kawase Shun: Second Edition (Japan) | `SLPS-02549` | `SLPS_025.49` | `c963181767813564e494bc3423de3b65ef6194e1` |

Other releases (the *Kanzenban* reissue, PS one Books) are not configured yet.

## Current state (see [STATUS.md](STATUS.md))

- `make` rebuilds `SLPS_025.49` **byte-identical** to the original (MIPS
  R3000A, little endian, load address `0x80010100`, entry `0x800502E8`,
  `$gp` = `0x8007F228`).
- Game code: 530 functions (257 KB) in 51 files under `src/`, grouped by
  subsystem, with named functions, variables and structures.
- PsyQ library code (SDK of 1998, probably 4.5: libapi, libgpu, libcd, libspu, libsnd,
  libetc, libpress, libc, ...): 415 functions in C and 63 in assembly under
  `src/lib/`, one file per original object ([docs/LIBS.md](docs/LIBS.md)).
  Only code that was hand-written assembly in the SDK is assembly here.
- Compilers:
  - game: **GCC 2.8.1** (`cc1psx` equivalent) with
    `-O2 -G8 -mgas -msplit-addresses -mgpopt -msoft-float -mips1`;
  - libraries: **GCC 2.7.2.3** with `-O2 -G0 -mgas -mips1` and small backports
    from later releases (`tools/patches`), objects padded to 16 bytes.

  Both are built from the GNU source releases by `tools/build_gcc.sh`; an
  ASPSX emulation layer (`tools/maspsx.py`) feeds their output to GNU as.
- The initialized data section (tables, 100 KB) is game data. It is not in the
  repository; it is taken from your executable when you build.

<!-- dashboard:start -->

_Verified progress, updated 2026-12-22 20:17:09Z (`python3 tools/dashboard.py`)._

| Module | Matched code | Bytes | Functions | Remaining |
| ------ | ------------ | ----- | --------- | --------- |
| game code | `████████████████████` 100.00% | 257,172 / 257,172 | 530 / 530 | 0 |
| PsyQ libraries (C) | `████████████████████` 100.00% | 90,900 / 90,900 | 415 / 415 | 0 |
| **Total C** | `████████████████████` 100.00% | 348,072 / 348,072 | 945 / 945 | 0 |
| Hand-written assembly | `████████████████████` 100.00% | 2,928 / 2,928 | 63 / 63 | 0 |

Functions count as matched only when they are compiled from C and the linked executable is byte-identical to the original. Functions that were hand-written assembly in the original PsyQ libraries (kernel call stubs, kernel patches, startup code, setjmp, the VLC decoder) have commented sources in `src/lib/` and are listed on their own row, never as C.

- Executable SHA-1 (`build/SLPS_025.49`): **OK** — 2026-12-22 20:17:09Z

<!-- dashboard:end -->

## Layout

```
src/main/          start-up, main loop, the frame loop of a stage
src/player/        player movement, animation, drawing
src/rope/          casting and reeling, rope physics and collision
src/map/           map loading, tile layers, camera, conveyor palettes
src/collision/     box and pixel tests against the tiles
src/object/        object pool, spawning, shared object behaviour
src/enemy/ boss/   behaviour and set-up of enemies and bosses
src/gimmick/       moving map parts: lifts, pistons, peg rows, water
src/graphics/      sprites, textures, VRAM allocation
src/hud/ audio/    score, time and messages; music and sound effects
src/menu/          title, pause and option menus, practice, ranking
src/save/ replay/  memory card files; replay recording and playback
src/movie/ ending/ movie playback, pictures at the end
src/system/        file access and cache, math helpers
src/lib/<lib>/     PsyQ library objects; link order in libs.txt
src/lib/asm/       PsyQ functions that were assembly in the SDK
dreamcast/         Dreamcast port: hardware code, build, tests
include/game/      types, constants, variables, prototypes of the game
include/psyq/      the same for the PsyQ libraries
symbol_addrs.txt   name of every function and variable with its address
funcs.txt tus.txt  function list (name, address, size) and object order
splat/             split configuration for your executable (tools/extract.py)
ref/               symbol and layout tables of the matching build
tools/             build, comparison, progress and renaming scripts
docs/              DECOMP_GUIDE.md (build, checks, compiler notes), LIBS.md
iso/               your SLPS_025.49 (ignored by git)
asm/ build/        data taken from your executable, build output (ignored by git)
```

## Quick start

Linux with `gcc-multilib`, `binutils-mips-linux-gnu`, `make`, `patch`, `curl` and
Python 3 with `python3-venv`. Copy the executable `SLPS_025.49` off your own disc
(`python3 tools/iso_extract.py IMAGE.bin OUTDIR` reads a raw disc image) and run

```sh
sh tools/bootstrap.sh /path/to/SLPS_025.49   # deps, compiler, asm, build, SHA-1 check
```

Manual steps:

```sh
python3 -m venv .venv && . .venv/bin/activate   # activate it again in every new shell
python3 -m pip install -r requirements.txt
sh tools/build_gcc.sh                     # GCC 2.8.1 + 2.7.2 cc1 -> tools/gcc-*/cc1
cp /path/to/SLPS_025.49 iso/
python3 tools/extract.py                  # splat: asm/ from your executable
make                                      # build and compare SHA-1
make progress && python3 tools/dashboard.py
```

Checking a change:

```sh
make                                                          # whole executable, SHA-1
python3 tools/checkc.py src/player/player.c                   # every function of a file
python3 tools/fdiff.py PlayerUpdate src/player/player.c       # one function, side by side
python3 tools/rename.py map.txt                               # rename symbols everywhere
tools/verify_clone.sh                                         # build the last commit from a clean clone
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
