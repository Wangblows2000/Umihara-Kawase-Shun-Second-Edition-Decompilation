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

short ReplayAddRecord(void);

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

void LogoMovieInitDecoder(Stream *s, short a1, short a2, short a3, short a4);
void LogoMovieInitStream();
void LogoMovieDecodeVlc(Stream *s);
void LogoMovieWaitFrame();
void LogoMovieDecodeCallback(void);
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
