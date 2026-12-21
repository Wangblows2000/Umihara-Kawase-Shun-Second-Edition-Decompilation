#include "common.h"

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
RECT *D_8007F2BC;           /* rect allocation buffer (0x1000 bytes) */
short D_8007F2C0[4];
short D_8007F308;
short D_8007F31E;
int D_8007F420;
int D_8007F424;
int D_8007F428;
RECT D_8007F430;            /* rect returned by func_80038CC8 */
short D_8007F438;
short D_8007F43A;
short D_8007F43C;
short D_8007F43E;
unsigned short D_8007F440;
unsigned short D_8007F442;

extern unsigned char D_800AAA28[][40];

extern short D_800AA3A0[32];    /* loaded-file slot state: 0 free, 1 used, 2 release pending */
extern void *D_800A9EA0[32];    /* loaded-file slot buffer */
extern short D_800AA478[13];
extern char D_8007F2B0[];
extern char D_8007F2B4[];
extern int D_800A94A0[];
extern int D_800A95A0[];
extern short D_800AA3F8[];
extern short D_800A9420[];
extern char *D_8006A9FC[];
extern unsigned short D_8006AA1C[];

typedef struct {
    int unk0;
    int unk4;
    unsigned char unk8;
} LoadHdr;

typedef struct {
    short idx;      /* TIM index in archive, <0 terminates */
    short x, y;     /* VRAM image position */
    short cx, cy;   /* VRAM CLUT position */
} TexEnt;

extern TexEnt *D_8006AA0C[];
extern TexEnt D_8006A8D8[];

typedef struct {
    char pad0[0x14];
    unsigned char unk14;
    unsigned char unk15;
    unsigned char unk16;
    unsigned char unk17;
    int unk18;
    int unk1C;
    char pad20[8];
} Obj28; /* 0x28 */

extern Obj28 D_800696D8[64];
extern char D_8001076C[];

typedef struct {
    int unk0;
    int size;
    int unk8[4];
} LoadFile; /* 0x18 */

extern LoadFile D_800AA3E0;
extern unsigned char D_800A96A0[];
void *func_800371E0(char *name);
void *func_80037388(int size, char *name);
LoadHdr *func_80037FB4(LoadHdr *hdr, unsigned char *name);

void *func_800377C4(char *name, void *dest, int flag);
void *func_80037ECC(char *name, void *dest);
void func_80037EEC(void *p);
int *func_80023164(void *file, int idx);
void func_800234D0(void *p);
void *func_80023468(int size);
short func_80037E3C(void);
void func_80038398(char *name, TexEnt *list);

/* Loads a file from CD (cached copy first), retrying until it succeeds. */
void *func_800377C4(char *name, void *dest, int size)
{
    LoadFile hdr;
    int pad[2];
    unsigned char res[8];
    void *buf;
    short retry;
    int rem;
    int r;
    int n;
    short i;

    buf = func_800371E0(name);
    if (buf != NULL) {
        return buf;
    }
    for (;;) {
        buf = NULL;
        retry = 29;
        do {
            do {
                if (func_80037FB4((LoadHdr *)&hdr, (unsigned char *)name) != NULL) {
                    break;
                }
            } while (--retry > 0);
            D_800AA3E0 = hdr;
            if (retry <= 0) break;
            while (func_80056130(2, &hdr, 0) == 0) {
            }
            if (retry <= 0) break;
            if (size == 0) {
                size = hdr.size;
            }
            D_8007F424 = size;
            n = (size + 3) & ~3;
            if (dest != NULL) {
                buf = dest;
            } else {
                buf = func_80037388(n + 4, name);
                if (buf == NULL) {
                    func_80013AF8();
                }
            }
            rem = size % 2048;
            if (size >= 0x800) {
                while (func_80058DD4(size / 2048, buf, 0x80) == 0) {
                }
                if (retry <= 0) break;
                while ((r = func_80058F70(0, res)) > 0) {
                }
                if (r == -1) {
                    retry = 0;
                    break;
                }
            }
            if (rem > 0) {
                if (size >= 0x800) {
                    func_8005A074(func_8005A178(&hdr) + size / 2048, &hdr);
                    while (func_80056130(2, &hdr, 0) == 0) {
                    }
                    if (retry <= 0) break;
                }
                while (func_80058DD4(1, D_800A96A0, 0x80) == 0) {
                }
                if (retry <= 0) break;
                while ((r = func_80058F70(1, res)) > 0) {
                }
                if (r == -1) {
                    retry = 0;
                    break;
                }
                func_80050754(D_800A96A0, (char *)buf + (size - rem), rem + 1);
            }
        } while (0);
        if (retry > 0) {
            break;
        }
        if (buf != NULL && dest == NULL) {
            for (i = 0; i < 32; i++) {
                if (D_800AA3A0[i] == 1 && D_800A9EA0[i] == buf) {
                    break;
                }
            }
            if (i < 32) {
                D_800AA3A0[i] = 0;
            }
            func_800234D0(buf);
        }
    }
    return buf;
}

static inline int func_80037E3C_inl(void)
{
    short i;

    for (i = 31; i >= 0; i--) {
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

short func_80066E84(void *buf, int size, short vab);
short func_80066A24(void *vh, int id, int spu);
/* Loads a VAB body from CD into SPU RAM through a 128KB bounce buffer. */
short func_80037ADC(char *name, void *vh)
{
    LoadFile hdr;
    int pad[2];
    unsigned char res[8];
    void *buf;
    int spu;
    short vab;
    short retry;
    int size;
    int pos;
    int chunk;
    int r;

    while ((buf = func_80023468(0x20000)) == NULL) {
        if (func_80037E3C_inl() != 0) {
            func_80013AF8();
        }
    }
    for (;;) {
        vab = -1;
        spu = -1;
        retry = 29;
        do {
            if (func_80037FB4((LoadHdr *)&hdr, (unsigned char *)name) != NULL) {
                break;
            }
        } while (--retry > 0);
        D_800AA3E0 = hdr;
        if (retry > 0) {
            while (--retry > 0) {
                if (func_80056130(2, &hdr, 0) != 0) {
                    break;
                }
            }
            if (retry > 0) {
                size = hdr.size;
                spu = func_8005B034(size);
                if (spu == -1) {
                    func_80013AF8();
                }
                vab = func_80066A24(vh, -1, spu);
                if (vab == -1) {
                    func_80013AF8();
                }
                for (pos = 0; pos < size; pos += chunk) {
                    if (pos + 0x20000 > size) {
                        chunk = size - pos;
                    } else {
                        chunk = 0x20000;
                    }
                    while (func_80058DD4(0x40, buf, 0x80) == 0) {
                        if (--retry > 0) {
                            break;
                        }
                    }
                    if (retry <= 0) {
                        break;
                    }
                    while ((r = func_80058F70(1, res)) > 0) {
                    }
                    if (r == -1) {
                        retry = 0;
                        break;
                    }
                    func_8005A074(func_8005A178(&hdr) + 0x40, &hdr);
                    while (--retry > 0) {
                        if (func_80056130(2, &hdr, 0) != 0) {
                            break;
                        }
                    }
                    if (retry <= 0) {
                        break;
                    }
                    r = func_80066E84(buf, chunk, vab);
                    func_800670D4(1);
                    if (r == -1) {
                        func_80013AF8();
                    }
                    if (r != -2) {
                        break;
                    }
                }
                if (retry > 0) {
                    break;
                }
            }
        }
        if (spu != -1) {
            func_8005C2D4(spu);
        }
        if (vab >= 0) {
            func_80066974(vab);
        }
    }
    func_800234D0(buf);
    return vab;
}

short func_80037E3C(void)
{
    short i;

    for (i = 31; i >= 0; i--) {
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

void *func_80037ECC(char *name, void *dest)
{
    return func_800377C4(name, dest, 0);
}

void func_80037EEC(void *p)
{
    short i;

    if (p == NULL) {
        return;
    }
    if ((unsigned int)p <= 0x801FFFFF) {
        for (i = 0; i < 32; i++) {
            if (D_800AA3A0[i] == 1 && D_800A9EA0[i] == p) {
                break;
            }
        }
        if (i < 32) {
            D_800AA3A0[i] = 2;
        } else {
            func_800234D0(p);
        }
    }
}

LoadHdr *func_80037FB4(LoadHdr *hdr, unsigned char *name)
{
    if (func_80050884(name, D_8007F2B0, 3) == 0) {
        hdr->unk8 = 0;
        hdr->unk4 = D_800A94A0[name[3]];
        func_8005A074(D_8007F428 + D_800AA3F8[name[3]], hdr);
    } else if (func_80050884(name, D_8007F2B4, 4) != 0) {
        return (LoadHdr *)func_80057D64(hdr, name);
    } else {
        hdr->unk8 = 0;
        hdr->unk4 = D_800A95A0[name[4]];
        func_8005A074(D_8007F420 + D_800A9420[name[4]], hdr);
    }
    return hdr;
}

void func_800380A4(void)
{
    short i;

    for (i = 0; i < 32; i++) {
        D_800AA3A0[i] = 0;
    }
}

void func_800380E4(void *p)
{
    short i;

    for (i = 0; i < 32; i++) {
        if (D_800AA3A0[i] == 1 && D_800A9EA0[i] == p) {
            break;
        }
    }
    if (i < 32) {
        D_800AA3A0[i] = 0;
    }
    func_800234D0(p);
}

void func_80038190(void *p)
{
    short i;

    for (i = 0; i < 32; i++) {
        if (D_800AA3A0[i] == 1 && D_800A9EA0[i] == p) {
            break;
        }
    }
    if (i < 32) {
        D_800AA3A0[i] = 2;
    } else {
        func_800234D0(p);
    }
}

int func_80038244(void)
{
    return D_8007F424;
}

INCLUDE_RODATA("asm/nonmatchings/code_800377C4", D_8001076C);

void func_80038250(void)
{
    int *file;
    int *tim;
    unsigned short *p;
    RECT r;
    short i;

    D_8007F308 = func_80055B74(0, 0, 0x140, 0);
    D_8007F31E = func_80055BB4(0, 0x1E0);
    file = func_80037ECC(D_8001076C, 0);
    tim = func_80023164(file, 0);
    func_80037EEC(file);
    p = (unsigned short *)(tim + 2);
    r.x = 0;
    r.y = 0x1E0;
    r.w = 0x80;
    r.h = 1;
    func_8005311C(&r, tim + 5);
    p += tim[2] / 2;
    r.x = 0x140;
    r.y = 0;
    r.w = p[4];
    r.h = p[5];
    func_8005311C(&r, p + 6);
    func_80052E70(0);
    func_80023690(tim);
    for (i = 0; i < 64; i++) {
        D_800696D8[i].unk17 = 0;
        D_800696D8[i].unk1C = 0;
        D_800696D8[i].unk18 = 0;
        D_800696D8[i].unk14 = 0;
        D_800696D8[i].unk15 = 0;
        D_800696D8[i].unk16 = 0;
    }
}

void func_80038398(char *name, TexEnt *list)
{
    int *file;
    int *tim;
    unsigned short *p;
    RECT r;
    short i;

    file = func_80037ECC(name, 0);
    for (i = 0; list[i].idx >= 0; i++) {
        tim = func_80023164((char *)file + file[list[i].idx], 0);
        p = (unsigned short *)(tim + 2);
        if (((unsigned short *)tim)[2] & 8) {
            r.x = list[i].cx;
            r.y = list[i].cy;
            r.w = p[4];
            r.h = p[5];
            func_8005311C(&r, tim + 5);
            p += tim[2] / 2;
        }
        r.x = list[i].x;
        r.y = list[i].y;
        r.w = p[4];
        r.h = p[5];
        func_8005311C(&r, p + 6);
        func_80052E70(0);
        func_80023690(tim);
    }
    func_80037EEC(file);
}

short func_80038514(RECT *rc)
{
    short x, y, top;
    short lo, hi;
    short i, w;

    lo = 0x200;
    hi = 0x400;
    top = rc->y - D_8007F440;
    y = rc->y;
    x = rc->x;
    for (i = 0; i < D_8007F43A; i++) {
        if (D_8007F2BC[i].y < y && top < D_8007F2BC[i].y + D_8007F2BC[i].h) {
            if (x < D_8007F2BC[i].x + D_8007F2BC[i].w) {
                if (D_8007F2BC[i].x < hi) {
                    hi = D_8007F2BC[i].x;
                }
            } else {
                if (lo < (short)(D_8007F2BC[i].x + D_8007F2BC[i].w)) {
                    lo = D_8007F2BC[i].x + D_8007F2BC[i].w;
                }
            }
        }
    }
    w = hi - D_8007F442;
    if ((hi - (w & 0xFFC0)) << D_8007F2C0[D_8007F43C] >= 0x100) {
        w = (hi & ~0x3F) - D_8007F442;
    }
    if (w < lo) {
        return 0;
    }
    rc->y = y;
    return w + D_8007F442;
}

short func_80038680(RECT *rc)
{
    short x, y, left, top;
    short lo, hi;
    short i, w;

    left = rc->x - D_8007F442;
    x = rc->x;
    top = rc->y - D_8007F440;
    y = rc->y;
    if (((short)x - (left & 0xFFC0)) << D_8007F2C0[D_8007F43C] > 0x100) {
        x &= 0xFFC0;
        left = x - D_8007F442;
    }
    if ((top ^ y) & 0xFF00) {
        y = D_8007F440 + (y & ~0xFF);
    }
    lo = 0x100;
    hi = 0x1FF;
    for (i = 0; i < D_8007F43A; i++) {
        if (D_8007F2BC[i].x < x && left < D_8007F2BC[i].x + D_8007F2BC[i].w) {
            if (y < D_8007F2BC[i].y + D_8007F2BC[i].h) {
                if (D_8007F2BC[i].y < hi) {
                    hi = D_8007F2BC[i].y;
                }
            } else {
                if (lo < (short)(D_8007F2BC[i].y + D_8007F2BC[i].h)) {
                    lo = D_8007F2BC[i].y + D_8007F2BC[i].h;
                }
            }
        }
    }
    w = hi - D_8007F440;
    if (w < lo) {
        return 0;
    }
    rc->x = x;
    return w + D_8007F440;
}

typedef struct {
    short x, y;
} Pt;

/* Finds a free VRAM area of w x h (w in pixels at the given depth mode). */
RECT *func_8003880C(short w, short h, short mode)
{
    Pt pts[1025];
    short flags[1025];
    short n;
    short x, y;
    short i, j, k;
    RECT *r;
    int s;

    D_8007F43C = mode;
    s = D_8007F2C0[mode];
    pts[0].x = 0x400;
    pts[0].y = 0x1FF;
    D_8007F440 = h;
    flags[0] = 0;
    D_8007F442 = (w + (1 << s) - 1) >> s;
    n = 1;
    x = y = 0;
    for (i = 0; i < D_8007F43A; i++) {
        x = D_8007F2BC[i].x + D_8007F2BC[i].w;
        y = D_8007F2BC[i].y;
        if (D_8007F2BC[i].y - (short)D_8007F440 >= 0x100) {
            for (j = 0; j < n; j++) {
                if (pts[j].x < x) {
                    break;
                }
                if (x == pts[j].x && pts[j].y < y) {
                    break;
                }
            }
            for (k = n; k > j; k--) {
                pts[k] = pts[k - 1];
                flags[k] = flags[k - 1];
            }
            n++;
            pts[j].x = x;
            pts[j].y = y;
            flags[j] = 0;
        }
        y = D_8007F2BC[i].y + D_8007F2BC[i].h;
        x = D_8007F2BC[i].x;
        if (D_8007F2BC[i].x - (short)D_8007F442 >= 0x200) {
            for (j = 0; j < n; j++) {
                if (pts[j].x < x) {
                    break;
                }
                if (x == pts[j].x && pts[j].y < y) {
                    break;
                }
            }
            for (k = n; k > j; k--) {
                pts[k] = pts[k - 1];
                flags[k] = flags[k - 1];
            }
            n++;
            pts[j].x = x;
            pts[j].y = y;
            flags[j] = 1;
        }
    }
    for (i = 0; i < n; i++) {
        if (flags[i] == 0) {
            x = func_80038514((RECT *)&pts[i]);
            if (x != 0) {
                y = pts[i].y;
                break;
            }
        } else {
            y = func_80038680((RECT *)&pts[i]);
            if (y != 0) {
                x = pts[i].x;
                break;
            }
        }
    }
    if (i < n) {
        if (D_8007F43A >= 0x200) {
            func_80013AF8();
            return NULL;
        }
        i = D_8007F43A++;
        D_8007F2BC[i].x = x - D_8007F442;
        D_8007F2BC[i].y = y - D_8007F440;
        D_8007F2BC[i].w = D_8007F442;
        D_8007F2BC[i].h = D_8007F440;
        return &D_8007F2BC[D_8007F43A - 1];
    }
    func_80013AF8();
    return NULL;
}

/* Allocates a 16px-granular slot in CLUT rows 0x1F2..0x1FE (bitmap D_800AA478). */
RECT *func_80038CC8(short w)
{
    short k;
    unsigned short mask;
    unsigned short bits;
    short i, j;

    k = (w + 15) >> 4;
    mask = ~(0xFFFF << k);
    for (i = 12; i >= 0; i--) {
        bits = D_800AA478[i];
        if (bits == 0xFFFF) {
            continue;
        }
        for (j = 0; j < 17 - k; j++) {
            if ((bits & mask) == 0) {
                int jj = j;
                D_800AA478[i] |= mask << jj;
                D_8007F430.x = jj << 4;
                D_8007F430.y = i + 0x1F2;
                D_8007F430.w = w;
                D_8007F430.h = 1;
                return &D_8007F430;
            }
            bits >>= 1;
        }
    }
    func_80013AF8();
    return NULL;
}

#ifdef NON_MATCHING
typedef struct {
    char data[16];
} Spr16;

extern Spr16 D_80080390[];
short D_8007F2C8[4];

typedef struct {
    short u, v;
    short w, h;
    short x;
    short y;
    short tpage;
    short clut;
} SprEnt;

/* Uploads a sprite set (CLUTs + images) to VRAM, appends entries to D_80080390.
 * Returns the index of the first new entry. */
short func_80038DDC(short *p)
{
    short count;
    short first;
    short clut;
    short mode;
    int x;
    short ncol;
    short per;
    short n;
    short i;
    short *q;
    int ofs;
    RECT *r;
    SprEnt *e;
    short u;
    short v;
    short w;
    short h;
    unsigned short *src;

    count = (*(short *)(p + 2) - 8) / 12;
    first = D_8007F43E;
    switch (p[0]) {
    default:
        mode = 1;
        break;
    case 4:
        mode = 0;
        break;
    case 8:
        mode = 1;
        break;
    case 16:
    case 24:
        mode = 2;
        break;
    }
    clut = 0;
    if (p[1] != 0) {
        ncol = p[1];
        per = 1 << p[0];
        src = (unsigned short *)((char *)p + *(int *)(p + 2));
        while (ncol > 0) {
            n = ncol;
            if (per < ncol) {
                n = per;
            }
            r = func_80038CC8(n);
            func_8005311C(r, src);
            src += n;
            clut = func_80055BB4(r->x, r->y);
            ncol -= n;
        }
    }
    q = p + 4;
    for (i = 0; i < count; i++) {
        u = *q++;
        v = *q++;
        w = *q++;
        h = *q++;
        ofs = *(int *)q;
        q += 2;
        if (ofs < 0) {
            if (D_8007F43E >= 0x100) {
                func_80013AF8();
            }
            D_80080390[D_8007F43E] = D_80080390[first + (unsigned short)ofs];
            D_8007F43E++;
        } else {
            r = func_8003880C(w, h, mode);
            func_8005311C(r, (char *)p + ofs);
            if (D_8007F43E >= 0x100) {
                func_80013AF8();
            }
            e = (SprEnt *)&D_80080390[D_8007F43E];
            e->u = u;
            e->v = v;
            e->w = w;
            e->h = h;
            x = r->x;
            v = r->y;
            D_8007F43E++;
            e->tpage = func_80055B74(mode, 0, x & 0xFFC0, r->y & 0xFF00);
            e->x = (x - (x & 0xFFC0)) * D_8007F2C8[mode];
            e->y = v & 0xFF;
            e->clut = clut;
        }
    }
    return first;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800377C4", func_80038DDC);
#endif

void func_80039160(short n)
{
    RECT r;

    r.x = 0x200;
    r.y = 0;
    r.w = 0x200;
    r.h = 0x200;
    func_80052FF4(&r, 0, 0, 0);
    func_80038398("\\BGS.BIN;1", D_8006A8D8);
    func_80038398(D_8006A9FC[n], D_8006AA0C[n]);
    D_8007F438 = D_8006AA1C[n];
}

void func_80039204(void)
{
    D_8007F43E = 0;
}

void func_80039210(void)
{
    short i;

    if (D_8007F2BC == NULL) {
        while ((D_8007F2BC = func_80023468(0x1000)) == NULL) {
            if (func_80037E3C() != 0) {
                func_80013AF8();
            }
        }
    }
    D_8007F43A = 0;
    for (i = 0; i < 13; i++) {
        D_800AA478[i] = 0;
    }
}

void func_800392A4(void)
{
    func_80052E70(0);
    if (D_8007F2BC != NULL) {
        func_800234D0(D_8007F2BC);
        D_8007F2BC = NULL;
    }
}

void func_800392E0(void)
{
}

/* Redraws the changed span of a text line: glyphs are 8 rows x 5 bytes */
void func_800392E8(char *old, char *str, short len, unsigned char *buf, RECT *r)
{
    short i, j;
    short first, n;
    unsigned char *dst;
    unsigned char *src;
    short c;
    short odd, stride;

    first = -1;
    n = 0;
    for (i = 0; i < len; i++) {
        if (str[i] != old[i]) {
            old[i] = str[i];
            if (first < 0) {
                first = i;
            }
            n = i - first + 1;
        }
    }
    if (first < 0) {
        return;
    }
    odd = first & 1;
    first -= odd;
    n = (n + odd + 1) & ~1;
    stride = n * 5;
    for (i = 0; i < n; i++) {
        c = str[first + i];
        dst = (unsigned char *)(i * 5 + (int)buf);
        if (c >= 0) {
            src = D_800AAA28[c];
            for (j = 0; j < 8; j++) {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst += stride;
                src += 5;
            }
        } else {
            for (j = 0; j < 8; j++) {
                dst[0] = dst[1] = dst[2] = dst[3] = dst[4] = 0;
                dst += stride;
            }
        }
    }
    r->x += first * 10 / 4;
    r->w = n * 10 / 4;
    func_8005311C(r, buf);
}

/* Writes n as 6 decimal digits, leading zeros as 0xFF (blank).
 * Each digit needs its own block-scoped `d` to match the register allocation. */
#define DIGIT(i, k)                 \
    {                               \
        int d = n / (k);            \
        c = d;                      \
        z |= d;                     \
        if (z) {                    \
            buf[i] = c;             \
            n -= d * (k);           \
        } else {                    \
            buf[i] = 0xFF;          \
        }                           \
    }

void func_80039520(unsigned char *buf, int n)
{
    short z;
    short c;

    {
        int d = n / 100000;
        c = d;
        z = d;
        if (z) {
            buf[0] = c;
            n -= d * 100000;
        } else {
            buf[0] = 0xFF;
        }
    }
    DIGIT(1, 10000)
    DIGIT(2, 1000)
    DIGIT(3, 100)
    {
        int d = n / 10;
        buf[4] = d;
        n -= d * 10;
        buf[5] = n;
    }
}

#undef DIGIT
