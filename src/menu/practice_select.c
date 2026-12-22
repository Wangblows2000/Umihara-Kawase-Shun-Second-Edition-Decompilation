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
    unsigned char pad3[5];
    signed char b8, b9, b10;
    unsigned char padB[0xC];
    unsigned char b17;
    unsigned char pad18[0x10];
} StageInfo; /* 0x28 */
extern StageInfo gStageDefs[];

void PanelUploadTexture();
void PracticeDrawFrame(void);
short MenuRunMode(short mode, void (*cb)(void));

int gPadPressed;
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
void SpriteInit(SPRT *p, short x, short y, int u, int v, short clut, int w, int h);

void TvMovieDecodeCallback(void);
void TvMovieInitDecoder(DECENV *dec, int x, int y, int step);
void TvMovieInitStream(CdlLOC *loc, void (*cb)(void));
void TvMovieDecodeVlc(DECENV *dec);
void TvMovieWaitFrame(DECENV *dec, int mode);
unsigned long *TvMovieReadFrame(DECENV *dec);
void TvMovieStartRead(CdlLOC *loc);
int TitleDraw();

/* file-scope consts: emitted at the start of this TU's .rodata, before the
 * jump table of PracticeSelectUpdate (used by PracticeResetPanels / PracticeLoadGraphics) */
typedef struct {
    short v[5][3];
} MenuPos;
const MenuPos kPanelMaterials = {
    { { 0x100, 0x200, 0x10 }, { 0x100, 0x200, 0xC }, { 0x100, 0x200, 0xC },
      { 0x100, 0x200, 0xC }, { 0, 0, 0 } }
};
const char kPracticeFileName[] = "\\RENSYUU.BIN;1";

short PracticeSelectRun(short arg) {
    char a[0x180];
    char b[0x180];
    char *pa[2];
    char c[0x1400];
    char d[0x1400];
    char *pc[2];
    char e[0x3250];
    DRAWENV *draw;
    DRAWENV *draw2;
    short ret;

    SetDispMask(0);
    DrawSync(0);
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    draw = &gDrawEnvs[0];
    SetDefDrawEnv(draw, 0, 8, 0x140, 0xE0);
    draw2 = &gDrawEnvs[1];
    SetDefDrawEnv(draw2, 0, 0xF8, 0x140, 0xE0);
    draw->r0 = 0;
    draw->g0 = 100;
    draw->b0 = 0x80;
    draw2->r0 = 0;
    draw2->g0 = 100;
    draw2->b0 = 0x80;
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    pa[0] = a;
    pa[1] = b;
    gPracticeDrawModes = pa;
    pc[0] = c;
    pc[1] = d;
    gPracticeSprites = pc;
    gPracticePanels = e;
    gDrawBufferIndex = 0;
    PracticeResetPanels();
    PracticeLoadGraphics();
    gPracticeTransition = 0;
    if (arg == 0) {
        gPracticeOpenMenu = 0;
        PracticeResetPath();
    } else {
        gPracticeOpenMenu = 1;
    }
    SetDispMask(1);
    gPracticeTransition = 0;
    while ((ret = PracticeSelectUpdate()) == -2);
    DrawSync(0);
    DataUnpackFree(gPanelDigitBitmaps);
    DataUnpackFree(gPanelTimData);
    return ret;
}

short PracticeSelectUpdate(void) {
    short ret;
    int t;

    PracticeDrawFrame();
    gPadHeldCopy = gPadRaw;
    gPadPressed = gPadRaw & ~gPadHeld;
    gPadHeld = gPadRaw;
    if (gPadPressed) {
        PracticeMoveSelection((short)gPadPressed);
    }
    t = gPadPressed & 0x880;
    if ((t != 0) | (gPracticeOpenMenu != 0)) {
        if (t) {
            SoundPlaySe(0x14);
        }
        ret = MenuRunMode(3, PracticeDrawFrame);
        gPracticeOpenMenu = 0;
        switch (ret) {
        case -1:
        case 0:
            break;
        case 1:
            return gPracticeField;
        case 2:
            PracticeResetPanels();
            PracticeResetPath();
            break;
        case 3:
            break;
        case 4:
            return -1;
        }
    }
    if (gPadPressed & 0x40) {
        return -1;
    }
    return -2;
}

/* loop-invariant constants (-1, -2, &gStageDefs[id]) get hoisted out of the
 * second loop by our build; the original keeps them inside */
int PanelGetTextureSlot(short id) {
    short i;

    for (i = 0; i != 5; i++) {
        if (gPanelSlotFields[i] == id) {
            return i;
        }
    }
    for (i = 0; i != 5; i++) {
        if (gPanelSlotFields[i] == -1) {
            gPanelSlotFields[i] = id;
            if (id != -2) {
                PanelUploadTexture(i, gStageDefs[id].unk2, gStageDefs[id].unk0);
            } else {
                PanelUploadTexture(i, 4, -2);
            }
            return i;
        }
    }
    return 0;
}

void PanelUploadTexture(idx, n, num)
short idx;
short n;
short num;
{
    RECT rect;
    unsigned char buf[0x1900];
    unsigned char *src;
    RECT *r;
    short i;
    short q;

    src = gPanelPictures + n * 0x1900;
    for (i = 0; i != 0x1900; i++) {
        buf[i] = *src++;
    }
    if (num != -2) {
        if (num < 10) {
            PanelDrawDigit(&buf[0x5BC], gPanelDigitBitmaps + num * 0x90);
        } else {
            q = num / 10;
            PanelDrawDigit(&buf[0x5AE], gPanelDigitBitmaps + q * 0x90);
            q = num % 10;
            PanelDrawDigit(&buf[0x5CA], gPanelDigitBitmaps + q * 0x90);
        }
    }
    rect.x = kPanelTextureSlots[idx].x + kPanelTextureSlots[idx].w / 2;
    rect.y = kPanelTextureSlots[idx].y + kPanelTextureSlots[idx].h;
    rect.w = 40;
    rect.h = 80;
    LoadImage(&rect, buf);
    DrawSync(0);
    rect.x = kPanelTextureSlots[idx].x + kPanelTextureSlots[idx].w / 2 + 40;
    src = gPanelPictures + n * 0x1900;
    rect.y = kPanelTextureSlots[idx].y + kPanelTextureSlots[idx].h;
    rect.w = 40;
    rect.h = 80;
    LoadImage(&rect, src);
    DrawSync(0);
}

typedef struct {
    short x, y, z;
} SVEC3;
typedef struct {
    short x, y, z;
    short idx;
    short pad;
} Pos10;
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} QUAD4;
typedef struct {
    short ang;
    Pos10 pos;
    QUAD4 poly[2][2][16];
    short phase;
    short padA0E;
} Panel; /* 0xA10 */
extern short kSinTable[];
void PanelProjectQuad(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, QUAD4 *p);
void PanelProjectLitQuad(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, SVEC3 n, Pos10 l, QUAD4 *p);
void SetPolyFT4(void *);
void SetShadeTex(void *, int);
unsigned short GetClut(int, int);
unsigned short GetTPage(int, int, int, int);
void AddPrim(void *, void *);

extern SVEC3 kPanelExitOffsetX[];
extern SVEC3 kPanelExitOffsetY[];
void *memset(void *, int, int);
void PanelDrawRotating(Panel *o, int x, int y, int z, short size);
extern short gPracticePath[];
short gPracticeLeftField;
short gPracticePathPos;

#define PN ((Panel *)gPracticePanels)

void PracticeDrawFieldTree(id)
short id;
{
    SVEC3 xs;
    SVEC3 ys;
    SVEC3 zs;
    short x1, y1, z1;
    short x2, y2, z2;
    short sz;
    short s;
    short m;

    xs = kPanelExitOffsetX[0];
    ys = kPanelExitOffsetY[0];
    memset(&zs, 0, 6);
    sz = -60;
    x2 = y2 = z2 = 0;
    switch (gPracticeTransition & 0xF000) {
    case 0x1000:
        x1 = -100;
        y1 = (gPracticeTransition & 0xFF) * 150 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (gPracticeTransition & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x2000:
        x1 = (gPracticeTransition & 0xFF) * 120 / 32 - 100;
        y1 = (gPracticeTransition & 0xFF) * 75 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (gPracticeTransition & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x4000:
        x1 = -((gPracticeTransition & 0xFF) * 120) / 32 - 100;
        y1 = (gPracticeTransition & 0xFF) * 75 / 32;
        z1 = 200;
        x2 = -100;
        y2 = (gPracticeTransition & 0xFF) * 200 / 32 - 200;
        z2 = 200;
        break;
    case 0x8000:
        x1 = -100;
        y1 = -((gPracticeTransition & 0xFF) * 200) / 32;
        z1 = 200;
        if ((gPracticeTransition & 0xF00) == 0x400) {
            x2 = (gPracticeTransition & 0xFF) * 120 / 32 - 220;
            y2 = -((gPracticeTransition & 0xFF) * 75) / 32 + 75;
            z2 = 200;
        }
        if ((gPracticeTransition & 0xF00) == 0x100) {
            x2 = -100;
            y2 = -((gPracticeTransition & 0xFF) * 150) / 32 + 150;
            z2 = 200;
        }
        if ((gPracticeTransition & 0xF00) == 0x200) {
            x2 = -((gPracticeTransition & 0xFF) * 120) / 32 + 20;
            y2 = -((gPracticeTransition & 0xFF) * 75) / 32 + 75;
            z2 = 200;
        }
        break;
    default:
        x1 = -100;
        y1 = 0;
        z1 = 200;
        break;
    }
    s = kSinTable[PN[0].phase] / 24;
    PN[0].phase = (PN[0].phase + 1) & 0x3FF;
    PN[0].ang = (PN[0].ang + s) & 0x3FF;
    PN[0].pos.idx = PanelGetTextureSlot(id);
    PanelDrawRotating(&PN[0], x1, y1, z1, sz * (gPracticeTransition & 0xFF) / 32 + 80);
    if (gPracticeTransition & 0xFF) {
        s = kSinTable[PN[4].phase] / 24;
        PN[4].phase = (PN[4].phase + 1) & 0x3FF;
        PN[4].ang = (PN[4].ang + s) & 0x3FF;
        if ((gPracticeTransition & 0xF000) == 0x8000) {
            PN[4].pos.idx = PanelGetTextureSlot(gPracticeLeftField);
        } else {
            PN[4].pos.idx = PanelGetTextureSlot(gPracticePath[(gPracticePathPos - 1) & 0xFF]);
        }
        PanelDrawRotating(&PN[4], x2, y2, z2, sz + (short)((gPracticeTransition & 0xFF) * 60 / 32 + 80));
        gPracticeTransition--;
        return;
    }
    gPracticeTransition = 0;
    gPanelSlotFields[PN[4].pos.idx] = -1;
    m = -1;
    if ((gStageDefs[id].b9 != -1) & (((gStageDefs[id].b17 & 2) != 0))) {
        s = kSinTable[PN[1].phase] / 24;
        PN[1].phase = (PN[1].phase + 1) & 0x3FF;
        PN[1].ang = (PN[1].ang + s) & 0x3FF;
        PN[1].pos.idx = PanelGetTextureSlot(gStageDefs[id].b9);
        PanelDrawRotating(&PN[1], (short)(xs.x - 100), ys.x, (short)(zs.x + 200), sz + 80);
    }
    if ((gStageDefs[id].b8 != m) && (gStageDefs[id].b17 & 1)) {
        s = kSinTable[PN[2].phase] / 24;
        PN[2].phase = (PN[2].phase + 1) & 0x3FF;
        PN[2].ang = (PN[2].ang + s) & 0x3FF;
        PN[2].pos.idx = PanelGetTextureSlot(gStageDefs[id].b8);
        PanelDrawRotating(&PN[2], (short)(xs.y - 100), ys.y, (short)(zs.y + 200), sz + 80);
    }
    if ((gStageDefs[id].b10 != -1) & ((gStageDefs[id].b17 & 4) != 0)) {
        s = kSinTable[PN[3].phase] / 24;
        PN[3].phase = (PN[3].phase + 1) & 0x3FF;
        PN[3].ang = (PN[3].ang + s) & 0x3FF;
        PN[3].pos.idx = PanelGetTextureSlot(gStageDefs[id].b10);
        PanelDrawRotating(&PN[3], (short)(xs.z - 100), ys.z, (short)(zs.z + 200), sz + 80);
    }
}

void PanelDrawRotating(Panel *o, int x, int y, int z, short size) {
    SVEC3 va, vb, vc, vd;
    SVEC3 n;
    QUAD4 q;
    short bx, by, bz;
    int dz, dx;
    short flag;
    int i, j;
    QUAD4 *p;
    QUAD4 *p2;
    short u, w;
    short t, h;
    int d;

    n.x = -kSinTable[o->ang];
    n.y = 0;
    n.z = -kSinTable[(o->ang + 0x100) & 0x3FF];
    dx = kSinTable[(o->ang + 0x100) & 0x3FF] * size / 1024;
    dz = kSinTable[o->ang] * size / 2048;
    va.x = vc.x = x - dx;
    va.y = vb.y = y - size;
    va.z = vc.z = z - dz;
    vb.x = vd.x = va.x + dx * 2;
    vb.z = vd.z = va.z + dz * 2;
    vc.y = vd.y = va.y + size * 2;
    bx = va.x;
    by = va.y;
    bz = va.z;
    PanelProjectQuad(va, vb, vc, vd, &q);
    flag = 0;
    if ((q.x1 - q.x0) * (q.y3 - q.y0) - (q.x3 - q.x0) * (q.y1 - q.y0) < 0) {
        flag = -1;
    }
    for (i = 0; i != 4; i++) {
        for (j = 0; j != 4; j++) {
            p = &o->poly[gDrawBufferIndex][0][i * 4 + j];
            va.x = vc.x = bx + dx * (j << 1) / 4;
            va.y = vb.y = by + size * (i << 1) / 4;
            va.z = vc.z = bz + dz * (j << 1) / 4;
            vb.x = vd.x = bx + dx * (j * 2 + 2) / 4;
            vb.z = vd.z = bz + dz * (j * 2 + 2) / 4;
            vc.y = vd.y = by + size * ((i + 1) << 1) / 4;
            SetPolyFT4(p);
            p->tpage = GetTPage(1, 0, kPanelTextureSlots[o->pos.idx].x, kPanelTextureSlots[o->pos.idx].y);
            SetShadeTex(p, 0);
            PanelProjectLitQuad(va, vb, vc, vd, n, o->pos, p);
            t = kSinTable[o->ang] / 512;
            if (flag) {
                u = kPanelTextureSlots[o->pos.idx].w + 0x50;
                t = -t;
            } else {
                u = kPanelTextureSlots[o->pos.idx].w;
            }
            w = kPanelTextureSlots[o->pos.idx].h;
            p->u0 = u + j * 20;
            p->v0 = w + i * 20;
            p->u1 = u + (j + 1) * 20 - 1;
            p->v1 = w + i * 20;
            p->u2 = u + j * 20;
            p->v2 = w + (i + 1) * 20 - 1;
            p->u3 = u + (j + 1) * 20 - 1;
            p->v3 = w + (i + 1) * 20 - 1;
            p2 = &o->poly[gDrawBufferIndex][1][i * 4 + j];
            *p2 = *p;
            h = t / 2;
            d = t - h;
            p->x0 += d;
            p->x1 += d;
            p->x2 += d;
            p->x3 += d;
            p2->x0 -= h;
            p2->x1 -= h;
            p2->x2 -= h;
            p2->x3 -= h;
            p2->clut = GetClut(0x300, 0x1FF);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[2], p);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[1], p2);
        }
    }
}
