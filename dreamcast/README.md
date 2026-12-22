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
| `en/` | English pictures made from them |
| `hd/` | pictures in double resolution, made from these files |
| `WARM.DAT` | list of the blocks of the program, for emulators |

The same input gives the same `umihara.cdi`, byte for byte. `IMAGE` is only needed the first time. `PROFILE=1` adds time
measurement (`gGfxStats`), `HD=0` leaves out the pictures in double resolution. Python 3 and a C compiler for your own
computer (`HOSTCC`, default `cc`) are needed, without further packages. The first build works some minutes on the
pictures; the results stay in `build/dc/hd/cache`.

The program is in English. `LANGUAGE=ja` builds the version with the original texts and pictures. The English one takes
files of `en/src` and `en/include` before the others, and puts the pictures that `tools/localize.py` makes from your disc
over the original ones. All texts, and what is uncertain: [docs/TRANSLATION.md](../docs/TRANSLATION.md).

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

## VMU display

While a stage is played (game, practice, replay), the display of the VMU shows the number of the field and the lives with
the backpack of the original display. Both change in the same moment as in the game; the row of a changed number is
inverted three times, without hiding it. Pause, death, the lesson before a stage and loading keep the numbers, the game
over screen for two seconds. Everywhere else (movies, title, menus, demos, ranking, exit pictures, staff roll) a horse
mackerel walks across the display.

- The pictures are made by `tools/vmu_art.py` during the build from your disc (`U3FONT.BIN`, and set 9 of `U3TEKI.BIN` for
  the fish) and linked into the program: `build/dc/vmu_art.c`. `tools/vmu_art.py ../build/dc/files -` prints them.
- `src/vmu_lcd.c` draws and sends, at most one picture per vertical blank and only if it has changed: 10 per second for the
  fish. All VMUs in the four controllers (up to 8) show the same; one that is inserted later gets the picture, too. Cards
  that do not describe themselves like an original VMU get none, as in KallistiOS.
- A picture is 205 bytes, 0.8 ms on the maple bus (2 Mbit/s). It is sent by itself after the buttons have been read, and
  only in the first 10 ms after a vertical blank, so that the bus is free for the next request to the controller. The
  longest transfer in Flycast, which uses measured speeds of the devices, was 3.4 ms: a picture together with a question
  of KallistiOS for new devices.
- Nothing is sent while the game reads or writes the memory card; the fish stands still then.
- The game tells the module what to show with a few calls in `src/main/main.c` and `src/main/stage_loop.c`
  (`#ifdef DREAMCAST`). `gVmuLcdState` has what is shown, and counts transfers, errors and the longest transfer.

## What was replaced

A file in `dreamcast/src` replaces the file with the same path in `src`; the rest of `dreamcast/src` is new. Smaller
differences in shared files are in `#ifdef DREAMCAST`. The PlayStation build does not see any of it and stays identical
to the original.

| PlayStation | Dreamcast | files |
| --- | --- | --- |
| GPU, libgpu, VRAM | PowerVR: the drawing lists of the game are translated into polygons, the images into textures with palettes | `gfx.c`, `gfx_hd.c`, `hd_files.c` |
| pads, libetc | maple bus | `input.c` |
| vertical blank, timers, callbacks | PVR interrupt and a thread for the callback of the game | `timer.c` |
| SPU, hardware part of libsnd | AICA channels; the reverb is a program for its DSP. Sequencer and voice manager are the original code | `sound/` |
| XA tracks | streams, decoded by the SH-4 | `sound/xa_*.c` |
| MDEC, `.STR` movies | decoder for the SH-4, YUV textures | `movie/` |
| CD, libcd | GD-ROM through the file system of KallistiOS; a thread keeps the files of the stages in memory | `system/file.c`, `system/disc_cache.c` |
| memory card | VMU files with title and icon | `save/` |
| (nothing) | display of the VMU | `vmu_lcd.c` |
| start-up, memory | KallistiOS; the heap of the game is a block in its 16 MB | `main_dc.c` |
| (nothing) | code prepared before it is needed, only in emulators | `warmup.c` |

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
- Sprites are divided into parts of 16 x 16 texels where that saves work: parts without any color are not drawn, and
  those without transparent texels go into the opaque list.
- Textures are converted when they are used and again when the game writes something else to that place of its video
  memory. Changes of a palette only write the palette memory.
- The PVR may still draw a frame while the game prepares the next one. Textures and palettes that it does not read any
  more are changed at once; pages that change often have two places. Only otherwise the game waits for the PVR.
- `video_memory.c` gives out the video memory for textures, with starts at multiples of the size up to 32 KB. So no
  texture shares a page of 4 KB with the frame buffers. This matters for emulators that write each finished frame back
  into the video memory: they convert every texture again that has a part in a page that was written. For the same
  reason the PVR gets only the quarter with the packet of a page that changes often.
- Texture coordinates are not corrected for perspective, as on the PlayStation: the game has only flat polygons.
- Polygons narrower than 1.5 pixels of the game, like walls seen almost from the side, become rectangles of exactly the
  pixels that the original draws, or nothing if it draws none. With the finer steps they would be lines without gaps.

### Pictures in double resolution

`tools/enhance.py` makes the pictures of the game two times larger, so that they fit the 640x480 of the output. The files
of your disc stay as they are; the results are two more files on the new disc, `HD.IDX` and `HD.DAT`.

- `tools/enhance_list.txt` says for each picture how it is made: drawings with the network of
  [waifu2x](https://github.com/nagadomi/waifu2x) (2x, no noise reduction), letters, wall edges and very small sprites with
  a scaler that only moves texels along slanted edges. Pictures that do not gain stay as they are.
- Every result has the palette of its original and uses only its colors, so fading, blending and the rotating colors of
  the conveyor belts work as before. Transparent places have a hard edge like the original.
- A picture is enlarged as a whole and cut into the parts that the game uploads afterwards. Patterns are enlarged with
  their repetition around them and still fit together.
- `python3 tools/enhance.py ../build/dc/files ../build/dc/hd --tool ../build/dc/hdtool --check --sheet DIR` looks up every
  picture in the finished files and writes PNG files with original and result side by side. `../build/dc/hd/report.txt`
  lists sizes and methods.

#### In the renderer

If the disc has `HD.IDX` and `HD.DAT`, pictures are shown with twice the width and height: each pixel of the output
has a texel of its own. Without these files everything works as described above.

- The game does not know about it. `LoadImage` calculates two hashes of the data that the game puts into its video
  memory and looks them up in the index (`hd_files.c`). A picture in double resolution has the same color numbers and
  uses the same palette, so color changes, blending and brightness work as before.
- A second copy of the video memory in double resolution holds these pictures (`gfx_hd.c`, 4 MB of main memory).
  Places without one are doubled when a polygon needs both.
- They become textures of 128 x 128 texels, cells of 64 x 64 texels of the game; only the parts of 16 x 16 that are
  drawn are converted. Polygons are cut at the borders of the cells. A cell needs 8, 16 or 32 KB with 4 bits, 8 bits
  and colors.
- One palette of 256 colors, that of the background, is in the palette memory of the PVR even if nothing is blended.
  That halves the largest picture.
- The files are divided into groups of pictures that are loaded together, packed with LZ4. A group is read when the
  first of its pictures is wanted, which is while the game loads its own files. The groups used last stay in memory,
  packed (2 MB), and are unpacked again when they are wanted (1.4 MB for the current ones). Both blocks have a fixed
  size, so that the groups do not break the free memory into small pieces. Those of the player are always unpacked:
  they are the only ones that are uploaded during play, and nothing is read then.
- A group that cannot be read is replaced by the normal pictures until the next stage or menu.
- The digits of the display and the numbers on the panels of the practice mode are put together by the program. The
  versions of `hud_digits.c` and `practice_select.c` here do that in double resolution, too (`GfxHdCopy`,
  `GfxHdBitmap`).

### Timing

The game runs once per vertical blank (60 Hz), as the original does. A 50 Hz television mode is not used.

The callback of the game runs in a thread that the main thread never interrupts, not even at a timer tick of the
scheduler.

While the game loads or shows a movie, the last frame is drawn again in each vertical blank without a new one. Some
emulators run faster than the clock while nothing is drawn.

### Code that runs for the first time

Emulators translate a block of SH-4 code when it is executed for the first time, about 0.15 ms each. The first throw of
the line in a stage has 280 new blocks, the first note of the music as many: that repeated pictures exactly when the
player did something. `warmup.c` lets the emulator do this work before: 6000 blocks at the black screen before the logo
movie (0.5 to 1 s), 11500 more during the movie and the title, 24 in each vertical blank (8 while a stage is played).

- It does not call functions of the game. `tools/warmup.py` finds the blocks in the finished program, executes each one
  symbolically and chooses registers and memory contents with which it only touches a scratch buffer and variables that
  are saved before and restored after it. The result is the file `WARM.DAT`. Of the 17700 blocks of the game, 200 are
  left out, for example those that access the hardware.
- An interrupt ends the execution after exactly one block. All interrupts of the program are off for these 7 us.
- On a console nothing of this happens: the program compares the speed of memory with and without cache first.
- `WARM.DAT` has a checksum of the code of the game. With the file of another program nothing is prepared.

### Loading

During the logo movie and the title screen a thread reads files that are needed often into memory: about 2 MB of them, and
with `HD=0` all stages, menus and songs (5 MB). The files stand on the disc in the order in which they are needed. The
instruments of the last song stay in the sound memory.

## Settings in Flycast

The port makes and draws a picture in each vertical blank and never skips one. Flycast has to show them all:

- Frame skipping has to be off (`Automatic Frame Skipping` or `Auto Skip Frame`, and `Frame Skipping`).
- In the RetroArch core, `Vblank Pacing` has to be off (the default) if `Full Framebuffer Emulation` and
  `Threaded Rendering` are both on. With it Flycast throws away most of the pictures, and the screen stutters or
  seems to stand still.
- Screens with more than 60 Hz: set the display to 60 Hz for the game, with `VSync` on. Flycast shows each picture for a
  whole number of refreshes (refresh rate / 60, rounded down). At 144 Hz that is 2, which is too fast for the game; then
  the sound sets the pace, in blocks of 23 ms (SDL sound). In a simulated 72 Hz display (144 / 2) every fifth picture
  stood twice as long as the others.
- Full framebuffer emulation is not needed by the port and costs time on the host. Without it and with `Delay Frame
  Swapping` on (the default), Flycast shows a picture at the switch of the address, and once more if its drawing ends
  only after that: then a game with a picture in each blank falls to 30 Hz, and the sound breaks up. `GfxBlankBegin`
  prevents this with the address register of the next drawing. Measured at a simulated 60 Hz display: 60 new pictures
  in each second of 100 s with and without framebuffer emulation, and no gap in the sound after the start.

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
- VMU display: in 7000 frames of play with random buttons, deaths, extra lives, exits and game overs it always had the
  numbers of the game, one vertical blank later at most. The buttons arrived in the same frames as without the display.
- Preparation of the code (`warmup.c`): a checksum of the whole main memory before and after each 64 blocks was equal for
  all blocks. New blocks in one frame of play: at most 19 in the demos (217 without it), 31 in the first of the 53 stages
  one after the other (217) and 3 in the later ones (50), 10 in 5 minutes with random buttons.
- Read errors of the drive, put in by a changed emulator, are repeated without a visible effect.
- An emulator with caches, address errors and noise in the memory at the start gave the same results for the demos
  (commit 9427d5e).

Load, measured in Flycast with `PROFILE=1`:

- Game and renderer together take about 2 ms of the 16.7 ms of a frame on average. The first frame of a stage takes
  longer, because all its textures are converted (11 ms in stage 0).
- Video memory for textures is full after some stages. Then the texture that was not used for the longest time makes room;
  in all 53 stages together this happened about 90 times.
- With pictures in double resolution, a frame of the demos takes 1.9 to 2.6 ms to prepare on average, depending on the
  stage, and at most 6.7 ms during play. In other stages the average is up to 4.6 ms. The first frame of a stage takes 22
  to 40 ms, more than a vertical blank, and so does the first one of a full picture (38 ms). At least 1.2 MB of main
  memory stay free.
- In double resolution, pictures that are only doubled were compared with the normal ones: of 53 stages 16 were equal, in
  the others 1 to 23 pixels were different, where a sample lies exactly between two texels.

**Not tested on a real Dreamcast.** Emulators do not model the bus, the speed of the PVR and the drive exactly. The work
of the PVR was calculated from the polygons of each frame and the numbers in its documentation: up to 8 ms in the demos,
and 15 ms in the staff roll, the most of all, because the fading of the whole screen needs three passes. Also untested
are discs burned from `umihara.cdi` and real VMUs.

## Differences from the original

- The picture index of the ranking can be one too high in the original, which then hangs; here picture 0 is shown.
- The original counts the blocks of a replay too low in the list for saving; here it shows the blocks of the VMU.
- The free blocks of the memory card have three digits, because a VMU has 200.
- Stages load faster. With a simulated drive (0.8 to 1.8 MB/s, seeks of 75 to 150 ms) 53 changes from the title to a stage
  took 59 vertical blanks on average, and 18 with `HD=0`; without files in memory the latter was 75. A console was not
  measured.
- Triangle, a second jump button, has no button of its own.
