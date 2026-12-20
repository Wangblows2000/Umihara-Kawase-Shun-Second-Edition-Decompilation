#include "common.h"

struct Actor;

/* Actor type descriptor, 0x3C bytes (tables at D_8006880C, D_80068974) */
typedef struct {
    short unk0;
    short unk2;             /* sprite set index */
    char pad4[0x10];
    int (*unk14)(struct Actor *);
    char pad18[0x20];
    short unk38;            /* draw mode */
    short unk3A;
} ActorDef;

/* Generic game object (actor), 0x34 bytes */
typedef struct Actor {
    short flags;            /* 0x00: bit0 = facing left, bit15 = active */
    short pad02;
    int x;                  /* 0x04: 24.8 fixed */
    int y;                  /* 0x08: 24.8 fixed */
    int vx;                 /* 0x0C */
    int vy;                 /* 0x10 */
    char pad14[8];
    short unk1C;            /* 0x1C: timer */
    short unk1E;
    short unk20;
    short unk22;            /* 0x22: type id */
    short unk24;
    short unk26;
    ActorDef *unk28;        /* 0x28 */
    unsigned short unk2C;   /* 0x2C: state */
    short unk2E;
    unsigned short unk30;
    short unk32;
} Actor;

typedef struct {
    Actor a;
    char pad34[0x38];
    unsigned short unk6C;
    char pad6E[0xE];
    short unk7C;
} Player;

extern Player D_80081430;
extern Actor D_800A4940[];
extern ActorDef D_8006880C[];
extern ActorDef D_80068974;
extern unsigned short D_8006945C[];
extern unsigned short D_80069468[];

typedef struct {
    short x, y, z, w;
} Spark; /* 8 bytes */

typedef struct {
    char data[16];
} Spr16;

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short D_8007F30A;
short D_8007F30C;
unsigned char *D_8007F310;  /* collision map */
short D_8007F364;
unsigned short D_8007F388;  /* map width */
short D_8007F38A;           /* map height */
short D_8007F3FC;           /* spark count */

extern unsigned short D_8007F330;
extern short D_8007F41C;
extern Spark D_800A4C80[32];
extern Spr16 D_80080390[];

void func_80024C44(void *ot, short x, short y, int z, void *p);
extern unsigned short D_800A4030[];   /* camera x per zoom level */
extern unsigned short D_800A40B8[];   /* camera y per zoom level */

void *func_80026200(int x, int y, int id, int flags);   /* spawn actor */
short func_8002726C(Actor *o, short a1, short a2, short a3);
short func_80027504(Actor *o);
void func_80027640(Actor *o);                            /* kill actor */
short func_800276F8(Actor *o, short a1, short a2, short a3);
short func_800278A8(Actor *o, int a);
void func_80028104(Actor *o);
void func_8003AD78(int a);                               /* play sfx */

void func_80027A6C(Actor *o, Actor *b)
{
    int d;
    short s;
    short k;

    d = o->vx - b->vx;
    if (d == 0) {
        s = (o->flags & 1) ? 0 : 0x8000;
    } else {
        s = (d < 0) ? 0 : 0x8000;
    }
    func_80013BF0(b, s, 0x1C0);
    func_80026A54(o);
    o->unk22 = 6;
    o->unk28 = &D_80068974;
    o->flags = 0xB000;
    o->unk1C = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    k = D_80081430.unk7C;
    if ((k & 0xF000) == 0x1000 && o == &D_800A4940[k]) {
        D_80081430.unk6C &= 0x9FFF;
    }
    if (o->unk24 != 0) {
        o->unk24 = 0;
        func_8003AD78(0xD);
    }
}

void func_80027B7C(Actor *a, Actor *b)
{
    int d;
    short s;

    d = a->vx - b->vx;
    if (d == 0) {
        s = (a->flags & 1) ? 0 : 0x8000;
    } else {
        s = (d < 0) ? 0 : 0x8000;
    }
    func_80013BF0(b, s, 0x1C0);
}

void func_80027BEC(Actor *a, Actor *b)
{
    int d;
    short s;

    d = a->vx - b->vx;
    if (d == 0) {
        s = (a->flags & 1) ? 0 : 0x8000;
    } else {
        s = (d < 0) ? 0 : 0x8000;
    }
    func_80013BF0(b, s | 1, 0x1C0);
}

void func_80027C60(Actor *o)
{
    Spr16 *p;
    int x, y;

    p = &D_80080390[o->unk28->unk2];
    x = ((o->x >> 8) - (short)D_800A4030[0x20]) * 60 / 64 + 0xA0;
    y = (D_8007F41C - (short)D_800A40B8[0x20]) * 72 / 64 + 0x70;
    func_80024C44(&D_8007FC30[D_8007F364].ot[0x22], x, y, 0x80, &p[(o->unk1C >> 8) + 1]);
}

void func_80027D48(Actor *o, short *prm)
{
    int f;
    Player *pl;
    int fl;

    f = (unsigned short)o->flags;
    if (o->unk2E >= 0) {
        if (f & 2) {
            if ((short)--o->unk2E < 0) {
                o->unk2E = 0x1E;
                pl = &D_80081430;
                fl = o->flags;
                /* facing the player? */
                if ((o->x - pl->a.x < 0) ? ((fl ^ 1) & 1) : (fl & 1)) {
                    if ((unsigned int)(o->y - pl->a.y + 0x3000) <= 0x6000) {
                        o->unk2E = prm[1];
                    }
                }
            }
        }
        if (func_8002726C(o, 0xF0, 0x30, 0x600)) {
            goto kill;
        }
        if (((unsigned short)o->flags ^ f) & 1) {
            if ((short)o->unk2C >= 0) {
                if ((short)--o->unk2C < 0) {
                    goto kill;
                }
            }
        }
        return;
    }
    if (f & 2) {
        o->vx = 0;
        if ((short)--o->unk2E == prm[2]) {
            if (func_80026200(o->x, o->y, o->unk22 + 1, o->flags & 1)) {
                func_8003AD78(0x1A);
            }
        }
        if (o->unk2E == -0x8000) {
            o->unk2E = prm[0] + ((short)func_800278A8(o, 0) >> 2);
        }
    }
    if (func_80027504(o)) {
        goto kill;
    }
    return;
kill:
    func_80027640(o);
}

void func_80027F24(Actor *o, short start, short n, short step, short mode)
{
    short i;
    short d;
    Player *pl;

    o->unk1C = 0;
    if ((short)o->unk2C >= start && (short)o->unk2C < start + 0x30) {
        o->unk1C = (((o->unk2C - start) << 6) & 0x300) + 0x100;
    }
    for (i = 0; i < n; i++) {
        d = o->unk2C - (start + (i * step + 0x3C));
        if ((unsigned short)d < 0x10) {
            o->unk1C = ((d << 6) & 0x300) + 0x100;
        }
        if (d == 0) {
            pl = &D_80081430;
            if (mode != 0
                || ((unsigned int)(pl->a.y - o->y + 0x8000) <= 0xE000
                    && (unsigned int)(pl->a.x - o->x + 0xC000) <= 0x18000)) {
                if (func_80026200(o->x, o->y, o->unk22 + 1, (unsigned int)(pl->a.x - o->x) >> 31)) {
                    func_8003AD78(0x1B);
                }
            }
        }
    }
    if ((short)o->unk2C >= step * (n - 1) + start + 0x78) {
        o->unk2C = 0;
    }
}

int func_8001D29C(Actor *o);
short func_80027884(void);

void func_80028104(Actor *o)
{
    unsigned short f;
    short t;
    int r;

    if (o->unk2E <= 0) {
        f = o->flags;
        if (func_800276F8(o, 0x1C0, 0x40, 0x300)) {
            goto kill;
        }
        if (o->flags & 2) {
            if (o->unk2E != 0) {
                if (((unsigned short)o->flags ^ f) & 1) {
                    if ((short)o->unk2C >= 0) {
                        if ((short)--o->unk2C < 0) {
                            goto kill;
                        }
                    }
                }
            } else {
                o->unk2E = 1;
                o->unk1C = 0x300;
            }
            o->unk30 = 0;
            return;
        }
        if ((short)++o->unk30 >= 0x3D) {
            goto kill;
        }
        t = (o->vy >> 1) + 0x700;
        if (t < 0x500) {
            t = 0x500;
        }
        if (t >= 0xA00) {
            t = 0x9FF;
        }
        o->unk1C = t;
        return;
    }
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    r = func_8001D29C(o);
    if (r & 1) {
kill:
        func_80027640(o);
        return;
    }
    if (r & 0x8000) {
        o->flags |= 2;
        if (o->unk2E >= 0x3D) {
            o->unk2E = -2;
        } else {
            o->vx = (func_80027884() & 0x1FF) - 0x100;
            o->vy = (func_80027884() & 0xFF) - 0x300;
        }
    } else {
        o->flags &= ~2;
    }
    o->unk30 = 0;
    o->unk2E++;
    o->unk1C = (o->vy >= 0) ? 0x300 : 0x400;
}

void func_80028308(Actor *o)
{
    int r;
    int t;

    if (o->unk2E == 0) {
        o->vy += 0x30;
        if (o->vy > 0x600) {
            o->vy = 0x600;
        }
        r = func_8001D29C(o);
        if (r & 0x3001) {
            goto kill;
        }
        if (o->x < -0x2000 || o->x > (D_8007F30A << 8) + 0x2000) {
            func_800275F8(o);
            return;
        }
        if (r & 0x8000) {
            o->unk2E = 1;
        }
        if (r & 0x4000) {
            o->vy = 0;
        }
        if (o->y > (D_8007F30C << 8) + 0x1000) {
            o->vy = -0x700;
        }
        t = (o->vy + 0x400) >> 1;
        if (t < 0) {
            t = 0;
        }
        if (t >= 0x500) {
            t = 0x4FF;
        }
        o->unk1C = t;
        return;
    }
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    r = func_8001D29C(o);
    if (r & 1) {
        goto kill;
    }
    if (r & 0x8000) {
        o->flags |= 2;
        if (o->unk2E >= 0x5B) {
kill:
            func_80027640(o);
            return;
        }
        o->vx = (func_80027884() & 0x1FF) - 0x100;
        o->vy = (func_80027884() & 0xFF) - 0x300;
    } else {
        o->flags &= ~2;
    }
    o->unk2E++;
    o->unk1C = (o->vy >= 0) ? 0x500 : 0x600;
}

int func_800284E0(Actor *o, short flag)
{
    short i, row, idx;
    unsigned char *p;

    if (flag == 0) {
        row = (o->y >> 11) + 1;
        idx = D_8007F388 * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
        for (i = 0; i < 20; i++) {
            p = &D_8007F310[idx];
            if (p[0] != 0 || p[1] != 0 || row >= D_8007F38A) {
                break;
            }
            idx += D_8007F388;
            row++;
        }
        o->unk2C = 0;
        o->unk32 = (i + 1) << 3;
        o->y -= 0x600;
    } else {
        o->unk2C = 2;
        o->vy = -0x500;
        if (o->flags & 1) {
            o->vx = -0x300;
        } else {
            o->vx = 0x300;
        }
    }
    return 0;
}

extern short D_8007F350;     /* frame counter */
extern short D_8006A0D8[];   /* sine table, 1024 entries */

void func_800285CC(Actor *o)
{
    Player *pl;
    int r;
    short t;

    if (o->unk32 == 0) {
        func_80028104(o);
        return;
    }
    if (o->unk32 >= 0) {
        pl = &D_80081430;
        if ((unsigned int)(o->x + D_8006A0D8[(D_8007F350 << 4) & 0x3F0] * 4 - pl->a.x + 0x800) <= 0x1000
            && (unsigned int)(pl->a.y - o->y) <= (o->unk32 << 8)) {
            o->unk32 = -0x20;
        }
        if ((short)--o->unk2C >= 5) {
            o->unk1C = 0xA00;
            return;
        }
        o->unk1C = 0xB00;
        if ((short)o->unk2C < 0) {
            r = ((short)func_800278A8(o, D_8007F350) + 0x80) >> 2;
            t = r;
            if (r >= 0x10) {
                t = r + 0x2C;
            }
            o->unk2C = t + 7;
        }
    } else {
        o->unk1C = (o->unk32 & 4) ? 0xA00 : 0xB00;
        if (++o->unk32 == 0) {
            o->vy = 0;
            o->vx = 0;
            o->unk2C = 2;
            o->unk2E = 0;
        }
    }
}

typedef struct { short x, y; } Vec2s;
extern Vec2s D_8006938C[];   /* velocity per direction (unk2C & 7) */

/* corner index (0..15) between direction a and its neighbour b */
static inline int Corner(int a, int b)
{
    int s = a << 2;
    if (((b - a) & 3) == 1) return (s + 1) & 0xF;
    return (s - 1) & 0xF;
}

int func_80028738(Actor *o, int d)
{
    unsigned short old;
    short n, od;
    short s, t;

    old = o->unk2C;
    o->unk2C = (old & 0xFFFC) | (d & 3);
    od = old & 3;
    n = o->unk2C & 7;
    o->vx = D_8006938C[n].x;
    o->vy = D_8006938C[n].y;
    o->unk2E = 0xC;

    o->unk30 = Corner(od, n);
    o->unk32 = Corner(n, od);
    if (((((od - n) & 2) << 1) ^ (short)o->unk2C) & 4) {
        o->unk2C &= ~0x20;
    } else {
        o->unk2C |= 0x20;
    }
    if (!(o->unk2C & 0x80)) {
        s = (((n - od) & 2) - 1) << 12;
        t = s;
        if (!(o->unk2C & 4)) t = -s;
        o->unk2C += t;
        if ((o->unk2C & 0xF000) == 0x5000 || (o->unk2C & 0xF000) == 0xB000) {
            return 1;
        }
    }
    return 0;
}

#ifdef NON_MATCHING
int func_8001C7BC(Actor *o);
short func_8001D814(short x, short y);
short func_8001D7DC(short x, short y);
extern Vec2s D_800693AC[];
extern Vec2s D_800693CC[];
extern Vec2s D_800693EC[];
extern Vec2s D_8006940C[];
extern short D_8006942C[];
extern unsigned short D_8006943C[];
short D_8007F298[4];

static const unsigned short D_80010600[16] = {
    0xF, 0xF, 1, 1, 9, 9, 7, 7, 0xD, 0xD, 3, 3, 0xB, 0xB, 5, 5,
};

/* Wall crawler. 19 insns differ: the D_800693AC index copy (a) lands in s1
 * (shared with the last-block index) instead of s0, and three lui/index
 * schedule swaps. A separate last-block index var gets s0 but moves r to a1. */
void func_80028864(Actor *o)
{
    int a;
    short d;
    int r;
    short k, j;
    short c, t;
    int x, y;
    int dx, dy;
    int nx, ny;
    int e;
    short u;

    r = o->unk2C & 7;
    d = r;
    if (!(o->unk2C & 8)) {
        o->unk1C = 0;
        o->vy += 0x48;
        if (o->vy > 0x600) {
            o->vy = 0x600;
        }
        r = func_8001C7BC(o);
        if (r & 1) {
            goto kill;
        }
        if (r & 0xF000) {
            o->unk2C = D_8006943C[(r >> 12) & 0xF] | (o->unk2C & 0xFFF0) | ((o->flags & 1) << 2);
            o->unk2E = 0;
        }
        return;
    }
    if (o->unk2E != 0) {
        if (--o->unk2E == 4) {
            o->unk30 = o->unk32;
        }
        o->vy = 0;
        o->vx = 0;
        r = func_8001C7BC(o);
        if (r & 1) {
            goto kill;
        }
        if (r & 0xF000) {
            o->unk2C = D_8006943C[(r >> 12) & 0xF] | (o->unk2C & 0xFFF0) | ((o->flags & 1) << 2);
            o->unk2E = 0;
        }
        goto anim;
    }
    a = r;
    o->vx = D_800693AC[a].x;
    o->vy = D_800693AC[a].y;
    r = func_8001C7BC(o);
    if (r & 1) {
        goto kill;
    }
    if (!(r & 0xF000)) {
        o->unk1C = 0;
        o->unk2C &= 0xFFF7;
        return;
    }
    if (r & 0xA00) {
        r &= 0x3FFF;
    }
    if (r & 0x100) {
        r |= 0x4000;
    }
    if (r & 0x400) {
        r |= 0x8000;
    }
    if (r & D_8006942C[a]) {
        if (((r & 0x2000) && (o->x >> 8) < 7) || ((r & 0x1000) && (o->x >> 8) >= D_8007F30A - 6)) {
            o->flags ^= 1;
            o->unk2C ^= 4;
        } else {
            e = d;
            d = (d & 4) ? e + 1 : e - 1;
            if ((short)func_80028738(o, d)) {
                goto kill;
            }
        }
    }
    if (o->unk2E != 0) {
        goto anim;
    }
    dx = D_800693EC[d].x;
    dy = D_800693EC[d].y;
    x = o->x + D_800693CC[d].x;
    y = o->y + D_800693CC[d].y;
    for (k = 0; k < 4; k++) {
        c = func_8001D814(x >> 8, y >> 8);
        if (c != 0) {
            break;
        }
        x += dx;
        y += dy;
    }
    o->unk30 = (o->unk2C & 3) << 2;
    if (k < 4) {
        j = k;
    loop2:
        u = func_8001D814(x >> 8, y >> 8);
        if (u != 0) {
            c = u;
            x += dx;
            y += dy;
            if (++j < 4) goto loop2;
        }
        if (j < 4) {
            t = c >> 8;
            if ((t & 0x7F) >= 0x10 && ((D_8007F298[d & 3] >> (t & 0xF)) & 1)) {
                o->unk30 = D_80010600[t & 0xF];
            }
        }
    }
    if (k < 4) {
        goto set10;
    }
    if (o->unk2C & 0x10) {
        o->unk2C &= 0xFFEF;
        a = d;
        nx = o->x + D_8006940C[a].x;
        ny = o->y + D_8006940C[a].y;
        if (func_8001D7DC(nx >> 8, ny >> 8) == 0) {
            o->x = nx;
            o->y = ny;
            t = (d & 4) ? a - 1 : a + 1;
            if ((short)func_80028738(o, t)) {
                goto kill;
            }
        }
    }
    goto anim;
kill:
    func_80027640(o);
    return;
set10:
    o->unk2C |= 0x10;
anim:
    k = ((o->unk30 + 1) & 3) << 10;
    if (!(o->unk2C & 4)) {
        k = 0x800 - k;
    }
    if (o->unk2E != 0 && (o->unk2C & 0x20)) {
        k += 0xC00;
    }
    o->unk1C = k | ((o->unk1C + 0x30) & 0x3FF);
}
#else
INCLUDE_RODATA("asm/nonmatchings/code_80027A6C", D_80010600);

INCLUDE_ASM("asm/nonmatchings/code_80027A6C", func_80028864);
#endif

extern unsigned short D_800814B0;
void func_80024E18(Actor *o, short a, short b);
void *func_80023B98(void *ot, short x, short y, short z, void *p);
void func_80026C24(void *ot, short x, short y, short z, void *p, short a5);
void func_80023DE8();

/* 1 insn differs: `sra` vs `srl` for the last argument of func_80023DE8
 * (target does not know the masked value is non-negative). */
void func_80028DB8(Actor *o)
{
    Spr16 *p;
    short x, y;
    int cy;

    p = &D_80080390[o->unk28->unk2];
    x = ((o->x >> 8) - (short)D_800A4030[0x20]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = (short)D_800A40B8[0x20] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            func_80024E18(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                func_80023B98(&D_8007FC30[D_8007F364].ot[0x21], x, y, o->flags, p);
            } else {
                func_80026C24(&D_8007FC30[D_8007F364].ot[0x21], x, y, o->flags, p, (short)D_800814B0 >> 5);
            }
        }
    } else {
        func_80023DE8(&D_8007FC30[D_8007F364].ot[0x21], x, y, o->flags, &p[(o->unk1C >> 8) + 1],
                      (((short)o->unk30 + 1) & 0xF) >> 2);
    }
}


void func_80028FC0(Actor *o)
{
    unsigned short f;
    short st;
    Player *pl;

    f = o->flags;
    if (func_800276F8(o, 0x1C0, 0x40, 0x600)) {
        goto kill;
    }
    if (!(o->flags & 2)) {
        if ((short)++o->unk30 >= 0x2E) {
            goto kill;
        }
    } else {
        o->unk30 = 0;
    }
    st = o->unk2E;
    switch (st) {
    default:
        
        if (((unsigned short)o->flags ^ f) & 1) {
            if ((short)o->unk2C >= 0) {
                if ((short)--o->unk2C < 0) {
                    goto kill;
                }
            }
        }
        pl = &D_80081430;
        if (!(o->flags & 2)) {
            return;
        }
        
        if ((unsigned int)(pl->a.y - o->y + 0x6000) > 0x8000) {
            return;
        }
        if ((unsigned int)(pl->a.x - o->x + 0x5000) > 0xA000) {
            return;
        }
        o->unk2E = 2;
        o->vy = -0x600;
        if (o->flags & 1) {
            o->vx = -0x280;
        } else {
            o->vx = 0x280;
        }
        return;
    case 1:
    case 2:
        if (o->flags & 2) {
            switch (st) {
            case 1:
                o->unk2C = 2;
                o->unk2E = 0;
                break;
            case 2:
                goto kill;
            }
        }
        return;
    }
kill:
    func_80027640(o);
}

void func_80029174(void)
{
    Player *pl;
    short px, py;
    short i;
    unsigned short *tbl;

    pl = &D_80081430;
    px = (unsigned int)pl->a.x >> 8;
    py = (unsigned int)pl->a.y >> 8;
    if ((D_80081430.a.flags & 0x3006) == 2) {
        if (pl->a.unk20 != 8 && pl->a.unk20 != 0x14) {
            goto off;
        }
        tbl = (pl->a.unk20 == 8) ? D_8006945C : D_80069468;
        for (i = 0; i < 3; i++) {
            D_800A4C80[i].w &= ~2;
            if (pl->a.flags & 1) {
                D_800A4C80[i].x = px + *tbl++;
            } else {
                D_800A4C80[i].x = px - *tbl++;
            }
            D_800A4C80[i].y = py + *tbl++;
        }
        return;
    }
off:
    for (i = 0; i < 3; i++) {
        D_800A4C80[i].w |= 2;
    }
}

void func_800292A4(Actor *o)
{
    Spr16 *p;
    short sc;
    int s;
    int x, y;

    sc = o->unk32;
    p = &D_80080390[o->unk28->unk2];
    s = sc / 4;
    x = (o->x >> 8) * (s + 0x40) / 64 - D_800A4030[s + 0x20] + 0xA0;
    y = (o->y >> 8) * (s + 0x40) / 64 - D_800A40B8[s + 0x20] + 0x70;
    if (!(o->flags & 1)) {
        p += 8;
    }
    func_80024C44(&D_8007FC30[D_8007F364].ot[s + 0x25], x, y, sc + 0x80, p + (o->unk1C >> 8));
}

static inline unsigned short AddSpark(short x, short y, short z, short w)
{
    if (D_8007F3FC >= 0x20) {
        return 1;
    }
    D_800A4C80[D_8007F3FC].x = x;
    D_800A4C80[D_8007F3FC].y = y;
    D_800A4C80[D_8007F3FC].z = z;
    D_800A4C80[D_8007F3FC].w = w;
    return D_8007F3FC++;
}

int func_800293CC(Actor *o)
{
    o->unk2C = 0x80;
    o->y -= 0x600;
    o->unk2E = (func_80027884() & 0x3FF) + 0xF0;
    o->unk30 = 1;
    o->unk32 = 0;
    o->unk2C |= AddSpark(o->x >> 8, o->y >> 8, 0, 1) << 8;
    return 0;
}

int func_80029480(Actor *o)
{
    o->unk2C = 0x80;
    o->y -= 0x600;
    o->unk2E = (func_80027884() & 0x3FF) + 0xF0;
    o->unk30 = 1;
    o->unk32 = 0;
    o->unk2C |= AddSpark(o->x >> 8, o->y >> 8, -0x20, 1) << 8;
    return 0;
}

int func_80029538(Actor *o)
{
    int vx, a, d, tx;
    unsigned short px, py;
    short i, best, bestd;
    short dx, dy, adx, ady;
    Spark *s;
    int t;

    if ((o->unk2E & 3) || (unsigned int)(o->vx + 0x17F) < 0x2FF) {
        return 0;
    }
    vx = o->vx;
    if (vx >= 0) {
        a = vx;
    } else {
        a = -vx;
    }
    d = a * 32 - 0x800;
    if (vx >= 0) {
        tx = o->x + d;
    } else {
        tx = o->x - d;
    }
    s = D_800A4C80;
    px = (unsigned int)tx >> 8;
    bestd = 0x100;
    best = -1;
    py = (unsigned int)o->y >> 8;
    for (i = 0; i < D_8007F3FC; s++, i++) {
        if (s->w & 1) {
            continue;
        }
        dx = px - s->x;
        if ((unsigned short)(dx + 4) >= 9) {
            continue;
        }
        dy = py - s->y;
        if ((unsigned short)(dy + 0x20) >= 0x41) {
            continue;
        }
        adx = dx; if (dx < 0) adx = -dx; ady = dy; if (dy < 0) ady = -dy;
        if (bestd > adx + ady) {
            bestd = adx + ady;
            best = i;
        }
    }
    if (best < 0) {
        return 0;
    }
    s = &D_800A4C80[best];
    t = (((s->y << 8) - o->y) / 16 - (o->vy / 16) * 2) / 2;
    if ((unsigned short)(t + 0xC0) > 0x180) {
        return 0;
    }
    o->unk30 = t;
    o->unk2E = 0x28;
    o->unk2C = (o->unk2C & 0x80F8) | ((best << 8) | 4);
    return 1;
}

#ifdef NON_MATCHING
static inline void func_8002973C_wander(Actor *o)
{
    o->unk30 = (func_80027884() & 0x1FF) - 0x100;
    o->unk2E = (func_80027884() & 0x3F) + 0x5A;
    o->unk2C = (o->unk2C & 0xFFF8) | 1;
}

/* Bird: perches on sparks (D_800A4C80), state in unk2C & 7. */
void func_8002973C(Actor *o)
{
    Spark *s;
    int t;

    switch (o->unk2C & 7) {
    default:
    case 0:
        s = &D_800A4C80[(o->unk2C >> 8) & 0x7F];
        o->x = s->x << 8;
        o->y = s->y << 8;
        o->unk32 = s->z;
        if (o->unk2C & 0x80) {
            o->unk1C += 0x40;
            if (o->unk1C >= 0x200) {
                o->unk1C &= 0xFF;
            }
        } else {
            o->unk1C = 0;
        }
        if ((short)--o->unk30 < 0) {
            o->unk2C ^= 0x80;
            o->unk30 = (o->unk2C & 0x80) ? 0x5A : (func_80027884() & 0xFF) + 0x1E;
        }
        if (!(s->w & 2) && --o->unk2E != 0) {
            return;
        }
        if (!(o->unk2C & 0x40)) {
            D_800A4C80[(o->unk2C >> 8) & 0x7F].w &= ~1;
        }
        o->vx = (func_80027884() & 0xFF) - 0x80;
        o->vy = -0x1000;
        func_8002973C_wander(o);
        return;
    case 1:
        if (o->unk32 != 0) {
            if (o->unk32 >= 0) {
                o->unk32--;
            } else {
                o->unk32++;
            }
        }
        t = 0x1C0;
        o->unk1C = ((o->unk1C - 0x1A0) & 0x1FF) + 0x200;
        if (o->flags & 1) {
            t = -0x1C0;
        }
        if (o->vx != t) {
            if (o->vx < t) {
                o->vx += 8;
            } else {
                o->vx -= 8;
            }
        }
        t = (short)o->unk30 * 16;
        if (o->vy != t) {
            if (o->vy < t) {
                o->vy += 0x80;
            } else {
                o->vy -= 0x80;
            }
        }
        func_80029538(o);
        if (--o->unk2E == 0) {
            if ((unsigned short)func_80027884() < 0xC000) {
                o->unk2E = 0x3C;
                o->unk2C = (o->unk2C & 0xFFF8) | 2;
            } else {
                o->unk2E = o->flags & 1;
                o->unk2C = (o->unk2C & 0xFFF8) | 3;
            }
        }
        break;
    case 2:
        if (o->unk32 != 0) {
            if (o->unk32 >= 0) {
                o->unk32--;
            } else {
                o->unk32++;
            }
        }
        t = 0x1C0;
        o->unk1C = 0x400;
        if (o->flags & 1) {
            t = -0x1C0;
        }
        if (o->vx != t) {
            if (o->vx < t) {
                o->vx += 8;
            } else {
                o->vx -= 8;
            }
        }
        o->vy += 0x40;
        if (o->vy >= 0x800) {
            o->vy -= 0x800;
        }
        func_80029538(o);
        if (--o->unk2E == 0) {
            func_8002973C_wander(o);
        }
        break;
    case 3:
        if (o->unk32 <= 0x20) {
            o->unk32++;
        }
        o->unk1C = (unsigned int)(o->vx + 0xC0) <= 0x180 ? 0x500 : 0x400;
        if (o->vx <= 0) {
            o->flags |= 1;
        } else {
            o->flags &= ~1;
        }
        t = (o->unk2E & 1) ? 0x1C0 : -0x1C0;
        if (o->vx != t) {
            if (o->vx < t) {
                o->vx += 8;
            } else {
                o->vx -= 8;
            }
        }
        o->vy += 0x40;
        if (o->vy >= 0x800) {
            o->vy -= 0x800;
        }
        if ((unsigned int)(o->vx - t + 8) <= 0x10) {
            if ((unsigned short)func_80027884() < 0x6000) {
                o->unk2E ^= 1;
            } else {
                o->unk2E = 0x1E;
                o->unk2C = (o->unk2C & 0xFFF8) | 2;
            }
        }
        break;
    case 4:
        o->unk1C = (short)o->unk30 < 0 ? ((o->unk1C - 0x1A0) & 0x1FF) + 0x200 : 0x400;
        if (o->vx >= 0) {
            o->vx -= 4;
            if (o->vx < 5) {
                break;
            }
        } else {
            o->vx += 4;
            if (o->vx >= -4) {
                break;
            }
        }
        s = &D_800A4C80[(o->unk2C >> 8) & 0x7F];
        o->vy += (short)o->unk30;
        if (o->unk32 != s->z) {
            if (o->unk32 > s->z) {
                o->unk32--;
            } else {
                o->unk32++;
            }
        }
        if (s->w & 1) {
            func_8002973C_wander(o);
        }
        if ((unsigned short)((o->x >> 8) - s->x + 2) < 5 && (unsigned short)((o->y >> 8) - s->y + 2) < 5) {
            if ((s->w & 3) || (unsigned short)func_80027884() < 0x4000) {
                func_8002973C_wander(o);
            } else {
                s->w |= 1;
                o->unk2C = (o->unk2C & 0xFFF8) | 0x80;
                o->unk2E = (func_80027884() & 0x3FF) + 0xF0;
                o->unk30 = 1;
            }
        }
        if (--o->unk2E == 0) {
            func_8002973C_wander(o);
        }
        break;
    }
    o->x += o->vx;
    o->y += o->vy / 16;
    if ((unsigned short)((o->x >> 8) + 0x20) >= (unsigned short)D_8007F30A + 0x40) {
        if (o->x >= 0) {
            o->x = -0x20;
        } else {
            o->x = (D_8007F30A << 8) + 0x2000;
        }
    }
    if (o->y < -0x2000) {
        o->y = -0x2000;
        o->vy = 0x2000;
    }
    if (o->y >= (D_8007F41C << 8) - 0x3000) {
        o->unk30 = -0x80;
        if ((o->unk2C & 7) != 1) {
            o->unk2E = (func_80027884() & 0x3F) + 0x5A;
            o->unk2C = (o->unk2C & 0xFFF8) | 1;
        }
    }
}
#else
INCLUDE_RODATA("asm/nonmatchings/code_80027A6C", jtbl_80010620);

INCLUDE_ASM("asm/nonmatchings/code_80027A6C", func_8002973C);
#endif

void func_80029EBC(Actor *o)
{
    o->unk1C += 0xA0;
    if (o->unk1C >= 0x700) {
        func_800275F8(o);
    }
}

void func_80029F00(Actor *o)
{
    o->unk1C += 0x40;
    if (o->unk1C >= 0x600) {
        func_800275F8(o);
    }
}

void func_80029F44(Actor *o)
{
    unsigned short n;
    Player *pl;

    o->unk1C += 0x50;
    if (o->unk1C < 0xD00) {
        return;
    }
    o->flags = o->unk32;
    if (!(o->flags & 0x8000)) {
        return;
    }
    n = o->unk30;
    o->unk32 = 0;
    o->unk30 = 0;
    o->unk1C = 0;
    o->unk22 = n & 0xFF;
    o->unk28 = &D_8006880C[n & 0xFF];
    pl = &D_80081430;
    if ((!(n & 0x8000)
         && (unsigned int)(pl->a.y - o->y + 0x2000) <= 0x4000
         && (unsigned int)(pl->a.x - o->x + 0x2000) <= 0x4000)
        || (o->unk28->unk14(o) & 1)) {
        o->flags = 0;
    }
}

int func_8002A04C(Actor *o)
{
    o->y += 0x200;
    return D_8007F330 & 1;
}
