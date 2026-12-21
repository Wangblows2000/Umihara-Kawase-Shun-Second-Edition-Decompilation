#include "common.h"

unsigned char *D_8007F310; /* map layer A (tile bytes), row stride D_8007F388 */
unsigned char *D_8007F318; /* map layer B (collision?) */
unsigned short D_8007F388; /* map row stride (tiles) */
extern unsigned char D_80069688[];
extern unsigned char D_80069694[];
extern unsigned char D_800696A0[];
extern unsigned char D_800696AC[];

typedef struct {
    short unk0;
    unsigned short flags; /* 0x02, bit 15 used */
    short unk4;
    short unk6;
    short unk8;
    char padA[4];
    short h[8];  /* 0x0E height in tiles (0 = unused slot) */
    unsigned short x[8];  /* 0x1E tile x */
    unsigned short ty[8]; /* 0x2E tile y */
    unsigned short step[8]; /* 0x3E */
    short y[8];  /* 0x4E */
} MapObjs;

typedef struct {
    unsigned int tag_addr : 24;
    unsigned int len : 8;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

typedef struct {
    unsigned short x, y, w;
    short pad6;
    unsigned char u, pad9, v, padB;
    short tpage;
    short padE;
} SprDef; /* 0x10 */

int *D_8007F408; /* primitive buffer */
short D_8007F40C; /* primitive buffer index (words) */
short D_8007F364; /* current OT */
extern SprDef D_80080390[];
extern OTBUF D_8007FCBC[];

#define SetSprt func_80055D14
#define SetShadeTex func_80055C84
#define SetSemiTrans func_80055C54
#define GetClut func_80055BB4
#define AddPrim func_80055BD4
#define SetDrawMode func_80055D54
void SetSprt();
void SetShadeTex();
void SetSemiTrans();
unsigned short GetClut();
void AddPrim();
void SetDrawMode();

typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
    short unkE;
    short unk10;
    short n[8]; /* 0x12 */
    short x[8]; /* 0x22 */
    short y[8]; /* 0x32 */
} Obj42;
extern Obj42 D_800A7DC0[];

typedef struct {
    short flags;
    short unk2;
    short n[8];   /* 0x04 */
    short x[8];   /* 0x14 */
    short y[8];   /* 0x24 */
    short top[8]; /* 0x34 */
    short c0[8];  /* 0x44 */
    short z[8];   /* 0x54 */
    short c1[8];  /* 0x64 */
    short c2[8];  /* 0x74 */
    short c23[8]; /* 0x84 */
    short c4[8];  /* 0x94 */
} Obj164; /* 0xA4 */
extern Obj164 D_800A3BD0[];
extern short D_8007F630[];
short D_8007F38A; /* map height */

typedef struct {
    short x, y;
    short unk4;
    short unk6;
    short flags; /* 0x08 */
    unsigned char unkA;
    unsigned char id; /* 0x0B */
    short unkC;
    short unkE;
} RopeSeg; /* 0x10 */

typedef struct Player {
    unsigned short flags;
    char pad2[0x18];
    short unk1A;
    char pad1C[0x2C];
    int unk48;
    char pad4C[0x20];
    short unk6C;
    char pad6E[0x2A];
    short unk98;
    short unk9A;
    char pad9C[8];
    short unkA4;
    RopeSeg seg[1]; /* 0xA6 */
} Player;

typedef struct {
    short unk0;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
} Mover;

extern Player D_80081430;
extern short D_8006A0D8[]; /* sine table */
short func_80022D34(short dx, short dy);
short func_80033B88(short id, Player *p);

extern short D_800A4070[]; /* scroll x */
extern short D_800A40F8[]; /* scroll y */
extern short D_800A4030[]; /* camera x per zoom level */
extern short D_800A40B8[]; /* camera y per zoom level */
extern unsigned short D_8007F830[];

void func_80031520(short x, short y, short idx, short dy, short clut, int flags);
void func_800316F4(short, short, short, short, int);
void func_80031D7C(short, short, short, short, int);
void func_80032320(short, short, short, short);
void func_80032678(short x, short y, short top, short hgt, short idx, short arg);
void func_80033558(short x, short y, int v, short h, short t);

extern short D_8007F3D4; /* camera x */
extern short D_8007F3D6; /* camera y */

typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
    short n[8];  /* 0x0E */
    short x[8];  /* 0x1E */
    short y[8];  /* 0x2E */
    short a[8];  /* 0x3E */
    short b[8];  /* 0x4E */
} Obj62; /* 0x5E */
extern Obj62 D_800A7880[];

extern Obj164 D_800A4DC0[];
typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short pad8[3];
    short n[8]; /* 0x0E */
    short pad1E[32];
} Obj5E; /* 0x5E */
extern Obj5E D_800A8440[];
extern Obj42 D_800A8A20[];
extern Obj5E D_800A8E40[];
extern Obj5E D_800A8150[];
extern short D_8007FA30[];
extern unsigned short D_8007FF90[];
extern short D_80080190[];

void func_8002FE30(void)
{
    short i;
    short j;
    char pad[8];

    for (i = 0; i < 4; i++) {
        D_800A4DC0[i].flags = 0;
        for (j = 0; j < 8; j++) {
            D_800A4DC0[i].n[j] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        D_800A8440[i].flags = 0;
        for (j = 0; j < 8; j++) {
            D_800A8440[i].n[j] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        D_800A8A20[i].flags = 0;
        for (j = 0; j < 8; j++) {
            D_800A8A20[i].n[j] = 0;
        }
    }
    for (i = 0; i < 8; i++) {
        D_800A8E40[i].flags = 0;
        for (j = 0; j < 8; j++) {
            D_800A8E40[i].n[j] = 0;
        }
    }
    for (i = 0; i < 8; i++) {
        D_800A8150[i].flags = 0;
        for (j = 0; j < 8; j++) {
            D_800A8150[i].n[j] = 0;
        }
    }
    for (i = 0; i < 0x100; i++) {
        D_8007F830[i] = 0;
        D_8007FA30[i] = 0;
        D_8007FF90[i] = 0;
        D_80080190[i] = 0;
    }
    D_8007F830[0x10] = 3;
    D_8007F830[0x11] = 3;
    D_8007F830[0x12] = 4;
    D_8007F830[0x13] = 4;
    D_80080190[0x14] = 0xA0;
    D_80080190[0x15] = -0xA0;
    D_8007F830[0x27] = 4;
    D_8007F830[0x2F] = 4;
}

int *D_8007F418;
int D_8007F404;
short D_8007F40E;
short D_8007F410;
short D_8007F412;
short D_8007F41C;
short D_8007F41E;
short D_8007F30C;
SprDef *D_8007F414;
extern short D_8007F368;
typedef struct {
    short unk0;
    short unk2;
    short water; /* 0x04: level (bits 0-14), flag (bit 15) */
    char pad6[0x22];
} StageDef; /* 0x28 */
extern StageDef D_800696D8[];
int *func_80037ECC(char *, int);
void func_80037EEC(void *);
short func_80038DDC();

static inline short func_80030158_get(short *tbl, short k)
{
    if (k != 0 && tbl[k] == -1) {
        tbl[k] = func_80038DDC((char *)D_8007F418 + D_8007F418[k]);
    }
    return tbl[k];
}

void func_80030158(void)
{
    short tbl[256];
    short i;
    unsigned short h;

    for (i = 0; i < 256; i++) {
        tbl[i] = -1;
    }
    D_8007F418 = func_80037ECC("\\U3TRAP.BIN;1", 0);
    D_8007F404 = 0;
    for (i = 0; i < 4; i++) {
        if (D_800A4DC0[i].flags != 0) {
            D_800A4DC0[i].unk2 = func_80030158_get(tbl, (i & 1) + 0x10);
            D_8007F404 |= 1;
        }
    }
    for (i = 0; i < 16; i++) {
        if (D_800A8440[i].flags != 0) {
            D_800A8440[i].unk6 = func_80030158_get(tbl, 8);
            D_8007F404 |= 2;
        }
    }
    for (i = 0; i < 16; i++) {
        if (D_800A8A20[i].flags != 0) {
            D_800A8A20[i].unk10 = func_80030158_get(tbl, (i & 1) + 0xC);
            D_8007F404 |= 0x10;
        }
    }
    for (i = 0; i < 8; i++) {
        if (D_800A8E40[i].flags != 0) {
            D_800A8E40[i].unk6 = func_80030158_get(tbl, 8);
            D_8007F404 |= 4;
        }
    }
    for (i = 0; i < 8; i++) {
        if (D_800A8150[i].flags != 0) {
            D_800A8150[i].unk6 = func_80030158_get(tbl, 9);
            D_8007F404 |= 8;
        }
    }
    D_8007F40E = 0;
    D_8007F410 = (D_800696D8[D_8007F368].water & 0x8000) != 0;
    h = D_800696D8[D_8007F368].water & 0x7FFF;
    D_8007F41C = D_8007F41E = D_8007F412 = D_8007F30C - h;
    D_8007F414 = &D_80080390[func_80038DDC((char *)D_8007F418 + D_8007F418[D_8007F410 + 2])];
    func_80037EEC(D_8007F418);
}

/* clears a vertical run of map cells equal to idx; returns the run length */
static inline short func_800305DC_clr(short off, short y, short idx)
{
    short n;

    for (n = 0; y + n < D_8007F38A; n++) {
        if (D_8007F310[off] != 0) {
            break;
        }
        if (D_8007F318[off] != idx) {
            break;
        }
        D_8007F318[off] = 0;
        off += D_8007F388;
    }
    return n;
}

void func_800305DC(short x, int y, short idx)
{
    unsigned char *q;
    short a;
    short b;
    int c;
    short n;
    Obj62 *o;
    short xx;
    short yy;
    short ii;

    xx = x;
    yy = y;
    ii = idx;
    q = (unsigned char *)((short)(x + y * D_8007F388) + (int)D_8007F318);
    a = q[1];
    if (a == 0) {
        a = 0x100;
    }
    if (a < 0x30) {
        a = 0x30;
    }
    b = q[2] % a;
    c = q[3];
    q[3] = 0;
    q[2] = 0;
    q[1] = 0;
    n = func_800305DC_clr(x + y * D_8007F388, y, idx);
    o = &D_800A7880[ii];
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        if (c == 0) {
            c = 0x40;
        }
        o->unk4 = 0;
        o->unk8 = 0;
    }
    {
        short cc = c;
        short nn = n;
        short k;

        if (cc != 0 && cc < 0x81) {
            o->unk2 = (ii - 0x20 < 8) ? (cc * 2) : (cc * -2);
        }
        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = nn + 2;
            o->x[k] = xx;
            o->y[k] = yy - 1;
            o->a[k] = a;
            o->b[k] = b;
            if (o->unk8 < o->n[k]) {
                o->unk8 = o->n[k];
            }
        }
    }
}

extern Obj62 D_800A76C0[];
extern Obj62 D_800A66E0[];

#ifdef NON_MATCHING
/* 1 insn short: the target has a dead `addu $t6, $t0, $zero` before the loop.
 * It is not a copy of n but a second variable set to 0, which
 * reload_cse_regs turned into a copy of the register already holding 0.
 * Its uses were folded by combine (nonzero_bits = 0) after flow had run, so
 * the set stayed and took $t6 (yy moves to $t7, the mflo temp to $t8).
 * This MATCHES with `short a; a = 0;` before `b = q[2];` and
 * `if (a != 0) { o->a[0] = a; }` before the `b != 0` test. It fits the data
 * (q[1] is cleared but never read; func_800305DC has `a = q[1]`), but the
 * branch can never run, so it is left out until someone accepts it.
 * Second exact form: `a = q[1];` right after `q[1] = 0;` (cse forwards the
 * stored 0), with the same `if (a != 0)`. $t6 is written once and never read,
 * so every source form needs a variable that is always 0 at its uses. An
 * inline helper called with a constant 0 for `a` does not do it (integrate
 * folds the constant away, 8 aligned again). */
void func_80030828(short x, int y, short idx)
{
    unsigned char *q;
    unsigned char *q2;
    short off0;
    short b;
    short s;
    short ny;
    short c;
    short n;
    Obj62 *o;
    short yy;
    short ii;

    yy = y;
    ii = idx;
    off0 = x + y * D_8007F388;
    q = (unsigned char *)(off0 + (int)D_8007F318);
    q2 = (unsigned char *)(off0 + (short)D_8007F388 + (int)D_8007F318);
    b = q[2];
    s = (signed char)q2[1] * 2;
    c = q2[2];
    q2[2] = 0;
    q2[1] = 0;
    q[2] = 0;
    q[1] = 0;
    n = func_800305DC_clr(x + y * D_8007F388, y, idx);
    if (ii < 0x48) {
        o = &D_800A76C0[ii];
    } else {
        o = &D_800A66E0[ii];
    }
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        o->unk2 = 0;
        o->unk4 = 0;
        o->unkA = 0;
        o->unkC = 0x100;
        o->unk8 = 0;
        o->a[0] = 0;
        o->b[0] = 0;
    }
    {
        short k;

        if (c != 0) {
            o->unkC = c;
        }
        if (s != 0) {
            o->unk2 = s;
            o->unkA = s;
        }
        if (b != 0) {
            o->b[0] = b;
        }
        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = n + 2;
            o->x[k] = x;
            o->y[k] = yy - 1;
            if (o->a[0] != 0) {
                o->unk8 = 0;
                return;
            }
            if (o->unk8 < o->n[k]) {
                o->unk8 = o->n[k];
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8002FE30", func_80030828);
#endif

void func_80030A7C(short x, int y, short idx)
{
    unsigned char *q;
    short a;
    short b;
    short c;
    short d;
    short n;
    Obj42 *o;
    short yy;
    short ii;

    yy = y;
    ii = idx;
    q = (unsigned char *)((short)(x + y * D_8007F388) + (int)D_8007F318);
    a = q[1];
    b = q[2];
    c = q[3];
    d = q[4];
    q[1] = q[2] = q[3] = q[4] = 0;
    n = func_800305DC_clr(x + y * D_8007F388, y, idx);
    o = &D_800A7DC0[ii];
    {
        short m = n;
        short aa;
        short k;

        if (!(o->flags & 0x8000)) {
            o->flags = 0x8000;
            o->unk2 = 0x80;
            o->unk4 = 0;
            o->unk6 = 0;
            o->unk8 = 0;
            o->unkC = o->unkE = 0x10;
            o->unkA = 0;
        }
        if (o->unk8 < (m + 2) * 8) {
            o->unk8 = (m + 2) * 8;
        }
        aa = a;
        if (aa != 0 && aa < 0x81) {
            o->unk2 = aa * 2;
        }
        if (b != 0) {
            o->unkA = b;
        }
        if (c != 0) {
            o->unkC = c;
        }
        if (d != 0) {
            o->unkE = d;
        }
        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = m + 2;
            o->x[k] = x;
            o->y[k] = yy - 1;
        }
    }
}

/* The pair index (ii & 0xFE) is computed before the flags test (found with
 * decomp-permuter); computed inside the if, n and flag swap $a3/$t0. */
static inline short func_80030C8C_clr(short off, short x, short idx)
{
    short n;

    for (n = 0; x + n < (short)D_8007F388; n++) {
        if (D_8007F310[off] != 0) {
            break;
        }
        if (D_8007F318[off] != idx) {
            break;
        }
        D_8007F318[off] = 0;
        off++;
    }
    return n;
}

void func_80030C8C(short x, int y, short idx)
{
    unsigned char *q;
    short c0;
    short c1;
    short c2;
    short c3;
    short c4;
    short n;
    short flag;
    short pair;
    Obj164 *o;
    short xx;
    short yy;
    short ii;

    xx = x;
    yy = y;
    ii = idx;
    q = &D_8007F318[(short)(D_8007F388 + (x + y * D_8007F388))];
    c0 = q[0];
    if (c0 == 0) {
        c0 = 0x100;
    }
    c1 = (signed char)q[1];
    c2 = q[2];
    if (c2 < 0x10) {
        c2 = 0x10;
    }
    c3 = q[3];
    if (c3 < 0x10) {
        c3 = 0x10;
    }
    c4 = q[4];
    q[0] = q[1] = q[2] = q[3] = q[4] = 0;
    n = func_80030C8C_clr(x + y * D_8007F388, x, idx);
    flag = D_8007F310[yy * (short)D_8007F388 + xx - (short)D_8007F388] == 0;
    o = &D_800A3BD0[ii];
    pair = ii & 0xFE;
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        D_8007F630[pair] = -1;
        D_8007F630[pair + 1] = 1;
    }
    {
        short k;

        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = n;
            o->x[k] = xx;
            o->y[k] = yy;
            o->top[k] = flag;
            o->c0[k] = c0;
            o->z[k] = 0;
            o->c1[k] = c1;
            o->c2[k] = c2;
            o->c23[k] = c2 + c3;
            o->c4[k] = c4;
        }
    }
}

void func_800351C0(void *, short);
void func_800336D4(MapObjs *, short);
void func_80034A04(void *, short);
void func_80034C1C(void *, short);
void func_800343B4(void *, short, short);

void func_80030EE8(void)
{
    short i;

    for (i = 0; i < 0x100; i++) {
        if (D_80080190[i] != 0) {
            D_8007FF90[i] += D_80080190[i];
            if (D_8007FF90[i] >= 0x100) {
                D_8007FF90[i] &= 0xFF;
                if (D_80080190[i] >= 0) {
                    D_8007FA30[i] = 1;
                } else {
                    D_8007FA30[i] = -1;
                }
            } else {
                D_8007FA30[i] = 0;
            }
        }
    }
    if (D_8007F404 & 1) {
        for (i = 0; i < 4; i++) {
            if (D_800A4DC0[i].flags & 0x8000) {
                func_800351C0(&D_800A4DC0[i], i + 0x1C);
            }
        }
    }
    if (D_8007F404 & 2) {
        for (i = 0; i < 16; i++) {
            if (D_800A8440[i].flags & 0x8000) {
                func_800336D4((MapObjs *)&D_800A8440[i], i + 0x20);
            }
        }
    }
    if (D_8007F404 & 0x10) {
        for (i = 0; i < 16; i++) {
            if (D_800A8A20[i].flags & 0x8000) {
                if (i < 8) {
                    func_80034A04(&D_800A8A20[i], i + 0x30);
                } else {
                    func_80034C1C(&D_800A8A20[i], i + 0x30);
                }
            }
        }
    }
    if (D_8007F404 & 4) {
        for (i = 0; i < 8; i++) {
            if (D_800A8E40[i].flags & 0x8000) {
                func_800343B4(&D_800A8E40[i], i + 0x40, 0x18);
            }
        }
    }
    if (D_8007F404 & 8) {
        for (i = 0; i < 8; i++) {
            if (D_800A8150[i].flags & 0x8000) {
                func_800343B4(&D_800A8150[i], i + 0x48, 0x30);
            }
        }
    }
}

extern int D_800A5050[][0x600];
void func_80035E94(void *, short);
void func_800339DC(MapObjs *, short);
void func_80034E38(void *, short);
void func_80034FF0(void *, short);
void func_800346C4(void *, short, short);
void func_800348E8(void *, short, short);

void func_8003124C(void)
{
    short i;

    D_8007F40C = 0;
    D_8007F408 = D_800A5050[D_8007F364];
    if (D_8007F404 & 1) {
        for (i = 0; i < 4; i++) {
            if (D_800A4DC0[i].flags & 0x8000) {
                func_80035E94(&D_800A4DC0[i], i + 0x1C);
            }
        }
    }
    if (D_8007F404 & 2) {
        for (i = 0; i < 16; i++) {
            if (D_800A8440[i].flags & 0x8000) {
                func_800339DC((MapObjs *)&D_800A8440[i], i + 0x20);
            }
        }
    }
    if (D_8007F404 & 0x10) {
        for (i = 0; i < 16; i++) {
            if (D_800A8A20[i].flags & 0x8000) {
                if (i < 8) {
                    func_80034E38(&D_800A8A20[i], i + 0x30);
                } else {
                    func_80034FF0(&D_800A8A20[i], i + 0x30);
                }
            }
        }
    }
    if (D_8007F404 & 4) {
        for (i = 0; i < 8; i++) {
            if (D_800A8E40[i].flags & 0x8000) {
                func_800346C4(&D_800A8E40[i], i + 0x40, 0x18);
            }
        }
    }
    if (D_8007F404 & 8) {
        for (i = 0; i < 8; i++) {
            if (D_800A8150[i].flags & 0x8000) {
                func_800348E8(&D_800A8150[i], i + 0x48, 0x30);
            }
        }
    }
}

#ifdef NON_MATCHING
/* 1 insn: last addu operand order (orig `addu a0,s1,a0` for 2nd AddPrim).
 * Both AddPrim addresses are (plus base idx) at expand time; cse swaps a
 * commutative plus whose first operand has a known constant value
 * (fold_rtx), so the original's 2nd base reg was not const-known to cse.
 * That needs a join label before the 2nd address in cse1 AND cse2, with the
 * base set above it, and s0/s1 (local-alloc) need that label gone before
 * flow: a test that only cse2 can fold (then jump_optimize deletes the label).
 * This MATCHES with a variable that is 0 on both paths of the first if:
 *     c = 1; v = 0;
 *     if (flags & 1) { c = 5; v = 0; }
 * plus `ot = D_8007FCBC;` right after the 1st AddPrim (2nd one uses
 * &ot[D_8007F364]) and a test of v in or around SetDrawMode, e.g. tpage
 * argument `v ? X : D_80080390[idx].tpage`, or if (v) / else with two
 * SetDrawMode calls. cse1 loses v at the join (two sets), cse2 does not.
 * SetSemiTrans(&s, v) also gives the same code, so v may be a semi flag.
 * The v != 0 arm can never run and X is unknown, so this is left out, as for
 * the dead variable in func_80030828. */
void func_80031520(short x, short y, short idx, short dy, short clut, int flags)
{
    SPRT s;
    short c;
    SPRT *d;

    if (flags & 1) {
        c = 5;
    } else {
        c = 1;
    }
    if ((unsigned)(D_8007F40C + 8) < 0x601) {
        SetSprt(&s);
        SetShadeTex(&s, 1);
        SetSemiTrans(&s, 0);
        s.clut = GetClut(c << 4, 0x1E2);
        s.x0 = x + D_80080390[idx].x;
        s.y0 = dy + (y + D_80080390[idx].y);
        s.u0 = D_80080390[idx].u;
        s.v0 = dy + D_80080390[idx].v;
        s.w = D_80080390[idx].w;
        s.h = clut;
        d = (SPRT *)(D_8007F408 + D_8007F40C);
        *d = s;
        AddPrim(&D_8007FCBC[D_8007F364], d);
        d = (SPRT *)(D_8007F408 + (D_8007F40C += 5));
        SetDrawMode(d, 0, 0, D_80080390[idx].tpage, 0);
        AddPrim(&D_8007FCBC[D_8007F364], d);
        D_8007F40C += 3;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8002FE30", func_80031520);
#endif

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
} POLY_FT4;

typedef struct {
    short x, y, w, h;
    unsigned short u, v;
    short tpage, clut;
} SprDefS;

extern OTBUF D_8007FCB0[];
void func_80055CD4(void *);

extern short D_8007F438;
extern OTBUF D_8007FCB8[];
unsigned short func_80055B74(int, int, int, int);

/* `ot = D_8007FCBC` (a user variable set in the inner loop) is what keeps
 * loop.c from hoisting the base out of branch 1's outer loop; v = vy is the
 * extra live value behind the 0xA8 frame. */
void func_800316F4(short x, short y, short w, short h, int flags)
{
    SPRT s;
    short ty;
    short tx;
    short ux;
    short vy;
    short ub;
    short vb;
    short c;
    short n;
    short i;
    short j;
    short cw;
    short rh;
    short u;
    short v;
    SPRT *d;
    OTBUF *ot;

    if (flags & 1) {
        ub = 0x60;
        vb = 0;
        c = 0xD;
    } else {
        ub = 0;
        vb = 0;
        c = 0xE;
    }
    tx = x;
    while (tx < 0) {
        tx += 0x60;
    }
    ty = y;
    while (ty < 0) {
        ty += 0x50;
    }
    n = (short)((tx + w) / 96 - tx / 96 + 1) * (short)((ty + h) / 80 - ty / 80 + 1);
    ux = tx % 96;
    vy = ty % 80;
    tx = tx / 96;
    v = vy;
    ty = ty / 80;
    if ((unsigned)(D_8007F40C + n * 5 + 3) < 0x601) {
        SetSprt(&s);
        SetShadeTex(&s, 1);
        SetSemiTrans(&s, 0);
        s.clut = GetClut(0, c + 0x1E2);
        if (D_8007F438 != 2) {
            rh = 0x50 - vy;
            s.v0 = vb + v;
            for (j = 0; j < h; j += rh, rh = 0x50, ty++) {
                s.y0 = y + j - D_8007F3D6;
                if (j + rh < h) {
                    s.h = rh;
                } else {
                    s.h = h - j;
                }
                if (D_8007F438 && (ty & 1)) {
                    u = ux + 0x30;
                    while (u >= 0x60) {
                        u -= 0x60;
                    }
                } else {
                    u = ux;
                }
                cw = 0x60 - u;
                s.u0 = ub + u;
                for (i = 0; i < w; i += cw, cw = 0x60) {
                    s.x0 = x + i - D_8007F3D4;
                    if (i + cw < w) {
                        s.w = cw;
                    } else {
                        s.w = w - i;
                    }
                    ot = D_8007FCBC;
                    d = (SPRT *)(D_8007F408 + D_8007F40C);
                    *d = s;
                    AddPrim(&ot[D_8007F364], d);
                    D_8007F40C += 5;
                    s.u0 = ub;
                }
                s.v0 = vb;
            }
        } else {
            cw = 0x60 - ux;
            s.u0 = ub + ux;
            for (i = 0; i < w; i += cw, cw = 0x60, tx++) {
                s.x0 = x + i - D_8007F3D4;
                if (i + cw < w) {
                    s.w = cw;
                } else {
                    s.w = w - i;
                }
                if (tx & 1) {
                    v = vy + 0x28;
                    while (v >= 0x50) {
                        v -= 0x50;
                    }
                } else {
                    v = vy;
                }
                rh = 0x50 - v;
                s.v0 = vb + v;
                for (j = 0; j < h; j += rh, rh = 0x50) {
                    s.y0 = y + j - D_8007F3D6;
                    if (j + rh < h) {
                        s.h = rh;
                    } else {
                        s.h = h - j;
                    }
                    d = (SPRT *)(D_8007F408 + D_8007F40C);
                    *d = s;
                    AddPrim(&D_8007FCBC[D_8007F364], d);
                    D_8007F40C += 5;
                    s.v0 = vb;
                }
                s.u0 = ub;
            }
        }
        d = (SPRT *)(D_8007F408 + D_8007F40C);
        SetDrawMode(d, 0, 0, func_80055B74(1, 0, 0x200, 0x100), 0);
        AddPrim(&D_8007FCBC[D_8007F364], d);
        D_8007F40C += 3;
    }
}

extern OTBUF D_8007FCA8[];

/* Shaded side walls of a water block: up to four quads between the front face
 * and its 56/64 projection. ox/oy hold the camera origin; oy is reused as the
 * texture offset of the vertical walls (one pseudo, a3 in both places). */
void func_80031D7C(short x, short y, short w, short h, int flags)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short c;
    short nl;
    short nr;
    short nt;
    short nb;
    short fl;
    short fr;
    short ft;
    short fb;
    short ox;
    short oy;

    c = 0xE;
    if (flags & 1) {
        c = 0xD;
    }
    func_80055CD4(&p);
    SetShadeTex(&p, 0);
    SetSemiTrans(&p, 0);
    p.clut = GetClut(c << 4, 0x1E2);
    p.tpage = func_80055B74(0, 0, 0x200, 0);
    ox = D_800A4070[0];
    oy = D_800A40F8[0];
    nl = x - (short)(ox - 0xA0);
    nr = x + w - (short)(ox - 0xA0);
    nt = y - (short)(oy - 0x70);
    nb = y + h - (short)(oy - 0x70);
    fl = (x - ox) * 56 / 64 + 0xA0;
    fr = (x + w - ox) * 56 / 64 + 0xA0;
    ft = (y - oy) * 56 / 64 + 0x70;
    fb = (y + h - oy) * 56 / 64 + 0x70;
    p.u0 = 0;
    p.v0 = 0x40;
    p.u1 = w - 1;
    p.v1 = 0x40;
    p.u2 = 0;
    p.v2 = 0x4F;
    p.u3 = w - 1;
    p.v3 = 0x4F;
    if (nt >= 0x70 && (unsigned)(D_8007F40C + 10) < 0x601) {
        p.r0 = 0x9D;
        p.g0 = 0x9D;
        p.b0 = 0x9D;
        p.x0 = nl;
        p.y0 = nt;
        p.x1 = nr;
        p.y1 = nt;
        p.x2 = fl;
        p.y2 = ft;
        p.x3 = fr;
        p.y3 = ft;
        q = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
        *q = p;
        AddPrim(&D_8007FCA8[D_8007F364], q);
        D_8007F40C += 10;
    }
    if (nb < 0x71 && (unsigned)(D_8007F40C + 10) < 0x601) {
        p.r0 = 0x40;
        p.g0 = 0x40;
        p.b0 = 0x40;
        p.x0 = nr;
        p.y0 = nb;
        p.x1 = nl;
        p.y1 = nb;
        p.x2 = fr;
        p.y2 = fb;
        p.x3 = fl;
        p.y3 = fb;
        q = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
        *q = p;
        AddPrim(&D_8007FCA8[D_8007F364], q);
        D_8007F40C += 10;
    }
    oy = y & 0xF;
    p.u0 = oy;
    p.v0 = 0x40;
    p.u1 = oy + h - 1;
    p.v1 = 0x40;
    p.u2 = oy;
    p.v2 = 0x4F;
    p.u3 = oy + h - 1;
    p.v3 = 0x4F;
    if (nl >= 0xA0 && (unsigned)(D_8007F40C + 10) < 0x601) {
        p.r0 = 0x6E;
        p.g0 = 0x6E;
        p.b0 = 0x6E;
        p.x0 = nl;
        p.y0 = nt;
        p.x1 = nl;
        p.y1 = nb;
        p.x2 = fl;
        p.y2 = ft;
        p.x3 = fl;
        p.y3 = fb;
        q = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
        *q = p;
        AddPrim(&D_8007FCA8[D_8007F364], q);
        D_8007F40C += 10;
    }
    if (nr < 0xA1 && (unsigned)(D_8007F40C + 10) < 0x601) {
        p.r0 = 0x40;
        p.g0 = 0x40;
        p.b0 = 0x40;
        p.x0 = nr;
        p.y0 = nb;
        p.x1 = nr;
        p.y1 = nt;
        p.x2 = fr;
        p.y2 = fb;
        p.x3 = fr;
        p.y3 = ft;
        q = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
        *q = p;
        AddPrim(&D_8007FCA8[D_8007F364], q);
        D_8007F40C += 10;
    }
}


/* Water-surface strip: three 16px quads, alternating near/far edges. */
void func_80032320(short x, short y, short w, short k)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short i;
    short y0;
    short y1;
    short sx;
    short sy;
    short fx;
    short fy;
    short xr;
    short xx;
    short ax0, ay0, ax1, ay1, ax2, ay2, ax3, ay3;

    if (k < 0) {
        return;
    }
    if (k > 16) {
        k = 16;
    }
    func_80055CD4(&p);
    SetShadeTex(&p, 1);
    SetSemiTrans(&p, 0);
    p.clut = GetClut(0x70, 0x1E2);
    p.tpage = func_80055B74(0, 0, 0x200, 0);
    y0 = y - 0x10;
    y1 = y0 + k;
    p.u0 = 0;
    p.v0 = 0x50;
    p.u1 = 0xF;
    p.v1 = 0x50;
    p.u2 = 0;
    p.v2 = k + 0x4F;
    p.u3 = 0xF;
    p.v3 = k + 0x4F;
    sx = D_800A4070[0];
    fx = D_800A4070[0];
    sy = D_800A40F8[0];
    fy = D_800A40F8[0];
    for (xx = x, i = 0; i < 3; i++, xx += 16) {
        xr = xx + 16;
        if ((unsigned)(D_8007F40C + 10) < 0x601) {
            if (i & 1) {
                ax0 = ax2 = (xx - fx) * 56 / 64 + 0xA0;
                ay0 = (y0 - fy) * 56 / 64 + 0x70;
                ay2 = (y1 - fy) * 56 / 64 + 0x70;
                ax1 = ax3 = xr - (short)(sx - 0xA0);
                ay1 = y0 - (short)(sy - 0x70);
                ay3 = y1 - (short)(sy - 0x70);
            } else {
                ax0 = ax2 = xx - (short)(sx - 0xA0);
                ay0 = y0 - (short)(sy - 0x70);
                ay2 = y1 - (short)(sy - 0x70);
                ax1 = ax3 = (xr - fx) * 56 / 64 + 0xA0;
                ay1 = (y0 - fy) * 56 / 64 + 0x70;
                ay3 = (y1 - fy) * 56 / 64 + 0x70;
            }
            p.x0 = ax0;
            p.y0 = ay0;
            p.x1 = ax1;
            p.y1 = ay1;
            p.x2 = ax2;
            p.y2 = ay2;
            p.x3 = ax3;
            p.y3 = ay3;
            q = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
            *q = p;
            AddPrim(&D_8007FCB8[D_8007F364], q);
            D_8007F40C += 10;
        }
    }
}

void func_80032678(short x, short y, short top, short hgt, short idx, short arg)
{
    short n;
    short w;
    short yy;
    short k;
    short dy;

    n = D_80080390[idx].pad6;
    w = D_80080390[idx].w;
    yy = y;
    if (y < top) {
        n -= top - y;
        yy = top;
    }
    if (yy + n > top + hgt) {
        n = top + hgt - yy;
    }
    dy = yy - y;
    if (n > 0) {
        func_80031520(x - (short)(D_800A4070[0] - 0xA0), yy - (short)(D_800A40F8[0] - 0x70) - dy, idx,
                      dy, n, arg);
        func_800316F4(x, yy, w, n, arg);
        func_80031D7C(x, yy, w, n, arg);
    }
    if (D_8007F830[arg] & 4) {
        if (yy == y) {
            k = (short)(top + hgt + 0x10) - yy;
            if (k > 0) {
                func_80032320(x, yy, w, k);
            }
        }
    }
}

/* Rotating 16-slat cylinder: each visible slat is drawn as h-tall strips of
 * the 96x80 water texture, shaded by its normal. */
void func_80032880(short x, short y, short h, short v, short ang, short flags)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short vo;
    short ub;
    short vb;
    short c;
    short cx;
    short cy;
    short i;
    short a;
    short xa;
    short xb;
    short z1;
    short z2;
    short x1;
    short x3;
    short x0;
    short x2;
    short depth;
    short s;
    short nx;
    short ny;
    short col;
    short ucol;
    short vt;
    short row;
    short j;
    short rh;
    short yy;
    short y0;
    short y1;
    short y2;
    short y3;
    short u;

    if (flags & 1) {
        ub = 0x60;
        vb = 0;
        c = 0xD;
    } else {
        ub = 0;
        vb = 0;
        c = 0xE;
    }
    func_80055CD4(&p);
    SetShadeTex(&p, 0);
    SetSemiTrans(&p, 0);
    p.clut = GetClut(0, c + 0x1E2);
    p.tpage = func_80055B74(1, 0, 0x200, 0x100);
    cx = D_800A4070[0];
    cy = D_800A40F8[0];
    vo = v;
    x += 0x18;
    while ((unsigned short)v >= 0x50) {
        if (v >= 0) {
            v %= 0x50;
        } else {
            v += 0x50;
        }
    }
    for (i = 0; i < 16; i++) {
        a = ang + i * 64;
        xa = x + D_8006A0D8[(a - 0x100) & 0x3FF] * 24 / 1024;
        z1 = (D_8006A0D8[a & 0x3FF] >> 4) + 0x3C0;
        xb = x + D_8006A0D8[(a - 0xC0) & 0x3FF] * 24 / 1024;
        z2 = (D_8006A0D8[(a + 0x40) & 0x3FF] >> 4) + 0x3C0;
        x0 = x2 = ((xa - cx) * z1 >> 10) + 0xA0;
        x1 = x3 = ((xb - cx) * z2 >> 10) + 0xA0;
        depth = ((z1 + z2) >> 6) + 3;
        if (x0 < x1) {
            nx = D_8006A0D8[(a - 0xE0) & 0x3FF];
            ny = -D_8006A0D8[(a + 0x20) & 0x3FF];
            s = -(nx * 373 + ny * 592) / 1024;
            if (s < 0) {
                s = 0;
            }
            col = s / 8 + 0x40;
            p.r0 = col;
            p.g0 = col;
            p.b0 = col;
            ucol = (i & 7) * 12;
            vt = v;
            if (D_8007F438 == 2 && (i & 8)) {
                vt += 0x28;
                while (vt >= 0x50) {
                    vt -= 0x50;
                }
            }
            if (vo >= 0) {
                row = vo / 80;
            } else {
                row = (vo - 0x4F) / 80;
            }
            for (j = 0; j < h; j += rh, vt = 0) {
                rh = 0x50 - vt;
                if (j + rh > h) {
                    rh = h - j;
                }
                yy = y + j;
                y0 = ((yy - cy) * z1 >> 10) + 0x70;
                y1 = ((yy - cy) * z2 >> 10) + 0x70;
                y2 = ((yy + rh - cy) * z1 >> 10) + 0x70;
                y3 = ((yy + rh - cy) * z2 >> 10) + 0x70;
                if ((unsigned)(D_8007F40C + 10) >= 0x601) {
                    break;
                }
                p.x0 = x0;
                p.y0 = y0;
                p.x1 = x1;
                p.y1 = y1;
                p.x2 = x2;
                p.y2 = y2;
                p.x3 = x3;
                p.y3 = y3;
                if (D_8007F438 == 1 && (row & 1)) {
                    u = ucol + 0x30;
                    while (u >= 0x60) {
                        u -= 0x60;
                    }
                } else {
                    u = ucol;
                }
                p.u0 = ub + u;
                p.v0 = vb + vt;
                p.u1 = ub + u + 0xB;
                p.v1 = vb + vt;
                p.u2 = ub + u;
                p.v2 = vb + vt + rh - 1;
                p.u3 = ub + u + 0xB;
                p.v3 = vb + vt + rh - 1;
                q = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
                *q = p;
                row++;
                AddPrim(&D_8007FC30[D_8007F364].ot[depth], q);
                D_8007F40C += 10;
            }
        }
    }
}

/* ang is an int; only the cos index narrows it to short. With a short ang the
 * s-registers of x/ang/sx rotate (found with decomp-permuter). */
void func_80032EF8(short x, short y, int ang, short idx, short shade)
{
    POLY_FT4 p;
    POLY_FT4 *q;
    short x0, x1, x2, x3;
    short y0, y2;
    short sx;
    short sy;
    SprDefS *d;
    short s;
    short ny;
    short c;
    short cu;
    short cv;

    if ((unsigned)(D_8007F40C + 10) < 0x601) {
        sx = D_800A4070[0];
        sy = D_800A40F8[0];
        func_80055CD4(&p);
        SetShadeTex(&p, 0);
        SetSemiTrans(&p, 0);
        d = (SprDefS *)&D_80080390[idx];
        p.r0 = shade;
        p.g0 = shade;
        p.b0 = shade;
        p.clut = d->clut;
        p.tpage = d->tpage;
        cu = d->u + d->w / 2;
        cv = d->v + d->h / 2;
        s = D_8006A0D8[ang & 0x3FF] / 32;
        c = D_8006A0D8[((short)ang + 0x100) & 0x3FF] / 32;
        p.u0 = cu - s;
        p.v0 = cv - c;
        p.u1 = cu + c;
        p.v1 = cv - s;
        p.u2 = cu - c;
        p.v2 = cv + s;
        p.u3 = cu + s;
        p.v3 = cv + c;
        x0 = x - sx + 0xA0;
        x1 = x - sx + 0xCE;
        x2 = (x - sx) * 58 / 64 + 0xA0;
        x3 = (x + 0x2E - sx) * 58 / 64 + 0xA0;
        y0 = y - sy + 0x70;
        y2 = (y - sy) * 58 / 64 + 0x70;
        p.y1 = p.y0 = y0;
        p.y3 = p.y2 = y2;
        p.x0 = x0;
        p.x1 = x1;
        p.x2 = x2;
        p.x3 = x3;
        q = (POLY_FT4 *)(D_8007F408 + D_8007F40C);
        *q = p;
        AddPrim(&D_8007FCB0[D_8007F364], q);
        D_8007F40C += 10;
    }
}

void func_800331FC(short x, short y, int v, short h, short t)
{
    int row;
    short r;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += D_8007F388 * row;
    p = D_8007F310 + x;
    q = D_8007F318 + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = D_80069688[t + (y & 7)];
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)D_8007F388;
    q += (short)D_8007F388;
    if (row + 1 >= h) {
        return;
    }
    if (row + 1 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 8;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)D_8007F388;
    q += (short)D_8007F388;
    if (row + 2 >= h) {
        return;
    }
    if (row + 2 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 8;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)D_8007F388;
    q += (short)D_8007F388;
    if (row + 3 >= h) {
        return;
    }
    if (row + 3 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = D_80069694[t + (y & 7)];
        if (D_80069694[y & 7] != 0) {
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
        }
    }
}

/* 4 insns differ: the original looks like a fully unrolled 4-iteration loop
 * (r = row + i); our cse uses r instead of row for row + 1. */
void func_800333D4(short x, short y, short h, short unused)
{
    int row;
    short r;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += D_8007F388 * row;
    p = D_8007F310 + x;
    q = D_8007F318 + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)D_8007F388;
    q += (short)D_8007F388;
    r = row + 1;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)D_8007F388;
    q += (short)D_8007F388;
    r = row + 2;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)D_8007F388;
    q += (short)D_8007F388;
    r = row + 3;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
}

/* Logic/structure match; register allocation of y vs (y >> 3) is swapped
 * (orig: row in $a1, y copy in $t2), 13 insns differ. */
void func_80033558(short x, short y, int v, short h, short t)
{
    int row;
    short r;
    short i;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += D_8007F388 * row;
    p = D_8007F310 + x;
    q = D_8007F318 + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = D_800696A0[t + (y & 7)];
        q[0] = q[1] = q[2] = v;
    }
    p += (short)D_8007F388;
    q += (short)D_8007F388;
    for (i = 0; i < 5; i++) {
        if (++r >= h) {
            return;
        }
        if (r >= 0) {
            p[0] = p[1] = p[2] = 8;
            q[0] = q[1] = q[2] = v;
        }
        p += (short)D_8007F388;
        q += (short)D_8007F388;
    }
    if (++r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = D_800696AC[t + (y & 7)];
        if (D_800696AC[y & 7] != 0) {
            q[0] = q[1] = q[2] = v;
        }
    }
}

void func_800336D4(MapObjs *o, short id)
{
    short i;
    short off;
    short yy;
    short h;

    if ((short)o->flags >= 0) {
        o->unk4 += o->flags;
        if (o->unk4 & 0xFF00) {
            o->unk4 &= 0xFF;
            for (i = 0; i < 8; i++) {
                if (o->h[i] != 0) {
                    o->y[i]--;
                    if (o->y[i] < 0) {
                        o->y[i] = o->step[i] - 1;
                    }
                    off = o->x[i] + o->ty[i] * D_8007F388;
                    h = o->h[i];
                    for (yy = o->y[i] - 0x18; yy < h * 8; yy += o->step[i]) {
                        func_800331FC(off, yy, id, h, 0);
                    }
                }
            }
            D_8007F630[id] = -1;
        } else {
            D_8007F630[id] = 0;
        }
    } else {
        o->unk4 -= o->flags;
        if (o->unk4 & 0xFF00) {
            o->unk4 &= 0xFF;
            for (i = 0; i < 8; i++) {
                if (o->h[i] != 0) {
                    o->y[i]++;
                    if (o->y[i] >= (short)o->step[i]) {
                        o->y[i] = 0;
                    }
                    off = o->x[i] + o->ty[i] * D_8007F388;
                    h = o->h[i];
                    for (yy = o->y[i] - 0x18; yy < h * 8; yy += o->step[i]) {
                        func_800331FC(off, yy, id, h, 1);
                    }
                }
            }
            D_8007F630[id] = 1;
        } else {
            D_8007F630[id] = 0;
        }
    }
}

void func_800339DC(MapObjs *o, short arg1)
{
    short i;
    short f;
    short px;
    short py;
    short sy;
    short hh;
    short yy;
    unsigned short h;

    f = o->flags >> 15;
    for (i = 0; i < 8; i++) {
        h = o->h[i];
        if (o->h[i] != 0) {
            px = o->x[i] * 8;
            py = o->ty[i] * 8;
            if (D_8007F3D4 < px + 0x45 && !(px - 0x15 > D_8007F3D4 + 0x140)) {
                yy = o->y[i] + (short)(f - 0x18);
                hh = h << 3;
                for (; yy < hh + 0x10; yy += o->step[i]) {
                    sy = py + yy;
                    if (sy + 0x27 > D_8007F3D6 && !(sy - 0xF > D_8007F3D6 + 0xE0)) {
                        func_80032678(px, sy, py, hh, o->unk6, arg1);
                    }
                }
            }
        }
    }
}

short func_80033B88(short id, Player *p)
{
    int sum;
    short i;
    RopeSeg *r;
    short a;

    if ((p->unk6C & 0xC000) != 0xC000) {
        return 0;
    }
    sum = 0;
    r = p->seg;
    for (i = 0; i <= p->unkA4; i++) {
        if (r->id == id) {
            if (i == 0) {
                a = func_80022D34(r[1].x - r->x, r[1].y - r->y);
                sum += D_8006A0D8[(a - 0x100) & 0x3FF];
                if (r->flags & 0x8000) {
                    a = (r->flags & 0xFF) * 4;
                    if (r->flags & 0x2000) {
                        a -= 0x100;
                    } else {
                        a += 0x100;
                    }
                    sum += D_8006A0D8[a & 0x3FF];
                }
            } else if (r->flags & 0x8000) {
                a = func_80022D34(r[1].x - r->x, r[1].y - r->y);
                sum += D_8006A0D8[(a - 0x100) & 0x3FF];
                a = func_80022D34(r[-1].x - r->x, r[-1].y - r->y);
                sum += D_8006A0D8[(a - 0x100) & 0x3FF];
            }
        }
        r++;
    }
    if (sum == 0) {
        return 0;
    }
    i = p->unk98 - p->unk9A - 4;
    if (i < 0) {
        i = 0;
    }
    if (i >= 0x20) {
        i = 0x20;
    }
    return sum * i / 1024;
}

void func_80033DEC(Mover *o, short id, short target)
{
    Player *p;
    short a;
    short d;
    short s;
    short ny;
    RopeSeg *r;

    p = &D_80081430;
    if (p->unk1A == id && (p->flags & 0x1002)) {
        o->unk2 += 8 + (p->unk48 >> 3);
        if ((p->unk6C & 0xC000) == 0xC000) {
            r = &p->seg[p->unkA4];
            a = func_80022D34(r[0].x - r[1].x, r[0].y - r[1].y);
            s = D_8006A0D8[(a - 0x100) & 0x3FF];
            d = p->unk98 - p->unk9A - 4;
            if (d < 0) {
                d = 0;
            }
            if (d >= 0x20) {
                d = 0x20;
            }
            o->unk2 += s * d / 1024;
        }
    }
    o->unk2 += func_80033B88(id, p);
    if (o->unk2 > target) {
        o->unk2 -= 2;
        if (o->unk2 < target) {
            o->unk2 = target;
        }
    } else if (o->unk2 < target) {
        o->unk2 += 2;
        if (o->unk2 > target) {
            o->unk2 = target;
        }
    }
    if (o->unk2 < -o->unkC) {
        o->unk2 = -o->unkC;
    }
    if (o->unk2 > o->unkC) {
        o->unk2 = o->unkC;
    }
}

void func_80034010(MapObjs *o, short v, short y, short y2, short clear, short yofs)
{
    short i;
    int f;
    short yy;
    short tx;
    short h;

    f = o->unk8;
    for (i = 0; i < 8; i++) {
        if (o->h[i] == 0) {
            continue;
        }
        o->y[i] = y;
        tx = o->x[i] + o->ty[i] * D_8007F388;
        h = o->h[i];
        if (f != 0) {
            if (clear) {
                func_800333D4(tx, y2 - yofs, h, 0);
            }
            func_800331FC(tx, y - yofs, v, h, 0);
        } else {
            for (yy = y - yofs; yy < h * 8; yy += o->step[i]) {
                if (clear) {
                    func_800333D4(tx, y2 + (yy - y), h, 0);
                }
                func_800331FC(tx, yy, v, h, 0);
            }
        }
    }
}

void func_80034220(MapObjs *o, short v, short y, short y2, short clear, short yofs)
{
    short i;
    short j;
    short r;
    int row;
    short tx;
    short h;
    unsigned short w;
    unsigned char *p;
    unsigned char *q;

    for (i = 0; i < 8; i++) {
        if (o->h[i] == 0) {
            continue;
        }
        o->y[i] = y;
        tx = o->x[i] + o->ty[i] * D_8007F388;
        w = D_8007F388;
        h = o->h[i];
        if (clear) {
            short off;

            row = (short)(y2 - yofs) >> 3;
            off = tx + w * row;
            p = D_8007F310 + off;
            q = D_8007F318 + off;
            r = row;
            for (j = 0; j < 7; j++) {
                if (r >= h) {
                    break;
                }
                if (r >= 0) {
                    p[0] = p[1] = p[2] = 0;
                    q[0] = q[1] = q[2] = 0;
                }
                r++;
                p += (short)D_8007F388;
                q += (short)D_8007F388;
            }
        }
        func_80033558(tx, y - yofs, v, h, 0);
    }
}
