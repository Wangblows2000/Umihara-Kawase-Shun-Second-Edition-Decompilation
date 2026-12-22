/* Stage map: shape and attribute layers, visible tile layers, camera,
   background, conveyor belts. Sources: src/map/. */
#ifndef GAME_MAP_H
#define GAME_MAP_H

#include "psyq/libgpu.h"
#include "game/collision.h"

/* ---- Collision layers: one byte for each 8x8 tile, row stride gMapWidth ---- */

extern u_char *gMapShapes; /* shape of each tile: 0 open, 1-8 filled n pixels from below (8 = full),
                              9-15 filled 16 - n pixels from above, from 0x10 on slopes */
extern u_char *gMapAttrs;  /* attribute of each tile: TILE_ATTR_* or MAP_MARK_* (only in open tiles) */

/* numbers from 0x10 on are surfaces: index of the gTileAttr... tables */
#define TILE_ATTR_BELT_RIGHT 0x14
#define TILE_ATTR_BELT_LEFT 0x15
#define TILE_ATTR_PEG_ROW 0x1C        /* 4 peg rows */
#define TILE_ATTR_LOOP_LIFT 0x20      /* 16 loop lifts */
#define TILE_ATTR_PISTON 0x30         /* 16 pistons; from 0x38 on they hang from the ceiling */
#define TILE_ATTR_LOAD_LIFT 0x40      /* 8 load lifts */
#define TILE_ATTR_TALL_LOAD_LIFT 0x48 /* 8 tall load lifts */

/* attributes of open tiles; the markers stand in pairs, the second tile has the value */
#define MAP_MARK_LADDER 1
#define MAP_MARK_DOOR 2        /* + door number 0-3; 4 and 5: start position of the player, facing left and right */
#define MAP_MARK_ENEMY_LEFT 4  /* + object type, facing left */
#define MAP_MARK_ENEMY_RIGHT 5

extern u_short gTileAttrFlags[]; /* [256] */
#define TILE_ATTR_SLIPPERY 0x0001
#define TILE_ATTR_NO_HOOK 0x0002 /* the lure falls off */
#define TILE_ATTR_SPIKES 0x0004  /* deadly when the player lands on it */
extern short gTileAttrMoveX[];     /* [256] pixels moved in this frame: belts */
extern short gTileAttrMoveY[];     /* [256] pixels moved in this frame: lifts, pistons, pegs */
extern short gTileAttrBeltSpeed[]; /* [256] 1/256 pixel per frame */
extern u_short gTileAttrSpeedAccum[]; /* [256] fraction of the belt movement */

/* size. Read as u_short: gMapWidth in boss_init.c, enemy_update.c, gimmick.c, lift.c,
   object_spawn.c, pixel_collision.c; gMapHeight in object_spawn.c, rope.c; gMapPixelWidth in
   box_collision.c, pixel_collision.c, player_rope.c, rope.c */
extern short gMapWidth, gMapHeight;           /* in tiles */
extern short gMapPixelWidth, gMapPixelHeight;

/* 4 border rows above and below the map, filled from its edge rows */
extern u_char *gMapShapesBuffer, *gMapAttrsBuffer; /* start of the buffers */
extern u_char *gMapShapesAbove, *gMapAttrsAbove;   /* last row above */
extern u_char *gMapShapesBelow, *gMapAttrsBelow;   /* first row below */

/* declared by the callers:
     gDoorTiles (short [4], tile index of each door number, 0 = none; 0-2 are the indices of
     StageDef.exits): player.c defines it with its size for $gp addressing, map_load.c and boss_init.c
     need it without size */

#define MAP_BUFFER_SIZE 0x8000 /* work buffer of the collision layers */

void MapLoadCollision(u_char *buffer, short *map);
void MapScanAttributes(void);

/* ---- Visible layers: 16x16 tiles ---- */

/* cell of a tile layer, 4 bytes. Instances: gMapFrontCells, gMapBackCells */
typedef struct {
    u_char drawMode; /* 0x0 index of gMapDrawModes, 0 = empty */
    u_char clut;     /* 0x1 index of gMapCluts */
    u_short uv;      /* 0x2 texture position: u in the low byte, v in the high byte */
} MapCell;

#define MAP_CELL_V(cell) (((u_char *)&(cell)->uv)[1])

/* Unpacked map file: five shorts, then the front cells, the back cells, the
   shapes, the attributes and the MapPoly list.
     [0] shorts that follow, [1] width and [2] height in cells, [3] length of the
     polygon list in shorts, [4] length of both cell layers in shorts */

typedef struct {
    DR_MODE drawMode;
    SPRT sprite;
} MapPolySprite; /* 0x20 bytes */

/* Polygon or sprite with depth, 0x14 bytes + primitive. Instances: gMapPolys */
typedef struct {
    short type;     /* 0x00 MAP_POLY_* */
#define MAP_POLY_END 0
#define MAP_POLY_SPRITE 1
#define MAP_POLY_TRIANGLE 2
#define MAP_POLY_QUAD 3
    short size;     /* 0x02 length of the primitive in shorts */
    short left, top;     /* 0x04 drawn while the camera is in this range */
    short right, bottom; /* 0x08 */
    u_char depth[4]; /* 0x0C layer of each corner; quad: [3] is corner 2, [2] is corner 3 */
    u_char ot;      /* 0x10 entry of the ordering table - 4 */
    u_char facing;  /* 0x11 bits 0-3: direction of the face, 0 = always drawn */
    u_char pad12[2];
    union {
        MapPolySprite sprite;
        POLY_FT3 triangle;
        POLY_FT4 quad;
    } prim;         /* 0x14 */
} MapPoly;

/* packets of the tiles for one frame buffer */
typedef struct {
    u_char data[0x2284];
} FrontTilePackets;

typedef struct {
    u_char data[0x3310];
} BackTilePackets;

#define MAP_POLY_PACKET_SIZE 0x1000 /* shorts */

extern MapCell gMapFrontCells[]; /* [0xC00] nearest layer */
extern MapCell gMapBackCells[];  /* [0xF08] layer behind the play plane, drawn at 14/16; has the doors */
extern short gMapFrontWidth, gMapFrontHeight; /* in cells */
extern short gMapBackWidth, gMapBackHeight;
extern short gMapPolys[];        /* [0x6000] MapPoly entries of different size */
extern u_short gMapCluts[];      /* [256] */
extern DR_MODE gMapDrawModes[];  /* [256] */
extern FrontTilePackets gFrontTilePackets[]; /* [2] */
extern BackTilePackets gBackTilePackets[];   /* [2] */
extern short gMapPolyPackets[][MAP_POLY_PACKET_SIZE]; /* [2] */

void MapDrawInit(void);
void MapLoadLayers(short *map);
void *MapBuildFrontTiles(short x, short y, MapCell *cells, void *buffer);
void *MapBuildBackTiles(short x, short y, MapCell *cells, void *buffer);
void MapDrawPolys(void);
void MapDrawAll(void);

/* ---- Camera. A point of depth z (0-0x40) has the scale (z + 0x20) / 64 ---- */

#define DEPTH_PLAYER 0x1C /* scale 60/64: player and objects */
#define DEPTH_FRONT 0x20  /* scale 1 */
#define DEPTH_COUNT 0x41

extern short gCameraX, gCameraY; /* upper left corner of the screen in the map */
extern short gCameraXByDepth[];  /* [DEPTH_COUNT] centre of the screen for each depth; enemy_update.c reads both as u_short */
extern short gCameraYByDepth[];
extern short gCameraRatioX, gCameraRatioY; /* place in the scroll range when the stage ended, 0-0x1000 */

/* entries of the two tables under a name of their own */
extern short gCameraCenterX[];    /* gCameraXByDepth[DEPTH_FRONT] */
extern short gDoorLayerScrollX[]; /* gCameraXByDepth[0x18] */
extern short gDoorLayerScrollY[]; /* gCameraYByDepth[0x18] */
/* declared by the callers:
     short gCameraCenterY (gCameraYByDepth[DEPTH_FRONT]): scalar in piston.c and water.c,
     array in boss_update.c, gimmick_draw.c, object.c and player_draw.c */

void CameraFollowPlayer(void);
void CameraSaveRatio(void);

/* ---- Background picture (BGP0.TIM to BGP3.TIM) ---- */

void BackgroundLoad(short area);
void BackgroundDraw(void);

extern char *kBackgroundFiles[];         /* [4] "\\BGP0.TIM;1" ... */
extern SPRT gBackgroundLeftSprites[];    /* [2] left 256 pixels */
extern SPRT gBackgroundRightSprites[];   /* [2] the other 64 */
extern DR_MODE gBackgroundLeftModes[];   /* [2] */
extern DR_MODE gBackgroundRightModes[];  /* [2] */

/* ---- Palette of the conveyor belts (conveyor_palette.c) ---- */

void ConveyorPaletteInit(void);
void ConveyorPaletteUpdate(void);
extern short gConveyorPalettePhase;     /* 8.8, 8 steps */
extern u_short gConveyorPaletteA[8][8]; /* 8 rotations of the first 8 colors */
extern u_short gConveyorPaletteB[8][8]; /* 8 rotations of the second 8 colors */

#endif /* GAME_MAP_H */
