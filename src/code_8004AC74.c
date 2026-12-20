#include "common.h"
short D_8007F364;
extern char D_80010944[];
unsigned int D_8007F320;
short D_8007F59A;
short D_8007F5A0;
short D_8007F5A2;
short D_8007F5A4;
short D_8007F5A6;
short D_8007F5AE;
short D_8007F5B0;
short D_8007F5B2;
short D_8007F5BE;
short D_8007F5D4;
short D_8007F5D6;
short D_8007F5DC;
extern unsigned char D_800B75B0[];
extern short D_8007F31C;
unsigned int D_8007F35C;
unsigned int D_8007F354;
unsigned int D_8007F570;
short D_8007F5B8;
short D_8007F5C4;
void (*D_8007F5D8)(void);
short D_8007F31E;

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */

SPRT **D_8007F5B4;

extern unsigned char D_8006BBB8[2][10];
extern unsigned char D_8006BBCC[2][14];
extern unsigned char D_8006BBE8[2][14];
extern unsigned char D_8006BC04[2][14];
void func_8004C5B0(unsigned short *dst, short w, short h, int pal);
void func_8004F90C(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h);

void func_8004B54C(void);
void func_8004C034(void);
void func_8004C8F4(void);
void func_8004C958(short);
void func_8003AD78(int);
void func_8004D2FC(int, int);

void func_8004AC74(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 3][j + 3] = D_8006BBB8[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[2][n + 2], (6 - n) * 2, 4, 2);
    if (D_8007F5A2 & 8) {
        buf[5][12] = 0x2C9;
    }
    dst += n + 34;
    for (i = 2; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void func_8004AEB0(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = D_8006BBCC[i][j] | 0x100;
        }
    }
    buf[4][4] = 0x5D5;
    func_8004C5B0(&buf[2][n], (8 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 32;
    for (i = 2; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_8004B0E4(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = D_8006BBE8[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    func_8004C5B0(&buf[3][n], (8 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_8004B318(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = D_8006BC04[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    func_8004C5B0(&buf[3][n], (8 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DrMode12;
DrMode12 **D_8007F5D0;
unsigned short func_80055BB4();
unsigned short func_80055B74();
void func_80055D54();
void func_80055D34();
void func_80055C54();

typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ short w, h;
} TILE16;
extern TILE16 D_800B7580[];
short D_8007F598;
short D_8007F5AA;
short D_8007F5AC;
short D_8007F308;

void func_8004563C(short n, short *dst);
void func_80045FB8(short n, short *dst);
void func_80046B94(short n, short *dst);
void func_80047488(short n, short *dst);
void func_800457E8(short n, short *dst);
void func_80045994(short n, short *dst);
void func_80045B10(short n, short *dst);
void func_800478B8(short n, short *dst);
void func_80048B64(short n, short *dst);
void func_80048DA0(short n, short *dst);
void func_80048FDC(short n, short *dst);
void func_80049218(short n, short *dst);
void func_80049454(short n, short *dst);
void func_80049680(short n, short *dst);
void func_800498B4(short n, short *dst);
void func_80049AF0(short n, short *dst);
void func_80046500(short n, short *dst);
void func_80049F48(short n, short *dst);
void func_8004A7C8(short n, short *dst);
void func_8004A184(short n, short *dst);
void func_80048294(short n, short *dst);
void func_800484D0(short n, short *dst);
void func_8004870C(short n, short *dst);
void func_80048938(short n, short *dst);
void func_80047C40(short n, short *dst);
void func_8004A3BC(short n, short *dst);
void func_8004A5F8(short n, short *dst);
void func_80049D1C(short n, short *dst);
void func_8004BE40(short x, short y, short *str);

#ifdef NON_MATCHING
/* 18 insns: top/0xC5 regs swapped (a3/t0) and 0x9A load scheduled late */
void func_8004B54C(void) {
    short a[8][16];
    short b[8][16];
    short s[2];
    short i, j;
    short found;
    short top;
    short x, y, h;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            a[i][j] = 0;
            b[i][j] = -1;
        }
    }
    switch (D_8007F598) {
    case 0:
        func_8004563C(D_8007F5AA, a[D_8007F5AA]);
        break;
    case 1:
        func_80045FB8(D_8007F5AA, a[D_8007F5AA]);
        break;
    case 2:
        func_80046B94(D_8007F5AA, a[D_8007F5AA]);
        break;
    case 3:
        func_80047488(D_8007F5AA, a[D_8007F5AA]);
        break;
    case 4:
        func_800457E8(D_8007F5AA, b[D_8007F5AA]);
        break;
    case 5:
        func_80045994(D_8007F5AA, b[D_8007F5AA]);
        break;
    case 6:
        func_80045B10(D_8007F5AA, b[D_8007F5AA]);
        break;
    }
    switch ((short)(D_8007F59A + 1)) {
    case 0:
        break;
    case 1:
        func_8004563C(D_8007F5AC, b[D_8007F5AC]);
        break;
    case 2:
        func_80045FB8(D_8007F5AC, b[D_8007F5AC]);
        break;
    case 3:
        func_80046B94(D_8007F5AC, b[D_8007F5AC]);
        break;
    case 4:
        func_80047488(D_8007F5AC, b[D_8007F5AC]);
        break;
    case 5:
        func_800457E8(D_8007F5AC, b[D_8007F5AC]);
        break;
    case 6:
        func_80045994(D_8007F5AC, b[D_8007F5AC]);
        break;
    case 7:
        func_80045B10(D_8007F5AC, b[D_8007F5AC]);
        break;
    }
    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            if (b[i][j] != -1) {
                a[i][j] = b[i][j];
            }
        }
    }
    switch ((short)(D_8007F5A6 + 1)) {
    case 0:
        break;
    case 1:
        func_800478B8(D_8007F5B2, a[0]);
        break;
    case 2:
        func_80048B64(D_8007F5B2, a[0]);
        break;
    case 3:
        func_80048DA0(D_8007F5B2, a[0]);
        break;
    case 4:
        func_80048FDC(D_8007F5B2, a[0]);
        break;
    case 5:
        func_80049218(D_8007F5B2, a[0]);
        break;
    case 6:
        func_80049454(D_8007F5B2, a[0]);
        break;
    case 7:
        func_80049680(D_8007F5B2, a[0]);
        break;
    case 8:
        func_800498B4(D_8007F5B2, a[0]);
        break;
    case 9:
        func_80049AF0(D_8007F5B2, a[0]);
        break;
    case 10:
        func_80046500(D_8007F5B2, a[0]);
        break;
    case 11:
        func_8004AC74(D_8007F5B2, a[0]);
        break;
    case 12:
        func_80049F48(D_8007F5B2, a[0]);
        break;
    case 13:
        func_8004A7C8(D_8007F5B2, a[0]);
        break;
    case 14:
        func_8004A184(D_8007F5B2, a[0]);
        break;
    case 15:
        func_8004AEB0(D_8007F5B2, a[0]);
        break;
    case 16:
        func_80048294(D_8007F5B2, a[0]);
        break;
    case 17:
        func_800484D0(D_8007F5B2, a[0]);
        break;
    case 18:
        func_8004B0E4(D_8007F5B2, a[0]);
        break;
    case 19:
        func_8004B318(D_8007F5B2, a[0]);
        break;
    case 20:
        func_8004870C(D_8007F5B2, a[0]);
        break;
    case 21:
        func_80048938(D_8007F5B2, a[0]);
        break;
    case 22:
        func_80047C40(D_8007F5B2, a[0]);
        break;
    case 23:
        func_8004A3BC(D_8007F5B2, a[0]);
        break;
    case 24:
        func_8004A5F8(D_8007F5B2, a[0]);
        break;
    case 25:
        func_80049D1C(D_8007F5B2, a[0]);
        break;
    }
    func_80055D34(&D_800B7580[D_8007F364]);
    func_80055C54(&D_800B7580[D_8007F364], 1);
    D_800B7580[D_8007F364].r0 = 0;
    D_800B7580[D_8007F364].g0 = 0;
    D_800B7580[D_8007F364].b0 = 0;
    found = 0;
    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            if ((unsigned char)a[i][j] == 0xC0) {
                found = 1;
                break;
            }
        }
        if (found) {
            break;
        }
    }
    x = j * 10 + 0x5B;
    y = i * 8 + 0x52;
    found = 0;
    top = i;
    for (i = 7; i >= 0; i--) {
        for (j = 15; j >= 0; j--) {
            if ((unsigned char)a[i][j] == 0xC5) {
                found = 1;
                break;
            }
        }
        if (found) {
            break;
        }
    }
    if (found) {
        h = (top == 8) ? 0 : (i - top) * 8 + 4;
    } else {
        h = (top == 8) ? 0 : (9 - top) * 8 - 4;
    }
    D_800B7580[D_8007F364].x0 = x;
    D_800B7580[D_8007F364].y0 = y;
    D_800B7580[D_8007F364].w = 0x9A;
    D_800B7580[D_8007F364].h = h;
    func_80055BD4(&D_8007FC30[D_8007F364].ot[78], &D_800B7580[D_8007F364]);
    func_80055D54(&D_8007F5D0[D_8007F364][D_8007F5B8], 0, 0, func_80055B74(0, 0, 0, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[78], &D_8007F5D0[D_8007F364][D_8007F5B8]);
    D_8007F5B8++;
    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            if (a[i][j] != 0) {
                s[0] = a[i][j];
                s[1] = 0;
                func_8004BE40(j * 10 + 0x58, i * 8 + 0x58, s);
            }
        }
    }
    func_80055D54(&D_8007F5D0[D_8007F364][D_8007F5B8], 0, 0, D_8007F308, 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &D_8007F5D0[D_8007F364][D_8007F5B8]);
    D_8007F5B8++;
}
#else
INCLUDE_RODATA("asm/nonmatchings/code_8004AC74", jtbl_80010994);
INCLUDE_RODATA("asm/nonmatchings/code_8004AC74", jtbl_800109B4);
INCLUDE_RODATA("asm/nonmatchings/code_8004AC74", jtbl_800109D4);
INCLUDE_ASM("asm/nonmatchings/code_8004AC74", func_8004B54C);
#endif

void func_8004BE40(short x, short y, short *str) {
    int v, h, w;
    int c;
    v = h = w = 0;

    for (; *str != 0; str++, x += w) {
        if (D_8007F5C4 < 0xB2) {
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
                p = &D_8007F5B4[D_8007F364][D_8007F5C4];
                func_8004F90C(p, x, y - h, u, vv,
                              D_8007F31E + (((unsigned short)*str >> 8) & 0xF), w, h);
            }
            func_80055BD4(&D_8007FC30[D_8007F364].ot[79], &D_8007F5B4[D_8007F364][D_8007F5C4]);
            D_8007F5C4++;
        }
    }
}

void func_8004C034(void) {
    unsigned int pad;
    unsigned int trig;

    D_8007F5C4 = 0;
    D_8007F5B8 = 0;
    D_8007FEB0[D_8007F31C].isbg = 1;
    D_8007F5D8();
    pad = D_8007F35C;
    trig = pad & ~D_8007F354;
    D_8007F570 = pad;
    D_8007F320 = trig;
    D_8007F354 = pad;
    switch (D_8007F5D4) {
    case 0:
        if (trig & 0xF000) {
            D_8007F5D6 = 0;
            D_8007F5D4 = 1;
        } else {
            D_8007F5D4 = 0;
        }
        break;
    case 1:
        if (pad & 0xF000) {
            if (D_8007F5D6 < 0x18) {
                D_8007F5D6++;
            } else {
                D_8007F5D4 = 2;
                D_8007F5D6 = 0;
            }
        } else {
            D_8007F5D4 = 0;
        }
        break;
    case 2:
        if (pad & 0xF000) {
            if (D_8007F5D6 < 4) {
                D_8007F5D6++;
            } else {
                D_8007F320 = trig | (pad & 0xF000);
                D_8007F5D6 = 0;
            }
        } else {
            D_8007F5D4 = 0;
            D_8007F5D6 = 0;
        }
        break;
    }
    D_8007F5A2 = (D_8007F5A2 + 1) & 0x3FF;
}

void func_8004C188(short arg0) {
    int *p;
    DRAWENV *draw;
    DRAWENV *draw2;

    func_80013B04();
    func_80023790();
    func_80052DD8(0);
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    draw = &D_8007FEB0[0];
    func_80055A74(draw, 0, 8, 0x140, 0xE0);
    draw2 = &D_8007FEB0[1];
    func_80055A74(draw2, 0, 0xF8, 0x140, 0xE0);
    draw->r0 = 0;
    draw->g0 = 0;
    draw->b0 = 0;
    draw2->r0 = 0;
    draw2->g0 = 0;
    draw2->b0 = 0;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    D_8007F364 = 0;
    p = (int *)func_80037ECC(D_80010944, 0);
    func_8004F9BC((char *)p + p[arg0 + 1], 0, 0x1FF, 0x200, 0);
    func_80037EEC(p);
    func_80052DD8(1);
}

void func_8004C2D4(void) {
    func_80052E70(0);
    func_80013B04();
    D_8007F364 = (D_8007F364 + 1) & 1;
    func_80053294(&D_8007FC30[D_8007F364], 0x50);
    func_8004F90C(&D_8007F5B4[D_8007F364][D_8007F5C4], 0, 0, 0, 0, func_80055BB4(0, 0x1FF), 0x100, 0x100);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[0], &D_8007F5B4[D_8007F364][D_8007F5C4]);
    D_8007F5C4++;
    func_80055D54(&D_8007F5D0[D_8007F364][D_8007F5B8], 0, 0, func_80055B74(1, 0, 0x200, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[0], &D_8007F5D0[D_8007F364][D_8007F5B8]);
    D_8007F5B8++;
    func_8004F90C(&D_8007F5B4[D_8007F364][D_8007F5C4], 0x100, 0, 0, 0, func_80055BB4(0, 0x1FF), 0x40, 0x100);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[0], &D_8007F5B4[D_8007F364][D_8007F5C4]);
    D_8007F5C4++;
    func_80055D54(&D_8007F5D0[D_8007F364][D_8007F5B8], 0, 0, func_80055B74(1, 0, 0x280, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[0], &D_8007F5D0[D_8007F364][D_8007F5B8]);
    D_8007F5B8++;
}

void func_8004C5B0(unsigned short *dst, short w, short h, int pal) {
    short i;
    short j;
    unsigned short attr;

    if ((w < 2) | (h < 2)) {
        return;
    }
    attr = pal << 8;
    *dst++ = attr | 0xC0;
    for (i = 0; i != w - 2; i++) {
        *dst++ = attr | 0xC1;
    }
    *dst = attr | 0xC2;
    dst = dst - w + 17;
    for (j = 0; j != h - 2; j++) {
        *dst = attr | 0xC6;
        dst += w - 1;
        *dst = attr | 0xC7;
        dst = dst - w + 17;
    }
    *dst++ = attr | 0xC3;
    for (i = 0; i != w - 2; i++) {
        *dst++ = attr | 0xC4;
    }
    *dst = attr | 0xC5;
}

void func_8004C6D8(short *src, short *dst) {
loop:
    if (*src != 0) {
        *dst++ = *src++;
        goto loop;
    }
}

void func_8004C6FC(void) {
    D_8007F59A = -1;
    D_8007F5A6 = -1;
    D_800B75B0[0] = 0x40;
    D_8007F5D6 = 0;
    D_8007F5D4 = 0;
    D_8007F5B0 = 0;
    D_8007F5A0 = 0;
    D_8007F5DC = 0;
    D_8007F5AE = 0;
    D_8007F5A4 = 0;
    D_8007F5BE = 0;
    D_8007F5A2 = 0;
    D_800B75B0[1] = 0x40;
    D_800B75B0[2] = 0x40;
    D_800B75B0[3] = 0x40;
    D_800B75B0[4] = 0x40;
    D_800B75B0[5] = 0x40;
    D_800B75B0[6] = 0x40;
    D_800B75B0[7] = 0x40;
    D_800B75B0[8] = 0;
}

void func_8004C760(void) {
    func_8004D2FC(1, 0);
}

void func_8004C784(short arg0) {
    switch (arg0) {
    case 0:
        func_8004D2FC(0, 0);
        break;
    case 1:
        func_8004D2FC(4, 0);
        break;
    case 2:
        func_8004D2FC(5, 0);
        break;
    case 3:
        func_8004D2FC(6, 0);
        break;
    }
}

int func_8004C7F8(void) {
    D_8007F5A6 = 0;
    D_8007F5B2 = 8;
    func_8004C8F4();
    for (;;) {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
        if (D_8007F320 & 0x40) {
            func_8004C958(8);
            return -1;
        }
    }
}

int func_8004C874(void) {
    D_8007F5A6 = 0x15;
    D_8007F5B2 = 8;
    func_8004C8F4();
    for (;;) {
        func_8004C034();
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            func_8004C958(8);
            return 0;
        }
        if (D_8007F320 & 0x40) {
            func_8004C958(8);
            return -1;
        }
    }
}

void func_8004C8F4(void) {
    int done = 0;
    do {
        func_8004C034();
        if (D_8007F5B2 != 0) {
            D_8007F5B2--;
        } else {
            done = 1;
        }
        func_8004B54C();
    } while (done != 1);
}

void func_8004C958(short arg0) {
    int done = 0;
    do {
        func_8004C034();
        if (D_8007F5B2 != arg0) {
            D_8007F5B2++;
        } else {
            done = 1;
        }
        func_8004B54C();
    } while (done != 1);
}

void func_8004C9CC(void) {
    D_8007F5A6 = 1;
    D_8007F5B2 = 6;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(6);
}

void func_8004CA28(void) {
    D_8007F5A6 = 0xF;
    D_8007F5B2 = 6;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(6);
}

void func_8004CA84(void) {
    D_8007F5A6 = 2;
    D_8007F5B2 = 7;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(7);
}

void func_8004CAE0(void) {
    D_8007F5A6 = 0x10;
    D_8007F5B2 = 7;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(7);
}

void func_8004CB3C(void) {
    D_8007F5A6 = 0x13;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(8);
}

void func_8004CB98(void) {
    D_8007F5A6 = 0x14;
    D_8007F5B2 = 8;
    func_8004C8F4();
    do {
        func_8004C034();
        func_8004B54C();
    } while (!(D_8007F320 & 0xC0));
    func_8004C958(8);
}
