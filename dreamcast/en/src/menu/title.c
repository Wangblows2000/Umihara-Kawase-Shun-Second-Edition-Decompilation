/* The title with one more line of text: "Umihara Kawase Shun" in the lettering of "second edition" above it, because
   the name of the game is only there in Japanese calligraphy. tools/localize.py adds the line to the strip at the lower
   edge of the picture (U3TITL.BIN, part 5). While the menu is open it is not shown, the menu needs its place.

   This is src/menu/title.c, with another place and size for the strip. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/sprite.h"

#define STRIP_VRAM_X 0x380
#define STRIP_VRAM_Y 0x1E0
#define STRIP_X 24
#define STRIP_Y 184
#define STRIP_V 224
#define STRIP_NEW_LINES 16 /* TITLE_NEW_LINES of the tool; above the original lines, on the screen and in VRAM */

static SPRT *sTitleStrip; /* of the present frame */

static void TitleSpriteInit(SPRT *sprt, short x, short y, u_char u, u_char v, short clut, short w, short h) {
    if (x == STRIP_X && y == STRIP_Y && v == STRIP_V) {
        y -= STRIP_NEW_LINES;
        v -= STRIP_NEW_LINES;
        h += STRIP_NEW_LINES;
        sTitleStrip = sprt;
    }
    SpriteInit(sprt, x, y, u, v, clut, w, h);
}

static void TitleTimLoadPacked(void *data, int clutX, int clutY, int x, int y) {
    if (x == STRIP_VRAM_X && y == STRIP_VRAM_Y) {
        y -= STRIP_NEW_LINES;
    }
    TimLoadPacked(data, clutX, clutY, x, y);
}

/* starts the box of the menu */
static void TitleSetTile(TILE *box) {
    setXY0(sTitleStrip, STRIP_X, STRIP_Y);
    setUV0(sTitleStrip, 0, STRIP_V);
    sTitleStrip->h -= STRIP_NEW_LINES;
    SetTile(box);
}

#undef SetTile
#define SetTile TitleSetTile
#define SpriteInit TitleSpriteInit
#define TimLoadPacked TitleTimLoadPacked
/* the original mixes signed and unsigned texts and palettes; its own files are compiled without warnings */
#pragma GCC diagnostic ignored "-Wpointer-sign"
#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"
#include "../../../../src/menu/title.c"
