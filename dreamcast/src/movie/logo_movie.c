/* The logo movie XING119.STR at the start of the program: Dreamcast version of src/movie/logo_movie.c. The picture
   goes to a texture in front of a white screen instead of the frame buffers. */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/input.h"
#include "game/movie.h"
#include "gfx_dc.h"
#include "str_decoder.h"
#include "str_stream.h"

#define LOGO_X 64
#define LOGO_Y 20
#define LOGO_WIDTH 192
#define LOGO_HEIGHT 144
#define LOGO_LAST_FRAME 45
#define LOGO_HOLD_FRAMES 60 /* the last picture stays */
#define LOGO_SPEED 150      /* sectors per second */
#define LOGO_VOLUME 162     /* of 255: the CD sound has the volume 0x3FFF here, and 100 * 258 after SoundInit */

int gLogoMovieDone;

/* Plays the movie. A picture is shown when the next one has arrived, as on the PS1; so the one with the number
   LOGO_LAST_FRAME only ends the movie. Returns 1, or 0 when START was pressed at the end. */
int LogoMoviePlay(void) {
    u_char picture[LOGO_WIDTH * LOGO_HEIGHT * 2] __attribute__((aligned(32)));
    StrFrame frame;
    void *texture;
    int result = 1;
    int i;

    while (!StrOpen("/cd/XING119.STR", LOGO_SPEED, LOGO_VOLUME)) {
        VSync(0);
    }
    StrDecoderInit();
    GfxMovieBackground(0xFF, 0xFF, 0xFF);
    gLogoMovieDone = !StrReadFrame(&frame);
    while (!gLogoMovieDone) {
        if (frame.width == LOGO_WIDTH && frame.height == LOGO_HEIGHT) {
            StrDecodePicture(frame.data, LOGO_WIDTH, LOGO_HEIGHT, picture);
        }
        if (!StrReadFrame(&frame) || frame.number >= LOGO_LAST_FRAME) {
            gLogoMovieDone = 1;
        }
        StrWaitFrame(&frame);
        texture = GfxMovieTexture(LOGO_WIDTH, LOGO_HEIGHT);
        if (texture != 0) {
            StrUploadPicture(texture, MOVIE_TEXTURE_WIDTH, picture, LOGO_WIDTH, LOGO_HEIGHT);
            GfxMovieShow(LOGO_X, LOGO_Y, LOGO_WIDTH, LOGO_HEIGHT);
        }
        GfxMovieDrawFrame();
        VSync(0);
        SetDispMask(1);
    }
    StrClose();
    for (i = 0; i < LOGO_HOLD_FRAMES; i++) {
        VSync(0);
        if (gPadRaw & PAD_START) {
            result = 0;
            break;
        }
    }
    GfxMovieEnd();
    return result;
}
