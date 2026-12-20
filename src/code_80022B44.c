#include "common.h"

/* Heap block header: blocks form a singly linked list in address order,
 * size == 0 marks a free (or sentinel) block. Payload follows header. */
typedef struct HeapBlk {
    struct HeapBlk *next;
    int size;               /* bytes incl. header, 0 = free */
} HeapBlk;

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short D_8007F3E0;           /* RNG state */
HeapBlk *D_8007F3E4;        /* heap head */
char *D_8007F3E8;           /* heap end */
HeapBlk **D_8007F3EC;

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE;

typedef struct {
    short x, y, w, h;
    unsigned char u, pad9, v, padB;
    short tpage;
    unsigned short clut;
} SprDef;

short D_8007F3F0;
short D_8007F364;
extern short D_800A4140[][0x200];
struct Actor;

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
    char data[16];
} Spr16;

extern Spr16 D_80080390[];
extern short D_800A4070[];
extern short D_800A40F8[];
extern unsigned short D_800814B0;

void func_80024E18(Actor *o, short a, short b);
void *func_80023B98(void *ot, short x, short y, short z, void *p);
void *func_80024864(void *ot, short x, short y, short z, void *p, short a, short b);

SprDef *D_8007F384;
extern short D_8007F350;
extern Actor D_800A4940[];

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

short func_80037E3C(void);

extern short D_80068608[];  /* atan table */

extern short D_8007F368;
extern short D_80068504[];  /* hypot ratio table, 129 entries */
extern short D_8006A0D8[];  /* sine table, 1024 entries */

void *func_80037ECC(char *name, void *dest);
void func_80037EEC(void *p);
void *func_80023164(void *file, void *dest);
void *func_800513B4(unsigned int size);
void func_800513C0(void *p);

static inline short func_80022B44_hypot(short a, short b)
{
    if (a == 0 && b == 0) {
        return 0;
    }
    if (a < 0) {
        a = -a;
    }
    if (b < 0) {
        b = -b;
    }
    if (a < b) {
        return (D_80068504[(a << 7) / b] * b) >> 8;
    }
    return (D_80068504[(b << 7) / a] * a) >> 8;
}

/* Approximate 3D length */
short func_80022B44(short a, short b, short c)
{
    return func_80022B44_hypot(func_80022B44_hypot(a, b), c);
}

/* atan2: returns angle 0..0x3FF */
short func_80022D34(short x, short y)
{
    if (x >= 0) {
        if (y >= 0) {
            if (x >= y) {
                if ((x | y) == 0) {
                    return 0;
                }
                return D_80068608[(y << 8) / x] + 0x100;
            }
            return 0x200 - D_80068608[(x << 8) / y];
        }
        if (x >= -y) {
            return 0x100 - D_80068608[(-y << 8) / x];
        }
        return D_80068608[(x << 8) / -y];
    }
    if (y >= 0) {
        if (-x >= y) {
            return 0x300 - D_80068608[(y << 8) / -x];
        }
        return D_80068608[(-x << 8) / y] + 0x200;
    }
    if (-x >= -y) {
        return D_80068608[(-y << 8) / -x] + 0x300;
    }
    return (0x400 - D_80068608[(-x << 8) / -y]) & 0x3FF;
}

short func_8002302C(short a, short *m)
{
    short v;

    v = D_8006A0D8[(a * m[3] >> 8) & 0x3FF] * m[7] / 1024;
    v = D_8006A0D8[((a * m[2] >> 8) + v) & 0x3FF] * m[6] / 1024;
    v = D_8006A0D8[((a * m[1] >> 8) + v) & 0x3FF] * m[5] / 1024;
    return D_8006A0D8[((a * m[0] >> 8) + v) & 0x3FF] * m[4] / 1024;
}

#ifdef NON_MATCHING
/* 31 insns differ: regalloc (p/flags and count/out swapped) and operand
 * order of the ring-buffer address adds. */
static inline void *func_80023164_alloc(int size)
{
    HeapBlk *b, *next, *nb;
    char *end;

    size = (size + 11) & ~3;
    b = D_8007F3E4;
    do {
        next = b->next;
        nb = (HeapBlk *)((char *)b + b->size);
        end = (char *)next;
        if (next == NULL) {
            end = D_8007F3E8;
        }
        if (end - (char *)nb >= size) {
            nb->next = next;
            nb->size = size;
            if (b != nb) {
                b->next = nb;
            }
            return nb + 1;
        }
        b = next;
    } while (next != NULL);
    return NULL;
}

/* LZ-style decompressor: 256-byte ring buffer */
void *func_80023164(void *file, void *dest)
{
    unsigned char ring[256];
    unsigned char *src;
    unsigned char *out;
    int size;
    int count;
    int flags;
    short bit;
    int pos;
    int off;
    int len;
    void *p;

    size = *(int *)file;
    if (dest != NULL) {
        p = dest;
    } else {
        while ((p = func_80023164_alloc(size)) == NULL) {
            if (func_80037E3C() != 0) {
                func_80013AF8();
            }
        }
    }
    src = (unsigned char *)file + 8;
    flags = pos = 0;
    bit = 8;
    count = 0;
    out = p;
    while (count < size) {
        if (++bit >= 8) {
            flags = *src++;
            bit = 0;
        } else {
            flags <<= 1;
        }
        if (!(flags & 0x80)) {
            count++;
            ring[pos] = *out++ = *src++;
            pos = (pos + 1) & 0xFF;
        } else {
            off = *src++ - 0x100;
            len = *src++;
            if (len == 0) {
                len = *src++;
                len |= *src++ << 8;
            }
            if (size < count + (len + 1)) {
                func_80013AF8();
            }
            for (; len >= 0; len--) {
                count++;
                ring[pos] = *out++ = ring[(pos + off) & 0xFF];
                pos = (pos + 1) & 0xFF;
            }
        }
    }
    return p;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80022B44", func_80023164);
#endif

void func_8002339C(void)
{
    unsigned int lo, hi, mid;
    HeapBlk *p;
    int *q;

    lo = 0;
    hi = 0x200000;
    do {
        mid = ((lo + hi) >> 1) & ~3;
        p = func_800513B4(mid);
        if (p != NULL) {
            func_800513C0(p);
            lo = mid;
        } else {
            hi = mid;
        }
    } while (lo < hi - 4);
    p = func_800513B4(lo);
    if (p == NULL) {
        func_80013AF8();
    }
    D_8007F3E4 = p;
    D_8007F3E8 = (char *)D_8007F3E4 + lo;
    *(int *)D_8007F3E4 = 0;
    q = (int *)D_8007F3E4 + 1;
    *q = 0;
    D_8007F3EC = &D_8007F3E4;
}

/* heap alloc */
void *func_80023468(int size)
{
    HeapBlk *b, *next, *nb;
    char *end;

    size = (size + 11) & ~3;
    b = D_8007F3E4;
    do {
        next = b->next;
        nb = (HeapBlk *)((char *)b + b->size);
        end = (char *)next;
        if (next == NULL) {
            end = D_8007F3E8;
        }
        if (end - (char *)nb >= size) {
            nb->next = next;
            nb->size = size;
            if (b != nb) {
                b->next = nb;
            }
            return nb + 1;
        }
        b = next;
    } while (next != NULL);
    return NULL;
}

/* heap free + coalesce */
void func_800234D0(void *ptr)
{
    HeapBlk *b, *n;
    HeapBlk *target;

    b = D_8007F3E4;
    target = (HeapBlk *)ptr - 1;
    for (;;) {
        if (b == target) {
            if (b->size == 0) {
                func_80013AF8();
            }
            b->size = 0;
            break;
        }
        b = b->next;
        if (b == NULL) {
            func_80013AF8();
        }
    }
    b = D_8007F3E4;
    while ((n = b->next) != NULL) {
        if (n->size == 0) {
            b->next = n->next;
        } else {
            b = n;
        }
    }
}

/* Approximate hypot(a, b) */
short func_80023580(short a, short b)
{
    if (a == 0 && b == 0) {
        return 0;
    }
    if (a < 0) {
        a = -a;
    }
    if (b < 0) {
        b = -b;
    }
    if (a < b) {
        return (D_80068504[(a << 7) / b] * b) >> 8;
    }
    return (D_80068504[(b << 7) / a] * a) >> 8;
}

/* identical to func_800234D0 */
void func_80023690(void *ptr)
{
    HeapBlk *b, *n;
    HeapBlk *target;

    b = D_8007F3E4;
    target = (HeapBlk *)ptr - 1;
    for (;;) {
        if (b == target) {
            if (b->size == 0) {
                func_80013AF8();
            }
            b->size = 0;
            break;
        }
        b = b->next;
        if (b == NULL) {
            func_80013AF8();
        }
    }
    b = D_8007F3E4;
    while ((n = b->next) != NULL) {
        if (n->size == 0) {
            b->next = n->next;
        } else {
            b = n;
        }
    }
}

void *func_80023740(char *name, int idx)
{
    void *file;
    void *r;

    file = func_80037ECC(name, 0);
    r = func_80023164(file, (void *)idx);
    func_80037EEC(file);
    return r;
}

void func_80023790(void)
{
    RECT r;

    r.x = 0;
    r.y = 0;
    r.w = 0x140;
    r.h = 0x1E0;
    func_80052FF4(&r, 0, 0, 0);
    func_8005A2B4(0);
}

void func_800237DC(void)
{
    D_8007F3E0 = D_8007F368;
}

short func_800237F4(void)
{
    int x;

    x = (D_8007F3E0 - 0x789B) & 0xFFFF;
    x = (x << 9) | (x >> 7);
    x = (x ^ 0xBCDE) & 0xFFFF;
    x = (x << 14) | (x >> 2);
    x = (x + 0x1969) & 0xFFFF;
    x = (x << 15) | (x >> 1);
    D_8007F3E0 += x;
    return D_8007F3E0;
}

INCLUDE_ASM("asm/nonmatchings/code_80022B44", func_80023850);

#ifdef NON_MATCHING
/* 36 insns differ: regalloc only (d / sx / sy / w swap callee-saved regs). */
void *func_80023B98(void *ot, short x, short y, short flags, void *dv)
{
    SprDef *d = dv;
    POLY_FT4 *p;
    short sx, sy, w, h;
    short x1, y2;
    short idx;

    w = d->w;
    h = d->h;
    sy = d->y + y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    if (flags & 1) {
        sx = x + d->x;
        if (sx + w < 0 || sx >= 0x140) {
            return 0;
        }
    } else {
        sx = x - d->x;
        if (sx < 0 || sx - w >= 0x140) {
            return 0;
        }
    }
    idx = D_8007F3F0;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    D_8007F3F0 = idx + 0x14;
    p = (POLY_FT4 *)&D_800A4140[D_8007F364][idx];
    func_80055CD4(p);
    func_80055C84(p, 1);
    func_80055C54(p, 0);
    if (flags & 1) {
        x1 = sx + w - 1;
    } else {
        x1 = sx - w + 1;
    }
    y2 = sy + h - 1;
    p->x0 = sx;
    p->y0 = sy;
    p->x1 = x1;
    p->y1 = sy;
    p->x2 = sx;
    p->y2 = y2;
    p->x3 = x1;
    p->y3 = y2;
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    p->tpage = d->tpage;
    p->clut = d->clut;
    func_80055BD4(ot, p);
    return p;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80022B44", func_80023B98);
#endif

/* Rotated (by 90 degree steps) sprite */
void *func_80023DE8(void *ot, short x, short y, short flags, SprDef *d, short rot)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x20) >= 0x120) {
        return 0;
    }
    if ((unsigned short)(x + 0x20) >= 0x180) {
        return 0;
    }
    idx = D_8007F3F0;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    D_8007F3F0 = idx + 0x14;
    p = (POLY_FT4 *)&D_800A4140[D_8007F364][idx];
    func_80055CD4(p);
    func_80055C84(p, 1);
    func_80055C54(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x;
    y0 = d->y;
    ax = cx = x0;
    x1 = x0 + w - 1;
    bx = dx = x1;
    y1 = y0 + h - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    switch (rot) {
    case 0:
        p->x0 = x + ax;
        p->y0 = y + y0;
        p->x1 = x + bx;
        p->y1 = y + y0;
        p->x2 = x + cx;
        p->y2 = y + y1;
        p->x3 = x + dx;
        p->y3 = y + y1;
        break;
    case 1:
        p->x0 = x - y0;
        p->y0 = y + ax;
        p->x1 = x - y0;
        p->y1 = y + bx;
        p->x2 = x - y1;
        p->y2 = y + cx;
        p->x3 = x - y1;
        p->y3 = y + dx;
        break;
    case 2:
        p->x0 = x - ax;
        p->y0 = y - y0;
        p->x1 = x - bx;
        p->y1 = y - y0;
        p->x2 = x - cx;
        p->y2 = y - y1;
        p->x3 = x - dx;
        p->y3 = y - y1;
        break;
    case 3:
        p->x0 = x + y0;
        p->y0 = y - ax;
        p->x1 = x + y0;
        p->y1 = y - bx;
        p->x2 = x + y1;
        p->y2 = y - cx;
        p->x3 = x + y1;
        p->y3 = y - dx;
        break;
    }
    p->tpage = d->tpage;
    p->clut = d->clut;
    func_80055BD4(ot, p);
    return p;
}

/* Sprite rotated by an arbitrary angle (0..0x3FF) */
void *func_800240E0(void *ot, short x, short y, short flags, SprDef *d, short ang)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;
    short c, s;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x40) >= 0x160) {
        return 0;
    }
    if ((unsigned short)(x + 0x40) >= 0x1C0) {
        return 0;
    }
    idx = D_8007F3F0;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    D_8007F3F0 = idx + 0x14;
    p = (POLY_FT4 *)&D_800A4140[D_8007F364][idx];
    func_80055CD4(p);
    func_80055C84(p, 1);
    func_80055C54(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x;
    y0 = d->y;
    ax = cx = x0;
    x1 = x0 + w - 1;
    bx = dx = x1;
    y1 = y0 + h - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    c = D_8006A0D8[(ang + 0x100) & 0x3FF];
    s = D_8006A0D8[ang & 0x3FF];
    p->x0 = x + (c * ax - s * y0) / 1024;
    p->y0 = y + (c * y0 + s * ax) / 1024;
    p->x1 = x + (c * bx - s * y0) / 1024;
    p->y1 = y + (c * y0 + s * bx) / 1024;
    p->x2 = x + (c * cx - s * y1) / 1024;
    p->y2 = y + (c * y1 + s * cx) / 1024;
    p->x3 = x + (c * dx - s * y1) / 1024;
    p->y3 = y + (c * y1 + s * dx) / 1024;
    p->tpage = d->tpage;
    p->clut = d->clut;
    func_80055BD4(ot, p);
    return p;
}

/* Sprite rotated by an arbitrary angle and scaled (sc/4096) */
void *func_80024468(void *ot, short x, short y, short flags, SprDef *d, short ang, short sc)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;
    short c, s;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x40) >= 0x160) {
        return 0;
    }
    if ((unsigned short)(x + 0x40) >= 0x1C0) {
        return 0;
    }
    idx = D_8007F3F0;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    D_8007F3F0 = idx + 0x14;
    p = (POLY_FT4 *)&D_800A4140[D_8007F364][idx];
    func_80055CD4(p);
    func_80055C84(p, 1);
    func_80055C54(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x * sc / 4096;
    ax = cx = x0;
    x1 = x0 + w * sc / 4096 - 1;
    bx = dx = x1;
    y0 = d->y * sc / 4096;
    y1 = y0 + h * sc / 4096 - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    c = D_8006A0D8[(ang + 0x100) & 0x3FF];
    s = D_8006A0D8[ang & 0x3FF];
    p->x0 = x + (c * ax - s * y0) / 1024;
    p->y0 = y + (c * y0 + s * ax) / 1024;
    p->x1 = x + (c * bx - s * y0) / 1024;
    p->y1 = y + (c * y0 + s * bx) / 1024;
    p->x2 = x + (c * cx - s * y1) / 1024;
    p->y2 = y + (c * y1 + s * cx) / 1024;
    p->x3 = x + (c * dx - s * y1) / 1024;
    p->y3 = y + (c * y1 + s * dx) / 1024;
    p->tpage = d->tpage;
    p->clut = d->clut;
    func_80055BD4(ot, p);
    return p;
}

#ifdef NON_MATCHING
/* Trapezoid-distorted, scaled sprite: top edge scaled by (a+8)/16, bottom by 2a/16,
 * both by sc/4096. */
void *func_80024864(void *ot, short x, short y, short flags, void *dv, short a, short sc)
{
    SprDef *d = dv;
    POLY_FT4 *p;
    short sx, sy, w, h;
    short ta, ba;
    short x0, x1, x2, x3;
    short y0, y1, y2, y3;
    short xl, xr, xl2, xr2;
    short u0, v0, u1, v2;
    short idx;

    w = d->w;
    h = d->h;
    sy = y + d->y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    if (flags & 1) {
        sx = x + d->x;
        if (sx + w < 0 || sx >= 0x140) {
            return 0;
        }
    } else {
        sx = x - d->x;
        if (sx < 0 || sx - w >= 0x140) {
            return 0;
        }
    }
    ta = a + 8;
    if (ta > 16) {
        ta = 16;
    }
    ba = a * 2;
    if (ba > 16) {
        ba = 16;
    }
    xl = d->x * ta / 16 * sc / 4096;
    xr = (d->x + d->w) * ta / 16 * sc / 4096;
    y0 = y1 = y + d->y * ta / 16 * sc / 4096;
    xl2 = d->x * ba / 16 * sc / 4096;
    xr2 = (d->x + d->w) * ba / 16 * sc / 4096;
    y2 = y3 = y + (d->y + d->h) * ta / 16 * sc / 4096;
    v0 = ((unsigned short *)d)[5];
    v2 = v0 + h;
    u0 = ((unsigned short *)d)[4];
    u1 = u0 + w;
    if (flags & 1) {
        x0 = x + xl;
        x1 = x + xr;
        x2 = x + xl2;
        x3 = x + xr2;
    } else {
        x0 = x - xl;
        x1 = x - xr;
        x2 = x - xl2;
        x3 = x - xr2;
    }
    u1 -= 1;
    idx = D_8007F3F0;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    D_8007F3F0 = idx + 0x14;
    p = (POLY_FT4 *)&D_800A4140[D_8007F364][idx];
    func_80055CD4(p);
    func_80055C84(p, 1);
    func_80055C54(p, 0);
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    p->x2 = x2;
    p->y2 = y2;
    p->x3 = x3;
    p->y3 = y3;
    p->u0 = u0;
    p->v0 = v0;
    p->u1 = u1;
    p->v1 = v0;
    p->u2 = u0;
    p->v2 = v2;
    p->u3 = u1;
    p->v3 = v2;
    p->tpage = d->tpage;
    p->clut = d->clut;
    func_80055BD4(ot, p);
    return p;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80022B44", func_80024864);
#endif

SPRT *func_80024C44(void *ot, short x, short y, short shade, SprDef *d)
{
    SPRT *s;
    DR_MODE *m;
    short sx, sy, w, h;
    short idx;

    w = d->w;
    h = d->h;
    sy = d->y + y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    sx = x + d->x;
    if (sx + w < 0 || sx >= 0x140) {
        return 0;
    }
    idx = D_8007F3F0;
    if ((unsigned)(idx + 0x16) > 0x200) {
        return 0;
    }
    D_8007F3F0 = idx + 0x10;
    s = (SPRT *)&D_800A4140[D_8007F364][idx];
    m = (DR_MODE *)&D_800A4140[D_8007F364][(short)(idx + 10)];
    func_80055D14(s);
    if (shade == 0x80) {
        func_80055C84(s, 1);
    } else {
        func_80055C84(s, 0);
        s->r0 = shade;
        s->g0 = shade;
        s->b0 = shade;
    }
    func_80055C54(s, 0);
    s->x0 = sx;
    s->y0 = sy;
    s->w = w;
    s->h = h;
    s->u0 = d->u;
    s->v0 = d->v;
    s->clut = d->clut;
    func_80055D54(m, 0, 0, d->tpage, 0);
    func_80055BD4(ot, s);
    func_80055BD4(ot, m);
    return s;
}

#ifdef NON_MATCHING
/* 3 insns differ in the b clamp: target negates the raw (unextended) b and
 * duplicates the >= 0x18 test into both arms. */
void func_80024E18(Actor *o, short a, short b)
{
    short ang, j, i;
    short dx, z, sx, sy;

    if (a < 0) {
        {
            int t = b;
            if (b < 0) {
                t = -(t * 2);
            }
            b = t;
        }
        if (b >= 0x18) {
            b = 0x18;
        }
        ang = (D_8007F350 << 3) + ((o - D_800A4940) << 5);
        j = (short)(D_8007F350 >> 1) % 6;
        for (i = 0; i < 3; i++) {
            dx = D_8006A0D8[ang & 0x3FF] * b / 1024;
            z = D_8006A0D8[(ang - 0x100) & 0x3FF] * b / 8192;
            sx = ((o->x >> 8) + dx - D_800A4070[0]) * (z + 60) / 64 + 0xA0;
            sy = ((o->y >> 8) + a - D_800A40F8[0]) * (z + 60) / 64 + 0x70;
            func_80024C44(&D_8007FC30[D_8007F364].ot[33 + z], sx, sy, (z << 4) + 0x80, &D_8007F384[j]);
            j += 3;
            while (j >= 6) {
                j -= 6;
            }
            ang += 0x155;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80022B44", func_80024E18);
#endif

void func_80025090(Actor *o, short pri)
{
    Spr16 *p;
    short x, y;
    int cy;

    p = &D_80080390[o->unk28->unk2];
    x = ((o->x >> 8) - D_800A4070[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = D_800A40F8[0] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            func_80024E18(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                func_80023B98(&D_8007FC30[D_8007F364].ot[pri], x, y, o->flags, p);
            } else {
                func_80024864(&D_8007FC30[D_8007F364].ot[33], x, y, o->flags, p, (short)D_800814B0 >> 5, 0x1000);
            }
        }
    } else {
        func_80023B98(&D_8007FC30[D_8007F364].ot[pri], x, y, o->flags, &p[(o->unk1C >> 8) + 1]);
    }
}

#ifdef NON_MATCHING
/* 11 insns differ: scheduling of the D_800814B0 load in the -0x20 branch. */
void func_800252B0(Actor *o, short pri)
{
    Spr16 *p;
    short x, y;
    int cy;

    p = &D_80080390[o->unk28->unk2];
    x = ((o->x >> 8) - D_800A4070[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = D_800A40F8[0] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            func_80024E18(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                func_80024C44(&D_8007FC30[D_8007F364].ot[pri], x, y, 0x80, (SprDef *)p);
            } else {
                func_80024864(&D_8007FC30[D_8007F364].ot[33], x, y, 0, p, (short)D_800814B0 >> 5, 0x1000);
            }
        }
    } else {
        func_80024C44(&D_8007FC30[D_8007F364].ot[pri], x, y, 0x80, (SprDef *)&p[(o->unk1C >> 8) + 1]);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80022B44", func_800252B0);
#endif

INCLUDE_ASM("asm/nonmatchings/code_80022B44", func_800254D0);
