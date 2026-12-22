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
