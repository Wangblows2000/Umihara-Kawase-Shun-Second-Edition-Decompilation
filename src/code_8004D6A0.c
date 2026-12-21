#include "common.h"

typedef struct {
    unsigned char r, g, b;
} RGB3;

typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ unsigned char u0, v0;
    /* 0x0E */ unsigned short clut;
    /* 0x10 */ short w, h;
} SPRT;

typedef struct {
    short unk0, unk2;
} ShortPair;

extern ShortPair D_8006BC88[];

typedef struct {
    /* 0x00 */ unsigned char name[6];
    /* 0x06 */ unsigned short unk6;
    /* 0x08 */ unsigned char unk8, unk9, unkA;
} Entry12; /* 0xC */

extern Entry12 D_800B3130[];
extern Entry12 D_8006BC4C[];
typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ unsigned char u0, v0;
    /* 0x0E */ unsigned short clut;
    /* 0x10 */ short x1, y1;
    /* 0x14 */ unsigned char u1, v1;
    /* 0x16 */ unsigned short tpage;
    /* 0x18 */ short x2, y2;
    /* 0x1C */ unsigned char u2, v2;
    /* 0x1E */ unsigned short pad1;
    /* 0x20 */ short x3, y3;
    /* 0x24 */ unsigned char u3, v3;
    /* 0x26 */ unsigned short pad2;
} POLY_FT4;

/* rotating name-entry cursor: angle + 2 sprites (shadow + body) */
typedef struct {
    short ang;
    short pad;
    POLY_FT4 p[2];
} Cursor;
extern Cursor D_800B75F0;
extern short D_8006A0D8[]; /* sine table, 1024 entries, 4096 = 1.0 */

typedef struct {
    short x, y, w, h;
} RECT16;

typedef struct {
    /* 0x00 */ unsigned int id;
    /* 0x04 */ unsigned int flag;
    /* 0x08 */ unsigned int clen;
    /* 0x0C */ short cx, cy;
    /* 0x10 */ short cw, ch;
} TimHead;

typedef struct {
    /* 0x00 */ unsigned int len;
    /* 0x04 */ short x, y;
    /* 0x08 */ short w, h;
} TimBlock;

extern char D_80010A3C[];

typedef struct {
    /* 0x000 */ TimHead h;
    /* 0x014 */ unsigned short clut[256];
    /* 0x214 */ unsigned int ilen;
    /* 0x218 */ short ix, iy;
    /* 0x21C */ unsigned short iw, ih;
    /* 0x220 */ unsigned short data[1];
} Tim8;

typedef struct {
    char *name;
    short unk4;
    short unk6;
} MusicEnt;

extern MusicEnt D_8006BCE0[];
extern OTBUF D_8007FC30[];

void func_80013B04();
void func_80053294();

short D_8007F364;
short D_8007F61C;
short D_8007F61E;
short D_8007F620;
short D_8007F622;

int *func_80037ECC();
void func_80037EEC();
TimHead *func_80023164();
void func_80023690();
void func_8005317C(RECT16 *r, void *p);
void func_8005311C(RECT16 *r, void *p);
void func_80052E70(int a);
void func_8004F9BC(void *data, int cx, int cy, int x, int y);

unsigned int D_8007F320;
int D_8007F354;
int D_8007F35C;
int D_8007F570;
short D_8007F5A6;
short D_8007F5B2;
short D_8007F5E0;
short D_8007F5E2;
short D_8007F5E8;
short D_8007F5EA;
short D_8007F5EC;
short D_8007F5EE;
short D_8007F5F2;
short D_8007F5F4;
short D_8007F5FC;
short D_8007F5FE;
short D_8007F600;
short D_8007F5F0;
SPRT **D_8007F5E4;
unsigned short D_8007F31E;
void func_8004F90C(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h);
void func_80055BD4();

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DrMode12;
DrMode12 **D_8007F5F8;
unsigned short func_80055BB4();
unsigned short func_80055B74();
void func_80055D54();
void func_80052DD8();
void func_80023790();
unsigned char func_800237F4();
void func_80055B34();
void func_80055A74();
extern short D_800B75E0[];
short func_8004F764(RGB3 a, RGB3 b);
int func_8004E010(short mode);
void func_8004F5B4(void);
void func_8004F4D4(void);
typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ short w, h;
} TILE16;
extern TILE16 D_800B75C0[];
short D_8007F308;
void func_80055D34();
void func_80055CD4();
typedef struct {
    short c[4];
} RankStr;
extern RankStr D_8006BCA8[];
extern unsigned short D_8006BCD0[];
void func_8004F034(short x, short y, short *str);
ShortPair func_8004F69C(ShortPair v, short ang);
void func_8004EB38(short a, short x, short y, short s);
extern unsigned char D_8006BC20[];
void func_8003AD78(int a);

void func_80055D14();
void func_80055C84();

void func_8004D6A0(void)
{
    D_8007F5A6 = 0x16;
    D_8007F5B2 = 6;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(6);
}

void func_8004D6FC(void)
{
    D_8007F5A6 = 0x17;
    D_8007F5B2 = 6;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(6);
}

void func_8004D758(void)
{
    short i;

    for (i = 0; i != 5; i++) {
        D_800B3130[i].name[0] = D_8006BC4C[i].name[0];
        D_800B3130[i].name[1] = D_8006BC4C[i].name[1];
        D_800B3130[i].name[2] = D_8006BC4C[i].name[2];
        D_800B3130[i].name[3] = D_8006BC4C[i].name[3];
        D_800B3130[i].name[4] = D_8006BC4C[i].name[4];
        D_800B3130[i].name[5] = D_8006BC4C[i].name[5];
        D_800B3130[i].unk6 = D_8006BC4C[i].unk6;
        D_800B3130[i].unk8 = D_8006BC4C[i].unk8;
        D_800B3130[i].unk9 = D_8006BC4C[i].unk9;
        D_800B3130[i].unkA = D_8006BC4C[i].unkA;
    }
}

short func_8004F86C(short x, short y, RGB3 a, RGB3 b);
void func_8003F6AC(void);
void func_8003B0D4(short n);
void func_8003B1D4(void);

short func_8004D818(unsigned char r, unsigned char g, unsigned char bl, int score)
{
    DrMode12 dm[2][32];
    DrMode12 *dmp[2];
    SPRT sp[2][256];
    SPRT *spp[2];
    RGB3 a;
    RGB3 b;
    RECT16 rc;
    unsigned short buf[0x200];
    short i;
    short j;
    short k;
    int sc;
    short y;

    func_80052DD8(0);
    func_80052E70(0);
    func_80023790();
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x140, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x140, 0xE0);
    D_8007FEB0[1].isbg = 1;
    D_8007FEB0[0].isbg = 1;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    D_8007F5F8 = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    D_8007F5E4 = spp;
    D_8007F364 = 0;
    D_8007F5EE = 0;
    sc = D_8007F5FC = (unsigned char)score;
    a.r = r;
    a.g = g;
    a.b = bl;
    for (i = 0;; i++) {
        if (i == 5) {
            return 0;
        }
        y = D_800B3130[i].unk6;
        b.r = D_800B3130[i].unk8;
        b.g = D_800B3130[i].unk9;
        b.b = D_800B3130[i].unkA;
        if (func_8004F86C(sc, y, a, b) >= 0) {
            break;
        }
    }
    D_8007F5E0 = i;
    for (j = 4; j != i; j--) {
        for (k = 0; k != 6; k++) {
            D_800B3130[j].name[k] = D_800B3130[j - 1].name[k];
        }
        D_800B3130[j].unk6 = D_800B3130[j - 1].unk6;
        D_800B3130[j].unk8 = D_800B3130[j - 1].unk8;
        D_800B3130[j].unk9 = D_800B3130[j - 1].unk9;
        D_800B3130[j].unkA = D_800B3130[j - 1].unkA;
    }
    D_800B3130[D_8007F5E0].unk6 = D_8007F5FC;
    D_800B3130[D_8007F5E0].unk8 = r;
    D_800B3130[D_8007F5E0].unk9 = g;
    D_800B3130[D_8007F5E0].unkA = bl;
    D_800B75E0[0] = 0;
    for (i = 1; i != 5; i++) {
        a.r = D_800B3130[i].unk8;
        a.g = D_800B3130[i].unk9;
        a.b = D_800B3130[i].unkA;
        b.r = D_800B3130[i - 1].unk8;
        b.g = D_800B3130[i - 1].unk9;
        b.b = D_800B3130[i - 1].unkA;
        if (func_8004F764(a, b) == 0) {
            D_800B75E0[i] = D_800B75E0[i - 1];
        } else {
            D_800B75E0[i] = i;
        }
    }
    func_8004F5B4();
    func_8004F4D4();
    D_8007F570 = 0;
    D_8007F320 = 0;
    D_8007F354 = 0;
    if (D_8007F5FC == 0xFF) {
        func_8003F6AC();
        rc.x = 0x200;
        rc.y = 0;
        rc.w = 8;
        rc.h = 0x10;
        func_8005311C(&rc, buf);
    } else {
        func_8003B0D4(4);
        func_80052DD8(1);
        do {
            func_8003B1D4();
        } while ((short)func_8004E010(0) == 0);
        func_8003B0D4(-1);
    }
    func_80052E70(0);
    return 0;
}

short func_8004DD3C(void)
{
    DrMode12 dm[2][32];
    DrMode12 *dmp[2];
    SPRT sp[2][256];
    SPRT *spp[2];
    short i;
    short n;
    short r;
    RGB3 a;
    RGB3 b;

    func_80052DD8(0);
    func_80052E70(0);
    func_80023790();
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x140, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x140, 0xE0);
    D_8007FEB0[1].isbg = 1;
    D_8007FEB0[0].isbg = 1;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    D_8007F5F8 = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    D_8007F5E4 = spp;
    D_8007F364 = 0;
    D_8007F5EE = 0;
    D_800B75E0[0] = 0;
    for (i = 1; i != 5; i++) {
        a.r = D_800B3130[i].unk8;
        a.g = D_800B3130[i].unk9;
        a.b = D_800B3130[i].unkA;
        b.r = D_800B3130[i - 1].unk8;
        b.g = D_800B3130[i - 1].unk9;
        b.b = D_800B3130[i - 1].unkA;
        if (func_8004F764(a, b) == 0) {
            D_800B75E0[i] = D_800B75E0[i - 1];
        } else {
            D_800B75E0[i] = i;
        }
    }
    D_8007F5FC = 0;
    D_8007F5E0 = func_800237F4() * 5 / 256 + 1;
    func_8004F5B4();
    D_8007F5E0 = -1;
    func_8004F4D4();
    D_8007F570 = 0;
    D_8007F320 = 0;
    D_8007F354 = 0;
    func_80052DD8(1);
    n = 600;
    r = 0;
    do {
        if ((short)func_8004E010(1)) {
            r = -1;
            break;
        }
    } while (--n >= 0);
    func_80052E70(0);
    return r;
}

int func_8004E010(short mode)
{
    func_80052E70(0);
    func_80013B04();
    D_8007F364 = (D_8007F364 + 1) & 1;
    func_80053294(&D_8007FC30[D_8007F364], 0x50);
    D_8007F5EC = 0;
    D_8007F5E8 = 0;
    func_8004E820(0x46, 8);
    if (D_8007F5E0 >= 0) {
        if (D_8007F5FC == 0xFF) {
            func_8004E4A0(D_8006BC88[0].unk0, D_8006BC88[0].unk2);
        } else {
            func_8004E4A0(D_8006BC88[D_8007F5E0 + 1].unk0, D_8006BC88[D_8007F5E0 + 1].unk2);
        }
    }
    func_8004F228();
    D_8007F570 = D_8007F35C;
    D_8007F320 = D_8007F35C & ~D_8007F354;
    D_8007F354 = D_8007F35C;
    if (mode == 0) {
        if (!D_8007F5E2 && D_8007F320) {
            func_8004E27C((short)D_8007F320);
        }
        if (D_8007F5E2 == 0xFF) {
            D_8007F5EE++;
        }
        if (D_8007F5EE == 0x78) {
            func_80052E70(0);
            return 1;
        }
    } else if (D_8007F320 & 0x800) {
        return 1;
    }
    return 0;
}

void func_8004E178(void)
{
    D_8007F5EC = 0;
    D_8007F5E8 = 0;
    func_8004E820(0x46, 8);
    if (D_8007F5E0 >= 0) {
        if (D_8007F5FC == 0xFF) {
            func_8004E4A0(D_8006BC88[0].unk0, D_8006BC88[0].unk2);
        } else {
            func_8004E4A0(D_8006BC88[D_8007F5E0 + 1].unk0, D_8006BC88[D_8007F5E0 + 1].unk2);
        }
    }
    func_8004F228();
    if (!D_8007F5EA) {
        D_8007F570 = D_8007F35C;
        D_8007F320 = D_8007F35C & ~D_8007F354;
        D_8007F354 = D_8007F35C;
        if (!D_8007F5E2 && D_8007F320) {
            func_8004E27C((short)D_8007F320);
        }
        if (D_8007F5E2 == 0xFF) {
            D_8007F5EE++;
        }
        if (D_8007F5EE == 0x78) {
            D_8007F5EA = 1;
        }
    }
}

/* 10 insns: index add operand order (F5F2 + E0*12 vs E0*12 + F5F2) and a0/a1 swap in backspace path */
void func_8004E27C(short btn)
{
    if (btn & 0x8000) {
        func_8003AD78(0x15);
        D_8007F5F0 = D_8006BC20[D_8007F600];
        if (D_8007F5F2 == 6) {
            if (D_8007F600 == 0x27) {
                D_8007F600 = 0x28;
            } else {
                D_8007F600 = 0x27;
            }
        } else if (D_8007F600 == 0) {
            D_8007F600 = 0x28;
        } else {
            D_8007F600--;
        }
        D_8007F5F4 = 0x800A;
    } else if (btn & 0x2000) {
        func_8003AD78(0x15);
        D_8007F5F0 = D_8006BC20[D_8007F600];
        if (D_8007F5F2 == 6) {
            if (D_8007F600 == 0x27) {
                D_8007F600 = 0x28;
            } else {
                D_8007F600 = 0x27;
            }
        } else if (D_8007F600 == 0x28) {
            D_8007F600 = 0;
        } else {
            D_8007F600++;
        }
        D_8007F5F4 = 0x800A;
    } else if (btn & 0xF0) {
        if (D_8007F600 == 0x28) {
            func_8003AD78(0x14);
            D_8007F5E2 = 0xFF;
            return;
        }
        if ((D_8007F600 == 0x27) | ((btn & 0x50) != 0)) {
            if (D_8007F5F2 != 0) {
                func_8003AD78(0x15);
                D_8007F5F2--;
                D_800B3130[D_8007F5E0].name[D_8007F5F2] = 0;
                return;
            }
        } else if (D_8007F5F2 < 5) {
            D_800B3130[D_8007F5E0].name[D_8007F5F2] = D_8006BC20[D_8007F600];
            D_8007F5F2++;
        } else {
            D_800B3130[D_8007F5E0].name[D_8007F5F2] = D_8006BC20[D_8007F600];
            D_8007F600 = 0x28;
            D_8007F5F2++;
        }
        func_8003AD78(0x15);
    }
}

void func_8004E4A0(short x, short y)
{
    ShortPair v;
    ShortPair r0;
    ShortPair r1;
    ShortPair r2;
    ShortPair r3;
    POLY_FT4 *p0;
    POLY_FT4 *p1;
    short k = 0;
    short c = 0;
    short ang;
    unsigned short u;
    unsigned short w;

    switch (D_8007F5F4 & 0x8000) {
    case 0:
        if (D_8007F5F4 != 0) {
            D_8007F5F4--;
        }
        k = -(D_8007F5F4 * 24) / 10 + 24;
        c = D_8006BC20[D_8007F600];
        break;
    case 0x8000:
        if (D_8007F5F4 & 0xFF) {
            D_8007F5F4--;
        }
        k = ((D_8007F5F4 & 0xFF) * 24) / 10;
        c = D_8007F5F0;
        if (!(D_8007F5F4 & 0xFF)) {
            D_8007F5F4 = 10;
        }
        break;
    }
    p0 = &D_800B75F0.p[0];
    p1 = &D_800B75F0.p[1];
    func_80055CD4(p0);
    func_80055CD4(p1);
    p0->r0 = 0x80;
    p0->g0 = 0x80;
    p0->b0 = 0x80;
    p1->r0 = 0;
    p1->g0 = 0;
    p1->b0 = 0;
    p0->tpage = D_8007F308;
    p1->tpage = D_8007F308;
    p0->clut = func_80055BB4(0, 0x1FD);
    p1->clut = func_80055BB4(0, 0x1FD);
    u = (c % 16) * 16;
    w = (c / 16) * 16 + 0xC0;
    p0->u0 = u;
    p0->v0 = w;
    p0->u1 = u | 0xF;
    p0->v1 = w;
    p0->u2 = u;
    p0->v2 = w | 0xF;
    p0->u3 = u | 0xF;
    p0->v3 = w | 0xF;
    p1->u0 = u;
    p1->v0 = w;
    p1->u1 = u | 0xF;
    p1->v1 = w;
    p1->u2 = u;
    p1->v2 = w | 0xF;
    p1->u3 = u | 0xF;
    p1->v3 = w | 0xF;
    D_800B75F0.ang = ang = (D_800B75F0.ang + 12) & 0x3FF;
    v.unk0 = -k;
    v.unk2 = -k;
    r0 = func_8004F69C(v, ang);
    v.unk0 = k;
    v.unk2 = -k;
    r1 = func_8004F69C(v, ang);
    v.unk0 = -k;
    v.unk2 = k;
    r2 = func_8004F69C(v, ang);
    v.unk0 = k;
    v.unk2 = k;
    r3 = func_8004F69C(v, ang);
    p0->x0 = r0.unk0 + x;
    p0->y0 = r0.unk2 + y;
    p0->x1 = r1.unk0 + x;
    p0->y1 = r1.unk2 + y;
    p0->x2 = r2.unk0 + x;
    p0->y2 = r2.unk2 + y;
    p0->x3 = r3.unk0 + x;
    p0->y3 = r3.unk2 + y;
    p1->x0 = r0.unk0 + x + 3;
    p1->y0 = r0.unk2 + y + 3;
    p1->x1 = r1.unk0 + x + 3;
    p1->y1 = r1.unk2 + y + 3;
    p1->x2 = r2.unk0 + x + 3;
    p1->y2 = r2.unk2 + y + 3;
    p1->x3 = r3.unk0 + x + 3;
    p1->y3 = r3.unk2 + y + 3;
    func_80055BD4(&D_8007FC30[D_8007F364].ot[4], p0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[4], p1);
    D_8007F5E8++;
}

void func_8004E820(int x, int y)
{
    unsigned short s;
    int yy;
    RECT16 r;

    func_80055D34(&D_800B75C0[D_8007F364]);
    D_800B75C0[D_8007F364].r0 = 0;
    D_800B75C0[D_8007F364].g0 = 0;
    D_800B75C0[D_8007F364].b0 = 0;
    D_800B75C0[D_8007F364].x0 = x;
    D_800B75C0[D_8007F364].y0 = y;
    D_800B75C0[D_8007F364].w = 0xF0;
    D_800B75C0[D_8007F364].h = 0x58;
    func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &D_800B75C0[D_8007F364]);
    func_80055D54(&D_8007F5F8[D_8007F364][D_8007F5E8], 0, 0, func_80055B74(0, 0, 0, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &D_8007F5F8[D_8007F364][D_8007F5E8]);
    x += 8;
    yy = y + 0x10;
    D_8007F5E8++;
    D_8007F5FE++;
    if (D_8007F5FE == 5) {
        D_8007F5FE = 0;
    }
    s = (D_8007F5E0 == 0) ? D_8007F5FE : 0;
    func_8004EB38(0, x, yy, s);
    s = (D_8007F5E0 == 1) ? D_8007F5FE : 0;
    func_8004EB38(1, x, y + 0x20, s);
    s = (D_8007F5E0 == 2) ? D_8007F5FE : 0;
    func_8004EB38(2, x, y + 0x30, s);
    s = (D_8007F5E0 == 3) ? D_8007F5FE : 0;
    func_8004EB38(3, x, y + 0x40, s);
    s = (D_8007F5E0 == 4) ? D_8007F5FE : 0;
    func_8004EB38(4, x, y + 0x50, s);
    func_80055D54(&D_8007F5F8[D_8007F364][D_8007F5E8], 0, 0, D_8007F308, 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[10], &D_8007F5F8[D_8007F364][D_8007F5E8]);
    D_8007F5E8++;
}

extern unsigned short D_8006BCD8[];
extern unsigned short D_8006BCDC[];
/* 1 insn: loop byte address computed as (idx*12 + k) instead of (k + idx*12) operand order */
void func_8004EB38(short idx, short x, short y, short col)
{
    short a[3];
    short b[4];
    short c[7];
    short d[3];
    short e[9];
    short k;
    short cc;
    short v;
    short f;
    short sep;

    cc = col + 2;
    if (cc >= 6) {
        cc = col + -3;
    }
    cc <<= 8;
    b[0] = D_8006BCA8[D_800B75E0[idx]].c[0] + cc;
    b[1] = D_8006BCA8[D_800B75E0[idx]].c[1] + cc;
    b[2] = D_8006BCA8[D_800B75E0[idx]].c[2] + cc;
    b[3] = 0;
    func_8004F034(x, y, b);

    cc = col + 3;
    if (cc >= 6) {
        cc = col + -2;
    }
    cc <<= 8;
    for (k = 0; k != 6; k++) {
        if (D_800B3130[idx].name[k] == 0) {
            c[k] = 0;
        } else {
            c[k] = D_800B3130[idx].name[k] + cc;
        }
    }
    c[6] = 0;
    func_8004F034(x + 0x28, y, c);

    v = D_800B3130[idx].unk6;
    if (v != 0xFF) {
        cc = col + 2;
    if (cc >= 6) {
        cc = col + -3;
    }
    cc <<= 8;
        if (v >= 10) {
            d[0] = cc | (v / 10 + 0x10);
            d[1] = cc | ((short)D_800B3130[idx].unk6 % 10 + 0x10);
            d[2] = 0;
        } else {
            d[0] = 0;
            d[1] = cc | (D_800B3130[idx].unk6 + 0x10);
            d[2] = 0;
        }
        func_8004F034(x + 0x6E, y, d);
    } else {
        cc = col + 5;
    if (cc >= 6) {
        cc = col + 0;
    }
    cc <<= 8;
        a[0] = D_8006BCD0[0] | cc;
        a[1] = D_8006BCD0[1] | cc;
        a[2] = 0;
        func_8004F034(x + 0x6E, y, a);
    }

    cc = col + 4;
    if (cc >= 6) {
        cc = col + -1;
    }
    cc <<= 8;
    sep = col + 1;
    if (sep >= 6) {
        sep = col + -4;
    }
    e[0] = cc + ((unsigned char)(D_800B3130[idx].unk8 / 10) + 0x10);
    e[1] = cc + ((unsigned char)(D_800B3130[idx].unk8 % 10) + 0x10);
    e[2] = D_8006BCD8[0] + (sep << 8);
    e[3] = cc + ((unsigned char)(D_800B3130[idx].unk9 / 10) + 0x10);
    e[4] = cc + ((unsigned char)(D_800B3130[idx].unk9 % 10) + 0x10);
    e[5] = D_8006BCDC[0] + (sep << 8);
    f = D_800B3130[idx].unkA * 100 / 60;
    e[6] = f / 10 + 0x10 + cc;
    e[7] = f % 10 + 0x10 + cc;
    e[8] = 0;
    func_8004F034(x + 0x8C, y, e);
}

void func_8004F034(short x, short y, short *str)
{
    int v, h, w;
    int c;
    w = h = v = 0;

    for (; *str != 0; str++, x += w) {
        if (D_8007F5EC < 0x100) {
            switch (((unsigned short)*str >> 12) & 7) {
            case 0:
                w = 10;
                h = 8;
                v = 0;
                break;
            case 1:
                w = 12;
                h = 16;
                v = 0x80;
                break;
            case 2:
                w = 16;
                h = 16;
                v = 0xD0;
                break;
            }
            {
                SPRT *p;
                int u, vv;
                c = *str & 0xFF;
                u = w * (c % 16);
                vv = v + h * (c / 16);
                p = &D_8007F5E4[D_8007F364][D_8007F5EC];
                func_8004F90C(p, x, y - h, u, vv,
                              D_8007F31E + (((unsigned short)*str >> 8) & 0xF), w, h);
            }
            func_80055BD4(&D_8007FC30[D_8007F364].ot[10], &D_8007F5E4[D_8007F364][D_8007F5EC]);
            D_8007F5EC++;
        }
    }
}

void func_8004F228(void)
{
    func_8004F90C(&D_8007F5E4[D_8007F364][D_8007F5EC], 0, 0, 0, 0, func_80055BB4(0, 0x1FF), 0xFF, 0xE0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[1], &D_8007F5E4[D_8007F364][D_8007F5EC]);
    D_8007F5EC++;
    func_80055D54(&D_8007F5F8[D_8007F364][D_8007F5E8], 0, 0, func_80055B74(1, 0, 0x200, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[1], &D_8007F5F8[D_8007F364][D_8007F5E8]);
    D_8007F5E8++;
    func_8004F90C(&D_8007F5E4[D_8007F364][D_8007F5EC], 0xFF, 0, 0, 0, func_80055BB4(0, 0x1FF), 0x40, 0xE0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[1], &D_8007F5E4[D_8007F364][D_8007F5EC]);
    D_8007F5EC++;
    func_80055D54(&D_8007F5F8[D_8007F364][D_8007F5E8], 0, 0, func_80055B74(1, 0, 0x280, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[1], &D_8007F5F8[D_8007F364][D_8007F5E8]);
    D_8007F5E8++;
}

void func_8004F4D4(void)
{
    D_8007F5FE = 1;
    D_8007F5F2 = 0;
    D_800B75F0.ang = 0;
    D_8007F5F4 = 0;
    D_8007F5E2 = 0;
    D_8007F5EE = 0;
    D_8007F5EA = 0;
    D_8007F600 = 0;
    if (D_8007F5E0 >= 0) {
        D_800B3130[D_8007F5E0].name[0] = 0;
        D_800B3130[D_8007F5E0].name[1] = 0;
        D_800B3130[D_8007F5E0].name[2] = 0;
        D_800B3130[D_8007F5E0].name[3] = 0;
        D_800B3130[D_8007F5E0].name[4] = 0;
        D_800B3130[D_8007F5E0].name[5] = 0;
    }
}

INCLUDE_RODATA("asm/nonmatchings/code_8004D6A0", D_80010A3C);

void func_8004F5B4(void)
{
    int *p;
    char *d;
    RECT16 r;
    short buf[16];

    p = func_80037ECC(D_80010A3C, 0);
    if (D_8007F5FC == 0xFF) {
        d = (char *)p + p[0];
    } else {
        d = (char *)p + p[D_8007F5E0 + 1];
    }
    func_8004F9BC(d, 0, 0x1FF, 0x200, 0);
    func_80037EEC(p);
    r.x = 0x20;
    r.y = 0x1E0;
    r.w = 0x10;
    r.h = 1;
    func_8005317C(&r, buf);
    buf[1] = 0;
    r.x = 0;
    r.y = 0x1FD;
    r.w = 0x10;
    r.h = 1;
    func_8005311C(&r, buf);
}

ShortPair func_8004F69C(ShortPair v, short ang)
{
    ShortPair r;
    int y = v.unk2;

    r.unk0 = (D_8006A0D8[ang] * y + D_8006A0D8[(ang + 0x100) & 0x3FF] * v.unk0) / 1024;
    r.unk2 = (D_8006A0D8[(ang + 0x100) & 0x3FF] * y - D_8006A0D8[ang] * v.unk0) / 1024;
    return r;
}

short func_8004F764(RGB3 a, RGB3 b)
{
    if (a.r != b.r) {
        return a.r - b.r;
    }
    if (a.g != b.g) {
        return a.g - b.g;
    }
    if (a.b != b.b) {
        return a.b - b.b;
    }
    return 0;
}

void func_8004F7E8(void)
{
    D_8007F5EC = 0;
    D_8007F5E8 = 0;
    func_8004E820(0x46, 8);
    if (D_8007F5E0 >= 0) {
        if (D_8007F5FC == 0xFF) {
            func_8004E4A0(D_8006BC88[0].unk0, D_8006BC88[0].unk2);
        } else {
            func_8004E4A0(D_8006BC88[D_8007F5E0 + 1].unk0, D_8006BC88[D_8007F5E0 + 1].unk2);
        }
    }
    func_8004F228();
}

short func_8004F86C(short x, short y, RGB3 a, RGB3 b)
{
    if (x != y) {
        return x - y;
    }
    if (a.r != b.r) {
        return b.r - a.r;
    }
    if (a.g != b.g) {
        return b.g - a.g;
    }
    if (a.b != b.b) {
        return b.b - a.b;
    }
    return 0;
}

void func_8004F90C(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h)
{
    func_80055D14(p);
    func_80055C84(p, 0);
    p->r0 = 0x80;
    p->g0 = 0x80;
    p->b0 = 0x80;
    p->x0 = x;
    p->y0 = y;
    p->u0 = u;
    p->v0 = v;
    p->clut = clut;
    p->w = w;
    p->h = h;
}

void func_8004F9BC(void *data, int cx, int cy, int x, int y)
{
    TimHead *tim;
    TimBlock *blk;
    RECT16 r;
    short w;
    short h;
    short iw;
    short ih;
    int sz;

    tim = func_80023164(data, 0);
    if (tim->flag & 8) {
        data = tim + 1;
        w = tim->cw;
        h = tim->ch;
        r.x = cx;
        r.y = cy;
        r.w = w;
        r.h = h;
        func_8005311C(&r, data);
        func_80052E70(0);
        sz = (w * 2) * h;
        blk = (TimBlock *)((char *)data + sz);
        iw = blk->w;
        ih = blk->h;
        r.x = x;
        r.y = y;
        r.w = iw;
        r.h = ih;
        data = blk + 1;
        func_8005311C(&r, data);
    } else {
        iw = tim->cw;
        ih = tim->ch;
        r.x = x;
        r.y = y;
        r.w = iw;
        r.h = ih;
        func_8005311C(&r, tim + 1);
    }
    func_80052E70(0);
    func_80023690(tim);
}

void func_8004FAD0(short i)
{
    int *arc;
    Tim8 *tim;
    RECT16 r;

    arc = func_80037ECC(D_8006BCE0[i].name, 0);
    tim = (Tim8 *)func_80023164((char *)arc + arc[0], 0);
    D_8007F61E = tim->iw;
    D_8007F620 = tim->ih;
    r.x = 0;
    r.y = 0x1F2;
    r.w = 0x100;
    r.h = 1;
    func_8005311C(&r, tim->clut);
    r.x = 0x280;
    r.y = 0;
    r.w = D_8007F61E;
    r.h = D_8007F620;
    func_8005311C(&r, tim->data);
    func_80052E70(0);
    func_80023690(tim);
    tim = (Tim8 *)func_80023164((char *)arc + arc[1], 0);
    D_8007F622 = tim->iw;
    D_8007F61C = tim->ih;
    r.x = 0;
    r.y = 0x1F3;
    r.w = 0x100;
    r.h = 1;
    func_8005311C(&r, tim->clut);
    r.x = 0x340;
    r.y = 0;
    r.w = D_8007F622;
    r.h = D_8007F61C;
    func_8005311C(&r, tim->data);
    func_80052E70(0);
    func_80023690(tim);
    func_80037EEC(arc);
}

extern short D_8006BD08[4][4];
extern short D_8006BD28[];
extern short D_8006BD30[];
short D_8007F618[2];

#ifdef NON_MATCHING
/* ~124 aligned diffs. Remaining: init loops' sp/sp2 field addresses (orig
 * uses vsv+i*N+j*0x14+const, not a hoisted array base), the spd/pad test
 * (orig andi 0x4000; ori 0x1000; and), fade in s0 (orig; would need fade to
 * share j's pseudo), &D_8007FC30[].ot[79] base rematerialised in orig. */
int func_8004FC30(int idx)
{
    DrMode12 dm[2][4];
    SPRT sp[2][4];
    DrMode12 dm2[2][2];
    SPRT sp2[2][2];
    int i;
    int j;
    int spd;
    int t;
    int fade;
    int scroll;
    int wait;
    unsigned int pad;
    unsigned int prev;
    int c;
    SPRT *p;

    func_80023790();
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x140, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x140, 0xE0);
    D_8007FEB0[1].isbg = 1;
    D_8007FEB0[0].isbg = 1;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    D_8007F364 = 0;
    func_8004FAD0(idx);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            func_80055D54(&dm[i][j], 0, 0, D_8006BD08[0][j], 0);
            sp[i][j].tag = 0x04000000;
            sp[i][j].code = 0x65;
            sp[i][j].clut = 0x7C80;
            sp[i][j].x0 = D_8006BD08[1][j];
            sp[i][j].y0 = 0;
            sp[i][j].u0 = 0;
            sp[i][j].v0 = 0;
            D_8007F618[0] = D_8007F620 - D_8006BD08[2][j];
            if (D_8007F618[0] >= 0x100) {
                D_8007F618[0] = 0x100;
            }
            if (D_8007F618[0] < 0) {
                D_8007F618[0] = 0;
            }
            sp[i][j].w = D_8006BD08[3][j];
            sp[i][j].h = D_8007F618[0];
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            func_80055D54(&dm2[i][j], 0, 0, D_8006BD28[j], 0);
            D_8007F618[1] = D_8007F61C >> 1;
            p = &sp2[i][j];
            p->tag = 0x04000000;
            p->code = 0x67;
            p->clut = 0x7CC0;
            sp2[i][j].u0 = 0;
            sp2[i][j].x0 = 0x138 - D_8007F622 * 2;
            sp2[i][j].y0 = 0xD8 - D_8007F618[1];
            if (j != 0) {
                sp2[i][j].v0 = D_8007F618[1];
            } else {
                sp2[i][j].v0 = 0;
            }
            sp2[i][j].w = D_8007F622 * 2;
            sp2[i][j].h = D_8007F618[1];
        }
    }
    func_80052DD8(1);
    spd = D_8006BCE0[idx].unk6;
    wait = D_8006BCE0[idx].unk4;
    t = 0x78;
    if (spd >= 0) {
        scroll = 0;
    } else {
        scroll = D_8007F620 - 0xE0;
    }
    prev = 0xFFFF;
    for (;;) {
        func_80052E70(0);
        func_80013B04();
        D_8007F364 = (D_8007F364 + 1) & 1;
        func_80053294(&D_8007FC30[D_8007F364], 0x50);
        pad = D_8007F35C;
        if (pad & ~prev & 0x8C0) {
            break;
        }
        if (spd != 0 && (pad & (0x1000 | 0x4000))) {
            t = 0;
            wait |= -0x100;
        }
        wait--;
        if (wait == 0) {
            wait = 0x40;
        }
        if (wait >= 0) {
            if (t != 0) {
                t--;
            } else {
                scroll += spd;
            }
        } else {
            wait |= -0x100;
            if (pad & 0x1000) {
                scroll--;
            }
            if (pad & 0x4000) {
                scroll++;
            }
        }
        if (scroll < 0) {
            scroll = 0;
        }
        if (scroll >= D_8007F620 - 0xE0) {
            scroll = D_8007F620 - 0xE0;
        }
        if (wait < 0x41) {
            fade = wait & 0x3F;
            if (wait & 0x20) {
                fade = 0x40 - fade;
            }
            fade = fade * 8 - 0x40;
            if (fade < 0) {
                fade = 0;
            }
            if (fade >= 0x80) {
                fade = 0x80;
            }
            c = (fade << 16) | ((fade << 8) | 0x66000000) | fade;
            *(int *)&sp2[D_8007F364][1].r0 = c;
            *(int *)&sp2[D_8007F364][0].r0 = c;
            func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &sp2[D_8007F364][0]);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &dm2[D_8007F364][0]);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &sp2[D_8007F364][1]);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &dm2[D_8007F364][1]);
        }
        for (j = 0; j < 4; j++) {
            sp[D_8007F364][j].y0 = -scroll + D_8006BD30[j];
            if (sp[D_8007F364][j].y0 < 0xE0 && sp[D_8007F364][j].y0 + sp[D_8007F364][j].h >= 0) {
                func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &sp[D_8007F364][j]);
                func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &dm[D_8007F364][j]);
            }
        }
        prev = pad;
    }
    func_80052E70(0);
    func_80052DD8(0);
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8004D6A0", func_8004FC30);
#endif
