#include "common.h"

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ int unk4[6];
} ObjHead; /* 0x1C */

typedef struct {
    /* 0x00 */ short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ short unk4;
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8;
    /* 0x0A */ short unkA;
    /* 0x0C */ short unkC;
    /* 0x0E */ short unkE;
} Osc;

unsigned char *gMapShapes;
unsigned char *gMapAttrs;
short gDrawBufferIndex;
short gMapWidth;
short gMapHeight;
short gGimmickPrimUsed;
short gWaterPhase;
int *gTrapFile;

typedef struct {
    /* 0x00 */ short unk0[3];
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8[3];
    /* 0x0E */ short unkE[8];
    /* 0x1E */ u16 unk1E[8];
    /* 0x2E */ u16 unk2E[8];
    /* 0x3E */ u16 unk3E[8];
    /* 0x4E */ u16 unk4E[8];
} Obj8;

extern short gCameraX; /* camera x? */
extern short gCameraY; /* camera y? */

void LiftDrawClipped(short, short, short, short, int, short);
int CollideMove16x32();
short SpriteSetLoad();

typedef struct {
    /* 0x00 */ short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ short unk4;
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8;
    /* 0x0A */ short unkA;
    /* 0x0C */ short unkC;
    /* 0x0E */ short h[8];
    /* 0x1E */ u16 x[8];
    /* 0x2E */ u16 ty[8];
    /* 0x3E */ short step[8];
    /* 0x4E */ short y[8];
} Obj3B4;

extern ObjHead gPlayer;
extern short gTileAttrMoveY[];
void LoadLiftApplyLoad(Obj3B4 *, short, short);
void LoadLiftMoveTiles(Obj3B4 *, short, short, short, short, short);
void TallLoadLiftMoveTiles(Obj3B4 *, short, short, short, short, short);

static inline int PlayerIsCrushedByMap(ObjHead *o)
{
    ObjHead tmp;

    if (o->flags & 0x2000) {
        return 0;
    }
    tmp = *o;
    return CollideMove16x32(&tmp) & 1;
}


typedef struct {
    /* 0x00 */ Osc o;
    /* 0x10 */ short unk10;
    /* 0x12 */ short unk12[8];
    /* 0x22 */ short unk22[8];
    /* 0x32 */ short unk32[8];
} ObjA04;

extern short gTileAttrMoveY[];

static inline short PistonStepInline(Osc *p)
{
    short d = 0;
    short old;
    short step;

    p->unk4 += p->unk2;
    if (p->unk4 & 0xFF00) {
        step = p->unk4 >> 8;
        old = p->unk6;
        p->unk4 &= 0xFF;
        if (p->unkA) {
            p->unkA--;
        } else {
            p->unk6 += step;
            if (p->unk6 < 0) {
                p->unk6 = 0;
                p->unk2 = -p->unk2;
                p->unkA = p->unkC;
            }
            if (p->unk6 >= p->unk8) {
                p->unk6 = p->unk8 - 1;
                p->unk2 = -p->unk2;
                p->unkA = p->unkE;
            }
            d = p->unk6 - old;
        }
    }
    return d;
}


void FloorPistonUpdate(ObjA04 *p, short n)
{
    static const u8 tbl[] = { 8, 7, 6, 5, 4, 3, 2, 1, 0 };
    short d;
    short h;
    short r;
    short i;
    u8 a;
    u8 b;
    short idx;
    u8 *q;

    d = PistonStepInline(&p->o);
    gTileAttrMoveY[n] = -d;
    if (d == 0) {
        return;
    }
    h = p->o.unk8 - p->o.unk6;
    if (d < 0) {
        r = (h - 1) >> 3;
        if (p->o.unk6 != 0) {
            a = tbl[((h - 1) & 7) + 1];
        } else {
            a = 0;
        }
    } else {
        r = h >> 3;
        a = tbl[h & 7];
    }
    b = 0;
    if (a != 0) {
        b = n;
    }
    for (i = 0; i < 8; i++) {
        if (p->unk12[i] != 0 && (u16)r < (u16)p->unk12[i]) {
            idx = p->unk22[i] + (p->unk32[i] + r) * gMapWidth;
            q = gMapShapes + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = a;
            q = gMapAttrs + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = b;
        }
    }
}

void CeilingPistonUpdate(ObjA04 *p, short n)
{
    static const u8 tbl[] = { 8, 9, 10, 11, 12, 13, 14, 15, 0 };
    short d;
    short h;
    short r;
    short i;
    u8 a;
    u8 b;
    short idx;
    u8 *q;

    d = PistonStepInline(&p->o);
    gTileAttrMoveY[n] = d;
    if (d == 0) {
        return;
    }
    h = p->o.unk8 - p->o.unk6;
    if (d < 0) {
        r = (h - 1) >> 3;
        if (p->o.unk6 != 0) {
            a = tbl[((h - 1) & 7) + 1];
        } else {
            a = 0;
        }
    } else {
        r = h >> 3;
        a = tbl[h & 7];
    }
    b = 0;
    if (a != 0) {
        b = n;
    }
    for (i = 0; i < 8; i++) {
        if (p->unk12[i] != 0 && (u16)r < (u16)p->unk12[i]) {
            idx = p->unk22[i] + (p->unk32[i] + p->unk12[i] - 1 - r) * gMapWidth;
            q = gMapShapes + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = a;
            q = gMapAttrs + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = b;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/gimmick/piston", D_80010704);

typedef struct {
    /* 0x00 */ short unk0[3];
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8;
    /* 0x0A */ short unkA[3];
    /* 0x10 */ short unk10;
    /* 0x12 */ short unk12[8];
    /* 0x22 */ u16 unk22[8];
    /* 0x32 */ u16 unk32[8];
} ObjE38;

extern short gStageFrameCount;
extern short gCameraCenterY;
extern short gCameraYByDepth[]; /* camera y per zoom level */
void PistonDrawBody(short, short, short, short, short, short);
void PistonDrawCap(short, short, int, short, short);

/* The shorts are scaled with `<< 3` and `<< 2`, not `* 8` and `* 4`: the target
 * loads them with lhu, which cc1 only does for the shift. In y the order
 * `- 1 - p->unk6` gives the target's x - (unk6 + 1); written as
 * `- p->unk6 - 1` the constant is added last. */
void FloorPistonDraw(ObjE38 *p, short s)
{
    short i;
    short x;
    short y;
    short h;
    short c;
    u16 ty;

    if (p->unk6 == 0) {
        return;
    }
    for (i = 0; i < 8; i++) {
        if (p->unk12[i] != 0) {
            ty = p->unk32[i] * 8;
            y = ty + p->unk8 - 1 - p->unk6;
            x = p->unk22[i] * 8;
            if (gCameraX < x + 0x45 && x - 0x15 <= gCameraX + 0x140) {
                h = p->unk12[i] << 3;
                if (p->unk6 < p->unk8 - h) {
                    continue;
                }
                if (y + h + 0xF > gCameraY && y - 0xF <= gCameraY + 0xE0) {
                    c = gStageFrameCount << 2;
                    PistonDrawBody(x, y, ty + h - y, 0, c, s);
                    if (gCameraYByDepth[0x20] < y) {
                        PistonDrawCap(x, y, c, p->unk10, 0x9D);
                    }
                }
            }
        }
    }
}

void CeilingPistonDraw(ObjE38 *p, short s)
{
    short i;
    short x;
    short y;
    short h;
    short c;
    short ty;

    if (p->unk6 == 0) {
        return;
    }
    for (i = 0; i < 8; i++) {
        if (p->unk12[i] != 0) {
            ty = p->unk32[i] * 8;
            y = ty - (p->unk8 - (p->unk12[i] << 3)) + p->unk6;
            x = p->unk22[i] * 8;
            if (gCameraX < x + 0x45 && x - 0x15 <= gCameraX + 0x140) {
                h = p->unk12[i] << 3;
                if (p->unk6 < p->unk8 - h) {
                    continue;
                }
                if (y + 0xF > gCameraY && ty - 0xF <= gCameraY + 0xE0) {
                    c = -(gStageFrameCount << 2);
                    PistonDrawBody(x, ty, y - ty, ty - y, c, s);
                    if (y < gCameraCenterY) {
                        PistonDrawCap(x, y - 1, c, p->unk10, 0x40);
                    }
                }
            }
        }
    }
}

typedef struct {
    /* 0x00 */ short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ short w[8];
    /* 0x14 */ short x[8];
    /* 0x24 */ short y[8];
    /* 0x34 */ u16 flags[8];
    /* 0x44 */ short spd[8];
    /* 0x54 */ short acc[8];
    /* 0x64 */ u16 step[8];
    /* 0x74 */ u16 thr[8];
    /* 0x84 */ short mod[8];
    /* 0x94 */ short pos[8];
} Obj1C0;

u8 *kPegUpperTiles[2];
u8 *kPegLowerTiles[2];

static inline short PegGetHeightInline(short a, short b)
{
    short r = a;

    if (a < b) {
        if (a >= 16) {
            r = 16;
        }
        return r;
    }
    r = 16 - (a - b);
    if (r < 0) {
        r = 0;
    }
    return r;
}
