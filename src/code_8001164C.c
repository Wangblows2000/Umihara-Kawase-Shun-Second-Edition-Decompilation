#include "common.h"

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short D_8007F31C;           /* current display buffer index */
short D_8007F33A;           /* display enable flag */
unsigned int D_8007F35C;    /* pad state */
short D_8007F364;           /* current OT index */
short D_8007F340;
short D_8007F33E;
short D_8007F338;
u16 D_8007F3A8;
short D_8007F394;
/* D_8007F342/D_8007F354 are %gp_rel here but absolute from func_800141B0 on
 * (code_800141B0.c is a separate source file). */
u16 D_8007F342;
int D_8007F354;
int D_8007F320;
extern s16 D_80067194[][2];
extern char D_80010110[];
int *D_8007F234;
char *D_8007F3AC;
char *D_8007F3B0;
char *D_8007F390;
short D_8007F3A0;
short D_8007F3A2;
short D_8007F3A4;
short D_8007F3A6;
int *func_80037ECC(char *, int);
RECT *func_80038CC8(short);
void func_8005311C(RECT *, void *);
extern s16 D_80067784[];
extern s16 D_800677AC[];
short func_8001BF00(short, short);

void func_80013A54(short a);
extern short D_8007F2D0;
void func_8004C2D4();
void func_8001164C(void);

/* PsyQ libgpu primitives */
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
    u8 r0, g0, b0, code;
} P_TAG;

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
} POLY_FT4; /* 0x28 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} SPRT; /* 0x14 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
} LINE_F2; /* 0x10 */

typedef struct {
    u32 tag;
    u32 code[2];
} DR_MODE; /* 0xC */

/* Player object (instance: D_80081430) */
typedef struct {
    s16 unk0;
    s16 unk2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    s16 unk14;
    s16 unk16;
    s16 unk18;
    u16 pad1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    u16 pad22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    u16 pad32;
    int unk34;
    u8 pad38[0x4];
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    s16 unk4C;
    s16 unk4E;
    s16 unk50;
    s16 unk52;
    u16 pad54;
    s16 unk56;
    u8 pad58[0x4];
    s16 unk5C;
    u16 pad5E;
    s16 unk60;
    s16 unk62;
    s16 unk64;
    u16 pad66;
    s16 unk68;
    s16 unk6A;
    u16 unk6C;
    u8 pad6E[0x142];
    POLY_FT4 ft4a[2];     /* 0x1B0 */
    POLY_FT4 ft4b[2];     /* 0x200 */
    LINE_F2 lines[2][24]; /* 0x250 */
    DR_MODE dm[2];        /* 0x550 */
    SPRT spa[2];          /* 0x568 */
    SPRT spb[2];          /* 0x590 */
} Player;

extern Player D_80081430;
void func_80013DA0(Player *o);

void func_80055CD4(void *); /* SetPolyFT4 */
void func_80055D14(void *); /* SetSprt */
void func_80055C84(void *, int); /* SetSemiTrans */
void func_80055C54(void *, int); /* SetShadeTex */
u16 func_80055BB4(int, int); /* GetClut */
u16 func_80055B74(int, int, int, int); /* GetTPage */
void func_80055D54(DR_MODE *, int, int, int, RECT *); /* SetDrawMode */

/* VSync callback: flip display/draw buffers, kick OT, sample pad */
void func_8001164C(void)
{
    if (D_8007F33A) {
        func_800536A0(&D_8007FF68[D_8007F31C]);
        D_8007F31C = !D_8007F31C;
        func_800534D4(&D_8007FEB0[D_8007F31C]);
        func_80053464(&D_8007FC30[D_8007F364]);
    }
    D_8007F35C = func_8005A250(0);
    if (D_8007F35C & 0x10) {
        D_8007F35C |= 0x40;
    }
    if (D_8007F35C & 0x20) {
        D_8007F35C |= 0x80;
    }
    D_8007F35C &= ~0x30;
    func_8003B3A4();
}

#ifdef NON_MATCHING
/* main loop. Close (13 insns): (char)(ret >> 8) < 0 avoids CSE of (short)ret.
 * Left: target copies D_8007FC30 into ot (s3) only before the loop while the
 * OT calls use the s0 temp (a separate ot copy gives ot a preference for s0
 * and breaks regalloc), the first test reads v0 not s0, and the ret = v0
 * copies are scheduled after a0 = 0 in cases 1/2. */
void func_8001172C(void) {
    RECT r;
    short i;
    int ret;
    OTBUF *ot;

    func_800502E0();
    func_800503DC();
    func_800503C4();
    func_8005A204(0);
    func_80052AF4(0);
    func_80052C68(0);
    func_8002339C();
    func_800375AC();
    func_8003B4D4();
    func_8003EBF0();
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x140, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x140, 0xE0);
    D_8007F31C = 0;
    D_8007F364 = 0;
    ot = D_8007FC30;
    func_80053294(&ot[0], 0x50);
    func_80053294(&ot[1], 0x50);
    D_8007F2D0 = 0;
    D_8007F33A = 0;
    func_8005A564(func_8001164C);
    func_8003EEA4();
    i = 0;
    r.x = 0;
    r.y = 0;
    r.w = 0x400;
    r.h = 0x200;
    func_80052FF4(&r, 0, 0, 0);
    func_8005A2B4(0);
    func_80038250();
    func_8004D758();
    func_8003D4D8();
    func_8003A8D4();
    func_8003ABC8(-1);
    func_8003B2D0();
    for (;;) {
        func_80052DD8(0);
        func_80023790();
        ret = func_8003FFD0(0);
        if ((signed char)(ret >> 8) < 0) {
            func_80052DD8(0);
            ret = func_80011A44(i);
            if (++i >= 4) {
                i = 0;
            }
            if ((short)ret == 0) {
                func_8004DD3C();
            }
            continue;
        }
        func_80052DD8(0);
        switch ((short)ret) {
        case 0:
            func_80011A44(-1);
            break;
        case 1:
            do {
                func_80023790();
                func_80053294(&ot[0], 0x50);
                func_80053294(&ot[1], 0x50);
                func_8004C188((func_800237F4() & 0xFF) * 5 / 256);
                ret = func_80044794(0, func_8004C2D4);
                func_80052DD8(0);
                D_8007F33A = 1;
                func_8005A2B4(0);
                D_8007F33A = 0;
                if ((short)ret != 1) {
                    break;
                }
                func_80011A44(0x2000);
            } while (1);
            break;
        case 2:
            ret = 0;
            for (;;) {
                func_80023790();
                ret = func_8004184C((short)ret);
                func_80052DD8(0);
                if ((short)ret < 0) {
                    break;
                }
                func_80011A44((short)(ret + 0x1000));
                ret = 1;
            }
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_8001172C);
#endif

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", D_80010100);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", D_80010110);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", jtbl_80010120);

INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80011A44);

void func_8001367C(void) {
    RECT r;
    SPRT spr[2];
    DR_MODE dm[2];
    short i;
    short frame;
    short n;
    short v;
    int k;
    s16 (*tbl)[2];
    int *file;

    func_80052DD8(0);
    func_80023790();
    file = func_80037ECC(D_80010110, 0);
    for (i = 0; i < 3; i++) {
        r.x = D_80067194[i][0];
        r.y = D_80067194[i][1];
        r.w = 0x100;
        r.h = 0xE0;
        func_8005311C(&r, (char *)file + file[i] + 0x14);
    }
    func_80037EEC(file);
    func_80055B34(&D_8007FF68[0], 0, 0, 0x100, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x100, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x100, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x100, 0xE0);
    D_8007FEB0[1].isbg = 0;
    D_8007FEB0[0].isbg = 0;
    D_8007F364 = 0;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    func_8003B0D4(0);
    func_80052DD8(1);
    frame = 0;
    n = 0;
    D_8007F354 = -1;
    do {
        D_8007F33E = func_8005A2B4(1);
        func_80052E70(0);
        D_8007F33A = 1;
        v = func_8005A2B4(0);
        D_8007F33A = 0;
        D_8007F338 = v;
        D_8007F364 = (D_8007F364 == 0);
        func_80053294(&D_8007FC30[D_8007F364], 0x50);
        n++;
        D_8007F320 = D_8007F35C & ~D_8007F354;
        D_8007F354 = D_8007F35C;
        if (n >= 24) {
            n = 0;
        }
        k = n >> 3;
        func_80055D14(&spr[D_8007F364]);
        func_80055C84(&spr[D_8007F364], 1);
        (&spr[D_8007F364])->x0 = 0;
        tbl = D_80067194;
        (&spr[D_8007F364])->y0 = 0;
        (&spr[D_8007F364])->w = 0x100;
        (&spr[D_8007F364])->h = 0xE0;
        (&spr[D_8007F364])->u0 = 0;
        (&spr[D_8007F364])->v0 = 0;
        func_80055D54(&dm[D_8007F364], 0, 0, func_80055B74(2, 0, tbl[k][0], tbl[k][1]), 0);
        func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4E], &spr[D_8007F364]);
        func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4E], &dm[D_8007F364]);
        if (D_8007F320 & 0x800) {
            break;
        }
    } while (++frame < 600);
    func_80052E70(0);
    func_80052DD8(0);
    func_8003B0D4(-1);
}

/* debug printf stub (varargs: arg regs spilled to home area) */
void func_80013A34(char *fmt, ...) {
}

void func_80013A4C(void) {
}

void func_80013A54(short a) {
}

void func_80013A5C(void) {
}

void func_80013A64(void) {
}

void func_80013A6C(void) {
}

void func_80013A74(void) {
}

void func_80013A7C(void) {
    short r;

    func_80013A54(D_8007F340);
    D_8007F33E = func_8005A2B4(1);
    func_80052E70(0);
    D_8007F33A = 1;
    r = func_8005A2B4(0);
    D_8007F33A = 0;
    D_8007F338 = r;
    D_8007F364 = (D_8007F364 == 0);
    func_80053294(&D_8007FC30[D_8007F364], 0x50);
}

void func_80013AF8(void) {
    *(short *)-2 = 0;
    for (;;) {
    }
}

short func_80013B04(void) {
    short r;

    D_8007F33A = 1;
    r = func_8005A2B4(0);
    D_8007F33A = 0;
    return r;
}

void func_80013B34(void) {
    short r;

    func_80013A54(D_8007F340);
    D_8007F33E = func_8005A2B4(1);
    func_80052E70(0);
    D_8007F33A = 1;
    r = func_8005A2B4(0);
    D_8007F33A = 0;
    D_8007F338 = r;
    D_8007F364 = (D_8007F364 == 0);
    func_80053294(&D_8007FC30[D_8007F364], 0x50);
    func_80021830();
    func_800228E4();
    func_800179FC();
    func_80026D88();
    func_8003124C();
    func_80022810();
    func_8003631C();
    func_80039E00();
}

#ifdef NON_MATCHING
/* Close: only register allocation differs (switch temp/a1 copy swap a0<->v1). */
void func_80013BF0(Player *o, short a1, short a2) {
    switch (a1 & 0xFF) {
    case 0:
        if ((o->unk0 & 0x8000) && o->unk60 == 0 && o->unk5C == 0 && o->unk50 == 0) {
            if (a1 & 0x8000) {
                o->unkC = a2;
            } else {
                o->unkC = -a2;
            }
            o->unk10 = -0x400;
            o->unk60 = 0x3C;
            o->unk6C |= 0x80;
            if (o->unk62 == 0) {
                o->unk62 = 0x78;
                o->unk64 = 0;
                func_8003AD78(0xC);
            }
        } else {
            o->unk60 = 2;
        }
        break;
    case 1:
        if ((o->unk0 & 0x8000) && o->unk60 == 0 && o->unk5C == 0 && o->unk50 == 0) {
            if (a1 & 0x8000) {
                o->unkC = a2;
            } else {
                o->unkC = -a2;
            }
            o->unk10 = -0x400;
            o->unk60 = 0x3C;
            o->unk0 = (o->unk0 & 0xFFFE) | ((a1 & 0x8000) == 0);
            o->unk6C |= 0x80;
            if (o->unk62 == 0) {
                o->unk62 = 0x78;
                o->unk64 = 1;
                func_8003AD78(0xC);
            }
        } else {
            o->unk60 = 2;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8001164C", func_80013BF0);
#endif

void func_80013DA0(Player *o) {
    short i;
    short j;

    o->unk0 = -0x8000;
    o->unk4 = 0x8000;
    o->unk14 = 7;
    o->unk16 = 0xB;
    o->unk1C = -1;
    o->unk1E = -1;
    o->unk26 = -1;
    o->unk24 = -1;
    o->unk8 = 0;
    o->unk2 = 0;
    o->unk10 = 0;
    o->unkC = 0;
    o->unk48 = 0;
    o->unk44 = 0;
    o->unk18 = 0;
    o->unk20 = 0;
    o->unk28 = 0;
    o->unk2A = 0;
    o->unk4E = 0;
    o->unk4C = 0;
    o->unk2E = 0;
    o->unk2C = 0;
    o->unk30 = 0;
    o->unk3C = 0;
    o->unk40 = 0;
    o->unk34 = 0x1E0;
    o->unk5C = 0;
    o->unk50 = 0;
    o->unk52 = 0;
    o->unk56 = 0;
    o->unk60 = 0;
    o->unk62 = 0;
    o->unk64 = 0;
    o->unk68 = 0;
    o->unk6A = 0;
    for (i = 0; i < 2; i++) {
        func_80055CD4(&o->ft4b[i]);
        func_80055CD4(&o->ft4a[i]);
        func_80055C84(&o->ft4b[i], 1);
        func_80055C84(&o->ft4a[i], 1);
        func_80055C54(&o->ft4b[i], 0);
        func_80055C54(&o->ft4a[i], 0);
        o->ft4a[i].clut = o->ft4b[i].clut = func_80055BB4(D_8007F3A0, D_8007F3A2);
        o->ft4a[i].tpage = o->ft4b[i].tpage = func_80055B74(1, 0, 0x180, 0x100);
        func_80055D54(&o->dm[i], 0, 0, func_80055B74(0, 0, 0x180, 0x100), 0);
        func_80055D14(&o->spa[i]);
        func_80055D14(&o->spb[i]);
        func_80055C84(&o->spa[i], 1);
        func_80055C84(&o->spb[i], 1);
        func_80055C54(&o->spa[i], 0);
        func_80055C54(&o->spb[i], 0);
        o->spa[i].clut = o->spb[i].clut = func_80055BB4(D_8007F3A4, D_8007F3A6);
        for (j = 0; j < 24; j++) {
            ((P_TAG *)&o->lines[i][j])->len = 3;
            ((P_TAG *)&o->lines[i][j])->code = 0x40;
        }
    }
}

int func_80014048(Player *o, int a1) {
    int s10;
    int s4;
    int s8;
    int r;

    if (func_8001BF00((short)(o->unk4 >> 8), (short)(o->unk8 >> 8))) {
        return 0;
    }
    s10 = o->unk10;
    s4 = o->unk4;
    s8 = o->unk8;
    o->unk10 = 0x100;
    r = func_8001AD60(o);
    o->unk4 = s4;
    o->unk8 = s8;
    o->unk10 = s10;
    if (r & 1) {
        return 0;
    }
    if (!(r & 0x8000)) {
        if (D_8007F3A8 & 1) {
            o->unk8 = a1;
            return 0;
        }
        o->unk0 &= ~0x2002;
        if (o->unk62) {
            o->unk2A = 6;
            o->unk2C = 0;
            o->unk28 = 8;
            o->unk4E = 0;
            return -1;
        }
    } else {
        o->unk0 = (o->unk0 & ~0x2000) | 2;
    }
    o->unk2E = 0;
    o->unk10 = 0;
    o->unkC = 0;
    if (D_8007F3A8 & 8) {
        o->unkC = -0x100;
        o->unk0 |= 1;
    }
    if (D_8007F3A8 & 2) {
        o->unkC = 0x100;
        o->unk0 &= ~1;
    }
    o->unk2A = 6;
    o->unk2C = 0;
    o->unk28 = 8;
    o->unk4E = 0;
    return -1;
}
