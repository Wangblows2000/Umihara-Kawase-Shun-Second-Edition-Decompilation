/* Moves of the 16x32 box (player, large objects) and the 12x12 box through the
   map, and tests of boxes against the tile shapes. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/collision.h"
#include "game/main.h"
#include "game/map.h"
#include "game/player.h"

/* Defined here: reached through $gp */
u8 kProbeTopRowMask[8];
u8 kProbeBottomRowMask[8];
short gMapPixelWidth;
short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;

short gMapWidth;

u8 kFootMaskLeft[8];
u8 kFootMaskRight[8];

/* shape of the tile at a map pixel */
#define TILE(x, y) gMapShapes[((y) >> 3) * gMapWidth + ((x) >> 3)]

/* values of `bump` in CollideMove16x32: what to do before the next try */
#define BUMP_NONE 0
#define BUMP_RETRY 1       /* newX is changed already */
#define BUMP_WALL_RIGHT 2  /* back to the left edge of the tile on the right */
#define BUMP_WALL_LEFT 3   /* back to the right edge of the tile on the left */

/* The macros below are the steps of CollideMove16x32 and use its variables.
   Their do { } while (0) is needed: without it the code does not match. */

/* the box hit a wall in its direction of movement */
#define BUMP \
    if (dir >= 0) { \
        bump = BUMP_WALL_RIGHT; \
    } else { \
        bump = BUMP_WALL_LEFT; \
    } \
    goto bumped;

/* Looks at the 3 tiles from the upper edge of the box downwards: edges[n] = end of
   the solid part from above in column n, found = the lowest of them, or row (the
   upper edge of the box) if nothing sticks in the box. */
#define SCAN_CEILING() \
    do { \
        sink = 0; \
        savedY = newY; \
        left = (newX >> 8) - 8; \
        row = (newY >> 8) - 0x10; \
        oldRow = oldBottom; \
        if (row < -0x20) { \
            oldRow = row = -0x20; \
        } \
        if (row >= gMapPixelHeight) { \
            oldRow = row = gMapPixelHeight; \
        } \
        p = gMapShapes + (row >> 3) * gMapWidth + (left >> 3); \
        q = edges; \
        found = left & 7; \
        base = row & 0xFFF8; \
        c2 = &kTileSolidBottom[p[gMapWidth * 2]][found]; \
        c1 = &kTileSolidBottom[p[gMapWidth]][found]; \
        c0 = &kTileSolidBottom[p[0]][found]; \
        s = p + 1; \
        for (i = 16; i != 0; i--) { \
            *q = *c0 + base; \
            if (*c1) { \
                *q = *c1 + base + 8; \
                if (*c2) { \
                    *q = *c2 + base + 0x10; \
                } \
            } \
            q++; \
            c0++; \
            c1++; \
            c2++; \
            if ((++found & 7) == 0) { \
                c0 = kTileSolidBottom[s[0]]; \
                c2 = kTileSolidBottom[s[gMapWidth * 2]]; \
                c1 = kTileSolidBottom[s[gMapWidth]]; \
                s++; \
            } \
        } \
        found = row; \
        q = edges; \
        for (i = 16; i != 0; i--) { \
            if (found < *q) { \
                found = *q; \
            } \
            q++; \
        } \
    } while (0)

/* d = |x - y| */
#define ABS_DIFF(d, x, y) \
    do { \
        (d) = (x) - (y); \
        if ((d) < 0) { \
            (d) = -(d); \
        } \
    } while (0)

/* moves the box down to the edge that SCAN_CEILING found */
#define STOP_AT_CEILING() \
    do { \
        flags |= HIT_CEILING; \
        newY = (found << 8) + 0x1000; \
        ceilingSlope = kCeilingLeftSlopeFlag[TILE(left, edges[0])] \
            | kCeilingRightSlopeFlag[TILE(left + 15, edges[15])]; \
    } while (0)

/* Looks at the 4 tiles from the lowest pixel row of the box upwards: edges[n] =
   first solid row in column n. found = the highest of them, on slopes with the
   offset by which the feet may sink in, or row + 1 if there is no floor;
   sink = the difference that the offsets make. */
#define SCAN_FLOOR() \
    do { \
        left = (newX >> 8) - 8; \
        row = (newY >> 8) + 0xF; \
        oldRow = oldBottom; \
        if (row < 0) { \
            oldRow = row = 0; \
        } \
        if (row >= gMapPixelHeight + 0x1F) { \
            oldRow = row = gMapPixelHeight + 0x1F; \
        } \
        p = gMapShapes + (row >> 3) * gMapWidth + (left >> 3); \
        q = edges; \
        found = left & 7; \
        base = row & 0xFFF8; \
        c3 = &kTileSolidTop[*(p - gMapWidth * 3)][found]; \
        c2 = &kTileSolidTop[*(p - gMapWidth * 2)][found]; \
        c1 = &kTileSolidTop[*(p - gMapWidth)][found]; \
        c0 = &kTileSolidTop[p[0]][found]; \
        s = p + 1; \
        for (i = 16; i != 0; i--) { \
            *q = *c0 + base; \
            if (*c1 < 8) { \
                *q = *c1 + base - 8; \
                if (*c2 < 8) { \
                    *q = *c2 + base - 0x10; \
                    if (*c3 < 8) { \
                        *q = *c3 + base - 0x18; \
                    } \
                } \
            } \
            q++; \
            c0++; \
            c1++; \
            c2++; \
            c3++; \
            if ((++found & 7) == 0) { \
                c0 = kTileSolidTop[s[0]]; \
                c3 = kTileSolidTop[*(s - gMapWidth * 3)]; \
                c2 = kTileSolidTop[*(s - gMapWidth * 2)]; \
                c1 = kTileSolidTop[*(s - gMapWidth)]; \
                s++; \
            } \
        } \
        floorSlope = kLeftFootSlopeBits[TILE(left, edges[0])] | kRightFootSlopeBits[TILE(left + 15, edges[15])]; \
        slopes = floorSlope | kLeftFootSlopeBits[TILE(left + 7, edges[7])] \
            | kRightFootSlopeBits[TILE(left + 8, edges[8])]; \
        found = row + 1; \
        q = edges; \
        base = row; \
        c0 = kFootSlopeOffset[slopes]; \
        for (i = 16; i != 0; i--) { \
            if (*q + *c0 < found) { \
                found = *q + *c0; \
            } \
            if (*q < base) { \
                base = *q; \
            } \
            q++; \
            c0++; \
        } \
        sink = base - found; \
    } while (0)

/* Bumps if there is no room for a box that stands on the floor just found. */
#define SCAN_HEADROOM() \
    do { \
        oldRow = found - 0x20; \
        p = gMapShapes + (oldRow >> 3) * gMapWidth + (left >> 3); \
        column = left & 7; \
        k = oldRow & 0xFFF8; \
        base = oldRow; \
        c2 = &kTileSolidBottom[p[gMapWidth * 2]][column]; \
        c1 = &kTileSolidBottom[p[gMapWidth]][column]; \
        c0 = &kTileSolidBottom[p[0]][column]; \
        s = p + 1; \
        for (n = 16; n != 0; n--) { \
            bottom = *c0 + k; \
            if (*c1) { \
                bottom = *c1 + k + 8; \
                if (*c2) { \
                    bottom = *c2 + k + 0x10; \
                } \
            } \
            c0++; \
            c1++; \
            c2++; \
            if ((++column & 7) == 0) { \
                c2 = kTileSolidBottom[s[gMapWidth * 2]]; \
                c1 = kTileSolidBottom[s[gMapWidth]]; \
                c0 = kTileSolidBottom[s[0]]; \
                s++; \
            } \
            if (bottom > base) { \
                base = bottom; \
            } \
        } \
        if (base > oldRow) { \
            BUMP \
        } \
    } while (0)

/* sets left and row for the test of the 16 middle rows of both sides */
#define SET_WALL_PROBE() \
    do { \
        left = (newX >> 8) - 8; \
        row = (newY >> 8) - 8; \
        if (row < -0x18) { \
            row = -0x18; \
        } \
        if (row >= gMapPixelHeight + 8) { \
            row = gMapPixelHeight + 8; \
        } \
    } while (0)

/* Moves the player or an object by its velocity as a 16x32 box, (x - 8, y - 16) to
   (x + 7, y + 15), with slopes. Tests ceiling, floor and walls, up to 4 times.
   Returns HIT_* | attribute of the floor tile << 16; with HIT_STUCK the box was not
   moved. */
int CollideMove16x32(Player *o) {
    short edges[24]; /* only 16 are used; the size is that of the original stack frame */
    int newX, newY, savedY, oldX;
    short oldLeft, oldBottom;
    short dir;
    short flags;
    short bump, tries;
    short left, row; /* left edge of the box, pixel row that is looked at */
    short oldRow;    /* lower edge of the box before the move */
    /* the first two have a second use because separate variables do not match: */
    short found; /* column in the tile during a scan, then its result */
    short base;  /* y of the tile during a scan, then its other result or a distance */
    short bottom, k;
    short i, n;
    short d; /* the left column is hit, then change of the sink */
    short atRight;
    short right, footX, footY;
    short column;
    short *c0, *c1, *c2, *c3; /* edge tables of the tiles above each other */
    short *q;
    u8 *p, *s; /* s: tile on the right of the one looked at */
    short floorSlope, ceilingSlope; /* HIT_SLOPE_* >> 8, HIT_CEILING_SLOPE_* */
    short slopes;                   /* like floorSlope, but also under the middle of the box */
    short sink;
    u8 attr;
    int floorAttr;

    oldX = o->x;
    floorSlope = flags = 0;
    oldLeft = (oldX >> 8) - 8;
    oldBottom = (o->y >> 8) + 0x10;
    newX = oldX + o->vx;
    newY = o->y + o->vy;
    dir = o->vx;
    if ((newX >> 8) - 8 < 0) {
        newX = 0x800;
        flags = HIT_WALL_LEFT;
    }
    if ((newX >> 8) + 8 > gMapPixelWidth) {
        newX = (gMapPixelWidth - 8) << 8;
        flags = (flags & ~HIT_WALL_LEFT) | HIT_WALL_RIGHT;
    }
    tries = 3;
    do {
        ceilingSlope = bump = 0;
        SCAN_CEILING();
        if (found > row) {
            /* deeper than the movement in x explains: a wall, not a ceiling */
            ABS_DIFF(base, left, oldLeft);
            if ((found - (oldRow - 0x20)) * 2 > base + 2) {
                atRight = edges[15] >= found;
                if ((d = edges[0] >= found) && atRight) {
                    BUMP
                }
                if (d && !atRight && dir < 0) {
                    for (i = 14; i >= 0; i--) {
                        if (edges[i] >= found) {
                            break;
                        }
                    }
                    if (i >= 0 && kCeilingSlopeAtLeft[TILE(left + i, found - 1)]) {
                        newX = (left + i + 9) << 8;
                        flags = (flags & ~HIT_WALL_RIGHT) | HIT_WALL_LEFT;
                        bump = BUMP_RETRY;
                        goto bumped;
                    }
                    bump = BUMP_WALL_LEFT;
                    goto bumped;
                } else if (!d && atRight && dir > 0) {
                    for (i = 1; i < 16; i++) {
                        if (edges[i] >= found) {
                            break;
                        }
                    }
                    if (i < 16 && kCeilingSlopeAtRight[TILE(left + i, found - 1)]) {
                        newX = ((left + i) << 8) - 0x701;
                        flags = (flags & ~HIT_WALL_LEFT) | HIT_WALL_RIGHT;
                        bump = BUMP_RETRY;
                        goto bumped;
                    }
                    bump = BUMP_WALL_RIGHT;
                    goto bumped;
                }
            }
            STOP_AT_CEILING();
        }

        SCAN_FLOOR();
        if (found <= row) {
            k = HIT_SLOPE_LEFT_STEEP >> 8; /* the steep slope that the box climbs */
            base = left - oldLeft;
            if (base < 0) {
                base = -base;
                k = HIT_SLOPE_RIGHT_STEEP >> 8;
            }
            d = sink - o->footSink;
            if (d < 0) {
                d = 0;
            }
            if (d >= 4) {
                d = 3;
            }
            if (flags & HIT_CEILING) {
                flags &= 0x3FFF; /* without floor and ceiling */
                BUMP
            }
            /* a step that is too high for the movement in x is a wall */
            if (slopes & k) {
                if (oldRow - found > base * 2 + 3 + d) {
                    BUMP
                }
            } else {
                if ((oldRow - found) * 2 > base + 6 + d * 2) {
                    BUMP
                }
            }
            SCAN_HEADROOM();
            flags |= HIT_FLOOR;
            newY = (found << 8) - 0xF01;
        }

        SET_WALL_PROBE();
        p = gMapShapes + (row >> 3) * gMapWidth;
        if (kTileColumnMasks[p[left >> 3]][left & 7] ||
            kTileColumnMasks[p[(left >> 3) + gMapWidth]][left & 7]) {
            bump = BUMP_WALL_LEFT;
        } else {
            right = (newX >> 8) + 7;
            if (kTileColumnMasks[p[right >> 3]][right & 7] ||
                kTileColumnMasks[p[(right >> 3) + gMapWidth]][right & 7]) {
                bump = BUMP_WALL_RIGHT;
            }
        }
    bumped:
        if (bump == BUMP_NONE) {
            break;
        }
        switch (bump) {
        case BUMP_WALL_RIGHT:
            newX = (((left + 0xF) & 0xFFF8) << 8) - 0x701;
            newY = savedY;
            if (newX < 0 || newX < oldX - 0x200) {
                flags |= HIT_STUCK;
                tries = 0;
            }
            flags = (flags & ~HIT_WALL_LEFT) | HIT_WALL_RIGHT;
            break;
        case BUMP_WALL_LEFT:
            newX = ((left & 0xFFF8) + 0x10) << 8;
            newY = savedY;
            if (newX >= gMapPixelWidth << 8 || newX > oldX + 0x200) {
                flags |= HIT_STUCK;
                tries = 0;
            }
            flags = (flags & ~HIT_WALL_RIGHT) | HIT_WALL_LEFT;
            break;
        }
    } while (--tries >= 0);
    floorAttr = 0;
    if (!(flags & HIT_STUCK)) {
        o->x = newX;
        o->y = newY;
        o->footSink = sink;
        if (flags & HIT_FLOOR) {
            row = (newY >> 8) + 0x10;
            footY = row & 7;
            left = (newX >> 8) - 8;
            footX = left & 7;
            k = (row >> 3) * gMapWidth + (left >> 3);
            flags = (flags & ~HIT_SLOPE_MASK) | ((floorSlope & 0xF) << 8);
            /* highest attribute of the tiles under the feet, in this row and 6 pixels higher */
            attr = 0;
            if (kTileRowMasks[gMapShapes[k]][footY] & kFootMaskLeft[footX]) {
                attr = gMapAttrs[k];
            }
            if (kTileRowMasks[gMapShapes[k + 1]][footY] && attr < gMapAttrs[k + 1]) {
                attr = gMapAttrs[k + 1];
            }
            if ((kTileRowMasks[gMapShapes[k + 2]][footY] & kFootMaskRight[footX]) && attr < gMapAttrs[k + 2]) {
                attr = gMapAttrs[k + 2];
            }
            footY -= 6;
            if (footY < 0) {
                footY &= 7;
                k -= gMapWidth;
            }
            if ((kTileRowMasks[gMapShapes[k]][footY] & kFootMaskLeft[footX]) && attr < gMapAttrs[k]) {
                attr = gMapAttrs[k];
            }
            if (kTileRowMasks[gMapShapes[k + 1]][footY] && attr < gMapAttrs[k + 1]) {
                attr = gMapAttrs[k + 1];
            }
            if ((kTileRowMasks[gMapShapes[k + 2]][footY] & kFootMaskRight[footX]) && attr < gMapAttrs[k + 2]) {
                attr = gMapAttrs[k + 2];
            }
            floorAttr = attr;
        } else {
            flags &= ~HIT_SLOPE_MASK;
        }
        if (flags & HIT_CEILING) {
            flags = (flags & ~HIT_CEILING_SLOPE_MASK) | ceilingSlope;
        } else {
            flags &= ~HIT_CEILING_SLOPE_MASK;
        }
    }
    return (floorAttr << 16) | (u16)flags;
}

/* Tests the pixel row y from x - 8 to x + 7. Returns -1 if something is solid or a
   side is outside the map, else 0. */
short MapIsRowBlocked16(short x, short y) {
    short column;
    short endColumn;
    short row;
    short mask;
    u8 *p;

    x -= 8;
    if (y < 0) {
        y = 0;
    }
    if (y > gMapPixelHeight) {
        y = gMapPixelHeight;
    }
    if ((u16)x > (u16)(gMapPixelWidth - 0x10)) {
        return -1;
    }
    column = x & 7;
    row = y & 7;
    mask = 0xFF << column;
    p = gMapShapes + (x >> 3) + (y >> 3) * gMapWidth;
    endColumn = column | 0x10;
    for (; column < endColumn; column = (column + 8) & ~7, p++) {
        if (endColumn - column < 8) {
            mask &= (0xFF << (endColumn - column)) ^ 0xFF;
        }
        if (kTileRowMasks[*p][row] & mask) {
            return -1;
        }
        mask = 0xFF;
    }
    return 0;
}

/* Defined here: reached through $gp */
u8 kBoxTopRowMask[8];

/* pixel rows of tile *p that are solid in one of the columns a and b */
#define TILE_COLUMNS(p, a, b) (kTileColumnMasks[*(p)][a] | kTileColumnMasks[*(p)][b])

/* Tests a 16x32 box around (x, y): only the columns at its sides and at the tile
   borders between them. Returns -1 if it touches something or a side is outside
   the map, else 0. */
short MapIsBoxBlocked16x32(short x, short y) {
    short firstColumn;
    short column;
    short left, top;
    int rowOffset;
    u8 topMask;
    int bottomMask;
    u8 *p;
    u8 *next; /* first tile of the next tile column */

    top = y - 0x10;
    left = x - 8;
    if (top < -0x20) {
        top = -0x20;
    }
    if (top > gMapPixelHeight) {
        top = gMapPixelHeight;
    }
    if ((u16)left > (u16)(gMapPixelWidth - 0x10)) {
        return -1;
    }
    rowOffset = top >> 3;
    rowOffset *= gMapWidth;
    p = gMapShapes + (left >> 3) + rowOffset;
    topMask = kBoxTopRowMask[top & 7];
    bottomMask = ~topMask;
    column = firstColumn = left & 7;
    do { /* runs once; needed for the match */
        next = p + 1;
        if (TILE_COLUMNS(p, column, 7) & topMask) {
            goto blocked;
        }
        p += gMapWidth;
        if (TILE_COLUMNS(p, column, 7)) {
            goto blocked;
        }
        p += gMapWidth;
        if (TILE_COLUMNS(p, column, 7)) {
            goto blocked;
        }
        p += gMapWidth;
        if (TILE_COLUMNS(p, column, 7)) {
            goto blocked;
        }
        p += gMapWidth;
        if (bottomMask & TILE_COLUMNS(p, column, 7)) {
            goto blocked;
        }
        if (column != 0) {
            p = next;
            if (TILE_COLUMNS(p, 0, 7) & topMask) {
                goto blocked;
            }
            next = p + 1;
            p += gMapWidth;
            if (TILE_COLUMNS(p, 0, 7)) {
                goto blocked;
            }
            p += gMapWidth;
            if (TILE_COLUMNS(p, 0, 7)) {
                goto blocked;
            }
            p += gMapWidth;
            if (TILE_COLUMNS(p, 0, 7)) {
                goto blocked;
            }
            p += gMapWidth;
            if (bottomMask & TILE_COLUMNS(p, 0, 7)) {
                goto blocked;
            }
        }
        p = next;
        column = (firstColumn + 0xF) & 7;
        if (TILE_COLUMNS(p, column, 0) & topMask) {
            goto blocked;
        }
        p += gMapWidth;
        if (TILE_COLUMNS(p, column, 0)) {
            goto blocked;
        }
        p += gMapWidth;
        if (TILE_COLUMNS(p, column, 0)) {
            goto blocked;
        }
        p += gMapWidth;
        if (TILE_COLUMNS(p, column, 0)) {
            goto blocked;
        }
        p += gMapWidth;
        if (bottomMask & TILE_COLUMNS(p, column, 0)) {
            goto blocked;
        }
    } while (0);
    return 0;
blocked:
    return -1;
}

/* Collects the solid pixel rows of a box that starts in column `column` of tile
   `tile`, is `width` pixels wide and reaches over count + 1 tiles downwards:
   out[n] = rows of the n-th tile, bit k = row k. firstMask and lastMask limit the
   first and the last tile to the rows of the box. Returns all of them ORed. */
short MapCollectRowMasks(short tile, short column, short width, u8 firstMask, u8 lastMask, short count, u8 *out) {
    u8 *middle[8];
    u8 middleRows[8];
    u8 *first;
    u8 *last;
    u8 firstRows, lastRows, allRows;
    short i, j, x, topTile, bottomTile;

    if (count >= 8) {
        FatalError();
    }
    lastRows = 0;
    firstRows = 0;
    x = column;
    topTile = tile;
    first = &kTileColumnMasks[gMapShapes[tile]][column];
    bottomTile = tile + gMapWidth * count;
    last = &kTileColumnMasks[gMapShapes[bottomTile]][column];
    for (i = 1; i < count; i++) {
        middleRows[i] = 0;
        middle[i] = &kTileColumnMasks[gMapShapes[tile + gMapWidth * i]][column];
    }
    for (j = 0; j < width; j++) {
        firstRows |= *first++;
        lastRows |= *last++;
        for (i = 1; i < count; i++) {
            middleRows[i] |= *middle[i]++;
        }
        if (++x >= 8) {
            x = 0;
            topTile++;
            bottomTile++;
            first = kTileColumnMasks[gMapShapes[topTile]];
            last = kTileColumnMasks[gMapShapes[bottomTile]];
            for (i = 1; i < count; i++) {
                middle[i] = kTileColumnMasks[gMapShapes[topTile + gMapWidth * i]];
            }
        }
    }
    firstRows &= firstMask;
    out[0] = firstRows;
    allRows = 0;
    for (i = 1; i < count; i++) {
        allRows |= out[i] = middleRows[i];
    }
    out[count] = lastRows & lastMask;
    return (u8)(out[count] | (firstRows | allRows));
}

/* Tests the 12x12 box around (x, y) (24.8), from x - 6 to x + 5. out: solid pixel
   rows as in MapCollectRowMasks. pos: [0] and [1] upper left pixel, [2] and [3] its
   place in the tile; not set outside the map. Returns 0 if the box is free, -1 if
   a side is outside the map. */
short MapProbeBox12(int x, int y, u8 *out, short *pos) {
    short left, top;
    short column, row;
    short endRow;
    short last, i;
    short tile;

    top = (y >> 8) - 6;
    row = top & 7;
    left = (x >> 8) - 6;
    column = left & 7;
    if (top < -0xC) {
        top = -0xC;
        row = 4;
    }
    if (top >= gMapPixelHeight) {
        top = gMapPixelHeight;
        row = 0;
    }
    endRow = row + 0xC;
    if ((u16)left > (u16)(gMapPixelWidth - 0xC)) {
        out[0] = kProbeTopRowMask[row];
        last = ((endRow | 7) - row) >> 3;
        for (i = 1; i < last; i++) {
            out[i] = 0xFF;
        }
        out[last] = kProbeBottomRowMask[endRow & 7];
        return -1;
    }
    tile = gMapWidth * (top >> 3) + (left >> 3);
    pos[0] = left;
    pos[1] = top;
    pos[2] = column;
    pos[3] = row;
    return MapCollectRowMasks(tile, column, 0xC, kProbeTopRowMask[row], kProbeBottomRowMask[endRow & 7], endRow >> 3,
        out);
}

/* Defined here: reached through $gp */
u8 kBitMask[8];
u8 kFeetFirstColMask[8];
u8 kFeetLastColMask[8];

/* shape bits of a TILE_HIT value for the comparison with a steep slope */
#define IS_SLOPE(hit, shape) (((hit) & TILE_HIT_PAIR_MASK) == (shape) << 8)

/* Moves the player or an object by its velocity as a 12x12 box, (x - 6, y - 6) to
   (x + 5, y + 5). Up to 3 tries; each one removes a floor, a ceiling or a wall.
   Returns HIT_* and HIT12_* | attribute of the floor tile << 16; with HIT_STUCK the
   box was not moved. */
int CollideMove12x12(Player *o) {
    u8 rows[8];
    short pos[4];
    short ceilingEnd; /* first free row below solid rows at the top of the box, -1 = none */
    short tries;
    short isWall;
    int oldX, oldY;
    int newX, newY, movedY;
    int speed;
    short attr, flags;
    short floorStart; /* last free row above solid rows at the bottom of the box, -1 = none */
    short testX;
    short i, j, testY, leftX, firstRow;
    int mask;
    int previous;
    u8 shape;

    tries = 2;
    oldX = o->x;
    attr = 0;
    oldY = o->y;
    flags = attr;
    newX = oldX + o->vx;
    newY = oldY + o->vy;
    do {
        isWall = 1;
        ceilingEnd = floorStart = -1;
        if (!MapProbeBox12(newX, newY, rows, pos)) {
            o->x = newX;
            o->y = newY;
            return (attr << 16) | (u16)flags;
        }
        if ((u16)((newX >> 8) - 6) > gMapPixelWidth - 0xC) {
            goto check_wall;
        }
        firstRow = pos[3];
        if (flags & (HIT_FLOOR | HIT_CEILING)) {
            flags |= HIT_STUCK;
            return flags;
        }
        previous = 0;
        floorStart = -1;
        for (i = previous; i < 12; i++) {
            j = firstRow + i;
            mask = rows[j >> 3] & kBitMask[j & 7];
            if (mask) {
                if (floorStart < 0 && i != 0 && previous == 0) {
                    floorStart = i - 1;
                }
            } else if (previous && floorStart < 6) {
                ceilingEnd = i;
                floorStart = -1;
            }
            previous = mask;
        }
        /* solid from top to bottom or at both ends: a wall */
        if (ceilingEnd < 0) {
            if (floorStart < 0) {
                goto check_wall;
            }
        } else if (floorStart >= 0) {
            goto check_wall;
        }
        speed = o->vx;
        if (speed < 0) {
            speed = -speed;
        }
        if (ceilingEnd >= 0) {
            movedY = (newY & 0xFFFF00) + (ceilingEnd << 8);
            /* deeper than the movement in x explains: a wall */
            if (((movedY >> 8) - (oldY >> 8) - 1) * 2 > (speed >> 8)) {
                goto check_wall;
            }
            testX = newX >> 8;
            testY = ceilingEnd + (newY >> 8) - 7;
            if (IS_SLOPE(MapTestPoint(testX - 6, testY), TILE_STEEP_CEILING_L)) {
                goto check_wall;
            }
            if (IS_SLOPE(MapTestPoint(testX + 5, testY), TILE_STEEP_CEILING_R)) {
                goto check_wall;
            }
            newY = movedY;
            flags = (flags & ~(HIT_FLOOR | HIT_CEILING | HIT12_FLOOR | HIT12_CEILING)) | (HIT_CEILING | HIT12_CEILING);
            attr = 0;
        }
        if (floorStart >= 0) {
            movedY = (newY | 0xFF) + ((floorStart - 11) << 8);
            if (((oldY >> 8) - (movedY >> 8) - 1) * 2 > (speed >> 8)) {
                goto check_wall;
            }
            testX = newX >> 8;
            leftX = testX - 6;
            testY = floorStart + (newY >> 8) - 5;
            if (IS_SLOPE(MapTestPoint(leftX, testY), TILE_STEEP_FLOOR_L)) {
                goto check_wall;
            }
            if (IS_SLOPE(MapTestPoint(testX + 5, testY), TILE_STEEP_FLOOR_R)) {
                goto check_wall;
            }
            newY = movedY;
            flags = (flags & ~(HIT_FLOOR | HIT_CEILING | HIT12_FLOOR | HIT12_CEILING)) | (HIT_FLOOR | HIT12_FLOOR);
            {
                /* attr = highest attribute of the tiles in the pixel row y + 27, although the box
                   ends at y + 5 */
                short left, top, column, row, tile, skipped;
                int rest;

                left = leftX;
                top = (movedY >> 8) + 0x1B;
                skipped = column = left & 7;
                row = top & 7;
                if (top < -0xC) {
                    top = -0xC;
                    row = 4;
                }
                if (top >= gMapPixelHeight) {
                    top = gMapPixelHeight;
                    row = 0;
                }
                tile = gMapWidth * (top >> 3) + (left >> 3);
                mask = kFeetFirstColMask[column];
                for (i = attr = 0; i < 12; i += 8 - skipped, tile++, mask = 0xFF, skipped = 0) {
                    rest = 12 - i;
                    if (rest < 8) {
                        mask &= kFeetLastColMask[rest];
                    }
                    if (mask & kTileRowMasks[gMapShapes[tile]][row]) {
                        if (attr < gMapAttrs[tile]) {
                            attr = gMapAttrs[tile];
                        }
                    }
                }
            }
        }
        isWall = 0;
    check_wall:
        if (isWall) {
            int centerX;

            centerX = newX >> 8;
            if (centerX - 6 < 0) {
                newX = 6 << 8;
                flags = (flags & 0xFF) | HIT_WALL_LEFT;
                continue;
            }
            if (gMapPixelWidth < centerX + 6) {
                newX = (gMapPixelWidth - 6) << 8;
                flags = (flags & 0xFF) | HIT_WALL_RIGHT;
                continue;
            }
            /* shape of the tile in front of the box, for the steep slopes */
            testY = 0;
            shape = 0;
            if (ceilingEnd >= 0 && floorStart < 0) {
                if (o->vx < 0) {
                    testX = (newX >> 8) - 6;
                } else {
                    testX = (newX >> 8) + 5;
                }
                testY = ceilingEnd + (newY >> 8) - 7;
                if ((u16)testX < (u16)gMapPixelWidth && (u16)testY < (u16)gMapPixelHeight) {
                    shape = TILE_HIT_SHAPE(MapTestPoint(testX, testY));
                }
            }
            if (ceilingEnd < 0 && floorStart >= 0) {
                if (o->vx < 0) {
                    testX = (newX >> 8) - 6;
                } else {
                    testX = (newX >> 8) + 5;
                }
                testY = floorStart + (newY >> 8) - 5;
                if ((u16)testX < (u16)gMapPixelWidth && (u16)testY < (u16)gMapPixelHeight) {
                    shape = TILE_HIT_SHAPE(MapTestPoint(testX, testY));
                }
            }
            if (o->vx < 0) {
                if ((shape & TILE_STEEP_SIDE_MASK) == TILE_STEEP_FLOOR_L) {
                    /* back along the slope: i = first free column of its row, then the one for the
                       whole box (1 pixel for 2 rows) */
                    shape = kTileRowMasks[shape][testY & 7]; /* now the pixels of the row */
                    for (i = 0; i < 8; i++) {
                        if (!(shape & kBitMask[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (floorStart >= 0) {
                        j = i + (11 - floorStart) / 2;
                    }
                    if (ceilingEnd >= 0) {
                        j = i + ceilingEnd / 2;
                    }
                    if ((i ^ j) & 0xFFF8) {
                        i = (i & ~7) + 8; /* only to the end of the tile */
                    } else {
                        i = j;
                    }
                    newX = ((newX - 0x600) & 0xFFF800) + ((i + 6) << 8);
                    if ((oldX & 0xFFFF00) + 0x300 < newX) {
                        break;
                    }
                    flags = (flags & 0xFF) | (HIT_WALL_LEFT | HIT12_SLOPE_LEFT);
                } else {
                    newX = ((newX - 0x600) & 0xFFF800) + 0xE00;
                    if ((oldX & 0xFFFF00) + 0x100 < newX) {
                        break;
                    }
                    flags = (flags & 0xFF) | HIT_WALL_LEFT;
                }
                attr = 0;
            } else {
                if ((shape & TILE_STEEP_SIDE_MASK) == TILE_STEEP_FLOOR_R) {
                    shape = kTileRowMasks[shape][testY & 7];
                    for (i = 7; i >= 0; i--) {
                        if (!(shape & kBitMask[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (floorStart >= 0) {
                        j = i - (11 - floorStart) / 2;
                    }
                    if (ceilingEnd >= 0) {
                        j = i - ceilingEnd / 2;
                    }
                    if (((i + 1) ^ (j + 1)) & 0xFFF8) {
                        i = ((i + 1) & ~7) - 1;
                    } else {
                        i = j;
                    }
                    newX = ((newX + 0x500) & 0xFFF800) + ((i - 5) << 8) + 0xFF;
                    if (newX < (oldX & 0xFFFF00) - 0x300) {
                        break;
                    }
                    flags = (flags & 0xFF) | (HIT_WALL_RIGHT | HIT12_SLOPE_RIGHT);
                } else {
                    newX = ((newX + 0x500) & 0xFFF800) - 0x501;
                    if (newX < (oldX & 0xFFFF00) - 0x100) {
                        break;
                    }
                    flags = (flags & 0xFF) | HIT_WALL_RIGHT;
                }
                attr = 0;
            }
        }
    } while (--tries != -1);
    flags |= HIT_STUCK;
    return flags;
}
