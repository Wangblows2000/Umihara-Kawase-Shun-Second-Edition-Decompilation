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

INCLUDE_RODATA("asm/nonmatchings/code_800343B4", D_80010704);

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

void PegRowUpdate(Obj1C0 *p, u8 c)
{
    short i;
    short j;
    short a;
    short b;
    short d;
    u8 v;
    u8 t;
    u16 pos;
    u16 opos;
    u16 thr;
    u16 step;
    u16 mod;
    char flag;
    u8 *q0;
    u8 *q1;
    u8 *r0;
    u8 *r1;
    int off;

    c &= 0xFE;
    for (i = 0; i < 8; i++) {
        if (p->w[i] == 0) {
            continue;
        }
        p->acc[i] += p->spd[i];
        opos = p->pos[i];
        if (p->acc[i] & 0xFF00) {
            p->pos[i] += p->acc[i] >> 8;
            p->acc[i] &= 0xFF;
            while (p->pos[i] >= p->mod[i]) {
                p->pos[i] -= p->mod[i];
            }
        }
        off = p->y[i] * gMapWidth;
        pos = p->pos[i];
        q0 = gMapShapes + off + p->x[i];
        r0 = gMapAttrs + off + p->x[i];
        q1 = q0 + gMapWidth;
        r1 = r0 + gMapWidth;
        thr = p->thr[i];
        step = p->step[i];
        mod = p->mod[i];
        flag = p->flags[i] % 2;
        for (j = 0; j < p->w[i]; j += 2) {
            a = PegGetHeightInline(pos, thr);
            b = PegGetHeightInline(opos, thr);
            d = a - b;
            v = 0;
            if (d != 0) {
                if (d >= 0) {
                    v = c + (flag ^ 1);
                } else {
                    v = c | flag;
                }
            }
            q0[0] = q0[1] = t = kPegUpperTiles[flag][a];
            if (t) {
                r0[0] = r0[1] = v;
            } else {
                r0[0] = r0[1] = 0;
            }
            q1[0] = q1[1] = t = kPegLowerTiles[flag][a];
            if (t) {
                r1[0] = r1[1] = v;
            } else {
                r1[0] = r1[1] = 0;
            }
            pos += step;
            opos += step;
            while (pos >= mod) {
                if ((short)pos >= 0) {
                    pos -= mod;
                } else {
                    pos += mod;
                }
            }
            while (opos >= mod) {
                if ((short)opos >= 0) {
                    opos -= mod;
                } else {
                    opos += mod;
                }
            }
            q0 += 2;
            q1 += 2;
            r0 += 2;
            r1 += 2;
        }
    }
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

/* Three-point sparkle: a POLY_FT3 rotated by a around the sprite centre. */
void PegDrawCap(short x, short y, short a, short idx, u16 col)
{
    POLY_FT3 p;
    short sx;
    short sy;
    short cx;
    short cy;
    short c0;
    short s0;
    short c1;
    short s1;
    short c2;
    short s2;
    POLY_FT3 *d;
    SprDef3 *e;
    short px0;
    short py0;
    short px1;
    short py1;
    short px2;
    short py2;

    if ((unsigned)(gGimmickPrimUsed + 8) < 0x601) {
        sx = gCameraXByDepth[0x20];
        sy = gCameraYByDepth[0x20];
        x += 10;
        SetPolyFT3(&p);
        SetShadeTex(&p, 0);
        SetSemiTrans(&p, 0);
        e = &gSpriteDefs[idx];
        p.r0 = col;
        p.g0 = col;
        p.b0 = col;
        p.clut = e->clut;
        p.tpage = e->tpage;
        cx = e->u + e->w / 2;
        cy = e->v + e->h / 2;
        c0 = kSinTable[(a - 0x100) & 0x3FF];
        s0 = kSinTable[a & 0x3FF];
        c1 = kSinTable[(a + 0x55) & 0x3FF];
        s1 = kSinTable[(a + 0x155) & 0x3FF];
        c2 = kSinTable[(a + 0x1AB) & 0x3FF];
        s2 = kSinTable[(a + 0x2AB) & 0x3FF];
        p.u0 = cx + c0 * 10 / 1024;
        p.v0 = cy + s0 * 10 / 1024;
        p.u1 = cx + c1 * 10 / 1024;
        p.v1 = cy + s1 * 10 / 1024;
        p.u2 = cx + c2 * 10 / 1024;
        p.v2 = cy + s2 * 10 / 1024;
        px0 = (x + c0 * 10 / 1024 - sx) * ((s0 >> 5) + 0x3C0) / 1024 + 0xA0;
        py0 = (y - sy) * ((s0 >> 5) + 0x3C0) / 1024 + 0x70;
        px1 = (x + c1 * 10 / 1024 - sx) * ((s1 >> 5) + 0x3C0) / 1024 + 0xA0;
        py1 = (y - sy) * ((s1 >> 5) + 0x3C0) / 1024 + 0x70;
        px2 = (x + c2 * 10 / 1024 - sx) * ((s2 >> 5) + 0x3C0) / 1024 + 0xA0;
        py2 = (y - sy) * ((s2 >> 5) + 0x3C0) / 1024 + 0x70;
        p.x0 = px0;
        p.y0 = py0;
        p.x1 = px1;
        p.y1 = py1;
        p.x2 = px2;
        p.y2 = py2;
        d = (POLY_FT3 *)(gGimmickPrims + gGimmickPrimUsed);
        *d = p;
        AddPrim(&gOtGimmickCaps[gDrawBufferIndex], d);
        gGimmickPrimUsed += 8;
    }
}

/* sched1 orders the LAUNCH-priority insns here by RTL position, so the
 * `x0 = x + dx0` statement sits between dx1 and sc1 (target order), and it
 * assigns x0, not dx0 (expand_binop swaps `dx0 = x + dx0` to dx0 + x).
 * Camera is element 0x20 of the projection tables. */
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

void PegDrawBody(short x, short y, short h, short a, short idx, short flip)
{
    POLY_FT4 p;
    SprDef4 *s;
    short i;
    short ang;
    short x0;
    short x1;
    short z;
    short lit;
    short sx;
    short sy;
    short sc0;
    short sc1;
    short dx0;
    short dx1;
    short y0;
    short y1;
    short y2;
    short y3;
    u8 col;
    POLY_FT4 *d;

    SetPolyFT4(&p);
    SetShadeTex(&p, 0);
    SetSemiTrans(&p, 0);
    s = (SprDef4 *)&gSpriteDefs[idx];
    p.clut = s->clut;
    p.tpage = s->tpage;
    if (flip) {
        p.u0 = s->u;
        p.v0 = s->v;
        p.u1 = s->u + s->w - 1;
        p.v1 = s->v;
        p.u2 = s->u;
        p.v2 = s->v + s->h - 1;
        p.u3 = s->u + s->w - 1;
        p.v3 = s->v + s->h - 1;
    } else {
        p.u0 = s->u;
        p.v0 = s->v + s->h - 1;
        p.u1 = s->u + s->w - 1;
        p.v1 = s->v + s->h - 1;
        p.u2 = s->u;
        p.v2 = s->v;
        p.u3 = s->u + s->w - 1;
        p.v3 = s->v;
    }
    x += 10;
    sx = gCameraXByDepth[0x20];
    sy = gCameraYByDepth[0x20];
    for (i = 0; i < 3; i++) {
        ang = a + i * 341;
        dx0 = kSinTable[(ang - 0x100) & 0x3FF] * 5 >> 9;
        sc0 = (kSinTable[ang & 0x3FF] >> 5) + 0x3C0;
        dx1 = kSinTable[(ang + 0x55) & 0x3FF] * 5 >> 9;
        x0 = x + dx0;
        sc1 = (kSinTable[(ang + 0x155) & 0x3FF] >> 5) + 0x3C0;
        x1 = x + dx1;
        z = ((sc0 + sc1) >> 6) + 3;
        x0 = ((x0 - sx) * sc0 >> 10) + 0xA0;
        x1 = ((x1 - sx) * sc1 >> 10) + 0xA0;
        if (x0 < x1) {
            lit = LightDotInline(kSinTable[(ang - 0x56) & 0x3FF], -kSinTable[(ang + 0xAA) & 0x3FF]);
            col = lit / 8 + 0x40;
            p.r0 = col;
            p.g0 = col;
            p.b0 = col;
            y0 = ((y - sy) * sc0 >> 10) + 0x70;
            y1 = ((y - sy) * sc1 >> 10) + 0x70;
            y2 = ((y + h - sy) * sc0 >> 10) + 0x70;
            y3 = ((y + h - sy) * sc1 >> 10) + 0x70;
            if ((unsigned)(gGimmickPrimUsed + 10) >= 0x601) {
                return;
            }
            p.x0 = x0;
            p.y0 = y0;
            p.x1 = x1;
            p.y1 = y1;
            p.x2 = x0;
            p.y2 = y2;
            p.x3 = x1;
            p.y3 = y3;
            d = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
            *d = p;
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[z], d);
            gGimmickPrimUsed += 10;
        }
    }
}

/* xs and ys use `<< 3` because the target loads x[i] and y[i] with lhu there
 * (`* 8` gives lh).
 * `ys + 16 - lvl` must be written in that order: fold turns (a + c) - b into
 * a - (b - c), the target's shape, but turns a - (b - c) into (a + c) - b.
 * The compares keep the camera on the right, so the coordinate is computed
 * first. Camera y is gCameraYByDepth[0x20] (array: the lui is split off).
 * The caller passes an unused second argument. */
extern short kPegAngles[];
void PegDrawCap(short x, short y, short a, short idx, u16 col);
void PegDrawBody(short x, short y, short h, short a, short idx, short flip);

void PegRowDraw(Obj1C0 *p, short id)
{
    short i;
    short j;
    short lvl;
    short xs;
    short ys;
    short yy;
    short k;
    u16 pos;
    u16 thr;
    short kstep;
    u16 mod;
    u16 step;

    for (i = 0; i < 8; i++) {
        if (p->w[i] == 0) {
            continue;
        }
        k = i * 3;
        pos = p->pos[i];
        xs = p->x[i] << 3;
        ys = p->y[i] << 3;
        kstep = ((p->x[i] + p->y[i]) & 3) + 1;
        thr = p->thr[i];
        mod = p->mod[i];
        step = p->step[i];
        if (xs + p->w[i] * 8 + 0x15 > gCameraX && xs - 0x15 <= gCameraX + 0x140 &&
            ys + 0x1F > gCameraY && ys - 0xF <= gCameraY + 0xE0) {
            if (!(p->flags[i] & 1)) {
                for (j = 0; j < p->w[i]; j += 2) {
                    lvl = PegGetHeightInline(pos, thr);
                    if (lvl != 0) {
                        PegDrawBody(xs, ys, lvl, kPegAngles[k & 7], p->unk2 + 1, 0);
                        if (ys + lvl - 2 < gCameraYByDepth[0x20]) {
                            PegDrawCap(xs, ys + lvl - 2, kPegAngles[k & 7], p->unk2, 0x40);
                        }
                    }
                    pos += step;
                    while (pos >= mod) {
                        if ((short)pos >= 0) {
                            pos -= mod;
                        } else {
                            pos += mod;
                        }
                    }
                    k += kstep;
                    xs += 16;
                }
            } else {
                for (j = 0; j < p->w[i]; j += 2) {
                    lvl = PegGetHeightInline(pos, thr);
                    if (lvl != 0) {
                        yy = ys + 16 - lvl;
                        PegDrawBody(xs, yy, lvl, kPegAngles[k & 7], p->unk2 + 1, 1);
                        if (ys + 16 - lvl > gCameraYByDepth[0x20]) {
                            PegDrawCap(xs, yy, kPegAngles[k & 7], p->unk2, 0x9D);
                        }
                    }
                    pos += step;
                    while (pos >= mod) {
                        if ((short)pos >= 0) {
                            pos -= mod;
                        } else {
                            pos += mod;
                        }
                    }
                    k += kstep;
                    xs += 16;
                }
            }
        }
    }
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
/* `x = nx` after the AddPrim call gives that copy a later LUID than the a1
 * arg copy, so sched1 fills the gDrawBufferIndex load slot with it and the a1 copy
 * lands before the last `sb ..0x25` (optimize_reg_copy_1 then rewrites the
 * store to a1). Case 1's `sx += w` (a dead biv, deleted by loop.c) keeps sx as
 * CSE's canonical copy for the first wrap test. Case 1's `if (room) {...} else break;` keeps the
 * do-while from being rotated, and `ybot + dh` is hoisted by loop.c into the
 * spilled word. ty in case 1 must not share case 0's register (else the TILE
 * tails cross-jump). Camera x is gCameraXByDepth[0x20]. */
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

int FileCacheReclaim(char *name)
{
    short i;
    int a;
    int b;

    for (i = 0; i < 0x20; i++) {
        if (gFileCacheStates[i] == 2 && strcmp(gFileCacheNames[i], name) == 0) {
            a = gFileCacheBuffers[i];
            b = gFileCacheSizes[i];
            for (; i > 0; i--) {
                gFileCacheBuffers[i] = gFileCacheBuffers[i - 1];
                gFileCacheSizes[i] = gFileCacheSizes[i - 1];
                gFileCacheStates[i] = gFileCacheStates[i - 1];
                strncpy(gFileCacheNames[i], gFileCacheNames[i - 1], 0x20);
            }
            gFileCacheBuffers[0] = a;
            gFileCacheSizes[0] = b;
            gFileCacheStates[0] = 1;
            strncpy(gFileCacheNames[0], name, 0x20);
            return a;
        }
    }
    return 0;
}

int HeapAlloc();
void HeapFree();

static inline int FileCacheEvictInline(void)
{
    short i;

    for (i = 0x1F; i >= 0; i--) {
        if (gFileCacheStates[i] == 2) {
            break;
        }
    }
    if (i >= 0) {
        gFileCacheStates[i] = 0;
        HeapFree(gFileCacheBuffers[i]);
        return 0;
    }
    return 1;
}

int FileCacheAlloc(int size, char *name)
{
    short i;
    int p;

    while (!(p = HeapAlloc(size))) {
        if (FileCacheEvictInline()) {
            return 0;
        }
    }
    for (i = 0; i < 0x20; i++) {
        if (gFileCacheStates[i] == 0) {
            break;
        }
    }
    if (i >= 0x20) {
        return p;
    }
    for (; i > 0; i--) {
        gFileCacheBuffers[i] = gFileCacheBuffers[i - 1];
        gFileCacheSizes[i] = gFileCacheSizes[i - 1];
        gFileCacheStates[i] = gFileCacheStates[i - 1];
        strncpy(gFileCacheNames[i], gFileCacheNames[i - 1], 0x20);
    }
    gFileCacheBuffers[0] = p;
    gFileCacheSizes[0] = size;
    gFileCacheStates[0] = 1;
    strncpy(gFileCacheNames[0], name, 0x20);
    return p;
}

typedef struct {
    int a;
    int b;
} IntPair;

extern int gPlayerGfxFile;
extern short gFileCacheStates[];
extern char gLastFileInfo[];
extern short gMapFileSectors[];
extern int gMapFileSizes[];
extern short gEnemyFileSectors[];
extern int gEnemyFileSizes[];
int gEnemyArchiveSector;
int gMapArchiveSector;

void CdInit();
void CdSetDebug();
void *FileLoad(char *name, void *dest);
void FileRelease();
void *FileLoadPart(char *name, void *dest, int flag);
int CdPosToInt();

static inline void FileCacheClearInline(void)
{
    short i;

    for (i = 0; i < 0x20; i++) {
        gFileCacheStates[i] = 0;
    }
}

void FileSystemInit(void)
{
    int *p;
    short n;
    short i;

    CdInit();
    CdSetDebug(0);
    FileCacheClearInline();
    gPlayerGfxFile = FileLoad("\\U3PLY.BIN;1", 0);

    p = FileLoadPart("\\U3MAP.BIN;1", 0, 0x200);
    gMapArchiveSector = CdPosToInt(gLastFileInfo);
    n = p[0] >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        gMapFileSectors[i] = p[i * 2] / 2048;
        gMapFileSizes[i] = p[i * 2 + 1];
    }
    FileRelease(p);

    p = FileLoadPart("\\U3TEKI.BIN;1", 0, 0x200);
    gEnemyArchiveSector = CdPosToInt(gLastFileInfo);
    n = p[0] >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        gEnemyFileSectors[i] = p[i * 2] / 2048;
        gEnemyFileSizes[i] = p[i * 2 + 1];
    }
    FileRelease(p);
}
