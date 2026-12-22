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
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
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
    s16 unk5E;
    s16 unk60;
    s16 unk62;
    s16 unk64;
    s16 unk66;
    s16 unk68;
    s16 unk6A;
    s16 unk6C;
    u8 pad6E[0x8];
    s16 unk76;
    s16 unk78;
    u16 unk7A;
    s16 unk7C;
    s16 unk7E;
    s16 unk80;
    u8 pad82[0x16];
    s16 unk98;
    s16 unk9A;
    u8 pad9C[0x4];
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

/* sprite sheet entry (after an 8-byte header); rect.x/y are signed draw offsets */
typedef struct {
    RECT rect;
    int off;
} SprEnt;
extern s16 D_800671A0[];
extern s16 D_800673A0[];
extern s16 D_800675A0[][2];
extern short D_800A4070[];
extern short D_800A40F8[];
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

void func_800141B0(Player *o) {
    short t = o->unk5C;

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
    t = o->unk5C >> 3;
    if (t >= 0x13) {
        t = 0x12;
    }
    D_8007F394 = D_80067784[t];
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
    if (t >= 3) {
        o->unk0 |= 1;
    }
    o->unk20 = t + 0xDB;
    o->unk6A = D_800677AC[t];
    o->unk5C++;
}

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

/* Player update: stick/buttons, ledge climb (0x1000), wall climb (0x2000), walk/jump, line pull, collision.
 * What mattered for the match:
 *  - D_8007F388 is short (as defined in code_80018224.c). As u16 the climb loop loads it twice.
 *  - a few locals are reused for unrelated values, loop counters included. The target keeps all uses of
 *    each in one register: s4 (tile, dir, counters, stick, angle, collision flags) in $s4, s5 (retry
 *    counter, old unk30, speed step, angle, wall side) in $s5, t0 (map index, counter, tile) in $t0,
 *    y (wall-climb step, ledge-grab row) in $s1. The sharing is inferred from that.
 *  - the state blocks are left with break (do {} while (0)): the loop depth sets the ref weights that
 *    give o/s3/s4 = $s2/$s3/$s4, and jump.c moves the unk62 exit to the block's end. The exact wording
 *    of these blocks is inferred, most of all the inner one around the wall-climb step, for which the
 *    register weights are the only evidence.
 *  - statement order in the arm that starts the unk5C sequence (unk38, unk3A, unk6C, then the pointer
 *    into the map cells D_80084A68).
 *  - func_80023580 is declared without parameter types: with its real short parameters the call
 *    does not match. */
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
    s16 unk1A;
} PlayerHead;

typedef struct {
    u8 r, g, b, a;
} Byte4;

extern int D_8007F354;
short D_8007F3B4;
short D_8007F398[4];
u8 *D_8007F310;
u8 *D_8007F318;
short D_8007F388;
short D_8007F3B6;
short D_8007F3B8;
extern u16 D_8007F630[];
extern s16 D_80067874[][2];
extern s16 D_80067844[2][6][2];
extern s16 D_80067804[];
extern s16 D_800678C4[];
extern s16 D_800678E4[2][32];
extern u8 D_80067CF4[][8];
extern s16 D_80080190[];
extern u16 D_8007F830[];
extern short D_8006A0D8[];
extern short D_8007F3D0;
extern Byte4 D_80084A68[];
int func_80014048(Player *o, int a1);
short func_8001D814(short x, short y);
short func_80023580();

void func_80014864(Player *o) {
    PlayerHead saved;
    int pad;
    int b;
    u16 old;
    int fy;
    short k;
    short y;
    int s0;
    int s3;
    short s4;
    short s5;
    short t0;
    short t1;
    short a3;
    int a2;
    int a1;
    int v;
    u16 fl;
    u8 t2;

    pad = D_8007F354;
    b = (pad >> 12) & 0xF;
    if (pad & 0x80) {
        b |= 0x20;
    }
    s0 = b;
    if (pad & 0x40) {
        s0 |= 0x10;
    }
    if (pad & 0xF) {
        if (pad & 8) {
            s0 |= 0x300;
        }
        if (pad & 2) {
            s0 |= 0x600;
        }
        if (pad & 4) {
            s0 |= 0x900;
        }
        if (pad & 1) {
            s0 |= 0xC00;
        }
    }
    old = o->unk1C;
    fy = o->unk8;
    D_8007F3A8 = o->unk1C = s0;
    o->unk68 = 0;
    o->unk6A = 0;
    D_8007F3B4 = o->unk1E = s0 & ~old;
    o->unk44 = o->unkC;
    o->unk48 = o->unk10;
    if (!(o->unk0 & 0x8000)) {
        return;
    }
    k = 0;
    if (o->unk5C) {
        func_800141B0(o);
        return;
    }
    if (o->unk50) {
        func_8001435C(o);
        return;
    }
    if (o->unk62) {
        if (o->unk64) {
            o->unk60 = 0x3C;
        }
        D_8007F3B4 = 0;
        D_8007F3A8 = 0;
        if (--o->unk62 == 0) {
            if (o->unk64) {
                o->unk64 = 0;
                o->unk62 = 0x3C;
            } else {
                func_8003AD78(0xD);
                o->unk2A = 8;
            }
        }
    }
    if (o->unk60) {
        o->unk60--;
    }
    if (o->unk0 & 0x1000) {
        do {
            u16 *tbl;
            short x;
            short ty;
            short ny;
            short y6;

            if (o->unk62) {
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk0 &= ~2;
            s4 = o->unk30 >> 3;
            if (o->unk0 & 1) {
                s4 += 6;
            }
            s5 = 3;
            tbl = D_8007F630;
            x = D_80067874[s4][0] + (o->unk4 >> 8);
            ty = y6 = D_80067874[s4][1] + (o->unk8 >> 8);
            do {
                s4 = func_8001D814(x, ty);
                if (s4 == 0) {
                    break;
                }
                ty += tbl[s4 & 0xFF];
            } while (--s5);
            if (s5 == 0) {
                o->unk0 &= ~0x1000;
                break;
            }
            s5 = 3;
            do {
                ny = ty + 1;
                s4 = func_8001D814(x, ny);
                if (s4) {
                    break;
                }
                ty = ny;
            } while (--s5);
            if (s5 == 0) {
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk1A = s4 & 0xFF;
            s0 = o->unk4;
            s3 = o->unk8;
            o->unkC = 0;
            o->unk10 = (ty - y6) << 8;
            if (func_8001AD60(o) & 1) {
                goto dead;
            }
            if (s0 + o->unkC != o->unk4 || s3 + o->unk10 != o->unk8) {
                o->unk4 = s0;
                o->unk8 = s3;
                o->unk10 = 0;
                o->unkC = 0;
                if (func_8001AD60(o) & 1) {
                    goto dead;
                }
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk10 = 0;
            o->unkC = 0;
            s4 = D_8007F3A8 & 1;
            if (D_8007F3A8 & 4) {
                s4 = -1;
            }
            if (D_8007F3A8 & 8) {
                s4 = (o->unk0 & 1) ? 1 : -1;
            }
            if (D_8007F3A8 & 2) {
                s4 = (o->unk0 & 1) ? -1 : 1;
            }
            s5 = o->unk30;
            o->unk30 += s4;
            if ((o->unk30 & 7) >= 5) {
                if (s4 >= 0) {
                    o->unk30 = (o->unk30 & ~7) + 8;
                } else {
                    o->unk30 = (o->unk30 & ~7) + 4;
                }
            }
            if ((o->unk30 ^ s5) & 0xFFF8) {
                if ((u16)o->unk30 >= 0x30) {
                    o->unk0 &= ~0x1000;
                    break;
                }
                s4 = (u16)s4 >> 15;
                s5 = o->unk30 >> 3;
                if (o->unk0 & 1) {
                    o->unkC = -D_80067844[s4][s5][0];
                } else {
                    o->unkC = D_80067844[s4][s5][0];
                }
                o->unk10 = D_80067844[s4][s5][1];
            }
            s0 = o->unk4;
            s3 = o->unk8;
            if (func_8001AD60(o) & 1) {
                goto dead;
            }
            if (s0 + o->unkC != o->unk4 || s3 + o->unk10 != o->unk8) {
                o->unk4 = s0;
                o->unk8 = s3;
                o->unk10 = 0;
                o->unkC = 0;
                if (func_8001AD60(o) & 1) {
                    goto dead;
                }
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk10 = 0;
            o->unkC = 0;
            o->unk20 = (o->unk30 >> 3) + 0x15;
        } while (0);
        if (!(o->unk0 & 0x1000)) {
            o->unk0 &= 0xE8F9;
            o->unk2E = 0;
            if (o->unk30 >= 0) {
                o->unk0 |= 2;
            }
            o->unk28 = o->unk2A = o->unk30 = 8;
        }
        goto tail;
    }
    if (o->unk30) {
        o->unk30--;
    }
    if (!(o->unk0 & 0x2000)) {
        do {
            if ((D_8007F3A8 & 5) && (o->unk6C & 0xE000) <= 0x9FFF && o->unk80 == 0) {
                if (D_8007F3A8 & 1) {
                    t1 = o->unk3A;
                } else {
                    t1 = o->unk3A + 8;
                }
                if (t1 >= 0 && t1 < D_8007F30C) {
                    a3 = o->unk38;
                    t0 = D_8007F388 * (t1 >> 3) + (a3 >> 3);
                    if (D_8007F310[t0] != 0 || !(D_8007F318[t0] - 1U < 2)) {
                        t0--;
                        a3 -= 8;
                        if (D_8007F310[t0] != 0 || !(D_8007F318[t0] - 1U < 2)) {
                            break;
                        }
                    }
                    t2 = D_8007F318[t0];
                    if (t2 == 2 && (!(D_8007F3A8 & 1) || !(o->unk0 & 2))) {
                        break;
                    }
                    a3 = (a3 & ~7) + 8;
                    s0 = (a3 << 8) - (o->unk4 - o->unkC);
                    fl = o->unk0;
                    k |= 0x8000;
                    if (fl & 2) {
                        if (o->unk38 < a3) {
                            o->unk0 = fl & ~1;
                            o->unkC = 0x100;
                        } else {
                            o->unk0 = fl | 1;
                            o->unkC = -0x100;
                        }
                    }
                    s3 = (a3 << 8) - (o->unk4 + o->unkC);
                    if ((s3 < -0x100 || s3 > 0x100) && (s0 ^ s3) >= 0) {
                        break;
                    }
                    o->unk0 = fl;
                    o->unk4 = a3 << 8;
                    o->unk10 = 0;
                    o->unkC = 0;
                    if (t2 == 1) {
                        o->unk8 |= 0xFF;
                        o->unk0 = (o->unk0 & 0xC001) | 0x2000;
                        s4 = 0;
                        while (D_8007F310[t0] != 0 || D_8007F318[t0] == 2) {
                            t0 -= D_8007F388;
                            if (t0 < 0) {
                                break;
                            }
                            s4++;
                        }
                        if (s4 & 1) {
                            o->unk0 |= 0x20;
                        }
                    } else {
                        Byte4 *p;
                        short px;
                        short py;

                        o->unk8 = t1 << 8;
                        o->unk1A = 0;
                        o->unk5C = 1;
                        o->unk4 += 0x400;
                        for (s4 = 3; s4 > 0; s4--) {
                            if (D_8007F398[s4] == t0) {
                                break;
                            }
                        }
                        px = a3 - 0x18;
                        py = t1 - 0x20;
                        D_8007F3B6 = px;
                        D_8007F3B8 = py;
                        o->unk5E = s4;
                        D_8007F394 = 0;
                        D_8007F342 |= 0x400;
                        o->unk38 = (o->unk4 >> 8) - (o->unk0 & 1);
                        o->unk3A = o->unk8 >> 8;
                        o->unk6C |= 0x180;
                        p = &D_80084A68[(px >> 4) + 2 + ((py >> 4) + 1) * D_8007F3D0];
                        p[0].a += 0x2A;
                        p[1].a += 0x2A;
                        p[2].a += 0x2A;
                        p += D_8007F3D0;
                        p[0].a += 0x2A;
                        p[1].a += 0x2A;
                        p[2].a += 0x2A;
                        p += D_8007F3D0;
                        p[0].a += 0x2A;
                        p[1].a += 0x2A;
                        p[2].a += 0x2A;
                        func_800141B0(o);
                        return;
                    }
                }
            }
        } while (0);
    }
    if (o->unk0 & 0x2000) {
        if (o->unk62 == 0) {
            do {
                short yy;

                s4 = D_8007F3A8 & 0xF;
                o->unkC = 0;
                if (s4 == 8 || s4 == 2) {
                    if (!(o->unk0 & 0x10)) {
                        break;
                    }
                    s4 = 1;
                }
                do {
                    y = (s4 << 6) & 0x100;
                    s0 = 0x800;
                    if (s4 & 1) {
                        y = -0x100;
                        s0 = -0x100;
                    }
                    if (y == 0) {
                        break;
                    }
                    if ((o->unk6C & 0x8000) &&
                        func_8001D814((o->unk4 >> 8) - (o->unk0 & 1), (o->unk8 + y) >> 8)) {
                        y = 0;
                    }
                    o->unk8 += y;
                } while (0);
                yy = (o->unk8 + s0) >> 8;
                if ((u16)yy < (u16)D_8007F30C) {
                    t0 = (o->unk4 >> 11) + D_8007F388 * (yy >> 3) - 1;
                    if (D_8007F310[t0] != 0 || D_8007F318[t0] == 1) {
                        goto L153FC;
                    }
                }
            } while (0);
        }
        func_80014048(o, fy);
    L153FC:
        if (o->unk0 & 0x2000) {
            s5 = ((o->unk8 >> 8) + 0x10) >> 3;
            o->unk0 &= ~0x10;
            s4 = (o->unk4 >> 11) + s5 * D_8007F388 - 1;
            o->unk20 = ((o->unk8 >> 8) % 20) * 8 / 20 + 0x1B;
            for (t0 = 2; t0 > 0; t0--) {
                if ((D_8007F310[s4] | D_8007F310[s4 + 1]) &&
                    !(D_8007F310[s4 - D_8007F388] | D_8007F310[s4 - D_8007F388 + 1])) {
                    break;
                }
                s4 -= D_8007F388;
            }
            if (t0) {
                short d;

                d = (s5 + t0 - 2) * 8 - (o->unk8 >> 8);
                if ((u16)d < 0x10) {
                    o->unk20 = D_800678C4[d];
                    o->unk0 |= 0x10;
                }
            }
        }
        if ((o->unk8 >> 8) >= D_8007F30C + 0xE0) {
            do {
                if (!(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                    break;
                }
                o->unk50 = 0x3C;
                o->unk54 = 2;
                o->unk20 = 0xEF;
                o->unk62 = 0;
                o->unk52 = 0;
                o->unk6C |= 0x80;
                D_8007F342 |= 0x400;
            } while (0);
        }
        goto tail;
    }
    if (o->unk0 & 2) {
        s4 = o->unk0 & 0xA00;
        if (s4) {
            s5 = (o->unk66 >> 2) + 8;
            if (s4 == 0x200 && o->unkC < 0x140) {
                o->unkC += s5;
            }
            if (s4 == 0x800 && o->unkC >= -0x13F) {
                o->unkC -= s5;
            }
            o->unk10 += 9;
            if (o->unk10 > 0x600) {
                o->unk10 = 0x600;
            }
        } else {
            o->unk10 += 0x48;
            if (o->unk10 > 0x600) {
                o->unk10 = 0x600;
            }
        }
        if ((D_8007F3A8 & 0xF) == 4) {
            if (o->unk2A < 4) {
                o->unk2A++;
            }
        } else if (o->unk2A) {
            o->unk2A--;
        }
        a2 = 0x46;
        a1 = D_80080190[o->unk1A];
        s0 = 0x24;
        if (D_8007F830[o->unk1A] & 1) {
            if (o->unk0 & 0xF00) {
                s3 = o->unkC + D_80067804[(o->unk0 & 0xF00) >> 8];
                if (s3 >= -0x400 && s3 <= 0x400) {
                    o->unkC = s3;
                }
            }
            s0 = 4;
            a2 = 0x10;
        } else if (o->unk0 & 0xA00) {
            s0 = 0xC;
            a2 = 0x10;
        }
        if (o->unk2A) {
            s0 <<= 1;
        } else if (o->unk80) {
            s0 += s0 >> 1;
        }
        o->unkC -= a1;
        if (o->unkC > 0) {
            o->unkC -= s0;
            if (o->unkC < 0) {
                o->unkC = 0;
            }
        } else {
            o->unkC += s0;
            if (o->unkC > 0) {
                o->unkC = 0;
            }
        }
        a3 = o->unkC * 3 / 16;
        if (a3 < 0) {
            a3 = -a3;
        }
        if (D_8007F3A8 & 5) {
            if (o->unk2E) {
                a2 = 0;
            }
        } else if (!(D_8007F3A8 & 0xA)) {
            o->unk2E = 8;
        } else if (o->unk2E) {
            o->unk2E--;
        }
        if (!(k & 0x8000)) {
            if ((D_8007F3A8 & 8) && a2) {
                a3 = 0x40;
                if (o->unkC >= -0x1DF) {
                    int dir;

                    dir = o->unk0 & 0xA00;
                    if (dir) {
                        if (dir == 0x200) {
                            o->unk10 -= a2;
                        }
                        if (dir == 0x800) {
                            o->unk10 += a2;
                        }
                        o->unkC -= a2;
                        if (o->unkC < -0x1E0) {
                            o->unkC = -0x1E0;
                        }
                        if (++o->unk66 < 0x80) {
                            o->unk66 = 0x80;
                        }
                    } else {
                        o->unkC -= a2;
                        if (o->unkC < -0x1E0) {
                            o->unkC = -0x1E0;
                        }
                    }
                }
                if (!(o->unk0 & 1) && !o->unk80) {
                    if (o->unk78 < 0x20) {
                        o->unk78 = (0x10 - o->unk78) & 0x1F;
                    }
                    o->unk0 |= 1;
                }
            }
            if ((D_8007F3A8 & 2) && a2) {
                a3 = 0x40;
                if (o->unkC < 0x1E0) {
                    int dir;

                    dir = o->unk0 & 0xA00;
                    if (dir) {
                        if (dir == 0x200) {
                            o->unk10 += a2;
                        }
                        if (dir == 0x800) {
                            o->unk10 -= a2;
                        }
                        o->unkC += a2;
                        if (o->unkC > 0x1E0) {
                            o->unkC = 0x1E0;
                        }
                        if (++o->unk66 < 0x80) {
                            o->unk66 = 0x80;
                        }
                    } else {
                        o->unkC += a2;
                        if (o->unkC > 0x1E0) {
                            o->unkC = 0x1E0;
                        }
                    }
                }
                if ((o->unk0 & 1) && !o->unk80) {
                    if (o->unk78 < 0x20) {
                        o->unk78 = (0x10 - o->unk78) & 0x1F;
                    }
                    o->unk0 &= ~1;
                }
            }
        }
        if (D_8007F3A8 & 0xA) {
            o->unk66 -= 8;
            if (o->unk66 < 0) {
                o->unk66 = 0;
            }
        }
        if (o->unk62 && o->unk64) {
            if (o->unk62 & 7) {
                o->unkC = (o->unk0 & 1) ? -0x40 : 0x40;
            } else {
                o->unkC = (o->unk0 & 1) ? -0x200 : 0x200;
            }
        }
        s3 = o->unkC;
        o->unk34 = o->unkC = s3 + a1;
        if (o->unk34 < 0) {
            o->unk34 = -o->unk34;
        }
        if (o->unk34 < 0x80) {
            o->unk34 = 0x80;
        }
        if (o->unk34 > 0x1E0) {
            o->unk34 = 0x1E0;
        }
        if (s3 == 0 && (a2 == 0 || !(D_8007F3A8 & 0xA))) {
            o->unk0 &= ~4;
            if (o->unk76 & 0x1F) {
                if (o->unk0 & 1) {
                    s4 = 5 - o->unk6C;
                } else {
                    s4 = o->unk6C + 1;
                }
                if (s4 & 4) {
                    o->unk20 = (o->unk76 >> 2) + 0x33;
                } else {
                    o->unk20 = (o->unk76 >> 2) + 0x2B;
                }
            } else {
                o->unk20 = 8;
            }
        } else {
            o->unk0 |= 4;
            o->unk28 = (o->unk28 + a3) & 0x7FF;
            o->unk20 = o->unk28 >> 8;
        }
        if (o->unk2A) {
            if (o->unk2A < 4) {
                o->unk20 = 0x13;
            } else {
                o->unk20 = 0x14;
            }
        }
        if (D_8007F3B4 & 0x10) {
            a2 = o->unk10;
            o->unk4E = 0;
            o->unk10 = -0x400;
            v = o->unk0 & 0xA00;
            if (v) {
                if (v == 0x200) {
                    s0 = (o->unkC + a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2 + 0x1CA;
                    o->unk10 = s0 - 0x394;
                }
                if (v == 0x800) {
                    s0 = (o->unkC - a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2 - 0x1CA;
                    o->unk10 = -s0 - 0x394;
                }
            }
            if (D_8007F830[o->unk1A] & 1) {
                s4 = o->unk0 & 0x500;
                if (s4) {
                    if (s4 == 0x100) {
                        if (o->unkC >= -0x200 && o->unkC <= 0x200) {
                            o->unkC = (o->unkC * 4 + a2 * 2) / 5 + 0xC0;
                        }
                    }
                    if (s4 == 0x400) {
                        if (o->unkC >= -0x200 && o->unkC <= 0x200) {
                            o->unkC = (o->unkC * 4 - a2 * 2) / 5 - 0xC0;
                        }
                    }
                }
            }
            o->unk28 = 0;
            if ((k & 0x8000) && !(D_8007F3A8 & 0xA)) {
                o->unkC = 0;
            }
        }
    } else {
        o->unk10 += 0x48;
        if (o->unk10 > 0x600) {
            o->unk10 = 0x600;
        }
        if (o->unk28 < 0xF) {
            if (++o->unk28 == 0xF) {
                o->unk34 = 0x1E0;
            }
        }
        if (o->unkC > 0) {
            o->unkC--;
        }
        if (o->unkC < 0) {
            o->unkC++;
        }
        if (D_8007F3A8 & 8) {
            if (-o->unk34 < o->unkC) {
                o->unkC -= 0x10;
                if (o->unkC < -o->unk34) {
                    o->unkC = -o->unk34;
                }
            }
        }
        if (D_8007F3A8 & 2) {
            if (o->unkC < o->unk34) {
                o->unkC += 0x10;
                if (o->unk34 < o->unkC) {
                    o->unkC = o->unk34;
                }
            }
        }
        o->unk20 = (o->unk28 >> 2) + 0xB;
        if (o->unk28 >= 0xF && func_80023580(o->unkC, o->unk10) >= 0x240) {
            int i;

            if (o->unk0 & 1) {
                s4 = func_80022D34(o->unkC, o->unk10);
            } else {
                s4 = func_80022D34(-o->unkC, o->unk10);
            }
            i = ((s4 + 0x280) & 0x300) >> 8;
            o->unk68 = i + 1;
            o->unk20 = i + 0xF;
        }
    }
    if ((o->unk6C & 0xC000) == 0xC000) {
        s4 = o->unk98 - o->unk9A;
        if (s4 > 0) {
            short dx;
            struct { s16 x, y; u8 pad[12]; } *pa;

            if ((o->unk7C & 0xF000) == 0x1000) {
                s4 = ((s4 * ((o->unk7E + 8) >> 4) >> 7) + s4) >> 1;
            }
            pa = (void *)&o->unkA6[o->unkA4];
            dx = pa[0].x - pa[1].x;
            s5 = func_80022D34(dx, pa[0].y - pa[1].y);
            if ((o->unk0 & 6) == 6) {
                if ((dx > 0 && (D_8007F3A8 & 8)) || (dx < 0 && (D_8007F3A8 & 2))) {
                    s4 = s4 / 4 + s4 / 8;
                }
            }
            if (s4 >= 0x20) {
                s4 = 0x20;
            }
            o->unk3C = (D_8006A0D8[s5] * (s4 * 6 / 4) + 0x40) / 128;
            o->unkC += o->unk3C;
            o->unk40 = (D_8006A0D8[(s5 - 0x100) & 0x3FF] * (s4 * 5 / 4) + 0x40) / 128;
            o->unk10 += o->unk40;
        }
    }
    if (o->unk0 & 2) {
        if (o->unk0 & 0xA00) {
            if ((u16)o->unk10 < 0x280) {
                o->unk10 = o->unk10 * 2 + 0x180;
                if (o->unk10 > 0x280) {
                    o->unk10 = 0x280;
                }
            }
        } else if (o->unk0 & 0x500) {
            int lim;

            s0 = o->unkC;
            if (s0 < 0) {
                s0 = -s0;
            }
            lim = (s0 >> 1) + 0x140;
            if ((u32)o->unk10 < (u32)lim) {
                o->unk10 = lim;
            }
        } else if ((u16)o->unk10 < 0x140) {
            o->unk10 = 0x140;
        }
    }
    if (o->unk0 & 0xA00) {
        o->unkC = o->unkC * 31 / 32;
        if (o->unkC < -0x400) {
            o->unkC = -0x400;
        }
        if (o->unkC > 0x400) {
            o->unkC = 0x400;
        }
    } else {
        if (o->unkC < -0x700) {
            o->unkC = -0x700;
        }
        if (o->unkC > 0x700) {
            o->unkC = 0x700;
        }
    }
    if (o->unk10 < -0x600) {
        o->unk10 = -0x600;
    }
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    if (o->unk0 & 0xC0) {
        if (o->unk0 & 0x80) {
            if (o->unkC >= -0x100) {
                o->unkC -= 0x40;
                if (o->unkC < -0x100) {
                    o->unkC = -0x100;
                }
            }
        }
        if (o->unk0 & 0x40) {
            if (o->unkC <= 0x100) {
                o->unkC += 0x40;
                if (o->unkC > 0x100) {
                    o->unkC = 0x100;
                }
            }
        }
    }
    saved = *(PlayerHead *)o;
    s0 = func_8001AD60(o);
    o->unk1A = (s0 >> 16) & 0xFF;
    s4 = s0;
    if (s0 & 1) {
    dead:
        do {
            if (!(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                break;
            }
            o->unk50 = 0x3C;
            o->unk62 = 0;
            o->unk6C |= 0x80;
            D_8007F342 |= 0x400;
            func_8003AD78(0xB);
            o->unk52 = 1;
            o->unk54 = 0x80;
            o->unk58 = 0x20;
            o->unk56 = 0;
            o->unk20 = 0xF5;
        } while (0);
        return;
    }
    o->unk0 &= 0xF03F;
    switch (s0 & 0xF00) {
    case 0x200:
        if (o->unkC * 4 - o->unk10 * 2 <= 0) {
            o->unk4E = 3;
            o->unk4C = s0 & 0xF00;
        } else {
            s4 = s0 & 0x7FFF;
        }
        break;
    case 0x800:
        if (o->unkC * 4 + o->unk10 * 2 >= 0) {
            o->unk4E = 3;
            o->unk4C = s0 & 0xF00;
        } else {
            s4 = s0 & 0x7FFF;
        }
        break;
    default:
        if (o->unk10 >= 0) {
            o->unk4E = 0;
        } else {
            s4 &= 0x7FFF;
        }
        break;
    }
    if (o->unk4E) {
        o->unk4E--;
        if (!(s4 & 0x8000)) {
            s4 = (s4 & 0xF0FF) | 0x8000 | o->unk4C;
        }
    }
    if (s4 & 0x8000) {
        if ((saved.unk0 & 0xA02) == 2 && (s4 & 0xA00)) {
            o->unkC /= 2;
        }
        o->unk0 |= s4 & 0xF00;
        a2 = o->unk10;
        o->unk10 = 0x48;
        if (!(o->unk0 & 2)) {
            v = s4 & 0xA00;
            if (v) {
                if (v == 0x200) {
                    s0 = (o->unkC + a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2;
                    o->unk10 = s0 + 0x100;
                }
                if (v == 0x800) {
                    s0 = (o->unkC - a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2;
                    o->unk10 = -s0 + 0x100;
                }
            }
            if (D_8007F830[o->unk1A] & 1) {
                v = o->unk0 & 0x500;
                if (v) {
                    if (v == 0x100) {
                        s0 = (o->unkC * 4 + a2 * 2) / 5;
                        o->unkC = s0;
                        o->unk10 = s0 / 2 + 0x100;
                    }
                    if (v == 0x400) {
                        s0 = (o->unkC * 4 - a2 * 2) / 5;
                        o->unkC = s0;
                        o->unk10 = -s0 / 2 + 0x100;
                    }
                }
            }
            if ((D_8007F3A8 & 0xF) == 4) {
                o->unk2A = 4;
                o->unk20 = 0x13;
            } else {
                o->unk2A = 0;
                o->unk20 = 8;
            }
            o->unk2C = 0;
            if (o->unk62 && !o->unk64) {
                s0 = (o->unk62 << 3) + 0x100;
                if (s0 >= 0x200) {
                    if (s0 > 0x400) {
                        s0 = 0x400;
                    }
                    o->unk10 = -s0;
                }
            }
        }
        o->unk0 |= 2;
        if (o->unk2A) {
            if (o->unk40 >= 0) {
                o->unk2C = 0;
            } else {
                o->unk2C += o->unk40;
                if (o->unk2C < -0x1800) {
                    o->unk2C = -0x1800;
                }
            }
            if (o->unk2C >> 7) {
                o->unk10 = ((o->unk2C >> 7) & 0xFF) - 0x88;
            }
        } else {
            o->unk2C = 0;
        }
    } else {
        o->unk0 &= ~2;
        if (saved.unk0 & 2) {
            o->unk28 = 0;
            o->unk20 = 0xB;
            if (o->unk62 && o->unk64) {
                o->unkC = (o->unk0 & 1) ? -0x80 : 0x80;
            }
        }
    }
    if ((s4 & 0x4000) && o->unk10 < 0) {
        o->unk10 = 0;
        o->unk0 |= s4 & 0xC0;
    }
    if (s4 & 0x3000) {
        if (o->unk62 && o->unk64) {
            if (s4 & 0x1000) {
                o->unk0 |= 1;
            }
            if (s4 & 0x2000) {
                o->unk0 &= ~1;
            }
            o->unkC = 0;
        } else {
            o->unkC = 0;
            if (o->unk10 >= 0 && !(s4 & 0x8000) && !(D_8007F3A8 & 4) && !o->unk80 && !o->unk30) {
                do {
                    short m;
                    short xs;

                    m = s4 & 0x1000;
                    if (m && !(D_8007F3A8 & 2)) {
                        break;
                    }
                    if ((s4 & 0x2000) && !(D_8007F3A8 & 8)) {
                        break;
                    }
                    s5 = m ? 7 : 0;
                    if (s5) {
                        xs = (o->unk4 + 0xA00) >> 8;
                    } else {
                        xs = (o->unk4 - 0xA01) >> 8;
                    }
                    s0 = o->unk8 >> 8;
                    y = s0;
                    if (func_8001D814(xs, s0 - 8)) {
                        break;
                    }
                    t0 = func_8001D814(xs, s0);
                    if (t0 == 0) {
                        break;
                    }
                    if (D_80067CF4[(t0 >> 8) & 0x7F][s5] & 1) {
                        y = (s0 & ~7) - 1;
                        t0 = func_8001D814(xs, y);
                    }
                    if (s5) {
                        s3 = ((xs & 0xFFF8) << 8) - 0x800;
                    } else {
                        s3 = ((xs & 0xFFF8) << 8) + 0x1001;
                    }
                    s0 = ((y & 0xFFF8) + D_800678E4[s5 & 1][(t0 >> 8) & 0x7F]) << 8;
                    if (func_8001BF00(s3 >> 8, s0 >> 8)) {
                        break;
                    }
                    if (func_8001BF00(s5 ? (s3 >> 8) + 1 : (s3 >> 8) - 1, (s0 >> 8) - 0x16)) {
                        break;
                    }
                    o->unk4 = s3;
                    o->unk8 = s0;
                    o->unk30 = 0;
                    o->unk0 = (o->unk0 | 0x1001) ^ (s5 & 1);
                } while (0);
            }
        }
    }
    if (o->unk62) {
        if (o->unk64) {
            o->unk20 = ((o->unk62 >> 3) & 3) + 0xF9;
        } else if ((o->unk0 & 6) == 2) {
            o->unk20 = 0xF8;
        } else {
            o->unk20 = (o->unk10 < 0) ? 0xF6 : 0xF7;
        }
    }
    if ((o->unk8 >> 8) >= D_8007F30C + 0xE0) {
        do {
            if (!(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                break;
            }
            o->unk50 = 0x3C;
            o->unk54 = 2;
            o->unk20 = 0xEF;
            o->unk62 = 0;
            o->unk52 = 0;
            o->unk6C |= 0x80;
            D_8007F342 |= 0x400;
        } while (0);
        return;
    }
    if (D_8007F830[o->unk1A] & 4) {
        do {
            if (o->unk48 < 0 || !(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                break;
            }
            o->unk50 = 0x3C;
            o->unk62 = 0;
            o->unk6C |= 0x80;
            D_8007F342 |= 0x400;
            func_8003AD78(8);
            o->unk54 = 0x80;
            o->unk52 = 0;
            o->unk56 = 0;
            o->unk20 = 0xEF;
        } while (0);
    }
tail:
    func_80027900(o, fy, 2);
    o->unk38 = (o->unk4 >> 8) - (o->unk0 & 1);
    o->unk3A = o->unk8 >> 8;
}

/* Draws the player: picks the body/hook frames (unk20, unk22), fills both POLY_FT4 and uploads changed cels.
 * - img, the entry that describes the upload, is a whole SprEnt (12 bytes) of which only .rect is used.
 *   The only evidence for that type is the frame: the target has 16 bytes of locals and never touches
 *   the upper 8. With a plain RECT everything else matches but the frame is 0x28 instead of 0x30.
 * - The frame selection is a one-trip block left with break: without loop notes the unk5C load delay,
 *   a nop in the target, gets filled. The exact wording (do {} while (0)) is inferred.
 * - func_80022D34 has no declaration here: its real prototype (short parameters and result) does not
 *   match, so the original probably called it undeclared (inferred).
 * - angle: the whole `((f() + 0x110) >> 5) & 0x1F` is in both arms (cross-jumped), so s has two sets.
 * - u constants are literals and w is signed, otherwise 0xA0 + w is folded with +0xA0 instead of -0x60. */
void func_80016DD0(Player *o) {
    short f;
    short s;
    short k;
    short dx;
    short dy;
    short d;
    short y;
    short x;
    short sx;
    short px;
    short py;
    short w;
    short h;
    SprEnt *e;
    SprEnt img;
    int off;

    if (!(o->unk0 & 0x8000)) {
        return;
    }
    f = o->unk20;
    do {
        if (o->unk5C != 0 || o->unk50 != 0) {
            if (o->unk0 & 0x2000) {
                o->unk78 = 0x20;
            }
            break;
        }
        if ((o->unk62 != 0 && o->unk64 != 0) || (o->unk0 & 0x3000)) {
            if (o->unk0 & 0x2000) {
                o->unk78 = 0x20;
            }
            if (o->unk0 & 0x1000) {
                o->unk78 = 0x21;
            }
            break;
        }
        if (o->unk80 != 0) {
            s = (o->unk80 >> 5) & 0x7F;
            if (s < 4) {
                s = 4;
            }
            if (s > 0x10) {
                s = 0x10;
            }
            o->unk78 = s;
            f = s + 0x3B;
            break;
        }
        if (o->unk6C & 0x8000) {
            if (!(D_8007F342 & 1)) {
                s = o->unkA4;
                if (o->unkA4 == 1 && o->unkC0 < 8) {
                    s = 0;
                }
                dx = o->unkA6[s].x - o->unk38;
                dy = o->unkA6[s].y - o->unk3A;
                if (o->unk0 & 1) {
                    dx = 1 - dx;
                }
                if (o->unk76 < 4) {
                    s = ((func_80022D34(dx, dy - 8) + 0x110) >> 5) & 0x1F;
                } else {
                    s = ((func_80022D34(dx, dy) + 0x110) >> 5) & 0x1F;
                }
                if (o->unk78 < 0x20) {
                    d = o->unk78 - s;
                    if (d & 0x10) {
                        d = -d;
                    }
                    if ((d & 0xF) >= 2) {
                        s = (o->unk78 + (((o->unk78 - s) & 0x10) ? 2 : -2)) & 0x1F;
                    }
                }
                o->unk78 = s;
                f = s + 0x3B;
                if ((o->unk7A & 4) && s < 0x20) {
                    o->unk78 = (s - 2) & 0x1F;
                    f = o->unk78 + 0x3B;
                }
            } else {
                s = o->unk78;
                f = s + 0x3B;
            }
            if (!(o->unk0 & 0x3002) && o->unk28 >= 0xF && (o->unk6C & 0xC000) == 0xC000) {
                k = (o->unk68 << 5) + 0x3B;
                o->unk20 = s + k;
            }
        }
    } while (0);
    if (D_800671A0[o->unk20] < 0) {
        return;
    }
    if (o->unk6A != 0) {
        x = ((o->unk4 >> 8) - D_800A4070[0]) * (o->unk6A + 0x3C) / 64 + 0xA0;
        y = ((o->unk8 >> 8) + 16 - D_800A40F8[0]) * (o->unk6A + 0x3C) / 64 + 0x62;
    } else {
        x = ((o->unk4 >> 8) - D_800A4070[0]) * 60 / 64 + 0xA0;
        y = ((o->unk8 >> 8) + 16 - D_800A40F8[0]) * 60 / 64 + 0x62;
    }
    o->unk22 = f;
    e = &((SprEnt *)(D_8007F3B0 + 8))[D_800673A0[f]];
    w = e->rect.w;
    h = e->rect.h;
    k = D_800671A0[o->unk20];
    o->unkA2 = o->unk3A + 2 + D_800675A0[k][1];
    py = e->rect.y + (y + D_800675A0[k][1]);
    sx = o->unk38;
    if (o->unk0 & 0x2001) {
        o->unkA0 = sx + D_800675A0[k][0];
        px = e->rect.x + (x + D_800675A0[k][0]);
        (o->ft4b + D_8007F364)->x0 = px;
        (o->ft4b + D_8007F364)->y0 = py;
        (o->ft4b + D_8007F364)->x1 = px + w;
        (o->ft4b + D_8007F364)->y1 = py;
        (o->ft4b + D_8007F364)->x2 = px;
        (o->ft4b + D_8007F364)->y2 = py + h;
        (o->ft4b + D_8007F364)->x3 = px + w;
        (o->ft4b + D_8007F364)->y3 = py + h;
        (o->ft4b + D_8007F364)->u0 = 0xA0;
        (o->ft4b + D_8007F364)->v0 = 0;
        (o->ft4b + D_8007F364)->u1 = 0xA0 + w;
        (o->ft4b + D_8007F364)->v1 = 0;
        (o->ft4b + D_8007F364)->u2 = 0xA0;
        (o->ft4b + D_8007F364)->v2 = h;
        (o->ft4b + D_8007F364)->u3 = 0xA0 + w;
        (o->ft4b + D_8007F364)->v3 = h;
    } else {
        o->unkA0 = sx - D_800675A0[k][0];
        px = x - D_800675A0[k][0] - e->rect.x;
        (o->ft4b + D_8007F364)->x0 = px;
        (o->ft4b + D_8007F364)->y0 = py;
        (o->ft4b + D_8007F364)->x1 = px - w;
        (o->ft4b + D_8007F364)->y1 = py;
        (o->ft4b + D_8007F364)->x2 = px;
        (o->ft4b + D_8007F364)->y2 = py + h;
        (o->ft4b + D_8007F364)->x3 = px - w;
        (o->ft4b + D_8007F364)->y3 = py + h;
        (o->ft4b + D_8007F364)->u0 = 0x9F;
        (o->ft4b + D_8007F364)->v0 = 0;
        (o->ft4b + D_8007F364)->u1 = 0x9F + w;
        (o->ft4b + D_8007F364)->v1 = 0;
        (o->ft4b + D_8007F364)->u2 = 0x9F;
        (o->ft4b + D_8007F364)->v2 = h;
        (o->ft4b + D_8007F364)->u3 = 0x9F + w;
        (o->ft4b + D_8007F364)->v3 = h;
    }
    if (D_800673A0[o->unk22] >= 0 && o->unk22 != o->unk26) {
        o->unk26 = o->unk22;
        img.rect.x = 0x1D0;
        img.rect.y = 0x100;
        img.rect.w = (e->rect.w + 1) >> 1;
        img.rect.h = e->rect.h;
        off = e->off;
        if (off < 0) {
            off = ((SprEnt *)(D_8007F3B0 + 8))[off & 0xFFFF].off;
        }
        func_8005311C(&img.rect, D_8007F3B0 + off);
    }
    e = &((SprEnt *)(D_8007F3AC + 8))[D_800671A0[o->unk20]];
    w = e->rect.w;
    h = e->rect.h;
    if ((o->unk0 & 0x2001) || (o->unk50 != 0 && o->unk52 == 0xFF)) {
        px = x + e->rect.x;
        py = y + e->rect.y;
        (o->ft4a + D_8007F364)->x0 = px;
        (o->ft4a + D_8007F364)->y0 = py;
        (o->ft4a + D_8007F364)->x1 = px + w;
        (o->ft4a + D_8007F364)->y1 = py;
        (o->ft4a + D_8007F364)->x2 = px;
        (o->ft4a + D_8007F364)->y2 = py + h;
        (o->ft4a + D_8007F364)->x3 = px + w;
        (o->ft4a + D_8007F364)->y3 = py + h;
        (o->ft4a + D_8007F364)->u0 = 0x40;
        (o->ft4a + D_8007F364)->v0 = 0;
        (o->ft4a + D_8007F364)->u1 = 0x40 + w;
        (o->ft4a + D_8007F364)->v1 = 0;
        (o->ft4a + D_8007F364)->u2 = 0x40;
        (o->ft4a + D_8007F364)->v2 = h;
        (o->ft4a + D_8007F364)->u3 = 0x40 + w;
        (o->ft4a + D_8007F364)->v3 = h;
    } else {
        px = x - e->rect.x;
        py = y + e->rect.y;
        (o->ft4a + D_8007F364)->x0 = px;
        (o->ft4a + D_8007F364)->y0 = py;
        (o->ft4a + D_8007F364)->x1 = px - w;
        (o->ft4a + D_8007F364)->y1 = py;
        (o->ft4a + D_8007F364)->x2 = px;
        (o->ft4a + D_8007F364)->y2 = py + h;
        (o->ft4a + D_8007F364)->x3 = px - w;
        (o->ft4a + D_8007F364)->y3 = py + h;
        (o->ft4a + D_8007F364)->u0 = 0x3F;
        (o->ft4a + D_8007F364)->v0 = 0;
        (o->ft4a + D_8007F364)->u1 = 0x3F + w;
        (o->ft4a + D_8007F364)->v1 = 0;
        (o->ft4a + D_8007F364)->u2 = 0x3F;
        (o->ft4a + D_8007F364)->v2 = h;
        (o->ft4a + D_8007F364)->u3 = 0x3F + w;
        (o->ft4a + D_8007F364)->v3 = h;
    }
    if (o->unk50 != 0 && o->unk52 == 1) {
        o->ft4a[D_8007F364].y0 = o->ft4a[D_8007F364].y1 = py + h - o->unk58;
        s = (0x20 - o->unk58) / 4;
        if (!(o->unk0 & 0x2001)) {
            s = -s;
        }
        o->ft4a[D_8007F364].x0 = o->ft4a[D_8007F364].x2 = o->ft4a[D_8007F364].x0 - s;
        o->ft4a[D_8007F364].x1 = o->ft4a[D_8007F364].x3 = o->ft4a[D_8007F364].x1 + s;
    }
    if (o->unk20 != o->unk24) {
        o->unk24 = o->unk20;
        img.rect.x = 0x1A0;
        img.rect.y = 0x100;
        img.rect.w = (e->rect.w + 1) >> 1;
        img.rect.h = e->rect.h;
        off = e->off;
        if (off < 0) {
            off = ((SprEnt *)(D_8007F3AC + 8))[off & 0xFFFF].off;
        }
        func_8005311C(&img.rect, D_8007F3AC + off);
    }
    func_80019CF0(o);
    if (o->unk6A == 0) {
        s = 0x21;
    } else {
        s = o->unk6A + 0x20;
    }
    if (D_800673A0[o->unk20] >= 0 && D_800673A0[o->unk22] >= 0) {
        func_80055BD4(&D_8007FC30[D_8007F364].ot[s], &o->ft4b[D_8007F364]);
    }
    func_80055BD4(&D_8007FC30[D_8007F364].ot[s], &o->ft4a[D_8007F364]);
}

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

short D_8007F3B6;
short D_8007F3B8;
extern short D_8006A0D8[];
extern short D_800A4030[];
extern short D_800A40B8[];
extern POLY_FT4 D_80081390[];
extern POLY_FT4 D_800813E0[];

#define PRJX(x, z) ((x) * ((z) + 0x20) / 64 - (short)(D_800A4030[z] - 0xA0))
#define PRJY(y, z) ((y) * ((z) + 0x20) / 64 - (short)(D_800A40B8[z] - 0x70))

void func_800179FC(void) {
    short x2;
    short a;
    short z;
    short x0;
    short x1;
    short y0;
    short y2;
    short c;
    short xb;
    short ya;
    short yb;

    func_80016DD0(&D_80081430);
    if (D_8007F394 < 0) {
        return;
    }
    ((P_TAG *)&D_80081390[D_8007F364])->len = 9;
    D_80081390[D_8007F364].code = 0x2C;
    func_80055C84(&D_80081390[D_8007F364], 0);
    func_80055C54(&D_80081390[D_8007F364], 0);
    D_800813E0[D_8007F364].clut = D_80081390[D_8007F364].clut = func_80055BB4(0, 0x1F1);
    D_800813E0[D_8007F364].tpage = D_80081390[D_8007F364].tpage = func_80055B74(1, 0, 0x240, 0);
    D_80081390[D_8007F364].u0 = 0xE;
    D_80081390[D_8007F364].v0 = 0x81;
    D_80081390[D_8007F364].u1 = 0x29;
    D_80081390[D_8007F364].v1 = 0x81;
    D_80081390[D_8007F364].u2 = 0xE;
    D_80081390[D_8007F364].v2 = 0xA8;
    D_80081390[D_8007F364].u3 = 0x29;
    D_80081390[D_8007F364].v3 = 0xA8;
    a = D_8007F394;
    x2 = D_8007F3B6 + (0x2A - D_8006A0D8[(a + 0x100) & 0x3FF] * 27 / 1024) * 64 / 56;
    z = (D_8006A0D8[a & 0x3FF] >> 7) + 0x18;
    xb = D_8007F3B6 + 0x30;
    ya = D_8007F3B8 + 1;
    yb = D_8007F3B8 + 0x30;
    D_80081390[D_8007F364].x0 = x0 = PRJX(x2, z);
    D_80081390[D_8007F364].y0 = y0 = PRJY(ya, z);
    D_80081390[D_8007F364].x1 = x1 = PRJX(xb, 0x18);
    D_80081390[D_8007F364].y1 = PRJY(ya, 0x18);
    D_80081390[D_8007F364].x2 = PRJX(x2, z);
    D_80081390[D_8007F364].y2 = y2 = PRJY(yb, z);
    D_80081390[D_8007F364].x3 = PRJX(xb, 0x18);
    D_80081390[D_8007F364].y3 = PRJY(yb, 0x18);
    c = (D_8006A0D8[a] * 373 - D_8006A0D8[(a + 0x100) & 0x3FF] * 592) / 1024;
    if (x0 <= x1) {
        c = -c;
    }
    if (c < 0) {
        c = 0;
    }
    c = c / 8 + 0x36;
    D_80081390[D_8007F364].r0 = c;
    D_80081390[D_8007F364].g0 = c;
    D_80081390[D_8007F364].b0 = c;
    ((P_TAG *)&D_800813E0[D_8007F364])->len = 9;
    D_800813E0[D_8007F364].code = 0x2C;
    func_80055C84(&D_800813E0[D_8007F364], 0);
    func_80055C54(&D_800813E0[D_8007F364], 0);
    D_800813E0[D_8007F364].u0 = 0x2A;
    D_800813E0[D_8007F364].v0 = 0x81;
    D_800813E0[D_8007F364].u1 = 0x2D;
    D_800813E0[D_8007F364].v1 = 0x81;
    D_800813E0[D_8007F364].u2 = 0x2A;
    D_800813E0[D_8007F364].v2 = 0xA8;
    D_800813E0[D_8007F364].u3 = 0x2D;
    D_800813E0[D_8007F364].v3 = 0xA8;
    x2 = PRJX((short)(x2 - (D_8006A0D8[a] >> 8)), z);
    D_800813E0[D_8007F364].x0 = x0;
    D_800813E0[D_8007F364].y0 = y0;
    D_800813E0[D_8007F364].x1 = x2;
    D_800813E0[D_8007F364].y1 = y0;
    D_800813E0[D_8007F364].x2 = x0;
    D_800813E0[D_8007F364].y2 = y2;
    D_800813E0[D_8007F364].x3 = x2;
    D_800813E0[D_8007F364].y3 = y2;
    c = (D_8006A0D8[(a - 0x100) & 0x3FF] * 373 - D_8006A0D8[a] * 592) / 1024;
    if (x0 >= x2) {
        c = -c;
    }
    if (c < 0) {
        c = 0;
    }
    c = c / 8 + 0x36;
    D_800813E0[D_8007F364].r0 = c;
    D_800813E0[D_8007F364].g0 = c;
    D_800813E0[D_8007F364].b0 = c;
    func_80055BD4(&D_8007FC30[D_8007F364].ot[z + 4], &D_800813E0[D_8007F364]);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[z + 4], &D_80081390[D_8007F364]);
}
