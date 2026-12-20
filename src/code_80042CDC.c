#include "common.h"

short D_8007F364;
short D_8007F56C;
short D_8007F578;
short D_8007F580;
short D_8007F588;
short D_8007F58A;
extern short D_800B7370[0x100];
extern short D_800B7570[5];

void func_80041E4C();
void func_800439A4(short id);
void func_80043DE0(short x, short y, unsigned short *str);
void func_80043FE8();
void func_8004C5B0(unsigned short *dst, short w, short h, int pal);
void func_8004C6D8();
extern unsigned char D_8006B834[];
extern unsigned char D_8006B844[];
extern unsigned char D_8006B850[];
short D_8007F5A2;
short D_8007F5B0;

typedef struct {
    short v[5][3];
} MenuPos;
extern const MenuPos D_800108FC;
extern const char D_8001091C[];

typedef struct {
    short unk0;
    short unk2[3];
    unsigned char pad8[0xA04];
    short unkA0C;
    short padA0E;
} MenuEntry; /* 0xA10 */
MenuEntry *D_8007F594;

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */
SPRT **D_8007F574;
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE; /* 0xC */
DR_MODE **D_8007F58C;
typedef struct {
    short x, y, z, pad;
} SVEC4;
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
} QUAD4; /* POLY_FT4 */
unsigned short func_80055BB4(int, int);
unsigned short func_80055B74(int, int, int, int);
void func_80055D54(DR_MODE *, int, int, int, RECT *);
short D_8007F31E;
extern char D_8007F2F8[];
void func_8004F90C(SPRT *p, short x, short y, int u, int v, short clut, int w, int h);
void func_80013A34(char *fmt, ...);
unsigned int D_8007F320;
short D_8007F598;
short D_8007F5A8;
short D_8007F5AA;
void func_8004D3D4();
short D_8007F59A;
short D_8007F5A0;
short D_8007F5DC;
short func_8004D5D8(void);
short D_8007F5A4;
typedef struct {
    short num;
    unsigned char pad2[4];
    unsigned char b6, b7;
    unsigned char pad8[0xC];
    unsigned char b14, b15, b16;
    unsigned char pad17[0x11];
} StageInfo; /* 0x28 */
extern StageInfo D_800696D8[];
extern unsigned short D_8006B6C8[];
extern unsigned short D_8006B6D4[];
extern unsigned short D_8006B6E0[];
extern unsigned short D_8006B6F0[];
extern unsigned short D_8006B6F4[];
short D_8007F308;
short D_8007F5AE;
short D_8007F5CC;
short D_8007F59E;
short D_8007F5BA;
short D_8007F5BE;
short D_8007F5C0;
short D_8007F5C2;
extern unsigned char D_800B75B0[];
extern unsigned char D_8006B6F8[][14];
short func_8003D768(void);
short func_8003C590(void);
short func_8003D720(void);
void func_8004CBF4(void);
void func_8004CC50(void);
void func_8004CCAC(void);
void func_8004CE3C(void);
short func_8004D4A8(short);
void func_8004D2FC();
void func_8004C034();
void func_8004B54C();
void func_8003AD78();
char *D_8007F568;
unsigned char *D_8007F57C;
char *D_8007F584;
int *func_80037ECC(const char *name, int dest);
void func_80037EEC(void *p);
void *func_80023164(void *file, int idx);
void func_8004F9BC();
void *func_80050794(void *, int, int);

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80042CDC);

#ifdef NON_MATCHING
/* only the div macro differs: after the expanded div's mflo, ASPSX adds a
 * nop when the next insn reads the mflo result (mflo v0; nop; addiu v0..);
 * tools/maspsx.py does not */
void func_80043074(SVEC4 a, SVEC4 b, SVEC4 c, SVEC4 d, QUAD4 *p) {
    p->x0 = a.x * 100 / a.z + 0xA0;
    p->y0 = a.y * 100 / a.z + 0x80;
    p->x1 = b.x * 100 / b.z + 0xA0;
    p->y1 = b.y * 100 / b.z + 0x80;
    p->x2 = c.x * 100 / c.z + 0xA0;
    p->y2 = c.y * 100 / c.z + 0x80;
    p->x3 = d.x * 100 / d.z + 0xA0;
    p->y3 = d.y * 100 / d.z + 0x80;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80043074);
#endif

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80043344);

void func_800439A4(short id) {
    unsigned short buf[4];
    short t;

    func_80043DE0(0xA5, 0x28, D_8006B6C8);
    if (D_800696D8[id].num < 10) {
        buf[0] = D_800696D8[id].num + 0x2510;
        buf[1] = 0;
        func_80043DE0(0xFF, 0x28, buf);
    } else {
        buf[0] = D_800696D8[id].num / 10 + 0x1510;
        buf[1] = D_800696D8[id].num % 10 + 0x1510;
        buf[2] = 0;
        func_80043DE0(0xFA, 0x28, buf);
    }
    func_80043DE0(0xA5, 0x50, D_8006B6D4);
    buf[0] = D_800696D8[id].b6 / 10 + 0x1110;
    buf[1] = D_800696D8[id].b6 % 10 + 0x1110;
    buf[2] = 0;
    func_80043DE0(0xC3, 0x64, buf);
    func_80043DE0(0xDB, 0x64, D_8006B6F0);
    buf[0] = D_800696D8[id].b7 / 10 + 0x1110;
    buf[1] = D_800696D8[id].b7 % 10 + 0x1110;
    buf[2] = 0;
    func_80043DE0(0xE7, 0x64, buf);
    func_80043DE0(0xA5, 0x7F, D_8006B6E0);
    buf[0] = D_800696D8[id].b14 / 10 + 0x1110;
    buf[1] = D_800696D8[id].b14 % 10 + 0x1110;
    buf[2] = 0;
    func_80043DE0(0xC3, 0x93, buf);
    func_80043DE0(0xDB, 0x93, D_8006B6F0);
    buf[0] = D_800696D8[id].b15 / 10 + 0x1110;
    buf[1] = D_800696D8[id].b15 % 10 + 0x1110;
    buf[2] = 0;
    func_80043DE0(0xE7, 0x93, buf);
    func_80043DE0(0xFF, 0x93, D_8006B6F4);
    t = D_800696D8[id].b16 * 100 / 60;
    buf[0] = t / 10 + 0x1110;
    buf[1] = t % 10 + 0x1110;
    buf[2] = 0;
    func_80043DE0(0x10B, 0x93, buf);
    func_80055D54(&D_8007F58C[D_8007F364][D_8007F578], 0, 0, D_8007F308, 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[3], &D_8007F58C[D_8007F364][D_8007F578]);
    D_8007F578++;
}

void func_80043DE0(short x, short y, unsigned short *str) {
    int w, h, v;
    int c;
    int u, vv;

    w = h = v = 0;
    while (*(short *)str != 0) {
        if (D_8007F580 < 0x100) {
            switch ((*str >> 12) & 7) {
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
                v = 0xC0;
                break;
            }
            c = *(unsigned char *)str;
            u = w * (c % 16);
            vv = v + h * (c / 16);
            func_8004F90C(&D_8007F574[D_8007F364][D_8007F580], x, y - h,
                          u & 0xFE, vv & 0xFF,
                          D_8007F31E + ((*str >> 8) & 0xF), w, h);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[3], &D_8007F574[D_8007F364][D_8007F580]);
            D_8007F580++;
        } else {
            func_80013A34(D_8007F2F8);
        }
        str++;
        x += w;
    }
}

void func_80043FE8(void) {
    func_8004F90C(&D_8007F574[D_8007F364][D_8007F580], 0, 0, 0, 0,
                  func_80055BB4(0, 0x1FF), 0xFF, 0xE0);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_8007F574[D_8007F364][D_8007F580]);
    D_8007F580++;
    func_80055D54(&D_8007F58C[D_8007F364][D_8007F578], 0, 0, func_80055B74(1, 0, 0x200, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_8007F58C[D_8007F364][D_8007F578]);
    D_8007F578++;
    func_8004F90C(&D_8007F574[D_8007F364][D_8007F580], 0xFF, 0, 0, 0,
                  func_80055BB4(0, 0x1FF), 0x40, 0xE0);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_8007F574[D_8007F364][D_8007F580]);
    D_8007F580++;
    func_80055D54(&D_8007F58C[D_8007F364][D_8007F578], 0, 0, func_80055B74(1, 0, 0x280, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_8007F58C[D_8007F364][D_8007F578]);
    D_8007F578++;
}

void func_80044294(void) {
    short a[5][5];
    MenuPos b;
    short i;

    func_80050794(a, 0, sizeof(a));
    b = D_800108FC;
    for (i = 0; i != 5; i++) {
        D_8007F594[i].unk0 = a[i][0];
        D_8007F594[i].unk2[0] = b.v[i][0];
        D_8007F594[i].unk2[1] = b.v[i][1];
        D_8007F594[i].unk2[2] = b.v[i][2];
        D_8007F594[i].unkA0C = 0;
    }
    for (i = 0; i != 5; i++) {
        D_800B7570[i] = -1;
    }
}

void func_80044404(void) {
    RECT rect;
    unsigned short buf[0x100];
    int *file;
    unsigned short *src;
    short c;
    int i;
    int j;
    int r, g, b;
    char *p;

    file = func_80037ECC(D_8001091C, 0);
    func_8004F9BC((char *)file + file[0], 0, 0x1FF, 0x200, 0);
    D_8007F568 = (char *)file + file[1];
    D_8007F568 = func_80023164(D_8007F568, 0);
    D_8007F57C = (unsigned char *)file + file[2];
    p = func_80023164(D_8007F57C, 0);
    D_8007F584 = p;
    D_8007F57C = p + 0x220;
    src = (unsigned short *)(p + 0x14);
    func_80037EEC(file);
    for (j = 0; j != 0x20; j++) {
        for (i = 0; i != 0x100; i++) {
            c = src[i];
            if (c) {
                r = c & 0x1F;
                g = (c >> 5) & 0x1F;
                b = (c >> 10) & 0x1F;
                r = (0x1F - r) * (0x1F - j) / 0x1F;
                r = 0x1F - r;
                g = (0x1F - g) * (0x1F - j) / 0x1F;
                g = 0x1F - g;
                g <<= 5;
                b = (0x1F - b) * (0x1F - j) / 0x1F;
                b = 0x1F - b;
                b <<= 10;
                buf[i] = r + g + b + (c & 0x8000);
            } else {
                buf[i] = 0;
            }
        }
        rect.x = 0x300;
        rect.y = j + 0x1E0;
        rect.w = 0x100;
        rect.h = 1;
        func_8005311C(&rect, buf);
        func_80052E70(0);
    }
}

void func_80044608(void) {
    D_8007F580 = 0;
    D_8007F578 = 0;
    func_80052E70(0);
    func_80013B04();
    D_8007F364 = (D_8007F364 + 1) & 1;
    func_80053294(&D_8007FC30[D_8007F364], 0x50);
    func_80043FE8();
    func_80041E4C(D_800B7370[D_8007F588]);
    func_800439A4(D_8007F58A);
}

void func_8004469C(void) {
    short i;

    D_8007F588 = 0;
    D_800B7370[0] = 0;
    D_8007F58A = 0;
    D_8007F56C = 0;
    for (i = 1; i != 0x100; i++) {
        D_800B7370[i] = -1;
    }
}

void func_800446F0(short i) {
    D_800B7570[i] = -1;
}

#ifdef NON_MATCHING
/* 6 insns: v0/v1 swap between the outer loop counter and the 0x30 limit */
void func_80044710(unsigned char *dst, unsigned char *src) {
    short i;
    short j;
    short k;

    for (i = 0; i != 0x30; i++) {
        for (j = 0; j != 3; j++) {
            for (k = 7; k != -1; k--) {
                if ((*src >> k) & 1) {
                    *dst = 0xF9;
                }
                dst++;
            }
            src++;
        }
        dst += 0x38;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80044710);
#endif

INCLUDE_RODATA("asm/nonmatchings/code_80042CDC", D_80010944);

INCLUDE_RODATA("asm/nonmatchings/code_80042CDC", jtbl_80010954);

INCLUDE_RODATA("asm/nonmatchings/code_80042CDC", jtbl_8001096C);

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80044794);

short func_80045488(short flag, short mode) {
    short max;

    max = 0;
    switch (mode) {
    case 0:
        D_8007F598 = 0;
        max = 4;
        if (flag == 0) {
            func_8004D3D4(0, 0);
        }
        break;
    case 1:
        max = 4;
        D_8007F598 = 4;
        if (flag == 0) {
            func_8004D3D4(4, 0);
        }
        break;
    case 2:
        D_8007F598 = 5;
        max = 1;
        if (flag == 0) {
            func_8004D3D4(5, 0);
        }
        break;
    case 3:
        D_8007F598 = 6;
        max = 4;
        if (flag == 0) {
            func_8004D3D4(6, 0);
        }
        break;
    }
    if (flag == 1) {
        func_8004D2FC(D_8007F5A8, 1);
    }
    D_8007F5AA = 0;
    do {
        func_8004C034();
        if (((D_8007F320 >> 12) & 1) & (D_8007F5B0 != 0)) {
            func_8003AD78(0x15);
            D_8007F5B0--;
        }
        if (((D_8007F320 >> 14) & 1) & (D_8007F5B0 < max)) {
            func_8003AD78(0x15);
            D_8007F5B0++;
        }
        func_8004B54C();
        if (D_8007F320 & 0x80) {
            func_8003AD78(0x14);
            return D_8007F5B0;
        }
    } while (!(D_8007F320 & 0x40));
    return -1;
}

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_8004563C);

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_800457E8);

#ifdef NON_MATCHING
/* 6 insns: a1/a2 swapped (outer counter vs row offset) in the copy loop */
void func_80045994(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    func_8004C5B0(&buf[2][0], 16, 4, 1);
    func_8004C6D8(D_8006B834, &buf[2][1]);
    func_8004C6D8(D_8006B844, &buf[3][2]);
    func_8004C6D8(D_8006B850, &buf[4][2]);
    if (D_8007F5A2 & 8) {
        buf[D_8007F5B0 + 3][1] = 0x1CA;
    }
    for (i = 0; i != y - n; i++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[i][x];
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80045994);
#endif

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80045B10);

#ifdef NON_MATCHING
/* 1 insn: operands of the xor are swapped (xor v1,s2,v0 vs xor v1,v0,s2) */
short func_80045CBC(short flag) {
    int cur;
    short r;
    short prev;
    int s;
    int chg;

    if (flag == 0) {
        func_8004D3D4(1, 1);
        D_8007F59A = -1;
    }
    if (flag == 1) {
        func_8004D2FC(D_8007F5A8, 1);
    }
    prev = func_8003D768() == 1;
    D_8007F598 = 1;
    D_8007F5AA = 0;
    for (;;) {
        r = func_8003C590();
        cur = r != 1;
        chg = prev ^ cur;
        prev = cur;
        if (chg) {
            switch (r) {
            case 1:
                func_8004CBF4();
                break;
            case 2:
                func_8004CC50();
                break;
            case 3:
                func_8004CCAC();
                break;
            case 4:
                func_8004CE3C();
                break;
            }
        }
        func_8004C034();
        D_8007F598 = 1;
        D_8007F5AA = 0;
        func_8004B54C();
        if (D_8007F320 & 0x1000) {
            do {
                if (D_8007F5AE != 0) {
                    func_8003AD78(0x15);
                    D_8007F5AE--;
                    break;
                }
                if (D_8007F5A4 != 0) {
                    func_8003AD78(0x15);
                    D_8007F5A4--;
                }
            } while (0);
        }
        if (D_8007F320 & 0x4000) {
            do {
                if ((D_8007F5AE < 4) & (D_8007F5AE < func_8003D720() + 1)) {
                    func_8003AD78(0x15);
                    D_8007F5AE++;
                    break;
                }
                if ((D_8007F5AE == 4) & (D_8007F5A4 + D_8007F5AE < func_8003D720() + 1)) {
                    func_8003AD78(0x15);
                    D_8007F5A4++;
                }
            } while (0);
        }
        if (D_8007F320 & 0x80) {
            s = D_8007F5AE + D_8007F5A4;
            if (s != 1) {
                if (s < func_8003D720() + 2) {
                    func_8003AD78(0x14);
                    return D_8007F5AE + D_8007F5A4;
                }
            } else {
                func_8003AD78(0x15);
                D_8007F5CC = (D_8007F5CC + 1) & 1;
            }
        }
        if (D_8007F320 & 0x40) {
            return -1;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80045CBC);
#endif

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80045FB8);

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80046500);

short func_80046960(short flag) {
    short a;
    short b;

    if (flag == 0) {
        func_8004D3D4(2, 1);
        D_8007F59A = -1;
    }
    if (flag == 1) {
        func_8004D2FC(D_8007F5A8, 1);
    }
    for (;;) {
        func_8004C034();
        if (D_8007F320 & 0x1000) {
            do {
                if (D_8007F5A0 != 0) {
                    func_8003AD78(0x15);
                    D_8007F5A0--;
                    break;
                }
                if (D_8007F5DC != 0) {
                    func_8003AD78(0x15);
                    D_8007F5DC--;
                }
            } while (0);
        }
        if (D_8007F320 & 0x4000) {
            do {
                if ((D_8007F5A0 < 4) & (D_8007F5A0 < func_8004D5D8() - 1)) {
                    func_8003AD78(0x15);
                    D_8007F5A0++;
                    break;
                }
                if ((D_8007F5A0 == 4) & (D_8007F5DC + D_8007F5A0 < func_8004D5D8() - 1)) {
                    func_8003AD78(0x15);
                    D_8007F5DC++;
                }
            } while (0);
        }
        D_8007F598 = 2;
        D_8007F5AA = 0;
        func_8004B54C();
        a = func_8004D4A8(D_8007F5A0 + D_8007F5DC);
        b = func_8004D4A8(D_8007F5A0 + D_8007F5DC);
        if (((D_8007F320 >> 7) & 1) & (a != -1) & (b != -2)) {
            func_8003AD78(0x14);
            return D_8007F5A0 + D_8007F5DC;
        }
        if (D_8007F320 & 0x40) {
            return -1;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80046B94);

short func_80047160(short flag) {
    D_8007F5BE = 0;
    D_8007F5C0 = 13;
    D_8007F5C2 = 0;
    D_8007F59E = 0;
    if (flag == 0) {
        func_8004D3D4(3, 1);
        D_8007F59A = -1;
    }
    if (flag == 1) {
        func_8004D2FC(D_8007F5A8, 1);
    }
    do {
        func_8004C034();
        if (D_8007F320 & 0x80) {
            if ((D_8007F5C2 == 0) & (D_8007F59E == 0) & (D_8007F5C0 >= 11 && D_8007F5C0 <= 13)) {
                if (D_8007F5C0 == 13) {
                    func_8003AD78(0x14);
                    D_8007F5BA = 1;
                    return 0;
                }
                if ((D_8007F5C0 == 11) & (D_8007F5BE != 0)) {
                    func_8003AD78(0x14);
                    D_8007F5BE--;
                }
                if ((D_8007F5C0 == 12) & (D_8007F5BE < 5)) {
                    func_8003AD78(0x14);
                    D_8007F5BE++;
                }
            } else {
                D_800B75B0[D_8007F5BE] = D_8006B6F8[D_8007F59E + D_8007F5C2][D_8007F5C0];
                func_8003AD78(0x14);
                if (D_8007F5BE < 5) {
                    D_8007F5BE++;
                }
            }
        }
        if (D_8007F320 & 0x1000) {
            do {
                if (D_8007F5C2 != 0) {
                    func_8003AD78(0x15);
                    D_8007F5C2--;
                    break;
                }
                if (D_8007F59E != 0) {
                    func_8003AD78(0x15);
                    D_8007F59E--;
                }
            } while (0);
        }
        if (D_8007F320 & 0x4000) {
            do {
                if (D_8007F5C2 < 4) {
                    func_8003AD78(0x15);
                    D_8007F5C2++;
                    break;
                }
                if ((D_8007F5C2 == 4) & (D_8007F59E < 3)) {
                    func_8003AD78(0x15);
                    D_8007F59E++;
                }
            } while (0);
        }
        if (D_8007F320 & 0x2000) {
            func_8003AD78(0x15);
            if (D_8007F5C0 < 13) {
                D_8007F5C0++;
            } else {
                D_8007F5C0 = 0;
            }
        }
        if (D_8007F320 & 0x8000) {
            func_8003AD78(0x15);
            if (D_8007F5C0 != 0) {
                D_8007F5C0--;
            } else {
                D_8007F5C0 = 13;
            }
        }
        D_8007F598 = 3;
        D_8007F5AA = 0;
        func_8004B54C();
    } while (!(D_8007F320 & 0x40));
    return -1;
}
