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
   - Pictures that the disc has in double resolution (gfx_hd.c) become textures in
     cells of 64 x 64 texels of the game, 128 x 128 in the texture. Polygons are cut
     at the borders of the cells. Everything else is the same.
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
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "psyq/libgpu.h"
#include "gfx_dc.h"
#include "gfx_hd.h"
#include "hd_files.h"
#include "platform_dc.h"
#include "video_memory.h"

#define PAGE_UNIT 64 /* a page starts at a multiple of this, in texels of 16 bits */
#define PAGE_SIZE 256
#define TILE_COUNT 16 /* in each direction of a page */
#define PAGE_TILES (TILE_COUNT * TILE_COUNT)

/* size of the screen in the coordinates of the game, and pixels of the PVR for each of them */
#define SCREEN_PIXELS_X 320
#define SCREEN_PIXELS_Y 240
#define SCREEN_TOP 8 /* the drawing area of the game, as in game/main.h */
#define SCREEN_HEIGHT 224
#define OUTPUT_SCALE 2.0f

/* ---- Texture area ---- */

uint16_t gTexels[AREA_HEIGHT][AREA_WIDTH] __attribute__((aligned(32)));

/* a page in video memory */
typedef struct {
    pvr_ptr_t memory; /* NULL: entry is free */
    pvr_ptr_t other;  /* a second place for pages that change often, or NULL; see TextureMakeWritable */
    TextureKind kind;
    short x, y;      /* place in the texture area */
    u_short clut;    /* name of the palette (GetClut), only TEXTURE_CLUT4 and 8 */
    short clutDirty; /* the palette may have changed */
    int lastFrame;     /* frame that used it last */
    int frameBefore;   /* and the one before that */
    int otherFrame;    /* frame that used the other place last */
    int writableFrame; /* the frame for which the PVR does not read this place any more */
    int changes;       /* number of changes of tiles that were in use */
    int isChanged;     /* there was one since the last frame that used the page */
    uint32_t valid[PAGE_TILES / 32];
    uint32_t otherValid[PAGE_TILES / 32]; /* the same for the other place */
    uint32_t used[PAGE_TILES / 32];       /* tiles of this place that were valid once: the PVR may read them */
    uint32_t opaque[PAGE_TILES / 32]; /* kinds with colors: no transparent texel in the tile */
    uint32_t empty[PAGE_TILES / 32];  /* and: only transparent ones */
    uint16_t usedColors[PAGE_TILES];  /* TEXTURE_PAL4: bit for each color number in the tile */
    uint16_t colors[256];             /* palette used for the conversion */
} Texture;

#define CHANGES_OFTEN 64 /* number of changed tiles from which on a page is treated as one that changes often */

#define TEXTURE_MAX 72
static Texture gTextures[TEXTURE_MAX];
static uint16_t gTileOffset[PAGE_TILES]; /* place of a tile in the twiddled order */

const int kTexelShift[] = {2, 1, 1, 2, 0};
const int kMemoryBits[] = {4, 8, 16, 16, 16};

/* ---- Cells: textures in double resolution ---- */

#define CELL_SIZE 64 /* texels of the game in each direction */
#define CELL_TEXELS (2 * CELL_SIZE)
#define CELL_TILES (CELL_SIZE / TILE_SIZE)
#define HD_TILE_TEXELS (2 * TILE_SIZE)

typedef struct {
    pvr_ptr_t memory; /* NULL: entry is free */
    uint32_t key;     /* kind and place, see CELL_KEY; kinds with colors: also the palette */
    short next;       /* the next one with the same hash, or free one; -1 = none */
    uint16_t opaque;  /* bit for each tile: no transparent texel; not for TEXTURE_PAL4 */
    uint16_t known;   /* bit for each tile: TEXTURE_PAL4: usedColors has all numbers, otherwise only 0;
                         TEXTURE_PAL8: opaque is right for the palette of colorsVersion */
    uint16_t written; /* bit for each tile: it was converted once, so the PVR may read it */
    int lastFrame;    /* frame that used it last */
    int frameBefore;  /* and the one before that */
    uint32_t colorsVersion;               /* of the palette used for the conversion, or for opaque */
    uint32_t changes[CELL_TILES * CELL_TILES]; /* number of the last change of the tile, 0 = never converted */
    uint16_t usedColors[CELL_TILES * CELL_TILES];
} Cell;

/* x, y: place in cells */
#define CELL_KEY(kind, clut, x, y) ((uint32_t)(clut) << 16 | (kind) << 12 | (y) << 8 | (x))
#define CELL_MAX 640
#define CELL_HASHES 256
#define CELL_HASH(key) (((key) ^ (key) >> 8 ^ (key) >> 16 ^ (key) >> 20) & (CELL_HASHES - 1))
static Cell *gCells; /* NULL: the disc has no pictures in double resolution */
static short gCellHashes[CELL_HASHES];
static short gCellFree; /* first free one, -1 = none */

/* palettes of the cells with 8 bits per texel, and of those whose colors are stored in the texture */
typedef struct {
    int clut; /* with CELL_COLORS_16 for a palette of 16 colors; -1 = free */
    short dirty;
    int lastFrame;
    uint32_t version;      /* another one after each change */
    int transparent;       /* number of transparent colors besides color 0 */
    uint16_t source[256];
    uint32_t colors[256]; /* ARGB1555, each one twice */
} CellColors;

#define CELL_COLORS_16 0x8000
#define CELL_COLORS_MAX 32
static CellColors *gCellColors;

/* The palette of 256 colors that gets banks although nothing is blended, -1 = none yet. That saves half of the texture
   memory and most of the time for the conversion, but there is room for only one: the first one that a stage or menu
   uses, which is that of the picture in the background. */
static int gBankClut = -1;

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
/* bank in which a palette was found last, by PALETTE_HASH; it may have another one now */
static uint8_t gPaletteHints[64];
#define PALETTE_HASH(key) (((key) ^ (key) >> 6 ^ (key) >> 12) & 63)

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

/* The largest frames of the game have about 2000 parameters in all lists together. */
#define OPAQUE_MAX 2500
#define CUTOUT_MAX 5000
#define BLENDED_MAX 2500
static Parameter gOpaqueData[OPAQUE_MAX];
static Parameter gCutoutData[CUTOUT_MAX];
static Parameter gBlendedData[BLENDED_MAX];

/* The PVR keeps at most 3 words for each strip and 6 for each vertex: 84 bytes for a strip of 3 vertices, which are 96
   bytes here if the header is the same as before. So this holds everything that fits into the lists. The rest of the
   video memory is for textures. */
#define VERTEX_BUFFER_SIZE (((OPAQUE_MAX + CUTOUT_MAX + BLENDED_MAX) * 28 + 0x7FFF) & ~0x7FFF)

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
static int gMovieFrames[2];  /* frame that used each one last */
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
#include <malloc.h>
struct {
    int wait, build, send;     /* microseconds: for the PVR, for making the lists, for sending them */
    int tiles, pages, evicted; /* converted tiles, new textures, freed textures */
    int palettes;              /* written palette banks */
    int parameters;            /* vertices and headers */
    int textureBytes;          /* free texture memory */
    int renderTime;            /* microseconds of the PVR for the frame before */
    int hdTiles;               /* converted tiles in double resolution */
    int hdLoads;               /* groups of pictures read from the disc since the start */
    int usedBytes;             /* texture memory used by this frame */
    int freeMemory;            /* main memory that malloc can still give */
    int opaqueParameters, cutoutParameters, blendedParameters;
    int banks4, banks8, colors8; /* used by this frame: palettes in the PVR, and in the texels of cells */
    int polygons, thin, runs, runsMax; /* polygons, thin ones (ThinRuns), their rectangles, and the most of one */
} gGfxStats;
static int gStatHdTiles, gStatUsedBytes, gStatWait;
static int gStatPolygons, gStatThin, gStatRuns, gStatRunsMax;
static int gStatTiles, gStatPages, gStatEvicted, gStatPalettes;
#define STAT_COUNT(counter) ((counter)++)
#define STAT_TIME() timer_us_gettime64()
#else
#define STAT_COUNT(counter) ((void)0)
#endif

/* ---- Start ---- */

static asic_evt_handler_entry_t gRenderDoneHandler; /* that of KallistiOS */
static volatile int gIsWaiting;
/* A scene is what is sent to the PVR; the last frame may be sent again (GfxVBlank). At most two are not finished. */
static volatile int gScenesSent;
static volatile int gScenesFinished;
static volatile int gSceneFrames[4]; /* the frame (gFrame) of a scene, by its number & 3 */
static volatile int gFrameDrawn;     /* the PVR reads nothing any more that only this frame and those before it used */

static void FrameDrawnUpdate(void) {
    if (gScenesFinished == gScenesSent) {
        gFrameDrawn = gSceneFrames[(gScenesSent - 1) & 3];
    } else {
        gFrameDrawn = gSceneFrames[gScenesFinished & 3] - 1;
    }
}

/* The handler of KallistiOS wakes the threads that wait for the end of the
   drawing, but they would run only at the next timer interrupt, up to 10 ms later. */
static void RenderDoneInterrupt(uint32_t code, void *data) {
    if (gScenesFinished != gScenesSent) {
        gScenesFinished++;
        FrameDrawnUpdate();
    }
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

/* Before a change of a texture or palette that this frame used last: the PVR may still draw it, or not even have begun.
   Everything that is not used by such a frame can be changed at once. */
static void SceneWait(int frame) {
    if (frame > gFrameDrawn) {
        int sent = gScenesSent;
#ifdef PROFILE
        uint64_t start = STAT_TIME();
#endif

        RenderWait();
        if (gScenesFinished - sent < 0) { /* never, unless the PVR has left out an interrupt */
            irq_disable_scoped();

            gScenesFinished = sent;
            FrameDrawnUpdate();
        }
#ifdef PROFILE
        gStatWait += STAT_TIME() - start;
#endif
    }
}

/* For GfxVBlank: */
static volatile int gSentAtBlank;     /* gScenesSent at the last vertical blank */
static volatile int gFinishedAtBlank; /* and gScenesFinished */
static volatile int gIsBuilding;      /* the lists are being made */
static volatile int gCanRepeat;       /* the lists and their textures are still those of the last frame */

/* Called in the interrupt of the vertical blank, after KallistiOS has switched to the new picture.
   The register for the address of the next drawing then still has the address of the picture on the screen, until the
   next scene begins. Without framebuffer emulation Flycast compares the two when it has drawn a scene, and if they are
   equal it shows the picture at once, but it also does so at the switch. If its drawing is a little late, each picture
   is shown twice, waits twice for the display, and the game runs at 30 Hz from then on. So the register gets its next
   value here already. For the PVR this changes nothing: it reads the register when a scene begins. */
void GfxBlankBegin(void) {
    static uint32_t shown;
    uint32_t now = PVR_GET(PVR_FB_ADDR);

    if (now != shown) {
        if (PVR_GET(PVR_RENDER_ADDR) == now) {
            PVR_SET(PVR_RENDER_ADDR, shown);
        }
        shown = now;
    }
    gSentAtBlank = gScenesSent;
    gFinishedAtBlank = gScenesFinished;
}

static void GfxShowDisplay(int on) {
    /* bit 3: the border color instead of the picture */
    if (on) {
        PVR_SET(PVR_VIDEO_CFG, PVR_GET(PVR_VIDEO_CFG) & ~8);
    } else {
        PVR_SET(PVR_VIDEO_CFG, PVR_GET(PVR_VIDEO_CFG) | 8);
    }
}

/* 640 x 480 pixels: progressive on VGA, else interlaced. The entry of KallistiOS for VGA starts the picture 4 pixels
   too far right (at 172), so that the left edge is black and the right one is cut off. */
#define VGA_BITMAP_X 0xA8 /* as official software has it; for television it is 0xA4, as in KallistiOS */

static void DisplayModeSet(void) {
    vid_set_mode(DM_640x480, PM_RGB565);
    if (vid_mode->cable_type == CT_VGA) {
        vid_mode_t mode = *vid_mode;

        mode.bitmapx = VGA_BITMAP_X;
        vid_set_mode_ex(&mode);
    }
}

/* Loads the index of the pictures in double resolution, if the disc has any. */
static void CellsInit(void) {
    Cell *cells;
    int i;

    if (!HdAreaInit()) {
        return;
    }
    cells = calloc(CELL_MAX, sizeof(Cell));
    gCellColors = calloc(CELL_COLORS_MAX, sizeof(CellColors));
    if (cells == NULL || gCellColors == NULL) {
        return;
    }
    for (i = 0; i < CELL_HASHES; i++) {
        gCellHashes[i] = -1;
    }
    for (i = 0; i < CELL_MAX; i++) {
        cells[i].next = i + 1 < CELL_MAX ? i + 1 : -1;
    }
    for (i = 0; i < CELL_COLORS_MAX; i++) {
        gCellColors[i].clut = -1;
        gCellColors[i].lastFrame = -1;
    }
    gCells = cells;
}

void GfxInit(void) {
    pvr_init_params_t params = {
        {PVR_BINSIZE_32, PVR_BINSIZE_0, PVR_BINSIZE_32, PVR_BINSIZE_0, PVR_BINSIZE_32},
        VERTEX_BUFFER_SIZE,
        0,          /* no DMA */
        0,          /* no antialiasing */
        1,          /* blended polygons in the order of the list */
        2,          /* spare sets of bins for tiles with many polygons */
        0,
    };
    int x, y, bit;
    int i;

    DisplayModeSet();
    pvr_init(&params);
    VideoMemoryInit();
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
    CellsInit();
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
                uint32_t bit = 1u << (tile & 31);

                if (t->valid[tile >> 5] & bit) {
                    t->valid[tile >> 5] &= ~bit;
                    t->changes++;
                    t->isChanged = 1;
                }
                t->otherValid[tile >> 5] &= ~bit;
            }
        }
    }
    if (gCells != NULL) {
        for (i = 0; i < CELL_COLORS_MAX; i++) {
            CellColors *p = &gCellColors[i];
            int clutX = (p->clut & 0x3F) << 4;
            int clutY = p->clut >> 6 & 0x1FF;

            if (y <= clutY && clutY < y + h && x < clutX + 256 && clutX < x + w) {
                p->dirty = 1;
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
    int first = -1, last = 0; /* rows that differ from what is there */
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
        uint16_t *dest = &gTexels[rect->y + y][rect->x];

        if (memcmp(dest, src, w * 2) != 0) {
            memcpy(dest, src, w * 2);
            first = first < 0 ? y : first;
            last = y;
        }
        src += rect->w;
    }
    if (first >= 0) {
        TexelsChanged(rect->x, rect->y + first, w, last - first + 1);
    }
    if (gCells != NULL) {
        HdAreaChanged(rect->x, rect->y, w, h, first, last, p, rect->w, rect->h);
    }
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
    if (gCells != NULL && right > rect->x && bottom > rect->y) {
        HdAreaChanged(rect->x, rect->y, right - rect->x, bottom - rect->y, 0, bottom - rect->y - 1, NULL, 0, 0);
        if (right - rect->x >= SCREEN_PIXELS_X && bottom - rect->y >= SCREEN_PIXELS_Y) { /* a stage or menu begins */
            gBankClut = -1;
            HdFilesRetry();
        }
    }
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

    for (i = 0; i < count; i++) {
        pvr_set_pal_entry(bank * 16 + i, ColorTo8888(colors[i], blend));
    }
}

/* Returns the number of the first palette bank with these colors, filled if
   necessary, or -1 if all are used by this frame. banks: 1 or 16. A bank whose
   colors have changed while the PVR still draws with the old ones stays as it is,
   and the new ones go to another bank if there is one. */
static int PaletteFind(int clut, int blend, int banks) {
    int key = (clut & 0x7FFF) | blend << 16;
    int step = banks;
    int best = -1;
    int bestFrame = gFrame;
    int changed = -1;    /* the bank with the old colors */
    int changedFrame = 0;
    uint16_t *src = ClutTexels(clut);
    PaletteBank *p;
    int i, j;

    i = gPaletteHints[PALETTE_HASH(key)];
    if (gPalettes[i].key != key || gPalettes[i].banks != banks) {
        i = 0;
    }
    for (; i < PALETTE_BANKS; i += step) {
        p = &gPalettes[i];
        if (p->key == key && p->banks == banks) {
            uint16_t *copy = banks == 1 ? p->colors : gPalette8Colors[i / 16];

            gPaletteHints[PALETTE_HASH(key)] = i;
            if (p->dirty) {
                p->dirty = 0;
                if (memcmp(copy, src, banks * 32) != 0) {
                    changed = best = i;
                    changedFrame = p->lastFrame;
                    if (changedFrame <= gFrameDrawn) {
                        bestFrame = changedFrame;
                        goto fill;
                    }
                    break;
                }
            }
            p->lastFrame = gFrame;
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
    if (changed >= 0) {
        if (best < 0 || bestFrame > gFrameDrawn) {
            best = changed;
            bestFrame = changedFrame;
            goto fill;
        }
        gPalettes[changed].key = -1;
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
    }
    p = &gPalettes[best];
    p->key = key;
    p->banks = banks;
    p->dirty = 0;
fill:
    STAT_COUNT(gStatPalettes);
    SceneWait(bestFrame);
    p = &gPalettes[best];
    for (j = 0; j < banks; j++) {
        p[j].lastFrame = gFrame;
    }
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
#define TEXEL_PAIR(upper, lower) (all &= (upper) & (lower), any |= (upper) | (lower), (upper) | (lower) << 16)

/* What the texels of a tile are */
enum { TILE_EMPTY, TILE_MIXED, TILE_OPAQUE }; /* only transparent ones, both, none */

/* Kinds that are stored with colors. Returns what the tile is. It is read in the order of the texture, 4 x 4 texels at
   a time. */
static int TileConvertColors(TextureKind kind, const uint16_t *src, const uint16_t *colors, uint32_t *dest) {
    uint32_t all = 0x8000, any = 0;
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
    return all != 0 ? TILE_OPAQUE : any == 0 ? TILE_EMPTY : TILE_MIXED;
}

/* The PVR may still draw a frame with the pictures that were in a page before. Pages that change often have a second
   place for this case, and the frames use them in turn: so the game does not have to wait for the PVR when that needs
   nearly the whole time between two vertical blanks (staff roll). Returns 0 if the PVR reads the other place, too, or
   there is none. */
static int TextureSwitch(Texture *t) {
    uint32_t valid[PAGE_TILES / 32];
    pvr_ptr_t memory = t->memory;

    if (t->other == NULL) {
        if (t->changes < CHANGES_OFTEN) {
            return 0;
        }
        t->other = VideoMemoryAlloc(PAGE_SIZE * PAGE_SIZE * kMemoryBits[t->kind] / 8);
        if (t->other == NULL) {
            return 0;
        }
        t->otherFrame = 0;
        memset(t->otherValid, 0, sizeof(t->otherValid));
    }
    if (t->otherFrame > gFrameDrawn) {
        return 0;
    }
    t->memory = t->other;
    t->other = memory;
    t->otherFrame = t->frameBefore;
    memcpy(valid, t->valid, sizeof(valid));
    memcpy(t->valid, t->otherValid, sizeof(valid));
    memcpy(t->otherValid, valid, sizeof(valid));
    memset(t->used, 0xFF, sizeof(t->used));
    t->writableFrame = gFrame;
    return 1;
}

/* Before a tile is written. Returns 1 if the page is at its other place now. */
static int TextureMakeWritable(Texture *t, int tile) {
    if (t->writableFrame == gFrame || (t->frameBefore > gFrameDrawn && !(t->used[tile >> 5] & 1u << (tile & 31)))) {
        return 0;
    }
    if (t->frameBefore > gFrameDrawn) {
        if (TextureSwitch(t)) {
            t->otherFrame = gFrame; /* packets before this one may use it */
            return 1;
        }
        SceneWait(t->frameBefore);
    }
    t->writableFrame = gFrame;
    return 0;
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
    default: {
        int state = TileConvertColors(t->kind, src, t->colors, buffer);

        t->opaque[tile >> 5] &= ~bit;
        t->empty[tile >> 5] &= ~bit;
        if (state == TILE_OPAQUE) {
            t->opaque[tile >> 5] |= bit;
        } else if (state == TILE_EMPTY) {
            t->empty[tile >> 5] |= bit;
        }
        break;
    }
    }
    pvr_sq_load((uint8_t *)t->memory + gTileOffset[tile] * size, buffer, size, PVR_DMA_VRAM64);
    t->valid[tile >> 5] |= bit;
    t->used[tile >> 5] |= bit;
    STAT_COUNT(gStatTiles);
}

static void CellFree(int number) {
    Cell *cell = &gCells[number];
    short *link = &gCellHashes[CELL_HASH(cell->key)];

    while (*link != number) {
        link = &gCells[*link].next;
    }
    *link = cell->next;
    cell->next = gCellFree;
    gCellFree = number;
    SceneWait(cell->lastFrame);
    VideoMemoryFree(cell->memory);
    cell->memory = NULL;
}

static void TextureFree(Texture *t) {
    SceneWait(t->otherFrame > t->lastFrame ? t->otherFrame : t->lastFrame);
    VideoMemoryFree(t->memory);
    if (t->other != NULL) {
        VideoMemoryFree(t->other);
        t->other = NULL;
    }
    t->memory = NULL;
}

/* Frees the texture that was not used for the longest time. Returns 0 if all are used by this frame. */
static int TextureEvict(void) {
    int oldest = -1; /* number of a texture, or of a cell + TEXTURE_MAX */
    int oldestFrame = gFrame;
    int i;

    for (i = 0; i < TEXTURE_MAX; i++) {
        if (gTextures[i].memory != NULL && gTextures[i].lastFrame < oldestFrame) {
            oldestFrame = gTextures[i].lastFrame;
            oldest = i;
        }
    }
    if (gCells != NULL) {
        for (i = 0; i < CELL_MAX; i++) {
            if (gCells[i].memory != NULL && gCells[i].lastFrame < oldestFrame) {
                oldestFrame = gCells[i].lastFrame;
                oldest = i + TEXTURE_MAX;
            }
        }
    }
    if (oldest < 0) {
        return 0;
    }
    if (oldest >= TEXTURE_MAX) {
        CellFree(oldest - TEXTURE_MAX);
    } else {
        TextureFree(&gTextures[oldest]);
    }
    STAT_COUNT(gStatEvicted);
    return 1;
}

/* Returns room for a texture, NULL if everything is used by this frame. */
static pvr_ptr_t TextureAlloc(int size) {
    pvr_ptr_t memory;

    while ((memory = VideoMemoryAlloc(size)) == NULL) {
        if (!TextureEvict()) {
            return NULL;
        }
    }
    return memory;
}

/* Returns the page as a texture of this kind, without looking at its tiles; NULL if there is no room. */
static Texture *TextureFind(TextureKind kind, int x, int y, int clut) {
    static uint8_t last[64]; /* where the texture with this place and palette was found, by a hash */
    int hash = (x / PAGE_UNIT ^ y >> 4 ^ clut ^ clut >> 6) & 63;
    Texture *t = &gTextures[last[hash]];
    Texture *free = NULL;
    int hasColors = kind == TEXTURE_CLUT8 || kind == TEXTURE_CLUT4;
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
                for (free = NULL; free == NULL;) { /* cells may be older */
                    if (!TextureEvict()) {
                        return NULL;
                    }
                    for (i = 0; i < TEXTURE_MAX; i++) {
                        if (gTextures[i].memory == NULL) {
                            free = &gTextures[i];
                        }
                    }
                }
            }
            t = free;
            t->memory = TextureAlloc(PAGE_SIZE * PAGE_SIZE * kMemoryBits[kind] / 8);
            if (t->memory == NULL) {
                return NULL;
            }
            STAT_COUNT(gStatPages);
            t->kind = kind;
            t->x = x;
            t->y = y;
            t->clut = clut;
            t->clutDirty = hasColors;
            t->changes = t->isChanged = 0;
            t->lastFrame = t->otherFrame = t->writableFrame = 0;
            memset(t->valid, 0, sizeof(t->valid));
            memset(t->used, 0, sizeof(t->used));
            memset(t->colors, 0, sizeof(t->colors));
        }
        last[hash] = t - gTextures;
    }
    if (t->lastFrame != gFrame) {
#ifdef PROFILE
        gStatUsedBytes += PAGE_SIZE * PAGE_SIZE * kMemoryBits[kind] / 8;
#endif
        t->frameBefore = t->lastFrame;
        t->lastFrame = gFrame;
        if (t->isChanged) { /* before the first packet: later the PVR would need both places for this frame */
            t->isChanged = 0;
            if (t->frameBefore > gFrameDrawn) {
                TextureSwitch(t);
            }
        }
    }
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
            memset(t->otherValid, 0, sizeof(t->otherValid));
        }
    }
    return t;
}

/* transparent: bits of the transparent colors for TEXTURE_PAL4 */
static int TileState(const Texture *t, int tile, int transparent) {
    uint32_t bit = 1u << (tile & 31);

    switch (t->kind) {
    case TEXTURE_PAL4:
        return (t->usedColors[tile] & transparent) == 0  ? TILE_OPAQUE
               : (t->usedColors[tile] & ~transparent) == 0 ? TILE_EMPTY
                                                           : TILE_MIXED;
    case TEXTURE_PAL8: /* only for blended packets, which do not need to know it */
        return TILE_MIXED;
    default:
        return t->opaque[tile >> 5] & bit ? TILE_OPAQUE : t->empty[tile >> 5] & bit ? TILE_EMPTY : TILE_MIXED;
    }
}

/* Converts the tiles of the texels u0 to u1, v0 to v1 (both included) that are not up to date. Returns what all of
   them together are. */
static int TexturePrepare(Texture *t, int u0, int v0, int u1, int v1, int transparent) {
    int states = 0; /* bit for each one that occurs */
    int row, column;

again:
    for (row = v0 >> 4; row <= v1 >> 4; row++) {
        for (column = u0 >> 4; column <= u1 >> 4; column++) {
            int c = column & (TILE_COUNT - 1);
            int r = row & (TILE_COUNT - 1);
            int tile = r * TILE_COUNT + c;

            if (!(t->valid[tile >> 5] & 1u << (tile & 31))) {
                if (TextureMakeWritable(t, tile)) {
                    goto again; /* the tiles before this one may be out of date in the other place */
                }
                TileUpload(t, c, r);
            }
            states |= 1 << TileState(t, tile, transparent);
        }
    }
    return states == 1 << TILE_OPAQUE ? TILE_OPAQUE : states == 1 << TILE_EMPTY ? TILE_EMPTY : TILE_MIXED;
}

/* ---- Cells ---- */

/* The colors of a palette for the cells, up to date. */
static CellColors *CellColorsFind(TextureKind kind, int clut) {
    static uint32_t version;
    static uint8_t last[64]; /* where the palette was found, by a hash */
    int hash = (clut ^ clut >> 6) & 63;
    CellColors *found = NULL;
    uint16_t *source = ClutTexels(clut);
    int count = 256;
    int i;

    if (kind == TEXTURE_CLUT4) {
        clut |= CELL_COLORS_16;
        count = 16;
    }

    for (i = gCellColors[last[hash]].clut == clut ? last[hash] : 0; i < CELL_COLORS_MAX; i++) {
        CellColors *p = &gCellColors[i];

        if (p->clut == clut) {
            found = p;
            break;
        }
        if (found == NULL || p->lastFrame < found->lastFrame) {
            found = p;
        }
    }
    last[hash] = found - gCellColors;
    found->lastFrame = gFrame;
    if (found->clut != clut) {
        found->clut = clut;
        found->dirty = 0;
    } else {
        if (!found->dirty) {
            return found;
        }
        found->dirty = 0;
        if (memcmp(found->source, source, count * 2) == 0) {
            return found;
        }
    }
    found->version = ++version;
    found->transparent = 0;
    memset(found->source, 0, sizeof(found->source));
    memcpy(found->source, source, count * 2);
    for (i = 0; i < 256; i++) {
        found->colors[i] = ColorTo1555(found->source[i]) * 0x00010001u; /* signed, it would overflow */
        if (i != 0 && i < count && found->source[i] == 0) {
            found->transparent++;
        }
    }
    return found;
}

/* Returns the cell, without looking at its tiles; NULL if there is no room. */
static Cell *CellFind(uint32_t key) {
    static int last;
    int hash = CELL_HASH(key);
    TextureKind kind = key >> 12 & 0xF;
    Cell *cell;
    int number;

    if (gCells[last].key != key || gCells[last].memory == NULL) {
        for (number = gCellHashes[hash]; number >= 0 && gCells[number].key != key; number = gCells[number].next) {
        }
        if (number < 0) {
            pvr_ptr_t memory = TextureAlloc(CELL_TEXELS * CELL_TEXELS * kMemoryBits[kind] / 8);

            if (memory == NULL) {
                return NULL;
            }
            while (gCellFree < 0) {
                if (!TextureEvict()) {
                    VideoMemoryFree(memory);
                    return NULL;
                }
            }
            number = gCellFree;
            cell = &gCells[number];
            gCellFree = cell->next;
            memset(cell, 0, sizeof(*cell));
            cell->memory = memory;
            cell->key = key;
            cell->next = gCellHashes[hash];
            gCellHashes[hash] = number;
            STAT_COUNT(gStatPages);
        }
        last = number;
    }
    cell = &gCells[last];
#ifdef PROFILE
    if (cell->lastFrame != gFrame) {
        gStatUsedBytes += CELL_TEXELS * CELL_TEXELS * kMemoryBits[kind] / 8;
    }
#endif
    if (cell->lastFrame != gFrame) {
        cell->frameBefore = cell->lastFrame;
        cell->lastFrame = gFrame;
    }
    return cell;
}

/* Number of the last change of a tile at x, y (texels of 16 bits). */
static uint32_t TileChange(int x, int y, int shift) {
    const uint32_t *p = &gBlockChanges[BLOCK_NUMBER(x, y)];
    uint32_t change = p[0];

    switch (shift) {
    case 0:
        change = p[2] > change ? p[2] : change;
        change = p[3] > change ? p[3] : change;
        /* fall through */
    case 1:
        change = p[1] > change ? p[1] : change;
        break;
    }
    return change;
}

/* Converts the tiles of the texels u0 to u1, v0 to v1 (in the cell, both included) that are not up to date. x, y:
   place of the cell. Returns 1 if none of them has transparent texels; transparent: bits of the transparent colors for
   TEXTURE_PAL4, colors: for the other kinds with a palette, NULL if it is blended. */
static int CellPrepare(Cell *cell, TextureKind kind, int x, int y, int u0, int v0, int u1, int v1, int transparent,
                       CellColors *colors) {
    static uint32_t buffer[HD_TILE_TEXELS * HD_TILE_TEXELS * 2 / 4] __attribute__((aligned(32)));
    int shift = kTexelShift[kind];
    int size = HD_TILE_TEXELS * HD_TILE_TEXELS * kMemoryBits[kind] / 8;
    int opaque = 1;
    int row, column;

    if (colors != NULL && cell->colorsVersion != colors->version) {
        cell->colorsVersion = colors->version;
        cell->known = 0;
        if (kind != TEXTURE_PAL8) {
            memset(cell->changes, 0, sizeof(cell->changes));
        }
    }
    for (row = v0 / TILE_SIZE; row <= v1 / TILE_SIZE; row++) {
        for (column = u0 / TILE_SIZE; column <= u1 / TILE_SIZE; column++) {
            int tile = row * CELL_TILES + column;
            int tileX = x + (column * TILE_SIZE >> shift), tileY = y + row * TILE_SIZE;
            uint32_t change = TileChange(tileX, tileY, shift) + 1; /* never 0 */
            int bit = 1 << tile;

            if (cell->changes[tile] != change) {
                int result = HdTileConvert(kind, tileX, tileY, colors != NULL ? colors->colors : NULL, buffer);

                if (cell->written & bit) { /* else no frame before this one shows the tile */
                    SceneWait(cell->frameBefore);
                }
                cell->written |= bit;
                pvr_sq_load((uint8_t *)cell->memory + gTileOffset[row * TILE_COUNT + column] * size, buffer, size,
                            PVR_DMA_VRAM64);
                cell->changes[tile] = change;
                cell->usedColors[tile] = result;
                cell->known &= ~bit;
                cell->opaque = result ? cell->opaque | bit : cell->opaque & ~bit;
                STAT_COUNT(gStatHdTiles);
            }
            if (kind == TEXTURE_PAL4) {
                if ((transparent & ~1) && !(cell->known & bit)) {
                    cell->known |= bit;
                    cell->usedColors[tile] = HdTileColors(tileX, tileY);
                }
                if (cell->usedColors[tile] & transparent) {
                    opaque = 0;
                }
                continue;
            }
            if (kind == TEXTURE_PAL8 && colors != NULL && !(cell->known & bit)) {
                int isOpaque = !cell->usedColors[tile] || colors->colors[0] != 0;

                if (isOpaque && colors->transparent != 0) {
                    isOpaque = HdTileIsOpaque(tileX, tileY, colors->colors);
                }
                cell->known |= bit;
                cell->opaque = isOpaque ? cell->opaque | bit : cell->opaque & ~bit;
            }
            if (!(cell->opaque & bit)) {
                opaque = 0;
            }
        }
    }
    return opaque;
}

/* Returns 1 if a picture in double resolution has texels in the tiles of u0 to u1, v0 to v1 of the page at x, y. */
static int PageIsHd(int x, int y, int shift, int u0, int v0, int u1, int v1) {
    int row, column;

    for (row = v0 / TILE_SIZE; row <= v1 / TILE_SIZE; row++) {
        int block = BLOCK_NUMBER(0, y + (row * TILE_SIZE & (PAGE_SIZE - 1)));

        for (column = (u0 & -TILE_SIZE) >> shift; column <= u1 >> shift; column += BLOCK_WIDTH) {
            const uint32_t *mask =
                gHdMasks[block + ((x + (column & ((PAGE_SIZE >> shift) - 1))) & (AREA_WIDTH - 1)) / BLOCK_WIDTH];

            if (mask[0] | mask[1]) {
                return 1;
            }
        }
    }
    return 0;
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
#define HEADER_UV_SIZE(size) ((size) << 3 | (size))
#define HEADER_UV_PAGE HEADER_UV_SIZE(PVR_UV_SIZE_256)
/* the coordinates of a cell stay inside it, also if a sample lies exactly at the border */
#define HEADER_UV_CELL (PVR_UV_SIZE_128 << 3 | PVR_UV_SIZE_128 | 1 << 15 | 1 << 16)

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
    if (list->last[3] != header[3] || list->last[2] != header[2] || list->last[1] != header[1]
        || list->last[0] != header[0]) {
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

    if (blend != BLEND_NONE && blend != BLEND_AVERAGE) {
        rgb &= 0xF8F8F8; /* the original adds and subtracts with 5 bits per component */
        if (rgb == 0) {
            return;
        }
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
    TextureKind kind;
    int bank;        /* of the palette */
    int transparent; /* TEXTURE_PAL4: bits of the transparent colors */
    int x, y;        /* the page */
    int clut;
    int u0, v0, u1, v1; /* used texels, both ends included; u1 and v1 can be behind the page: it repeats */
    int isHd;           /* drawn with cells; if not, the next ones are used: */
    Material material;
    CellColors *colors; /* if isHd, for palettes that are not in the banks for 16 colors, and not blended */
    uint32_t color;
    uint32_t over;
    int blend;
    int state; /* TILE_OPAQUE or TILE_MIXED */
    const Texture *texture;
    /* the part of the page that the PVR gets as texture, in texels */
    int blockU, blockV;
    int blockBits; /* log2 of its size */
} TexturedDraw;

static void MaterialTextured(Material *m, const TexturedDraw *draw, int isOpaque, pvr_ptr_t memory, uint32_t uvFormat) {
    uint32_t blending = HEADER_BLEND(PVR_BLEND_ONE, PVR_BLEND_INVSRCALPHA);
    uint32_t format;
    int listType;

    if (draw->blend != BLEND_NONE) {
        m->list = &gBlended;
        listType = PVR_LIST_TR_POLY;
    } else if (isOpaque) {
        m->list = &gOpaque;
        listType = PVR_LIST_OP_POLY;
        blending = HEADER_BLEND(PVR_BLEND_ONE, PVR_BLEND_ZERO);
    } else {
        m->list = &gCutout;
        listType = PVR_LIST_PT_POLY;
        blending = HEADER_BLEND(PVR_BLEND_SRCALPHA, PVR_BLEND_INVSRCALPHA);
    }
    switch (draw->kind) {
    case TEXTURE_PAL4:
        format = PVR_TXRFMT_PAL4BPP | PVR_TXRFMT_4BPP_PAL(draw->bank);
        break;
    case TEXTURE_PAL8:
        format = PVR_TXRFMT_PAL8BPP | PVR_TXRFMT_8BPP_PAL(draw->bank / 16);
        break;
    default:
        format = PVR_TXRFMT_ARGB1555;
        break;
    }
    m->header[0] = HEADER_COMMAND(listType) | HEADER_TEXTURED;
    m->header[1] = HEADER_DEPTH | HEADER_MODE1_TEXTURED;
    m->header[2] = blending | HEADER_NO_FOG | PVR_MIPBIAS_NORMAL << 8 | HEADER_SHADING(PVR_TXRENV_MODULATE) | uvFormat;
    m->header[3] = format | to_pvr_txr_ptr(memory);
}

/* Prepares the texture of the page for the texels of the packet. Returns 0 if there is no room. */
static int PageMaterial(Material *m, const TexturedDraw *draw) {
    Texture *t = TextureFind(draw->kind, draw->x, draw->y, draw->clut);
    int state;

    if (t == NULL) {
        return 0;
    }
    state = TexturePrepare(t, draw->u0, draw->v0, draw->u1, draw->v1, draw->transparent);
    MaterialTextured(m, draw, state == TILE_OPAQUE, t->memory, HEADER_UV_PAGE);
    return 1;
}

/* Pages in which pictures change often, like that of the player. In the twiddled order each quarter of a texture, and
   each quarter of that, is a texture itself. Emulators convert a texture as a whole when a part of it changes, so
   for these pages the PVR gets the smallest one that contains the packet. */
#define BLOCK_BITS_PAGE 8
#define BLOCK_BITS_MIN 6

static void TexturedSetBlock(TexturedDraw *draw) {
    int bits = BLOCK_BITS_PAGE;

    if (draw->texture->changes >= CHANGES_OFTEN && draw->u1 < PAGE_SIZE && draw->v1 < PAGE_SIZE) {
        while (bits > BLOCK_BITS_MIN && draw->u0 >> (bits - 1) == draw->u1 >> (bits - 1)
               && draw->v0 >> (bits - 1) == draw->v1 >> (bits - 1)) {
            bits--;
        }
    }
    draw->blockBits = bits;
    draw->blockU = draw->u0 >> bits << bits;
    draw->blockV = draw->v0 >> bits << bits;
}

/* Chooses the list for a packet, or a part of it, with or without transparent texels. */
static void TexturedSetState(TexturedDraw *draw, int state) {
    int offset = gTileOffset[(draw->blockV / TILE_SIZE) * TILE_COUNT + draw->blockU / TILE_SIZE]
                 * (TILE_SIZE * TILE_SIZE * kMemoryBits[draw->kind] / 8);

    draw->state = state;
    MaterialTextured(&draw->material, draw, state == TILE_OPAQUE, (uint8_t *)draw->texture->memory + offset,
                     HEADER_UV_SIZE(draw->blockBits - 3));
}

/* Finds the texture and palette of a packet. u0 to v1: used texels, both ends included. canBeHd: use the
   pictures in double resolution. Returns 0 if it cannot be drawn, or has only transparent texels. */
static int TexturedPrepare(TexturedDraw *draw, int code, uint32_t rgb, int clut, int u0, int v0, int u1, int v1,
                           int canBeHd) {
    int depth = gTPage >> 7 & 3;
    int blend = code & 2 ? gTPage >> 5 & 3 : BLEND_NONE;
    int bank = 0;
    TextureKind kind;

    draw->x = (gTPage & 0xF) * PAGE_UNIT;
    draw->y = (gTPage & 0x10) << 4;
    draw->clut = clut & 0x7FFF;
    draw->isHd = canBeHd && gCells != NULL && PageIsHd(draw->x, draw->y, 2 - (depth > 2 ? 2 : depth), u0, v0, u1, v1);
    draw->transparent = 0;
    if (depth == 0) {
        kind = TEXTURE_PAL4;
        bank = PaletteFind(clut, blend, 1);
        if (bank < 0) {
            kind = TEXTURE_CLUT4;
        } else {
            draw->transparent = gPalettes[bank].transparent;
        }
    } else if (depth == 1) {
        kind = TEXTURE_CLUT8;
        if (draw->isHd && gBankClut < 0) {
            gBankClut = draw->clut;
        }
        if (blend != BLEND_NONE || (draw->isHd && draw->clut == gBankClut)) {
            bank = PaletteFind(clut, blend, 16);
            if (bank >= 0) {
                kind = TEXTURE_PAL8;
            }
        }
    } else {
        kind = TEXTURE_RGB;
    }
    draw->kind = kind;
    draw->bank = bank;
    draw->blend = blend;
    draw->u0 = u0;
    draw->v0 = v0;
    draw->u1 = u1;
    draw->v1 = v1;
    draw->over = 0;
    draw->color = 0xFFFFFFFF;
    if (!(code & 1)) {
        draw->color = 0xFF000000 | ShadeSplit(rgb, &draw->over);
    }
    if (!draw->isHd) {
        Texture *t = TextureFind(kind, draw->x, draw->y, draw->clut);
        int state;

        if (t == NULL) {
            return 0;
        }
        state = TexturePrepare(t, u0, v0, u1, v1, draw->transparent);
        if (state == TILE_EMPTY) {
            return 0;
        }
        draw->texture = t;
        TexturedSetBlock(draw);
        TexturedSetState(draw, state);
        return 1;
    }
    draw->colors = NULL;
    if (kind == TEXTURE_CLUT8 || kind == TEXTURE_CLUT4 || (kind == TEXTURE_PAL8 && blend == BLEND_NONE)) {
        draw->colors = CellColorsFind(kind, draw->clut);
    }
    return 1;
}

/* For the second part of a packet that is brighter than its texture: the part above 1 is added. */
static void MaterialBrighten(Material *m) {
    m->list = &gBlended;
    m->header[0] = HEADER_COMMAND(PVR_LIST_TR_POLY) | HEADER_TEXTURED;
    m->header[2] = (m->header[2] & 0x03FFFFFF) | HEADER_BLEND(PVR_BLEND_ONE, PVR_BLEND_ONE);
}

static void TexturedStrip(const TexturedDraw *draw, const Material *material, const Point *points, int count) {
    StripAdd(material, points, count, draw->color);
    if (draw->over != 0) {
        Material m = *material;

        MaterialBrighten(&m);
        StripAdd(&m, points, count, 0xFF000000 | draw->over);
    }
}

#define PLACED_MAX 8 /* vertices of a polygon, see PolygonPlace */

/* ---- Polygons cut at the borders of the cells ----
   Texture coordinates are in texels of the game here. The place of a cut on an edge is calculated in the same way for
   both parts and for the other polygon at this edge, so there are no gaps. */

#define CUT_CORNERS_MAX 8 /* a triangle cut on four sides has up to 7 */

/* Draws the part of a polygon that lies in one cell. column, row: its place, counted from the start of the page. */
static void CellStripAdd(const TexturedDraw *draw, const Point *points, int count, int column, int row) {
    int shift = kTexelShift[draw->kind];
    int left = column * CELL_SIZE, top = row * CELL_SIZE;
    int u0 = draw->u0 - left, u1 = draw->u1 - left, v0 = draw->v0 - top, v1 = draw->v1 - top;
    int x = (draw->x + ((left & (PAGE_SIZE - 1)) >> shift)) & (AREA_WIDTH - 1);
    int y = draw->y + (top & (PAGE_SIZE - 1));
    int hasColors = draw->kind == TEXTURE_CLUT8 || draw->kind == TEXTURE_CLUT4;
    Point part[CUT_CORNERS_MAX];
    Material m;
    Cell *cell;
    int i;

    u0 = u0 < 0 ? 0 : u0;
    v0 = v0 < 0 ? 0 : v0;
    u1 = u1 >= CELL_SIZE ? CELL_SIZE - 1 : u1;
    v1 = v1 >= CELL_SIZE ? CELL_SIZE - 1 : v1;
    cell = CellFind(CELL_KEY(draw->kind, hasColors ? draw->clut : 0, x / (CELL_SIZE >> shift),
                             y / CELL_SIZE));
    if (cell != NULL) {
        int isOpaque = CellPrepare(cell, draw->kind, x, y, u0, v0, u1, v1, draw->transparent, draw->colors);

        MaterialTextured(&m, draw, isOpaque, cell->memory, HEADER_UV_CELL);
        for (i = 0; i < count; i++) {
            part[i].x = points[i].x;
            part[i].y = points[i].y;
            part[i].u = (points[i].u - left) * (1.0f / CELL_SIZE);
            part[i].v = (points[i].v - top) * (1.0f / CELL_SIZE);
        }
    } else { /* no room: the normal page needs less */
        if (!PageMaterial(&m, draw)) {
            return;
        }
        for (i = 0; i < count; i++) {
            part[i].x = points[i].x;
            part[i].y = points[i].y;
            part[i].u = points[i].u * (1.0f / PAGE_SIZE);
            part[i].v = points[i].v * (1.0f / PAGE_SIZE);
        }
    }
    TexturedStrip(draw, &m, part, count);
}

/* first and last cell of the range between two coordinates */
#define CELL_FIRST(low) ((int)(low) / CELL_SIZE)
#define CELL_LAST(high) (((int)ceilf(high) - 1) / CELL_SIZE)

/* An upright rectangle, points in the order of a strip. */
static void CellRectangleAdd(const TexturedDraw *draw, const Point *points) {
    const Point *a = &points[0], *b = &points[3];
    int columnFirst = CELL_FIRST(a->u < b->u ? a->u : b->u), columnLast = CELL_LAST(a->u > b->u ? a->u : b->u);
    int rowFirst = CELL_FIRST(a->v < b->v ? a->v : b->v), rowLast = CELL_LAST(a->v > b->v ? a->v : b->v);
    float scaleX = a->u != b->u ? (b->x - a->x) / (b->u - a->u) : 0.0f;
    float scaleY = a->v != b->v ? (b->y - a->y) / (b->v - a->v) : 0.0f;
    int column, row, i;

    /* the coordinates can reach a little beyond the last texel */
    columnLast = columnLast > draw->u1 / CELL_SIZE ? draw->u1 / CELL_SIZE : columnLast;
    columnLast = columnLast < columnFirst ? columnFirst : columnLast; /* one line of texels */
    rowLast = rowLast < rowFirst ? rowFirst : rowLast;
    for (row = rowFirst; row <= rowLast; row++) {
        for (column = columnFirst; column <= columnLast; column++) {
            Point low = *a, high = *b;
            Point part[4];

            /* the sides that are cut: those with the higher coordinate are on the other end in a mirrored picture */
            if (column > columnFirst) {
                Point *side = a->u < b->u ? &low : &high;

                side->u = column * CELL_SIZE;
                side->x = a->x + (side->u - a->u) * scaleX;
            }
            if (column < columnLast) {
                Point *side = a->u < b->u ? &high : &low;

                side->u = (column + 1) * CELL_SIZE;
                side->x = a->x + (side->u - a->u) * scaleX;
            }
            if (row > rowFirst) {
                Point *side = a->v < b->v ? &low : &high;

                side->v = row * CELL_SIZE;
                side->y = a->y + (side->v - a->v) * scaleY;
            }
            if (row < rowLast) {
                Point *side = a->v < b->v ? &high : &low;

                side->v = (row + 1) * CELL_SIZE;
                side->y = a->y + (side->v - a->v) * scaleY;
            }
            for (i = 0; i < 4; i++) {
                part[i].x = i & 1 ? high.x : low.x;
                part[i].u = i & 1 ? high.u : low.u;
                part[i].y = i & 2 ? high.y : low.y;
                part[i].v = i & 2 ? high.v : low.v;
            }
            CellStripAdd(draw, part, 4, column, row);
        }
    }
}

/* Keeps the part of a convex polygon (corners in order) where the coordinate is on this side of the border. isV: v
   instead of u, side: 1 = above it. Returns the number of corners. */
static int PolygonCut(const Point *points, int count, Point *out, int isV, float border, int side) {
    int outCount = 0;
    int i;

    for (i = 0; i < count; i++) {
        const Point *a = &points[i];
        const Point *b = &points[i + 1 == count ? 0 : i + 1];
        float da = (isV ? a->v : a->u) - border;
        float db = (isV ? b->v : b->u) - border;

        if (side ? da >= 0.0f : da <= 0.0f) {
            out[outCount++] = *a;
        }
        if ((da < 0.0f && db > 0.0f) || (da > 0.0f && db < 0.0f)) {
            Point *p = &out[outCount++];
            float t;

            if (da > 0.0f) { /* always from the lower end */
                const Point *other = a;
                float d = da;

                a = b;
                b = other;
                da = db;
                db = d;
            }
            t = da / (da - db);
            p->x = a->x + (b->x - a->x) * t;
            p->y = a->y + (b->y - a->y) * t;
            p->u = isV ? a->u + (b->u - a->u) * t : border;
            p->v = isV ? border : a->v + (b->v - a->v) * t;
        }
    }
    return outCount;
}

static void CellTriangleAdd(const TexturedDraw *draw, const Point *points) {
    float lowU = points[0].u, highU = lowU, lowV = points[0].v, highV = lowV;
    int columnFirst, columnLast, rowFirst, rowLast, column, row;
    int i;

    for (i = 1; i < 3; i++) {
        lowU = points[i].u < lowU ? points[i].u : lowU;
        highU = points[i].u > highU ? points[i].u : highU;
        lowV = points[i].v < lowV ? points[i].v : lowV;
        highV = points[i].v > highV ? points[i].v : highV;
    }
    columnFirst = CELL_FIRST(lowU);
    columnLast = CELL_LAST(highU);
    rowFirst = CELL_FIRST(lowV);
    rowLast = CELL_LAST(highV);
    columnLast = columnLast < columnFirst ? columnFirst : columnLast;
    rowLast = rowLast < rowFirst ? rowFirst : rowLast;
    for (row = rowFirst; row <= rowLast; row++) {
        Point band[CUT_CORNERS_MAX], other[CUT_CORNERS_MAX];
        int bandCount = 3;

        memcpy(band, points, 3 * sizeof(Point));
        if (row > rowFirst) {
            bandCount = PolygonCut(band, bandCount, other, 1, row * CELL_SIZE, 1);
            memcpy(band, other, bandCount * sizeof(Point));
        }
        if (row < rowLast) {
            bandCount = PolygonCut(band, bandCount, other, 1, (row + 1) * CELL_SIZE, 0);
            memcpy(band, other, bandCount * sizeof(Point));
        }
        for (column = columnFirst; column <= columnLast; column++) {
            Point part[CUT_CORNERS_MAX], strip[CUT_CORNERS_MAX];
            int count = bandCount;

            memcpy(part, band, bandCount * sizeof(Point));
            if (column > columnFirst) {
                count = PolygonCut(part, count, other, 0, column * CELL_SIZE, 1);
                memcpy(part, other, count * sizeof(Point));
            }
            if (column < columnLast) {
                count = PolygonCut(part, count, other, 0, (column + 1) * CELL_SIZE, 0);
                memcpy(part, other, count * sizeof(Point));
            }
            if (count < 3) {
                continue;
            }
            for (i = 0; i < count; i++) { /* 0 1 n-1 2 n-2 ... */
                strip[i] = part[i == 0 ? 0 : i & 1 ? (i + 1) / 2 : count - i / 2];
            }
            CellStripAdd(draw, strip, count, column, row);
        }
    }
}

/* 3 or more corners in the order of a strip */
static void CellPolygonAdd(const TexturedDraw *draw, const Point *p, int count) {
    int i;

    if (count == 4 && p[0].x == p[2].x && p[1].x == p[3].x && p[0].y == p[1].y && p[2].y == p[3].y && p[0].u == p[2].u
        && p[1].u == p[3].u && p[0].v == p[1].v && p[2].v == p[3].v) {
        CellRectangleAdd(draw, p);
        return;
    }
    for (i = 1; i < count; i++) {
        if (CELL_FIRST(p[i].u) != CELL_FIRST(p[0].u) || CELL_FIRST(p[i].v) != CELL_FIRST(p[0].v)) {
            break;
        }
    }
    if (i == count) {
        CellStripAdd(draw, p, count, CELL_FIRST(p[0].u), CELL_FIRST(p[0].v));
        return;
    }
    for (i = 0; i + 2 < count; i++) {
        CellTriangleAdd(draw, p + i);
    }
}

/* Texture coordinates in texels. */
static void TexturedAdd(const TexturedDraw *draw, const Point *points, int count) {
    if (draw->blend == BLEND_SUBTRACT) {
        BackgroundInvert(points, count);
    }
    if (draw->isHd) {
        CellPolygonAdd(draw, points, count);
    } else {
        Point scaled[PLACED_MAX];
        float scale = 1.0f / (1 << draw->blockBits);
        int i;

        for (i = 0; i < count; i++) {
            scaled[i].x = points[i].x;
            scaled[i].y = points[i].y;
            scaled[i].u = (points[i].u - draw->blockU) * scale;
            scaled[i].v = (points[i].v - draw->blockV) * scale;
        }
        TexturedStrip(draw, &draw->material, scaled, count);
    }
    if (draw->blend == BLEND_SUBTRACT) {
        BackgroundInvert(points, count);
    }
}

/* Polygons with slanted edges.

   The original draws a pixel if its upper left corner lies in the polygon, and
   samples the texture there. One of its pixels has four on the PVR, which samples
   in the middle of each. Two things are done so that these show the same:

   - The slanted edges are moved outwards as far as necessary to cover all four
     pixels of each pixel that the original draws (but see PictureEdgeReserve).
     Without that the background shines through between polygons that do not
     share their corners.
   - The texture coordinates are moved by half a pixel back and by half a texel
     to the middle of the texel, also in mirrored pictures. They never leave the
     texels that belong to the polygon. */
#define SAMPLE_FIRST 0.25f /* the places of the samples of the PVR in a pixel of the original */
#define SAMPLE_LAST 0.75f
#define CORNER_MOVE_MAX 1.5f
/* Mean width in pixels. In narrower polygons a corner that would move farther than this is cut off. Else it is only
   limited, and pixels at its edges can be missing: of a wide polygon only near the corner, but here all along. */
#define NARROW_WIDTH 2.0f
#define TEXEL_INSET (1.0f / 32.0f)

/* change of a texture coordinate from a pixel to the next one */
typedef struct {
    float x, y;
} Gradient;

static const uint8_t kOutline3[] = {0, 1, 2};
static const uint8_t kOutline4[] = {0, 1, 3, 2}; /* a strip, the original has the same order */

/* Distance by which a slanted edge of a polygon that is a part of a picture, in the original size, moves back inwards,
   multiplied with its length. w, h: its size, not 0.

   Such polygons mostly lie behind another picture that has the same edge as a stair of pixels, with a slope of 1:1,
   1:2 and so on. In double resolution the outer quarter of each step is missing there, and the polygon would be seen
   as a fringe. So it leaves out this quarter, too. Between two such polygons the other one covers it; but with a slope
   of 1:1 both have the same quarters, so only right edges do that.

   The original leaves out the pixels exactly on a right edge. The last ones that it draws are a pixel in the shorter
   direction away from it. */
static inline float PictureEdgeReserve(float w, float h, int isRight) {
    float low = w < h ? w : h, high = w < h ? h : w;

    if ((int)(high / low) * low != high) {
        return 0.0f;
    }
    /* a tenth of a pixel more or less, against rounding errors */
    return isRight ? low * 1.1f : low == high ? low * -0.1f : low * 0.1f;
}

static float Limit(float value, float low, float high) {
    return value < low ? low : value > high ? high : value;
}

/* A corner that is cut off: where the moved edge begins or ends. normal: of the edge, inwards; distance: how far it
   moves, multiplied with the length of the normal; other: normal of the other edge. */
static __attribute__((noinline)) void CornerCut(const Gradient *normal, float distance, const Gradient *other,
                                                float otherDistance, Gradient *move) {
    float rest;

    if (normal->x == 0.0f || normal->y == 0.0f) { /* it ends beside the end of the other one */
        CornerCut(other, otherDistance, normal, distance, move);
        if (normal->x == 0.0f) {
            move->x = normal->y < 0.0f ? move->x : 0.0f;
            move->y = 0.0f;
        } else {
            move->x = 0.0f;
            move->y = normal->x < 0.0f ? move->y : 0.0f;
        }
        return;
    }
    /* through the outermost pixel of the PVR for the pixel at the corner */
    move->x = normal->x > 0.0f ? SAMPLE_FIRST : SAMPLE_LAST;
    move->y = normal->y > 0.0f ? SAMPLE_FIRST : SAMPLE_LAST;
    rest = (distance - normal->x * move->x - normal->y * move->y) / (normal->x * normal->x + normal->y * normal->y);
    move->x += normal->x * rest;
    move->y += normal->y * rest;
    /* the pixels at the lower and right end do not belong to the polygon: the one before */
    if (other->x == 0.0f && other->y < 0.0f) {
        move->x += normal->y / normal->x;
        move->y -= 1.0f;
    } else if (other->y == 0.0f && other->x < 0.0f) {
        move->x -= 1.0f;
        move->y += normal->x / normal->y;
    }
}

/* Calculates how the corners move. moves: of each corner and the edge before it, ends: with the edge after it, which
   is different if the corner is cut off. Returns 0 if the polygon is not convex; then nothing moves. Else 1, or 2 if a
   corner is cut off; only then ends is filled in. grow: 0 if nothing moves in any case. */
static int OutlineGrow(const Point *points, int count, int grow, int isNarrow, Gradient *moves, Gradient *ends) {
    const uint8_t *order = count == 4 ? kOutline4 : kOutline3;
    Gradient normals[4];
    float distance[4];
    float sign = 0.0f;
    int cut = 0; /* bit for each corner */
    int i;

    memset(moves, 0, count * sizeof(*moves));
    for (i = 0; i < count; i++) {
        const Point *a = &points[order[i]];
        const Point *b = &points[order[i + 1 == count ? 0 : i + 1]];

        normals[i].x = a->y - b->y;
        normals[i].y = b->x - a->x;
    }
    for (i = 0; i < count; i++) {
        int next = i + 1 == count ? 0 : i + 1;
        float cross = normals[i].x * normals[next].y - normals[i].y * normals[next].x;

        if (cross == 0.0f || cross * sign < 0.0f) {
            return 0;
        }
        sign = cross;
    }
    if (!grow) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if (sign < 0.0f) { /* the normals point inwards */
            normals[i].x = -normals[i].x;
            normals[i].y = -normals[i].y;
        }
        distance[i] = 0.0f;
        if (normals[i].x != 0.0f && normals[i].y != 0.0f) {
            const Point *a = &points[order[i]];
            const Point *b = &points[order[i + 1 == count ? 0 : i + 1]];
            float w = fabsf(normals[i].y), h = fabsf(normals[i].x);

            distance[i] = normals[i].x * (normals[i].x > 0.0f ? SAMPLE_FIRST : SAMPLE_LAST)
                          + normals[i].y * (normals[i].y > 0.0f ? SAMPLE_FIRST : SAMPLE_LAST);
            if (w == fabsf(b->u - a->u) && h == fabsf(b->v - a->v)) {
                distance[i] += PictureEdgeReserve(w, h, normals[i].x < 0.0f);
            }
        }
    }
    for (i = 0; i < count; i++) { /* the corner is where the moved edges before and behind it meet */
        int before = i == 0 ? count - 1 : i - 1;
        Gradient *move = &moves[order[i]];
        float det;

        if (distance[i] == 0.0f && distance[before] == 0.0f) {
            continue;
        }
        det = 1.0f / (normals[before].x * normals[i].y - normals[before].y * normals[i].x);
        move->x = (distance[before] * normals[i].y - distance[i] * normals[before].y) * det;
        move->y = (normals[before].x * distance[i] - normals[i].x * distance[before]) * det;
        if (fabsf(move->x) > CORNER_MOVE_MAX || fabsf(move->y) > CORNER_MOVE_MAX) {
            if (isNarrow) {
                cut |= 1 << i;
            } else {
                move->x = Limit(move->x, -CORNER_MOVE_MAX, CORNER_MOVE_MAX);
                move->y = Limit(move->y, -CORNER_MOVE_MAX, CORNER_MOVE_MAX);
            }
        }
    }
    if (cut == 0) {
        return 1;
    }
    memcpy(ends, moves, count * sizeof(*moves));
    for (i = 0; i < count; i++) {
        int before = i == 0 ? count - 1 : i - 1;

        if (cut >> i & 1) {
            CornerCut(&normals[before], distance[before], &normals[i], distance[i], &moves[order[i]]);
            CornerCut(&normals[i], distance[i], &normals[before], distance[before], &ends[order[i]]);
        }
    }
    return 2;
}

/* Coordinate of the texture at a corner. low, high: range in the whole polygon. */
static float CoordinatePlace(float value, float low, float high, const Gradient *gradient, const Gradient *move) {
    float sum = gradient->x + gradient->y;

    if (high - low < 1.0f) { /* a single line of texels, or the first of two in a picture of double resolution */
        return low + 0.25f;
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
    return value;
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

/* used texels, both ends included */
typedef struct {
    float lowU, highU, lowV, highV;
} TexelRange;

static void TexelRangeSet(TexelRange *range, const Point *points, int count) {
    int i;

    range->lowU = range->highU = points[0].u;
    range->lowV = range->highV = points[0].v;
    for (i = 1; i < count; i++) {
        range->lowU = points[i].u < range->lowU ? points[i].u : range->lowU;
        range->highU = points[i].u > range->highU ? points[i].u : range->highU;
        range->lowV = points[i].v < range->lowV ? points[i].v : range->lowV;
        range->highV = points[i].v > range->highV ? points[i].v : range->highV;
    }
}

/* Order of the vertices of a strip if corners are cut off, also for 3 corners: the corner, and if it is the end of the
   edge before it (0) or the beginning of the one after it (1). A pair of corner 1 or 2 encloses one of the other. */
static const uint8_t kCutCorner[PLACED_MAX] = {0, 0, 1, 2, 1, 2, 3, 3};
static const uint8_t kCutSide[PLACED_MAX] = {1, 0, 0, 1, 1, 0, 0, 1};

/* Moves the corners and texture coordinates as described above. grow: 0 for blended polygons, which must not
   overlap. Returns the number of vertices in placed, or 0 if the polygon has to be drawn as two triangles, or is
   empty. */
static int PolygonPlace(const Point *points, int count, const TexelRange *range, int grow, int isNarrow,
                        Point *placed) {
    Gradient moves[4], ends[4];
    Gradient u[2], v[2];
    int isConvex = OutlineGrow(points, count, grow, isNarrow, moves, ends);
    int placedCount = isConvex == 2 ? 2 * count : count;
    int i;

    if (!isConvex && count == 4) {
        return 0;
    }
    if (!TriangleGradients(points, &u[0], &v[0])) {
        return 0;
    }
    if (count == 4) {
        const Point *p = points;

        if (p[3].x - p[2].x == p[1].x - p[0].x && p[3].y - p[2].y == p[1].y - p[0].y
            && p[3].u - p[2].u == p[1].u - p[0].u && p[3].v - p[2].v == p[1].v - p[0].v) {
            u[1] = u[0]; /* a parallelogram, like all rectangles */
            v[1] = v[0];
        } else if (!TriangleGradients(points + 1, &u[1], &v[1])) {
            return 0;
        }
    }
    for (i = 0; i < placedCount; i++, placed++) {
        int corner = i;
        const Gradient *move = &moves[i];
        const Point *from;

        if (placedCount != count) { /* corners that are not cut off come twice */
            corner = kCutCorner[i];
            move = kCutSide[i] ? &ends[corner] : &moves[corner];
        }
        from = &points[corner];
        placed->x = from->x + move->x;
        placed->y = from->y + move->y;
        placed->u = CoordinatePlace(from->u, range->lowU, range->highU, &u[corner == 3], move);
        placed->v = CoordinatePlace(from->v, range->lowV, range->highV, &v[corner == 3], move);
    }
    return placedCount;
}

/* Polygons seen almost from the side, like the walls of spikes.

   The original draws only a few pixels of them, or none, because hardly any corner of its pixels lies inside. On the
   PVR, with twice the resolution and the moved edges, they would be lines without gaps. So they become rectangles of
   exactly the pixels that the original draws, with the texels that it takes: in the pictures in double resolution
   transparent and other ones are not at the same places. The same for flat ones that are a little wider, like the top
   of a wall, in which the PVR would show lines of the texture that the original skips. */
#define THIN_WIDTH 1.5f /* polygons narrower than this, in pixels */
#define FLAT_LINES 4    /* and narrow ones (NARROW_WIDTH) with at most so many rows or columns, */
#define FLAT_TEXELS 2   /* if the original leaves out texels between them: more than so many for each */
#define THIN_RUNS_MAX 64
#define RUN_BITS 20 /* of the fraction */
#define RUN_ONE (1 << RUN_BITS)
#define RUN_ERROR (1 << 9) /* more than the sum of the errors of all steps, less than the smallest fraction */

/* The runs go in the direction in which the polygon is long; across it each has one pixel. */
typedef struct {
    short line;        /* place across the direction */
    short first, last; /* pixels; last is not included */
    short triangle;    /* 1: the second one of a polygon with 4 corners */
} Run;

static Run gRuns[THIN_RUNS_MAX]; /* not on the stack: a large frame makes the code of all polygons slower */

/* an edge of a triangle, for one line after the other */
typedef struct {
    uint32_t place; /* the first pixel after the edge */
    uint32_t step;
} RunEdge;

static void RunEdgeSet(RunEdge *edge, float line0, float place0, float line1, float place1, int isUpright) {
    float slope = (place1 - place0) / (line1 - line0);

    /* A pixel exactly on an edge belongs to the polygon to the right of the edge, or below if it is horizontal. So in
       columns it is before an edge that goes down to the right, and else after it. */
    edge->place = ((uint32_t)(int)place0 << RUN_BITS) + RUN_ONE + (isUpright && slope > 0.0f ? RUN_ERROR : -RUN_ERROR);
    edge->step = (int)(slope * RUN_ONE);
}

/* Adds the pixels of a triangle to the runs. isUpright: they are columns. Returns the new number of runs, or -1 if
   there are too many. */
static int TriangleRuns(const Point *points, int triangle, int isUpright, Run *runs, int count) {
    int lineMin = isUpright ? 0 : gClipTop, lineMax = isUpright ? SCREEN_PIXELS_X : gClipBottom;
    int placeMin = isUpright ? gClipTop : 0, placeMax = isUpright ? gClipBottom : SCREEN_PIXELS_X;
    float line[3], place[3];
    RunEdge edges[2]; /* 0: from the first to the last corner */
    int isAfter;
    int i, half;

    for (i = 0; i < 3; i++) { /* corners in the order of the lines */
        float l = isUpright ? points[i].x : points[i].y;
        float p = isUpright ? points[i].y : points[i].x;
        int k;

        for (k = i; k > 0 && line[k - 1] > l; k--) {
            line[k] = line[k - 1];
            place[k] = place[k - 1];
        }
        line[k] = l;
        place[k] = p;
    }
    if (line[0] == line[2]) {
        return count;
    }
    isAfter = (place[1] - place[0]) * (line[2] - line[0]) > (place[2] - place[0]) * (line[1] - line[0]);
    RunEdgeSet(&edges[0], line[0], place[0], line[2], place[2], isUpright);
    for (half = 0; half < 2; half++) { /* before and after the corner in the middle */
        int l = line[half], end = line[half + 1];

        if (l == end) {
            continue;
        }
        RunEdgeSet(&edges[1], line[half], place[half], line[half + 1], place[half + 1], isUpright);
        for (; l < end; l++) {
            int first = (int)edges[!isAfter].place >> RUN_BITS;
            int last = (int)edges[isAfter].place >> RUN_BITS;

            edges[0].place += edges[0].step;
            edges[1].place += edges[1].step;
            first = first < placeMin ? placeMin : first;
            last = last > placeMax ? placeMax : last;
            if (first >= last || l < lineMin || l >= lineMax) {
                continue;
            }
            if (count == THIN_RUNS_MAX) {
                return -1;
            }
            runs[count].line = l;
            runs[count].first = first;
            runs[count].last = last;
            runs[count].triangle = triangle;
            count++;
        }
    }
    return count;
}

static int IsFlat(int lines, int texels) {
    return lines <= FLAT_LINES && texels > lines * FLAT_TEXELS;
}

/* Finds the runs of a thin polygon. Returns their number, or -1 if there are too many. */
static __attribute__((noinline)) int ThinRuns(const Point *points, int count, int isUpright, Run *runs) {
    int runCount = TriangleRuns(points, 0, isUpright, runs, 0);

    if (count == 4 && runCount >= 0) {
        runCount = TriangleRuns(points + 1, 1, isUpright, runs, runCount);
    }
    return runCount;
}

/* A texture coordinate in a triangle, in the scale of the PVR: value + change along and across the runs. */
typedef struct {
    float value;
    float along, across;
    float low, high;
} RunTexture;

/* corner: the first one of the triangle, value: there. low, high: range in the whole polygon; block, scale: of the part
   of the page that is the texture. The same places as in CoordinatePlace. */
static void RunTextureSet(RunTexture *t, const Point *corner, float value, float low, float high, Gradient gradient,
                          int isUpright, float block, float scale) {
    if (high - low < 1.0f) {
        value = low + 0.25f;
        gradient.x = gradient.y = 0.0f;
    } else {
        /* the original rounds up if a place is exactly between two texels */
        value += 0.5f + TEXEL_INSET * 0.5f - (corner->x + 0.5f) * gradient.x - (corner->y + 0.5f) * gradient.y;
        high += gradient.x + gradient.y < 0.0f ? 1.0f : 0.0f;
    }
    t->value = (value - block) * scale;
    t->along = (isUpright ? gradient.y : gradient.x) * scale;
    t->across = (isUpright ? gradient.x : gradient.y) * scale;
    t->low = (low + TEXEL_INSET - block) * scale;
    t->high = (high - TEXEL_INSET - block) * scale;
}

static inline float RunCoordinate(const RunTexture *t, float along, float across) {
    float value = t->value + along * t->along + across * t->across;

    value = value < t->low ? t->low : value;
    return value > t->high ? t->high : value;
}

static inline void RunVertexSet(pvr_vertex_t *vertex, int isUpright, float along, float across, float u, float v,
                                uint32_t color) {
    vertex->flags = PVR_CMD_VERTEX;
    vertex->x = isUpright ? across : along;
    vertex->y = isUpright ? along : across;
    vertex->z = gDepth;
    vertex->u = u;
    vertex->v = v;
    vertex->argb = color;
    vertex->oargb = 0;
}

/* Adds the vertices of the runs again, with another material and color. */
static void RunsCopy(const Material *material, const Parameter *from, int count, uint32_t color) {
    Parameter *p = ListReserve(material->list, material->header, count);
    int i;

    if (p != NULL) {
        memcpy(p, from, count * sizeof(Parameter));
        for (i = 0; i < count; i++) {
            p[i].vertex.argb = color;
        }
    }
}

/* Draws the runs. draw: without double resolution. */
static __attribute__((noinline)) void ThinAdd(const TexturedDraw *draw, const Point *points, int count, int isUpright,
                                              const Run *runs, int runCount) {
    const Material *material = &draw->material;
    uint32_t color = draw->color;
    float scale = 1.0f / (1 << draw->blockBits);
    float alongScale = isUpright ? OUTPUT_SCALE : gScaleX, acrossScale = isUpright ? gScaleX : OUTPUT_SCALE;
    RunTexture u[2], v[2];
    Material invert;
    Parameter *added, *p;
    int i;

    for (i = 0; i < count - 2; i++) {
        const Point *first = &points[i];
        Gradient du = {0.0f, 0.0f}, dv = {0.0f, 0.0f};

        TriangleGradients(first, &du, &dv);
        RunTextureSet(&u[i], first, first->u, draw->u0, draw->u1, du, isUpright, draw->blockU, scale);
        RunTextureSet(&v[i], first, first->v, draw->v0, draw->v1, dv, isUpright, draw->blockV, scale);
    }
    if (draw->blend == BLEND_SUBTRACT) { /* as in TexturedAdd */
        MaterialPlain(&invert, PVR_BLEND_INVDESTCOLOR, PVR_BLEND_ZERO);
        material = &invert;
        color = 0xFFFFFFFF;
    }
    added = p = ListReserve(material->list, material->header, runCount * 4);
    if (p == NULL) {
        return;
    }
    for (i = 0; i < runCount; i++) {
        const Run *run = &runs[i];
        const RunTexture *tu = &u[run->triangle], *tv = &v[run->triangle];
        float line = run->line, first = run->first, last = run->last;
        float u0, v0, u1, v1; /* texture coordinates of both ends */

        /* Across the run, and along it if it has only one pixel, these are those of the middle: all four pixels of the
           PVR show the texel that the original takes there. */
        if (run->last - run->first == 1) {
            u0 = u1 = RunCoordinate(tu, first + 0.5f, line + 0.5f);
            v0 = v1 = RunCoordinate(tv, first + 0.5f, line + 0.5f);
        } else {
            u0 = RunCoordinate(tu, first, line + 0.5f);
            v0 = RunCoordinate(tv, first, line + 0.5f);
            u1 = RunCoordinate(tu, last, line + 0.5f);
            v1 = RunCoordinate(tv, last, line + 0.5f);
        }
        first *= alongScale;
        last *= alongScale;
        line *= acrossScale;
        RunVertexSet(&p[0].vertex, isUpright, first, line, u0, v0, color);
        RunVertexSet(&p[1].vertex, isUpright, first, line + acrossScale, u0, v0, color);
        RunVertexSet(&p[2].vertex, isUpright, last, line, u1, v1, color);
        RunVertexSet(&p[3].vertex, isUpright, last, line + acrossScale, u1, v1, color);
        p[3].vertex.flags = PVR_CMD_VERTEX_EOL;
        p += 4;
    }
    if (material != &draw->material) {
        RunsCopy(&draw->material, added, runCount * 4, draw->color);
    }
    if (draw->over != 0) {
        Material over = draw->material;

        MaterialBrighten(&over);
        RunsCopy(&over, added, runCount * 4, 0xFF000000 | draw->over);
    }
    if (material != &draw->material) {
        RunsCopy(&invert, added, runCount * 4, 0xFFFFFFFF);
    }
}

/* Parts of a rectangle.

   Large sprites consist mostly of transparent texels (lettering, clouds, plants), and the PVR has to look at each one
   in the punch-through list. So the tiles without any color are left out, and those without transparent texels go to
   the opaque list, where they also hide what is behind them. */
typedef struct {
    int left, top, right, bottom; /* in tiles; right and bottom are not included */
    int state;
} Part;

#define PARTS_MAX 40
#define PART_GAIN 2 /* a further polygon must save the PVR the pixels of so many tiles, else it takes longer itself */

/* Divides the texels u to u + w, v to v + h. Returns the number of parts, or 0 if that saves too little. */
static int RectangleDivide(const TexturedDraw *draw, int u, int v, int w, int h, int separateOpaque, Part *parts) {
    int count = 0, saved = 0;
    int row, column;

    for (row = v >> 4; row <= (v + h - 1) >> 4; row++) {
        Part *run = NULL; /* the current part of this row */

        for (column = u >> 4; column <= (u + w - 1) >> 4; column++) {
            int tile = (row & (TILE_COUNT - 1)) * TILE_COUNT + (column & (TILE_COUNT - 1));
            int state = TileState(draw->texture, tile, draw->transparent);

            if (state == TILE_OPAQUE && !separateOpaque) {
                state = TILE_MIXED;
            }
            saved += state != TILE_MIXED;
            if (state == TILE_EMPTY) {
                run = NULL;
                continue;
            }
            if (run == NULL || run->state != state) {
                if (count == PARTS_MAX) {
                    return 0;
                }
                run = &parts[count++];
                run->left = column;
                run->top = row;
                run->bottom = row + 1;
                run->state = state;
            }
            run->right = column + 1;
        }
        /* parts of this row that continue one of the rows before */
        for (run = parts + count - 1; run >= parts && run->top == row; run--) {
            Part *above;

            for (above = parts; above < run; above++) {
                if (above->bottom == row && above->left == run->left && above->right == run->right
                    && above->state == run->state) {
                    above->bottom++;
                    *run = parts[--count];
                    break;
                }
            }
        }
    }
    return saved >= (count - 1) * PART_GAIN ? count : 0;
}

/* In texels. With a screen of 256 pixels, each is 2.5 pixels of the output wide, and the center of each fifth of these
   is exactly between two texels. Rounding errors of the PVR would decide which one is shown, and not the same in all
   parts of a sprite. This is less than the distance of all other centers from the next texel (0.2). */
#define U_OFFSET (1.0f / 32)

/* Draws a rectangle at x, y with the texels u to u + w, v to v + h. */
static void RectangleTexturedAdd(TexturedDraw *draw, float x, float y, int u, int v, int w, int h) {
    Part parts[PARTS_MAX];
    float offset = gScaleX != OUTPUT_SCALE ? U_OFFSET : 0.0f;
    int count = 0;
    int i, corner;

    if (draw->isHd) { /* in one part: it is cut at the borders of the cells */
        Point points[4];

        for (corner = 0; corner < 4; corner++) {
            points[corner].x = x + (corner & 1 ? w : 0);
            points[corner].y = y + (corner & 2 ? h : 0);
            points[corner].u = u + (corner & 1 ? w : 0) + offset;
            points[corner].v = v + (corner & 2 ? h : 0);
        }
        TexturedAdd(draw, points, 4);
        return;
    }
    if (draw->state != TILE_OPAQUE) {
        if (draw->blend == BLEND_NONE) {
            count = RectangleDivide(draw, u, v, w, h, 1, parts);
        }
        if (count == 0) {
            count = RectangleDivide(draw, u, v, w, h, 0, parts);
        }
    }
    if (count == 0) {
        parts[0].left = u >> 4;
        parts[0].top = v >> 4;
        parts[0].right = (u + w + TILE_SIZE - 1) >> 4;
        parts[0].bottom = (v + h + TILE_SIZE - 1) >> 4;
        parts[0].state = draw->state;
        count = 1;
    }
    for (i = 0; i < count; i++) {
        const Part *p = &parts[i];
        int u0 = p->left * TILE_SIZE > u ? p->left * TILE_SIZE : u;
        int v0 = p->top * TILE_SIZE > v ? p->top * TILE_SIZE : v;
        int u1 = p->right * TILE_SIZE < u + w ? p->right * TILE_SIZE : u + w;
        int v1 = p->bottom * TILE_SIZE < v + h ? p->bottom * TILE_SIZE : v + h;
        Point points[4];

        if (x + (u1 - u) <= 0 || x + (u0 - u) >= SCREEN_PIXELS_X || y + (v1 - v) <= gClipTop
            || y + (v0 - v) >= gClipBottom) {
            continue;
        }
        for (corner = 0; corner < 4; corner++) {
            int cornerU = corner & 1 ? u1 : u0;
            int cornerV = corner & 2 ? v1 : v0;

            points[corner].x = x + (cornerU - u);
            points[corner].y = y + (cornerV - v);
            points[corner].u = cornerU + offset;
            points[corner].v = cornerV;
        }
        if (p->state != draw->state) {
            TexturedSetState(draw, p->state);
        }
        TexturedAdd(draw, points, 4);
    }
}

static void RectangleAdd(int code, uint32_t rgb, int x, int y, int w, int h, int uv, int clut) {
    Point points[4];
    float left = x + gOffsetX, top = y + gOffsetY;
    int i;

    if (w <= 0 || h <= 0 || left >= SCREEN_PIXELS_X || top >= gClipBottom || left + w <= 0 || top + h <= gClipTop) {
        return;
    }
    if (code & 4) {
        TexturedDraw draw;
        int u = uv & 0xFF, v = uv >> 8 & 0xFF;

        if (TexturedPrepare(&draw, code, rgb, clut, u, v, u + w - 1, v + h - 1, 1)) {
            RectangleTexturedAdd(&draw, left, top, u, v, w, h);
        }
    } else {
        for (i = 0; i < 4; i++) {
            points[i].x = left + (i & 1 ? w : 0);
            points[i].y = top + (i & 2 ? h : 0);
            points[i].u = 0.0f;
            points[i].v = 0.0f;
        }
        PlainAdd(points, 4, rgb, code & 2 ? gTPage >> 5 & 3 : BLEND_NONE);
    }
}

static float TriangleArea(const Point *p) { /* twice the area */
    return fabsf((p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y));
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
        Point placed[PLACED_MAX];
        TexelRange range;
        int placedCount;
        int minU = 255, maxU = 0, minV = 255, maxV = 0;
        float w = maxX - minX, h = maxY - minY;
        float longest = w > h ? w : h;
        float area = TriangleArea(points); /* divided by longest: the mean width, of a triangle the largest one */
        int runCount = -1;
        int isNarrow;

        if (count == 4) {
            area = (area + TriangleArea(points + 1)) * 0.5f;
        }
        if (area == 0.0f) {
            return;
        }
        isNarrow = area < longest * NARROW_WIDTH;
        for (i = 0; i < count; i++) {
            minU = uv[i][0] < minU ? uv[i][0] : minU;
            maxU = uv[i][0] > maxU ? uv[i][0] : maxU;
            minV = uv[i][1] < minV ? uv[i][1] : minV;
            maxV = uv[i][1] > maxV ? uv[i][1] : maxV;
        }
        STAT_COUNT(gStatPolygons);
        if (isNarrow
            && (area < longest * THIN_WIDTH
                || IsFlat(w < h ? w : h, maxU - minU < maxV - minV ? maxU - minU : maxV - minV))) {
            STAT_COUNT(gStatThin);
            runCount = ThinRuns(points, count, h > w, gRuns);
            if (runCount == 0) { /* no pixel */
                return;
            }
        }
        if (!TexturedPrepare(&draw, code, rgb, clut, minU, minV, maxU, maxV, runCount < 0)) {
            return;
        }
        if (runCount > 0) {
#ifdef PROFILE
            gStatRuns += runCount;
            gStatRunsMax = runCount > gStatRunsMax ? runCount : gStatRunsMax;
#endif
            ThinAdd(&draw, points, count, h > w, gRuns, runCount);
            return;
        }
        i = draw.blend == BLEND_NONE;
        range.lowU = minU;
        range.highU = maxU;
        range.lowV = minV;
        range.highV = maxV;
        placedCount = PolygonPlace(points, count, &range, i, isNarrow, placed);
        if (placedCount != 0) {
            TexturedAdd(&draw, placed, placedCount);
        } else if (count == 4) { /* the original draws two triangles, too: 0 1 2 and 1 2 3 */
            TexelRangeSet(&range, points, 3);
            placedCount = PolygonPlace(points, 3, &range, i, isNarrow, placed);
            if (placedCount != 0) {
                TexturedAdd(&draw, placed, placedCount);
            }
            TexelRangeSet(&range, points + 1, 3);
            placedCount = PolygonPlace(points + 1, 3, &range, i, isNarrow, placed);
            if (placedCount != 0) {
                TexturedAdd(&draw, placed, placedCount);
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
        gCanRepeat = 0; /* its textures may have to make room */
        gMovieTextures[gMovieFilled] = TextureAlloc(MOVIE_TEXTURE_WIDTH * MOVIE_TEXTURE_HEIGHT * 2);
        if (gMovieTextures[gMovieFilled] == NULL) {
            return NULL;
        }
    }
    if (gMovieFrames[gMovieFilled] == gFrame) { /* the last frame shows this one */
        gCanRepeat = 0;
    }
    SceneWait(gMovieFrames[gMovieFilled]);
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

    gCanRepeat = 0;
    for (i = 0; i < 2; i++) {
        SceneWait(gMovieFrames[i]);
        if (gMovieTextures[i] != NULL) {
            VideoMemoryFree(gMovieTextures[i]);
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
    gMovieFrames[gMovieShown] = gFrame;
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
    gIsBuilding = 1;
    gClearRequested = 0;
    gFrame++;
    gDepth = 1.0f;
    gOpaque.count = gCutout.count = gBlended.count = 0;
    gOpaque.last[0] = gCutout.last[0] = gBlended.last[0] = 0;
}

static void ListSend(List *list, pvr_list_t type) {
    pvr_list_begin(type);
    if (list->count != 0) {
        pvr_prim(list->isReversed ? &list->data[list->max - list->count] : list->data, list->count * sizeof(Parameter));
    }
    pvr_list_finish();
}

/* Sends the lists, which stay as they are. */
static void FrameSend(void) {
    gIsWaiting = 1;
    pvr_wait_ready(); /* the PVR has begun to draw the last frame, its lists are not written any more */
    gIsWaiting = 0;
    pvr_scene_begin();
    ListSend(&gOpaque, PVR_LIST_OP_POLY);
    ListSend(&gCutout, PVR_LIST_PT_POLY);
    { /* before the end of the last list: the PVR may start at once then */
        irq_disable_scoped();

        gSceneFrames[gScenesSent & 3] = gFrame;
        gScenesSent++;
        FrameDrawnUpdate();
    }
    ListSend(&gBlended, PVR_LIST_TR_POLY);
    pvr_scene_finish();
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
    if (gCutout.count != 0) { /* a reversed list: its header is the last thing to be added */
        HeaderAdd(&gCutout);
    }
    FrameSend();
    gCanRepeat = 1;
    gIsBuilding = 0;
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

/* While the game loads or shows a movie it sends no frame in many vertical blanks. The last one is drawn again there: some
   emulators show a picture and hand over the sound only when the PVR draws. Without that they run several blanks at
   once, so the movie is too fast and the sound stutters. */
void GfxVBlank(void) {
    if (gClearRequested) {
        FrameBegin();
        gClipTop = 0;
        gClipBottom = SCREEN_PIXELS_Y;
        pvr_set_bg_color(0.0f, 0.0f, 0.0f);
        FrameEnd();
    } else if (gCanRepeat && !gIsBuilding && gScenesSent == gSentAtBlank && gFinishedAtBlank == gSentAtBlank) {
        FrameSend();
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

    gStatTiles = gStatPages = gStatEvicted = gStatPalettes = gStatHdTiles = gStatUsedBytes = gStatWait = 0;
    gStatPolygons = gStatThin = gStatRuns = gStatRunsMax = 0;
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
    gGfxStats.wait = ready - start + gStatWait;
    gGfxStats.build = built - ready - gStatWait;
    gGfxStats.send = STAT_TIME() - built;
    gGfxStats.tiles = gStatTiles;
    gGfxStats.pages = gStatPages;
    gGfxStats.evicted = gStatEvicted;
    gGfxStats.palettes = gStatPalettes;
    gGfxStats.parameters = gOpaque.count + gCutout.count + gBlended.count;
    gGfxStats.textureBytes = VideoMemoryAvailable();
    gGfxStats.renderTime = stats.rnd_last_time / 1000;
    gGfxStats.hdTiles = gStatHdTiles;
    gGfxStats.hdLoads = gHdFilesStats.loads;
    gGfxStats.usedBytes = gStatUsedBytes;
    gGfxStats.freeMemory = mallinfo().fordblks + (int)(_arch_mem_top - (uintptr_t)sbrk(0));
    gGfxStats.opaqueParameters = gOpaque.count;
    gGfxStats.cutoutParameters = gCutout.count;
    gGfxStats.blendedParameters = gBlended.count;
    gGfxStats.polygons = gStatPolygons;
    gGfxStats.thin = gStatThin;
    gGfxStats.runs = gStatRuns;
    gGfxStats.runsMax = gStatRunsMax;
    {
        int i;

        gGfxStats.banks4 = gGfxStats.banks8 = gGfxStats.colors8 = 0;
        for (i = 0; i < PALETTE_BANKS; i++) {
            if (gPalettes[i].lastFrame == gFrame && gPalettes[i].banks == 1) {
                gGfxStats.banks4++;
            } else if (gPalettes[i].lastFrame == gFrame && gPalettes[i].banks == 16) {
                gGfxStats.banks8++;
            }
        }
        for (i = 0; gCells != NULL && i < CELL_COLORS_MAX; i++) {
            gGfxStats.colors8 += gCellColors[i].lastFrame == gFrame;
        }
    }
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
