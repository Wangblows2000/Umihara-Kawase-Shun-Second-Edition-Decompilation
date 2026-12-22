#include "common.h"
short gDisplayBufferIndex;           /* current display buffer index */
short gFlipEnabled;           /* display enable flag */
unsigned int gPadRaw;    /* pad state */
short gDrawBufferIndex;           /* current OT index */
short gGameRunning;
short gFrameCpuTime;
short gFrameTotalTime;
u16 gPlayerInputHeld;
short gDoorAngle;
extern u16 gStageFlags;
int *gPlayerGfxFile;
char *gPlayerBodyCels;
char *gPlayerArmCels;
char *gPlayerHookImage;
short gPlayerClutX;
short gPlayerClutY;
short gHookClutX;
short gHookClutY;
void *FileLoad(char *name, void *dest);
RECT *ClutAlloc(short);
int LoadImage(RECT *, void *);
extern s16 kDoorAnglePhases[];
extern s16 kDoorPlayerDepth[];
short MapIsBoxBlocked16x32(short, short);

void DebugFrameStub(short a);
extern short gMusicReverbDelay;
void ReplayMenuDrawBackground();
void VSyncHandler(void);
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
    u8 r0, g0, b0, code;
} P_TAG;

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
} POLY_FT4; /* 0x28 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} SPRT; /* 0x14 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
} LINE_F2; /* 0x10 */

typedef struct {
    u32 tag;
    u32 code[2];
} DR_MODE; /* 0xC */
typedef struct {
    s16 unk0;
    s16 unk2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    s16 unk14;
    s16 unk16;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    u16 pad32;
    int unk34;
    s16 unk38;
    s16 unk3A;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    s16 unk4C;
    s16 unk4E;
    s16 unk50;
    s16 unk52;
    s16 unk54;
    s16 unk56;
    s16 unk58;
    s16 unk5A;
    s16 unk5C;
    s16 unk5E;
    s16 unk60;
    s16 unk62;
    s16 unk64;
    s16 unk66;
    s16 unk68;
    s16 unk6A;
    s16 unk6C;
    u8 pad6E[0x8];
    s16 unk76;
    s16 unk78;
    u16 unk7A;
    s16 unk7C;
    s16 unk7E;
    s16 unk80;
    u8 pad82[0x16];
    s16 unk98;
    s16 unk9A;
    u8 pad9C[0x4];
    s16 unkA0;
    s16 unkA2;
    s16 unkA4;
    struct {
        s16 x, y;
        u8 pad[12];
    } unkA6[1];
    u8 padB6[0xA];
    u8 unkC0;
    u8 padC1[0xEF];
    POLY_FT4 ft4a[2];     /* 0x1B0 */
    POLY_FT4 ft4b[2];     /* 0x200 */
    LINE_F2 lines[2][24]; /* 0x250 */
    DR_MODE dm[2];        /* 0x550 */
    SPRT spa[2];          /* 0x568 */
    SPRT spb[2];          /* 0x590 */
} Player;

extern Player gPlayer;
void PlayerInit(Player *o);

short gMapPixelHeight;
extern s16 kDeathFrameSpeed[][6];
extern s16 kDeathBodyFrames[][6];
int CollideMove16x32(Player *o);
void ObjectSplashAtWater(Player *o, int a1, int a2);
short MapIsRowBlocked16(short x, short y);
void ObjectSpawnInPuff(int x, int y, short z);
typedef struct {
    RECT rect;
    int off;
} SprEnt;
extern s16 kPlayerBodyCels[];
extern s16 kPlayerArmCels[];
extern s16 kPlayerArmOffsets[][2];
extern short gCameraCenterX[];
extern short gCameraCenterY[];
void RopeDraw(Player *o);
void AddPrim(void *ot, void *p); /* AddPrim */

void SetPolyFT4(void *); /* SetPolyFT4 */
void SetSprt(void *); /* SetSprt */
void SetShadeTex(void *, int); /* SetSemiTrans */
void SetSemiTrans(void *, int); /* SetShadeTex */
u16 GetClut(int, int); /* GetClut */
u16 GetTPage(int, int, int, int); /* GetTPage */
void SetDrawMode(DR_MODE *, int, int, int, RECT *); /* SetDrawMode */
typedef struct {
    s16 unk0;
    s16 unk2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    s16 unk14;
    s16 unk16;
    s16 unk18;
    s16 unk1A;
} PlayerHead;

typedef struct {
    u8 r, g, b, a;
} Byte4;

extern int gPadHeld;
short gPlayerInputPressed;
short gDoorTiles[4];
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapWidth;
short gDoorPixelX;
short gDoorPixelY;
extern u16 gTileAttrMoveY[];
extern s16 kLedgeHandOffset[][2];
extern s16 kLedgeClimbStep[2][6][2];
extern s16 kSlideAccel[];
extern s16 kLadderTopFrames[];
extern s16 kLedgeHangOffsetY[2][32];
extern u8 kTileColumnMasks[][8];
extern s16 gTileAttrBeltSpeed[];
extern u16 gTileAttrFlags[];
extern short kSinTable[];
extern short gMapBackWidth;
extern Byte4 gMapBackCells[];
int PlayerLeaveLadder(Player *o, int a1);
short MapTestPoint(short x, short y);
short MathLength2D();


/* Draws the player: picks the body/hook frames (unk20, unk22), fills both POLY_FT4 and uploads changed cels.
 * - img, the entry that describes the upload, is a whole SprEnt (12 bytes) of which only .rect is used.
 *   The only evidence for that type is the frame: the target has 16 bytes of locals and never touches
 *   the upper 8. With a plain RECT everything else matches but the frame is 0x28 instead of 0x30.
 * - The frame selection is a one-trip block left with break: without loop notes the unk5C load delay,
 *   a nop in the target, gets filled. The exact wording (do {} while (0)) is inferred.
 * - MathAtan2 has no declaration here: its real prototype (short parameters and result) does not
 *   match, so the original probably called it undeclared (inferred).
 * - angle: the whole `((f() + 0x110) >> 5) & 0x1F` is in both arms (cross-jumped), so s has two sets.
 * - u constants are literals and w is signed, otherwise 0xA0 + w is folded with +0xA0 instead of -0x60. */
void PlayerDraw(Player *o) {
    short f;
    short s;
    short k;
    short dx;
    short dy;
    short d;
    short y;
    short x;
    short sx;
    short px;
    short py;
    short w;
    short h;
    SprEnt *e;
    SprEnt img;
    int off;

    if (!(o->unk0 & 0x8000)) {
        return;
    }
    f = o->unk20;
    do {
        if (o->unk5C != 0 || o->unk50 != 0) {
            if (o->unk0 & 0x2000) {
                o->unk78 = 0x20;
            }
            break;
        }
        if ((o->unk62 != 0 && o->unk64 != 0) || (o->unk0 & 0x3000)) {
            if (o->unk0 & 0x2000) {
                o->unk78 = 0x20;
            }
            if (o->unk0 & 0x1000) {
                o->unk78 = 0x21;
            }
            break;
        }
        if (o->unk80 != 0) {
            s = (o->unk80 >> 5) & 0x7F;
            if (s < 4) {
                s = 4;
            }
            if (s > 0x10) {
                s = 0x10;
            }
            o->unk78 = s;
            f = s + 0x3B;
            break;
        }
        if (o->unk6C & 0x8000) {
            if (!(gStageFlags & 1)) {
                s = o->unkA4;
                if (o->unkA4 == 1 && o->unkC0 < 8) {
                    s = 0;
                }
                dx = o->unkA6[s].x - o->unk38;
                dy = o->unkA6[s].y - o->unk3A;
                if (o->unk0 & 1) {
                    dx = 1 - dx;
                }
                if (o->unk76 < 4) {
                    s = ((MathAtan2(dx, dy - 8) + 0x110) >> 5) & 0x1F;
                } else {
                    s = ((MathAtan2(dx, dy) + 0x110) >> 5) & 0x1F;
                }
                if (o->unk78 < 0x20) {
                    d = o->unk78 - s;
                    if (d & 0x10) {
                        d = -d;
                    }
                    if ((d & 0xF) >= 2) {
                        s = (o->unk78 + (((o->unk78 - s) & 0x10) ? 2 : -2)) & 0x1F;
                    }
                }
                o->unk78 = s;
                f = s + 0x3B;
                if ((o->unk7A & 4) && s < 0x20) {
                    o->unk78 = (s - 2) & 0x1F;
                    f = o->unk78 + 0x3B;
                }
            } else {
                s = o->unk78;
                f = s + 0x3B;
            }
            if (!(o->unk0 & 0x3002) && o->unk28 >= 0xF && (o->unk6C & 0xC000) == 0xC000) {
                k = (o->unk68 << 5) + 0x3B;
                o->unk20 = s + k;
            }
        }
    } while (0);
    if (kPlayerBodyCels[o->unk20] < 0) {
        return;
    }
    if (o->unk6A != 0) {
        x = ((o->unk4 >> 8) - gCameraCenterX[0]) * (o->unk6A + 0x3C) / 64 + 0xA0;
        y = ((o->unk8 >> 8) + 16 - gCameraCenterY[0]) * (o->unk6A + 0x3C) / 64 + 0x62;
    } else {
        x = ((o->unk4 >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
        y = ((o->unk8 >> 8) + 16 - gCameraCenterY[0]) * 60 / 64 + 0x62;
    }
    o->unk22 = f;
    e = &((SprEnt *)(gPlayerArmCels + 8))[kPlayerArmCels[f]];
    w = e->rect.w;
    h = e->rect.h;
    k = kPlayerBodyCels[o->unk20];
    o->unkA2 = o->unk3A + 2 + kPlayerArmOffsets[k][1];
    py = e->rect.y + (y + kPlayerArmOffsets[k][1]);
    sx = o->unk38;
    if (o->unk0 & 0x2001) {
        o->unkA0 = sx + kPlayerArmOffsets[k][0];
        px = e->rect.x + (x + kPlayerArmOffsets[k][0]);
        (o->ft4b + gDrawBufferIndex)->x0 = px;
        (o->ft4b + gDrawBufferIndex)->y0 = py;
        (o->ft4b + gDrawBufferIndex)->x1 = px + w;
        (o->ft4b + gDrawBufferIndex)->y1 = py;
        (o->ft4b + gDrawBufferIndex)->x2 = px;
        (o->ft4b + gDrawBufferIndex)->y2 = py + h;
        (o->ft4b + gDrawBufferIndex)->x3 = px + w;
        (o->ft4b + gDrawBufferIndex)->y3 = py + h;
        (o->ft4b + gDrawBufferIndex)->u0 = 0xA0;
        (o->ft4b + gDrawBufferIndex)->v0 = 0;
        (o->ft4b + gDrawBufferIndex)->u1 = 0xA0 + w;
        (o->ft4b + gDrawBufferIndex)->v1 = 0;
        (o->ft4b + gDrawBufferIndex)->u2 = 0xA0;
        (o->ft4b + gDrawBufferIndex)->v2 = h;
        (o->ft4b + gDrawBufferIndex)->u3 = 0xA0 + w;
        (o->ft4b + gDrawBufferIndex)->v3 = h;
    } else {
        o->unkA0 = sx - kPlayerArmOffsets[k][0];
        px = x - kPlayerArmOffsets[k][0] - e->rect.x;
        (o->ft4b + gDrawBufferIndex)->x0 = px;
        (o->ft4b + gDrawBufferIndex)->y0 = py;
        (o->ft4b + gDrawBufferIndex)->x1 = px - w;
        (o->ft4b + gDrawBufferIndex)->y1 = py;
        (o->ft4b + gDrawBufferIndex)->x2 = px;
        (o->ft4b + gDrawBufferIndex)->y2 = py + h;
        (o->ft4b + gDrawBufferIndex)->x3 = px - w;
        (o->ft4b + gDrawBufferIndex)->y3 = py + h;
        (o->ft4b + gDrawBufferIndex)->u0 = 0x9F;
        (o->ft4b + gDrawBufferIndex)->v0 = 0;
        (o->ft4b + gDrawBufferIndex)->u1 = 0x9F + w;
        (o->ft4b + gDrawBufferIndex)->v1 = 0;
        (o->ft4b + gDrawBufferIndex)->u2 = 0x9F;
        (o->ft4b + gDrawBufferIndex)->v2 = h;
        (o->ft4b + gDrawBufferIndex)->u3 = 0x9F + w;
        (o->ft4b + gDrawBufferIndex)->v3 = h;
    }
    if (kPlayerArmCels[o->unk22] >= 0 && o->unk22 != o->unk26) {
        o->unk26 = o->unk22;
        img.rect.x = 0x1D0;
        img.rect.y = 0x100;
        img.rect.w = (e->rect.w + 1) >> 1;
        img.rect.h = e->rect.h;
        off = e->off;
        if (off < 0) {
            off = ((SprEnt *)(gPlayerArmCels + 8))[off & 0xFFFF].off;
        }
        LoadImage(&img.rect, gPlayerArmCels + off);
    }
    e = &((SprEnt *)(gPlayerBodyCels + 8))[kPlayerBodyCels[o->unk20]];
    w = e->rect.w;
    h = e->rect.h;
    if ((o->unk0 & 0x2001) || (o->unk50 != 0 && o->unk52 == 0xFF)) {
        px = x + e->rect.x;
        py = y + e->rect.y;
        (o->ft4a + gDrawBufferIndex)->x0 = px;
        (o->ft4a + gDrawBufferIndex)->y0 = py;
        (o->ft4a + gDrawBufferIndex)->x1 = px + w;
        (o->ft4a + gDrawBufferIndex)->y1 = py;
        (o->ft4a + gDrawBufferIndex)->x2 = px;
        (o->ft4a + gDrawBufferIndex)->y2 = py + h;
        (o->ft4a + gDrawBufferIndex)->x3 = px + w;
        (o->ft4a + gDrawBufferIndex)->y3 = py + h;
        (o->ft4a + gDrawBufferIndex)->u0 = 0x40;
        (o->ft4a + gDrawBufferIndex)->v0 = 0;
        (o->ft4a + gDrawBufferIndex)->u1 = 0x40 + w;
        (o->ft4a + gDrawBufferIndex)->v1 = 0;
        (o->ft4a + gDrawBufferIndex)->u2 = 0x40;
        (o->ft4a + gDrawBufferIndex)->v2 = h;
        (o->ft4a + gDrawBufferIndex)->u3 = 0x40 + w;
        (o->ft4a + gDrawBufferIndex)->v3 = h;
    } else {
        px = x - e->rect.x;
        py = y + e->rect.y;
        (o->ft4a + gDrawBufferIndex)->x0 = px;
        (o->ft4a + gDrawBufferIndex)->y0 = py;
        (o->ft4a + gDrawBufferIndex)->x1 = px - w;
        (o->ft4a + gDrawBufferIndex)->y1 = py;
        (o->ft4a + gDrawBufferIndex)->x2 = px;
        (o->ft4a + gDrawBufferIndex)->y2 = py + h;
        (o->ft4a + gDrawBufferIndex)->x3 = px - w;
        (o->ft4a + gDrawBufferIndex)->y3 = py + h;
        (o->ft4a + gDrawBufferIndex)->u0 = 0x3F;
        (o->ft4a + gDrawBufferIndex)->v0 = 0;
        (o->ft4a + gDrawBufferIndex)->u1 = 0x3F + w;
        (o->ft4a + gDrawBufferIndex)->v1 = 0;
        (o->ft4a + gDrawBufferIndex)->u2 = 0x3F;
        (o->ft4a + gDrawBufferIndex)->v2 = h;
        (o->ft4a + gDrawBufferIndex)->u3 = 0x3F + w;
        (o->ft4a + gDrawBufferIndex)->v3 = h;
    }
    if (o->unk50 != 0 && o->unk52 == 1) {
        o->ft4a[gDrawBufferIndex].y0 = o->ft4a[gDrawBufferIndex].y1 = py + h - o->unk58;
        s = (0x20 - o->unk58) / 4;
        if (!(o->unk0 & 0x2001)) {
            s = -s;
        }
        o->ft4a[gDrawBufferIndex].x0 = o->ft4a[gDrawBufferIndex].x2 = o->ft4a[gDrawBufferIndex].x0 - s;
        o->ft4a[gDrawBufferIndex].x1 = o->ft4a[gDrawBufferIndex].x3 = o->ft4a[gDrawBufferIndex].x1 + s;
    }
    if (o->unk20 != o->unk24) {
        o->unk24 = o->unk20;
        img.rect.x = 0x1A0;
        img.rect.y = 0x100;
        img.rect.w = (e->rect.w + 1) >> 1;
        img.rect.h = e->rect.h;
        off = e->off;
        if (off < 0) {
            off = ((SprEnt *)(gPlayerBodyCels + 8))[off & 0xFFFF].off;
        }
        LoadImage(&img.rect, gPlayerBodyCels + off);
    }
    RopeDraw(o);
    if (o->unk6A == 0) {
        s = 0x21;
    } else {
        s = o->unk6A + 0x20;
    }
    if (kPlayerArmCels[o->unk20] >= 0 && kPlayerArmCels[o->unk22] >= 0) {
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[s], &o->ft4b[gDrawBufferIndex]);
    }
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[s], &o->ft4a[gDrawBufferIndex]);
}

void PlayerLoad(void) {
    RECT r;
    char *p;

    gDoorAngle = -1;
    if (gPlayerGfxFile == NULL) {
        gPlayerGfxFile = FileLoad("\\U3PLY.BIN;1", 0);
    }
    gPlayerBodyCels = (char *)gPlayerGfxFile + gPlayerGfxFile[0];
    gPlayerArmCels = (char *)gPlayerGfxFile + gPlayerGfxFile[1];
    gPlayerHookImage = (char *)gPlayerGfxFile + gPlayerGfxFile[2];
    r = *ClutAlloc(((short *)gPlayerBodyCels)[1]);
    LoadImage(&r, gPlayerBodyCels + ((int *)gPlayerBodyCels)[1]);
    gPlayerClutX = r.x;
    gPlayerClutY = r.y;
    r = *ClutAlloc(0x10);
    LoadImage(&r, gPlayerHookImage + 0x14);
    gHookClutX = r.x;
    gHookClutY = r.y;
    p = gPlayerHookImage + (*(int *)(gPlayerHookImage + 8) / 2 * 2 + 8);
    r.x = 0x1A0;
    r.y = 0x130;
    r.w = *(short *)(p + 8);
    r.h = *(short *)(p + 0xA);
    LoadImage(&r, p + 0xC);
    PlayerInit(&gPlayer);
}

short gDoorPixelX;
short gDoorPixelY;
extern short kSinTable[];
extern short gCameraXByDepth[];
extern short gCameraYByDepth[];
extern POLY_FT4 gDoorLeafPolys[];
extern POLY_FT4 gDoorEdgePolys[];

#define PRJX(x, z) ((x) * ((z) + 0x20) / 64 - (short)(gCameraXByDepth[z] - 0xA0))
#define PRJY(y, z) ((y) * ((z) + 0x20) / 64 - (short)(gCameraYByDepth[z] - 0x70))

void PlayerDrawAll(void) {
    short x2;
    short a;
    short z;
    short x0;
    short x1;
    short y0;
    short y2;
    short c;
    short xb;
    short ya;
    short yb;

    PlayerDraw(&gPlayer);
    if (gDoorAngle < 0) {
        return;
    }
    ((P_TAG *)&gDoorLeafPolys[gDrawBufferIndex])->len = 9;
    gDoorLeafPolys[gDrawBufferIndex].code = 0x2C;
    SetShadeTex(&gDoorLeafPolys[gDrawBufferIndex], 0);
    SetSemiTrans(&gDoorLeafPolys[gDrawBufferIndex], 0);
    gDoorEdgePolys[gDrawBufferIndex].clut = gDoorLeafPolys[gDrawBufferIndex].clut = GetClut(0, 0x1F1);
    gDoorEdgePolys[gDrawBufferIndex].tpage = gDoorLeafPolys[gDrawBufferIndex].tpage = GetTPage(1, 0, 0x240, 0);
    gDoorLeafPolys[gDrawBufferIndex].u0 = 0xE;
    gDoorLeafPolys[gDrawBufferIndex].v0 = 0x81;
    gDoorLeafPolys[gDrawBufferIndex].u1 = 0x29;
    gDoorLeafPolys[gDrawBufferIndex].v1 = 0x81;
    gDoorLeafPolys[gDrawBufferIndex].u2 = 0xE;
    gDoorLeafPolys[gDrawBufferIndex].v2 = 0xA8;
    gDoorLeafPolys[gDrawBufferIndex].u3 = 0x29;
    gDoorLeafPolys[gDrawBufferIndex].v3 = 0xA8;
    a = gDoorAngle;
    x2 = gDoorPixelX + (0x2A - kSinTable[(a + 0x100) & 0x3FF] * 27 / 1024) * 64 / 56;
    z = (kSinTable[a & 0x3FF] >> 7) + 0x18;
    xb = gDoorPixelX + 0x30;
    ya = gDoorPixelY + 1;
    yb = gDoorPixelY + 0x30;
    gDoorLeafPolys[gDrawBufferIndex].x0 = x0 = PRJX(x2, z);
    gDoorLeafPolys[gDrawBufferIndex].y0 = y0 = PRJY(ya, z);
    gDoorLeafPolys[gDrawBufferIndex].x1 = x1 = PRJX(xb, 0x18);
    gDoorLeafPolys[gDrawBufferIndex].y1 = PRJY(ya, 0x18);
    gDoorLeafPolys[gDrawBufferIndex].x2 = PRJX(x2, z);
    gDoorLeafPolys[gDrawBufferIndex].y2 = y2 = PRJY(yb, z);
    gDoorLeafPolys[gDrawBufferIndex].x3 = PRJX(xb, 0x18);
    gDoorLeafPolys[gDrawBufferIndex].y3 = PRJY(yb, 0x18);
    c = (kSinTable[a] * 373 - kSinTable[(a + 0x100) & 0x3FF] * 592) / 1024;
    if (x0 <= x1) {
        c = -c;
    }
    if (c < 0) {
        c = 0;
    }
    c = c / 8 + 0x36;
    gDoorLeafPolys[gDrawBufferIndex].r0 = c;
    gDoorLeafPolys[gDrawBufferIndex].g0 = c;
    gDoorLeafPolys[gDrawBufferIndex].b0 = c;
    ((P_TAG *)&gDoorEdgePolys[gDrawBufferIndex])->len = 9;
    gDoorEdgePolys[gDrawBufferIndex].code = 0x2C;
    SetShadeTex(&gDoorEdgePolys[gDrawBufferIndex], 0);
    SetSemiTrans(&gDoorEdgePolys[gDrawBufferIndex], 0);
    gDoorEdgePolys[gDrawBufferIndex].u0 = 0x2A;
    gDoorEdgePolys[gDrawBufferIndex].v0 = 0x81;
    gDoorEdgePolys[gDrawBufferIndex].u1 = 0x2D;
    gDoorEdgePolys[gDrawBufferIndex].v1 = 0x81;
    gDoorEdgePolys[gDrawBufferIndex].u2 = 0x2A;
    gDoorEdgePolys[gDrawBufferIndex].v2 = 0xA8;
    gDoorEdgePolys[gDrawBufferIndex].u3 = 0x2D;
    gDoorEdgePolys[gDrawBufferIndex].v3 = 0xA8;
    x2 = PRJX((short)(x2 - (kSinTable[a] >> 8)), z);
    gDoorEdgePolys[gDrawBufferIndex].x0 = x0;
    gDoorEdgePolys[gDrawBufferIndex].y0 = y0;
    gDoorEdgePolys[gDrawBufferIndex].x1 = x2;
    gDoorEdgePolys[gDrawBufferIndex].y1 = y0;
    gDoorEdgePolys[gDrawBufferIndex].x2 = x0;
    gDoorEdgePolys[gDrawBufferIndex].y2 = y2;
    gDoorEdgePolys[gDrawBufferIndex].x3 = x2;
    gDoorEdgePolys[gDrawBufferIndex].y3 = y2;
    c = (kSinTable[(a - 0x100) & 0x3FF] * 373 - kSinTable[a] * 592) / 1024;
    if (x0 >= x2) {
        c = -c;
    }
    if (c < 0) {
        c = 0;
    }
    c = c / 8 + 0x36;
    gDoorEdgePolys[gDrawBufferIndex].r0 = c;
    gDoorEdgePolys[gDrawBufferIndex].g0 = c;
    gDoorEdgePolys[gDrawBufferIndex].b0 = c;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[z + 4], &gDoorEdgePolys[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[z + 4], &gDoorLeafPolys[gDrawBufferIndex]);
}
