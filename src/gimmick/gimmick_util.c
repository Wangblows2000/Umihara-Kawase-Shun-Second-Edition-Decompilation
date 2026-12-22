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


short GimmickLoadSprite(short *tbl, short i)
{
    if (i != 0 && tbl[i] == -1) {
        tbl[i] = SpriteSetLoad((char *)gTrapFile + gTrapFile[i]);
    }
    return tbl[i];
}

short MapClearAttrRunDown(short x, short y, short v)
{
    short n;

    x += y * gMapWidth;
    for (n = 0; y + n < gMapHeight; n++) {
        if (gMapShapes[x] != 0) {
            break;
        }
        if (gMapAttrs[x] != v) {
            break;
        }
        gMapAttrs[x] = 0;
        x += gMapWidth;
    }
    return n;
}

short MapClearAttrRunRight(short x, short y, short v)
{
    short n;
    short idx = x + gMapWidth * y;

    for (n = 0; x + n < gMapWidth; n++) {
        if (gMapShapes[idx] != 0) {
            break;
        }
        if (gMapAttrs[idx] != v) {
            break;
        }
        gMapAttrs[idx] = 0;
        idx++;
    }
    return n;
}

short LightDot3(short a, short b, short c)
{
    short r = -(a * 373 + b * 748 + c * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}

short LightDot2(short a, short b)
{
    short r = -(a * 373 + b * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}

void TallLiftClearTiles(short x, short y, short n)
{
    short i;
    short idx;
    unsigned char *p;
    unsigned char *q;

    y >>= 3;
    idx = x + gMapWidth * y;
    p = gMapShapes + idx;
    q = gMapAttrs + idx;
    for (i = 0; i < 7; i++) {
        if (y >= n) {
            break;
        }
        if (y >= 0) {
            p[0] = p[1] = p[2] = 0;
            q[0] = q[1] = q[2] = 0;
        }
        y++;
        p += gMapWidth;
        q += gMapWidth;
    }
}

int PlayerIsCrushed(int unused, ObjHead *o)
{
    ObjHead tmp;

    if (o->flags & 0x2000) {
        return 0;
    }
    tmp = *o;
    return CollideMove16x32(&tmp) & 1;
}

short PistonStep(Osc *p)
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

short PegGetHeight(short a, short b)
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

void WaterAdvance(void)
{
    gWaterPhase++;
}

extern short gFileCacheStates[]; /* cache slot state, 32 entries */
extern char gFileCacheNames[][32]; /* cache slot names */
extern int gFileCacheBuffers[];
extern int gFileCacheSizes[];

int strcmp(char *a, char *b);
void strncpy(void *dst, void *src, int n);
