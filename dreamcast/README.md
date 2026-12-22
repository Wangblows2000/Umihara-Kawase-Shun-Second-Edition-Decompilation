# Dreamcast port

*Umihara Kawase Shun: Second Edition* as a native Dreamcast program. The game code in `src/` is compiled for the SH-4;
only the parts that talk to the hardware of the PlayStation have been replaced. There is no emulation of the MIPS
processor or of PlayStation registers.

The repository has no data of the game. The build takes it from the image of your own disc.

## Build

1. Install KallistiOS with its compiler ([guide](https://dreamcast.wiki/Getting_Started_with_Dreamcast_development)).
   Used here: KallistiOS `06c3410`, GCC 15.2.0, binutils 2.45.1, newlib 4.6.0 (the default profile of `kos-chain`),
   floating point `m4-single`. On Debian and Ubuntu `kos-chain` also needs `texinfo`, `libjpeg-dev`, `libpng-dev` and
   `libelf-dev`; KallistiOS ports are not needed.
2. Have the first track of the PlayStation disc (SLPS-02549) as a raw image with 2352 bytes per sector.
3. Build:

```sh
source /opt/toolchains/dc/kos/environ.sh
make -C dreamcast -j4 IMAGE="/path/to/disc (Track 1).bin"
```

Results in `build/dc` (ignored by git):

| file | |
| --- | --- |
| `umihara.cdi` | self-booting disc image, for a CD-R or an emulator |
| `umihara.elf` | the program, for a loader such as dcload together with the disc |
| `files/` | files taken from your disc |

The same input gives the same `umihara.cdi`, byte for byte. `IMAGE` is only needed the first time. `PROFILE=1` adds time
measurement (`gGfxStats`). Python 3 is needed, without further packages.

## Controls

| Dreamcast | PlayStation | |
| --- | --- | --- |
| directional pad | directional pad | walk, climb, pull in and let out the line |
| A | cross | jump, back |
| X, B | square, circle | cast the line, choose |
| L, R | L1, R1 | cast up to the left and right |
| L, R with the stick pulled down | L2, R2 | cast down to the left and right |
| Start | start | pause |
| Y | select | menu of the pause |

A VMU stores the settings (4 blocks) and replays (2 to 18 blocks each).

## What was replaced

A file in `dreamcast/src` replaces the file with the same path in `src`; the rest of `dreamcast/src` is new. Smaller
differences in shared files are in `#ifdef DREAMCAST`. The PlayStation build does not see any of it and stays identical
to the original.

| PlayStation | Dreamcast | files |
| --- | --- | --- |
| GPU, libgpu, VRAM | PowerVR: the drawing lists of the game are translated into polygons, the images into textures with palettes | `gfx.c` |
| pads, libetc | maple bus | `input.c` |
| vertical blank, timers, callbacks | PVR interrupt and a thread for the callback of the game | `timer.c` |
| SPU, hardware part of libsnd | AICA channels; the reverb is a program for its DSP. Sequencer and voice manager are the original code | `sound/` |
| XA tracks | streams, decoded by the SH-4 | `sound/xa_*.c` |
| MDEC, `.STR` movies | decoder for the SH-4, YUV textures | `movie/` |
| CD, libcd | GD-ROM through the file system of KallistiOS | `system/file.c` |
| memory card | VMU files with title and icon | `save/` |
| start-up, memory | KallistiOS; the heap of the game is a block in its 16 MB | `main_dc.c` |

Unchanged are player, rope, collision, maps, objects, enemies, gimmicks, replays, menus, score and everything else in
`src/`.

`data_layout.txt` lists the variables and pointers of the data section (no values). `tools/mkdata.py` makes the data
section for the SH-4 from your executable with it; the variables keep their distances, because some tables are read
beyond their end.

### Picture

The output is 640x480. The game draws 320x240 (menus and pictures also other widths); each of its pixels is a block
of the output, without filter. Slanted edges get the finer steps of the output. Some details:

- Everything is drawn in the order of the ordering table; depth values only express this order.
- Opaque textures go into the opaque list, textures with transparent texels into the punch-through list, and the four
  blend modes of the GPU into the translucent list.
- Textures are converted when they are used and again when the game writes to that place of its video memory. Changes of
  a palette only write the palette memory.
- Texture coordinates are not corrected for perspective, as on the PlayStation: the game has only flat polygons.

### Timing

The game runs once per vertical blank (60 Hz), as the original does. A 50 Hz television mode is not used.

## Test

`test/` runs the port and the original in emulators without a window, with the same inputs, and compares the variables of
the game in each frame ([test/README.md](test/README.md)).

Results, all in Flycast:

- The four demos (7524 frames of play) are equal to the PlayStation version in all 3883 compared variables of every frame:
  player, rope, objects, gimmicks, camera, random numbers, score.
- The same is true for 53 stages played with recorded inputs of 550 to 1030 frames each, one after the other without a
  restart (47400 frames).
- Title, menus, practice, replay list, pause, game over, name entry, exit pictures, staff roll and both movies were compared
  by picture, music and sound by spectrum, level and tempo. A replay was saved on a VMU, loaded after a restart and played.
- 25 minutes of play with random buttons (`mkfuzz.py`) with several game overs and restarts: no crash.
- Every frame of the demos takes exactly one vertical blank.
- Read errors of the drive, put in by a changed emulator, are repeated without a visible effect.
- An emulator with caches, address errors and noise in the memory at the start gave the same results for the demos
  (commit 9427d5e).

Load, measured in Flycast with `PROFILE=1`:

- Game and renderer together take about 2 ms of the 16.7 ms of a frame on average. The first frame of a stage takes
  longer, because all its textures are converted (11 ms in stage 0).
- Video memory for textures is full after some stages. Then the texture that was not used for the longest time makes room;
  in all 53 stages together this happened about 90 times.

**Not tested on a real Dreamcast.** Emulators do not model the bus, the speed of the PVR and the drive exactly. The
frame with the most work for the PVR is the staff roll (about 14 ms by calculation). Also untested are discs burned from
`umihara.cdi` and real VMUs.

## Differences from the original

- The picture index of the ranking can be one too high in the original, which then hangs; here picture 0 is shown.
- The original counts the blocks of a replay too low in the list for saving; here it shows the blocks of the VMU.
- The free blocks of the memory card have three digits, because a VMU has 200.
- Stages load much faster in the emulator. On a console that depends on the drive.
- Triangle, a second jump button, has no button of its own.
