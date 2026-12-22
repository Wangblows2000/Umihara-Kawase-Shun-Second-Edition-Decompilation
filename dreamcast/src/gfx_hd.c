/* Pictures in double resolution.

   gTexels (gfx.c) has the texture area as the game fills it. Here is a second one with
   twice the width and height. When the game puts a picture into the area, HdFilesFind
   looks whether the disc has it in double resolution, with the same color
   numbers and for the same palette; if so, it is copied to the same place here,
   and a bit for each texel tells the renderer that it is there. So nothing in the
   game has to know about it: other palettes and blending work as before. For pictures that the
   program puts together itself (digits), GfxHdCopy and the functions behind it do the same with the
   larger parts.

   The area is stored block by block (see gfx_hd.h), each with its rows one after the other, because the
   renderer reads one or a few blocks at a time. */
#include <malloc.h>
#include <string.h>

#include "gfx_dc.h"
#include "gfx_hd.h"
#include "hd_files.h"

/* a block: 4 texels of 16 bits become 4 times 2 of them in a row */
#define BLOCK_LINES (2 * BLOCK_HEIGHT)
typedef uint32_t Block[BLOCK_LINES][BLOCK_WIDTH];

static Block *gBlocks; /* NULL: no pictures in double resolution */
uint32_t gHdMasks[BLOCK_ROWS * BLOCK_COLUMNS][2];
uint32_t gBlockChanges[BLOCK_ROWS * BLOCK_COLUMNS];
static uint32_t gChangeCount;

int HdAreaInit(void) {
    if (!HdFilesInit()) {
        return 0;
    }
    gBlocks = memalign(32, BLOCK_ROWS * BLOCK_COLUMNS * sizeof(Block));
    return gBlocks != NULL;
}

/* ---- Changes ---- */

/* The bits of the rows top to bottom and columns left to right (all included) of a block. */
static inline void MaskMake(uint32_t *mask, int left, int right, int top, int bottom) {
    uint32_t row = (0xF >> (3 - right + left)) << left;
    uint32_t rows = row * 0x11111111;

    mask[0] = top < 8 ? rows << (top * 4) : 0;
    mask[1] = top < 8 ? rows : rows << ((top - 8) * 4);
    if (bottom < 7) {
        mask[0] &= (1u << ((bottom + 1) * 4)) - 1;
    }
    if (bottom < 8) {
        mask[1] = 0;
    } else if (bottom < 15) {
        mask[1] &= (1u << ((bottom - 7) * 4)) - 1;
    }
}

/* Puts texels in double resolution into the area, source: 2 * sourceW texels in a row. If source is NULL: marks the
   place as one without them. first to last: the rows in which the normal texels have changed, -1 without any. A block
   that stays as it is does not get a new number, so its textures need no conversion. All others get the same number: that
   is enough because no frame is built while the game is in LoadImage (it is only built when the game waits for it). */
static void AreaSet(int x, int y, int w, int h, int first, int last, const uint16_t *source, int sourceW) {
    int blockY, blockX;

    gChangeCount++;
    for (blockY = y / BLOCK_HEIGHT; blockY <= (y + h - 1) / BLOCK_HEIGHT; blockY++) {
        int top = y - blockY * BLOCK_HEIGHT;
        int bottom = top + h - 1;

        top = top < 0 ? 0 : top;
        bottom = bottom >= BLOCK_HEIGHT ? BLOCK_HEIGHT - 1 : bottom;
        for (blockX = x / BLOCK_WIDTH; blockX <= (x + w - 1) / BLOCK_WIDTH; blockX++) {
            int block = blockY * BLOCK_COLUMNS + blockX;
            int left = x - blockX * BLOCK_WIDTH;
            int right = left + w - 1;
            uint32_t mask[2], maskBefore[2];
            uint32_t different = first <= bottom + blockY * BLOCK_HEIGHT - y && last >= top + blockY * BLOCK_HEIGHT - y;

            left = left < 0 ? 0 : left;
            right = right >= BLOCK_WIDTH ? BLOCK_WIDTH - 1 : right;
            MaskMake(mask, left, right, top, bottom);
            maskBefore[0] = gHdMasks[block][0];
            maskBefore[1] = gHdMasks[block][1];
            if (source == NULL) {
                gHdMasks[block][0] &= ~mask[0];
                gHdMasks[block][1] &= ~mask[1];
            } else {
                const uint32_t *from = (const uint32_t *)source + (blockX * BLOCK_WIDTH + left - x)
                                       + (blockY * BLOCK_HEIGHT + top - y) * 2 * sourceW;
                uint32_t *to = &gBlocks[block][top * 2][left];
                int lines = (bottom - top + 1) * 2;
                int i;

                gHdMasks[block][0] |= mask[0];
                gHdMasks[block][1] |= mask[1];
                if (left == 0 && right == BLOCK_WIDTH - 1) {
                    for (; lines > 0; lines--) {
                        different |= (to[0] ^ from[0]) | (to[1] ^ from[1]) | (to[2] ^ from[2]) | (to[3] ^ from[3]);
                        to[0] = from[0];
                        to[1] = from[1];
                        to[2] = from[2];
                        to[3] = from[3];
                        to += BLOCK_WIDTH;
                        from += sourceW;
                    }
                } else {
                    for (; lines > 0; lines--) {
                        for (i = 0; i <= right - left; i++) {
                            different |= to[i] ^ from[i];
                            to[i] = from[i];
                        }
                        to += BLOCK_WIDTH;
                        from += sourceW;
                    }
                }
            }
            if (different || gHdMasks[block][0] != maskBefore[0] || gHdMasks[block][1] != maskBefore[1]) {
                gBlockChanges[block] = gChangeCount;
            }
        }
    }
}

void HdAreaChanged(int x, int y, int w, int h, int first, int last, const void *data, int dataW, int dataH) {
    AreaSet(x, y, w, h, first, last, data != NULL ? HdFilesFind(data, dataW, dataH) : NULL, dataW);
}

/* ---- Blocks for the conversion ---- */

/* The texels of a block, those without a picture in double resolution made by doubling. shift: log2 of the texels in
   16 bits. buffer: room for the block, which is not always used. */
static const uint32_t *BlockRead(int block, int shift, Block buffer) {
    const uint32_t *mask = gHdMasks[block];
    const uint16_t *normal = &gTexels[block / BLOCK_COLUMNS * BLOCK_HEIGHT][block % BLOCK_COLUMNS * BLOCK_WIDTH];
    uint32_t *to = buffer[0];
    int row, i;

    if ((mask[0] & mask[1]) == 0xFFFFFFFF) {
        return gBlocks[block][0];
    }
    for (row = 0; row < BLOCK_HEIGHT; row++, normal += AREA_WIDTH, to += 2 * BLOCK_WIDTH) {
        const uint32_t *from = gBlocks[block][row * 2];
        uint32_t bits = mask[row >> 3] >> ((row & 7) * 4);

        for (i = 0; i < BLOCK_WIDTH; i++) {
            if (bits >> i & 1) {
                to[i] = from[i];
                to[i + BLOCK_WIDTH] = from[i + BLOCK_WIDTH];
            } else {
                uint32_t d = normal[i];

                if (shift == 2) {
                    d = (d | d << 8) & 0x00FF00FF;
                    d = (d | d << 4) & 0x0F0F0F0F;
                    d |= d << 4;
                } else if (shift == 1) {
                    d = (d | d << 8) & 0x00FF00FF;
                    d |= d << 8;
                } else {
                    d |= d << 16;
                }
                to[i] = to[i + BLOCK_WIDTH] = d;
            }
        }
    }
    return buffer[0];
}

/* ---- Conversion ----
   The texels of a twiddled texture stand in the order of the bits y0 x0 y1 x1 ... of their coordinates. So a unit of
   8 x 8 texels is contiguous, and so is a tile of 4 x 4 units. The converters work on one column of units of a block; a
   row of a unit is 1, 2 or 4 times 32 bits with 4, 8 or 16 bits per texel. */

/* place of a unit in the tile by its coordinates x + y * 4 */
static const uint8_t kUnitOrder[16] = {0, 2, 8, 10, 1, 3, 9, 11, 4, 6, 12, 14, 5, 7, 13, 15};

#define LINE(n) from[(n) * BLOCK_WIDTH]

/* 8 x 4 texels with 4 bits: the left half goes to dest[0] and [1], the right one to dest[4] and [5]. Collects in
   zero the bits that tell whether color 0 occurs. */
#define PAL4_LINES(n, dest) \
    { \
        uint32_t a = LINE(n), b = LINE((n) + 1), c = LINE((n) + 2), d = LINE((n) + 3); \
        uint32_t ab0, ab1, cd0, cd1, low0, low1, high0, high1; \
\
        zero |= (a - 0x11111111) & ~a; \
        zero |= (b - 0x11111111) & ~b; \
        zero |= (c - 0x11111111) & ~c; \
        zero |= (d - 0x11111111) & ~d; \
        /* pairs of texels below each other: columns 0 2 4 6 and 1 3 5 7 */ \
        ab0 = (a & 0x0F0F0F0F) | (b & 0x0F0F0F0F) << 4; \
        ab1 = (a >> 4 & 0x0F0F0F0F) | (b & 0xF0F0F0F0); \
        cd0 = (c & 0x0F0F0F0F) | (d & 0x0F0F0F0F) << 4; \
        cd1 = (c >> 4 & 0x0F0F0F0F) | (d & 0xF0F0F0F0); \
        /* 4 x 4 bytes, rows and columns exchanged */ \
        low0 = (ab0 & 0x00FF00FF) | (ab1 & 0x00FF00FF) << 8; \
        high0 = (ab0 >> 8 & 0x00FF00FF) | (ab1 & 0xFF00FF00); \
        low1 = (cd0 & 0x00FF00FF) | (cd1 & 0x00FF00FF) << 8; \
        high1 = (cd0 >> 8 & 0x00FF00FF) | (cd1 & 0xFF00FF00); \
        (dest)[0] = (low0 & 0xFFFF) | low1 << 16; \
        (dest)[1] = (high0 & 0xFFFF) | high1 << 16; \
        (dest)[4] = low0 >> 16 | (low1 & 0xFFFF0000); \
        (dest)[5] = high0 >> 16 | (high1 & 0xFFFF0000); \
    }

static uint32_t ConvertPal4(const uint32_t *from, uint32_t *dest) {
    uint32_t zero = 0;

    PAL4_LINES(0, dest)
    PAL4_LINES(4, dest + 2)
    return zero;
}

static uint32_t ConvertPal8(const uint32_t *from, uint32_t *dest) {
    uint32_t zero = 0;
    int quarter, i;

    for (quarter = 0; quarter < 4; quarter++, dest += 4) { /* 4 x 4 texels each: left top, left bottom, right ... */
        const uint32_t *p = from + (quarter >> 1) + (quarter & 1) * 4 * BLOCK_WIDTH;

        for (i = 0; i < 2; i++) {
            uint32_t a = p[i * 2 * BLOCK_WIDTH], b = p[(i * 2 + 1) * BLOCK_WIDTH];
            uint32_t even = (a & 0x00FF00FF) | (b & 0x00FF00FF) << 8;
            uint32_t odd = (a >> 8 & 0x00FF00FF) | (b & 0xFF00FF00);

            zero |= (a - 0x01010101) & ~a;
            zero |= (b - 0x01010101) & ~b;
            dest[i] = (even & 0xFFFF) | odd << 16;
            dest[i + 2] = even >> 16 | (odd & 0xFFFF0000);
        }
    }
    return zero;
}

/* Kinds with colors. The table has each color twice, in both halves of 32 bits. Two texels below each other stand in
   the texture as (upper) | (lower) << 16; the compiler takes one instruction for this. */
#define TEXEL_PAIR(upper, lower) ((upper) >> 16 | (lower) << 16)

/* The next three return the bits 0x80008000 if no texel is transparent. */
static uint32_t ConvertClut8(const uint32_t *from, const uint32_t *colors, uint32_t *dest) {
    uint32_t all = 0x80008000;
    int quarter, i;

    for (quarter = 0; quarter < 4; quarter++) {
        const uint32_t *p = from + (quarter >> 1) + (quarter & 1) * 4 * BLOCK_WIDTH;

        for (i = 0; i < 2; i++, p += 2 * BLOCK_WIDTH, dest++) { /* two lines of 4 texels: dest 0, 1, 4 and 5 */
            uint32_t a = p[0], b = p[BLOCK_WIDTH], pair;

            pair = TEXEL_PAIR(colors[a & 0xFF], colors[b & 0xFF]);
            a >>= 8;
            b >>= 8;
            all &= pair;
            dest[i] = pair;
            pair = TEXEL_PAIR(colors[a & 0xFF], colors[b & 0xFF]);
            a >>= 8;
            b >>= 8;
            all &= pair;
            dest[i + 1] = pair;
            pair = TEXEL_PAIR(colors[a & 0xFF], colors[b & 0xFF]);
            a >>= 8;
            b >>= 8;
            all &= pair;
            dest[i + 4] = pair;
            pair = TEXEL_PAIR(colors[a], colors[b]);
            all &= pair;
            dest[i + 5] = pair;
        }
        dest += 6;
    }
    return all;
}

static uint32_t ConvertClut4(const uint32_t *from, const uint32_t *colors, uint32_t *dest) {
    uint32_t all = 0x80008000;
    int quarter, i;

    for (quarter = 0; quarter < 4; quarter++) {
        const uint32_t *p = from + (quarter & 1) * 4 * BLOCK_WIDTH;
        int shift = (quarter >> 1) * 16;

        for (i = 0; i < 4; i++) { /* 2 x 2 texels: left top, left bottom, right ... */
            const uint32_t *q = p + (i & 1) * 2 * BLOCK_WIDTH;
            uint32_t a = q[0] >> (shift + (i >> 1) * 8), b = q[BLOCK_WIDTH] >> (shift + (i >> 1) * 8);
            uint32_t pair = TEXEL_PAIR(colors[a & 0xF], colors[b & 0xF]);

            all &= pair;
            *dest++ = pair;
            pair = TEXEL_PAIR(colors[a >> 4 & 0xF], colors[b >> 4 & 0xF]);
            all &= pair;
            *dest++ = pair;
        }
    }
    return all;
}

/* ColorTo1555 for two texels at once: a carry into the highest bit tells that a color is not 0 */
static inline uint32_t ColorsTo1555(uint32_t c) {
    return ((((c & 0x7FFF7FFF) + 0x7FFF7FFF) | c) & 0x80008000) | (c & 0x001F001F) << 10 | (c & 0x03E003E0)
           | (c >> 10 & 0x001F001F);
}

static uint32_t ConvertRgb(const uint32_t *from, uint32_t *dest) {
    uint32_t all = 0x80008000;
    int i;

    for (i = 0; i < 16; i++) { /* 2 x 2 texels each, in the order of the bits y0 x0 y1 x1 */
        const uint32_t *p = from + ((i >> 1 & 1) | (i >> 2 & 2)) + ((i & 1) | (i >> 1 & 2)) * 2 * BLOCK_WIDTH;
        uint32_t upper = ColorsTo1555(p[0]), lower = ColorsTo1555(p[BLOCK_WIDTH]);

        all &= upper & lower;
        *dest++ = (upper & 0xFFFF) | lower << 16;
        *dest++ = upper >> 16 | (lower & 0xFFFF0000);
    }
    return all;
}

int HdTileConvert(TextureKind kind, int x, int y, const uint32_t *colors, uint32_t *dest) {
    static Block buffer;
    int shift = kTexelShift[kind];
    int first = BLOCK_NUMBER(x, y);
    int unitLine = BLOCK_WIDTH >> shift;           /* a line of a unit in the area, in numbers of 32 bits */
    int unitSize = 8 * 8 * kMemoryBits[kind] / 32; /* a unit in the texture */
    uint32_t all = 0x80008000, zero = 0;
    int unitX = 0;
    int block, column, unitY;

    for (block = first; unitX < 4; block++) {
        const uint32_t *texels = BlockRead(block, shift, buffer);

        for (column = 0; column < BLOCK_WIDTH; column += unitLine, unitX++) {
            const uint32_t *from = texels + column;

            for (unitY = 0; unitY < 4; unitY++, from += 8 * BLOCK_WIDTH) {
                uint32_t *to = dest + kUnitOrder[unitX + unitY * 4] * unitSize;

                switch (kind) {
                case TEXTURE_PAL4:
                    zero |= ConvertPal4(from, to);
                    break;
                case TEXTURE_PAL8:
                    zero |= ConvertPal8(from, to);
                    break;
                case TEXTURE_CLUT8:
                    all &= ConvertClut8(from, colors, to);
                    break;
                case TEXTURE_CLUT4:
                    all &= ConvertClut4(from, colors, to);
                    break;
                case TEXTURE_RGB:
                    all &= ConvertRgb(from, to);
                    break;
                }
            }
        }
    }
    if (kind == TEXTURE_PAL4) {
        return (zero & 0x88888888) != 0;
    }
    if (kind == TEXTURE_PAL8) {
        return (zero & 0x80808080) != 0;
    }
    return all == 0x80008000;
}

int HdTileColors(int x, int y) {
    Block buffer;
    const uint32_t *from = BlockRead(BLOCK_NUMBER(x, y), 2, buffer);
    uint32_t used = 0;
    int i;

    for (i = 0; i < BLOCK_LINES * BLOCK_WIDTH; i++) {
        uint32_t d = *from++;

        for (; d != 0; d >>= 4) {
            used |= 1u << (d & 0xF);
        }
        used |= from[-1] >> 28 == 0; /* the loop ends before the last zeros */
    }
    return used;
}

int HdTileIsOpaque(int x, int y, const uint32_t *colors) {
    Block buffer;
    int block = BLOCK_NUMBER(x, y);
    int half, i;

    for (half = 0; half < 2; half++) {
        const uint32_t *from = BlockRead(block + half, 1, buffer);
        uint32_t all = 0x8000;

        for (i = 0; i < BLOCK_LINES * BLOCK_WIDTH; i++) {
            uint32_t d = *from++;

            all &= colors[d & 0xFF] & colors[d >> 8 & 0xFF] & colors[d >> 16 & 0xFF] & colors[d >> 24];
        }
        if (all == 0) {
            return 0;
        }
    }
    return 1;
}

/* ---- Pictures that the program puts together ----
   x in bytes of the texture area. */

/* The two bytes that belong to a byte of the area, in one of its two lines. */
static inline uint8_t *HdBytes(int x, int line) {
    return (uint8_t *)gBlocks[BLOCK_NUMBER(x >> 1, line >> 1)][line % BLOCK_LINES] + (x % (2 * BLOCK_WIDTH)) * 2;
}

static inline int IsHd(int x, int y) {
    int column = x >> 1;

    return gHdMasks[BLOCK_NUMBER(column, y)][y >> 3 & 1] >> ((y & 7) * 4 + column % BLOCK_WIDTH) & 1;
}

/* Doubles the texels of a place that has none in double resolution yet. */
static void AreaDouble(int x, int y, int w, int h, int bits) {
    int right = (x + w - 1) / 2;
    int row, column, line;

    gChangeCount++;
    for (row = y; row < y + h; row++) {
        for (column = x / 2; column <= right; column++) {
            int block = BLOCK_NUMBER(column, row);
            uint32_t d = gTexels[row][column];

            gBlockChanges[block] = gChangeCount;
            if (IsHd(column * 2, row)) {
                continue;
            }
            d = (d | d << 8) & 0x00FF00FF;
            if (bits == 4) {
                d = (d | d << 4) & 0x0F0F0F0F;
                d |= d << 4;
            } else {
                d |= d << 8;
            }
            for (line = 0; line < 2; line++) {
                *(uint32_t *)HdBytes(column * 2, row * 2 + line) = d;
            }
            gHdMasks[block][row >> 3 & 1] |= 1u << ((row & 7) * 4 + column % BLOCK_WIDTH);
        }
    }
}

void GfxHdCopy(int toX, int toY, int fromX, int fromY, int w, int h, int bits) {
    int isDoubled = 0;
    int x, y, line;

    if (gBlocks == NULL) {
        return;
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            if (!IsHd(fromX + x, fromY + y)) {
                continue;
            }
            if (!isDoubled) {
                AreaDouble(toX, toY, w, h, bits);
                isDoubled = 1;
            }
            for (line = 0; line < 2; line++) {
                const uint8_t *from = HdBytes(fromX + x, (fromY + y) * 2 + line);
                uint8_t *to = HdBytes(toX + x, (toY + y) * 2 + line);

                to[0] = from[0];
                to[1] = from[1];
            }
        }
    }
}

int GfxHdPicture(int x, int y, int w, int h, const void *data) {
    const uint16_t *picture = gBlocks != NULL ? HdFilesFind(data, w, h) : NULL;

    if (picture == NULL) {
        return 0;
    }
    AreaSet(x, y, w, h, -1, -1, picture, w);
    return 1;
}

/* A pixel of a picture with 1 bit per pixel, 0 outside; the leftmost one is the highest bit. */
static inline int BitmapPixel(const uint8_t *bitmap, int w, int h, int x, int y) {
    return x >= 0 && x < w && y >= 0 && y < h && (bitmap[y * (w / 8) + x / 8] >> (7 - x % 8) & 1);
}

void GfxHdBitmap(int x, int y, const uint8_t *bitmap, int w, int h, int color) {
    int row, column;

    if (gBlocks == NULL) {
        return;
    }
    for (row = 0; row < h; row++) {
        for (column = 0; column < w; column++) {
            /* Scale2x: a corner takes the color of the two pixels beside it if they are equal and the ones opposite to
               them are different */
            int here = BitmapPixel(bitmap, w, h, column, row);
            int above = BitmapPixel(bitmap, w, h, column, row - 1);
            int below = BitmapPixel(bitmap, w, h, column, row + 1);
            int left = BitmapPixel(bitmap, w, h, column - 1, row);
            int right = BitmapPixel(bitmap, w, h, column + 1, row);
            int isEdge = above != below && left != right;
            uint8_t *upper = HdBytes(x + column, (y + row) * 2);
            uint8_t *lower = HdBytes(x + column, (y + row) * 2 + 1);

            if (isEdge && left == above ? above : here) {
                upper[0] = color;
            }
            if (isEdge && right == above ? above : here) {
                upper[1] = color;
            }
            if (isEdge && left == below ? below : here) {
                lower[0] = color;
            }
            if (isEdge && right == below ? below : here) {
                lower[1] = color;
            }
        }
    }
}
