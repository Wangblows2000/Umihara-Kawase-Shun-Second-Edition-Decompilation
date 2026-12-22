#include "common.h"
#include "game/enemy.h"
#include "game/file.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

short MathAtan2(short dx, short dy);
short MathLength2D(short dx, short dy);

int gEnemyFileName;
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapWidth;
short gMapHeight;
char gEnemyFileIndex;
short gSpritePacketPos;
short gEnemySpawnWait;
short gBossDefeated;
short gEnemyLoad;

void ObjectUpdateCaught(Object *o, Player *p)
{
    short d;
    short a;
    int t;
    int y;

    d = ((u16)o->def->pullBonus) + 8;
    if (d <= 0) {
        d = 1;
    }
    if (d > 0x10) {
        d = 0x10;
    }
    p->catchProgress -= d;
    if (p->catchProgress > 0) {
        a = p->catchProgress & 0xFF0;
        if (a >= 0x200) {
            a = 0x200;
        }
        if (((u16)p->flags) & 1) {
            o->x = (p->armX << 8) - kSinTable[(a - 0x100) & 0x3FF] * 3;
        } else {
            o->x = (p->armX << 8) + kSinTable[(a - 0x100) & 0x3FF] * 3;
        }
        y = p->armY << 8;
        t = kSinTable[a & 0x3F0] * 8 + 4;
        o->y = y - t;
    } else {
        p->catchProgress = 0;
        if (o->def->score >= 0) {
            PlayerAddScore(&gPlayer, o->def->score);
        } else {
            PlayerAddLives(&gPlayer, -o->def->score);
            gStageRunFlags |= 1;
        }
        o->flags = 0;
    }
}

short ObjectPullByRope(Object *o, Player *p)
{
    short spd;
    short t;
    short ang;
    short dx;
    short dy;
    RopeNode *s;

    spd = (((u16)p->ropeLength) - ((u16)p->ropeRestLength)) + ((u16)o->def->pullBonus);
    t = spd;
    if (t < 0) {
        t = 0;
    }
    if (t > 0x36) {
        t = 0x36;
    }
    t >>= 1;
    if (p->ropeNodeCount == 1) {
        s = &p->ropeNodes[0];
    } else {
        s = &p->ropeNodes[1];
    }
    ang = MathAtan2((short)(s[1].x - s[0].x), (short)(s[1].y - s[0].y));
    dx = kSinTable[ang] * t / 64;
    dy = kSinTable[(ang - 0x100) & 0x3FF] * t / 64;
    o->vx += dx;
    o->vy += dy;
    ObjectClampVelocity(o);
    ObjectApplyFloorFriction(o);
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    return spd;
}

void ObjectMoveHooked(Object *o, Player *p, short k)
{
    int x0;
    int y0;
    int r;
    short d;
    short v;

    x0 = o->x;
    y0 = o->y;
    r = o->def->move(o);
    if (r & 1) {
        ObjectKill(o);
        gPlayer.ropeState &= 0x9FFF;
        return;
    }
    if ((r & 0x8000) && o->vy >= 0) {
        o->vy = 0x48;
        o->flags |= 2;
        o->y = (o->y & ~0xFF) | 0xC0;
    } else {
        o->flags &= ~2;
    }
    if ((r & 0x4000) && o->vy < 0) {
        o->vy = 0;
    }
    if (r & 0x3000) {
        o->vx = 0;
    }
    d = MathLength2D((short)(o->x - x0), (short)(o->y - y0));
    if (d > 0xFFF) {
        d = 0x1000;
    }
    if (k < 0) {
        k = 0;
    }
    if (k > 0x40) {
        k = 0x40;
    }
    v = 0x800 - (d >> 7) * (k >> 1);
    if (v < 0) {
        v = 0;
    }
    p->hookPullScale = v;
}

void ObjectSpawnFromMap(x, y, flag, id)
    short x;
    short y;
    short flag;
    short id;
{
    short i;
    short j;
    Object *o;
    ObjectDef *d;

    if (id >= 0x30) {
        return;
    }
    {
        s16 *p = &gObjectDefs[id].loadFlags;
        if (!(*p & 0x8000)) {
            *p = 0x8000;
        }
    }
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].flags & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return;
    }
    o = &gObjects[i];
    d = &gObjectDefs[id];
    o->vy = 0;
    o->vx = 0;
    o->halfWidth = ((u16)d->halfWidth);
    o->halfHeight = ((u16)d->halfHeight);
    o->boxOffsetY = ((u16)d->boxOffsetY);
    o->animFrame = 0;
    o->type = id;
    o->def = d;
    o->hookState = 0;
    o->work32 = 0;
    o->work30 = 0;
    o->timer = 0;
    o->state = 0;
    o->flags = (d->initFlags | (flag ? 1 : 0)) & 0x7FFF;
    o->x = x << 8;
    o->y = y << 8;
    if ((short)d->init(o, 0)) {
        return;
    }
    o->flags |= 0x8000;
    o->pixelX = (o->x >> 8) - (o->flags & 1);
    o->pixelY = o->y >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].enemyTypes[j] == o->type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[j];
            break;
        }
    }
}

Object *ObjectSpawn(int x, int y, short id, short flags, short arg)
{
    short i;
    short j;
    Object *o;
    ObjectDef *d;
    ObjectDef *e;

    if (id >= 0x30) {
        return 0;
    }
    d = &gObjectDefs[id];
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].flags & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return 0;
    }
    o = &gObjects[i];
    e = &gObjectDefs[id];
    o->vy = 0;
    o->vx = 0;
    o->halfWidth = ((u16)e->halfWidth);
    o->halfHeight = ((u16)e->halfHeight);
    o->boxOffsetY = ((u16)e->boxOffsetY);
    o->animFrame = 0;
    o->type = id;
    o->def = e;
    o->hookState = 0;
    o->work32 = 0;
    o->work30 = 0;
    o->timer = 0;
    o->state = 0;
    o->flags = (flags | d->initFlags) & 0x7FFF;
    o->x = x;
    o->y = y;
    if ((short)d->init(o, arg)) {
        return 0;
    }
    o->flags |= 0x8000;
    o->pixelX = (o->x >> 8) - (o->flags & 1);
    o->pixelY = o->y >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].enemyTypes[j] == o->type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[j];
            break;
        }
    }
    return o;
}

Object *ObjectSpawnChild(x, y, id, flags)
    int x;
    int y;
    short id;
    short flags;
{
    short i;
    short j;
    Object *o;
    ObjectDef *d;
    ObjectDef *e;

    if (id >= 0x30) {
        return 0;
    }
    d = &gObjectDefs[id];
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].flags & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return 0;
    }
    o = &gObjects[i];
    e = &gObjectDefs[id];
    o->vy = 0;
    o->vx = 0;
    o->halfWidth = ((u16)e->halfWidth);
    o->halfHeight = ((u16)e->halfHeight);
    o->boxOffsetY = ((u16)e->boxOffsetY);
    o->animFrame = 0;
    o->type = id;
    o->def = e;
    o->hookState = 0;
    o->work32 = 0;
    o->work30 = 0;
    o->timer = 0;
    o->state = 0;
    o->flags = (flags | d->initFlags) & 0x7FFF;
    o->x = x;
    o->y = y;
    if ((short)d->init(o, 2)) {
        return 0;
    }
    o->flags |= 0x8000;
    o->pixelX = (o->x >> 8) - (o->flags & 1);
    o->pixelY = o->y >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].enemyTypes[j] == o->type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[j];
            break;
        }
    }
    return o;
}

Object *ObjectSpawnInPuff(int x, int y, short p)
{
    short i;
    short j;
    short id;
    Object *o;
    ObjectDef *d;
    ObjectDef *e;

    id = p & 0xFF;
    if (id >= 0x30) {
        return 0;
    }
    d = &gObjectDefs[id];
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].flags & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return 0;
    }
    o = &gObjects[i];
    e = &gObjectDefs[id];
    o->vy = 0;
    o->vx = 0;
    o->halfWidth = ((u16)e->halfWidth);
    o->halfHeight = ((u16)e->halfHeight);
    o->boxOffsetY = ((u16)e->boxOffsetY);
    o->animFrame = 0;
    o->type = id;
    o->def = e;
    o->hookState = 0;
    o->work32 = 0;
    o->work30 = 0;
    o->timer = 0;
    o->state = 0;
    o->flags = d->initFlags & 0x7FFF;
    o->x = x;
    o->y = y;
    if ((short)d->init(o, 1)) {
        return 0;
    }
    o->type = 6;
    o->def = &gObjectDefs[6];
    if (id) {
        o->work32 = o->flags | 0x8000;
    } else {
        o->work32 = 0;
    }
    o->work30 = p;
    o->flags = 0xB000;
    o->pixelX = o->x >> 8;
    o->pixelY = o->y >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].enemyTypes[j] == id) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[j];
            break;
        }
    }
    return o;
}

short ObjectFindSpawnSpot(short ang, int *px, int *py)
{
    Player *p;
    int x;
    int y;
    short cx;
    short cy;
    short i;
    short k;
    u16 idx;
    u16 w;
    u16 n;
    u8 *m1;
    u8 *m2;
    int xx;
    int yy;

    p = &gPlayer;
    y = (p->y + kSinTable[(ang + 0x100) & 0x3FF] * 32 + 0x400) >> 11;
    x = (p->x + kSinTable[ang & 0x3FF] * 32 + 0x400) >> 11;
    cx = x;
    cy = y;
    if ((u16)cx < ((unsigned short)gMapWidth)) {
        n = ((unsigned short)gMapWidth) * ((unsigned short)gMapHeight);
        idx = cx + (u16)cy * ((unsigned short)gMapWidth);
        w = ((unsigned short)gMapWidth);
        m1 = gMapShapes;
        m2 = gMapAttrs;
        for (i = 0; i < 10; i++) {
            if ((u16)idx < n) {
                k = idx;
                if (!m1[k] && !m2[k] && !m1[k + 1] && !m2[k + 1] && m1[k + (short)w] &&
                    m1[k + (short)w + 1]) {
                    break;
                }
            }
            idx += w;
            cy++;
        }
        if (i < 10) {
            xx = cx << 11;
            yy = cy << 11;
            if ((u32)(p->x - xx + 0x3000) > 0x6000 || (u32)(p->y - yy + 0x3000) > 0x6000) {
                *px = xx;
                *py = yy;
                return 1;
            }
        }
    }
    return 0;
}

void EnemySpawnUpdate(void)
{
    short tbl[8] = { 400, 500, 300, 100, 128, 300, 200, 150 };
    short i;
    int px;
    int py;
    u8 *b;
    u8 *e;

    if (gEnemySpawnWait) {
        gEnemySpawnWait--;
        return;
    }
    b = gStageDefs[gStageIndex].enemyTypes;
    e = gStageDefs[gStageIndex].spawnLimits;
    for (i = 0; i < 3; i++) {
        if (b[i]) {
            if ((short)(MathNestedSine(gStageFrameCount + (i << 10) + 0xC8, tbl) + (short)(gEnemyLoad + 0x80)) < e[i]) {
                if (ObjectFindSpawnSpot(MathNestedSine(gStageFrameCount, tbl) << 2, &px, &py)) {
                    if (ObjectSpawnInPuff(px, py, b[i])) {
                        gEnemySpawnWait = 0x3C;
                        SoundPlaySe(0x1C);
                    }
                }
            }
        }
    }
}

void ObjectDefMarkNeeded(short i)
{
    ObjectDef *p = &gObjectDefs[i];

    if (!(p->loadFlags & 0x8000)) {
        p->loadFlags = 0x8000;
    }
}

void EnemySpawnReset(void)
{
    gEnemySpawnWait = 0;
    gEnemyLoad = 0;
}

void EnemyLoadRemove(Object *o)
{
    short i;

    for (i = 0; i < 3; i++) {
        if (o->type == gStageDefs[gStageIndex].enemyTypes[i]) {
            gEnemyLoad -= gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

void ObjectSystemInit(void)
{
    short i;

    for (i = 0; i < 0x30; i++) {
        gObjectDefs[i].loadFlags = 0;
        gObjectDefs[i].spriteBase = 0;
    }
    for (i = 0; i < 0x10; i++) {
        gObjects[i].flags = 0;
    }
    gBossDefeated = 0;
    PerchResetPoints();
}

short ObjectLoadSpriteFile(short *tbl, short idx)
{
    int h;

    if (idx != 0 && tbl[idx] == -1) {
        gEnemyFileIndex = idx;
        h = FileLoad(&gEnemyFileName, 0);
        tbl[idx] = SpriteSetLoad(h);
        FileRelease(h);
    }
    EnemySpawnReset();
    return tbl[idx];
}

void SpriteDrawTaperedFullSize(int a0, short a1, short a2, short a3, int a4, short a5)
{
    SpriteDrawPinched(a0, a1, a2, a3, a4, a5, 0x1000);
}

void ObjectPlayStunSound(Object *o)
{
    if (!(o->flags & 0x4000) && ((u16)o->def->stunStarY) >= 2) {
        SoundPlaySe(0xC);
    }
}

void ObjectDrawOt20(Object *a0)
{
    ObjectDraw(a0, 0x20);
}

void ObjectDrawOt21(Object *a0)
{
    ObjectDraw(a0, 0x21);
}

void ObjectDrawOt22(Object *a0)
{
    ObjectDraw(a0, 0x22);
}

void ObjectDrawPlainOt20(Object *a0)
{
    ObjectDrawUnmirrored(a0, 0x20);
}

void ObjectDrawPlainOt21(Object *a0)
{
    ObjectDrawUnmirrored(a0, 0x21);
}

void ObjectDrawPlainOt22(Object *a0)
{
    ObjectDrawUnmirrored(a0, 0x22);
}

void ObjectDrawAll(void)
{
    short i;

    gSpritePacketPos = 0;
    i = gPlayer.stunTimer;
    if (i) {
        if (gPlayer.stunKind) {
            i += 0x100;
        }
        ObjectDrawStunStars(&gPlayer, -0x18, i);
    }
    for (i = 0; i < 0x10; i++) {
        if (gObjects[i].flags & 0x8000) {
            gObjects[i].def->draw(&gObjects[i]);
        }
    }
}

void ObjectRemove(Object *o)
{
    if ((gPlayer.hookTarget & 0xF000) == 0x1000 && o == &gObjects[gPlayer.hookTarget]) {
        gPlayer.ropeState &= 0x9FFF;
    }
    if (o->hookState) {
        SoundPlaySe(0xD);
    }
    o->flags = 0;
    EnemyLoadRemove(o);
}
