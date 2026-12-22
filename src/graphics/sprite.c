#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/object.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

short gSpritePacketPos;
short gDrawBufferIndex;

SpriteDef *gStunStarSprites;

int gEnemyFileName;             /* file name "TEKI_?" */
char gEnemyFileIndex;
short gEnemyLoad;

static inline short ObjectLoadSpriteSet(short *tbl, short idx)
{
    void *h;

    if (idx != 0 && tbl[idx] == -1) {
        gEnemyFileIndex = idx;
        h = FileLoad((char *)&gEnemyFileName, 0);
        tbl[idx] = SpriteSetLoad(h);
        FileRelease(h);
    }
    EnemySpawnReset();
    return tbl[idx];
}

static inline void ObjectAddPopulation(Object *o)
{
    short j;

    for (j = 0; j < 3; j++) {
        if (o->type == gStageDefs[gStageIndex].enemyTypes[j]) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[j];
            return;
        }
    }
}

void ObjectLoadGraphics(void)
{
    short tbl[0x100];
    short i, j, k;

    ObjectDefMarkNeeded(1);
    ObjectDefMarkNeeded(6);
    ObjectDefMarkNeeded(4);
    for (i = 0; i < 0x30; i++) {
        if ((gObjectDefs[i].loadFlags & 0x8000) && gObjectDefs[i].splashKind != 0) {
            ObjectDefMarkNeeded(gObjectDefs[i].splashKind + 2);
        }
    }
    for (i = 0; i < 3; i++) {
        if ((j = gStageDefs[gStageIndex].enemyTypes[i]) != 0) {
            ObjectDefMarkNeeded(j);
        }
    }
    for (i = 0; i < 0x100; i++) {
        tbl[i] = -1;
    }
    for (i = 0x2F; i >= 0; i--) {
        if ((gObjectDefs[i].loadFlags & 0x8000) && (k = gObjectDefs[i].spriteFile) >= 0) {
            gObjectDefs[i].spriteBase = ObjectLoadSpriteSet(tbl, k);
        }
    }
    DrawSync(0);
    gStunStarSprites = &gSpriteDefs[gObjectDefs[1].spriteBase];
    gEnemyLoad = 0;
    for (i = 0; i < 0x10; i++) {
        if (gObjects[i].flags & 0x8000) {
            ObjectAddPopulation(&gObjects[i]);
        }
    }
}

/* 36 insns differ: regalloc only (d / sx / sy / w swap callee-saved regs). */
void *SpriteDraw(void *ot, short x, short y, short flags, SpriteDef *d)
{
    POLY_FT4 *p;
    short sx, sy, w, h;
    short idx;

    w = d->w;
    h = d->h;
    sy = d->y + y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    if (flags & 1) {
        sx = x + d->x;
        if (sx + w < 0 || sx >= 0x140) {
            return 0;
        }
    } else {
        sx = x - d->x;
        if (sx < 0 || sx - w >= 0x140) {
            return 0;
        }
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    if (flags & 1) {
        p->x0 = sx;
        p->y0 = sy;
        p->x1 = sx + w - 1;
        p->y1 = sy;
        p->x2 = sx;
        p->y2 = sy + h - 1;
        p->x3 = sx + w - 1;
        p->y3 = sy + h - 1;
        p->u0 = d->u;
        p->v0 = d->v;
        p->u1 = d->u + w - 1;
        p->v1 = d->v;
        p->u2 = d->u;
        p->v2 = d->v + h - 1;
        p->u3 = d->u + w - 1;
        p->v3 = d->v + h - 1;
    } else {
        p->x0 = sx;
        p->y0 = sy;
        p->x1 = sx - w + 1;
        p->y1 = sy;
        p->x2 = sx;
        p->y2 = sy + h - 1;
        p->x3 = sx - w + 1;
        p->y3 = sy + h - 1;
        p->u0 = d->u;
        p->v0 = d->v;
        p->u1 = d->u + w - 1;
        p->v1 = d->v;
        p->u2 = d->u;
        p->v2 = d->v + h - 1;
        p->u3 = d->u + w - 1;
        p->v3 = d->v + h - 1;
    }
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Rotated (by 90 degree steps) sprite */
void *SpriteDrawQuarterTurn(ot, x, y, flags, d, rot)
    void *ot;
    short x;
    short y;
    short flags;
    SpriteDef *d;
    short rot;
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x20) >= 0x120) {
        return 0;
    }
    if ((unsigned short)(x + 0x20) >= 0x180) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x;
    y0 = d->y;
    ax = cx = x0;
    x1 = x0 + w - 1;
    bx = dx = x1;
    y1 = y0 + h - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    switch (rot) {
    case 0:
        p->x0 = x + ax;
        p->y0 = y + y0;
        p->x1 = x + bx;
        p->y1 = y + y0;
        p->x2 = x + cx;
        p->y2 = y + y1;
        p->x3 = x + dx;
        p->y3 = y + y1;
        break;
    case 1:
        p->x0 = x - y0;
        p->y0 = y + ax;
        p->x1 = x - y0;
        p->y1 = y + bx;
        p->x2 = x - y1;
        p->y2 = y + cx;
        p->x3 = x - y1;
        p->y3 = y + dx;
        break;
    case 2:
        p->x0 = x - ax;
        p->y0 = y - y0;
        p->x1 = x - bx;
        p->y1 = y - y0;
        p->x2 = x - cx;
        p->y2 = y - y1;
        p->x3 = x - dx;
        p->y3 = y - y1;
        break;
    case 3:
        p->x0 = x + y0;
        p->y0 = y - ax;
        p->x1 = x + y0;
        p->y1 = y - bx;
        p->x2 = x + y1;
        p->y2 = y - cx;
        p->x3 = x + y1;
        p->y3 = y - dx;
        break;
    }
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Sprite rotated by an arbitrary angle (0..0x3FF) */
void *SpriteDrawRotated(void *ot, short x, short y, short flags, SpriteDef *d, short ang)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;
    short c, s;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x40) >= 0x160) {
        return 0;
    }
    if ((unsigned short)(x + 0x40) >= 0x1C0) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x;
    y0 = d->y;
    ax = cx = x0;
    x1 = x0 + w - 1;
    bx = dx = x1;
    y1 = y0 + h - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    c = kSinTable[(ang + 0x100) & 0x3FF];
    s = kSinTable[ang & 0x3FF];
    p->x0 = x + (c * ax - s * y0) / 1024;
    p->y0 = y + (c * y0 + s * ax) / 1024;
    p->x1 = x + (c * bx - s * y0) / 1024;
    p->y1 = y + (c * y0 + s * bx) / 1024;
    p->x2 = x + (c * cx - s * y1) / 1024;
    p->y2 = y + (c * y1 + s * cx) / 1024;
    p->x3 = x + (c * dx - s * y1) / 1024;
    p->y3 = y + (c * y1 + s * dx) / 1024;
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Sprite rotated by an arbitrary angle and scaled (sc/4096) */
void *SpriteDrawRotatedScaled(void *ot, short x, short y, short flags, SpriteDef *d, short ang, short sc)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;
    short c, s;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x40) >= 0x160) {
        return 0;
    }
    if ((unsigned short)(x + 0x40) >= 0x1C0) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x * sc / 4096;
    ax = cx = x0;
    x1 = x0 + w * sc / 4096 - 1;
    bx = dx = x1;
    y0 = d->y * sc / 4096;
    y1 = y0 + h * sc / 4096 - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    c = kSinTable[(ang + 0x100) & 0x3FF];
    s = kSinTable[ang & 0x3FF];
    p->x0 = x + (c * ax - s * y0) / 1024;
    p->y0 = y + (c * y0 + s * ax) / 1024;
    p->x1 = x + (c * bx - s * y0) / 1024;
    p->y1 = y + (c * y0 + s * bx) / 1024;
    p->x2 = x + (c * cx - s * y1) / 1024;
    p->y2 = y + (c * y1 + s * cx) / 1024;
    p->x3 = x + (c * dx - s * y1) / 1024;
    p->y3 = y + (c * y1 + s * dx) / 1024;
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Trapezoid-distorted, scaled sprite: top edge scaled by (a+8)/16, bottom by 2a/16,
 * both by sc/4096. d is the stack parameter itself (its memory equivalence doubles
 * its live length, which places it after x0 in global alloc), and the x offsets and
 * the vertex x share one variable. u1 is adjusted in both arms; the copies are
 * cross-jumped into the join block. */
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SpriteDef *d, short a, short sc)
{
    POLY_FT4 *p;
    short sx, sy, w, h;
    short ta, ba;
    short x0, x1, x2, x3;
    short v2, u0, v0, u1;
    short y0, y1, y2, y3;
    short idx;

    w = d->w;
    h = d->h;
    sy = y + d->y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    if (flags & 1) {
        sx = x + d->x;
        if (sx + w < 0 || sx >= 0x140) {
            return 0;
        }
    } else {
        sx = x - d->x;
        if (sx < 0 || sx - w >= 0x140) {
            return 0;
        }
    }
    ta = a + 8;
    if (ta > 16) {
        ta = 16;
    }
    ba = a * 2;
    if (ba > 16) {
        ba = 16;
    }
    x0 = d->x * ta / 16 * sc / 4096;
    x1 = (d->x + d->w) * ta / 16 * sc / 4096;
    y0 = y1 = y + d->y * ta / 16 * sc / 4096;
    x2 = d->x * ba / 16 * sc / 4096;
    x3 = (d->x + d->w) * ba / 16 * sc / 4096;
    y2 = y3 = y + (d->y + d->h) * ta / 16 * sc / 4096;
    v0 = d->v;
    v2 = v0 + h;
    u0 = d->u;
    u1 = u0 + w;
    if (flags & 1) {
        x0 = x + x0;
        x1 = x + x1;
        x2 = x + x2;
        x3 = x + x3;
        u1 -= 1;
    } else {
        x0 = x - x0;
        x1 = x - x1;
        x2 = x - x2;
        x3 = x - x3;
        u1 -= 1;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    p->x2 = x2;
    p->y2 = y2;
    p->x3 = x3;
    p->y3 = y3;
    p->u0 = u0;
    p->v0 = v0;
    p->u1 = u1;
    p->v1 = v0;
    p->u2 = u0;
    p->v2 = v2;
    p->u3 = u1;
    p->v3 = v2;
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SpriteDef *d)
{
    SPRT *s;
    DR_MODE *m;
    short sx, sy, w, h;
    short idx;

    w = d->w;
    h = d->h;
    sy = d->y + y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    sx = x + d->x;
    if (sx + w < 0 || sx >= 0x140) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x16) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x10;
    s = (SPRT *)&gSpritePackets[gDrawBufferIndex][idx];
    m = (DR_MODE *)&gSpritePackets[gDrawBufferIndex][(short)(idx + 10)];
    SetSprt(s);
    if (shade == 0x80) {
        SetShadeTex(s, 1);
    } else {
        SetShadeTex(s, 0);
        s->r0 = shade;
        s->g0 = shade;
        s->b0 = shade;
    }
    SetSemiTrans(s, 0);
    s->x0 = sx;
    s->y0 = sy;
    s->w = w;
    s->h = h;
    s->u0 = d->u;
    s->v0 = d->v;
    s->clut = d->clut;
    SetDrawMode(m, 0, 0, d->tpage, 0);
    AddPrim(ot, s);
    AddPrim(ot, m);
    return s;
}
