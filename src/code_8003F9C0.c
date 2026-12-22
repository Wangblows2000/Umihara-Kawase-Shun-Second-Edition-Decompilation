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

short TitleRun(short arg) {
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
    SetDispMask(0);
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x100, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x100, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x100, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x100, 0xE0);
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    pa[0] = a;
    pa[1] = b;
    gTitleDrawModes = pa;
    pc[0] = c;
    pc[1] = d;
    gDrawBufferIndex = 0;
    gTitleSprites = (SPRT **)pc;
    if (arg == 0) {
        TitleLoad();
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = 0x100;
    rect.h = 0x1E0;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
    for (;;) {
        gTitleSpriteCount = 0;
        gTitleDrawModeCount = 0;
        DebugFrameStub(1);
        DrawSync(0);
        FrameFlipWait();
        gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
        ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
        gPadPressed = gPadRaw & ~gPadHeld;
        gPadHeld = gPadRaw;
        if (((gPadPressed & 0x880) != 0) & (done != 1)) {
            SoundPlaySe(0x14);
            done = 1;
            gPadPressed = 0;
            gTitleSlideOffset = 0;
        }
        if (((short)TitleUpdate() != 0) & (done == 0)) {
            DrawSync(0);
            return -1;
        }
        if (done) {
            r = TitleUpdateMenu();
            if (r != -1 && r != -2) {
                DrawSync(0);
                return r;
            }
            if (r == -2) {
                gTitleTimer = 0x1FE;
                done = 0;
            }
        }
    }
}

void TitleDraw(void) {
    TitleDrawBackground();
    TitleDrawPicture();
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0x18, 0xB8, 0, 0xE0,
                  GetClut(0, 0x1FA), 0xD0, 0x20);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[4], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(0, 0, 0x380, 0x100), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[4], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0x12, -8, 0, 0,
                  GetClut(0, 0x1FF), 0x40, 0xC0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[3], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(0, 0, 0x380, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[3], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0, 0x58, 0, 0,
                  GetClut(0, 0x1FD), 0x80, 0x80);
    SetSemiTrans(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 1);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(0, 1, 0x380, 0x100), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
}

void TitleDrawBackground(void) {
    gTitleScrollY = (gTitleScrollY + 8) & 0xFF;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0, 0, 0, (unsigned char)gTitleScrollY,
                  GetClut(0, 0x1FE), 0x100, (short)(0x100 - gTitleScrollY));
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(1, 0, 0x180, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0, 0x100 - gTitleScrollY, 0, 0,
                  GetClut(0, 0x1FE), 0x100, gTitleScrollY);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(1, 0, 0x180, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
}

void TitleDrawPicture(void) {
    int off;
    short y;
    short h;
    short w;
    unsigned short t;

    t = gTitleSlideOffset;
    off = (0xB4 - gTitleSlideOffset) / 3;
    y = t & 0xFF;
    h = 0x100 - y;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], -off, 0, 0, (unsigned char)t,
                  GetClut(0, 0), 0x100, h);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(2, 0, 0x200, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    w = off;
    if (w != 0) {
        SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0x100 - off, 0, 0, (unsigned char)t,
                      GetClut(0, 0), (short)(0x100 - off), h);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
        gTitleSpriteCount++;
        SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                      GetTPage(2, 0, 0x300, 0), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
        gTitleDrawModeCount++;
    }
    if (y >= 13) {
        y = (short)(y - 0x20);
        SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], -off, h, 0, 0,
                      GetClut(0, 0), 0x100, y);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
        gTitleSpriteCount++;
        SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                      GetTPage(2, 0, 0x200, 0x100), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
        gTitleDrawModeCount++;
        if (w != 0) {
            SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0x100 - off, h, 0, 0,
                          GetClut(0, 0), w, y);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
            gTitleSpriteCount++;
            SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                          GetTPage(2, 0, 0x300, 0x100), 0);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
            gTitleDrawModeCount++;
        }
    }
}

short TitleUpdateMenu(void) {
    TILE *t;
    short i;

    SetTile(&gTitleMenuBoxes[gDrawBufferIndex]);
    SetSemiTrans(&gTitleMenuBoxes[gDrawBufferIndex], 1);
    gTitleMenuBoxes[gDrawBufferIndex].r0 = 0;
    gTitleMenuBoxes[gDrawBufferIndex].g0 = 0;
    gTitleMenuBoxes[gDrawBufferIndex].b0 = 0;
    t = &gTitleMenuBoxes[gDrawBufferIndex];
    t->x0 = 0x5A;
    t->y0 = 0x8C;
    t->w = 0x9E;
    t->h = 0x46;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[5], t);
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(0, 0, 0, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[5], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    if (((gPadPressed >> 12) & 1) & (gTitleMenuCursor != 0)) {
        SoundPlaySe(0x15);
        gTitleMenuCursor--;
    }
    if (((gPadPressed >> 14) & 1) & (gTitleMenuCursor < 2)) {
        SoundPlaySe(0x15);
        gTitleMenuCursor++;
    }
    if (gTitleCursorTimer != 0x2B) {
        gTitleCursorTimer++;
    } else {
        gTitleCursorTimer = 0;
    }
    i = gTitleCursorTimer * 6 / 45;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0x5A, gTitleMenuCursor * 22 + 0x8C,
                  kTitleCursorFrames[i].u, kTitleCursorFrames[i].v,
                  GetClut(0, 0x1FC), 0x1C, 0x18);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[6], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                  GetTPage(1, 0, kTitleCursorFrames[i].tx, kTitleCursorFrames[i].ty), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[6], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    TitleDrawText(0x7A, 0xA0, kTitleTextStart);
    TitleDrawText(0x7A, 0xB6, kTitleTextReplay);
    TitleDrawText(0x7A, 0xCC, kTitleTextPractice);
    SetDrawMode(&((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[6], &((DR_MODE **)gTitleDrawModes)[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    if (gPadPressed & 0x880) {
        SoundPlaySe(0x14);
        return gTitleMenuCursor;
    }
    if (gPadPressed & 0x40) {
        return -2;
    }
    return -1;
}

void TitleLoad(void) {
    int *buf;
    char *p0, *p1, *p2, *p3, *p4, *p5;
    short clut[16];
    short clut2[16];
    RECT rect;
    short i;

    buf = FileLoad("\\U3TITL.BIN;1", 0);
    p0 = (char *)buf + buf[0];
    p1 = (char *)buf + buf[1];
    p2 = (char *)buf + buf[2];
    p3 = (char *)buf + buf[3];
    p4 = (char *)buf + buf[4];
    p5 = (char *)buf + buf[5];
    TimLoadPacked(p0, 0, 0x1FF, 0x380, 0);
    TimLoadPacked(p1, 0, 0x1FD, 0x380, 0x100);
    TimLoadPacked(p2, 0, 0, 0x200, 0);
    TimLoadPacked(p3, 0, 0x1FE, 0x180, 0);
    TimLoadPacked(p4, 0, 0x1FC, 0x3C0, 0);
    TimLoadPacked(p5, 0, 0x1FA, 0x380, 0x1E0);
    rect.x = 0;
    rect.y = 0x1FD;
    rect.w = 0x10;
    rect.h = 1;
    StoreImage(&rect, clut);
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
    LoadImage(&rect, clut2);
    DrawSync(0);
    FileRelease(buf);
    gTitleSlideOffset = 0xB4;
    gTitleTimer = 0;
    gTitleState = 0;
    gTitleMenuCursor = 0;
    gTitleCursorTimer = 0;
}

/* Same shape as MenuDrawText (code_8004AC74). */
void TitleDrawText(short x, short y, short *str) {
    int v, h, w;
    int c;
    v = h = w = 0;

    for (; *str != 0; str++, x += w) {
        if (gTitleSpriteCount < 0x80) {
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
                p = &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount];
                SpriteInit(p, x, y - h, u, vv,
                              gFontClut + (((unsigned short)*str >> 8) & 0xF), w, h);
            }
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[6], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
            gTitleSpriteCount++;
        }
    }
}

void TitleResetMenu(void) {
    gTitleMenuCursor = 0;
    gTitleUnused = 0;
    gTitleScrollY = 0;
}

int TitleUpdate(void) {
    switch (gTitleState) {
    case 0:
        if (gTitleTimer < 0) {
            gTitleTimer++;
        } else {
            gTitleTimer = 0;
            gTitleState = 1;
        }
        break;
    case 1:
        if (gTitleSlideOffset > 0) {
            gTitleSlideOffset -= 3;
        } else {
            gTitleSlideOffset = 0;
            gTitleState = 2;
        }
        break;
    case 2:
        if (gTitleTimer < 600) {
            gTitleTimer++;
        } else {
            gTitleTimer = 0;
            TitleDraw();
            return 1;
        }
        break;
    }
    TitleDraw();
    return 0;
}
