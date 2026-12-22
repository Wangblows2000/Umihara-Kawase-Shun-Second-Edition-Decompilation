/* Gimmicks as a whole: reset at the start of a stage, registration of the shafts that the
   map scan finds, sprites, and the update and drawing of all of them. */

#include "common.h"
#include "game/file.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/sprite.h"
#include "game/stage.h"

/* Defined here: reached through $gp */
u_char *gMapShapes;
u_char *gMapAttrs;
short gMapWidth;
short gMapHeight;
short gMapPixelHeight;
int *gGimmickPrims;
short gGimmickPrimUsed;
short gDrawBufferIndex;
int *gTrapFile;
int gActiveGimmickKinds;
short gWaterPhase;
short gWaterMode;
short gWaterBaseLevel;
short gWaterLevel;
short gPrevWaterLevel;
SpriteDef *gWaterSprite;

/* Marks all gimmicks and their shafts unused and resets the tables of the surfaces. */
void GimmickInit(void) {
    short i;
    short j;
    char unused[8]; /* only takes room on the stack, as in the original */

    for (i = 0; i < PEG_ROW_COUNT; i++) {
        gPegRows[i].flags = 0;
        for (j = 0; j < GIMMICK_SHAFT_MAX; j++) {
            gPegRows[i].width[j] = 0;
        }
    }
    for (i = 0; i < LOOP_LIFT_COUNT; i++) {
        gLoopLifts[i].flags = 0;
        for (j = 0; j < GIMMICK_SHAFT_MAX; j++) {
            gLoopLifts[i].height[j] = 0;
        }
    }
    for (i = 0; i < PISTON_COUNT; i++) {
        gPistons[i].flags = 0;
        for (j = 0; j < GIMMICK_SHAFT_MAX; j++) {
            gPistons[i].height[j] = 0;
        }
    }
    for (i = 0; i < LOAD_LIFT_COUNT; i++) {
        gLoadLifts[i].flags = 0;
        for (j = 0; j < GIMMICK_SHAFT_MAX; j++) {
            gLoadLifts[i].height[j] = 0;
        }
    }
    for (i = 0; i < TALL_LOAD_LIFT_COUNT; i++) {
        gTallLoadLifts[i].flags = 0;
        for (j = 0; j < GIMMICK_SHAFT_MAX; j++) {
            gTallLoadLifts[i].height[j] = 0;
        }
    }
    for (i = 0; i < TILE_ATTR_COUNT; i++) {
        gTileAttrFlags[i] = 0;
        gTileAttrMoveX[i] = 0;
        gTileAttrSpeedAccum[i] = 0;
        gTileAttrBeltSpeed[i] = 0;
    }
    /* surfaces with a fixed meaning */
    gTileAttrFlags[0x10] = TILE_ATTR_SLIPPERY | TILE_ATTR_NO_HOOK;
    gTileAttrFlags[0x11] = TILE_ATTR_SLIPPERY | TILE_ATTR_NO_HOOK;
    gTileAttrFlags[0x12] = TILE_ATTR_SPIKES;
    gTileAttrFlags[0x13] = TILE_ATTR_SPIKES;
    gTileAttrBeltSpeed[TILE_ATTR_BELT_RIGHT] = BELT_SPEED;
    gTileAttrBeltSpeed[TILE_ATTR_BELT_LEFT] = -BELT_SPEED;
    /* the last loop lift of each direction has spikes */
    gTileAttrFlags[TILE_ATTR_LOOP_LIFT + LOOP_LIFT_UP_COUNT - 1] = TILE_ATTR_SPIKES;
    gTileAttrFlags[TILE_ATTR_LOOP_LIFT + LOOP_LIFT_COUNT - 1] = TILE_ATTR_SPIKES;
}

/* Inline copy of GimmickLoadSprite (gimmick_util.c). */
static inline short GimmickLoadSpriteInline(short *cache, short entry) {
    if (entry != 0 && cache[entry] == -1) {
        cache[entry] = SpriteSetLoad((char *)gTrapFile + gTrapFile[entry]);
    }
    return cache[entry];
}

/* Loads the sprites of the gimmick kinds that the stage has, sets gActiveGimmickKinds,
   and sets up the water from the stage definition. */
void GimmickLoadSprites(void) {
    short cache[256]; /* first sprite of each entry of the trap file, -1 = not loaded */
    short i;
    u_short waterHeight;

    for (i = 0; i < 256; i++) {
        cache[i] = -1;
    }
    gTrapFile = FileLoad("\\U3TRAP.BIN;1", NULL);
    gActiveGimmickKinds = 0;
    for (i = 0; i < PEG_ROW_COUNT; i++) {
        if (gPegRows[i].flags != 0) {
            gPegRows[i].spriteIndex = GimmickLoadSpriteInline(cache, (i & 1) + TRAP_SPRITE_PEG);
            gActiveGimmickKinds |= GIMMICK_PEG_ROWS;
        }
    }
    for (i = 0; i < LOOP_LIFT_COUNT; i++) {
        if (gLoopLifts[i].flags != 0) {
            gLoopLifts[i].spriteIndex = GimmickLoadSpriteInline(cache, TRAP_SPRITE_LIFT);
            gActiveGimmickKinds |= GIMMICK_LOOP_LIFTS;
        }
    }
    for (i = 0; i < PISTON_COUNT; i++) {
        if (gPistons[i].flags != 0) {
            gPistons[i].spriteIndex = GimmickLoadSpriteInline(cache, (i & 1) + TRAP_SPRITE_PISTON);
            gActiveGimmickKinds |= GIMMICK_PISTONS;
        }
    }
    for (i = 0; i < LOAD_LIFT_COUNT; i++) {
        if (gLoadLifts[i].flags != 0) {
            gLoadLifts[i].spriteIndex = GimmickLoadSpriteInline(cache, TRAP_SPRITE_LIFT);
            gActiveGimmickKinds |= GIMMICK_LOAD_LIFTS;
        }
    }
    for (i = 0; i < TALL_LOAD_LIFT_COUNT; i++) {
        if (gTallLoadLifts[i].flags != 0) {
            gTallLoadLifts[i].spriteIndex = GimmickLoadSpriteInline(cache, TRAP_SPRITE_TALL_LIFT);
            gActiveGimmickKinds |= GIMMICK_TALL_LOAD_LIFTS;
        }
    }
    gWaterPhase = 0;
    gWaterMode = (gStageDefs[gStageIndex].water & WATER_WAVES_FLAG) != 0;
    waterHeight = gStageDefs[gStageIndex].water & WATER_HEIGHT_MASK;
    gWaterLevel = gPrevWaterLevel = gWaterBaseLevel = gMapPixelHeight - waterHeight;
    gWaterSprite = &gSpriteDefs[SpriteSetLoad((char *)gTrapFile + gTrapFile[gWaterMode + TRAP_SPRITE_WATER])];
    FileRelease(gTrapFile);
}

/* Like MapClearAttrRunDown (gimmick_util.c): clears the open tiles with the attribute `surface` from the tile
   with the index `tile` in row tileY downwards; returns their number. */
static inline short MapClearAttrColumn(short tile, short tileY, short surface) {
    short n;

    for (n = 0; tileY + n < gMapHeight; n++) {
        if (gMapShapes[tile] != 0) {
            break;
        }
        if (gMapAttrs[tile] != surface) {
            break;
        }
        gMapAttrs[tile] = 0;
        tile += gMapWidth;
    }
    return n;
}

/* &gMapAttrs[index]; the sum in int keeps the index as the first operand, as in the original */
#define MAP_ATTR_PTR(index) ((u_char *)((index) + (int)gMapAttrs))

/* Adds a shaft to a loop lift. The column of markers starts at (tileX, tileY); the tiles to the right of the
   first one have the spacing of the blocks, the start position and the speed (0-0x80, in 1/128 pixel; 0 = 0x40
   for a new lift). The shaft is one tile longer than the column at both ends. */
void LoopLiftAdd(short tileX, short tileY, short surface) {
    u_char *params;
    short spacing;
    short pos;
    int speedParam;
    short speed;
    short n;
    short k;
    Lift *lift;

    params = MAP_ATTR_PTR((short)(tileX + tileY * gMapWidth));
    spacing = params[1];
    if (spacing == 0) {
        spacing = 0x100;
    }
    if (spacing < 0x30) {
        spacing = 0x30;
    }
    pos = params[2] % spacing;
    speedParam = params[3];
    params[3] = 0;
    params[2] = 0;
    params[1] = 0;
    n = MapClearAttrColumn(tileX + tileY * gMapWidth, tileY, surface);
    lift = &gLoopLiftsById[surface];
    if (!(lift->flags & GIMMICK_ACTIVE)) {
        lift->flags = GIMMICK_ACTIVE;
        if (speedParam == 0) {
            speedParam = 0x40;
        }
        lift->speedAccum = 0;
        lift->travel = 0;
    }
    speed = speedParam;
    if (speed != 0 && speed < 0x81) {
        lift->speed = (surface - TILE_ATTR_LOOP_LIFT < LOOP_LIFT_UP_COUNT) ? (speed * 2) : (speed * -2);
    }
    for (k = 0; k < GIMMICK_SHAFT_MAX; k++) {
        if (lift->height[k] == 0) {
            break;
        }
    }
    if (k < GIMMICK_SHAFT_MAX) {
        lift->height[k] = n + 2;
        lift->tileX[k] = tileX;
        lift->tileY[k] = tileY - 1;
        lift->spacing[k] = spacing;
        lift->pos[k] = pos;
        if (lift->travel < lift->height[k]) {
            lift->travel = lift->height[k];
        }
    }
}

/* Adds a shaft to a load lift (both kinds). The second tile to the right of the first marker has the start
   position; in the row below stand the speed without load (signed, in 1/128 pixel) and the speed limit.
   The spacing is read after its tile was cleared: it is always 0, so that load lifts never become endless chains
   (Lift.travel 0). */
void LoadLiftAdd(short tileX, short tileY, short surface) {
    u_char *params;
    u_char *paramsBelow;
    short tile;
    short spacing;
    short pos;
    short restSpeed;
    short maxSpeed;
    short n;
    short k;
    Lift *lift;

    tile = tileX + tileY * gMapWidth;
    params = MAP_ATTR_PTR(tile);
    paramsBelow = MAP_ATTR_PTR(tile + gMapWidth);
    pos = params[2];
    restSpeed = (signed char)paramsBelow[1] * 2;
    maxSpeed = paramsBelow[2];
    paramsBelow[2] = 0;
    paramsBelow[1] = 0;
    params[2] = 0;
    params[1] = 0;
    spacing = params[1];
    n = MapClearAttrColumn(tileX + tileY * gMapWidth, tileY, surface);
    if (surface < TILE_ATTR_TALL_LOAD_LIFT) {
        lift = &gLoadLiftsById[surface];
    } else {
        lift = &gTallLoadLiftsById[surface];
    }
    if (!(lift->flags & GIMMICK_ACTIVE)) {
        lift->flags = GIMMICK_ACTIVE;
        lift->speed = 0;
        lift->speedAccum = 0;
        lift->restSpeed = 0;
        lift->maxSpeed = 0x100;
        lift->travel = 0;
        lift->spacing[0] = 0;
        lift->pos[0] = 0;
    }
    if (maxSpeed != 0) {
        lift->maxSpeed = maxSpeed;
    }
    if (restSpeed != 0) {
        lift->speed = restSpeed;
        lift->restSpeed = restSpeed;
    }
    if (spacing != 0) {
        lift->spacing[0] = spacing;
    }
    if (pos != 0) {
        lift->pos[0] = pos;
    }
    for (k = 0; k < GIMMICK_SHAFT_MAX; k++) {
        if (lift->height[k] == 0) {
            break;
        }
    }
    if (k < GIMMICK_SHAFT_MAX) {
        lift->height[k] = n + 2;
        lift->tileX[k] = tileX;
        lift->tileY[k] = tileY - 1;
        if (lift->spacing[0] != 0) {
            lift->travel = 0;
            return;
        }
        if (lift->travel < lift->height[k]) {
            lift->travel = lift->height[k];
        }
    }
}

/* Adds a shaft to a piston. The tiles to the right of the first marker have the speed (0-0x80, in 1/128 pixel),
   the start delay and the pauses at the two ends (units: Piston.pauseTimer); 0 = keep the value. */
void PistonAdd(short tileX, short tileY, short surface) {
    u_char *params;
    short speed;
    short startDelay;
    short pauseRetracted;
    short pauseExtended;
    short n;
    short k;
    Piston *piston;

    params = MAP_ATTR_PTR((short)(tileX + tileY * gMapWidth));
    speed = params[1];
    startDelay = params[2];
    pauseRetracted = params[3];
    pauseExtended = params[4];
    params[1] = params[2] = params[3] = params[4] = 0;
    n = MapClearAttrColumn(tileX + tileY * gMapWidth, tileY, surface);
    piston = &gPistonsById[surface];
    if (!(piston->flags & GIMMICK_ACTIVE)) {
        piston->flags = GIMMICK_ACTIVE;
        piston->speed = 0x80;
        piston->speedAccum = 0;
        piston->pos = 0;
        piston->stroke = 0;
        piston->pauseRetracted = piston->pauseExtended = 0x10;
        piston->pauseTimer = 0;
    }
    if (piston->stroke < (n + 2) * 8) {
        piston->stroke = (n + 2) * 8;
    }
    if (speed != 0 && speed < 0x81) {
        piston->speed = speed * 2;
    }
    if (startDelay != 0) {
        piston->pauseTimer = startDelay;
    }
    if (pauseRetracted != 0) {
        piston->pauseRetracted = pauseRetracted;
    }
    if (pauseExtended != 0) {
        piston->pauseExtended = pauseExtended;
    }
    for (k = 0; k < GIMMICK_SHAFT_MAX; k++) {
        if (piston->height[k] == 0) {
            break;
        }
    }
    if (k < GIMMICK_SHAFT_MAX) {
        piston->height[k] = n + 2;
        piston->tileX[k] = tileX;
        piston->tileY[k] = tileY - 1;
    }
}

/* Like MapClearAttrColumn, from column tileX to the right. */
static inline short MapClearAttrRow(short tile, short tileX, short surface) {
    short n;

    for (n = 0; tileX + n < gMapWidth; n++) {
        if (gMapShapes[tile] != 0) {
            break;
        }
        if (gMapAttrs[tile] != surface) {
            break;
        }
        gMapAttrs[tile] = 0;
        tile++;
    }
    return n;
}

/* Adds a row of pegs. The markers fill the upper one of its two rows of tiles; in the row below stand the speed,
   the phase difference from peg to peg (signed), the time up, the time down and the first phase. The pegs rise
   from the floor when the tile above is open, otherwise they hang. */
void PegRowAdd(short tileX, short tileY, short surface) {
    u_char *params;
    short speed;
    short phaseStep;
    short upTime;
    short downTime;
    short phase;
    short n;
    short k;
    short standing;
    short pair;
    PegRow *row;

    params = &gMapAttrs[(short)(tileX + tileY * gMapWidth + gMapWidth)];
    speed = params[0];
    if (speed == 0) {
        speed = 0x100;
    }
    phaseStep = (signed char)params[1];
    upTime = params[2];
    if (upTime < 0x10) {
        upTime = 0x10;
    }
    downTime = params[3];
    if (downTime < 0x10) {
        downTime = 0x10;
    }
    phase = params[4];
    params[0] = params[1] = params[2] = params[3] = params[4] = 0;
    n = MapClearAttrRow(tileX + tileY * gMapWidth, tileX, surface);
    standing = gMapShapes[tileY * gMapWidth + tileX - gMapWidth] == 0;
    row = &gPegRowsById[surface];
    /* two peg rows share a pair of surfaces, one for pegs that move up and one for down */
    pair = surface & 0xFE;
    if (!(row->flags & GIMMICK_ACTIVE)) {
        row->flags = GIMMICK_ACTIVE;
        gTileAttrMoveY[pair] = -1;
        gTileAttrMoveY[pair + 1] = 1;
    }
    for (k = 0; k < GIMMICK_SHAFT_MAX; k++) {
        if (row->width[k] == 0) {
            break;
        }
    }
    if (k < GIMMICK_SHAFT_MAX) {
        row->width[k] = n;
        row->tileX[k] = tileX;
        row->tileY[k] = tileY;
        row->standing[k] = standing;
        row->speed[k] = speed;
        row->speedAccum[k] = 0;
        row->phaseStep[k] = phaseStep;
        row->sinkPhase[k] = upTime;
        row->period[k] = upTime + downTime;
        row->phase[k] = phase;
    }
}

/* Steps the belts and all gimmicks of the stage; called once per frame. */
void GimmickUpdateAll(void) {
    short i;

    for (i = 0; i < TILE_ATTR_COUNT; i++) {
        if (gTileAttrBeltSpeed[i] != 0) {
            gTileAttrSpeedAccum[i] += gTileAttrBeltSpeed[i];
            if (gTileAttrSpeedAccum[i] >= 0x100) {
                gTileAttrSpeedAccum[i] &= 0xFF;
                if (gTileAttrBeltSpeed[i] >= 0) {
                    gTileAttrMoveX[i] = 1;
                } else {
                    gTileAttrMoveX[i] = -1;
                }
            } else {
                gTileAttrMoveX[i] = 0;
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_PEG_ROWS) {
        for (i = 0; i < PEG_ROW_COUNT; i++) {
            if (gPegRows[i].flags & GIMMICK_ACTIVE) {
                PegRowUpdate(&gPegRows[i], (short)(i + TILE_ATTR_PEG_ROW));
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_LOOP_LIFTS) {
        for (i = 0; i < LOOP_LIFT_COUNT; i++) {
            if (gLoopLifts[i].flags & GIMMICK_ACTIVE) {
                LoopLiftUpdate(&gLoopLifts[i], i + TILE_ATTR_LOOP_LIFT);
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_PISTONS) {
        for (i = 0; i < PISTON_COUNT; i++) {
            if (gPistons[i].flags & GIMMICK_ACTIVE) {
                if (i < FLOOR_PISTON_COUNT) {
                    FloorPistonUpdate(&gPistons[i], i + TILE_ATTR_PISTON);
                } else {
                    CeilingPistonUpdate(&gPistons[i], i + TILE_ATTR_PISTON);
                }
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_LOAD_LIFTS) {
        for (i = 0; i < LOAD_LIFT_COUNT; i++) {
            if (gLoadLifts[i].flags & GIMMICK_ACTIVE) {
                LoadLiftUpdate(&gLoadLifts[i], i + TILE_ATTR_LOAD_LIFT, LIFT_BLOCK_HEIGHT);
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_TALL_LOAD_LIFTS) {
        for (i = 0; i < TALL_LOAD_LIFT_COUNT; i++) {
            if (gTallLoadLifts[i].flags & GIMMICK_ACTIVE) {
                LoadLiftUpdate(&gTallLoadLifts[i], i + TILE_ATTR_TALL_LOAD_LIFT, TALL_LIFT_BLOCK_HEIGHT);
            }
        }
    }
}

/* Empties the packet buffer of this frame and draws all gimmicks of the stage. */
void GimmickDrawAll(void) {
    short i;

    gGimmickPrimUsed = 0;
    gGimmickPrims = gGimmickPrimBuffers[gDrawBufferIndex];
    if (gActiveGimmickKinds & GIMMICK_PEG_ROWS) {
        for (i = 0; i < PEG_ROW_COUNT; i++) {
            if (gPegRows[i].flags & GIMMICK_ACTIVE) {
                PegRowDraw(&gPegRows[i], i + TILE_ATTR_PEG_ROW);
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_LOOP_LIFTS) {
        for (i = 0; i < LOOP_LIFT_COUNT; i++) {
            if (gLoopLifts[i].flags & GIMMICK_ACTIVE) {
                LoopLiftDraw(&gLoopLifts[i], i + TILE_ATTR_LOOP_LIFT);
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_PISTONS) {
        for (i = 0; i < PISTON_COUNT; i++) {
            if (gPistons[i].flags & GIMMICK_ACTIVE) {
                if (i < FLOOR_PISTON_COUNT) {
                    FloorPistonDraw(&gPistons[i], i + TILE_ATTR_PISTON);
                } else {
                    CeilingPistonDraw(&gPistons[i], i + TILE_ATTR_PISTON);
                }
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_LOAD_LIFTS) {
        for (i = 0; i < LOAD_LIFT_COUNT; i++) {
            if (gLoadLifts[i].flags & GIMMICK_ACTIVE) {
                LoadLiftDraw(&gLoadLifts[i], i + TILE_ATTR_LOAD_LIFT, LIFT_BLOCK_HEIGHT);
            }
        }
    }
    if (gActiveGimmickKinds & GIMMICK_TALL_LOAD_LIFTS) {
        for (i = 0; i < TALL_LOAD_LIFT_COUNT; i++) {
            if (gTallLoadLifts[i].flags & GIMMICK_ACTIVE) {
                TallLoadLiftDraw(&gTallLoadLifts[i], i + TILE_ATTR_TALL_LOAD_LIFT, TALL_LIFT_BLOCK_HEIGHT);
            }
        }
    }
}
