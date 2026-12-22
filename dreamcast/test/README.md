# Test harness: PS1 original and Dreamcast port in emulators

`lrrun` is a small libretro frontend without a window. It runs a core as fast as it can, plays a script of inputs and
writes pictures, sound and traces of variables. `trace.py` finds the first difference between two traces.

- PS1: pcsx_rearmed with its built-in BIOS replacement, picture 320x240 by software. About 1500 frames/s.
- Dreamcast: Flycast with its built-in BIOS replacement (reios), OpenGL by software (llvmpipe), 640x480 VGA, per-pixel
  sorting, no threads. About 30-50 frames/s with a picture; use a timeout of 2 minutes for up to 3000 frames.

## Quick start

    cd dreamcast/test
    make                                              # builds lrrun (needs libegl-dev libgl-dev libpng-dev)
    export PS1_CORE=.../pcsx_rearmed_libretro.so PS1_DISC=.../game.cue DC_CORE=.../flycast_libretro.so
    ./make_ref.sh                                     # records the PS1 original into build/dc/ref
    export ELF=../../build/dc/umihara.elf             # the symbols
    ./dc.sh ../../build/dc/umihara.cdi -o out -s scripts/demos.txt   # Dreamcast; its console goes to standard output
    ./trace.py cmp ../../build/dc/ref/demos/demos.trc.gz out/demos.trc

`ps1.sh` and `dc.sh` load the symbols, the fields of `game.fields` and the condition `gFlipEnabled==1`; everything else
is passed to `lrrun`. Environment: `PS1_DISC`, `PS1_CORE`; `ELF`, `DC_DISC`, `DC_CORE`.

### Starting a Dreamcast program

| what | command |
| --- | --- |
| .elf, no disc | `./dc.sh game.elf ...` |
| .elf with a disc in the drive (`/cd`) | `./dc.sh game.elf -d disc.gdi ...` |
| disc image as on the console (IP.BIN, 1ST_READ.BIN) | `ELF=game.elf ./dc.sh disc.gdi ...` |

`./mkgdi.py DIR OUT --elf game.elf` makes `OUT/disc.gdi` (IP.BIN with makeip of KallistiOS). The first two ways start
faster. The .cdi of the port is used in the same way as the .gdi.

## lrrun

    lrrun [options] CORE.so CONTENT

| option | meaning |
| --- | --- |
| `-n FRAMES` | without a script: number of frames; with one: upper limit |
| `-s FILE`, `-e 'CMD;CMD'` | script |
| `-y FILE` | symbols: ELF, symbol_addrs.txt or nm output (the leading `_` of SH-4 names is removed) |
| `-o DIR` | output directory |
| `-f ADDR:LEN`, `-F FILE` | trace fields. A name from `-F` without a symbol is left out, one from `-f` is an error |
| `-w COND` | only frames where it holds go into the trace |
| `-t FILE`, `-a FILE` | trace / sound from the first frame |
| `-c FILE` | Dreamcast console into a file |
| `-d DISC` | disc in the drive when an .elf is started |
| `-m FILE` | PS1 memory card (128 KB raw), read at the start, written at the end |
| `-S DIR` | keeps the saves of the core (VMU); default: a new empty directory each run |
| `-O KEY=VALUE`, `-l` | core option / list of them |
| `-p FILE` | times and pictures of all frames, for `frames.py` |
| `-r` | real clock (default: 2000-01-01 12:00 + emulated time) |
| `-v`, `-vv`, `-vvv` | each script command / messages of the core |

Exit code: 0 ok, 2 wrong usage or error, 3 an `until` ran out (`timeout.png` shows the screen), 4 the core shut down.

### Script

One command per line or separated by `;`, `#` starts a comment. The run ends with the script.

    wait N                      at FRAME
    until COND [frames=3600]    waits; exit code 3 if it never holds
    try COND [frames]           the same, but goes on
    if COND COMMAND
    press BUTTONS [hold=4] [gap=4]
    pad BUTTONS | pad -         holds until the next pad; pad2: second controller
    poke REF VALUE|SYMBOL       pokefile ADDR FILE
    print REF                   log TEXT
    shot NAME                   shots NAME COUNT (consecutive frames, goes on at once)
    wav NAME | wav off          trace NAME | trace off
    dumpmem FILE ADDR:LEN       save NAME / load NAME (state)
    option KEY=VALUE            changes a core option, e.g. reicast_device_port1_slot2=VMU: inserts a VMU
    reset    quit    include FILE

- REF: `symbol[+offset][:s8|u8|s16|u16|s32|u32]`, default s16. Example `gPlayer+0x8:s32`.
- COND: `REF==1`, also `!= < <= > >=` and `&` (bit test), up to four joined by `||`. No spaces.
- Buttons joined by `+`: `up down left right start`; PS1 `cross square circle triangle l1 r1 l2 r2 select`;
  Dreamcast `a b x y lt rt`; sticks `lx=N ly=N`. The names are only names for the buttons of the emulator: a PS1 script
  with `square` or `select` does not press what the port uses for it. `scripts/dc` has those with other names.
- FILE of `pokefile` and `include` is relative to the script.
- Dreamcast addresses: RAM 0x8C000000 (16 MB), VRAM 0xA4000000 / 0xA5000000 (raw bytes), sound RAM 0xA0800000.
  Textures are in the VRAM, the finished picture is not (Flycast draws it on the host): use `shot`.

Scripts for the PS1 (`scripts/`): `to_title`, `title_menu`, `new_game` (lesson, intro, stage 0), `pause_menu`, `practice`,
`replay_menu`, `game_over` (with the name entry), `exit_picture`, `ending` (staff roll, movie, name entry), `demos`,
`music0`-`music3`. `demos` needs no buttons and works unchanged on both systems, `stages/stages.txt` presses only START.

Scripts for the texts of the English version (`scripts/dc/en/`): `title`, `dialogs` (every message box), `captions`
(pictures of the replay menu), `save` (a replay on the VMU, all steps), `practice` (system file), `names` (kana),
`exit_picture`.
To see the display of the VMU, let Flycast draw it into the picture: `-O reicast_vmu1_screen_display=enabled
-O reicast_vmu1_screen_size_mult=5x`. It is then in the upper left corner of the `shot`s, 240x160 pixels.

## Frame pacing

`-p FILE` writes the time and the picture of every frame, and `frames.py FILE.txt` sums it up: in a stage each vertical
blank must take exactly one step of the game and show a new picture. With the patched core the environment can slow down
the PVR: `RENDER_BASE` = microseconds of each render, `RENDER_ADD` = more for one render in `RENDER_EVERY`.

    RENDER_BASE=13000 RENDER_ADD=6000 RENDER_EVERY=13 ./dc.sh game.elf -o out -s scripts/demos.txt -p frames

`lrrun` switches off some options of the core that change the timing. Options as users have them:
`-O reicast_threaded_rendering=enabled -O reicast_vblank_pacing=disabled -O reicast_delay_frame_swapping=enabled`, and
`-O reicast_emulate_framebuffer=enabled` for the full framebuffer emulation.

Test with `reicast_vblank_pacing` enabled and disabled: `lrrun` enables it, the default of the core is disabled. Enabled
together with threaded rendering and framebuffer emulation, Flycast loses pictures when the host needs long to draw them:
its queue has four places, and the request to show a picture is dropped if the emulation is one picture ahead of the
drawing (`Renderer_if.cpp`). `frames.py` then counts 0 new pictures for most frames, although the game has made and drawn each one.

## Traces

A record is written at the vertical blank, only while the game waits for it (`gFlipEnabled==1`); then all variables belong
to the same game frame. The port must keep that variable and its meaning, else there is nothing to line up.

    ./trace.py info FILE                              segments (stage, game frames), frames without exactly one blank
    ./trace.py show FILE -s 1 -f 100:110 gPlayer.x 'gObjects[0].*'
    ./trace.py cmp REF NEW [-s REFSEG:NEWSEG] [-n N] [--only A,B] [--ignore A,B] [--loose] [--all] [--lines N]
    ./trace.py addr SYMBOLS NAME...

`cmp` lines up by stage, mode and gStageFrameCount. Exit code 1: a difference, a missing segment, missing game frames or
fields, or another length. What it does not do:

- Each game frame is compared once, at its first record. After the end of a stage gStageFrameCount stands still, so what
  happens there is in the trace, but not compared.
- Free objects, unused nodes of the line and gimmicks not in use are left out (`--all` compares them, too).
- Object.def is compared as an index, other pointers only as null / not null.
- `gFrameCpuTime`, `gFrameTotalTime`, `gFlipEnabled`, `gDrawBufferIndex` are not compared.
- The layouts come from include/game/{player,object,gimmick}.h with 4 byte pointers and little endian.

The game does not clear everything between stages. Play the same things in the same order as the reference (from the boot),
or use `--loose`, which leaves out about 260 values of that kind (the line and the camera ratios among them).

### More stages

`./mkstages.py stages` writes replays with made-up input for 53 stages and `stages/stages.txt`, which plays them through the
demo mode, about 900 game frames each. Left out are the entries without a real stage (10, 16, 17, 26, 57-63).
`--stages 0-3 --frames 300` for less.

### Long test

`./mkfuzz.py 1500 > scripts/fuzz.txt` writes a script of 25 minutes with random buttons for the Dreamcast.

## References of the PS1 original: `build/dc/ref`

Made by `./make_ref.sh [DIR]` (about 90 s).

| directory | content |
| --- | --- |
| `demos` | `demos.trc.gz`: the four attract demos (stages 0, 2, 18, 4 with 1102, 3924, 1370, 1128 game frames); a picture every 200 game frames, title, ranking; `sound.wav`: everything from the boot |
| `stages` | `stages.trc.gz`: the made-up replays; a picture of each stage at game frame 200 |
| `new_game`, `pause_menu`, `practice`, `replay_menu` | menus, lesson, intro |
| `game_over` | 24 consecutive frames of the picture, `game_over.wav` and `ranking_entry.wav` (XA), name entry |
| `exit_picture`, `ending` | exit picture, staff roll, movie, `ending.wav` |
| `music0`-`music3` | the four songs, 90 s each |

These files contain pictures, sound and data of the original: never add them to the repository.

A picture shows a game frame that is one or two frames older than the counter at that moment, and this may differ between the
systems. Compare moving pictures with `shots NAME 4`. The title has no music (silent in the original, too).

Checked: two complete recordings are identical byte for byte. The four demos are equal with the recompiler and the interpreter
of the core (`-O pcsx_rearmed_drc=disabled`). Every demo has exactly one vertical blank per game frame, so nothing is dropped
in this emulator. Its timing is not exact: that says nothing certain about a real console.

## Flycast

`flycast-build/flycast_libretro.so` is Flycast with `flycast.patch`: console, VRAM and sound RAM for the frontend, traces right
before the interrupt of the vertical blank, a disc together with an .elf. The unpatched core runs, but without these; its samples
are then taken after the interrupt. To build it again:

    git clone https://github.com/flyinghead/flycast flycast-src
    (cd flycast-src && git checkout ec8e714 && git submodule update --init --recursive)
    (cd flycast-src && patch -p2 < ../flycast.patch)
    cmake -G Ninja -S flycast-src -B flycast-build -DLIBRETRO=ON -DUSE_VULKAN=OFF -DUSE_OPENMP=OFF -DCMAKE_BUILD_TYPE=Release
    ninja -C flycast-build -j2

Flycast is not a Dreamcast: caches, store queues, bus and PVR speed are not exact. A frame rate measured here proves nothing
about the console, and missing cache flushes do not show.

## Things to know

- The original can hang in RankingShow: the picture index can be 6, but REG.BIN has only 6 pictures (0-5). The port takes picture 0 then. The real demos do not run into it; `stages.txt` skips the ranking with START.
- Stage 5 with `mkstages.py --seed 1` as it was first written ended in FatalError on the PS1. The cause is not known.
