#include "common.h"

/* GPU primitives (PsyQ DR_MODE / SPRT layout) */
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

/* sprite cell: offset, texture coordinates and size */
typedef struct {
    u16 x, y;
    u16 u, v;
    u16 w, h;
    u16 pad[2];
} SprTab; /* 0x10 */

/* Player object (gPlayer) */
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

/* generic object (0x34 bytes), gObjects[] */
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

/* Obj type info: max hook offsets at 0x34/0x36 */
typedef struct ObjInfo {
    u8 pad[0x34];
    short hx, hy;
} ObjInfo;

/* rope node, o + 0xA6 + 0x10 * k */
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

void PlayerPlaceAtStart(x, y, dir)
short x, y, dir;
{
    int r;

    gPlayer.x = x << 8;
    gPlayer.y = (y << 8) - 0x800;
    gPlayer.vy = 0x600;
    gPlayer.flags = (gPlayer.flags & 0xFFFE) | (dir != 0);
    r = CollideMove16x32(&gPlayer);
    if (r & 0x8000) {
        gPlayer.flags |= 2;
    }
    gPlayer.unk1A = (r >> 16) & 0xFF;
    gPlayer.vx = gTileAttrBeltSpeed[gPlayer.unk1A];
    gPlayer.vy = 0;
    gPlayer.unk38 = (gPlayer.x >> 8) - (gPlayer.flags & 1);
    gPlayer.unk3A = gPlayer.y >> 8;
}

void PlayerStartDeath(Player *o, short type) {
    if ((o->flags & 0x8000) && !o->unk5C && !o->unk50) {
        o->unk50 = 0x3C;
        o->unk62 = 0;
        o->unk6C |= 0x80;
        gStageFlags |= 0x400;
        switch (type) {
        case 3:
            SoundPlaySe(0xB);
            o->unk52 = 1;
            o->unk54 = 0x80;
            o->unk58 = 0x20;
            o->unk56 = 0;
            o->unk20 = 0xF5;
            break;
        case 0:
        case 1:
        case 4:
            SoundPlaySe(8);
            o->unk54 = 0x80;
            o->unk52 = 0;
            o->unk56 = 0;
            o->unk20 = 0xEF;
            break;
        case 2:
            o->unk54 = 2;
            o->unk52 = 0;
            o->unk20 = 0xEF;
            break;
        }
    }
}

void DoorStartOpening(short x, short y) {
    Byte4 *p;
    int i;

    x -= 0x18;
    y -= 0x20;
    gDoorPixelX = x;
    gDoorAngle = 0;
    gDoorPixelY = y;
    i = ((y >> 4) + 1) * gMapBackWidth + 2;
    p = &gMapBackCells[(x >> 4) + i];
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
}

void PlayerUpdateMain(void) {
    PlayerUpdate(&gPlayer);
}

void PlayerMaskHeldPad(void) {
    gPlayerPadHeld[0] = -1;
}

void RopeInit(Player *o) {
    short i;

    o->unk6C = 0;
    o->unk6E = 0;
    o->unk70 = 0;
    o->unk72 = 0;
    o->unk74 = 0;
    o->unk76 = 0;
    o->unk9A = 0;
    o->unk98 = 0;
    o->unk9C = 0;
    o->unk9E = 0;
    o->unk7C = 0;
    o->unk80 = 0;
    o->unk78 = 0;
    o->unk7A = 0;
    o->unkA2 = 0;
    o->unkA0 = 0;
    o->unk96 = 0;
    o->unk86 = 0;
    for (i = 0; i < 32; i++) {
        gLureEyeOffsets[i].x = kSinTable[((i << 5) + 0x100) & 0x3FF] * 14 / 1024;
        gLureEyeOffsets[i].y = kSinTable[(i << 5) & 0x3FF] * 14 / 1024;
    }
}

void RopeDetachLure(Player *o) {
    short a;

    a = MathAtan2(o->unkB6 - o->unkC6, o->unkB8 - o->unkC8);
    o->unk92 = (kSinTable[a & 0x3FF] + 8) >> 4;
    o->unk94 = (kSinTable[(a - 0x100) & 0x3FF] + 8) >> 4;
    o->unk88 = o->unkA6 << 4;
    o->unk8C = o->unkA8 << 4;
    o->unk86 = o->unkAE | 0x8000;
    o->unk90 = (o->unk92 < 0) ? 0x30 : -0x30;
}

#ifdef NON_MATCHING
/* PlayerUpdateRope: 1269/1269 insns, 2 aligned differ (item 2):
 * 1. Solved: init block, `sh 0xAE` before `sh 0x86`. The target order needs sched1 to flush its
 *    pending list at the unk86 store, so more than 32 memory refs were pending there, but only 32 are
 *    left in the asm. The original had one more store that reload_cse_regs deleted: a second store of a
 *    register value the field already holds. sched2 keeps the sched1 dependences, so the order stays.
 *    `unk76 = 1` set twice gives this. Which field was repeated and where is inferred: unkA4, unk72
 *    or another place in the list give the same code. A repeated 0 does not (it is not deleted).
 * 2. Tail divisor `sll/sra` vs `addu v1,t0,zero`. combine drops the extension only if every set of
 *    the pseudo has known bits; `bi = n` in the nearest-object loop spoils it, so the loop length is
 *    a separate short. Alone it gets a2 (pri 6000, conflicts v0 v1 a0 a1 a3), the target has t0: a2
 *    must be in conflict or preferred by a lower-priority allocno. Splitting d (`d = bi + n` and the
 *    p[1] direction) gives t0 but puts the new variable in a2 instead of a1 (19 differ).
 *    Checked with gccdbg: only `removed` (pri 2777) and the kDirectionX base have a lower priority and
 *    conflict with len, and neither prefers a2. d does ({a1,a2}) but has pri 27777. Merging the loop
 *    variables with each other or with existing locals (about 100 variants) never gives t0 with n/d
 *    still in a1, except when the variable stays live past the p[2].y load.
 */
extern char kRopeErrorText[];
extern u16 gTileAttrMoveY[];
extern u16 gTileAttrFlags[];
extern short kPadToDirection[];
extern u16 kCastStartAngle[];
extern u16 kDirectionX[];
extern u16 kDirectionY[];
extern u16 kStepToDirection[];
#define RN ((RopeNode *)&o->unkA6)
short MapTestPoint(short x, short y);
int RopeCheckBreak(Player *o);

static inline int RopeCheckBreakInline(Player *o) {
    if (o->unk6C & 0x200) {
        o->unk6C = (o->unk6C & ~0x200) | 0x800;
        SoundPlaySe(7);
        RopeDetachLure(o);
        return 1;
    }
    return 0;
}

static inline void RopeReleaseInline(Player *o) {
    Obj *e;

    if (o->unk7C && (o->unk7C & 0xF000) == 0x1000) {
        e = &gObjects[o->unk7C & 0xFF];
        if (e->unk24 && e->unk24 != -0x10) {
            ObjectPlayStunSound(e);
        }
        e->unk24 = 0x78;
        e->flags &= 0xE0FF;
    }
    o->unk6C &= 0x9FFF;
}

static inline void RopeSolveAndReleaseInline(Player *o) {
    if (RopeUpdate(o, 0)) {
        DebugPrintf(kRopeErrorText);
    }
    o->unk9A = o->unk98;
    RopeCheckBreak(o);
    RopeReleaseInline(o);
}

void PlayerUpdateRope(Player *o) {
    RopeNode *p;
    Obj *e;
    short d, i, old, n;
    short x, y, bi;
    u16 best;
    short vx, vy;
    u16 ddx, ddy;
    u16 v;
    short removed;
    short t;
    int ang;

    if (o->unk86 & 0x8000) {
        o->unk94 += 5;
        if (o->unk94 >= 0x60) {
            o->unk94 = 0x60;
        }
        o->unk88 += o->unk92;
        o->unk8C += o->unk94;
        if (o->unk90) {
            if (o->unk90 >= 0) {
                o->unk90--;
            } else {
                o->unk90++;
            }
            o->unk86 = ((o->unk86 + o->unk90) & 0xFF) | 0x8000;
        }
        if ((o->unk8C >> 8) > gMapPixelHeight + 0x20) {
            o->unk86 = 0;
        }
    }
    if (o->unk1E & 0xF20) {
        o->unk6C |= 0x1000;
        o->unk70 = o->unk1C;
    }
    if (!(o->unk1C & 0xF20)) {
        o->unk6C &= 0xEFFF;
    }
    if (!(o->unk6C & 0x8000)) {
        if (o->unk76) {
            if (o->unk76 >= 0x1D) {
                o->unk76 = 0;
            } else {
                if (o->unk76 >= 5) {
                    o->unk76 = 4;
                }
                o->unk76--;
            }
        }
        if ((o->unk6C & 0x1000) && (o->flags & 0xB000) == 0x8000 && o->unk80 == 0 && o->unk5C == 0 &&
            o->unk50 == 0 && o->unk62 < 0x50 && o->unk64 == 0) {
            n = ((u16)o->unk70 >> 8) & 0xF;
            if (n == 0) {
                n = o->unk70 & 0xF;
            }
            n = kPadToDirection[n];
            if (n == -1) {
                n = (o->flags & 1) << 2;
            }
            o->unk6C = n | 0xA000;
            o->unk6E = 0;
            o->unkA6 = o->unkB2 = o->unkAA = o->unkB6 = o->unkC2 = o->unkBA = o->unk38;
            o->unkA8 = o->unkB4 = o->unkAC = o->unkB8 = o->unkC4 = o->unkBC = o->unk3A;
            RN[0].flags = kCastStartAngle[n];
            RN[0].unkB = 0;
            o->unk74 = o->unk72 = 0x80;
            o->unkA4 = o->unk76 = 1;
            o->unk98 = 0;
            o->unk9A = 0;
            o->unk9C = 0;
            o->unk9E = 0;
            o->unk7C = 0;
            o->unk7E = 0;
            o->unk78 = 0;
            o->unk7A = 0;
            o->unk96 = 0;
            o->unk76 = 1;
            o->unk86 = 0;
            SoundPlaySe(4);
            if (RopeUpdate(o, 0)) {
                DebugPrintf(kRopeErrorText);
            }
            o->unk9A = o->unk98;
            RopeCheckBreakInline(o);
        }
        return;
    }
    if (o->unk76 < 0x20) {
        o->unk76++;
    }
    if (o->unk6C & 0x4000) {
        if (!(o->unk1C & 0xF20) || (o->unk6C & 0x80)) {
            RopeSolveAndReleaseInline(o);
            return;
        }
        if (o->unk7C && (o->unk7C & 0xF000) == 0x1000) {
            e = &gObjects[o->unk7C & 0xFF];
            o->unkA6 = e->unk1E + o->unk82;
            o->unkA8 = e->unk20 + o->unk84;
        }
        d = (o->unk1C & 0xF) | ((o->flags & 2) << 3);
        old = o->unk9A;
        if (d == o->unk9C) {
            if (o->unk9E < 4) {
                o->unk9E++;
                n = 0;
            } else {
                n = d & 0xF;
                if (o->unk9E < 8) {
                    o->unk9E++;
                }
            }
        } else {
            o->unk9C = d;
            o->unk9E = 0;
            n = 0;
        }
        if (n == 1) {
            o->unk9A += (o->unk9E < 6) ? 1 : 2;
            if (o->unk9A >= 0x70) {
                o->unk9A = 0x70;
            }
        }
        if (n == 4) {
            i = o->unk9A;
            o->unk9A -= (o->unk9E < 6) ? 1 : 2;
            if (o->unk9A < 0 && (o->unk7C & 0xF000) != 0x1000) {
                o->unk9A = 0;
            }
            if (o->unk9A - o->unk98 < -8) {
                if (o->unk9A - o->unk98 < -0x18) {
                    o->unk9A = i;
                } else if (o->flags & 2) {
                    o->unk9A++;
                }
            }
        }
        if (old == o->unk9A) {
            o->unk7A = 0;
        } else {
            o->unk7A++;
        }
        if (RopeUpdate(o, 0)) {
            DebugPrintf(kRopeErrorText);
        }
        if (RopeCheckBreakInline(o)) {
            RopeReleaseInline(o);
            return;
        }
        t = o->unk98 - o->unk9A - 0x3C;
        if (t >= 0) {
            o->unk96 += t;
            if (o->unk96 >= 0x40) {
                o->unk6C = (o->unk6C & 0x9FFF) | 0x800;
                SoundPlaySe(7);
                RopeDetachLure(o);
                RopeReleaseInline(o);
                return;
            }
        } else {
            o->unk96 = 0;
        }
        if (gTileAttrFlags[RN[0].unkB] & 2) {
            RopeReleaseInline(o);
        }
        return;
    }
    if (o->unk6C & 0x2000) {
        for (i = 8; i != 0; i--) {
            n = MapTestPoint(o->unkA6, o->unkA8);
            if (n == 0) {
                break;
            }
            o->unkA8 += gTileAttrMoveY[n & 0xFF];
            if (i == 1) {
                DebugPrintf(kRopeErrorText);
            }
        }
        d = o->unk6C & 7;
        if (o->unk6C & 1) {
            vx = 0xC8;
            vy = 0xA0;
        } else {
            vx = vy = 0x100;
        }
        x = o->unkA6;
        y = o->unkA8;
        ddx = kDirectionX[d];
        ddy = kDirectionY[d];
        for (i = 4; i != 0; i--) {
            o->unk72 -= vx;
            if (o->unk72 < 0) {
                o->unk72 += 0x100;
                x += ddx;
            }
            o->unk74 -= vy;
            if (o->unk74 < 0) {
                o->unk74 += 0x100;
                y += ddy;
            }
            if ((u16)x >= gMapPixelWidth) {
                RopeSolveAndReleaseInline(o);
                return;
            }
            n = MapTestPoint(x, y);
            if (n) {
                if (y < -0xC || y >= gMapPixelHeight + 0xC || (gTileAttrFlags[n & 0xFF] & 2)) {
                    SoundPlaySe(5);
                    RopeSolveAndReleaseInline(o);
                    return;
                }
                o->unk7C = 0;
                o->unk6C = (o->unk6C & 0x9FFF) | 0x4000;
                if (x != o->unkA6) {
                    d = (x - o->unkA6 >= 0) ? 2 : 0;
                } else {
                    d = 1;
                }
                if (y != o->unkA8) {
                    d |= (y - o->unkA8 >= 0) ? 8 : 0;
                } else {
                    d |= 4;
                }
                d = kStepToDirection[d];
                o->unk6C = (o->unk6C & 0xFFF8) | d;
                RN[0].unkC = o->unkA6 + kDirectionX[d];
                RN[0].unkE = o->unkA8 + kDirectionY[d];
                if (RopeUpdate(o, 0)) {
                    DebugPrintf(kRopeErrorText);
                }
                o->unk9A = o->unk98;
                if (RopeCheckBreakInline(o)) {
                    RopeReleaseInline(o);
                    return;
                }
                RN[0].unkB = MapTestPoint(RN[0].unkC, RN[0].unkE);
                SoundPlaySe(5);
                return;
            }
            o->unkA6 = x;
            o->unkA8 = y;
        }
        best = 0xFFFF;
        for (n = bi = 0; n < 16; n++) {
            if ((gObjects[n].flags & 0x9000) == 0x8000) {
                e = &gObjects[n];
                x = e->unk1E - o->unkA6;
                if (x < 0) {
                    x = -x;
                }
                y = e->unk20 + e->unk18 - o->unkA8;
                if (y < 0) {
                    y = -y;
                }
                if (x + y < 0x100) {
                    v = e->unk24 + ((x + y) << 4);
                    if (best > v) {
                        best = v;
                        bi = n;
                    }
                }
            }
        }
        if ((u16)best != 0xFFFF) {
            e = &gObjects[bi];
            if ((u16)(e->w + (e->unk1E - o->unkA6)) <= e->w * 2 &&
                (u16)(e->h + (e->unk20 + e->unk18 - o->unkA8)) <= e->h * 2) {
                o->unk7C = bi | 0x1000;
                if (e->unk24 >= 0) {
                    e->unk24 = -1;
                }
                o->unk80 = 0;
                t = o->unkA6 - e->unk1E;
                o->unk82 = t;
                n = t;
                if (t < 0) {
                    n = -t;
                }
                if (e->info->hx < n) {
                    v = e->info->hx;
                    if (t < 0) {
                        v = -v;
                    }
                    o->unk82 = v;
                }
                t = o->unkA8 - e->unk20;
                o->unk84 = t;
                n = t;
                if (t < 0) {
                    n = -t;
                }
                if (e->info->hy < n) {
                    v = e->info->hy;
                    if (t < 0) {
                        v = -v;
                    }
                    o->unk84 = v;
                }
                RN[0].unkB = 0;
                o->unk6C = (o->unk6C & 0x9FFF) | 0x4000;
                if (RopeUpdate(o, 0)) {
                    DebugPrintf(kRopeErrorText);
                }
                o->unk9A = o->unk98;
                SoundPlaySe(6);
                return;
            }
        }
        if (RopeUpdate(o, 0)) {
            DebugPrintf(kRopeErrorText);
        }
        o->unk9A = o->unk98;
        if ((o->unk1C & 0xF20) && !(o->unk6C & 0x80) && o->unk98 < 0x68) {
            return;
        }
        RopeReleaseInline(o);
        return;
    }
    o->unk98 -= 8;
    if (o->unk98 < 0) {
    gone:
        o->unk7C = 0;
        o->unk6C &= 0x1000;
        return;
    }
    n = -8;
    removed = 0;
    for (;;) {
        bi = RN[1].len;
        if (bi + n < 0) {
            if (--o->unkA4 == 0) {
                goto gone;
            }
            n += bi;
            p = &RN[1];
            for (i = 0; i <= o->unkA4; i++) {
                p[i] = p[i + 1];
            }
            removed = 1;
            continue;
        }
        d = bi + n;
        RN[1].len = d;
        if ((o->unk1C & 0xF20) && !(o->unk6C & 0x1900) && !(o->flags & 0x2000) && !(*(gTileAttrFlags + RN[1].unkB) & 2)) {
            if ((u8)d < 2) {
                n = ~(u8)d;
                continue;
            }
            if (removed) {
                o->unk7C = 0;
                p = RN;
                p[0].x = p[1].x;
                p[0].y = p[1].y;
                ang = MathAtan2(p[2].x - p[1].x, p[2].y - p[1].y);
                p[0].flags = (p[0].flags & 0x7800) | (((ang - 0xF8) >> 2) & 0xFC);
                p[0].unkB = p[1].unkB;
                if (p[1].unkC != p[1].x) {
                    d = (p[1].unkC < p[1].x) << 2;
                } else {
                    d = 6;
                    if (p[1].unkE >= p[1].y) {
                        d = 2;
                    }
                }
                o->unk6C = (o->unk6C & 0xFFF8) | d;
                p[0].unkC = o->unkA6 + kDirectionX[d];
                p[0].unkE = o->unkA8 + kDirectionY[d];
                p[1].flags &= 0x7FFF;
                if (RopeUpdate(o, 0xFFFF)) {
                    DebugPrintf(kRopeErrorText);
                }
                if (RopeCheckBreakInline(o)) {
                    RopeReleaseInline(o);
                    return;
                }
                o->unk6C = (o->unk6C & 0x9FFF) | 0x4000;
                o->unk9A = o->unk98;
                SoundPlaySe(5);
                return;
            }
        }
        break;
    }
    p = RN;
    x = p[1].x - p[2].x;
    p[1].x = p[2].x + x * p[1].len / bi;
    y = p[1].y - p[2].y;
    p[1].y = p[2].y + y * p[1].len / bi;
    p[1].flags = (p[1].flags & 0x7FFF) | 0x4000;
    ang = MathAtan2(x, y);
    if (RopeUpdate(o, (ang + 0x100) & 0x3FF)) {
        DebugPrintf(kRopeErrorText);
    }
    o->unk6C = (o->unk6C & 0xFFF8) | (((RN[0].flags + 0x90) & 0xE0) >> 5);
}
#undef RN
#else
INCLUDE_ASM("asm/nonmatchings/code_80018224", PlayerUpdateRope);
#endif

/* PsyQ libgpu.h style primitive setters */
#define setXY0(p, _x0, _y0) ((p)->x0 = (_x0), (p)->y0 = (_y0))
#define setWH(p, _w, _h) ((p)->w = (_w), (p)->h = (_h))
#define setUV0(p, _u0, _v0) ((p)->u0 = (_u0), (p)->v0 = (_v0))

void LureDraw(Player *o, short x, short y, short a, short b, short ot) {
    SprTab *t;
    short u, v, w, h, sx, sy;
    short i;

    if (x < -0x1F || x >= (short)gMapPixelWidth + 0x20 || y < -0x1F || y >= gMapPixelHeight + 0x20) {
        return;
    }
    t = &kLureHookCells[b & 7];
    u = t->u;
    v = t->v;
    w = t->w;
    h = t->h;
    sx = x + t->x;
    sy = y + t->y;
    i = ((a + 1) >> 1) & 0x1F;
    setXY0(&o->spr1[gDrawBufferIndex], sx, sy);
    setWH(&o->spr1[gDrawBufferIndex], w, h);
    setUV0(&o->spr1[gDrawBufferIndex], u - 0x80, v + 0x30);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot], &o->spr1[gDrawBufferIndex]);
    t = &kLureBodyCells[i];
    u = t->u;
    v = t->v;
    w = t->w;
    h = t->h;
    sx = x + t->x;
    sy = y + t->y;
    setXY0(&o->spr0[gDrawBufferIndex], sx, sy);
    setWH(&o->spr0[gDrawBufferIndex], w, h);
    setUV0(&o->spr0[gDrawBufferIndex], u - 0x80, v + 0x30);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot], &o->spr0[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot], &o->dm[gDrawBufferIndex]);
}

/* RopeDraw: draws the rope as a chain of line segments. The line pointer is
   stepped by `p++` in the AddPrim call, so loop.c walks a second copy of it. */
extern short gCameraXByDepth[];
extern short gCameraYByDepth[];
extern SVec2 kRodTipOffset[];

#define PRJX(v) (((v) - gCameraXByDepth[0x20]) * 60 / 64 + 0xA0)
#define PRJY(v) (((v) - gCameraYByDepth[0x20]) * 60 / 64 + 0x70)

void RopeDraw(Player *o) {
    LineF2 *p;
    RopeNode *n;
    short cnt, acc;
    short *pn;
    short i, d98, d9A;
    short x, y, nx, ny, s, e, len, ex, ey, pos, next;
    short sx, sy;
    u16 f;

    f = o->unk6C;
    if (o->unk6C & 0x8000) {
        if (f & 0x800) {
            if (o->unk86 & 0x8000) {
                sx = PRJX(o->unk88 >> 4);
                sy = PRJY(o->unk8C >> 4);
                LureDraw(o, sx, sy, (o->unk86 + 2) >> 2, (o->unk86 - o->unk90 * 2) >> 5, 0x25);
            }
        } else {
            sx = PRJX(o->unkA6);
            sy = PRJY(o->unkA8);
            LureDraw(o, sx, sy, (((RopeNode *)&o->unkA6)->flags + 2) >> 2, f & 7, 0x21);
        }
        cnt = 0x18;
        p = o->lines[gDrawBufferIndex];
        pn = &o->unkB6;
        acc = 0;
        d98 = o->unk98 - 12;
        if (d98 <= 0) {
            d98 = 1;
        }
        d9A = o->unk9A;
        if (d9A <= 0) {
            d9A = 1;
        }
        i = 1;
        n = (RopeNode *)&o->unkA6;
        x = o->unkA6 + gLureEyeOffsets[((n->flags + 4) >> 3) & 0x1F].x;
        y = o->unkA8 + gLureEyeOffsets[((n->flags + 4) >> 3) & 0x1F].y;
        for (; i <= o->unkA4; i++) {
            n = (RopeNode *)pn;
            if ((n->flags & 0x80C0) != 0x80C0) {
                s = d9A * acc / d98;
                e = d9A * (acc + n->len) / d98;
                len = e - s;
                if (len <= 0) {
                    len = 1;
                }
                if (i != o->unkA4) {
                    ex = n[1].x - x;
                    ey = n[1].y - y;
                } else {
                    if (o->flags & 1) {
                        ex = o->unkA0 + kRodTipOffset[o->unk78].x - x;
                    } else {
                        ex = o->unkA0 - kRodTipOffset[o->unk78].x - x;
                    }
                    ey = o->unkA2 + kRodTipOffset[o->unk78].y - y;
                }
                nx = x;
                ny = y;
                pos = s;
                while (1) {
                    short ax, ay;

                    next = (pos | 0xF) + 1;
                    if (next > e) {
                        next = e;
                    }
                    ax = x + ex * (next - s) / len;
                    ay = y + ey * (next - s) / len;
                    p->x0 = PRJX(nx);
                    p->y0 = PRJY(ny);
                    p->x1 = PRJX(ax);
                    p->y1 = PRJY(ay);
                    if (pos & 0x10) {
                        p->r0 = 0xFF;
                        p->g0 = 0xE6;
                        p->b0 = 0xF0;
                    } else {
                        p->r0 = 0xF0;
                        p->g0 = 0x64;
                        p->b0 = 0x64;
                    }
                    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x21], p++);
                    if (--cnt <= 0 || next == e) {
                        break;
                    }
                    nx = ax;
                    ny = ay;
                    pos = next;
                }
            }
            if (cnt <= 0) {
                break;
            }
            acc += n->len;
            pn += 8;
            x = pn[0];
            y = pn[1];
        }
    } else {
        if (o->unk86 & 0x8000) {
            sx = PRJX(o->unk88 >> 4);
            sy = PRJY(o->unk8C >> 4);
            LureDraw(o, sx, sy, (o->unk86 + 2) >> 2, (o->unk86 - o->unk90 * 2) >> 5, 0x25);
        }
    }
}

int RopeCheckBreak(Player *o) {
    if (o->unk6C & 0x200) {
        o->unk6C = (o->unk6C & ~0x200) | 0x800;
        SoundPlaySe(7);
        RopeDetachLure(o);
        return 1;
    }
    return 0;
}

void RopeRelease(Player *o) {
    Obj *e;

    if (o->unk7C && (o->unk7C & 0xF000) == 0x1000) {
        e = &gObjects[o->unk7C & 0xFF];
        if (e->unk24 && e->unk24 != -0x10) {
            ObjectPlayStunSound(e);
        }
        e->unk24 = 0x78;
        e->flags &= 0xE0FF;
    }
    o->unk6C &= 0x9FFF;
}

/* ":\n:ERROR!!\n:\n" -- shared with PlayerUpdateRope (still asm) */
INCLUDE_RODATA("asm/nonmatchings/code_80018224", kRopeErrorText);
extern char kRopeErrorText[];

void RopeSolveAndRelease(Player *o) {
    Obj *e;

    if (RopeUpdate(o, 0)) {
        DebugPrintf(kRopeErrorText);
    }
    o->unk9A = o->unk98;
    RopeCheckBreak(o);
    if (o->unk7C && (o->unk7C & 0xF000) == 0x1000) {
        e = &gObjects[o->unk7C & 0xFF];
        if (e->unk24 && e->unk24 != -0x10) {
            ObjectPlayStunSound(e);
        }
        e->unk24 = 0x78;
        e->flags &= 0xE0FF;
    }
    o->unk6C &= 0x9FFF;
}

void RopeDropLure(Player *o) {
    o->unk92 = (o->unkA6 - o->unkB6 >= 0) ? 0x18 : -0x18;
    o->unk94 = -0x40;
    o->unk88 = o->unkA6 << 4;
    o->unk8C = o->unkA8 << 4;
    o->unk86 = o->unkAE | 0x8000;
    o->unk90 = (o->unk92 < 0) ? 0x30 : -0x30;
}

void RopeInitMain(void) {
    RopeInit(&gPlayer);
}

void RopeUpdateMain(void) {
    PlayerUpdateRope(&gPlayer);
}

static inline void MapFillBorderColumn(u8 *p, short j, int s, u8 c) {
    p[j] = c;
    p[s + j] = c;
    p[j + s * 2] = c;
    p[j + s * 3] = c;
}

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

INCLUDE_RODATA("asm/nonmatchings/code_80018224", kFootSlopeOffset);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", kLeftFootSlopeBits);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", kRightFootSlopeBits);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", kCeilingSlopeAtLeft);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", kCeilingSlopeAtRight);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", kCeilingLeftSlopeFlag);

INCLUDE_RODATA("asm/nonmatchings/code_80018224", kCeilingRightSlopeFlag);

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

int CollideMove16x32(Player *o) {
    short buf[24];
    int nx, ny, sny, ox;
    short px0, py0;
    short dir;
    short flags;
    short res, count;
    short bx, top, y0;
    short a, b, v, k;
    short i, n;
    short d, r;
    short x2, sx, sy;
    short col;
    short *c0, *c1, *c2, *c3;
    short *q;
    u8 *p, *s;
    short m48, m50, mask;
    short lift;
    u8 hit;
    int hi;

    ox = o->x;
    m48 = flags = 0;
    px0 = (ox >> 8) - 8;
    py0 = (o->y >> 8) + 0x10;
    nx = ox + o->vx;
    ny = o->y + o->vy;
    dir = o->vx;
    if ((nx >> 8) - 8 < 0) {
        nx = 0x800;
        flags = 0x2000;
    }
    if ((nx >> 8) + 8 > (short)gMapPixelWidth) {
        nx = ((short)gMapPixelWidth - 8) << 8;
        flags = (flags & ~0x2000) | 0x1000;
    }
    count = 3;
    do {
        m50 = res = 0;
        SCAN_FLOOR();
        if (a > top) {
            ABS_DIFF(b, bx, px0);
            if ((a - (y0 - 0x20)) * 2 > b + 2) {
                r = buf[15] >= a;
                if ((d = buf[0] >= a) && r) {
                    BUMP
                }
                if (d && !r && dir < 0) {
                    for (i = 14; i >= 0; i--) {
                        if (buf[i] >= a) {
                            break;
                        }
                    }
                    if (i >= 0 && kCeilingSlopeAtLeft[TILE(bx + i, a - 1)]) {
                        nx = (bx + i + 9) << 8;
                        flags = (flags & ~0x1000) | 0x2000;
                        res = 1;
                        goto sw;
                    }
                    res = 3;
                    goto sw;
                } else if (!d && r && dir > 0) {
                    for (i = 1; i < 16; i++) {
                        if (buf[i] >= a) {
                            break;
                        }
                    }
                    if (i < 16 && kCeilingSlopeAtRight[TILE(bx + i, a - 1)]) {
                        nx = ((bx + i) << 8) - 0x701;
                        flags = (flags & ~0x2000) | 0x1000;
                        res = 1;
                        goto sw;
                    }
                    res = 2;
                    goto sw;
                }
            }
            LAND_ON_FLOOR();
        }

        SCAN_CEILING();
        if (a <= top) {
            k = 8;
            b = bx - px0;
            if (b < 0) {
                b = -b;
                k = 2;
            }
            d = lift - o->unk2;
            if (d < 0) {
                d = 0;
            }
            if (d >= 4) {
                d = 3;
            }
            if (flags & 0x4000) {
                flags &= 0x3FFF;
                BUMP
            }
            if (mask & k) {
                if (y0 - a > b * 2 + 3 + d) {
                    BUMP
                }
            } else {
                if ((y0 - a) * 2 > b + 6 + d * 2) {
                    BUMP
                }
            }
            SCAN_HEADROOM();
            flags |= 0x8000;
            ny = (a << 8) - 0xF01;
        }

        SET_WALL_PROBE();
        p = gMapShapes + (top >> 3) * gMapWidth;
        if (kTileColumnMasks[p[bx >> 3]][bx & 7] || kTileColumnMasks[p[(bx >> 3) + gMapWidth]][bx & 7]) {
            res = 3;
        } else {
            x2 = (nx >> 8) + 7;
            if (kTileColumnMasks[p[x2 >> 3]][x2 & 7] || kTileColumnMasks[p[(x2 >> 3) + gMapWidth]][x2 & 7]) {
                res = 2;
            }
        }
    sw:
        if (res == 0) {
            break;
        }
        switch (res) {
        case 2:
            nx = (((bx + 0xF) & 0xFFF8) << 8) - 0x701;
            ny = sny;
            if (nx < 0 || nx < ox - 0x200) {
                flags |= 1;
                count = 0;
            }
            flags = (flags & ~0x2000) | 0x1000;
            break;
        case 3:
            nx = ((bx & 0xFFF8) + 0x10) << 8;
            ny = sny;
            if (nx >= (short)gMapPixelWidth << 8 || nx > ox + 0x200) {
                flags |= 1;
                count = 0;
            }
            flags = (flags & ~0x1000) | 0x2000;
            break;
        }
    } while (--count >= 0);
    hi = 0;
    if (!(flags & 1)) {
        o->x = nx;
        o->y = ny;
        o->unk2 = lift;
        if (flags & 0x8000) {
            top = (ny >> 8) + 0x10;
            sy = top & 7;
            bx = (nx >> 8) - 8;
            sx = bx & 7;
            k = (top >> 3) * gMapWidth + (bx >> 3);
            flags = (flags & ~0xF00) | ((m48 & 0xF) << 8);
            hit = 0;
            if (kTileRowMasks[gMapShapes[k]][sy] & kFootMaskLeft[sx]) {
                hit = gMapAttrs[k];
            }
            if (kTileRowMasks[gMapShapes[k + 1]][sy] && hit < gMapAttrs[k + 1]) {
                hit = gMapAttrs[k + 1];
            }
            if ((kTileRowMasks[gMapShapes[k + 2]][sy] & kFootMaskRight[sx]) && hit < gMapAttrs[k + 2]) {
                hit = gMapAttrs[k + 2];
            }
            sy -= 6;
            if (sy < 0) {
                sy &= 7;
                k -= gMapWidth;
            }
            if ((kTileRowMasks[gMapShapes[k]][sy] & kFootMaskLeft[sx]) && hit < gMapAttrs[k]) {
                hit = gMapAttrs[k];
            }
            if (kTileRowMasks[gMapShapes[k + 1]][sy] && hit < gMapAttrs[k + 1]) {
                hit = gMapAttrs[k + 1];
            }
            if ((kTileRowMasks[gMapShapes[k + 2]][sy] & kFootMaskRight[sx]) && hit < gMapAttrs[k + 2]) {
                hit = gMapAttrs[k + 2];
            }
            hi = hit;
        } else {
            flags &= ~0xF00;
        }
        if (flags & 0x4000) {
            flags = (flags & ~0xC0) | m50;
        } else {
            flags &= ~0xC0;
        }
    }
    return (hi << 16) | (u16)flags;
}

int MapIsRowBlocked16(short x, short y) {
    short i;
    short end;
    short sub;
    short mask;
    u8 *p;

    x -= 8;
    if (y < 0) {
        y = 0;
    }
    if (y > gMapPixelHeight) {
        y = gMapPixelHeight;
    }
    if ((u16)x > (u16)(gMapPixelWidth - 0x10)) {
        return -1;
    }
    i = x & 7;
    sub = y & 7;
    mask = 0xFF << i;
    p = gMapShapes + (x >> 3) + (y >> 3) * gMapWidth;
    end = i | 0x10;
    for (; i < end; i = (i + 8) & ~7, p++) {
        if (end - i < 8) {
            mask &= (0xFF << (end - i)) ^ 0xFF;
        }
        if (kTileRowMasks[*p][sub] & mask) {
            return -1;
        }
        mask = 0xFF;
    }
    return 0;
}

/* q = p + 1 is computed before the first test, so reorg fills that bnez slot with it (not nm = ~m).
   The int t (product) gets tied to (py >> 3) by local-alloc, giving the target's a1. */
u8 kBoxTopRowMask[8];
#define TCOL(p, a, b) (kTileColumnMasks[*(p)][a] | kTileColumnMasks[*(p)][b])

short MapIsBoxBlocked16x32(short x, short y) {
    short s;
    short c;
    short px, py;
    int t;
    u8 m;
    int nm;
    u8 *p;
    u8 *q;

    py = y - 0x10;
    px = x - 8;
    if (py < -0x20) {
        py = -0x20;
    }
    if (py > gMapPixelHeight) {
        py = gMapPixelHeight;
    }
    if ((u16)px > (u16)(gMapPixelWidth - 0x10)) {
        return -1;
    }
    t = py >> 3;
    t *= gMapWidth;
    p = gMapShapes + (px >> 3) + t;
    m = kBoxTopRowMask[py & 7];
    nm = ~m;
    c = s = px & 7;
    do {
    q = p + 1;
    if (TCOL(p, c, 7) & m) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += gMapWidth;
    if (nm & TCOL(p, c, 7)) {
        goto fail;
    }
    if (c != 0) {
        p = q;
        if (TCOL(p, 0, 7) & m) {
            goto fail;
        }
        q = p + 1;
        p += gMapWidth;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += gMapWidth;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += gMapWidth;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += gMapWidth;
        if (nm & TCOL(p, 0, 7)) {
            goto fail;
        }
    }
    p = q;
    c = (s + 0xF) & 7;
    if (TCOL(p, c, 0) & m) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += gMapWidth;
    if (nm & TCOL(p, c, 0)) {
        goto fail;
    }
    } while (0);
    return 0;
fail:
    return -1;
}

short MapCollectRowMasks(short idx, short bx, short h, u8 m0, u8 m1, short n, u8 *out) {
    u8 *ptr[8];
    u8 buf[8];
    u8 *p0;
    u8 *p1;
    u8 a, b, c;
    short i, j, k, t, idx2;

    if (n >= 8) {
        FatalError();
    }
    b = 0;
    a = 0;
    k = bx;
    t = idx;
    p0 = &kTileColumnMasks[gMapShapes[idx]][bx];
    idx2 = idx + gMapWidth * n;
    p1 = &kTileColumnMasks[gMapShapes[idx2]][bx];
    for (i = 1; i < n; i++) {
        buf[i] = 0;
        ptr[i] = &kTileColumnMasks[gMapShapes[idx + gMapWidth * i]][bx];
    }
    for (j = 0; j < h; j++) {
        a |= *p0++;
        b |= *p1++;
        for (i = 1; i < n; i++) {
            buf[i] |= *ptr[i]++;
        }
        if (++k >= 8) {
            k = 0;
            t++;
            idx2++;
            p0 = kTileColumnMasks[gMapShapes[t]];
            p1 = kTileColumnMasks[gMapShapes[idx2]];
            for (i = 1; i < n; i++) {
                ptr[i] = kTileColumnMasks[gMapShapes[t + gMapWidth * i]];
            }
        }
    }
    a &= m0;
    out[0] = a;
    c = 0;
    for (i = 1; i < n; i++) {
        c |= out[i] = buf[i];
    }
    out[n] = b & m1;
    return (u8)(out[n] | (a | c));
}

short MapProbeBox12(int x, int y, u8 *out, short *pos) {
    short px, py;
    short bx, by;
    short h;
    short n, i;
    short idx;

    py = (y >> 8) - 6;
    by = py & 7;
    px = (x >> 8) - 6;
    bx = px & 7;
    if (py < -0xC) {
        py = -0xC;
        by = 4;
    }
    if (py >= gMapPixelHeight) {
        py = gMapPixelHeight;
        by = 0;
    }
    h = by + 0xC;
    if ((u16)px > (u16)(gMapPixelWidth - 0xC)) {
        out[0] = kProbeTopRowMask[by];
        n = ((h | 7) - by) >> 3;
        for (i = 1; i < n; i++) {
            out[i] = 0xFF;
        }
        out[n] = kProbeBottomRowMask[h & 7];
        return -1;
    }
    idx = gMapWidth * (py >> 3) + (px >> 3);
    pos[0] = px;
    pos[1] = py;
    pos[2] = bx;
    pos[3] = by;
    return MapCollectRowMasks(idx, bx, 0xC, kProbeTopRowMask[by], kProbeBottomRowMask[h & 7], h >> 3, out);
}

/* CollideMove12x12: the short `sx` (not an int) for the probed column makes the +5 arm two insns
   before combine, so jump.c keeps the if/else and cse2 cannot skip it: that gives the
   gMapPixelWidth reload. One `hit = 0` per direction (not one per exit) lowers hit's refs below
   the priority of (ny2 >> 8), which fixes the s7/fp order. */
u8 kBitMask[8];
u8 kFeetFirstColMask[8];
u8 kFeetLastColMask[8];
short MapTestPoint(short x, short y);

int CollideMove12x12(Player *o) {
    u8 out[8];
    short pos[4];
    short ty;
    short loop;
    short again;
    int ox, oy;
    int nx, ny, ny2;
    int av;
    short hit, flags, tx;
    short sx;
    short i, j, yy, x3, by;
    int m;
    int prev;
    u8 c;

    loop = 2;
    ox = o->x;
    hit = 0;
    oy = o->y;
    flags = hit;
    nx = ox + o->vx;
    ny = oy + o->vy;
    do {
        again = 1;
        ty = tx = -1;
        if (!MapProbeBox12(nx, ny, out, pos)) {
            o->x = nx;
            o->y = ny;
            return (hit << 16) | (u16)flags;
        }
        if ((u16)((nx >> 8) - 6) > (short)gMapPixelWidth - 0xC) {
            goto check;
        }
        by = pos[3];
        if (flags & 0xC000) {
            flags |= 1;
            return flags;
        }
        prev = 0;
        tx = -1;
        for (i = prev; i < 12; i++) {
            j = by + i;
            m = out[j >> 3] & kBitMask[j & 7];
            if (m) {
                if (tx < 0 && i != 0 && prev == 0) {
                    tx = i - 1;
                }
            } else if (prev && tx < 6) {
                ty = i;
                tx = -1;
            }
            prev = m;
        }
        if (ty < 0) {
            if (tx < 0) {
                goto check;
            }
        } else if (tx >= 0) {
            goto check;
        }
        av = o->vx;
        if (av < 0) {
            av = -av;
        }
        if (ty >= 0) {
            ny2 = (ny & 0xFFFF00) + (ty << 8);
            if (((ny2 >> 8) - (oy >> 8) - 1) * 2 > (av >> 8)) {
                goto check;
            }
            sx = nx >> 8;
            yy = ty + (ny >> 8) - 7;
            if ((MapTestPoint(sx - 6, yy) & 0x7E00) == 0x1E00) {
                goto check;
            }
            if ((MapTestPoint(sx + 5, yy) & 0x7E00) == 0x1C00) {
                goto check;
            }
            ny = ny2;
            flags = (flags & 0x3AFF) | 0x4100;
            hit = 0;
        }
        if (tx >= 0) {
            ny2 = (ny | 0xFF) + ((tx - 11) << 8);
            if (((oy >> 8) - (ny2 >> 8) - 1) * 2 > (av >> 8)) {
                goto check;
            }
            sx = nx >> 8;
            x3 = sx - 6;
            yy = tx + (ny >> 8) - 5;
            if ((MapTestPoint(x3, yy) & 0x7E00) == 0x1A00) {
                goto check;
            }
            if ((MapTestPoint(sx + 5, yy) & 0x7E00) == 0x1800) {
                goto check;
            }
            ny = ny2;
            flags = (flags & 0x3AFF) | 0x8400;
            {
                short px, py, bx, by, idx, s;
                int k;

                px = x3;
                py = (ny2 >> 8) + 0x1B;
                s = bx = px & 7;
                by = py & 7;
                if (py < -0xC) {
                    py = -0xC;
                    by = 4;
                }
                if (py >= gMapPixelHeight) {
                    py = gMapPixelHeight;
                    by = 0;
                }
                idx = gMapWidth * (py >> 3) + (px >> 3);
                m = kFeetFirstColMask[bx];
                for (i = hit = 0; i < 12; i += 8 - s, idx++, m = 0xFF, s = 0) {
                    k = 12 - i;
                    if (k < 8) {
                        m &= kFeetLastColMask[k];
                    }
                    if (m & kTileRowMasks[gMapShapes[idx]][by]) {
                        if (hit < gMapAttrs[idx]) {
                            hit = gMapAttrs[idx];
                        }
                    }
                }
            }
        }
        again = 0;
    check:
        if (again) {
            int x0;

            x0 = nx >> 8;
            if (x0 - 6 < 0) {
                nx = 0x600;
                flags = (flags & 0xFF) | 0x2000;
                continue;
            }
            if ((short)gMapPixelWidth < x0 + 6) {
                nx = ((short)gMapPixelWidth - 6) << 8;
                flags = (flags & 0xFF) | 0x1000;
                continue;
            }
            yy = 0;
            c = 0;
            if (ty >= 0 && tx < 0) {
                if (o->vx < 0) {
                    sx = (nx >> 8) - 6;
                } else {
                    sx = (nx >> 8) + 5;
                }
                yy = ty + (ny >> 8) - 7;
                if ((u16)sx < gMapPixelWidth && (u16)yy < (u16)gMapPixelHeight) {
                    c = (MapTestPoint(sx, yy) >> 8) & 0x7F;
                }
            }
            if (ty < 0 && tx >= 0) {
                if (o->vx < 0) {
                    sx = (nx >> 8) - 6;
                } else {
                    sx = (nx >> 8) + 5;
                }
                yy = tx + (ny >> 8) - 5;
                if ((u16)sx < gMapPixelWidth && (u16)yy < (u16)gMapPixelHeight) {
                    c = (MapTestPoint(sx, yy) >> 8) & 0x7F;
                }
            }
            if (o->vx < 0) {
                if ((c & 0xFA) == 0x1A) {
                    c = kTileRowMasks[c][yy & 7];
                    for (i = 0; i < 8; i++) {
                        if (!(c & kBitMask[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (tx >= 0) {
                        j = i + (11 - tx) / 2;
                    }
                    if (ty >= 0) {
                        j = i + ty / 2;
                    }
                    if ((i ^ j) & 0xFFF8) {
                        i = (i & ~7) + 8;
                    } else {
                        i = j;
                    }
                    nx = ((nx - 0x600) & 0xFFF800) + ((i + 6) << 8);
                    if ((ox & 0xFFFF00) + 0x300 < nx) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x2800;
                } else {
                    nx = ((nx - 0x600) & 0xFFF800) + 0xE00;
                    if ((ox & 0xFFFF00) + 0x100 < nx) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x2000;
                }
                hit = 0;
            } else {
                if ((c & 0xFA) == 0x18) {
                    c = kTileRowMasks[c][yy & 7];
                    for (i = 7; i >= 0; i--) {
                        if (!(c & kBitMask[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (tx >= 0) {
                        j = i - (11 - tx) / 2;
                    }
                    if (ty >= 0) {
                        j = i - ty / 2;
                    }
                    if (((i + 1) ^ (j + 1)) & 0xFFF8) {
                        i = ((i + 1) & ~7) - 1;
                    } else {
                        i = j;
                    }
                    nx = ((nx + 0x500) & 0xFFF800) + ((i - 5) << 8) + 0xFF;
                    if (nx < (ox & 0xFFFF00) - 0x300) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x1200;
                } else {
                    nx = ((nx + 0x500) & 0xFFF800) - 0x501;
                    if (nx < (ox & 0xFFFF00) - 0x100) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x1000;
                }
                hit = 0;
            }
        }
    } while (--loop != -1);
    flags |= 1;
    return flags;
}
