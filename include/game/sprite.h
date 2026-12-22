/* Sprites, textures, allocation of VRAM and CLUTs. */
#ifndef GAME_SPRITE_H
#define GAME_SPRITE_H

#include "psyq/libgpu.h"

/* Sprite in VRAM, 0x10 bytes. Instance: gSpriteDefs[SPRITE_DEF_MAX] */
typedef struct {
    short x, y;    /* 0x0 offset from the drawing position */
    short w, h;    /* 0x4 size in pixels */
    u_short u, v;  /* 0x8 position in the texture page */
    short tpage;   /* 0xC */
    u_short clut;  /* 0xE */
} SpriteDef;

#define SPRITE_DEF_MAX 0x100

extern SpriteDef gSpriteDefs[]; /* all loaded sprites */

/* packet buffers of the object sprites, one for each frame buffer */
#define SPRITE_PACKET_SIZE 0x200 /* shorts */
extern short gSpritePackets[][SPRITE_PACKET_SIZE]; /* [2] */
extern short gSpritePacketPos;                     /* used part of the current one, in shorts */

/* ---- Drawing (sprite.c). `ot`: entry of the ordering table; the result is the packet ----
   (NULL: off the screen or the buffer is full). flags: those of the object; only SPRITE_FACING_LEFT is used.
   Angles: ANGLE_FULL, scale: SPRITE_SCALE_ONE */
#define SPRITE_FACING_LEFT 0x0001 /* = OBJ_FACING_LEFT: as stored; without it the picture is mirrored */
#define SPRITE_SCALE_ONE 0x1000
#define SPRITE_SHADE_NORMAL 0x80 /* SpriteDrawShaded: colors as stored */

void *SpriteDraw(void *ot, short x, short y, short flags, SpriteDef *sprite);
void *SpriteDrawRotated(void *ot, short x, short y, short flags, SpriteDef *sprite, short angle);
void *SpriteDrawRotatedScaled(void *ot, short x, short y, short flags, SpriteDef *sprite, short angle, short scale);
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SpriteDef *sprite, short pinch, short scale);
/* (void *ot, short x, short y, short flags, SpriteDef *sprite, short quarters); no parameters here because callers
   pass int values: */
#ifdef DREAMCAST /* the SH-4 code needs the conversion in the caller */
void *SpriteDrawQuarterTurn(void *ot, short x, short y, short flags, SpriteDef *sprite, short quarters);
#else
void *SpriteDrawQuarterTurn();
#endif
/* object_spawn.c: SpriteDrawPinched with SPRITE_SCALE_ONE */
void SpriteDrawTaperedFullSize(void *ot, short x, short y, short flags, SpriteDef *sprite, short pinch);
/* declared by the callers:
     SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SpriteDef *sprite);   (shade: SPRITE_SHADE_NORMAL)
         enemy_update.c needs the parameters (void *, short, short, int, SpriteDef *) and no result */
#ifdef DREAMCAST /* the SH-4 code needs the real types in every file */
SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SpriteDef *sprite);
#endif

void SpriteInit(SPRT *sprt, short x, short y, u_char u, u_char v, short clut, short w, short h); /* ranking.c */

/* ---- TIM files (texture.c, TimLoadPacked, exit pictures, practice pictures) ---- */

typedef struct {
    u_int id;        /* 0x00 0x10 */
    u_int flags;     /* 0x04 */
#define TIM_HAS_CLUT 8
    u_int blockSize; /* 0x08 first block: CLUT or picture; size with these 12 bytes */
    short x, y;      /* 0x0C place in VRAM */
    short w, h;      /* 0x10 */
} TimHeader; /* 0x14 bytes */

/* TIM with 256 colors */
typedef struct {
    TimHeader header;    /* 0x000 */
    u_short clut[256];   /* 0x014 */
    u_int imageSize;     /* 0x214 */
    short imageX, imageY; /* 0x218 */
    u_short imageW, imageH; /* 0x21C */
    u_short pixels[1];   /* 0x220 */
} Tim8;

/* header of a later block of a TIM */
typedef struct {
    u_int size;   /* 0x0 with this header */
    short x, y;   /* 0x4 */
    short w, h;   /* 0x8 */
} TimBlock; /* 0xC bytes */

/* ---- Textures (texture.c) ---- */

/* place of one TIM of an archive in VRAM, 0xA bytes; index < 0 ends a list */
typedef struct {
    short index;        /* 0x0 number of the TIM in the archive */
    short x, y;         /* 0x2 */
    short clutX, clutY; /* 0x6 */
} TimPlacement;

extern TimPlacement kCommonTimList[];        /* [6] BGS.BIN */
extern TimPlacement *kBackgroundTimLists[];  /* [4] BG0.BIN to BG3.BIN */
extern char *kBackgroundFileNames[];         /* [4] "\\BG0.BIN;1" ... */

void TimArchiveLoad(char *name, TimPlacement *list);
void TimLoadPacked(void *data, int clutX, int clutY, int x, int y); /* ranking.c */
void BackgroundLoadTextures(short area);
short SpriteSetLoad(void *data);
void SpriteDefsReset(void);
extern short gSpriteDefCount;

/* layout of the wall texture (gimmick_draw.c) */
extern short gWallPatternMode;
#define WALL_PATTERN_GRID 0
#define WALL_PATTERN_ROW_SHIFT 1    /* every second row shifted by half */
#define WALL_PATTERN_COLUMN_SHIFT 2 /* every second column shifted by half */
extern u_short kWallPatternModes[]; /* [4] of each area */

/* font */
extern short gFontTPage;
extern u_short gFontClut;    /* CLUT 0; the color number is added */
#define FONT_X 0x140 /* place of the font in VRAM, y = 0 */
#define FONT_CLUT_Y 0x1E0
void FontLoad(void);

/* allocation of VRAM; mode: 0 = 4, 1 = 8, 2 = 16 bits per pixel */
#define VRAM_RECT_MAX 0x200
#define VRAM_ALLOC_LEFT 0x200 /* area for the sprites */
#define VRAM_ALLOC_TOP 0x100
#define VRAM_ALLOC_RIGHT 0x400
#define VRAM_ALLOC_BOTTOM 0x1FF
#define VRAM_PAGE_X_MASK 0xFFC0 /* left edge of the texture page of an x */
#define CLUT_ALLOC_FIRST_ROW 0x1F2
#define CLUT_ALLOC_ROWS 13

extern short gClutRowUsage[CLUT_ALLOC_ROWS]; /* bit for each used block of 16 colors */

extern RECT *gVramRects;     /* [VRAM_RECT_MAX] reserved texture areas */
extern short gVramRectCount;
extern short gVramSearchMode; /* arguments of the VramAlloc that runs; width in VRAM units */
extern u_short gVramSearchWidth, gVramSearchHeight;
extern RECT gClutAllocRect;  /* result of ClutAlloc */
extern short kVramPixelShift[4];   /* log2 of the pixels in a VRAM unit, by mode */
extern short kPixelsPerVramUnit[4];

void VramAllocInit(void);
void VramAllocFree(void);
RECT *VramAlloc(short w, short h, short mode);
short VramFitRightEdge(RECT *rect);
short VramFitBottomEdge(RECT *rect);
RECT *ClutAlloc(short w);

#endif /* GAME_SPRITE_H */
