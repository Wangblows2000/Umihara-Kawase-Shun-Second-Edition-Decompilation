/* Reads the collision layers and the markers out of a map file and holds the
   slope tables of the box moves. */
#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"

extern short gDoorTiles[]; /* without its size: not reached through $gp here */

/* Defined here: reached through $gp */
short gMapPixelWidth;
short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;
u8 *gMapShapesBuffer;
u8 *gMapAttrsBuffer;
u8 *gMapShapesBelow;
u8 *gMapShapesAbove;
u8 *gMapAttrsBelow;
u8 *gMapAttrsAbove;
short gMapHeight;
short gMapWidth;

/* writes value into column x of the 4 border rows that start at row */
static inline void MapFillBorderColumn(u8 *row, short x, int stride, u8 value) {
    row[x] = value;
    row[stride + x] = value;
    row[x + stride * 2] = value;
    row[x + stride * 3] = value;
}

/* Sets the size of the map and copies the shape and attribute layers of an
   unpacked map file (map.h) into buffer (MAP_BUFFER_SIZE bytes), each with its
   border rows. */
void MapLoadCollision(u8 *buffer, short *map) {
    int i;
    short j;
    u8 *shapes;
    u8 *attrs;
    int width, height;

    gMapWidth = map[1] * 2;
    gMapHeight = map[2] * 2;
    for (i = 0; i < MAP_BUFFER_SIZE; i++) {
        buffer[i] = 0;
    }
    if (gMapWidth * (gMapHeight + 2 * MAP_BORDER_ROWS) * 2 > MAP_BUFFER_SIZE - 1) {
        FatalError();
    }
    gMapShapesAbove = buffer + gMapWidth * MAP_BORDER_ROWS - gMapWidth;
    gMapAttrsBuffer = buffer + gMapWidth * (gMapHeight + 2 * MAP_BORDER_ROWS);
    gMapAttrsAbove = gMapAttrsBuffer + gMapWidth * MAP_BORDER_ROWS - gMapWidth;
    gMapShapesBuffer = buffer;
    gMapShapes = buffer + gMapWidth * MAP_BORDER_ROWS;
    gMapAttrs = gMapAttrsBuffer + gMapWidth * MAP_BORDER_ROWS;
    gMapShapesBelow = gMapShapes + gMapWidth * gMapHeight;
    gMapAttrsBelow = gMapAttrs + gMapWidth * gMapHeight;
    shapes = (u8 *)&map[map[0] + 1] + map[4] * 2;
    attrs = shapes + gMapWidth * gMapHeight;
    for (j = 0; j < gMapWidth * gMapHeight; j++) {
        gMapShapes[j] = *shapes++;
        gMapAttrs[j] = *attrs++;
    }
    width = gMapWidth;
    height = gMapHeight;
    gMapPixelWidth = width << 3;
    gMapPixelHeight = height << 3;
    /* the same values a second time */
    gMapShapesAbove = gMapShapes - width;
    gMapAttrsAbove = gMapAttrs - width;
    gMapShapesBelow = gMapShapes + width * height;
    gMapAttrsBelow = gMapAttrs + width * height;
    for (j = 0; j < gMapWidth; j++) {
        MapFillBorderColumn(gMapShapesAbove, j, -gMapWidth, kTileShapeAbove[gMapShapes[j]]);
        MapFillBorderColumn(gMapShapesBelow, j, gMapWidth, kTileShapeBelow[gMapShapesBelow[j - gMapWidth]]);
        MapFillBorderColumn(gMapAttrsAbove, j, -gMapWidth, gMapAttrs[j]);
        MapFillBorderColumn(gMapAttrsBelow, j, gMapWidth, gMapAttrsBelow[j - gMapWidth]);
    }
}

/* Goes through all pairs of neighbouring open tiles and starts what their
   attributes stand for: doors, the player, objects and gimmicks. Clears the markers
   of the player and the objects and the number of a door; MAP_MARK_DOOR itself
   stays for PlayerUpdate. Those of a gimmick are left to its ...Add function. */
void MapScanAttributes(void) {
    short i;
    short x, y;
    short idx, skip;
    short pair; /* attribute << 8 | attribute of the next tile */
    u8 left, right;

    for (i = 0; i < 4; i++) {
        gDoorTiles[i] = 0;
    }
    idx = 0;
    skip = 0;
    for (y = 0; y < gMapHeight; y++, idx++) {
        for (x = 0; x < gMapWidth - 1; idx++, x++) {
            if (skip == 0) {
                if (gMapShapes[idx]) {
                    left = 0;
                } else {
                    left = gMapAttrs[idx];
                }
                if (gMapShapes[idx + 1]) {
                    right = 0;
                } else {
                    right = gMapAttrs[idx + 1];
                }
                pair = right | (left << 8);
                switch (pair & 0xFF00) {
                case MAP_MARK_DOOR << 8:
                    if (!(pair & 0xFC)) {
                        gMapAttrs[idx + 1] = 0;
                        skip = 1;
                        gDoorTiles[pair & 3] = x + y * gMapWidth;
                    }
                    if ((pair & 0xFE) == MAP_MARK_START_LEFT) {
                        PlayerPlaceAtStart((x << 3) + 8, (y << 3) + 8,
                            pair == (MAP_MARK_DOOR << 8 | MAP_MARK_START_LEFT));
                        skip = 1;
                        gMapAttrs[idx] = gMapAttrs[idx + 1] = 0;
                    }
                    break;
                case MAP_MARK_ENEMY_LEFT << 8:
                case MAP_MARK_ENEMY_RIGHT << 8:
                    ObjectSpawnFromMap((x << 3) + 8, (y << 3) + 8,
                        (pair & 0xFF00) == MAP_MARK_ENEMY_LEFT << 8, pair & 0xFF);
                    skip = 1;
                    gMapAttrs[idx] = gMapAttrs[idx + 1] = 0;
                    break;
                default:
                    if ((pair & 0xFC00) == TILE_ATTR_PEG_ROW << 8) {
                        PegRowAdd(x, y, (u8)(pair >> 8));
                    } else if ((pair & 0xF000) == TILE_ATTR_LOOP_LIFT << 8) {
                        LoopLiftAdd(x, y, (u8)(pair >> 8));
                    } else if ((pair & 0xF000) == TILE_ATTR_PISTON << 8) {
                        PistonAdd(x, y, (u8)(pair >> 8));
                    } else if ((pair & 0xF800) == TILE_ATTR_LOAD_LIFT << 8 ||
                               (pair & 0xF800) == TILE_ATTR_TALL_LOAD_LIFT << 8) {
                        LoadLiftAdd(x, y, (u8)(pair >> 8));
                    }
                    break;
                }
            } else {
                skip--;
            }
        }
    }
}

/* Tables of the 16x32 box (CollideMove16x32). Index of the first one: slope bits
   as in HIT_SLOPE_MASK >> 8, of the others: tile shape. */
const short kFootSlopeOffset[16][16] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {3, 3, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {6, 4, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {6, 4, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3},
    {3, 3, 2, 2, 1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3},
    {6, 4, 2, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3},
    {6, 4, 2, 2, 1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 4, 6},
    {3, 3, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 2, 4, 6},
    {6, 4, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 4, 6},
    {6, 4, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 2, 4, 6},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 4, 6},
    {3, 3, 2, 2, 1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 4, 6},
    {6, 4, 2, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 4, 6},
    {6, 4, 2, 2, 1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 4, 6},
};

const u_short kLeftFootSlopeBits[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0,
};

const u_short kRightFootSlopeBits[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    4, 4, 0, 0, 0, 0, 0, 0, 8, 8, 0, 0, 0, 0, 0, 0,
};

const short kCeilingSlopeAtLeft[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
};

const short kCeilingSlopeAtRight[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0,
};

const u_short kCeilingLeftSlopeFlag[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, HIT_CEILING_SLOPE_RIGHT, HIT_CEILING_SLOPE_RIGHT,
};

const u_short kCeilingRightSlopeFlag[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, HIT_CEILING_SLOPE_LEFT, HIT_CEILING_SLOPE_LEFT, 0, 0,
};

/* Not used. Looks like offsets by slope bits: -3 for one gentle slope, else -6, 0 at both ends. */
const short kSlopeOffsetUnused[16] = {
    0, -3, -6, -6, -3, -6, -6, -6, -6, -6, -6, -6, -6, -6, -6, 0,
};
