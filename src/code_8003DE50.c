#include "common.h"
short gReplayInfo;
short gReplayInfoLength;
short gReplayInfoResult;
short gReplayInfoBlocks;
short ReplayGetIndex(short idx);
char *gTvMovieRingBuffer;
char *gTvMovieVlcBuffer0;
char *gTvMovieVlcBuffer1;
char *gTvMovieImageBuffer0;
char *gTvMovieImageBuffer1;
short gTvMovieLastVSync;
void VSyncHandler(void);
short gDisplayBufferIndex;
short gFlipEnabled;
unsigned int gPadRaw;
short gDrawBufferIndex;
void NameEntryDrawWithMovie(void);
int gLogoMovieDone;
extern short gStageIndex;
extern short gStageRunFlags;

typedef struct {
    unsigned short unk0;
    unsigned short unk2;
    unsigned short unk4;
    unsigned short unk6;
} SndEntry;

extern SndEntry gReplayLoadBuffer[];
extern SndEntry *kDemoReplays[];
extern SndEntry *kLessonReplays[];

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
unsigned short *gReplayData;
unsigned short gReplayRepeatCount;
unsigned short gReplayFirst;
unsigned short gReplayPos;
short gReplayRecordIndex;
short gReplayState;
int gLogoMovieRingBuffer;
int gLogoMovieVlcBuffer0;
int gLogoMovieVlcBuffer1;
int gLogoMovieImageBuffer0;
int gLogoMovieImageBuffer1;
int gLogoMovieWidth;
int gLogoMovieHeight;
extern unsigned short gReplayRing[];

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

extern Stream gLogoMovieDecoder;

int LogoMovieReadFrame(Stream *s);
void LogoMovieStartRead(int arg0);

/* Inline copies of ReplayGetCount / ReplayRingAt (the originals are inlined
 * into earlier functions of this TU, so they must be visible before use). */
static inline short ReplayGetCountInline(void) {
    unsigned short i = gReplayFirst;
    int n = 0;

    for (;;) {
        if (gReplayRing[i] == 0xFFFF) {
            if (!(gReplayRing[i + 3] & 0x8000)) {
                n++;
            }
            return n;
        }
        i = gReplayRing[i];
        n++;
    }
}

static inline unsigned short ReplayRingGetInline(short i) {
    if (i >= 0x1000) {
        i -= 0x1000;
    }
    return gReplayRing[i];
}

static inline unsigned short ReplayRingNextInline(unsigned short i) {
    return gReplayRing[i];
}

static inline unsigned short *ReplayRingAtInline(short x) {
    int t;

    while ((unsigned short)x >= 0x1000) {
        t = x;
        if (t >= 0) {
            x = t - ((t >> 12) << 12);
        } else {
            x += 0x1000;
        }
    }
    return &gReplayRing[x];
}

void ReplayDropOldest(void) {
    if (*ReplayRingAtInline(gReplayFirst) != 0xFFFF) {
        gReplayFirst = *ReplayRingAtInline(gReplayFirst);
    }
}

short ReplayAddRecord(void);

void ReplayBegin(short id) {
    short d;

    if (id >= 0) {
        switch (id & 0xFF00) {
        case 0:
            gReplayData = (unsigned short *)kDemoReplays[id & 0xFF];
            gReplayPos = 2;
            gReplayRepeatCount = 0;
            break;
        case 0x2000:
            gReplayData = (unsigned short *)gReplayLoadBuffer;
            gReplayPos = 2;
            gReplayRepeatCount = 0;
            break;
        case 0x3000:
            gReplayData = (unsigned short *)kLessonReplays[id & 0xFF];
            gReplayPos = 2;
            gReplayRepeatCount = 0;
            break;
        }
        return;
    }
    gReplayData = gReplayRing;
    if ((unsigned short)gReplayState & 0x8000) {
        gReplayRing[0] = 0xFFFF;
        gReplayRing[1] = 4;
        gReplayFirst = 0;
        gReplayRecordIndex = 0;
        gReplayPos = 0;
        gReplayState = 0;
        gReplayRing[2] = 0;
        gReplayRing[3] = 0x8000;
    }
    for (;;) {
        gReplayRecordIndex = ReplayAddRecord();
        d = gReplayRecordIndex - gReplayFirst;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        ReplayDropOldest();
    }
    gReplayState &= 0xBFFF;
    *ReplayRingAtInline(gReplayRecordIndex) = 0xFFFF;
    *ReplayRingAtInline(gReplayRecordIndex + 1) = 6;
    *ReplayRingAtInline(gReplayRecordIndex + 2) = gStageIndex;
    *ReplayRingAtInline(gReplayRecordIndex + 3) = gStageRunFlags & 1;
    gReplayRepeatCount = 0;
    gReplayPos = gReplayRecordIndex + 4;
    *ReplayRingAtInline(gReplayPos) = 0xFFFF;
    *ReplayRingAtInline(gReplayPos + 1) = 0xFFFF;
}

void ReplayAddSeparator(void) {
    short d;

    if ((unsigned short)gReplayState & 0x8000) {
        gReplayRing[0] = 0xFFFF;
        gReplayRing[1] = 4;
        gReplayFirst = 0;
        gReplayRecordIndex = 0;
        gReplayPos = 0;
        gReplayState = 0;
        gReplayRing[2] = 0;
        gReplayRing[3] = 0x8000;
    }
    for (;;) {
        gReplayRecordIndex = ReplayAddRecord();
        d = gReplayRecordIndex - gReplayFirst;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        ReplayDropOldest();
    }
    *ReplayRingAtInline(gReplayRecordIndex) = 0xFFFF;
    *ReplayRingAtInline(gReplayRecordIndex + 1) = 4;
    *ReplayRingAtInline(gReplayRecordIndex + 2) = 0;
    *ReplayRingAtInline(gReplayRecordIndex + 3) = 0x4000;
}

void ReplayEndRecording(unsigned short a) {
    short s;
    short d;
    short t;

    if ((unsigned short)gReplayState & 0x8000) {
        gReplayRing[0] = 0xFFFF;
        gReplayRing[1] = 4;
        gReplayRing[3] = 0x8000;
        gReplayFirst = 0;
        gReplayRecordIndex = 0;
        gReplayPos = 0;
        gReplayState = 0;
        gReplayRing[2] = 0;
        gReplayState = 0x4000;
        return;
    }
    if ((unsigned short)gReplayState & 0x4000) {
        return;
    }
    gReplayState |= 0x4000;
    *ReplayRingAtInline(gReplayRecordIndex + 3) = (*ReplayRingAtInline(gReplayRecordIndex + 3) & 0xFCFF) | ((a & 3) << 8);
    s = gReplayRecordIndex;
    t = s + *ReplayRingAtInline(s + 1);
    if ((unsigned short)t < 0x1000) {
        s = t;
    } else {
        s = t - 0x1000;
    }
    for (;;) {
        d = s - gReplayFirst;
        if (d < 0) {
            d += 0x1000;
        }
        if (d < 0xFFA) {
            break;
        }
        ReplayDropOldest();
    }
}

void ReplayRecordPad(unsigned short v) {
    short d;

    if ((unsigned short)gReplayState & 0xC000) {
        return;
    }
    if (*ReplayRingAtInline(gReplayPos) == v) {
        ReplayRingAtInline(gReplayPos + 1); /* result unused in the original */
        (*ReplayRingAtInline(gReplayPos + 1))++;
        return;
    }
    if (*ReplayRingAtInline(gReplayPos) != 0xFFFF) {
        d = gReplayPos;
        gReplayPos = d + 2;
        if (gReplayPos >= 0x1000) {
            gReplayPos = 0;
        }
        if (gReplayPos == gReplayFirst) {
            ReplayDropOldest();
            if (gReplayPos == gReplayFirst) {
                *ReplayRingAtInline(gReplayRecordIndex + 1) = 4;
                *ReplayRingAtInline(gReplayRecordIndex + 3) = 0x8000;
                gReplayState |= 0x8000;
                return;
            }
        }
    }
    *ReplayRingAtInline(gReplayPos) = v;
    *ReplayRingAtInline(gReplayPos + 1) = 0;
    d = gReplayPos - gReplayRecordIndex;
    if (d < 0) {
        d += 0x1000;
    }
    *ReplayRingAtInline(gReplayRecordIndex + 1) = d + 2;
}

short ReplayGetIndex(short idx) {
    short n = ReplayGetCountInline();
    unsigned short i;
    short k;

    if (idx < n) {
        idx++;
        idx = n - idx;
    } else {
        idx = 0;
    }
    i = gReplayFirst;
    for (k = 0; k < idx; k++) {
        if (gReplayRing[i] == 0xFFFF) {
            return -1;
        }
        i = gReplayRing[i];
    }
    return i;
}

static inline short ReplayRingAddInline(short a, short b) {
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

short *ReplayGetInfo(short a) {
    short r = ReplayGetIndex(a);
    short t;
    unsigned short v;

    v = gReplayRing[ReplayRingAddInline(r, 3)];
    if (v & 0xC000) {
        gReplayInfo = -1;
        gReplayInfoBlocks = 0;
        gReplayInfoLength = 0;
        gReplayInfoResult = 0;
    } else {
        gReplayInfo = gReplayRing[ReplayRingAddInline(r, 2)];
        t = r;
        t++;
        if (t >= 0x1000) {
            t -= 0x1000;
        }
        gReplayInfoLength = gReplayRing[t];
        gReplayInfoResult = (v >> 8) & 3;
        gReplayInfoBlocks = (gReplayInfoLength + 0x2101) / 0x2000;
    }
    return &gReplayInfo;
}

void ReplayInit(void) {
    gReplayRing[0] = 0xFFFF;
    gReplayRing[1] = 4;
    gReplayFirst = 0;
    gReplayRecordIndex = 0;
    gReplayPos = 0;
    gReplayState = 0;
    gReplayRing[2] = 0;
    gReplayRing[3] = 0x8000;
}

unsigned short ReplayReadPad(void) {
    unsigned short idx = gReplayPos;

    if (idx >= 0x1000) {
        return 0xFFFF;
    }
    if (idx >= gReplayData[1]) {
        return 0xFFFF;
    }
    if (--gReplayRepeatCount == 0xFFFF) {
        gReplayPos = idx + 2;
        if (gReplayPos >= 0x1000) {
            return 0;
        }
        gReplayRepeatCount = gReplayData[gReplayPos + 1];
    }
    return gReplayData[gReplayPos];
}

short ReplayGetCount(void) {
    unsigned short i = gReplayFirst;
    int n = 0;

    for (;;) {
        if (gReplayRing[i] == 0xFFFF) {
            if (!(gReplayRing[i + 3] & 0x8000)) {
                n++;
            }
            return n;
        }
        i = gReplayRing[i];
        n++;
    }
}

unsigned short *ReplayRingAt(short x) {
    int t;

    while ((unsigned short)x >= 0x1000) {
        t = x;
        if (t >= 0) {
            x = t - ((t >> 12) << 12);
        } else {
            x += 0x1000;
        }
    }
    return &gReplayRing[x];
}


void ReplayClear(void) {
    gReplayRing[0] = 0xFFFF;
    gReplayRing[1] = 4;
    gReplayFirst = 0;
    gReplayRecordIndex = 0;
    gReplayPos = 0;
    gReplayState = 0;
    gReplayRing[2] = 0;
    gReplayRing[3] = 0x8000;
}

void ReplayLoadStage(int id) {
    switch (id & 0xFF00) {
    case 0:
        gStageIndex = kDemoReplays[id & 0xFF]->unk4;
        gStageRunFlags = kDemoReplays[id & 0xFF]->unk6 & 0xF;
        break;
    case 0x2000:
        gStageIndex = gReplayLoadBuffer[0].unk4;
        gStageRunFlags = gReplayLoadBuffer[0].unk6 & 0xF;
        break;
    case 0x3000:
        gStageIndex = kLessonReplays[id & 0xFF]->unk4;
        gStageRunFlags = kLessonReplays[id & 0xFF]->unk6 & 0xF;
        break;
    }
}

short ReplayRingAdd(short a, short b) {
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

void LogoMovieInitDecoder(Stream *s, short a1, short a2, short a3, short a4);
void LogoMovieInitStream();
void LogoMovieDecodeVlc(Stream *s);
void LogoMovieWaitFrame();
void LogoMovieDecodeCallback(void);
/* The pad word gPadRaw is read with an absolute lui/lw here although the
 * rest of this TU reaches it through $gp (the original assembler only saw
 * its definition later in the file). maspsx makes every access to a symbol
 * defined in the TU gp-relative, so name it as gMapAttrsAbove + 4 (same address,
 * not defined here) to keep the absolute form. */
extern unsigned int gMapAttrsAbove[2];

int LogoMoviePlay(void) {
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

    gLogoMovieRingBuffer = (int)buf0;
    gLogoMovieVlcBuffer0 = (int)buf1;
    gLogoMovieVlcBuffer1 = (int)buf2;
    gLogoMovieImageBuffer0 = (int)buf3;
    gLogoMovieImageBuffer1 = (int)buf4;
    while (CdSearchFile(fp, "\\XING119.STR;1") == 0) {
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = 320;
    rect.h = 480;
    ClearImage(&rect, 0, 0, 0);
    LogoMovieInitDecoder(&gLogoMovieDecoder, 0x40, 0x14, 0x40, 0x104);
    LogoMovieInitStream(fp, LogoMovieDecodeCallback);
    LogoMovieDecodeVlc(&gLogoMovieDecoder);
    s = &gLogoMovieDecoder;
    gLogoMovieDone = 0;
    do {
        DecDCTin(*(s->vlcbuf + s->vlcid), 2);
        DecDCTout(*(s->imgbuf + s->imgid), s->slice.w * s->slice.h / 2);
        LogoMovieDecodeVlc(s);
        LogoMovieWaitFrame(s, 0);
        VSync(0);
        y = (s->rectid == 0);
        y *= 240;
        SetDefDispEnv(&disp, 0, y, 320, 240);
        SetDefDrawEnv(&draw, 0, y, 320, 240);
        draw.isbg = 0;
        PutDispEnv(&disp);
        PutDrawEnv(&draw);
        SetDispMask(1);
    } while (gLogoMovieDone != 1);
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(9, 0, 0);
    if (gLogoMovieDone == 0) {
        ResetGraph(0);
        VSync(10);
        return 0;
    }
    for (i = 0; i < 60; i++) {
        VSync(0);
        if (gMapAttrsAbove[1] & 0x800) {
            return 0;
        }
    }
    return 1;
}

void LogoMovieDecodeCallback(void) {
    RECT snap_rect;
    int id;

    id = gLogoMovieDecoder.imgid;
    snap_rect = gLogoMovieDecoder.slice;
    gLogoMovieDecoder.imgid = gLogoMovieDecoder.imgid ? 0 : 1;
    gLogoMovieDecoder.slice.x += gLogoMovieDecoder.slice.w;
    if (gLogoMovieDecoder.slice.x < gLogoMovieDecoder.rect[gLogoMovieDecoder.rectid].x + gLogoMovieDecoder.rect[gLogoMovieDecoder.rectid].w) {
        DecDCTout(gLogoMovieDecoder.imgbuf[gLogoMovieDecoder.imgid], gLogoMovieDecoder.slice.w * gLogoMovieDecoder.slice.h / 2);
    } else {
        gLogoMovieDecoder.isdone = 1;
        gLogoMovieDecoder.rectid = gLogoMovieDecoder.rectid ? 0 : 1;
        gLogoMovieDecoder.slice.x = gLogoMovieDecoder.rect[gLogoMovieDecoder.rectid].x;
        gLogoMovieDecoder.slice.y = gLogoMovieDecoder.rect[gLogoMovieDecoder.rectid].y;
    }
    LoadImage(&snap_rect, gLogoMovieDecoder.imgbuf[id]);
}

int LogoMovieReadFrame(Stream *dec) {
    int addr;
    StHEADER *sector;
    int cnt = 0x800000;
    RECT rect;

    while (StGetNext(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= 0x2D) {
        gLogoMovieDone = 1;
    }
    if (gLogoMovieWidth != sector->width || gLogoMovieHeight != sector->height) {
        rect.x = 0;
        rect.y = 8;
        rect.w = 320;
        rect.h = 224;
        ClearImage(&rect, 0xFF, 0xFF, 0xFF);
        rect.x = 0;
        rect.y = 248;
        rect.w = 320;
        rect.h = 224;
        ClearImage(&rect, 0xFF, 0xFF, 0xFF);
        gLogoMovieWidth = sector->width;
        gLogoMovieHeight = sector->height;
    }
    dec->rect[0].w = dec->rect[1].w = gLogoMovieWidth;
    dec->rect[0].h = dec->rect[1].h = gLogoMovieHeight;
    dec->slice.h = gLogoMovieHeight;
    return addr;
}

void LogoMovieInitDecoder(Stream *s, short a1, short a2, short a3, short a4) {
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
    s->vlcbuf[0] = gLogoMovieVlcBuffer0;
    s->vlcbuf[1] = gLogoMovieVlcBuffer1;
    s->imgbuf[0] = gLogoMovieImageBuffer0;
    s->imgbuf[1] = gLogoMovieImageBuffer1;
    s->rect[1].y = a4;
}

void LogoMovieInitStream(int arg0, int arg1) {
    gLogoMovieHeight = 0;
    gLogoMovieWidth = 0;
    DecDCTReset(0);
    DecDCToutCallback(arg1);
    StSetRing(gLogoMovieRingBuffer, 0x20);
    StSetStream(0, 1, -1, 0, 0);
    LogoMovieStartRead(arg0);
}

void LogoMovieDecodeVlc(Stream *s) {
    int i = 0x800000;
    int r;

    while ((r = LogoMovieReadFrame(s)) == 0) {
        if (--i == 0) {
            return;
        }
    }
    s->vlcid = s->vlcid == 0;
    DecDCTvlc(r, s->vlcbuf[s->vlcid]);
    StFreeRing(r);
}

void LogoMovieWaitFrame(Stream *dec) {
    volatile int cnt = 0x800000;

    while (dec->isdone == 0) {
        if (--cnt == 0) {
            printf("time out in decoding !\n");
            dec->isdone = 1;
            dec->rectid = dec->rectid == 0;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}

void LogoMovieStartRead(int arg0) {
    do {
        while (CdControl(2, arg0, 0) == 0) {
        }
    } while (CdRead2(0x1C0) == 0);
}

void TvMovieVSyncCallback(void) {
    if (gFlipEnabled) {
        PutDispEnv(&gDispEnvs[gDisplayBufferIndex]);
        gDisplayBufferIndex = !gDisplayBufferIndex;
        PutDrawEnv(&gDrawEnvs[gDisplayBufferIndex]);
        DrawOTag(&gOrderingTables[gDrawBufferIndex]);
        NameEntryDrawWithMovie();
    }
    gPadRaw = PadRead(0);
    if (gPadRaw & 0x10) {
        gPadRaw |= 0x40;
    }
    if (gPadRaw & 0x20) {
        gPadRaw |= 0x80;
    }
    gPadRaw &= ~0x30;
}

void NameEntryRunWithMovie(void) {
    char buf[0x13000];

    gTvMovieRingBuffer = buf;
    gTvMovieVlcBuffer0 = buf + 0x10000;
    gTvMovieVlcBuffer1 = buf + 0x11000;
    gTvMovieImageBuffer0 = buf + 0x12000;
    gTvMovieImageBuffer1 = buf + 0x12800;
    gFlipEnabled = 0;
    gTvMovieLastVSync = 0;
    VSyncCallback(TvMovieVSyncCallback);
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDisplayBufferIndex = 0;
    gDrawBufferIndex = 0;
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    gFlipEnabled = 1;
    while (TvMoviePlay()) {
    }
    gFlipEnabled = 0;
    VSyncCallback(VSyncHandler);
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

extern SPRT gTvMovieSprites[];
extern DR_MODE gTvMovieDrawModes[];
extern DECENV gTvMovieDecoder;
unsigned short GetTPage();

/* Draws the 16x64 strip of the slice the other movie player just finished
 * (D_800B7340 is its DECENV.rectid; `* 64` keeps the int-wide load). */
void NameEntryDrawWithMovie(void) {
    short v = VSync(1);

    if (gTvMovieLastVSync != v) {
        gTvMovieLastVSync = v;
        gDrawBufferIndex = gDrawBufferIndex == 0;
        ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
        SetSprt(&gTvMovieSprites[gDrawBufferIndex]);
        SetShadeTex(&gTvMovieSprites[gDrawBufferIndex], 1);
        gTvMovieSprites[gDrawBufferIndex].x0 = 0x34;
        gTvMovieSprites[gDrawBufferIndex].y0 = 0x8A;
        gTvMovieSprites[gDrawBufferIndex].w = 0x10;
        gTvMovieSprites[gDrawBufferIndex].h = 0x40;
        gTvMovieSprites[gDrawBufferIndex].u0 = 0;
        gTvMovieSprites[gDrawBufferIndex].v0 = ((gTvMovieDecoder.rectid - 1) & 3) * 64;
        SetDrawMode(&gTvMovieDrawModes[gDrawBufferIndex], 0, 0, GetTPage(2, 0, 0x200, 0x100), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex], &gTvMovieSprites[gDrawBufferIndex]);
        AddPrim(&gOrderingTables[gDrawBufferIndex], &gTvMovieDrawModes[gDrawBufferIndex]);
        RankingUpdateDuringMovie();
    }
}
