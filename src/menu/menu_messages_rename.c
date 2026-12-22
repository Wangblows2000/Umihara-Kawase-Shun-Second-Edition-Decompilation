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
