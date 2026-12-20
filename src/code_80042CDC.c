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
extern unsigned char D_8006B778[];
extern unsigned char D_8006B788[];
extern unsigned char D_8006B794[];
extern unsigned char D_8006B7A4[];
extern unsigned char D_8006B7B4[];
extern unsigned char D_8006B7C4[];
extern unsigned char D_8006B7D4[];
extern unsigned char D_8006B7E4[];
extern unsigned char D_8006B7F0[];
extern unsigned char D_8006B800[];
extern unsigned char D_8006B810[];
extern unsigned char D_8006B820[];
extern unsigned char D_8006B864[];
extern unsigned char D_8006B878[];
extern unsigned char D_8006B884[];
extern unsigned char D_8006B890[];
extern unsigned char D_8006B89C[];
extern unsigned char D_8006B8A8[];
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
    short v[3];
    short unk8;
    short unkA;
} MenuSub;
typedef struct {
    short unk0;
    MenuSub sub;
    unsigned char padC[0xA00];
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
    short x, y, z;
} SVEC3; /* passed by value in an 8-byte arg slot */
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
    unsigned char b2;
    unsigned char pad3[3];
    unsigned char b6, b7;
    signed char b8, b9, b10;
    unsigned char padB[9];
    unsigned char b14, b15, b16;
    unsigned char b17;
    unsigned char pad18[0x10];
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

short func_80022B44(short x, short y, short z);
void func_80043074(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, QUAD4 *p);

void func_80042CDC(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, SVEC3 n, SVEC3 l, int unused, QUAD4 *p) {
    SVEC3 v;
    SVEC3 w;
    int cx, cy, cz;
    short len;
    int nx, ny, nz;
    int col;
    int r;

    v.x = 180;
    v.y = -100;
    v.z = -150;
    cx = (a.x + b.x + c.x + d.x) / 4;
    cy = (a.y + d.y) / 2;
    cz = (a.z + b.z + c.z + d.z) / 4;
    w.x = v.x - cx;
    w.y = v.y - cy;
    w.z = cz - v.z;
    len = func_80022B44(w.x, w.y, w.z);
    nx = (w.x << 10) / len;
    ny = (w.y << 10) / len;
    nz = (w.z << 10) / len;
    if (n.z > 0) {
        n.z = -n.z;
        n.y = -n.y;
        n.x = -n.x;
    }
    r = (nx * n.x + ny * n.y + nz * n.z) / 1024;
    cx = -r;
    if (cx > 0x400) {
        cx = 0x400;
    }
    if (cx < 0) {
        cx = 0;
    }
    col = cx * 100 / 1024 * l.x / 256 + l.x * 100 / 256;
    p->r0 = col;
    p->g0 = col;
    p->b0 = col;
    r = r * (n.z << 1) / 1024 - nz;
    if (0x400 - l.y < r) {
        len = l.z * (r - (0x400 - l.y)) / l.y;
    } else {
        len = 0;
    }
    p->clut = func_80055BB4(0x300, (short)len + 0x1E0);
    func_80043074(a, b, c, d, p);
}

/* only the div macro differs: after the expanded div's mflo, ASPSX adds a
 * nop when the next insn reads the mflo result (mflo v0; nop; addiu v0..);
 * tools/maspsx.py does not */
void func_80043074(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, QUAD4 *p) {
    p->x0 = a.x * 100 / a.z + 0xA0;
    p->y0 = a.y * 100 / a.z + 0x80;
    p->x1 = b.x * 100 / b.z + 0xA0;
    p->y1 = b.y * 100 / b.z + 0x80;
    p->x2 = c.x * 100 / c.z + 0xA0;
    p->y2 = c.y * 100 / c.z + 0x80;
    p->x3 = d.x * 100 / d.z + 0xA0;
    p->y3 = d.y * 100 / d.z + 0x80;
}

#ifdef NON_MATCHING
short D_8007F2E4;

/* 17 aligned diffs: regalloc only. Target pad a2, idx a3 (here a3/a1); in block 2
 * the srl result lands in a0 (arg) and b9 in v1, here v1/a2. */
void func_80043344(int arg) {
    unsigned int pad = arg & 0xFFFF;
    short m;
    short idx;
    StageInfo *info;
    m = -1;
    idx = D_8007F588;
    if (((pad >> 12) & 1) & (D_800B7370[(idx - 1) & 0xFF] != -1)) {
        func_8003AD78(0x15);
        D_8007F2E4 = 0x801F;
        D_8007F56C = D_800B7370[D_8007F588];
        D_800B7370[D_8007F588] = m;
        D_8007F588 = (D_8007F588 - 1) & 0xFF;
        if (D_8007F56C == D_800696D8[D_800B7370[D_8007F588]].b9) {
            D_8007F2E4 = 0x841F;
        }
        if (D_8007F56C == D_800696D8[D_800B7370[D_8007F588]].b8) {
            D_8007F2E4 |= 0x100;
        }
        if (D_8007F56C == D_800696D8[D_800B7370[D_8007F588]].b10) {
            D_8007F2E4 |= 0x200;
        }
        D_800B7570[D_8007F594[1].sub.unk8] = m;
        D_800B7570[D_8007F594[2].sub.unk8] = m;
        D_800B7570[D_8007F594[3].sub.unk8] = m;
        D_800B7570[D_8007F594[4].sub.unk8] = m;
        D_8007F594[4].unk0 = D_8007F594[0].unk0;
        D_8007F594[4].sub = D_8007F594[0].sub;
        D_8007F594[4].unkA0C = D_8007F594[0].unkA0C;
        D_8007F58A = D_800B7370[D_8007F588];
        return;
    }
    arg <<= 16;
    info = &D_800696D8[D_800B7370[idx]];
    arg = (arg < 0) & (info->b9 != -1);
    if (arg) {
        if (info->b9 != -2 && (info->b17 & 2)) {
            func_8003AD78(0x15);
            D_8007F588 = (D_8007F588 + 1) & 0xFF;
            D_800B7370[D_8007F588] = D_800696D8[D_800B7370[(D_8007F588 - 1) & 0xFF]].b9;
            D_800B7570[D_8007F594[2].sub.unk8] = m;
            D_800B7570[D_8007F594[3].sub.unk8] = m;
            D_800B7570[D_8007F594[4].sub.unk8] = m;
            D_8007F594[4].unk0 = D_8007F594[0].unk0;
            D_8007F594[4].sub = D_8007F594[0].sub;
            D_8007F594[4].unkA0C = D_8007F594[0].unkA0C;
            D_8007F594[0].unk0 = D_8007F594[1].unk0;
            D_8007F594[0].sub = D_8007F594[1].sub;
            D_8007F594[0].unkA0C = D_8007F594[1].unkA0C;
            D_8007F2E4 = 0x401F;
            D_8007F58A = D_800B7370[D_8007F588];
        }
        return;
    }
    if (((pad >> 14) & 1) & (info->b8 != -1)) {
        if (info->b8 != -2 && (info->b17 & 1)) {
            func_8003AD78(0x15);
            D_8007F588 = (D_8007F588 + 1) & 0xFF;
            D_800B7370[D_8007F588] = D_800696D8[D_800B7370[(D_8007F588 - 1) & 0xFF]].b8;
            D_800B7570[D_8007F594[1].sub.unk8] = m;
            D_800B7570[D_8007F594[3].sub.unk8] = m;
            D_800B7570[D_8007F594[4].sub.unk8] = m;
            D_8007F594[4].unk0 = D_8007F594[0].unk0;
            D_8007F594[4].sub = D_8007F594[0].sub;
            D_8007F594[4].unkA0C = D_8007F594[0].unkA0C;
            D_8007F594[0].unk0 = D_8007F594[2].unk0;
            D_8007F594[0].sub = D_8007F594[2].sub;
            D_8007F594[0].unkA0C = D_8007F594[2].unkA0C;
            D_8007F2E4 = 0x101F;
            D_8007F58A = D_800B7370[D_8007F588];
        }
        return;
    }
    if (((pad >> 13) & 1) & (info->b10 != -1)) {
        if (info->b10 != -2 && (info->b17 & 4)) {
            func_8003AD78(0x15);
            D_8007F588 = (D_8007F588 + 1) & 0xFF;
            D_800B7370[D_8007F588] = D_800696D8[D_800B7370[(D_8007F588 - 1) & 0xFF]].b10;
            D_800B7570[D_8007F594[2].sub.unk8] = m;
            D_800B7570[D_8007F594[1].sub.unk8] = m;
            D_800B7570[D_8007F594[4].sub.unk8] = m;
            D_8007F594[4].unk0 = D_8007F594[0].unk0;
            D_8007F594[4].sub = D_8007F594[0].sub;
            D_8007F594[4].unkA0C = D_8007F594[0].unkA0C;
            D_8007F594[0].unk0 = D_8007F594[3].unk0;
            D_8007F594[0].sub = D_8007F594[3].sub;
            D_8007F594[0].unkA0C = D_8007F594[3].unkA0C;
            D_8007F2E4 = 0x201F;
            D_8007F58A = D_800B7370[D_8007F588];
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80043344);
#endif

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
        D_8007F594[i].sub.v[0] = b.v[i][0];
        D_8007F594[i].sub.v[1] = b.v[i][1];
        D_8007F594[i].sub.v[2] = b.v[i][2];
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

void func_80044710(unsigned char *dst, unsigned char *src) {
    short i;
    short j;
    short k;

    for (i = 0; i != 0x30; i++, dst += 0x38) {
        for (j = 0; j != 3; j++) {
            for (k = 7; k != -1; k--) {
                if ((*src >> k) & 1) {
                    *dst = 0xF9;
                }
                dst++;
            }
            src++;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/code_80042CDC", D_80010944);

typedef struct {
    short unk0;
    short unk2;
    short unk4;
    short unk6;
    unsigned char unk8[8];
} Unk800B5190; /* 0x10 */
Unk800B5190 *func_8003D72C(short i);

#ifdef NON_MATCHING
/* 59 diffs, all register assignment: target has -1 const in s4 and sel in s5,
 * &D_800696D8 in s6 and res in s7; here the two pairs are swapped (global-alloc
 * priority near-ties: sel 3210 vs -1 3175, res 1904 vs addr 1857). */
DR_MODE **D_8007F5D0;
SPRT **D_8007F5B4;
void (*D_8007F5D8)(void);
short D_8007F5A6;
short D_8007F59C;
short D_8007F5C8;
short D_8007F5CE;
short D_8007F5CA;
short D_8007F5C6;
short D_8007F5BC;
extern unsigned short D_8006B76C[];
extern unsigned char D_8006B768[];
extern unsigned char D_800B75A0[];
void func_8004C6FC(void);
void func_80052DD8(int);
void func_8004C784(short);
void func_80052E70(int);
short func_80045488(short flag, short mode);
short func_80045CBC(short flag);
short func_80046960(short flag);
short func_80047160(short flag);
int func_8004CE98();
int func_8004CF18(void);
short func_8003CF88(short slot);
void func_8004CB98(void);
void func_8004CAE0(void);
short *func_8003EAD8(short);
short func_8004C7F8();
int func_80047EFC(short arg);
int func_8004D0A0(void);
int func_8004CFC0(short a0);
void func_8004D120(void);
void func_8004C760(void);
short func_8004C874();
int func_8004D600(short a0);
void func_8004D6FC(void);
int func_8004D17C(void);
int func_8004D1FC(void);
int func_80048044(void);
int func_8004D27C(void);
int func_80048160(void);

short func_80044794(short mode, void (*cb)(void)) {
    DR_MODE dm[2][8];
    DR_MODE *dmp[2];
    SPRT sp[2][178];
    SPRT *spp[2];
    short r;
    short k;
    short state;
    short sel;
    short res;
    short sub;
    short sub2;
    short sub3;
    short i;

    sel = 0;
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    D_8007F5D0 = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    r = 0;
    D_8007F5B4 = spp;
    res = 0;
    func_8004C6FC();
    state = 0;
    D_8007F5CC = 0;
    func_80052DD8(1);
    k = 0;
    D_8007F5D8 = cb;
    for (;;) {
    top:
        switch (mode) {
        case 0:
            if (k == 0) {
                state = func_80045488(0, 0);
            } else {
                D_8007F598 = 0;
                state = func_80045488(1, 0);
            }
            if (state >= 0) {
                state = D_8006B76C[state];
            }
            break;
        case 1:
            switch (k) {
            case 0:
                state = func_80045488(0, 1);
                break;
            case 1:
                state = func_80045488(1, 1);
                break;
            case 2:
                state = func_80045488(2, 1);
                break;
            case -1:
                func_8004C784(1);
                func_8004C034();
                func_80052E70(0);
                return -1;
            }
            switch (state) {
            case 1:
                state = 2;
                break;
            case 2:
                state = 4;
                break;
            case 3:
                state = 3;
                break;
            case 4:
                state = 5;
                break;
            }
            break;
        case 2:
            switch (k) {
            case 0:
                state = func_80045488(0, 2);
                break;
            case 1:
                state = func_80045488(1, 2);
                break;
            case 2:
                state = func_80045488(2, 2);
                break;
            case -1:
                func_8004C784(2);
                func_8004C034();
                func_80052E70(0);
                return -1;
            }
            if (state == 1) {
                state = 5;
            }
            break;
        case 3:
            switch (k) {
            case 0:
                state = func_80045488(0, 3);
                break;
            case 2:
                state = func_80045488(2, 3);
                break;
            case -1:
                func_8004C784(3);
                func_8004C034();
                func_80052E70(0);
                return 2;
            case -2:
                func_8004C784(3);
                func_8004C034();
                func_80052E70(0);
                return 3;
            }
            switch (state) {
            case -1:
                func_8004C784(mode);
                func_8004C034();
                func_80052E70(0);
                return -1;
            case 0:
                func_8004C784(mode);
                func_8004C034();
                func_80052E70(0);
                return 0;
            case 1:
                func_8004C784(mode);
                func_8004C034();
                func_80052E70(0);
                return 1;
            case 2:
                state = 6;
                break;
            case 3:
                state = 7;
                break;
            case 4:
                func_8004C784(mode);
                func_8004C034();
                func_80052E70(0);
                return 4;
            }
            break;
        }
        k = 0;
        switch (state) {
        case -1:
            func_8004C784(mode);
            func_8004C034();
            func_80052E70(0);
            return 0;
        case 0:
            func_8004C784(mode);
            func_8004C034();
            func_80052E70(0);
            return 0;
        case 1:
            sub = 0;
            D_8007F5AE = 0;
            D_8007F5A4 = 0;
            for (;;) {
                switch (sub) {
                case 0:
                    sel = func_80045CBC(0);
                    break;
                case 1:
                    func_8004C760();
                    func_8004C034();
                    func_80052E70(0);
                    return 1;
                case 2:
                    sel = func_80045CBC(2);
                    break;
                }
                if (sel == -1 || sel == 0) {
                    D_8007F5A8 = k = 1;
                    goto top;
                }
                D_8007F59C = sel - 2;
                if ((short)func_8004CE98(0) == -1) {
                    sub = 2;
                    continue;
                }
                if ((short)func_8004CF18() == -1) {
                    D_8007F5A6 = -1;
                    sub = 2;
                    continue;
                }
                switch (func_8003CF88(D_8007F59C)) {
                case 0:
                    D_8007F5C8 = D_8007F59C;
                    sub = 1;
                    break;
                case 4:
                    func_8004CB98();
                    sub = 2;
                    break;
                default:
                    func_8004CAE0();
                    sub = 2;
                    break;
                }
            }
        case 2:
            sub3 = 0;
            D_8007F5A0 = 0;
            D_8007F5DC = 0;
            for (;;) {
            i = sub3;
            if (i == 0) {
                r = func_80046960(0);
            }
            if (i == 1) {
                D_8007F598 = 2;
                D_8007F5AA = 0;
                r = func_80046960(1);
            }
            if (r == -1) {
                D_8007F5A8 = 2;
                k = 1;
                goto top;
            }
            if (r == 0) {
                D_8007F5A8 = 2;
                k = 1;
                goto top;
            }
            sub2 = 0;
            D_8007F5CE = D_8007F5A0 + D_8007F5DC - 1;
            loop2c:
                D_8007F5BA = 0;
                if (sub2 == -2) {
                    continue;
                }
                if (sub2 == 0) {
                    for (i = 0; i != 8; i++) {
                        D_800B75B0[i] = 0x40;
                    }
                    D_800B75B0[8] = 0;
                    for (i = 0;; i++) {
                        unsigned char ch;
                        if ((ch = D_8006B768[i]) == 0) {
                            break;
                        }
                        D_800B75B0[i] = ch;
                    }
                    if (D_800696D8[*func_8003EAD8(D_8007F5CE)].num >= 10) {
                        D_800B75B0[i] = D_800696D8[*func_8003EAD8(D_8007F5CE)].num / 10 + 0x10;
                        D_800B75B0[i + 1] = D_800696D8[*func_8003EAD8(D_8007F5CE)].num % 10 + 0x10;
                    } else {
                        D_800B75B0[i] = D_800696D8[*func_8003EAD8(D_8007F5CE)].num + 0x10;
                    }
                    D_8007F5CA = func_8003EAD8(D_8007F5CE)[3];
                    D_8007F5C6 = func_8003EAD8(D_8007F5CE)[2];
                    D_8007F5BC = D_800696D8[*func_8003EAD8(D_8007F5CE)].b2;
                    D_8007F598 = 2;
                    D_8007F5AA = 0;
                    res = func_80047160(0);
                }
                if (sub2 == 1) {
                    D_8007F598 = 3;
                    D_8007F5AA = 0;
                    res = func_80047160(2);
                }
                if (res == -1) {
                    D_8007F5A8 = 3;
                    sub3 = 1;
                    continue;
                }
                if (res == 0) {
                    i = func_8004C7F8(0);
                    if (i == 0) {
                        if ((short)func_80047EFC(D_8007F5CE) == 0) {
                            D_8007F5A6 = -1;
                            sub2 = -2;
                            sub3 = 1;
                        } else {
                            D_8007F5A6 = -1;
                            sub2 = 1;
                        }
                    }
                    if (i == -1) {
                        D_8007F5A6 = -1;
                        sub2 = 1;
                    }
                }
                goto loop2c;
            }
        case 3:
            sub = 0;
            D_8007F5AE = 0;
            D_8007F5A4 = 0;
            for (;;) {
                switch (sub) {
                case 0:
                    sel = func_80045CBC(0);
                    break;
                case 1:
                    func_8004C760();
                    func_8004C034();
                    func_80052E70(0);
                    return 1;
                case 2:
                    sel = func_80045CBC(2);
                    break;
                }
                if (sel == -1 || sel == 0) {
                    D_8007F5A8 = k = 1;
                    goto top;
                }
                D_8007F59C = sel - 2;
                if ((short)func_8004D0A0() == -1) {
                    sub = 2;
                    continue;
                }
                if ((short)func_8004CFC0(D_8007F59C) == -1) {
                    D_8007F5A6 = -1;
                    sub = 2;
                    continue;
                }
                func_8004D120();
                sub = 2;
            }
        case 4:
            sub = 0;
            D_8007F5AE = 0;
            D_8007F5A4 = 0;
            for (;;) {
                switch (sub) {
                case 0:
                    sel = func_80045CBC(0);
                    break;
                case 2:
                    sel = func_80045CBC(2);
                    break;
                case 3:
                    D_8007F598 = 1;
                    D_8007F5AA = 0;
                    sel = func_80045CBC(1);
                    break;
                case 1:
                    func_8004C760();
                    func_8004C034();
                    func_80052E70(0);
                    return 1;
                }
                if (sel == -1 || sel == 0) {
                    D_8007F5A8 = k = 1;
                    goto top;
                }
                D_8007F59C = sel - 2;
                sub2 = 0;
                for (;;) {
                    Unk800B5190 *p;
                    D_8007F5BA = 0;
                    if (sub2 == -2) {
                        break;
                    }
                    if (sub2 == 0) {
                        p = func_8003D72C(D_8007F59C);
                        for (i = 0; i != 8; i++) {
                            D_800B75B0[i] = p->unk8[i];
                        }
                        D_800B75B0[8] = 0;
                        for (i = 0; i < 9; i++) {
                            D_800B75A0[i] = D_800B75B0[i];
                        }
                        D_800B75B0[6] = 0x40;
                        D_800B75B0[7] = 0x40;
                        D_8007F5CA = p->unk6;
                        D_8007F5C6 = p->unk4;
                        D_8007F5BC = D_800696D8[p->unk0].b2;
                        D_8007F598 = 2;
                        D_8007F5AA = 0;
                        res = func_80047160(0);
                    }
                    if (sub2 == 1) {
                        D_8007F598 = 3;
                        D_8007F5AA = 0;
                        res = func_80047160(2);
                    }
                    if (res == -1) {
                        D_8007F5A8 = sub = 3;
                        break;
                    }
                    if (res == 0) {
                        i = func_8004C874(0);
                        if (i == 0) {
                            if (func_8004D600(D_8007F59C) == 0) {
                                func_8004D6FC();
                                sub2 = -2;
                                D_8007F5A6 = -1;
                                D_8007F5A8 = sub = 3;
                            } else {
                                D_8007F5A6 = -1;
                                sub2 = 1;
                            }
                        }
                        if (i == -1) {
                            D_8007F5A6 = -1;
                            sub2 = 1;
                        }
                    }
                }
            }
        case 5:
            if ((short)func_8004D17C() == -1) {
                k = 2;
            } else {
                k = -1;
            }
            break;
        case 6:
            if ((short)func_8004D1FC() != 0 || (short)func_80048044() != 0) {
                k = 2;
            } else {
                k = -1;
            }
            break;
        case 7:
            if ((short)func_8004D27C() != 0 || (short)func_80048160() != 0) {
                k = 2;
            } else {
                k = -2;
            }
            break;
        }
    }
}
#else
INCLUDE_RODATA("asm/nonmatchings/code_80042CDC", jtbl_80010954);

INCLUDE_RODATA("asm/nonmatchings/code_80042CDC", jtbl_8001096C);

INCLUDE_ASM("asm/nonmatchings/code_80042CDC", func_80044794);
#endif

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

void func_8004563C(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    func_8004C5B0(&buf[1][0], 16, 7, 1);
    func_8004C6D8(D_8006B778, &buf[1][1]);
    func_8004C6D8(D_8006B788, &buf[2][2]);
    func_8004C6D8(D_8006B794, &buf[3][2]);
    func_8004C6D8(D_8006B7A4, &buf[4][2]);
    func_8004C6D8(D_8006B7B4, &buf[5][2]);
    func_8004C6D8(D_8006B7C4, &buf[6][2]);
    if (D_8007F5A2 & 8) {
        buf[D_8007F5B0 + 2][1] = 0x1CA;
    }
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

void func_800457E8(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    func_8004C5B0(&buf[1][0], 16, 7, 1);
    func_8004C6D8(D_8006B7D4, &buf[1][1]);
    func_8004C6D8(D_8006B7E4, &buf[2][2]);
    func_8004C6D8(D_8006B7F0, &buf[3][2]);
    func_8004C6D8(D_8006B800, &buf[4][2]);
    func_8004C6D8(D_8006B810, &buf[5][2]);
    func_8004C6D8(D_8006B820, &buf[6][2]);
    if (D_8007F5A2 & 8) {
        buf[D_8007F5B0 + 2][1] = 0x1CA;
    }
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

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
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

void func_80045B10(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    func_8004C5B0(&buf[1][0], 16, 7, 1);
    func_8004C6D8(D_8006B864, &buf[1][1]);
    func_8004C6D8(D_8006B878, &buf[2][2]);
    func_8004C6D8(D_8006B884, &buf[3][2]);
    func_8004C6D8(D_8006B890, &buf[4][2]);
    func_8004C6D8(D_8006B89C, &buf[5][2]);
    func_8004C6D8(D_8006B8A8, &buf[6][2]);
    if (D_8007F5A2 & 8) {
        buf[D_8007F5B0 + 2][1] = 0x1CA;
    }
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

short func_80045CBC(short flag) {
    short cur;
    short r;
    short prev;
    int s;
    short chg;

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
        chg = cur ^ prev;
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

short func_8003D7A0(void);
extern unsigned char D_8006B8B8[];
extern unsigned char D_8006B8D0[];
extern unsigned char D_8006B8E8[];
extern unsigned char D_8006B8F4[];
extern unsigned char D_8006B900[];
extern unsigned char D_8006B910[];
extern unsigned char D_8006B928[];

void func_80045FB8(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short *row;
    short *p;
    Unk800B5190 *r;
    short v;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = 0;
        }
    }
    func_8004C5B0(&buf[0][0], 16, 8, 1);
    for (i = 0; i != 5; i++) {
        row = buf[i + 2];
        p = &row[2];
        switch (D_8007F5A4 + i) {
        case 0:
            func_8004C6D8(D_8006B8E8, p);
            break;
        case 1:
            func_8004C6D8(D_8006B8F4, p);
            if (D_8007F5CC == 0) {
                func_8004C6D8(D_8006B900, &row[9]);
            } else {
                func_8004C6D8(D_8006B910, &row[9]);
            }
            break;
        default:
            if (D_8007F5A4 + i >= func_8003D720() + 2) {
                func_8004C6D8(D_8006B928, p);
                break;
            }
            r = func_8003D72C(D_8007F5A4 + i - 2);
            for (j = 0; j != 8; j++) {
                if (r->unk8[j] == 0) {
                    break;
                }
                p[j] = r->unk8[j] | 0x100;
            }
            if (D_8007F5CC == 0) {
                p[11] = (D_800696D8[r->unk0].num % 10 + 0x10) | 0x500;
                if (D_800696D8[r->unk0].num >= 10) {
                    p[10] = (D_800696D8[r->unk0].num / 10 + 0x10) | 0x500;
                }
            } else {
                p[11] = (r->unk6 % 10 + 0x10) | 0x500;
                if (r->unk6 >= 10) {
                    p[10] = (r->unk6 / 10 + 0x10) | 0x500;
                }
            }
            if (r->unk4 == 0) {
                p[12] = (D_800696D8[r->unk0].b2 + 0xD0) | 0x100;
            }
            if (r->unk4 == 1) {
                p[12] = (D_800696D8[r->unk0].b2 + 0xD0) | 0x200;
            }
            if (r->unk4 == 2) {
                p[12] = (D_800696D8[r->unk0].b2 + 0xD0) | 0x300;
            }
            break;
        }
    }
    func_8004C6D8(D_8006B8B8, &buf[0][1]);
    func_8004C6D8(D_8006B8D0, &buf[1][2]);
    v = func_8003D7A0();
    if (v >= 0) {
        buf[1][13] = (v % 10 + 0x10) | 0x500;
        if (v >= 10) {
            buf[1][12] = (v / 10 + 0x10) | 0x500;
        }
    } else {
        buf[1][13] = 0x550;
        buf[1][12] = 0x550;
    }
    if (D_8007F5A2 & 8) {
        buf[D_8007F5AE + 2][1] = 0x1CA;
    }
    if (D_8007F5A4 > 0) {
        buf[1][1] = 0x1C8;
    }
    if (D_8007F5A4 + 5 < func_8003D720() + 2) {
        buf[7][1] = 0x1C9;
    }
    for (i = 0; i != 8 - n; i++) {
        for (j = 0; j != 16; j++) {
            *dst++ = buf[i][j];
        }
    }
}

short D_8007F59C;
extern unsigned char D_8006B934[][14];

void func_80046500(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    Unk800B5190 *p;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = D_8006B934[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    p = func_8003D72C(D_8007F59C);
    for (i = 0; i != 8; i++) {
        buf[3][i + 2] = p->unk8[i] | 0x100;
    }
    if (D_8007F5CC == 0) {
        buf[3][13] = (D_800696D8[p->unk0].num % 10 + 0x10) | 0x500;
        if (D_800696D8[p->unk0].num >= 10) {
            buf[3][12] = (D_800696D8[p->unk0].num / 10 + 0x10) | 0x500;
        }
    } else {
        buf[3][13] = (p->unk6 % 10 + 0x10) | 0x500;
        if (p->unk6 >= 10) {
            buf[3][12] = (p->unk6 / 10 + 0x10) | 0x500;
        }
    }
    if (p->unk4 == 0) {
        buf[3][14] = (D_800696D8[p->unk0].b2 + 0xD0) | 0x100;
    }
    if (p->unk4 == 1) {
        buf[3][14] = (D_800696D8[p->unk0].b2 + 0xD0) | 0x200;
    }
    if (p->unk4 == 2) {
        buf[3][14] = (D_800696D8[p->unk0].b2 + 0xD0) | 0x300;
    }
    func_8004C5B0(&buf[2][n], (8 - n) * 2, 5, 5);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 32;
    for (i = 2; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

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

short func_8004D548(void);
Unk800B5190 *func_8004D520(short i);
extern unsigned char D_8006B950[];
extern unsigned char D_8006B958[];
extern unsigned char D_8006B968[];
extern unsigned char D_8006B980[];
extern unsigned char D_8006B998[];
extern unsigned char D_8006B9A4[];

void func_80046B94(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short v;
    short r;
    short *p;
    Unk800B5190 *e;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = 0;
        }
    }
    func_8004C5B0(&buf[0][0], 16, 8, 1);
    func_8004C6D8(D_8006B958, &buf[0][1]);
    func_8004C6D8(D_8006B968, &buf[1][2]);
    v = func_8004D548();
    r = v % 100;
    buf[1][13] = r % 10 + 0x510;
    if (v >= 10) {
        buf[1][12] = r / 10 + 0x510;
    }
    if (v >= 100) {
        buf[1][11] = v / 100 + 0x510;
    }
    if (D_8007F5A2 & 8) {
        buf[D_8007F5A0 + 2][1] = 0x1CA;
    }
    if (D_8007F5DC > 0) {
        buf[1][1] = 0x1C8;
    }
    if (D_8007F5DC + 5 < func_8004D5D8()) {
        buf[7][1] = 0x1C9;
    }
    for (i = 0; i != 5; i++) {
        p = &buf[i + 2][2];
        switch (func_8004D4A8(D_8007F5DC + i)) {
        case -3:
            func_8004C6D8(D_8006B980, p);
            break;
        case -2:
            func_8004C6D8(D_8006B998, p);
            break;
        case -1:
            func_8004C6D8(D_8006B9A4, p);
            break;
        default:
            e = func_8004D520(D_8007F5DC + i);
            func_8004C6D8(D_8006B950, p);
            if (D_800696D8[e->unk0].num >= 10) {
                p[3] = D_800696D8[e->unk0].num / 10 + 0x110;
                p[4] = D_800696D8[e->unk0].num % 10 + 0x110;
            } else {
                p[3] = D_800696D8[e->unk0].num + 0x110;
            }
            p[11] = e->unk6 % 100 % 10 + 0x510;
            if (e->unk6 >= 10) {
                p[10] = e->unk6 % 100 / 10 + 0x510;
            }
            if (e->unk6 >= 100) {
                p[9] = e->unk6 / 100 + 0x510;
            }
            if (e->unk4 == 0) {
                p[12] = (D_800696D8[e->unk0].b2 + 0xD0) | 0x100;
            }
            if (e->unk4 == 1) {
                p[12] = (D_800696D8[e->unk0].b2 + 0xD0) | 0x200;
            }
            if (e->unk4 == 2) {
                p[12] = (D_800696D8[e->unk0].b2 + 0xD0) | 0x300;
            }
            break;
        }
    }
    for (i = 0; i != 8 - n; i++) {
        for (j = 0; j != 16; j++) {
            *dst++ = buf[i][j];
        }
    }
}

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
