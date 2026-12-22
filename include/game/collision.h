/* Collision of boxes and points with the shape map (src/collision/). */
#ifndef GAME_COLLISION_H
#define GAME_COLLISION_H

#include "game/object.h"
#include "game/player.h"

/* Result of the box moves (CollideMove..., MapMoveBox4, ObjectMoveBox...,
   ObjectDef.move). The upper 16 bits are the attribute of the floor tile, for the
   4x4 box also that of a ceiling. */
#define HIT_FLOOR_ATTR(hit) (((hit) >> 16) & 0xFF)
#define HIT_FLOOR 0x8000
#define HIT_CEILING 0x4000
#define HIT_WALL_LEFT 0x2000
#define HIT_WALL_RIGHT 0x1000
#define HIT_WALLS 0x3000
#define HIT_SLOPE_MASK 0x0F00
#define HIT_SLOPE_RIGHT 0x0100       /* gentle slope, falls to the right */
#define HIT_SLOPE_RIGHT_STEEP 0x0200
#define HIT_SLOPE_LEFT 0x0400        /* gentle slope, falls to the left */
#define HIT_SLOPE_LEFT_STEEP 0x0800
/* CollideMove12x12 uses the four bits with another meaning: */
#define HIT12_CEILING 0x0100         /* always set together with HIT_CEILING */
#define HIT12_SLOPE_RIGHT 0x0200     /* with HIT_WALL_RIGHT: the wall is a steep slope */
#define HIT12_FLOOR 0x0400           /* always set together with HIT_FLOOR */
#define HIT12_SLOPE_LEFT 0x0800      /* with HIT_WALL_LEFT */
#define HIT_CEILING_SLOPE_LEFT 0x0080  /* the ceiling pushes to the left */
#define HIT_CEILING_SLOPE_RIGHT 0x0040 /* the ceiling pushes to the right */
#define HIT_CEILING_SLOPE_MASK 0x00C0
#define HIT_STUCK 0x0001             /* no free position: the player dies, objects are killed */

/* ---- box_collision.c ----
   The two box moves take the player or an object: both start with the same
   0x1C bytes (flags to floorAttr). Cast an Object * to Player *. */
int CollideMove16x32(Player *body);
int CollideMove12x12(Player *body);
short MapIsRowBlocked16(short x, short y);
short MapIsBoxBlocked16x32(short x, short y);
short MapCollectRowMasks(short tile, short column, short width, u_char firstMask, u_char lastMask, short count,
    u_char *out);
short MapProbeBox12(int x, int y, u_char *out, short *pos);

/* ---- pixel_collision.c ---- */
/* declared by the callers:
     int MapTestBox4(short x, short y);   boss_update.c needs it without parameters */
#ifdef DREAMCAST /* the SH-4 code needs the real types in every file */
int MapTestBox4(short x, short y);
#endif
short MapTestBox12(short x, short y);

/* result of MapTestPoint and RopeProbeLure: 0 = free, TILE_HIT_OUTSIDE = left or right of the map,
   else TILE_HIT | shape << 8 | attribute of the tile */
#define TILE_HIT 0x8000
#define TILE_HIT_OUTSIDE (-1)
#define TILE_HIT_SHAPE(hit) (((hit) >> 8) & 0x7F)
#define TILE_HIT_ATTR(hit) ((hit) & 0xFF)
#define TILE_HIT_PAIR_MASK 0x7E00 /* both shapes of a slope: compare with TILE_... << 8 */
short MapTestPoint(short x, short y);
int MapMoveBox4(Object *obj);
int ObjectMoveBox16x32(Object *obj);
int ObjectMoveBox12(Object *obj);
int ObjectMoveBox4(Object *obj);

/* ---- Tables of the tile shapes 0-31 (8x8 pixels) ---- */
extern u_char kTileColumnMasks[][8]; /* [32] of each column: bit n = pixel row n is solid */
extern u_char kTileRowMasks[][8];    /* [32] of each row: bit n = pixel column n is solid */
extern short kTileSolidTop[][8];     /* [32] of each column: first solid row, 8 = empty; steep ceilings: all 0 */
extern short kTileSolidBottom[][8];  /* [32] of each column: row after the last solid one, 0 = empty;
                                        steep floors: all 0 */
extern u_char kTileTopRows[];        /* [32] first solid row, 0 when the shape reaches the upper edge */
extern u_char kTileBottomRows[];     /* [32] last solid row, bit 7 when the shape reaches the lower edge */
extern u_char kTileShapeAbove[];     /* [32] shape that continues it past the upper map edge, 0 or 8 */
extern u_char kTileShapeBelow[];     /* [32] shape that continues it past the lower map edge, 0 or 8 */

/* floor and ceiling slopes of the 16x32 box */
extern const short kFootSlopeOffset[][16];   /* [16] slope bits, box column: pixels the floor may rise above the feet */
extern const u_short kLeftFootSlopeBits[];   /* [32] shape under the left foot: 1 gentle, 2 steep, fall to the right */
extern const u_short kRightFootSlopeBits[];  /* [32] shape under the right foot: 4 gentle, 8 steep, fall to the left */
extern const short kCeilingSlopeAtLeft[];    /* [32] 1 = steep ceiling slope that pushes to the right */
extern const short kCeilingSlopeAtRight[];   /* [32] 1 = steep ceiling slope that pushes to the left */
extern const u_short kCeilingLeftSlopeFlag[];  /* [32] HIT_CEILING_SLOPE_RIGHT for these shapes */
extern const u_short kCeilingRightSlopeFlag[]; /* [32] HIT_CEILING_SLOPE_LEFT for these shapes */

/* masks for the first and last tile of a box, by position in the tile */
extern u_char kFootMaskLeft[8];      /* columns from n on: left tile under the 16x32 box */
extern u_char kFootMaskRight[8];     /* columns below n: right tile */
extern u_char kFeetFirstColMask[8];  /* the same for the 12x12 box */
extern u_char kFeetLastColMask[8];
extern u_char kBoxTopRowMask[8];     /* rows from n on: top tile of the 16x32 box */
extern u_char kProbeTopRowMask[8];   /* rows from n on: first tile of the 12x12 box */
extern u_char kProbeBottomRowMask[8]; /* rows below n: last tile */
extern u_char kBitMask[8];           /* 1 << n */
extern u_char kPixelRowBits[8];      /* 1 << n */

#endif /* GAME_COLLISION_H */
