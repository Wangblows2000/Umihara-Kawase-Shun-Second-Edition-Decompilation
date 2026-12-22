#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/movie.h"
#include "game/practice.h"
#include "game/ranking.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/title.h"
#include "game/util.h"

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short gDisplayBufferIndex;           /* current display buffer index */
short gFlipEnabled;           /* display enable flag */
unsigned int gPadRaw;    /* pad state */
short gDrawBufferIndex;           /* current OT index */

/* PsyQ libgpu primitives */

/* Player object (instance: gPlayer) */

/* VSync callback: flip display/draw buffers, kick OT, sample pad */
void VSyncHandler(void)
{
    if (gFlipEnabled) {
        PutDispEnv(&gDispEnvs[gDisplayBufferIndex]);
        gDisplayBufferIndex = !gDisplayBufferIndex;
        PutDrawEnv(&gDrawEnvs[gDisplayBufferIndex]);
        DrawOTag(&gOrderingTables[gDrawBufferIndex]);
    }
    gPadRaw = PadRead(0);
    if (gPadRaw & 0x10) {
        gPadRaw |= 0x40;
    }
    if (gPadRaw & 0x20) {
        gPadRaw |= 0x80;
    }
    gPadRaw &= ~0x30;
    SoundTick();
}

/* main loop. The attract loop is an inner for(;;) left with break: its
 * NOTE_INSN_LOOP_END stops cse-follow-jumps into the switch block, so the
 * switch keeps ret (s0) and the first test reads v0. `(short)ret == 0` is
 * folded to a zero-extend compare (andi); `(ret << 16) == 0` gives sll 16.
 * Found: `unsigned short ret` fixes the ret = v0 copy order in cases 1/2
 * (an int ret is copied before a0 = 0); `ot = gOrderingTables` just before the
 * loop with the first OT calls on gOrderingTables gives the s0 base + s3 copy. */
void main(void) {
    RECT r;
    short i;
    unsigned short ret;
    OTBUF *ot;

    _96_remove();
    _96_init();
    PadInit(0);
    ResetGraph(0);
    SetGraphDebug(0);
    HeapInit();
    FileSystemInit();
    CardInit();
    ReplayInit();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDisplayBufferIndex = 0;
    gDrawBufferIndex = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    gMusicReverbDelay = 0;
    gFlipEnabled = 0;
    VSyncCallback(VSyncHandler);
    LogoMoviePlay();
    i = 0;
    r.x = 0;
    r.y = 0;
    r.w = 0x400;
    r.h = 0x200;
    ClearImage(&r, 0, 0, 0);
    VSync(0);
    FontLoad();
    RankingInitDefaults();
    CardLoadSystem();
    SoundInit();
    MusicPlay(-1);
    SoundStopAllSe();
    ot = gOrderingTables;
    for (;;) {
        for (;;) {
            SetDispMask(0);
            ScreenClear();
            ret = TitleRun(0);
            if ((short)ret >= 0) {
                break;
            }
            SetDispMask(0);
            ret = StageLoop(i);
            if (++i >= 4) {
                i = 0;
            }
            if ((ret << 16) == 0) {
                RankingShow();
            }
        }
        SetDispMask(0);
        switch ((short)ret) {
        case 0:
            StageLoop(-1);
            break;
        case 1:
            do {
                ScreenClear();
                ClearOTag(&ot[0], 0x50);
                ClearOTag(&ot[1], 0x50);
                ReplayMenuInitScreen((RandomNext() & 0xFF) * 5 / 256);
                ret = MenuRunMode(0, ReplayMenuDrawBackground);
                SetDispMask(0);
                gFlipEnabled = 1;
                VSync(0);
                gFlipEnabled = 0;
                if ((short)ret != 1) {
                    break;
                }
                StageLoop(0x2000);
            } while (1);
            break;
        case 2:
            ret = 0;
            for (;;) {
                ScreenClear();
                ret = PracticeSelectRun((short)ret);
                SetDispMask(0);
                if ((short)ret < 0) {
                    break;
                }
                StageLoop((short)(ret + 0x1000));
                ret = 1;
            }
            break;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/main/main", sStaffRollFileName);

INCLUDE_RODATA("asm/nonmatchings/main/main", sGameOverFileName);

