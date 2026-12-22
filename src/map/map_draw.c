#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/map.h"
#include "game/player.h"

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

void MapDrawInit(void)
{
    short i;
    short m;

    gCameraRatioY = 0;
    gCameraRatioX = 0;
    for (i = 0; i < 0xC00; i++) {
        gMapFrontCells[i].drawMode = 0;
    }
    for (i = 0; i < 0xF08; i++) {
        gMapBackCells[i].drawMode = 0;
    }
    for (i = 0; i < 0xFF; i++) {
        gMapCluts[i] = GetClut((i & 0xF) << 4, (i & 0xF0) / 16 + 0x1E2);
    }
    for (i = 0; i < 0xFF; i++) {
        m = ((i >> 6) & 3) - 1;
        if (m < 0) {
            m = 0;
        }
        SetDrawMode(&gMapDrawModes[i], 0, 0,
                      GetTPage(m, 0, ((i & 0x3E) << 5) + 0x200, (i & 1) << 8), 0);
    }
}

void BackgroundLoad(short id)
{
    RECT r;
    int *tim;
    u8 *pix;
    u8 *row;
    short i;
    SPRT *t;

    if (id >= 0) {
        tim = FileLoad(kBackgroundFiles[id], 0);
        r.x = 0;
        r.y = 0x1E1;
        r.w = 0x100;
        r.h = 1;
        LoadImage(&r, tim + 5);
        pix = (u8 *)(tim + 5);
        if (tim[1] & 8) {
            pix = (u8 *)((tim[2] / 4) * 4 + (int)tim + 0x14);
        }
        for (i = 0; i < 0xE0; i++) {
            row = pix + i * 320;
            r.x = 0x180;
            r.y = i;
            r.w = 0x80;
            r.h = 1;
            LoadImage(&r, row);
            r.x = 0x180;
            r.y = i + 0x100;
            r.w = 0x20;
            r.h = 1;
            LoadImage(&r, row + 0x100);
        }
        DrawSync(0);
        FileRelease(tim);
    }
    for (i = 0; i < 2; i++) {
        SetDrawMode(&gBackgroundLeftModes[i], 0, 0, GetTPage(1, 0, 0x180, 0), 0);
        setlen(&gBackgroundLeftSprites[i], 4);
        gBackgroundLeftSprites[i].code = 0x64;
        SetShadeTex(&gBackgroundLeftSprites[i], 1);
        SetSemiTrans(&gBackgroundLeftSprites[i], 0);
        gBackgroundLeftSprites[i].u0 = 0;
        gBackgroundLeftSprites[i].v0 = 0;
        gBackgroundLeftSprites[i].w = 0x100;
        gBackgroundLeftSprites[i].h = 0xE0;
        gBackgroundLeftSprites[i].x0 = 0;
        gBackgroundLeftSprites[i].y0 = 0;
        gBackgroundLeftSprites[i].clut = GetClut(0, 0x1E1);
        SetDrawMode(&gBackgroundRightModes[i], 0, 0, GetTPage(1, 0, 0x180, 0x100), 0);
        t = &gBackgroundRightSprites[i];
        setlen(t, 4);
        t->code = 0x64;
        SetShadeTex(t, 1);
        SetSemiTrans(t, 0);
        t->u0 = 0;
        t->v0 = 0;
        t->w = 0x40;
        t->h = 0xE0;
        t->x0 = 0x100;
        t->y0 = 0;
        t->clut = GetClut(0, 0x1E1);
    }
}

void MapLoadLayers(s16 *h)
{
    short i;
    MapCell *src;
    s16 *q;
    int lim;
    u16 w, ht;
    s16 *d;

    w = h[1];
    ht = h[2];
    gMapFrontWidth = w;
    gMapFrontHeight = ht;
    gMapBackWidth = w + 4;
    gMapBackHeight = ht + 2;
    src = (MapCell *)(h + (h[0] + 1));
    for (i = 0; i < gMapFrontWidth * gMapFrontHeight; i++) {
        gMapFrontCells[i] = *src++;
    }
    for (i = 0; i < gMapBackWidth * gMapBackHeight; i++) {
        gMapBackCells[i] = *src++;
    }
    lim = (gMapFrontWidth << 4) - 0x140;
    gCameraX = (lim * gCameraRatioX) / 4096;
    if (lim < gCameraX) {
        gCameraX = lim;
    }
    if (gCameraX < 0) {
        gCameraX = 0;
    }
    lim = (gMapFrontHeight << 4) - 0xE0;
    gCameraY = (lim * gCameraRatioY) / 4096;
    if (lim < gCameraY) {
        gCameraY = lim;
    }
    if (gCameraY < 0) {
        gCameraX = 0;
    }
    if (h[3] >= 0x6000) {
        FatalError();
    }
    q = (s16 *)((MapCell *)(h + (h[0] + 1)) + h[1] * h[2] + (h[1] + 4) * (h[2] + 2)) + h[1] * h[2] * 4;
    d = gMapPolys;
    for (i = 0; i < h[3]; i++) {
        *d++ = *q++;
    }
    *d = 0;
}

void CameraFollowPlayer(void)
{
    short t;
    short d;

    t = ((u16)gPlayer.pixelX) - gCameraX;
    d = t - 0x80;
    if ((u16)d > 0x40) {
        if (d >= 0) {
            d = t - 0xC0;
            if (d > 7) {
                d = 7;
            }
        } else if (d < -7) {
            d = -7;
        }
        gCameraX += d;
        if (gCameraX < 0) {
            gCameraX = 0;
        }
        if (gCameraX > (short)((unsigned short)gMapPixelWidth) - 0x140) {
            gCameraX = ((unsigned short)gMapPixelWidth) - 0x140;
        }
    }
    t = ((u16)gPlayer.pixelY) - gCameraY;
    d = t - 0x60;
    if ((u16)d > 0x20) {
        if (d >= 0) {
            d = t - 0x80;
            if (d > 6) {
                d = 6;
            }
        } else if (d < -6) {
            d = -6;
        }
        gCameraY += d;
        if (gCameraY < 0) {
            gCameraY = 0;
        }
        if (gCameraY > gMapPixelHeight - 0xE0) {
            gCameraY = gMapPixelHeight - 0xE0;
        }
    }
}

void *MapBuildFrontTiles(short cx, short cy, MapCell *map, void *buf)
{
    SPRT_16 s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    MapCell *line;
    MapCell *e;

    SetSprt16(&s);
    SetShadeTex(&s, 1);
    SetSemiTrans(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    ty = -(cy & 0xF);
    row = cy >> 4;
    j = 0;
    xs = -(cx & 0xF);
    col0 = cx >> 4;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * gMapFrontWidth];
        do {
            e = &line[c];
            if (e->drawMode) {
                s.x0 = x;
                *(u_short *)&s.u0 = e->uv;
                s.clut = gMapCluts[e->clut];
                if (cur != e->drawMode) {
                    if (cur) {
                        *(DR_MODE *)buf = gMapDrawModes[cur];
                        ((DR_MODE *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (DR_MODE *)buf + 1;
                    }
                    cur = e->drawMode;
                }
                s.tag = prev ^ 0x84000000;
                prev = (u32)buf;
                *(SPRT_16 *)buf = s;
                buf = (SPRT_16 *)buf + 1;
            }
            c++;
            x += 16;
            i++;
        } while (i < 21);
        row++;
        if (row >= gMapFrontHeight) {
            break;
        }
        j++;
        ty += 16;
    } while (j < 15);
    if (cur == 0) {
        *(DR_MODE *)buf = gMapDrawModes[0];
        ((DR_MODE *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (DR_MODE *)buf + 1;
    }
    *(DR_MODE *)buf = gMapDrawModes[cur];
    ((DR_MODE *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

void *MapBuildBackTiles(short cx, short cy, MapCell *map, void *buf)
{
    SPRT s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    MapCell *line;
    MapCell *e;

    SetSprt(&s);
    SetShadeTex(&s, 1);
    SetSemiTrans(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    j = 0;
    s.w = 14;
    s.h = 14;
    xs = -(cx % 14);
    col0 = cx / 14;
    ty = -(cy % 14);
    row = cy / 14;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * gMapBackWidth];
        do {
            e = &line[c];
            if (e->drawMode) {
                s.x0 = x;
                *(u_short *)&s.u0 = e->uv;
                s.clut = gMapCluts[e->clut];
                if (cur != e->drawMode) {
                    if (cur) {
                        *(DR_MODE *)buf = gMapDrawModes[cur];
                        ((DR_MODE *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (DR_MODE *)buf + 1;
                    }
                    cur = e->drawMode;
                }
                s.tag = prev ^ 0x85000000;
                prev = (u32)buf;
                *(SPRT *)buf = s;
                buf = (SPRT *)buf + 1;
            }
            c++;
            x += 14;
            i++;
        } while (i < 24);
        row++;
        if (row >= gMapBackHeight) {
            break;
        }
        j++;
        ty += 14;
    } while (j < 17);
    if (cur == 0) {
        *(DR_MODE *)buf = gMapDrawModes[0];
        ((DR_MODE *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (DR_MODE *)buf + 1;
    }
    *(DR_MODE *)buf = gMapDrawModes[cur];
    ((DR_MODE *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

void MapDrawPolys(void)
{
    short i; /* loop index, then the facing test value */
    MapPoly *e;
    short n;
    void *p;
    int ot;
    int mode;
    int a, b, c, w;
    short k;
    int cx, cy;

    cx = gCameraX + 0xA0;
    cy = gCameraY + 0x70;
    for (i = 0; i < 0x41; i++) {
        gCameraXByDepth[i] = (cx * (i + 0x20)) / 64;
        gCameraYByDepth[i] = (cy * (i + 0x20)) / 64;
    }
    e = (MapPoly *)gMapPolys;
    n = 0;
    while (e->type != 0) {
        if (gCameraX >= e->left && e->right >= gCameraX && gCameraY >= e->top && e->bottom >= gCameraY) {
            if (n + e->size > 0x1000) {
                return;
            }
            p = &gMapPolyPackets[gDrawBufferIndex][n];
            ot = e->ot;
            mode = e->facing;
            switch (e->type) {
            case 1:
                a = e->depth[0];
                ((MapPolySprite *)p)->drawMode = e->prim.sprite.drawMode;
                ((MapPolySprite *)p)->sprite = e->prim.sprite.sprite;
                ((MapPolySprite *)p)->sprite.x0 = ((MapPolySprite *)p)->sprite.x0 - gCameraXByDepth[a] + 0xA0;
                ((MapPolySprite *)p)->sprite.y0 = ((MapPolySprite *)p)->sprite.y0 - gCameraYByDepth[a] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], &((MapPolySprite *)p)->sprite);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], &((MapPolySprite *)p)->drawMode);
                break;
            case 2:
                a = e->depth[0];
                b = e->depth[1];
                c = e->depth[2];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->prim.triangle.y0 - gCameraYByDepth[a];
                        break;
                    case 5:
                        i = (gCameraXByDepth[a] - e->prim.triangle.x0) + (e->prim.triangle.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 6:
                        i = -((e->prim.triangle.x0 - gCameraXByDepth[a]) * 2) + (e->prim.triangle.y0 - gCameraYByDepth[a]);
                        break;
                    case 7:
                        i = gCameraXByDepth[a] - e->prim.triangle.x0;
                        break;
                    case 8:
                        i = -((e->prim.triangle.x0 - gCameraXByDepth[a]) * 2) - (e->prim.triangle.y0 - gCameraYByDepth[a]);
                        break;
                    case 9:
                        i = (gCameraXByDepth[a] - e->prim.triangle.x0) - (e->prim.triangle.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 10:
                        i = gCameraYByDepth[a] - e->prim.triangle.y0;
                        break;
                    case 11:
                        i = (e->prim.triangle.x0 - gCameraXByDepth[a]) - (e->prim.triangle.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 12:
                        i = (e->prim.triangle.x0 - gCameraXByDepth[a]) * 2 - (e->prim.triangle.y0 - gCameraYByDepth[a]);
                        break;
                    case 13:
                        i = e->prim.triangle.x0 - gCameraXByDepth[a];
                        break;
                    case 14:
                        i = (e->prim.triangle.x0 - gCameraXByDepth[a]) * 2 + (e->prim.triangle.y0 - gCameraYByDepth[a]);
                        break;
                    case 15:
                        i = (e->prim.triangle.x0 - gCameraXByDepth[a]) + (e->prim.triangle.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(POLY_FT3 *)p = e->prim.triangle;
                ((POLY_FT3 *)p)->x0 = ((POLY_FT3 *)p)->x0 - gCameraXByDepth[a] + 0xA0;
                ((POLY_FT3 *)p)->y0 = ((POLY_FT3 *)p)->y0 - gCameraYByDepth[a] + 0x70;
                ((POLY_FT3 *)p)->x1 = ((POLY_FT3 *)p)->x1 - gCameraXByDepth[b] + 0xA0;
                ((POLY_FT3 *)p)->y1 = ((POLY_FT3 *)p)->y1 - gCameraYByDepth[b] + 0x70;
                ((POLY_FT3 *)p)->x2 = ((POLY_FT3 *)p)->x2 - gCameraXByDepth[c] + 0xA0;
                ((POLY_FT3 *)p)->y2 = ((POLY_FT3 *)p)->y2 - gCameraYByDepth[c] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], p);
                break;
            case 3:
                a = e->depth[0];
                b = e->depth[1];
                c = e->depth[2];
                w = e->depth[3];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->prim.quad.y0 - gCameraYByDepth[a];
                        break;
                    case 5:
                        i = (gCameraXByDepth[a] - e->prim.quad.x0) + (e->prim.quad.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 6:
                        i = -((e->prim.quad.x0 - gCameraXByDepth[a]) * 2) + (e->prim.quad.y0 - gCameraYByDepth[a]);
                        break;
                    case 7:
                        i = gCameraXByDepth[a] - e->prim.quad.x0;
                        break;
                    case 8:
                        i = -((e->prim.quad.x0 - gCameraXByDepth[a]) * 2) - (e->prim.quad.y0 - gCameraYByDepth[a]);
                        break;
                    case 9:
                        i = (gCameraXByDepth[a] - e->prim.quad.x0) - (e->prim.quad.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 10:
                        i = gCameraYByDepth[a] - e->prim.quad.y0;
                        break;
                    case 11:
                        i = (e->prim.quad.x0 - gCameraXByDepth[a]) - (e->prim.quad.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 12:
                        i = (e->prim.quad.x0 - gCameraXByDepth[a]) * 2 - (e->prim.quad.y0 - gCameraYByDepth[a]);
                        break;
                    case 13:
                        i = e->prim.quad.x0 - gCameraXByDepth[a];
                        break;
                    case 14:
                        i = (e->prim.quad.x0 - gCameraXByDepth[a]) * 2 + (e->prim.quad.y0 - gCameraYByDepth[a]);
                        break;
                    case 15:
                        i = (e->prim.quad.x0 - gCameraXByDepth[a]) + (e->prim.quad.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(POLY_FT4 *)p = e->prim.quad;
                ((POLY_FT4 *)p)->x0 = ((POLY_FT4 *)p)->x0 - gCameraXByDepth[a] + 0xA0;
                ((POLY_FT4 *)p)->y0 = ((POLY_FT4 *)p)->y0 - gCameraYByDepth[a] + 0x70;
                ((POLY_FT4 *)p)->x1 = ((POLY_FT4 *)p)->x1 - gCameraXByDepth[b] + 0xA0;
                ((POLY_FT4 *)p)->y1 = ((POLY_FT4 *)p)->y1 - gCameraYByDepth[b] + 0x70;
                ((POLY_FT4 *)p)->x2 = ((POLY_FT4 *)p)->x2 - gCameraXByDepth[w] + 0xA0;
                ((POLY_FT4 *)p)->y2 = ((POLY_FT4 *)p)->y2 - gCameraYByDepth[w] + 0x70;
                ((POLY_FT4 *)p)->x3 = ((POLY_FT4 *)p)->x3 - gCameraXByDepth[c] + 0xA0;
                ((POLY_FT4 *)p)->y3 = ((POLY_FT4 *)p)->y3 - gCameraYByDepth[c] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], p);
                break;
            }
            n += e->size;
        }
        e = (MapPoly *)((u8 *)e + (e->size * 2 + 0x14));
    }
}

void BackgroundDraw(void)
{
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftModes[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightModes[gDrawBufferIndex]);
}

void MapDrawAll(void)
{
    void *p;

    p = MapBuildFrontTiles(gCameraX, gCameraY, gMapFrontCells, &gFrontTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[36], p, &gFrontTilePackets[gDrawBufferIndex]);
    p = MapBuildBackTiles((gCameraX + 0xA0) * 14 / 16 - 0x84, (gCameraY + 0x70) * 14 / 16 - 0x62, gMapBackCells, &gBackTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[28], p, &gBackTilePackets[gDrawBufferIndex]);
    MapDrawPolys();
}

/* Matches with a maspsx fix: ASPSX treats the mflo ending its div macro
 * like a load (nop if the next insn reads it, nop after a label if the
 * delay crosses one). Only the two nops after mflo differ now. */
void CameraSaveRatio(void)
{
    short d;
    int t;

    t = gMapFrontWidth;
    d = t * 16 - 0x140;
    if (d) {
        gCameraRatioX = (gCameraX << 12) / d;
    } else {
        gCameraRatioX = 0x800;
    }
    t = gMapFrontHeight;
    d = t * 16 - 0xE0;
    if (d) {
        gCameraRatioY = (gCameraY << 12) / d;
    } else {
        gCameraRatioY = 0x800;
    }
}
