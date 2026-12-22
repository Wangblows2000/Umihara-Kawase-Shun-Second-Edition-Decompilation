/* The logo movie XING119.STR at the start of the program: 16-bit pictures from
   the MDEC, decoded into both frame buffers in turn. After the movie sample of
   the PsyQ library; tv_movie.c has a second version of it. */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libpress.h"
#include "psyq/stdio.h"
#include "game/input.h"
#include "game/main.h"
#include "game/movie.h"

#define LOGO_X 64
#define LOGO_Y 20
#define LOGO_LAST_FRAME 45
#define LOGO_HOLD_FRAMES 60 /* the last picture stays */

/* Defined here: reached through $gp */
int gLogoMovieDone;
u_long *gLogoMovieRingBuffer;
u_long *gLogoMovieVlcBuffer0;
u_long *gLogoMovieVlcBuffer1;
u_short *gLogoMovieImageBuffer0;
u_short *gLogoMovieImageBuffer1;
int gLogoMovieWidth;
int gLogoMovieHeight;

/* Plays the movie. Returns 1, or 0 when START was pressed at the end. */
int LogoMoviePlay(void) {
    DISPENV disp;
    DRAWENV draw;
    CdlFILE file;
    u_long ringBuffer[0x4000];
    u_long vlcBuffer0[0xA000];
    u_long vlcBuffer1[0xA000];
    u_long imageBuffer0[0x780];
    u_long imageBuffer1[0x780];
    RECT rect;
    LogoMovieDecoder *decoder;
    short y;
    short i;

    gLogoMovieRingBuffer = ringBuffer;
    gLogoMovieVlcBuffer0 = vlcBuffer0;
    gLogoMovieVlcBuffer1 = vlcBuffer1;
    gLogoMovieImageBuffer0 = (u_short *)imageBuffer0;
    gLogoMovieImageBuffer1 = (u_short *)imageBuffer1;
    while (CdSearchFile(&file, "\\XING119.STR;1") == 0) {
    }
    setRECT(&rect, 0, 0, SCREEN_WIDTH, DISPLAY_HEIGHT * 2);
    ClearImage(&rect, 0, 0, 0);
    LogoMovieInitDecoder(&gLogoMovieDecoder, LOGO_X, LOGO_Y, LOGO_X, DISPLAY_HEIGHT + LOGO_Y);
    LogoMovieInitStream(&file.pos, LogoMovieDecodeCallback);
    LogoMovieDecodeVlc(&gLogoMovieDecoder);
    decoder = &gLogoMovieDecoder;
    gLogoMovieDone = 0;
    do {
        /* sums instead of indices: the order of the operands is needed for the original code */
        DecDCTin(*(decoder->vlcBuffers + decoder->vlcIndex), 2);
        DecDCTout((u_long *)*(decoder->imageBuffers + decoder->imageIndex), decoder->slice.w * decoder->slice.h / 2);
        LogoMovieDecodeVlc(decoder);
        LogoMovieWaitFrame(decoder, 0);
        VSync(0);
        y = (decoder->rectIndex == 0); /* the picture that is complete */
        y *= DISPLAY_HEIGHT;
        SetDefDispEnv(&disp, 0, y, SCREEN_WIDTH, DISPLAY_HEIGHT);
        SetDefDrawEnv(&draw, 0, y, SCREEN_WIDTH, DISPLAY_HEIGHT);
        draw.isbg = 0;
        PutDispEnv(&disp);
        PutDrawEnv(&draw);
        SetDispMask(1);
    } while (gLogoMovieDone != 1);
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(CdlPause, 0, 0);
    if (gLogoMovieDone == 0) { /* never true after the loop */
        ResetGraph(0);
        VSync(10);
        return 0;
    }
    for (i = 0; i < LOGO_HOLD_FRAMES; i++) {
        VSync(0);
        if (gPadRaw & PAD_START) {
            return 0;
        }
    }
    return 1;
}

/* Called when the MDEC has finished a slice: starts the next one, or changes to
   the other frame buffer after the last one, and loads the slice into VRAM. */
void LogoMovieDecodeCallback(void) {
    RECT finishedSlice;
    int finishedImage;

    finishedImage = gLogoMovieDecoder.imageIndex;
    finishedSlice = gLogoMovieDecoder.slice;
    gLogoMovieDecoder.imageIndex = gLogoMovieDecoder.imageIndex ? 0 : 1;
    gLogoMovieDecoder.slice.x += gLogoMovieDecoder.slice.w;
    if (gLogoMovieDecoder.slice.x < gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].x
                                        + gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].w) {
        DecDCTout((u_long *)gLogoMovieDecoder.imageBuffers[gLogoMovieDecoder.imageIndex],
                  gLogoMovieDecoder.slice.w * gLogoMovieDecoder.slice.h / 2);
    } else {
        gLogoMovieDecoder.isDone = 1;
        gLogoMovieDecoder.rectIndex = gLogoMovieDecoder.rectIndex ? 0 : 1;
        gLogoMovieDecoder.slice.x = gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].x;
        gLogoMovieDecoder.slice.y = gLogoMovieDecoder.rects[gLogoMovieDecoder.rectIndex].y;
    }
    LoadImage(&finishedSlice, (u_long *)gLogoMovieDecoder.imageBuffers[finishedImage]);
}

/* Takes the next frame from the stream and its size from the header; the screen
   becomes white when the size changes. Returns the frame, 0 after a timeout. */
u_long *LogoMovieReadFrame(LogoMovieDecoder *decoder) {
    u_long *frame;
    StHEADER *header;
    int tries = MOVIE_TIMEOUT;
    RECT rect;

    while (StGetNext(&frame, (u_long **)&header)) {
        if (--tries == 0) {
            return 0;
        }
    }
    if (header->frameCount >= LOGO_LAST_FRAME) {
        gLogoMovieDone = 1;
    }
    if (gLogoMovieWidth != header->width || gLogoMovieHeight != header->height) {
        setRECT(&rect, 0, SCREEN_TOP, SCREEN_WIDTH, SCREEN_HEIGHT);
        ClearImage(&rect, 0xFF, 0xFF, 0xFF);
        setRECT(&rect, 0, DISPLAY_HEIGHT + SCREEN_TOP, SCREEN_WIDTH, SCREEN_HEIGHT);
        ClearImage(&rect, 0xFF, 0xFF, 0xFF);
        gLogoMovieWidth = header->width;
        gLogoMovieHeight = header->height;
    }
    decoder->rects[0].w = decoder->rects[1].w = gLogoMovieWidth;
    decoder->rects[0].h = decoder->rects[1].h = gLogoMovieHeight;
    decoder->slice.h = gLogoMovieHeight;
    return frame;
}

/* (x0, y0) and (x1, y1): places of the picture in the two frame buffers */
void LogoMovieInitDecoder(LogoMovieDecoder *decoder, short x0, short y0, short x1, short y1) {
    decoder->vlcIndex = 0;
    decoder->imageIndex = 0;
    decoder->rects[0].x = x0;
    decoder->rects[0].y = y0;
    decoder->rects[1].x = x1;
    decoder->rectIndex = 0;
    decoder->slice.x = x0;
    decoder->slice.y = y0;
    decoder->slice.w = MOVIE_SLICE_WIDTH;
    decoder->isDone = 0;
    decoder->vlcBuffers[0] = gLogoMovieVlcBuffer0;
    decoder->vlcBuffers[1] = gLogoMovieVlcBuffer1;
    decoder->imageBuffers[0] = gLogoMovieImageBuffer0;
    decoder->imageBuffers[1] = gLogoMovieImageBuffer1;
    decoder->rects[1].y = y1;
}

/* Prepares the MDEC and the ring buffer of the stream, then starts the CD. */
void LogoMovieInitStream(CdlLOC *cdPos, void (*callback)(void)) {
    gLogoMovieHeight = 0;
    gLogoMovieWidth = 0;
    DecDCTReset(0);
    DecDCToutCallback(callback);
    StSetRing(gLogoMovieRingBuffer, MOVIE_RING_SECTORS);
    StSetStream(0, 1, -1, 0, 0);
    LogoMovieStartRead(cdPos);
}

/* Reads the next frame and decodes its variable-length code into the other buffer. */
void LogoMovieDecodeVlc(LogoMovieDecoder *decoder) {
    int tries = MOVIE_TIMEOUT;
    u_long *frame;

    while ((frame = LogoMovieReadFrame(decoder)) == 0) {
        if (--tries == 0) {
            return;
        }
    }
    decoder->vlcIndex = decoder->vlcIndex == 0;
    DecDCTvlc(frame, decoder->vlcBuffers[decoder->vlcIndex]);
    StFreeRing(frame);
}

/* Waits until the picture is complete. After a timeout it goes on with the next one. */
void LogoMovieWaitFrame(LogoMovieDecoder *decoder) {
    volatile int tries = MOVIE_TIMEOUT;

    while (decoder->isDone == 0) {
        if (--tries == 0) {
            printf("time out in decoding !\n");
            decoder->isDone = 1;
            decoder->rectIndex = decoder->rectIndex == 0;
            decoder->slice.x = decoder->rects[decoder->rectIndex].x;
            decoder->slice.y = decoder->rects[decoder->rectIndex].y;
        }
    }
    decoder->isDone = 0;
}

/* Starts the stream; repeats until the drive accepts it. */
void LogoMovieStartRead(CdlLOC *cdPos) {
    do {
        while (CdControl(CdlSetloc, (u_char *)cdPos, 0) == 0) {
        }
    } while (CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT) == 0);
}
