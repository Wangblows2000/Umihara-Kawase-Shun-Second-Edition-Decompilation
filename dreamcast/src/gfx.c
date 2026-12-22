/* Graphics of the Dreamcast version on the PVR.

   The game describes a frame as a list of sprites, tiles, polygons and lines
   (its ordering table) and puts pictures and palettes at places (x, y) of a
   texture area. Both stay as they are. Here the list becomes PVR polygons, and
   the pictures become PVR textures:

   - Pictures are kept as the game delivers them in gTexels, in main memory. A
     texture page of 256 x 256 texels that is used in a frame becomes a twiddled
     texture in video memory; only the parts of 16 x 16 texels that are drawn are
     converted, and again after a change.
   - Pages with 4 bits per texel use the palette memory of the PVR, one bank of
     16 colors for each palette and kind of blending. Pages with 8 bits are
     stored with the colors of their palette (ARGB1555), because the palette
     memory has room for only four palettes of 256 colors. The exception are
     blended ones, which need more than one bit of alpha.
   - The list is ordered from back to front. Each packet gets a depth by its
     place in the list. Packets without transparent texels go to the opaque list
     and those with transparent texels to the punch-through list, nearest first, so
     the PVR only fills visible pixels; blended ones go to the translucent list, which is drawn
     in the order of the list.

   The picture has 640 x 480 pixels. All coordinates here are those of the
   original, 320 x 240; they are doubled when the vertices are written. */
#include <kos.h>
#include <dc/pvr.h>
#include <dc/video.h>
#include <string.h>

#include "psyq/libgpu.h"
#include "gfx_dc.h"
#include "platform_dc.h"

#define AREA_WIDTH 1024 /* texture area in texels of 16 bits */
#define AREA_HEIGHT 512
#define CELL_WIDTH 64 /* a page starts at a multiple of this */
#define PAGE_SIZE 256
#define TILE_SIZE 16 /* unit of the conversion */
#define TILE_COUNT 16 /* in each direction of a page */
#define PAGE_TILES (TILE_COUNT * TILE_COUNT)

/* size of the screen in the coordinates of the game, and pixels of the PVR for each of them */
#define SCREEN_PIXELS_X 320
#define SCREEN_PIXELS_Y 240
#define SCREEN_TOP 8 /* the drawing area of the game, as in game/main.h */
#define SCREEN_HEIGHT 224
#define OUTPUT_SCALE 2.0f

/* ---- Texture area ---- */

static uint16_t gTexels[AREA_HEIGHT][AREA_WIDTH] __attribute__((aligned(32)));

typedef enum {
    TEXTURE_PAL4,  /* 4 bits, colors from a palette bank */
    TEXTURE_PAL8,  /* 8 bits, colors from 16 palette banks */
    TEXTURE_CLUT8, /* 8 bits in the texture area, stored with its colors */
    TEXTURE_CLUT4, /* the same for 4 bits, when all palette banks are in use */
    TEXTURE_RGB    /* 16 bits */
} TextureKind;

/* a page in video memory */
typedef struct {
    pvr_ptr_t memory; /* NULL: entry is free */
    TextureKind kind;
    short x, y;      /* place in the texture area */
    u_short clut;    /* name of the palette (GetClut), only TEXTURE_CLUT4 and 8 */
    short clutDirty; /* the palette may have changed */
    int lastFrame;   /* frame that used it last */
    uint32_t valid[PAGE_TILES / 32];
    uint32_t opaque[PAGE_TILES / 32]; /* kinds with colors: no transparent texel in the tile */
    uint16_t usedColors[PAGE_TILES];  /* TEXTURE_PAL4: bit for each color number in the tile */
    uint16_t colors[256];             /* palette used for the conversion */
} Texture;

#define TEXTURE_MAX 72
static Texture gTextures[TEXTURE_MAX];
static uint16_t gTileOffset[PAGE_TILES]; /* place of a tile in the twiddled order */

static const int kTexelShift[] = {2, 1, 1, 2, 0};  /* log2 of the texels in 16 bits, by kind */
static const int kMemoryBits[] = {4, 8, 16, 16, 16}; /* bits per texel in video memory */

/* ---- Palette banks ---- */

/* Blending: the kinds of the original (abr), and none. */
enum { BLEND_AVERAGE, BLEND_ADD, BLEND_SUBTRACT, BLEND_ADD_QUARTER, BLEND_NONE };

typedef struct {
    int key; /* palette name and blending, -1 = free */
    int lastFrame;
    short dirty;
    short banks;          /* 1 or 16; 0 for the banks behind the first of 16 */
    uint16_t transparent; /* bit for each color that is transparent (16 colors) */
    uint16_t colors[256 / 16 * 1];
} PaletteBank;

#define PALETTE_BANKS 64
static PaletteBank gPalettes[PALETTE_BANKS];
static uint16_t gPalette8Colors[PALETTE_BANKS / 16][256];

/* ---- Lists ---- */

/* vertex or header, both 32 bytes */
typedef union {
    pvr_vertex_t vertex;
    pvr_poly_hdr_t header;
} Parameter;

typedef struct {
    Parameter *data;
    int count;
    int max;
    int isReversed;   /* filled from the end, so that the PVR gets the nearest polygons first */
    uint32_t last[4]; /* the header added last; a reversed list still lacks it */
} List;

#define OPAQUE_MAX 5000
#define CUTOUT_MAX 9000
#define BLENDED_MAX 5000
static Parameter gOpaqueData[OPAQUE_MAX];
static Parameter gCutoutData[CUTOUT_MAX];
static Parameter gBlendedData[BLENDED_MAX];

static List gOpaque = {gOpaqueData, 0, OPAQUE_MAX, 0, {0}};
static List gCutout = {gCutoutData, 0, CUTOUT_MAX, 1, {0}};
static List gBlended = {gBlendedData, 0, BLENDED_MAX, 0, {0}};

static int gFrame;
static float gDepth;

/* state from the environments and the draw mode packets */
static int gTPage;
static int gOffsetX, gOffsetY;
static float gScaleX = OUTPUT_SCALE; /* larger for pictures of 256 pixels, which fill the whole width, too */
static int gClipTop, gClipBottom;
static volatile int gClearRequested; /* the game has cleared the frame buffers */

/* ---- Movie ---- */

static pvr_ptr_t gMovieTextures[2];
static int gMovieShown = -1; /* index of the texture in use */
static int gMovieFilled;     /* index of the texture given out */
static short gMovieRect[4];
static int gMovieIsBackground;
static uint32_t gMovieColor;

/* packet of GfxMovieShowInList; the code is not used by the game */
#define CODE_MOVIE 0xF0
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short w, h;
} MOVIE_PICTURE;

/* ---- Measurement (make PROFILE=1) ----
   The numbers of the last frame, read by the test tools with the symbol table. */
#ifdef PROFILE
#include <arch/timer.h>
struct {
    int wait, build, send;     /* microseconds: for the PVR, for making the lists, for sending them */
    int tiles, pages, evicted; /* converted tiles, new textures, freed textures */
    int palettes;              /* written palette banks */
    int parameters;            /* vertices and headers */
    int textureBytes;          /* free texture memory */
    int renderTime;            /* microseconds of the PVR for the frame before */
} gGfxStats;
static int gStatTiles, gStatPages, gStatEvicted, gStatPalettes;
#define STAT_COUNT(counter) ((counter)++)
#define STAT_TIME() timer_us_gettime64()
#else
#define STAT_COUNT(counter) ((void)0)
#endif

/* ---- Start ---- */

static asic_evt_handler_entry_t gRenderDoneHandler; /* that of KallistiOS */
static volatile int gIsWaiting;
static int gMemoryIsFree; /* the PVR has finished the last frame, and the next one is not sent yet */

/* The handler of KallistiOS wakes the threads that wait for the end of the
   drawing, but they would run only at the next timer interrupt, up to 10 ms later. */
static void RenderDoneInterrupt(uint32_t code, void *data) {
    gRenderDoneHandler.hdl(code, gRenderDoneHandler.data);
    if (gIsWaiting) {
        thd_schedule(true);
    }
}

/* Waits until the PVR reads no textures and palettes any more. */
static void RenderWait(void) {
    gIsWaiting = 1;
    pvr_wait_ready();
    pvr_wait_render_done();
    gIsWaiting = 0;
}

/* Before the first change of textures or palettes in a frame. Without changes the lists are made while the PVR still
   draws the frame before. */
static void MemoryWait(void) {
    if (!gMemoryIsFree) {
        RenderWait();
        gMemoryIsFree = 1;
    }
}

static void GfxShowDisplay(int on) {
    /* bit 3: the border color instead of the picture */
    if (on) {
        PVR_SET(PVR_VIDEO_CFG, PVR_GET(PVR_VIDEO_CFG) & ~8);
    } else {
        PVR_SET(PVR_VIDEO_CFG, PVR_GET(PVR_VIDEO_CFG) | 8);
    }
}

void GfxInit(void) {
    pvr_init_params_t params = {
        {PVR_BINSIZE_32, PVR_BINSIZE_0, PVR_BINSIZE_32, PVR_BINSIZE_0, PVR_BINSIZE_32},
        768 * 1024, /* vertex buffer */
        0,          /* no DMA */
        0,          /* no antialiasing */
        1,          /* blended polygons in the order of the list */
        2,          /* spare sets of bins for tiles with many polygons */
        0,
    };
    int x, y, bit;
    int i;

    vid_set_mode(DM_640x480, PM_RGB565); /* progressive on VGA, else interlaced */
    pvr_init(&params);
    gRenderDoneHandler = asic_evt_set_handler(ASIC_EVT_PVR_RENDERDONE_TSP, RenderDoneInterrupt, NULL);
    vid_border_color(0, 0, 0);
    pvr_set_bg_color(0.0f, 0.0f, 0.0f);
    pvr_set_pal_format(PVR_PAL_ARGB8888);
    /* the colors have 5 bits per component already: a dither pattern would only be noise */
    PVR_SET(PVR_FB_CFG_2, PVR_GET(PVR_FB_CFG_2) & ~8);
    for (y = 0; y < TILE_COUNT; y++) {
        for (x = 0; x < TILE_COUNT; x++) {
            int offset = 0;

            for (bit = 0; bit < 4; bit++) {
                offset |= (y >> bit & 1) << (bit * 2);
                offset |= (x >> bit & 1) << (bit * 2 + 1);
            }
            gTileOffset[y * TILE_COUNT + x] = offset;
        }
    }
    for (i = 0; i < PALETTE_BANKS; i++) {
        gPalettes[i].key = -1;
        gPalettes[i].banks = 1;
        gPalettes[i].lastFrame = -1;
    }
    GfxShowDisplay(0);
}

/* ---- Pictures ---- */

/* The texels of the rectangle have changed: the textures and palettes made of
   them are out of date. */
static void TexelsChanged(int x, int y, int w, int h) {
    int i;

    for (i = 0; i < TEXTURE_MAX; i++) {
        Texture *t = &gTextures[i];
        int shift, left, right, top, bottom, column, row;

        if (t->memory == NULL) {
            continue;
        }
        if (t->kind == TEXTURE_CLUT8 || t->kind == TEXTURE_CLUT4) {
            int clutX = (t->clut & 0x3F) << 4;
            int clutY = t->clut >> 6;
            int size = t->kind == TEXTURE_CLUT8 ? 256 : 16;

            if (y <= clutY && clutY < y + h && x < clutX + size && clutX < x + w) {
                t->clutDirty = 1;
            }
        }
        shift = kTexelShift[t->kind];
        left = x - t->x;
        right = x + w - 1 - t->x;
        top = y - t->y;
        bottom = y + h - 1 - t->y;
        if (right < 0 || left >= PAGE_SIZE >> shift || bottom < 0 || top >= PAGE_SIZE) {
            continue;
        }
        left = left < 0 ? 0 : (left << shift) / TILE_SIZE;
        right = right >= PAGE_SIZE >> shift ? TILE_COUNT - 1 : (right << shift) / TILE_SIZE;
        top = top < 0 ? 0 : top / TILE_SIZE;
        bottom = bottom >= PAGE_SIZE ? TILE_COUNT - 1 : bottom / TILE_SIZE;
        for (row = top; row <= bottom; row++) {
            for (column = left; column <= right; column++) {
                int tile = row * TILE_COUNT + column;

                t->valid[tile >> 5] &= ~(1u << (tile & 31));
            }
        }
    }
    for (i = 0; i < PALETTE_BANKS; i++) {
        PaletteBank *p = &gPalettes[i];

        if (p->key >= 0 && p->banks) {
            int clutX = (p->key & 0x3F) << 4;
            int clutY = p->key >> 6 & 0x1FF;

            if (y <= clutY && clutY < y + h && x < clutX + p->banks * 16 && clutX < x + w) {
                p->dirty = 1;
            }
        }
    }
}

int LoadImage(RECT *rect, u_long *p) {
    uint16_t *src = (uint16_t *)p;
    int w = rect->w;
    int h = rect->h;
    int y;

    if (rect->x + w > AREA_WIDTH) {
        w = AREA_WIDTH - rect->x;
    }
    if (rect->y + h > AREA_HEIGHT) {
        h = AREA_HEIGHT - rect->y;
    }
    if (w <= 0 || h <= 0 || rect->x < 0 || rect->y < 0) {
        return 0;
    }
    for (y = 0; y < h; y++) {
        memcpy(&gTexels[rect->y + y][rect->x], src, w * 2);
        src += rect->w;
    }
    TexelsChanged(rect->x, rect->y, w, h);
    return 0;
}

int StoreImage(RECT *rect, u_long *p) {
    uint16_t *dest = (uint16_t *)p;
    int y;

    for (y = 0; y < rect->h; y++) {
        memcpy(dest, &gTexels[rect->y + y][rect->x], rect->w * 2);
        dest += rect->w;
    }
    return 0;
}

int ClearImage(RECT *rect, u_char r, u_char g, u_char b) {
    uint16_t color = r >> 3 | (g >> 3) << 5 | (b >> 3) << 10;
    int right = rect->x + rect->w;
    int bottom = rect->y + rect->h;
    int x, y;

    if (right > AREA_WIDTH) {
        right = AREA_WIDTH;
    }
    if (bottom > AREA_HEIGHT) {
        bottom = AREA_HEIGHT;
    }
    for (y = rect->y; y < bottom; y++) {
        for (x = rect->x; x < right; x++) {
            gTexels[y][x] = color;
        }
    }
    TexelsChanged(rect->x, rect->y, right - rect->x, bottom - rect->y);
    if (rect->x == 0 && rect->y == 0 && right >= SCREEN_PIXELS_X && bottom >= 2 * SCREEN_PIXELS_Y) {
        gClearRequested = 1; /* both frame buffers of the original */
    }
    return 0;
}

/* pictures are copied at once and the frame is drawn by the VBlank thread: there is nothing to wait for */
int DrawSync(int mode) {
    (void)mode;
    return 0;
}

/* ---- Colors ---- */

/* 1 bit mask, blue, green, red to ARGB1555; 0 is transparent, black with the mask bit is not */
static inline uint16_t ColorTo1555(uint32_t c) {
    if (c == 0) {
        return 0;
    }
    return 0x8000 | (c & 0x1F) << 10 | (c & 0x3E0) | (c >> 10 & 0x1F);
}

/* Color of a palette bank. The colors are multiplied by their alpha already, the
   blending is always color + (1 - alpha) * background: this gives all kinds of
   blending of the original for the colors with the mask bit, and no blending for
   those without it. For BLEND_SUBTRACT the background is inverted at that time. */
static uint32_t ColorTo8888(uint32_t c, int blend) {
    uint32_t r, g, b, a;

    if (c == 0) {
        return 0;
    }
    r = (c & 0x1F) << 3 | (c >> 2 & 7);
    g = (c >> 2 & 0xF8) | (c >> 7 & 7);
    b = (c >> 7 & 0xF8) | (c >> 12 & 7);
    a = 0xFF;
    if (blend == BLEND_SUBTRACT && !(c & 0x8000)) {
        r ^= 0xFF;
        g ^= 0xFF;
        b ^= 0xFF;
    } else if (blend != BLEND_NONE && (c & 0x8000)) {
        switch (blend) {
        case BLEND_AVERAGE:
            r >>= 1;
            g >>= 1;
            b >>= 1;
            a = 0x80;
            break;
        case BLEND_ADD_QUARTER:
            r >>= 2;
            g >>= 2;
            b >>= 2;
            a = 0;
            break;
        default:
            a = 0;
            break;
        }
    }
    return a << 24 | r << 16 | g << 8 | b;
}

static uint16_t *ClutTexels(int clut) {
    return &gTexels[clut >> 6 & 0x1FF][(clut & 0x3F) << 4];
}

static void PaletteUpload(int bank, uint16_t *colors, int count, int blend) {
    int i;

    MemoryWait();
    for (i = 0; i < count; i++) {
        pvr_set_pal_entry(bank * 16 + i, ColorTo8888(colors[i], blend));
    }
}

/* Returns the number of the first palette bank with these colors, filled if
   necessary, or -1 if all are used by this frame. banks: 1 or 16. */
static int PaletteFind(int clut, int blend, int banks) {
    int key = (clut & 0x7FFF) | blend << 16;
    int step = banks;
    int best = -1;
    int bestFrame = gFrame;
    uint16_t *src = ClutTexels(clut);
    PaletteBank *p;
    int i, j;

    for (i = 0; i < PALETTE_BANKS; i += step) {
        p = &gPalettes[i];
        if (p->key == key && p->banks == banks) {
            uint16_t *copy = banks == 1 ? p->colors : gPalette8Colors[i / 16];

            p->lastFrame = gFrame;
            if (p->dirty) {
                p->dirty = 0;
                if (memcmp(copy, src, banks * 32) != 0) {
                    best = i;
                    goto fill;
                }
            }
            return i;
        }
    }
    /* the banks that were not used for the longest time; large palettes are looked for from the other end */
    for (i = 0; i < PALETTE_BANKS; i += step) {
        int first = banks == 1 ? i : PALETTE_BANKS - 16 - i;
        int last = gPalettes[first].lastFrame;

        for (j = 1; j < banks; j++) {
            if (gPalettes[first + j].lastFrame > last) {
                last = gPalettes[first + j].lastFrame;
            }
        }
        if (banks == 1 && gPalettes[first & ~15].banks == 16) {
            last = gPalettes[first & ~15].lastFrame;
        }
        if (last < bestFrame) {
            bestFrame = last;
            best = first;
        }
    }
    if (best < 0) {
        return -1;
    }
    if (gPalettes[best & ~15].banks == 16) { /* the place of a large palette becomes 16 small ones */
        for (j = 0; j < 16; j++) {
            gPalettes[(best & ~15) + j].key = -1;
            gPalettes[(best & ~15) + j].banks = 1;
            gPalettes[(best & ~15) + j].lastFrame = -1;
        }
    }
    for (j = 0; j < banks; j++) {
        gPalettes[best + j].key = -1;
        gPalettes[best + j].banks = 0;
        gPalettes[best + j].lastFrame = gFrame;
    }
    p = &gPalettes[best];
    p->key = key;
    p->banks = banks;
    p->dirty = 0;
fill:
    STAT_COUNT(gStatPalettes);
    p = &gPalettes[best];
    p->transparent = 0;
    if (banks == 1) {
        memcpy(p->colors, src, 32);
        for (i = 0; i < 16; i++) {
            if (src[i] == 0) {
                p->transparent |= 1 << i;
            }
        }
    } else {
        memcpy(gPalette8Colors[best / 16], src, 512);
    }
    PaletteUpload(best, src, banks * 16, blend);
    return best;
}

/* ---- Conversion of the textures ---- */

/* The texels of a twiddled texture stand in the order of the bits y0 x0 y1 x1 ...
   of their coordinates, so each block of 4 x 4 texels is contiguous, and so is a
   tile of 4 x 4 of these blocks. */
static const uint8_t kBlockOrder[16][2] = { /* x, y in blocks */
    {0, 0}, {0, 1}, {1, 0}, {1, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3},
    {2, 0}, {2, 1}, {3, 0}, {3, 1}, {2, 2}, {2, 3}, {3, 2}, {3, 3},
};

static void TileConvertPal4(uint16_t *src, uint32_t *dest, uint16_t *usedColors) {
    uint32_t used = 0;
    int i;

    for (i = 0; i < 16; i++) {
        uint16_t *p = src + kBlockOrder[i][0] + kBlockOrder[i][1] * 4 * AREA_WIDTH;
        uint32_t low = 0, high = 0;
        int y;

        for (y = 0; y < 4; y++) {
            uint32_t row = p[y * AREA_WIDTH];
            int shift = (y & 1) * 4 + (y >> 1) * 16;

            low |= ((row & 0xF) | (row & 0xF0) << 4) << shift;
            high |= ((row >> 8 & 0xF) | (row >> 12) << 8) << shift;
            used |= 1 << (row & 0xF) | 1 << (row >> 4 & 0xF) | 1 << (row >> 8 & 0xF) | 1 << (row >> 12);
        }
        *dest++ = low;
        *dest++ = high;
    }
    *usedColors = used;
}

static void TileConvertPal8(uint16_t *src, uint32_t *dest) {
    int i;

    for (i = 0; i < 16; i++) {
        uint16_t *p = src + kBlockOrder[i][0] * 2 + kBlockOrder[i][1] * 4 * AREA_WIDTH;
        int half;

        for (half = 0; half < 4; half++) { /* 2 x 2 texels of the block: 00 01 10 11 = left top, left bottom, ... */
            uint16_t *q = p + (half >> 1) + (half & 1) * 2 * AREA_WIDTH;
            uint32_t upper = q[0];
            uint32_t lower = q[AREA_WIDTH];

            *(uint8_t *)((uint8_t *)dest + 0) = upper;
            *(uint8_t *)((uint8_t *)dest + 1) = lower;
            *(uint8_t *)((uint8_t *)dest + 2) = upper >> 8;
            *(uint8_t *)((uint8_t *)dest + 3) = lower >> 8;
            dest++;
        }
    }
}

/* Two texels below each other, as they stand in the texture. */
#define TEXEL_PAIR(upper, lower) (all &= (upper) & (lower), (upper) | (lower) << 16)

/* Kinds that are stored with colors. Returns 1 if no texel is transparent. The tile is read in the order of the
   texture, 4 x 4 texels at a time. */
static int TileConvertColors(TextureKind kind, const uint16_t *src, const uint16_t *colors, uint32_t *dest) {
    uint32_t all = 0x8000;
    int i, half;

    for (i = 0; i < 16; i++) {
        const uint16_t *p = src + (kBlockOrder[i][0] * 4 >> kTexelShift[kind]) + kBlockOrder[i][1] * 4 * AREA_WIDTH;

        switch (kind) {
        case TEXTURE_CLUT8:
            for (half = 0; half < 2; half++, p++) {
                uint32_t row0 = p[0], row1 = p[AREA_WIDTH], row2 = p[AREA_WIDTH * 2], row3 = p[AREA_WIDTH * 3];
                uint32_t upper, lower;

                upper = colors[row0 & 0xFF], lower = colors[row1 & 0xFF];
                *dest++ = TEXEL_PAIR(upper, lower);
                upper = colors[row0 >> 8], lower = colors[row1 >> 8];
                *dest++ = TEXEL_PAIR(upper, lower);
                upper = colors[row2 & 0xFF], lower = colors[row3 & 0xFF];
                *dest++ = TEXEL_PAIR(upper, lower);
                upper = colors[row2 >> 8], lower = colors[row3 >> 8];
                *dest++ = TEXEL_PAIR(upper, lower);
            }
            break;
        case TEXTURE_CLUT4: {
            uint32_t rows[4];

            for (half = 0; half < 4; half++) {
                rows[half] = p[half * AREA_WIDTH];
            }
            for (half = 0; half < 2; half++) {
                int column = half * 8;
                uint32_t upper, lower;

                upper = colors[rows[0] >> column & 0xF], lower = colors[rows[1] >> column & 0xF];
                *dest++ = TEXEL_PAIR(upper, lower);
                upper = colors[rows[0] >> (column + 4) & 0xF], lower = colors[rows[1] >> (column + 4) & 0xF];
                *dest++ = TEXEL_PAIR(upper, lower);
                upper = colors[rows[2] >> column & 0xF], lower = colors[rows[3] >> column & 0xF];
                *dest++ = TEXEL_PAIR(upper, lower);
                upper = colors[rows[2] >> (column + 4) & 0xF], lower = colors[rows[3] >> (column + 4) & 0xF];
                *dest++ = TEXEL_PAIR(upper, lower);
            }
            break;
        }
        default:
            for (half = 0; half < 8; half++) { /* 2 texels below each other */
                const uint16_t *q = p + (half & 1) + (half >> 2) * 2 + (half >> 1 & 1) * 2 * AREA_WIDTH;
                uint32_t upper = ColorTo1555(q[0]), lower = ColorTo1555(q[AREA_WIDTH]);

                *dest++ = TEXEL_PAIR(upper, lower);
            }
            break;
        }
    }
    return all != 0;
}

/* Converts one tile of a page into video memory. */
static void TileUpload(Texture *t, int column, int row) {
    static uint32_t buffer[TILE_SIZE * TILE_SIZE * 2 / 4] __attribute__((aligned(32)));
    int tile = row * TILE_COUNT + column;
    int size = TILE_SIZE * TILE_SIZE * kMemoryBits[t->kind] / 8;
    uint16_t *src = &gTexels[t->y + row * TILE_SIZE][t->x + (column * TILE_SIZE >> kTexelShift[t->kind])];
    uint32_t bit = 1u << (tile & 31);

    if (t->x + ((column + 1) * TILE_SIZE >> kTexelShift[t->kind]) > AREA_WIDTH) {
        src = &gTexels[t->y + row * TILE_SIZE][0]; /* right of the area: its left edge follows */
    }
    switch (t->kind) {
    case TEXTURE_PAL4:
        TileConvertPal4(src, buffer, &t->usedColors[tile]);
        break;
    case TEXTURE_PAL8:
        TileConvertPal8(src, buffer);
        break;
    default:
        if (TileConvertColors(t->kind, src, t->colors, buffer)) {
            t->opaque[tile >> 5] |= bit;
        } else {
            t->opaque[tile >> 5] &= ~bit;
        }
        break;
    }
    MemoryWait();
    pvr_sq_load((uint8_t *)t->memory + gTileOffset[tile] * size, buffer, size, PVR_DMA_VRAM64);
    t->valid[tile >> 5] |= bit;
    STAT_COUNT(gStatTiles);
}

static void TextureFree(Texture *t) {
    MemoryWait();
    pvr_mem_free(t->memory);
    t->memory = NULL;
}

/* Frees the texture that was not used for the longest time. Returns 0 if all are used by this frame. */
static int TextureEvict(void) {
    Texture *oldest = NULL;
    int i;

    for (i = 0; i < TEXTURE_MAX; i++) {
        Texture *t = &gTextures[i];

        if (t->memory != NULL && t->lastFrame != gFrame && (oldest == NULL || t->lastFrame < oldest->lastFrame)) {
            oldest = t;
        }
    }
    if (oldest == NULL) {
        return 0;
    }
    TextureFree(oldest);
    STAT_COUNT(gStatEvicted);
    return 1;
}

/* Returns the page as a texture of this kind, without looking at its tiles; NULL if there is no room. */
static Texture *TextureFind(TextureKind kind, int x, int y, int clut) {
    static int last;
    Texture *t = &gTextures[last];
    Texture *free = NULL;
    int hasColors = kind == TEXTURE_CLUT8 || kind == TEXTURE_CLUT4;
    int size;
    int i;

    if (!hasColors) {
        clut = 0;
    }
    if (t->memory == NULL || t->kind != kind || t->x != x || t->y != y || t->clut != clut) {
        for (i = 0; i < TEXTURE_MAX; i++) {
            t = &gTextures[i];
            if (t->memory == NULL) {
                if (free == NULL) {
                    free = t;
                }
            } else if (t->kind == kind && t->x == x && t->y == y && t->clut == clut) {
                break;
            }
        }
        if (i == TEXTURE_MAX) {
            if (free == NULL) {
                if (!TextureEvict()) {
                    return NULL;
                }
                for (free = gTextures; free->memory != NULL; free++) {
                }
            }
            t = free;
            size = PAGE_SIZE * PAGE_SIZE * kMemoryBits[kind] / 8;
            while ((t->memory = pvr_mem_malloc(size)) == NULL) {
                if (!TextureEvict()) {
                    return NULL;
                }
            }
            STAT_COUNT(gStatPages);
            t->kind = kind;
            t->x = x;
            t->y = y;
            t->clut = clut;
            t->clutDirty = hasColors;
            memset(t->valid, 0, sizeof(t->valid));
            memset(t->colors, 0, sizeof(t->colors));
        }
        last = t - gTextures;
    }
    t->lastFrame = gFrame;
    if (t->clutDirty) {
        uint16_t colors[256];
        int count = kind == TEXTURE_CLUT8 ? 256 : 16;
        uint16_t *src = ClutTexels(clut);

        t->clutDirty = 0;
        for (i = 0; i < count; i++) {
            colors[i] = ColorTo1555(src[i]);
        }
        if (memcmp(colors, t->colors, count * 2) != 0) {
            memcpy(t->colors, colors, count * 2);
            memset(t->valid, 0, sizeof(t->valid));
        }
    }
    return t;
}

/* Converts the tiles of the texels u0 to u1, v0 to v1 (both included) that are not up to date. Returns 1 if none
   of them has transparent texels; transparent: bits of the transparent colors for TEXTURE_PAL4. */
static int TexturePrepare(Texture *t, int u0, int v0, int u1, int v1, int transparent) {
    int opaque = 1;
    int row, column;

    for (row = v0 >> 4; row <= v1 >> 4; row++) {
        for (column = u0 >> 4; column <= u1 >> 4; column++) {
            int c = column & (TILE_COUNT - 1);
            int r = row & (TILE_COUNT - 1);
            int tile = r * TILE_COUNT + c;
            uint32_t bit = 1u << (tile & 31);

            if (!(t->valid[tile >> 5] & bit)) {
                TileUpload(t, c, r);
            }
            if (t->kind == TEXTURE_PAL4) {
                if (t->usedColors[tile] & transparent) {
                    opaque = 0;
                }
            } else if (!(t->opaque[tile >> 5] & bit)) {
                opaque = 0;
            }
        }
    }
    return opaque;
}

/* ---- Polygons ---- */

typedef struct {
    float x, y;
    float u, v;
} Point;

/* how a packet is drawn */
typedef struct {
    List *list;
    uint32_t header[4];
} Material;

#define HEADER_COMMAND(list) (PVR_HDR_POLY << 29 | (list) << 24 | 1 << 23 | PVR_STRIP_LEN_2 << 18)
#define HEADER_TEXTURED (1 << 3)
/* larger depth values are nearer; equal ones pass for the second part of a packet */
#define HEADER_DEPTH ((uint32_t)PVR_DEPTHCMP_GEQUAL << 29)
#define HEADER_MODE1_TEXTURED (1 << 25)
#define HEADER_BLEND(src, dst) ((uint32_t)(src) << 29 | (dst) << 26)
#define HEADER_NO_FOG (PVR_FOG_DISABLE << 22)
#define HEADER_ALPHA (1 << 20)
#define HEADER_SHADING(env) ((env) << 6)
#define HEADER_UV_256 (PVR_UV_SIZE_256 << 3 | PVR_UV_SIZE_256)

/* Adds a header with the values of list->last. */
static void HeaderAdd(List *list) {
    Parameter *p = &list->data[list->isReversed ? list->max - list->count - 1 : list->count];

    list->count++;
    memset(p, 0, sizeof(*p));
    memcpy(p, list->last, sizeof(list->last));
}

/* Returns the place for the vertices of a strip, NULL if the list is full. */
static Parameter *ListReserve(List *list, const uint32_t *header, int vertices) {
    if (list->count + vertices + 2 > list->max) {
        return NULL;
    }
    if (memcmp(list->last, header, sizeof(list->last)) != 0) {
        if (list->isReversed && list->count != 0) { /* the header of the strips before, which come after it */
            HeaderAdd(list);
        }
        memcpy(list->last, header, sizeof(list->last));
        if (!list->isReversed) {
            HeaderAdd(list);
        }
    }
    list->count += vertices;
    return &list->data[list->isReversed ? list->max - list->count : list->count - vertices];
}

static void StripAdd(const Material *material, const Point *points, int count, uint32_t color) {
    Parameter *p = ListReserve(material->list, material->header, count);
    int i;

    if (p == NULL) {
        return;
    }
    for (i = 0; i < count; i++, p++) {
        p->vertex.flags = i == count - 1 ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
        p->vertex.x = points[i].x * gScaleX;
        p->vertex.y = points[i].y * OUTPUT_SCALE;
        p->vertex.z = gDepth;
        p->vertex.u = points[i].u;
        p->vertex.v = points[i].v;
        p->vertex.argb = color;
        p->vertex.oargb = 0;
    }
}

/* Material without texture. */
static void MaterialPlain(Material *m, int src, int dst) {
    int isBlended = src != PVR_BLEND_ONE || dst != PVR_BLEND_ZERO;

    m->list = isBlended ? &gBlended : &gOpaque;
    m->header[0] = HEADER_COMMAND(isBlended ? PVR_LIST_TR_POLY : PVR_LIST_OP_POLY);
    m->header[1] = HEADER_DEPTH;
    m->header[2] = HEADER_BLEND(src, dst) | HEADER_NO_FOG | (isBlended ? HEADER_ALPHA : 0);
    m->header[3] = 0;
}

/* The three steps of B - F: inverting the background, adding, inverting again.
   This is the first and the last one. */
static void BackgroundInvert(const Point *points, int count) {
    Material m;

    MaterialPlain(&m, PVR_BLEND_INVDESTCOLOR, PVR_BLEND_ZERO);
    StripAdd(&m, points, count, 0xFFFFFFFF);
}

static void PlainAdd(const Point *points, int count, uint32_t rgb, int blend) {
    Material m;

    if (rgb == 0 && blend != BLEND_NONE && blend != BLEND_AVERAGE) { /* adds or subtracts nothing */
        return;
    }
    switch (blend) {
    case BLEND_NONE:
        MaterialPlain(&m, PVR_BLEND_ONE, PVR_BLEND_ZERO);
        StripAdd(&m, points, count, 0xFF000000 | rgb);
        break;
    case BLEND_AVERAGE:
        MaterialPlain(&m, PVR_BLEND_ONE, PVR_BLEND_INVSRCALPHA);
        StripAdd(&m, points, count, 0x80000000 | (rgb >> 1 & 0x7F7F7F));
        break;
    case BLEND_ADD:
        MaterialPlain(&m, PVR_BLEND_ONE, PVR_BLEND_ONE);
        StripAdd(&m, points, count, 0xFF000000 | rgb);
        break;
    case BLEND_SUBTRACT:
        BackgroundInvert(points, count);
        MaterialPlain(&m, PVR_BLEND_ONE, PVR_BLEND_ONE);
        StripAdd(&m, points, count, 0xFF000000 | rgb);
        BackgroundInvert(points, count);
        break;
    case BLEND_ADD_QUARTER:
        MaterialPlain(&m, PVR_BLEND_ONE, PVR_BLEND_ONE);
        StripAdd(&m, points, count, 0xFF000000 | (rgb >> 2 & 0x3F3F3F));
        break;
    }
}

/* Color factor of a packet: 0x80 = 1. Returns the part up to 1 for the PVR and in *over what is above. */
static uint32_t ShadeSplit(uint32_t rgb, uint32_t *over) {
    uint32_t base = 0, rest = 0;
    int shift;

    for (shift = 0; shift < 24; shift += 8) {
        uint32_t c = rgb >> shift & 0xFF;

        if (c >= 0x80) {
            base |= 0xFFu << shift;
            c = (c - 0x80) * 255 / 128;
            rest |= c << shift;
        } else {
            base |= (c * 255 + 64) / 128 << shift;
        }
    }
    *over = rest;
    return base;
}

/* what is needed to draw a textured packet */
typedef struct {
    Material material;
    uint32_t color;
    uint32_t over;
    int blend;
} TexturedDraw;

/* Finds the texture and palette of a packet. u0 to v1: used texels, both ends included. Returns 0 if it cannot be
   drawn. */
static int TexturedPrepare(TexturedDraw *draw, int code, uint32_t rgb, int clut, int u0, int v0, int u1, int v1) {
    int x = (gTPage & 0xF) * CELL_WIDTH;
    int y = (gTPage & 0x10) << 4;
    int depth = gTPage >> 7 & 3;
    int blend = code & 2 ? gTPage >> 5 & 3 : BLEND_NONE;
    int bank = 0;
    int transparent = 0;
    int isOpaque;
    int listType;
    uint32_t format;
    TextureKind kind;
    Texture *t;

    if (depth == 0) {
        kind = TEXTURE_PAL4;
        bank = PaletteFind(clut, blend, 1);
        if (bank < 0) {
            kind = TEXTURE_CLUT4;
        } else {
            transparent = gPalettes[bank].transparent;
        }
    } else if (depth == 1) {
        kind = TEXTURE_CLUT8;
        if (blend != BLEND_NONE) {
            bank = PaletteFind(clut, blend, 16);
            if (bank >= 0) {
                kind = TEXTURE_PAL8;
            }
        }
    } else {
        kind = TEXTURE_RGB;
    }
    t = TextureFind(kind, x, y, clut & 0x7FFF);
    if (t == NULL) {
        return 0;
    }
    isOpaque = TexturePrepare(t, u0, v0, u1, v1, transparent);
    draw->blend = blend;
    if (blend != BLEND_NONE) {
        draw->material.list = &gBlended;
        listType = PVR_LIST_TR_POLY;
    } else if (isOpaque) {
        draw->material.list = &gOpaque;
        listType = PVR_LIST_OP_POLY;
    } else {
        draw->material.list = &gCutout;
        listType = PVR_LIST_PT_POLY;
    }
    draw->over = 0;
    draw->color = 0xFFFFFFFF;
    if (!(code & 1)) {
        draw->color = 0xFF000000 | ShadeSplit(rgb, &draw->over);
    }
    switch (kind) {
    case TEXTURE_PAL4:
        format = PVR_TXRFMT_PAL4BPP | PVR_TXRFMT_4BPP_PAL(bank);
        break;
    case TEXTURE_PAL8:
        format = PVR_TXRFMT_PAL8BPP | PVR_TXRFMT_8BPP_PAL(bank / 16);
        break;
    default:
        format = PVR_TXRFMT_ARGB1555;
        break;
    }
    draw->material.header[0] = HEADER_COMMAND(listType) | HEADER_TEXTURED;
    draw->material.header[1] = HEADER_DEPTH | HEADER_MODE1_TEXTURED;
    draw->material.header[2] =
        (blend == BLEND_NONE ? (listType == PVR_LIST_PT_POLY ? HEADER_BLEND(PVR_BLEND_SRCALPHA, PVR_BLEND_INVSRCALPHA)
                                                             : HEADER_BLEND(PVR_BLEND_ONE, PVR_BLEND_ZERO))
                             : HEADER_BLEND(PVR_BLEND_ONE, PVR_BLEND_INVSRCALPHA))
        | HEADER_NO_FOG | PVR_MIPBIAS_NORMAL << 8 | HEADER_SHADING(PVR_TXRENV_MODULATE) | HEADER_UV_256;
    draw->material.header[3] = format | to_pvr_txr_ptr(t->memory);
    return 1;
}

static void TexturedAdd(TexturedDraw *draw, const Point *points, int count) {
    if (draw->blend == BLEND_SUBTRACT) {
        BackgroundInvert(points, count);
    }
    StripAdd(&draw->material, points, count, draw->color);
    if (draw->blend == BLEND_SUBTRACT) {
        BackgroundInvert(points, count);
    }
    if (draw->over != 0) { /* brighter than the texture: the part above 1 is added */
        Material m = draw->material;

        m.list = &gBlended;
        m.header[0] = HEADER_COMMAND(PVR_LIST_TR_POLY) | HEADER_TEXTURED;
        m.header[2] = (m.header[2] & 0x03FFFFFF) | HEADER_BLEND(PVR_BLEND_ONE, PVR_BLEND_ONE);
        StripAdd(&m, points, count, 0xFF000000 | draw->over);
    }
}

/* Polygons with slanted edges.

   The original draws a pixel if its upper left corner lies in the polygon, and
   samples the texture there. One of its pixels has four on the PVR, which samples
   in the middle of each. Two things are done so that these show the same:

   - The slanted edges are moved outwards as far as necessary to cover all four
     pixels of each pixel that the original draws. Without that the background
     shines through between polygons that do not share their corners.
   - The texture coordinates are moved by half a pixel back and by half a texel
     to the middle of the texel, also in mirrored pictures. They never leave the
     texels that belong to the polygon. */
#define SAMPLE_FIRST 0.25f /* the places of the samples of the PVR in a pixel of the original */
#define SAMPLE_LAST 0.75f
#define CORNER_MOVE_MAX 1.5f
#define TEXEL_INSET (1.0f / 32.0f)

/* change of a texture coordinate from a pixel to the next one */
typedef struct {
    float x, y;
} Gradient;

static const uint8_t kOutline3[] = {0, 1, 2};
static const uint8_t kOutline4[] = {0, 1, 3, 2}; /* a strip, the original has the same order */

static float Limit(float value, float low, float high) {
    return value < low ? low : value > high ? high : value;
}

/* Calculates how the corners move. Returns 0 if the polygon is not convex; then nothing moves. */
static int OutlineGrow(const Point *points, int count, Gradient *moves) {
    const uint8_t *order = count == 4 ? kOutline4 : kOutline3;
    float normalX[4], normalY[4], distance[4];
    float sign = 0.0f;
    int i;

    memset(moves, 0, count * sizeof(*moves));
    for (i = 0; i < count; i++) {
        const Point *a = &points[order[i]];
        const Point *b = &points[order[i + 1 == count ? 0 : i + 1]];

        normalX[i] = a->y - b->y;
        normalY[i] = b->x - a->x;
    }
    for (i = 0; i < count; i++) {
        int next = i + 1 == count ? 0 : i + 1;
        float cross = normalX[i] * normalY[next] - normalY[i] * normalX[next];

        if (cross == 0.0f || cross * sign < 0.0f) {
            return 0;
        }
        sign = cross;
    }
    for (i = 0; i < count; i++) {
        if (sign < 0.0f) { /* the normals point inwards */
            normalX[i] = -normalX[i];
            normalY[i] = -normalY[i];
        }
        distance[i] = 0.0f;
        if (normalX[i] != 0.0f && normalY[i] != 0.0f) {
            distance[i] = normalX[i] * (normalX[i] > 0.0f ? SAMPLE_FIRST : SAMPLE_LAST)
                          + normalY[i] * (normalY[i] > 0.0f ? SAMPLE_FIRST : SAMPLE_LAST);
        }
    }
    for (i = 0; i < count; i++) { /* the corner is where the moved edges before and behind it meet */
        int before = i == 0 ? count - 1 : i - 1;
        Gradient *move = &moves[order[i]];
        float det;

        if (distance[i] == 0.0f && distance[before] == 0.0f) {
            continue;
        }
        det = 1.0f / (normalX[before] * normalY[i] - normalY[before] * normalX[i]);
        move->x = Limit((distance[before] * normalY[i] - distance[i] * normalY[before]) * det, -CORNER_MOVE_MAX,
                        CORNER_MOVE_MAX);
        move->y = Limit((normalX[before] * distance[i] - normalX[i] * distance[before]) * det, -CORNER_MOVE_MAX,
                        CORNER_MOVE_MAX);
    }
    return 1;
}

/* Coordinate of the texture at a corner. low, high: range in the whole polygon. */
static float CoordinatePlace(float value, float low, float high, const Gradient *gradient, const Gradient *move) {
    float sum = gradient->x + gradient->y;

    if (high - low < 1.0f) { /* a single line of texels */
        return (low + 0.5f) * (1.0f / PAGE_SIZE);
    }
    value += 0.5f - 0.5f * sum + gradient->x * move->x + gradient->y * move->y;
    if (sum < 0.0f) { /* mirrored: the texel at the high end is drawn */
        high += 1.0f;
    }
    if (value < low) {
        value = low + TEXEL_INSET;
    } else if (value > high) {
        value = high - TEXEL_INSET;
    }
    return value * (1.0f / PAGE_SIZE);
}

/* the gradients of u and v in a triangle; 0 if it has no area */
static int TriangleGradients(const Point *p, Gradient *u, Gradient *v) {
    float x1 = p[1].x - p[0].x, y1 = p[1].y - p[0].y;
    float x2 = p[2].x - p[0].x, y2 = p[2].y - p[0].y;
    float det = x1 * y2 - x2 * y1;
    float c1, c2;

    if (det == 0.0f) {
        return 0;
    }
    det = 1.0f / det;
    c1 = p[1].u - p[0].u;
    c2 = p[2].u - p[0].u;
    u->x = (c1 * y2 - c2 * y1) * det;
    u->y = (x1 * c2 - x2 * c1) * det;
    c1 = p[1].v - p[0].v;
    c2 = p[2].v - p[0].v;
    v->x = (c1 * y2 - c2 * y1) * det;
    v->y = (x1 * c2 - x2 * c1) * det;
    return 1;
}

/* Moves the corners and texture coordinates as described above. grow: 0 for blended polygons, which must not
   overlap. Returns 0 if the polygon has to be drawn as two triangles, or is empty. */
static int PolygonPlace(Point *points, int count, int grow) {
    Gradient moves[4] = {{0}};
    Gradient u[2], v[2];
    float lowU = points[0].u, highU = lowU, lowV = points[0].v, highV = lowV;
    int isConvex = OutlineGrow(points, count, moves);
    int i;

    if (!isConvex && count == 4) {
        return 0;
    }
    if (!TriangleGradients(points, &u[0], &v[0])) {
        return 0;
    }
    if (count == 4 && !TriangleGradients(points + 1, &u[1], &v[1])) {
        return 0;
    }
    if (!grow) {
        memset(moves, 0, sizeof(moves));
    }
    for (i = 1; i < count; i++) {
        lowU = points[i].u < lowU ? points[i].u : lowU;
        highU = points[i].u > highU ? points[i].u : highU;
        lowV = points[i].v < lowV ? points[i].v : lowV;
        highV = points[i].v > highV ? points[i].v : highV;
    }
    for (i = 0; i < count; i++) {
        points[i].u = CoordinatePlace(points[i].u, lowU, highU, &u[i == 3], &moves[i]);
        points[i].v = CoordinatePlace(points[i].v, lowV, highV, &v[i == 3], &moves[i]);
        points[i].x += moves[i].x;
        points[i].y += moves[i].y;
    }
    return 1;
}

static void RectangleAdd(int code, uint32_t rgb, int x, int y, int w, int h, int uv, int clut) {
    Point points[4];
    float left = x + gOffsetX, top = y + gOffsetY;
    int i;

    if (w <= 0 || h <= 0 || left >= SCREEN_PIXELS_X || top >= gClipBottom || left + w <= 0 || top + h <= gClipTop) {
        return;
    }
    for (i = 0; i < 4; i++) {
        points[i].x = left + (i & 1 ? w : 0);
        points[i].y = top + (i & 2 ? h : 0);
        points[i].u = 0.0f;
        points[i].v = 0.0f;
    }
    if (code & 4) {
        TexturedDraw draw;
        int u = uv & 0xFF, v = uv >> 8 & 0xFF;

        if (!TexturedPrepare(&draw, code, rgb, clut, u, v, u + w - 1, v + h - 1)) {
            return;
        }
        for (i = 0; i < 4; i++) {
            points[i].u = (u + (i & 1 ? w : 0)) * (1.0f / PAGE_SIZE);
            points[i].v = (v + (i & 2 ? h : 0)) * (1.0f / PAGE_SIZE);
        }
        TexturedAdd(&draw, points, 4);
    } else {
        PlainAdd(points, 4, rgb, code & 2 ? gTPage >> 5 & 3 : BLEND_NONE);
    }
}

/* Polygon of 3 or 4 corners. */
static void PolygonAdd(int code, uint32_t rgb, const short (*xy)[2], const u_char (*uv)[2], int count, int clut) {
    Point points[4];
    float minX, maxX, minY, maxY;
    int i;

    minX = minY = 10000.0f;
    maxX = maxY = -10000.0f;
    for (i = 0; i < count; i++) {
        points[i].x = xy[i][0] + gOffsetX;
        points[i].y = xy[i][1] + gOffsetY;
        points[i].u = uv ? uv[i][0] : 0;
        points[i].v = uv ? uv[i][1] : 0;
        minX = points[i].x < minX ? points[i].x : minX;
        maxX = points[i].x > maxX ? points[i].x : maxX;
        minY = points[i].y < minY ? points[i].y : minY;
        maxY = points[i].y > maxY ? points[i].y : maxY;
    }
    /* outside of the screen, or too large for the original GPU, which leaves such polygons out */
    if (maxX <= 0 || minX >= SCREEN_PIXELS_X || maxY <= gClipTop || minY >= gClipBottom || maxX - minX >= 1024.0f
        || maxY - minY >= 512.0f) {
        return;
    }
    if (uv != NULL) {
        TexturedDraw draw;
        int minU = 255, maxU = 0, minV = 255, maxV = 0;

        for (i = 0; i < count; i++) {
            minU = uv[i][0] < minU ? uv[i][0] : minU;
            maxU = uv[i][0] > maxU ? uv[i][0] : maxU;
            minV = uv[i][1] < minV ? uv[i][1] : minV;
            maxV = uv[i][1] > maxV ? uv[i][1] : maxV;
        }
        if (!TexturedPrepare(&draw, code, rgb, clut, minU, minV, maxU, maxV)) {
            return;
        }
        i = draw.blend == BLEND_NONE;
        if (PolygonPlace(points, count, i)) {
            TexturedAdd(&draw, points, count);
        } else if (count == 4) { /* the original draws two triangles, too: 0 1 2 and 1 2 3 */
            Point second[3];

            memcpy(second, points + 1, sizeof(second));
            if (PolygonPlace(points, 3, i)) {
                TexturedAdd(&draw, points, 3);
            }
            if (PolygonPlace(second, 3, i)) {
                TexturedAdd(&draw, second, 3);
            }
        }
    } else {
        PlainAdd(points, count, rgb, code & 2 ? gTPage >> 5 & 3 : BLEND_NONE);
    }
}

/* A line is as thick as a pixel in the direction in which it is not steep, both ends included. */
static void LineAdd(int code, uint32_t rgb, int x0, int y0, int x1, int y1) {
    Point points[4];
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;

    memset(points, 0, sizeof(points));
    if (dx >= dy ? x0 > x1 : y0 > y1) {
        int t = x0;

        x0 = x1;
        x1 = t;
        t = y0;
        y0 = y1;
        y1 = t;
    }
    x0 += gOffsetX;
    x1 += gOffsetX;
    y0 += gOffsetY;
    y1 += gOffsetY;
    if (dx >= dy) {
        /* the ends reach half a pixel further: the pixels are centered on the line */
        float slope = dx ? (float)(y1 - y0) / dx * 0.5f : 0.0f;

        points[0].x = points[2].x = x0;
        points[1].x = points[3].x = x1 + 1;
        points[0].y = y0 - slope;
        points[1].y = y1 + slope;
        points[2].y = points[0].y + 1;
        points[3].y = points[1].y + 1;
    } else {
        float slope = (float)(x1 - x0) / dy * 0.5f;

        points[0].y = points[1].y = y0;
        points[2].y = points[3].y = y1 + 1;
        points[0].x = x0 - slope;
        points[2].x = x1 + slope;
        points[1].x = points[0].x + 1;
        points[3].x = points[2].x + 1;
    }
    PlainAdd(points, 4, rgb, code & 2 ? gTPage >> 5 & 3 : BLEND_NONE);
}

/* ---- Movie pictures ---- */

void *GfxMovieTexture(int w, int h) {
    (void)w;
    (void)h;
    gMovieFilled = gMovieShown == 0;
    if (gMovieTextures[gMovieFilled] == NULL) {
        while ((gMovieTextures[gMovieFilled] = pvr_mem_malloc(MOVIE_TEXTURE_WIDTH * MOVIE_TEXTURE_HEIGHT * 2)) == NULL) {
            if (!TextureEvict()) {
                return NULL;
            }
        }
    }
    MemoryWait(); /* the frame that shows this one may still be drawn */
    return gMovieTextures[gMovieFilled];
}

void GfxMovieFlip(void) {
    gMovieShown = gMovieFilled;
}

void GfxMovieShow(int x, int y, int w, int h) {
    gMovieRect[0] = x;
    gMovieRect[1] = y;
    gMovieRect[2] = w;
    gMovieRect[3] = h;
    gMovieIsBackground = 1;
    GfxMovieFlip();
}

void GfxMovieShowInList(void *ot, int x, int y, int w, int h) {
    static MOVIE_PICTURE pictures[2];
    static int index;
    MOVIE_PICTURE *p = &pictures[index ^= 1];

    setlen(p, 3);
    p->r0 = p->g0 = p->b0 = 0x80;
    p->code = CODE_MOVIE;
    p->x0 = x;
    p->y0 = y;
    p->w = w;
    p->h = h;
    AddPrim(ot, p);
}

void GfxMovieBackground(int r, int g, int b) {
    gMovieColor = r << 16 | g << 8 | b;
}

void GfxMovieEnd(void) {
    int i;

    MemoryWait();
    for (i = 0; i < 2; i++) {
        if (gMovieTextures[i] != NULL) {
            pvr_mem_free(gMovieTextures[i]);
            gMovieTextures[i] = NULL;
        }
    }
    gMovieShown = -1;
    gMovieIsBackground = 0;
    gMovieColor = 0;
}

static void MoviePictureAdd(int x, int y, int w, int h) {
    Material m;
    Point points[4];
    int i;

    if (gMovieShown < 0 || gMovieTextures[gMovieShown] == NULL) {
        return;
    }
    m.list = &gOpaque;
    m.header[0] = HEADER_COMMAND(PVR_LIST_OP_POLY) | HEADER_TEXTURED;
    m.header[1] = HEADER_DEPTH | HEADER_MODE1_TEXTURED;
    m.header[2] = HEADER_BLEND(PVR_BLEND_ONE, PVR_BLEND_ZERO) | HEADER_NO_FOG | PVR_MIPBIAS_NORMAL << 8
                  | HEADER_SHADING(PVR_TXRENV_REPLACE) | PVR_UV_SIZE_512 << 3 | PVR_UV_SIZE_256;
    m.header[3] = PVR_TXRFMT_YUV422 | PVR_TXRFMT_NONTWIDDLED | to_pvr_txr_ptr(gMovieTextures[gMovieShown]);
    for (i = 0; i < 4; i++) {
        points[i].x = x + (i & 1 ? w : 0);
        points[i].y = y + (i & 2 ? h : 0);
        points[i].u = (i & 1 ? w : 0) * (1.0f / MOVIE_TEXTURE_WIDTH);
        points[i].v = (i & 2 ? h : 0) * (1.0f / MOVIE_TEXTURE_HEIGHT);
    }
    StripAdd(&m, points, 4, 0xFFFFFFFF);
}

/* ---- Frame ---- */

static void FrameBegin(void) {
    gClearRequested = 0;
    gFrame++;
    gDepth = 1.0f;
    gOpaque.count = gCutout.count = gBlended.count = 0;
    gOpaque.last[0] = gCutout.last[0] = gBlended.last[0] = 0;
}

static void ListSend(List *list, pvr_list_t type) {
    pvr_list_begin(type);
    if (list->count != 0) {
        if (list->isReversed) {
            HeaderAdd(list);
        }
        pvr_prim(list->isReversed ? &list->data[list->max - list->count] : list->data, list->count * sizeof(Parameter));
    }
    pvr_list_finish();
}

static void FrameEnd(void) {
    if (gClipTop > 0 || gClipBottom < SCREEN_PIXELS_Y) { /* nothing is drawn above and below the drawing area */
        Point points[4];
        int i, part;

        memset(points, 0, sizeof(points));
        gDepth += 1.0f;
        for (part = 0; part < 2; part++) {
            for (i = 0; i < 4; i++) {
                points[i].x = i & 1 ? SCREEN_PIXELS_X : 0;
                points[i].y = part ? (i & 2 ? SCREEN_PIXELS_Y : gClipBottom) : (i & 2 ? gClipTop : 0);
            }
            PlainAdd(points, 4, 0, BLEND_NONE);
        }
    }
    gIsWaiting = 1;
    pvr_wait_ready(); /* the PVR has begun to draw the last frame, its lists are not written any more */
    gIsWaiting = 0;
    gMemoryIsFree = 0;
    pvr_scene_begin();
    ListSend(&gOpaque, PVR_LIST_OP_POLY);
    ListSend(&gCutout, PVR_LIST_PT_POLY);
    ListSend(&gBlended, PVR_LIST_TR_POLY);
    pvr_scene_finish();
}

void GfxMovieDrawFrame(void) {
    FrameBegin();
    gScaleX = OUTPUT_SCALE;
    gClipTop = SCREEN_TOP; /* the lines above and below stay black, as in the game */
    gClipBottom = SCREEN_TOP + SCREEN_HEIGHT;
    pvr_set_bg_color((gMovieColor >> 16) / 255.0f, (gMovieColor >> 8 & 0xFF) / 255.0f, (gMovieColor & 0xFF) / 255.0f);
    if (gMovieIsBackground) {
        MoviePictureAdd(gMovieRect[0], gMovieRect[1], gMovieRect[2], gMovieRect[3]);
    }
    FrameEnd();
}

void GfxVBlank(void) {
    if (gClearRequested) {
        FrameBegin();
        gClipTop = 0;
        gClipBottom = SCREEN_PIXELS_Y;
        pvr_set_bg_color(0.0f, 0.0f, 0.0f);
        FrameEnd();
    }
}

/* Adds one packet. */
static void PacketAdd(u_long *packet) {
    int length = getlen(packet);
    u_long *p = packet + 1;
    uint32_t rgb = p[0] & 0xFFFFFF;
    int code = p[0] >> 24;

    if (length == 0) {
        return;
    }
    rgb = (rgb & 0xFF) << 16 | (rgb & 0xFF00) | rgb >> 16; /* red is the lowest byte */
    switch (code & 0xE0) {
    case 0x20: {
        /* the game uses only polygons with texture and one color: POLY_FT3, POLY_FT4 */
        POLY_FT4 *poly = (POLY_FT4 *)packet;
        short xy[4][2] = {{poly->x0, poly->y0}, {poly->x1, poly->y1}, {poly->x2, poly->y2}, {0, 0}};
        u_char uv[4][2] = {{poly->u0, poly->v0}, {poly->u1, poly->v1}, {poly->u2, poly->v2}, {0, 0}};

        gTPage = poly->tpage; /* also for the sprites that follow */
        if (code & 8) {
            xy[3][0] = poly->x3;
            xy[3][1] = poly->y3;
            uv[3][0] = poly->u3;
            uv[3][1] = poly->v3;
        }
        PolygonAdd(code, rgb, xy, uv, code & 8 ? 4 : 3, poly->clut);
        break;
    }
    case 0x40: {
        LINE_F2 *line = (LINE_F2 *)packet;

        LineAdd(code, rgb, line->x0, line->y0, line->x1, line->y1);
        break;
    }
    case 0x60: {
        SPRT *sprite = (SPRT *)packet;
        int size = code >> 3 & 3; /* 0 = any, 1, 8 or 16 pixels */

        if (!(code & 4)) {
            TILE *tile = (TILE *)packet;

            RectangleAdd(code, rgb, tile->x0, tile->y0, tile->w, tile->h, 0, 0);
        } else if (size == 0) {
            RectangleAdd(code, rgb, sprite->x0, sprite->y0, sprite->w, sprite->h, sprite->u0 | sprite->v0 << 8,
                         sprite->clut);
        } else {
            size = size == 1 ? 1 : size == 2 ? 8 : 16;
            RectangleAdd(code, rgb, sprite->x0, sprite->y0, size, size, sprite->u0 | sprite->v0 << 8, sprite->clut);
        }
        break;
    }
    case 0xE0:
        if (code == 0xE1) {
            gTPage = p[0] & 0x1FF;
        } else if (code == CODE_MOVIE) {
            MOVIE_PICTURE *picture = (MOVIE_PICTURE *)packet;

            MoviePictureAdd(picture->x0 + gOffsetX, picture->y0 + gOffsetY, picture->w, picture->h);
        }
        break;
    }
    /* 10000 packets reach a depth of 3.4: the steps are exact, and far larger than the resolution of the depth */
    gDepth += 1.0f / 4096.0f;
}

#define TAG_ADDRESS 0x00FFFFFF
#define TAG_END 0x00FFFFFF

int DrawOTag(u_long *ot) {
    u_long *p = ot;
#ifdef PROFILE
    uint64_t start = STAT_TIME(), built, ready;
    pvr_stats_t stats;

    gStatTiles = gStatPages = gStatEvicted = gStatPalettes = 0;
#endif

    FrameBegin();
#ifdef PROFILE
    ready = STAT_TIME();
#endif
    if (gMovieIsBackground) {
        MoviePictureAdd(gMovieRect[0], gMovieRect[1], gMovieRect[2], gMovieRect[3]);
        gDepth += 1.0f / 4096.0f;
    }
    for (;;) {
        u_long next = *p & TAG_ADDRESS;

        PacketAdd(p);
        if (next == TAG_END) {
            break;
        }
        p = (u_long *)(((u_long)ot & ~TAG_ADDRESS) | next); /* all memory has the same upper 8 bits */
    }
#ifdef PROFILE
    built = STAT_TIME();
#endif
    FrameEnd();
#ifdef PROFILE
    pvr_get_stats(&stats);
    gGfxStats.wait = ready - start;
    gGfxStats.build = built - ready;
    gGfxStats.send = STAT_TIME() - built;
    gGfxStats.tiles = gStatTiles;
    gGfxStats.pages = gStatPages;
    gGfxStats.evicted = gStatEvicted;
    gGfxStats.palettes = gStatPalettes;
    gGfxStats.parameters = gOpaque.count + gCutout.count + gBlended.count;
    gGfxStats.textureBytes = pvr_mem_available();
    gGfxStats.renderTime = stats.rnd_last_time / 1000;
#endif
    return 0;
}

/* ---- Environments ---- */

void SetDispMask(int mask) {
    GfxShowDisplay(mask);
}

DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h) {
    memset(env, 0, sizeof(*env));
    env->clip.x = env->ofs[0] = x;
    env->clip.y = env->ofs[1] = y;
    env->clip.w = w;
    env->clip.h = h;
    env->tpage = GetTPage(0, 0, 640, 0);
    env->dtd = 1;
    return env;
}

DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h) {
    memset(env, 0, sizeof(*env));
    env->disp.x = x;
    env->disp.y = y;
    env->disp.w = w;
    env->disp.h = h;
    return env;
}

/* The two frame buffers of the original stand one above the other. The PVR has its own, so only the place of
   the drawing area in the picture matters. */
DRAWENV *PutDrawEnv(DRAWENV *env) {
    int top = env->clip.y >= SCREEN_PIXELS_Y ? SCREEN_PIXELS_Y : 0;

    gOffsetX = env->ofs[0];
    gOffsetY = env->ofs[1] - top;
    gClipTop = env->clip.y - top;
    gClipBottom = gClipTop + env->clip.h;
    gTPage = env->tpage;
    if (env->isbg) {
        pvr_set_bg_color(env->r0 / 255.0f, env->g0 / 255.0f, env->b0 / 255.0f);
    } else {
        pvr_set_bg_color(0.0f, 0.0f, 0.0f);
    }
    return env;
}

DISPENV *PutDispEnv(DISPENV *env) {
    gScaleX = OUTPUT_SCALE * SCREEN_PIXELS_X / env->disp.w;
    return env;
}

/* ---- Packets ---- */

u_long *ClearOTag(u_long *ot, int n) {
    int i;

    for (i = 0; i < n - 1; i++) {
        ot[i] = (u_long)&ot[i + 1] & TAG_ADDRESS;
    }
    ot[n - 1] = TAG_END;
    return ot;
}

void AddPrim(void *ot, void *p) {
    addPrim(ot, p);
}

void AddPrims(void *ot, void *p0, void *p1) {
    addPrims(ot, p0, p1);
}

void SetPolyFT3(void *p) {
    setPolyFT3(p);
}

void SetPolyFT4(void *p) {
    setPolyFT4(p);
}

void SetSprt(void *p) {
    setSprt(p);
}

void SetSprt16(void *p) {
    setSprt16(p);
}

void SetTile(void *p) {
    setTile(p);
}

void SetSemiTrans(void *p, int abe) {
    setSemiTrans(p, abe);
}

void SetShadeTex(void *p, int tge) {
    setShadeTex(p, tge);
}

/* The game never uses a texture window. */
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw) {
    (void)tw;
    setlen(p, 2);
    p->code[0] = 0xE1000000 | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
    p->code[1] = 0;
}

u_short GetTPage(int tp, int abr, int x, int y) {
    return getTPage(tp, abr, x, y);
}

u_short GetClut(int x, int y) {
    return getClut(x, y);
}
