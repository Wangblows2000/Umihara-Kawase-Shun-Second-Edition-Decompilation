/* Helpers of the gimmicks. Only WaterAdvance is called; of the others the game uses inline copies in the files
   that need them (names ending in Inline or a name of their own). */

#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/player.h"
#include "game/sprite.h"

/* Defined here: reached through $gp */
u_char *gMapShapes;
u_char *gMapAttrs;
short gMapWidth;
short gMapHeight;
short gWaterPhase;
int *gTrapFile;

/* Returns the first sprite of an entry of the trap file and loads the set the first time.
   cache: first sprite of each entry, -1 = not loaded. */
short GimmickLoadSprite(short *cache, short entry) {
    if (entry != 0 && cache[entry] == -1) {
        cache[entry] = SpriteSetLoad((char *)gTrapFile + gTrapFile[entry]);
    }
    return cache[entry];
}

/* Clears the open tiles with the attribute `surface` from (tileX, tileY) downwards, up to the first other tile;
   returns their number. */
short MapClearAttrRunDown(short tileX, short tileY, short surface) {
    short n;
    short tile = tileX + tileY * gMapWidth;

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

/* The same to the right. */
short MapClearAttrRunRight(short tileX, short tileY, short surface) {
    short n;
    short tile = tileX + gMapWidth * tileY;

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

/* Brightness (0-1024) of a face with the normal (x, y, z), length 1024. */
short LightDot3(short x, short y, short z) {
    short light = -(x * LIGHT_X + y * LIGHT_Y + z * LIGHT_Z) / 1024;

    if (light < 0) {
        light = 0;
    }
    return light;
}

/* The same for an upright face, without y. */
short LightDot2(short x, short z) {
    short light = -(x * LIGHT_X + z * LIGHT_Z) / 1024;

    if (light < 0) {
        light = 0;
    }
    return light;
}

/* Clears the 3 x 7 tiles that a tall lift block can touch. shaftTile: index of the left column in the first row of
   the shaft, pixelY: position in the shaft, shaftHeight: in tiles. */
void TallLiftClearTiles(short shaftTile, short pixelY, short shaftHeight) {
    short i;
    short tile;
    u_char *shape;
    u_char *attr;

    pixelY >>= 3;
    tile = shaftTile + gMapWidth * pixelY;
    shape = gMapShapes + tile;
    attr = gMapAttrs + tile;
    for (i = 0; i < 7; i++) {
        if (pixelY >= shaftHeight) {
            break;
        }
        if (pixelY >= 0) {
            shape[0] = shape[1] = shape[2] = 0;
            attr[0] = attr[1] = attr[2] = 0;
        }
        pixelY++;
        shape += gMapWidth;
        attr += gMapWidth;
    }
}

/* 1 when the player has no room left between the tiles around him. Tested with a copy that is moved;
   always 0 on a ladder. */
int PlayerIsCrushed(int unused, BoxBody *player) {
    BoxBody copy;

    if (player->flags & PLAYER_ON_LADDER) {
        return 0;
    }
    copy = *player;
    return CollideMove16x32(&copy) & HIT_STUCK;
}

/* Moves a piston for one frame: it waits at both ends and turns round there. The pause
   counts only in the frames in which it would move by a pixel. Returns the pixels moved. */
short PistonStep(Piston *piston) {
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

/* Height (0-16) of a peg at a phase: rises to 16, stays there until sinkPhase and sinks to 0. */
short PegGetHeight(short phase, short sinkPhase) {
    short height = phase;

    if (phase < sinkPhase) {
        if (phase >= 16) {
            height = 16;
        }
        return height;
    }
    height = 16 - (phase - sinkPhase);
    if (height < 0) {
        height = 0;
    }
    return height;
}

/* Steps the animation of the water; called once per frame while the game is not paused. */
void WaterAdvance(void) {
    gWaterPhase++;
}

