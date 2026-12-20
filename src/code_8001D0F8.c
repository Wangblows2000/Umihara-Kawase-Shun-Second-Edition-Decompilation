#include "common.h"

typedef struct Obj Obj;

struct Obj {
    u16 unk0;
    u16 pad2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    u16 unk14;
    u16 unk16;
    u16 unk18;
    s16 unk1A;
};

u8 D_8007F278[8];
u8 *D_8007F310;
u8 *D_8007F318;
u16 D_8007F30A;
short D_8007F30C;
u16 D_8007F388;
short D_8007F364;
short D_8007F3C0;
short D_8007F3CC;
short D_8007F3CE;
short D_8007F3D0;
short D_8007F3D2;
short D_8007F3D4;
short D_8007F3D6;
short D_8007F3D8;
short D_8007F3DA;

typedef struct {
    s16 pad0[2];
    s16 x0;
    s16 y0;
    s16 pad8[6];
    s16 x1;
    s16 y1;
} Seg;

typedef struct {
    u8 addr[3];
    u8 len;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} Prim20; /* SPRT */

int *func_80037ECC(char *, int);
void func_80037EEC(void *);
void func_8005311C(RECT *, void *); /* LoadImage */
void func_80052E70(int);            /* DrawSync */
extern char *D_800684F4[];

typedef struct {
    u32 tag;
    u32 code[2];
} Prim12; /* DR_MODE */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv;
    u16 clut;
} Sprt16; /* SPRT_16 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv;
    u16 clut;
    s16 w, h;
} Sprt; /* SPRT */

extern u8 D_80067CF4[];
extern u8 D_80067DF4[][8];
extern u16 D_8007F630[];
typedef struct {
    u8 pad0[0x38];
    u16 unk38; /* camera target x */
    u16 unk3A; /* camera target y */
} PlayerCam;
extern PlayerCam D_80081430;
typedef struct {
    u8 tp;   /* draw-mode / tpage index, 0 = empty */
    u8 clut; /* index into D_800931B0 */
    u16 uv;
} Byte4; /* BG map cell */
extern Byte4 D_80081A68[];
extern Byte4 D_80084A68[];
extern u16 D_800931B0[];
extern s16 D_800933B0[];
void func_80013AF8(void);
extern Prim12 D_800A33B0[];
u16 func_80055BB4(int, int); /* GetClut */
u16 func_80055B74(int, int, int, int); /* GetTPage */
void func_80055D54(void *, int, int, int, void *); /* SetDrawMode */
typedef struct {
    u8 data[0x2284];
} BgPrims;
typedef struct {
    u8 data[0x3310];
} FgPrims;
extern BgPrims D_80088688[];
extern FgPrims D_8008CB90[];
void *func_8002198C(short, short, Byte4 *, void *);
void func_80055CF4(void *); /* SetSprt16 */
void func_80055C84(void *, int); /* SetSemiTrans */
void func_80055C54(void *, int); /* SetShadeTex */
void *func_80021C24(short, short, Byte4 *, void *);
void func_80055D14(void *); /* SetSprt */
void func_80021F2C(void);
void func_80055C14(void *, void *, void *); /* AddPrims */
extern u16 D_800683F4[][2];
short func_80020CB4(short, short, short, short, short *);
extern Prim12 D_800A3FB0[];
extern Prim12 D_800A3FC8[];
extern Prim20 D_800A3FE0[];
extern Prim20 D_800A4008[];

#ifdef NON_MATCHING
/* Tile collision probe (returns height<<16 | hit mask). 25 insns differ:
 * in the original px stays live in $t0 until px >> 3, so the mask is built
 * before the row add (mflo/row add sit right before the loop test); here
 * px dies at px & 7 and the scheduler swaps the two. Needs D_80067DF4 as
 * u8[][8] and the separate mask temp m (gives the mlo copy). */
int func_8001D0F8(short x, short y)
{
    short px, py;
    short i;
    short row;
    short end;
    unsigned int mlo, mhi, m;
    short best;
    int acc;
    u8 *pa, *pb;
    short h0, h1;
    short b;

    py = y - 2;
    px = x - 2;
    if (py < -0x10) {
        py = -0x10;
    }
    if (py >= D_8007F30C + 0x10) {
        py = D_8007F30C + 0x10;
    }
    best = 0;
    acc = 0;
    i = py & 7;
    row = D_8007F388 * (py >> 3);
    m = 0xF << (px & 7);
    mhi = m >> 8;
    mlo = m;
    row += px >> 3;
    end = (py & 7) + 4;
    while (i < end) {
        pa = &D_80067DF4[D_8007F310[row]][i & 7];
        pb = &D_80067DF4[D_8007F310[row + 1]][i & 7];
        h0 = D_8007F318[row];
        h1 = D_8007F318[row + 1];
        do {
            b = (*pa++ & mlo) | (*pb++ & mhi);
            if (b) {
                if ((mlo & b) && best < h0) {
                    best = h0;
                }
                if ((b & mhi) && best < h1) {
                    best = h1;
                }
            }
            acc |= b;
            i++;
        } while ((i & 7) && i < end);
        row += D_8007F388;
    }
    return (best << 16) | (acc & 0xFF);
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8001D0F8", func_8001D0F8);
#endif

INCLUDE_ASM("asm/nonmatchings/code_8001D0F8", func_8001D29C);

int func_8001D720(Obj *o)
{
    int v;

    v = func_8001AD60(o);
    o->unk1A = (v >> 16) & 0xFF;
    o->unk0 = (o->unk0 & 0xF0FF) | (v & 0xF00);
    return v;
}

int func_8001D764(Obj *o)
{
    int v;

    v = func_8001C7BC(o);
    o->unk1A = (v >> 16) & 0xFF;
    o->unk0 &= 0xF0FF;
    return v;
}

int func_8001D7A0(Obj *o)
{
    int v;

    v = func_8001D29C(o);
    o->unk1A = (v >> 16) & 0xFF;
    o->unk0 &= 0xF0FF;
    return v;
}

short func_8001D7DC(short x, short y)
{
    int a[2];
    int b[2];

    return func_8001C620(x << 8, y << 8, a, b);
}

short func_8001D814(short x, short y)
{
    short idx;
    u8 c;
    int bit;

    if ((u16)x >= D_8007F30A) {
        return -1;
    }
    if (y < 0) {
        y = -1;
    }
    if (D_8007F30C < y) {
        y = D_8007F30C;
    }
    idx = D_8007F388 * (y >> 3) + (x >> 3);
    c = D_8007F310[idx];
    bit = D_80067CF4[(x & 7) + c * 8] & D_8007F278[y & 7];
    if (bit) {
        return (c << 8) | (short)(D_8007F318[idx] | 0x8000);
    }
    return 0;
}

typedef struct {
    short x, y;
    short unk4, unk6;
    short flags;
    u8 unkA;
    u8 unkB;
    short unkC, unkE;
} RSeg; /* rope segment, 0x10 */

typedef struct {
    u8 pad0[0x38];
    short unk38;
    short unk3A;
    u8 pad3C[0x30];
    short unk6C;
    u8 pad6E[0x2A];
    short unk98;
    u8 pad9A[0xA];
    short unkA4;
    RSeg seg[16];
} Rope;

int func_8001F6B4(Rope *, short);
short func_8001D900(Rope *, RSeg *, short *, short *);
short func_80023580(int, int);

INCLUDE_ASM("asm/nonmatchings/code_8001D0F8", func_8001D900);


int func_8001EBD8(Rope *o, int a)
{
    RSeg *base;
    RSeg *s;
    short px, py;
    short buf[4];
    short buf2[5];
    short n;
    short k; /* shift index, also the turn direction and the length sum */
    short i;
    short f;

    base = o->seg;
    if (!(o->unk6C & 0x8000)) {
        return 0;
    }
    D_8007F3C0 = 0x100;
    s = &base[o->unkA4];
    s[1].x = px = o->unk38;
    s[1].y = py = o->unk3A;
    if ((px - s[1].unk4) | (py - s[1].unk6)) {
        s[1].flags |= 0x4000;
    }
    if (func_8001F6B4(o, a)) {
        return 1;
    }
    for (s = &o->seg[1]; s <= &base[o->unkA4];) {
        f = 1;
        if ((s->flags & 0x80C0) != 0x80C0 && func_80020CB4(s->x, s->y, s[1].x, s[1].y, buf)) {
            if (func_8001D900(o, s, buf, buf2)) {
                return 1;
            }
            k = o->unkA4;
            if (k >= 14) {
                return 1;
            }
            o->unkA4 = k + 1;
            k++;
            i = s - base;
            for (; k >= i; k--) {
                base[k + 1] = base[k];
            }
            s[1].unk4 = s->unk4;
            s[1].unk6 = s->unk6;
            s[1].flags = buf2[4] | 0xC000;
            s[1].unkB = buf[2];
            s[1].unkC = buf2[0];
            s[1].unkE = buf2[1];
            s[1].x = buf2[2];
            s[1].y = buf2[3];
        }
        if ((s->flags & 0x80C0) == 0x8080 && ((s->flags | s[1].flags) & 0x4000)) {
            switch ((((s->x - s->unkC) | (s->y - s->unkE)) & 4) | ((s->flags & 0x3000) >> 12)) {
            case 3:
            case 4:
                k = (s[1].y - s->y) - (s[1].x - s->x);
                break;
            case 0:
            case 7:
                k = (s->y - s[1].y) + (s[1].x - s->x);
                break;
            case 5:
            case 6:
                k = (s[1].y - s->y) + (s[1].x - s->x);
                break;
            default:
                k = (s->y - s[1].y) - (s[1].x - s->x);
                break;
            }
            if (k > 0) {
                k = o->unkA4;
                if (k >= 14) {
                    return 1;
                }
                o->unkA4 = k + 1;
                k++;
                i = s - base;
                for (; k >= i; k--) {
                    base[k + 1] = base[k];
                }
                s[1].unk4 = s->unk4;
                s[1].unk6 = s->unk6;
                s[1].unkC = s->unkC;
                s[1].unkE = s->unkE;
                s[1].unkB = s->unkB;
                s[1].flags = (s->flags & ~0x40C0) ^ 0x5000;
                s->flags = (s->flags & ~0x40C0) | 0xC0;
                if (s->flags & 0x2000) {
                    s[1].x = s->unkC + (s->y - s[1].unkE);
                    s[1].y = s[1].unkE - (s->x - s->unkC);
                } else {
                    s[1].x = s->unkC - (s->y - s->unkE);
                    s[1].y = s->unkE + (s->x - s->unkC);
                }
            }
        }
        if (s != &base[1] && (s->flags & 0x8000)) {
            if ((s[-1].flags | (s->flags | s[1].flags)) & 0x4000) {
                if ((s[-1].flags & 0x80C0) == 0x80C0) {
                    switch ((((s[-1].x - s[-1].unkC) | (s[-1].y - s[-1].unkE)) & 4) | ((s[-1].flags & 0x3000) >> 12)) {
                    case 3:
                    case 4:
                        k = (s[-1].y - s[1].y) + (s[1].x - s[-1].x);
                        break;
                    case 0:
                    case 7:
                        k = (s[1].y - s[-1].y) - (s[1].x - s[-1].x);
                        break;
                    case 5:
                    case 6:
                        k = (s[-1].y - s[1].y) - (s[1].x - s[-1].x);
                        break;
                    default:
                        k = (s[1].y - s[-1].y) + (s[1].x - s[-1].x);
                        break;
                    }
                } else {
                    k = (s->x - s[-1].x) * (s[1].y - s[-1].y) - (s->y - s[-1].y) * (s[1].x - s[-1].x);
                    if (!(s->flags & 0x2000)) {
                        k = -k;
                    }
                }
                if (k >= 0) {
                    k = s - base;
                    s[-1].flags &= ~0x40;
                    n = o->unkA4;
                    for (; k <= n; k++) {
                        base[k] = base[k + 1];
                    }
                    s--;
                    o->unkA4--;
                    f = 0;
                }
            }
        }
        if (f) {
            if ((s->flags | s[1].flags) & 0x4000) {
                if ((s->flags & 0x80C0) == 0x80C0) {
                    s->unkA = 1;
                } else {
                    s->unkA = func_80023580(s[1].x - s->x, s[1].y - s->y);
                }
            }
            s++;
        }
        if ((D_8007F3C0 -= 8) <= 0) {
            return -1;
        }
    }
    s = &base[o->unkA4];
    k = 0;
    s[1].unk4 = s[1].x;
    s[1].unk6 = s[1].y;
    s[1].flags &= ~0x4030;
    for (; s > base; s--) {
        s->unk4 = s->x;
        s->unk6 = s->y;
        s->flags &= ~0x4030;
        k += s->unkA;
    }
    o->unk98 = k;
    base->unk4 = base->x;
    base->unk6 = base->y;
    base->unkA = 12;
    base->flags &= ~0x4000;
    return 0;
}

int func_8001F398(Seg *s, int x, int y)
{
    short yy;
    short px;
    short py;
    short idx;
    int a;
    int b;
    int r;

    px = x;
    py = y;
    yy = y;
    if ((u16)py >= (u16)D_8007F30C) {
        if (py < 0) {
            yy = 0;
        } else {
            yy = D_8007F30C - 1;
        }
    }
    idx = D_8007F388 * (yy >> 3) + ((short)x >> 3);
    if (D_8007F310[idx]) {
        py -= D_8007F630[D_8007F318[idx]];
    }
    a = (py - s->y0) * (s->x1 - s->x0);
    b = (px - s->x0) * (s->y1 - s->y0);
    r = 0;
    if (a - b < 0) {
        r = -1;
    }
    return r;
}

#ifdef NON_MATCHING
/* Code/layout match; only callee-saved register assignment differs
 * (target: x=s0 out=s1 qy=s2 y=s3 qx=s4). The local dx/dy initialisers
 * emit D_80010548/D_80010554; the strings after them stay in D_80010560. */
short func_8001F488(u16 *p, short ang, short *out)
{
    short tmp[4];
    short dx[5] = { 1, 0, -1, 0, 1 };
    short dy[5] = { 0, 1, 0, -1, 0 };
    short a;
    short k;
    int r;
    int x, y;
    u16 *e;
    short *qx, *qy;

    if (out == NULL) {
        out = tmp;
    }
    a = ang >> 2;
    x = p[0] + D_800683F4[a & 0x3F][0];
    y = p[1] + D_800683F4[a & 0x3F][1];
    if ((u16)x >= D_8007F30A) {
        out[0] = x;
        out[1] = y;
        return -1;
    }
    if (func_80020CB4(p[0], p[1], x, y, out)) {
        return out[2] | 0x8000;
    }
    k = (a & 0x30) >> 4;
    qx = &dx[k];
    qy = &dy[k];
    r = func_8001D814(*qx + x, *qy + y);
    if (r == 0) {
        if (!(a & 0xF)) {
            goto end;
        }
        k++;
        qx = &dx[k];
        qy = &dy[k];
        r = func_8001D814(*qx + x, *qy + y);
        if (r == 0) {
            return 0;
        }
    }
    out[0] = *qx + x;
    out[1] = *qy + y;
    return r;
end:
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/code_8001D0F8", D_80010560);
#else
INCLUDE_RODATA("asm/nonmatchings/code_8001D0F8", D_80010548);

INCLUDE_RODATA("asm/nonmatchings/code_8001D0F8", D_80010554);

INCLUDE_ASM("asm/nonmatchings/code_8001D0F8", func_8001F488);
#endif

INCLUDE_ASM("asm/nonmatchings/code_8001D0F8", func_8001F6B4);

int func_80020BC4(Seg *s, int x, int y)
{
    short yy;
    short px;
    short py;
    short idx;
    int a;
    int b;
    int r;

    px = x;
    py = y;
    yy = y;
    if ((u16)py >= (u16)D_8007F30C) {
        if (py < 0) {
            yy = 0;
        } else {
            yy = D_8007F30C - 1;
        }
    }
    idx = D_8007F388 * (yy >> 3) + ((short)x >> 3);
    if (D_8007F310[idx]) {
        py -= D_8007F630[D_8007F318[idx]];
    }
    a = (py - s->y0) * (s->x1 - s->x0);
    b = (px - s->x0) * (s->y1 - s->y0);
    r = 0;
    if (a - b < 0) {
        r = -1;
    }
    return r;
}

u16 D_8007F38A;
u8 *D_8007F324;
u8 *D_8007F328;
u8 *D_8007F344;
u8 *D_8007F348;

/* Line-of-sight tile walk; dx doubles as the step counter. */
short func_80020CB4(short x0, short y0, short x1, short y1, short *out)
{
    short fx, fy;
    short cx, cy;
    short sx, sy;
    short dx, dy;
    short stride;
    short err;
    short maj, mn;
    int mask;
    short flag;
    u8 *p;
    u8 *q;

    if ((u16)x0 >= D_8007F30A || (u16)x1 >= D_8007F30A) {
        return 0;
    }
    cx = x0 >> 3;
    cy = y0 >> 3;
    fx = x0 & 7;
    fy = y0 & 7;
    if ((u16)cy >= D_8007F38A) {
        if (cy < 0) {
            p = D_8007F348 + cx;
        } else {
            p = D_8007F344 + cx;
        }
    } else {
        p = D_8007F310 + cy * (short)D_8007F388 + cx;
    }
    if (x0 <= x1) {
        sx = 1;
        dx = x1 - x0;
    } else {
        sx = -1;
        dx = x0 - x1;
    }
    if (y0 <= y1) {
        sy = 1;
        stride = D_8007F388;
        dy = y1 - y0;
    } else {
        sy = -1;
        dy = y0 - y1;
        stride = -D_8007F388;
    }
    if (dx > dy) {
        mn = dy;
        maj = dx;
        err = maj / 2;
        mask = 1 << fy;
        flag = 0;
        q = &D_80067CF4[*p * 8] + fx;
        for (dx = maj + 1; dx != 0; dx--) {
            if (*q & mask) {
                out[0] = fx + cx * 8;
                out[1] = fy + cy * 8;
                out[2] = p[D_8007F328 - D_8007F324] | (*p << 8);
                return 1;
            }
            err -= mn;
            if (err < 0) {
                err += maj;
                fy += sy;
                if ((u16)fy >= 8) {
                    fy &= 7;
                    cy += sy;
                    p += stride;
                    if ((u16)cy >= D_8007F38A) {
                        if (cy < 0) {
                            p = D_8007F348 + cx;
                        } else {
                            p = D_8007F344 + cx;
                        }
                    }
                    flag = 1;
                }
                mask = 1 << fy;
            }
            fx += sx;
            if ((u16)fx >= 8) {
                fx &= 7;
                cx += sx;
                p += sx;
                flag = 1;
            } else {
                q += sx;
            }
            if (flag) {
                flag = 0;
                q = &D_80067CF4[*p * 8] + fx;
            }
        }
        return 0;
    } else {
        mn = dx;
        maj = dy;
        err = maj / 2;
        mask = 1 << fy;
        flag = 0;
        q = &D_80067CF4[*p * 8] + fx;
        for (dx = maj + 1; dx != 0; dx--) {
            if (*q & mask) {
                out[0] = fx + cx * 8;
                out[1] = fy + cy * 8;
                out[2] = p[D_8007F328 - D_8007F324] | (*p << 8);
                return 1;
            }
            err -= mn;
            if (err < 0) {
                err += maj;
                fx += sx;
                if ((u16)fx >= 8) {
                    fx &= 7;
                    cx += sx;
                    p += sx;
                    flag = 1;
                } else {
                    q += sx;
                }
            }
            fy += sy;
            if ((u16)fy >= 8) {
                fy &= 7;
                cy += sy;
                p += stride;
                if ((u16)cy >= D_8007F38A) {
                    if (cy < 0) {
                        p = D_8007F348 + cx;
                    } else {
                        p = D_8007F344 + cx;
                    }
                }
                flag = 1;
            }
            mask = 1 << fy;
            if (flag) {
                flag = 0;
                q = &D_80067CF4[*p * 8] + fx;
            }
        }
    }
    return 0;
}

void func_80021124(void)
{
    short i;
    short m;

    D_8007F3DA = 0;
    D_8007F3D8 = 0;
    for (i = 0; i < 0xC00; i++) {
        D_80081A68[i].tp = 0;
    }
    for (i = 0; i < 0xF08; i++) {
        D_80084A68[i].tp = 0;
    }
    for (i = 0; i < 0xFF; i++) {
        D_800931B0[i] = func_80055BB4((i & 0xF) << 4, (i & 0xF0) / 16 + 0x1E2);
    }
    for (i = 0; i < 0xFF; i++) {
        m = ((i >> 6) & 3) - 1;
        if (m < 0) {
            m = 0;
        }
        func_80055D54(&D_800A33B0[i], 0, 0,
                      func_80055B74(m, 0, ((i & 0x3E) << 5) + 0x200, (i & 1) << 8), 0);
    }
}

void func_800212B0(short id)
{
    RECT r;
    int *tim;
    u8 *pix;
    u8 *row;
    short i;
    Prim20 *t;

    if (id >= 0) {
        tim = func_80037ECC(D_800684F4[id], 0);
        r.x = 0;
        r.y = 0x1E1;
        r.w = 0x100;
        r.h = 1;
        func_8005311C(&r, tim + 5);
        pix = (u8 *)(tim + 5);
        if (tim[1] & 8) {
            pix = (u8 *)((tim[2] / 4) * 4 + (int)tim + 0x14);
        }
        for (i = 0; i < 0xE0; i++) {
            row = pix + i * 320;
            r.x = 0x180;
            r.y = i;
            r.w = 0x80;
            r.h = 1;
            func_8005311C(&r, row);
            r.x = 0x180;
            r.y = i + 0x100;
            r.w = 0x20;
            r.h = 1;
            func_8005311C(&r, row + 0x100);
        }
        func_80052E70(0);
        func_80037EEC(tim);
    }
    for (i = 0; i < 2; i++) {
        func_80055D54(&D_800A3FB0[i], 0, 0, func_80055B74(1, 0, 0x180, 0), 0);
        D_800A3FE0[i].len = 4;
        D_800A3FE0[i].code = 0x64;
        func_80055C84(&D_800A3FE0[i], 1);
        func_80055C54(&D_800A3FE0[i], 0);
        D_800A3FE0[i].u0 = 0;
        D_800A3FE0[i].v0 = 0;
        D_800A3FE0[i].w = 0x100;
        D_800A3FE0[i].h = 0xE0;
        D_800A3FE0[i].x0 = 0;
        D_800A3FE0[i].y0 = 0;
        D_800A3FE0[i].clut = func_80055BB4(0, 0x1E1);
        func_80055D54(&D_800A3FC8[i], 0, 0, func_80055B74(1, 0, 0x180, 0x100), 0);
        t = &D_800A4008[i];
        t->len = 4;
        t->code = 0x64;
        func_80055C84(t, 1);
        func_80055C54(t, 0);
        t->u0 = 0;
        t->v0 = 0;
        t->w = 0x40;
        t->h = 0xE0;
        t->x0 = 0x100;
        t->y0 = 0;
        t->clut = func_80055BB4(0, 0x1E1);
    }
}

void func_80021590(s16 *h)
{
    short i;
    Byte4 *src;
    s16 *q;
    int lim;
    u16 w, ht;
    s16 *d;

    w = h[1];
    ht = h[2];
    D_8007F3D2 = w;
    D_8007F3CE = ht;
    D_8007F3D0 = w + 4;
    D_8007F3CC = ht + 2;
    src = (Byte4 *)(h + (h[0] + 1));
    for (i = 0; i < D_8007F3D2 * D_8007F3CE; i++) {
        D_80081A68[i] = *src++;
    }
    for (i = 0; i < D_8007F3D0 * D_8007F3CC; i++) {
        D_80084A68[i] = *src++;
    }
    lim = (D_8007F3D2 << 4) - 0x140;
    D_8007F3D4 = (lim * D_8007F3D8) / 4096;
    if (lim < D_8007F3D4) {
        D_8007F3D4 = lim;
    }
    if (D_8007F3D4 < 0) {
        D_8007F3D4 = 0;
    }
    lim = (D_8007F3CE << 4) - 0xE0;
    D_8007F3D6 = (lim * D_8007F3DA) / 4096;
    if (lim < D_8007F3D6) {
        D_8007F3D6 = lim;
    }
    if (D_8007F3D6 < 0) {
        D_8007F3D4 = 0;
    }
    if (h[3] >= 0x6000) {
        func_80013AF8();
    }
    q = (s16 *)((Byte4 *)(h + (h[0] + 1)) + h[1] * h[2] + (h[1] + 4) * (h[2] + 2)) + h[1] * h[2] * 4;
    d = D_800933B0;
    for (i = 0; i < h[3]; i++) {
        *d++ = *q++;
    }
    *d = 0;
}

void func_80021830(void)
{
    short t;
    short d;

    t = D_80081430.unk38 - D_8007F3D4;
    d = t - 0x80;
    if ((u16)d > 0x40) {
        if (d >= 0) {
            d = t - 0xC0;
            if (d > 7) {
                d = 7;
            }
        } else if (d < -7) {
            d = -7;
        }
        D_8007F3D4 += d;
        if (D_8007F3D4 < 0) {
            D_8007F3D4 = 0;
        }
        if (D_8007F3D4 > (short)D_8007F30A - 0x140) {
            D_8007F3D4 = D_8007F30A - 0x140;
        }
    }
    t = D_80081430.unk3A - D_8007F3D6;
    d = t - 0x60;
    if ((u16)d > 0x20) {
        if (d >= 0) {
            d = t - 0x80;
            if (d > 6) {
                d = 6;
            }
        } else if (d < -6) {
            d = -6;
        }
        D_8007F3D6 += d;
        if (D_8007F3D6 < 0) {
            D_8007F3D6 = 0;
        }
        if (D_8007F3D6 > D_8007F30C - 0xE0) {
            D_8007F3D6 = D_8007F30C - 0xE0;
        }
    }
}

void *func_8002198C(short cx, short cy, Byte4 *map, void *buf)
{
    Sprt16 s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    Byte4 *line;
    Byte4 *e;

    func_80055CF4(&s);
    func_80055C84(&s, 1);
    func_80055C54(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    ty = -(cy & 0xF);
    row = cy >> 4;
    j = 0;
    xs = -(cx & 0xF);
    col0 = cx >> 4;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * D_8007F3D2];
        do {
            e = &line[c];
            if (e->tp) {
                s.x0 = x;
                s.uv = e->uv;
                s.clut = D_800931B0[e->clut];
                if (cur != e->tp) {
                    if (cur) {
                        *(Prim12 *)buf = D_800A33B0[cur];
                        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (Prim12 *)buf + 1;
                    }
                    cur = e->tp;
                }
                s.tag = prev ^ 0x84000000;
                prev = (u32)buf;
                *(Sprt16 *)buf = s;
                buf = (Sprt16 *)buf + 1;
            }
            c++;
            x += 16;
            i++;
        } while (i < 21);
        row++;
        if (row >= D_8007F3CE) {
            break;
        }
        j++;
        ty += 16;
    } while (j < 15);
    if (cur == 0) {
        *(Prim12 *)buf = D_800A33B0[0];
        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (Prim12 *)buf + 1;
    }
    *(Prim12 *)buf = D_800A33B0[cur];
    ((Prim12 *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

void *func_80021C24(short cx, short cy, Byte4 *map, void *buf)
{
    Sprt s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    Byte4 *line;
    Byte4 *e;

    func_80055D14(&s);
    func_80055C84(&s, 1);
    func_80055C54(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    j = 0;
    s.w = 14;
    s.h = 14;
    xs = -(cx % 14);
    col0 = cx / 14;
    ty = -(cy % 14);
    row = cy / 14;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * D_8007F3D0];
        do {
            e = &line[c];
            if (e->tp) {
                s.x0 = x;
                s.uv = e->uv;
                s.clut = D_800931B0[e->clut];
                if (cur != e->tp) {
                    if (cur) {
                        *(Prim12 *)buf = D_800A33B0[cur];
                        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (Prim12 *)buf + 1;
                    }
                    cur = e->tp;
                }
                s.tag = prev ^ 0x85000000;
                prev = (u32)buf;
                *(Sprt *)buf = s;
                buf = (Sprt *)buf + 1;
            }
            c++;
            x += 14;
            i++;
        } while (i < 24);
        row++;
        if (row >= D_8007F3CC) {
            break;
        }
        j++;
        ty += 14;
    } while (j < 17);
    if (cur == 0) {
        *(Prim12 *)buf = D_800A33B0[0];
        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (Prim12 *)buf + 1;
    }
    *(Prim12 *)buf = D_800A33B0[cur];
    ((Prim12 *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
} PolyFT3;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4;

typedef struct {
    Prim12 dm;
    Sprt sp;
} BgSprt;

typedef struct {
    short type;
    short size; /* extra prim data, in shorts */
    short x0, y0, x1, y1;
    u8 v[4];
    u8 ot;
    u8 mode;
    u8 pad12[2];
    union {
        BgSprt s;
        PolyFT3 f3;
        PolyFT4 f4;
    } p;
} BgEnt;

extern short D_800A4030[];
extern short D_800A40B8[];
extern short D_8009F3B0[][0x1000];
void func_80055BD4(void *, void *); /* AddPrim */

void func_80021F2C(void)
{
    short i; /* loop index, then the facing test value */
    BgEnt *e;
    short n;
    void *p;
    int ot;
    int mode;
    int a, b, c, w;
    short k;
    int cx, cy;

    cx = D_8007F3D4 + 0xA0;
    cy = D_8007F3D6 + 0x70;
    for (i = 0; i < 0x41; i++) {
        D_800A4030[i] = (cx * (i + 0x20)) / 64;
        D_800A40B8[i] = (cy * (i + 0x20)) / 64;
    }
    e = (BgEnt *)D_800933B0;
    n = 0;
    while (e->type != 0) {
        if (D_8007F3D4 >= e->x0 && e->x1 >= D_8007F3D4 && D_8007F3D6 >= e->y0 && e->y1 >= D_8007F3D6) {
            if (n + e->size > 0x1000) {
                return;
            }
            p = &D_8009F3B0[D_8007F364][n];
            ot = e->ot;
            mode = e->mode;
            switch (e->type) {
            case 1:
                a = e->v[0];
                ((BgSprt *)p)->dm = e->p.s.dm;
                ((BgSprt *)p)->sp = e->p.s.sp;
                ((BgSprt *)p)->sp.x0 = ((BgSprt *)p)->sp.x0 - D_800A4030[a] + 0xA0;
                ((BgSprt *)p)->sp.y0 = ((BgSprt *)p)->sp.y0 - D_800A40B8[a] + 0x70;
                func_80055BD4(&D_8007FC30[D_8007F364].ot[ot + 4], &((BgSprt *)p)->sp);
                func_80055BD4(&D_8007FC30[D_8007F364].ot[ot + 4], &((BgSprt *)p)->dm);
                break;
            case 2:
                a = e->v[0];
                b = e->v[1];
                c = e->v[2];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->p.f3.y0 - D_800A40B8[a];
                        break;
                    case 5:
                        i = (D_800A4030[a] - e->p.f3.x0) + (e->p.f3.y0 - D_800A40B8[a]) * 2;
                        break;
                    case 6:
                        i = -((e->p.f3.x0 - D_800A4030[a]) * 2) + (e->p.f3.y0 - D_800A40B8[a]);
                        break;
                    case 7:
                        i = D_800A4030[a] - e->p.f3.x0;
                        break;
                    case 8:
                        i = -((e->p.f3.x0 - D_800A4030[a]) * 2) - (e->p.f3.y0 - D_800A40B8[a]);
                        break;
                    case 9:
                        i = (D_800A4030[a] - e->p.f3.x0) - (e->p.f3.y0 - D_800A40B8[a]) * 2;
                        break;
                    case 10:
                        i = D_800A40B8[a] - e->p.f3.y0;
                        break;
                    case 11:
                        i = (e->p.f3.x0 - D_800A4030[a]) - (e->p.f3.y0 - D_800A40B8[a]) * 2;
                        break;
                    case 12:
                        i = (e->p.f3.x0 - D_800A4030[a]) * 2 - (e->p.f3.y0 - D_800A40B8[a]);
                        break;
                    case 13:
                        i = e->p.f3.x0 - D_800A4030[a];
                        break;
                    case 14:
                        i = (e->p.f3.x0 - D_800A4030[a]) * 2 + (e->p.f3.y0 - D_800A40B8[a]);
                        break;
                    case 15:
                        i = (e->p.f3.x0 - D_800A4030[a]) + (e->p.f3.y0 - D_800A40B8[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(PolyFT3 *)p = e->p.f3;
                ((PolyFT3 *)p)->x0 = ((PolyFT3 *)p)->x0 - D_800A4030[a] + 0xA0;
                ((PolyFT3 *)p)->y0 = ((PolyFT3 *)p)->y0 - D_800A40B8[a] + 0x70;
                ((PolyFT3 *)p)->x1 = ((PolyFT3 *)p)->x1 - D_800A4030[b] + 0xA0;
                ((PolyFT3 *)p)->y1 = ((PolyFT3 *)p)->y1 - D_800A40B8[b] + 0x70;
                ((PolyFT3 *)p)->x2 = ((PolyFT3 *)p)->x2 - D_800A4030[c] + 0xA0;
                ((PolyFT3 *)p)->y2 = ((PolyFT3 *)p)->y2 - D_800A40B8[c] + 0x70;
                func_80055BD4(&D_8007FC30[D_8007F364].ot[ot + 4], p);
                break;
            case 3:
                a = e->v[0];
                b = e->v[1];
                c = e->v[2];
                w = e->v[3];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->p.f4.y0 - D_800A40B8[a];
                        break;
                    case 5:
                        i = (D_800A4030[a] - e->p.f4.x0) + (e->p.f4.y0 - D_800A40B8[a]) * 2;
                        break;
                    case 6:
                        i = -((e->p.f4.x0 - D_800A4030[a]) * 2) + (e->p.f4.y0 - D_800A40B8[a]);
                        break;
                    case 7:
                        i = D_800A4030[a] - e->p.f4.x0;
                        break;
                    case 8:
                        i = -((e->p.f4.x0 - D_800A4030[a]) * 2) - (e->p.f4.y0 - D_800A40B8[a]);
                        break;
                    case 9:
                        i = (D_800A4030[a] - e->p.f4.x0) - (e->p.f4.y0 - D_800A40B8[a]) * 2;
                        break;
                    case 10:
                        i = D_800A40B8[a] - e->p.f4.y0;
                        break;
                    case 11:
                        i = (e->p.f4.x0 - D_800A4030[a]) - (e->p.f4.y0 - D_800A40B8[a]) * 2;
                        break;
                    case 12:
                        i = (e->p.f4.x0 - D_800A4030[a]) * 2 - (e->p.f4.y0 - D_800A40B8[a]);
                        break;
                    case 13:
                        i = e->p.f4.x0 - D_800A4030[a];
                        break;
                    case 14:
                        i = (e->p.f4.x0 - D_800A4030[a]) * 2 + (e->p.f4.y0 - D_800A40B8[a]);
                        break;
                    case 15:
                        i = (e->p.f4.x0 - D_800A4030[a]) + (e->p.f4.y0 - D_800A40B8[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(PolyFT4 *)p = e->p.f4;
                ((PolyFT4 *)p)->x0 = ((PolyFT4 *)p)->x0 - D_800A4030[a] + 0xA0;
                ((PolyFT4 *)p)->y0 = ((PolyFT4 *)p)->y0 - D_800A40B8[a] + 0x70;
                ((PolyFT4 *)p)->x1 = ((PolyFT4 *)p)->x1 - D_800A4030[b] + 0xA0;
                ((PolyFT4 *)p)->y1 = ((PolyFT4 *)p)->y1 - D_800A40B8[b] + 0x70;
                ((PolyFT4 *)p)->x2 = ((PolyFT4 *)p)->x2 - D_800A4030[w] + 0xA0;
                ((PolyFT4 *)p)->y2 = ((PolyFT4 *)p)->y2 - D_800A40B8[w] + 0x70;
                ((PolyFT4 *)p)->x3 = ((PolyFT4 *)p)->x3 - D_800A4030[c] + 0xA0;
                ((PolyFT4 *)p)->y3 = ((PolyFT4 *)p)->y3 - D_800A40B8[c] + 0x70;
                func_80055BD4(&D_8007FC30[D_8007F364].ot[ot + 4], p);
                break;
            }
            n += e->size;
        }
        e = (BgEnt *)((u8 *)e + (e->size * 2 + 0x14));
    }
}

void func_80022810(void)
{
    func_80055BD4(&D_8007FC30[D_8007F364], &D_800A3FE0[D_8007F364]);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_800A3FB0[D_8007F364]);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_800A4008[D_8007F364]);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_800A3FC8[D_8007F364]);
}

void func_800228E4(void)
{
    void *p;

    p = func_8002198C(D_8007F3D4, D_8007F3D6, D_80081A68, &D_80088688[D_8007F364]);
    func_80055C14(&D_8007FC30[D_8007F364].ot[36], p, &D_80088688[D_8007F364]);
    p = func_80021C24((D_8007F3D4 + 0xA0) * 14 / 16 - 0x84, (D_8007F3D6 + 0x70) * 14 / 16 - 0x62, D_80084A68, &D_8008CB90[D_8007F364]);
    func_80055C14(&D_8007FC30[D_8007F364].ot[28], p, &D_8008CB90[D_8007F364]);
    func_80021F2C();
}

/* Matches with a maspsx fix: ASPSX treats the mflo ending its div macro
 * like a load (nop if the next insn reads it, nop after a label if the
 * delay crosses one). Only the two nops after mflo differ now. */
void func_80022A70(void)
{
    short d;
    int t;

    t = D_8007F3D2;
    d = t * 16 - 0x140;
    if (d) {
        D_8007F3D8 = (D_8007F3D4 << 12) / d;
    } else {
        D_8007F3D8 = 0x800;
    }
    t = D_8007F3CE;
    d = t * 16 - 0xE0;
    if (d) {
        D_8007F3DA = (D_8007F3D6 << 12) / d;
    } else {
        D_8007F3DA = 0x800;
    }
}
