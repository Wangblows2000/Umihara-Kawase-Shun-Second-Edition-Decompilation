/* Pistons: round columns that come out of the floor or the ceiling, turning. */

#include "common.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/stage.h"

/* Defined here: reached through $gp */
u_char *gMapShapes;
u_char *gMapAttrs;
short gMapWidth;

/* Inline copy of PistonStep (gimmick_util.c). */
static inline short PistonStepInline(Piston *piston) {
    short moved = 0;
    short oldPos;
    short step;

    piston->speedAccum += piston->speed;
    if (piston->speedAccum & 0xFF00) {
        step = piston->speedAccum >> 8;
        oldPos = piston->pos;
        piston->speedAccum &= 0xFF;
        if (piston->pauseTimer) {
            piston->pauseTimer--;
        } else {
            piston->pos += step;
            if (piston->pos < 0) {
                piston->pos = 0;
                piston->speed = -piston->speed;
                piston->pauseTimer = piston->pauseRetracted;
            }
            if (piston->pos >= piston->stroke) {
                piston->pos = piston->stroke - 1;
                piston->speed = -piston->speed;
                piston->pauseTimer = piston->pauseExtended;
            }
            moved = piston->pos - oldPos;
        }
    }
    return moved;
}

/* Moves a piston that stands on the floor and rewrites, in every shaft, the row of tiles in which its upper end
   moved; tiles that stay full or open are not touched. In a shaft that is shorter than the stroke
   nothing comes out until the piston reaches its rows. */
void FloorPistonUpdate(Piston *piston, short surface) {
    static const u_char edgeShapes[] = { 8, 7, 6, 5, 4, 3, 2, 1, 0 };
    short moved;
    short distance;
    short row;
    short i;
    u_char shape;
    u_char attr;
    short tile;
    u_char *dest;

    moved = PistonStepInline(piston);
    gTileAttrMoveY[surface] = -moved;
    if (moved == 0) {
        return;
    }
    distance = piston->stroke - piston->pos;
    if (moved < 0) {
        row = (distance - 1) >> 3;
        if (piston->pos != 0) {
            shape = edgeShapes[((distance - 1) & 7) + 1];
        } else {
            shape = 0;
        }
    } else {
        row = distance >> 3;
        shape = edgeShapes[distance & 7];
    }
    attr = 0;
    if (shape != 0) {
        attr = surface;
    }
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (piston->height[i] != 0 && (u_short)row < (u_short)piston->height[i]) {
            tile = piston->tileX[i] + (piston->tileY[i] + row) * gMapWidth;
            dest = gMapShapes + tile;
            dest[0] = dest[1] = dest[2] = dest[3] = dest[4] = dest[5] = shape;
            dest = gMapAttrs + tile;
            dest[0] = dest[1] = dest[2] = dest[3] = dest[4] = dest[5] = attr;
        }
    }
}

/* The same for a piston that hangs from the ceiling: rows from the lower end of the shaft, the shapes are filled from
   above. */
void CeilingPistonUpdate(Piston *piston, short surface) {
    static const u_char edgeShapes[] = { 8, 9, 10, 11, 12, 13, 14, 15, 0 };
    short moved;
    short distance;
    short row;
    short i;
    u_char shape;
    u_char attr;
    short tile;
    u_char *dest;

    moved = PistonStepInline(piston);
    gTileAttrMoveY[surface] = moved;
    if (moved == 0) {
        return;
    }
    distance = piston->stroke - piston->pos;
    if (moved < 0) {
        row = (distance - 1) >> 3;
        if (piston->pos != 0) {
            shape = edgeShapes[((distance - 1) & 7) + 1];
        } else {
            shape = 0;
        }
    } else {
        row = distance >> 3;
        shape = edgeShapes[distance & 7];
    }
    attr = 0;
    if (shape != 0) {
        attr = surface;
    }
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (piston->height[i] != 0 && (u_short)row < (u_short)piston->height[i]) {
            tile = piston->tileX[i] + (piston->tileY[i] + piston->height[i] - 1 - row) * gMapWidth;
            dest = gMapShapes + tile;
            dest[0] = dest[1] = dest[2] = dest[3] = dest[4] = dest[5] = shape;
            dest = gMapAttrs + tile;
            dest[0] = dest[1] = dest[2] = dest[3] = dest[4] = dest[5] = attr;
        }
    }
}

/* Tile shapes of the pegs (peg_row.c) by height, 0-16: [0] hanging, [1] standing. kPegLowerTiles and kPegUpperTiles
   point into the rows: the tile at the root of the peg starts 8 entries later than the one at its tip.
   Hanging: [0] lower tile, [8] upper tile; standing: [0] upper tile, [8] lower tile. */
const u_char kPegTileShapes[2][28] = {
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 15, 14, 13, 12, 11, 10, 9, 8, 8, 8, 8, 8, 8, 8, 8, 8 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8 },
};

extern short gCameraCenterY; /* as a scalar: another addressing form than in map.h */

/* Draws a floor piston in all visible shafts: the cylinder, and the cap when the viewer looks down on it. */
void FloorPistonDraw(Piston *piston, short surface) {
    short i;
    short x;
    short y;
    short height;
    short angle;
    short shaftY;

    if (piston->pos == 0) {
        return;
    }
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (piston->height[i] != 0) {
            shaftY = TILES_TO_PIXELS(piston->tileY[i]);
            y = shaftY + piston->stroke - 1 - piston->pos;
            x = TILES_TO_PIXELS(piston->tileX[i]);
            if (gCameraX < x + PISTON_WIDTH + GIMMICK_MARGIN_X && x - GIMMICK_MARGIN_X <= gCameraX + SCREEN_WIDTH) {
                height = TILES_TO_PIXELS(piston->height[i]);
                if (piston->pos < piston->stroke - height) {
                    continue;
                }
                if (y + height + GIMMICK_MARGIN_Y > gCameraY && y - GIMMICK_MARGIN_Y <= gCameraY + SCREEN_HEIGHT) {
                    angle = gStageFrameCount << 2;
                    PistonDrawBody(x, y, shaftY + height - y, 0, angle, surface);
                    if (gCameraYByDepth[DEPTH_FRONT] < y) {
                        PistonDrawCap(x, y, angle, piston->spriteIndex, SHADE_FACE_UP);
                    }
                }
            }
        }
    }
}

/* Draws a ceiling piston: the cylinder, which turns the other way, and the cap when the viewer looks up to it. */
void CeilingPistonDraw(Piston *piston, short surface) {
    short i;
    short x;
    short y;
    short height;
    short angle;
    short shaftY;

    if (piston->pos == 0) {
        return;
    }
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (piston->height[i] != 0) {
            shaftY = TILES_TO_PIXELS(piston->tileY[i]);
            y = shaftY - (piston->stroke - TILES_TO_PIXELS(piston->height[i])) + piston->pos;
            x = TILES_TO_PIXELS(piston->tileX[i]);
            if (gCameraX < x + PISTON_WIDTH + GIMMICK_MARGIN_X && x - GIMMICK_MARGIN_X <= gCameraX + SCREEN_WIDTH) {
                height = TILES_TO_PIXELS(piston->height[i]);
                if (piston->pos < piston->stroke - height) {
                    continue;
                }
                if (y + GIMMICK_MARGIN_Y > gCameraY && shaftY - GIMMICK_MARGIN_Y <= gCameraY + SCREEN_HEIGHT) {
                    angle = -(gStageFrameCount << 2);
                    PistonDrawBody(x, shaftY, y - shaftY, shaftY - y, angle, surface);
                    if (y < gCameraCenterY) {
                        PistonDrawCap(x, y - 1, angle, piston->spriteIndex, SHADE_FACE_AWAY);
                    }
                }
            }
        }
    }
}

