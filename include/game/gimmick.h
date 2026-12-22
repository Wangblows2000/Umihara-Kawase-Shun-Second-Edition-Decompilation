/* Moving parts of the map: peg rows, lifts, pistons and the water. They write
   their shapes and surface numbers into the collision layers. Sources: src/gimmick/. */
#ifndef GAME_GIMMICK_H
#define GAME_GIMMICK_H

#include "psyq/libgpu.h"
#include "game/main.h"
#include "game/map.h"
#include "game/player.h"
#include "game/sprite.h"

/* A gimmick is one surface number (TILE_ATTR_*, map.h) with up to 8 places
   ("shafts") on the map that move together. */
#define GIMMICK_SHAFT_MAX 8
#define GIMMICK_ACTIVE 0x8000 /* bit of the flags: in use */

/* Row of rotating pegs, 0xA4 bytes. Instances: gPegRows[PEG_ROW_COUNT] */
typedef struct {
    short flags;       /* 0x00 GIMMICK_ACTIVE */
    short spriteIndex; /* 0x02 sprite of the end cap; + 1 = side */
    short width[GIMMICK_SHAFT_MAX];     /* 0x04 length of the row in tiles, 0 = shaft not used */
    short tileX[GIMMICK_SHAFT_MAX];     /* 0x14 */
    short tileY[GIMMICK_SHAFT_MAX];     /* 0x24 */
    u_short standing[GIMMICK_SHAFT_MAX]; /* 0x34 1 = rises from the floor, 0 = hangs */
    short speed[GIMMICK_SHAFT_MAX];     /* 0x44 phase steps per frame, 8.8 */
    short speedAccum[GIMMICK_SHAFT_MAX]; /* 0x54 fraction of speed */
    u_short phaseStep[GIMMICK_SHAFT_MAX]; /* 0x64 phase difference from peg to peg */
    u_short sinkPhase[GIMMICK_SHAFT_MAX]; /* 0x74 phase at which a peg starts to sink */
    short period[GIMMICK_SHAFT_MAX];    /* 0x84 length of the cycle */
    short phase[GIMMICK_SHAFT_MAX];     /* 0x94 phase of the first peg */
} PegRow;

/* Loop lift (endless chain of blocks) or load lift (block that sinks under
   load), 0x5E bytes. Instances: gLoopLifts, gLoadLifts, gTallLoadLifts */
typedef struct {
    short flags;       /* 0x00 GIMMICK_ACTIVE */
    short speed;       /* 0x02 1/256 pixel per frame; loop lift: positive = up, load lift: positive = down */
    short speedAccum;  /* 0x04 fraction of speed */
    short spriteIndex; /* 0x06 front */
    short travel;      /* 0x08 longest shaft in tiles; load lift: 0 = without end */
    short restSpeed;   /* 0x0A load lift: speed without load */
    short maxSpeed;    /* 0x0C load lift: speed limit */
    short height[GIMMICK_SHAFT_MAX];    /* 0x0E height of the shaft in tiles, 0 = not used */
    u_short tileX[GIMMICK_SHAFT_MAX];   /* 0x1E */
    u_short tileY[GIMMICK_SHAFT_MAX];   /* 0x2E */
    short spacing[GIMMICK_SHAFT_MAX]; /* 0x3E loop lift: pixels between two blocks */
    short pos[GIMMICK_SHAFT_MAX];       /* 0x4E position of the block in the shaft in pixels */
} Lift;

/* Piston, 0x42 bytes. Instances: gPistons[PISTON_COUNT] */
typedef struct {
    short flags;      /* 0x00 GIMMICK_ACTIVE */
    short speed;      /* 0x02 1/256 pixel per frame, changes its sign at the ends */
    short speedAccum; /* 0x04 fraction of speed */
    short pos;        /* 0x06 extension in pixels, 0 to stroke - 1 */
    short stroke;     /* 0x08 longest shaft in pixels */
    short pauseTimer; /* 0x0A frames left to wait; first value = start delay */
    short pauseRetracted; /* 0x0C wait at pos 0 */
    short pauseExtended;  /* 0x0E wait at the other end */
    short spriteIndex; /* 0x10 cap */
    short height[GIMMICK_SHAFT_MAX]; /* 0x12 height of the shaft in tiles, 0 = not used */
    short tileX[GIMMICK_SHAFT_MAX];  /* 0x22 */
    short tileY[GIMMICK_SHAFT_MAX];  /* 0x32 */
} Piston;

#define PEG_ROW_COUNT 4
#define LOOP_LIFT_COUNT 16
#define PISTON_COUNT 16 /* the first 8 stand on the floor, the others hang from the ceiling */
#define LOAD_LIFT_COUNT 8
#define TALL_LOAD_LIFT_COUNT 8

extern PegRow gPegRows[];
extern Lift gLoopLifts[]; /* the first 8 go up, the others down */
extern Piston gPistons[];
extern Lift gLoadLifts[];     /* 6 x 3 tiles */
extern Lift gTallLoadLifts[]; /* 3 x 6 tiles */

/* the same arrays, index = surface number (address of element -TILE_ATTR_...) */
extern PegRow gPegRowsById[];
extern Lift gLoopLiftsById[];
extern Piston gPistonsById[];
extern Lift gLoadLiftsById[];
extern Lift gTallLoadLiftsById[];

extern int gActiveGimmickKinds; /* kinds that the stage has */
#define GIMMICK_PEG_ROWS 0x01
#define GIMMICK_LOOP_LIFTS 0x02
#define GIMMICK_LOAD_LIFTS 0x04
#define GIMMICK_TALL_LOAD_LIFTS 0x08
#define GIMMICK_PISTONS 0x10

/* packets of the gimmicks and the water */
#define GIMMICK_PRIM_WORDS 0x600
extern int gGimmickPrimBuffers[][GIMMICK_PRIM_WORDS]; /* [2] one for each frame buffer */
extern int *gGimmickPrims;     /* the one of this frame */
extern short gGimmickPrimUsed; /* words used in it */

/* sprite sets of U3TRAP.BIN */
extern int *gTrapFile; /* the file while its sprites are loaded: offsets of the sets */
#define TRAP_SPRITE_WATER 2     /* + gWaterMode */
#define TRAP_SPRITE_LIFT 8
#define TRAP_SPRITE_TALL_LIFT 9
#define TRAP_SPRITE_PISTON 0xC  /* + (number & 1) */
#define TRAP_SPRITE_PEG 0x10    /* + (number & 1) */

/* ---- gimmick.c ---- */

void GimmickInit(void);
void GimmickLoadSprites(void);
void GimmickUpdateAll(void);
void GimmickDrawAll(void);
/* called by MapScanAttributes for the markers of a shaft; surface = TILE_ATTR_* + number */
void PegRowAdd(short tileX, int tileY, short surface);
void LoopLiftAdd(short tileX, int tileY, short surface);
void PistonAdd(short tileX, int tileY, short surface);
void LoadLiftAdd(short tileX, int tileY, short surface);

/* ---- peg_row.c ---- */

/* (PegRow *row, u_char surface); no parameters here because callers pass int values: */
void PegRowUpdate();
void PegRowDraw(PegRow *row, short surface);
void PegDrawCap(short x, short y, short angle, short spriteIndex, u_short shade);
void PegDrawBody(short x, short y, short height, short angle, short spriteIndex, short standing);

extern short kPegAngles[]; /* [8] rotation by position */
extern u_char *kPegUpperTiles[2]; /* tile shapes by height 0-16 of a peg: [0] hanging, [1] standing */
extern u_char *kPegLowerTiles[2];

/* ---- lift.c, load_lift.c ---- */

#define LIFT_BLOCK_HEIGHT 0x18
#define TALL_LIFT_BLOCK_HEIGHT 0x30

void LoopLiftUpdate(Lift *lift, short surface);
void LoopLiftDraw(Lift *lift, short surface);
void LoadLiftUpdate(Lift *lift, short surface, short blockHeight);
void LoadLiftDraw(Lift *lift, short surface, short blockHeight);
void TallLoadLiftDraw(Lift *lift, short surface, short blockHeight);
void LoadLiftApplyLoad(Lift *lift, short surface, short restSpeed);
void LoadLiftMoveTiles(Lift *lift, short surface, short newPos, short oldPos, short clear, short blockHeight);
void TallLoadLiftMoveTiles(Lift *lift, short surface, short newPos, short oldPos, short clear, short blockHeight);
void LiftStampTiles(short tileX, short pixelY, int surface, short shaftHeight, short movesDown);
void TallLiftStampTiles(short tileX, short pixelY, int surface, short shaftHeight, short movesDown);
void LiftClearTiles(short tileX, short pixelY, short shaftHeight, short unused);
short RopeGetPullOnSurface(short surface, Player *player);

/* tile shapes of a block by its y & 7; + 1 when it moves down */
extern u_char kLiftTopTiles[];    /* [12] */
extern u_char kLiftBottomTiles[]; /* [12] row below the block, 0 = open */
extern u_char kTallLiftTopTiles[];
extern u_char kTallLiftBottomTiles[];

/* ---- piston.c ---- */

void FloorPistonUpdate(Piston *piston, short surface);
void CeilingPistonUpdate(Piston *piston, short surface);
void FloorPistonDraw(Piston *piston, short surface);
void CeilingPistonDraw(Piston *piston, short surface);

/* ---- gimmick_draw.c. x, y: map pixels; bit 0 of surface selects the picture ---- */

void LiftDrawFrontSprite(short x, short y, short spriteIndex, short firstRow, short height, int surface);
void LiftDrawFrontWall(short x, short y, short w, short h, int surface);
void LiftDrawSides(short x, short y, short w, short h, int surface);
void LiftDrawSpikes(short x, short y, short w, short height);
void LiftDrawClipped(short x, short y, short shaftTop, short shaftHeight, short spriteIndex, short surface);
void PistonDrawBody(short x, short y, short height, short v, short angle, short surface);
void PistonDrawCap(short x, short y, int angle, short spriteIndex, short shade);

/* gOrderingTables + n entries: &x[i] = &gOrderingTables[i].ot[n] */
extern OTBUF gOtLiftSides[];   /* 0x1E */
extern OTBUF gOtGimmickCaps[]; /* 0x20 */
extern OTBUF gOtLiftSpikes[];  /* 0x22 */
extern OTBUF gOtLiftFront[];   /* 0x23 */
extern OTBUF gOtWater[];       /* 0x2D */

/* ---- gimmick_util.c. Most of them are only used as inline copies ---- */

short GimmickLoadSprite(short *cache, short entry);
short MapClearAttrRunDown(short tileX, short tileY, short surface);
short MapClearAttrRunRight(short tileX, short tileY, short surface);
short LightDot3(short x, short y, short z);
short LightDot2(short x, short y);
void TallLiftClearTiles(short tileX, short pixelY, short shaftHeight);
int PlayerIsCrushed(int unused, BoxBody *player);
short PistonStep(Piston *piston);
short PegGetHeight(short phase, short sinkPhase);

/* ---- Water (water.c) ---- */

extern short gWaterMode;
#define WATER_SWAYING 0
#define WATER_WAVES 1
extern short gWaterBaseLevel; /* y of the still surface */
extern short gWaterLevel;     /* y of the surface in this frame */
extern short gPrevWaterLevel; /* in the last frame */
extern short gWaterPhase;     /* frame counter */
extern SpriteDef *gWaterSprite;
extern short kWaterWaveParams[]; /* [8] MathNestedSine */

void WaterAdvance(void);
void WaterDraw(void);

#endif /* GAME_GIMMICK_H */
