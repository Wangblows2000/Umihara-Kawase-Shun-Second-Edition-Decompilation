/* Lifts: collision tiles of the blocks, the loop lifts, and the load and movement of the load lifts.
   The update of the load lifts is in load_lift.c. */

#include "common.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/player.h"
#include "game/util.h"

/* Defined here: reached through $gp */
u_char *gMapShapes;
u_char *gMapAttrs;
short gMapWidth;

short MathAtan2(short x, short y); /* not in util.h: some files need another declaration */

/* Writes a lift block (6 tiles wide, 0x18 pixels high: 3 or 4 rows) with its shapes and the number `surface` into
   the collision layers. Rows outside of the shaft are left out. movesDown: 1 = the block moves down. */
void LiftStampTiles(short tile, short pixelY, int surface, short shaftHeight, short movesDown) {
    int row;
    short firstRow;
    u_char *shape;
    u_char *attr;

    row = pixelY >> 3;
    tile += (short)row * gMapWidth;
    shape = gMapShapes + tile;
    attr = gMapAttrs + tile;
    firstRow = row;
    if (firstRow >= shaftHeight) {
        return;
    }
    if (firstRow >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = kLiftTopTiles[movesDown + (pixelY & 7)];
        attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = surface;
    }
    shape += gMapWidth;
    attr += gMapWidth;
    if (row + 1 >= shaftHeight) {
        return;
    }
    if (row + 1 >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = TILE_SHAPE_FULL;
        attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = surface;
    }
    shape += gMapWidth;
    attr += gMapWidth;
    if (row + 2 >= shaftHeight) {
        return;
    }
    if (row + 2 >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = TILE_SHAPE_FULL;
        attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = surface;
    }
    shape += gMapWidth;
    attr += gMapWidth;
    if (row + 3 >= shaftHeight) {
        return;
    }
    if (row + 3 >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = kLiftBottomTiles[movesDown + (pixelY & 7)];
        if (kLiftBottomTiles[pixelY & 7] != 0) {
            attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = surface;
        }
    }
}

/* Clears the 4 rows of tiles that a block at pixelY can touch. */
void LiftClearTiles(short tile, short pixelY, short shaftHeight, short unused) {
    int firstRow;
    short row;
    u_char *shape;
    u_char *attr;

    firstRow = pixelY >> 3;
    tile += (short)firstRow * gMapWidth;
    shape = gMapShapes + tile;
    attr = gMapAttrs + tile;
    row = firstRow;
    if (row >= shaftHeight) {
        return;
    }
    if (row >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = 0;
        attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = 0;
    }
    shape += gMapWidth;
    attr += gMapWidth;
    row = firstRow + 1;
    if (row >= shaftHeight) {
        return;
    }
    if (row >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = 0;
        attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = 0;
    }
    shape += gMapWidth;
    attr += gMapWidth;
    row = firstRow + 2;
    if (row >= shaftHeight) {
        return;
    }
    if (row >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = 0;
        attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = 0;
    }
    shape += gMapWidth;
    attr += gMapWidth;
    row = firstRow + 3;
    if (row >= shaftHeight) {
        return;
    }
    if (row >= 0) {
        shape[0] = shape[1] = shape[2] = shape[3] = shape[4] = shape[5] = 0;
        attr[0] = attr[1] = attr[2] = attr[3] = attr[4] = attr[5] = 0;
    }
}

/* LiftStampTiles for the tall block: 3 tiles wide, 0x30 pixels high. */
void TallLiftStampTiles(short tile, short pixelY, int surface, short shaftHeight, short movesDown) {
    int firstRow;
    short row;
    short i;
    u_char *shape;
    u_char *attr;

    firstRow = pixelY >> 3;
    tile += (short)firstRow * gMapWidth;
    shape = gMapShapes + tile;
    attr = gMapAttrs + tile;
    row = firstRow;
    if (row >= shaftHeight) {
        return;
    }
    if (row >= 0) {
        shape[0] = shape[1] = shape[2] = kTallLiftTopTiles[movesDown + (pixelY & 7)];
        attr[0] = attr[1] = attr[2] = surface;
    }
    shape += gMapWidth;
    attr += gMapWidth;
    for (i = 0; i < 5; i++) {
        if (++row >= shaftHeight) {
            return;
        }
        if (row >= 0) {
            shape[0] = shape[1] = shape[2] = TILE_SHAPE_FULL;
            attr[0] = attr[1] = attr[2] = surface;
        }
        shape += gMapWidth;
        attr += gMapWidth;
    }
    if (++row >= shaftHeight) {
        return;
    }
    if (row >= 0) {
        shape[0] = shape[1] = shape[2] = kTallLiftBottomTiles[movesDown + (pixelY & 7)];
        if (kTallLiftBottomTiles[pixelY & 7] != 0) {
            attr[0] = attr[1] = attr[2] = surface;
        }
    }
}

/* Moves the endless chains of a loop lift by at most one pixel and rewrites their tiles. The blocks of a shaft
   repeat every `spacing` pixels; the first one starts a block height above the shaft. */
void LoopLiftUpdate(Lift *lift, short surface) {
    short i;
    short tile;
    short y;
    short height;

    if (lift->speed >= 0) {
        lift->speedAccum += lift->speed;
        if (lift->speedAccum & 0xFF00) {
            lift->speedAccum &= 0xFF;
            for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
                if (lift->height[i] != 0) {
                    lift->pos[i]--;
                    if (lift->pos[i] < 0) {
                        lift->pos[i] = lift->spacing[i] - 1;
                    }
                    tile = lift->tileX[i] + lift->tileY[i] * gMapWidth;
                    height = lift->height[i];
                    for (y = lift->pos[i] - LIFT_BLOCK_HEIGHT; y < height * 8; y += lift->spacing[i]) {
                        LiftStampTiles(tile, y, surface, height, 0);
                    }
                }
            }
            gTileAttrMoveY[surface] = -1;
        } else {
            gTileAttrMoveY[surface] = 0;
        }
    } else {
        lift->speedAccum -= lift->speed;
        if (lift->speedAccum & 0xFF00) {
            lift->speedAccum &= 0xFF;
            for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
                if (lift->height[i] != 0) {
                    lift->pos[i]++;
                    if (lift->pos[i] >= lift->spacing[i]) {
                        lift->pos[i] = 0;
                    }
                    tile = lift->tileX[i] + lift->tileY[i] * gMapWidth;
                    height = lift->height[i];
                    for (y = lift->pos[i] - LIFT_BLOCK_HEIGHT; y < height * 8; y += lift->spacing[i]) {
                        LiftStampTiles(tile, y, surface, height, 1);
                    }
                }
            }
            gTileAttrMoveY[surface] = 1;
        } else {
            gTileAttrMoveY[surface] = 0;
        }
    }
}

/* Draws the blocks of a loop lift that are on the screen; one pixel lower while it moves down. */
void LoopLiftDraw(Lift *lift, short surface) {
    short i;
    short movesDown;
    short x;
    short shaftY;
    short y;
    short shaftHeight;
    short pos;

    movesDown = lift->speed < 0;
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (lift->height[i] != 0) {
            x = TILES_TO_PIXELS(lift->tileX[i]);
            shaftY = TILES_TO_PIXELS(lift->tileY[i]);
            if (gCameraX < x + LIFT_BLOCK_WIDTH + GIMMICK_MARGIN_X &&
                x - GIMMICK_MARGIN_X <= gCameraX + SCREEN_WIDTH) {
                pos = (short)(movesDown - LIFT_BLOCK_HEIGHT) + lift->pos[i];
                shaftHeight = TILES_TO_PIXELS(lift->height[i]);
                for (; pos < shaftHeight + 0x10; pos += lift->spacing[i]) {
                    y = shaftY + pos;
                    if (y + LIFT_BLOCK_HEIGHT + GIMMICK_MARGIN_Y > gCameraY &&
                        y - GIMMICK_MARGIN_Y <= gCameraY + SCREEN_HEIGHT) {
                        LiftDrawClipped(x, y, shaftY, shaftHeight, lift->spriteIndex, surface);
                    }
                }
            }
        }
    }
}

/* Vertical pull of the hooked line on a surface, positive = down: vertical part of the directions to the
   neighbours of each line node that touches it, times how far the line is stretched (0-0x20 pixels). */
short RopeGetPullOnSurface(short surface, Player *player) {
    int sum;
    short i;
    RopeNode *node;
    short angle;

    if ((player->ropeState & (ROPE_OUT | ROPE_HOOKED)) != (ROPE_OUT | ROPE_HOOKED)) {
        return 0;
    }
    sum = 0;
    node = player->ropeNodes;
    for (i = 0; i <= player->ropeNodeCount; i++) {
        if (node->tileAttr == surface) {
            if (i == 0) {
                angle = MathAtan2(node[1].x - node->x, node[1].y - node->y);
                sum += kSinTable[(angle - ANGLE_QUARTER) & ANGLE_MASK];
                if (node->flags & ROPE_NODE_WRAPPED) {
                    angle = (node->flags & ROPE_NODE_ANGLE_MASK) * 4;
                    if (node->flags & ROPE_NODE_SIDE) {
                        angle -= ANGLE_QUARTER;
                    } else {
                        angle += ANGLE_QUARTER;
                    }
                    sum += kSinTable[angle & ANGLE_MASK];
                }
            } else if (node->flags & ROPE_NODE_WRAPPED) {
                angle = MathAtan2(node[1].x - node->x, node[1].y - node->y);
                sum += kSinTable[(angle - ANGLE_QUARTER) & ANGLE_MASK];
                angle = MathAtan2(node[-1].x - node->x, node[-1].y - node->y);
                sum += kSinTable[(angle - ANGLE_QUARTER) & ANGLE_MASK];
            }
        }
        node++;
    }
    if (sum == 0) {
        return 0;
    }
    i = player->ropeLength - player->ropeRestLength - 4; /* now the stretch */
    if (i < 0) {
        i = 0;
    }
    if (i >= 0x20) {
        i = 0x20;
    }
    return sum * i / 1024;
}

/* Changes the speed of a load lift: weight and landing speed of the player when he stands or hangs on it, the
   pull of the line, and 2 per frame back towards restSpeed. */
void LoadLiftApplyLoad(Lift *lift, short surface, short restSpeed) {
    Player *player;
    short angle;
    short stretch;
    short sine;
    RopeNode *node;

    player = &gPlayer;
    if (player->floorAttr == surface && (player->flags & (PLAYER_ON_LEDGE | PLAYER_ON_GROUND))) {
        lift->speed += 8 + (player->prevVy >> 3);
        if ((player->ropeState & (ROPE_OUT | ROPE_HOOKED)) == (ROPE_OUT | ROPE_HOOKED)) {
            node = &player->ropeNodes[player->ropeNodeCount];
            angle = MathAtan2(node[0].x - node[1].x, node[0].y - node[1].y);
            sine = kSinTable[(angle - ANGLE_QUARTER) & ANGLE_MASK];
            stretch = player->ropeLength - player->ropeRestLength - 4;
            if (stretch < 0) {
                stretch = 0;
            }
            if (stretch >= 0x20) {
                stretch = 0x20;
            }
            lift->speed += sine * stretch / 1024;
        }
    }
    lift->speed += RopeGetPullOnSurface(surface, player);
    if (lift->speed > restSpeed) {
        lift->speed -= 2;
        if (lift->speed < restSpeed) {
            lift->speed = restSpeed;
        }
    } else if (lift->speed < restSpeed) {
        lift->speed += 2;
        if (lift->speed > restSpeed) {
            lift->speed = restSpeed;
        }
    }
    if (lift->speed < -lift->maxSpeed) {
        lift->speed = -lift->maxSpeed;
    }
    if (lift->speed > lift->maxSpeed) {
        lift->speed = lift->maxSpeed;
    }
}

/* Puts the blocks of a load lift to newPos in all shafts and rewrites the tiles. The positions are those of the
   lower edge. clear: not 0 = clear the tiles at oldPos first. */
void LoadLiftMoveTiles(Lift *lift, short surface, short newPos, short oldPos, short clear, short blockHeight) {
    short i;
    int travel;
    short y;
    short tile;
    short height;

    travel = lift->travel;
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (lift->height[i] == 0) {
            continue;
        }
        lift->pos[i] = newPos;
        tile = lift->tileX[i] + lift->tileY[i] * gMapWidth;
        height = lift->height[i];
        if (travel != 0) {
            if (clear) {
                LiftClearTiles(tile, oldPos - blockHeight, height, 0);
            }
            LiftStampTiles(tile, newPos - blockHeight, surface, height, 0);
        } else {
            for (y = newPos - blockHeight; y < height * 8; y += lift->spacing[i]) {
                if (clear) {
                    LiftClearTiles(tile, oldPos + (y - newPos), height, 0);
                }
                LiftStampTiles(tile, y, surface, height, 0);
            }
        }
    }
}

/* LoadLiftMoveTiles for the tall blocks; without the endless chains. */
void TallLoadLiftMoveTiles(Lift *lift, short surface, short newPos, short oldPos, short clear, short blockHeight) {
    short i;
    short j;
    short row;
    int firstRow;
    short shaftTile;
    short height;
    u_char *shape;
    u_char *attr;

    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (lift->height[i] == 0) {
            continue;
        }
        lift->pos[i] = newPos;
        shaftTile = lift->tileX[i] + lift->tileY[i] * gMapWidth;
        height = lift->height[i];
        if (clear) {
            short tile;

            /* the same as TallLiftClearTiles (gimmick_util.c) */
            firstRow = (short)(oldPos - blockHeight) >> 3;
            tile = shaftTile + gMapWidth * (short)firstRow;
            shape = gMapShapes + tile;
            attr = gMapAttrs + tile;
            row = firstRow;
            for (j = 0; j < 7; j++) {
                if (row >= height) {
                    break;
                }
                if (row >= 0) {
                    shape[0] = shape[1] = shape[2] = 0;
                    attr[0] = attr[1] = attr[2] = 0;
                }
                row++;
                shape += gMapWidth;
                attr += gMapWidth;
            }
        }
        TallLiftStampTiles(shaftTile, newPos - blockHeight, surface, height, 0);
    }
}
