#include "common.h"

typedef struct {
    unsigned char minute, second, sector, track;
} CdlLOC;

typedef struct Player {
    char pad0[0x1A8];
    int unk1A8;  /* score, capped 999999 */
    short unk1AC; /* capped 99 */
} Player;

typedef struct {
    unsigned int tag_addr : 24;
    unsigned int len : 8;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

extern short D_8006AA5C[];
extern unsigned char D_800AAA28[][40];
unsigned short D_8007F31E;
extern char *D_8006AB90[];
extern unsigned char D_8006ABA4[][2];
extern int D_8006ABB0[];
int D_8007F478;
extern unsigned short D_8007F342;
extern short D_8007F360;
extern unsigned char D_8007F362;
extern short D_8007F366;
extern short D_8007F36A;
extern short D_800AAA10[];

short D_8007F2D0;
short D_8007F2D4[3];
short D_8007F448;
short D_8007F44A;
short D_8007F460;
int *D_8007F468;
short D_8007F46C;
short D_8007F46E;
short D_8007F470;
char *D_8007F474;
extern int D_8006AA34[];
extern int D_8006AA44[];
extern short D_8006AA54[];
extern char D_800AB0F0[];
int *func_80037ECC();

typedef struct {
    short left, right;
} SpuVolume;

typedef struct {
    unsigned long voice;
    unsigned long mask;
    SpuVolume volume;
    SpuVolume volmode;
    SpuVolume volumex;
    unsigned short pitch;
    unsigned short note;
    unsigned short sample_note;
    short envx;
    unsigned long addr;
    unsigned long loop_addr;
    long a_mode;
    long s_mode;
    long r_mode;
    unsigned short ar;
    unsigned short dr;
    unsigned short sr;
    unsigned short rr;
    unsigned short sl;
    unsigned short adsr1;
    unsigned short adsr2;
} SpuVoiceAttr;

typedef struct {
    short bank;  /* index into D_800AAC70 (SPU address table) */
    short prio;
    short note;
    short vol;
} SeEntry;

extern SeEntry D_8006AA78[];
extern unsigned long D_800AAC70[];
short D_8007F482;
short D_8007F496;
short D_8007F498[2];
int D_8007F484;
int D_8007F488;
int D_8007F48C;
extern char D_800107B8[];
extern char D_800AACD0[];
short D_8007F49C[2];

typedef struct {
    char s[18];
} McPrefix;
extern unsigned char D_800B30F0[];
extern unsigned char D_8006AE84[];
int D_8007F47C;
short D_8007F480;
int D_8007F490;
short D_8007F494;
short D_8007F4A0;
short D_8007F4A2;
short D_8007F4A6;
short D_8007F4A8;
int D_8007F4AC;
int D_8007F4B0;
int D_8007F4B4;
int D_8007F4B8;
int D_8007F4BC;
int D_8007F4C0;
int D_8007F4C4;
int D_8007F4C8;
short D_8007F4CC;

void func_800396C8(unsigned char *p)
{
    short t;

    p[0] = D_8007F362;
    if (D_8007F36A < 30) {
        p[1] = 0xFF;
    } else {
        p[1] = 10;
    }
    p[2] = D_8007F366 / 10;
    p[3] = D_8007F366 % 10;
    if (D_8007F36A < 30) {
        p[4] = 0xFF;
    } else {
        p[4] = 11;
    }
    t = D_8007F360 * 100 / 60;
    p[5] = t / 10;
    p[6] = t % 10;
}

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE;

extern DR_MODE D_800AAC58[];
extern SPRT D_800AA4E8[];
extern SPRT D_800AA510[];
extern SPRT D_800AA6C8[];
extern SPRT D_800AA4C0[];
extern SPRT D_800AA498[];
extern SPRT D_800AA830[][12];
short D_8007F308;
unsigned char D_8007F44C[4];
unsigned char D_8007F450[8];
unsigned char D_8007F458[8];
extern unsigned char D_8006AA24[];
typedef struct {
    short unk0;
    char pad2[0x26];
} StageDef; /* 0x28 */
extern StageDef D_800696D8[];
extern short D_8007F368;

static inline void func_80039800_sprt(SPRT *p, short x, short y, short w, short h, unsigned short u,
                                      unsigned short v, short clut)
{
    p->len = 4;
    p->code = 0x64;
    func_80055C84(p, 1);
    func_80055C54(p, 0);
    p->x0 = x;
    p->y0 = y;
    p->u0 = u;
    p->v0 = v;
    p->w = w;
    p->h = h;
    p->clut = D_8007F31E + clut;
}

static inline void func_80039800_glyph(unsigned char *dst, unsigned short c)
{
    RECT r;
    unsigned char buf[0x30];
    short i;
    short j;
    short odd;

    odd = c & 1;
    r.x = ((c & 0xF) * 10) / 4 + 0x140;
    r.y = (c & 0xF0) >> 1;
    r.w = 3;
    r.h = 8;
    func_8005317C(&r, buf);
    func_80052E70(0);
    for (j = 0; j < 0x30; j += 6) {
        for (i = 0; i < 5; i++) {
            *dst++ = buf[j + i + odd];
        }
    }
}

static inline void func_80039800_num(short n)
{
    RECT r;
    char work[0xA0];
    unsigned char a[4];
    unsigned char b[4];

    a[0] = a[1] = a[2] = a[3] = 0xFE;
    b[0] = b[1] = b[2] = b[3] = 0xFF;
    if (n < 10) {
        b[2] = 0xD;
        b[3] = n;
    } else {
        b[1] = 0xD;
        b[2] = n / 10;
        b[3] = n % 10;
    }
    r.x = 0x176;
    r.y = 0x18;
    r.w = 0;
    r.h = 8;
    func_800392E8(a, b, 4, work, &r);
    func_80052E70(0);
}

void func_80039800(void)
{
    short i;
    short j;

    for (i = 0; i < 2; i++) {
        func_80055D54(&D_800AAC58[i], 0, 0, D_8007F308, 0);
        func_80039800_sprt(&D_800AA4E8[i], 0x28, 0x40, 0x14, 8, 0xB0, 0, 3);
        func_80039800_sprt(&D_800AA510[i], 0x3C, 0x40, 0x3C, 8, 0xC4, 0, 1);
        func_80039800_sprt(&D_800AA6C8[i], 0xD2, 0x40, 0x46, 8, 0xB0, 8, 1);
        func_80039800_sprt(&D_800AA4C0[i], 0xF0, 0x90, 0x28, 8, 0xB0, 0x18, 1);
        func_80039800_sprt(&D_800AA498[i], 0xF0, 0x98, 0x28, 8, 0xD8, 0x18, 5);
        for (j = 0; j < 12; j++) {
            (D_800AA830[i] + j)->len = 4;
            (D_800AA830[i] + j)->code = 0x64;
            (D_800AA830[i] + j)->w = 16;
            (D_800AA830[i] + j)->h = 16;
            func_80055C84(&D_800AA830[i][j], 1);
            func_80055C54(&D_800AA830[i][j], 0);
            D_800AA830[i][j].y0 = 0x68;
        }
    }
    for (i = 0; i < 8; i++) {
        D_8007F450[i] = 0xFE;
    }
    for (i = 0; i < 8; i++) {
        D_8007F458[i] = 0xFE;
    }
    for (i = 0; i < 4; i++) {
        D_8007F44C[i] = 0xFE;
    }
    for (i = 0; i < 14; i++) {
        func_80039800_glyph(D_800AAA28[i], D_8006AA24[i]);
    }
    func_80039800_num(D_800696D8[D_8007F368].unk0);
    D_8007F44A = 0;
}

extern Player D_80081430;
short D_8007F364;
extern OTBUF D_8007FD68[];
extern unsigned char D_800AA5D8[];
extern unsigned char D_800AA6F0[];
extern unsigned char D_800AA538[];

static inline void func_80039E00_lives(unsigned char *dst, short n)
{
    short i;

    if (n < 5) {
        for (i = 0; i < 4; i++) {
            if (i + n >= 4) {
                dst[i] = 12;
            } else {
                dst[i] = 0xFF;
            }
        }
    } else if (n < 10) {
        dst[0] = 0xFF;
        dst[1] = 0xFF;
        dst[2] = 12;
        dst[3] = n;
    } else {
        dst[0] = 0xFF;
        dst[1] = 12;
        dst[2] = n / 10;
        dst[3] = n % 10;
    }
}

#ifdef NON_MATCHING
/* 20 insns: orig stores .w through the u0 address without reloading
 * D_8007F364 (one reload only, before the v0 store). */
void func_80039E00(void)
{
    unsigned char score[8];
    unsigned char time[8];
    unsigned char lives[8];
    RECT r;
    short i;
    short x;
    unsigned short c;

    func_80039520(score, D_80081430.unk1A8);
    func_800396C8(time);
    func_80039E00_lives(lives, D_80081430.unk1AC);
    r.x = 0x171;
    r.y = 0;
    r.w = 0;
    r.h = 8;
    func_800392E8(D_8007F450, score, 6, D_800AA5D8, &r);
    r.x = 0x16C;
    r.y = 8;
    r.w = 0;
    r.h = 8;
    func_800392E8(D_8007F458, time, 7, D_800AA6F0, &r);
    r.x = 0x16C;
    r.y = 0x18;
    r.w = 0;
    r.h = 8;
    func_800392E8(D_8007F44C, lives, 4, D_800AA538, &r);
    if (*(short *)&D_8007F362 == 0 && D_8007F366 < 30) {
        D_800AA6C8[D_8007F364].clut = D_8007F31E + 2;
    } else {
        D_800AA6C8[D_8007F364].clut = D_8007F31E + 3;
    }
    if (D_8007F44A != 0) {
        if ((D_8007F44A & 0x8020) != 0x8020) {
            x = 0xA0 - D_8007F448 / 2;
            for (i = 0; i < D_8007F460; i++) {
                c = D_800AAA10[i];
                if (c & 0xFF) {
                    if (c & 0x8000) {
                        D_800AA830[D_8007F364][i].u0 = (c & 0xF) << 4;
                        D_800AA830[D_8007F364][i].w = 16;
                        D_800AA830[D_8007F364][i].v0 = (c >> 4 << 4) - 0x40;
                    } else {
                        D_800AA830[D_8007F364][i].u0 = (c & 0xF) * 12;
                        D_800AA830[D_8007F364][i].w = 12;
                        D_800AA830[D_8007F364][i].v0 = (c >> 4 << 4) - 0x80;
                    }
                    D_800AA830[D_8007F364][i].x0 = x;
                    D_800AA830[D_8007F364][i].clut = D_8007F31E + ((c & 0xF00) >> 8);
                    func_80055BD4(&D_8007FD68[D_8007F364], &D_800AA830[D_8007F364][i]);
                }
                if (c & 0x8000) {
                    x += 16;
                } else {
                    x += 12;
                }
            }
        }
        if (!(--D_8007F44A & 0x7FFF)) {
            D_8007F44A = 0;
        }
    }
    func_80055BD4(&D_8007FD68[D_8007F364], &D_800AA4E8[D_8007F364]);
    func_80055BD4(&D_8007FD68[D_8007F364], &D_800AA510[D_8007F364]);
    func_80055BD4(&D_8007FD68[D_8007F364], &D_800AA6C8[D_8007F364]);
    func_80055BD4(&D_8007FD68[D_8007F364], &D_800AA4C0[D_8007F364]);
    func_80055BD4(&D_8007FD68[D_8007F364], &D_800AA498[D_8007F364]);
    func_80055BD4(&D_8007FD68[D_8007F364], &D_800AAC58[D_8007F364]);
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800396C8", func_80039E00);
#endif

void func_8003A348(unsigned char *dst, unsigned short c)
{
    RECT r;
    unsigned char buf[0x30];
    short i;
    short j;
    short odd;

    odd = c & 1;
    r.x = ((c & 0xF) * 10) / 4 + 0x140;
    r.y = (c & 0xF0) >> 1;
    r.w = 3;
    r.h = 8;
    func_8005317C(&r, buf);
    func_80052E70(0);
    for (j = 0; j < 0x30; j += 6) {
        for (i = 0; i < 5; i++) {
            *dst++ = buf[j + i + odd];
        }
    }
}

void func_8003A43C(SPRT *p, short x, short y, short w, short h, unsigned short u, unsigned short v, short clut)
{
    p->len = 4;
    p->code = 0x64;
    func_80055C84(p, 1);
    func_80055C54(p, 0);
    p->u0 = u;
    p->v0 = v;
    p->x0 = x;
    p->y0 = y;
    p->w = w;
    p->h = h;
    p->clut = D_8007F31E + clut;
}

void func_8003A4F8(short idx, unsigned char *dst, short stride)
{
    unsigned char *src;
    short i;

    if (idx >= 0) {
        src = D_800AAA28[idx];
        for (i = 0; i < 8; i++) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = src[3];
            dst[4] = src[4];
            dst += stride;
            src += 5;
        }
    } else {
        for (i = 0; i < 8; i++) {
            dst[0] = dst[1] = dst[2] = dst[3] = dst[4] = 0;
            dst += stride;
        }
    }
}

void func_8003A5D8(unsigned char *dst, short n)
{
    short i;

    if (n < 5) {
        for (i = 0; i < 4; i++) {
            if (i + n >= 4) {
                dst[i] = 12;
            } else {
                dst[i] = 0xFF;
            }
        }
    } else if (n < 10) {
        dst[0] = 0xFF;
        dst[1] = 0xFF;
        dst[2] = 12;
        dst[3] = n;
    } else {
        dst[0] = 0xFF;
        dst[1] = 12;
        dst[2] = n / 10;
        dst[3] = n % 10;
    }
}

void func_8003A6AC(short n)
{
    RECT r;
    char work[0xA0];
    unsigned char a[4];
    unsigned char b[4];

    a[0] = a[1] = a[2] = a[3] = 0xFE;
    b[0] = b[1] = b[2] = b[3] = 0xFF;
    if (n < 10) {
        b[2] = 0xD;
        b[3] = n;
    } else {
        b[1] = 0xD;
        b[2] = n / 10;
        b[3] = n % 10;
    }
    r.x = 0x176;
    r.y = 0x18;
    r.h = 8;
    r.w = 0;
    func_800392E8(a, b, 4, work, &r);
    func_80052E70(0);
}

void func_8003A78C(Player *p, short n)
{
    short v;

    func_8003AD78(0x13);
    v = n + p->unk1AC;
    if (v >= 100) {
        v = 99;
    }
    p->unk1AC = v;
}

void func_8003A7EC(Player *p, short n)
{
    int v;

    if (!(D_8007F342 & 0x100)) {
        v = n + p->unk1A8;
        if (v > 999999) {
            v = 999999;
        }
        p->unk1A8 = v;
    }
}

void func_8003A83C(unsigned short *src, short n, short a2)
{
    short i;
    short w;
    unsigned short c;

    w = 0;
    if (n >= 12) {
        n = 12;
    }
    for (i = 0; i < n; i++) {
        c = src[i];
        D_800AAA10[i] = c;
        if (c & 0x8000) {
            w += 16;
        } else {
            w += 12;
        }
    }
    D_8007F460 = n;
    D_8007F448 = w;
    D_8007F44A = a2;
}

INCLUDE_RODATA("asm/nonmatchings/code_800396C8", D_800107B8);

void func_8003A8D4(void)
{
    unsigned char mix[4];
    int *p;
    int base;
    short i;

    D_8007F468 = 0;
    D_8007F2D0 = 0;
    D_8007F494 = 0;
    D_8007F46C = 0;
    D_8007F488 = 0;
    func_8005E1C4();
    mix[0] = mix[2] = 0x80;
    mix[1] = mix[3] = 0;
    func_800564EC(mix);
    func_80060A34(0, 0, 1);
    func_80060A34(0, 1, 0);
    func_80061634(0, 0x64, 0x64);
    p = func_80037ECC(D_800107B8, 0);
    D_8007F482 = p[0] / 4 - 1;
    if (D_8007F482 >= 25) {
        func_80013AF8();
    }
    base = p[0];
    D_8007F48C = p[D_8007F482] - base - D_8007F482 * 64 + 0x40;
    D_8007F484 = func_8005B034(D_8007F48C);
    if (D_8007F484 == -1) {
        func_80013AF8();
    }
    for (i = 0; i <= D_8007F482; i++) {
        D_800AAC70[i] = D_8007F484 + p[i] - base - i * 64 + 0x40;
    }
    for (i = 0; i < D_8007F482; i++) {
        if ((int)(D_800AAC70[i + 1] - D_800AAC70[i]) > 0) {
            func_8005C634(D_800AAC70[i]);
            func_8005C5D4((char *)p + p[i] + 0x40, D_800AAC70[i + 1] - D_800AAC70[i]);
            func_8005C694(1);
        }
    }
    func_80037EEC(p);
    for (i = 0; i < 2; i++) {
        D_8007F49C[i] = D_8007F498[i] = 0;
    }
    D_8007F496 = 0;
    func_80066944(0x16);
    func_80061744(D_800AACD0, 1, 1);
    func_80061964(0x1000);
    func_80061204();
    func_80062CD4(0);
    func_80062E54(0);
    func_80062254(0);
    func_80062EB4();
    func_80060EC4(0, 0);
    func_80062C44(0, 0);
}

void func_8003ABC8(short n)
{
    int *p;
    char *q;

    if (D_8007F468 != 0) {
        D_8007F46C = 1;
        func_80062E94();
        func_80060EC4(0, 0);
        func_800615D4(D_8007F470);
        func_8005DF10(D_8007F470);
        func_80066974(D_8007F46E);
        D_8007F468 = 0;
        D_8007F2D0 = 0;
        D_8007F46C = 0;
    }
    if (n < 0) {
        D_8007F494 = -1;
        return;
    }
    p = func_80037ECC(D_8006AA44[n], D_800AB0F0);
    D_8007F468 = p;
    q = (char *)p + p[0];
    D_8007F474 = (char *)p + p[1];
    D_8007F46E = func_80037ADC(D_8006AA34[n], q);
    D_8007F470 = func_8005E4E4(D_8007F474, D_8007F46E);
    func_80062CD4(D_8006AA54[n]);
    func_80062E54(0);
    func_80062254(0);
    if (D_8006AA54[n] != 0) {
        D_8007F2D0 = 0x5A;
        func_80062EB4();
    } else {
        D_8007F2D0 = 0;
        func_80062E94();
    }
    func_80060EC4(0, 0);
    func_80062C44(0, 0);
    func_80060E74(0x7F, 0x7F);
    func_80061B44(0, 0x61, 0x61);
    func_80060894(D_8007F470, 1, 0);
    D_8007F46C = 0;
    D_8007F494 = n;
}

void func_8003AD78(short id)
{
    SpuVoiceAttr attr;
    short i;
    short bank;
    short best;
    short bi;
    short v;

    if (D_8007F46C != 0) {
        return;
    }
    if (id == 13) {
        for (i = 0; i < 2; i++) {
            v = i + 0x16;
            if (D_8007F498[i] == 12) {
                func_8005C354(0, 1 << v);
            }
        }
        return;
    }
    bank = D_8006AA78[id].bank;
    if (bank <= 0) {
        return;
    }
    if (bank >= D_8007F482) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (D_8007F498[D_8007F496] == id) {
            break;
        }
        if (++D_8007F496 >= 2) {
            D_8007F496 = 0;
        }
    }
    if (i >= 2) {
        for (i = 0; i < 2; i++) {
            if (func_8005C514(1 << (short)(D_8007F496 + 0x16)) != 1) {
                break;
            }
            if (++D_8007F496 >= 2) {
                D_8007F496 = 0;
            }
        }
        if (i >= 2) {
            best = 0xFF;
            bi = 0;
            for (i = 0; i < 2; i++) {
                if (D_8007F49C[D_8007F496] < best) {
                    best = D_8007F49C[D_8007F496];
                    bi = D_8007F496;
                }
                if (++D_8007F496 >= 2) {
                    D_8007F496 = 0;
                }
            }
            if (best > D_8006AA78[id].prio) {
                return;
            }
            D_8007F496 = bi;
        }
    }
    D_8007F498[D_8007F496] = id;
    D_8007F49C[D_8007F496] = D_8006AA78[id].prio;
    attr.voice = 1 << (short)(D_8007F496 + 0x16);
    attr.mask = 0;
    attr.volume.left = attr.volume.right = D_8006AA78[id].vol;
    attr.volmode.left = attr.volmode.right = 0;
    attr.volumex.left = attr.volumex.right = 0;
    attr.pitch = 0x1000;
    attr.note = D_8006AA78[id].note;
    attr.sample_note = 0x4000;
    attr.addr = D_800AAC70[bank];
    attr.loop_addr = D_800AAC70[bank];
    attr.a_mode = 1;
    attr.s_mode = 1;
    attr.r_mode = 3;
    attr.ar = 0;
    attr.dr = 0;
    attr.sr = 0;
    attr.rr = 8;
    attr.sl = 0xF;
    attr.adsr1 = 0;
    attr.adsr2 = 0;
    func_8005C5A4(&attr);
}

void func_8003B0D4(short n)
{
    unsigned char file[0x28];
    unsigned char param[8];
    int pos;

    func_800563A0(8, 0, 0);
    if (n >= 0) {
        param[0] = 1;
        param[1] = D_8006ABA4[n][0];
        while (!func_80057D64(file, D_8006AB90[n])) {
        }
        pos = func_8005A178(file);
        D_8007F490 = pos;
        D_8007F47C = pos;
        D_8007F480 = 0;
        D_8007F478 = pos + D_8006ABB0[n];
        while (!func_800563A0(2, file, 0)) {
        }
        while (!func_800563A0(0xD, param, 0)) {
        }
        while (!func_800590A4(0x48)) {
        }
    }
}

#ifdef NON_MATCHING
/* Logic matches; gcc CSEs &loc (sp+0x18) into $s0 across the two calls,
 * the original rematerializes it. */
void func_8003B1D4(void)
{
    unsigned char res[8];
    CdlLOC loc;
    int v;
    int pos;

    if (D_8007F480 >= 0) {
        if (++D_8007F480 >= 0x20) {
            D_8007F480 = 0;
            v = func_800560C8(1, res);
            if (v == 5 || (v == 2 && (D_8007F478 < D_8007F47C || D_8007F47C < D_8007F490))) {
                func_8005A074(D_8007F490, &loc);
                v = func_80056130(0x1B, &loc, 0);
                if (v == 1) {
                    D_8007F47C = D_8007F490;
                }
            } else if (v == 2) {
                if (func_80055FA4() == 0x11) {
                    pos = func_8005A178(&res[5]);
                    if (pos > 0) {
                        D_8007F47C = pos;
                    }
                }
                func_8005626C(0x11, 0);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/code_800396C8", func_8003B1D4);
#endif

void func_8003B2D0(void)
{
    short i;
    int m;

    for (i = 0; i < 2; i++) {
        m = 1 << (short)(i + 0x16);
        do {
            func_8005C354(0, m);
        } while (func_8005C514(m));
    }
}

void func_8003B340(void)
{
    func_80061B44(0, 0x61, 0x61);
}

void func_8003B368(short a)
{
    if (a) {
        func_80061B44(0, 0x61, 0x61);
    } else {
        func_80061B44(0, 0x48, 0x48);
    }
}

void func_8003B3A4(void)
{
    func_8005CF44();
    if (D_8007F2D0 != 0) {
        if (--D_8007F2D0 == 0) {
            func_80060EC4(0x7F, 0x7F);
            func_80062C44(D_8006AA5C[D_8007F494], D_8006AA5C[D_8007F494]);
        }
    }
}

void func_8003B40C(short a)
{
    if (a < 0) {
        a = 0;
    }
    if (a >= 3) {
        a = 2;
    }
    if (D_8007F494 >= 0) {
        func_8005E004(D_8007F470, -0x78, D_8007F2D4[a]);
    }
}

void func_8003B478(void)
{
    D_8007F480 = -1;
}

void func_8003B488(void)
{
    char buf[8];

    func_8005A074(D_8007F490, buf);
    if (func_80056130(0x1B, buf, 0) == 1) {
        D_8007F47C = D_8007F490;
    }
}

void func_8003B4D4(void)
{
    D_8007F4AC = func_800503F4(0xF4000001, 4, 0x2000, 0);
    D_8007F4B0 = func_800503F4(0xF4000001, 0x8000, 0x2000, 0);
    D_8007F4B4 = func_800503F4(0xF4000001, 0x100, 0x2000, 0);
    D_8007F4B8 = func_800503F4(0xF4000001, 0x2000, 0x2000, 0);
    D_8007F4BC = func_800503F4(0xF0000011, 4, 0x2000, 0);
    D_8007F4C0 = func_800503F4(0xF0000011, 0x8000, 0x2000, 0);
    D_8007F4C4 = func_800503F4(0xF0000011, 0x100, 0x2000, 0);
    D_8007F4C8 = func_800503F4(0xF0000011, 0x2000, 0x2000, 0);
    func_80051464(1);
    func_800514F4();
    func_800503B4();
    func_80050414(D_8007F4AC);
    func_80050414(D_8007F4B0);
    func_80050414(D_8007F4B4);
    func_80050414(D_8007F4B8);
    func_80050414(D_8007F4BC);
    func_80050414(D_8007F4C0);
    func_80050414(D_8007F4C4);
    func_80050414(D_8007F4C8);
    D_8007F4A6 = 0;
    D_8007F4A8 = 0;
    D_8007F4A0 = 0;
    D_8007F4A2 = 0;
    D_8007F4CC = 0;
}

/* Memory card file name prefix; also used by the save code (code_8003B900) */
const char D_8001087C[] = "bu00:BISLPS-00643";

unsigned char *func_8003B654(unsigned char *src, short port)
{
    short i;
    short j;
    unsigned char c;
    int k;
    int mask;

    *(McPrefix *)D_800B30F0 = *(McPrefix *)D_8001087C;
    for (i = 0; i < 8; i++) {
        c = src[i];
        if (c == 0) {
            break;
        }
        for (j = 0; j < 0x5F; j++) {
            if (D_8006AE84[j] == c) {
                j += 0x20;
                goto found;
            }
        }
        j = 0;
    found:
        D_800B30F0[0x11 + i] = j;
    }
    for (; i < 8; i++) {
        D_800B30F0[0x11 + i] = 0;
    }
    for (i = 7; i >= 0; i--) {
        if (D_800B30F0[0x11 + i] != ' ') {
            break;
        }
        D_800B30F0[0x11 + i] = 0;
    }
    if (func_800507C4(D_800B30F0, D_8001087C) == 0) {
        return 0;
    }
    if ((unsigned short)(port + 1) >= 2) {
        mask = 0;
        for (k = 0; k < 6; k++) {
            mask <<= 1;
            if (D_800B30F0[0x11 + k] == '*') {
                D_800B30F0[0x11 + k] = 'a';
                mask |= 1;
            }
            if (D_800B30F0[0x11 + k] == '?') {
                D_800B30F0[0x11 + k] = '>';
                mask |= 1;
            }
        }
        if (mask) {
            for (k = 0; k < 6; k++) {
                if (D_800B30F0[0x11 + k] == 0) {
                    D_800B30F0[0x11 + k] = ' ';
                }
            }
            D_800B30F0[0x17] = '0' + ((mask >> 3) & 7);
            D_800B30F0[0x18] = '0' + (mask & 7);
            D_800B30F0[0x19] = 0;
        }
    }
    return D_800B30F0;
}
