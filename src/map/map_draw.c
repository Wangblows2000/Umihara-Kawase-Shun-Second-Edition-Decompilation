#include "common.h"

typedef struct Obj Obj;

struct Obj {
    u16 unk0;
    u16 pad2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    u16 unk14;
    u16 unk16;
    u16 unk18;
    s16 unk1A;
};

u8 kPixelRowBits[8];
u8 *gMapShapes;
u8 *gMapAttrs;
u16 gMapPixelWidth;
short gMapPixelHeight;
u16 gMapWidth;
short gDrawBufferIndex;
short gRopeStepBudget;
short gMapBackHeight;
short gMapFrontHeight;
short gMapBackWidth;
short gMapFrontWidth;
short gCameraX;
short gCameraY;
short gCameraRatioX;
short gCameraRatioY;

typedef struct {
    s16 pad0[2];
    s16 x0;
    s16 y0;
    s16 pad8[6];
    s16 x1;
    s16 y1;
} Seg;

typedef struct {
    u8 addr[3];
    u8 len;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} Prim20; /* SPRT */

void *FileLoad(char *name, void *dest);
void FileRelease(void *);
int LoadImage(RECT *, void *); /* LoadImage */
void DrawSync(int);            /* DrawSync */
extern char *kBackgroundFiles[];

typedef struct {
    u32 tag;
    u32 code[2];
} Prim12; /* DR_MODE */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv;
    u16 clut;
} Sprt16; /* SPRT_16 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv;
    u16 clut;
    s16 w, h;
} Sprt; /* SPRT */

extern u8 kTileColumnMasks[][8]; /* column masks per tile */
extern u8 kTileRowMasks[][8];
extern u16 gTileAttrMoveY[];
typedef struct {
    u8 pad0[0x38];
    u16 unk38; /* camera target x */
    u16 unk3A; /* camera target y */
} PlayerCam;
extern PlayerCam gPlayer;
typedef struct {
    u8 tp;   /* draw-mode / tpage index, 0 = empty */
    u8 clut; /* index into gMapCluts */
    u16 uv;
} Byte4; /* BG map cell */
extern Byte4 gMapFrontCells[];
extern Byte4 gMapBackCells[];
extern u16 gMapCluts[];
extern s16 gMapPolys[];
void FatalError(void);
extern Prim12 gMapDrawModes[];
u16 GetClut(int, int); /* GetClut */
u16 GetTPage(int, int, int, int); /* GetTPage */
void SetDrawMode(void *, int, int, int, void *); /* SetDrawMode */
typedef struct {
    u8 data[0x2284];
} BgPrims;
typedef struct {
    u8 data[0x3310];
} FgPrims;
extern BgPrims gFrontTilePackets[];
extern FgPrims gBackTilePackets[];
void *MapBuildFrontTiles(short, short, Byte4 *, void *);
void SetSprt16(void *); /* SetSprt16 */
void SetShadeTex(void *, int); /* SetSemiTrans */
void SetSemiTrans(void *, int); /* SetShadeTex */
void *MapBuildBackTiles(short, short, Byte4 *, void *);
void SetSprt(void *); /* SetSprt */
void MapDrawPolys(void);
void AddPrims(void *, void *, void *); /* AddPrims */
extern u16 kLureOffsets[][2];
short MapTraceLine(short, short, short, short, short *);
extern Prim12 gBackgroundLeftModes[];
extern Prim12 gBackgroundRightModes[];
extern Prim20 gBackgroundLeftSprites[];
extern Prim20 gBackgroundRightSprites[];

typedef struct {
    short x, y;
    short unk4, unk6;
    short flags;
    u8 unkA;
    u8 unkB;
    short unkC, unkE;
} RSeg; /* rope segment, 0x10 */

typedef struct {
    u8 pad0[0x38];
    short unk38;
    short unk3A;
    u8 pad3C[0x30];
    short unk6C;
    u8 pad6E[0xE];
    short unk7C;
    u8 pad7E[0x1A];
    short unk98;
    u8 pad9A[0xA];
    short unkA4;
    RSeg seg[16];
} Rope;

int RopeUpdateAnchors(Rope *, short);
short RopeFindCorner(Rope *, RSeg *, short *, short *);
short MathLength2D(int, int);
static inline short RopeSegmentSideInline(RSeg *s, short x, short y)
{
    short px = x;
    short yy = y;
    short idx;
    int r;

    if ((u16)y >= (u16)gMapPixelHeight) {
        if (y < 0) {
            yy = 0;
        } else {
            yy = gMapPixelHeight - 1;
        }
    }
    idx = gMapWidth * (yy >> 3) + (px >> 3);
    if (gMapShapes[idx]) {
        y -= gTileAttrMoveY[gMapAttrs[idx]];
    }
    r = 0;
    if ((y - s->unk6) * (s[1].unk4 - s->unk4) - (x - s->unk4) * (s[1].unk6 - s->unk6) < 0) {
        r = -1;
    }
    return r;
}
extern short kRopeOutlineModes[];
extern u8 kTileTopRows[];
extern u8 kTileBottomRows[];
extern u16 kCornerOffsetX[];
extern u16 kCornerOffsetY[];
extern u16 kRopeDirectionOrder[];
const short kDiagonalStepX[4];
const short kDiagonalStepY[4];
extern short gRopeStepBudget_abs; /* = gRopeStepBudget, see RopeUpdateAnchors */
extern short gTileAttrMoveX[];
extern short gTileAttrBeltSpeed[];

#define ABS(x) ((x) >= 0 ? (x) : -(x))
#define PUSH_DIR(d, p, hit)                                           \
    d = (p)->y - gTileAttrMoveY[(hit) & 0xFF] - (p)->unk6;                \
    if (d != 0) {                                                     \
        d = d >= 0 ? -1 : 1;                                          \
    } else {                                                          \
        d = (short)gTileAttrMoveY[(hit) & 0xFF] >= 0 ? -1 : 1;            \
    }

u16 gMapHeight;
u8 *gMapShapesBuffer;
u8 *gMapAttrsBuffer;
u8 *gMapShapesBelow;
u8 *gMapShapesAbove;


void MapDrawInit(void)
{
    short i;
    short m;

    gCameraRatioY = 0;
    gCameraRatioX = 0;
    for (i = 0; i < 0xC00; i++) {
        gMapFrontCells[i].tp = 0;
    }
    for (i = 0; i < 0xF08; i++) {
        gMapBackCells[i].tp = 0;
    }
    for (i = 0; i < 0xFF; i++) {
        gMapCluts[i] = GetClut((i & 0xF) << 4, (i & 0xF0) / 16 + 0x1E2);
    }
    for (i = 0; i < 0xFF; i++) {
        m = ((i >> 6) & 3) - 1;
        if (m < 0) {
            m = 0;
        }
        SetDrawMode(&gMapDrawModes[i], 0, 0,
                      GetTPage(m, 0, ((i & 0x3E) << 5) + 0x200, (i & 1) << 8), 0);
    }
}

void BackgroundLoad(short id)
{
    RECT r;
    int *tim;
    u8 *pix;
    u8 *row;
    short i;
    Prim20 *t;

    if (id >= 0) {
        tim = FileLoad(kBackgroundFiles[id], 0);
        r.x = 0;
        r.y = 0x1E1;
        r.w = 0x100;
        r.h = 1;
        LoadImage(&r, tim + 5);
        pix = (u8 *)(tim + 5);
        if (tim[1] & 8) {
            pix = (u8 *)((tim[2] / 4) * 4 + (int)tim + 0x14);
        }
        for (i = 0; i < 0xE0; i++) {
            row = pix + i * 320;
            r.x = 0x180;
            r.y = i;
            r.w = 0x80;
            r.h = 1;
            LoadImage(&r, row);
            r.x = 0x180;
            r.y = i + 0x100;
            r.w = 0x20;
            r.h = 1;
            LoadImage(&r, row + 0x100);
        }
        DrawSync(0);
        FileRelease(tim);
    }
    for (i = 0; i < 2; i++) {
        SetDrawMode(&gBackgroundLeftModes[i], 0, 0, GetTPage(1, 0, 0x180, 0), 0);
        gBackgroundLeftSprites[i].len = 4;
        gBackgroundLeftSprites[i].code = 0x64;
        SetShadeTex(&gBackgroundLeftSprites[i], 1);
        SetSemiTrans(&gBackgroundLeftSprites[i], 0);
        gBackgroundLeftSprites[i].u0 = 0;
        gBackgroundLeftSprites[i].v0 = 0;
        gBackgroundLeftSprites[i].w = 0x100;
        gBackgroundLeftSprites[i].h = 0xE0;
        gBackgroundLeftSprites[i].x0 = 0;
        gBackgroundLeftSprites[i].y0 = 0;
        gBackgroundLeftSprites[i].clut = GetClut(0, 0x1E1);
        SetDrawMode(&gBackgroundRightModes[i], 0, 0, GetTPage(1, 0, 0x180, 0x100), 0);
        t = &gBackgroundRightSprites[i];
        t->len = 4;
        t->code = 0x64;
        SetShadeTex(t, 1);
        SetSemiTrans(t, 0);
        t->u0 = 0;
        t->v0 = 0;
        t->w = 0x40;
        t->h = 0xE0;
        t->x0 = 0x100;
        t->y0 = 0;
        t->clut = GetClut(0, 0x1E1);
    }
}

void MapLoadLayers(s16 *h)
{
    short i;
    Byte4 *src;
    s16 *q;
    int lim;
    u16 w, ht;
    s16 *d;

    w = h[1];
    ht = h[2];
    gMapFrontWidth = w;
    gMapFrontHeight = ht;
    gMapBackWidth = w + 4;
    gMapBackHeight = ht + 2;
    src = (Byte4 *)(h + (h[0] + 1));
    for (i = 0; i < gMapFrontWidth * gMapFrontHeight; i++) {
        gMapFrontCells[i] = *src++;
    }
    for (i = 0; i < gMapBackWidth * gMapBackHeight; i++) {
        gMapBackCells[i] = *src++;
    }
    lim = (gMapFrontWidth << 4) - 0x140;
    gCameraX = (lim * gCameraRatioX) / 4096;
    if (lim < gCameraX) {
        gCameraX = lim;
    }
    if (gCameraX < 0) {
        gCameraX = 0;
    }
    lim = (gMapFrontHeight << 4) - 0xE0;
    gCameraY = (lim * gCameraRatioY) / 4096;
    if (lim < gCameraY) {
        gCameraY = lim;
    }
    if (gCameraY < 0) {
        gCameraX = 0;
    }
    if (h[3] >= 0x6000) {
        FatalError();
    }
    q = (s16 *)((Byte4 *)(h + (h[0] + 1)) + h[1] * h[2] + (h[1] + 4) * (h[2] + 2)) + h[1] * h[2] * 4;
    d = gMapPolys;
    for (i = 0; i < h[3]; i++) {
        *d++ = *q++;
    }
    *d = 0;
}

void CameraFollowPlayer(void)
{
    short t;
    short d;

    t = gPlayer.unk38 - gCameraX;
    d = t - 0x80;
    if ((u16)d > 0x40) {
        if (d >= 0) {
            d = t - 0xC0;
            if (d > 7) {
                d = 7;
            }
        } else if (d < -7) {
            d = -7;
        }
        gCameraX += d;
        if (gCameraX < 0) {
            gCameraX = 0;
        }
        if (gCameraX > (short)gMapPixelWidth - 0x140) {
            gCameraX = gMapPixelWidth - 0x140;
        }
    }
    t = gPlayer.unk3A - gCameraY;
    d = t - 0x60;
    if ((u16)d > 0x20) {
        if (d >= 0) {
            d = t - 0x80;
            if (d > 6) {
                d = 6;
            }
        } else if (d < -6) {
            d = -6;
        }
        gCameraY += d;
        if (gCameraY < 0) {
            gCameraY = 0;
        }
        if (gCameraY > gMapPixelHeight - 0xE0) {
            gCameraY = gMapPixelHeight - 0xE0;
        }
    }
}

void *MapBuildFrontTiles(short cx, short cy, Byte4 *map, void *buf)
{
    Sprt16 s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    Byte4 *line;
    Byte4 *e;

    SetSprt16(&s);
    SetShadeTex(&s, 1);
    SetSemiTrans(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    ty = -(cy & 0xF);
    row = cy >> 4;
    j = 0;
    xs = -(cx & 0xF);
    col0 = cx >> 4;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * gMapFrontWidth];
        do {
            e = &line[c];
            if (e->tp) {
                s.x0 = x;
                s.uv = e->uv;
                s.clut = gMapCluts[e->clut];
                if (cur != e->tp) {
                    if (cur) {
                        *(Prim12 *)buf = gMapDrawModes[cur];
                        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (Prim12 *)buf + 1;
                    }
                    cur = e->tp;
                }
                s.tag = prev ^ 0x84000000;
                prev = (u32)buf;
                *(Sprt16 *)buf = s;
                buf = (Sprt16 *)buf + 1;
            }
            c++;
            x += 16;
            i++;
        } while (i < 21);
        row++;
        if (row >= gMapFrontHeight) {
            break;
        }
        j++;
        ty += 16;
    } while (j < 15);
    if (cur == 0) {
        *(Prim12 *)buf = gMapDrawModes[0];
        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (Prim12 *)buf + 1;
    }
    *(Prim12 *)buf = gMapDrawModes[cur];
    ((Prim12 *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

void *MapBuildBackTiles(short cx, short cy, Byte4 *map, void *buf)
{
    Sprt s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    Byte4 *line;
    Byte4 *e;

    SetSprt(&s);
    SetShadeTex(&s, 1);
    SetSemiTrans(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    j = 0;
    s.w = 14;
    s.h = 14;
    xs = -(cx % 14);
    col0 = cx / 14;
    ty = -(cy % 14);
    row = cy / 14;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * gMapBackWidth];
        do {
            e = &line[c];
            if (e->tp) {
                s.x0 = x;
                s.uv = e->uv;
                s.clut = gMapCluts[e->clut];
                if (cur != e->tp) {
                    if (cur) {
                        *(Prim12 *)buf = gMapDrawModes[cur];
                        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (Prim12 *)buf + 1;
                    }
                    cur = e->tp;
                }
                s.tag = prev ^ 0x85000000;
                prev = (u32)buf;
                *(Sprt *)buf = s;
                buf = (Sprt *)buf + 1;
            }
            c++;
            x += 14;
            i++;
        } while (i < 24);
        row++;
        if (row >= gMapBackHeight) {
            break;
        }
        j++;
        ty += 14;
    } while (j < 17);
    if (cur == 0) {
        *(Prim12 *)buf = gMapDrawModes[0];
        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (Prim12 *)buf + 1;
    }
    *(Prim12 *)buf = gMapDrawModes[cur];
    ((Prim12 *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
} PolyFT3;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4;

typedef struct {
    Prim12 dm;
    Sprt sp;
} BgSprt;

typedef struct {
    short type;
    short size; /* extra prim data, in shorts */
    short x0, y0, x1, y1;
    u8 v[4];
    u8 ot;
    u8 mode;
    u8 pad12[2];
    union {
        BgSprt s;
        PolyFT3 f3;
        PolyFT4 f4;
    } p;
} BgEnt;

extern short gCameraXByDepth[];
extern short gCameraYByDepth[];
extern short gMapPolyPackets[][0x1000];
void AddPrim(void *, void *); /* AddPrim */

void MapDrawPolys(void)
{
    short i; /* loop index, then the facing test value */
    BgEnt *e;
    short n;
    void *p;
    int ot;
    int mode;
    int a, b, c, w;
    short k;
    int cx, cy;

    cx = gCameraX + 0xA0;
    cy = gCameraY + 0x70;
    for (i = 0; i < 0x41; i++) {
        gCameraXByDepth[i] = (cx * (i + 0x20)) / 64;
        gCameraYByDepth[i] = (cy * (i + 0x20)) / 64;
    }
    e = (BgEnt *)gMapPolys;
    n = 0;
    while (e->type != 0) {
        if (gCameraX >= e->x0 && e->x1 >= gCameraX && gCameraY >= e->y0 && e->y1 >= gCameraY) {
            if (n + e->size > 0x1000) {
                return;
            }
            p = &gMapPolyPackets[gDrawBufferIndex][n];
            ot = e->ot;
            mode = e->mode;
            switch (e->type) {
            case 1:
                a = e->v[0];
                ((BgSprt *)p)->dm = e->p.s.dm;
                ((BgSprt *)p)->sp = e->p.s.sp;
                ((BgSprt *)p)->sp.x0 = ((BgSprt *)p)->sp.x0 - gCameraXByDepth[a] + 0xA0;
                ((BgSprt *)p)->sp.y0 = ((BgSprt *)p)->sp.y0 - gCameraYByDepth[a] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], &((BgSprt *)p)->sp);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], &((BgSprt *)p)->dm);
                break;
            case 2:
                a = e->v[0];
                b = e->v[1];
                c = e->v[2];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->p.f3.y0 - gCameraYByDepth[a];
                        break;
                    case 5:
                        i = (gCameraXByDepth[a] - e->p.f3.x0) + (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 6:
                        i = -((e->p.f3.x0 - gCameraXByDepth[a]) * 2) + (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 7:
                        i = gCameraXByDepth[a] - e->p.f3.x0;
                        break;
                    case 8:
                        i = -((e->p.f3.x0 - gCameraXByDepth[a]) * 2) - (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 9:
                        i = (gCameraXByDepth[a] - e->p.f3.x0) - (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 10:
                        i = gCameraYByDepth[a] - e->p.f3.y0;
                        break;
                    case 11:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) - (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 12:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) * 2 - (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 13:
                        i = e->p.f3.x0 - gCameraXByDepth[a];
                        break;
                    case 14:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) * 2 + (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 15:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) + (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(PolyFT3 *)p = e->p.f3;
                ((PolyFT3 *)p)->x0 = ((PolyFT3 *)p)->x0 - gCameraXByDepth[a] + 0xA0;
                ((PolyFT3 *)p)->y0 = ((PolyFT3 *)p)->y0 - gCameraYByDepth[a] + 0x70;
                ((PolyFT3 *)p)->x1 = ((PolyFT3 *)p)->x1 - gCameraXByDepth[b] + 0xA0;
                ((PolyFT3 *)p)->y1 = ((PolyFT3 *)p)->y1 - gCameraYByDepth[b] + 0x70;
                ((PolyFT3 *)p)->x2 = ((PolyFT3 *)p)->x2 - gCameraXByDepth[c] + 0xA0;
                ((PolyFT3 *)p)->y2 = ((PolyFT3 *)p)->y2 - gCameraYByDepth[c] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], p);
                break;
            case 3:
                a = e->v[0];
                b = e->v[1];
                c = e->v[2];
                w = e->v[3];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->p.f4.y0 - gCameraYByDepth[a];
                        break;
                    case 5:
                        i = (gCameraXByDepth[a] - e->p.f4.x0) + (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 6:
                        i = -((e->p.f4.x0 - gCameraXByDepth[a]) * 2) + (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 7:
                        i = gCameraXByDepth[a] - e->p.f4.x0;
                        break;
                    case 8:
                        i = -((e->p.f4.x0 - gCameraXByDepth[a]) * 2) - (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 9:
                        i = (gCameraXByDepth[a] - e->p.f4.x0) - (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 10:
                        i = gCameraYByDepth[a] - e->p.f4.y0;
                        break;
                    case 11:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) - (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 12:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) * 2 - (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 13:
                        i = e->p.f4.x0 - gCameraXByDepth[a];
                        break;
                    case 14:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) * 2 + (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 15:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) + (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(PolyFT4 *)p = e->p.f4;
                ((PolyFT4 *)p)->x0 = ((PolyFT4 *)p)->x0 - gCameraXByDepth[a] + 0xA0;
                ((PolyFT4 *)p)->y0 = ((PolyFT4 *)p)->y0 - gCameraYByDepth[a] + 0x70;
                ((PolyFT4 *)p)->x1 = ((PolyFT4 *)p)->x1 - gCameraXByDepth[b] + 0xA0;
                ((PolyFT4 *)p)->y1 = ((PolyFT4 *)p)->y1 - gCameraYByDepth[b] + 0x70;
                ((PolyFT4 *)p)->x2 = ((PolyFT4 *)p)->x2 - gCameraXByDepth[w] + 0xA0;
                ((PolyFT4 *)p)->y2 = ((PolyFT4 *)p)->y2 - gCameraYByDepth[w] + 0x70;
                ((PolyFT4 *)p)->x3 = ((PolyFT4 *)p)->x3 - gCameraXByDepth[c] + 0xA0;
                ((PolyFT4 *)p)->y3 = ((PolyFT4 *)p)->y3 - gCameraYByDepth[c] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], p);
                break;
            }
            n += e->size;
        }
        e = (BgEnt *)((u8 *)e + (e->size * 2 + 0x14));
    }
}

void BackgroundDraw(void)
{
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftModes[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightModes[gDrawBufferIndex]);
}

void MapDrawAll(void)
{
    void *p;

    p = MapBuildFrontTiles(gCameraX, gCameraY, gMapFrontCells, &gFrontTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[36], p, &gFrontTilePackets[gDrawBufferIndex]);
    p = MapBuildBackTiles((gCameraX + 0xA0) * 14 / 16 - 0x84, (gCameraY + 0x70) * 14 / 16 - 0x62, gMapBackCells, &gBackTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[28], p, &gBackTilePackets[gDrawBufferIndex]);
    MapDrawPolys();
}

/* Matches with a maspsx fix: ASPSX treats the mflo ending its div macro
 * like a load (nop if the next insn reads it, nop after a label if the
 * delay crosses one). Only the two nops after mflo differ now. */
void CameraSaveRatio(void)
{
    short d;
    int t;

    t = gMapFrontWidth;
    d = t * 16 - 0x140;
    if (d) {
        gCameraRatioX = (gCameraX << 12) / d;
    } else {
        gCameraRatioX = 0x800;
    }
    t = gMapFrontHeight;
    d = t * 16 - 0xE0;
    if (d) {
        gCameraRatioY = (gCameraY << 12) / d;
    } else {
        gCameraRatioY = 0x800;
    }
}
