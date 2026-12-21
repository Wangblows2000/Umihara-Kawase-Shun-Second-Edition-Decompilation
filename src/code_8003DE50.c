#include "common.h"
short D_8007F4D0;
short D_8007F4D2;
short D_8007F4D4;
short D_8007F4D6;
short func_8003E9E4(short idx);
char *D_8007F510;
char *D_8007F514;
char *D_8007F518;
char *D_8007F51C;
char *D_8007F520;
short D_8007F530;
void func_8001164C(void);
short D_8007F31C;
short D_8007F33A;
unsigned int D_8007F35C;
short D_8007F364;
void func_8003F80C(void);
int D_8007F504;
extern short D_8007F368;
extern short D_8007F330;

typedef struct {
    unsigned short unk0;
    unsigned short unk2;
    unsigned short unk4;
    unsigned short unk6;
} SndEntry;

extern SndEntry D_800B3190[];
extern SndEntry *D_8006B608[];
extern SndEntry *D_8006B618[];

typedef struct {
    unsigned short id;
    unsigned short type;
    unsigned short secCount;
    unsigned short nSectors;
    unsigned int frameCount;
    unsigned int frameSize;
    unsigned short width;
    unsigned short height;
} StHEADER;
unsigned short *D_8007F4DC;
unsigned short D_8007F4E0;
unsigned short D_8007F4D8;
unsigned short D_8007F4E2;
short D_8007F4E4;
short D_8007F4E6;
int D_8007F4E8;
int D_8007F4EC;
int D_8007F4F0;
int D_8007F4F4;
int D_8007F4F8;
int D_8007F4FC;
int D_8007F500;
extern unsigned short D_800B5280[];

/* PsyQ movie sample DECENV (MDEC streaming decode environment) */
typedef struct {
    int vlcbuf[2];  /* 0x00 */
    int vlcid;      /* 0x08 */
    int imgbuf[2];  /* 0x0C */
    int imgid;      /* 0x14 */
    RECT rect[2];   /* 0x18 */
    int rectid;     /* 0x28 */
    RECT slice;     /* 0x2C */
    int isdone;     /* 0x34 */
} Stream;

extern Stream D_800B7280;

int func_8003F24C(Stream *s);
void func_8003F588(int arg0);

/* Inline copies of func_8003ECCC / func_8003ED38 (the originals are inlined
 * into earlier functions of this TU, so they must be visible before use). */
static inline short inl_ListCount(void) {
    unsigned short i = D_8007F4D8;
    int n = 0;

    for (;;) {
        if (D_800B5280[i] == 0xFFFF) {
            if (!(D_800B5280[i + 3] & 0x8000)) {
                n++;
            }
            return n;
        }
        i = D_800B5280[i];
        n++;
    }
}

static inline unsigned short inl_Get(short i) {
    if (i >= 0x1000) {
        i -= 0x1000;
    }
    return D_800B5280[i];
}

static inline unsigned short inl_Next(unsigned short i) {
    return D_800B5280[i];
}

static inline unsigned short *inl_ListEntry(short x) {
    int t;

    while ((unsigned short)x >= 0x1000) {
        t = x;
        if (t >= 0) {
            x = t - ((t >> 12) << 12);
        } else {
            x += 0x1000;
        }
    }
    return &D_800B5280[x];
}

void func_8003DE50(void) {
    if (*inl_ListEntry(D_8007F4D8) != 0xFFFF) {
        D_8007F4D8 = *inl_ListEntry(D_8007F4D8);
    }
}

short func_8003DBA4(void);

void func_8003DF18(short id) {
    short d;

    if (id >= 0) {
        switch (id & 0xFF00) {
        case 0:
            D_8007F4DC = (unsigned short *)D_8006B608[id & 0xFF];
            D_8007F4E2 = 2;
            D_8007F4E0 = 0;
            break;
        case 0x2000:
            D_8007F4DC = (unsigned short *)D_800B3190;
            D_8007F4E2 = 2;
            D_8007F4E0 = 0;
            break;
        case 0x3000:
            D_8007F4DC = (unsigned short *)D_8006B618[id & 0xFF];
            D_8007F4E2 = 2;
            D_8007F4E0 = 0;
            break;
        }
        return;
    }
    D_8007F4DC = D_800B5280;
    if ((unsigned short)D_8007F4E6 & 0x8000) {
        D_800B5280[0] = 0xFFFF;
        D_800B5280[1] = 4;
        D_8007F4D8 = 0;
        D_8007F4E4 = 0;
        D_8007F4E2 = 0;
        D_8007F4E6 = 0;
        D_800B5280[2] = 0;
        D_800B5280[3] = 0x8000;
    }
    for (;;) {
        D_8007F4E4 = func_8003DBA4();
        d = D_8007F4E4 - D_8007F4D8;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        func_8003DE50();
    }
    D_8007F4E6 &= 0xBFFF;
    *inl_ListEntry(D_8007F4E4) = 0xFFFF;
    *inl_ListEntry(D_8007F4E4 + 1) = 6;
    *inl_ListEntry(D_8007F4E4 + 2) = D_8007F368;
    *inl_ListEntry(D_8007F4E4 + 3) = D_8007F330 & 1;
    D_8007F4E0 = 0;
    D_8007F4E2 = D_8007F4E4 + 4;
    *inl_ListEntry(D_8007F4E2) = 0xFFFF;
    *inl_ListEntry(D_8007F4E2 + 1) = 0xFFFF;
}

void func_8003E274(void) {
    short d;

    if ((unsigned short)D_8007F4E6 & 0x8000) {
        D_800B5280[0] = 0xFFFF;
        D_800B5280[1] = 4;
        D_8007F4D8 = 0;
        D_8007F4E4 = 0;
        D_8007F4E2 = 0;
        D_8007F4E6 = 0;
        D_800B5280[2] = 0;
        D_800B5280[3] = 0x8000;
    }
    for (;;) {
        D_8007F4E4 = func_8003DBA4();
        d = D_8007F4E4 - D_8007F4D8;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        func_8003DE50();
    }
    *inl_ListEntry(D_8007F4E4) = 0xFFFF;
    *inl_ListEntry(D_8007F4E4 + 1) = 4;
    *inl_ListEntry(D_8007F4E4 + 2) = 0;
    *inl_ListEntry(D_8007F4E4 + 3) = 0x4000;
}

void func_8003E464(unsigned short a) {
    short s;
    short d;
    short t;

    if ((unsigned short)D_8007F4E6 & 0x8000) {
        D_800B5280[0] = 0xFFFF;
        D_800B5280[1] = 4;
        D_800B5280[3] = 0x8000;
        D_8007F4D8 = 0;
        D_8007F4E4 = 0;
        D_8007F4E2 = 0;
        D_8007F4E6 = 0;
        D_800B5280[2] = 0;
        D_8007F4E6 = 0x4000;
        return;
    }
    if ((unsigned short)D_8007F4E6 & 0x4000) {
        return;
    }
    D_8007F4E6 |= 0x4000;
    *inl_ListEntry(D_8007F4E4 + 3) = (*inl_ListEntry(D_8007F4E4 + 3) & 0xFCFF) | ((a & 3) << 8);
    s = D_8007F4E4;
    t = s + *inl_ListEntry(s + 1);
    if ((unsigned short)t < 0x1000) {
        s = t;
    } else {
        s = t - 0x1000;
    }
    for (;;) {
        d = s - D_8007F4D8;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        func_8003DE50();
    }
}

void func_8003E63C(unsigned short v) {
    short d;

    if ((unsigned short)D_8007F4E6 & 0xC000) {
        return;
    }
    if (*inl_ListEntry(D_8007F4E2) == v) {
        inl_ListEntry(D_8007F4E2 + 1); /* result unused in the original */
        (*inl_ListEntry(D_8007F4E2 + 1))++;
        return;
    }
    if (*inl_ListEntry(D_8007F4E2) != 0xFFFF) {
        d = D_8007F4E2;
        D_8007F4E2 = d + 2;
        if (D_8007F4E2 >= 0x1000) {
            D_8007F4E2 = 0;
        }
        if (D_8007F4E2 == D_8007F4D8) {
            func_8003DE50();
            if (D_8007F4E2 == D_8007F4D8) {
                *inl_ListEntry(D_8007F4E4 + 1) = 4;
                *inl_ListEntry(D_8007F4E4 + 3) = 0x8000;
                D_8007F4E6 |= 0x8000;
                return;
            }
        }
    }
    *inl_ListEntry(D_8007F4E2) = v;
    *inl_ListEntry(D_8007F4E2 + 1) = 0;
    d = D_8007F4E2 - D_8007F4E4;
    if (d < 0) {
        d += 0x1000;
    }
    *inl_ListEntry(D_8007F4E4 + 1) = d + 2;
}

short func_8003E9E4(short idx) {
    short n = inl_ListCount();
    unsigned short i;
    short k;

    if (idx < n) {
        idx++;
        idx = n - idx;
    } else {
        idx = 0;
    }
    i = D_8007F4D8;
    for (k = 0; k < idx; k++) {
        if (D_800B5280[i] == 0xFFFF) {
            return -1;
        }
        i = D_800B5280[i];
    }
    return i;
}

static inline short inl_Add(short a, short b) {
    short r;

    if (b >= 0) {
        r = a + b;
        if (r >= 0x1000) {
            r -= 0x1000;
        }
    } else {
        r = a + b;
        if (r < 0) {
            r += 0x1000;
        }
    }
    return r;
}

short *func_8003EAD8(short a) {
    short r = func_8003E9E4(a);
    short t;
    unsigned short v;

    v = D_800B5280[inl_Add(r, 3)];
    if (v & 0xC000) {
        D_8007F4D0 = -1;
        D_8007F4D6 = 0;
        D_8007F4D2 = 0;
        D_8007F4D4 = 0;
    } else {
        D_8007F4D0 = D_800B5280[inl_Add(r, 2)];
        t = r;
        t++;
        if (t >= 0x1000) {
            t -= 0x1000;
        }
        D_8007F4D2 = D_800B5280[t];
        D_8007F4D4 = (v >> 8) & 3;
        D_8007F4D6 = (D_8007F4D2 + 0x2101) / 0x2000;
    }
    return &D_8007F4D0;
}

void func_8003EBF0(void) {
    D_800B5280[0] = 0xFFFF;
    D_800B5280[1] = 4;
    D_8007F4D8 = 0;
    D_8007F4E4 = 0;
    D_8007F4E2 = 0;
    D_8007F4E6 = 0;
    D_800B5280[2] = 0;
    D_800B5280[3] = 0x8000;
}

unsigned short func_8003EC28(void) {
    unsigned short idx = D_8007F4E2;

    if (idx >= 0x1000) {
        return 0xFFFF;
    }
    if (idx >= D_8007F4DC[1]) {
        return 0xFFFF;
    }
    if (--D_8007F4E0 == 0xFFFF) {
        D_8007F4E2 = idx + 2;
        if (D_8007F4E2 >= 0x1000) {
            return 0;
        }
        D_8007F4E0 = D_8007F4DC[D_8007F4E2 + 1];
    }
    return D_8007F4DC[D_8007F4E2];
}

short func_8003ECCC(void) {
    unsigned short i = D_8007F4D8;
    int n = 0;

    for (;;) {
        if (D_800B5280[i] == 0xFFFF) {
            if (!(D_800B5280[i + 3] & 0x8000)) {
                n++;
            }
            return n;
        }
        i = D_800B5280[i];
        n++;
    }
}

unsigned short *func_8003ED38(short x) {
    int t;

    while ((unsigned short)x >= 0x1000) {
        t = x;
        if (t >= 0) {
            x = t - ((t >> 12) << 12);
        } else {
            x += 0x1000;
        }
    }
    return &D_800B5280[x];
}


void func_8003ED84(void) {
    D_800B5280[0] = 0xFFFF;
    D_800B5280[1] = 4;
    D_8007F4D8 = 0;
    D_8007F4E4 = 0;
    D_8007F4E2 = 0;
    D_8007F4E6 = 0;
    D_800B5280[2] = 0;
    D_800B5280[3] = 0x8000;
}

void func_8003EDBC(int id) {
    switch (id & 0xFF00) {
    case 0:
        D_8007F368 = D_8006B608[id & 0xFF]->unk4;
        D_8007F330 = D_8006B608[id & 0xFF]->unk6 & 0xF;
        break;
    case 0x2000:
        D_8007F368 = D_800B3190[0].unk4;
        D_8007F330 = D_800B3190[0].unk6 & 0xF;
        break;
    case 0x3000:
        D_8007F368 = D_8006B618[id & 0xFF]->unk4;
        D_8007F330 = D_8006B618[id & 0xFF]->unk6 & 0xF;
        break;
    }
}

short func_8003EE58(short a, short b) {
    short r;

    if (b >= 0) {
        r = a + b;
        if (r >= 0x1000) {
            r -= 0x1000;
        }
    } else {
        r = a + b;
        if (r < 0) {
            r += 0x1000;
        }
    }
    return r;
}

void func_8003F37C(Stream *s, short a1, short a2, short a3, short a4);
void func_8003F3D4();
void func_8003F444(Stream *s);
void func_8003F4C8();
void func_8003F13C(void);
/* The pad word D_8007F35C is read with an absolute lui/lw here although the
 * rest of this TU reaches it through $gp (the original assembler only saw
 * its definition later in the file). maspsx makes every access to a symbol
 * defined in the TU gp-relative, so name it as D_8007F358 + 4 (same address,
 * not defined here) to keep the absolute form. */
extern unsigned int D_8007F358[2];

int func_8003EEA4(void) {
    DISPENV disp;
    DRAWENV draw;
    int fp[6];
    int buf0[0x4000];
    int buf1[0xA000];
    int buf2[0xA000];
    int buf3[0x780];
    int buf4[0x780];
    RECT rect;
    Stream *s;
    short y;
    short i;

    D_8007F4E8 = (int)buf0;
    D_8007F4EC = (int)buf1;
    D_8007F4F0 = (int)buf2;
    D_8007F4F4 = (int)buf3;
    D_8007F4F8 = (int)buf4;
    while (func_80057D64(fp, "\\XING119.STR;1") == 0) {
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = 320;
    rect.h = 480;
    func_80052FF4(&rect, 0, 0, 0);
    func_8003F37C(&D_800B7280, 0x40, 0x14, 0x40, 0x104);
    func_8003F3D4(fp, func_8003F13C);
    func_8003F444(&D_800B7280);
    s = &D_800B7280;
    D_8007F504 = 0;
    do {
        func_8005224C(*(s->vlcbuf + s->vlcid), 2);
        func_800522C8(*(s->imgbuf + s->imgid), s->slice.w * s->slice.h / 2);
        func_8003F444(s);
        func_8003F4C8(s, 0);
        func_8005A2B4(0);
        y = (s->rectid == 0);
        y *= 240;
        func_80055B34(&disp, 0, y, 320, 240);
        func_80055A74(&draw, 0, y, 320, 240);
        draw.isbg = 0;
        func_800536A0(&disp);
        func_800534D4(&draw);
        func_80052DD8(1);
    } while (D_8007F504 != 1);
    func_80052384(0);
    func_800591B4();
    func_800563A0(9, 0, 0);
    if (D_8007F504 == 0) {
        func_80052AF4(0);
        func_8005A2B4(10);
        return 0;
    }
    for (i = 0; i < 60; i++) {
        func_8005A2B4(0);
        if (D_8007F358[1] & 0x800) {
            return 0;
        }
    }
    return 1;
}

void func_8003F13C(void) {
    RECT snap_rect;
    int id;

    id = D_800B7280.imgid;
    snap_rect = D_800B7280.slice;
    D_800B7280.imgid = D_800B7280.imgid ? 0 : 1;
    D_800B7280.slice.x += D_800B7280.slice.w;
    if (D_800B7280.slice.x < D_800B7280.rect[D_800B7280.rectid].x + D_800B7280.rect[D_800B7280.rectid].w) {
        func_800522C8(D_800B7280.imgbuf[D_800B7280.imgid], D_800B7280.slice.w * D_800B7280.slice.h / 2);
    } else {
        D_800B7280.isdone = 1;
        D_800B7280.rectid = D_800B7280.rectid ? 0 : 1;
        D_800B7280.slice.x = D_800B7280.rect[D_800B7280.rectid].x;
        D_800B7280.slice.y = D_800B7280.rect[D_800B7280.rectid].y;
    }
    func_8005311C(&snap_rect, D_800B7280.imgbuf[id]);
}

int func_8003F24C(Stream *dec) {
    int addr;
    StHEADER *sector;
    int cnt = 0x800000;
    RECT rect;

    while (func_800594A4(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= 0x2D) {
        D_8007F504 = 1;
    }
    if (D_8007F4FC != sector->width || D_8007F500 != sector->height) {
        rect.x = 0;
        rect.y = 8;
        rect.w = 320;
        rect.h = 224;
        func_80052FF4(&rect, 0xFF, 0xFF, 0xFF);
        rect.x = 0;
        rect.y = 248;
        rect.w = 320;
        rect.h = 224;
        func_80052FF4(&rect, 0xFF, 0xFF, 0xFF);
        D_8007F4FC = sector->width;
        D_8007F500 = sector->height;
    }
    dec->rect[0].w = dec->rect[1].w = D_8007F4FC;
    dec->rect[0].h = dec->rect[1].h = D_8007F500;
    dec->slice.h = D_8007F500;
    return addr;
}

void func_8003F37C(Stream *s, short a1, short a2, short a3, short a4) {
    s->vlcid = 0;
    s->imgid = 0;
    s->rect[0].x = a1;
    s->rect[0].y = a2;
    s->rect[1].x = a3;
    s->rectid = 0;
    s->slice.x = a1;
    s->slice.y = a2;
    s->slice.w = 0x10;
    s->isdone = 0;
    s->vlcbuf[0] = D_8007F4EC;
    s->vlcbuf[1] = D_8007F4F0;
    s->imgbuf[0] = D_8007F4F4;
    s->imgbuf[1] = D_8007F4F8;
    s->rect[1].y = a4;
}

void func_8003F3D4(int arg0, int arg1) {
    D_8007F500 = 0;
    D_8007F4FC = 0;
    func_800520F4(0);
    func_80052384(arg1);
    func_80055DF4(D_8007F4E8, 0x20);
    func_80059324(0, 1, -1, 0, 0);
    func_8003F588(arg0);
}

void func_8003F444(Stream *s) {
    int i = 0x800000;
    int r;

    while ((r = func_8003F24C(s)) == 0) {
        if (--i == 0) {
            return;
        }
    }
    s->vlcid = s->vlcid == 0;
    func_800527A4(r, s->vlcbuf[s->vlcid]);
    func_800593B4(r);
}

void func_8003F4C8(Stream *dec) {
    volatile int cnt = 0x800000;

    while (dec->isdone == 0) {
        if (--cnt == 0) {
            func_80050974("time out in decoding !\n");
            dec->isdone = 1;
            dec->rectid = dec->rectid == 0;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}

void func_8003F588(int arg0) {
    do {
        while (func_80056130(2, arg0, 0) == 0) {
        }
    } while (func_800590A4(0x1C0) == 0);
}

void func_8003F5D0(void) {
    if (D_8007F33A) {
        func_800536A0(&D_8007FF68[D_8007F31C]);
        D_8007F31C = !D_8007F31C;
        func_800534D4(&D_8007FEB0[D_8007F31C]);
        func_80053464(&D_8007FC30[D_8007F364]);
        func_8003F80C();
    }
    D_8007F35C = func_8005A250(0);
    if (D_8007F35C & 0x10) {
        D_8007F35C |= 0x40;
    }
    if (D_8007F35C & 0x20) {
        D_8007F35C |= 0x80;
    }
    D_8007F35C &= ~0x30;
}

void func_8003F6AC(void) {
    char buf[0x13000];

    D_8007F510 = buf;
    D_8007F514 = buf + 0x10000;
    D_8007F518 = buf + 0x11000;
    D_8007F51C = buf + 0x12000;
    D_8007F520 = buf + 0x12800;
    D_8007F33A = 0;
    D_8007F530 = 0;
    func_8005A564(func_8003F5D0);
    func_80055B34(&D_8007FF68[0], 0, 0, 0x140, 0xF0);
    func_80055B34(&D_8007FF68[1], 0, 0xF0, 0x140, 0xF0);
    func_80055A74(&D_8007FEB0[0], 0, 8, 0x140, 0xE0);
    func_80055A74(&D_8007FEB0[1], 0, 0xF8, 0x140, 0xE0);
    D_8007F31C = 0;
    D_8007F364 = 0;
    D_8007FEB0[1].isbg = 0;
    D_8007FEB0[0].isbg = 0;
    func_80053294(&D_8007FC30[0], 0x50);
    func_80053294(&D_8007FC30[1], 0x50);
    D_8007F33A = 1;
    while (func_8003F9C0()) {
    }
    D_8007F33A = 0;
    func_8005A564(func_8001164C);
}

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE; /* 0xC */

/* DECENV of the code_8003F9C0 movie player (four 64-line slices) */
typedef struct {
    unsigned long *vlcbuf[2];  /* 0x00 */
    int vlcid;                 /* 0x08 */
    unsigned short *imgbuf[2]; /* 0x0C */
    int imgid;                 /* 0x14 */
    RECT rect[4];              /* 0x18 */
    int rectid;                /* 0x38 */
    RECT slice;                /* 0x3C */
    int isdone;                /* 0x44 */
} DECENV;

extern SPRT D_800B72B8[];
extern DR_MODE D_800B72E8[];
extern DECENV D_800B7308;
unsigned short func_80055B74();

/* Draws the 16x64 strip of the slice the other movie player just finished
 * (D_800B7340 is its DECENV.rectid; `* 64` keeps the int-wide load). */
void func_8003F80C(void) {
    short v = func_8005A2B4(1);

    if (D_8007F530 != v) {
        D_8007F530 = v;
        D_8007F364 = D_8007F364 == 0;
        func_80053294(&D_8007FC30[D_8007F364], 0x50);
        func_80055D14(&D_800B72B8[D_8007F364]);
        func_80055C84(&D_800B72B8[D_8007F364], 1);
        D_800B72B8[D_8007F364].x0 = 0x34;
        D_800B72B8[D_8007F364].y0 = 0x8A;
        D_800B72B8[D_8007F364].w = 0x10;
        D_800B72B8[D_8007F364].h = 0x40;
        D_800B72B8[D_8007F364].u0 = 0;
        D_800B72B8[D_8007F364].v0 = ((D_800B7308.rectid - 1) & 3) * 64;
        func_80055D54(&D_800B72E8[D_8007F364], 0, 0, func_80055B74(2, 0, 0x200, 0x100), 0);
        func_80055BD4(&D_8007FC30[D_8007F364], &D_800B72B8[D_8007F364]);
        func_80055BD4(&D_8007FC30[D_8007F364], &D_800B72E8[D_8007F364]);
        func_8004E178();
    }
}
