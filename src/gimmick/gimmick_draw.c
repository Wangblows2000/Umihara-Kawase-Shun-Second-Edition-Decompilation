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


/* `semi` is always 0, so the first arm of its test never runs.
 * Evidence in the target: the 2nd AddPrim address is `addu a0,s1,a0` (base
 * first). For a constant array base loaded in the same block, cse swaps that
 * to index-first (as in the 1st AddPrim) unless a join label stands between
 * the base (`ot`) and the address, yet no branch is left there. Most likely the
 * original tested a variable that only cse2 could prove constant, i.e. one set
 * to the same value on both paths of the first if. That it is a semi-
 * transparency flag, and the body of the dead arm (ABR 1 in the tpage), are
 * inferred; any other value there gives the same bytes. */
void LiftDrawFrontSprite(short x, short y, short idx, short dy, short h, int flags)
{
    SPRT s;
    short c;
    short semi;
    SPRT *d;
    OTBUF *ot;

    c = 1;
    semi = 0;
    if (flags & 1) {
        c = 5;
        semi = 0;
    }
    if ((unsigned)(gGimmickPrimUsed + 8) < 0x601) {
        SetSprt(&s);
        SetShadeTex(&s, 1);
        SetSemiTrans(&s, semi);
        s.clut = GetClut(c << 4, 0x1E2);
        s.x0 = x + gSpriteDefs[idx].x;
        s.y0 = dy + (y + gSpriteDefs[idx].y);
        s.u0 = gSpriteDefs[idx].u;
        s.v0 = dy + gSpriteDefs[idx].v;
        s.w = gSpriteDefs[idx].w;
        s.h = h;
        d = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
        *d = s;
        AddPrim(&gOtLiftFront[gDrawBufferIndex], d);
        gGimmickPrimUsed += 5;
        ot = gOtLiftFront;
        d = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
        if (semi) {
            SetDrawMode(d, 0, 0, gSpriteDefs[idx].tpage | 0x20, 0);
        } else {
            SetDrawMode(d, 0, 0, gSpriteDefs[idx].tpage, 0);
        }
        AddPrim(&ot[gDrawBufferIndex], d);
        gGimmickPrimUsed += 3;
    }
}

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

/* `ot = gOtLiftFront` (a user variable set in the inner loop) is what keeps
 * loop.c from hoisting the base out of branch 1's outer loop; v = vy is the
 * extra live value behind the 0xA8 frame. */
void LiftDrawFrontWall(short x, short y, short w, short h, int flags)
{
    SPRT s;
    short ty;
    short tx;
    short ux;
    short vy;
    short ub;
    short vb;
    short c;
    short n;
    short i;
    short j;
    short cw;
    short rh;
    short u;
    short v;
    SPRT *d;
    OTBUF *ot;

    if (flags & 1) {
        ub = 0x60;
        vb = 0;
        c = 0xD;
    } else {
        ub = 0;
        vb = 0;
        c = 0xE;
    }
    tx = x;
    while (tx < 0) {
        tx += 0x60;
    }
    ty = y;
    while (ty < 0) {
        ty += 0x50;
    }
    n = (short)((tx + w) / 96 - tx / 96 + 1) * (short)((ty + h) / 80 - ty / 80 + 1);
    ux = tx % 96;
    vy = ty % 80;
    tx = tx / 96;
    v = vy;
    ty = ty / 80;
    if ((unsigned)(gGimmickPrimUsed + n * 5 + 3) < 0x601) {
        SetSprt(&s);
        SetShadeTex(&s, 1);
        SetSemiTrans(&s, 0);
        s.clut = GetClut(0, c + 0x1E2);
        if (gWallPatternMode != 2) {
            rh = 0x50 - vy;
            s.v0 = vb + v;
            for (j = 0; j < h; j += rh, rh = 0x50, ty++) {
                s.y0 = y + j - gCameraY;
                if (j + rh < h) {
                    s.h = rh;
                } else {
                    s.h = h - j;
                }
                if (gWallPatternMode && (ty & 1)) {
                    u = ux + 0x30;
                    while (u >= 0x60) {
                        u -= 0x60;
                    }
                } else {
                    u = ux;
                }
                cw = 0x60 - u;
                s.u0 = ub + u;
                for (i = 0; i < w; i += cw, cw = 0x60) {
                    s.x0 = x + i - gCameraX;
                    if (i + cw < w) {
                        s.w = cw;
                    } else {
                        s.w = w - i;
                    }
                    ot = gOtLiftFront;
                    d = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
                    *d = s;
                    AddPrim(&ot[gDrawBufferIndex], d);
                    gGimmickPrimUsed += 5;
                    s.u0 = ub;
                }
                s.v0 = vb;
            }
        } else {
            cw = 0x60 - ux;
            s.u0 = ub + ux;
            for (i = 0; i < w; i += cw, cw = 0x60, tx++) {
                s.x0 = x + i - gCameraX;
                if (i + cw < w) {
                    s.w = cw;
                } else {
                    s.w = w - i;
                }
                if (tx & 1) {
                    v = vy + 0x28;
                    while (v >= 0x50) {
                        v -= 0x50;
                    }
                } else {
                    v = vy;
                }
                rh = 0x50 - v;
                s.v0 = vb + v;
                for (j = 0; j < h; j += rh, rh = 0x50) {
                    s.y0 = y + j - gCameraY;
                    if (j + rh < h) {
                        s.h = rh;
                    } else {
                        s.h = h - j;
                    }
                    d = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
                    *d = s;
                    AddPrim(&gOtLiftFront[gDrawBufferIndex], d);
                    gGimmickPrimUsed += 5;
                    s.v0 = vb;
                }
                s.u0 = ub;
            }
        }
        d = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
        SetDrawMode(d, 0, 0, GetTPage(1, 0, 0x200, 0x100), 0);
        AddPrim(&gOtLiftFront[gDrawBufferIndex], d);
        gGimmickPrimUsed += 3;
    }
}

extern OTBUF gOtLiftSides[];

/* Shaded side walls of a water block: up to four quads between the front face
 * and its 56/64 projection. ox/oy hold the camera origin, sx/sy the screen
 * origin. oy is reused as the texture offset of the vertical walls: the target
 * keeps both values in a3, and a separate variable gets another register. That
 * the original reused this variable is inferred from that. */
void LiftDrawSides(short x, short y, short w, short h, int flags)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short c;
    short nl;
    short nr;
    short nt;
    short nb;
    short fl;
    short fr;
    short ft;
    short fb;
    short ox;
    short oy;
    short sx, sy;

    c = 0xE;
    if (flags & 1) {
        c = 0xD;
    }
    SetPolyFT4(&p);
    SetShadeTex(&p, 0);
    SetSemiTrans(&p, 0);
    p.clut = GetClut(c << 4, 0x1E2);
    p.tpage = GetTPage(0, 0, 0x200, 0);
    ox = gCameraCenterX[0];
    oy = gCameraCenterY[0];
    sx = gCameraCenterX[0] - 0xA0;
    sy = gCameraCenterY[0] - 0x70;
    nl = x - sx;
    nr = x + w - sx;
    nt = y - sy;
    nb = y + h - sy;
    fl = (x - ox) * 56 / 64 + 0xA0;
    fr = (x + w - ox) * 56 / 64 + 0xA0;
    ft = (y - oy) * 56 / 64 + 0x70;
    fb = (y + h - oy) * 56 / 64 + 0x70;
    p.u0 = 0;
    p.v0 = 0x40;
    p.u1 = w - 1;
    p.v1 = 0x40;
    p.u2 = 0;
    p.v2 = 0x4F;
    p.u3 = w - 1;
    p.v3 = 0x4F;
    if (nt >= 0x70 && (unsigned)(gGimmickPrimUsed + 10) < 0x601) {
        p.r0 = 0x9D;
        p.g0 = 0x9D;
        p.b0 = 0x9D;
        p.x0 = nl;
        p.y0 = nt;
        p.x1 = nr;
        p.y1 = nt;
        p.x2 = fl;
        p.y2 = ft;
        p.x3 = fr;
        p.y3 = ft;
        q = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *q = p;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], q);
        gGimmickPrimUsed += 10;
    }
    if (nb < 0x71 && (unsigned)(gGimmickPrimUsed + 10) < 0x601) {
        p.r0 = 0x40;
        p.g0 = 0x40;
        p.b0 = 0x40;
        p.x0 = nr;
        p.y0 = nb;
        p.x1 = nl;
        p.y1 = nb;
        p.x2 = fr;
        p.y2 = fb;
        p.x3 = fl;
        p.y3 = fb;
        q = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *q = p;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], q);
        gGimmickPrimUsed += 10;
    }
    oy = y & 0xF;           /* now the texture offset */
    p.u0 = oy;
    p.v0 = 0x40;
    p.u1 = oy + h - 1;
    p.v1 = 0x40;
    p.u2 = oy;
    p.v2 = 0x4F;
    p.u3 = oy + h - 1;
    p.v3 = 0x4F;
    if (nl >= 0xA0 && (unsigned)(gGimmickPrimUsed + 10) < 0x601) {
        p.r0 = 0x6E;
        p.g0 = 0x6E;
        p.b0 = 0x6E;
        p.x0 = nl;
        p.y0 = nt;
        p.x1 = nl;
        p.y1 = nb;
        p.x2 = fl;
        p.y2 = ft;
        p.x3 = fl;
        p.y3 = fb;
        q = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *q = p;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], q);
        gGimmickPrimUsed += 10;
    }
    if (nr < 0xA1 && (unsigned)(gGimmickPrimUsed + 10) < 0x601) {
        p.r0 = 0x40;
        p.g0 = 0x40;
        p.b0 = 0x40;
        p.x0 = nr;
        p.y0 = nb;
        p.x1 = nr;
        p.y1 = nt;
        p.x2 = fr;
        p.y2 = fb;
        p.x3 = fr;
        p.y3 = ft;
        q = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *q = p;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], q);
        gGimmickPrimUsed += 10;
    }
}


/* Water-surface strip: three 16px quads, alternating near/far edges. */
void LiftDrawSpikes(short x, short y, short w, short k)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short i;
    short y0;
    short y1;
    short sx;
    short sy;
    short fx;
    short fy;
    short xr;
    short xx;
    short ax0, ay0, ax1, ay1, ax2, ay2, ax3, ay3;

    if (k < 0) {
        return;
    }
    if (k > 16) {
        k = 16;
    }
    SetPolyFT4(&p);
    SetShadeTex(&p, 1);
    SetSemiTrans(&p, 0);
    p.clut = GetClut(0x70, 0x1E2);
    p.tpage = GetTPage(0, 0, 0x200, 0);
    y0 = y - 0x10;
    y1 = y0 + k;
    p.u0 = 0;
    p.v0 = 0x50;
    p.u1 = 0xF;
    p.v1 = 0x50;
    p.u2 = 0;
    p.v2 = k + 0x4F;
    p.u3 = 0xF;
    p.v3 = k + 0x4F;
    sx = gCameraCenterX[0];
    fx = gCameraCenterX[0];
    sy = gCameraCenterY[0];
    fy = gCameraCenterY[0];
    for (xx = x, i = 0; i < 3; i++, xx += 16) {
        xr = xx + 16;
        if ((unsigned)(gGimmickPrimUsed + 10) < 0x601) {
            if (i & 1) {
                ax0 = ax2 = (xx - fx) * 56 / 64 + 0xA0;
                ay0 = (y0 - fy) * 56 / 64 + 0x70;
                ay2 = (y1 - fy) * 56 / 64 + 0x70;
                ax1 = ax3 = xr - (short)(sx - 0xA0);
                ay1 = y0 - (short)(sy - 0x70);
                ay3 = y1 - (short)(sy - 0x70);
            } else {
                ax0 = ax2 = xx - (short)(sx - 0xA0);
                ay0 = y0 - (short)(sy - 0x70);
                ay2 = y1 - (short)(sy - 0x70);
                ax1 = ax3 = (xr - fx) * 56 / 64 + 0xA0;
                ay1 = (y0 - fy) * 56 / 64 + 0x70;
                ay3 = (y1 - fy) * 56 / 64 + 0x70;
            }
            p.x0 = ax0;
            p.y0 = ay0;
            p.x1 = ax1;
            p.y1 = ay1;
            p.x2 = ax2;
            p.y2 = ay2;
            p.x3 = ax3;
            p.y3 = ay3;
            q = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
            *q = p;
            AddPrim(&gOtLiftSpikes[gDrawBufferIndex], q);
            gGimmickPrimUsed += 10;
        }
    }
}

void LiftDrawClipped(short x, short y, short top, short hgt, short idx, short arg)
{
    short n;
    short w;
    short yy;
    short k;
    short dy;

    n = gSpriteDefs[idx].pad6;
    w = gSpriteDefs[idx].w;
    yy = y;
    if (y < top) {
        n -= top - y;
        yy = top;
    }
    if (yy + n > top + hgt) {
        n = top + hgt - yy;
    }
    dy = yy - y;
    if (n > 0) {
        LiftDrawFrontSprite(x - (short)(gCameraCenterX[0] - 0xA0), yy - (short)(gCameraCenterY[0] - 0x70) - dy, idx,
                      dy, n, arg);
        LiftDrawFrontWall(x, yy, w, n, arg);
        LiftDrawSides(x, yy, w, n, arg);
    }
    if (gTileAttrFlags[arg] & 4) {
        if (yy == y) {
            k = (short)(top + hgt + 0x10) - yy;
            if (k > 0) {
                LiftDrawSpikes(x, yy, w, k);
            }
        }
    }
}

/* Rotating 16-slat cylinder: each visible slat is drawn as h-tall strips of
 * the 96x80 water texture, shaded by its normal. */
void PistonDrawBody(short x, short y, short h, short v, short ang, short flags)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short vo;
    short ub;
    short vb;
    short c;
    short cx;
    short cy;
    short i;
    short a;
    short xa;
    short xb;
    short z1;
    short z2;
    short x1;
    short x3;
    short x0;
    short x2;
    short depth;
    short s;
    short nx;
    short ny;
    short col;
    short ucol;
    short vt;
    short row;
    short j;
    short rh;
    short yy;
    short y0;
    short y1;
    short y2;
    short y3;
    short u;

    if (flags & 1) {
        ub = 0x60;
        vb = 0;
        c = 0xD;
    } else {
        ub = 0;
        vb = 0;
        c = 0xE;
    }
    SetPolyFT4(&p);
    SetShadeTex(&p, 0);
    SetSemiTrans(&p, 0);
    p.clut = GetClut(0, c + 0x1E2);
    p.tpage = GetTPage(1, 0, 0x200, 0x100);
    cx = gCameraCenterX[0];
    cy = gCameraCenterY[0];
    vo = v;
    x += 0x18;
    while ((unsigned short)v >= 0x50) {
        if (v >= 0) {
            v %= 0x50;
        } else {
            v += 0x50;
        }
    }
    for (i = 0; i < 16; i++) {
        a = ang + i * 64;
        xa = x + kSinTable[(a - 0x100) & 0x3FF] * 24 / 1024;
        z1 = (kSinTable[a & 0x3FF] >> 4) + 0x3C0;
        xb = x + kSinTable[(a - 0xC0) & 0x3FF] * 24 / 1024;
        z2 = (kSinTable[(a + 0x40) & 0x3FF] >> 4) + 0x3C0;
        x0 = x2 = ((xa - cx) * z1 >> 10) + 0xA0;
        x1 = x3 = ((xb - cx) * z2 >> 10) + 0xA0;
        depth = ((z1 + z2) >> 6) + 3;
        if (x0 < x1) {
            nx = kSinTable[(a - 0xE0) & 0x3FF];
            ny = -kSinTable[(a + 0x20) & 0x3FF];
            s = -(nx * 373 + ny * 592) / 1024;
            if (s < 0) {
                s = 0;
            }
            col = s / 8 + 0x40;
            p.r0 = col;
            p.g0 = col;
            p.b0 = col;
            ucol = (i & 7) * 12;
            vt = v;
            if (gWallPatternMode == 2 && (i & 8)) {
                vt += 0x28;
                while (vt >= 0x50) {
                    vt -= 0x50;
                }
            }
            if (vo >= 0) {
                row = vo / 80;
            } else {
                row = (vo - 0x4F) / 80;
            }
            for (j = 0; j < h; j += rh, vt = 0) {
                rh = 0x50 - vt;
                if (j + rh > h) {
                    rh = h - j;
                }
                yy = y + j;
                y0 = ((yy - cy) * z1 >> 10) + 0x70;
                y1 = ((yy - cy) * z2 >> 10) + 0x70;
                y2 = ((yy + rh - cy) * z1 >> 10) + 0x70;
                y3 = ((yy + rh - cy) * z2 >> 10) + 0x70;
                if ((unsigned)(gGimmickPrimUsed + 10) >= 0x601) {
                    break;
                }
                p.x0 = x0;
                p.y0 = y0;
                p.x1 = x1;
                p.y1 = y1;
                p.x2 = x2;
                p.y2 = y2;
                p.x3 = x3;
                p.y3 = y3;
                if (gWallPatternMode == 1 && (row & 1)) {
                    u = ucol + 0x30;
                    while (u >= 0x60) {
                        u -= 0x60;
                    }
                } else {
                    u = ucol;
                }
                p.u0 = ub + u;
                p.v0 = vb + vt;
                p.u1 = ub + u + 0xB;
                p.v1 = vb + vt;
                p.u2 = ub + u;
                p.v2 = vb + vt + rh - 1;
                p.u3 = ub + u + 0xB;
                p.v3 = vb + vt + rh - 1;
                q = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
                *q = p;
                row++;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[depth], q);
                gGimmickPrimUsed += 10;
            }
        }
    }
}

/* ang is an int; only the cos index narrows it to short. With a short ang the
 * s-registers of x/ang/sx rotate (found with decomp-permuter). */
void PistonDrawCap(short x, short y, int ang, short idx, short shade)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short x0, x1, x2, x3;
    short y0, y2;
    short sx;
    short sy;
    SprDefS *d;
    short s;
    short ny;
    short c;
    short cu;
    short cv;

    if ((unsigned)(gGimmickPrimUsed + 10) < 0x601) {
        sx = gCameraCenterX[0];
        sy = gCameraCenterY[0];
        SetPolyFT4(&p);
        SetShadeTex(&p, 0);
        SetSemiTrans(&p, 0);
        d = (SprDefS *)&gSpriteDefs[idx];
        p.r0 = shade;
        p.g0 = shade;
        p.b0 = shade;
        p.clut = d->clut;
        p.tpage = d->tpage;
        cu = d->u + d->w / 2;
        cv = d->v + d->h / 2;
        s = kSinTable[ang & 0x3FF] / 32;
        c = kSinTable[((short)ang + 0x100) & 0x3FF] / 32;
        p.u0 = cu - s;
        p.v0 = cv - c;
        p.u1 = cu + c;
        p.v1 = cv - s;
        p.u2 = cu - c;
        p.v2 = cv + s;
        p.u3 = cu + s;
        p.v3 = cv + c;
        x0 = x - sx + 0xA0;
        x1 = x - sx + 0xCE;
        x2 = (x - sx) * 58 / 64 + 0xA0;
        x3 = (x + 0x2E - sx) * 58 / 64 + 0xA0;
        y0 = y - sy + 0x70;
        y2 = (y - sy) * 58 / 64 + 0x70;
        p.y1 = p.y0 = y0;
        p.y3 = p.y2 = y2;
        p.x0 = x0;
        p.x1 = x1;
        p.x2 = x2;
        p.x3 = x3;
        q = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *q = p;
        AddPrim(&gOtGimmickCaps[gDrawBufferIndex], q);
        gGimmickPrimUsed += 10;
    }
}
