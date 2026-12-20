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
/* NOTE: D_8007F342/D_8007F354 are %gp_rel in func_80011A44/func_8001367C but
 * absolute in func_800141B0.. => this TU is probably two source files
 * (split somewhere between func_80013B34 and func_800141B0). */
extern u16 D_8007F342;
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
    s16 unk38;
    s16 unk3A;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    s16 unk4C;
    s16 unk4E;
    s16 unk50;
    s16 unk52;
    s16 unk54;
    s16 unk56;
    s16 unk58;
    s16 unk5A;
    s16 unk5C;
    u16 pad5E;
    s16 unk60;
    s16 unk62;
    s16 unk64;
    u16 pad66;
    s16 unk68;
    s16 unk6A;
    s16 unk6C;
    u8 pad6E[0x8];
    s16 unk76;
    s16 unk78;
    u16 unk7A;
    u8 pad7C[0x4];
    u16 unk80;
    u8 pad82[0x1E];
    s16 unkA0;
    s16 unkA2;
    s16 unkA4;
    struct {
        s16 x, y;
        u8 pad[12];
    } unkA6[1];
    u8 padB6[0xA];
    u8 unkC0;
    u8 padC1[0xEF];
    POLY_FT4 ft4a[2];     /* 0x1B0 */
    POLY_FT4 ft4b[2];     /* 0x200 */
    LINE_F2 lines[2][24]; /* 0x250 */
    DR_MODE dm[2];        /* 0x550 */
    SPRT spa[2];          /* 0x568 */
    SPRT spb[2];          /* 0x590 */
} Player;

extern Player D_80081430;
void func_80013DA0(Player *o);

short D_8007F30C;
extern s16 D_800677D4[][6];
extern s16 D_800677EC[][6];
int func_8001AD60(Player *o);
void func_80027900(Player *o, int a1, int a2);
short func_8001BDDC(short x, short y);
void func_80026428(int x, int y, short z);

/* sprite sheet entry (after an 8-byte header) */
typedef struct {
    s16 x, y, w, h;
    int off;
} SprEnt;
extern s16 D_800671A0[];
extern s16 D_800673A0[];
extern s16 D_800675A0[][2];
extern short D_800A4070[];
extern short D_800A40F8[];
int func_80022D34();
void func_80019CF0(Player *o);
void func_80055BD4(void *ot, void *p); /* AddPrim */

void func_80055CD4(void *); /* SetPolyFT4 */
void func_80055D14(void *); /* SetSprt */
void func_80055C84(void *, int); /* SetSemiTrans */
void func_80055C54(void *, int); /* SetShadeTex */
u16 func_80055BB4(int, int); /* GetClut */
u16 func_80055B74(int, int, int, int); /* GetTPage */
void func_80055D54(DR_MODE *, int, int, int, RECT *); /* SetDrawMode */

/* VSync callback: flip display/draw buffers, kick OT, sample pad */

#ifdef NON_MATCHING
/* Close: only register allocation of i vs (short)i differs (a0<->a1). */
void func_800141B0(Player *o) {
    short t = o->unk5C;
    short i;

    if (t == 0x20) {
        func_8003AD78(0xE);
    }
    if (t == 0xB0) {
        func_8003AD78(0xF);
    }
    if (o->unk5C == 0xC0) {
        o->unk20 = 0xEE;
        D_8007F342 = (D_8007F342 & 0x7FFF) | 0x4000;
        return;
    }
    i = o->unk5C >> 3;
    if (i >= 0x13) {
        i = 0x12;
    }
    D_8007F394 = D_80067784[i];
    switch (D_8007F394) {
    case -1:
        D_8007F394 = (o->unk5C - 0x28) * 0xF0 / 32;
        break;
    case -2:
        D_8007F394 = 0xF0 - (o->unk5C - 0x80) * 0xF0 / 64;
        if (D_8007F394 < 0) {
            D_8007F394 = 0;
        }
        break;
    }
    if (i >= 3) {
        o->unk0 |= 1;
    }
    o->unk20 = i + 0xDB;
    o->unk6A = D_800677AC[i];
    o->unk5C++;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800141B0", func_800141B0);
#endif

void func_8001435C(Player *o) {
    int y = o->unk8;
    short x;
    short yy;
    short i;
    short j;
    int r;
    int k;

    switch (o->unk52) {
    default:
        if (--o->unk50 == 0) {
            goto dead;
        }
        if (o->unk0 & 2) {
            o->unkC = 0;
        }
        o->unk10 += 0x48;
        if (o->unk10 > 0x600) {
            o->unk10 = 0x600;
        }
        r = func_8001AD60(o);
        if (!(r & 1)) {
            if (r & 0x8000) {
                o->unk10 = 0x100;
                o->unk0 |= 2;
            } else {
                o->unk0 &= ~2;
            }
            if (r & 0x4000) {
                o->unk10 = 0;
            }
            if (r & 0x3000) {
                o->unkC = 0;
            }
            if ((o->unk8 >> 8) >= D_8007F30C + 0xE0) {
                o->unk8 = (D_8007F30C + 0xE0) << 8;
            }
            func_80027900(o, y, 2);
        }
        o->unk38 = (o->unk4 >> 8) - (o->unk0 & 1);
        o->unk3A = o->unk8 >> 8;
        k = 0;
        if (!(o->unk0 & 2)) {
            k = 1;
        }
        o->unk54 -= D_800677D4[k][o->unk56];
        if (o->unk54 < 0) {
            o->unk54 = 0x80;
            o->unk56++;
        }
        o->unk20 = D_800677EC[k][o->unk56];
        break;
    case 1:
        if (--o->unk50 == 0) {
        dead:
            o->unk52 = 0xFF;
            o->unk50 = 0x78;
            o->unk5A = 3;
            o->unk10 = -0x280;
            D_8007F342 &= 0x7FFF;
            func_80026428(o->unk4, o->unk8, 0);
            break;
        }
        x = o->unk4 >> 8;
        yy = o->unk8 >> 8;
        for (i = 0; i < 0x10; i++) {
            if (func_8001BDDC(x, yy - i)) {
                break;
            }
        }
        for (j = 0; j < 0x10; j++) {
            if (func_8001BDDC(x, yy + j)) {
                break;
            }
        }
        if (j > 0) {
            o->unk8 = (o->unk8 & ~0xFF) + ((j - 0x10) << 8);
        } else if (i > 0) {
            o->unk8 = (o->unk8 & ~0xFF) + ((-0x10 - i) << 8);
        }
        if (o->unk58 > i + j) {
            o->unk58 = i + j;
        }
        if (o->unk58 < 8) {
            o->unk50 = 1;
        }
        o->unk20 = 0xF5;
        break;
    case 2:
        D_8007F342 &= 0x7FFF;
        break;
    case 0xFF:
        if (--o->unk50 == 0) {
            o->unk50 = 1;
            o->unk0 &= 0x7FFF;
            break;
        }
        if (o->unk5A & 1) {
            o->unk10 += 0x20;
            if (o->unk10 >= 0xC0) {
                o->unk5A &= ~3;
            }
        } else {
            o->unk10 -= 8;
            if (o->unk10 < 0) {
                o->unk5A |= 1;
                o->unk0 ^= 1;
            }
        }
        if (o->unk0 & 1) {
            o->unkC = o->unk10 + 0x80;
        } else {
            o->unkC = -0x80 - o->unk10;
        }
        o->unk4 += o->unkC;
        o->unk8 += o->unk10;
        if (o->unk5A & 1) {
            i = 0;
        } else if (o->unk10 < 0x60) {
            i = 2;
        } else {
            i = 1;
        }
        if (!(o->unk0 & 1)) {
            i = 2 - i;
        }
        o->unk20 = i + 0xFD;
        break;
    }
}

INCLUDE_ASM("asm/nonmatchings/code_800141B0", func_80014864);

INCLUDE_ASM("asm/nonmatchings/code_800141B0", func_80016DD0);

void func_80017894(void) {
    RECT r;
    char *p;

    D_8007F394 = -1;
    if (D_8007F234 == NULL) {
        D_8007F234 = func_80037ECC("\\U3PLY.BIN;1", 0);
    }
    D_8007F3AC = (char *)D_8007F234 + D_8007F234[0];
    D_8007F3B0 = (char *)D_8007F234 + D_8007F234[1];
    D_8007F390 = (char *)D_8007F234 + D_8007F234[2];
    r = *func_80038CC8(((short *)D_8007F3AC)[1]);
    func_8005311C(&r, D_8007F3AC + ((int *)D_8007F3AC)[1]);
    D_8007F3A0 = r.x;
    D_8007F3A2 = r.y;
    r = *func_80038CC8(0x10);
    func_8005311C(&r, D_8007F390 + 0x14);
    D_8007F3A4 = r.x;
    D_8007F3A6 = r.y;
    p = D_8007F390 + (*(int *)(D_8007F390 + 8) / 2 * 2 + 8);
    r.x = 0x1A0;
    r.y = 0x130;
    r.w = *(short *)(p + 8);
    r.h = *(short *)(p + 0xA);
    func_8005311C(&r, p + 0xC);
    func_80013DA0(&D_80081430);
}

INCLUDE_ASM("asm/nonmatchings/code_800141B0", func_800179FC);
