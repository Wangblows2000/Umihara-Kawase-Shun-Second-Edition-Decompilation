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

INCLUDE_RODATA("asm/nonmatchings/code_800396C8", kSeFileName);

void SoundInit(void)
{
    unsigned char mix[4];
    int *p;
    int base;
    short i;

    gMusicData = 0;
    gMusicReverbDelay = 0;
    gMusicIndex = 0;
    gMusicBusy = 0;
    gSoundUnused = 0;
    SsInit();
    mix[0] = mix[2] = 0x80;
    mix[1] = mix[3] = 0;
    CdMix(mix);
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialAttr(0, 1, 0);
    SsSetSerialVol(0, 0x64, 0x64);
    p = FileLoad(kSeFileName, 0);
    gSeSampleCount = p[0] / 4 - 1;
    if (gSeSampleCount >= 25) {
        FatalError();
    }
    base = p[0];
    gSeSpuSize = p[gSeSampleCount] - base - gSeSampleCount * 64 + 0x40;
    gSeSpuBase = SpuMalloc(gSeSpuSize);
    if (gSeSpuBase == -1) {
        FatalError();
    }
    for (i = 0; i <= gSeSampleCount; i++) {
        gSeSampleAddrs[i] = gSeSpuBase + p[i] - base - i * 64 + 0x40;
    }
    for (i = 0; i < gSeSampleCount; i++) {
        if ((int)(gSeSampleAddrs[i + 1] - gSeSampleAddrs[i]) > 0) {
            SpuSetTransferStartAddr(gSeSampleAddrs[i]);
            SpuWrite((char *)p + p[i] + 0x40, gSeSampleAddrs[i + 1] - gSeSampleAddrs[i]);
            SpuIsTransferCompleted(1);
        }
    }
    FileRelease(p);
    for (i = 0; i < 2; i++) {
        gSeVoicePriorities[i] = gSeVoiceIds[i] = 0;
    }
    gSeVoiceIndex = 0;
    SsSetReservedVoice(0x16);
    SsSetTableSize(gSeqAttrTable, 1, 1);
    SsSetTickMode(0x1000);
    SsStart();
    SsUtSetReverbType(0);
    SsUtSetReverbFeedback(0);
    SsUtSetReverbDelay(0);
    SsUtReverbOn();
    SsSetRVol(0, 0);
    SsUtSetReverbDepth(0, 0);
}

void MusicPlay(short n)
{
    int *p;
    char *q;

    if (gMusicData != 0) {
        gMusicBusy = 1;
        SsUtReverbOff();
        SsSetRVol(0, 0);
        SsSeqStop(gMusicSeqId);
        SsSeqClose(gMusicSeqId);
        SsVabClose(gMusicVabId);
        gMusicData = 0;
        gMusicReverbDelay = 0;
        gMusicBusy = 0;
    }
    if (n < 0) {
        gMusicIndex = -1;
        return;
    }
    p = FileLoad(kMusicSeqNames[n], gMusicBuffer);
    gMusicData = p;
    q = (char *)p + p[0];
    gMusicSeqData = (char *)p + p[1];
    gMusicVabId = SoundLoadVabBody(kMusicVabNames[n], q);
    gMusicSeqId = SsSeqOpen(gMusicSeqData, gMusicVabId);
    SsUtSetReverbType(kMusicReverbTypes[n]);
    SsUtSetReverbFeedback(0);
    SsUtSetReverbDelay(0);
    if (kMusicReverbTypes[n] != 0) {
        gMusicReverbDelay = 0x5A;
        SsUtReverbOn();
    } else {
        gMusicReverbDelay = 0;
        SsUtReverbOff();
    }
    SsSetRVol(0, 0);
    SsUtSetReverbDepth(0, 0);
    SsSetMVol(0x7F, 0x7F);
    SsSeqSetVol(0, 0x61, 0x61);
    SsSeqPlay(gMusicSeqId, 1, 0);
    gMusicBusy = 0;
    gMusicIndex = n;
}

void SoundPlaySe(short id)
{
    SpuVoiceAttr attr;
    short i;
    short bank;
    short best;
    short bi;
    short v;

    if (gMusicBusy != 0) {
        return;
    }
    if (id == 13) {
        for (i = 0; i < 2; i++) {
            v = i + 0x16;
            if (gSeVoiceIds[i] == 12) {
                SpuSetKey(0, 1 << v);
            }
        }
        return;
    }
    bank = kSeTable[id].bank;
    if (bank <= 0) {
        return;
    }
    if (bank >= gSeSampleCount) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (gSeVoiceIds[gSeVoiceIndex] == id) {
            break;
        }
        if (++gSeVoiceIndex >= 2) {
            gSeVoiceIndex = 0;
        }
    }
    if (i >= 2) {
        for (i = 0; i < 2; i++) {
            if (SpuGetKeyStatus(1 << (short)(gSeVoiceIndex + 0x16)) != 1) {
                break;
            }
            if (++gSeVoiceIndex >= 2) {
                gSeVoiceIndex = 0;
            }
        }
        if (i >= 2) {
            best = 0xFF;
            bi = 0;
            for (i = 0; i < 2; i++) {
                if (gSeVoicePriorities[gSeVoiceIndex] < best) {
                    best = gSeVoicePriorities[gSeVoiceIndex];
                    bi = gSeVoiceIndex;
                }
                if (++gSeVoiceIndex >= 2) {
                    gSeVoiceIndex = 0;
                }
            }
            if (best > kSeTable[id].prio) {
                return;
            }
            gSeVoiceIndex = bi;
        }
    }
    gSeVoiceIds[gSeVoiceIndex] = id;
    gSeVoicePriorities[gSeVoiceIndex] = kSeTable[id].prio;
    attr.voice = 1 << (short)(gSeVoiceIndex + 0x16);
    attr.mask = 0;
    attr.volume.left = attr.volume.right = kSeTable[id].vol;
    attr.volmode.left = attr.volmode.right = 0;
    attr.volumex.left = attr.volumex.right = 0;
    attr.pitch = 0x1000;
    attr.note = kSeTable[id].note;
    attr.sample_note = 0x4000;
    attr.addr = gSeSampleAddrs[bank];
    attr.loop_addr = gSeSampleAddrs[bank];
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
    SpuSetKeyOnWithAttr(&attr);
}

void XaPlayTrack(short n)
{
    unsigned char file[0x28];
    unsigned char param[8];
    int pos;

    CdControlB(8, 0, 0);
    if (n >= 0) {
        param[0] = 1;
        param[1] = kXaChannels[n][0];
        while (!CdSearchFile(file, kXaFileNames[n])) {
        }
        pos = CdPosToInt(file);
        gXaStartPos = pos;
        gXaCurrentPos = pos;
        gXaPollTimer = 0;
        gXaEndPos = pos + kXaLengths[n];
        while (!CdControlB(2, file, 0)) {
        }
        while (!CdControlB(0xD, param, 0)) {
        }
        while (!CdRead2(0x48)) {
        }
    }
}

/* inlined copy of XaRestart (separate scope keeps &buf from being CSEd) */
static inline void XaRestartInline(void)
{
    char buf[8];

    CdIntToPos(gXaStartPos, buf);
    if (CdControl(0x1B, buf, 0) == 1) {
        gXaCurrentPos = gXaStartPos;
    }
}

void XaUpdateLoop(void)
{
    unsigned char res[8];
    int v;
    int pos;

    if (gXaPollTimer >= 0) {
        if (++gXaPollTimer >= 0x20) {
            gXaPollTimer = 0;
            v = CdSync(1, res);
            if (v == 5 || (v == 2 && (gXaCurrentPos > gXaEndPos || gXaCurrentPos < gXaStartPos))) {
                XaRestartInline();
            } else if (v == 2) {
                if (CdLastCom() == 0x11) {
                    pos = CdPosToInt(&res[5]);
                    if (pos > 0) {
                        gXaCurrentPos = pos;
                    }
                }
                CdControlF(0x11, 0);
            }
        }
    }
}

void SoundStopAllSe(void)
{
    short i;
    int m;

    for (i = 0; i < 2; i++) {
        m = 1 << (short)(i + 0x16);
        do {
            SpuSetKey(0, m);
        } while (SpuGetKeyStatus(m));
    }
}

void MusicResetVolume(void)
{
    SsSeqSetVol(0, 0x61, 0x61);
}

void MusicSetPauseVolume(short a)
{
    if (a) {
        SsSeqSetVol(0, 0x61, 0x61);
    } else {
        SsSeqSetVol(0, 0x48, 0x48);
    }
}

void SoundTick(void)
{
    SsSeqCalledTbyT();
    if (gMusicReverbDelay != 0) {
        if (--gMusicReverbDelay == 0) {
            SsSetRVol(0x7F, 0x7F);
            SsUtSetReverbDepth(kMusicReverbDepths[gMusicIndex], kMusicReverbDepths[gMusicIndex]);
        }
    }
}

void MusicFadeOut(short a)
{
    if (a < 0) {
        a = 0;
    }
    if (a >= 3) {
        a = 2;
    }
    if (gMusicIndex >= 0) {
        SsSeqSetCrescendo(gMusicSeqId, -0x78, kMusicFadeTimes[a]);
    }
}

void XaStopLoopCheck(void)
{
    gXaPollTimer = -1;
}

void XaRestart(void)
{
    char buf[8];

    CdIntToPos(gXaStartPos, buf);
    if (CdControl(0x1B, buf, 0) == 1) {
        gXaCurrentPos = gXaStartPos;
    }
}

void CardInit(void)
{
    gCardSwEventDone = OpenEvent(0xF4000001, 4, 0x2000, 0);
    gCardSwEventError = OpenEvent(0xF4000001, 0x8000, 0x2000, 0);
    gCardSwEventTimeout = OpenEvent(0xF4000001, 0x100, 0x2000, 0);
    gCardSwEventNew = OpenEvent(0xF4000001, 0x2000, 0x2000, 0);
    gCardHwEventDone = OpenEvent(0xF0000011, 4, 0x2000, 0);
    gCardHwEventError = OpenEvent(0xF0000011, 0x8000, 0x2000, 0);
    gCardHwEventTimeout = OpenEvent(0xF0000011, 0x100, 0x2000, 0);
    gCardHwEventNew = OpenEvent(0xF0000011, 0x2000, 0x2000, 0);
    InitCARD(1);
    StartCARD();
    _bu_init();
    EnableEvent(gCardSwEventDone);
    EnableEvent(gCardSwEventError);
    EnableEvent(gCardSwEventTimeout);
    EnableEvent(gCardSwEventNew);
    EnableEvent(gCardHwEventDone);
    EnableEvent(gCardHwEventError);
    EnableEvent(gCardHwEventTimeout);
    EnableEvent(gCardHwEventNew);
    gCardFileCount = 0;
    gCardRequestPending = 0;
    gCardInfoResult = 0;
    gCardState = 0;
    gCardJustFormatted = 0;
}

/* Memory card file name prefix; also used by the save code (code_8003B900) */
const char kCardFilePrefix[] = "bu00:BISLPS-00643";

unsigned char *CardMakeFileName(unsigned char *src, short port)
{
    short i;
    short j;
    unsigned char c;
    int k;
    int mask;

    *(McPrefix *)gCardFileName = *(McPrefix *)kCardFilePrefix;
    for (i = 0; i < 8; i++) {
        c = src[i];
        if (c == 0) {
            break;
        }
        for (j = 0; j < 0x5F; j++) {
            if (kAsciiToGameChar[j] == c) {
                j += 0x20;
                goto found;
            }
        }
        j = 0;
    found:
        gCardFileName[0x11 + i] = j;
    }
    for (; i < 8; i++) {
        gCardFileName[0x11 + i] = 0;
    }
    for (i = 7; i >= 0; i--) {
        if (gCardFileName[0x11 + i] != ' ') {
            break;
        }
        gCardFileName[0x11 + i] = 0;
    }
    if (strcmp(gCardFileName, kCardFilePrefix) == 0) {
        return 0;
    }
    if ((unsigned short)(port + 1) >= 2) {
        mask = 0;
        for (k = 0; k < 6; k++) {
            mask <<= 1;
            if (gCardFileName[0x11 + k] == '*') {
                gCardFileName[0x11 + k] = 'a';
                mask |= 1;
            }
            if (gCardFileName[0x11 + k] == '?') {
                gCardFileName[0x11 + k] = '>';
                mask |= 1;
            }
        }
        if (mask) {
            for (k = 0; k < 6; k++) {
                if (gCardFileName[0x11 + k] == 0) {
                    gCardFileName[0x11 + k] = ' ';
                }
            }
            gCardFileName[0x17] = '0' + ((mask >> 3) & 7);
            gCardFileName[0x18] = '0' + (mask & 7);
            gCardFileName[0x19] = 0;
        }
    }
    return gCardFileName;
}
