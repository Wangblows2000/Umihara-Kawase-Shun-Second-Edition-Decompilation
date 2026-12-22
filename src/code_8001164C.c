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
short D_8007F342;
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
void *func_80037ECC(char *name, void *dest);
RECT *func_80038CC8(short);
int func_8005311C(RECT *, void *);
extern s16 D_80067784[];
extern s16 D_800677AC[];
short func_8001BF00(short, short);

void func_80013A54(short a);
extern short D_8007F2D0;
void func_8004C2D4();
void func_8001164C(void);
void func_8001367C(void);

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
    u16 pad54;
    s16 unk56;
    u8 pad58[0x4];
    s16 unk5C;
    s16 unk5E;
    s16 unk60;
    s16 unk62;
    s16 unk64;
    u16 pad66;
    s16 unk68;
    s16 unk6A;
    u16 unk6C;
    u8 pad6E[0x13A];
    int unk1A8;
    s16 unk1AC;
    u16 pad1AE;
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

/* main loop. The attract loop is an inner for(;;) left with break: its
 * NOTE_INSN_LOOP_END stops cse-follow-jumps into the switch block, so the
 * switch keeps ret (s0) and the first test reads v0. `(short)ret == 0` is
 * folded to a zero-extend compare (andi); `(ret << 16) == 0` gives sll 16.
 * Found: `unsigned short ret` fixes the ret = v0 copy order in cases 1/2
 * (an int ret is copied before a0 = 0); `ot = D_8007FC30` just before the
 * loop with the first OT calls on D_8007FC30 gives the s0 base + s3 copy. */
void func_8001172C(void) {
    RECT r;
    short i;
    unsigned short ret;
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
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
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
    ot = D_8007FC30;
    for (;;) {
        for (;;) {
            func_80052DD8(0);
            func_80023790();
            ret = func_8003FFD0(0);
            if ((short)ret >= 0) {
                break;
            }
            func_80052DD8(0);
            ret = func_80011A44(i);
            if (++i >= 4) {
                i = 0;
            }
            if ((ret << 16) == 0) {
                func_8004DD3C();
            }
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

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", D_80010100);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", D_80010110);

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} TILE; /* 0x10 */

typedef struct {
    s16 unk0;
    u8 unk2;
    u8 unk3;
    u8 pad4[2];
    u8 unk6;
    u8 unk7;
    s8 unk8[0xC];
    u8 unk14;
    u8 unk15;
    u8 unk16;
    u8 unk17;
    u8 pad18[8];
    s16 unk20[3];
    s16 unk26;
} StageDef; /* 0x28 */

extern StageDef D_800696D8[];
short D_8007F368;
short D_8007F330;
short D_8007F314;
short D_8007F36C;
short D_8007F370[2];
short D_8007F36E;
short D_8007F350;
short D_8007F362;
short D_8007F36A;
short D_8007F360;
short D_8007F366;
short D_8007F33C;
char *D_8007F380;
char D_8007F22C[8];
RECT D_8007F378;
int D_8007F32C;
int D_8007F334;
short D_8007F30A;
short D_8007F30C;
extern short D_8007F3D4;
extern short D_8007F3D6;
extern u16 D_80067164[];
extern u16 D_80067188[];
extern char D_80010100[];
void *func_80023740(char *, void *);
RECT *func_8003880C(short, short, short);
short func_80023580(short, short);
void func_8003A83C(u16 *, short, short);
void func_8003E464(u16);
u16 func_8003EC28(void);
void func_80013B34(void);

#define setRGB0(p, _r0, _g0, _b0) (p)->r0 = _r0, (p)->g0 = _g0, (p)->b0 = _b0
#define setXY0(p, _x0, _y0) (p)->x0 = _x0, (p)->y0 = _y0
#define setWH(p, _w, _h) (p)->w = _w, (p)->h = _h
#define setUV0(p, _u0, _v0) (p)->u0 = _u0, (p)->v0 = _v0

/* Stage loop. mode < 0 starts at stage 0, 0x1000 | n starts at stage n; the other
 * modes (0, 0x2000, 0x3000) set up through func_8003EDBC. Returns -1 on an early exit.
 * The repeated tails (the exit code in each menu case, the tile/dm calls in each
 * draw branch) are separate copies in the source: cross-jumping merges them only
 * after loop.c has counted them, which decides the invariants it hoists.
 * i is a loop counter and also holds table fields (unk26, unk3, unk0, the next stage from
 * unk8), the upload row and the fade level. The target keeps all of them in $s3, so the
 * sharing of one variable is inferred from that. */
int func_80011A44(short mode) {
    u8 buf[0x8000];
    short i;
    short x;
    short y;
    short cx;
    short cy;
    short n;
    short tx;
    short k;
    short v;
    char *file;
    int pad;
    short d;
    short s368;
    short s330;
    short h;

    D_8007F342 = 0;
    D_8007F380 = 0;
    if (mode < 0) {
        D_8007F368 = 0;
        D_8007F330 = 0;
        func_8003E274();
    } else {
        switch (mode & 0xF000) {
        case 0x1000:
            D_8007F342 |= 0x800;
            D_8007F368 = mode & 0xFF;
            D_8007F330 = 0;
            func_8003E274();
            break;
        case 0:
            D_8007F342 |= 0x2000;
            func_8003EDBC(mode);
            break;
        case 0x2000:
            D_8007F342 |= 0x1000;
            func_8003EDBC(mode);
            break;
        case 0x3000:
            D_8007F342 |= 0x100;
            func_8003EDBC(mode);
            break;
        }
    }
    if (!(D_8007F342 & 0x100)) {
        D_80081430.unk1AC = 8;
        D_80081430.unk1A8 = 0;
        D_8007F314 = -1;
        D_8007F36C = 0;
        D_8007F370[0] = 0;
        D_8007F36E = 0;
    }
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x140, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x140, 0xE0);
    D_8007F31C = 0;
    func_800536A0(&D_8007FF68[0]);
    func_800534D4(&D_8007FEB0[0]);
    D_8007F364 = 0;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    func_800392E0();
    func_80021124();
    for (;;) {
        if (!(D_8007F342 & 0x3900)) {
            i = D_800696D8[D_8007F368].unk26;
            if (i != 0 && (!(i & 0x8000) || !(D_8007F330 & 2))) {
                s368 = D_8007F368;
                s330 = D_8007F330;
                func_80011A44((i & 0xFF) | 0x3000);
                func_80052DD8(0);
                D_8007F368 = s368;
                D_8007F342 = 0;
                D_8007F330 = s330;
            }
        }
        if (D_8007F314 != D_800696D8[D_8007F368].unk3) {
            func_8003B40C();
        }
        func_80039160(D_800696D8[D_8007F368].unk2);
        D_8007F350 = 0;
        D_8007F342 = (D_8007F342 & 0x3900) | 0x8000;
        func_800237DC();
        D_8007F362 = D_800696D8[D_8007F368].unk6;
        D_8007F366 = D_800696D8[D_8007F368].unk7;
        D_8007F36A = 0;
        D_8007F360 = 0;
        D_8007F340 = 1;
        func_800212B0(D_800696D8[D_8007F368].unk2);
        D_8007F22C[3] = D_8007F368;
        file = func_80023740(D_8007F22C, 0);
        func_8001A700(buf, file);
        func_80021590(file);
        func_80023690(file);
        func_80039210();
        func_80039204();
        func_80017894();
        func_8001A6B8();
        func_80026AD4();
        func_8002FE30();
        func_8002FBDC();
        func_8001AA38();
        func_80023850();
        func_80030158();
        if (!(D_8007F342 & 0x3900)) {
            for (i = 0; i < 2; i++) {
                if (D_800696D8[D_8007F368].unk8[i] == -2) {
                    break;
                }
            }
            if (i < 2) {
                RECT r;
                u32 line[24];

                if (D_8007F380) {
                    func_80023690(D_8007F380);
                }
                D_8007F380 = func_80023740(D_80010100, 0);
                D_8007F378 = *func_80038CC8(0x10);
                func_8005311C(&D_8007F378, D_8007F380 + 0x14);
                D_8007F370[1] = func_80055BB4(D_8007F378.x, D_8007F378.y);
                D_8007F378 = *func_8003880C(0xC0, 0xF0, 0);
                r = D_8007F378;
                r.h = 1;
                for (i = 0; i < 24; i++) {
                    line[i] = -1;
                }
                for (i = 0; i < 240; i++) {
                    r.y = D_8007F378.y + i;
                    func_8005311C(&r, line);
                }
                func_80052E70(0);
            }
        }
        func_800392A4();
        func_80039800();
        func_80013A4C();
        func_80023790();
        D_8007F354 = 0;
        D_8007F320 = 0;
        func_80030EE8();
        func_800184F4();
        func_8001A6DC();
        func_800254D0();
        func_8002FD04();
        if (D_8007F342 & 0x3100) {
            func_8003DF18(mode);
        } else {
            func_8003DF18(-1);
        }
        D_8007F33C = 0;
        i = D_800696D8[D_8007F368].unk3;
        if (D_8007F314 != i) {
            D_8007F314 = i;
            func_8003ABC8(i);
        }
        func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
        func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
        func_80055A74(&D_8007FEB0[0], 0, 8, 0x140, 0xE0);
        func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x140, 0xE0);
        if (D_8007F342 & 0x100) {
            D_8007FEB0[1].isbg = 1;
            D_8007FEB0[0].isbg = 1;
            setRGB0(&D_8007FEB0[0], 0, 0, 0);
            setRGB0(&D_8007FEB0[1], 0, 0, 0);
        } else {
            D_8007FEB0[1].isbg = 0;
            D_8007FEB0[0].isbg = 0;
        }
        D_8007F31C = 0;
        func_800536A0(&D_8007FF68[0]);
        func_800534D4(&D_8007FEB0[0]);
        D_8007F364 = 0;
        func_80053294(&D_8007FC30[0], 0x50);
        func_80053294(&D_8007FC30[1], 0x50);
        func_80052DD8(1);
        {
            s16 text[8];

            cx = D_8007F3D4;
            cy = D_8007F3D6;
            x = D_80081430.unk38 - 0xA0;
            if (x > D_8007F30A - 0x140) {
                x = D_8007F30A - 0x140;
            }
            if (x < 0) {
                x = 0;
            }
            y = D_80081430.unk3A - 0x70;
            if (y > D_8007F30C - 0xE0) {
                y = D_8007F30C - 0xE0;
            }
            if (y < 0) {
                y = 0;
            }
            n = func_80023580(x - cx, y - cy);
            if (n < 0x300) {
                n = n / 6;
            } else {
                n = 0x80;
            }
            text[0] = 0x8126;
            text[1] = 0x8129;
            text[2] = 0x8125;
            text[3] = 0x812C;
            text[4] = 0x8124;
            text[5] = 0;
            i = D_800696D8[D_8007F368].unk0;
            if (i < 10) {
                text[6] = i + 0x8510;
                tx = 7;
            } else {
                tx = 8;
                text[6] = i / 10 + 0x510;
                text[7] = i % 10 + 0x510;
            }
            D_8007F354 = -1;
            D_8007F320 = 0;
            if (!(D_8007F342 & 0x3100)) {
                for (i = 0; i < 0x80; i++) {
                    D_8007F342 |= 1;
                    D_8007F33E = func_8005A2B4(1);
                    func_80052E70(0);
                    D_8007F33A = 1;
                    v = func_8005A2B4(0);
                    D_8007F33A = 0;
                    D_8007F338 = v;
                    D_8007F364 = (D_8007F364 == 0);
                    func_80053294(&D_8007FC30[D_8007F364], 0x50);
                    pad = D_8007F35C;
                    D_8007F320 = pad & ~D_8007F354;
                    D_8007F354 = pad;
                    if (D_8007F320 & 0x8F0) {
                        break;
                    }
                    if (i < n) {
                        D_8007F3D4 = cx + (x - cx) * i / n;
                        D_8007F3D6 = cy + (y - cy) * i / n;
                    } else {
                        D_8007F3D4 = x;
                        D_8007F3D6 = y;
                    }
                    if (i & 0x10) {
                        func_8003A83C(text, tx, 1);
                    }
                    func_800228E4();
                    func_800179FC();
                    func_80026D88();
                    func_8003124C();
                    func_80022810();
                    func_8003631C();
                    func_80039E00();
                }
            }
            D_8007F3D4 = x;
            D_8007F3D6 = y;
            func_80018518();
            D_8007F354 = -1;
            D_8007F320 = 0;
            D_8007F32C = -1;
            D_8007F334 = 0;
            for (;;) {
                func_80013A54(D_8007F340);
                if (D_8007F340) {
                    D_8007F350++;
                    D_8007F342 &= ~1;
                } else {
                    D_8007F342 |= 1;
                }
                D_8007F33E = func_8005A2B4(1);
                func_80052E70(0);
                D_8007F33A = 1;
                v = func_8005A2B4(0);
                D_8007F33A = 0;
                D_8007F338 = v;
                D_8007F364 = (D_8007F364 == 0);
                func_80053294(&D_8007FC30[D_8007F364], 0x50);
                pad = D_8007F35C;
                D_8007F334 = pad & ~D_8007F32C;
                D_8007F32C = pad;
                if (D_8007F334 & 0x800) {
                    if (D_8007F342 & 0x2000) {
                        if (D_8007F380) {
                            func_80023690(D_8007F380);
                            D_8007F380 = 0;
                        }
                        func_8003ABC8(-1);
                        func_8003B2D0();
                        func_80052E70(0);
                        return -1;
                    }
                    if (!(D_8007F342 & 0x2300)) {
                        D_8007F340 ^= 1;
                        func_8003AD78(0x16);
                        func_8003B368(D_8007F340 & 1);
                    }
                }
                pad = D_8007F35C;
                if (D_8007F340 && (D_8007F342 & 0x3100)) {
                    v = func_8003EC28();
                    pad = (pad & 0xF00) | (v & 0xF0FF);
                    if (v == -1) {
                        if (D_8007F380) {
                            func_80023690(D_8007F380);
                            D_8007F380 = 0;
                        }
                        if (!(D_8007F342 & 0x100)) {
                            func_8003ABC8(-1);
                        }
                        func_8003B2D0();
                        func_80052E70(0);
                        return -1;
                    }
                }
                D_8007F320 = pad & ~D_8007F354;
                D_8007F354 = pad;
                if (D_8007F340 && !(D_8007F342 & 0x3100)) {
                    func_8003E63C(pad & 0xF0FF);
                }
                if ((D_8007F35C & 0x8C0) && (D_8007F342 & 0x100)) {
                    if (D_8007F380) {
                        func_80023690(D_8007F380);
                        D_8007F380 = 0;
                    }
                    func_8003B2D0();
                    func_80052E70(0);
                    return -1;
                }
                if (D_8007F340) {
                    func_80030EE8();
                    func_800184F4();
                    func_8001A6DC();
                    func_800254D0();
                    func_8002FD04();
                    func_80026850();
                    func_800371C8();
                    if (!(D_8007F342 & 0x3D00)) {
                        if (++D_8007F36C >= 60) {
                            D_8007F36C = 0;
                            if (++D_8007F370[0] >= 60) {
                                D_8007F370[0] = 0;
                                if (++D_8007F36E >= 100) {
                                    D_8007F36E = 99;
                                    D_8007F370[0] = 59;
                                    D_8007F36C = 59;
                                }
                            }
                        }
                    }
                    if (--D_8007F36A < 0) {
                        D_8007F36A = 59;
                    }
                    if (!(D_8007F342 & 0x400)) {
                        if (--D_8007F360 < 0) {
                            D_8007F360 = 59;
                            if (D_8007F362 == 0) {
                                if (D_8007F366 < 11) {
                                    func_8003AD78(0x11);
                                }
                                if (D_8007F366 == 20) {
                                    func_8003AD78(0x12);
                                }
                                if (D_8007F366 == 30) {
                                    func_8003AD78(0x12);
                                }
                            }
                            if (--D_8007F366 < 0) {
                                D_8007F366 = 59;
                                if (--D_8007F362 < 0) {
                                    D_8007F360 = 0;
                                    D_8007F366 = 0;
                                    D_8007F362 = 0;
                                    func_8003A83C(D_80067164, 7, 0xB4);
                                    func_80018300(&D_80081430, 4);
                                    D_8007F342 |= 0x400;
                                }
                            }
                        }
                    }
                    if (D_8007F33C) {
                        if (--D_8007F33C == 0) {
                            break;
                        }
                    }
                } else {
                    if (!(D_8007F354 & 0xF)) {
                        func_8003A83C(D_80067188, 5, 1);
                    }
                }
                func_80021830();
                func_800228E4();
                func_800179FC();
                func_80026D88();
                func_8003124C();
                if (!(D_8007F342 & 0x100)) {
                    func_80022810();
                    func_8003631C();
                    func_80039E00();
                }
                if (!D_8007F340 && (D_8007F320 & 0x100)) {
                    switch (D_8007F342 & 0x3900) {
                    default:
                        if (func_80044794(1, func_80013B34)) {
                            func_8003E464(0);
                            if (D_8007F380) {
                                func_80023690(D_8007F380);
                                D_8007F380 = 0;
                            }
                            func_8003ABC8(-1);
                            func_8003B2D0();
                            D_8007F342 |= 0x80;
                            func_80052E70(0);
                            return -1;
                        }
                        break;
                    case 0x800:
                        if (func_80044794(1, func_80013B34)) {
                            if (D_8007F380) {
                                func_80023690(D_8007F380);
                                D_8007F380 = 0;
                            }
                            func_8003ABC8(-1);
                            func_8003B2D0();
                            D_8007F342 |= 0x80;
                            func_80052E70(0);
                            return -1;
                        }
                        break;
                    case 0x1000:
                        if (func_80044794(2, func_80013B34)) {
                            if (D_8007F380) {
                                func_80023690(D_8007F380);
                                D_8007F380 = 0;
                            }
                            func_8003ABC8(-1);
                            func_8003B2D0();
                            D_8007F342 |= 0x80;
                            func_80052E70(0);
                            return -1;
                        }
                        break;
                    }
                }
                if (!(D_8007F342 & 0x8000) && D_8007F33C == 0) {
                    D_8007F33C = 120;
                    if (!(D_8007F342 & 0x3100)) {
                        func_8003E464((D_8007F342 & 0x4000) ? 2 : 1);
                    }
                    if (!(D_8007F342 & 0x3900)) {
                        if (D_8007F342 & 0x4000) {
                            if (D_800696D8[D_8007F368].unk8[D_80081430.unk5E] < 0) {
                                D_8007F33C = 1;
                                D_8007F342 |= 0x200;
                            }
                        } else if (D_80081430.unk1AC == 0) {
                            D_8007F33C = 150;
                            func_8003B40C(1);
                        }
                    }
                }
            }
            if ((D_8007F342 & 0xF980) == 0x4000
                && D_800696D8[D_8007F368].unk8[D_80081430.unk5E] < 0) {
                SPRT s1[2];
                SPRT s2[2];
                RECT r2;
                DR_MODE dm[2];
                TILE tile[2];
                short vx;
                u16 vy;
                short l;
                short j;

                vx = D_8007F378.x;
                vy = D_8007F378.y;
                for (i = 0; i < 2; i++) {
                    func_80055D14(&s1[i]);
                    func_80055C84(&s1[i], 1);
                    setXY0(&s1[i], 0x40, 0);
                    setWH(&s1[i], 0xC0, 0);
                    setUV0(&s1[i], (vx - (vx & 0xFFC0)) * 4, vy);
                    s1[i].clut = D_8007F370[1];
                    s2[i] = s1[i];
                    func_80055D54(&dm[i], 0, 0, func_80055B74(0, 2, vx & 0xFFC0, vy & 0xFF00), 0);
                    func_80055D34(&tile[i]);
                    setXY0(&tile[i], 0, 0);
                    setWH(&tile[i], 0x140, 0xE0);
                    func_80055C84(&tile[i], 0);
                    func_80055C54(&tile[i], 1);
                    setRGB0(&tile[i], 0, 0, 0);
                }
                vy &= 0xFF;
                j = -0xB6;
                k = 0;
                l = 0;
                r2 = D_8007F378;
                r2.h = 1;
                for (;;) {
                    func_80013A54(D_8007F340);
                    D_8007F350++;
                    D_8007F33E = func_8005A2B4(1);
                    D_8007F33A = 1;
                    v = func_8005A2B4(0);
                    D_8007F33A = 0;
                    D_8007F338 = v;
                    D_8007F364 = (D_8007F364 == 0);
                    func_80053294(&D_8007FC30[D_8007F364], 0x50);
                    pad = D_8007F35C;
                    D_8007F320 = pad & ~D_8007F354;
                    D_8007F354 = pad;
                    if (D_8007F320 & 0x800) {
                        break;
                    }
                    func_80030EE8();
                    func_800254D0();
                    func_8002FD04();
                    func_80026850();
                    func_800228E4();
                    func_800179FC();
                    func_80026D88();
                    func_8003124C();
                    func_80022810();
                    func_8003631C();
                    func_80039E00();
                    d = k;
                    if (j >= 0) {
                        if (l == 0) {
                            if (++k >= 240) {
                                k = 0;
                            }
                        }
                        if (d != k) {
                            i = k + 0xE0;
                            if (i >= 240) {
                                i = k - 0x10;
                            }
                            r2.y = D_8007F378.y + i;
                            if (j < 0x578) {
                                func_8005311C(&r2, &D_8007F380[j * 0x60 + 0x40]);
                            } else {
                                func_8005311C(&r2, D_8007F380 + 0x40);
                            }
                        }
                        setRGB0(&tile[D_8007F364], 0x40, 0x40, 0x40);
                        h = 240 - k;
                        if (h < 0xE0) {
                            s1[D_8007F364].v0 = vy + k;
                            s1[D_8007F364].h = h;
                            s2[D_8007F364].y0 = h;
                            s2[D_8007F364].h = 0xE0 - h;
                            func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &s1[D_8007F364]);
                            func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &s2[D_8007F364]);
                            func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &tile[D_8007F364]);
                            func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &dm[D_8007F364]);
                        } else {
                            s1[D_8007F364].v0 = vy + k;
                            s1[D_8007F364].h = 0xE0;
                            func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &s1[D_8007F364]);
                            func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &tile[D_8007F364]);
                            func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &dm[D_8007F364]);
                        }
                    } else {
                        i = j * 2 + 0xB8;
                        if (i < 0) {
                            i = 0;
                        }
                        if (i >= 0x40) {
                            i = 0x40;
                        }
                        setRGB0(&tile[D_8007F364], i, i, i);
                        func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &tile[D_8007F364]);
                        func_80055BD4(&D_8007FC30[D_8007F364].ot[0x4F], &dm[D_8007F364]);
                    }
                    if (++l >= 2) {
                        l = 0;
                        if (++j >= 0x6D0) {
                            break;
                        }
                        if (j == 0x61C) {
                            func_8003B40C(0);
                        }
                    }
                }
                D_8007F330 |= 0x8000;
            }
            func_8003B2D0();
            func_80052DD8(0);
            func_80052E70(0);
            func_80022A70();
            if (!(D_8007F342 & 0x3100)) {
                func_8003E464((D_8007F342 & 0x4000) ? 2 : 1);
                if ((D_8007F342 & 0x4080) == 0x4000) {
                    StageDef *p = &D_800696D8[D_8007F368];

                    d = D_8007F362 - p->unk14;
                    if (d == 0) {
                        d = D_8007F366 - p->unk15;
                        if (d == 0) {
                            d = D_8007F360 - p->unk16;
                        }
                    }
                    if (d >= 0) {
                        p->unk14 = D_8007F362;
                        p->unk15 = D_8007F366;
                        p->unk16 = D_8007F360;
                    }
                }
            }
            if (D_8007F380) {
                func_80023690(D_8007F380);
                D_8007F380 = 0;
            }
            if (D_8007F342 & 0x3980) {
                break;
            }
            D_8007F330 |= 2;
            if (D_8007F342 & 0x4000) {
                StageDef *p;
                short ev;

                p = &D_800696D8[D_8007F368];
                k = D_80081430.unk5E;
                p->unk17 |= 1 << k;
                i = p->unk8[k];
                if (i < 0) {
                    break;
                }
                ev = D_800696D8[D_8007F368].unk20[k];
                if (ev != 0) {
                    func_80023790();
                    switch (ev) {
                    case 1:
                        func_8004FC30(0);
                        break;
                    case 2:
                        func_8004FC30(1);
                        break;
                    case 3:
                        func_8004FC30(2);
                        break;
                    case 4:
                        func_8004FC30(3);
                        break;
                    case 5:
                        func_8004FC30(4);
                        break;
                    }
                    func_8003B40C(2);
                    func_80052DD8(0);
                    D_8007F314 = -1;
                }
                D_8007F368 = i;
                D_8007F330 = 0;
            } else if (--D_80081430.unk1AC == -1) {
                break;
            }
        }
    }
    if (D_8007F380) {
        func_80023690(D_8007F380);
        D_8007F380 = 0;
    }
    func_8003ABC8(-1);
    func_8003B2D0();
    if (!(D_8007F342 & 0x3900)) {
        func_8001367C();
        func_80052DD8(0);
        func_80023790();
        func_8004D818((u8)D_8007F36E, (u8)D_8007F370[0], (u8)D_8007F36C,
                      (D_8007F330 & 0x8000) ? -1 : D_800696D8[D_8007F368].unk0);
        func_80052DD8(0);
        func_80023790();
    }
    func_80052E70(0);
    return 0;
}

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

/* case 1 sets unk6C before unk0 (statement order found with decomp-permuter). */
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
            o->unk6C |= 0x80;
            o->unk0 = (o->unk0 & 0xFFFE) | ((a1 & 0x8000) == 0);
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
