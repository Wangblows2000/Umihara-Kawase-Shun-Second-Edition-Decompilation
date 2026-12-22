#include "common.h"
typedef struct {
    u32 tag;
    u32 code[2];
} DrMode; /* 0x0C */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short w, h;
} Sprt; /* 0x14 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
} LineF2; /* 0x10 */
typedef struct {
    u16 x, y;
    u16 u, v;
    u16 w, h;
    u16 pad[2];
} SprTab; /* 0x10 */
typedef struct Player {
    /* 0x00 */ short flags;
    /* 0x02 */ short unk2;
    /* 0x04 */ int x;
    /* 0x08 */ int y;
    /* 0x0C */ int vx;
    /* 0x10 */ int vy;
    /* 0x14 */ int unk14;
    /* 0x18 */ short unk18;
    /* 0x1A */ short unk1A;
    /* 0x1C */ short unk1C;
    /* 0x1E */ short unk1E;
    /* 0x20 */ short unk20;
    /* 0x22 */ short unk22;
    /* 0x24 */ short unk24;
    /* 0x26 */ short unk26;
    /* 0x28 */ short unk28;
    /* 0x2A */ short unk2A;
    /* 0x2C */ short unk2C;
    /* 0x2E */ short unk2E;
    /* 0x30 */ short unk30;
    /* 0x32 */ short unk32;
    /* 0x34 */ short unk34;
    /* 0x36 */ short unk36;
    /* 0x38 */ short unk38;
    /* 0x3A */ short unk3A;
    /* 0x3C */ short unk3C;
    /* 0x3E */ short unk3E;
    /* 0x40 */ short unk40;
    /* 0x42 */ short unk42;
    /* 0x44 */ short unk44;
    /* 0x46 */ short unk46;
    /* 0x48 */ short unk48;
    /* 0x4A */ short unk4A;
    /* 0x4C */ short unk4C;
    /* 0x4E */ short unk4E;
    /* 0x50 */ short unk50;
    /* 0x52 */ short unk52;
    /* 0x54 */ short unk54;
    /* 0x56 */ short unk56;
    /* 0x58 */ short unk58;
    /* 0x5A */ short unk5A;
    /* 0x5C */ short unk5C;
    /* 0x5E */ short unk5E;
    /* 0x60 */ short unk60;
    /* 0x62 */ short unk62;
    /* 0x64 */ short unk64;
    /* 0x66 */ short unk66;
    /* 0x68 */ short unk68;
    /* 0x6A */ short unk6A;
    /* 0x6C */ short unk6C;
    /* 0x6E */ short unk6E;
    /* 0x70 */ short unk70;
    /* 0x72 */ short unk72;
    /* 0x74 */ short unk74;
    /* 0x76 */ short unk76;
    /* 0x78 */ short unk78;
    /* 0x7A */ short unk7A;
    /* 0x7C */ short unk7C;
    /* 0x7E */ short unk7E;
    /* 0x80 */ short unk80;
    /* 0x82 */ short unk82;
    /* 0x84 */ short unk84;
    /* 0x86 */ short unk86;
    /* 0x88 */ int unk88;
    /* 0x8C */ int unk8C;
    /* 0x90 */ short unk90;
    /* 0x92 */ short unk92;
    /* 0x94 */ short unk94;
    /* 0x96 */ short unk96;
    /* 0x98 */ short unk98;
    /* 0x9A */ short unk9A;
    /* 0x9C */ short unk9C;
    /* 0x9E */ short unk9E;
    /* 0xA0 */ short unkA0;
    /* 0xA2 */ short unkA2;
    /* 0xA4 */ short unkA4;
    /* 0xA6 */ short unkA6;
    /* 0xA8 */ short unkA8;
    /* 0xAA */ short unkAA;
    /* 0xAC */ short unkAC;
    /* 0xAE */ u8 unkAE;
    /* 0xAF */ u8 unkAF;
    /* 0xB0 */ short unkB0;
    /* 0xB2 */ short unkB2;
    /* 0xB4 */ short unkB4;
    /* 0xB6 */ short unkB6;
    /* 0xB8 */ short unkB8;
    /* 0xBA */ short unkBA;
    /* 0xBC */ short unkBC;
    /* 0xBE */ short unkBE;
    /* 0xC0 */ short unkC0;
    /* 0xC2 */ short unkC2;
    /* 0xC4 */ short unkC4;
    /* 0xC6 */ short unkC6;
    /* 0xC8 */ short unkC8;
    /* 0xCA */ u8 padCA[0x250 - 0xCA];
    /* 0x250 */ LineF2 lines[2][24];
    /* 0x550 */ DrMode dm[2];
    /* 0x568 */ Sprt spr0[2];
    /* 0x590 */ Sprt spr1[2];
} Player;
typedef struct Obj {
    /* 0x00 */ short flags;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ int x;
    /* 0x08 */ int y;
    /* 0x0C */ int vx;
    /* 0x10 */ int vy;
    /* 0x14 */ short w;
    /* 0x16 */ short h;
    /* 0x18 */ short unk18;
    /* 0x1A */ short unk1A;
    /* 0x1C */ short unk1C;
    /* 0x1E */ short unk1E;
    /* 0x20 */ short unk20;
    /* 0x22 */ short unk22;
    /* 0x24 */ short unk24;
    /* 0x26 */ short unk26;
    /* 0x28 */ struct ObjInfo *info;
    /* 0x2C */ short unk2C;
    /* 0x2E */ short unk2E;
    /* 0x30 */ short unk30;
    /* 0x32 */ short unk32;
} Obj;
typedef struct ObjInfo {
    u8 pad[0x34];
    short hx, hy;
} ObjInfo;
typedef struct {
    short x, y;
    short unk4, unk6;
    short flags;
    u8 len;
    u8 unkB;
    short unkC, unkE;
} RopeNode;

typedef struct {
    short x, y;
} SVec2;

typedef struct {
    u8 r, g, b, a;
} Byte4;

extern Player gPlayer;
extern short gPlayerPadHeld[];
extern SVec2 gLureEyeOffsets[];
extern short kSinTable[];
extern short gTileAttrBeltSpeed[];
extern u16 gStageFlags;
extern short gMapBackWidth;
extern short gDoorTiles[];
extern Byte4 gMapBackCells[];
extern Obj gObjects[];

extern u8 kTileRowMasks[][8];
extern u8 kTileShapeAbove[];
extern u8 kTileShapeBelow[];

u8 kProbeTopRowMask[8];
u8 kProbeBottomRowMask[8];
u16 gMapPixelWidth;
short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;
u8 *gMapShapesBuffer;
u8 *gMapAttrsBuffer;
u8 *gMapShapesBelow;
u8 *gMapShapesAbove;
u8 *gMapAttrsBelow;
u8 *gMapAttrsAbove;
short gMapHeight;
short gMapWidth;
short gDoorAngle;
short gDoorPixelX;
short gDoorPixelY;
short gDrawBufferIndex;
extern SprTab kLureHookCells[];
extern SprTab kLureBodyCells[];
void AddPrim(void *ot, void *p);
extern u8 kTileColumnMasks[][8];

int CollideMove16x32(Player *o);
void SoundPlaySe(short id);
void PlayerUpdate(Player *o);
int MathAtan2();
void ObjectPlayStunSound(Obj *o);
int RopeUpdate(Player *o, int a);
void DebugPrintf(char *fmt, ...);
void PlayerUpdateRope(Player *o);
void FatalError(void);
void ObjectSpawnFromMap();
void PegRowAdd(short x, int y, short idx);
void LoopLiftAdd(short x, int y, short idx);
void PistonAdd(short x, int y, short idx);
void LoadLiftAdd(short x, int y, short idx);
short MapCollectRowMasks(short idx, short bx, short h, u8 m0, u8 m1, short n, u8 *out);
#define setXY0(p, _x0, _y0) ((p)->x0 = (_x0), (p)->y0 = (_y0))
#define setWH(p, _w, _h) ((p)->w = (_w), (p)->h = (_h))
#define setUV0(p, _u0, _v0) ((p)->u0 = (_u0), (p)->v0 = (_v0))
extern short gCameraXByDepth[];
extern short gCameraYByDepth[];
extern SVec2 kRodTipOffset[];

#define PRJX(v) (((v) - gCameraXByDepth[0x20]) * 60 / 64 + 0xA0)
#define PRJY(v) (((v) - gCameraYByDepth[0x20]) * 60 / 64 + 0x70)
extern char kRopeErrorText[];

static inline void MapFillBorderColumn(u8 *p, short j, int s, u8 c) {
    p[j] = c;
    p[s + j] = c;
    p[j + s * 2] = c;
    p[j + s * 3] = c;
}

void PlayerPlaceAtStart();

void MapLoadCollision(u8 *buf, short *hdr) {
    int i;
    short j;
    u8 *src1;
    u8 *src2;
    u8 *p;
    int w, h;
    u8 c;

    gMapWidth = hdr[1] * 2;
    gMapHeight = hdr[2] * 2;
    for (i = 0; i < 0x8000; i++) {
        buf[i] = 0;
    }
    if (gMapWidth * (gMapHeight + 8) * 2 > 0x7FFF) {
        FatalError();
    }
    gMapShapesAbove = buf + gMapWidth * 4 - gMapWidth;
    gMapAttrsBuffer = buf + gMapWidth * (gMapHeight + 8);
    gMapAttrsAbove = gMapAttrsBuffer + gMapWidth * 4 - gMapWidth;
    gMapShapesBuffer = buf;
    gMapShapes = buf + gMapWidth * 4;
    gMapAttrs = gMapAttrsBuffer + gMapWidth * 4;
    gMapShapesBelow = gMapShapes + gMapWidth * gMapHeight;
    gMapAttrsBelow = gMapAttrs + gMapWidth * gMapHeight;
    src1 = (u8 *)&hdr[hdr[0] + 1] + hdr[4] * 2;
    src2 = src1 + gMapWidth * gMapHeight;
    for (j = 0; j < gMapWidth * gMapHeight; j++) {
        gMapShapes[j] = *src1++;
        gMapAttrs[j] = *src2++;
    }
    w = gMapWidth;
    h = gMapHeight;
    gMapPixelWidth = w << 3;
    gMapPixelHeight = h << 3;
    gMapShapesAbove = gMapShapes - w;
    gMapAttrsAbove = gMapAttrs - w;
    gMapShapesBelow = gMapShapes + w * h;
    gMapAttrsBelow = gMapAttrs + w * h;
    for (j = 0; j < gMapWidth; j++) {
        MapFillBorderColumn(gMapShapesAbove, j, -gMapWidth, kTileShapeAbove[gMapShapes[j]]);
        MapFillBorderColumn(gMapShapesBelow, j, gMapWidth, kTileShapeBelow[gMapShapesBelow[j - gMapWidth]]);
        MapFillBorderColumn(gMapAttrsAbove, j, -gMapWidth, gMapAttrs[j]);
        MapFillBorderColumn(gMapAttrsBelow, j, gMapWidth, gMapAttrsBelow[j - gMapWidth]);
    }
}

void MapScanAttributes(void) {
    short i;
    short x, y;
    short idx, skip;
    short v;
    u8 a, b;

    for (i = 0; i < 4; i++) {
        gDoorTiles[i] = 0;
    }
    idx = 0;
    skip = 0;
    for (y = 0; y < gMapHeight; y++, idx++) {
        for (x = 0; x < gMapWidth - 1; idx++, x++) {
            if (skip == 0) {
                if (gMapShapes[idx]) {
                    a = 0;
                } else {
                    a = gMapAttrs[idx];
                }
                if (gMapShapes[idx + 1]) {
                    b = 0;
                } else {
                    b = gMapAttrs[idx + 1];
                }
                v = b | (a << 8);
                switch (v & 0xFF00) {
                case 0x200:
                    if (!(v & 0xFC)) {
                        gMapAttrs[idx + 1] = 0;
                        skip = 1;
                        gDoorTiles[v & 3] = x + y * gMapWidth;
                    }
                    if ((v & 0xFE) == 4) {
                        PlayerPlaceAtStart((x << 3) + 8, (y << 3) + 8, v == 0x204);
                        skip = 1;
                        gMapAttrs[idx] = gMapAttrs[idx + 1] = 0;
                    }
                    break;
                case 0x400:
                case 0x500:
                    ObjectSpawnFromMap((x << 3) + 8, (y << 3) + 8, (v & 0xFF00) == 0x400, v & 0xFF);
                    skip = 1;
                    gMapAttrs[idx] = gMapAttrs[idx + 1] = 0;
                    break;
                default:
                    if ((v & 0xFC00) == 0x1C00) {
                        PegRowAdd(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF000) == 0x2000) {
                        LoopLiftAdd(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF000) == 0x3000) {
                        PistonAdd(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF800) == 0x4000 || (v & 0xF800) == 0x4800) {
                        LoadLiftAdd(x, y, (u8)(v >> 8));
                    }
                    break;
                }
            } else {
                skip--;
            }
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kFootSlopeOffset);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kLeftFootSlopeBits);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kRightFootSlopeBits);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingSlopeAtLeft);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingSlopeAtRight);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingLeftSlopeFlag);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingRightSlopeFlag);

/* CollideMove16x32: player vs. map collision. What fixed the allocation:
   - The three probes (floor, ceiling, walls) sit in do{}while(0) macros that set bx/top, clamp top
     and, for floor and ceiling, scan 16 columns: the scan pseudos need one more loop-depth unit of
     refs (c0..c3/s/q before i, b, a), and sched does not move insns over the macro borders.
   - ABS_DIFF and LAND_ON_FLOOR are inferred. Each is used once; the evidence is only that the
     target's allocation needs a loop note around these statements (written out plainly, 32 and 47
     insns differ). The names, the contents and the exact borders of all these macros are inferred.
   - The "2 or 3 by direction" exit is written out at all five places (BUMP); jump2 merges the copies
     after allocation, but flow counted their refs of dir and res.
   - a and b hold first the column/base of a scan and then its extremum: with separate variables
     the allocation changes (56 insns differ).
   - r is computed first and d set inside the if; otherwise thread_jumps joins the two d tests.
   - flags is signed: ~0xC0 is then no andi constant until combine sees the 3-insn group, which gives
     the operand order (flags, m50). buf has 24 entries because the frame reserves 0x30 bytes. */
extern short kTileSolidBottom[][8];
extern short kTileSolidTop[][8];
extern short kFootSlopeOffset[][16];
extern u16 kLeftFootSlopeBits[];
extern u16 kRightFootSlopeBits[];
extern short kCeilingSlopeAtLeft[];
extern short kCeilingSlopeAtRight[];
extern u16 kCeilingLeftSlopeFlag[];
extern u16 kCeilingRightSlopeFlag[];
u8 kFootMaskLeft[8];
u8 kFootMaskRight[8];

#define TILE(x, y) gMapShapes[((y) >> 3) * gMapWidth + ((x) >> 3)]

#define BUMP \
    if (dir >= 0) { \
        res = 2; \
    } else { \
        res = 3; \
    } \
    goto sw;

#define SCAN_FLOOR() \
    do { \
        lift = 0; \
        sny = ny; \
        bx = (nx >> 8) - 8; \
        top = (ny >> 8) - 0x10; \
        y0 = py0; \
        if (top < -0x20) { \
            y0 = top = -0x20; \
        } \
        if (top >= gMapPixelHeight) { \
            y0 = top = gMapPixelHeight; \
        } \
        p = gMapShapes + (top >> 3) * gMapWidth + (bx >> 3); \
        q = buf; \
        a = bx & 7; \
        b = top & 0xFFF8; \
        c2 = &kTileSolidBottom[p[gMapWidth * 2]][a]; \
        c1 = &kTileSolidBottom[p[gMapWidth]][a]; \
        c0 = &kTileSolidBottom[p[0]][a]; \
        s = p + 1; \
        for (i = 16; i != 0; i--) { \
            *q = *c0 + b; \
            if (*c1) { \
                *q = *c1 + b + 8; \
                if (*c2) { \
                    *q = *c2 + b + 0x10; \
                } \
            } \
            q++; \
            c0++; \
            c1++; \
            c2++; \
            if ((++a & 7) == 0) { \
                c0 = kTileSolidBottom[s[0]]; \
                c2 = kTileSolidBottom[s[gMapWidth * 2]]; \
                c1 = kTileSolidBottom[s[gMapWidth]]; \
                s++; \
            } \
        } \
        a = top; \
        q = buf; \
        for (i = 16; i != 0; i--) { \
            if (a < *q) { \
                a = *q; \
            } \
            q++; \
        } \
    } while (0)

#define ABS_DIFF(d, x, y) \
    do { \
        (d) = (x) - (y); \
        if ((d) < 0) { \
            (d) = -(d); \
        } \
    } while (0)

#define LAND_ON_FLOOR() \
    do { \
        flags |= 0x4000; \
        ny = (a << 8) + 0x1000; \
        m50 = kCeilingLeftSlopeFlag[TILE(bx, buf[0])] | kCeilingRightSlopeFlag[TILE(bx + 15, buf[15])]; \
    } while (0)

#define SCAN_CEILING() \
    do { \
        bx = (nx >> 8) - 8; \
        top = (ny >> 8) + 0xF; \
        y0 = py0; \
        if (top < 0) { \
            y0 = top = 0; \
        } \
        if (top >= gMapPixelHeight + 0x1F) { \
            y0 = top = gMapPixelHeight + 0x1F; \
        } \
        p = gMapShapes + (top >> 3) * gMapWidth + (bx >> 3); \
        q = buf; \
        a = bx & 7; \
        b = top & 0xFFF8; \
        c3 = &kTileSolidTop[*(p - gMapWidth * 3)][a]; \
        c2 = &kTileSolidTop[*(p - gMapWidth * 2)][a]; \
        c1 = &kTileSolidTop[*(p - gMapWidth)][a]; \
        c0 = &kTileSolidTop[p[0]][a]; \
        s = p + 1; \
        for (i = 16; i != 0; i--) { \
            *q = *c0 + b; \
            if (*c1 < 8) { \
                *q = *c1 + b - 8; \
                if (*c2 < 8) { \
                    *q = *c2 + b - 0x10; \
                    if (*c3 < 8) { \
                        *q = *c3 + b - 0x18; \
                    } \
                } \
            } \
            q++; \
            c0++; \
            c1++; \
            c2++; \
            c3++; \
            if ((++a & 7) == 0) { \
                c0 = kTileSolidTop[s[0]]; \
                c3 = kTileSolidTop[*(s - gMapWidth * 3)]; \
                c2 = kTileSolidTop[*(s - gMapWidth * 2)]; \
                c1 = kTileSolidTop[*(s - gMapWidth)]; \
                s++; \
            } \
        } \
        m48 = kLeftFootSlopeBits[TILE(bx, buf[0])] | kRightFootSlopeBits[TILE(bx + 15, buf[15])]; \
        mask = m48 | kLeftFootSlopeBits[TILE(bx + 7, buf[7])] | kRightFootSlopeBits[TILE(bx + 8, buf[8])]; \
        a = top + 1; \
        q = buf; \
        b = top; \
        c0 = kFootSlopeOffset[mask]; \
        for (i = 16; i != 0; i--) { \
            if (*q + *c0 < a) { \
                a = *q + *c0; \
            } \
            if (*q < b) { \
                b = *q; \
            } \
            q++; \
            c0++; \
        } \
        lift = b - a; \
    } while (0)

#define SCAN_HEADROOM() \
    do { \
        y0 = a - 0x20; \
        p = gMapShapes + (y0 >> 3) * gMapWidth + (bx >> 3); \
        col = bx & 7; \
        k = y0 & 0xFFF8; \
        b = y0; \
        c2 = &kTileSolidBottom[p[gMapWidth * 2]][col]; \
        c1 = &kTileSolidBottom[p[gMapWidth]][col]; \
        c0 = &kTileSolidBottom[p[0]][col]; \
        s = p + 1; \
        for (n = 16; n != 0; n--) { \
            v = *c0 + k; \
            if (*c1) { \
                v = *c1 + k + 8; \
                if (*c2) { \
                    v = *c2 + k + 0x10; \
                } \
            } \
            c0++; \
            c1++; \
            c2++; \
            if ((++col & 7) == 0) { \
                c2 = kTileSolidBottom[s[gMapWidth * 2]]; \
                c1 = kTileSolidBottom[s[gMapWidth]]; \
                c0 = kTileSolidBottom[s[0]]; \
                s++; \
            } \
            if (v > b) { \
                b = v; \
            } \
        } \
        if (b > y0) { \
            BUMP \
        } \
    } while (0)

#define SET_WALL_PROBE() \
    do { \
        bx = (nx >> 8) - 8; \
        top = (ny >> 8) - 8; \
        if (top < -0x18) { \
            top = -0x18; \
        } \
        if (top >= gMapPixelHeight + 8) { \
            top = gMapPixelHeight + 8; \
        } \
    } while (0)
