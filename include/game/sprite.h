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
#define SPRITE_PACKET_SIZE 0x200
extern short gSpritePackets[][SPRITE_PACKET_SIZE]; /* [2] */
extern short gSpritePacketPos;                     /* used part of the current one, in shorts */

/* ---- Drawing (sprite.c). `ot`: entry of the ordering table; the result is the packet ----
   (NULL: off the screen or the buffer is full). flags: 0 = mirrored, bit 0 = as stored. Angles: ANGLE_FULL,
   scale: 0x1000 = 1.0 */

void *SpriteDraw(void *ot, short x, short y, short flags, SpriteDef *sprite);
void *SpriteDrawRotated(void *ot, short x, short y, short flags, SpriteDef *sprite, short angle);
void *SpriteDrawRotatedScaled(void *ot, short x, short y, short flags, SpriteDef *sprite, short angle, short scale);
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SpriteDef *sprite, short pinch, short scale);
/* (void *ot, short x, short y, short flags, SpriteDef *sprite, short quarters); no parameters here because callers pass int values: */
void *SpriteDrawQuarterTurn();
void SpriteDrawTaperedFullSize(int ot, short x, short y, short flags, int sprite, short pinch); /* object_spawn.c */
/* declared by the callers:
     SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SpriteDef *sprite);   (sprite.c, 0x80 = normal)
         enemy_update.c needs the parameters (void *, short, short, int, SpriteDef *) and no result */

void SpriteInit(SPRT *sprt, short x, short y, u_char u, u_char v, short clut, short w, short h); /* ranking.c */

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
extern char kFontFileName[]; /* "\\U3FONT.BIN;1" */
void FontLoad(void);

/* allocation of VRAM; mode: 0 = 4, 1 = 8, 2 = 16 bits per pixel */
#define VRAM_RECT_MAX 0x200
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
