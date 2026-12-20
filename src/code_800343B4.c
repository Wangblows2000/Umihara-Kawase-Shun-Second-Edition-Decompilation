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

/*BEGIN func_800343B4*/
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
/*END func_800343B4*/

#ifdef NON_MATCHING
/* 3 insns: orig loads e with a separate lhu next to the lh test; a short e merges them, a u16 e breaks the loop-invariant hoisting of (short)(e * 8) */
void func_800346C4(Obj8 *p, short s, short yoff)
{
    short i;
    short x;
    short y;
    short off;
    short e;
    u16 tx;
    u16 ty;
    u16 w;
    short lim;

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
for (off = p->unk4E[i] - yoff; off < (short)(e * 8) + 0x10; off += p->unk3E[i]) { y = ty + off; if (y + 0x27 > D_8007F3D6 && y - 0xF <= D_8007F3D6 + 0xE0) { func_80032678(tx, y, ty, e * 8, p->unk6, s); } }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_800346C4);
#endif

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
void func_80032880(short, short, short, int, short, short);
void func_80032EF8(short, short, short, short, int);

#ifdef NON_MATCHING
/* 9 insns: y/c get s1/s0 instead of s0/s1 (y + h + 0xF > D_8007F3D6 fixes the sched order) */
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
                if (y + h + 0xF > D_8007F3D6 && y - 0xF <= D_8007F3D6 + 0xE0) {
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

#ifdef NON_MATCHING
/* ~59 insns: callee-saved reg assignment of x / int y / short y differs; ty*8 - y uses the short y */
void func_80034FF0(ObjE38 *p, short s)
{
    short i;
    short x;
    short y;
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
            y = p->unk6 + (ty * 8 - (p->unk8 - e * 8));
            x = p->unk22[i] * 8;
            if (D_8007F3D4 < x + 0x45 && x - 0x15 <= D_8007F3D4 + 0x140) {
                h = e * 8;
                if (p->unk6 < p->unk8 - h) {
                    continue;
                }
                if (y + 0xF > D_8007F3D6 && (short)(ty * 8) - 0xF <= D_8007F3D6 + 0xE0) {
                    c = -((u16)D_8007F350 * 4);
                    func_80032880(x, ty * 8, y - ty * 8, ty * 8 - y, c, s);
                    if (y < D_800A40F8) {
                        func_80032EF8(x, y - 1, c, p->unk10, 0x40);
                    }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_80034FF0);
#endif

/*BEGIN func_800351C0*/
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
/*END func_800351C0*/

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

INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_80035560);

INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_80035998);

INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_80035E94);

INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_8003631C);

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

#ifdef NON_MATCHING
/* ~97 insns: load of p[0] scheduled above the store to D_8007F428 (orig keeps
 * store first), rest register allocation */
static inline void func_800375AC_clear(void)
{
    short i;

    for (i = 0; i < 0x20; i++) {
        D_800AA3A0[i] = 0;
    }
}

void func_800375AC(void)
{
    IntPair *p;
    short n;
    short i;

    func_80055E24();
    func_8005604C(0);
    func_800375AC_clear();
    D_8007F234 = func_80037ECC("\\U3PLY.BIN;1", 0);

    p = func_800377C4("\\U3MAP.BIN;1", 0, 0x200);
    D_8007F428 = func_8005A178(D_800AA3E0);
    n = p[0].a >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        D_800AA3F8[i] = p[i].a / 2048;
        D_800A94A0[i] = p[i].b;
    }
    func_80037EEC(p);

    p = func_800377C4("\\U3TEKI.BIN;1", 0, 0x200);
    D_8007F420 = func_8005A178(D_800AA3E0);
    n = p[0].a >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        D_800A9420[i] = p[i].a / 2048;
        D_800A95A0[i] = p[i].b;
    }
    func_80037EEC(p);
}
#else
INCLUDE_RODATA("asm/nonmatchings/code_800343B4", D_8001073C);

INCLUDE_RODATA("asm/nonmatchings/code_800343B4", D_8001074C);

INCLUDE_RODATA("asm/nonmatchings/code_800343B4", D_8001075C);

INCLUDE_ASM("asm/nonmatchings/code_800343B4", func_800375AC);
#endif
