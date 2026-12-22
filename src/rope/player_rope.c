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
INCLUDE_ASM("asm/nonmatchings/rope/player_rope", PlayerUpdateRope);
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
INCLUDE_RODATA("asm/nonmatchings/rope/player_rope", kRopeErrorText);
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
