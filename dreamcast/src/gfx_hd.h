/* The texture area in double resolution (gfx_hd.c), only for the renderer (gfx.c). */
#ifndef GFX_HD_H
#define GFX_HD_H

#include <stdint.h>

/* 1 bit mask, blue, green, red to ARGB1555; 0 is transparent, black with the mask bit is not */
static inline uint16_t ColorTo1555(uint32_t c) {
    if (c == 0) {
        return 0;
    }
    return 0x8000 | (c & 0x1F) << 10 | (c & 0x3E0) | (c >> 10 & 0x1F);
}

#define AREA_WIDTH 1024 /* texture area in texels of 16 bits */
#define AREA_HEIGHT 512
#define TILE_SIZE 16 /* unit of the conversion, in texels of the game */

extern uint16_t gTexels[AREA_HEIGHT][AREA_WIDTH]; /* the area as the game fills it, gfx.c */

typedef enum {
    TEXTURE_PAL4,  /* 4 bits, colors from a palette bank */
    TEXTURE_PAL8,  /* 8 bits, colors from 16 palette banks */
    TEXTURE_CLUT8, /* 8 bits in the texture area, stored with its colors */
    TEXTURE_CLUT4, /* the same for 4 bits, when all palette banks are in use */
    TEXTURE_RGB    /* 16 bits */
} TextureKind;

extern const int kTexelShift[]; /* log2 of the texels in 16 bits, by kind */
extern const int kMemoryBits[]; /* bits per texel in video memory */

/* The area is divided into blocks of 4 x 16 texels of 16 bits: a tile of 16 x 16 texels is one block with 4 bits
   per texel, two with 8 and four with 16 bits. */
#define BLOCK_WIDTH 4
#define BLOCK_HEIGHT 16
#define BLOCK_COLUMNS (AREA_WIDTH / BLOCK_WIDTH)
#define BLOCK_ROWS (AREA_HEIGHT / BLOCK_HEIGHT)
#define BLOCK_NUMBER(x, y) (((y) / BLOCK_HEIGHT) * BLOCK_COLUMNS + (x) / BLOCK_WIDTH)

/* for each block one bit for each of its texels of 16 bits: there is a picture in double resolution */
extern uint32_t gHdMasks[BLOCK_ROWS * BLOCK_COLUMNS][2];
/* number of the last change in the block */
extern uint32_t gBlockChanges[BLOCK_ROWS * BLOCK_COLUMNS];

/* Loads the index of the pictures. Returns 0 if there are none: then no other function may be called. */
int HdAreaInit(void);
/* The game has put a picture at this place, all inside the area. data: as given to LoadImage, or NULL for a plain
   color; dataW, dataH: its size, which can be larger. first, last: rows that are not the same as before, or -1. */
void HdAreaChanged(int x, int y, int w, int h, int first, int last, const void *data, int dataW, int dataH);
/* Converts the tile at x, y (texels of 16 bits) to dest, 32 x 32 texels in the order of a texture. colors: only for the
   kinds with colors, each one twice (in both halves of 32 bits). Returns: kinds with colors: 1 if no texel is
   transparent; TEXTURE_PAL4 and TEXTURE_PAL8: 1 if color number 0 occurs. */
int HdTileConvert(TextureKind kind, int x, int y, const uint32_t *colors, uint32_t *dest);
/* TEXTURE_PAL4: returns a bit for each color number in the tile. */
int HdTileColors(int x, int y);
/* TEXTURE_PAL8: returns 1 if no texel is transparent with these colors. */
int HdTileIsOpaque(int x, int y, const uint32_t *colors);

#endif /* GFX_HD_H */
