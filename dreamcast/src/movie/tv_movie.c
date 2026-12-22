/* The movie TV.STR, a small television picture beside the name entry of the ending: Dreamcast version of
   src/movie/tv_movie.c. The main program decodes; the VBlank callback of tv_movie_screen.c draws, and only there the
   functions of the renderer are called. */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/main.h"
#include "game/movie.h"
#include "game/ranking.h"
#include "gfx_dc.h"
#include "movie_dc.h"
#include "str_decoder.h"
#include "str_stream.h"

#define TV_LAST_FRAME 0xE03
#define TV_SPEED 75 /* sectors per second */
#define TV_VOLUME 255
#define TV_NO_PICTURE (-1)

int gTvMovieDone;

/* A picture is not changed while the callback copies it: it is the last one of four that is complete. */
static u_char gTvMoviePictures[TV_PICTURES][TV_WIDTH * TV_HEIGHT * 2] __attribute__((aligned(32)));
static int gTvMovieCount; /* pictures decoded so far; not reset when the movie starts again */
static volatile int gTvMovieComplete = TV_NO_PICTURE; /* number of the last complete picture */
static int gTvMovieUploaded = TV_NO_PICTURE;          /* the one in the texture */

/* Plays the movie once. A picture is complete when the next one has arrived, as on the PS1; so the one with the number
   TV_LAST_FRAME only ends the movie. Returns 1 at its end, 0 when the name entry is finished before. */
int TvMoviePlay(void) {
    StrFrame frame;
    int isOpen;

    gTvMovieComplete = TV_NO_PICTURE; /* the background shows through until the first picture */
    StrDecoderInit();
    isOpen = StrOpen("/cd/TV.STR", TV_SPEED, TV_VOLUME);
    while (!isOpen && !gNameEntryDone) { /* the name can be entered without the disc */
        SetDispMask(1);
        VSync(0);
        isOpen = StrOpen("/cd/TV.STR", TV_SPEED, TV_VOLUME);
    }
    gTvMovieDone = isOpen && !StrReadFrame(&frame);
    SetDispMask(1);
    while (gNameEntryDone == 0 && gTvMovieDone != 1) {
        if (frame.width == TV_WIDTH && frame.height == TV_HEIGHT) {
            StrDecodePicture(frame.data, TV_WIDTH, TV_HEIGHT, gTvMoviePictures[gTvMovieCount & (TV_PICTURES - 1)]);
        }
        if (!StrReadFrame(&frame) || frame.number >= TV_LAST_FRAME) {
            gTvMovieDone = 1;
        }
        StrWaitFrame(&frame);
        gTvMovieComplete = gTvMovieCount++;
        VSync(0);
    }
    if (isOpen) {
        StrClose();
    }
    if (!gTvMovieDone) {
        gFlipEnabled = 0;
        DrawSync(0);
        GfxMovieEnd();
        SetDispMask(0);
        VSync(4);
        return 0;
    }
    DrawSync(0);
    VSync(4);
    return 1;
}

/* Puts the last complete picture into the texture. To be called before the frame is drawn: then the PVR has finished
   the one before it, and there is nothing to wait for. */
void TvMovieUploadPicture(void) {
    void *texture;
    int picture = gTvMovieComplete;

    if (picture == TV_NO_PICTURE || picture == gTvMovieUploaded) {
        return;
    }
    texture = GfxMovieTexture(TV_WIDTH, TV_HEIGHT);
    if (texture == 0) {
        return;
    }
    StrUploadPicture(texture, MOVIE_TEXTURE_WIDTH, gTvMoviePictures[picture & (TV_PICTURES - 1)], TV_WIDTH, TV_HEIGHT);
    GfxMovieFlip();
    gTvMovieUploaded = picture;
}

/* Adds the picture in the texture to an ordering table. */
void TvMovieAddPicture(u_long *ot, int x, int y) {
    if (gTvMovieComplete != TV_NO_PICTURE) {
        GfxMovieShowInList(ot, x, y, TV_WIDTH, TV_HEIGHT);
    }
}
