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

#define TILE_SHAPE_MASK 0x1F /* the tables have 32 shapes; only RopeFindCorner masks the bits above */
#define TILE_SHAPE_FULL 8
/* slopes: a pair of tiles, neighbours in x (1:2) or in y (2:1, steep); the other tile is shape ^ 1.
   FLOOR: solid below, CEILING: solid above; _L, _R: side of the solid part */
#define TILE_SLOPE_FLOOR_R 0x10
#define TILE_SLOPE_FLOOR_L 0x12
#define TILE_SLOPE_CEILING_R 0x14
#define TILE_SLOPE_CEILING_L 0x16
#define TILE_STEEP_FLOOR_R 0x18
#define TILE_STEEP_FLOOR_L 0x1A
#define TILE_STEEP_CEILING_R 0x1C
#define TILE_STEEP_CEILING_L 0x1E
#define TILE_SHAPE_STEEP 0x08      /* bit of the slopes */
#define TILE_STEEP_SIDE_MASK 0xFA  /* leaves TILE_STEEP_FLOOR_* of steep floors and ceilings */
#define TILE_SLOPE_KIND_MASK 0x16  /* leaves TILE_SLOPE_* of gentle and steep slopes */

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
#define MAP_MARK_DOOR 2        /* + door number 0-3 or: */
#define MAP_MARK_EXIT_LADDER 3 /* the exit ladder of a boss stage unrolls through these tiles */
#define MAP_MARK_START_LEFT 4  /* start position of the player, facing left; 5: facing right */
#define MAP_MARK_ENEMY_LEFT 4  /* + object type, facing left */
#define MAP_MARK_ENEMY_RIGHT 5

#define TILE_ATTR_COUNT 256 /* entries of the tables below */
extern u_short gTileAttrFlags[]; /* [TILE_ATTR_COUNT] */
#define TILE_ATTR_SLIPPERY 0x0001
#define TILE_ATTR_NO_HOOK 0x0002 /* the lure falls off */
#define TILE_ATTR_SPIKES 0x0004  /* deadly when the player lands on it */
extern short gTileAttrMoveX[];     /* [TILE_ATTR_COUNT] pixels moved in this frame: belts */
extern short gTileAttrMoveY[];     /* [TILE_ATTR_COUNT] pixels moved in this frame: lifts, pistons, pegs */
extern short gTileAttrBeltSpeed[]; /* [TILE_ATTR_COUNT] 1/256 pixel per frame */
extern u_short gTileAttrSpeedAccum[]; /* [TILE_ATTR_COUNT] fraction of the belt movement */

/* size; range tests read them as u_short: (u_short)x < (u_short)gMapPixelWidth */
extern short gMapWidth, gMapHeight;           /* in tiles */
extern short gMapPixelWidth, gMapPixelHeight;

/* border rows above and below the map, filled from its edge rows */
#define MAP_BORDER_ROWS 4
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

/* size of the cells on the screen in pixels */
#define MAP_FRONT_CELL_SIZE 16
#define MAP_BACK_CELL_SIZE 14

/* sizes of the arrays */
#define MAP_FRONT_CELL_MAX 0xC00
#define MAP_BACK_CELL_MAX 0xF08
#define MAP_POLY_LIST_MAX 0x6000 /* shorts */

/* entries of the ordering table */
#define OT_MAP_POLYS 4 /* + MapPoly.ot */
#define OT_MAP_BACK (DEPTH_BACK + 4)
#define OT_MAP_FRONT (DEPTH_FRONT + 4)

/* palettes of the map in VRAM: 16 rows of 16 palettes */
#define MAP_CLUT_Y 0x1E2

extern MapCell gMapFrontCells[]; /* [MAP_FRONT_CELL_MAX] nearest layer */
extern MapCell gMapBackCells[];  /* [MAP_BACK_CELL_MAX] layer behind the play plane, drawn at 14/16; has the doors */
extern short gMapFrontWidth, gMapFrontHeight; /* in cells */
extern short gMapBackWidth, gMapBackHeight;
extern short gMapPolys[];        /* [MAP_POLY_LIST_MAX] MapPoly entries of different size */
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

#define DEPTH_BACK 0x18   /* scale 56/64: gMapBackCells with the doors */
#define DEPTH_PLAYER 0x1C /* scale 60/64: player and objects */
#define DEPTH_FRONT 0x20  /* scale 1 */
#define DEPTH_COUNT 0x41

extern short gCameraX, gCameraY; /* upper left corner of the screen in the map */
extern short gCameraXByDepth[];  /* [DEPTH_COUNT] screen centre for each depth; enemy_update.c reads both as u_short */
extern short gCameraYByDepth[];
extern short gCameraRatioX, gCameraRatioY; /* place in the scroll range when the stage ended, 0-0x1000 */

/* entries of the two tables under a name of their own */
extern short gCameraCenterX[];    /* gCameraXByDepth[DEPTH_FRONT] */
extern short gDoorLayerScrollX[]; /* gCameraXByDepth[DEPTH_BACK] */
extern short gDoorLayerScrollY[]; /* gCameraYByDepth[DEPTH_BACK] */
/* declared by the callers:
     short gCameraCenterY (gCameraYByDepth[DEPTH_FRONT]): scalar in piston.c and water.c,
     array in boss_update.c, gimmick_draw.c, object.c and player_draw.c */

void CameraFollowPlayer(void);
void CameraSaveRatio(void);

/* ---- Background picture (BGP0.TIM to BGP3.TIM) ---- */

void BackgroundLoad(short area);
void BackgroundDraw(void);

#define BACKGROUND_WIDTH 320
#define BACKGROUND_CLUT_Y 0x1E1
#define BACKGROUND_VRAM_X 0x180 /* 8 bits per pixel; left 256 columns at y 0, the other 64 at y 0x100 */

extern char *kBackgroundFiles[];         /* [4] "\\BGP0.TIM;1" ... */
extern SPRT gBackgroundLeftSprites[];    /* [2] left 256 pixels */
extern SPRT gBackgroundRightSprites[];   /* [2] the other 64 */
extern DR_MODE gBackgroundLeftModes[];   /* [2] */
extern DR_MODE gBackgroundRightModes[];  /* [2] */

/* ---- Palette of the conveyor belts (conveyor_palette.c) ---- */

#define BELT_SPEED 0xA0 /* gTileAttrBeltSpeed of the belts, also the speed of the palette */
#define BELT_CLUT_Y 0x1E3
#define BELT_CLUT_A_X 0xC8 /* two places, 0x10 apart: one for each direction */
#define BELT_CLUT_B_X 0xE8

void ConveyorPaletteInit(void);
void ConveyorPaletteUpdate(void);
extern short gConveyorPalettePhase;     /* 8.8, 8 steps */
extern u_short gConveyorPaletteA[8][8]; /* 8 rotations of the first 8 colors */
extern u_short gConveyorPaletteB[8][8]; /* 8 rotations of the second 8 colors */

#endif /* GAME_MAP_H */
