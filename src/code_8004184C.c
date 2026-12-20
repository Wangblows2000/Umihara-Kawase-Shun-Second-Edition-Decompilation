#include "common.h"

/* MDEC movie playback (PsyQ "movie" sample derived) */
typedef struct {
    unsigned long *vlcbuf[2]; /* 0x00 */
    int vlcid;                /* 0x08 */
    unsigned short *imgbuf[2];/* 0x0C */
    int imgid;                /* 0x14 */
    RECT rect[4];             /* 0x18 */
    int rectid;               /* 0x38 */
    RECT slice;               /* 0x3C */
    int isdone;               /* 0x44 */
} DECENV;

typedef struct {
    unsigned short id;
    unsigned short type;
    unsigned short secCount;
    unsigned short nSectors;
    unsigned long frameCount;
    unsigned long frameSize;
    unsigned short width;
    unsigned short height;
} StHEADER;

typedef struct {
    unsigned char minute, second, sector, track;
} CdlLOC;

typedef struct {
    CdlLOC pos;
    unsigned long size;
    char name[16];
} CdlFILE;

extern DECENV D_800B7308;
extern short D_8007F5EA;

short D_8007F33A;
RECT D_8007F508;
unsigned long *D_8007F510;
unsigned long *D_8007F514;
unsigned long *D_8007F518;
unsigned short *D_8007F51C;
unsigned short *D_8007F520;
int D_8007F524;
int D_8007F528;
int D_8007F52C;
short D_8007F538;
short D_8007F53C;
short D_8007F54C;
short D_8007F54E;
short D_8007F552;
short D_8007F556;
short D_8007F558;
char *D_8007F568;
unsigned char *D_8007F57C;
extern RECT D_8006B6A0[];
extern short D_800B7570[5];

typedef struct {
    short unk0;
    unsigned char unk2;
    unsigned char pad3[5];
    signed char b8, b9, b10;
    unsigned char padB[0xC];
    unsigned char b17;
    unsigned char pad18[0x10];
} StageInfo; /* 0x28 */
extern StageInfo D_800696D8[];

void func_80041C38();
int func_80044608();
short func_80044794(int, int (*)());

int D_8007F320;
int D_8007F354;
int D_8007F35C;
int D_8007F570;
short D_8007F58A;
short D_8007F590;
short D_8007F2E4;
short D_8007F364;
char **D_8007F574;
char *D_8007F584;
char **D_8007F58C;
char *D_8007F594;
short func_80041A14(void);

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */

SPRT **D_8007F548;
short D_8007F554;
short D_8007F31E;
void func_8004F90C(SPRT *p, short x, short y, int u, int v, short clut, int w, int h);

void func_8003FB5C(void);
void func_8003FC78(DECENV *dec, int x, int y, int step);
void func_8003FD04(CdlLOC *loc, void (*cb)(void));
void func_8003FD74(DECENV *dec);
void func_8003FDF8(DECENV *dec, int mode);
unsigned long *func_8003FEBC(DECENV *dec);
void func_8003FF80(CdlLOC *loc);
int func_8004024C();

/* file-scope consts: emitted at the start of this TU's .rodata, before the
 * jump table of func_80041A14 (used by func_80044294 / func_80044404) */
typedef struct {
    short v[5][3];
} MenuPos;
const MenuPos D_800108FC = {
    { { 0x100, 0x200, 0x10 }, { 0x100, 0x200, 0xC }, { 0x100, 0x200, 0xC },
      { 0x100, 0x200, 0xC }, { 0, 0, 0 } }
};
const char D_8001091C[] = "\\RENSYUU.BIN;1";

short func_8004184C(short arg) {
    char a[0x180];
    char b[0x180];
    char *pa[2];
    char c[0x1400];
    char d[0x1400];
    char *pc[2];
    char e[0x3250];
    DRAWENV *draw;
    DRAWENV *draw2;
    short ret;

    func_80052DD8(0);
    func_80052E70(0);
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    draw = &D_8007FEB0[0];
    func_80055A74(draw, 0, 8, 0x140, 0xE0);
    draw2 = &D_8007FEB0[1];
    func_80055A74(draw2, 0, 0xF8, 0x140, 0xE0);
    draw->r0 = 0;
    draw->g0 = 100;
    draw->b0 = 0x80;
    draw2->r0 = 0;
    draw2->g0 = 100;
    draw2->b0 = 0x80;
    D_8007FEB0[1].isbg = 0;
    D_8007FEB0[0].isbg = 0;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    pa[0] = a;
    pa[1] = b;
    D_8007F58C = pa;
    pc[0] = c;
    pc[1] = d;
    D_8007F574 = pc;
    D_8007F594 = e;
    D_8007F364 = 0;
    func_80044294();
    func_80044404();
    D_8007F2E4 = 0;
    if (arg == 0) {
        D_8007F590 = 0;
        func_8004469C();
    } else {
        D_8007F590 = 1;
    }
    func_80052DD8(1);
    D_8007F2E4 = 0;
    while ((ret = func_80041A14()) == -2);
    func_80052E70(0);
    func_80023690(D_8007F568);
    func_80023690(D_8007F584);
    return ret;
}

short func_80041A14(void) {
    short ret;
    int t;

    func_80044608();
    D_8007F570 = D_8007F35C;
    D_8007F320 = D_8007F35C & ~D_8007F354;
    D_8007F354 = D_8007F35C;
    if (D_8007F320) {
        func_80043344((short)D_8007F320);
    }
    t = D_8007F320 & 0x880;
    if ((t != 0) | (D_8007F590 != 0)) {
        if (t) {
            func_8003AD78(0x14);
        }
        ret = func_80044794(3, func_80044608);
        D_8007F590 = 0;
        switch (ret) {
        case -1:
        case 0:
            break;
        case 1:
            return D_8007F58A;
        case 2:
            func_80044294();
            func_8004469C();
            break;
        case 3:
            break;
        case 4:
            return -1;
        }
    }
    if (D_8007F320 & 0x40) {
        return -1;
    }
    return -2;
}

/* loop-invariant constants (-1, -2, &D_800696D8[id]) get hoisted out of the
 * second loop by our build; the original keeps them inside */
int func_80041B24(short id) {
    short i;

    for (i = 0; i != 5; i++) {
        if (D_800B7570[i] == id) {
            return i;
        }
    }
    for (i = 0; i != 5; i++) {
        if (D_800B7570[i] == -1) {
            D_800B7570[i] = id;
            if (id != -2) {
                func_80041C38(i, D_800696D8[id].unk2, D_800696D8[id].unk0);
            } else {
                func_80041C38(i, 4, -2);
            }
            return i;
        }
    }
    return 0;
}

void func_80041C38(idx, n, num)
short idx;
short n;
short num;
{
    RECT rect;
    unsigned char buf[0x1900];
    unsigned char *src;
    RECT *r;
    short i;
    short q;

    src = D_8007F57C + n * 0x1900;
    for (i = 0; i != 0x1900; i++) {
        buf[i] = *src++;
    }
    if (num != -2) {
        if (num < 10) {
            func_80044710(&buf[0x5BC], D_8007F568 + num * 0x90);
        } else {
            q = num / 10;
            func_80044710(&buf[0x5AE], D_8007F568 + q * 0x90);
            q = num % 10;
            func_80044710(&buf[0x5CA], D_8007F568 + q * 0x90);
        }
    }
    rect.x = D_8006B6A0[idx].x + D_8006B6A0[idx].w / 2;
    rect.y = D_8006B6A0[idx].y + D_8006B6A0[idx].h;
    rect.w = 40;
    rect.h = 80;
    func_8005311C(&rect, buf);
    func_80052E70(0);
    rect.x = D_8006B6A0[idx].x + D_8006B6A0[idx].w / 2 + 40;
    src = D_8007F57C + n * 0x1900;
    rect.y = D_8006B6A0[idx].y + D_8006B6A0[idx].h;
    rect.w = 40;
    rect.h = 80;
    func_8005311C(&rect, src);
    func_80052E70(0);
}

typedef struct {
    short x, y, z;
} SVEC3;
typedef struct {
    short x, y, z;
    short idx;
    short pad;
} Pos10;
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
} QUAD4;
typedef struct {
    short ang;
    Pos10 pos;
    QUAD4 poly[2][2][16];
    short phase;
    short padA0E;
} Panel; /* 0xA10 */
extern short D_8006A0D8[];
void func_80043074(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, QUAD4 *p);
void func_80042CDC(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, SVEC3 n, Pos10 l, QUAD4 *p);
void func_80055CD4(void *);
void func_80055C84(void *, int);
unsigned short func_80055BB4(int, int);
unsigned short func_80055B74(int, int, int, int);
void func_80055BD4(void *, void *);

#ifdef NON_MATCHING
/* regalloc: z2 and the sign-extended id temp swap s0/s1 (priority tie) */
extern SVEC3 D_8007F2E8[];
extern SVEC3 D_8007F2F0[];
void *func_80050794(void *, int, int);
void func_80042610(Panel *o, int x, int y, int z, short size);
extern short D_800B7370[];
short D_8007F56C;
short D_8007F588;

#define PN ((Panel *)D_8007F594)

void func_80041E4C(id)
short id;
{
    SVEC3 xs;
    SVEC3 ys;
    SVEC3 zs;
    short x1, y1, z1;
    short x2, y2, z2;
    short sz;
    short s;
    short m;
    StageInfo *info;

    xs = D_8007F2E8[0];
    ys = D_8007F2F0[0];
    func_80050794(&zs, 0, 6);
    sz = -60;
    x2 = y2 = z2 = 0;
    switch (D_8007F2E4 & 0xF000) {
    case 0x1000:
        x1 = -100;
        y1 = (D_8007F2E4 & 0xFF) * 150 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (D_8007F2E4 & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x2000:
        x1 = (D_8007F2E4 & 0xFF) * 120 / 32 - 100;
        y1 = (D_8007F2E4 & 0xFF) * 75 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (D_8007F2E4 & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x4000:
        x1 = -((D_8007F2E4 & 0xFF) * 120) / 32 - 100;
        y1 = (D_8007F2E4 & 0xFF) * 75 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (D_8007F2E4 & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x8000:
        x1 = -100;
        y1 = -((D_8007F2E4 & 0xFF) * 200) / 32;
        z1 = 200;
        if ((D_8007F2E4 & 0xF00) == 0x400) {
            x2 = (D_8007F2E4 & 0xFF) * 120 / 32 - 220;
            y2 = -((D_8007F2E4 & 0xFF) * 75) / 32 + 75;
            z2 = 200;
        }
        if ((D_8007F2E4 & 0xF00) == 0x100) {
            x2 = -100;
            y2 = -((D_8007F2E4 & 0xFF) * 150) / 32 + 150;
            z2 = 200;
        }
        if ((D_8007F2E4 & 0xF00) == 0x200) {
            x2 = -((D_8007F2E4 & 0xFF) * 120) / 32 + 20;
            y2 = -((D_8007F2E4 & 0xFF) * 75) / 32 + 75;
            z2 = 200;
        }
        break;
    default:
        x1 = -100;
        y1 = 0;
        z1 = 200;
        break;
    }
    s = D_8006A0D8[PN[0].phase] / 24;
    PN[0].phase = (PN[0].phase + 1) & 0x3FF;
    PN[0].ang = (PN[0].ang + s) & 0x3FF;
    PN[0].pos.idx = func_80041B24(id);
    func_80042610(&PN[0], x1, y1, z1, sz * (D_8007F2E4 & 0xFF) / 32 + 80);
    if (D_8007F2E4 & 0xFF) {
        s = D_8006A0D8[PN[4].phase] / 24;
        PN[4].phase = (PN[4].phase + 1) & 0x3FF;
        PN[4].ang = (PN[4].ang + s) & 0x3FF;
        if ((D_8007F2E4 & 0xF000) == 0x8000) {
            PN[4].pos.idx = func_80041B24(D_8007F56C);
        } else {
            PN[4].pos.idx = func_80041B24(D_800B7370[(D_8007F588 - 1) & 0xFF]);
        }
        func_80042610(&PN[4], x2, y2, z2, sz + (short)((D_8007F2E4 & 0xFF) * 60 / 32 + 80));
        D_8007F2E4--;
        return;
    }
    D_8007F2E4 = 0;
    D_800B7570[PN[4].pos.idx] = -1;
    info = &D_800696D8[id];
    m = -1;
    if ((info->b9 != -1) & (((info->b17 & 2) != 0))) {
        s = D_8006A0D8[PN[1].phase] / 24;
        PN[1].phase = (PN[1].phase + 1) & 0x3FF;
        PN[1].ang = (PN[1].ang + s) & 0x3FF;
        PN[1].pos.idx = func_80041B24(info->b9);
        func_80042610(&PN[1], (short)(xs.x - 100), ys.x, (short)(zs.x + 200), sz + 80);
    }
    if ((info->b8 != m) && (info->b17 & 1)) {
        s = D_8006A0D8[PN[2].phase] / 24;
        PN[2].phase = (PN[2].phase + 1) & 0x3FF;
        PN[2].ang = (PN[2].ang + s) & 0x3FF;
        PN[2].pos.idx = func_80041B24(info->b8);
        func_80042610(&PN[2], (short)(xs.y - 100), ys.y, (short)(zs.y + 200), sz + 80);
    }
    if ((D_800696D8[id].b10 != -1) & ((D_800696D8[id].b17 >> 2) & 1)) {
        s = D_8006A0D8[PN[3].phase] / 24;
        PN[3].phase = (PN[3].phase + 1) & 0x3FF;
        PN[3].ang = (PN[3].ang + s) & 0x3FF;
        PN[3].pos.idx = func_80041B24(D_800696D8[id].b10);
        func_80042610(&PN[3], (short)(xs.z - 100), ys.z, (short)(zs.z + 200), sz + 80);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8004184C", func_80041E4C);
#endif

void func_80042610(Panel *o, int x, int y, int z, short size) {
    SVEC3 va, vb, vc, vd;
    SVEC3 n;
    QUAD4 q;
    short bx, by, bz;
    int dz, dx;
    short flag;
    int i, j;
    QUAD4 *p;
    QUAD4 *p2;
    short u, w;
    short t, h;
    int d;

    n.x = -D_8006A0D8[o->ang];
    n.y = 0;
    n.z = -D_8006A0D8[(o->ang + 0x100) & 0x3FF];
    dx = D_8006A0D8[(o->ang + 0x100) & 0x3FF] * size / 1024;
    dz = D_8006A0D8[o->ang] * size / 2048;
    va.x = vc.x = x - dx;
    va.y = vb.y = y - size;
    va.z = vc.z = z - dz;
    vb.x = vd.x = va.x + dx * 2;
    vb.z = vd.z = va.z + dz * 2;
    vc.y = vd.y = va.y + size * 2;
    bx = va.x;
    by = va.y;
    bz = va.z;
    func_80043074(va, vb, vc, vd, &q);
    flag = 0;
    if ((q.x1 - q.x0) * (q.y3 - q.y0) - (q.x3 - q.x0) * (q.y1 - q.y0) < 0) {
        flag = -1;
    }
    for (i = 0; i != 4; i++) {
        for (j = 0; j != 4; j++) {
            p = &o->poly[D_8007F364][0][i * 4 + j];
            va.x = vc.x = bx + dx * (j << 1) / 4;
            va.y = vb.y = by + size * (i << 1) / 4;
            va.z = vc.z = bz + dz * (j << 1) / 4;
            vb.x = vd.x = bx + dx * (j * 2 + 2) / 4;
            vb.z = vd.z = bz + dz * (j * 2 + 2) / 4;
            vc.y = vd.y = by + size * ((i + 1) << 1) / 4;
            func_80055CD4(p);
            p->tpage = func_80055B74(1, 0, D_8006B6A0[o->pos.idx].x, D_8006B6A0[o->pos.idx].y);
            func_80055C84(p, 0);
            func_80042CDC(va, vb, vc, vd, n, o->pos, p);
            t = D_8006A0D8[o->ang] / 512;
            if (flag) {
                u = D_8006B6A0[o->pos.idx].w + 0x50;
                t = -t;
            } else {
                u = D_8006B6A0[o->pos.idx].w;
            }
            w = D_8006B6A0[o->pos.idx].h;
            p->u0 = u + j * 20;
            p->v0 = w + i * 20;
            p->u1 = u + (j + 1) * 20 - 1;
            p->v1 = w + i * 20;
            p->u2 = u + j * 20;
            p->v2 = w + (i + 1) * 20 - 1;
            p->u3 = u + (j + 1) * 20 - 1;
            p->v3 = w + (i + 1) * 20 - 1;
            p2 = &o->poly[D_8007F364][1][i * 4 + j];
            *p2 = *p;
            h = t / 2;
            d = t - h;
            p->x0 += d;
            p->x1 += d;
            p->x2 += d;
            p->x3 += d;
            p2->x0 -= h;
            p2->x1 -= h;
            p2->x2 -= h;
            p2->x3 -= h;
            p2->clut = func_80055BB4(0x300, 0x1FF);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[2], p);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[1], p2);
        }
    }
}
