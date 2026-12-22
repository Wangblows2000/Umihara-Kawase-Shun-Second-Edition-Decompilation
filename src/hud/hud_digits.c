#include "common.h"
#include "psyq/libgpu.h"
#include "game/hud.h"

/* Redraws the changed span of a text line: glyphs are 8 rows x 5 bytes */
void HudUpdateGlyphs(char *old, char *str, short len, unsigned char *buf, RECT *r)
{
    short i, j;
    short first, n;
    unsigned char *dst;
    unsigned char *src;
    short c;
    short odd, stride;

    first = -1;
    n = 0;
    for (i = 0; i < len; i++) {
        if (str[i] != old[i]) {
            old[i] = str[i];
            if (first < 0) {
                first = i;
            }
            n = i - first + 1;
        }
    }
    if (first < 0) {
        return;
    }
    odd = first & 1;
    first -= odd;
    n = (n + odd + 1) & ~1;
    stride = n * 5;
    for (i = 0; i < n; i++) {
        c = str[first + i];
        dst = (unsigned char *)(i * 5 + (int)buf);
        if (c >= 0) {
            src = gHudGlyphs[c];
            for (j = 0; j < 8; j++) {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst += stride;
                src += 5;
            }
        } else {
            for (j = 0; j < 8; j++) {
                dst[0] = dst[1] = dst[2] = dst[3] = dst[4] = 0;
                dst += stride;
            }
        }
    }
    r->x += first * 10 / 4;
    r->w = n * 10 / 4;
    LoadImage(r, buf);
}

/* Writes n as 6 decimal digits, leading zeros as 0xFF (blank).
 * Each digit needs its own block-scoped `d` to match the register allocation. */
#define DIGIT(i, k)                 \
    {                               \
        int d = n / (k);            \
        c = d;                      \
        z |= d;                     \
        if (z) {                    \
            buf[i] = c;             \
            n -= d * (k);           \
        } else {                    \
            buf[i] = 0xFF;          \
        }                           \
    }

void FormatScoreDigits(unsigned char *buf, int n)
{
    short z;
    short c;

    {
        int d = n / 100000;
        c = d;
        z = d;
        if (z) {
            buf[0] = c;
            n -= d * 100000;
        } else {
            buf[0] = 0xFF;
        }
    }
    DIGIT(1, 10000)
    DIGIT(2, 1000)
    DIGIT(3, 100)
    {
        int d = n / 10;
        buf[4] = d;
        n -= d * 10;
        buf[5] = n;
    }
}

#undef DIGIT
