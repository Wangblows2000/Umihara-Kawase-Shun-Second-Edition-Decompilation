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

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short x1, y1;
    u8 u1, v1;
    u16 tpage;
    short x2, y2;
    u8 u2, v2;
    u16 pad1;
} POLY_FT3;

extern short gCameraXByDepth[];
extern short gCameraYByDepth[];
typedef struct {
    short x, y, w, h;
    u16 u, v;
    u16 tpage, clut;
} SprDef3;

extern SprDef3 gSpriteDefs[];
extern short kSinTable[];
extern short gCameraCenterX;
extern OTBUF gOtGimmickCaps[];
int *gGimmickPrims;

void SetPolyFT3();
void SetShadeTex();
void SetSemiTrans();
void AddPrim();
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short x1, y1;
    u8 u1, v1;
    u16 tpage;
    short x2, y2;
    u8 u2, v2;
    u16 pad1;
    short x3, y3;
    u8 u3, v3;
    u16 pad2;
} POLY_FT4;

typedef struct {
    short x, y, w, h;
    u8 u, pad9, v, padB;
    u16 tpage, clut;
} SprDef4;

void SetPolyFT4();

static inline short LightDotInline(short a, short b)
{
    short r = -(a * 373 + b * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}
extern short kPegAngles[];
void PegDrawCap(short x, short y, short a, short idx, u16 col);
void PegDrawBody(short x, short y, short h, short a, short idx, short flip);

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short x1, y1;
    u8 u1, v1;
    u16 tpage;
    short x2, y2;
    u8 u2, v2;
    u16 pad1;
    short x3, y3;
    u8 u3, v3;
    u16 pad2;
} WPoly;

typedef struct {
    short x, y, w, h;
    u8 u, pad9, v, padB;
    u16 tpage, clut;
} WSpr;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    short w, h;
} TILE;

short gWaterMode; /* water mode */
short gWaterBaseLevel; /* water base level */
WSpr *gWaterSprite; /* water sprite */
short gWaterLevel; /* water level */
short gPrevWaterLevel; /* previous water level */
extern short kWaterWaveParams[];
extern short gCameraXByDepth[];
extern OTBUF gOtWater[];
short MathNestedSine(short a, short *m);
void SetTile();
void SetPolyFT4();


void WaterDraw(void)
{
    WPoly *p;
    TILE *t;
    short w;
    short h;
    short sy;
    short sx;
    short x;
    short nx;
    short hh;
    short cur;
    short prev;
    short ty;

    gPrevWaterLevel = gWaterLevel;
    switch (gWaterMode) {
    case 0:
        h = gWaterSprite->h;
        w = gWaterSprite->w;
        gWaterLevel = gWaterBaseLevel;
        sy = (gWaterBaseLevel - gCameraCenterY) * 72 / 64 + 0x70;
        if (sy >= 0xE1) {
            return;
        }
        sx = gCameraXByDepth[0x20] * 72 / 64;
        x = sx;
        while ((u16)x >= (u16)w) {
            if (x >= 0) {
                x = x % w;
            } else {
                x = w - (short)(-x % w + 1);
            }
        }
        hh = h * (MathNestedSine(gWaterPhase * 4, kWaterWaveParams) + 0x20) / 64;
        sx = sx / w * w;
        cur = MathNestedSine(sx + gWaterPhase * 2, kWaterWaveParams);
        x = -x - 8;
        if (x < 0x148) {
            do {
                prev = cur;
                cur = MathNestedSine(w + (sx + gWaterPhase * 2), kWaterWaveParams);
                if ((unsigned)(gGimmickPrimUsed + 0x14) >= 0x601) {
                    break;
                }
                p = (WPoly *)(gGimmickPrims + gGimmickPrimUsed);
                gGimmickPrimUsed += 0x14;
                SetPolyFT4(p);
                SetShadeTex(p, 1);
                SetSemiTrans(p, 1);
                nx = x + w;
                p->tpage = gWaterSprite->tpage;
                p->clut = gWaterSprite->clut;
                p->x0 = x + prev;
                p->y0 = sy;
                p->x1 = cur + nx;
                p->y1 = sy;
                p->x2 = x + prev;
                p->y2 = sy + hh;
                p->x3 = cur + nx;
                p->y3 = sy + hh;
                p->u0 = gWaterSprite->u;
                p->v0 = gWaterSprite->v;
                p->u1 = gWaterSprite->u + w;
                p->v1 = gWaterSprite->v;
                p->u2 = gWaterSprite->u;
                p->v2 = gWaterSprite->v + h;
                p->u3 = gWaterSprite->u + w;
                p->v3 = gWaterSprite->v + h;
                AddPrim(&gOtWater[gDrawBufferIndex], p);
                x = nx;
                sx += w;
            } while (nx < 0x148);
        }
        ty = sy + hh;
        if (ty < 0xE0 && (unsigned)(gGimmickPrimUsed + 8) < 0x601) {
            t = (TILE *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += 8;
            SetTile(t);
            SetShadeTex(t, 0);
            SetSemiTrans(t, 1);
            t->r0 = 0;
            t->g0 = 0x8B;
            t->b0 = 0x83;
            t->x0 = 0;
            t->y0 = ty;
            t->w = 0x140;
            t->h = 0xE0 - ty;
            AddPrim(&gOtWater[gDrawBufferIndex], t);
        }
        break;
    case 1:
    {
        int d;
        short ybot;
        short dh;
        short xx;

        h = gWaterSprite->h;
        w = gWaterSprite->w;
        gWaterLevel = gWaterBaseLevel + kSinTable[(gWaterPhase * 8) & 0x3FF] / 64;
        sy = (gWaterLevel - gCameraCenterY) * 72 / 64 + 0x70;
        if (sy >= 0xE1) {
            return;
        }
        sx = (gWaterPhase + gCameraXByDepth[0x20]) * 72 / 64;
        xx = sx;
        while ((u16)xx >= (u16)w) {
            if (xx >= 0) {
                xx = xx % w;
            } else {
                xx = w - (short)(-xx % w + 1);
            }
        }
        prev = kSinTable[(gWaterPhase * 8 + 0x200) & 0x3FF] / 128;
        cur = MathNestedSine(w + (sx + gWaterPhase * 2), kWaterWaveParams);
        d = kSinTable[(gWaterPhase * 8 + 0x80) & 0x3FF] * 3 / 512;
        ybot = sy + (h + d) / 2;
        dh = sy - d - ybot;
        gWaterLevel = gWaterLevel + (h - dh) / 4 - 2;
        xx = -xx - 8;
        if (xx < 0x148) {
            do {
                if ((unsigned)(gGimmickPrimUsed + 0x14) < 0x601) {
                p = (WPoly *)(gGimmickPrims + gGimmickPrimUsed);
                gGimmickPrimUsed += 0x14;
                SetPolyFT4(p);
                SetShadeTex(p, 1);
                SetSemiTrans(p, 1);
                p->tpage = gWaterSprite->tpage;
                p->clut = gWaterSprite->clut;
                nx = xx + w;
                p->x0 = xx + prev;
                p->y0 = ybot + dh;
                p->x1 = prev + nx;
                p->y1 = ybot + dh;
                p->x2 = xx + cur;
                p->y2 = ybot;
                p->x3 = cur + nx;
                p->y3 = ybot;
                p->u0 = gWaterSprite->u;
                p->v0 = gWaterSprite->v;
                p->u1 = gWaterSprite->u + w - 1;
                p->v1 = gWaterSprite->v;
                p->u2 = gWaterSprite->u;
                p->v2 = gWaterSprite->v + h;
                p->u3 = gWaterSprite->u + w - 1;
                p->v3 = gWaterSprite->v + h;
                AddPrim(&gOtWater[gDrawBufferIndex], p);
                xx = nx;
                sx += w;
                } else {
                    break;
                }
            } while (nx < 0x148);
        }
        sy = ybot;
        if (sy < 0xE0 && (unsigned)(gGimmickPrimUsed + 8) < 0x601) {
            t = (TILE *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += 8;
            SetTile(t);
            SetShadeTex(t, 0);
            SetSemiTrans(t, 1);
            t->r0 = 0;
            t->g0 = 0x53;
            t->b0 = 0x79;
            t->x0 = 0;
            t->y0 = sy;
            t->w = 0x140;
            t->h = 0xE0 - sy;
            AddPrim(&gOtWater[gDrawBufferIndex], t);
        }
        break;
    }
    }
}
