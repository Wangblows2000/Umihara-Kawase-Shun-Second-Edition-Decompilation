#include "common.h"

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short gDisplayBufferIndex;           /* current display buffer index */
short gFlipEnabled;           /* display enable flag */
unsigned int gPadRaw;    /* pad state */
short gDrawBufferIndex;           /* current OT index */
short gGameRunning;
short gFrameCpuTime;
short gFrameTotalTime;
u16 gPlayerInputHeld;
short gDoorAngle;
/* NOTE: gStageFlags/gPadHeld are %gp_rel in StageLoop/GameOverRun but
 * absolute in PlayerUpdateDoor.. => this TU is probably two source files
 * (split somewhere between StageDrawFrozenFrame and PlayerUpdateDoor). */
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

/* PsyQ libgpu primitives */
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

/* Player object (instance: gPlayer) */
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

/* sprite sheet entry (after an 8-byte header); rect.x/y are signed draw offsets */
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

/* VSync callback: flip display/draw buffers, kick OT, sample pad */

void PlayerUpdateDoor(Player *o) {
    short t = o->unk5C;

    if (t == 0x20) {
        SoundPlaySe(0xE);
    }
    if (t == 0xB0) {
        SoundPlaySe(0xF);
    }
    if (o->unk5C == 0xC0) {
        o->unk20 = 0xEE;
        gStageFlags = (gStageFlags & 0x7FFF) | 0x4000;
        return;
    }
    t = o->unk5C >> 3;
    if (t >= 0x13) {
        t = 0x12;
    }
    gDoorAngle = kDoorAnglePhases[t];
    switch (gDoorAngle) {
    case -1:
        gDoorAngle = (o->unk5C - 0x28) * 0xF0 / 32;
        break;
    case -2:
        gDoorAngle = 0xF0 - (o->unk5C - 0x80) * 0xF0 / 64;
        if (gDoorAngle < 0) {
            gDoorAngle = 0;
        }
        break;
    }
    if (t >= 3) {
        o->unk0 |= 1;
    }
    o->unk20 = t + 0xDB;
    o->unk6A = kDoorPlayerDepth[t];
    o->unk5C++;
}

void PlayerUpdateDeath(Player *o) {
    int y = o->unk8;
    short x;
    short yy;
    short i;
    short j;
    int r;
    int k;

    switch (o->unk52) {
    default:
        if (--o->unk50 == 0) {
            goto dead;
        }
        if (o->unk0 & 2) {
            o->unkC = 0;
        }
        o->unk10 += 0x48;
        if (o->unk10 > 0x600) {
            o->unk10 = 0x600;
        }
        r = CollideMove16x32(o);
        if (!(r & 1)) {
            if (r & 0x8000) {
                o->unk10 = 0x100;
                o->unk0 |= 2;
            } else {
                o->unk0 &= ~2;
            }
            if (r & 0x4000) {
                o->unk10 = 0;
            }
            if (r & 0x3000) {
                o->unkC = 0;
            }
            if ((o->unk8 >> 8) >= gMapPixelHeight + 0xE0) {
                o->unk8 = (gMapPixelHeight + 0xE0) << 8;
            }
            ObjectSplashAtWater(o, y, 2);
        }
        o->unk38 = (o->unk4 >> 8) - (o->unk0 & 1);
        o->unk3A = o->unk8 >> 8;
        k = 0;
        if (!(o->unk0 & 2)) {
            k = 1;
        }
        o->unk54 -= kDeathFrameSpeed[k][o->unk56];
        if (o->unk54 < 0) {
            o->unk54 = 0x80;
            o->unk56++;
        }
        o->unk20 = kDeathBodyFrames[k][o->unk56];
        break;
    case 1:
        if (--o->unk50 == 0) {
        dead:
            o->unk52 = 0xFF;
            o->unk50 = 0x78;
            o->unk5A = 3;
            o->unk10 = -0x280;
            gStageFlags &= 0x7FFF;
            ObjectSpawnInPuff(o->unk4, o->unk8, 0);
            break;
        }
        x = o->unk4 >> 8;
        yy = o->unk8 >> 8;
        for (i = 0; i < 0x10; i++) {
            if (MapIsRowBlocked16(x, yy - i)) {
                break;
            }
        }
        for (j = 0; j < 0x10; j++) {
            if (MapIsRowBlocked16(x, yy + j)) {
                break;
            }
        }
        if (j > 0) {
            o->unk8 = (o->unk8 & ~0xFF) + ((j - 0x10) << 8);
        } else if (i > 0) {
            o->unk8 = (o->unk8 & ~0xFF) + ((-0x10 - i) << 8);
        }
        if (o->unk58 > i + j) {
            o->unk58 = i + j;
        }
        if (o->unk58 < 8) {
            o->unk50 = 1;
        }
        o->unk20 = 0xF5;
        break;
    case 2:
        gStageFlags &= 0x7FFF;
        break;
    case 0xFF:
        if (--o->unk50 == 0) {
            o->unk50 = 1;
            o->unk0 &= 0x7FFF;
            break;
        }
        if (o->unk5A & 1) {
            o->unk10 += 0x20;
            if (o->unk10 >= 0xC0) {
                o->unk5A &= ~3;
            }
        } else {
            o->unk10 -= 8;
            if (o->unk10 < 0) {
                o->unk5A |= 1;
                o->unk0 ^= 1;
            }
        }
        if (o->unk0 & 1) {
            o->unkC = o->unk10 + 0x80;
        } else {
            o->unkC = -0x80 - o->unk10;
        }
        o->unk4 += o->unkC;
        o->unk8 += o->unk10;
        if (o->unk5A & 1) {
            i = 0;
        } else if (o->unk10 < 0x60) {
            i = 2;
        } else {
            i = 1;
        }
        if (!(o->unk0 & 1)) {
            i = 2 - i;
        }
        o->unk20 = i + 0xFD;
        break;
    }
}

/* Player update: stick/buttons, ledge climb (0x1000), wall climb (0x2000), walk/jump, line pull, collision.
 * What mattered for the match:
 *  - gMapWidth is short (as defined in code_80018224.c). As u16 the climb loop loads it twice.
 *  - a few locals are reused for unrelated values, loop counters included. The target keeps all uses of
 *    each in one register: s4 (tile, dir, counters, stick, angle, collision flags) in $s4, s5 (retry
 *    counter, old unk30, speed step, angle, wall side) in $s5, t0 (map index, counter, tile) in $t0,
 *    y (wall-climb step, ledge-grab row) in $s1. The sharing is inferred from that.
 *  - the state blocks are left with break (do {} while (0)): the loop depth sets the ref weights that
 *    give o/s3/s4 = $s2/$s3/$s4, and jump.c moves the unk62 exit to the block's end. The exact wording
 *    of these blocks is inferred, most of all the inner one around the wall-climb step, for which the
 *    register weights are the only evidence.
 *  - statement order in the arm that starts the unk5C sequence (unk38, unk3A, unk6C, then the pointer
 *    into the map cells gMapBackCells).
 *  - MathLength2D is declared without parameter types: with its real short parameters the call
 *    does not match. */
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

void PlayerUpdate(Player *o) {
    PlayerHead saved;
    int pad;
    int b;
    u16 old;
    int fy;
    short k;
    short y;
    int s0;
    int s3;
    short s4;
    short s5;
    short t0;
    short t1;
    short a3;
    int a2;
    int a1;
    int v;
    u16 fl;
    u8 t2;

    pad = gPadHeld;
    b = (pad >> 12) & 0xF;
    if (pad & 0x80) {
        b |= 0x20;
    }
    s0 = b;
    if (pad & 0x40) {
        s0 |= 0x10;
    }
    if (pad & 0xF) {
        if (pad & 8) {
            s0 |= 0x300;
        }
        if (pad & 2) {
            s0 |= 0x600;
        }
        if (pad & 4) {
            s0 |= 0x900;
        }
        if (pad & 1) {
            s0 |= 0xC00;
        }
    }
    old = o->unk1C;
    fy = o->unk8;
    gPlayerInputHeld = o->unk1C = s0;
    o->unk68 = 0;
    o->unk6A = 0;
    gPlayerInputPressed = o->unk1E = s0 & ~old;
    o->unk44 = o->unkC;
    o->unk48 = o->unk10;
    if (!(o->unk0 & 0x8000)) {
        return;
    }
    k = 0;
    if (o->unk5C) {
        PlayerUpdateDoor(o);
        return;
    }
    if (o->unk50) {
        PlayerUpdateDeath(o);
        return;
    }
    if (o->unk62) {
        if (o->unk64) {
            o->unk60 = 0x3C;
        }
        gPlayerInputPressed = 0;
        gPlayerInputHeld = 0;
        if (--o->unk62 == 0) {
            if (o->unk64) {
                o->unk64 = 0;
                o->unk62 = 0x3C;
            } else {
                SoundPlaySe(0xD);
                o->unk2A = 8;
            }
        }
    }
    if (o->unk60) {
        o->unk60--;
    }
    if (o->unk0 & 0x1000) {
        do {
            u16 *tbl;
            short x;
            short ty;
            short ny;
            short y6;

            if (o->unk62) {
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk0 &= ~2;
            s4 = o->unk30 >> 3;
            if (o->unk0 & 1) {
                s4 += 6;
            }
            s5 = 3;
            tbl = gTileAttrMoveY;
            x = kLedgeHandOffset[s4][0] + (o->unk4 >> 8);
            ty = y6 = kLedgeHandOffset[s4][1] + (o->unk8 >> 8);
            do {
                s4 = MapTestPoint(x, ty);
                if (s4 == 0) {
                    break;
                }
                ty += tbl[s4 & 0xFF];
            } while (--s5);
            if (s5 == 0) {
                o->unk0 &= ~0x1000;
                break;
            }
            s5 = 3;
            do {
                ny = ty + 1;
                s4 = MapTestPoint(x, ny);
                if (s4) {
                    break;
                }
                ty = ny;
            } while (--s5);
            if (s5 == 0) {
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk1A = s4 & 0xFF;
            s0 = o->unk4;
            s3 = o->unk8;
            o->unkC = 0;
            o->unk10 = (ty - y6) << 8;
            if (CollideMove16x32(o) & 1) {
                goto dead;
            }
            if (s0 + o->unkC != o->unk4 || s3 + o->unk10 != o->unk8) {
                o->unk4 = s0;
                o->unk8 = s3;
                o->unk10 = 0;
                o->unkC = 0;
                if (CollideMove16x32(o) & 1) {
                    goto dead;
                }
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk10 = 0;
            o->unkC = 0;
            s4 = gPlayerInputHeld & 1;
            if (gPlayerInputHeld & 4) {
                s4 = -1;
            }
            if (gPlayerInputHeld & 8) {
                s4 = (o->unk0 & 1) ? 1 : -1;
            }
            if (gPlayerInputHeld & 2) {
                s4 = (o->unk0 & 1) ? -1 : 1;
            }
            s5 = o->unk30;
            o->unk30 += s4;
            if ((o->unk30 & 7) >= 5) {
                if (s4 >= 0) {
                    o->unk30 = (o->unk30 & ~7) + 8;
                } else {
                    o->unk30 = (o->unk30 & ~7) + 4;
                }
            }
            if ((o->unk30 ^ s5) & 0xFFF8) {
                if ((u16)o->unk30 >= 0x30) {
                    o->unk0 &= ~0x1000;
                    break;
                }
                s4 = (u16)s4 >> 15;
                s5 = o->unk30 >> 3;
                if (o->unk0 & 1) {
                    o->unkC = -kLedgeClimbStep[s4][s5][0];
                } else {
                    o->unkC = kLedgeClimbStep[s4][s5][0];
                }
                o->unk10 = kLedgeClimbStep[s4][s5][1];
            }
            s0 = o->unk4;
            s3 = o->unk8;
            if (CollideMove16x32(o) & 1) {
                goto dead;
            }
            if (s0 + o->unkC != o->unk4 || s3 + o->unk10 != o->unk8) {
                o->unk4 = s0;
                o->unk8 = s3;
                o->unk10 = 0;
                o->unkC = 0;
                if (CollideMove16x32(o) & 1) {
                    goto dead;
                }
                o->unk0 &= ~0x1000;
                break;
            }
            o->unk10 = 0;
            o->unkC = 0;
            o->unk20 = (o->unk30 >> 3) + 0x15;
        } while (0);
        if (!(o->unk0 & 0x1000)) {
            o->unk0 &= 0xE8F9;
            o->unk2E = 0;
            if (o->unk30 >= 0) {
                o->unk0 |= 2;
            }
            o->unk28 = o->unk2A = o->unk30 = 8;
        }
        goto tail;
    }
    if (o->unk30) {
        o->unk30--;
    }
    if (!(o->unk0 & 0x2000)) {
        do {
            if ((gPlayerInputHeld & 5) && (o->unk6C & 0xE000) <= 0x9FFF && o->unk80 == 0) {
                if (gPlayerInputHeld & 1) {
                    t1 = o->unk3A;
                } else {
                    t1 = o->unk3A + 8;
                }
                if (t1 >= 0 && t1 < gMapPixelHeight) {
                    a3 = o->unk38;
                    t0 = gMapWidth * (t1 >> 3) + (a3 >> 3);
                    if (gMapShapes[t0] != 0 || !(gMapAttrs[t0] - 1U < 2)) {
                        t0--;
                        a3 -= 8;
                        if (gMapShapes[t0] != 0 || !(gMapAttrs[t0] - 1U < 2)) {
                            break;
                        }
                    }
                    t2 = gMapAttrs[t0];
                    if (t2 == 2 && (!(gPlayerInputHeld & 1) || !(o->unk0 & 2))) {
                        break;
                    }
                    a3 = (a3 & ~7) + 8;
                    s0 = (a3 << 8) - (o->unk4 - o->unkC);
                    fl = o->unk0;
                    k |= 0x8000;
                    if (fl & 2) {
                        if (o->unk38 < a3) {
                            o->unk0 = fl & ~1;
                            o->unkC = 0x100;
                        } else {
                            o->unk0 = fl | 1;
                            o->unkC = -0x100;
                        }
                    }
                    s3 = (a3 << 8) - (o->unk4 + o->unkC);
                    if ((s3 < -0x100 || s3 > 0x100) && (s0 ^ s3) >= 0) {
                        break;
                    }
                    o->unk0 = fl;
                    o->unk4 = a3 << 8;
                    o->unk10 = 0;
                    o->unkC = 0;
                    if (t2 == 1) {
                        o->unk8 |= 0xFF;
                        o->unk0 = (o->unk0 & 0xC001) | 0x2000;
                        s4 = 0;
                        while (gMapShapes[t0] != 0 || gMapAttrs[t0] == 2) {
                            t0 -= gMapWidth;
                            if (t0 < 0) {
                                break;
                            }
                            s4++;
                        }
                        if (s4 & 1) {
                            o->unk0 |= 0x20;
                        }
                    } else {
                        Byte4 *p;
                        short px;
                        short py;

                        o->unk8 = t1 << 8;
                        o->unk1A = 0;
                        o->unk5C = 1;
                        o->unk4 += 0x400;
                        for (s4 = 3; s4 > 0; s4--) {
                            if (gDoorTiles[s4] == t0) {
                                break;
                            }
                        }
                        px = a3 - 0x18;
                        py = t1 - 0x20;
                        gDoorPixelX = px;
                        gDoorPixelY = py;
                        o->unk5E = s4;
                        gDoorAngle = 0;
                        gStageFlags |= 0x400;
                        o->unk38 = (o->unk4 >> 8) - (o->unk0 & 1);
                        o->unk3A = o->unk8 >> 8;
                        o->unk6C |= 0x180;
                        p = &gMapBackCells[(px >> 4) + 2 + ((py >> 4) + 1) * gMapBackWidth];
                        p[0].a += 0x2A;
                        p[1].a += 0x2A;
                        p[2].a += 0x2A;
                        p += gMapBackWidth;
                        p[0].a += 0x2A;
                        p[1].a += 0x2A;
                        p[2].a += 0x2A;
                        p += gMapBackWidth;
                        p[0].a += 0x2A;
                        p[1].a += 0x2A;
                        p[2].a += 0x2A;
                        PlayerUpdateDoor(o);
                        return;
                    }
                }
            }
        } while (0);
    }
    if (o->unk0 & 0x2000) {
        if (o->unk62 == 0) {
            do {
                short yy;

                s4 = gPlayerInputHeld & 0xF;
                o->unkC = 0;
                if (s4 == 8 || s4 == 2) {
                    if (!(o->unk0 & 0x10)) {
                        break;
                    }
                    s4 = 1;
                }
                do {
                    y = (s4 << 6) & 0x100;
                    s0 = 0x800;
                    if (s4 & 1) {
                        y = -0x100;
                        s0 = -0x100;
                    }
                    if (y == 0) {
                        break;
                    }
                    if ((o->unk6C & 0x8000) &&
                        MapTestPoint((o->unk4 >> 8) - (o->unk0 & 1), (o->unk8 + y) >> 8)) {
                        y = 0;
                    }
                    o->unk8 += y;
                } while (0);
                yy = (o->unk8 + s0) >> 8;
                if ((u16)yy < (u16)gMapPixelHeight) {
                    t0 = (o->unk4 >> 11) + gMapWidth * (yy >> 3) - 1;
                    if (gMapShapes[t0] != 0 || gMapAttrs[t0] == 1) {
                        goto L153FC;
                    }
                }
            } while (0);
        }
        PlayerLeaveLadder(o, fy);
    L153FC:
        if (o->unk0 & 0x2000) {
            s5 = ((o->unk8 >> 8) + 0x10) >> 3;
            o->unk0 &= ~0x10;
            s4 = (o->unk4 >> 11) + s5 * gMapWidth - 1;
            o->unk20 = ((o->unk8 >> 8) % 20) * 8 / 20 + 0x1B;
            for (t0 = 2; t0 > 0; t0--) {
                if ((gMapShapes[s4] | gMapShapes[s4 + 1]) &&
                    !(gMapShapes[s4 - gMapWidth] | gMapShapes[s4 - gMapWidth + 1])) {
                    break;
                }
                s4 -= gMapWidth;
            }
            if (t0) {
                short d;

                d = (s5 + t0 - 2) * 8 - (o->unk8 >> 8);
                if ((u16)d < 0x10) {
                    o->unk20 = kLadderTopFrames[d];
                    o->unk0 |= 0x10;
                }
            }
        }
        if ((o->unk8 >> 8) >= gMapPixelHeight + 0xE0) {
            do {
                if (!(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                    break;
                }
                o->unk50 = 0x3C;
                o->unk54 = 2;
                o->unk20 = 0xEF;
                o->unk62 = 0;
                o->unk52 = 0;
                o->unk6C |= 0x80;
                gStageFlags |= 0x400;
            } while (0);
        }
        goto tail;
    }
    if (o->unk0 & 2) {
        s4 = o->unk0 & 0xA00;
        if (s4) {
            s5 = (o->unk66 >> 2) + 8;
            if (s4 == 0x200 && o->unkC < 0x140) {
                o->unkC += s5;
            }
            if (s4 == 0x800 && o->unkC >= -0x13F) {
                o->unkC -= s5;
            }
            o->unk10 += 9;
            if (o->unk10 > 0x600) {
                o->unk10 = 0x600;
            }
        } else {
            o->unk10 += 0x48;
            if (o->unk10 > 0x600) {
                o->unk10 = 0x600;
            }
        }
        if ((gPlayerInputHeld & 0xF) == 4) {
            if (o->unk2A < 4) {
                o->unk2A++;
            }
        } else if (o->unk2A) {
            o->unk2A--;
        }
        a2 = 0x46;
        a1 = gTileAttrBeltSpeed[o->unk1A];
        s0 = 0x24;
        if (gTileAttrFlags[o->unk1A] & 1) {
            if (o->unk0 & 0xF00) {
                s3 = o->unkC + kSlideAccel[(o->unk0 & 0xF00) >> 8];
                if (s3 >= -0x400 && s3 <= 0x400) {
                    o->unkC = s3;
                }
            }
            s0 = 4;
            a2 = 0x10;
        } else if (o->unk0 & 0xA00) {
            s0 = 0xC;
            a2 = 0x10;
        }
        if (o->unk2A) {
            s0 <<= 1;
        } else if (o->unk80) {
            s0 += s0 >> 1;
        }
        o->unkC -= a1;
        if (o->unkC > 0) {
            o->unkC -= s0;
            if (o->unkC < 0) {
                o->unkC = 0;
            }
        } else {
            o->unkC += s0;
            if (o->unkC > 0) {
                o->unkC = 0;
            }
        }
        a3 = o->unkC * 3 / 16;
        if (a3 < 0) {
            a3 = -a3;
        }
        if (gPlayerInputHeld & 5) {
            if (o->unk2E) {
                a2 = 0;
            }
        } else if (!(gPlayerInputHeld & 0xA)) {
            o->unk2E = 8;
        } else if (o->unk2E) {
            o->unk2E--;
        }
        if (!(k & 0x8000)) {
            if ((gPlayerInputHeld & 8) && a2) {
                a3 = 0x40;
                if (o->unkC >= -0x1DF) {
                    int dir;

                    dir = o->unk0 & 0xA00;
                    if (dir) {
                        if (dir == 0x200) {
                            o->unk10 -= a2;
                        }
                        if (dir == 0x800) {
                            o->unk10 += a2;
                        }
                        o->unkC -= a2;
                        if (o->unkC < -0x1E0) {
                            o->unkC = -0x1E0;
                        }
                        if (++o->unk66 < 0x80) {
                            o->unk66 = 0x80;
                        }
                    } else {
                        o->unkC -= a2;
                        if (o->unkC < -0x1E0) {
                            o->unkC = -0x1E0;
                        }
                    }
                }
                if (!(o->unk0 & 1) && !o->unk80) {
                    if (o->unk78 < 0x20) {
                        o->unk78 = (0x10 - o->unk78) & 0x1F;
                    }
                    o->unk0 |= 1;
                }
            }
            if ((gPlayerInputHeld & 2) && a2) {
                a3 = 0x40;
                if (o->unkC < 0x1E0) {
                    int dir;

                    dir = o->unk0 & 0xA00;
                    if (dir) {
                        if (dir == 0x200) {
                            o->unk10 += a2;
                        }
                        if (dir == 0x800) {
                            o->unk10 -= a2;
                        }
                        o->unkC += a2;
                        if (o->unkC > 0x1E0) {
                            o->unkC = 0x1E0;
                        }
                        if (++o->unk66 < 0x80) {
                            o->unk66 = 0x80;
                        }
                    } else {
                        o->unkC += a2;
                        if (o->unkC > 0x1E0) {
                            o->unkC = 0x1E0;
                        }
                    }
                }
                if ((o->unk0 & 1) && !o->unk80) {
                    if (o->unk78 < 0x20) {
                        o->unk78 = (0x10 - o->unk78) & 0x1F;
                    }
                    o->unk0 &= ~1;
                }
            }
        }
        if (gPlayerInputHeld & 0xA) {
            o->unk66 -= 8;
            if (o->unk66 < 0) {
                o->unk66 = 0;
            }
        }
        if (o->unk62 && o->unk64) {
            if (o->unk62 & 7) {
                o->unkC = (o->unk0 & 1) ? -0x40 : 0x40;
            } else {
                o->unkC = (o->unk0 & 1) ? -0x200 : 0x200;
            }
        }
        s3 = o->unkC;
        o->unk34 = o->unkC = s3 + a1;
        if (o->unk34 < 0) {
            o->unk34 = -o->unk34;
        }
        if (o->unk34 < 0x80) {
            o->unk34 = 0x80;
        }
        if (o->unk34 > 0x1E0) {
            o->unk34 = 0x1E0;
        }
        if (s3 == 0 && (a2 == 0 || !(gPlayerInputHeld & 0xA))) {
            o->unk0 &= ~4;
            if (o->unk76 & 0x1F) {
                if (o->unk0 & 1) {
                    s4 = 5 - o->unk6C;
                } else {
                    s4 = o->unk6C + 1;
                }
                if (s4 & 4) {
                    o->unk20 = (o->unk76 >> 2) + 0x33;
                } else {
                    o->unk20 = (o->unk76 >> 2) + 0x2B;
                }
            } else {
                o->unk20 = 8;
            }
        } else {
            o->unk0 |= 4;
            o->unk28 = (o->unk28 + a3) & 0x7FF;
            o->unk20 = o->unk28 >> 8;
        }
        if (o->unk2A) {
            if (o->unk2A < 4) {
                o->unk20 = 0x13;
            } else {
                o->unk20 = 0x14;
            }
        }
        if (gPlayerInputPressed & 0x10) {
            a2 = o->unk10;
            o->unk4E = 0;
            o->unk10 = -0x400;
            v = o->unk0 & 0xA00;
            if (v) {
                if (v == 0x200) {
                    s0 = (o->unkC + a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2 + 0x1CA;
                    o->unk10 = s0 - 0x394;
                }
                if (v == 0x800) {
                    s0 = (o->unkC - a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2 - 0x1CA;
                    o->unk10 = -s0 - 0x394;
                }
            }
            if (gTileAttrFlags[o->unk1A] & 1) {
                s4 = o->unk0 & 0x500;
                if (s4) {
                    if (s4 == 0x100) {
                        if (o->unkC >= -0x200 && o->unkC <= 0x200) {
                            o->unkC = (o->unkC * 4 + a2 * 2) / 5 + 0xC0;
                        }
                    }
                    if (s4 == 0x400) {
                        if (o->unkC >= -0x200 && o->unkC <= 0x200) {
                            o->unkC = (o->unkC * 4 - a2 * 2) / 5 - 0xC0;
                        }
                    }
                }
            }
            o->unk28 = 0;
            if ((k & 0x8000) && !(gPlayerInputHeld & 0xA)) {
                o->unkC = 0;
            }
        }
    } else {
        o->unk10 += 0x48;
        if (o->unk10 > 0x600) {
            o->unk10 = 0x600;
        }
        if (o->unk28 < 0xF) {
            if (++o->unk28 == 0xF) {
                o->unk34 = 0x1E0;
            }
        }
        if (o->unkC > 0) {
            o->unkC--;
        }
        if (o->unkC < 0) {
            o->unkC++;
        }
        if (gPlayerInputHeld & 8) {
            if (-o->unk34 < o->unkC) {
                o->unkC -= 0x10;
                if (o->unkC < -o->unk34) {
                    o->unkC = -o->unk34;
                }
            }
        }
        if (gPlayerInputHeld & 2) {
            if (o->unkC < o->unk34) {
                o->unkC += 0x10;
                if (o->unk34 < o->unkC) {
                    o->unkC = o->unk34;
                }
            }
        }
        o->unk20 = (o->unk28 >> 2) + 0xB;
        if (o->unk28 >= 0xF && MathLength2D(o->unkC, o->unk10) >= 0x240) {
            int i;

            if (o->unk0 & 1) {
                s4 = MathAtan2(o->unkC, o->unk10);
            } else {
                s4 = MathAtan2(-o->unkC, o->unk10);
            }
            i = ((s4 + 0x280) & 0x300) >> 8;
            o->unk68 = i + 1;
            o->unk20 = i + 0xF;
        }
    }
    if ((o->unk6C & 0xC000) == 0xC000) {
        s4 = o->unk98 - o->unk9A;
        if (s4 > 0) {
            short dx;
            struct { s16 x, y; u8 pad[12]; } *pa;

            if ((o->unk7C & 0xF000) == 0x1000) {
                s4 = ((s4 * ((o->unk7E + 8) >> 4) >> 7) + s4) >> 1;
            }
            pa = (void *)&o->unkA6[o->unkA4];
            dx = pa[0].x - pa[1].x;
            s5 = MathAtan2(dx, pa[0].y - pa[1].y);
            if ((o->unk0 & 6) == 6) {
                if ((dx > 0 && (gPlayerInputHeld & 8)) || (dx < 0 && (gPlayerInputHeld & 2))) {
                    s4 = s4 / 4 + s4 / 8;
                }
            }
            if (s4 >= 0x20) {
                s4 = 0x20;
            }
            o->unk3C = (kSinTable[s5] * (s4 * 6 / 4) + 0x40) / 128;
            o->unkC += o->unk3C;
            o->unk40 = (kSinTable[(s5 - 0x100) & 0x3FF] * (s4 * 5 / 4) + 0x40) / 128;
            o->unk10 += o->unk40;
        }
    }
    if (o->unk0 & 2) {
        if (o->unk0 & 0xA00) {
            if ((u16)o->unk10 < 0x280) {
                o->unk10 = o->unk10 * 2 + 0x180;
                if (o->unk10 > 0x280) {
                    o->unk10 = 0x280;
                }
            }
        } else if (o->unk0 & 0x500) {
            int lim;

            s0 = o->unkC;
            if (s0 < 0) {
                s0 = -s0;
            }
            lim = (s0 >> 1) + 0x140;
            if ((u32)o->unk10 < (u32)lim) {
                o->unk10 = lim;
            }
        } else if ((u16)o->unk10 < 0x140) {
            o->unk10 = 0x140;
        }
    }
    if (o->unk0 & 0xA00) {
        o->unkC = o->unkC * 31 / 32;
        if (o->unkC < -0x400) {
            o->unkC = -0x400;
        }
        if (o->unkC > 0x400) {
            o->unkC = 0x400;
        }
    } else {
        if (o->unkC < -0x700) {
            o->unkC = -0x700;
        }
        if (o->unkC > 0x700) {
            o->unkC = 0x700;
        }
    }
    if (o->unk10 < -0x600) {
        o->unk10 = -0x600;
    }
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    if (o->unk0 & 0xC0) {
        if (o->unk0 & 0x80) {
            if (o->unkC >= -0x100) {
                o->unkC -= 0x40;
                if (o->unkC < -0x100) {
                    o->unkC = -0x100;
                }
            }
        }
        if (o->unk0 & 0x40) {
            if (o->unkC <= 0x100) {
                o->unkC += 0x40;
                if (o->unkC > 0x100) {
                    o->unkC = 0x100;
                }
            }
        }
    }
    saved = *(PlayerHead *)o;
    s0 = CollideMove16x32(o);
    o->unk1A = (s0 >> 16) & 0xFF;
    s4 = s0;
    if (s0 & 1) {
    dead:
        do {
            if (!(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                break;
            }
            o->unk50 = 0x3C;
            o->unk62 = 0;
            o->unk6C |= 0x80;
            gStageFlags |= 0x400;
            SoundPlaySe(0xB);
            o->unk52 = 1;
            o->unk54 = 0x80;
            o->unk58 = 0x20;
            o->unk56 = 0;
            o->unk20 = 0xF5;
        } while (0);
        return;
    }
    o->unk0 &= 0xF03F;
    switch (s0 & 0xF00) {
    case 0x200:
        if (o->unkC * 4 - o->unk10 * 2 <= 0) {
            o->unk4E = 3;
            o->unk4C = s0 & 0xF00;
        } else {
            s4 = s0 & 0x7FFF;
        }
        break;
    case 0x800:
        if (o->unkC * 4 + o->unk10 * 2 >= 0) {
            o->unk4E = 3;
            o->unk4C = s0 & 0xF00;
        } else {
            s4 = s0 & 0x7FFF;
        }
        break;
    default:
        if (o->unk10 >= 0) {
            o->unk4E = 0;
        } else {
            s4 &= 0x7FFF;
        }
        break;
    }
    if (o->unk4E) {
        o->unk4E--;
        if (!(s4 & 0x8000)) {
            s4 = (s4 & 0xF0FF) | 0x8000 | o->unk4C;
        }
    }
    if (s4 & 0x8000) {
        if ((saved.unk0 & 0xA02) == 2 && (s4 & 0xA00)) {
            o->unkC /= 2;
        }
        o->unk0 |= s4 & 0xF00;
        a2 = o->unk10;
        o->unk10 = 0x48;
        if (!(o->unk0 & 2)) {
            v = s4 & 0xA00;
            if (v) {
                if (v == 0x200) {
                    s0 = (o->unkC + a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2;
                    o->unk10 = s0 + 0x100;
                }
                if (v == 0x800) {
                    s0 = (o->unkC - a2 * 2) * 2 / 5;
                    o->unkC = s0 / 2;
                    o->unk10 = -s0 + 0x100;
                }
            }
            if (gTileAttrFlags[o->unk1A] & 1) {
                v = o->unk0 & 0x500;
                if (v) {
                    if (v == 0x100) {
                        s0 = (o->unkC * 4 + a2 * 2) / 5;
                        o->unkC = s0;
                        o->unk10 = s0 / 2 + 0x100;
                    }
                    if (v == 0x400) {
                        s0 = (o->unkC * 4 - a2 * 2) / 5;
                        o->unkC = s0;
                        o->unk10 = -s0 / 2 + 0x100;
                    }
                }
            }
            if ((gPlayerInputHeld & 0xF) == 4) {
                o->unk2A = 4;
                o->unk20 = 0x13;
            } else {
                o->unk2A = 0;
                o->unk20 = 8;
            }
            o->unk2C = 0;
            if (o->unk62 && !o->unk64) {
                s0 = (o->unk62 << 3) + 0x100;
                if (s0 >= 0x200) {
                    if (s0 > 0x400) {
                        s0 = 0x400;
                    }
                    o->unk10 = -s0;
                }
            }
        }
        o->unk0 |= 2;
        if (o->unk2A) {
            if (o->unk40 >= 0) {
                o->unk2C = 0;
            } else {
                o->unk2C += o->unk40;
                if (o->unk2C < -0x1800) {
                    o->unk2C = -0x1800;
                }
            }
            if (o->unk2C >> 7) {
                o->unk10 = ((o->unk2C >> 7) & 0xFF) - 0x88;
            }
        } else {
            o->unk2C = 0;
        }
    } else {
        o->unk0 &= ~2;
        if (saved.unk0 & 2) {
            o->unk28 = 0;
            o->unk20 = 0xB;
            if (o->unk62 && o->unk64) {
                o->unkC = (o->unk0 & 1) ? -0x80 : 0x80;
            }
        }
    }
    if ((s4 & 0x4000) && o->unk10 < 0) {
        o->unk10 = 0;
        o->unk0 |= s4 & 0xC0;
    }
    if (s4 & 0x3000) {
        if (o->unk62 && o->unk64) {
            if (s4 & 0x1000) {
                o->unk0 |= 1;
            }
            if (s4 & 0x2000) {
                o->unk0 &= ~1;
            }
            o->unkC = 0;
        } else {
            o->unkC = 0;
            if (o->unk10 >= 0 && !(s4 & 0x8000) && !(gPlayerInputHeld & 4) && !o->unk80 && !o->unk30) {
                do {
                    short m;
                    short xs;

                    m = s4 & 0x1000;
                    if (m && !(gPlayerInputHeld & 2)) {
                        break;
                    }
                    if ((s4 & 0x2000) && !(gPlayerInputHeld & 8)) {
                        break;
                    }
                    s5 = m ? 7 : 0;
                    if (s5) {
                        xs = (o->unk4 + 0xA00) >> 8;
                    } else {
                        xs = (o->unk4 - 0xA01) >> 8;
                    }
                    s0 = o->unk8 >> 8;
                    y = s0;
                    if (MapTestPoint(xs, s0 - 8)) {
                        break;
                    }
                    t0 = MapTestPoint(xs, s0);
                    if (t0 == 0) {
                        break;
                    }
                    if (kTileColumnMasks[(t0 >> 8) & 0x7F][s5] & 1) {
                        y = (s0 & ~7) - 1;
                        t0 = MapTestPoint(xs, y);
                    }
                    if (s5) {
                        s3 = ((xs & 0xFFF8) << 8) - 0x800;
                    } else {
                        s3 = ((xs & 0xFFF8) << 8) + 0x1001;
                    }
                    s0 = ((y & 0xFFF8) + kLedgeHangOffsetY[s5 & 1][(t0 >> 8) & 0x7F]) << 8;
                    if (MapIsBoxBlocked16x32(s3 >> 8, s0 >> 8)) {
                        break;
                    }
                    if (MapIsBoxBlocked16x32(s5 ? (s3 >> 8) + 1 : (s3 >> 8) - 1, (s0 >> 8) - 0x16)) {
                        break;
                    }
                    o->unk4 = s3;
                    o->unk8 = s0;
                    o->unk30 = 0;
                    o->unk0 = (o->unk0 | 0x1001) ^ (s5 & 1);
                } while (0);
            }
        }
    }
    if (o->unk62) {
        if (o->unk64) {
            o->unk20 = ((o->unk62 >> 3) & 3) + 0xF9;
        } else if ((o->unk0 & 6) == 2) {
            o->unk20 = 0xF8;
        } else {
            o->unk20 = (o->unk10 < 0) ? 0xF6 : 0xF7;
        }
    }
    if ((o->unk8 >> 8) >= gMapPixelHeight + 0xE0) {
        do {
            if (!(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                break;
            }
            o->unk50 = 0x3C;
            o->unk54 = 2;
            o->unk20 = 0xEF;
            o->unk62 = 0;
            o->unk52 = 0;
            o->unk6C |= 0x80;
            gStageFlags |= 0x400;
        } while (0);
        return;
    }
    if (gTileAttrFlags[o->unk1A] & 4) {
        do {
            if (o->unk48 < 0 || !(o->unk0 & 0x8000) || o->unk5C || o->unk50) {
                break;
            }
            o->unk50 = 0x3C;
            o->unk62 = 0;
            o->unk6C |= 0x80;
            gStageFlags |= 0x400;
            SoundPlaySe(8);
            o->unk54 = 0x80;
            o->unk52 = 0;
            o->unk56 = 0;
            o->unk20 = 0xEF;
        } while (0);
    }
tail:
    ObjectSplashAtWater(o, fy, 2);
    o->unk38 = (o->unk4 >> 8) - (o->unk0 & 1);
    o->unk3A = o->unk8 >> 8;
}
