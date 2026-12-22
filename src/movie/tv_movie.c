#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libpress.h"
#include "psyq/stdio.h"
#include "game/main.h"
#include "game/movie.h"
#include "game/ranking.h"

/* MDEC movie playback (PsyQ "movie" sample derived) */

short gFlipEnabled;
RECT gTvMovieSliceRect;
u_long *gTvMovieRingBuffer;
u_long *gTvMovieVlcBuffer0;
u_long *gTvMovieVlcBuffer1;
unsigned short *gTvMovieImageBuffer0;
unsigned short *gTvMovieImageBuffer1;
int gTvMovieWidth;
int gTvMovieHeight;
int gTvMovieDone;

int TvMoviePlay(void) {
    CdlFILE file;
    RECT rect;
    TvMovieDecoder *dec;

    while (!CdSearchFile(&file, "\\TV.STR;1"));
    rect.x = 0x200;
    rect.y = 0x100;
    rect.w = 0x10;
    rect.h = 0x100;
    ClearImage(&rect, 0, 0, 0);
    TvMovieInitDecoder(&gTvMovieDecoder, 0x200, 0x100, 0x40);
    TvMovieInitStream(&file.pos, TvMovieDecodeCallback);
    TvMovieDecodeVlc(&gTvMovieDecoder);
    gTvMovieDone = 0;
    SetDispMask(1);
    dec = &gTvMovieDecoder;
loop:
    DecDCTin(*(dec->vlcIndex + dec->vlcBuffers), 2);
    DecDCTout(*(dec->imageIndex + dec->imageBuffers), dec->slice.w * dec->slice.h / 2);
    TvMovieDecodeVlc(dec);
    TvMovieWaitFrame(dec, 0);
    VSync(0);
    if (gNameEntryDone == 0 && gTvMovieDone != 1) {
        goto loop;
    }
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(9, 0, 0);
    if (!gTvMovieDone) {
        gFlipEnabled = 0;
        DrawSync(0);
        SetDispMask(0);
        VSync(4);
        return 0;
    }
    DrawSync(0);
    VSync(4);
    return 1;
}

void TvMovieDecodeCallback(void) {
    int id;

    id = gTvMovieDecoder.imageIndex;
    gTvMovieSliceRect = gTvMovieDecoder.slice;
    gTvMovieDecoder.imageIndex = gTvMovieDecoder.imageIndex == 0;
    gTvMovieDecoder.slice.x += gTvMovieDecoder.slice.w;
    if (gTvMovieDecoder.slice.x < gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].x + gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].w) {
        DecDCTout(gTvMovieDecoder.imageBuffers[gTvMovieDecoder.imageIndex],
                      gTvMovieDecoder.slice.w * gTvMovieDecoder.slice.h / 2);
    } else {
        gTvMovieDecoder.isDone = 1;
        gTvMovieDecoder.rectIndex = (gTvMovieDecoder.rectIndex + 1) & 3;
        gTvMovieDecoder.slice.x = gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].x;
        gTvMovieDecoder.slice.y = gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].y;
    }
    LoadImage(&gTvMovieSliceRect, gTvMovieDecoder.imageBuffers[id]);
}

void TvMovieInitDecoder(TvMovieDecoder *dec, int x, int y, int step) {
    short i;

    dec->vlcBuffers[0] = gTvMovieVlcBuffer0;
    dec->vlcBuffers[1] = gTvMovieVlcBuffer1;
    dec->vlcIndex = 0;
    dec->imageBuffers[0] = gTvMovieImageBuffer0;
    dec->imageBuffers[1] = gTvMovieImageBuffer1;
    dec->imageIndex = 0;
    for (i = 0; i < 4; i++) {
        dec->rects[i].x = x;
        dec->rects[i].y = y + i * step;
    }
    dec->rectIndex = 0;
    dec->slice.x = x;
    dec->slice.y = y;
    dec->slice.w = 16;
    dec->isDone = 0;
}

void TvMovieInitStream(CdlLOC *loc, void (*cb)(void)) {
    gTvMovieHeight = 0;
    gTvMovieWidth = 0;
    DecDCTReset(0);
    DecDCToutCallback(cb);
    StSetRing(gTvMovieRingBuffer, 0x20);
    StSetStream(0, 1, -1, 0, 0);
    TvMovieStartRead(loc);
}

void TvMovieDecodeVlc(TvMovieDecoder *dec) {
    int cnt = 0x800000;
    unsigned long *next;

    while ((next = TvMovieReadFrame(dec)) == 0) {
        if (--cnt == 0) {
            return;
        }
    }
    dec->vlcIndex = dec->vlcIndex == 0;
    DecDCTvlc(next, dec->vlcBuffers[dec->vlcIndex]);
    StFreeRing(next);
}

void TvMovieWaitFrame(TvMovieDecoder *dec, int mode) {
    volatile int cnt = 0x800000;

    while (dec->isDone == 0) {
        if (--cnt == 0) {
            printf("time out in decoding !\n");
            dec->isDone = 1;
            dec->rectIndex = (dec->rectIndex + 1) & 3;
            dec->slice.x = dec->rects[dec->rectIndex].x;
            dec->slice.y = dec->rects[dec->rectIndex].y;
        }
    }
    dec->isDone = 0;
}

unsigned long *TvMovieReadFrame(TvMovieDecoder *dec) {
    unsigned long *addr;
    StHEADER *sector;
    int cnt = 0x800000;

    while (StGetNext(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= 0xE03) {
        gTvMovieDone = 1;
    }
    if (gTvMovieWidth != sector->width || gTvMovieHeight != sector->height) {
        gTvMovieWidth = sector->width;
        gTvMovieHeight = sector->height;
    }
    dec->rects[0].w = dec->rects[1].w = gTvMovieWidth;
    dec->rects[0].h = dec->rects[1].h = gTvMovieHeight;
    dec->slice.h = gTvMovieHeight;
    return addr;
}

void TvMovieStartRead(CdlLOC *loc) {
    do {
        while (CdControl(2, loc, 0) == 0);
    } while (CdRead2(0x140) == 0);
}

void TvMovieEmptyStub(void) {
}
