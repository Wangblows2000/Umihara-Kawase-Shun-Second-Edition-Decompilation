#include "common.h"

typedef struct {
    unsigned char r, g, b;
} RGB3;

typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ unsigned char u0, v0;
    /* 0x0E */ unsigned short clut;
    /* 0x10 */ short w, h;
} SPRT;

typedef struct {
    short unk0, unk2;
} ShortPair;

extern ShortPair kNameEntryGlyphPos[];

typedef struct {
    /* 0x00 */ unsigned char name[6];
    /* 0x06 */ unsigned short unk6;
    /* 0x08 */ unsigned char unk8, unk9, unkA;
} Entry12; /* 0xC */

extern Entry12 gRanking[];
extern Entry12 kDefaultRanking[];
typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ unsigned char u0, v0;
    /* 0x0E */ unsigned short clut;
    /* 0x10 */ short x1, y1;
    /* 0x14 */ unsigned char u1, v1;
    /* 0x16 */ unsigned short tpage;
    /* 0x18 */ short x2, y2;
    /* 0x1C */ unsigned char u2, v2;
    /* 0x1E */ unsigned short pad1;
    /* 0x20 */ short x3, y3;
    /* 0x24 */ unsigned char u3, v3;
    /* 0x26 */ unsigned short pad2;
} POLY_FT4;

/* rotating name-entry cursor: angle + 2 sprites (shadow + body) */
typedef struct {
    short ang;
    short pad;
    POLY_FT4 p[2];
} Cursor;
extern Cursor gNameEntryGlyph;
extern short kSinTable[]; /* sine table, 1024 entries, 4096 = 1.0 */

typedef struct {
    short x, y, w, h;
} RECT16;

typedef struct {
    /* 0x00 */ unsigned int id;
    /* 0x04 */ unsigned int flag;
    /* 0x08 */ unsigned int clen;
    /* 0x0C */ short cx, cy;
    /* 0x10 */ short cw, ch;
} TimHead;

typedef struct {
    /* 0x00 */ unsigned int len;
    /* 0x04 */ short x, y;
    /* 0x08 */ short w, h;
} TimBlock;

extern char kRankingPictureFile[];

typedef struct {
    /* 0x000 */ TimHead h;
    /* 0x014 */ unsigned short clut[256];
    /* 0x214 */ unsigned int ilen;
    /* 0x218 */ short ix, iy;
    /* 0x21C */ unsigned short iw, ih;
    /* 0x220 */ unsigned short data[1];
} Tim8;

typedef struct {
    char *name;
    short unk4;
    short unk6;
} MusicEnt;

extern MusicEnt kExitPictures[];
extern OTBUF gOrderingTables[];

void FrameFlipWait();
void ClearOTag();

short gDrawBufferIndex;
short gExitPictureStripHeight;
short gExitCaptionLayerHeight;
short gExitCaptionHeight;
short gExitPictureWidth;
short gExitPictureHeight;
short gExitCaptionWidth;

void *FileLoad(char *name, void *dest);
void FileRelease();
void *DataUnpack(void *file, void *dest);
void DataUnpackFree();
void StoreImage(RECT16 *r, void *p);
int LoadImage(RECT16 *r, void *p);
void DrawSync(int a);
void TimLoadPacked(void *data, int cx, int cy, int x, int y);

unsigned int gPadPressed;
int gPadHeld;
int gPadRaw;
int gPadHeldCopy;
short gMenuDialog;
short gMenuDialogClosed;
short gRankingOwnIndex;
short gNameEntryFinished;
short gRankingDrawModeCount;
short gNameEntryDone;
short gRankingSpriteCount;
short gNameEntryEndTimer;
short gNameEntryPos;
short gNameEntryGlyphAnim;
short gRankingOwnField;
short gRankingColorPhase;
short gNameEntryChar;
short gNameEntryPrevGlyph;
SPRT **gRankingSprites;
unsigned short gFontClut;
void SpriteInit(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h);
void AddPrim();

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DrMode12;
DrMode12 **gRankingDrawModes;
unsigned short GetClut();
unsigned short GetTPage();
void SetDrawMode();
void SetDispMask();
void ScreenClear();
unsigned char RandomNext();
void SetDefDispEnv();
void SetDefDrawEnv();
extern short gRankingPlaces[];
short RankingCompareTime(RGB3 a, RGB3 b);
int RankingUpdate(short mode);
void RankingLoadBackground(void);
void NameEntryReset(void);
typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ short w, h;
} TILE16;
extern TILE16 gRankingBoxTiles[];
short gFontTPage;
void SetTile();
void SetPolyFT4();
typedef struct {
    short c[4];
} RankStr;
extern RankStr kRankingPlaceNames[];
extern unsigned short kTextCleared[];
void RankingDrawText(short x, short y, short *str);
ShortPair NameEntryRotatePoint(ShortPair v, short ang);
void RankingDrawRow(short a, short x, short y, short s);
extern unsigned char kNameEntryChars[];
void SoundPlaySe(short id);

void SetSprt();
void SetShadeTex();

void DialogShowRenameFailed(void)
{
    gMenuDialog = 0x16;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}

void DialogShowRenameDone(void)
{
    gMenuDialog = 0x17;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}

void RankingInitDefaults(void)
{
    short i;

    for (i = 0; i != 5; i++) {
        gRanking[i].name[0] = kDefaultRanking[i].name[0];
        gRanking[i].name[1] = kDefaultRanking[i].name[1];
        gRanking[i].name[2] = kDefaultRanking[i].name[2];
        gRanking[i].name[3] = kDefaultRanking[i].name[3];
        gRanking[i].name[4] = kDefaultRanking[i].name[4];
        gRanking[i].name[5] = kDefaultRanking[i].name[5];
        gRanking[i].unk6 = kDefaultRanking[i].unk6;
        gRanking[i].unk8 = kDefaultRanking[i].unk8;
        gRanking[i].unk9 = kDefaultRanking[i].unk9;
        gRanking[i].unkA = kDefaultRanking[i].unkA;
    }
}

short RankingCompareResult(short x, short y, RGB3 a, RGB3 b);
void NameEntryRunWithMovie(void);
void XaPlayTrack(short n);
void XaUpdateLoop(void);

short RankingEnter(unsigned char r, unsigned char g, unsigned char bl, int score)
{
    DrMode12 dm[2][32];
    DrMode12 *dmp[2];
    SPRT sp[2][256];
    SPRT *spp[2];
    RGB3 a;
    RGB3 b;
    RECT16 rc;
    unsigned short buf[0x200];
    short i;
    short j;
    short k;
    int sc;
    short y;

    SetDispMask(0);
    DrawSync(0);
    ScreenClear();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    gRankingDrawModes = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    gRankingSprites = spp;
    gDrawBufferIndex = 0;
    gNameEntryEndTimer = 0;
    sc = gRankingOwnField = (unsigned char)score;
    a.r = r;
    a.g = g;
    a.b = bl;
    for (i = 0;; i++) {
        if (i == 5) {
            return 0;
        }
        y = gRanking[i].unk6;
        b.r = gRanking[i].unk8;
        b.g = gRanking[i].unk9;
        b.b = gRanking[i].unkA;
        if (RankingCompareResult(sc, y, a, b) >= 0) {
            break;
        }
    }
    gRankingOwnIndex = i;
    for (j = 4; j != i; j--) {
        for (k = 0; k != 6; k++) {
            gRanking[j].name[k] = gRanking[j - 1].name[k];
        }
        gRanking[j].unk6 = gRanking[j - 1].unk6;
        gRanking[j].unk8 = gRanking[j - 1].unk8;
        gRanking[j].unk9 = gRanking[j - 1].unk9;
        gRanking[j].unkA = gRanking[j - 1].unkA;
    }
    gRanking[gRankingOwnIndex].unk6 = gRankingOwnField;
    gRanking[gRankingOwnIndex].unk8 = r;
    gRanking[gRankingOwnIndex].unk9 = g;
    gRanking[gRankingOwnIndex].unkA = bl;
    gRankingPlaces[0] = 0;
    for (i = 1; i != 5; i++) {
        a.r = gRanking[i].unk8;
        a.g = gRanking[i].unk9;
        a.b = gRanking[i].unkA;
        b.r = gRanking[i - 1].unk8;
        b.g = gRanking[i - 1].unk9;
        b.b = gRanking[i - 1].unkA;
        if (RankingCompareTime(a, b) == 0) {
            gRankingPlaces[i] = gRankingPlaces[i - 1];
        } else {
            gRankingPlaces[i] = i;
        }
    }
    RankingLoadBackground();
    NameEntryReset();
    gPadHeldCopy = 0;
    gPadPressed = 0;
    gPadHeld = 0;
    if (gRankingOwnField == 0xFF) {
        NameEntryRunWithMovie();
        rc.x = 0x200;
        rc.y = 0;
        rc.w = 8;
        rc.h = 0x10;
        LoadImage(&rc, buf);
    } else {
        XaPlayTrack(4);
        SetDispMask(1);
        do {
            XaUpdateLoop();
        } while ((short)RankingUpdate(0) == 0);
        XaPlayTrack(-1);
    }
    DrawSync(0);
    return 0;
}

short RankingShow(void)
{
    DrMode12 dm[2][32];
    DrMode12 *dmp[2];
    SPRT sp[2][256];
    SPRT *spp[2];
    short i;
    short n;
    short r;
    RGB3 a;
    RGB3 b;

    SetDispMask(0);
    DrawSync(0);
    ScreenClear();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    gRankingDrawModes = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    gRankingSprites = spp;
    gDrawBufferIndex = 0;
    gNameEntryEndTimer = 0;
    gRankingPlaces[0] = 0;
    for (i = 1; i != 5; i++) {
        a.r = gRanking[i].unk8;
        a.g = gRanking[i].unk9;
        a.b = gRanking[i].unkA;
        b.r = gRanking[i - 1].unk8;
        b.g = gRanking[i - 1].unk9;
        b.b = gRanking[i - 1].unkA;
        if (RankingCompareTime(a, b) == 0) {
            gRankingPlaces[i] = gRankingPlaces[i - 1];
        } else {
            gRankingPlaces[i] = i;
        }
    }
    gRankingOwnField = 0;
    gRankingOwnIndex = RandomNext() * 5 / 256 + 1;
    RankingLoadBackground();
    gRankingOwnIndex = -1;
    NameEntryReset();
    gPadHeldCopy = 0;
    gPadPressed = 0;
    gPadHeld = 0;
    SetDispMask(1);
    n = 600;
    r = 0;
    do {
        if ((short)RankingUpdate(1)) {
            r = -1;
            break;
        }
    } while (--n >= 0);
    DrawSync(0);
    return r;
}

int RankingUpdate(short mode)
{
    DrawSync(0);
    FrameFlipWait();
    gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(0x46, 8);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == 0xFF) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].unk0, kNameEntryGlyphPos[0].unk2);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].unk0, kNameEntryGlyphPos[gRankingOwnIndex + 1].unk2);
        }
    }
    RankingDrawBackground();
    gPadHeldCopy = gPadRaw;
    gPadPressed = gPadRaw & ~gPadHeld;
    gPadHeld = gPadRaw;
    if (mode == 0) {
        if (!gNameEntryFinished && gPadPressed) {
            NameEntryInput((short)gPadPressed);
        }
        if (gNameEntryFinished == 0xFF) {
            gNameEntryEndTimer++;
        }
        if (gNameEntryEndTimer == 0x78) {
            DrawSync(0);
            return 1;
        }
    } else if (gPadPressed & 0x800) {
        return 1;
    }
    return 0;
}

void RankingUpdateDuringMovie(void)
{
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(0x46, 8);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == 0xFF) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].unk0, kNameEntryGlyphPos[0].unk2);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].unk0, kNameEntryGlyphPos[gRankingOwnIndex + 1].unk2);
        }
    }
    RankingDrawBackground();
    if (!gNameEntryDone) {
        gPadHeldCopy = gPadRaw;
        gPadPressed = gPadRaw & ~gPadHeld;
        gPadHeld = gPadRaw;
        if (!gNameEntryFinished && gPadPressed) {
            NameEntryInput((short)gPadPressed);
        }
        if (gNameEntryFinished == 0xFF) {
            gNameEntryEndTimer++;
        }
        if (gNameEntryEndTimer == 0x78) {
            gNameEntryDone = 1;
        }
    }
}

/* 10 insns: index add operand order (F5F2 + E0*12 vs E0*12 + F5F2) and a0/a1 swap in backspace path */
void NameEntryInput(short btn)
{
    if (btn & 0x8000) {
        SoundPlaySe(0x15);
        gNameEntryPrevGlyph = kNameEntryChars[gNameEntryChar];
        if (gNameEntryPos == 6) {
            if (gNameEntryChar == 0x27) {
                gNameEntryChar = 0x28;
            } else {
                gNameEntryChar = 0x27;
            }
        } else if (gNameEntryChar == 0) {
            gNameEntryChar = 0x28;
        } else {
            gNameEntryChar--;
        }
        gNameEntryGlyphAnim = 0x800A;
    } else if (btn & 0x2000) {
        SoundPlaySe(0x15);
        gNameEntryPrevGlyph = kNameEntryChars[gNameEntryChar];
        if (gNameEntryPos == 6) {
            if (gNameEntryChar == 0x27) {
                gNameEntryChar = 0x28;
            } else {
                gNameEntryChar = 0x27;
            }
        } else if (gNameEntryChar == 0x28) {
            gNameEntryChar = 0;
        } else {
            gNameEntryChar++;
        }
        gNameEntryGlyphAnim = 0x800A;
    } else if (btn & 0xF0) {
        if (gNameEntryChar == 0x28) {
            SoundPlaySe(0x14);
            gNameEntryFinished = 0xFF;
            return;
        }
        if ((gNameEntryChar == 0x27) | ((btn & 0x50) != 0)) {
            if (gNameEntryPos != 0) {
                SoundPlaySe(0x15);
                gNameEntryPos--;
                gRanking[gRankingOwnIndex].name[gNameEntryPos] = 0;
                return;
            }
        } else if (gNameEntryPos < 5) {
            gRanking[gRankingOwnIndex].name[gNameEntryPos] = kNameEntryChars[gNameEntryChar];
            gNameEntryPos++;
        } else {
            gRanking[gRankingOwnIndex].name[gNameEntryPos] = kNameEntryChars[gNameEntryChar];
            gNameEntryChar = 0x28;
            gNameEntryPos++;
        }
        SoundPlaySe(0x15);
    }
}

void NameEntryDrawGlyph(short x, short y)
{
    ShortPair v;
    ShortPair r0;
    ShortPair r1;
    ShortPair r2;
    ShortPair r3;
    POLY_FT4 *p0;
    POLY_FT4 *p1;
    short k = 0;
    short c = 0;
    short ang;
    unsigned short u;
    unsigned short w;

    switch (gNameEntryGlyphAnim & 0x8000) {
    case 0:
        if (gNameEntryGlyphAnim != 0) {
            gNameEntryGlyphAnim--;
        }
        k = -(gNameEntryGlyphAnim * 24) / 10 + 24;
        c = kNameEntryChars[gNameEntryChar];
        break;
    case 0x8000:
        if (gNameEntryGlyphAnim & 0xFF) {
            gNameEntryGlyphAnim--;
        }
        k = ((gNameEntryGlyphAnim & 0xFF) * 24) / 10;
        c = gNameEntryPrevGlyph;
        if (!(gNameEntryGlyphAnim & 0xFF)) {
            gNameEntryGlyphAnim = 10;
        }
        break;
    }
    p0 = &gNameEntryGlyph.p[0];
    p1 = &gNameEntryGlyph.p[1];
    SetPolyFT4(p0);
    SetPolyFT4(p1);
    p0->r0 = 0x80;
    p0->g0 = 0x80;
    p0->b0 = 0x80;
    p1->r0 = 0;
    p1->g0 = 0;
    p1->b0 = 0;
    p0->tpage = gFontTPage;
    p1->tpage = gFontTPage;
    p0->clut = GetClut(0, 0x1FD);
    p1->clut = GetClut(0, 0x1FD);
    u = (c % 16) * 16;
    w = (c / 16) * 16 + 0xC0;
    p0->u0 = u;
    p0->v0 = w;
    p0->u1 = u | 0xF;
    p0->v1 = w;
    p0->u2 = u;
    p0->v2 = w | 0xF;
    p0->u3 = u | 0xF;
    p0->v3 = w | 0xF;
    p1->u0 = u;
    p1->v0 = w;
    p1->u1 = u | 0xF;
    p1->v1 = w;
    p1->u2 = u;
    p1->v2 = w | 0xF;
    p1->u3 = u | 0xF;
    p1->v3 = w | 0xF;
    gNameEntryGlyph.ang = ang = (gNameEntryGlyph.ang + 12) & 0x3FF;
    v.unk0 = -k;
    v.unk2 = -k;
    r0 = NameEntryRotatePoint(v, ang);
    v.unk0 = k;
    v.unk2 = -k;
    r1 = NameEntryRotatePoint(v, ang);
    v.unk0 = -k;
    v.unk2 = k;
    r2 = NameEntryRotatePoint(v, ang);
    v.unk0 = k;
    v.unk2 = k;
    r3 = NameEntryRotatePoint(v, ang);
    p0->x0 = r0.unk0 + x;
    p0->y0 = r0.unk2 + y;
    p0->x1 = r1.unk0 + x;
    p0->y1 = r1.unk2 + y;
    p0->x2 = r2.unk0 + x;
    p0->y2 = r2.unk2 + y;
    p0->x3 = r3.unk0 + x;
    p0->y3 = r3.unk2 + y;
    p1->x0 = r0.unk0 + x + 3;
    p1->y0 = r0.unk2 + y + 3;
    p1->x1 = r1.unk0 + x + 3;
    p1->y1 = r1.unk2 + y + 3;
    p1->x2 = r2.unk0 + x + 3;
    p1->y2 = r2.unk2 + y + 3;
    p1->x3 = r3.unk0 + x + 3;
    p1->y3 = r3.unk2 + y + 3;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[4], p0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[4], p1);
    gRankingDrawModeCount++;
}

void RankingDrawTable(int x, int y)
{
    unsigned short s;
    int yy;
    RECT16 r;

    SetTile(&gRankingBoxTiles[gDrawBufferIndex]);
    gRankingBoxTiles[gDrawBufferIndex].r0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].g0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].b0 = 0;
    gRankingBoxTiles[gDrawBufferIndex].x0 = x;
    gRankingBoxTiles[gDrawBufferIndex].y0 = y;
    gRankingBoxTiles[gDrawBufferIndex].w = 0xF0;
    gRankingBoxTiles[gDrawBufferIndex].h = 0x58;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gRankingBoxTiles[gDrawBufferIndex]);
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, GetTPage(0, 0, 0, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    x += 8;
    yy = y + 0x10;
    gRankingDrawModeCount++;
    gRankingColorPhase++;
    if (gRankingColorPhase == 5) {
        gRankingColorPhase = 0;
    }
    s = (gRankingOwnIndex == 0) ? gRankingColorPhase : 0;
    RankingDrawRow(0, x, yy, s);
    s = (gRankingOwnIndex == 1) ? gRankingColorPhase : 0;
    RankingDrawRow(1, x, y + 0x20, s);
    s = (gRankingOwnIndex == 2) ? gRankingColorPhase : 0;
    RankingDrawRow(2, x, y + 0x30, s);
    s = (gRankingOwnIndex == 3) ? gRankingColorPhase : 0;
    RankingDrawRow(3, x, y + 0x40, s);
    s = (gRankingOwnIndex == 4) ? gRankingColorPhase : 0;
    RankingDrawRow(4, x, y + 0x50, s);
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[10], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
}

extern unsigned short kRankingColon[];
extern unsigned short kRankingPeriod[];
/* 1 insn: loop byte address computed as (idx*12 + k) instead of (k + idx*12) operand order */
void RankingDrawRow(short idx, short x, short y, short col)
{
    short a[3];
    short b[4];
    short c[7];
    short d[3];
    short e[9];
    short k;
    short cc;
    short v;
    short f;
    short sep;

    cc = col + 2;
    if (cc >= 6) {
        cc = col + -3;
    }
    cc <<= 8;
    b[0] = kRankingPlaceNames[gRankingPlaces[idx]].c[0] + cc;
    b[1] = kRankingPlaceNames[gRankingPlaces[idx]].c[1] + cc;
    b[2] = kRankingPlaceNames[gRankingPlaces[idx]].c[2] + cc;
    b[3] = 0;
    RankingDrawText(x, y, b);

    cc = col + 3;
    if (cc >= 6) {
        cc = col + -2;
    }
    cc <<= 8;
    for (k = 0; k != 6; k++) {
        if (gRanking[idx].name[k] == 0) {
            c[k] = 0;
        } else {
            c[k] = gRanking[idx].name[k] + cc;
        }
    }
    c[6] = 0;
    RankingDrawText(x + 0x28, y, c);

    v = gRanking[idx].unk6;
    if (v != 0xFF) {
        cc = col + 2;
    if (cc >= 6) {
        cc = col + -3;
    }
    cc <<= 8;
        if (v >= 10) {
            d[0] = cc | (v / 10 + 0x10);
            d[1] = cc | ((short)gRanking[idx].unk6 % 10 + 0x10);
            d[2] = 0;
        } else {
            d[0] = 0;
            d[1] = cc | (gRanking[idx].unk6 + 0x10);
            d[2] = 0;
        }
        RankingDrawText(x + 0x6E, y, d);
    } else {
        cc = col + 5;
    if (cc >= 6) {
        cc = col + 0;
    }
    cc <<= 8;
        a[0] = kTextCleared[0] | cc;
        a[1] = kTextCleared[1] | cc;
        a[2] = 0;
        RankingDrawText(x + 0x6E, y, a);
    }

    cc = col + 4;
    if (cc >= 6) {
        cc = col + -1;
    }
    cc <<= 8;
    sep = col + 1;
    if (sep >= 6) {
        sep = col + -4;
    }
    e[0] = cc + ((unsigned char)(gRanking[idx].unk8 / 10) + 0x10);
    e[1] = cc + ((unsigned char)(gRanking[idx].unk8 % 10) + 0x10);
    e[2] = kRankingColon[0] + (sep << 8);
    e[3] = cc + ((unsigned char)(gRanking[idx].unk9 / 10) + 0x10);
    e[4] = cc + ((unsigned char)(gRanking[idx].unk9 % 10) + 0x10);
    e[5] = kRankingPeriod[0] + (sep << 8);
    f = gRanking[idx].unkA * 100 / 60;
    e[6] = f / 10 + 0x10 + cc;
    e[7] = f % 10 + 0x10 + cc;
    e[8] = 0;
    RankingDrawText(x + 0x8C, y, e);
}

void RankingDrawText(short x, short y, short *str)
{
    int v, h, w;
    int c;
    w = h = v = 0;

    for (; *str != 0; str++, x += w) {
        if (gRankingSpriteCount < 0x100) {
            switch (((unsigned short)*str >> 12) & 7) {
            case 0:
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
                p = &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount];
                SpriteInit(p, x, y - h, u, vv,
                              gFontClut + (((unsigned short)*str >> 8) & 0xF), w, h);
            }
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[10], &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
            gRankingSpriteCount++;
        }
    }
}

void RankingDrawBackground(void)
{
    SpriteInit(&gRankingSprites[gDrawBufferIndex][gRankingSpriteCount], 0, 0, 0, 0, GetClut(0, 0x1FF), 0xFF, 0xE0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
    gRankingSpriteCount++;
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, GetTPage(1, 0, 0x200, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
    SpriteInit(&gRankingSprites[gDrawBufferIndex][gRankingSpriteCount], 0xFF, 0, 0, 0, GetClut(0, 0x1FF), 0x40, 0xE0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingSprites[gDrawBufferIndex][gRankingSpriteCount]);
    gRankingSpriteCount++;
    SetDrawMode(&gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount], 0, 0, GetTPage(1, 0, 0x280, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], &gRankingDrawModes[gDrawBufferIndex][gRankingDrawModeCount]);
    gRankingDrawModeCount++;
}

void NameEntryReset(void)
{
    gRankingColorPhase = 1;
    gNameEntryPos = 0;
    gNameEntryGlyph.ang = 0;
    gNameEntryGlyphAnim = 0;
    gNameEntryFinished = 0;
    gNameEntryEndTimer = 0;
    gNameEntryDone = 0;
    gNameEntryChar = 0;
    if (gRankingOwnIndex >= 0) {
        gRanking[gRankingOwnIndex].name[0] = 0;
        gRanking[gRankingOwnIndex].name[1] = 0;
        gRanking[gRankingOwnIndex].name[2] = 0;
        gRanking[gRankingOwnIndex].name[3] = 0;
        gRanking[gRankingOwnIndex].name[4] = 0;
        gRanking[gRankingOwnIndex].name[5] = 0;
    }
}

INCLUDE_RODATA("asm/nonmatchings/code_8004D6A0", kRankingPictureFile);

void RankingLoadBackground(void)
{
    int *p;
    char *d;
    RECT16 r;
    short buf[16];

    p = FileLoad(kRankingPictureFile, 0);
    if (gRankingOwnField == 0xFF) {
        d = (char *)p + p[0];
    } else {
        d = (char *)p + p[gRankingOwnIndex + 1];
    }
    TimLoadPacked(d, 0, 0x1FF, 0x200, 0);
    FileRelease(p);
    r.x = 0x20;
    r.y = 0x1E0;
    r.w = 0x10;
    r.h = 1;
    StoreImage(&r, buf);
    buf[1] = 0;
    r.x = 0;
    r.y = 0x1FD;
    r.w = 0x10;
    r.h = 1;
    LoadImage(&r, buf);
}

ShortPair NameEntryRotatePoint(ShortPair v, short ang)
{
    ShortPair r;
    int y = v.unk2;

    r.unk0 = (kSinTable[ang] * y + kSinTable[(ang + 0x100) & 0x3FF] * v.unk0) / 1024;
    r.unk2 = (kSinTable[(ang + 0x100) & 0x3FF] * y - kSinTable[ang] * v.unk0) / 1024;
    return r;
}

short RankingCompareTime(RGB3 a, RGB3 b)
{
    if (a.r != b.r) {
        return a.r - b.r;
    }
    if (a.g != b.g) {
        return a.g - b.g;
    }
    if (a.b != b.b) {
        return a.b - b.b;
    }
    return 0;
}

void RankingDraw(void)
{
    gRankingSpriteCount = 0;
    gRankingDrawModeCount = 0;
    RankingDrawTable(0x46, 8);
    if (gRankingOwnIndex >= 0) {
        if (gRankingOwnField == 0xFF) {
            NameEntryDrawGlyph(kNameEntryGlyphPos[0].unk0, kNameEntryGlyphPos[0].unk2);
        } else {
            NameEntryDrawGlyph(kNameEntryGlyphPos[gRankingOwnIndex + 1].unk0, kNameEntryGlyphPos[gRankingOwnIndex + 1].unk2);
        }
    }
    RankingDrawBackground();
}

short RankingCompareResult(short x, short y, RGB3 a, RGB3 b)
{
    if (x != y) {
        return x - y;
    }
    if (a.r != b.r) {
        return b.r - a.r;
    }
    if (a.g != b.g) {
        return b.g - a.g;
    }
    if (a.b != b.b) {
        return b.b - a.b;
    }
    return 0;
}

void SpriteInit(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h)
{
    SetSprt(p);
    SetShadeTex(p, 0);
    p->r0 = 0x80;
    p->g0 = 0x80;
    p->b0 = 0x80;
    p->x0 = x;
    p->y0 = y;
    p->u0 = u;
    p->v0 = v;
    p->clut = clut;
    p->w = w;
    p->h = h;
}

void TimLoadPacked(void *data, int cx, int cy, int x, int y)
{
    TimHead *tim;
    TimBlock *blk;
    RECT16 r;
    short w;
    short h;
    short iw;
    short ih;
    int sz;

    tim = DataUnpack(data, 0);
    if (tim->flag & 8) {
        data = tim + 1;
        w = tim->cw;
        h = tim->ch;
        r.x = cx;
        r.y = cy;
        r.w = w;
        r.h = h;
        LoadImage(&r, data);
        DrawSync(0);
        sz = (w * 2) * h;
        blk = (TimBlock *)((char *)data + sz);
        iw = blk->w;
        ih = blk->h;
        r.x = x;
        r.y = y;
        r.w = iw;
        r.h = ih;
        data = blk + 1;
        LoadImage(&r, data);
    } else {
        iw = tim->cw;
        ih = tim->ch;
        r.x = x;
        r.y = y;
        r.w = iw;
        r.h = ih;
        LoadImage(&r, tim + 1);
    }
    DrawSync(0);
    DataUnpackFree(tim);
}

void ExitPictureLoad(short i)
{
    int *arc;
    Tim8 *tim;
    RECT16 r;

    arc = FileLoad(kExitPictures[i].name, 0);
    tim = (Tim8 *)DataUnpack((char *)arc + arc[0], 0);
    gExitPictureWidth = tim->iw;
    gExitPictureHeight = tim->ih;
    r.x = 0;
    r.y = 0x1F2;
    r.w = 0x100;
    r.h = 1;
    LoadImage(&r, tim->clut);
    r.x = 0x280;
    r.y = 0;
    r.w = gExitPictureWidth;
    r.h = gExitPictureHeight;
    LoadImage(&r, tim->data);
    DrawSync(0);
    DataUnpackFree(tim);
    tim = (Tim8 *)DataUnpack((char *)arc + arc[1], 0);
    gExitCaptionWidth = tim->iw;
    gExitCaptionHeight = tim->ih;
    r.x = 0;
    r.y = 0x1F3;
    r.w = 0x100;
    r.h = 1;
    LoadImage(&r, tim->clut);
    r.x = 0x340;
    r.y = 0;
    r.w = gExitCaptionWidth;
    r.h = gExitCaptionHeight;
    LoadImage(&r, tim->data);
    DrawSync(0);
    DataUnpackFree(tim);
    FileRelease(arc);
}

extern short kExitPictureStrips[4][4];
extern short kExitPictureCaptionTPages[];
extern short kExitPictureStripY[];

/* gExitPictureStripHeight/gExitCaptionLayerHeight are two scalar shorts, not an
 * array: a scalar fixed-address load may be scheduled across the sp/sp2
 * struct stores, an array element may not. Odd spot: spd test form
 * `pad & ((pad & 0x4000) | 0x1000)` (orig andi/ori/and). */

int ExitPictureShow(int idx)
{
    DrMode12 dm[2][4];
    SPRT sp[2][4];
    DrMode12 dm2[2][2];
    SPRT sp2[2][2];
    int i;
    int j;
    int spd;
    int t;
    int scroll;
    int wait;
    unsigned int pad;
    unsigned int trg;

    ScreenClear();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    gDrawBufferIndex = 0;
    ExitPictureLoad(idx);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            SetDrawMode(&dm[i][j], 0, 0, kExitPictureStrips[0][j], 0);
            sp[i][j].tag = 0x04000000;
            sp[i][j].code = 0x65;
            sp[i][j].clut = 0x7C80;
            (&sp[i][j])->x0 = kExitPictureStrips[1][j];
            (&sp[i][j])->y0 = 0;
            (&sp[i][j])->u0 = 0;
            (&sp[i][j])->v0 = 0;
            gExitPictureStripHeight = gExitPictureHeight - kExitPictureStrips[2][j];
            if (gExitPictureStripHeight >= 0x100) {
                gExitPictureStripHeight = 0x100;
            }
            if (gExitPictureStripHeight < 0) {
                gExitPictureStripHeight = 0;
            }
            sp[i][j].w = kExitPictureStrips[3][j];
            sp[i][j].h = gExitPictureStripHeight;
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            gExitCaptionLayerHeight = gExitCaptionHeight >> 1;
            SetDrawMode(&dm2[i][j], 0, 0, kExitPictureCaptionTPages[j], 0);
            sp2[i][j].tag = 0x04000000;
            sp2[i][j].code = 0x67;
            sp2[i][j].clut = 0x7CC0;
            (&sp2[i][j])->x0 = 0x138 - gExitCaptionWidth * 2;
            (&sp2[i][j])->y0 = 0xD8 - gExitCaptionLayerHeight;
            (&sp2[i][j])->u0 = 0;
            (&sp2[i][j])->v0 = j != 0 ? gExitCaptionLayerHeight : 0;
            (&sp2[i][j])->w = gExitCaptionWidth * 2;
            (&sp2[i][j])->h = gExitCaptionLayerHeight;
        }
    }
    SetDispMask(1);
    spd = kExitPictures[idx].unk6;
    wait = kExitPictures[idx].unk4;
    t = 0x78;
    if (spd >= 0) {
        scroll = 0;
    } else {
        scroll = gExitPictureHeight - 0xE0;
    }
    pad = 0xFFFF;
    for (;;) {
        DrawSync(0);
        FrameFlipWait();
        gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
        ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
        trg = gPadRaw & ~pad;
        pad = gPadRaw;
        if (trg & 0x8C0) {
            break;
        }
        if (spd != 0 && (pad & ((pad & 0x4000) | 0x1000))) {
            t = 0;
            wait |= -0x100;
        }
        wait--;
        if (wait == 0) {
            wait = 0x40;
        }
        if (wait >= 0) {
            if (t != 0) {
                t--;
            } else {
                scroll += spd;
            }
        } else {
            wait |= -0x100;
            if (pad & 0x1000) {
                scroll--;
            }
            if (pad & 0x4000) {
                scroll++;
            }
        }
        if (scroll < 0) {
            scroll = 0;
        }
        if (scroll >= gExitPictureHeight - 0xE0) {
            scroll = gExitPictureHeight - 0xE0;
        }
        if (wait < 0x41) {
            i = wait & 0x3F;
            if (wait & 0x20) {
                i = 0x40 - i;
            }
            i = i * 8 - 0x40;
            if (i < 0) {
                i = 0;
            }
            if (i >= 0x80) {
                i = 0x80;
            }
            *(int *)&sp2[gDrawBufferIndex][0].r0 = *(int *)&sp2[gDrawBufferIndex][1].r0 = 0x66000000 | (i << 16) | (i << 8) | i;
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &sp2[gDrawBufferIndex][0]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &dm2[gDrawBufferIndex][0]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &sp2[gDrawBufferIndex][1]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &dm2[gDrawBufferIndex][1]);
        }
        for (i = 0; i < 4; i++) {
            sp[gDrawBufferIndex][i].y0 = -scroll + kExitPictureStripY[i];
            if (sp[gDrawBufferIndex][i].y0 < 0xE0 && sp[gDrawBufferIndex][i].y0 + sp[gDrawBufferIndex][i].h >= 0) {
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &sp[gDrawBufferIndex][i]);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &dm[gDrawBufferIndex][i]);
            }
        }
    }
    DrawSync(0);
    SetDispMask(0);
    return 0;
}
