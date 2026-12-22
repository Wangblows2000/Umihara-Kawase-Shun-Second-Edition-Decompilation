#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/input.h"
#include "game/main.h"
#include "game/movie.h"
#include "game/ranking.h"

u_long *gTvMovieRingBuffer;
u_long *gTvMovieVlcBuffer0;
u_long *gTvMovieVlcBuffer1;
u_short *gTvMovieImageBuffer0;
u_short *gTvMovieImageBuffer1;
short gTvMovieLastVSync;

short gDisplayBufferIndex;
short gFlipEnabled;
unsigned int gPadRaw;
short gDrawBufferIndex;

void TvMovieVSyncCallback(void) {
    if (gFlipEnabled) {
        PutDispEnv(&gDispEnvs[gDisplayBufferIndex]);
        gDisplayBufferIndex = !gDisplayBufferIndex;
        PutDrawEnv(&gDrawEnvs[gDisplayBufferIndex]);
        DrawOTag(&gOrderingTables[gDrawBufferIndex]);
        NameEntryDrawWithMovie();
    }
    gPadRaw = PadRead(0);
    if (gPadRaw & 0x10) {
        gPadRaw |= 0x40;
    }
    if (gPadRaw & 0x20) {
        gPadRaw |= 0x80;
    }
    gPadRaw &= ~0x30;
}

void NameEntryRunWithMovie(void) {
    char buf[0x13000];

    gTvMovieRingBuffer = buf;
    gTvMovieVlcBuffer0 = buf + 0x10000;
    gTvMovieVlcBuffer1 = buf + 0x11000;
    gTvMovieImageBuffer0 = buf + 0x12000;
    gTvMovieImageBuffer1 = buf + 0x12800;
    gFlipEnabled = 0;
    gTvMovieLastVSync = 0;
    VSyncCallback(TvMovieVSyncCallback);
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDisplayBufferIndex = 0;
    gDrawBufferIndex = 0;
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    gFlipEnabled = 1;
    while (TvMoviePlay()) {
    }
    gFlipEnabled = 0;
    VSyncCallback(VSyncHandler);
}

/* DECENV of the code_8003F9C0 movie player (four 64-line slices) */

/* Draws the 16x64 strip of the slice the other movie player just finished
 * (D_800B7340 is its DECENV.rectid; `* 64` keeps the int-wide load). */
void NameEntryDrawWithMovie(void) {
    short v = VSync(1);

    if (gTvMovieLastVSync != v) {
        gTvMovieLastVSync = v;
        gDrawBufferIndex = gDrawBufferIndex == 0;
        ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
        SetSprt(&gTvMovieSprites[gDrawBufferIndex]);
        SetShadeTex(&gTvMovieSprites[gDrawBufferIndex], 1);
        gTvMovieSprites[gDrawBufferIndex].x0 = 0x34;
        gTvMovieSprites[gDrawBufferIndex].y0 = 0x8A;
        gTvMovieSprites[gDrawBufferIndex].w = 0x10;
        gTvMovieSprites[gDrawBufferIndex].h = 0x40;
        gTvMovieSprites[gDrawBufferIndex].u0 = 0;
        gTvMovieSprites[gDrawBufferIndex].v0 = ((gTvMovieDecoder.rectIndex - 1) & 3) * 64;
        SetDrawMode(&gTvMovieDrawModes[gDrawBufferIndex], 0, 0, GetTPage(2, 0, 0x200, 0x100), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex], &gTvMovieSprites[gDrawBufferIndex]);
        AddPrim(&gOrderingTables[gDrawBufferIndex], &gTvMovieDrawModes[gDrawBufferIndex]);
        RankingUpdateDuringMovie();
    }
}
