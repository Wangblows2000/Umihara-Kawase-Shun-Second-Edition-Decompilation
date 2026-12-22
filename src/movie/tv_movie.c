/* The movie TV.STR, a small television picture beside the name entry of the
   ending: the decoder of logo_movie.c with four pictures in VRAM. */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libpress.h"
#include "psyq/stdio.h"
#include "game/main.h"
#include "game/movie.h"
#include "game/ranking.h"

#define TV_LAST_FRAME 0xE03

/* Defined here: reached through $gp */
short gFlipEnabled;
RECT gTvMovieSliceRect;
u_long *gTvMovieRingBuffer;
u_long *gTvMovieVlcBuffer0;
u_long *gTvMovieVlcBuffer1;
u_short *gTvMovieImageBuffer0;
u_short *gTvMovieImageBuffer1;
int gTvMovieWidth;
int gTvMovieHeight;
int gTvMovieDone;

/* Plays the movie once. Returns 1 at its end, 0 when the name entry is finished before. */
int TvMoviePlay(void) {
    CdlFILE file;
    RECT rect;
    TvMovieDecoder *decoder;

    while (!CdSearchFile(&file, "\\TV.STR;1")) {
    }
    setRECT(&rect, TV_X, TV_Y, TV_WIDTH, TV_HEIGHT * TV_PICTURES);
    ClearImage(&rect, 0, 0, 0);
    TvMovieInitDecoder(&gTvMovieDecoder, TV_X, TV_Y, TV_HEIGHT);
    TvMovieInitStream(&file.pos, TvMovieDecodeCallback);
    TvMovieDecodeVlc(&gTvMovieDecoder);
    gTvMovieDone = 0;
    SetDispMask(1);
    decoder = &gTvMovieDecoder;
    do {
        /* sums instead of indices: the order of the operands is needed for the original code */
        DecDCTin(*(decoder->vlcIndex + decoder->vlcBuffers), 2);
        DecDCTout((u_long *)*(decoder->imageIndex + decoder->imageBuffers), decoder->slice.w * decoder->slice.h / 2);
        TvMovieDecodeVlc(decoder);
        TvMovieWaitFrame(decoder, 0);
        VSync(0);
    } while (gNameEntryDone == 0 && gTvMovieDone != 1);
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(CdlPause, 0, 0);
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

/* Called when the MDEC has finished a slice: starts the next one, or goes on to the next
   of the four places after the last one, and loads the slice into VRAM. */
void TvMovieDecodeCallback(void) {
    int finishedImage;

    finishedImage = gTvMovieDecoder.imageIndex;
    gTvMovieSliceRect = gTvMovieDecoder.slice;
    gTvMovieDecoder.imageIndex = gTvMovieDecoder.imageIndex == 0;
    gTvMovieDecoder.slice.x += gTvMovieDecoder.slice.w;
    if (gTvMovieDecoder.slice.x < gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].x
                                      + gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].w) {
        DecDCTout((u_long *)gTvMovieDecoder.imageBuffers[gTvMovieDecoder.imageIndex],
                  gTvMovieDecoder.slice.w * gTvMovieDecoder.slice.h / 2);
    } else {
        gTvMovieDecoder.isDone = 1;
        gTvMovieDecoder.rectIndex = (gTvMovieDecoder.rectIndex + 1) & (TV_PICTURES - 1);
        gTvMovieDecoder.slice.x = gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].x;
        gTvMovieDecoder.slice.y = gTvMovieDecoder.rects[gTvMovieDecoder.rectIndex].y;
    }
    LoadImage(&gTvMovieSliceRect, (u_long *)gTvMovieDecoder.imageBuffers[finishedImage]);
}

/* (x, y): place of the first picture; step: lines from one picture to the next */
void TvMovieInitDecoder(TvMovieDecoder *decoder, int x, int y, int step) {
    short i;

    decoder->vlcBuffers[0] = gTvMovieVlcBuffer0;
    decoder->vlcBuffers[1] = gTvMovieVlcBuffer1;
    decoder->vlcIndex = 0;
    decoder->imageBuffers[0] = gTvMovieImageBuffer0;
    decoder->imageBuffers[1] = gTvMovieImageBuffer1;
    decoder->imageIndex = 0;
    for (i = 0; i < TV_PICTURES; i++) {
        decoder->rects[i].x = x;
        decoder->rects[i].y = y + i * step;
    }
    decoder->rectIndex = 0;
    decoder->slice.x = x;
    decoder->slice.y = y;
    decoder->slice.w = MOVIE_SLICE_WIDTH;
    decoder->isDone = 0;
}

/* Prepares the MDEC and the ring buffer of the stream, then starts the CD. */
void TvMovieInitStream(CdlLOC *cdPos, void (*callback)(void)) {
    gTvMovieHeight = 0;
    gTvMovieWidth = 0;
    DecDCTReset(0);
    DecDCToutCallback(callback);
    StSetRing(gTvMovieRingBuffer, MOVIE_RING_SECTORS);
    StSetStream(0, 1, -1, 0, 0);
    TvMovieStartRead(cdPos);
}

/* Reads the next frame and decodes its variable-length code into the other buffer. */
void TvMovieDecodeVlc(TvMovieDecoder *decoder) {
    int tries = MOVIE_TIMEOUT;
    u_long *frame;

    while ((frame = TvMovieReadFrame(decoder)) == 0) {
        if (--tries == 0) {
            return;
        }
    }
    decoder->vlcIndex = decoder->vlcIndex == 0;
    DecDCTvlc(frame, decoder->vlcBuffers[decoder->vlcIndex]);
    StFreeRing(frame);
}

/* Waits until the picture is complete. After a timeout it goes on with the next one. */
void TvMovieWaitFrame(TvMovieDecoder *decoder, int unused) {
    volatile int tries = MOVIE_TIMEOUT;

    while (decoder->isDone == 0) {
        if (--tries == 0) {
            printf("time out in decoding !\n");
            decoder->isDone = 1;
            decoder->rectIndex = (decoder->rectIndex + 1) & (TV_PICTURES - 1);
            decoder->slice.x = decoder->rects[decoder->rectIndex].x;
            decoder->slice.y = decoder->rects[decoder->rectIndex].y;
        }
    }
    decoder->isDone = 0;
}

/* Takes the next frame from the stream and its size from the header. Returns the
   frame, 0 after a timeout. */
u_long *TvMovieReadFrame(TvMovieDecoder *decoder) {
    u_long *frame;
    StHEADER *header;
    int tries = MOVIE_TIMEOUT;

    while (StGetNext(&frame, (u_long **)&header)) {
        if (--tries == 0) {
            return 0;
        }
    }
    if (header->frameCount >= TV_LAST_FRAME) {
        gTvMovieDone = 1;
    }
    if (gTvMovieWidth != header->width || gTvMovieHeight != header->height) {
        gTvMovieWidth = header->width;
        gTvMovieHeight = header->height;
    }
    decoder->rects[0].w = decoder->rects[1].w = gTvMovieWidth;
    decoder->rects[0].h = decoder->rects[1].h = gTvMovieHeight;
    decoder->slice.h = gTvMovieHeight;
    return frame;
}

/* Starts the stream; repeats until the drive accepts it. */
void TvMovieStartRead(CdlLOC *cdPos) {
    do {
        while (CdControl(CdlSetloc, (u_char *)cdPos, 0) == 0) {
        }
    } while (CdRead2(CdlModeStream | CdlModeRT) == 0);
}

/* Never called. */
void TvMovieEmptyStub(void) {
}
