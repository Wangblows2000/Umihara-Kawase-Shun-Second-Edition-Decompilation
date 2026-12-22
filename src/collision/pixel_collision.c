/* Collision of the 4x4 box, the box moves of the objects and the test of single
   points of the map. */
#include "common.h"
#include "game/collision.h"
#include "game/map.h"
#include "game/object.h"

/* Defined here: reached through $gp */
u8 kPixelRowBits[8];
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapPixelWidth;
short gMapPixelHeight;
short gMapWidth;

/* Tests the 4x4 box around (x, y), from (x - 2, y - 2) to (x + 1, y + 1). Returns
   0 if it is free, else highest attribute of the tiles hit << 16 | mask of the
   pixel columns hit (bit n = column n of a tile, of both tiles together). */
int MapTestBox4(short x, short y) {
    short left, top;
    short row; /* pixel row, from the upper edge of the first tile */
    short tile;
    short endRow;
    int tileX, tileY;
    unsigned int mask, maskLeft; /* columns of the box in the left tile ... */
    short maskRight;             /* ... and in the tile beside it */
    short attr;
    char hit;
    u8 *rowsLeft, *rowsRight;
    short attrLeft, attrRight;
    short rowHit;

    top = y - 2;
    left = x - 2;
    if (top < -0x10) {
        top = -0x10;
    }
    if (top >= gMapPixelHeight + 0x10) {
        top = gMapPixelHeight + 0x10;
    }
    mask = 0xF;
    hit = 0;
    attr = 0;
    mask <<= left & 7;
    maskRight = mask >> 8;
    maskLeft = mask;
    tileY = top >> 3;
    tileX = left >> 3;
    tile = (u16)gMapWidth * tileY + tileX;
    row = top & 7;
    endRow = row + 4;
    while (row < endRow) {
        rowsLeft = &kTileRowMasks[gMapShapes[tile]][row & 7];
        rowsRight = &kTileRowMasks[gMapShapes[tile + 1]][row & 7];
        attrLeft = gMapAttrs[tile];
        attrRight = gMapAttrs[tile + 1];
        do {
            rowHit = (*rowsLeft++ & maskLeft) | (*rowsRight++ & maskRight);
            if (rowHit) {
                if ((maskLeft & rowHit) && attr < attrLeft) {
                    attr = attrLeft;
                }
                if ((maskRight & rowHit) && attr < attrRight) {
                    attr = attrRight;
                }
            }
            hit = rowHit | (hit & 0xFF); /* the mask changes nothing, but the code needs it to match */
            row++;
        } while ((row & 7) && row < endRow);
        tile += gMapWidth;
    }
    return (attr << 16) | (hit & 0xFF);
}

/* Moves an object with a 4x4 box by its velocity and pushes it out of the tiles:
   up to 7 pixels up, then up to 7 down, then back along x; 3 attempts. Returns
   HIT_* | attribute of the tile << 16, or HIT_STUCK if it was not moved. */
int MapMoveBox4(Object *obj) {
    short oldX, oldY;
    short tries;
    int newX, newY;
    short x, y;
    short i, j;
    int first, t, last;
    int edge;
    short attr, flags;

    attr = 0; /* stays 0, but its use below is part of the original code */
    flags = 0;
    tries = 0;
    oldX = obj->x >> 8;
    oldY = obj->y >> 8;
    newX = obj->x + obj->vx;
    newY = obj->y + obj->vy;
    do {
        if ((newX >> 8) < 2) {
            newX = 2 << 8;
            flags |= HIT_WALL_LEFT;
        }
        if ((newX >> 8) > gMapPixelWidth - 2) {
            newX = (gMapPixelWidth - 2) << 8;
            flags |= HIT_WALL_RIGHT;
        }
        x = newX >> 8;
        y = newY >> 8;
        first = MapTestBox4(x, y);
        if (first == 0) {
            obj->x = newX;
            obj->y = newY;
            return (attr << 16) | (u16)flags;
        }
        t = first;
        last = t;
        for (i = 1; i < 8; i++) {
            if (y - i >= oldY - 4) {
                t = MapTestBox4(x, y - i);
                if (t == 0) {
                    break;
                }
            }
            last = t;
        }
        if (i < 8) {
            obj->x = newX;
            obj->y = ((newY - (i << 8)) | 0xFF) + 0x100;
            return (flags & 0x3FFF) | HIT_FLOOR | (last & ~0xFFFF);
        }
        t = first;
        last = t;
        for (j = 1; j < 8; j++) {
            if (y + j <= oldY + 4) {
                t = MapTestBox4(x, y + j);
                if (t == 0) {
                    break;
                }
            }
            last = t;
        }
        if (j < 8) {
            obj->x = newX;
            obj->y = (newY + (j << 8)) & ~0xFF;
            return (flags & 0x3FFF) | HIT_CEILING | (last & ~0xFFFF);
        }
        if (obj->vx >= 0) {
            edge = ((newX + 0x200) & 0xFFF800) - 0x200;
            i = 1;
            do {
                if (x - i >= oldX - 3 && edge < (x - i) << 8) {
                    t = MapTestBox4(x - i, y);
                    if (t == 0) {
                        break;
                    }
                }
                i++;
            } while (i < 8);
            /* bug of the original: i is meant. j is 8 here, so the box always goes to the tile edge */
            if (j < 8) {
                newX -= i << 8;
            } else {
                newX = edge;
            }
            if (newX < (oldX << 8) - 0x300) {
                return HIT_STUCK;
            }
            flags = (flags & ~(HIT_FLOOR | HIT_CEILING | HIT_WALLS)) | HIT_WALL_RIGHT;
        } else {
            edge = ((newX - 0x200) & 0xFFF800) + 0xA00;
            j = 1;
            do {
                if (x + j <= oldX + 3 && (x + j) << 8 < edge) {
                    t = MapTestBox4(x + j, y);
                    if (t == 0) {
                        break;
                    }
                }
                j++;
            } while (j < 8);
            if (j < 8) {
                newX += j << 8;
            } else {
                newX = edge;
            }
            if ((oldX << 8) + 0x300 < newX) {
                return HIT_STUCK;
            }
            flags = (flags & ~(HIT_FLOOR | HIT_CEILING | HIT_WALLS)) | HIT_WALL_LEFT;
        }
        tries++;
    } while (tries < 3);
    return HIT_STUCK;
}

/* ObjectDef.move for the three box sizes. They also store the floor attribute
   and the slope bits (only the 16x32 box has them) in the object. */
int ObjectMoveBox16x32(Object *obj) {
    int hit;

    hit = CollideMove16x32((Player *)obj);
    obj->floorAttr = HIT_FLOOR_ATTR(hit);
    obj->flags = (obj->flags & ~OBJ_SLOPE_MASK) | (hit & HIT_SLOPE_MASK);
    return hit;
}

int ObjectMoveBox12(Object *obj) {
    int hit;

    hit = CollideMove12x12((Player *)obj);
    obj->floorAttr = HIT_FLOOR_ATTR(hit);
    obj->flags &= ~OBJ_SLOPE_MASK;
    return hit;
}

int ObjectMoveBox4(Object *obj) {
    int hit;

    hit = MapMoveBox4(obj);
    obj->floorAttr = HIT_FLOOR_ATTR(hit);
    obj->flags &= ~OBJ_SLOPE_MASK;
    return hit;
}

/* Returns not 0 if the 12x12 box around the pixel (x, y) touches something. */
short MapTestBox12(short x, short y) {
    u8 rows[8];
    short pos[4];

    return MapProbeBox12(x << 8, y << 8, rows, pos);
}

/* Tests one pixel of the map. Above and below the map the border rows count.
   Returns 0, TILE_HIT_OUTSIDE or TILE_HIT | shape << 8 | attribute. */
short MapTestPoint(short x, short y) {
    short tile;
    u8 shape;
    int solid;

    if ((u16)x >= (u16)gMapPixelWidth) {
        return TILE_HIT_OUTSIDE;
    }
    if (y < 0) {
        y = -1;
    }
    if (gMapPixelHeight < y) {
        y = gMapPixelHeight;
    }
    tile = gMapWidth * (y >> 3) + (x >> 3);
    shape = gMapShapes[tile];
    solid = kTileColumnMasks[shape][x & 7] & kPixelRowBits[y & 7];
    if (solid) {
        return (shape << 8) | (short)(gMapAttrs[tile] | TILE_HIT);
    }
    return 0;
}
