/* Text and digits of the display: upload of changed glyphs, digits of the score. Dreamcast version of
   src/hud/hud_digits.c: the glyphs are copied in double resolution, too. */

#include "common.h"
#include "psyq/libgpu.h"
#include "game/hud.h"
#include "game/sprite.h"
#include "gfx_dc.h"

/* Compares a text with the glyphs that are in VRAM (shown), takes it over and uploads the changed part. pixels: buffer
   for the glyphs, rect: place of the first glyph (y and h set; x and w are changed). Glyphs are 10 pixels wide: an even
   number of them is sent, so that the part starts and ends on units of 4 pixels. */
void HudUpdateGlyphs(char *shown, char *text, short length, u_char *pixels, RECT *rect) {
    short i, j;
    short first, count;
    u_char *dest;
    u_char *src;
    short glyph;
    short odd, stride;

    first = -1;
    count = 0;
    for (i = 0; i < length; i++) {
        if (text[i] != shown[i]) {
            shown[i] = text[i];
            if (first < 0) {
                first = i;
            }
            count = i - first + 1;
        }
    }
    if (first < 0) {
        return;
    }
    odd = first & 1;
    first -= odd;
    count = (count + odd + 1) & ~1;
    stride = count * HUD_GLYPH_ROW_BYTES;
    for (i = 0; i < count; i++) {
        glyph = text[first + i];
        /* sum in int: the original adds the offset first */
        dest = (u_char *)(i * HUD_GLYPH_ROW_BYTES + (int)pixels);
        if (glyph >= 0) {
            src = gHudGlyphs[glyph];
            for (j = 0; j < HUD_GLYPH_HEIGHT; j++) {
                dest[0] = src[0];
                dest[1] = src[1];
                dest[2] = src[2];
                dest[3] = src[3];
                dest[4] = src[4];
                dest += stride;
                src += HUD_GLYPH_ROW_BYTES;
            }
        } else {
            for (j = 0; j < HUD_GLYPH_HEIGHT; j++) {
                dest[0] = dest[1] = dest[2] = dest[3] = dest[4] = 0;
                dest += stride;
            }
        }
    }
    rect->x += first * HUD_GLYPH_WIDTH / 4;
    rect->w = count * HUD_GLYPH_WIDTH / 4;
    LoadImage(rect, (u_long *)pixels);
    for (i = 0; i < count; i++) {
        glyph = text[first + i];
        if (glyph >= 0) { /* from its place in the font, see HudReadGlyph */
            u_char code = kHudGlyphCodes[glyph];

            GfxHdCopy(rect->x * 2 + i * HUD_GLYPH_ROW_BYTES, rect->y, FONT_X * 2 + (code & 0xF) * HUD_GLYPH_ROW_BYTES,
                      (code & 0xF0) >> 1, HUD_GLYPH_ROW_BYTES, HUD_GLYPH_HEIGHT, 4);
        }
    }
}

/* One digit: value of its place in the rest of the score; blank as long as all digits so far are 0. The two copies of
   the digit and the block for each of them are needed for matching. */
#define SCORE_DIGIT(index, placeValue)        \
    {                                         \
        int quotient = score / (placeValue);  \
        digit = quotient;                     \
        started |= quotient;                  \
        if (started) {                        \
            dest[index] = digit;              \
            score -= quotient * (placeValue); \
        } else {                              \
            dest[index] = HUD_GLYPH_BLANK;    \
        }                                     \
    }

/* Writes a score as 6 decimal digits, blanks for leading zeros; the last two digits are always written. */
void FormatScoreDigits(u_char *dest, int score) {
    short started;
    short digit;

    started = 0;
    SCORE_DIGIT(0, 100000)
    SCORE_DIGIT(1, 10000)
    SCORE_DIGIT(2, 1000)
    SCORE_DIGIT(3, 100)
    dest[4] = score / 10;
    score -= score / 10 * 10;
    dest[5] = score;
}
