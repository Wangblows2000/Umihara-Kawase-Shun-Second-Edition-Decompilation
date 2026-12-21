#include "common.h"

/* GPU primitives (PsyQ DR_MODE / SPRT layout) */
typedef struct {
    u32 tag;
    u32 code[2];
} DrMode; /* 0x0C */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short w, h;
} Sprt; /* 0x14 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
} LineF2; /* 0x10 */

/* sprite cell: offset, texture coordinates and size */
typedef struct {
    u16 x, y;
    u16 u, v;
    u16 w, h;
    u16 pad[2];
} SprTab; /* 0x10 */

/* Player object (D_80081430) */
typedef struct Player {
    /* 0x00 */ short flags;
    /* 0x02 */ short unk2;
    /* 0x04 */ int x;
    /* 0x08 */ int y;
    /* 0x0C */ int vx;
    /* 0x10 */ int vy;
    /* 0x14 */ int unk14;
    /* 0x18 */ short unk18;
    /* 0x1A */ short unk1A;
    /* 0x1C */ short unk1C;
    /* 0x1E */ short unk1E;
    /* 0x20 */ short unk20;
    /* 0x22 */ short unk22;
    /* 0x24 */ short unk24;
    /* 0x26 */ short unk26;
    /* 0x28 */ short unk28;
    /* 0x2A */ short unk2A;
    /* 0x2C */ short unk2C;
    /* 0x2E */ short unk2E;
    /* 0x30 */ short unk30;
    /* 0x32 */ short unk32;
    /* 0x34 */ short unk34;
    /* 0x36 */ short unk36;
    /* 0x38 */ short unk38;
    /* 0x3A */ short unk3A;
    /* 0x3C */ short unk3C;
    /* 0x3E */ short unk3E;
    /* 0x40 */ short unk40;
    /* 0x42 */ short unk42;
    /* 0x44 */ short unk44;
    /* 0x46 */ short unk46;
    /* 0x48 */ short unk48;
    /* 0x4A */ short unk4A;
    /* 0x4C */ short unk4C;
    /* 0x4E */ short unk4E;
    /* 0x50 */ short unk50;
    /* 0x52 */ short unk52;
    /* 0x54 */ short unk54;
    /* 0x56 */ short unk56;
    /* 0x58 */ short unk58;
    /* 0x5A */ short unk5A;
    /* 0x5C */ short unk5C;
    /* 0x5E */ short unk5E;
    /* 0x60 */ short unk60;
    /* 0x62 */ short unk62;
    /* 0x64 */ short unk64;
    /* 0x66 */ short unk66;
    /* 0x68 */ short unk68;
    /* 0x6A */ short unk6A;
    /* 0x6C */ short unk6C;
    /* 0x6E */ short unk6E;
    /* 0x70 */ short unk70;
    /* 0x72 */ short unk72;
    /* 0x74 */ short unk74;
    /* 0x76 */ short unk76;
    /* 0x78 */ short unk78;
    /* 0x7A */ short unk7A;
    /* 0x7C */ short unk7C;
    /* 0x7E */ short unk7E;
    /* 0x80 */ short unk80;
    /* 0x82 */ short unk82;
    /* 0x84 */ short unk84;
    /* 0x86 */ short unk86;
    /* 0x88 */ int unk88;
    /* 0x8C */ int unk8C;
    /* 0x90 */ short unk90;
    /* 0x92 */ short unk92;
    /* 0x94 */ short unk94;
    /* 0x96 */ short unk96;
    /* 0x98 */ short unk98;
    /* 0x9A */ short unk9A;
    /* 0x9C */ short unk9C;
    /* 0x9E */ short unk9E;
    /* 0xA0 */ short unkA0;
    /* 0xA2 */ short unkA2;
    /* 0xA4 */ short unkA4;
    /* 0xA6 */ short unkA6;
    /* 0xA8 */ short unkA8;
    /* 0xAA */ short unkAA;
    /* 0xAC */ short unkAC;
    /* 0xAE */ u8 unkAE;
    /* 0xAF */ u8 unkAF;
    /* 0xB0 */ short unkB0;
    /* 0xB2 */ short unkB2;
    /* 0xB4 */ short unkB4;
    /* 0xB6 */ short unkB6;
    /* 0xB8 */ short unkB8;
    /* 0xBA */ short unkBA;
    /* 0xBC */ short unkBC;
    /* 0xBE */ short unkBE;
    /* 0xC0 */ short unkC0;
    /* 0xC2 */ short unkC2;
    /* 0xC4 */ short unkC4;
    /* 0xC6 */ short unkC6;
    /* 0xC8 */ short unkC8;
    /* 0xCA */ u8 padCA[0x250 - 0xCA];
    /* 0x250 */ LineF2 lines[2][24];
    /* 0x550 */ DrMode dm[2];
    /* 0x568 */ Sprt spr0[2];
    /* 0x590 */ Sprt spr1[2];
} Player;

/* generic object (0x34 bytes), D_800A4940[] */
typedef struct Obj {
    /* 0x00 */ short flags;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ int x;
    /* 0x08 */ int y;
    /* 0x0C */ int vx;
    /* 0x10 */ int vy;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ short unk1C;
    /* 0x1E */ short unk1E;
    /* 0x20 */ short unk20;
    /* 0x22 */ short unk22;
    /* 0x24 */ short unk24;
    /* 0x26 */ short unk26;
    /* 0x28 */ short unk28;
    /* 0x2A */ short unk2A;
    /* 0x2C */ short unk2C;
    /* 0x2E */ short unk2E;
    /* 0x30 */ short unk30;
    /* 0x32 */ short unk32;
} Obj;

typedef struct {
    short x, y;
} SVec2;

typedef struct {
    u8 r, g, b, a;
} Byte4;

extern Player D_80081430;
extern short D_8008144C[];
extern SVec2 D_800819E8[];
extern short D_8006A0D8[];
extern short D_80080190[];
extern u16 D_8007F342;
extern short D_8007F3D0;
extern short D_8007F398[];
extern Byte4 D_80084A68[];
extern Obj D_800A4940[];

extern u8 D_80067DF4[][8];
extern u8 D_800682F4[];
extern u8 D_80068314[];

u8 D_8007F250[8];
u8 D_8007F258[8];
u16 D_8007F30A;
short D_8007F30C;
u8 *D_8007F310;
u8 *D_8007F318;
u8 *D_8007F324;
u8 *D_8007F328;
u8 *D_8007F344;
u8 *D_8007F348;
u8 *D_8007F34C;
u8 *D_8007F358;
short D_8007F38A;
short D_8007F388;
short D_8007F394;
short D_8007F3B6;
short D_8007F3B8;
short D_8007F364;
extern SprTab D_80067BEC[];
extern SprTab D_800679EC[];
void func_80055BD4(void *ot, void *p);
extern u8 D_80067CF4[][8];

int func_8001AD60(Player *o);
void func_8003AD78(int a);
void func_80014864(Player *o);
short func_80022D34(int dx, int dy);
void func_80026C78(Obj *o);
int func_8001EBD8(Player *o, int a);
void func_80013A34(char *s);
void func_800186E0(Player *o);
void func_80013AF8(void);
void func_80025D84();
void func_80030C8C(short x, short y, int t);
void func_800305DC(short x, short y, int t);
void func_80030A7C(short x, short y, int t);
void func_80030828(short x, short y, int t);
short func_8001C290(short idx, short bx, short h, u8 m0, u8 m1, short n, u8 *out);

void func_80018224(x, y, dir)
short x, y, dir;
{
    int r;

    D_80081430.x = x << 8;
    D_80081430.y = (y << 8) - 0x800;
    D_80081430.vy = 0x600;
    D_80081430.flags = (D_80081430.flags & 0xFFFE) | (dir != 0);
    r = func_8001AD60(&D_80081430);
    if (r & 0x8000) {
        D_80081430.flags |= 2;
    }
    D_80081430.unk1A = (r >> 16) & 0xFF;
    D_80081430.vx = D_80080190[D_80081430.unk1A];
    D_80081430.vy = 0;
    D_80081430.unk38 = (D_80081430.x >> 8) - (D_80081430.flags & 1);
    D_80081430.unk3A = D_80081430.y >> 8;
}

void func_80018300(Player *o, short type) {
    if ((o->flags & 0x8000) && !o->unk5C && !o->unk50) {
        o->unk50 = 0x3C;
        o->unk62 = 0;
        o->unk6C |= 0x80;
        D_8007F342 |= 0x400;
        switch (type) {
        case 3:
            func_8003AD78(0xB);
            o->unk52 = 1;
            o->unk54 = 0x80;
            o->unk58 = 0x20;
            o->unk56 = 0;
            o->unk20 = 0xF5;
            break;
        case 0:
        case 1:
        case 4:
            func_8003AD78(8);
            o->unk54 = 0x80;
            o->unk52 = 0;
            o->unk56 = 0;
            o->unk20 = 0xEF;
            break;
        case 2:
            o->unk54 = 2;
            o->unk52 = 0;
            o->unk20 = 0xEF;
            break;
        }
    }
}

void func_8001840C(short x, short y) {
    Byte4 *p;
    int i;

    x -= 0x18;
    y -= 0x20;
    D_8007F3B6 = x;
    D_8007F394 = 0;
    D_8007F3B8 = y;
    i = ((y >> 4) + 1) * D_8007F3D0 + 2;
    p = &D_80084A68[(x >> 4) + i];
    p[0].a += 0x2A;
    p[1].a += 0x2A;
    p[2].a += 0x2A;
    p += D_8007F3D0;
    p[0].a += 0x2A;
    p[1].a += 0x2A;
    p[2].a += 0x2A;
    p += D_8007F3D0;
    p[0].a += 0x2A;
    p[1].a += 0x2A;
    p[2].a += 0x2A;
}

void func_800184F4(void) {
    func_80014864(&D_80081430);
}

void func_80018518(void) {
    D_8008144C[0] = -1;
}

void func_80018528(Player *o) {
    short i;

    o->unk6C = 0;
    o->unk6E = 0;
    o->unk70 = 0;
    o->unk72 = 0;
    o->unk74 = 0;
    o->unk76 = 0;
    o->unk9A = 0;
    o->unk98 = 0;
    o->unk9C = 0;
    o->unk9E = 0;
    o->unk7C = 0;
    o->unk80 = 0;
    o->unk78 = 0;
    o->unk7A = 0;
    o->unkA2 = 0;
    o->unkA0 = 0;
    o->unk96 = 0;
    o->unk86 = 0;
    for (i = 0; i < 32; i++) {
        D_800819E8[i].x = D_8006A0D8[((i << 5) + 0x100) & 0x3FF] * 14 / 1024;
        D_800819E8[i].y = D_8006A0D8[(i << 5) & 0x3FF] * 14 / 1024;
    }
}

void func_80018620(Player *o) {
    short a;

    a = func_80022D34(o->unkB6 - o->unkC6, o->unkB8 - o->unkC8);
    o->unk92 = (D_8006A0D8[a & 0x3FF] + 8) >> 4;
    o->unk94 = (D_8006A0D8[(a - 0x100) & 0x3FF] + 8) >> 4;
    o->unk88 = o->unkA6 << 4;
    o->unk8C = o->unkA8 << 4;
    o->unk86 = o->unkAE | 0x8000;
    o->unk90 = (o->unk92 < 0) ? 0x30 : -0x30;
}

INCLUDE_ASM("asm/nonmatchings/code_80018224", func_800186E0);

#ifdef NON_MATCHING
/* 47 insns off (b must be short: it is loaded at entry). The table pointer t must share s0 with the (a+1)>>1 index; here it gets v1, so the index is computed before the table loads. */
static inline void inl_SetSprt(Sprt *p, u16 u, u16 w, u16 h, short x, short y) {
    p->u0 = u;
    p->x0 = x;
    p->y0 = y;
    p->w = w;
    p->h = h;
}

void func_80019AB4(Player *o, short x, short y, short a, short b, short ot) {
    SprTab *t;
    u16 tx, ty, tu, tv, tw, th;
    short i;

    if (x < -0x1F || x >= (short)D_8007F30A + 0x20 || y < -0x1F || y >= D_8007F30C + 0x20) {
        return;
    }
    t = &D_80067BEC[b & 7];
    tu = t->u - 0x80;
    tv = t->v;
    tw = t->w;
    th = t->h;
    tx = t->x;
    ty = t->y;
    i = ((a + 1) >> 1) & 0x1F;
    inl_SetSprt(&o->spr1[D_8007F364], tu, tw, th, x + tx, y + ty);
    o->spr1[D_8007F364].v0 = tv + 0x30;
    func_80055BD4(&D_8007FC30[D_8007F364].ot[ot], &o->spr1[D_8007F364]);
    t = &D_800679EC[i];
    tu = t->u - 0x80;
    tv = t->v;
    tw = t->w;
    th = t->h;
    tx = t->x;
    ty = t->y;
    inl_SetSprt(&o->spr0[D_8007F364], tu, tw, th, x + tx, y + ty);
    o->spr0[D_8007F364].v0 = tv + 0x30;
    func_80055BD4(&D_8007FC30[D_8007F364].ot[ot], &o->spr0[D_8007F364]);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[ot], &o->dm[D_8007F364]);
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80018224", func_80019AB4);
#endif

#ifdef NON_MATCHING
/* func_80019CF0: structure matches (91 insns off aligned). Remaining: the target keeps
   the line pointer in two registers (t2 and an s0 copy, both stepped by 0x10) and
   i in t9; here p is spilled. */
/* rope node, o + 0xA6 + 0x10 * k */
typedef struct {
    short x, y;
    short unk4, unk6;
    short flags;
    u8 len;
    u8 unkB;
    short unkC, unkE;
} RopeNode;

extern short D_800A4030[];
extern short D_800A40B8[];
extern SVec2 D_80067964[];
void func_80019AB4();

#define PRJX(v) (((v) - D_800A4030[0x20]) * 60 / 64 + 0xA0)
#define PRJY(v) (((v) - D_800A40B8[0x20]) * 60 / 64 + 0x70)

void func_80019CF0(Player *o) {
    LineF2 *p;
    RopeNode *n;
    SVec2 *v;
    short cnt, acc;
    short *pn;
    short i, d98, d9A;
    short x, y, nx, ny, s, e, len, ex, ey, pos, next;
    short sx, sy;
    u16 f;

    f = o->unk6C;
    if (o->unk6C & 0x8000) {
        if (f & 0x800) {
            if (o->unk86 & 0x8000) {
                sx = PRJX(o->unk88 >> 4);
                sy = PRJY(o->unk8C >> 4);
                func_80019AB4(o, sx, sy, (o->unk86 + 2) >> 2, (o->unk86 - o->unk90 * 2) >> 5, 0x25);
            }
        } else {
            sx = PRJX(o->unkA6);
            sy = PRJY(o->unkA8);
            func_80019AB4(o, sx, sy, (((RopeNode *)&o->unkA6)->flags + 2) >> 2, f & 7, 0x21);
        }
        cnt = 0x18;
        p = o->lines[D_8007F364];
        pn = &o->unkB6;
        acc = 0;
        d98 = o->unk98 - 12;
        if (d98 <= 0) {
            d98 = 1;
        }
        d9A = o->unk9A;
        if (d9A <= 0) {
            d9A = 1;
        }
        i = 1;
        n = (RopeNode *)&o->unkA6;
        v = &D_800819E8[((n->flags + 4) >> 3) & 0x1F];
        x = o->unkA6 + v->x;
        y = o->unkA8 + v->y;
        for (; i <= o->unkA4; i++) {
            n = (RopeNode *)pn;
            if ((n->flags & 0x80C0) != 0x80C0) {
                s = d9A * acc / d98;
                e = d9A * (acc + n->len) / d98;
                len = e - s;
                if (len <= 0) {
                    len = 1;
                }
                if (i != o->unkA4) {
                    ex = n[1].x - x;
                    ey = n[1].y - y;
                } else {
                    if (o->flags & 1) {
                        ex = o->unkA0 + D_80067964[o->unk78].x - x;
                    } else {
                        ex = o->unkA0 - D_80067964[o->unk78].x - x;
                    }
                    ey = o->unkA2 + D_80067964[o->unk78].y - y;
                }
                nx = x;
                ny = y;
                pos = s;
                while (1) {
                    LineF2 *q;
                    short ax, ay;

                    q = p++;
                    next = (pos | 0xF) + 1;
                    if (next > e) {
                        next = e;
                    }
                    ax = x + ex * (next - s) / len;
                    ay = y + ey * (next - s) / len;
                    q->x0 = PRJX(nx);
                    q->y0 = PRJY(ny);
                    q->x1 = PRJX(ax);
                    q->y1 = PRJY(ay);
                    if (pos & 0x10) {
                        q->r0 = 0xFF;
                        q->g0 = 0xE6;
                        q->b0 = 0xF0;
                    } else {
                        q->r0 = 0xF0;
                        q->g0 = 0x64;
                        q->b0 = 0x64;
                    }
                    nx = ax;
                    func_80055BD4(&D_8007FC30[D_8007F364].ot[0x21], q);
                    cnt--;
                    if (cnt <= 0 || next == e) {
                        break;
                    }
                    ny = ay;
                    pos = next;
                }
            }
            if (cnt <= 0) {
                break;
            }
            acc += n->len;
            pn += 8;
            x = pn[0];
            y = pn[1];
        }
    } else {
        if (o->unk86 & 0x8000) {
            sx = PRJX(o->unk88 >> 4);
            sy = PRJY(o->unk8C >> 4);
            func_80019AB4(o, sx, sy, (o->unk86 + 2) >> 2, (o->unk86 - o->unk90 * 2) >> 5, 0x25);
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80018224", func_80019CF0);
#endif

int func_8001A484(Player *o) {
    if (o->unk6C & 0x200) {
        o->unk6C = (o->unk6C & ~0x200) | 0x800;
        func_8003AD78(7);
        func_80018620(o);
        return 1;
    }
    return 0;
}

void func_8001A4DC(Player *o) {
    Obj *e;

    if (o->unk7C && (o->unk7C & 0xF000) == 0x1000) {
        e = &D_800A4940[o->unk7C & 0xFF];
        if (e->unk24 && e->unk24 != -0x10) {
            func_80026C78(e);
        }
        e->unk24 = 0x78;
        e->flags &= 0xE0FF;
    }
    o->unk6C &= 0x9FFF;
}

/* ":\n:ERROR!!\n:\n" -- shared with func_800186E0 (still asm) */
INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_80010158);
extern char D_80010158[];

void func_8001A584(Player *o) {
    Obj *e;

    if (func_8001EBD8(o, 0)) {
        func_80013A34(D_80010158);
    }
    o->unk9A = o->unk98;
    func_8001A484(o);
    if (o->unk7C && (o->unk7C & 0xF000) == 0x1000) {
        e = &D_800A4940[o->unk7C & 0xFF];
        if (e->unk24 && e->unk24 != -0x10) {
            func_80026C78(e);
        }
        e->unk24 = 0x78;
        e->flags &= 0xE0FF;
    }
    o->unk6C &= 0x9FFF;
}

void func_8001A654(Player *o) {
    o->unk92 = (o->unkA6 - o->unkB6 >= 0) ? 0x18 : -0x18;
    o->unk94 = -0x40;
    o->unk88 = o->unkA6 << 4;
    o->unk8C = o->unkA8 << 4;
    o->unk86 = o->unkAE | 0x8000;
    o->unk90 = (o->unk92 < 0) ? 0x30 : -0x30;
}

void func_8001A6B8(void) {
    func_80018528(&D_80081430);
}

void func_8001A6DC(void) {
    func_800186E0(&D_80081430);
}

static inline void fill4(u8 *p, short j, int s, u8 c) {
    p[j] = c;
    p[s + j] = c;
    p[j + s * 2] = c;
    p[j + s * 3] = c;
}

void func_8001A700(u8 *buf, short *hdr) {
    int i;
    short j;
    u8 *src1;
    u8 *src2;
    u8 *p;
    int w, h;
    u8 c;

    D_8007F388 = hdr[1] * 2;
    D_8007F38A = hdr[2] * 2;
    for (i = 0; i < 0x8000; i++) {
        buf[i] = 0;
    }
    if (D_8007F388 * (D_8007F38A + 8) * 2 > 0x7FFF) {
        func_80013AF8();
    }
    D_8007F348 = buf + D_8007F388 * 4 - D_8007F388;
    D_8007F328 = buf + D_8007F388 * (D_8007F38A + 8);
    D_8007F358 = D_8007F328 + D_8007F388 * 4 - D_8007F388;
    D_8007F324 = buf;
    D_8007F310 = buf + D_8007F388 * 4;
    D_8007F318 = D_8007F328 + D_8007F388 * 4;
    D_8007F344 = D_8007F310 + D_8007F388 * D_8007F38A;
    D_8007F34C = D_8007F318 + D_8007F388 * D_8007F38A;
    src1 = (u8 *)&hdr[hdr[0] + 1] + hdr[4] * 2;
    src2 = src1 + D_8007F388 * D_8007F38A;
    for (j = 0; j < D_8007F388 * D_8007F38A; j++) {
        D_8007F310[j] = *src1++;
        D_8007F318[j] = *src2++;
    }
    w = D_8007F388;
    h = D_8007F38A;
    D_8007F30A = w << 3;
    D_8007F30C = h << 3;
    D_8007F348 = D_8007F310 - w;
    D_8007F358 = D_8007F318 - w;
    D_8007F344 = D_8007F310 + w * h;
    D_8007F34C = D_8007F318 + w * h;
    for (j = 0; j < D_8007F388; j++) {
        fill4(D_8007F348, j, -D_8007F388, D_800682F4[D_8007F310[j]]);
        fill4(D_8007F344, j, D_8007F388, D_80068314[D_8007F344[j - D_8007F388]]);
        fill4(D_8007F358, j, -D_8007F388, D_8007F318[j]);
        fill4(D_8007F34C, j, D_8007F388, D_8007F34C[j - D_8007F388]);
    }
}

void func_8001AA38(void) {
    short i;
    short x, y;
    short idx, skip;
    short v;
    u8 a, b;

    for (i = 0; i < 4; i++) {
        D_8007F398[i] = 0;
    }
    idx = 0;
    skip = 0;
    for (y = 0; y < D_8007F38A; y++, idx++) {
        for (x = 0; x < D_8007F388 - 1; idx++, x++) {
            if (skip == 0) {
                if (D_8007F310[idx]) {
                    a = 0;
                } else {
                    a = D_8007F318[idx];
                }
                if (D_8007F310[idx + 1]) {
                    b = 0;
                } else {
                    b = D_8007F318[idx + 1];
                }
                v = b | (a << 8);
                switch (v & 0xFF00) {
                case 0x200:
                    if (!(v & 0xFC)) {
                        D_8007F318[idx + 1] = 0;
                        skip = 1;
                        D_8007F398[v & 3] = x + y * D_8007F388;
                    }
                    if ((v & 0xFE) == 4) {
                        func_80018224((x << 3) + 8, (y << 3) + 8, v == 0x204);
                        skip = 1;
                        D_8007F318[idx] = D_8007F318[idx + 1] = 0;
                    }
                    break;
                case 0x400:
                case 0x500:
                    func_80025D84((x << 3) + 8, (y << 3) + 8, (v & 0xFF00) == 0x400, v & 0xFF);
                    skip = 1;
                    D_8007F318[idx] = D_8007F318[idx + 1] = 0;
                    break;
                default:
                    if ((v & 0xFC00) == 0x1C00) {
                        func_80030C8C(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF000) == 0x2000) {
                        func_800305DC(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF000) == 0x3000) {
                        func_80030A7C(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF800) == 0x4000 || (v & 0xF800) == 0x4800) {
                        func_80030828(x, y, (u8)(v >> 8));
                    }
                    break;
                }
            } else {
                skip--;
            }
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_80010168);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_80010368);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_800103A8);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_800103E8);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_80010428);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_80010468);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", D_800104A8);

INCLUDE_ASM("asm/nonmatchings/code_80018224", func_8001AD60);

int func_8001BDDC(short x, short y) {
    short i;
    short end;
    short sub;
    short mask;
    u8 *p;

    x -= 8;
    if (y < 0) {
        y = 0;
    }
    if (y > D_8007F30C) {
        y = D_8007F30C;
    }
    if ((u16)x > (u16)(D_8007F30A - 0x10)) {
        return -1;
    }
    i = x & 7;
    sub = y & 7;
    mask = 0xFF << i;
    p = D_8007F310 + (x >> 3) + (y >> 3) * D_8007F388;
    end = i | 0x10;
    for (; i < end; i = (i + 8) & ~7, p++) {
        if (end - i < 8) {
            mask &= (0xFF << (end - i)) ^ 0xFF;
        }
        if (D_80067DF4[*p][sub] & mask) {
            return -1;
        }
        mask = 0xFF;
    }
    return 0;
}

#ifdef NON_MATCHING
/* 2 insns off (aligned): reorg moves nm = ~m into the first bnez delay slot. The target seems to have a
   label between the p computation and the first test (the backward scan stops there). The int t
   (product) gets tied to (py >> 3) by local-alloc, giving the target's a1. */
u8 D_8007F248[8];
#define TCOL(p, a, b) (D_80067CF4[*(p)][a] | D_80067CF4[*(p)][b])

short func_8001BF00(short x, short y) {
    short s;
    short c;
    short px, py;
    int t;
    u8 m;
    int nm;
    u8 *p;
    u8 *q;

    py = y - 0x10;
    px = x - 8;
    if (py < -0x20) {
        py = -0x20;
    }
    if (py > D_8007F30C) {
        py = D_8007F30C;
    }
    if ((u16)px > (u16)(D_8007F30A - 0x10)) {
        return -1;
    }
    t = py >> 3;
    t *= D_8007F388;
    p = D_8007F310 + (px >> 3) + t;
    m = D_8007F248[py & 7];
    nm = ~m;
    c = s = px & 7;
    do {
    if (TCOL(p, c, 7) & m) {
        goto fail;
    }
    q = p + 1;
    p += D_8007F388;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += D_8007F388;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += D_8007F388;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += D_8007F388;
    if (nm & TCOL(p, c, 7)) {
        goto fail;
    }
    if (c != 0) {
        p = q;
        if (TCOL(p, 0, 7) & m) {
            goto fail;
        }
        q = p + 1;
        p += D_8007F388;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += D_8007F388;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += D_8007F388;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += D_8007F388;
        if (nm & TCOL(p, 0, 7)) {
            goto fail;
        }
    }
    p = q;
    c = (s + 0xF) & 7;
    if (TCOL(p, c, 0) & m) {
        goto fail;
    }
    p += D_8007F388;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += D_8007F388;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += D_8007F388;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += D_8007F388;
    if (nm & TCOL(p, c, 0)) {
        goto fail;
    }
    } while (0);
    return 0;
fail:
    return -1;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80018224", func_8001BF00);
#endif

short func_8001C290(short idx, short bx, short h, u8 m0, u8 m1, short n, u8 *out) {
    u8 *ptr[8];
    u8 buf[8];
    u8 *p0;
    u8 *p1;
    u8 a, b, c;
    short i, j, k, t, idx2;

    if (n >= 8) {
        func_80013AF8();
    }
    b = 0;
    a = 0;
    k = bx;
    t = idx;
    p0 = &D_80067CF4[D_8007F310[idx]][bx];
    idx2 = idx + D_8007F388 * n;
    p1 = &D_80067CF4[D_8007F310[idx2]][bx];
    for (i = 1; i < n; i++) {
        buf[i] = 0;
        ptr[i] = &D_80067CF4[D_8007F310[idx + D_8007F388 * i]][bx];
    }
    for (j = 0; j < h; j++) {
        a |= *p0++;
        b |= *p1++;
        for (i = 1; i < n; i++) {
            buf[i] |= *ptr[i]++;
        }
        if (++k >= 8) {
            k = 0;
            t++;
            idx2++;
            p0 = D_80067CF4[D_8007F310[t]];
            p1 = D_80067CF4[D_8007F310[idx2]];
            for (i = 1; i < n; i++) {
                ptr[i] = D_80067CF4[D_8007F310[t + D_8007F388 * i]];
            }
        }
    }
    a &= m0;
    out[0] = a;
    c = 0;
    for (i = 1; i < n; i++) {
        c |= out[i] = buf[i];
    }
    out[n] = b & m1;
    return (u8)(out[n] | (a | c));
}

short func_8001C620(int x, int y, u8 *out, short *pos) {
    short px, py;
    short bx, by;
    short h;
    short n, i;
    short idx;

    py = (y >> 8) - 6;
    by = py & 7;
    px = (x >> 8) - 6;
    bx = px & 7;
    if (py < -0xC) {
        py = -0xC;
        by = 4;
    }
    if (py >= D_8007F30C) {
        py = D_8007F30C;
        by = 0;
    }
    h = by + 0xC;
    if ((u16)px > (u16)(D_8007F30A - 0xC)) {
        out[0] = D_8007F250[by];
        n = ((h | 7) - by) >> 3;
        for (i = 1; i < n; i++) {
            out[i] = 0xFF;
        }
        out[n] = D_8007F258[h & 7];
        return -1;
    }
    idx = D_8007F388 * (py >> 3) + (px >> 3);
    pos[0] = px;
    pos[1] = py;
    pos[2] = bx;
    pos[3] = by;
    return func_8001C290(idx, bx, 0xC, D_8007F250[by], D_8007F258[h & 7], h >> 3, out);
}

#ifdef NON_MATCHING
/* func_8001C7BC: 43 insns off (aligned), same size minus one reorg delay-slot steal.
   Left: hit/y2 get s7/fp swapped, sx/yy get s0/s1 swapped, and the
   (u16)x2 < D_8007F30A load is CSEd early (lhu a3) instead of reloaded in the block. */
u8 D_8007F260[8];
u8 D_8007F268[8];
u8 D_8007F270[8];
short func_8001D814(short x, short y);

int func_8001C7BC(Player *o) {
    u8 out[8];
    short pos[4];
    short ty;
    short loop;
    short again;
    int ox, oy;
    int nx, ny, ny2;
    int av;
    short hit, flags, tx;
    int sx, x2, cx, cy;
    short i, j, yy, x3, by, py, k;
    int m;
    int prev;
    int idx;
    u8 c;

    loop = 2;
    ox = o->x;
    hit = 0;
    oy = o->y;
    flags = hit;
    nx = ox + o->vx;
    ny = oy + o->vy;
    do {
        again = 1;
        ty = tx = -1;
        if (!func_8001C620(nx, ny, out, pos)) {
            o->x = nx;
            o->y = ny;
            return (hit << 16) | (u16)flags;
        }
        if ((u16)((nx >> 8) - 6) > (short)D_8007F30A - 0xC) {
            goto check;
        }
        by = pos[3];
        if (flags & 0xC000) {
            flags |= 1;
            return flags;
        }
        prev = 0;
        tx = -1;
        for (i = prev; i < 12; i++) {
            j = by + i;
            m = out[j >> 3] & D_8007F260[j & 7];
            if (m) {
                if (tx < 0 && i != 0 && prev == 0) {
                    tx = i - 1;
                }
            } else if (prev && tx < 6) {
                ty = i;
                tx = -1;
            }
            prev = m;
        }
        if (ty < 0) {
            if (tx < 0) {
                goto check;
            }
        } else if (tx >= 0) {
            goto check;
        }
        av = o->vx;
        if (av < 0) {
            av = -av;
        }
        if (ty >= 0) {
            ny2 = (ny & 0xFFFF00) + (ty << 8);
            if (((ny2 >> 8) - (oy >> 8) - 1) * 2 > (av >> 8)) {
                goto check;
            }
            sx = nx >> 8;
            yy = ty + (ny >> 8) - 7;
            if ((func_8001D814(sx - 6, yy) & 0x7E00) == 0x1E00) {
                goto check;
            }
            if ((func_8001D814(sx + 5, yy) & 0x7E00) == 0x1C00) {
                goto check;
            }
            ny = ny2;
            flags = (flags & 0x3AFF) | 0x4100;
            hit = 0;
        }
        if (tx >= 0) {
            int y2;

            ny2 = (ny | 0xFF) + ((tx - 11) << 8);
            y2 = ny2 >> 8;
            if ((av >> 8) < ((oy >> 8) - y2 - 1) * 2) {
                goto check;
            }
            sx = nx >> 8;
            x3 = sx - 6;
            yy = tx + (ny >> 8) - 5;
            if ((func_8001D814(x3, yy) & 0x7E00) == 0x1A00) {
                goto check;
            }
            if ((func_8001D814(sx + 5, yy) & 0x7E00) == 0x1800) {
                goto check;
            }
            ny = ny2;
            flags = (flags & 0x3AFF) | 0x8400;
            {
                short px, py, bx, by, idx, s;
                int k;

                px = x3;
                py = y2 + 0x1B;
                s = bx = px & 7;
                by = py & 7;
                if (py < -0xC) {
                    py = -0xC;
                    by = 4;
                }
                if (py >= D_8007F30C) {
                    py = D_8007F30C;
                    by = 0;
                }
                idx = D_8007F388 * (py >> 3) + (px >> 3);
                m = D_8007F268[bx];
                for (i = hit = 0; i < 12; i += 8 - s, idx++, m = 0xFF, s = 0) {
                    k = 12 - i;
                    if (k < 8) {
                        m &= D_8007F270[k];
                    }
                    if (m & D_80067DF4[D_8007F310[idx]][by]) {
                        if (hit < D_8007F318[idx]) {
                            hit = D_8007F318[idx];
                        }
                    }
                }
            }
        }
        again = 0;
    check:
        if (again) {
            int x0;

            x0 = nx >> 8;
            x2 = x0 - 6;
            if (x2 < 0) {
                nx = 0x600;
                flags = (flags & 0xFF) | 0x2000;
                continue;
            }
            if ((short)D_8007F30A < x0 + 6) {
                nx = ((short)D_8007F30A - 6) << 8;
                flags = (flags & 0xFF) | 0x1000;
                continue;
            }
            yy = 0;
            c = 0;
            if (ty >= 0 && tx < 0) {
                if (o->vx >= 0) {
                    x2 = x0 + 5;
                }
                yy = ty + (ny >> 8) - 7;
                if ((u16)x2 < D_8007F30A && (u16)yy < (u16)D_8007F30C) {
                    c = (func_8001D814(x2, yy) >> 8) & 0x7F;
                }
            }
            if (ty < 0 && tx >= 0) {
                if (o->vx < 0) {
                    x2 = (nx >> 8) - 6;
                } else {
                    x2 = (nx >> 8) + 5;
                }
                yy = tx + (ny >> 8) - 5;
                if ((u16)x2 < D_8007F30A && (u16)yy < (u16)D_8007F30C) {
                    c = (func_8001D814(x2, yy) >> 8) & 0x7F;
                }
            }
            if (o->vx < 0) {
                if ((c & 0xFA) == 0x1A) {
                    c = D_80067DF4[c][yy & 7];
                    for (i = 0; i < 8; i++) {
                        if (!(c & D_8007F260[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (tx >= 0) {
                        j = i + (11 - tx) / 2;
                    }
                    if (ty >= 0) {
                        j = i + ty / 2;
                    }
                    if ((i ^ j) & 0xFFF8) {
                        i = (i & ~7) + 8;
                    } else {
                        i = j;
                    }
                    nx = ((nx - 0x600) & 0xFFF800) + ((i + 6) << 8);
                    if ((ox & 0xFFFF00) + 0x300 < nx) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x2800;
                    hit = 0;
                } else {
                    nx = ((nx - 0x600) & 0xFFF800) + 0xE00;
                    if ((ox & 0xFFFF00) + 0x100 < nx) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x2000;
                    hit = 0;
                }
            } else {
                if ((c & 0xFA) == 0x18) {
                    c = D_80067DF4[c][yy & 7];
                    for (i = 7; i >= 0; i--) {
                        if (!(c & D_8007F260[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (tx >= 0) {
                        j = i - (11 - tx) / 2;
                    }
                    if (ty >= 0) {
                        j = i - ty / 2;
                    }
                    if (((i + 1) ^ (j + 1)) & 0xFFF8) {
                        i = ((i + 1) & ~7) - 1;
                    } else {
                        i = j;
                    }
                    nx = ((nx + 0x500) & 0xFFF800) + ((i - 5) << 8) + 0xFF;
                    if (nx < (ox & 0xFFFF00) - 0x300) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x1200;
                    hit = 0;
                } else {
                    nx = ((nx + 0x500) & 0xFFF800) - 0x501;
                    if (nx < (ox & 0xFFFF00) - 0x100) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x1000;
                    hit = 0;
                }
            }
        }
    } while (--loop != -1);
    flags |= 1;
    return flags;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80018224", func_8001C7BC);
#endif
