#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libpress.h"
#include "psyq/stdio.h"
#include "game/input.h"
#include "game/movie.h"

int gLogoMovieDone;

int gLogoMovieRingBuffer;
int gLogoMovieVlcBuffer0;
int gLogoMovieVlcBuffer1;
int gLogoMovieImageBuffer0;
int gLogoMovieImageBuffer1;
int gLogoMovieWidth;
int gLogoMovieHeight;

int LogoMoviePlay(void) {
    DISPENV disp;
    DRAWENV draw;
    int fp[6];
    int buf0[0x4000];
    int buf1[0xA000];
    int buf2[0xA000];
    int buf3[0x780];
    int buf4[0x780];
    RECT rect;
    LogoMovieDecoder *s;
    short y;
    short i;

    gLogoMovieRingBuffer = (int)buf0;
    gLogoMovieVlcBuffer0 = (int)buf1;
    gLogoMovieVlcBuffer1 = (int)buf2;
    gLogoMovieImageBuffer0 = (int)buf3;
    gLogoMovieImageBuffer1 = (int)buf4;
    while (CdSearchFile(fp, "\\XING119.STR;1") == 0) {
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = 320;
    rect.h = 480;
    ClearImage(&rect, 0, 0, 0);
    LogoMovieInitDecoder(&gLogoMovieDecoder, 0x40, 0x14, 0x40, 0x104);
    LogoMovieInitStream(fp, LogoMovieDecodeCallback);
    LogoMovieDecodeVlc(&gLogoMovieDecoder);
    s = &gLogoMovieDecoder;
    gLogoMovieDone = 0;
    do {
        DecDCTin(*(s->vlcBuffers + s->vlcIndex), 2);
        DecDCTout(*(s->imageBuffers + s->imageIndex), s->slice.w * s->slice.h / 2);
        LogoMovieDecodeVlc(s);
        LogoMovieWaitFrame(s, 0);
        VSync(0);
        y = (s->rectIndex == 0);
        y *= 240;
        SetDefDispEnv(&disp, 0, y, 320, 240);
        SetDefDrawEnv(&draw, 0, y, 320, 240);
        draw.isbg = 0;
        PutDispEnv(&disp);
        PutDrawEnv(&draw);
        SetDispMask(1);
    } while (gLogoMovieDone != 1);
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(9, 0, 0);
    if (gLogoMovieDone == 0) {
        ResetGraph(0);
        VSync(10);
        return 0;
    }
    for (i = 0; i < 60; i++) {
        VSync(0);
        if (((unsigned int)gPadRaw) & 0x800) {
            return 0;
        }
    }
    return 1;
}

void LogoMovieDecodeCallback(void) {
    RECT snap_rect;
    int id;

    id = gLogoMovieDecoder.imageIndex;
    snap_rect = gLogoMovieDecoder.slice;
    gLogoMovieDecoder.imageIndex = gLogoMovieDecoder.imageIndex ? 0 : 1;
    gLogoMovieDecoder.slice.x += gLogoMovieDecoder.slice.w;
    if (gLogoMovieDecoder.slice.x < gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].x + gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].w) {
        DecDCTout(gLogoMovieDecoder.imageBuffers[gLogoMovieDecoder.imageIndex], gLogoMovieDecoder.slice.w * gLogoMovieDecoder.slice.h / 2);
    } else {
        gLogoMovieDecoder.isDone = 1;
        gLogoMovieDecoder.rectIndex = gLogoMovieDecoder.rectIndex ? 0 : 1;
        gLogoMovieDecoder.slice.x = gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].x;
        gLogoMovieDecoder.slice.y = gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].y;
    }
    LoadImage(&snap_rect, gLogoMovieDecoder.imageBuffers[id]);
}

int LogoMovieReadFrame(LogoMovieDecoder *dec) {
    int addr;
    StHEADER *sector;
    int cnt = 0x800000;
    RECT rect;

    while (StGetNext(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (((unsigned int)sector->frameCount) >= 0x2D) {
        gLogoMovieDone = 1;
    }
    if (gLogoMovieWidth != sector->width || gLogoMovieHeight != sector->height) {
        rect.x = 0;
        rect.y = 8;
        rect.w = 320;
        rect.h = 224;
        ClearImage(&rect, 0xFF, 0xFF, 0xFF);
        rect.x = 0;
        rect.y = 248;
        rect.w = 320;
        rect.h = 224;
        ClearImage(&rect, 0xFF, 0xFF, 0xFF);
        gLogoMovieWidth = sector->width;
        gLogoMovieHeight = sector->height;
    }
    dec->rects[0].w = dec->rects[1].w = gLogoMovieWidth;
    dec->rects[0].h = dec->rects[1].h = gLogoMovieHeight;
    dec->slice.h = gLogoMovieHeight;
    return addr;
}

void LogoMovieInitDecoder(LogoMovieDecoder *s, short a1, short a2, short a3, short a4) {
    s->vlcIndex = 0;
    s->imageIndex = 0;
    s->rects[0].x = a1;
    s->rects[0].y = a2;
    s->rects[1].x = a3;
    s->rectIndex = 0;
    s->slice.x = a1;
    s->slice.y = a2;
    s->slice.w = 0x10;
    s->isDone = 0;
    s->vlcBuffers[0] = gLogoMovieVlcBuffer0;
    s->vlcBuffers[1] = gLogoMovieVlcBuffer1;
    s->imageBuffers[0] = gLogoMovieImageBuffer0;
    s->imageBuffers[1] = gLogoMovieImageBuffer1;
    s->rects[1].y = a4;
}

void LogoMovieInitStream(int arg0, int arg1) {
    gLogoMovieHeight = 0;
    gLogoMovieWidth = 0;
    DecDCTReset(0);
    DecDCToutCallback(arg1);
    StSetRing(gLogoMovieRingBuffer, 0x20);
    StSetStream(0, 1, -1, 0, 0);
    LogoMovieStartRead(arg0);
}

void LogoMovieDecodeVlc(LogoMovieDecoder *s) {
    int i = 0x800000;
    int r;

    while ((r = LogoMovieReadFrame(s)) == 0) {
        if (--i == 0) {
            return;
        }
    }
    s->vlcIndex = s->vlcIndex == 0;
    DecDCTvlc(r, s->vlcBuffers[s->vlcIndex]);
    StFreeRing(r);
}

void LogoMovieWaitFrame(LogoMovieDecoder *dec) {
    volatile int cnt = 0x800000;

    while (dec->isDone == 0) {
        if (--cnt == 0) {
            printf("time out in decoding !\n");
            dec->isDone = 1;
            dec->rectIndex = dec->rectIndex == 0;
            dec->slice.x = dec->rects[dec->rectIndex].x;
            dec->slice.y = dec->rects[dec->rectIndex].y;
        }
    }
    dec->isDone = 0;
}

void LogoMovieStartRead(int arg0) {
    do {
        while (CdControl(2, arg0, 0) == 0) {
        }
    } while (CdRead2(0x1C0) == 0);
}
