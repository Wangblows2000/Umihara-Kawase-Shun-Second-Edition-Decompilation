/* Line solver: the fishing line is a list of nodes (Player.ropeNodes) from the
   lure to the player. Bends the line around the corners of the tiles, moves its
   nodes with moving tiles and measures its length. */
#include "common.h"
#include "game/collision.h"
#include "game/map.h"
#include "game/player.h"

/* Defined here: reached through $gp */
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapPixelWidth;
short gMapPixelHeight;
short gMapWidth;
short gRopeStepBudget;

#ifndef DREAMCAST /* the headers have the real types there */
short MathLength2D(int, int); /* int parameters: does not match with the real type (short) */
#endif

/* flags of one frame only */
#define ROPE_NODE_FRAME_MASK (ROPE_NODE_MOVED | ROPE_NODE_SIDE_KNOWN | ROPE_NODE_SIDE_VALUE)

/* both bits of ROPE_NODE_PAIR in a wrapped node: the node shares its corner with the next one */
#define ROPE_NODE_PAIR_MASK (ROPE_NODE_WRAPPED | ROPE_NODE_PAIR)
#define IS_PAIR(node) (((node)->flags & ROPE_NODE_PAIR_MASK) == ROPE_NODE_PAIR_MASK)
#define CAN_SPLIT(node) (((node)->flags & ROPE_NODE_PAIR_MASK) == (ROPE_NODE_WRAPPED | ROPE_NODE_CAN_SPLIT))

/* Place of a node at its corner: 1 = left or right of the tile (not above or below),
   2 = ROPE_NODE_SIDE, 4 = the offset from the corner is negative (left or above) */
#define NODE_PLACE(node) \
    (((((node)->x - (node)->contactX) | ((node)->y - (node)->contactY)) & 4) | \
        (((node)->flags & (ROPE_NODE_BESIDE | ROPE_NODE_SIDE)) >> 12))

/* the same as RopeSegmentSide */
static inline short RopeSegmentSideInline(RopeNode *node, short x, short y) {
    short testX = x;
    short testY = y;
    short tile;
    int side;

    if ((u16)y >= (u16)gMapPixelHeight) {
        if (y < 0) {
            testY = 0;
        } else {
            testY = gMapPixelHeight - 1;
        }
    }
    tile = gMapWidth * (testY >> 3) + (testX >> 3);
    if (gMapShapes[tile]) {
        y -= gTileAttrMoveY[gMapAttrs[tile]];
    }
    side = 0;
    if ((y - node->prevY) * (node[1].prevX - node->prevX) - (x - node->prevX) * (node[1].prevY - node->prevY) < 0) {
        side = -1;
    }
    return side;
}

/* Direction of a line, index of kRopeOutlineModes and kRopeDirectionOrder */
#define LINE_LEFT 8
#define LINE_UP 4
#define LINE_FLAT 2  /* twice as wide as high or more */
#define LINE_STEEP 3 /* more than twice as high as wide; neither: diagonal */
#define LINE_SLOPE_MASK 3

/* Values of kRopeOutlineModes: the corner of a tile that RopeFindCorner looks for */
#define CORNER_LOWER_RIGHT 0
#define CORNER_UPPER_RIGHT 1
#define CORNER_LOWER_LEFT 2
#define CORNER_UPPER_LEFT 3

/* Follow a slope to its last tile. xOp, yOp: += or -=, the direction along the
   slope. The two shapes of a slope take turns; changesColumn (changesRow): `half` value
   after which the slope also goes on in the next column (row). */
#define FOLLOW_STEEP_SLOPE(changesColumn, xOp, yOp) \
    for (;;) { \
        row = x; \
        lastTile = tile; \
        shape ^= 1; \
        half = shape & 1; \
        if (changesColumn) { \
            tile xOp 1; \
            x xOp 8; \
        } \
        tile yOp gMapWidth; \
        if (shape != *tile) { \
            break; \
        } \
        y yOp 8; \
    } \
    tile = lastTile; \
    x = row

#define FOLLOW_GENTLE_SLOPE(changesRow, xOp, yOp) \
    for (;;) { \
        row = y; \
        lastTile = tile; \
        shape ^= 1; \
        half = shape & 1; \
        if (changesRow) { \
            tile yOp gMapWidth; \
            y yOp 8; \
        } \
        tile xOp 1; \
        if (shape != *tile) { \
            break; \
        } \
        x xOp 8; \
    } \
    tile = lastTile; \
    y = row

/* Finds the corner around which the line has to bend: follows the outline of the
   solid tiles from the point that the segment from node to node + 1 hits (hit[0],
   hit[1]) until the direction from the node to the corner stays the same.
   out: [0], [1] corner, [2], [3] free point beside it for the new node, [4] flags
   of the new node. Returns 0, or -1 when gRopeStepBudget is used up. */
short RopeFindCorner(Player *player, RopeNode *node, short *hit, short *out) {
    short x, y;
    short flags;
    short dir;  /* LINE_* */
    short mode; /* CORNER_* */
    u8 *tile, *lastTile, *nextTile;
    u8 shapeBits; /* whole byte of the shape map */
    u8 shape;
    short dx, dy;
    short dir1, dir2;
    short nodeX, nodeY;
    short turn;
    short absX, absY; /* also distances of directions */
    /* row in the tile, but also a saved x or y, an index and a distance: one variable because the code
       does not match with several */
    short row;
    short half; /* which of the two shapes of the slope */
    short column;

    x = hit[0];
    y = hit[1];
    if (node[1].flags & ROPE_NODE_SIDE_KNOWN) {
        flags = (node[1].flags & ROPE_NODE_SIDE_VALUE) << 9;
    } else {
        flags = RopeSegmentSideInline(node, x, y) & ROPE_NODE_SIDE;
    }
    dx = node[1].x - node->x;
    dy = node[1].y - node->y;
    absX = dx;
    absY = dy;
    dir = dx < 0 ? LINE_LEFT : 0;
    dir |= dy < 0 ? LINE_UP : 0;
    if (dx < 0) {
        absX = -dx;
    }
    if (dy < 0) {
        absY = -dy;
    }
    if (absX >= absY * 2) {
        dir |= LINE_FLAT;
    }
    if (absX * 2 < absY) {
        dir |= LINE_STEEP;
    }
    for (;;) {
        tile = &gMapShapes[(x >> 3) + (y >> 3) * gMapWidth];
        mode = kRopeOutlineModes[dir | (flags & ROPE_NODE_SIDE) >> 9];
        row = 0;
        switch (mode) {
        case CORNER_LOWER_RIGHT:
            do {
                shapeBits = *tile;
                column = 7;
                if (!(shape = shapeBits & TILE_SHAPE_MASK)) {
                    goto found;
                }
                if ((shapeBits & TILE_SLOPE_KIND_MASK) == TILE_SLOPE_CEILING_L) {
                    if (shapeBits & TILE_SHAPE_STEEP) {
                        if ((dir & LINE_SLOPE_MASK) == LINE_STEEP) {
                            FOLLOW_STEEP_SLOPE(!half, +=, -=);
                            column = half ? 3 : 7;
                            row = 1;
                            if (column != 7) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[tile[1]][0] & 2)) {
                                goto found;
                            }
                            tile++;
                            x += 8;
                            continue;
                        } else {
                            FOLLOW_STEEP_SLOPE(half, -=, +=);
                            column = half ? 0 : 4;
                            row = 7;
                            if (!(kTileColumnMasks[tile[gMapWidth]][column] & 1)) {
                                goto found;
                            }
                            tile += gMapWidth;
                            y += 8;
                            continue;
                        }
                    } else {
                        if ((dir & LINE_SLOPE_MASK) == LINE_FLAT) {
                            FOLLOW_GENTLE_SLOPE(shape & 1, -=, +=);
                            row = kTileBottomRows[shape ^ 1] & 7;
                            column = 1;
                            if (shape != 7) { /* always true; `row` as in the other three cases would make sense */
                                goto found;
                            }
                            nextTile = tile + gMapWidth;
                            if (!(kTileColumnMasks[*nextTile][1] & 1)) {
                                goto found;
                            }
                            tile = nextTile;
                            y += 8;
                            continue;
                        } else {
                            FOLLOW_GENTLE_SLOPE(!half, +=, -=);
                            column = 7;
                            row = half ? 4 : 0;
                            if (!((kTileColumnMasks[tile[1]][0] >> row) & 1)) {
                                goto found;
                            }
                            tile++;
                            x += 8;
                            continue;
                        }
                    }
                } else {
                    row = kTileBottomRows[shape];
                    if (!(row & 0x80)) {
                        if (!(shape = tile[1] & TILE_SHAPE_MASK)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[shape][0] >> row) & 1)) {
                            goto found;
                        }
                        tile++;
                        x += 8;
                        continue;
                    } else {
                        nextTile = tile + gMapWidth;
                        row = 7;
                        if (!(*nextTile & TILE_SHAPE_MASK) ||
                            !(kTileColumnMasks[*nextTile & TILE_SHAPE_MASK][7] & 1)) {
                            if (!(shape = tile[1] & TILE_SHAPE_MASK)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[shape][0] >> 7)) {
                                goto found;
                            }
                            tile++;
                            x += 8;
                            continue;
                        }
                    }
                }
                tile = nextTile;
                y += 8;
                row = 0;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        case CORNER_UPPER_RIGHT:
            do {
                shapeBits = *tile;
                column = 7;
                if (!(shape = shapeBits & TILE_SHAPE_MASK)) {
                    goto found;
                }
                if ((shapeBits & TILE_SLOPE_KIND_MASK) == TILE_SLOPE_FLOOR_L) {
                    if (shapeBits & TILE_SHAPE_STEEP) {
                        if ((dir & LINE_SLOPE_MASK) == LINE_STEEP) {
                            FOLLOW_STEEP_SLOPE(!half, +=, +=);
                            column = half ? 3 : 7;
                            row = 6;
                            if (column != 7) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[tile[1]][0] & 0x40)) {
                                goto found;
                            }
                            tile++;
                            x += 8;
                            continue;
                        } else {
                            FOLLOW_STEEP_SLOPE(half, -=, -=);
                            column = half ? 0 : 4;
                            row = 0;
                            if (!(kTileColumnMasks[tile[-gMapWidth]][column] & 0x80)) {
                                goto found;
                            }
                            tile -= gMapWidth;
                            y -= 8;
                            continue;
                        }
                    } else {
                        if ((dir & LINE_SLOPE_MASK) == LINE_FLAT) {
                            FOLLOW_GENTLE_SLOPE(shape & 1, -=, -=);
                            row = kTileTopRows[shape ^ 1] & 7;
                            column = 1;
                            if (row != 0) {
                                goto found;
                            }
                            nextTile = tile - gMapWidth;
                            if (!(kTileColumnMasks[*nextTile][1] & 0x80)) {
                                goto found;
                            }
                            tile = nextTile;
                            y -= 8;
                            continue;
                        } else {
                            FOLLOW_GENTLE_SLOPE(!half, +=, +=);
                            column = 7;
                            row = half ? 3 : 7;
                            if (!((kTileColumnMasks[tile[1]][0] >> row) & 1)) {
                                goto found;
                            }
                            tile++;
                            x += 8;
                            continue;
                        }
                    }
                } else {
                    row = kTileTopRows[shape];
                    if (row != 0) {
                        if (!(shape = tile[1] & TILE_SHAPE_MASK)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[shape][0] >> row) & 1)) {
                            goto found;
                        }
                        tile++;
                        x += 8;
                        continue;
                    } else {
                        nextTile = tile - gMapWidth;
                        row = 0;
                        if (!(*nextTile & TILE_SHAPE_MASK) ||
                            !(kTileColumnMasks[*nextTile & TILE_SHAPE_MASK][7] & 0x80)) {
                            if (!(shape = tile[1] & TILE_SHAPE_MASK)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[shape][0] & 1)) {
                                goto found;
                            }
                            tile++;
                            x += 8;
                            continue;
                        }
                    }
                }
                tile = nextTile;
                y -= 8;
                row = 7;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        case CORNER_LOWER_LEFT:
            do {
                shapeBits = *tile;
                column = 0;
                if (!(shape = shapeBits & TILE_SHAPE_MASK)) {
                    goto found;
                }
                if ((shapeBits & TILE_SLOPE_KIND_MASK) == TILE_SLOPE_CEILING_R) {
                    if (shapeBits & TILE_SHAPE_STEEP) {
                        if ((dir & LINE_SLOPE_MASK) == LINE_STEEP) {
                            FOLLOW_STEEP_SLOPE(half, -=, -=);
                            column = half ? 0 : 4;
                            row = 1;
                            if (column != 0) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[tile[-1]][7] & 2)) {
                                goto found;
                            }
                            tile--;
                            x -= 8;
                            continue;
                        } else {
                            FOLLOW_STEEP_SLOPE(!half, +=, +=);
                            column = half ? 3 : 7;
                            row = 7;
                            if (!(kTileColumnMasks[tile[gMapWidth]][column] & 1)) {
                                goto found;
                            }
                            tile += gMapWidth;
                            y += 8;
                            continue;
                        }
                    } else {
                        if ((dir & LINE_SLOPE_MASK) == LINE_FLAT) {
                            FOLLOW_GENTLE_SLOPE(!(shape & 1), +=, +=);
                            row = kTileBottomRows[shape ^ 1] & 7;
                            column = 6;
                            if (row != 7) {
                                goto found;
                            }
                            nextTile = tile + gMapWidth;
                            if (!(kTileColumnMasks[*nextTile][6] & 1)) {
                                goto found;
                            }
                            tile = nextTile;
                            y += 8;
                            continue;
                        } else {
                            FOLLOW_GENTLE_SLOPE(half, -=, -=);
                            column = 0;
                            row = half ? 0 : 4;
                            if (!((kTileColumnMasks[tile[-1]][7] >> row) & 1)) {
                                goto found;
                            }
                            tile--;
                            x -= 8;
                            continue;
                        }
                    }
                } else {
                    row = kTileBottomRows[shape];
                    if (!(row & 0x80)) {
                        if (!(shape = tile[-1] & TILE_SHAPE_MASK)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[shape][7] >> row) & 1)) {
                            goto found;
                        }
                        tile--;
                        x -= 8;
                        continue;
                    } else {
                        nextTile = tile + gMapWidth;
                        row = 7;
                        if (!(*nextTile & TILE_SHAPE_MASK) ||
                            !(kTileColumnMasks[*nextTile & TILE_SHAPE_MASK][0] & 1)) {
                            if (!(shape = tile[-1] & TILE_SHAPE_MASK)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[shape][7] >> 7)) {
                                goto found;
                            }
                            tile--;
                            x -= 8;
                            continue;
                        }
                    }
                }
                tile = nextTile;
                y += 8;
                row = 0;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        case CORNER_UPPER_LEFT:
            do {
                shapeBits = *tile;
                column = 0;
                if (!(shape = shapeBits & TILE_SHAPE_MASK)) {
                    goto found;
                }
                if ((shapeBits & TILE_SLOPE_KIND_MASK) == TILE_SLOPE_FLOOR_R) {
                    if (shapeBits & TILE_SHAPE_STEEP) {
                        if ((dir & LINE_SLOPE_MASK) == LINE_STEEP) {
                            FOLLOW_STEEP_SLOPE(half, -=, +=);
                            column = half ? 0 : 4;
                            row = 6;
                            if (column != 0) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[tile[-1]][7] & 0x40)) {
                                goto found;
                            }
                            tile--;
                            x -= 8;
                            continue;
                        } else {
                            FOLLOW_STEEP_SLOPE(!half, +=, -=);
                            column = half ? 3 : 7;
                            row = 0;
                            if (!(kTileColumnMasks[tile[-gMapWidth]][column] & 0x80)) {
                                goto found;
                            }
                            tile -= gMapWidth;
                            y -= 8;
                            continue;
                        }
                    } else {
                        if ((dir & LINE_SLOPE_MASK) == LINE_FLAT) {
                            FOLLOW_GENTLE_SLOPE(!(shape & 1), +=, -=);
                            row = kTileTopRows[shape ^ 1] & 7;
                            column = 6;
                            if (row != 0) {
                                goto found;
                            }
                            nextTile = tile - gMapWidth;
                            if (!(kTileColumnMasks[*nextTile][6] & 0x80)) {
                                goto found;
                            }
                            tile = nextTile;
                            y -= 8;
                            continue;
                        } else {
                            FOLLOW_GENTLE_SLOPE(half, -=, +=);
                            column = 0;
                            row = half ? 7 : 3;
                            if (!((kTileColumnMasks[tile[-1]][7] >> row) & 1)) {
                                goto found;
                            }
                            tile--;
                            x -= 8;
                            continue;
                        }
                    }
                } else {
                    row = kTileTopRows[shape];
                    if (row != 0) {
                        if (!(shape = tile[-1] & TILE_SHAPE_MASK)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[shape][7] >> row) & 1)) {
                            goto found;
                        }
                        tile--;
                        x -= 8;
                        continue;
                    } else {
                        nextTile = tile - gMapWidth;
                        row = 0;
                        if (!(*nextTile & TILE_SHAPE_MASK) ||
                            !(kTileColumnMasks[*nextTile & TILE_SHAPE_MASK][0] & 0x80)) {
                            if (!(shape = tile[-1] & TILE_SHAPE_MASK)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[shape][7] & 1)) {
                                goto found;
                            }
                            tile--;
                            x -= 8;
                            continue;
                        }
                    }
                }
                tile = nextTile;
                y -= 8;
                row = 7;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        default:
            goto corner_done;
        }
    found:
        x = (x & ~7) | column;
        y = (y & ~7) | row;
    corner_done:
        flags = (flags & ~(ROPE_NODE_BESIDE | ROPE_NODE_SHAPE_MASK)) | ((*tile & 0xE0) << 3);
        row = mode | (flags & ROPE_NODE_SIDE) >> 11;
        nodeX = x + kCornerOffsetX[row];
        nodeY = y + kCornerOffsetY[row];
        flags |= kCornerOffsetY[row] == 0 ? ROPE_NODE_BESIDE : 0;
        /* direction from the node to the corner; dir2 rounds the other way */
        dir1 = nodeX - node->x < 0 ? LINE_LEFT : 0;
        dir1 |= nodeY - node->y < 0 ? LINE_UP : 0;
        absX = dx = nodeX - node->x;
        absY = dy = nodeY - node->y;
        dir2 = dx <= 0 ? LINE_LEFT : 0;
        dir2 |= dy <= 0 ? LINE_UP : 0;
        if (dx < 0) {
            absX = -dx;
        }
        if (dy < 0) {
            absY = -dy;
        }
        if (absX >= absY * 2) {
            dir1 |= LINE_FLAT;
        }
        if (absX * 2 < absY) {
            dir1 |= LINE_STEEP;
        }
        if (absY * 2 < absX) {
            dir2 |= LINE_FLAT;
        }
        if (absY >= absX * 2) {
            dir2 |= LINE_STEEP;
        }
        if (!(absX | absY) || dir == dir1 || dir == dir2) {
            break;
        }
        if (dir1 != dir2) {
            /* take the one that is nearer to the last direction */
            row = kRopeDirectionOrder[dir];
            turn = row - kRopeDirectionOrder[dir1];
            absX = turn & 0xF;
            if (turn & 8) {
                absX = 0x10 - absX;
            }
            turn = row - kRopeDirectionOrder[dir2];
            absY = turn & 0xF;
            if (turn & 8) {
                absY = 0x10 - absY;
            }
            if (absX > absY) {
                dir1 = dir2;
            }
        }
        dir = dir1;
        if ((gRopeStepBudget -= 0x10) <= 0) {
            return -1;
        }
    }
    /* >= 0: the node before lies beyond the 45 degree line through the corner, so the new node
       goes to the other free side of the corner */
    switch (mode) {
    case CORNER_LOWER_RIGHT:
        row = (node->y - nodeY) - (nodeX - node->x);
        break;
    case CORNER_UPPER_RIGHT:
        row = (nodeY - node->y) - (nodeX - node->x);
        break;
    case CORNER_LOWER_LEFT:
        row = (node->y - nodeY) + (nodeX - node->x);
        break;
    case CORNER_UPPER_LEFT:
        row = (nodeY - node->y) + (nodeX - node->x);
        break;
    }
    if (row >= 0) {
        row = (mode | (flags & ROPE_NODE_SIDE) >> 11) ^ 4;
        flags ^= ROPE_NODE_BESIDE;
        nodeX = x + kCornerOffsetX[row];
        nodeY = y + kCornerOffsetY[row];
        if (node->contactX == nodeX && node->contactY == nodeY) {
            node->flags |= ROPE_NODE_PAIR;
        }
        flags &= ~ROPE_NODE_PAIR;
    } else {
        flags = (flags & ~ROPE_NODE_PAIR) | ROPE_NODE_CAN_SPLIT;
    }
    out[0] = x;
    out[1] = y;
    out[2] = nodeX;
    out[3] = nodeY;
    out[4] = flags;
    return 0;
}

/* Solves the line for one frame: puts its end at the player, moves the nodes with
   the tiles, adds nodes where a segment runs into a tile, removes them where the
   line is free again and sums up ropeLength. angle: wanted angle of the lure for
   RopeUpdateAnchors. Returns 0, or not 0 if it fails. */
int RopeUpdate(Player *player, int angle) {
    RopeNode *nodes;
    RopeNode *node;
    short playerX, playerY;
    short hit[4];    /* of MapTraceLine */
    short corner[5]; /* of RopeFindCorner */
    short last;
    short k; /* shift index, also the turn direction and the length sum */
    short i;
    short advance;

    nodes = player->ropeNodes;
    if (!(player->ropeState & ROPE_OUT)) {
        return 0;
    }
    gRopeStepBudget = ROPE_STEP_BUDGET;
    node = &nodes[player->ropeNodeCount];
    node[1].x = playerX = player->pixelX;
    node[1].y = playerY = player->pixelY;
    if ((playerX - node[1].prevX) | (playerY - node[1].prevY)) {
        node[1].flags |= ROPE_NODE_MOVED;
    }
    if (RopeUpdateAnchors(player, angle)) {
        return 1;
    }
    for (node = &player->ropeNodes[1]; node <= &nodes[player->ropeNodeCount];) {
        advance = 1;
        /* the segment runs into a tile: new node at its corner */
        if (!IS_PAIR(node) && MapTraceLine(node->x, node->y, node[1].x, node[1].y, hit)) {
            if (RopeFindCorner(player, node, hit, corner)) {
                return 1;
            }
            k = player->ropeNodeCount;
            if (k >= ROPE_NODE_MAX - 2) {
                return 1;
            }
            player->ropeNodeCount = k + 1;
            k++;
            i = node - nodes;
            for (; k >= i; k--) {
                nodes[k + 1] = nodes[k];
            }
            node[1].prevX = node->prevX;
            node[1].prevY = node->prevY;
            node[1].flags = corner[4] | (ROPE_NODE_WRAPPED | ROPE_NODE_MOVED);
            node[1].tileAttr = hit[2];
            node[1].contactX = corner[0];
            node[1].contactY = corner[1];
            node[1].x = corner[2];
            node[1].y = corner[3];
        }
        /* the next node went past the 45 degree line through this corner: split the node into a pair, one
           on each free side of the corner */
        if (CAN_SPLIT(node) && ((node->flags | node[1].flags) & ROPE_NODE_MOVED)) {
            switch (NODE_PLACE(node)) {
            case 3:
            case 4:
                k = (node[1].y - node->y) - (node[1].x - node->x);
                break;
            case 0:
            case 7:
                k = (node->y - node[1].y) + (node[1].x - node->x);
                break;
            case 5:
            case 6:
                k = (node[1].y - node->y) + (node[1].x - node->x);
                break;
            default:
                k = (node->y - node[1].y) - (node[1].x - node->x);
                break;
            }
            if (k > 0) {
                k = player->ropeNodeCount;
                if (k >= ROPE_NODE_MAX - 2) {
                    return 1;
                }
                player->ropeNodeCount = k + 1;
                k++;
                i = node - nodes;
                for (; k >= i; k--) {
                    nodes[k + 1] = nodes[k];
                }
                node[1].prevX = node->prevX;
                node[1].prevY = node->prevY;
                node[1].contactX = node->contactX;
                node[1].contactY = node->contactY;
                node[1].tileAttr = node->tileAttr;
                node[1].flags = (node->flags & ~(ROPE_NODE_MOVED | ROPE_NODE_PAIR))
                    ^ (ROPE_NODE_MOVED | ROPE_NODE_BESIDE);
                node->flags = (node->flags & ~(ROPE_NODE_MOVED | ROPE_NODE_PAIR)) | ROPE_NODE_PAIR;
                if (node->flags & ROPE_NODE_SIDE) {
                    node[1].x = node->contactX + (node->y - node[1].contactY);
                    node[1].y = node[1].contactY - (node->x - node->contactX);
                } else {
                    node[1].x = node->contactX - (node->y - node->contactY);
                    node[1].y = node->contactY + (node->x - node->contactX);
                }
            }
        }
        /* the line does not bend around this node any more: remove it */
        if (node != &nodes[1] && (node->flags & ROPE_NODE_WRAPPED)) {
            if ((node[-1].flags | (node->flags | node[1].flags)) & ROPE_NODE_MOVED) {
                if (IS_PAIR(&node[-1])) {
                    switch (NODE_PLACE(&node[-1])) {
                    case 3:
                    case 4:
                        k = (node[-1].y - node[1].y) + (node[1].x - node[-1].x);
                        break;
                    case 0:
                    case 7:
                        k = (node[1].y - node[-1].y) - (node[1].x - node[-1].x);
                        break;
                    case 5:
                    case 6:
                        k = (node[-1].y - node[1].y) - (node[1].x - node[-1].x);
                        break;
                    default:
                        k = (node[1].y - node[-1].y) + (node[1].x - node[-1].x);
                        break;
                    }
                } else {
                    k = (node->x - node[-1].x) * (node[1].y - node[-1].y)
                        - (node->y - node[-1].y) * (node[1].x - node[-1].x);
                    if (!(node->flags & ROPE_NODE_SIDE)) {
                        k = -k;
                    }
                }
                if (k >= 0) {
                    k = node - nodes;
                    node[-1].flags &= ~ROPE_NODE_IS_SPLIT;
                    last = player->ropeNodeCount;
                    for (; k <= last; k++) {
                        nodes[k] = nodes[k + 1];
                    }
                    node--;
                    player->ropeNodeCount--;
                    advance = 0;
                }
            }
        }
        if (advance) {
            if ((node->flags | node[1].flags) & ROPE_NODE_MOVED) {
                if (IS_PAIR(node)) {
                    node->length = 1;
                } else {
                    node->length = MathLength2D(node[1].x - node->x, node[1].y - node->y);
                }
            }
            node++;
        }
        if ((gRopeStepBudget -= 8) <= 0) {
            return -1;
        }
    }
    node = &nodes[player->ropeNodeCount];
    k = 0;
    node[1].prevX = node[1].x;
    node[1].prevY = node[1].y;
    node[1].flags &= ~ROPE_NODE_FRAME_MASK;
    for (; node > nodes; node--) {
        node->prevX = node->x;
        node->prevY = node->y;
        node->flags &= ~ROPE_NODE_FRAME_MASK;
        k += node->length;
    }
    player->ropeLength = k;
    nodes->prevX = nodes->x;
    nodes->prevY = nodes->y;
    nodes->length = 12; /* length of the lure */
    nodes->flags &= ~ROPE_NODE_MOVED;
    return 0;
}

/* Tells on which side of the segment from node to node + 1, at its place in the
   last frame, a point lies: -1 or 0. If the point is in a solid tile, the movement
   of the tile in this frame is taken back first. */
int RopeSegmentSide(RopeNode *node, int x, int y) {
    short testY;
    short pointX;
    short pointY;
    short tile;
    int a;
    int b;
    int side;

    pointX = x;
    pointY = y;
    testY = y;
    if ((u16)pointY >= (u16)gMapPixelHeight) {
        if (pointY < 0) {
            testY = 0;
        } else {
            testY = gMapPixelHeight - 1;
        }
    }
    tile = gMapWidth * (testY >> 3) + ((short)x >> 3);
    if (gMapShapes[tile]) {
        pointY -= gTileAttrMoveY[gMapAttrs[tile]];
    }
    a = (pointY - node->prevY) * (node[1].prevX - node->prevX);
    b = (pointX - node->prevX) * (node[1].prevY - node->prevY);
    side = 0;
    if (a - b < 0) {
        side = -1;
    }
    return side;
}

/* Tests whether the lure (12 pixels long) can lie at an angle (low byte, 0x100 =
   full turn) from its hook end `pos` (x, y): the line between its ends and the
   pixels beside its line end. Returns 0 if it is free, else the result of
   MapTestPoint for the first hit, with its position in out (may be NULL). */
short RopeProbeLure(u16 *pos, short angle, short *out) {
    short ownOut[4];
    short stepX[5] = { 1, 0, -1, 0, 1 }; /* right, down, left, up, right */
    short stepY[5] = { 0, 1, 0, -1, 0 };
    short index;
    short quarter;
    int hit;
    short x, y;

    if (out == NULL) {
        out = ownOut;
    }
    index = angle >> 2;
    x = pos[0] + kLureOffsets[index & 0x3F][0];
    y = pos[1] + kLureOffsets[index & 0x3F][1];
    if ((u16)x >= (u16)gMapPixelWidth) {
        out[0] = x;
        out[1] = y;
        return TILE_HIT_OUTSIDE;
    }
    if (MapTraceLine(pos[0], pos[1], x, y, out)) {
        return out[2] | TILE_HIT;
    }
    quarter = (index & 0x30) >> 4;
    hit = MapTestPoint(x + stepX[quarter], y + stepY[quarter]);
    if (hit) {
        out[0] = x + stepX[quarter];
        out[1] = y + stepY[quarter];
        return hit;
    }
    if (index & 0xF) {
        hit = MapTestPoint(x + stepX[quarter + 1], y + stepY[quarter + 1]);
        if (hit) {
            out[0] = x + stepX[quarter + 1];
            out[1] = y + stepY[quarter + 1];
            return hit;
        }
    }
    return 0;
}

/* The strings of kBackgroundFiles (map_draw.c), which points to them from last to
   first. The original has them at this place. */
const char kBackgroundPictureNames[4][12] = {
    "\\BGP3.TIM;1",
    "\\BGP2.TIM;1",
    "\\BGP1.TIM;1",
    "\\BGP0.TIM;1",
};

/* Defined here: reached through $gp. const: the compiler keeps the loaded value
   across the call of MapTestPoint. */
const short kDiagonalStepX[4];
const short kDiagonalStepY[4];

#define ABS(x) ((x) >= 0 ? (x) : -(x))

/* step = direction (-1 or 1) that moves a node out of the tile that it is in: back
   to where it came from, or against the movement of the tile if it did not move */
#define PUSH_DIRECTION(step, node, hit) \
    step = (node)->y - gTileAttrMoveY[TILE_HIT_ATTR(hit)] - (node)->prevY; \
    if (step != 0) { \
        step = step >= 0 ? -1 : 1; \
    } else { \
        step = gTileAttrMoveY[TILE_HIT_ATTR(hit)] >= 0 ? -1 : 1; \
    }

/* the side that a node keeps for RopeFindCorner */
#define SIDE_MASK (ROPE_NODE_SIDE_KNOWN | ROPE_NODE_SIDE_VALUE)

/* state of the line: ROPE_OUT = drawn in, | ROPE_FLYING, | ROPE_HOOKED */
#define ROPE_PHASE_MASK (ROPE_OUT | ROPE_HOOKED | ROPE_FLYING)

/* directions of ROPE_DIR_MASK; odd: diagonal */
#define HOOK_RIGHT 0
#define HOOK_DOWN 2
#define HOOK_LEFT 4
#define HOOK_UP 6

/* angle of the lure in the flags of node 0; steps of 4 */
#define LURE_ANGLE_MASK 0xFC
#define LURE_ANGLE_STEP 4
#define LURE_TURN_MAX 12 /* per frame */

/* flags of the lure node that a new angle does not change */
#define LURE_KEEP_MASK 0x5F00 /* ~(ROPE_NODE_WRAPPED | ROPE_NODE_SIDE | ROPE_NODE_ANGLE_MASK) */

/* Moves the anchored parts of the line. First the hooked lure (node 0) and then
   every wrapped node goes with its tile and is pushed out of tiles; the hook lets go
   and a node is removed when the tile is gone. Then the lure turns: while the line is
   drawn in it takes the given angle (0x400 = full turn; 0x8000: the next free angle),
   otherwise it turns towards node 2 by at most 12 / 0x100 of a turn, or further if
   it is in a tile. Returns 0, 1 when stuck, -1 when the step budget is used up.
   push, tries and k have a second use without connection to the first one: the code
   does not match with variables of their own. */
int RopeUpdateAnchors(Player *player, short angle) {
    RopeNode *nodes;
    short hitPos[4];
    int newAngle;
    short hit;
    short push;  /* movement of a node in y, also a shift index */
    short k;     /* counter, also the new angle of the lure and other values */
    short tries; /* tries left, also the index of the last bend */
    short x0, y0, x1, y1, x2, y2;
    short dx, dy;
    short turn;  /* wanted change of the angle, subtracted */
    short limit; /* what is left of LURE_TURN_MAX */
    short lureAngle;
    short step;
    short lureHit;
    short lureFlags; /* new flags for node 0 besides the angle */
    u16 oldFlags;

    nodes = player->ropeNodes;
    player->ropeState &= ~ROPE_ANCHOR_MOVED;
    /* the hook in a wall; one on an object is moved by the object */
    if (player->hookTarget == 0) {
        if ((player->ropeState & ROPE_PHASE_MASK) >= (ROPE_OUT | ROPE_HOOKED)
            || ((player->ropeState & ROPE_PHASE_MASK) == ROPE_OUT && (angle & 0x8000))) {
            hit = nodes->tileAttr;
            if (hit != 0) {
                push = gTileAttrMoveY[TILE_HIT_ATTR(hit)];
                if (MapTestPoint(nodes->contactX, nodes->contactY + push)) {
                    player->ropeState |= ROPE_ANCHOR_MOVED;
                    nodes->y += push;
                    nodes->contactY += push;
                    nodes->flags |= ROPE_NODE_MOVED;
                }
            }
            hit = MapTestPoint(nodes->x, nodes->y);
            if (hit) {
                /* the hook end is in a tile */
                PUSH_DIRECTION(push, nodes, hit);
                tries = 8;
                do {
                    nodes->y += push;
                    nodes->contactY += push;
                    if (!MapTestPoint(nodes->x, nodes->y)) {
                        break;
                    }
                } while (--tries);
                if (tries == 0) {
                    return 1;
                }
                hit = MapTestPoint(nodes->contactX, nodes->contactY);
                if (hit == 0) {
                    int state;

                    nodes->contactX = nodes->x;
                    nodes->contactY = nodes->y - push;
                    state = player->ropeState & (u16)~ROPE_DIR_MASK;
                    if (push >= 0) {
                        player->ropeState = state | HOOK_UP;
                    } else {
                        player->ropeState = state | HOOK_DOWN;
                    }
                }
                goto set_attr;
            }
            hit = MapTestPoint(nodes->contactX, nodes->contactY);
            if (hit) {
                goto set_attr;
            }
            hit = MapTestPoint(nodes->contactX, nodes->contactY + 1);
            if (hit) {
                if (MapTestPoint(nodes->x, nodes->y + 1)) {
                    goto let_go;
                }
                nodes->tileAttr = hit;
                nodes->y += 1;
                nodes->contactY += 1;
                goto follow_belt;
            }
            hit = MapTestPoint(nodes->contactX, nodes->contactY - 1);
            if (hit) {
                if (MapTestPoint(nodes->x, nodes->y - 1)) {
                    goto let_go;
                }
                nodes->tileAttr = hit;
                nodes->y -= 1;
                nodes->contactY -= 1;
                goto follow_belt;
            }
            /* no solid pixel within 1 pixel: look where the tile can have moved to */
            push = gTileAttrMoveY[nodes->tileAttr];
            if (push == 0) {
                goto let_go;
            }
            hit = MapTestPoint(nodes->contactX, nodes->contactY + push * 2);
            if (hit && !MapTestPoint(nodes->x, nodes->y + push * 2)) {
                nodes->tileAttr = hit;
                nodes->y += push * 2;
                nodes->contactY += push * 2;
                goto follow_belt;
            }
            hit = MapTestPoint(nodes->x, nodes->y + push * 2);
            if (hit && !MapTestPoint(nodes->x, nodes->y + push)) {
                int state;

                nodes->y += push;
                nodes->contactX = nodes->x;
                nodes->contactY = nodes->y + push;
                state = player->ropeState & 0xFF00;
                if (push >= 0) {
                    player->ropeState = state | HOOK_DOWN;
                } else {
                    player->ropeState = state | HOOK_UP;
                }
                goto set_attr;
            }
        let_go:
            player->ropeState &= ~(ROPE_HOOKED | ROPE_FLYING);
            angle = (u8)nodes->flags << 2;
            goto follow_belt;
        set_attr:
            nodes->tileAttr = hit;
        follow_belt:
            if (gTileAttrMoveX[nodes->tileAttr] != 0) {
                u16 state = player->ropeState;

                if (state & 1) {
                    if (MapTestPoint(nodes->x + kDiagonalStepX[(state & 6) >> 1],
                            nodes->y + kDiagonalStepY[(state & 6) >> 1])) {
                        nodes->contactX = nodes->x + kDiagonalStepX[(state & 6) >> 1];
                        nodes->contactY = nodes->y + kDiagonalStepY[(state & 6) >> 1];
                    } else {
                        nodes->x += kDiagonalStepX[(state & 6) >> 1];
                        nodes->y += kDiagonalStepY[(state & 6) >> 1];
                    }
                } else {
                    /* the hook goes along the belt: x0, y0 = its new contact point; dx, dy = into the tile */
                    k = gTileAttrMoveX[nodes->tileAttr];
                    switch (state & 6) {
                    case HOOK_RIGHT:
                    default:
                        dx = 1;
                        dy = 0;
                        x0 = nodes->contactX;
                        y0 = nodes->contactY - k;
                        break;
                    case HOOK_DOWN:
                        dx = 0;
                        dy = 1;
                        x0 = nodes->contactX + k;
                        y0 = nodes->contactY;
                        break;
                    case HOOK_LEFT:
                        dx = -1;
                        dy = 0;
                        x0 = nodes->contactX;
                        y0 = nodes->contactY + k;
                        break;
                    case HOOK_UP:
                        dx = 0;
                        dy = -1;
                        x0 = nodes->contactX - k;
                        y0 = nodes->contactY;
                        break;
                    }
                    if ((u16)x0 < (u16)gMapPixelWidth) {
                        if ((u16)y0 >= (u16)gMapPixelHeight) {
                            player->ropeState = (player->ropeState & ~(ROPE_HOOKED | ROPE_FLYING)) | ROPE_NO_REHOOK;
                            angle = (u8)nodes->flags << 2;
                        } else if (MapTestPoint(x0, y0)) {
                            /* go back out of the tile, at most 2 pixels; deeper it is the next side of a belt */
                            x1 = x0 - dx;
                            y1 = y0 - dy;
                            if (MapTestPoint(x1, y1)) {
                                x2 = x1 - dx;
                                y2 = y1 - dy;
                                k = MapTestPoint(x2, y2);
                                if (k) {
                                    if (gTileAttrBeltSpeed[TILE_HIT_ATTR(k)] != 0 &&
                                        (gTileAttrBeltSpeed[TILE_HIT_ATTR(k)]
                                            ^ gTileAttrBeltSpeed[nodes->tileAttr]) >= 0) {
                                        nodes->contactX = x1;
                                        nodes->contactY = y1;
                                        nodes->flags ^= ROPE_NODE_BESIDE;
                                    }
                                } else {
                                    nodes->x = x2;
                                    nodes->y = y2;
                                    nodes->contactX = x1;
                                    nodes->contactY = y1;
                                }
                            } else {
                                nodes->x = x1;
                                nodes->y = y1;
                                nodes->contactX = x0;
                                nodes->contactY = y0;
                            }
                        } else {
                            /* no belt here any more: around its end */
                            x2 = x0 + dx;
                            y2 = y0 + dy;
                            if (MapTestPoint(x2, y2)) {
                                nodes->x = x0;
                                nodes->y = y0;
                                nodes->contactX = x2;
                                nodes->contactY = y2;
                            } else {
                                nodes->x = x0;
                                nodes->y = y0;
                                nodes->flags ^= ROPE_NODE_BESIDE;
                            }
                        }
                    }
                }
                /* direction of the hook from its place beside the contact point: 0 right, 1 down, 2 left, 3 up */
                k = (nodes->contactY - nodes->y) & 3;
                if (k == 0) {
                    k = (nodes->contactX - nodes->x) & 2;
                }
                nodes->tileAttr = MapTestPoint(nodes->contactX, nodes->contactY);
                player->ropeState = (player->ropeState & (u16)~ROPE_DIR_MASK) | (k << 1) | ROPE_ANCHOR_MOVED;
                if (nodes->x != nodes->prevX || nodes->y != nodes->prevY) {
                    nodes->flags |= ROPE_NODE_MOVED;
                }
            }
        }
    }

    /* the wrapped nodes, from the player to the lure; a pair is moved and removed together */
    for (k = player->ropeNodeCount; k > 0; k--) {
        if (!(nodes[k].flags & ROPE_NODE_WRAPPED)) {
            continue;
        }
        if (IS_PAIR(&nodes[k - 1])) {
            k--;
            push = gTileAttrMoveY[nodes[k].tileAttr];
            if (push != 0
                && (((nodes[k].y - nodes[k].contactY) + (nodes[k + 1].y - nodes[k + 1].contactY)) ^ push) & 0x8000) {
                nodes[k].y += push;
                nodes[k + 1].y += push;
                nodes[k + 1].contactY = nodes[k].contactY += push;
                nodes[k].flags |= ROPE_NODE_MOVED;
                nodes[k + 1].flags |= ROPE_NODE_MOVED;
            }
            hit = MapTestPoint(nodes[k].x, nodes[k].y);
            if (hit || (hit = MapTestPoint(nodes[k + 1].x, nodes[k + 1].y))) {
                PUSH_DIRECTION(push, &nodes[k], hit);
                do {
                    nodes[k].y += push;
                    nodes[k + 1].y += push;
                    nodes[k + 1].contactY = nodes[k].contactY += push;
                    nodes[k].flags |= ROPE_NODE_MOVED;
                    nodes[k + 1].flags |= ROPE_NODE_MOVED;
                    if ((gRopeStepBudget_abs -= 4) <= 0) {
                        return -1;
                    }
                } while (MapTestPoint(nodes[k].x, nodes[k].y) || MapTestPoint(nodes[k + 1].x, nodes[k + 1].y));
            }
            hit = MapTestPoint(nodes[k].contactX, nodes[k].contactY);
            if (hit == 0) {
                /* the corner is gone */
                tries = player->ropeNodeCount -= 2;
                nodes[k].x = nodes[k + 2].x;
                nodes[k].y = nodes[k + 2].y;
                nodes[k].prevX = nodes[k + 1].prevX;
                nodes[k].prevY = nodes[k + 1].prevY;
                nodes[k].flags = (nodes[k + 2].flags & (u16)~SIDE_MASK)
                    | ((nodes[k].flags & ROPE_NODE_SIDE) ? SIDE_MASK : ROPE_NODE_SIDE_KNOWN);
                nodes[k].tileAttr = nodes[k + 2].tileAttr;
                nodes[k].length = nodes[k + 2].length;
                nodes[k].contactX = nodes[k + 2].contactX;
                nodes[k].contactY = nodes[k + 2].contactY;
                for (push = k + 1; push <= tries + 1; push++) {
                    nodes[push] = nodes[push + 2];
                }
            } else {
                nodes[k].tileAttr = nodes[k + 1].tileAttr = hit;
            }
        } else {
            push = gTileAttrMoveY[nodes[k].tileAttr];
            if (push != 0
                && (nodes[k].y == nodes[k].contactY || ((nodes[k].y - nodes[k].contactY) ^ push) & 0x8000)) {
                nodes[k].y += push;
                nodes[k].contactY += push;
                nodes[k].flags |= ROPE_NODE_MOVED;
            }
            hit = MapTestPoint(nodes[k].x, nodes[k].y);
            if (hit) {
                PUSH_DIRECTION(push, &nodes[k], hit);
                do {
                    nodes[k].y += push;
                    nodes[k].contactY += push;
                    nodes[k].flags |= ROPE_NODE_MOVED;
                    if ((gRopeStepBudget_abs -= 4) <= 0) {
                        return -1;
                    }
                } while (MapTestPoint(nodes[k].x, nodes[k].y));
            }
            hit = MapTestPoint(nodes[k].contactX, nodes[k].contactY);
            if (hit == 0) {
                tries = player->ropeNodeCount -= 1;
                nodes[k].x = nodes[k + 1].x;
                nodes[k].y = nodes[k + 1].y;
                nodes[k].prevX = nodes[k + 1].prevX;
                nodes[k].prevY = nodes[k + 1].prevY;
                nodes[k].flags = (nodes[k + 1].flags & (u16)~SIDE_MASK)
                    | ((nodes[k].flags & ROPE_NODE_SIDE) ? SIDE_MASK : ROPE_NODE_SIDE_KNOWN);
                nodes[k].tileAttr = nodes[k + 1].tileAttr;
                nodes[k].length = nodes[k + 1].length;
                nodes[k].contactX = nodes[k + 1].contactX;
                nodes[k].contactY = nodes[k + 1].contactY;
                for (push = k + 1; push <= tries + 1; push++) {
                    nodes[push] = nodes[push + 1];
                }
            } else {
                nodes[k].tileAttr = hit;
            }
        }
    }

    if ((player->ropeState & ROPE_PHASE_MASK) == ROPE_OUT) {
        if (angle & 0x8000) {
            /* free angle next to the last one: 0, -4, 4, -8, 8 ... */
            k = 0;
            do {
                if (!RopeProbeLure((u16 *)nodes, nodes->flags + k, hitPos)) {
                    break;
                }
                if (k >= 0) {
                    k = -k - LURE_ANGLE_STEP;
                } else {
                    k = -k;
                }
            } while (k != 0x80);
            if (k != 0x80) {
                lureAngle = nodes->flags + k;
                newAngle = lureAngle & LURE_ANGLE_MASK;
                nodes->flags = newAngle | (nodes->flags & LURE_KEEP_MASK);
                nodes[1].x = nodes->x + kLureOffsets[newAngle >> 2][0];
                nodes[1].y = nodes->y + kLureOffsets[newAngle >> 2][1];
                nodes[1].flags |= ROPE_NODE_MOVED;
                return 0;
            }
            angle = (u8)nodes->flags << 2;
            if (angle & 0x8000) { /* never true: at most 0x3FC */
                goto stuck;
            }
        }
        x0 = nodes[1].x;
        y0 = nodes[1].y;
        if (MapTestPoint(x0, y0)) {
            /* the line end is in a tile: move it at a right angle to the line, towards its last place */
            if (RopeSegmentSide(&nodes[1], x0, y0)) {
                dx = nodes[1].prevY - nodes[2].prevY;
                dy = nodes[2].prevX - nodes[1].prevX;
            } else {
                dx = nodes[2].prevY - nodes[1].prevY;
                dy = nodes[1].prevX - nodes[2].prevX;
            }
            if (ABS(dx) >= ABS(dy)) {
                dx = dx >= 0 ? 1 : -1;
                dy = 0;
            } else {
                dx = 0;
                dy = dy >= 0 ? 1 : -1;
            }
            for (k = 0; k < 16; k++) {
                x1 = x0 += dx;
                y1 = y0 += dy;
                if (!MapTestPoint(x1, y1)) {
                    break;
                }
            }
            if (k >= 16) {
                return 1;
            }
            nodes[1].x = x1;
            nodes[1].y = y1;
        }
        k = ((angle + 8) >> 2) & LURE_ANGLE_MASK;
        oldFlags = nodes->flags;
        /* no effect: the low byte of difference is 0 to -3 here, so the inner condition is never true */
        if ((oldFlags & LURE_ANGLE_MASK) == k) {
            short difference = k - oldFlags;

            if (((difference + 0x20) & LURE_ANGLE_MASK) > 0x40) {
                k = ((difference & 0x80) ? oldFlags + 0x20 : oldFlags - 0x20) & LURE_ANGLE_MASK;
            }
        }
        /* the line end pulls the lure */
        nodes->flags = k | (nodes->flags & LURE_KEEP_MASK);
        nodes->x = nodes[1].x - kLureOffsets[k >> 2][0];
        nodes->y = nodes[1].y - kLureOffsets[k >> 2][1];
        return 0;
    }

    /* MathAtan2 is not declared here: its real type (short) does not match. 0xF8: its angle 0 is up, that of the
       lure is right; rounded to steps of 4 */
    newAngle = MathAtan2(nodes[2].x - nodes->x, nodes[2].y - nodes->y);
    lureFlags = 0;
    lureAngle = nodes->flags & LURE_ANGLE_MASK;
    turn = lureAngle - (((newAngle - 0xF8) >> 2) & LURE_ANGLE_MASK);
    if (turn & 0x80) {
        limit = -turn & LURE_ANGLE_MASK;
    } else {
        limit = turn & LURE_ANGLE_MASK;
    }
    if (limit > LURE_TURN_MAX) {
        limit = LURE_TURN_MAX;
        turn = (turn & 0x80) ? -LURE_TURN_MAX : LURE_TURN_MAX;
    }
    lureHit = RopeProbeLure((u16 *)nodes, lureAngle, hitPos);
    if (lureHit) {
        /* the lure is in a tile: turn it out, away from the side that is hit */
        short tileMove, move;

        step = RopeSegmentSideInline(nodes, hitPos[0], hitPos[1]) < 0 ? -LURE_ANGLE_STEP : LURE_ANGLE_STEP;
        if ((step ^ turn) & 0x8000) {
            limit = 0;
        }
        tileMove = (u16)lureHit == (u16)TILE_HIT_OUTSIDE ? 0 : gTileAttrMoveY[TILE_HIT_ATTR(lureHit)];
        for (;;) {
            limit -= LURE_ANGLE_STEP;
            lureAngle -= step;
            k = RopeProbeLure((u16 *)nodes, lureAngle, hitPos);
            if (k == 0) {
                break;
            }
            move = k == TILE_HIT_OUTSIDE ? 0 : gTileAttrMoveY[TILE_HIT_ATTR(k)];
            /* a full turn without a free angle, or between tiles that move differently */
            if (limit < -0x100 || move != tileMove) {
                player->ropeState = (player->ropeState & ~(ROPE_HOOKED | ROPE_FLYING)) | ROPE_BREAK_WANTED;
                return 1;
            }
        }
        lureFlags = step >= 0 ? ROPE_NODE_WRAPPED | ROPE_NODE_SIDE : ROPE_NODE_WRAPPED;
    }
    if (limit > 0) {
        lureAngle -= turn;
        if (RopeProbeLure((u16 *)nodes, lureAngle, NULL)) {
            /* back until it is free */
            turn = (turn & 0x80) ? -LURE_ANGLE_STEP : LURE_ANGLE_STEP;
            for (k = 0; k < 0x100 / LURE_ANGLE_STEP; k++) {
                lureAngle += turn;
                if (!RopeProbeLure((u16 *)nodes, lureAngle, NULL)) {
                    break;
                }
            }
            if (k == 0x100 / LURE_ANGLE_STEP) {
                goto stuck;
            }
            lureFlags = turn >= 0 ? ROPE_NODE_WRAPPED | ROPE_NODE_SIDE : ROPE_NODE_WRAPPED;
        }
    }
    newAngle = lureAngle & LURE_ANGLE_MASK;
    nodes->flags = lureFlags | (newAngle | (nodes->flags & LURE_KEEP_MASK));
    nodes[1].x = nodes->x + kLureOffsets[newAngle >> 2][0];
    nodes[1].y = nodes->y + kLureOffsets[newAngle >> 2][1];
    nodes[1].flags |= ROPE_NODE_MOVED;
    return 0;
stuck:
    return 1;
}

/* The same as RopeSegmentSide; not called. */
int RopeSegmentSideUnused(RopeNode *node, int x, int y) {
    short testY;
    short pointX;
    short pointY;
    short tile;
    int a;
    int b;
    int side;

    pointX = x;
    pointY = y;
    testY = y;
    if ((u16)pointY >= (u16)gMapPixelHeight) {
        if (pointY < 0) {
            testY = 0;
        } else {
            testY = gMapPixelHeight - 1;
        }
    }
    tile = gMapWidth * (testY >> 3) + ((short)x >> 3);
    if (gMapShapes[tile]) {
        pointY -= gTileAttrMoveY[gMapAttrs[tile]];
    }
    a = (pointY - node->prevY) * (node[1].prevX - node->prevX);
    b = (pointX - node->prevX) * (node[1].prevY - node->prevY);
    side = 0;
    if (a - b < 0) {
        side = -1;
    }
    return side;
}

/* Defined here: reached through $gp */
short gMapHeight;
u8 *gMapShapesBuffer;
u8 *gMapAttrsBuffer;
u8 *gMapShapesBelow;
u8 *gMapShapesAbove;

/* Walks along the line from (x0, y0) to (x1, y1) pixel by pixel (Bresenham) through
   the tile shapes; above and below the map the border row counts. Returns 1 at the
   first solid pixel, with its position in out[0] and out[1] and shape << 8 |
   attribute in out[2]. Returns 0 if there is none or an end is beside the map. */
short MapTraceLine(short x0, short y0, short x1, short y1, short *out) {
    short bitX, bitY; /* pixel in the tile */
    short tileX, tileY;
    short stepX, stepY;
    short dx, dy; /* dx is also the counter of the pixels */
    short stride; /* to the tile in the next row in the direction of the line */
    short error;
    short major, minor;
    int mask;
    short tileChanged;
    u8 *tile;
    u8 *column;

    if ((u16)x0 >= (u16)gMapPixelWidth || (u16)x1 >= (u16)gMapPixelWidth) {
        return 0;
    }
    tileX = x0 >> 3;
    tileY = y0 >> 3;
    bitX = x0 & 7;
    bitY = y0 & 7;
    if ((u16)tileY >= (u16)gMapHeight) {
        if (tileY < 0) {
            tile = gMapShapesAbove + tileX;
        } else {
            tile = gMapShapesBelow + tileX;
        }
    } else {
        tile = gMapShapes + tileY * gMapWidth + tileX;
    }
    if (x0 <= x1) {
        stepX = 1;
        dx = x1 - x0;
    } else {
        stepX = -1;
        dx = x0 - x1;
    }
    if (y0 <= y1) {
        stepY = 1;
        stride = gMapWidth;
        dy = y1 - y0;
    } else {
        stepY = -1;
        dy = y0 - y1;
        stride = -gMapWidth;
    }
    if (dx > dy) {
        minor = dy;
        major = dx;
        error = major / 2;
        mask = 1 << bitY;
        tileChanged = 0;
        column = &kTileColumnMasks[*tile][bitX];
        for (dx = major + 1; dx != 0; dx--) {
            if (*column & mask) {
                out[0] = bitX + tileX * 8;
                out[1] = bitY + tileY * 8;
                out[2] = tile[gMapAttrsBuffer - gMapShapesBuffer] | (*tile << 8);
                return 1;
            }
            error -= minor;
            if (error < 0) {
                error += major;
                bitY += stepY;
                if ((u16)bitY >= 8) {
                    bitY &= 7;
                    tileY += stepY;
                    tile += stride;
                    if ((u16)tileY >= (u16)gMapHeight) {
                        if (tileY < 0) {
                            tile = gMapShapesAbove + tileX;
                        } else {
                            tile = gMapShapesBelow + tileX;
                        }
                    }
                    tileChanged = 1;
                }
                mask = 1 << bitY;
            }
            bitX += stepX;
            if ((u16)bitX >= 8) {
                bitX &= 7;
                tileX += stepX;
                tile += stepX;
                tileChanged = 1;
            } else {
                column += stepX;
            }
            if (tileChanged) {
                tileChanged = 0;
                column = &kTileColumnMasks[*tile][bitX];
            }
        }
        return 0;
    } else {
        minor = dx;
        major = dy;
        error = major / 2;
        mask = 1 << bitY;
        tileChanged = 0;
        column = &kTileColumnMasks[*tile][bitX];
        for (dx = major + 1; dx != 0; dx--) {
            if (*column & mask) {
                out[0] = bitX + tileX * 8;
                out[1] = bitY + tileY * 8;
                out[2] = tile[gMapAttrsBuffer - gMapShapesBuffer] | (*tile << 8);
                return 1;
            }
            error -= minor;
            if (error < 0) {
                error += major;
                bitX += stepX;
                if ((u16)bitX >= 8) {
                    bitX &= 7;
                    tileX += stepX;
                    tile += stepX;
                    tileChanged = 1;
                } else {
                    column += stepX;
                }
            }
            bitY += stepY;
            if ((u16)bitY >= 8) {
                bitY &= 7;
                tileY += stepY;
                tile += stride;
                if ((u16)tileY >= (u16)gMapHeight) {
                    if (tileY < 0) {
                        tile = gMapShapesAbove + tileX;
                    } else {
                        tile = gMapShapesBelow + tileX;
                    }
                }
                tileChanged = 1;
            }
            mask = 1 << bitY;
            if (tileChanged) {
                tileChanged = 0;
                column = &kTileColumnMasks[*tile][bitX];
            }
        }
    }
    return 0;
}
