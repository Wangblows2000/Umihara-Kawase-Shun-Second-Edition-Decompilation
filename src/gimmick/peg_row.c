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
