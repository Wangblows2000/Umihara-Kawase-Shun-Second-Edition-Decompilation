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

extern DECENV gTvMovieDecoder;
extern short gNameEntryDone;

short gFlipEnabled;
RECT gTvMovieSliceRect;
unsigned long *gTvMovieRingBuffer;
unsigned long *gTvMovieVlcBuffer0;
unsigned long *gTvMovieVlcBuffer1;
unsigned short *gTvMovieImageBuffer0;
unsigned short *gTvMovieImageBuffer1;
int gTvMovieWidth;
int gTvMovieHeight;
int gTvMovieDone;
short gTitleScrollY;
short gTitleMenuCursor;
short gTitleState;
short gTitleUnused;
short gTitleTimer;
short gTitleSlideOffset;
short gTitleCursorTimer;
char *gPanelDigitBitmaps;
unsigned char *gPanelPictures;
extern RECT kPanelTextureSlots[];
extern short gPanelSlotFields[5];

typedef struct {
    short unk0;
    unsigned char unk2;
    unsigned char pad3[0x25];
} StageInfo; /* 0x28 */
extern StageInfo gStageDefs[];

void PanelUploadTexture();

unsigned int gPadPressed;
int gPadHeld;
int gPadRaw;
int gPadHeldCopy;
short gPracticeField;
short gPracticeOpenMenu;
short gPracticeTransition;
short gDrawBufferIndex;
char **gPracticeSprites;
char *gPanelTimData;
char **gPracticeDrawModes;
char *gPracticePanels;
short PracticeSelectUpdate(void);

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */

SPRT **gTitleSprites;
short gTitleSpriteCount;
short gFontClut;
void SpriteInit(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h);

void TvMovieDecodeCallback(void);
void TvMovieInitDecoder(DECENV *dec, int x, int y, int step);
void TvMovieInitStream(CdlLOC *loc, void (*cb)(void));
void TvMovieDecodeVlc(DECENV *dec);
void TvMovieWaitFrame(DECENV *dec, int mode);
unsigned long *TvMovieReadFrame(DECENV *dec);
void TvMovieStartRead(CdlLOC *loc);
void TitleDraw(void);
void TitleDrawBackground(void);
void TitleDrawPicture(void);
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE; /* 0xC */
unsigned short GetClut(int, int);
unsigned short GetTPage(int, int, int, int);
void SetDrawMode(DR_MODE *, int, int, int, RECT *);
void SetSemiTrans(void *, int);
char **gTitleDrawModes;
short gTitleDrawModeCount;
void TitleLoad();
int TitleUpdate(void);
short TitleUpdateMenu(void);
void TitleDrawText(short x, short y, short *str);
void SetTile(void *);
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
extern TILE gTitleMenuBoxes[];
extern MenuIcon kTitleCursorFrames[];
extern unsigned short kTitleTextStart[];
extern unsigned short kTitleTextReplay[];
extern unsigned short kTitleTextPractice[];
short gFontTPage;

int TvMoviePlay(void) {
    CdlFILE file;
    RECT rect;
    DECENV *dec;

    while (!CdSearchFile(&file, "\\TV.STR;1"));
    rect.x = 0x200;
    rect.y = 0x100;
    rect.w = 0x10;
    rect.h = 0x100;
    ClearImage(&rect, 0, 0, 0);
    TvMovieInitDecoder(&gTvMovieDecoder, 0x200, 0x100, 0x40);
    TvMovieInitStream(&file.pos, TvMovieDecodeCallback);
    TvMovieDecodeVlc(&gTvMovieDecoder);
    gTvMovieDone = 0;
    SetDispMask(1);
    dec = &gTvMovieDecoder;
loop:
    DecDCTin(*(dec->vlcid + dec->vlcbuf), 2);
    DecDCTout(*(dec->imgid + dec->imgbuf), dec->slice.w * dec->slice.h / 2);
    TvMovieDecodeVlc(dec);
    TvMovieWaitFrame(dec, 0);
    VSync(0);
    if (gNameEntryDone == 0 && gTvMovieDone != 1) {
        goto loop;
    }
    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(9, 0, 0);
    if (!gTvMovieDone) {
        gFlipEnabled = 0;
        DrawSync(0);
        SetDispMask(0);
        VSync(4);
        return 0;
    }
    DrawSync(0);
    VSync(4);
    return 1;
}

void TvMovieDecodeCallback(void) {
    int id;

    id = gTvMovieDecoder.imgid;
    gTvMovieSliceRect = gTvMovieDecoder.slice;
    gTvMovieDecoder.imgid = gTvMovieDecoder.imgid == 0;
    gTvMovieDecoder.slice.x += gTvMovieDecoder.slice.w;
    if (gTvMovieDecoder.slice.x < gTvMovieDecoder.rect[gTvMovieDecoder.rectid].x + gTvMovieDecoder.rect[gTvMovieDecoder.rectid].w) {
        DecDCTout(gTvMovieDecoder.imgbuf[gTvMovieDecoder.imgid],
                      gTvMovieDecoder.slice.w * gTvMovieDecoder.slice.h / 2);
    } else {
        gTvMovieDecoder.isdone = 1;
        gTvMovieDecoder.rectid = (gTvMovieDecoder.rectid + 1) & 3;
        gTvMovieDecoder.slice.x = gTvMovieDecoder.rect[gTvMovieDecoder.rectid].x;
        gTvMovieDecoder.slice.y = gTvMovieDecoder.rect[gTvMovieDecoder.rectid].y;
    }
    LoadImage(&gTvMovieSliceRect, gTvMovieDecoder.imgbuf[id]);
}

void TvMovieInitDecoder(DECENV *dec, int x, int y, int step) {
    short i;

    dec->vlcbuf[0] = gTvMovieVlcBuffer0;
    dec->vlcbuf[1] = gTvMovieVlcBuffer1;
    dec->vlcid = 0;
    dec->imgbuf[0] = gTvMovieImageBuffer0;
    dec->imgbuf[1] = gTvMovieImageBuffer1;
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

void TvMovieInitStream(CdlLOC *loc, void (*cb)(void)) {
    gTvMovieHeight = 0;
    gTvMovieWidth = 0;
    DecDCTReset(0);
    DecDCToutCallback(cb);
    StSetRing(gTvMovieRingBuffer, 0x20);
    StSetStream(0, 1, -1, 0, 0);
    TvMovieStartRead(loc);
}

void TvMovieDecodeVlc(DECENV *dec) {
    int cnt = 0x800000;
    unsigned long *next;

    while ((next = TvMovieReadFrame(dec)) == 0) {
        if (--cnt == 0) {
            return;
        }
    }
    dec->vlcid = dec->vlcid == 0;
    DecDCTvlc(next, dec->vlcbuf[dec->vlcid]);
    StFreeRing(next);
}


void TvMovieWaitFrame(DECENV *dec, int mode) {
    volatile int cnt = 0x800000;

    while (dec->isdone == 0) {
        if (--cnt == 0) {
            printf("time out in decoding !\n");
            dec->isdone = 1;
            dec->rectid = (dec->rectid + 1) & 3;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}

unsigned long *TvMovieReadFrame(DECENV *dec) {
    unsigned long *addr;
    StHEADER *sector;
    int cnt = 0x800000;

    while (StGetNext(&addr, &sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    if (sector->frameCount >= 0xE03) {
        gTvMovieDone = 1;
    }
    if (gTvMovieWidth != sector->width || gTvMovieHeight != sector->height) {
        gTvMovieWidth = sector->width;
        gTvMovieHeight = sector->height;
    }
    dec->rect[0].w = dec->rect[1].w = gTvMovieWidth;
    dec->rect[0].h = dec->rect[1].h = gTvMovieHeight;
    dec->slice.h = gTvMovieHeight;
    return addr;
}

void TvMovieStartRead(CdlLOC *loc) {
    do {
        while (CdControl(2, loc, 0) == 0);
    } while (CdRead2(0x140) == 0);
}

void TvMovieEmptyStub(void) {
}
