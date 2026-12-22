#include "common.h"

typedef struct ObjDef ObjDef;
typedef struct Obj Obj;

struct ObjDef {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    u8 pad6[0x2];
    void (*unk8)(Obj *);
    void (*unkC)(Obj *);
    int (*unk10)(Obj *, int);
    int (*unk14)(Obj *);
    u8 pad18[0x12];
    s16 unk2A;
    u16 unk2C;
    u16 unk2E;
    u16 unk30;
    u16 unk32;
    u8 pad34[0x4];
    u16 unk38;
    u8 pad3A[0x2];
}; /* 0x3C */

struct Obj {
    s16 unk0;
    u16 pad2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    u16 unk14;
    u16 unk16;
    u16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    u16 pad26;
    ObjDef *unk28;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
}; /* 0x34 */

typedef struct {
    u8 pad0[0xB];
    u8 unkB[3];
    u8 unkE[3];
    u8 unk11[3];
    u8 pad14[0x14];
} StageItem; /* 0x28 */

typedef struct {
    s16 x0, y0;
    u8 pad4[0xC];
} Seg; /* 0x10 */

typedef struct {
    u16 unk0;
    u16 pad2;
    int unk4;
    int unk8;
    u8 padC[0x56];
    s16 unk62;
    s16 unk64;
    u8 pad66[0x6];
    u16 unk6C;
    u8 pad6E[0xE];
    s16 unk7C;
    s16 unk7E;
    s16 unk80;
    u8 pad82[0x16];
    u16 unk98;
    u16 unk9A;
    u8 pad9C[0x4];
    s16 unkA0;
    s16 unkA2;
    s16 unkA4;
    Seg unkA6[3];
} D_80081430_t;

short MathAtan2(short dx, short dy);
short MathLength2D(short dx, short dy);
void ObjectApplyFloorFriction(Obj *o);
void ObjectClampVelocity(Obj *o);
void ObjectKill(Obj *o);

short MathNestedSine(short a, short *m);
short ObjectFindSpawnSpot(short ang, int *px, int *py);

extern s16 kSinTable[];
extern short gStageFrameCount;
extern u16 gStageRunFlags;

int gEnemyFileName;
u8 *gMapShapes;
u8 *gMapAttrs;
u16 gMapWidth;
u16 gMapHeight;
char gEnemyFileIndex;
short gSpritePacketPos;
short gEnemySpawnWait;
short gBossDefeated;
short gEnemyLoad;

extern short gStageIndex;
extern StageItem gStageDefs[];
extern ObjDef gObjectDefs[];
extern D_80081430_t gPlayer;
extern Obj gObjects[];

void ObjectUpdateCaught(Obj *o, D_80081430_t *p)
{
    short d;
    short a;
    int t;
    int y;

    d = o->unk28->unk2C + 8;
    if (d <= 0) {
        d = 1;
    }
    if (d > 0x10) {
        d = 0x10;
    }
    p->unk80 -= d;
    if (p->unk80 > 0) {
        a = p->unk80 & 0xFF0;
        if (a >= 0x200) {
            a = 0x200;
        }
        if (p->unk0 & 1) {
            o->unk4 = (p->unkA0 << 8) - kSinTable[(a - 0x100) & 0x3FF] * 3;
        } else {
            o->unk4 = (p->unkA0 << 8) + kSinTable[(a - 0x100) & 0x3FF] * 3;
        }
        y = p->unkA2 << 8;
        t = kSinTable[a & 0x3F0] * 8 + 4;
        o->unk8 = y - t;
    } else {
        p->unk80 = 0;
        if (o->unk28->unk2A >= 0) {
            PlayerAddScore(&gPlayer, o->unk28->unk2A);
        } else {
            PlayerAddLives(&gPlayer, -o->unk28->unk2A);
            gStageRunFlags |= 1;
        }
        o->unk0 = 0;
    }
}

short ObjectPullByRope(Obj *o, D_80081430_t *p)
{
    short spd;
    short t;
    short ang;
    short dx;
    short dy;
    Seg *s;

    spd = (p->unk98 - p->unk9A) + o->unk28->unk2C;
    t = spd;
    if (t < 0) {
        t = 0;
    }
    if (t > 0x36) {
        t = 0x36;
    }
    t >>= 1;
    if (p->unkA4 == 1) {
        s = &p->unkA6[0];
    } else {
        s = &p->unkA6[1];
    }
    ang = MathAtan2((short)(s[1].x0 - s[0].x0), (short)(s[1].y0 - s[0].y0));
    dx = kSinTable[ang] * t / 64;
    dy = kSinTable[(ang - 0x100) & 0x3FF] * t / 64;
    o->unkC += dx;
    o->unk10 += dy;
    ObjectClampVelocity(o);
    ObjectApplyFloorFriction(o);
    o->unk10 += 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    return spd;
}

void ObjectMoveHooked(Obj *o, D_80081430_t *p, short k)
{
    int x0;
    int y0;
    int r;
    short d;
    short v;

    x0 = o->unk4;
    y0 = o->unk8;
    r = o->unk28->unk14(o);
    if (r & 1) {
        ObjectKill(o);
        gPlayer.unk6C &= 0x9FFF;
        return;
    }
    if ((r & 0x8000) && o->unk10 >= 0) {
        o->unk10 = 0x48;
        o->unk0 |= 2;
        o->unk8 = (o->unk8 & ~0xFF) | 0xC0;
    } else {
        o->unk0 &= ~2;
    }
    if ((r & 0x4000) && o->unk10 < 0) {
        o->unk10 = 0;
    }
    if (r & 0x3000) {
        o->unkC = 0;
    }
    d = MathLength2D((short)(o->unk4 - x0), (short)(o->unk8 - y0));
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
    p->unk7E = v;
}

void ObjectSpawnFromMap(short x, short y, short flag, short id)
{
    short i;
    short j;
    Obj *o;
    ObjDef *d;

    if (id >= 0x30) {
        return;
    }
    {
        s16 *p = &gObjectDefs[id].unk0;
        if (!(*p & 0x8000)) {
            *p = 0x8000;
        }
    }
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].unk0 & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return;
    }
    o = &gObjects[i];
    d = &gObjectDefs[id];
    o->unk10 = 0;
    o->unkC = 0;
    o->unk14 = d->unk2E;
    o->unk16 = d->unk30;
    o->unk18 = d->unk32;
    o->unk1C = 0;
    o->unk22 = id;
    o->unk28 = d;
    o->unk24 = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    o->unk2E = 0;
    o->unk2C = 0;
    o->unk0 = (d->unk4 | (flag ? 1 : 0)) & 0x7FFF;
    o->unk4 = x << 8;
    o->unk8 = y << 8;
    if ((short)d->unk10(o, 0)) {
        return;
    }
    o->unk0 |= 0x8000;
    o->unk1E = (o->unk4 >> 8) - (o->unk0 & 1);
    o->unk20 = o->unk8 >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].unkB[j] == o->unk22) {
            gEnemyLoad += gStageDefs[gStageIndex].unk11[j];
            break;
        }
    }
}

Obj *ObjectSpawn(int x, int y, short id, short flags, short arg)
{
    short i;
    short j;
    Obj *o;
    ObjDef *d;
    ObjDef *e;

    if (id >= 0x30) {
        return 0;
    }
    d = &gObjectDefs[id];
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].unk0 & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return 0;
    }
    o = &gObjects[i];
    e = &gObjectDefs[id];
    o->unk10 = 0;
    o->unkC = 0;
    o->unk14 = e->unk2E;
    o->unk16 = e->unk30;
    o->unk18 = e->unk32;
    o->unk1C = 0;
    o->unk22 = id;
    o->unk28 = e;
    o->unk24 = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    o->unk2E = 0;
    o->unk2C = 0;
    o->unk0 = (flags | d->unk4) & 0x7FFF;
    o->unk4 = x;
    o->unk8 = y;
    if ((short)d->unk10(o, arg)) {
        return 0;
    }
    o->unk0 |= 0x8000;
    o->unk1E = (o->unk4 >> 8) - (o->unk0 & 1);
    o->unk20 = o->unk8 >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].unkB[j] == o->unk22) {
            gEnemyLoad += gStageDefs[gStageIndex].unk11[j];
            break;
        }
    }
    return o;
}

Obj *ObjectSpawnChild(int x, int y, short id, short flags)
{
    short i;
    short j;
    Obj *o;
    ObjDef *d;
    ObjDef *e;

    if (id >= 0x30) {
        return 0;
    }
    d = &gObjectDefs[id];
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].unk0 & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return 0;
    }
    o = &gObjects[i];
    e = &gObjectDefs[id];
    o->unk10 = 0;
    o->unkC = 0;
    o->unk14 = e->unk2E;
    o->unk16 = e->unk30;
    o->unk18 = e->unk32;
    o->unk1C = 0;
    o->unk22 = id;
    o->unk28 = e;
    o->unk24 = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    o->unk2E = 0;
    o->unk2C = 0;
    o->unk0 = (flags | d->unk4) & 0x7FFF;
    o->unk4 = x;
    o->unk8 = y;
    if ((short)d->unk10(o, 2)) {
        return 0;
    }
    o->unk0 |= 0x8000;
    o->unk1E = (o->unk4 >> 8) - (o->unk0 & 1);
    o->unk20 = o->unk8 >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].unkB[j] == o->unk22) {
            gEnemyLoad += gStageDefs[gStageIndex].unk11[j];
            break;
        }
    }
    return o;
}

Obj *ObjectSpawnInPuff(int x, int y, short p)
{
    short i;
    short j;
    short id;
    Obj *o;
    ObjDef *d;
    ObjDef *e;

    id = p & 0xFF;
    if (id >= 0x30) {
        return 0;
    }
    d = &gObjectDefs[id];
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].unk0 & 0x8000)) {
            break;
        }
    }
    if (i >= 0x10) {
        return 0;
    }
    o = &gObjects[i];
    e = &gObjectDefs[id];
    o->unk10 = 0;
    o->unkC = 0;
    o->unk14 = e->unk2E;
    o->unk16 = e->unk30;
    o->unk18 = e->unk32;
    o->unk1C = 0;
    o->unk22 = id;
    o->unk28 = e;
    o->unk24 = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    o->unk2E = 0;
    o->unk2C = 0;
    o->unk0 = d->unk4 & 0x7FFF;
    o->unk4 = x;
    o->unk8 = y;
    if ((short)d->unk10(o, 1)) {
        return 0;
    }
    o->unk22 = 6;
    o->unk28 = &gObjectDefs[6];
    if (id) {
        o->unk32 = o->unk0 | 0x8000;
    } else {
        o->unk32 = 0;
    }
    o->unk30 = p;
    o->unk0 = 0xB000;
    o->unk1E = o->unk4 >> 8;
    o->unk20 = o->unk8 >> 8;
    for (j = 0; j < 3; j++) {
        if (gStageDefs[gStageIndex].unkB[j] == id) {
            gEnemyLoad += gStageDefs[gStageIndex].unk11[j];
            break;
        }
    }
    return o;
}

short ObjectFindSpawnSpot(short ang, int *px, int *py)
{
    D_80081430_t *p;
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
    y = (p->unk8 + kSinTable[(ang + 0x100) & 0x3FF] * 32 + 0x400) >> 11;
    x = (p->unk4 + kSinTable[ang & 0x3FF] * 32 + 0x400) >> 11;
    cx = x;
    cy = y;
    if ((u16)cx < gMapWidth) {
        n = gMapWidth * gMapHeight;
        idx = cx + (u16)cy * gMapWidth;
        w = gMapWidth;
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
            if ((u32)(p->unk4 - xx + 0x3000) > 0x6000 || (u32)(p->unk8 - yy + 0x3000) > 0x6000) {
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
    b = gStageDefs[gStageIndex].unkB;
    e = gStageDefs[gStageIndex].unkE;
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
    ObjDef *p = &gObjectDefs[i];

    if (!(p->unk0 & 0x8000)) {
        p->unk0 = 0x8000;
    }
}

void EnemySpawnReset(void)
{
    gEnemySpawnWait = 0;
    gEnemyLoad = 0;
}

void EnemyLoadRemove(Obj *o)
{
    short i;

    for (i = 0; i < 3; i++) {
        if (o->unk22 == gStageDefs[gStageIndex].unkB[i]) {
            gEnemyLoad -= gStageDefs[gStageIndex].unk11[i];
            return;
        }
    }
}

void ObjectSystemInit(void)
{
    short i;

    for (i = 0; i < 0x30; i++) {
        gObjectDefs[i].unk0 = 0;
        gObjectDefs[i].unk2 = 0;
    }
    for (i = 0; i < 0x10; i++) {
        gObjects[i].unk0 = 0;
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

void ObjectPlayStunSound(Obj *o)
{
    if (!(o->unk0 & 0x4000) && o->unk28->unk38 >= 2) {
        SoundPlaySe(0xC);
    }
}

void ObjectDrawOt20(int a0)
{
    ObjectDraw(a0, 0x20);
}

void ObjectDrawOt21(int a0)
{
    ObjectDraw(a0, 0x21);
}

void ObjectDrawOt22(int a0)
{
    ObjectDraw(a0, 0x22);
}

void ObjectDrawPlainOt20(int a0)
{
    ObjectDrawUnmirrored(a0, 0x20);
}

void ObjectDrawPlainOt21(int a0)
{
    ObjectDrawUnmirrored(a0, 0x21);
}

void ObjectDrawPlainOt22(int a0)
{
    ObjectDrawUnmirrored(a0, 0x22);
}

void ObjectDrawAll(void)
{
    short i;

    gSpritePacketPos = 0;
    i = gPlayer.unk62;
    if (i) {
        if (gPlayer.unk64) {
            i += 0x100;
        }
        ObjectDrawStunStars(&gPlayer, -0x18, i);
    }
    for (i = 0; i < 0x10; i++) {
        if (gObjects[i].unk0 & 0x8000) {
            gObjects[i].unk28->unkC(&gObjects[i]);
        }
    }
}

void ObjectRemove(Obj *o)
{
    if ((gPlayer.unk7C & 0xF000) == 0x1000 && o == &gObjects[gPlayer.unk7C]) {
        gPlayer.unk6C &= 0x9FFF;
    }
    if (o->unk24) {
        SoundPlaySe(0xD);
    }
    o->unk0 = 0;
    EnemyLoadRemove(o);
}
