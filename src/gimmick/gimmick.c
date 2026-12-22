#include "common.h"

unsigned char *gMapShapes; /* map layer A (tile bytes), row stride gMapWidth */
unsigned char *gMapAttrs; /* map layer B (collision?) */
unsigned short gMapWidth; /* map row stride (tiles) */
extern unsigned char kLiftTopTiles[];
extern unsigned char kLiftBottomTiles[];
extern unsigned char kTallLiftTopTiles[];
extern unsigned char kTallLiftBottomTiles[];

typedef struct {
    short unk0;
    unsigned short flags; /* 0x02, bit 15 used */
    short unk4;
    short unk6;
    short unk8;
    char padA[4];
    short h[8];  /* 0x0E height in tiles (0 = unused slot) */
    unsigned short x[8];  /* 0x1E tile x */
    unsigned short ty[8]; /* 0x2E tile y */
    unsigned short step[8]; /* 0x3E */
    short y[8];  /* 0x4E */
} MapObjs;

typedef struct {
    unsigned int tag_addr : 24;
    unsigned int len : 8;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

typedef struct {
    unsigned short x, y, w;
    short pad6;
    unsigned char u, pad9, v, padB;
    short tpage;
    short padE;
} SprDef; /* 0x10 */

int *gGimmickPrims; /* primitive buffer */
short gGimmickPrimUsed; /* primitive buffer index (words) */
short gDrawBufferIndex; /* current OT */
extern SprDef gSpriteDefs[];
extern OTBUF gOtLiftFront[];

void SetSprt();
void SetShadeTex();
void SetSemiTrans();
unsigned short GetClut();
void AddPrim();
void SetDrawMode();

typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
    short unkE;
    short unk10;
    short n[8]; /* 0x12 */
    short x[8]; /* 0x22 */
    short y[8]; /* 0x32 */
} Obj42;
extern Obj42 gPistonsById[];

typedef struct {
    short flags;
    short unk2;
    short n[8];   /* 0x04 */
    short x[8];   /* 0x14 */
    short y[8];   /* 0x24 */
    short top[8]; /* 0x34 */
    short c0[8];  /* 0x44 */
    short z[8];   /* 0x54 */
    short c1[8];  /* 0x64 */
    short c2[8];  /* 0x74 */
    short c23[8]; /* 0x84 */
    short c4[8];  /* 0x94 */
} Obj164; /* 0xA4 */
extern Obj164 gPegRowsById[];
extern short gTileAttrMoveY[];
short gMapHeight; /* map height */

typedef struct {
    short x, y;
    short unk4;
    short unk6;
    short flags; /* 0x08 */
    unsigned char unkA;
    unsigned char id; /* 0x0B */
    short unkC;
    short unkE;
} RopeSeg; /* 0x10 */

typedef struct Player {
    unsigned short flags;
    char pad2[0x18];
    short unk1A;
    char pad1C[0x2C];
    int unk48;
    char pad4C[0x20];
    short unk6C;
    char pad6E[0x2A];
    short unk98;
    short unk9A;
    char pad9C[8];
    short unkA4;
    RopeSeg seg[1]; /* 0xA6 */
} Player;

typedef struct {
    short unk0;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
} Mover;

extern Player gPlayer;
extern short kSinTable[]; /* sine table */
short MathAtan2(short dx, short dy);
short RopeGetPullOnSurface(short id, Player *p);

extern short gCameraCenterX[]; /* scroll x */
extern short gCameraCenterY[]; /* scroll y */
extern short gCameraXByDepth[]; /* camera x per zoom level */
extern short gCameraYByDepth[]; /* camera y per zoom level */
extern unsigned short gTileAttrFlags[];

void LiftDrawFrontSprite(short x, short y, short idx, short dy, short h, int flags);
void LiftDrawFrontWall(short, short, short, short, int);
void LiftDrawSides(short, short, short, short, int);
void LiftDrawSpikes(short, short, short, short);
void LiftDrawClipped(short x, short y, short top, short hgt, short idx, short arg);
void TallLiftStampTiles(short x, short y, int v, short h, short t);

extern short gCameraX; /* camera x */
extern short gCameraY; /* camera y */

typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short unk8;
    short unkA;
    short unkC;
    short n[8];  /* 0x0E */
    short x[8];  /* 0x1E */
    short y[8];  /* 0x2E */
    short a[8];  /* 0x3E */
    short b[8];  /* 0x4E */
} Obj62; /* 0x5E */
extern Obj62 gLoopLiftsById[];

extern Obj164 gPegRows[];
typedef struct {
    short flags;
    short unk2;
    short unk4;
    short unk6;
    short pad8[3];
    short n[8]; /* 0x0E */
    short pad1E[32];
} Obj5E; /* 0x5E */
extern Obj5E gLoopLifts[];
extern Obj42 gPistons[];
extern Obj5E gLoadLifts[];
extern Obj5E gTallLoadLifts[];
extern short gTileAttrMoveX[];
extern unsigned short gTileAttrSpeedAccum[];
extern short gTileAttrBeltSpeed[];

void GimmickInit(void)
{
    short i;
    short j;
    char pad[8];

    for (i = 0; i < 4; i++) {
        gPegRows[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gPegRows[i].n[j] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        gLoopLifts[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gLoopLifts[i].n[j] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        gPistons[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gPistons[i].n[j] = 0;
        }
    }
    for (i = 0; i < 8; i++) {
        gLoadLifts[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gLoadLifts[i].n[j] = 0;
        }
    }
    for (i = 0; i < 8; i++) {
        gTallLoadLifts[i].flags = 0;
        for (j = 0; j < 8; j++) {
            gTallLoadLifts[i].n[j] = 0;
        }
    }
    for (i = 0; i < 0x100; i++) {
        gTileAttrFlags[i] = 0;
        gTileAttrMoveX[i] = 0;
        gTileAttrSpeedAccum[i] = 0;
        gTileAttrBeltSpeed[i] = 0;
    }
    gTileAttrFlags[0x10] = 3;
    gTileAttrFlags[0x11] = 3;
    gTileAttrFlags[0x12] = 4;
    gTileAttrFlags[0x13] = 4;
    gTileAttrBeltSpeed[0x14] = 0xA0;
    gTileAttrBeltSpeed[0x15] = -0xA0;
    gTileAttrFlags[0x27] = 4;
    gTileAttrFlags[0x2F] = 4;
}

int *gTrapFile;
int gActiveGimmickKinds;
short gWaterPhase;
short gWaterMode;
short gWaterBaseLevel;
short gWaterLevel;
short gPrevWaterLevel;
short gMapPixelHeight;
SprDef *gWaterSprite;
extern short gStageIndex;
typedef struct {
    short unk0;
    short unk2;
    short water; /* 0x04: level (bits 0-14), flag (bit 15) */
    char pad6[0x22];
} StageDef; /* 0x28 */
extern StageDef gStageDefs[];
void *FileLoad(char *name, void *dest);
void FileRelease(void *);
short SpriteSetLoad();

static inline short GimmickGetSprite(short *tbl, short k)
{
    if (k != 0 && tbl[k] == -1) {
        tbl[k] = SpriteSetLoad((char *)gTrapFile + gTrapFile[k]);
    }
    return tbl[k];
}

void GimmickLoadSprites(void)
{
    short tbl[256];
    short i;
    unsigned short h;

    for (i = 0; i < 256; i++) {
        tbl[i] = -1;
    }
    gTrapFile = FileLoad("\\U3TRAP.BIN;1", 0);
    gActiveGimmickKinds = 0;
    for (i = 0; i < 4; i++) {
        if (gPegRows[i].flags != 0) {
            gPegRows[i].unk2 = GimmickGetSprite(tbl, (i & 1) + 0x10);
            gActiveGimmickKinds |= 1;
        }
    }
    for (i = 0; i < 16; i++) {
        if (gLoopLifts[i].flags != 0) {
            gLoopLifts[i].unk6 = GimmickGetSprite(tbl, 8);
            gActiveGimmickKinds |= 2;
        }
    }
    for (i = 0; i < 16; i++) {
        if (gPistons[i].flags != 0) {
            gPistons[i].unk10 = GimmickGetSprite(tbl, (i & 1) + 0xC);
            gActiveGimmickKinds |= 0x10;
        }
    }
    for (i = 0; i < 8; i++) {
        if (gLoadLifts[i].flags != 0) {
            gLoadLifts[i].unk6 = GimmickGetSprite(tbl, 8);
            gActiveGimmickKinds |= 4;
        }
    }
    for (i = 0; i < 8; i++) {
        if (gTallLoadLifts[i].flags != 0) {
            gTallLoadLifts[i].unk6 = GimmickGetSprite(tbl, 9);
            gActiveGimmickKinds |= 8;
        }
    }
    gWaterPhase = 0;
    gWaterMode = (gStageDefs[gStageIndex].water & 0x8000) != 0;
    h = gStageDefs[gStageIndex].water & 0x7FFF;
    gWaterLevel = gPrevWaterLevel = gWaterBaseLevel = gMapPixelHeight - h;
    gWaterSprite = &gSpriteDefs[SpriteSetLoad((char *)gTrapFile + gTrapFile[gWaterMode + 2])];
    FileRelease(gTrapFile);
}

/* clears a vertical run of map cells equal to idx; returns the run length */
static inline short MapClearAttrColumn(short off, short y, short idx)
{
    short n;

    for (n = 0; y + n < gMapHeight; n++) {
        if (gMapShapes[off] != 0) {
            break;
        }
        if (gMapAttrs[off] != idx) {
            break;
        }
        gMapAttrs[off] = 0;
        off += gMapWidth;
    }
    return n;
}

void LoopLiftAdd(short x, int y, short idx)
{
    unsigned char *q;
    short a;
    short b;
    int c;
    short n;
    Obj62 *o;
    short xx;
    short yy;
    short ii;

    xx = x;
    yy = y;
    ii = idx;
    q = (unsigned char *)((short)(x + y * gMapWidth) + (int)gMapAttrs);
    a = q[1];
    if (a == 0) {
        a = 0x100;
    }
    if (a < 0x30) {
        a = 0x30;
    }
    b = q[2] % a;
    c = q[3];
    q[3] = 0;
    q[2] = 0;
    q[1] = 0;
    n = MapClearAttrColumn(x + y * gMapWidth, y, idx);
    o = &gLoopLiftsById[ii];
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        if (c == 0) {
            c = 0x40;
        }
        o->unk4 = 0;
        o->unk8 = 0;
    }
    {
        short cc = c;
        short nn = n;
        short k;

        if (cc != 0 && cc < 0x81) {
            o->unk2 = (ii - 0x20 < 8) ? (cc * 2) : (cc * -2);
        }
        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = nn + 2;
            o->x[k] = xx;
            o->y[k] = yy - 1;
            o->a[k] = a;
            o->b[k] = b;
            if (o->unk8 < o->n[k]) {
                o->unk8 = o->n[k];
            }
        }
    }
}

extern Obj62 gLoadLiftsById[];
extern Obj62 gTallLoadLiftsById[];

/* Clears the tiles at (x, y) and in the row below, and adds the spot to object
 * idx (starting the object if it was not in use).
 * `a = q[1]` reads the byte after it was cleared, so a is always 0 and
 * o->a[0] is never set here (LoopLiftAdd reads the same byte before clearing
 * it). The target proves that variable: it sets $t6 to 0 and never uses it.
 * The order of the clear and the read is inferred from that. */
void LoadLiftAdd(short x, int y, short idx)
{
    unsigned char *q;
    unsigned char *q2;
    short off0;
    short a;
    short b;
    short s;
    short ny;
    short c;
    short n;
    Obj62 *o;
    short yy;
    short ii;

    yy = y;
    ii = idx;
    off0 = x + y * gMapWidth;
    q = (unsigned char *)(off0 + (int)gMapAttrs);
    q2 = (unsigned char *)(off0 + (short)gMapWidth + (int)gMapAttrs);
    b = q[2];
    s = (signed char)q2[1] * 2;
    c = q2[2];
    q2[2] = 0;
    q2[1] = 0;
    q[2] = 0;
    q[1] = 0;
    a = q[1];
    n = MapClearAttrColumn(x + y * gMapWidth, y, idx);
    if (ii < 0x48) {
        o = &gLoadLiftsById[ii];
    } else {
        o = &gTallLoadLiftsById[ii];
    }
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        o->unk2 = 0;
        o->unk4 = 0;
        o->unkA = 0;
        o->unkC = 0x100;
        o->unk8 = 0;
        o->a[0] = 0;
        o->b[0] = 0;
    }
    {
        short k;

        if (c != 0) {
            o->unkC = c;
        }
        if (s != 0) {
            o->unk2 = s;
            o->unkA = s;
        }
        if (a != 0) {
            o->a[0] = a;
        }
        if (b != 0) {
            o->b[0] = b;
        }
        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = n + 2;
            o->x[k] = x;
            o->y[k] = yy - 1;
            if (o->a[0] != 0) {
                o->unk8 = 0;
                return;
            }
            if (o->unk8 < o->n[k]) {
                o->unk8 = o->n[k];
            }
        }
    }
}

void PistonAdd(short x, int y, short idx)
{
    unsigned char *q;
    short a;
    short b;
    short c;
    short d;
    short n;
    Obj42 *o;
    short yy;
    short ii;

    yy = y;
    ii = idx;
    q = (unsigned char *)((short)(x + y * gMapWidth) + (int)gMapAttrs);
    a = q[1];
    b = q[2];
    c = q[3];
    d = q[4];
    q[1] = q[2] = q[3] = q[4] = 0;
    n = MapClearAttrColumn(x + y * gMapWidth, y, idx);
    o = &gPistonsById[ii];
    {
        short m = n;
        short aa;
        short k;

        if (!(o->flags & 0x8000)) {
            o->flags = 0x8000;
            o->unk2 = 0x80;
            o->unk4 = 0;
            o->unk6 = 0;
            o->unk8 = 0;
            o->unkC = o->unkE = 0x10;
            o->unkA = 0;
        }
        if (o->unk8 < (m + 2) * 8) {
            o->unk8 = (m + 2) * 8;
        }
        aa = a;
        if (aa != 0 && aa < 0x81) {
            o->unk2 = aa * 2;
        }
        if (b != 0) {
            o->unkA = b;
        }
        if (c != 0) {
            o->unkC = c;
        }
        if (d != 0) {
            o->unkE = d;
        }
        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = m + 2;
            o->x[k] = x;
            o->y[k] = yy - 1;
        }
    }
}

/* The pair index (ii & 0xFE) is computed before the flags test (found with
 * decomp-permuter); computed inside the if, n and flag swap $a3/$t0. */
static inline short MapClearAttrRow(short off, short x, short idx)
{
    short n;

    for (n = 0; x + n < (short)gMapWidth; n++) {
        if (gMapShapes[off] != 0) {
            break;
        }
        if (gMapAttrs[off] != idx) {
            break;
        }
        gMapAttrs[off] = 0;
        off++;
    }
    return n;
}

void PegRowAdd(short x, int y, short idx)
{
    unsigned char *q;
    short c0;
    short c1;
    short c2;
    short c3;
    short c4;
    short n;
    short flag;
    short pair;
    Obj164 *o;
    short xx;
    short yy;
    short ii;

    xx = x;
    yy = y;
    ii = idx;
    q = &gMapAttrs[(short)(gMapWidth + (x + y * gMapWidth))];
    c0 = q[0];
    if (c0 == 0) {
        c0 = 0x100;
    }
    c1 = (signed char)q[1];
    c2 = q[2];
    if (c2 < 0x10) {
        c2 = 0x10;
    }
    c3 = q[3];
    if (c3 < 0x10) {
        c3 = 0x10;
    }
    c4 = q[4];
    q[0] = q[1] = q[2] = q[3] = q[4] = 0;
    n = MapClearAttrRow(x + y * gMapWidth, x, idx);
    flag = gMapShapes[yy * (short)gMapWidth + xx - (short)gMapWidth] == 0;
    o = &gPegRowsById[ii];
    pair = ii & 0xFE;
    if (!(o->flags & 0x8000)) {
        o->flags = 0x8000;
        gTileAttrMoveY[pair] = -1;
        gTileAttrMoveY[pair + 1] = 1;
    }
    {
        short k;

        for (k = 0; k < 8; k++) {
            if (o->n[k] == 0) {
                break;
            }
        }
        if (k < 8) {
            o->n[k] = n;
            o->x[k] = xx;
            o->y[k] = yy;
            o->top[k] = flag;
            o->c0[k] = c0;
            o->z[k] = 0;
            o->c1[k] = c1;
            o->c2[k] = c2;
            o->c23[k] = c2 + c3;
            o->c4[k] = c4;
        }
    }
}

void PegRowUpdate(void *, short);
void LoopLiftUpdate(MapObjs *, short);
void FloorPistonUpdate(void *, short);
void CeilingPistonUpdate(void *, short);
void LoadLiftUpdate(void *, short, short);

void GimmickUpdateAll(void)
{
    short i;

    for (i = 0; i < 0x100; i++) {
        if (gTileAttrBeltSpeed[i] != 0) {
            gTileAttrSpeedAccum[i] += gTileAttrBeltSpeed[i];
            if (gTileAttrSpeedAccum[i] >= 0x100) {
                gTileAttrSpeedAccum[i] &= 0xFF;
                if (gTileAttrBeltSpeed[i] >= 0) {
                    gTileAttrMoveX[i] = 1;
                } else {
                    gTileAttrMoveX[i] = -1;
                }
            } else {
                gTileAttrMoveX[i] = 0;
            }
        }
    }
    if (gActiveGimmickKinds & 1) {
        for (i = 0; i < 4; i++) {
            if (gPegRows[i].flags & 0x8000) {
                PegRowUpdate(&gPegRows[i], i + 0x1C);
            }
        }
    }
    if (gActiveGimmickKinds & 2) {
        for (i = 0; i < 16; i++) {
            if (gLoopLifts[i].flags & 0x8000) {
                LoopLiftUpdate((MapObjs *)&gLoopLifts[i], i + 0x20);
            }
        }
    }
    if (gActiveGimmickKinds & 0x10) {
        for (i = 0; i < 16; i++) {
            if (gPistons[i].flags & 0x8000) {
                if (i < 8) {
                    FloorPistonUpdate(&gPistons[i], i + 0x30);
                } else {
                    CeilingPistonUpdate(&gPistons[i], i + 0x30);
                }
            }
        }
    }
    if (gActiveGimmickKinds & 4) {
        for (i = 0; i < 8; i++) {
            if (gLoadLifts[i].flags & 0x8000) {
                LoadLiftUpdate(&gLoadLifts[i], i + 0x40, 0x18);
            }
        }
    }
    if (gActiveGimmickKinds & 8) {
        for (i = 0; i < 8; i++) {
            if (gTallLoadLifts[i].flags & 0x8000) {
                LoadLiftUpdate(&gTallLoadLifts[i], i + 0x48, 0x30);
            }
        }
    }
}

extern int gGimmickPrimBuffers[][0x600];
void PegRowDraw(void *, short);
void LoopLiftDraw(MapObjs *, short);
void FloorPistonDraw(void *, short);
void CeilingPistonDraw(void *, short);
void LoadLiftDraw(void *, short, short);
void TallLoadLiftDraw(void *, short, short);

void GimmickDrawAll(void)
{
    short i;

    gGimmickPrimUsed = 0;
    gGimmickPrims = gGimmickPrimBuffers[gDrawBufferIndex];
    if (gActiveGimmickKinds & 1) {
        for (i = 0; i < 4; i++) {
            if (gPegRows[i].flags & 0x8000) {
                PegRowDraw(&gPegRows[i], i + 0x1C);
            }
        }
    }
    if (gActiveGimmickKinds & 2) {
        for (i = 0; i < 16; i++) {
            if (gLoopLifts[i].flags & 0x8000) {
                LoopLiftDraw((MapObjs *)&gLoopLifts[i], i + 0x20);
            }
        }
    }
    if (gActiveGimmickKinds & 0x10) {
        for (i = 0; i < 16; i++) {
            if (gPistons[i].flags & 0x8000) {
                if (i < 8) {
                    FloorPistonDraw(&gPistons[i], i + 0x30);
                } else {
                    CeilingPistonDraw(&gPistons[i], i + 0x30);
                }
            }
        }
    }
    if (gActiveGimmickKinds & 4) {
        for (i = 0; i < 8; i++) {
            if (gLoadLifts[i].flags & 0x8000) {
                LoadLiftDraw(&gLoadLifts[i], i + 0x40, 0x18);
            }
        }
    }
    if (gActiveGimmickKinds & 8) {
        for (i = 0; i < 8; i++) {
            if (gTallLoadLifts[i].flags & 0x8000) {
                TallLoadLiftDraw(&gTallLoadLifts[i], i + 0x48, 0x30);
            }
        }
    }
}
