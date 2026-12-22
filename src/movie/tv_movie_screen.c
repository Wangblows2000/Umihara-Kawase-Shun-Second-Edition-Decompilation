/* Name entry of the ranking after the ending, with the movie TV.STR playing in
   a small television picture. */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/input.h"
#include "game/main.h"
#include "game/movie.h"
#include "game/ranking.h"
#ifdef DREAMCAST
#include "movie_dc.h"
#endif

#define TV_SCREEN_X 52
#define TV_SCREEN_Y 138

/* Defined here: reached through $gp */
u_long *gTvMovieRingBuffer;
u_long *gTvMovieVlcBuffer0;
u_long *gTvMovieVlcBuffer1;
u_short *gTvMovieImageBuffer0;
u_short *gTvMovieImageBuffer1;
short gTvMovieLastVSync;
short gDisplayBufferIndex;
short gFlipEnabled;
u_int gPadRaw;
short gDrawBufferIndex;

/* VSync callback while the movie plays: VSyncHandler, but it also prepares the
   next frame, because the main program is busy with the movie, and leaves the
   sound out. */
void TvMovieVSyncCallback(void) {
    if (gFlipEnabled) {
#ifdef DREAMCAST
        TvMovieUploadPicture();
#endif
        PutDispEnv(&gDispEnvs[gDisplayBufferIndex]);
        gDisplayBufferIndex = !gDisplayBufferIndex;
        PutDrawEnv(&gDrawEnvs[gDisplayBufferIndex]);
        DrawOTag(gOrderingTables[gDrawBufferIndex].ot);
        NameEntryDrawWithMovie();
    }
    gPadRaw = PadRead(0);
    if (gPadRaw & PAD_TRIANGLE) {
        gPadRaw |= PAD_CANCEL;
    }
    if (gPadRaw & PAD_CIRCLE) {
        gPadRaw |= PAD_CONFIRM;
    }
    gPadRaw &= ~(PAD_TRIANGLE | PAD_CIRCLE);
}

/* Runs the name entry; the movie starts again until the entry is finished. */
void NameEntryRunWithMovie(void) {
#ifndef DREAMCAST
    char buf[0x13000];

    gTvMovieRingBuffer = (u_long *)buf;
    gTvMovieVlcBuffer0 = (u_long *)(buf + 0x10000);
    gTvMovieVlcBuffer1 = (u_long *)(buf + 0x11000);
    gTvMovieImageBuffer0 = (u_short *)(buf + 0x12000);
    gTvMovieImageBuffer1 = (u_short *)(buf + 0x12800);
#endif
    gFlipEnabled = 0;
    gTvMovieLastVSync = 0;
    VSyncCallback(TvMovieVSyncCallback);
    ScreenSetup(SCREEN_WIDTH);
    gDisplayBufferIndex = 0;
    gDrawBufferIndex = 0;
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    gFlipEnabled = 1;
    while (TvMoviePlay()) {
    }
    gFlipEnabled = 0;
    VSyncCallback(VSyncHandler);
}

/* Updates and draws one frame: the last complete picture of the movie and the
   name entry. */
void NameEntryDrawWithMovie(void) {
#ifdef DREAMCAST
    short time = VSync(-1); /* the scan line is the same in each call here */
#else
    short time = VSync(1);
#endif

    if (gTvMovieLastVSync != time) {
        gTvMovieLastVSync = time;
        gDrawBufferIndex = gDrawBufferIndex == 0;
        ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
#ifdef DREAMCAST
        TvMovieAddPicture(gOrderingTables[gDrawBufferIndex].ot, TV_SCREEN_X, TV_SCREEN_Y);
#else
        SetSprt(&gTvMovieSprites[gDrawBufferIndex]);
        SetShadeTex(&gTvMovieSprites[gDrawBufferIndex], 1);
        setXY0(&gTvMovieSprites[gDrawBufferIndex], TV_SCREEN_X, TV_SCREEN_Y);
        setWH(&gTvMovieSprites[gDrawBufferIndex], TV_WIDTH, TV_HEIGHT);
        gTvMovieSprites[gDrawBufferIndex].u0 = 0;
        gTvMovieSprites[gDrawBufferIndex].v0 = ((gTvMovieDecoder.rectIndex - 1) & (TV_PICTURES - 1)) * TV_HEIGHT;
        SetDrawMode(&gTvMovieDrawModes[gDrawBufferIndex], 0, 0, GetTPage(2, 0, TV_X, TV_Y), 0);
        AddPrim(gOrderingTables[gDrawBufferIndex].ot, &gTvMovieSprites[gDrawBufferIndex]);
        AddPrim(gOrderingTables[gDrawBufferIndex].ot, &gTvMovieDrawModes[gDrawBufferIndex]);
#endif
        RankingUpdateDuringMovie();
    }
}
