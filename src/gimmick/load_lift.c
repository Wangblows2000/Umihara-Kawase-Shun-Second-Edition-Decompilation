/* Load lifts (wide and tall): movement under the load, and drawing. */

#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/player.h"

/* Inline copy of PlayerIsCrushed (gimmick_util.c). */
static inline int PlayerIsCrushedInline(BoxBody *player) {
    BoxBody copy;

    if (player->flags & PLAYER_ON_LADDER) {
        return 0;
    }
    copy = *player;
    return CollideMove16x32(&copy) & HIT_STUCK;
}

/* Moves a load lift for one frame and rewrites its tiles; surface selects the wide or the tall kind. When the
   player would be crushed, the lift goes back and stops. */
void LoadLiftUpdate(Lift *lift, short surface, short blockHeight) {
    short moved;
    short pos;
    short oldPos;

    LoadLiftApplyLoad(lift, surface, lift->restSpeed);
    if (lift->travel == 0) {
        /* an endless chain only runs in the direction of restSpeed */
        if (lift->restSpeed >= 0) {
            if (lift->speed < 0) {
                lift->speed = 0;
            }
        }
        if (lift->restSpeed < 0) {
            if (lift->speed > 0) {
                lift->speed = 0;
            }
        }
    }
    moved = 0;
    pos = oldPos = lift->pos[0];
    lift->speedAccum += lift->speed;
    if (lift->speedAccum & 0xFF00) {
        moved = lift->speedAccum >> 8;
        lift->speedAccum &= 0xFF;
        if (lift->travel != 0) {
            lift->pos[0] += moved;
            if (lift->pos[0] < blockHeight) {
                lift->pos[0] = blockHeight;
            }
            if (lift->pos[0] >= lift->travel * 8) {
                lift->pos[0] = lift->travel * 8;
            }
            moved = lift->pos[0] - pos;
        } else {
            lift->pos[0] += moved;
            if (lift->spacing[0] != 0) {
                lift->pos[0] = lift->pos[0] % lift->spacing[0];
            }
        }
        pos = lift->pos[0];
    }
    if (surface < TILE_ATTR_TALL_LOAD_LIFT) {
        LoadLiftMoveTiles(lift, surface, pos, oldPos, moved, blockHeight);
    } else {
        TallLoadLiftMoveTiles(lift, surface, pos, oldPos, moved, blockHeight);
    }
    if (moved != 0 && PlayerIsCrushedInline((BoxBody *)&gPlayer)) {
        if (surface < TILE_ATTR_TALL_LOAD_LIFT) {
            LoadLiftMoveTiles(lift, surface, oldPos, pos, moved, blockHeight);
        } else {
            TallLoadLiftMoveTiles(lift, surface, oldPos, pos, moved, blockHeight);
        }
        lift->speed = 0;
        moved = 0;
    }
    gTileAttrMoveY[surface] = moved;
}

/* Draws the blocks of a wide load lift that are on the screen. */
void LoadLiftDraw(Lift *lift, short surface, short blockHeight) {
    short i;
    short x;
    short y;
    short pos;
    short shaftY;
    short travel;
    short shaftHeight;

    travel = lift->travel;
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (lift->height[i] != 0) {
            shaftY = TILES_TO_PIXELS(lift->tileY[i]);
            x = TILES_TO_PIXELS(lift->tileX[i]);
            if (gCameraX < x + LIFT_BLOCK_WIDTH + GIMMICK_MARGIN_X &&
                x - GIMMICK_MARGIN_X <= gCameraX + SCREEN_WIDTH) {
                if (travel != 0) {
                    y = shaftY + lift->pos[i] - blockHeight;
                    if (gCameraY < y + LIFT_BLOCK_HEIGHT + GIMMICK_MARGIN_Y &&
                        y - GIMMICK_MARGIN_Y <= gCameraY + SCREEN_HEIGHT) {
                        LiftDrawClipped(x, y, shaftY, TILES_TO_PIXELS(lift->height[i]), lift->spriteIndex, surface);
                    }
                } else {
                    shaftHeight = TILES_TO_PIXELS(lift->height[i]);
                    for (pos = lift->pos[i] - blockHeight; pos < shaftHeight + 0x10; pos += lift->spacing[i]) {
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
}

/* Draws the blocks of a tall load lift that are on the screen. */
void TallLoadLiftDraw(Lift *lift, short surface, short blockHeight) {
    short i;
    short x;
    short y;
    short shaftY;

    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (lift->height[i] != 0) {
            shaftY = TILES_TO_PIXELS(lift->tileY[i]);
            x = TILES_TO_PIXELS(lift->tileX[i]);
            if (gCameraX < x + TALL_LIFT_BLOCK_WIDTH + GIMMICK_MARGIN_X &&
                x - GIMMICK_MARGIN_X <= gCameraX + SCREEN_WIDTH) {
                y = shaftY + lift->pos[i] - blockHeight;
                if (gCameraY < y + TALL_LIFT_BLOCK_HEIGHT + GIMMICK_MARGIN_Y &&
                    y - GIMMICK_MARGIN_Y <= gCameraY + SCREEN_HEIGHT) {
                    LiftDrawClipped(x, y, shaftY, TILES_TO_PIXELS(lift->height[i]), lift->spriteIndex, surface);
                }
            }
        }
    }
}
