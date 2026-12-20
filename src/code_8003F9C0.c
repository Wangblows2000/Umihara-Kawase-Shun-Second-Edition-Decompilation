#include "common.h"

/* MDEC movie playback (PsyQ "movie" sample derived) */
typedef struct {
    unsigned long *vlcbuf[2]; /* 0x00 */
    int vlcid;                /* 0x08 */
    unsigned short *imgbuf[2];/* 0x0C */
    int imgid;                /* 0x14 */
    RECT rect[4];             /* 0x18 */
    int rectid;               /* 0x38 */
    RECT slice;               /* 0x3C */
    int isdone;               /* 0x44 */
} DECENV;

typedef struct {
    unsigned short id;
    unsigned short type;
    unsigned short secCount;
    unsigned short nSectors;
    unsigned long frameCount;
    unsigned long frameSize;
    unsigned short width;
    unsigned short height;
} StHEADER;

typedef struct {
    unsigned char minute, second, sector, track;
} CdlLOC;

typedef struct {
    CdlLOC pos;
    unsigned long size;
    char name[16];
} CdlFILE;

extern DECENV D_800B7308;
extern short D_8007F5EA;

short D_8007F33A;
RECT D_8007F508;
unsigned long *D_8007F510;
unsigned long *D_8007F514;
unsigned long *D_8007F518;
unsigned short *D_8007F51C;
unsigned short *D_8007F520;
int D_8007F524;
int D_8007F528;
int D_8007F52C;
short D_8007F538;
short D_8007F53C;
short D_8007F54C;
short D_8007F54E;
short D_8007F552;
short D_8007F556;
short D_8007F558;
char *D_8007F568;
unsigned char *D_8007F57C;
extern RECT D_8006B6A0[];
extern short D_800B7570[5];

typedef struct {
    short unk0;
    unsigned char unk2;
    unsigned char pad3[0x25];
} StageInfo; /* 0x28 */
extern StageInfo D_800696D8[];

void func_80041C38();
int func_80044608();
short func_80044794(int, int (*)());

unsigned int D_8007F320;
int D_8007F354;
int D_8007F35C;
int D_8007F570;
short D_8007F58A;
short D_8007F590;
short D_8007F2E4;
short D_8007F364;
char **D_8007F574;
char *D_8007F584;
char **D_8007F58C;
char *D_8007F594;
short func_80041A14(void);

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */

SPRT **D_8007F548;
short D_8007F554;
short D_8007F31E;
void func_8004F90C(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h);

void func_8003FB5C(void);
void func_8003FC78(DECENV *dec, int x, int y, int step);
void func_8003FD04(CdlLOC *loc, void (*cb)(void));
void func_8003FD74(DECENV *dec);
void func_8003FDF8(DECENV *dec, int mode);
unsigned long *func_8003FEBC(DECENV *dec);
void func_8003FF80(CdlLOC *loc);
void func_8004024C(void);
void func_80040680(void);
void func_8004095C(void);
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE; /* 0xC */
unsigned short func_80055BB4(int, int);
unsigned short func_80055B74(int, int, int, int);
void func_80055D54(DR_MODE *, int, int, int, RECT *);
void func_80055C54(void *, int);
char **D_8007F560;
short D_8007F544;
void func_800413B4();
int func_80041774(void);
short func_80040F28(void);
void func_800415A4(short x, short y, short *str);
void func_80055D34(void *);
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    short w, h;
} TILE; /* 0x10 */
typedef struct {
    short tx, ty;
    unsigned char u, pad5, v, pad7;
} MenuIcon; /* 8 */
extern TILE D_800B7350[];
extern MenuIcon D_8006B670[];
extern unsigned short D_8006B63C[];
extern unsigned short D_8006B648[];
extern unsigned short D_8006B658[];
short D_8007F308;

int func_8003F9C0(void) {
    CdlFILE file;
    RECT rect;
    DECENV *dec;

    while (!func_80057D64(&file, "\\TV.STR;1"));
    rect.x = 0x200;
    rect.y = 0x100;
    rect.w = 0x10;
    rect.h = 0x100;
    func_80052FF4(&rect, 0, 0, 0);
    func_8003FC78(&D_800B7308, 0x200, 0x100, 0x40);
    func_8003FD04(&file.pos, func_8003FB5C);
    func_8003FD74(&D_800B7308);
    D_8007F52C = 0;
    func_80052DD8(1);
    dec = &D_800B7308;
loop:
    func_8005224C(*(dec->vlcid + dec->vlcbuf), 2);
    func_800522C8(*(dec->imgid + dec->imgbuf), dec->slice.w * dec->slice.h / 2);
    func_8003FD74(dec);
    func_8003FDF8(dec, 0);
    func_8005A2B4(0);
    if (D_8007F5EA == 0 && D_8007F52C != 1) {
        goto loop;
    }
    func_80052384(0);
    func_800591B4();
    func_800563A0(9, 0, 0);
    if (!D_8007F52C) {
        D_8007F33A = 0;
        func_80052E70(0);
        func_80052DD8(0);
        func_8005A2B4(4);
        return 0;
    }
    func_80052E70(0);
    func_8005A2B4(4);
    return 1;
}

void func_8003FB5C(void) {
    int id;

    id = D_800B7308.imgid;
    D_8007F508 = D_800B7308.slice;
    D_800B7308.imgid = D_800B7308.imgid == 0;
    D_800B7308.slice.x += D_800B7308.slice.w;
    if (D_800B7308.slice.x < D_800B7308.rect[D_800B7308.rectid].x + D_800B7308.rect[D_800B7308.rectid].w) {
        func_800522C8(D_800B7308.imgbuf[D_800B7308.imgid],
                      D_800B7308.slice.w * D_800B7308.slice.h / 2);
    } else {
        D_800B7308.isdone = 1;
        D_800B7308.rectid = (D_800B7308.rectid + 1) & 3;
        D_800B7308.slice.x = D_800B7308.rect[D_800B7308.rectid].x;
        D_800B7308.slice.y = D_800B7308.rect[D_800B7308.rectid].y;
    }
    func_8005311C(&D_8007F508, D_800B7308.imgbuf[id]);
}

void func_8003FC78(DECENV *dec, int x, int y, int step) {
    short i;

    dec->vlcbuf[0] = D_8007F514;
    dec->vlcbuf[1] = D_8007F518;
    dec->vlcid = 0;
    dec->imgbuf[0] = D_8007F51C;
    dec->imgbuf[1] = D_8007F520;
    dec->imgid = 0;
    for (i = 0; i < 4; i++) {
        dec->rect[i].x = x;
        dec->rect[i].y = y + i * step;
    }
    dec->rectid = 0;
    dec->slice.x = x;
    dec->slice.y = y;
    dec->slice.w = 16;
    dec->isdone = 0;
}

void func_8003FD04(CdlLOC *loc, void (*cb)(void)) {
    D_8007F528 = 0;
    D_8007F524 = 0;
    func_800520F4(0);
    func_80052384(cb);
    func_80055DF4(D_8007F510, 0x20);
    func_80059324(0, 1, -1, 0, 0);
    func_8003FF80(loc);
}

void func_8003FD74(DECENV *dec) {
    int cnt = 0x800000;
    unsigned long *next;

    while ((next = func_8003FEBC(dec)) == 0) {
        if (--cnt == 0) {
            return;
        }
    }
    dec->vlcid = dec->vlcid == 0;
    func_800527A4(next, dec->vlcbuf[dec->vlcid]);
    func_800593B4(next);
}


void func_8003FDF8(DECENV *dec, int mode) {
    volatile int cnt = 0x800000;

    while (dec->isdone == 0) {
        if (--cnt == 0) {
            func_80050974("time out in decoding !\n");
            dec->isdone = 1;
            dec->rectid = (dec->rectid + 1) & 3;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}

unsigned long *func_8003FEBC(DECENV *dec) {
    unsigned long *addr;
    StHEADER *sector;
    int cnt = 0x800000;

    while (func_800594A4(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= 0xE03) {
        D_8007F52C = 1;
    }
    if (D_8007F524 != sector->width || D_8007F528 != sector->height) {
        D_8007F524 = sector->width;
        D_8007F528 = sector->height;
    }
    dec->rect[0].w = dec->rect[1].w = D_8007F524;
    dec->rect[0].h = dec->rect[1].h = D_8007F528;
    dec->slice.h = D_8007F528;
    return addr;
}

void func_8003FF80(CdlLOC *loc) {
    do {
        while (func_80056130(2, loc, 0) == 0);
    } while (func_800590A4(0x140) == 0);
}

void func_8003FFC8(void) {
}

short func_8003FFD0(short arg) {
    char a[0x90];
    char b[0x90];
    char *pa[2];
    char c[0xA00];
    char d[0xA00];
    char *pc[2];
    RECT rect;
    short done;
    short r;

    done = 0;
    func_80052DD8(0);
    func_80055B34(&D_8007FF68[0], 0, 0, 0x100, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x100, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x100, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x100, 0xE0);
    D_8007FEB0[1].isbg = 0;
    D_8007FEB0[0].isbg = 0;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    pa[0] = a;
    pa[1] = b;
    D_8007F560 = pa;
    pc[0] = c;
    pc[1] = d;
    D_8007F364 = 0;
    D_8007F548 = (SPRT **)pc;
    if (arg == 0) {
        func_800413B4();
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = 0x100;
    rect.h = 0x1E0;
    func_80052FF4(&rect, 0, 0, 0);
    func_80052E70(0);
    func_80052DD8(1);
    for (;;) {
        D_8007F554 = 0;
        D_8007F544 = 0;
        func_80013A54(1);
        func_80052E70(0);
        func_80013B04();
        D_8007F364 = (D_8007F364 + 1) & 1;
        func_80053294(&D_8007FC30[D_8007F364], 0x50);
        D_8007F320 = D_8007F35C & ~D_8007F354;
        D_8007F354 = D_8007F35C;
        if (((D_8007F320 & 0x880) != 0) & (done != 1)) {
            func_8003AD78(0x14);
            done = 1;
            D_8007F320 = 0;
            D_8007F556 = 0;
        }
        if (((short)func_80041774() != 0) & (done == 0)) {
            func_80052E70(0);
            return -1;
        }
        if (done) {
            r = func_80040F28();
            if (r != -1 && r != -2) {
                func_80052E70(0);
                return r;
            }
            if (r == -2) {
                D_8007F552 = 0x1FE;
                done = 0;
            }
        }
    }
}

void func_8004024C(void) {
    func_80040680();
    func_8004095C();
    func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0x18, 0xB8, 0, 0xE0,
                  func_80055BB4(0, 0x1FA), 0xD0, 0x20);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[4], &D_8007F548[D_8007F364][D_8007F554]);
    D_8007F554++;
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(0, 0, 0x380, 0x100), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[4], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
    func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0x12, -8, 0, 0,
                  func_80055BB4(0, 0x1FF), 0x40, 0xC0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[3], &D_8007F548[D_8007F364][D_8007F554]);
    D_8007F554++;
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(0, 0, 0x380, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[3], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
    func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0, 0x58, 0, 0,
                  func_80055BB4(0, 0x1FD), 0x80, 0x80);
    func_80055C54(&D_8007F548[D_8007F364][D_8007F554], 1);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[1], &D_8007F548[D_8007F364][D_8007F554]);
    D_8007F554++;
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(0, 1, 0x380, 0x100), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[1], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
}

void func_80040680(void) {
    D_8007F538 = (D_8007F538 + 8) & 0xFF;
    func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0, 0, 0, (unsigned char)D_8007F538,
                  func_80055BB4(0, 0x1FE), 0x100, (short)(0x100 - D_8007F538));
    func_80055BD4(&D_8007FC30[D_8007F364], &D_8007F548[D_8007F364][D_8007F554]);
    D_8007F554++;
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(1, 0, 0x180, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
    func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0, 0x100 - D_8007F538, 0, 0,
                  func_80055BB4(0, 0x1FE), 0x100, D_8007F538);
    func_80055BD4(&D_8007FC30[D_8007F364], &D_8007F548[D_8007F364][D_8007F554]);
    D_8007F554++;
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(1, 0, 0x180, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
}

void func_8004095C(void) {
    int off;
    short y;
    short h;
    short w;
    unsigned short t;

    t = D_8007F556;
    off = (0xB4 - D_8007F556) / 3;
    y = t & 0xFF;
    h = 0x100 - y;
    func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], -off, 0, 0, (unsigned char)t,
                  func_80055BB4(0, 0), 0x100, h);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &D_8007F548[D_8007F364][D_8007F554]);
    D_8007F554++;
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(2, 0, 0x200, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
    w = off;
    if (w != 0) {
        func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0x100 - off, 0, 0, (unsigned char)t,
                      func_80055BB4(0, 0), (short)(0x100 - off), h);
        func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &D_8007F548[D_8007F364][D_8007F554]);
        D_8007F554++;
        func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                      func_80055B74(2, 0, 0x300, 0), 0);
        func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
        D_8007F544++;
    }
    if (y >= 13) {
        y = (short)(y - 0x20);
        func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], -off, h, 0, 0,
                      func_80055BB4(0, 0), 0x100, y);
        func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &D_8007F548[D_8007F364][D_8007F554]);
        D_8007F554++;
        func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                      func_80055B74(2, 0, 0x200, 0x100), 0);
        func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
        D_8007F544++;
        if (w != 0) {
            func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0x100 - off, h, 0, 0,
                          func_80055BB4(0, 0), w, y);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &D_8007F548[D_8007F364][D_8007F554]);
            D_8007F554++;
            func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                          func_80055B74(2, 0, 0x300, 0x100), 0);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[2], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
            D_8007F544++;
        }
    }
}

short func_80040F28(void) {
    TILE *t;
    short i;

    func_80055D34(&D_800B7350[D_8007F364]);
    func_80055C54(&D_800B7350[D_8007F364], 1);
    D_800B7350[D_8007F364].r0 = 0;
    D_800B7350[D_8007F364].g0 = 0;
    D_800B7350[D_8007F364].b0 = 0;
    t = &D_800B7350[D_8007F364];
    t->x0 = 0x5A;
    t->y0 = 0x8C;
    t->w = 0x9E;
    t->h = 0x46;
    func_80055BD4(&D_8007FC30[D_8007F364].ot[5], t);
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(0, 0, 0, 0), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[5], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
    if (((D_8007F320 >> 12) & 1) & (D_8007F53C != 0)) {
        func_8003AD78(0x15);
        D_8007F53C--;
    }
    if (((D_8007F320 >> 14) & 1) & (D_8007F53C < 2)) {
        func_8003AD78(0x15);
        D_8007F53C++;
    }
    if (D_8007F558 != 0x2B) {
        D_8007F558++;
    } else {
        D_8007F558 = 0;
    }
    i = D_8007F558 * 6 / 45;
    func_8004F90C(&D_8007F548[D_8007F364][D_8007F554], 0x5A, D_8007F53C * 22 + 0x8C,
                  D_8006B670[i].u, D_8006B670[i].v,
                  func_80055BB4(0, 0x1FC), 0x1C, 0x18);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[6], &D_8007F548[D_8007F364][D_8007F554]);
    D_8007F554++;
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0,
                  func_80055B74(1, 0, D_8006B670[i].tx, D_8006B670[i].ty), 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[6], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
    func_800415A4(0x7A, 0xA0, D_8006B63C);
    func_800415A4(0x7A, 0xB6, D_8006B648);
    func_800415A4(0x7A, 0xCC, D_8006B658);
    func_80055D54(&((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544], 0, 0, D_8007F308, 0);
    func_80055BD4(&D_8007FC30[D_8007F364].ot[6], &((DR_MODE **)D_8007F560)[D_8007F364][D_8007F544]);
    D_8007F544++;
    if (D_8007F320 & 0x880) {
        func_8003AD78(0x14);
        return D_8007F53C;
    }
    if (D_8007F320 & 0x40) {
        return -2;
    }
    return -1;
}

void func_800413B4(void) {
    int *buf;
    char *p0, *p1, *p2, *p3, *p4, *p5;
    short clut[16];
    short clut2[16];
    RECT rect;
    short i;

    buf = func_80037ECC("\\U3TITL.BIN;1", 0);
    p0 = (char *)buf + buf[0];
    p1 = (char *)buf + buf[1];
    p2 = (char *)buf + buf[2];
    p3 = (char *)buf + buf[3];
    p4 = (char *)buf + buf[4];
    p5 = (char *)buf + buf[5];
    func_8004F9BC(p0, 0, 0x1FF, 0x380, 0);
    func_8004F9BC(p1, 0, 0x1FD, 0x380, 0x100);
    func_8004F9BC(p2, 0, 0, 0x200, 0);
    func_8004F9BC(p3, 0, 0x1FE, 0x180, 0);
    func_8004F9BC(p4, 0, 0x1FC, 0x3C0, 0);
    func_8004F9BC(p5, 0, 0x1FA, 0x380, 0x1E0);
    rect.x = 0;
    rect.y = 0x1FD;
    rect.w = 0x10;
    rect.h = 1;
    func_8005317C(&rect, clut);
    for (i = 0; i != 16; i++) {
        if (clut[i]) {
            clut2[i] = clut[i] | 0x8000;
        } else {
            clut2[i] = 0;
        }
    }
    rect.x = 0;
    rect.y = 0x1FD;
    rect.w = 0x10;
    rect.h = 1;
    func_8005311C(&rect, clut2);
    func_80052E70(0);
    func_80037EEC(buf);
    D_8007F556 = 0xB4;
    D_8007F552 = 0;
    D_8007F54C = 0;
    D_8007F53C = 0;
    D_8007F558 = 0;
}

#ifdef NON_MATCHING
/* 33 insns: register allocation (target v/h/c/u in a0/a2/v1/a3, c/16 in a1);
 * modelled on func_8004BE40 (code_8004AC74) */
void func_800415A4(short x, short y, short *str) {
    int v, h, w;
    int c;
    v = h = w = 0;

    goto test;
loop: {
        if (D_8007F554 < 0x80) {
            switch (((unsigned short)*str >> 12) & 7) {
            case 0:
            default:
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
                p = &D_8007F548[D_8007F364][D_8007F554];
                func_8004F90C(p, x, y - h, u, vv,
                              D_8007F31E + (((unsigned short)*str >> 8) & 0xF), w, h);
            }
            func_80055BD4(&D_8007FC30[D_8007F364].ot[6], &D_8007F548[D_8007F364][D_8007F554]);
            D_8007F554++;
        }
    }
    str++;
    x += w;
test:
    if (*str != 0) goto loop;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8003F9C0", func_800415A4);
#endif

void func_80041760(void) {
    D_8007F53C = 0;
    D_8007F54E = 0;
    D_8007F538 = 0;
}

int func_80041774(void) {
    switch (D_8007F54C) {
    case 0:
        if (D_8007F552 < 0) {
            D_8007F552++;
        } else {
            D_8007F552 = 0;
            D_8007F54C = 1;
        }
        break;
    case 1:
        if (D_8007F556 > 0) {
            D_8007F556 -= 3;
        } else {
            D_8007F556 = 0;
            D_8007F54C = 2;
        }
        break;
    case 2:
        if (D_8007F552 < 600) {
            D_8007F552++;
        } else {
            D_8007F552 = 0;
            func_8004024C();
            return 1;
        }
        break;
    }
    func_8004024C();
    return 0;
}
