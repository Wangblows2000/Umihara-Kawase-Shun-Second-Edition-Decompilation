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

extern short kMusicReverbDepths[];
extern unsigned char gHudGlyphs[][40];
unsigned short gFontClut;
extern char *kXaFileNames[];
extern unsigned char kXaChannels[][2];
extern int kXaLengths[];
int gXaEndPos;
extern unsigned short gStageFlags;
extern short gTimeLeftFrames;
extern unsigned char gTimeLeftMinutes;
extern short gTimeLeftSeconds;
extern short gTimerBlinkCount;
extern unsigned short gHudMessageText[];

short gMusicReverbDelay;
short kMusicFadeTimes[3];
short gHudMessageWidth;
short gHudMessageTimer;
short gHudMessageLength;
int *gMusicData;
short gMusicBusy;
short gMusicVabId;
short gMusicSeqId;
char *gMusicSeqData;
extern int kMusicVabNames[];
extern int kMusicSeqNames[];
extern short kMusicReverbTypes[];
extern char gMusicBuffer[];
void *FileLoad(char *name, void *dest);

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
    short bank;  /* index into gSeSampleAddrs (SPU address table) */
    short prio;
    short note;
    short vol;
} SeEntry;

extern SeEntry kSeTable[];
extern unsigned long gSeSampleAddrs[];
short gSeSampleCount;
short gSeVoiceIndex;
short gSeVoiceIds[2];
int gSeSpuBase;
int gSoundUnused;
int gSeSpuSize;
extern char kSeFileName[];
extern char gSeqAttrTable[];
short gSeVoicePriorities[2];

typedef struct {
    char s[18];
} McPrefix;
extern unsigned char gCardFileName[];
extern unsigned char kAsciiToGameChar[];
int gXaCurrentPos;
short gXaPollTimer;
int gXaStartPos;
short gMusicIndex;
short gCardInfoResult;
short gCardState;
short gCardFileCount;
short gCardRequestPending;
int gCardSwEventDone;
int gCardSwEventError;
int gCardSwEventTimeout;
int gCardSwEventNew;
int gCardHwEventDone;
int gCardHwEventError;
int gCardHwEventTimeout;
int gCardHwEventNew;
short gCardJustFormatted;

void HudFormatTime(unsigned char *p)
{
    short t;

    p[0] = gTimeLeftMinutes;
    if (gTimerBlinkCount < 30) {
        p[1] = 0xFF;
    } else {
        p[1] = 10;
    }
    p[2] = gTimeLeftSeconds / 10;
    p[3] = gTimeLeftSeconds % 10;
    if (gTimerBlinkCount < 30) {
        p[4] = 0xFF;
    } else {
        p[4] = 11;
    }
    t = gTimeLeftFrames * 100 / 60;
    p[5] = t / 10;
    p[6] = t % 10;
}

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE;

extern DR_MODE gHudDrawModes[];
extern SPRT gHudScoreLabelSprites[];
extern SPRT gHudScoreSprites[];
extern SPRT gHudTimeSprites[];
extern SPRT gHudLivesSprites[];
extern SPRT gHudFieldSprites[];
extern SPRT gHudMessageSprites[][12];
short gFontTPage;
unsigned char gHudLivesCache[4];
unsigned char gHudScoreCache[8];
unsigned char gHudTimeCache[8];
extern unsigned char kHudGlyphCodes[];
typedef struct {
    short unk0;
    char pad2[0x26];
} StageDef; /* 0x28 */
extern StageDef gStageDefs[];
extern short gStageIndex;

static inline void HudInitSpriteInline(SPRT *p, short x, short y, short w, short h, unsigned short u,
                                      unsigned short v, short clut)
{
    p->len = 4;
    p->code = 0x64;
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->x0 = x;
    p->y0 = y;
    p->u0 = u;
    p->v0 = v;
    p->w = w;
    p->h = h;
    p->clut = gFontClut + clut;
}

static inline void HudReadGlyphInline(unsigned char *dst, unsigned short c)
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
    StoreImage(&r, buf);
    DrawSync(0);
    for (j = 0; j < 0x30; j += 6) {
        for (i = 0; i < 5; i++) {
            *dst++ = buf[j + i + odd];
        }
    }
}

static inline void HudDrawFieldNumberInline(short n)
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
    HudUpdateGlyphs(a, b, 4, work, &r);
    DrawSync(0);
}

void HudInit(void)
{
    short i;
    short j;

    for (i = 0; i < 2; i++) {
        SetDrawMode(&gHudDrawModes[i], 0, 0, gFontTPage, 0);
        HudInitSpriteInline(&gHudScoreLabelSprites[i], 0x28, 0x40, 0x14, 8, 0xB0, 0, 3);
        HudInitSpriteInline(&gHudScoreSprites[i], 0x3C, 0x40, 0x3C, 8, 0xC4, 0, 1);
        HudInitSpriteInline(&gHudTimeSprites[i], 0xD2, 0x40, 0x46, 8, 0xB0, 8, 1);
        HudInitSpriteInline(&gHudLivesSprites[i], 0xF0, 0x90, 0x28, 8, 0xB0, 0x18, 1);
        HudInitSpriteInline(&gHudFieldSprites[i], 0xF0, 0x98, 0x28, 8, 0xD8, 0x18, 5);
        for (j = 0; j < 12; j++) {
            (gHudMessageSprites[i] + j)->len = 4;
            (gHudMessageSprites[i] + j)->code = 0x64;
            (gHudMessageSprites[i] + j)->w = 16;
            (gHudMessageSprites[i] + j)->h = 16;
            SetShadeTex(&gHudMessageSprites[i][j], 1);
            SetSemiTrans(&gHudMessageSprites[i][j], 0);
            gHudMessageSprites[i][j].y0 = 0x68;
        }
    }
    for (i = 0; i < 8; i++) {
        gHudScoreCache[i] = 0xFE;
    }
    for (i = 0; i < 8; i++) {
        gHudTimeCache[i] = 0xFE;
    }
    for (i = 0; i < 4; i++) {
        gHudLivesCache[i] = 0xFE;
    }
    for (i = 0; i < 14; i++) {
        HudReadGlyphInline(gHudGlyphs[i], kHudGlyphCodes[i]);
    }
    HudDrawFieldNumberInline(gStageDefs[gStageIndex].unk0);
    gHudMessageTimer = 0;
}

extern Player gPlayer;
short gDrawBufferIndex;
extern OTBUF gHudOrderTable[];
extern unsigned char gHudScorePixels[];
extern unsigned char gHudTimePixels[];
extern unsigned char gHudLivesPixels[];

static inline void HudFormatLivesInline(unsigned char *dst, short n)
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

void HudDraw(void)
{
    unsigned char score[8];
    unsigned char time[8];
    unsigned char lives[8];
    RECT r;
    short i;
    short x;
    short c;

    FormatScoreDigits(score, gPlayer.unk1A8);
    HudFormatTime(time);
    HudFormatLivesInline(lives, gPlayer.unk1AC);
    r.x = 0x171;
    r.y = 0;
    r.w = 0;
    r.h = 8;
    HudUpdateGlyphs(gHudScoreCache, score, 6, gHudScorePixels, &r);
    r.x = 0x16C;
    r.y = 8;
    r.w = 0;
    r.h = 8;
    HudUpdateGlyphs(gHudTimeCache, time, 7, gHudTimePixels, &r);
    r.x = 0x16C;
    r.y = 0x18;
    r.w = 0;
    r.h = 8;
    HudUpdateGlyphs(gHudLivesCache, lives, 4, gHudLivesPixels, &r);
    if (*(short *)&gTimeLeftMinutes == 0 && gTimeLeftSeconds < 30) {
        gHudTimeSprites[gDrawBufferIndex].clut = gFontClut + 2;
    } else {
        gHudTimeSprites[gDrawBufferIndex].clut = gFontClut + 3;
    }
    if (gHudMessageTimer != 0) {
        if ((gHudMessageTimer & 0x8020) != 0x8020) {
            x = 0xA0 - gHudMessageWidth / 2;
            for (i = 0; i < gHudMessageLength; i++) {
                c = gHudMessageText[i];
                if (c & 0xFF) {
                    if (c & 0x8000) {
                        gHudMessageSprites[gDrawBufferIndex][i].w = 16;
                        gHudMessageSprites[gDrawBufferIndex][i].u0 = (c & 0xF) * 16;
                        gHudMessageSprites[gDrawBufferIndex][i].v0 = (c & 0xF0) - 0x40;
                    } else {
                        gHudMessageSprites[gDrawBufferIndex][i].w = 12;
                        gHudMessageSprites[gDrawBufferIndex][i].u0 = (c & 0xF) * 12;
                        gHudMessageSprites[gDrawBufferIndex][i].v0 = (c & 0xF0) - 0x80;
                    }
                    gHudMessageSprites[gDrawBufferIndex][i].x0 = x;
                    gHudMessageSprites[gDrawBufferIndex][i].clut = gFontClut + ((unsigned short)(c & 0xF00) >> 8);
                    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudMessageSprites[gDrawBufferIndex][i]);
                }
                if (c & 0x8000) {
                    x += 16;
                } else {
                    x += 12;
                }
            }
        }
        if (!(--gHudMessageTimer & 0x7FFF)) {
            gHudMessageTimer = 0;
        }
    }
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudScoreLabelSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudScoreSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudTimeSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudLivesSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudFieldSprites[gDrawBufferIndex]);
    AddPrim(&gHudOrderTable[gDrawBufferIndex], &gHudDrawModes[gDrawBufferIndex]);
}

void HudReadGlyph(unsigned char *dst, unsigned short c)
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
    StoreImage(&r, buf);
    DrawSync(0);
    for (j = 0; j < 0x30; j += 6) {
        for (i = 0; i < 5; i++) {
            *dst++ = buf[j + i + odd];
        }
    }
}

void HudInitSprite(SPRT *p, short x, short y, short w, short h, unsigned short u, unsigned short v, short clut)
{
    p->len = 4;
    p->code = 0x64;
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->u0 = u;
    p->v0 = v;
    p->x0 = x;
    p->y0 = y;
    p->w = w;
    p->h = h;
    p->clut = gFontClut + clut;
}

void HudCopyGlyph(short idx, unsigned char *dst, short stride)
{
    unsigned char *src;
    short i;

    if (idx >= 0) {
        src = gHudGlyphs[idx];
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

void HudFormatLives(unsigned char *dst, short n)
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

void HudDrawFieldNumber(short n)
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
    HudUpdateGlyphs(a, b, 4, work, &r);
    DrawSync(0);
}

void PlayerAddLives(Player *p, short n)
{
    short v;

    SoundPlaySe(0x13);
    v = n + p->unk1AC;
    if (v >= 100) {
        v = 99;
    }
    p->unk1AC = v;
}

void PlayerAddScore(Player *p, short n)
{
    int v;

    if (!(gStageFlags & 0x100)) {
        v = n + p->unk1A8;
        if (v > 999999) {
            v = 999999;
        }
        p->unk1A8 = v;
    }
}

void HudSetMessage(unsigned short *src, short n, short a2)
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
        gHudMessageText[i] = c;
        if (c & 0x8000) {
            w += 16;
        } else {
            w += 12;
        }
    }
    gHudMessageLength = n;
    gHudMessageWidth = w;
    gHudMessageTimer = a2;
}
