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

unsigned char *D_8007F310;
unsigned char *D_8007F318;
short D_8007F364;
short D_8007F388;
short D_8007F38A;
short D_8007F40C;
short D_8007F40E;
int *D_8007F418;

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

extern short D_8007F3D4; /* camera x? */
extern short D_8007F3D6; /* camera y? */

void func_80032678(short, short, short, short, int, short);
int func_8001AD60();
short func_80038DDC();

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

extern ObjHead D_80081430;
extern short D_8007F630[];
void func_80033DEC(Obj3B4 *, short, short);
void func_80034010(Obj3B4 *, short, short, short, short, short);
void func_80034220(Obj3B4 *, short, short, short, short, short);

static inline int func_800343B4_hit(ObjHead *o)
{
    ObjHead tmp;

    if (o->flags & 0x2000) {
        return 0;
    }
    tmp = *o;
    return func_8001AD60(&tmp) & 1;
}

void func_800343B4(Obj3B4 *p, short id, short lim)
{
    short d;
    short y;
    short y0;

    func_80033DEC(p, id, p->unkA);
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
        func_80034010(p, id, y, y0, d, lim);
    } else {
        func_80034220(p, id, y, y0, d, lim);
    }
    if (d != 0 && func_800343B4_hit(&D_80081430)) {
        if (id < 0x48) {
            func_80034010(p, id, y0, y, d, lim);
        } else {
            func_80034220(p, id, y0, y, d, lim);
        }
        p->unk2 = 0;
        d = 0;
    }
    D_8007F630[id] = d;
}

void func_800346C4(Obj8 *p, short s, short yoff)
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
            if (D_8007F3D4 < x + 0x45 && x - 0x15 <= D_8007F3D4 + 0x140) {
                if (w != 0) {
                    y = ty + p->unk4E[i] - yoff;
                    if (D_8007F3D6 < y + 0x27 && y - 0xF <= D_8007F3D6 + 0xE0) {
                        func_80032678(x, y, ty, e * 8, p->unk6, s);
                    }
                } else {
                    h = e * 8;
                    for (off = p->unk4E[i] - yoff; off < h + 0x10; off += p->unk3E[i]) {
                        y = ty + off;
                        if (y + 0x27 > D_8007F3D6 && y - 0xF <= D_8007F3D6 + 0xE0) {
                            func_80032678(tx, y, ty, h, p->unk6, s);
                        }
                    }
                }
            }
        }
    }
}

void func_800348E8(Obj8 *p, short s, short yoff)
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
            if (D_8007F3D4 < x + 0x2D && x - 0x15 <= D_8007F3D4 + 0x140) {
                y = ty + p->unk4E[i] - yoff;
                if (D_8007F3D6 < y + 0x3F && y - 0xF <= D_8007F3D6 + 0xE0) {
                    func_80032678(x, y, ty, e * 8, p->unk6, s);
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

extern short D_8007F630[];

static inline short osc_step(Osc *p)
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

void func_80034A04(ObjA04 *p, short n)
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

    d = osc_step(&p->o);
    D_8007F630[n] = -d;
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
            idx = p->unk22[i] + (p->unk32[i] + r) * D_8007F388;
            q = D_8007F310 + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = a;
            q = D_8007F318 + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = b;
        }
    }
}

void func_80034C1C(ObjA04 *p, short n)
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

    d = osc_step(&p->o);
    D_8007F630[n] = d;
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
            idx = p->unk22[i] + (p->unk32[i] + p->unk12[i] - 1 - r) * D_8007F388;
            q = D_8007F310 + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = a;
            q = D_8007F318 + idx;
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

extern short D_8007F350;
extern short D_800A40F8;
void func_80032880(short, short, short, short, short, short);
void func_80032EF8(short, short, int, short, int);

#ifdef NON_MATCHING
/* 5 insns: only the y sign-extension is scheduled before the D_8007F3D6 load.
 * Writing `y + h + 0xF > D_8007F3D6` fixes the schedule but y then loses s0
 * to c (global priority 36/28 vs 12/9; target needs y live <= 27 insns). */
void func_80034E38(ObjE38 *p, short s)
{
    short i;
    short x;
    short y;
    short h;
    short c;
    int e;
    u16 ty;

    if (p->unk6 == 0) {
        return;
    }
    for (i = 0; i < 8; i++) {
        e = (u16)p->unk12[i];
        if (p->unk12[i] != 0) {
            ty = p->unk32[i] * 8;
            y = (ty + p->unk8) - (short)(p->unk6 + 1);
            x = p->unk22[i] * 8;
            if (D_8007F3D4 < x + 0x45 && x - 0x15 <= D_8007F3D4 + 0x140) {
                h = e * 8;
                if (p->unk6 < p->unk8 - h) {
                    continue;
                }
                if (D_8007F3D6 < y + h + 0xF && y - 0xF <= D_8007F3D6 + 0xE0) {
                    c = (u16)D_8007F350 * 4;
                    func_80032880(x, y, ty + h - y, 0, c, s);
                    if (D_800A40F8 < y) {
                        func_80032EF8(x, y, c, p->unk10, 0x9D);
                    }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_80034E38);
#endif

void func_80034FF0(ObjE38 *p, short s)
{
    short i;
    short x;
    int y;
    short h;
    short c;
    int e;
    int ty;

    if (p->unk6 == 0) {
        return;
    }
    for (i = 0; i < 8; i++) {
        e = (u16)p->unk12[i];
        if (p->unk12[i] != 0) {
            ty = (u16)p->unk32[i];
            y = (u16)p->unk6 + (ty * 8 - ((u16)p->unk8 - e * 8));
            x = p->unk22[i] * 8;
            if (D_8007F3D4 < x + 0x45 && x - 0x15 <= D_8007F3D4 + 0x140) {
                h = e * 8;
                if (p->unk6 < p->unk8 - h) {
                    continue;
                }
                if ((short)y + 0xF > D_8007F3D6 && (short)(ty * 8) - 0xF <= D_8007F3D6 + 0xE0) {
                    c = -((u16)D_8007F350 * 4);
                    func_80032880(x, ty * 8, y - ty * 8, ty * 8 - y, c, s);
                    if ((short)y < D_800A40F8) {
                        func_80032EF8(x, y - 1, c, p->unk10, 0x40);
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

u8 *D_8007F2A0[2];
u8 *D_8007F2A8[2];

static inline short func_800351C0_lvl(short a, short b)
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

void func_800351C0(Obj1C0 *p, u8 c)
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
        off = p->y[i] * D_8007F388;
        pos = p->pos[i];
        q0 = D_8007F310 + off + p->x[i];
        r0 = D_8007F318 + off + p->x[i];
        q1 = q0 + D_8007F388;
        r1 = r0 + D_8007F388;
        thr = p->thr[i];
        step = p->step[i];
        mod = p->mod[i];
        flag = p->flags[i] % 2;
        for (j = 0; j < p->w[i]; j += 2) {
            a = func_800351C0_lvl(pos, thr);
            b = func_800351C0_lvl(opos, thr);
            d = a - b;
            v = 0;
            if (d != 0) {
                if (d >= 0) {
                    v = c + (flag ^ 1);
                } else {
                    v = c | flag;
                }
            }
            q0[0] = q0[1] = t = D_8007F2A0[flag][a];
            if (t) {
                r0[0] = r0[1] = v;
            } else {
                r0[0] = r0[1] = 0;
            }
            q1[0] = q1[1] = t = D_8007F2A8[flag][a];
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

extern short D_800A4030[];
extern short D_800A40B8[];
typedef struct {
    short x, y, w, h;
    u16 u, v;
    u16 tpage, clut;
} SprDef3;

extern SprDef3 D_80080390[];
extern short D_8006A0D8[];
extern short D_800A4070;
extern OTBUF D_8007FCB0[];
int *D_8007F408;

void func_80055CB4();
void func_80055C84();
void func_80055C54();
void func_80055BD4();

/* Three-point sparkle: a POLY_FT3 rotated by a around the sprite centre. */
void func_80035560(short x, short y, short a, short idx, u16 col)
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

    if ((unsigned)(D_8007F40C + 8) < 0x601) {
        sx = D_800A4030[0x20];
        sy = D_800A40B8[0x20];
        x += 10;
        func_80055CB4(&p);
        func_80055C84(&p, 0);
        func_80055C54(&p, 0);
        e = &D_80080390[idx];
        p.r0 = col;
        p.g0 = col;
        p.b0 = col;
        p.clut = e->clut;
        p.tpage = e->tpage;
        cx = e->u + e->w / 2;
        cy = e->v + e->h / 2;
        c0 = D_8006A0D8[(a - 0x100) & 0x3FF];
        s0 = D_8006A0D8[a & 0x3FF];
        c1 = D_8006A0D8[(a + 0x55) & 0x3FF];
        s1 = D_8006A0D8[(a + 0x155) & 0x3FF];
        c2 = D_8006A0D8[(a + 0x1AB) & 0x3FF];
        s2 = D_8006A0D8[(a + 0x2AB) & 0x3FF];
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
        d = (POLY_FT3 *)(D_8007F408 + D_8007F40C);
        *d = p;
        func_80055BD4(&D_8007FCB0[D_8007F364], d);
        D_8007F40C += 8;
    }
}

#ifdef NON_MATCHING
/* 2 aligned: the x0 `x + dx0` add must come before sc0's +0x3C0. With
 * `dx0 = x + (...)` (old draft, 4) the add is emitted at dx0's statement and
 * sched1 (all LAUNCH-priority ties, so RTL order) keeps it before the next
 * table address; adding x inside x0 (int dx0) fixes that, but z's sign
 * extension of sc0 (combined into the +0x3C0) is emitted earlier. Moving z
 * after x0/x1 fixes that and breaks the subu/sll order. Camera is element 0x20
 * of the projection tables. */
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

void func_80055CD4();

static inline short func_80035998_lit(short a, short b)
{
    short r = -(a * 373 + b * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}

void func_80035998(short x, short y, short h, short a, short idx, short flip)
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
    int dx0;
    int dx1;
    short y0;
    short y1;
    short y2;
    short y3;
    u8 col;
    POLY_FT4 *d;

    func_80055CD4(&p);
    func_80055C84(&p, 0);
    func_80055C54(&p, 0);
    s = (SprDef4 *)&D_80080390[idx];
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
    sx = D_800A4030[0x20];
    sy = D_800A40B8[0x20];
    for (i = 0; i < 3; i++) {
        ang = a + i * 341;
        dx0 = D_8006A0D8[(ang - 0x100) & 0x3FF] * 5 >> 9;
        sc0 = (D_8006A0D8[ang & 0x3FF] >> 5) + 0x3C0;
        dx1 = D_8006A0D8[(ang + 0x55) & 0x3FF] * 5 >> 9;
        sc1 = (D_8006A0D8[(ang + 0x155) & 0x3FF] >> 5) + 0x3C0;
        z = ((sc0 + sc1) >> 6) + 3;
        x0 = (((short)(x + dx0) - sx) * sc0 >> 10) + 0xA0;
        x1 = (((short)(x + dx1) - sx) * sc1 >> 10) + 0xA0;
        if (x0 < x1) {
            lit = func_80035998_lit(D_8006A0D8[(ang - 0x56) & 0x3FF], -D_8006A0D8[(ang + 0xAA) & 0x3FF]);
            col = lit / 8 + 0x40;
            p.r0 = col;
            p.g0 = col;
            p.b0 = col;
            y0 = ((y - sy) * sc0 >> 10) + 0x70;
            y1 = ((y - sy) * sc1 >> 10) + 0x70;
            y2 = ((y + h - sy) * sc0 >> 10) + 0x70;
            y3 = ((y + h - sy) * sc1 >> 10) + 0x70;
            if ((unsigned)(D_8007F40C + 10) >= 0x601) {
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
            d = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
            *d = p;
            func_80055BD4(&D_8007FC30[D_8007F364].ot[z], d);
            D_8007F40C += 10;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_80035998);
#endif

#ifdef NON_MATCHING
/* 89 insns: p in t1 vs t0 (w[i] in t0 vs a3). fold reassociates the compare's
 * ys-(lvl-16) to (ys+16)-lvl (orig: addiu lvl,-16 then subu, no sext); the
 * (short) cast fixes yy only. Both loops differ only in flip/offset/colour,
 * so the original may be one inline helper (args stop fold). Stack slots fixed by declaring kstep after thr. */
extern short D_800696B8[];
void func_80035560(short x, short y, short a, short idx, u16 col);
void func_80035998(short x, short y, short h, short a, short idx, short flip);

void func_80035E94(Obj1C0 *p)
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
        xs = (u16)p->x[i] * 8;
        ys = (u16)p->y[i] * 8;
        kstep = (((u16)p->x[i] + (u16)p->y[i]) & 3) + 1;
        thr = p->thr[i];
        mod = p->mod[i];
        step = p->step[i];
        if (D_8007F3D4 < (short)((u16)p->x[i] * 8) + p->w[i] * 8 + 0x15 && (short)((u16)p->x[i] * 8) - 0x15 <= D_8007F3D4 + 0x140 &&
            D_8007F3D6 < ys + 0x1F && ys - 0xF <= D_8007F3D6 + 0xE0) {
            if (!(p->flags[i] & 1)) {
                for (j = 0; j < p->w[i]; j += 2) {
                    lvl = func_800351C0_lvl(pos, thr);
                    if (lvl != 0) {
                        func_80035998(xs, ys, lvl, D_800696B8[k & 7], p->unk2 + 1, 0);
                        if (ys + lvl - 2 < D_800A40F8) {
                            func_80035560(xs, ys + lvl - 2, D_800696B8[k & 7], p->unk2, 0x40);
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
                    lvl = func_800351C0_lvl(pos, thr);
                    if (lvl != 0) {
                        yy = ys - (short)(lvl - 16);
                        func_80035998(xs, yy, lvl, D_800696B8[k & 7], p->unk2 + 1, 1);
                        if (D_800A40F8 < ys - (lvl - 16)) {
                            func_80035560(xs, yy, D_800696B8[k & 7], p->unk2, 0x9D);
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
#else
INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_80035E94);
#endif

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

short D_8007F410; /* water mode */
short D_8007F412; /* water base level */
WSpr *D_8007F414; /* water sprite */
short D_8007F41C; /* water level */
short D_8007F41E; /* previous water level */
extern short D_800696C8[];
extern short D_800A4030[];
extern OTBUF D_8007FCE4[];
short func_8002302C(short a, short *m);
void func_80055D34();
/* `x = nx` after the AddPrim call gives that copy a later LUID than the a1
 * arg copy, so sched1 fills the D_8007F364 load slot with it and the a1 copy
 * lands before the last `sb ..0x25` (optimize_reg_copy_1 then rewrites the
 * store to a1). Case 1's `sx += w` (a dead biv, deleted by loop.c) keeps sx as
 * CSE's canonical copy for the first wrap test. Case 1's `if (room) {...} else break;` keeps the
 * do-while from being rotated, and `ybot + dh` is hoisted by loop.c into the
 * spilled word. ty in case 1 must not share case 0's register (else the TILE
 * tails cross-jump). Camera x is D_800A4030[0x20]. */
void func_80055CD4();

void func_8003631C(void)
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

    D_8007F41E = D_8007F41C;
    switch (D_8007F410) {
    case 0:
        h = D_8007F414->h;
        w = D_8007F414->w;
        D_8007F41C = D_8007F412;
        sy = (D_8007F412 - D_800A40F8) * 72 / 64 + 0x70;
        if (sy >= 0xE1) {
            return;
        }
        sx = D_800A4030[0x20] * 72 / 64;
        x = sx;
        while ((u16)x >= (u16)w) {
            if (x >= 0) {
                x = x % w;
            } else {
                x = w - (short)(-x % w + 1);
            }
        }
        hh = h * (func_8002302C(D_8007F40E * 4, D_800696C8) + 0x20) / 64;
        sx = sx / w * w;
        cur = func_8002302C(sx + D_8007F40E * 2, D_800696C8);
        x = -x - 8;
        if (x < 0x148) {
            do {
                prev = cur;
                cur = func_8002302C(w + (sx + D_8007F40E * 2), D_800696C8);
                if ((unsigned)(D_8007F40C + 0x14) >= 0x601) {
                    break;
                }
                p = (WPoly *)(D_8007F408 + D_8007F40C);
                D_8007F40C += 0x14;
                func_80055CD4(p);
                func_80055C84(p, 1);
                func_80055C54(p, 1);
                nx = x + w;
                p->tpage = D_8007F414->tpage;
                p->clut = D_8007F414->clut;
                p->x0 = x + prev;
                p->y0 = sy;
                p->x1 = cur + nx;
                p->y1 = sy;
                p->x2 = x + prev;
                p->y2 = sy + hh;
                p->x3 = cur + nx;
                p->y3 = sy + hh;
                p->u0 = D_8007F414->u;
                p->v0 = D_8007F414->v;
                p->u1 = D_8007F414->u + w;
                p->v1 = D_8007F414->v;
                p->u2 = D_8007F414->u;
                p->v2 = D_8007F414->v + h;
                p->u3 = D_8007F414->u + w;
                p->v3 = D_8007F414->v + h;
                func_80055BD4(&D_8007FCE4[D_8007F364], p);
                x = nx;
                sx += w;
            } while (nx < 0x148);
        }
        ty = sy + hh;
        if (ty < 0xE0 && (unsigned)(D_8007F40C + 8) < 0x601) {
            t = (TILE *)(D_8007F408 + D_8007F40C);
            D_8007F40C += 8;
            func_80055D34(t);
            func_80055C84(t, 0);
            func_80055C54(t, 1);
            t->r0 = 0;
            t->g0 = 0x8B;
            t->b0 = 0x83;
            t->x0 = 0;
            t->y0 = ty;
            t->w = 0x140;
            t->h = 0xE0 - ty;
            func_80055BD4(&D_8007FCE4[D_8007F364], t);
        }
        break;
    case 1:
    {
        int d;
        short ybot;
        short dh;
        short xx;

        h = D_8007F414->h;
        w = D_8007F414->w;
        D_8007F41C = D_8007F412 + D_8006A0D8[(D_8007F40E * 8) & 0x3FF] / 64;
        sy = (D_8007F41C - D_800A40F8) * 72 / 64 + 0x70;
        if (sy >= 0xE1) {
            return;
        }
        sx = (D_8007F40E + D_800A4030[0x20]) * 72 / 64;
        xx = sx;
        while ((u16)xx >= (u16)w) {
            if (xx >= 0) {
                xx = xx % w;
            } else {
                xx = w - (short)(-xx % w + 1);
            }
        }
        prev = D_8006A0D8[(D_8007F40E * 8 + 0x200) & 0x3FF] / 128;
        cur = func_8002302C(w + (sx + D_8007F40E * 2), D_800696C8);
        d = D_8006A0D8[(D_8007F40E * 8 + 0x80) & 0x3FF] * 3 / 512;
        ybot = sy + (h + d) / 2;
        dh = sy - d - ybot;
        D_8007F41C = D_8007F41C + (h - dh) / 4 - 2;
        xx = -xx - 8;
        if (xx < 0x148) {
            do {
                if ((unsigned)(D_8007F40C + 0x14) < 0x601) {
                p = (WPoly *)(D_8007F408 + D_8007F40C);
                D_8007F40C += 0x14;
                func_80055CD4(p);
                func_80055C84(p, 1);
                func_80055C54(p, 1);
                p->tpage = D_8007F414->tpage;
                p->clut = D_8007F414->clut;
                nx = xx + w;
                p->x0 = xx + prev;
                p->y0 = ybot + dh;
                p->x1 = prev + nx;
                p->y1 = ybot + dh;
                p->x2 = xx + cur;
                p->y2 = ybot;
                p->x3 = cur + nx;
                p->y3 = ybot;
                p->u0 = D_8007F414->u;
                p->v0 = D_8007F414->v;
                p->u1 = D_8007F414->u + w - 1;
                p->v1 = D_8007F414->v;
                p->u2 = D_8007F414->u;
                p->v2 = D_8007F414->v + h;
                p->u3 = D_8007F414->u + w - 1;
                p->v3 = D_8007F414->v + h;
                func_80055BD4(&D_8007FCE4[D_8007F364], p);
                xx = nx;
                sx += w;
                } else {
                    break;
                }
            } while (nx < 0x148);
        }
        sy = ybot;
        if (sy < 0xE0 && (unsigned)(D_8007F40C + 8) < 0x601) {
            t = (TILE *)(D_8007F408 + D_8007F40C);
            D_8007F40C += 8;
            func_80055D34(t);
            func_80055C84(t, 0);
            func_80055C54(t, 1);
            t->r0 = 0;
            t->g0 = 0x53;
            t->b0 = 0x79;
            t->x0 = 0;
            t->y0 = sy;
            t->w = 0x140;
            t->h = 0xE0 - sy;
            func_80055BD4(&D_8007FCE4[D_8007F364], t);
        }
        break;
    }
    }
}

short func_80036C9C(short *tbl, short i)
{
    if (i != 0 && tbl[i] == -1) {
        tbl[i] = func_80038DDC((char *)D_8007F418 + D_8007F418[i]);
    }
    return tbl[i];
}

short func_80036D20(short x, short y, short v)
{
    short n;

    x += y * D_8007F388;
    for (n = 0; y + n < D_8007F38A; n++) {
        if (D_8007F310[x] != 0) {
            break;
        }
        if (D_8007F318[x] != v) {
            break;
        }
        D_8007F318[x] = 0;
        x += D_8007F388;
    }
    return n;
}

short func_80036DCC(short x, short y, short v)
{
    short n;
    short idx = x + D_8007F388 * y;

    for (n = 0; x + n < D_8007F388; n++) {
        if (D_8007F310[idx] != 0) {
            break;
        }
        if (D_8007F318[idx] != v) {
            break;
        }
        D_8007F318[idx] = 0;
        idx++;
    }
    return n;
}

short func_80036E74(short a, short b, short c)
{
    short r = -(a * 373 + b * 748 + c * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}

short func_80036F10(short a, short b)
{
    short r = -(a * 373 + b * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}

void func_80036F84(short x, short y, short n)
{
    short i;
    short idx;
    unsigned char *p;
    unsigned char *q;

    y >>= 3;
    idx = x + D_8007F388 * y;
    p = D_8007F310 + idx;
    q = D_8007F318 + idx;
    for (i = 0; i < 7; i++) {
        if (y >= n) {
            break;
        }
        if (y >= 0) {
            p[0] = p[1] = p[2] = 0;
            q[0] = q[1] = q[2] = 0;
        }
        y++;
        p += D_8007F388;
        q += D_8007F388;
    }
}

int func_80037024(int unused, ObjHead *o)
{
    ObjHead tmp;

    if (o->flags & 0x2000) {
        return 0;
    }
    tmp = *o;
    return func_8001AD60(&tmp) & 1;
}

short func_8003709C(Osc *p)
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

short func_80037168(short a, short b)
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

void func_800371C8(void)
{
    D_8007F40E++;
}

extern short D_800AA3A0[]; /* cache slot state, 32 entries */
extern char D_800A9F20[][32]; /* cache slot names */
extern int D_800A9EA0[];
extern int D_800AA320[];

int func_800507C4(char *a, char *b);
void func_80050904(void *dst, void *src, int n);

int func_800371E0(char *name)
{
    short i;
    int a;
    int b;

    for (i = 0; i < 0x20; i++) {
        if (D_800AA3A0[i] == 2 && func_800507C4(D_800A9F20[i], name) == 0) {
            a = D_800A9EA0[i];
            b = D_800AA320[i];
            for (; i > 0; i--) {
                D_800A9EA0[i] = D_800A9EA0[i - 1];
                D_800AA320[i] = D_800AA320[i - 1];
                D_800AA3A0[i] = D_800AA3A0[i - 1];
                func_80050904(D_800A9F20[i], D_800A9F20[i - 1], 0x20);
            }
            D_800A9EA0[0] = a;
            D_800AA320[0] = b;
            D_800AA3A0[0] = 1;
            func_80050904(D_800A9F20[0], name, 0x20);
            return a;
        }
    }
    return 0;
}

int func_80023468();
void func_800234D0();

static inline int func_80037388_evict(void)
{
    short i;

    for (i = 0x1F; i >= 0; i--) {
        if (D_800AA3A0[i] == 2) {
            break;
        }
    }
    if (i >= 0) {
        D_800AA3A0[i] = 0;
        func_800234D0(D_800A9EA0[i]);
        return 0;
    }
    return 1;
}

int func_80037388(int size, char *name)
{
    short i;
    int p;

    while (!(p = func_80023468(size))) {
        if (func_80037388_evict()) {
            return 0;
        }
    }
    for (i = 0; i < 0x20; i++) {
        if (D_800AA3A0[i] == 0) {
            break;
        }
    }
    if (i >= 0x20) {
        return p;
    }
    for (; i > 0; i--) {
        D_800A9EA0[i] = D_800A9EA0[i - 1];
        D_800AA320[i] = D_800AA320[i - 1];
        D_800AA3A0[i] = D_800AA3A0[i - 1];
        func_80050904(D_800A9F20[i], D_800A9F20[i - 1], 0x20);
    }
    D_800A9EA0[0] = p;
    D_800AA320[0] = size;
    D_800AA3A0[0] = 1;
    func_80050904(D_800A9F20[0], name, 0x20);
    return p;
}

typedef struct {
    int a;
    int b;
} IntPair;

extern int D_8007F234;
extern short D_800AA3A0[];
extern char D_800AA3E0[];
extern short D_800AA3F8[];
extern int D_800A94A0[];
extern short D_800A9420[];
extern int D_800A95A0[];
int D_8007F420;
int D_8007F428;

void func_80055E24();
void func_8005604C();
int func_80037ECC();
void func_80037EEC();
void *func_800377C4(char *name, void *dest, int flag);
int func_8005A178();

static inline void func_800375AC_clear(void)
{
    short i;

    for (i = 0; i < 0x20; i++) {
        D_800AA3A0[i] = 0;
    }
}

void func_800375AC(void)
{
    int *p;
    short n;
    short i;

    func_80055E24();
    func_8005604C(0);
    func_800375AC_clear();
    D_8007F234 = func_80037ECC("\\U3PLY.BIN;1", 0);

    p = func_800377C4("\\U3MAP.BIN;1", 0, 0x200);
    D_8007F428 = func_8005A178(D_800AA3E0);
    n = p[0] >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        D_800AA3F8[i] = p[i * 2] / 2048;
        D_800A94A0[i] = p[i * 2 + 1];
    }
    func_80037EEC(p);

    p = func_800377C4("\\U3TEKI.BIN;1", 0, 0x200);
    D_8007F420 = func_8005A178(D_800AA3E0);
    n = p[0] >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        D_800A9420[i] = p[i * 2] / 2048;
        D_800A95A0[i] = p[i * 2 + 1];
    }
    func_80037EEC(p);
}
