/* Program entry: start of the hardware and the libraries, the loop around the
   title screen, and the VSync handler that swaps the frame buffers. */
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
#ifdef DREAMCAST
#include "vmu_lcd.h"
#endif

#define REPLAY_MENU_PICTURES 5

/* Defined here: reached through $gp */
short gDisplayBufferIndex;
short gFlipEnabled;
u_int gPadRaw;
short gDrawBufferIndex;

/* VSync callback. When a frame is ready (gFlipEnabled) it swaps the frame
   buffers and starts the drawing of the new one. Then it reads the pad, with
   triangle counted as cross and circle as square, and runs the sound. */
void VSyncHandler(void) {
    if (gFlipEnabled) {
        PutDispEnv(&gDispEnvs[gDisplayBufferIndex]);
        gDisplayBufferIndex = !gDisplayBufferIndex;
        PutDrawEnv(&gDrawEnvs[gDisplayBufferIndex]);
        DrawOTag(gOrderingTables[gDrawBufferIndex].ot);
    }
    gPadRaw = PadRead(0);
    if (gPadRaw & PAD_TRIANGLE) {
        gPadRaw |= PAD_CANCEL;
    }
    if (gPadRaw & PAD_CIRCLE) {
        gPadRaw |= PAD_CONFIRM;
    }
    gPadRaw &= ~(PAD_TRIANGLE | PAD_CIRCLE);
    SoundTick();
}

/* Starts everything, plays the logo movie, then repeats for ever: title screen
   (with demos and the ranking while nobody plays) and the part of the game
   that was chosen there. */
void main(void) {
    RECT vram;
    short demo;
    u_short result; /* signed values; the code needs an unsigned variable */
    OTBUF *ot;

#ifndef DREAMCAST /* done by the start code there */
    _96_remove();
    _96_init();
    PadInit(0);
    ResetGraph(0);
    SetGraphDebug(0);
#endif
    HeapInit();
    FileSystemInit();
    CardInit();
    ReplayInit();
    ScreenSetup(SCREEN_WIDTH);
    gDisplayBufferIndex = 0;
    gDrawBufferIndex = 0;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    gMusicReverbDelay = 0;
    gFlipEnabled = 0;
    VSyncCallback(VSyncHandler);
    LogoMoviePlay();
    demo = 0;
    vram.x = 0;
    vram.y = 0;
    vram.w = 1024;
    vram.h = 512;
    ClearImage(&vram, 0, 0, 0);
    VSync(0);
    FontLoad();
    RankingInitDefaults();
    CardLoadSystem();
    SoundInit();
    MusicPlay(MUSIC_NONE);
    SoundStopAllSe();
    ot = gOrderingTables;
    for (;;) {
        for (;;) {
            SetDispMask(0);
            ScreenClear();
#ifdef DREAMCAST
            VmuLcdShowFish(0);
#endif
            result = TitleRun(0);
            if ((short)result >= 0) {
                break;
            }
            SetDispMask(0);
            result = StageLoop(STAGE_MODE_DEMO | demo);
            if (++demo >= DEMO_COUNT) {
                demo = 0;
            }
            if ((result << 16) == 0) { /* the demo played to the end of its stage */
                RankingShow();
            }
        }
        SetDispMask(0);
        switch ((short)result) {
        case TITLE_START:
            StageLoop(STAGE_MODE_NEW_GAME);
            break;
        case TITLE_REPLAY:
            do {
                ScreenClear();
#ifdef DREAMCAST
                VmuLcdShowFish(0);
#endif
                ClearOTag(ot[0].ot, OT_LENGTH);
                ClearOTag(ot[1].ot, OT_LENGTH);
                ReplayMenuInitScreen((RandomNext() & 0xFF) * REPLAY_MENU_PICTURES / 256);
                result = MenuRunMode(MENU_MODE_REPLAY, ReplayMenuDrawBackground);
                SetDispMask(0);
                gFlipEnabled = 1;
                VSync(0);
                gFlipEnabled = 0;
                if ((short)result != 1) {
                    break;
                }
                StageLoop(STAGE_MODE_REPLAY);
            } while (1);
            break;
        case TITLE_PRACTICE:
            result = 0;
            for (;;) {
                ScreenClear();
#ifdef DREAMCAST
                VmuLcdShowFish(0);
#endif
                result = PracticeSelectRun((short)result);
                SetDispMask(0);
                if ((short)result < 0) {
                    break;
                }
                StageLoop((short)(result + STAGE_MODE_PRACTICE));
                result = 1; /* the next selection keeps the path to this field */
            }
            break;
        }
    }
}

/* file names used by stage_loop.c */
const char sStaffRollFileName[] = "\\U3STAFF.BIN;1";
const char sGameOverFileName[16] = "\\U3GMOV.BIN;1";
