/* Drawing of the map: background picture, the two tile layers, the polygons
   with depth, and the camera. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/map.h"
#include "game/player.h"

/* Defined here: reached through $gp */
short gMapPixelWidth;
short gMapPixelHeight;

short gDrawBufferIndex;

short gMapBackHeight;
short gMapFrontHeight;
short gMapBackWidth;
short gMapFrontWidth;
short gCameraX;
short gCameraY;
short gCameraRatioX;
short gCameraRatioY;

/* Clears both tile layers and the saved camera place and prepares the tables of
   the palettes and draw modes. Both loops leave out entry 255.
   Draw mode: bit 0 = y of the texture page, bits 1-5 = x / 64 from 0x200 on,
   bits 6-7 = color depth: 0 and 1: 4 bits, 2: 8 bits, 3: 16 bits. */
void MapDrawInit(void) {
    short i;
    short depth;

    gCameraRatioY = 0;
    gCameraRatioX = 0;
    for (i = 0; i < MAP_FRONT_CELL_MAX; i++) {
        gMapFrontCells[i].drawMode = 0;
    }
    for (i = 0; i < MAP_BACK_CELL_MAX; i++) {
        gMapBackCells[i].drawMode = 0;
    }
    for (i = 0; i < 0xFF; i++) {
        gMapCluts[i] = GetClut((i & 0xF) << 4, (i & 0xF0) / 16 + MAP_CLUT_Y);
    }
    for (i = 0; i < 0xFF; i++) {
        depth = ((i >> 6) & 3) - 1;
        if (depth < 0) {
            depth = 0;
        }
        SetDrawMode(&gMapDrawModes[i], 0, 0, GetTPage(depth, 0, ((i & 0x3E) << 5) + 0x200, (i & 1) << 8), 0);
    }
}

/* Loads background picture `area` (8-bit TIM, 320x224) into VRAM and prepares
   the sprites that draw it. A negative area only prepares the sprites. */
void BackgroundLoad(short area) {
    RECT rect;
    int *tim;
    u8 *pixels;
    u8 *row;
    short i;
    SPRT *right;

    if (area >= 0) {
        tim = FileLoad(kBackgroundFiles[area], NULL);
        setRECT(&rect, 0, BACKGROUND_CLUT_Y, 256, 1);
        LoadImage(&rect, tim + 5);
        pixels = (u8 *)(tim + 5);
        if (tim[1] & 8) { /* there is a palette block: the pixels are behind it */
            pixels = (u8 *)((tim[2] / 4) * 4 + (int)tim + 0x14);
        }
        for (i = 0; i < SCREEN_HEIGHT; i++) {
            row = pixels + i * BACKGROUND_WIDTH;
            setRECT(&rect, BACKGROUND_VRAM_X, i, 256 / 2, 1);
            LoadImage(&rect, row);
            setRECT(&rect, BACKGROUND_VRAM_X, i + 0x100, (BACKGROUND_WIDTH - 256) / 2, 1);
            LoadImage(&rect, row + 256);
        }
        DrawSync(0);
        FileRelease(tim);
    }
    for (i = 0; i < 2; i++) {
        SetDrawMode(&gBackgroundLeftModes[i], 0, 0, GetTPage(1, 0, BACKGROUND_VRAM_X, 0), 0);
        setSprt(&gBackgroundLeftSprites[i]);
        SetShadeTex(&gBackgroundLeftSprites[i], 1);
        SetSemiTrans(&gBackgroundLeftSprites[i], 0);
        setUV0(&gBackgroundLeftSprites[i], 0, 0);
        setWH(&gBackgroundLeftSprites[i], 256, SCREEN_HEIGHT);
        setXY0(&gBackgroundLeftSprites[i], 0, 0);
        gBackgroundLeftSprites[i].clut = GetClut(0, BACKGROUND_CLUT_Y);
        SetDrawMode(&gBackgroundRightModes[i], 0, 0, GetTPage(1, 0, BACKGROUND_VRAM_X, 0x100), 0);
        right = &gBackgroundRightSprites[i];
        setSprt(right);
        SetShadeTex(right, 1);
        SetSemiTrans(right, 0);
        setUV0(right, 0, 0);
        setWH(right, BACKGROUND_WIDTH - 256, SCREEN_HEIGHT);
        setXY0(right, 256, 0);
        right->clut = GetClut(0, BACKGROUND_CLUT_Y);
    }
}

/* Copies the two tile layers and the polygon list out of an unpacked map file
   (map.h) and puts the camera at the place, relative to the scroll range,
   where the last stage ended. */
void MapLoadLayers(short *map) {
    short i;
    MapCell *cell;
    short *src;
    int range;
    u16 width, height;
    short *dest;

    width = map[1];
    height = map[2];
    gMapFrontWidth = width;
    gMapFrontHeight = height;
    gMapBackWidth = width + 4;
    gMapBackHeight = height + 2;
    cell = (MapCell *)(map + (map[0] + 1));
    for (i = 0; i < gMapFrontWidth * gMapFrontHeight; i++) {
        gMapFrontCells[i] = *cell++;
    }
    for (i = 0; i < gMapBackWidth * gMapBackHeight; i++) {
        gMapBackCells[i] = *cell++;
    }
    range = (gMapFrontWidth << 4) - SCREEN_WIDTH;
    gCameraX = (range * gCameraRatioX) / 4096;
    if (range < gCameraX) {
        gCameraX = range;
    }
    if (gCameraX < 0) {
        gCameraX = 0;
    }
    range = (gMapFrontHeight << 4) - SCREEN_HEIGHT;
    gCameraY = (range * gCameraRatioY) / 4096;
    if (range < gCameraY) {
        gCameraY = range;
    }
    if (gCameraY < 0) {
        gCameraX = 0; /* bug of the original: gCameraY is meant */
    }
    if (map[3] >= MAP_POLY_LIST_MAX) {
        FatalError();
    }
    /* the list follows the cells and the two collision layers (each 4 bytes for a front cell) */
    src = (short *)((MapCell *)(map + (map[0] + 1)) + map[1] * map[2] + (map[1] + 4) * (map[2] + 2))
        + map[1] * map[2] * 4;
    dest = gMapPolys;
    for (i = 0; i < map[3]; i++) {
        *dest++ = *src++;
    }
    *dest = MAP_POLY_END;
}

/* Scrolls towards the player when he leaves the window (0x80-0xC0, 0x60-0x80) on
   the screen, at most 7 pixels in x and 6 in y, but not past the map edges. */
void CameraFollowPlayer(void) {
    short pos;
    short step;

    pos = gPlayer.pixelX - gCameraX;
    step = pos - 0x80;
    if ((u16)step > 0x40) {
        if (step >= 0) {
            step = pos - 0xC0;
            if (step > 7) {
                step = 7;
            }
        } else if (step < -7) {
            step = -7;
        }
        gCameraX += step;
        if (gCameraX < 0) {
            gCameraX = 0;
        }
        if (gCameraX > gMapPixelWidth - SCREEN_WIDTH) {
            gCameraX = gMapPixelWidth - SCREEN_WIDTH;
        }
    }
    pos = gPlayer.pixelY - gCameraY;
    step = pos - 0x60;
    if ((u16)step > 0x20) {
        if (step >= 0) {
            step = pos - 0x80;
            if (step > 6) {
                step = 6;
            }
        } else if (step < -6) {
            step = -6;
        }
        gCameraY += step;
        if (gCameraY < 0) {
            gCameraY = 0;
        }
        if (gCameraY > gMapPixelHeight - SCREEN_HEIGHT) {
            gCameraY = gMapPixelHeight - SCREEN_HEIGHT;
        }
    }
}

/* Tag of a packet with `words` words behind the tag, followed by the packet at
   prev (an address from 0x80000000 on). The length is one too large: the GPU also
   gets the word behind the packet, which is the next tag or the -1 at the end. */
#ifdef DREAMCAST /* other addresses */
#define PACKET_TAG(prev, words) (((prev) & 0xFFFFFF) | (words) << 24)
#else
#define PACKET_TAG(prev, words) ((prev) ^ (0x80000000 | ((words) + 1) << 24))
#endif

/* appends a draw mode packet in front of the chain */
#define ADD_DRAW_MODE(index) \
    *(DR_MODE *)buffer = gMapDrawModes[index]; \
    ((DR_MODE *)buffer)->tag = PACKET_TAG(prev, 2); \
    prev = (u32)buffer; \
    buffer = (DR_MODE *)buffer + 1

/* Builds the packets of the visible front cells in buffer: SPRT_16 and a draw
   mode for each change of the texture page. x, y: upper left corner of the
   screen in the layer. Every packet links to the one before it, so the draw
   mode of a group stands behind its sprites. Returns the last packet, the first
   one for the GPU; the chain ends at the start of buffer. */
void *MapBuildFrontTiles(short x, short y, MapCell *cells, void *buffer) {
    SPRT_16 sprite;
    u32 prev;
    u8 mode; /* index of the draw mode of the sprites added last, 0 = none yet */
    short cellY, row, rows, leftX, firstColumn;
    short cellX, column, columns;
    MapCell *line;
    MapCell *cell;

    SetSprt16(&sprite);
    SetShadeTex(&sprite, 1);
    SetSemiTrans(&sprite, 0);
    prev = 0x80FFFFFF;
    mode = 0;
    cellY = -(y & 0xF);
    row = y >> 4;
    rows = 0;
    leftX = -(x & 0xF);
    firstColumn = x >> 4;
    do {
        cellX = leftX;
        column = firstColumn;
        columns = 0;
        sprite.y0 = cellY;
        line = &cells[row * gMapFrontWidth];
        do {
            cell = &line[column];
            if (cell->drawMode) {
                sprite.x0 = cellX;
                *(u_short *)&sprite.u0 = cell->uv;
                sprite.clut = gMapCluts[cell->clut];
                if (mode != cell->drawMode) {
                    if (mode) {
                        ADD_DRAW_MODE(mode);
                    }
                    mode = cell->drawMode;
                }
                sprite.tag = PACKET_TAG(prev, 3);
                prev = (u32)buffer;
                *(SPRT_16 *)buffer = sprite;
                buffer = (SPRT_16 *)buffer + 1;
            }
            column++;
            cellX += MAP_FRONT_CELL_SIZE;
            columns++;
        } while (columns < SCREEN_WIDTH / MAP_FRONT_CELL_SIZE + 1);
        row++;
        if (row >= gMapFrontHeight) {
            break;
        }
        rows++;
        cellY += MAP_FRONT_CELL_SIZE;
    } while (rows < SCREEN_HEIGHT / MAP_FRONT_CELL_SIZE + 1);
    if (mode == 0) { /* no cell visible: the chain still gets two packets */
        ADD_DRAW_MODE(0);
    }
    *(DR_MODE *)buffer = gMapDrawModes[mode];
    ((DR_MODE *)buffer)->tag = PACKET_TAG(prev, 2);
    ((u32 *)buffer)[3] = -1; /* behind the last packet */
    return buffer;
}

/* The same for the back cells: SPRT of 14x14 pixels, the cells are drawn at 14/16
   of their size. */
void *MapBuildBackTiles(short x, short y, MapCell *cells, void *buffer) {
    SPRT sprite;
    u32 prev;
    u8 mode; /* index of the draw mode of the sprites added last, 0 = none yet */
    short cellY, row, rows, leftX, firstColumn;
    short cellX, column, columns;
    MapCell *line;
    MapCell *cell;

    SetSprt(&sprite);
    SetShadeTex(&sprite, 1);
    SetSemiTrans(&sprite, 0);
    prev = 0x80FFFFFF;
    mode = 0;
    rows = 0;
    sprite.w = MAP_BACK_CELL_SIZE;
    sprite.h = MAP_BACK_CELL_SIZE;
    leftX = -(x % MAP_BACK_CELL_SIZE);
    firstColumn = x / MAP_BACK_CELL_SIZE;
    cellY = -(y % MAP_BACK_CELL_SIZE);
    row = y / MAP_BACK_CELL_SIZE;
    do {
        cellX = leftX;
        column = firstColumn;
        columns = 0;
        sprite.y0 = cellY;
        line = &cells[row * gMapBackWidth];
        do {
            cell = &line[column];
            if (cell->drawMode) {
                sprite.x0 = cellX;
                *(u_short *)&sprite.u0 = cell->uv;
                sprite.clut = gMapCluts[cell->clut];
                if (mode != cell->drawMode) {
                    if (mode) {
                        ADD_DRAW_MODE(mode);
                    }
                    mode = cell->drawMode;
                }
                sprite.tag = PACKET_TAG(prev, 4);
                prev = (u32)buffer;
                *(SPRT *)buffer = sprite;
                buffer = (SPRT *)buffer + 1;
            }
            column++;
            cellX += MAP_BACK_CELL_SIZE;
            columns++;
        } while (columns < SCREEN_WIDTH / MAP_BACK_CELL_SIZE + 2);
        row++;
        if (row >= gMapBackHeight) {
            break;
        }
        rows++;
        cellY += MAP_BACK_CELL_SIZE;
    } while (rows < SCREEN_HEIGHT / MAP_BACK_CELL_SIZE + 1);
    if (mode == 0) { /* no cell visible: the chain still gets two packets */
        ADD_DRAW_MODE(0);
    }
    *(DR_MODE *)buffer = gMapDrawModes[mode];
    ((DR_MODE *)buffer)->tag = PACKET_TAG(prev, 2);
    ((u32 *)buffer)[3] = -1; /* behind the last packet */
    return buffer;
}

/* Distance of corner 0 from the centre of the screen in the direction in which
   the back of a face lies: 4 = down, 7 = left, 10 = up, 13 = right, the others
   between them (1:2). The face is visible when it is not negative. */
#define FACE_DISTANCE(result, facing, poly, depth) \
    switch (facing) { \
    default: \
        result = 0; \
        break; \
    case 4: \
        result = poly.y0 - gCameraYByDepth[depth]; \
        break; \
    case 5: \
        result = (gCameraXByDepth[depth] - poly.x0) + (poly.y0 - gCameraYByDepth[depth]) * 2; \
        break; \
    case 6: \
        result = -((poly.x0 - gCameraXByDepth[depth]) * 2) + (poly.y0 - gCameraYByDepth[depth]); \
        break; \
    case 7: \
        result = gCameraXByDepth[depth] - poly.x0; \
        break; \
    case 8: \
        result = -((poly.x0 - gCameraXByDepth[depth]) * 2) - (poly.y0 - gCameraYByDepth[depth]); \
        break; \
    case 9: \
        result = (gCameraXByDepth[depth] - poly.x0) - (poly.y0 - gCameraYByDepth[depth]) * 2; \
        break; \
    case 10: \
        result = gCameraYByDepth[depth] - poly.y0; \
        break; \
    case 11: \
        result = (poly.x0 - gCameraXByDepth[depth]) - (poly.y0 - gCameraYByDepth[depth]) * 2; \
        break; \
    case 12: \
        result = (poly.x0 - gCameraXByDepth[depth]) * 2 - (poly.y0 - gCameraYByDepth[depth]); \
        break; \
    case 13: \
        result = poly.x0 - gCameraXByDepth[depth]; \
        break; \
    case 14: \
        result = (poly.x0 - gCameraXByDepth[depth]) * 2 + (poly.y0 - gCameraYByDepth[depth]); \
        break; \
    case 15: \
        result = (poly.x0 - gCameraXByDepth[depth]) + (poly.y0 - gCameraYByDepth[depth]) * 2; \
        break; \
    }

/* moves a corner of a packet from its place in the map to the screen */
#define PROJECT_CORNER(prim, x, y, depth) \
    (prim)->x = (prim)->x - gCameraXByDepth[depth] + SCREEN_WIDTH / 2; \
    (prim)->y = (prim)->y - gCameraYByDepth[depth] + SCREEN_HEIGHT / 2

/* Computes the scroll position of every depth and draws the entries of the
   polygon list that are near the camera and not turned away from it. */
void MapDrawPolys(void) {
    short i; /* depth, then the distance of FACE_DISTANCE */
    MapPoly *poly;
    short used; /* shorts used in the packet buffer */
    void *packet;
    int ot;
    int facing;
    int depth0, depth1, depth2, depth3;
    short direction;
    int centerX, centerY;

    centerX = gCameraX + SCREEN_WIDTH / 2;
    centerY = gCameraY + SCREEN_HEIGHT / 2;
    for (i = 0; i < DEPTH_COUNT; i++) {
        gCameraXByDepth[i] = (centerX * (i + 0x20)) / 64;
        gCameraYByDepth[i] = (centerY * (i + 0x20)) / 64;
    }
    poly = (MapPoly *)gMapPolys;
    used = 0;
    while (poly->type != MAP_POLY_END) {
        if (gCameraX >= poly->left && poly->right >= gCameraX && gCameraY >= poly->top && poly->bottom >= gCameraY) {
            if (used + poly->size > MAP_POLY_PACKET_SIZE) {
                return;
            }
            packet = &gMapPolyPackets[gDrawBufferIndex][used];
            ot = poly->ot;
            facing = poly->facing;
            switch (poly->type) {
            case MAP_POLY_SPRITE:
                depth0 = poly->depth[0];
                ((MapPolySprite *)packet)->drawMode = poly->prim.sprite.drawMode;
                ((MapPolySprite *)packet)->sprite = poly->prim.sprite.sprite;
                PROJECT_CORNER(&((MapPolySprite *)packet)->sprite, x0, y0, depth0);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + OT_MAP_POLYS], &((MapPolySprite *)packet)->sprite);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + OT_MAP_POLYS], &((MapPolySprite *)packet)->drawMode);
                break;
            case MAP_POLY_TRIANGLE:
                depth0 = poly->depth[0];
                depth1 = poly->depth[1];
                depth2 = poly->depth[2];
                direction = facing & 0xF;
                if (direction != 0) {
                    FACE_DISTANCE(i, direction, poly->prim.triangle, depth0)
                    if (i < 0) {
                        break;
                    }
                }
                *(POLY_FT3 *)packet = poly->prim.triangle;
                PROJECT_CORNER((POLY_FT3 *)packet, x0, y0, depth0);
                PROJECT_CORNER((POLY_FT3 *)packet, x1, y1, depth1);
                PROJECT_CORNER((POLY_FT3 *)packet, x2, y2, depth2);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + OT_MAP_POLYS], packet);
                break;
            case MAP_POLY_QUAD:
                depth0 = poly->depth[0];
                depth1 = poly->depth[1];
                depth2 = poly->depth[2];
                depth3 = poly->depth[3];
                direction = facing & 0xF;
                if (direction != 0) {
                    FACE_DISTANCE(i, direction, poly->prim.quad, depth0)
                    if (i < 0) {
                        break;
                    }
                }
                *(POLY_FT4 *)packet = poly->prim.quad;
                PROJECT_CORNER((POLY_FT4 *)packet, x0, y0, depth0);
                PROJECT_CORNER((POLY_FT4 *)packet, x1, y1, depth1);
                PROJECT_CORNER((POLY_FT4 *)packet, x2, y2, depth3); /* the depths go around the quad */
                PROJECT_CORNER((POLY_FT4 *)packet, x3, y3, depth2);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + OT_MAP_POLYS], packet);
                break;
            }
            used += poly->size;
        }
        poly = (MapPoly *)((u8 *)poly + (poly->size * 2 + 0x14)); /* 0x14: size without the primitive */
    }
}

/* Puts both parts of the background picture behind everything else. */
void BackgroundDraw(void) {
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftModes[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightModes[gDrawBufferIndex]);
}

/* Draws both tile layers and the polygons for the current camera position. The
   back layer has 2 more columns on the left and 1 more row above. */
void MapDrawAll(void) {
    void *chain;

    chain = MapBuildFrontTiles(gCameraX, gCameraY, gMapFrontCells, &gFrontTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[OT_MAP_FRONT], chain, &gFrontTilePackets[gDrawBufferIndex]);
    chain = MapBuildBackTiles(
        (gCameraX + SCREEN_WIDTH / 2) * MAP_BACK_CELL_SIZE / MAP_FRONT_CELL_SIZE
            - (SCREEN_WIDTH / 2 - 2 * MAP_BACK_CELL_SIZE),
        (gCameraY + SCREEN_HEIGHT / 2) * MAP_BACK_CELL_SIZE / MAP_FRONT_CELL_SIZE
            - (SCREEN_HEIGHT / 2 - MAP_BACK_CELL_SIZE),
        gMapBackCells, &gBackTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[OT_MAP_BACK], chain, &gBackTilePackets[gDrawBufferIndex]);
    MapDrawPolys();
}

/* Saves the camera place as a fraction (0-0x1000) of the scroll range, 0x800 if
   the map does not scroll. MapLoadLayers starts the next stage there. */
void CameraSaveRatio(void) {
    short range;
    int cells;

    cells = gMapFrontWidth;
    range = cells * MAP_FRONT_CELL_SIZE - SCREEN_WIDTH;
    if (range) {
        gCameraRatioX = (gCameraX << 12) / range;
    } else {
        gCameraRatioX = 0x800;
    }
    cells = gMapFrontHeight;
    range = cells * MAP_FRONT_CELL_SIZE - SCREEN_HEIGHT;
    if (range) {
        gCameraRatioY = (gCameraY << 12) / range;
    } else {
        gCameraRatioY = 0x800;
    }
}
