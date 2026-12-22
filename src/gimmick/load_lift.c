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

void LoadLiftUpdate(Obj3B4 *p, short id, short lim)
{
    short d;
    short y;
    short y0;

    LoadLiftApplyLoad(p, id, p->unkA);
    if (p->unk8 == 0) {
        if (p->unkA >= 0) {
            if (p->unk2 < 0) {
                p->unk2 = 0;
            }
        }
        if (p->unkA < 0) {
            if (p->unk2 > 0) {
                p->unk2 = 0;
            }
        }
    }
    d = 0;
    y = y0 = p->y[0];
    p->unk4 += p->unk2;
    if (p->unk4 & 0xFF00) {
        d = p->unk4 >> 8;
        p->unk4 &= 0xFF;
        if (p->unk8 != 0) {
            p->y[0] += d;
            if (p->y[0] < lim) {
                p->y[0] = lim;
            }
            if (p->y[0] >= p->unk8 * 8) {
                p->y[0] = p->unk8 * 8;
            }
            d = p->y[0] - y;
        } else {
            p->y[0] += d;
            if (p->step[0] != 0) {
                p->y[0] = p->y[0] % p->step[0];
            }
        }
        y = p->y[0];
    }
    if (id < 0x48) {
        LoadLiftMoveTiles(p, id, y, y0, d, lim);
    } else {
        TallLoadLiftMoveTiles(p, id, y, y0, d, lim);
    }
    if (d != 0 && PlayerIsCrushedByMap(&gPlayer)) {
        if (id < 0x48) {
            LoadLiftMoveTiles(p, id, y0, y, d, lim);
        } else {
            TallLoadLiftMoveTiles(p, id, y0, y, d, lim);
        }
        p->unk2 = 0;
        d = 0;
    }
    gTileAttrMoveY[id] = d;
}

void LoadLiftDraw(Obj8 *p, short s, short yoff)
{
    short i;
    short x;
    short y;
    short off;
    u16 e;
    u16 tx;
    u16 ty;
    u16 w;
    short h;

    w = p->unk8[0];
    for (i = 0; i < 8; i++) {
        e = p->unkE[i];
        if (p->unkE[i] != 0) {
            tx = p->unk1E[i] * 8;
            ty = p->unk2E[i] * 8;
            x = tx;
            if (gCameraX < x + 0x45 && x - 0x15 <= gCameraX + 0x140) {
                if (w != 0) {
                    y = ty + p->unk4E[i] - yoff;
                    if (gCameraY < y + 0x27 && y - 0xF <= gCameraY + 0xE0) {
                        LiftDrawClipped(x, y, ty, e * 8, p->unk6, s);
                    }
                } else {
                    h = e * 8;
                    for (off = p->unk4E[i] - yoff; off < h + 0x10; off += p->unk3E[i]) {
                        y = ty + off;
                        if (y + 0x27 > gCameraY && y - 0xF <= gCameraY + 0xE0) {
                            LiftDrawClipped(tx, y, ty, h, p->unk6, s);
                        }
                    }
                }
            }
        }
    }
}

void TallLoadLiftDraw(Obj8 *p, short s, short yoff)
{
    short i;
    short x;
    short y;
    u16 e;
    u16 ty;

    for (i = 0; i < 8; i++) {
        e = p->unkE[i];
        if (p->unkE[i] != 0) {
            ty = p->unk2E[i] * 8;
            x = p->unk1E[i] * 8;
            if (gCameraX < x + 0x2D && x - 0x15 <= gCameraX + 0x140) {
                y = ty + p->unk4E[i] - yoff;
                if (gCameraY < y + 0x3F && y - 0xF <= gCameraY + 0xE0) {
                    LiftDrawClipped(x, y, ty, e * 8, p->unk6, s);
                }
            }
        }
    }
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
