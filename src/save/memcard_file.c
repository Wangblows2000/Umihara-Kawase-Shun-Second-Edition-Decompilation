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
static inline void XaRestartInline(void)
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
