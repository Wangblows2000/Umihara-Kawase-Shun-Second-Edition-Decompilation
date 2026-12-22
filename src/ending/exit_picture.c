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

short RankingCompareResult(short x, short y, RGB3 a, RGB3 b);
void NameEntryRunWithMovie(void);
void XaPlayTrack(short n);
void XaUpdateLoop(void);

extern unsigned short kRankingColon[];
extern unsigned short kRankingPeriod[];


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
