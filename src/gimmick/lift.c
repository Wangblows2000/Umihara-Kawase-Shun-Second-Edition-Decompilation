#include "common.h"

unsigned char *gMapShapes; /* map layer A (tile bytes), row stride gMapWidth */
unsigned char *gMapAttrs; /* map layer B (collision?) */
unsigned short gMapWidth; /* map row stride (tiles) */
extern unsigned char kLiftTopTiles[];
extern unsigned char kLiftBottomTiles[];
extern unsigned char kTallLiftTopTiles[];
extern unsigned char kTallLiftBottomTiles[];

typedef struct {
    short unk0;
    unsigned short flags; /* 0x02, bit 15 used */
    short unk4;
    short unk6;
    short unk8;
    char padA[4];
    short h[8];  /* 0x0E height in tiles (0 = unused slot) */
    unsigned short x[8];  /* 0x1E tile x */
    unsigned short ty[8]; /* 0x2E tile y */
    unsigned short step[8]; /* 0x3E */
    short y[8];  /* 0x4E */
} MapObjs;

typedef struct {
    unsigned int tag_addr : 24;
    unsigned int len : 8;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

typedef struct {
    unsigned short x, y, w;
    short pad6;
    unsigned char u, pad9, v, padB;
    short tpage;
    short padE;
} SprDef; /* 0x10 */

int *gGimmickPrims; /* primitive buffer */
short gGimmickPrimUsed; /* primitive buffer index (words) */
short gDrawBufferIndex; /* current OT */
extern SprDef gSpriteDefs[];
extern OTBUF gOtLiftFront[];

void SetSprt();
void SetShadeTex();
void SetSemiTrans();
unsigned short GetClut();
void AddPrim();
void SetDrawMode();

typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
    short unkE;
    short unk10;
    short n[8]; /* 0x12 */
    short x[8]; /* 0x22 */
    short y[8]; /* 0x32 */
} Obj42;
extern Obj42 gPistonsById[];

typedef struct {
    short flags;
    short unk2;
    short n[8];   /* 0x04 */
    short x[8];   /* 0x14 */
    short y[8];   /* 0x24 */
    short top[8]; /* 0x34 */
    short c0[8];  /* 0x44 */
    short z[8];   /* 0x54 */
    short c1[8];  /* 0x64 */
    short c2[8];  /* 0x74 */
    short c23[8]; /* 0x84 */
    short c4[8];  /* 0x94 */
} Obj164; /* 0xA4 */
extern Obj164 gPegRowsById[];
extern short gTileAttrMoveY[];
short gMapHeight; /* map height */

typedef struct {
    short x, y;
    short unk4;
    short unk6;
    short flags; /* 0x08 */
    unsigned char unkA;
    unsigned char id; /* 0x0B */
    short unkC;
    short unkE;
} RopeSeg; /* 0x10 */

typedef struct Player {
    unsigned short flags;
    char pad2[0x18];
    short unk1A;
    char pad1C[0x2C];
    int unk48;
    char pad4C[0x20];
    short unk6C;
    char pad6E[0x2A];
    short unk98;
    short unk9A;
    char pad9C[8];
    short unkA4;
    RopeSeg seg[1]; /* 0xA6 */
} Player;

typedef struct {
    short unk0;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
} Mover;

extern Player gPlayer;
extern short kSinTable[]; /* sine table */
short MathAtan2(short dx, short dy);
short RopeGetPullOnSurface(short id, Player *p);

extern short gCameraCenterX[]; /* scroll x */
extern short gCameraCenterY[]; /* scroll y */
extern short gCameraXByDepth[]; /* camera x per zoom level */
extern short gCameraYByDepth[]; /* camera y per zoom level */
extern unsigned short gTileAttrFlags[];

void LiftDrawFrontSprite(short x, short y, short idx, short dy, short h, int flags);
void LiftDrawFrontWall(short, short, short, short, int);
void LiftDrawSides(short, short, short, short, int);
void LiftDrawSpikes(short, short, short, short);
void LiftDrawClipped(short x, short y, short top, short hgt, short idx, short arg);
void TallLiftStampTiles(short x, short y, int v, short h, short t);

extern short gCameraX; /* camera x */
extern short gCameraY; /* camera y */

typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
    short n[8];  /* 0x0E */
    short x[8];  /* 0x1E */
    short y[8];  /* 0x2E */
    short a[8];  /* 0x3E */
    short b[8];  /* 0x4E */
} Obj62; /* 0x5E */
extern Obj62 gLoopLiftsById[];

extern Obj164 gPegRows[];
typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short pad8[3];
    short n[8]; /* 0x0E */
    short pad1E[32];
} Obj5E; /* 0x5E */
extern Obj5E gLoopLifts[];
extern Obj42 gPistons[];
extern Obj5E gLoadLifts[];
extern Obj5E gTallLoadLifts[];
extern short gTileAttrMoveX[];
extern unsigned short gTileAttrSpeedAccum[];
extern short gTileAttrBeltSpeed[];

int *gTrapFile;
int gActiveGimmickKinds;
short gWaterPhase;
short gWaterMode;
short gWaterBaseLevel;
short gWaterLevel;
short gPrevWaterLevel;
short gMapPixelHeight;
SprDef *gWaterSprite;
extern short gStageIndex;
typedef struct {
    short unk0;
    short unk2;
    short water; /* 0x04: level (bits 0-14), flag (bit 15) */
    char pad6[0x22];
} StageDef; /* 0x28 */
extern StageDef gStageDefs[];
void *FileLoad(char *name, void *dest);
void FileRelease(void *);
short SpriteSetLoad();

static inline short GimmickGetSprite(short *tbl, short k)
{
    if (k != 0 && tbl[k] == -1) {
        tbl[k] = SpriteSetLoad((char *)gTrapFile + gTrapFile[k]);
    }
    return tbl[k];
}
static inline short MapClearAttrColumn(short off, short y, short idx)
{
    short n;

    for (n = 0; y + n < gMapHeight; n++) {
        if (gMapShapes[off] != 0) {
            break;
        }
        if (gMapAttrs[off] != idx) {
            break;
        }
        gMapAttrs[off] = 0;
        off += gMapWidth;
    }
    return n;
}

extern Obj62 gLoadLiftsById[];
extern Obj62 gTallLoadLiftsById[];
static inline short MapClearAttrRow(short off, short x, short idx)
{
    short n;

    for (n = 0; x + n < (short)gMapWidth; n++) {
        if (gMapShapes[off] != 0) {
            break;
        }
        if (gMapAttrs[off] != idx) {
            break;
        }
        gMapAttrs[off] = 0;
        off++;
    }
    return n;
}

void PegRowUpdate(void *, short);
void LoopLiftUpdate(MapObjs *, short);
void FloorPistonUpdate(void *, short);
void CeilingPistonUpdate(void *, short);
void LoadLiftUpdate(void *, short, short);

extern int gGimmickPrimBuffers[][0x600];
void PegRowDraw(void *, short);
void LoopLiftDraw(MapObjs *, short);
void FloorPistonDraw(void *, short);
void CeilingPistonDraw(void *, short);
void LoadLiftDraw(void *, short, short);
void TallLoadLiftDraw(void *, short, short);

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} POLY_FT4;

typedef struct {
    short x, y, w, h;
    unsigned short u, v;
    short tpage, clut;
} SprDefS;

extern OTBUF gOtGimmickCaps[];
void SetPolyFT4(void *);

extern short gWallPatternMode;
extern OTBUF gOtLiftSpikes[];
unsigned short GetTPage(int, int, int, int);

extern OTBUF gOtLiftSides[];

void LiftDrawClipped(short x, short y, short top, short hgt, short idx, short arg);

void LiftStampTiles(short x, short y, int v, short h, short t)
{
    int row;
    short r;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += gMapWidth * row;
    p = gMapShapes + x;
    q = gMapAttrs + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = kLiftTopTiles[t + (y & 7)];
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)gMapWidth;
    q += (short)gMapWidth;
    if (row + 1 >= h) {
        return;
    }
    if (row + 1 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 8;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)gMapWidth;
    q += (short)gMapWidth;
    if (row + 2 >= h) {
        return;
    }
    if (row + 2 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 8;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)gMapWidth;
    q += (short)gMapWidth;
    if (row + 3 >= h) {
        return;
    }
    if (row + 3 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = kLiftBottomTiles[t + (y & 7)];
        if (kLiftBottomTiles[y & 7] != 0) {
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
        }
    }
}

/* 4 insns differ: the original looks like a fully unrolled 4-iteration loop
 * (r = row + i); our cse uses r instead of row for row + 1. */
void LiftClearTiles(short x, short y, short h, short unused)
{
    int row;
    short r;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += gMapWidth * row;
    p = gMapShapes + x;
    q = gMapAttrs + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)gMapWidth;
    q += (short)gMapWidth;
    r = row + 1;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)gMapWidth;
    q += (short)gMapWidth;
    r = row + 2;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)gMapWidth;
    q += (short)gMapWidth;
    r = row + 3;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
}

/* Logic/structure match; register allocation of y vs (y >> 3) is swapped
 * (orig: row in $a1, y copy in $t2), 13 insns differ. */
void TallLiftStampTiles(short x, short y, int v, short h, short t)
{
    int row;
    short r;
    short i;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += gMapWidth * row;
    p = gMapShapes + x;
    q = gMapAttrs + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = kTallLiftTopTiles[t + (y & 7)];
        q[0] = q[1] = q[2] = v;
    }
    p += (short)gMapWidth;
    q += (short)gMapWidth;
    for (i = 0; i < 5; i++) {
        if (++r >= h) {
            return;
        }
        if (r >= 0) {
            p[0] = p[1] = p[2] = 8;
            q[0] = q[1] = q[2] = v;
        }
        p += (short)gMapWidth;
        q += (short)gMapWidth;
    }
    if (++r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = kTallLiftBottomTiles[t + (y & 7)];
        if (kTallLiftBottomTiles[y & 7] != 0) {
            q[0] = q[1] = q[2] = v;
        }
    }
}

void LoopLiftUpdate(MapObjs *o, short id)
{
    short i;
    short off;
    short yy;
    short h;

    if ((short)o->flags >= 0) {
        o->unk4 += o->flags;
        if (o->unk4 & 0xFF00) {
            o->unk4 &= 0xFF;
            for (i = 0; i < 8; i++) {
                if (o->h[i] != 0) {
                    o->y[i]--;
                    if (o->y[i] < 0) {
                        o->y[i] = o->step[i] - 1;
                    }
                    off = o->x[i] + o->ty[i] * gMapWidth;
                    h = o->h[i];
                    for (yy = o->y[i] - 0x18; yy < h * 8; yy += o->step[i]) {
                        LiftStampTiles(off, yy, id, h, 0);
                    }
                }
            }
            gTileAttrMoveY[id] = -1;
        } else {
            gTileAttrMoveY[id] = 0;
        }
    } else {
        o->unk4 -= o->flags;
        if (o->unk4 & 0xFF00) {
            o->unk4 &= 0xFF;
            for (i = 0; i < 8; i++) {
                if (o->h[i] != 0) {
                    o->y[i]++;
                    if (o->y[i] >= (short)o->step[i]) {
                        o->y[i] = 0;
                    }
                    off = o->x[i] + o->ty[i] * gMapWidth;
                    h = o->h[i];
                    for (yy = o->y[i] - 0x18; yy < h * 8; yy += o->step[i]) {
                        LiftStampTiles(off, yy, id, h, 1);
                    }
                }
            }
            gTileAttrMoveY[id] = 1;
        } else {
            gTileAttrMoveY[id] = 0;
        }
    }
}

void LoopLiftDraw(MapObjs *o, short arg1)
{
    short i;
    short f;
    short px;
    short py;
    short sy;
    short hh;
    short yy;
    unsigned short h;

    f = o->flags >> 15;
    for (i = 0; i < 8; i++) {
        h = o->h[i];
        if (o->h[i] != 0) {
            px = o->x[i] * 8;
            py = o->ty[i] * 8;
            if (gCameraX < px + 0x45 && !(px - 0x15 > gCameraX + 0x140)) {
                yy = o->y[i] + (short)(f - 0x18);
                hh = h << 3;
                for (; yy < hh + 0x10; yy += o->step[i]) {
                    sy = py + yy;
                    if (sy + 0x27 > gCameraY && !(sy - 0xF > gCameraY + 0xE0)) {
                        LiftDrawClipped(px, sy, py, hh, o->unk6, arg1);
                    }
                }
            }
        }
    }
}

short RopeGetPullOnSurface(short id, Player *p)
{
    int sum;
    short i;
    RopeSeg *r;
    short a;

    if ((p->unk6C & 0xC000) != 0xC000) {
        return 0;
    }
    sum = 0;
    r = p->seg;
    for (i = 0; i <= p->unkA4; i++) {
        if (r->id == id) {
            if (i == 0) {
                a = MathAtan2(r[1].x - r->x, r[1].y - r->y);
                sum += kSinTable[(a - 0x100) & 0x3FF];
                if (r->flags & 0x8000) {
                    a = (r->flags & 0xFF) * 4;
                    if (r->flags & 0x2000) {
                        a -= 0x100;
                    } else {
                        a += 0x100;
                    }
                    sum += kSinTable[a & 0x3FF];
                }
            } else if (r->flags & 0x8000) {
                a = MathAtan2(r[1].x - r->x, r[1].y - r->y);
                sum += kSinTable[(a - 0x100) & 0x3FF];
                a = MathAtan2(r[-1].x - r->x, r[-1].y - r->y);
                sum += kSinTable[(a - 0x100) & 0x3FF];
            }
        }
        r++;
    }
    if (sum == 0) {
        return 0;
    }
    i = p->unk98 - p->unk9A - 4;
    if (i < 0) {
        i = 0;
    }
    if (i >= 0x20) {
        i = 0x20;
    }
    return sum * i / 1024;
}

void LoadLiftApplyLoad(Mover *o, short id, short target)
{
    Player *p;
    short a;
    short d;
    short s;
    short ny;
    RopeSeg *r;

    p = &gPlayer;
    if (p->unk1A == id && (p->flags & 0x1002)) {
        o->unk2 += 8 + (p->unk48 >> 3);
        if ((p->unk6C & 0xC000) == 0xC000) {
            r = &p->seg[p->unkA4];
            a = MathAtan2(r[0].x - r[1].x, r[0].y - r[1].y);
            s = kSinTable[(a - 0x100) & 0x3FF];
            d = p->unk98 - p->unk9A - 4;
            if (d < 0) {
                d = 0;
            }
            if (d >= 0x20) {
                d = 0x20;
            }
            o->unk2 += s * d / 1024;
        }
    }
    o->unk2 += RopeGetPullOnSurface(id, p);
    if (o->unk2 > target) {
        o->unk2 -= 2;
        if (o->unk2 < target) {
            o->unk2 = target;
        }
    } else if (o->unk2 < target) {
        o->unk2 += 2;
        if (o->unk2 > target) {
            o->unk2 = target;
        }
    }
    if (o->unk2 < -o->unkC) {
        o->unk2 = -o->unkC;
    }
    if (o->unk2 > o->unkC) {
        o->unk2 = o->unkC;
    }
}

void LoadLiftMoveTiles(MapObjs *o, short v, short y, short y2, short clear, short yofs)
{
    short i;
    int f;
    short yy;
    short tx;
    short h;

    f = o->unk8;
    for (i = 0; i < 8; i++) {
        if (o->h[i] == 0) {
            continue;
        }
        o->y[i] = y;
        tx = o->x[i] + o->ty[i] * gMapWidth;
        h = o->h[i];
        if (f != 0) {
            if (clear) {
                LiftClearTiles(tx, y2 - yofs, h, 0);
            }
            LiftStampTiles(tx, y - yofs, v, h, 0);
        } else {
            for (yy = y - yofs; yy < h * 8; yy += o->step[i]) {
                if (clear) {
                    LiftClearTiles(tx, y2 + (yy - y), h, 0);
                }
                LiftStampTiles(tx, yy, v, h, 0);
            }
        }
    }
}

void TallLoadLiftMoveTiles(MapObjs *o, short v, short y, short y2, short clear, short yofs)
{
    short i;
    short j;
    short r;
    int row;
    short tx;
    short h;
    unsigned short w;
    unsigned char *p;
    unsigned char *q;

    for (i = 0; i < 8; i++) {
        if (o->h[i] == 0) {
            continue;
        }
        o->y[i] = y;
        tx = o->x[i] + o->ty[i] * gMapWidth;
        w = gMapWidth;
        h = o->h[i];
        if (clear) {
            short off;

            row = (short)(y2 - yofs) >> 3;
            off = tx + w * row;
            p = gMapShapes + off;
            q = gMapAttrs + off;
            r = row;
            for (j = 0; j < 7; j++) {
                if (r >= h) {
                    break;
                }
                if (r >= 0) {
                    p[0] = p[1] = p[2] = 0;
                    q[0] = q[1] = q[2] = 0;
                }
                r++;
                p += (short)gMapWidth;
                q += (short)gMapWidth;
            }
        }
        TallLiftStampTiles(tx, y - yofs, v, h, 0);
    }
}
