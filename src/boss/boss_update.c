#include "common.h"

/* object type descriptor (0x3C bytes) */
typedef struct ObjDef {
    short unk0;
    short unk2;             /* 0x02: sprite set index */
    int unk4;
    void (*unk8)(struct Obj *);  /* 0x08 */
    char padC[0x1E];
    short unk2A;            /* 0x2A */
    char pad2C[0xC];
    short unk38;            /* 0x38 */
    short unk3A;
} ObjDef;

typedef struct Obj {
    unsigned short unk0;    /* 0x00 */
    short pad2;
    int unk4;               /* 0x04 */
    int unk8;               /* 0x08 */
    int unkC;               /* 0x0C */
    int unk10;              /* 0x10 */
    int unk14;              /* 0x14 */
    short unk18;            /* 0x18 */
    short unk1A;            /* 0x1A */
    short unk1C;            /* 0x1C */
    short unk1E;            /* 0x1E */
    short unk20;            /* 0x20 */
    short unk22;            /* 0x22 */
    short unk24;            /* 0x24 */
    short unk26;            /* 0x26 */
    struct ObjDef *unk28;   /* 0x28 */
    short unk2C;            /* 0x2C */
    short unk2E;            /* 0x2E */
    short unk30;            /* 0x30 */
    short unk32;            /* 0x32 */
} Obj;

typedef struct {
    short a, b, c, d;
} Quad;

typedef struct {
    short x, y, w, h;
    unsigned short u, v;
    short tpage;
    unsigned short clut;
} SprDef;

short gPerchPointCount;
short gDrawBufferIndex;           /* current buffer index */
extern Quad gPerchPoints[];
extern SprDef gSpriteDefs[];
extern short gDoorLayerScrollX[];  /* camera x */
extern short gDoorLayerScrollY[];  /* camera y */
extern short gCameraCenterX[];
extern short gCameraCenterY[];

void *SpriteDraw(void *ot, short x, short y, short flags, SprDef *d);
void SetShadeTex(void *p, int abe);
void *SpriteDrawRotatedScaled(void *ot, short x, short y, short flags, SprDef *d, short ang, short sc);
void SoundPlaySe(short id);
void PlayerAddScore(void *p, short a);
int MathAtan2(int dx, int dy);

extern short kSinTable[];  /* sine table */
extern char gPlayer[];   /* player */
extern short gWaterLevel;    /* water level */

int CollideMove16x32(Obj *o);
void ObjectKill(Obj *o);
short ObjectFallAndMove(Obj *o);
short ObjectMoveAndLand(Obj *o);

/* ordering-table slot of the current buffer; as an inline helper the
 * symbol+slot offset stays unfolded (lui/addiu sym; addiu pri*4) */
static inline unsigned int *OtSlotCurrent(short pri) {
    return &gOrderingTables[gDrawBufferIndex].ot[pri];
}

int ObjectRandom(void);
void TadpoleUpdateCommon(Obj *o, short mode);

extern short gBossDefeated;
short gMapWidth;           /* map width */
unsigned char *gMapShapes;  /* collision map */
unsigned char *gMapAttrs;

void DropFishUpdateStunnedUnused(Obj *o) {
    o->unk2E = 0;
    o->unk32 = 0;
    ObjectUpdateStunned(o);
}

void PerchResetPoints(void) {
    short i;

    gPerchPointCount = 3;
    for (i = 0; i < 3; i++) {
        gPerchPoints[i].a = 0;
        gPerchPoints[i].b = 0;
        gPerchPoints[i].c = -12;
        gPerchPoints[i].d = 0;
    }
}

short PerchAddPoint(short a, short b, short c, short d) {
    if (gPerchPointCount >= 0x20) {
        return 1;
    }
    gPerchPoints[gPerchPointCount].a = a;
    gPerchPoints[gPerchPointCount].b = b;
    gPerchPoints[gPerchPointCount].c = c;
    gPerchPoints[gPerchPointCount].d = d;
    gPerchPointCount++;
    return gPerchPointCount - 1;
}

void BirdStartFlapping(Obj *o) {
    o->unk30 = (ObjectRandom() & 0x1FF) - 0x100;
    o->unk2E = (ObjectRandom() & 0x3F) + 0x5A;
    o->unk2C = (o->unk2C & ~7) | 1;
}

void BirdStepDepthToZero(Obj *o) {
    int v = o->unk32;

    if (v != 0) {
        if (v >= 0) {
            v--;
        } else {
            v++;
        }
        o->unk32 = v;
    }
}

void TadpoleDraw(Obj *o) {
    SprDef *p;
    short x, y;
    unsigned char *prim;
    short v;
    int cy;

    p = &gSpriteDefs[o->unk28->unk2];
    x = ((o->unk4 >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->unk8 >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    prim = SpriteDraw(OtSlotCurrent(32), x, y, o->unk0, &p[(o->unk1C >> 8) + 1]);
    if (prim != 0 && (o->unk2C & 7) == 2) {
        v = o->unk30 - 0x20;
        if (v < 0) {
            v = 0;
        }
        SetShadeTex(prim, 0);
        prim[4] = v - 0x80;
        prim[5] = -0x80 - v / 2;
        prim[6] = -0x80 - v;
    }
}

INCLUDE_RODATA("asm/nonmatchings/boss/boss_update", kLadderTilePattern);

extern u16 kTadpoleSpitFrames[];
extern u16 kTadpoleChargeSpeed[];
extern short kTadpoleLastPhase[];
void *ObjectSpawnChild(int x, int y, int id, int flags);

/* same as ObjectNoGroundAhead (code_8002F20C), inlined here */
static inline int ObjectNoGroundAheadInline(Obj *o, short dx) {
    int x; short col; short idx; x = o->unk4 >> 11; if (o->unk0 & 1) col = x - dx; else col = x + dx; if ((u16)col < (u16)gMapWidth) { idx = col + ((o->unk8 >> 11) + 8) * gMapWidth; for (col = 0; col < 8; col++) { if (gMapShapes[idx]) break; idx -= (u16)gMapWidth; } if (col < 8) goto found; } return 1; found: return 0;
}

void TadpoleUpdateCommon(Obj *o, short mode) {
    char *pl;
    u16 flags;
    int vy;
    u16 v;

    pl = gPlayer;
    flags = o->unk0;
    vy = o->unk10;
    switch (o->unk2C & 0xF) {
    case 0:
    case 4:
        o->unkC = 0;
        if (o->unk0 & 2) {
            if (--o->unk2E <= 0) {
                o->unk2E = 0;
                o->unk30 = 0;
                o->unk2C++;
            }
        }
        o->unk1C = 0x600;
        break;
    case 1:
        if (o->unk0 & 2) {
            if (o->unk2E == 0 && ++o->unk30 >= 4 && (o->unk2C & 0xF0)) {
                o->unk0 ^= 2;
                o->unk2C = (o->unk2C & 0xFFF0) | 2;
                o->unk2E = kTadpoleSpitFrames[(o->unk2C >> 4) & 0xF];
                break;
            }
            if (++o->unk2E >= 0x1E) {
                if (o->unk1A == 5) {
                    o->unk2E = 0;
                    o->unk30 = 0;
                    o->unk2C = (o->unk2C & 0xFFF0) | 3;
                    break;
                }
                o->unkC = (o->unk0 & 1) ? -0x180 : 0x180;
                o->unk10 = -0x800;
                o->unk2E = 6;
            } else {
                o->unkC = 0;
            }
            o->unk1C = 0x600;
        } else if (o->unk2E != 0) {
            o->unk2E--;
            o->unk1C = 0x700;
        } else {
            o->unk1C = 0x800;
        }
        break;
    case 2:
        o->unkC = 0;
        if (--o->unk2E == 0) {
            o->unk2E = 0x3C;
            o->unk2C &= 0xFFF0;
            break;
        }
        if ((o->unk2E & 0x1F) == 0) {
            if (ObjectSpawnChild(o->unk4, o->unk8, o->unk22 + 1, (o->unk0 ^ 1) & 1)) {
                SoundPlaySe(0x1D);
            }
        }
        o->unk1C = (o->unk2E & 8) ? 0x900 : 0xA00;
        break;
    case 3:
        switch (o->unk30) {
        case 0:
        default:
            if (++o->unk2E < 10) {
                o->unkC = 0;
            } else {
                o->unk2E = 0;
                o->unk30++;
            }
            break;
        case 1:
            o->unkC = (o->unk0 & 1) ? -0x180 : 0x180;
            if (++o->unk2E >= 0x14) {
                o->unk2E = 0;
                o->unk30++;
            }
            o->unk1C += 0x20;
            if (o->unk1C >= 0x600) {
                o->unk1C &= 0xFF;
            }
            break;
        case 2:
            o->unkC = (o->unk0 & 1) ? 0x180 : -0x180;
            if (++o->unk2E >= 0x14) {
                o->unk2E = 0x5A;
                o->unk1C = 0x600;
                o->unk2C = (o->unk2C & 0xFFF0) | 4;
                o->unk0 ^= 1;
                o->unk2C += 0x10;
                break;
            }
            o->unk1C -= 0x20;
            if (o->unk1C < 0) {
                o->unk1C = (o->unk1C & 0xFF) | 0x500;
            }
            break;
        }
        break;
    case 5:
        { int s; v = kTadpoleChargeSpeed[(unsigned char)o->unk2C >> 4]; if (o->unk0 & 1) s = -(short)v; else s = (short)v; o->unkC = s; }
        if (ObjectNoGroundAheadInline(o, 4)) {
            if ((o->unk2C & 0xF0) >= kTadpoleLastPhase[mode]) {
                o->unk2C = (o->unk2C & 0xFFF0) | 7;
                o->unk2E = 0x1E;
            } else {
                o->unk2C++;
                o->unk2E = 0x78;
            }
        }
        o->unk1C += (short)kTadpoleChargeSpeed[(unsigned char)o->unk2C >> 4] >> 3;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        break;
    case 6:
        o->unkC = 0;
        if (--o->unk2E == 0) {
            o->unk2E = 0;
            o->unk30 = 0;
            o->unk0 ^= 1;
            o->unk2C = (o->unk2C & 0xFFF0) | 1;
        }
        o->unk1C = 0x600;
        break;
    case 7:
        if (o->unk0 & 2) {
            o->unkC = 0;
            if (--o->unk2E == 0) {
                o->unkC = (o->unk0 & 1) ? -0x200 : 0x200;
                o->unk10 = -0x800;
                PlayerAddScore(pl, o->unk28->unk2A);
                o->unk2E = 6;
                gBossDefeated++;
            }
            o->unk1C = 0x600;
        } else if (o->unk2E != 0) {
            o->unk2E--;
            o->unk1C = 0x700;
        } else {
            o->unk1C = 0x800;
        }
        break;
    }
    ObjectFallAndMove(o);
    if ((o->unk0 & 2) && !(flags & 2) && vy >= 0x200) {
        SoundPlaySe(0x1F);
    }
}

void ObjectSplashAtWater(Obj *o, int y, int a);

void FrogUpdate(Obj *o) {
    int y;
    int vy;
    int d;
    int r;
    short t;
    u16 st;

    st = o->unk2C;
    if (o->unk2C & 0x8000) {
        if (o->unk2C < -0x7FF0) {
            o->unk1C = (-0x7FF1 - st) * 32 + 0x100;
            if (o->unkC != 0) {
                if (o->unkC >= 0) {
                    o->unkC -= 16;
                    if (o->unkC < 0) {
                        o->unkC = 0;
                    }
                } else {
                    o->unkC += 16;
                    if (o->unkC >= 0) {
                        o->unkC = 0;
                    }
                }
            }
            if (--o->unk2C == 0x7FFF) {
                o->unk2C = 0x40;
                o->unk2E = 0;
                o->unk30 = 0;
                o->unk0 &= ~0x1000;
            }
        } else {
            o->unk1C = 0;
            if ((o->unk8 >> 8) >= gWaterLevel) {
                o->unk2C = -0x7FE0;
            } else if (o->unk0 & 2) {
                if (--o->unk2C >= -0x7FF0) {
                    t = o->unk2C + 0x7FF0;
                    o->unk10 = -(t << 6) - 0x100;
                } else {
                    o->unkC = 0;
                }
            }
        }
    } else {
        if (++o->unk30 > 0x708) {
            ObjectKill(o);
            return;
        }
        y = o->unk8;
        vy = o->unk10;
        if (!(o->unk0 & 2)) {
            if ((y >> 8) >= gWaterLevel) {
                d = y - (gWaterLevel << 8) - 0x1800;
                if (d >= 0x800) {
                    d = 0x800;
                }
                if (d < -0x1000) {
                    d = -0x1000;
                }
                o->unk10 = vy - (d >> 6);
                if (o->unk10 >= -0x400 && o->unk10 < -0x200) {
                    o->unk10 = -0x200;
                }
                if (o->unk10 > 0x200) {
                    o->unk10 = 0x200;
                }
                if (vy >= 0) {
                    if (o->unk10 < 0) {
                        if (o->unkC == 0 || (u16)ObjectRandom() < 0x3000) {
                            o->unk0 ^= 1;
                        }
                        o->unkC = (o->unk0 & 1) ? -0x200 : 0x200;
                        o->unk2E = 0x14;
                    }
                }
                if (vy < 0) {
                    if (o->unk10 >= 0 && (u16)ObjectRandom() < 0x6000) {
                        o->unk10 = -0x480;
                    }
                }
                if (o->unkC != 0) {
                    if (o->unkC >= 0) {
                        o->unkC -= 4;
                        if (o->unkC < 0) {
                            o->unkC = 0;
                        }
                    } else {
                        o->unkC += 4;
                        if (o->unkC >= 0) {
                            o->unkC = 0;
                        }
                    }
                }
                if (o->unk2E != 0) {
                    o->unk2E--;
                    o->unk1C = 0xA00;
                } else {
                    o->unk1C = 0x900;
                }
                if (ObjectMoveAndLand(o)) {
                    ObjectKill(o);
                    return;
                }
            } else {
                o->unk1C = 0x700;
                if (o->unk10 < -0xFF) {
                    o->unk1C = 0x600;
                }
                if (o->unk10 >= 0x100) {
                    o->unk1C = 0x800;
                }
                if (ObjectFallAndMove(o)) {
                    ObjectKill(o);
                    return;
                }
            }
            if (o->unk10 > 0x200) {
                ObjectSplashAtWater(o, y, 2);
            }
            return;
        }
        if (--o->unk2C >= 0) {
            o->unk10 = 0;
            o->unkC = 0;
            d = o->unk2C & 0x1F;
            if (d >= 0x10) {
                if (d == 0x1F) {
                    SoundPlaySe(0x1E);
                }
                o->unk1C = (o->unk2C & 4) ? 0x400 : 0x500;
            } else {
                o->unk1C = 0x300;
            }
        } else {
            r = ObjectRandom();
            t = ((u16)r >= 0x4000) ? 0x10 : 0x60;
            o->unk2C = t;
            if ((r & 0xFF) < 0x40) {
                o->unk0 ^= 1;
            }
            o->unkC = (o->unk0 & 1) ? -0x180 : 0x180;
            o->unk10 = -0x500;
            o->unk1C = 0x600;
        }
    }
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

typedef struct {
    short v[24];
} Pat24;

extern Pat24 kLadderTilePattern;
extern short gSpritePacketPos;
extern short gSpritePackets[][0x200];
void SetSprt(void *p);
void SetSemiTrans(void *p, int abr);
unsigned short GetClut(int x, int y);
void AddPrim(void *ot, void *p);
unsigned short GetTPage(int tp, int abr, int x, int y);
void SetDrawMode(void *p, int dfe, int dtd, int tpage, void *tw);

void ExitLadderDraw(Obj *o) {
    short cols[8];
    Pat24 tbl;
    short idx, n, y8;
    short i, k, j, m, l, start;
    short bl, len, best;
    short sy, h;
    short x;
    SPRT *s;

    tbl = kLadderTilePattern;
    idx = (o->unk8 >> 11) * gMapWidth + (o->unk4 >> 11) - 1;
    n = o->unk2C >> 3;
    if (n != 0) {
        n++;
    }
    x = ((o->unk4 >> 8) - gCameraCenterX[0]) * 60 / 64 + 0x96;
    y8 = o->unk8 >> 8;
    if ((u16)(x + 0x20) >= 0x160) {
        return;
    }
    i = 0;
    while (n != 0) {
        start = i;
        for (k = 0; k < 8 && i < n; k++, i++, idx += gMapWidth) {
            cols[k] = 2;
            if (i == n - 1) {
                cols[k] = 3;
            }
            if (i == 0) {
                cols[k] = 1;
            }
            cols[k] |= (i & 1) << 2;
            if (gMapShapes[idx - gMapWidth]) {
                cols[k] |= 8;
            }
            if (gMapShapes[idx]) {
                cols[k] = 0;
            }
        }
        for (j = 0; j < k; j += len) {
            bl = 0;
            best = 0;
            for (m = 0; m < 24; m++) {
                if (cols[j] == 0 || cols[j] == tbl.v[m]) {
                    for (l = 1; m + l < 24 && start + l < n; l++) {
                        if (cols[j + l] == 0) {
                            l++;
                            break;
                        }
                        if (cols[j + l] != tbl.v[m + l]) {
                            break;
                        }
                    }
                    if (start + j + l < n && l >= 2) {
                        l &= ~1;
                    }
                    if (bl < l) {
                        bl = l;
                        best = m;
                    }
                }
            }
            len = bl;
            if (len != 0) {
                if (cols[j] == 0) {
                    j++;
                    bl--;
                }
                if (bl != 0 && cols[j + bl - 1] == 0) {
                    bl--;
                }
            }
            sy = (y8 - gCameraCenterY[0]) * 60 / 64 + (short)((start + j) * 15 / 2 + 0x70);
            if (bl != 0) {
                h = (bl * 15 + 1) / 2;
                if (sy + h >= 0 && sy < 0xE0) {
                    if ((unsigned)(gSpritePacketPos + 10) <= 0x200) {
                        {
                            int p = (int)&gSpritePackets[0][gSpritePacketPos];
                            s = (SPRT *)(int)gDrawBufferIndex;
                            s = (SPRT *)((int)s << 10);
                            s = (SPRT *)((int)s + p);
                        }
                        gSpritePacketPos = gSpritePacketPos + 10;
                        SetSprt(s);
                        SetShadeTex(s, 1);
                        SetSemiTrans(s, 0);
                        s->x0 = x;
                        s->y0 = sy;
                        s->w = 0x14;
                        s->h = h;
                        s->u0 = 0x66;
                        s->v0 = best * 15 / 2;
                        s->clut = GetClut(0xB0, 0x1E2);
                        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[32], s);
                    }
                }
            }
            if (len == 0) {
                return;
            }
        }
        if (i >= n) {
            break;
        }
    }
    {
        if ((unsigned)(gSpritePacketPos + 6) <= 0x200) {
            {
                int p = (int)&gSpritePackets[0][gSpritePacketPos];
                s = (SPRT *)(int)gDrawBufferIndex;
                s = (SPRT *)((int)s << 10);
                s = (SPRT *)((int)s + p);
            }
            gSpritePacketPos = gSpritePacketPos + 6;
            SetDrawMode(s, 0, 0, GetTPage(0, 0, 0x240, 0), 0);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[32], s);
        }
    }
}

Obj *ObjectSpawnInPuff(int x, int y, short type);

void ExitLadderUpdate(Obj *o) {
    short t;
    short idx;

    if (gBossDefeated != 0 && o->unk2C < o->unk30) {
        o->unk2C++;
        if ((o->unk2C & 7) == 7) {
            t = o->unk2C >> 3;
            idx = ((o->unk8 >> 11) + t) * gMapWidth + (o->unk4 >> 11) - 1;
            if (gMapShapes[idx] == 0 && gMapShapes[idx + 1] == 0) {
                gMapAttrs[idx] = 1;
                gMapAttrs[idx + 1] = 0;
                ObjectSpawnInPuff(o->unk4, o->unk8 + ((t + 1) << 11), 0);
            }
        }
    }
}


extern short kLeggedBarrelScript[];  /* animation script: (state, frames) pairs */
extern short gEnemyLoad;
void *ObjectSpawnChild(int x, int y, int id, int flags);

/* the walk-cycle tail is duplicated in every state of the original
 * (only the final unk1C store is cross-jumped), so it is a macro */
#define WALK_ANIM(o)                                        \
    if (!((o)->unk30 & 0xF)) {                              \
        (o)->unk1C = 0xF00;                                 \
    } else {                                                \
        if ((o)->unkC > 0) {                                \
            (o)->unk0 &= ~1;                                \
        }                                                   \
        if ((o)->unkC < 0) {                                \
            (o)->unk0 |= 1;                                 \
        }                                                   \
        (o)->unk1C += 0x30;                                 \
        if ((o)->unk1C < 0x900) {                           \
            (o)->unk1C = ((o)->unk1C & 0xFF) | 0xE00;       \
        }                                                   \
        if ((o)->unk1C >= 0xF00) {                          \
            (o)->unk1C = ((o)->unk1C & 0xFF) | 0x900;       \
        }                                                   \
    }

#define FRICTION(o, d)                                      \
    if ((o)->unkC >= 0) {                                   \
        (o)->unkC -= (d);                                   \
        if ((o)->unkC < 0) {                                \
            (o)->unkC = 0;                                  \
        }                                                   \
    } else {                                                \
        (o)->unkC += (d);                                   \
        if ((o)->unkC >= 0) {                               \
            (o)->unkC = 0;                                  \
        }                                                   \
    }

#define APPROACH(o, lim)                                    \
    if ((o)->unkC >= (lim)) {                               \
        (o)->unkC -= 0x60;                                  \
        if ((o)->unkC < (lim)) {                            \
            (o)->unkC = (lim);                              \
        }                                                   \
    } else {                                                \
        (o)->unkC += 0x60;                                  \
        if ((o)->unkC >= (lim)) {                           \
            (o)->unkC = (lim);                              \
        }                                                   \
    }

void LeggedBarrelRunScript(Obj *o) {
    short st;
    short i;
    int lim;

    if (o->unk0 & 2) {
        o->unk30 = (o->unk30 & 0xFFF0) + 7;
    } else if (o->unk30 & 0xF) {
        o->unk30--;
    }
    i = o->unk2C;
    if (o->unk2E > 0 && --o->unk2E == 0) {
        o->unk2C = (i += 2);
        o->unk2E = kLeggedBarrelScript[i + 1];
    }
    st = kLeggedBarrelScript[i];
    if (st < 4 || st == 15) {
        if (o->unk0 & 2) {
            FRICTION(o, 0x40);
        }
        if (o->unk30 & 0xF) {
            switch (st) {
            case 0:
            default:
                o->unk1C = 0;
                break;
            case 1:
                o->unk1C += 0x40;
                if (o->unk1C < 0x500) {
                    o->unk1C = 0x500;
                }
                if (o->unk1C > 0x800) {
                    o->unk1C = 0x800;
                }
                break;
            case 15:
                if (gEnemyLoad != 0 && o->unk2E < 4) {
                    o->unk2E = 4;
                }
                /* fallthrough */
            case 2:
                o->unk1C -= 0x40;
                if (o->unk1C < 0x500) {
                    o->unk1C = 0;
                }
                if (o->unk1C > 0x800) {
                    o->unk1C = 0x800;
                }
                break;
            case 3:
                o->unk1C += 0x30;
                if (o->unk1C < 0x100) {
                    o->unk1C = (o->unk1C & 0xFF) | 0x400;
                }
                if (o->unk1C >= 0x500) {
                    o->unk1C = (o->unk1C & 0xFF) | 0x100;
                }
                if ((o->unk2E & 0x1F) == 0x10) {
                    if (ObjectSpawnChild(o->unk4, o->unk8, 9, 0)) {
                        SoundPlaySe(0x1B);
                    }
                }
                break;
            }
        } else {
            o->unk1C = 0xF00;
        }
    } else if (st == 4) {
        if (o->unk0 & 2) {
            lim = -0x200;
            APPROACH(o, lim);
        }
        WALK_ANIM(o);
    } else if (st == 5) {
        if (o->unk0 & 2) {
            lim = 0x200;
            APPROACH(o, lim);
        }
        WALK_ANIM(o);
    } else if (st == 6) {
        if (o->unk0 & 2) {
            o->unkC = -0x200;
            o->unk10 = -0x400;
        }
        WALK_ANIM(o);
    } else if (st == 7) {
        if (o->unk0 & 2) {
            o->unkC = 0x200;
            o->unk10 = -0x400;
        }
        WALK_ANIM(o);
    } else if (st == 8) {
        if (o->unk0 & 2) {
            o->unkC = -0x200;
            o->unk10 = -0x600;
        }
        WALK_ANIM(o);
    } else if (st == 9) {
        if (o->unk0 & 2) {
            o->unkC = 0x200;
            o->unk10 = -0x600;
        }
        WALK_ANIM(o);
    } else if (st == 10) {
        if (o->unk0 & 2) {
            o->unkC = -0x100;
            o->unk10 = -0x800;
            o->unk30 |= 0x8000;
        }
        WALK_ANIM(o);
    } else if (st == 11) {
        if (o->unk0 & 2) {
            o->unkC = 0x100;
            o->unk10 = -0x800;
            o->unk30 |= 0x8000;
        }
        WALK_ANIM(o);
    } else if (st == 12) {
        if (o->unk0 & 2) {
            o->unk10 = -0x400;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->unk30 & 0xF) {
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0xF00;
        }
    } else if (st == 13) {
        if (o->unk0 & 2) {
            o->unk10 = -0x600;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->unk30 & 0xF) {
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0xF00;
        }
    } else if (st == 14) {
        if (o->unk0 & 2) {
            o->unk10 = -0x800;
            o->unk30 |= 0x8000;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->unk30 & 0xF) {
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0xF00;
        }
    }
    if (o->unk10 >= 0) {
        o->unk30 &= 0x7FFF;
    }
    o->unk10 = (o->unk30 & 0x8000) ? o->unk10 + 0x24 : o->unk10 + 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
}

extern Obj gObjects[];    /* object pool, 16 used here */
extern unsigned short gPlayerGroundType[];
extern short gSquidTurnHistory[];
extern short gEnemyLoad;
short gMapPixelWidth;
short gMapPixelHeight;
/* (short x, short y); no prototype in scope here: the target's calls pass the
 * ints without the sign extension a prototype would give */
int MapTestBox4();
void ObjectVanish(Obj *o);

void SquidSwarmUpdate(Obj *o) {
    Obj *p;
    Obj *e;
    Obj *q;
    short kind;
    short i;
    int best;
    int x, y;

    kind = o->unk2C & 0xF000;
    switch (kind) {
    case -0x1000:
        if (gPlayerGroundType[0] == 5 || gPlayerGroundType[0] == 6) {
            o->unk2C &= 0xFFF;
        }
        return;
    case 0:
    case 0x1000:
    case 0x2000:
        break;
    default:
        return;
    }
    if ((o->unk2C & 0xFFF) < 6) {
        if (--o->unk2E == 0) {
            o->unk2E = 0x14;
            p = ObjectSpawnInPuff(o->unk4, o->unk8, (o->unk22 + 1) | 0x8000);
            if (p != 0) {
                SoundPlaySe(0x1C);
                switch (kind) {
                case 0:
                case 0x1000:
                    if ((o->unk2C & 0xFFF) == 0) {
                        gSquidTurnHistory[0] = p->unk2E;
                        o->unk30 = p - gObjects;
                    } else {
                        p->unk2E = gSquidTurnHistory[0];
                    }
                    break;
                case 0x2000:
                    p->unk2E += 0xE0 + (o->unk2C & 0xFFF) * 0xC0;
                    o->unk30 = o - gObjects;
                    break;
                }
                p->unk2C = (kind | 1) | (o->unk2C << 8);
            }
            o->unk2C++;
            if ((o->unk2C & 0xFFF) < 6) {
                o->unk2E = 0x14;
            } else {
                o->unk2C |= 0xFFF;
            }
        }
    }
    if (o->unk30 < 0) {
        return;
    }
    p = &gObjects[o->unk30];
    if (p != o) {
        if (!(((short)p->unk0 & 0x8000) && ((p->unk22 == 6 && p->unk32 != 0) || p->unk22 == o->unk22 + 1)
              && (p->unk2C & 0xFF00) == kind && p->unk24 == 0)) {
            best = 0x1000;
            q = p;
            for (i = 0; i < 16; i++) {
                e = &gObjects[i];
                if (((short)e->unk0 & 0x8000) && ((e->unk22 == 6 && e->unk32 != 0) || e->unk22 == o->unk22 + 1)
                    && (e->unk2C & 0xF000) == kind && e->unk24 == 0 && (e->unk2C & 0xF00) < best) {
                    best = e->unk2C & 0xF00;
                    q = e;
                }
            }
            if (best < 0x1000) {
                q->unk2C &= 0xF0FF;
                o->unk30 = q - gObjects;
            }
        } else if ((o->unk2C & 0xFFF) >= 6) {
            x = p->unk4 >> 8;
            if (x >= 8 && x < gMapPixelWidth - 8) {
                y = p->unk8 >> 8;
                if (y >= 8 && y < gMapPixelHeight - 8 && !MapTestBox4(x, y)) {
                    o->unk4 = p->unk4;
                    o->unk8 = p->unk8;
                }
            }
        }
    }
    if (gEnemyLoad == 0) {
        if (kind >= 0x2000) {
            PlayerAddScore(gPlayer, o->unk28->unk2A);
            gBossDefeated++;
            ObjectVanish(o);
        } else {
            o->unk2E = 0xF0;
            o->unk30 = -1;
            o->unk2C = (o->unk2C + 0x1000) & 0xF000;
        }
    }
}

extern unsigned short gPlayerCatchProgress;
void ObjectDrawStunStars(Obj *o, short a, short b);
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SprDef *d, short a, short sc);

/* `pri` must be a variable: its REG_EQUIV constant is rematerialised
 * (li 0x20; sll; sra) in the join block, folded in the fallthrough one. */
void SquidDraw(Obj *o) {
    SprDef *p;
    short x, y;
    int cy;
    short pri;

    pri = 0x20;
    p = &gSpriteDefs[o->unk28->unk2];
    x = ((o->unk4 >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->unk8 >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            ObjectDrawStunStars(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                SpriteDrawRotatedScaled(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, o->unk0, p, 0, 0xC00);
            } else {
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, o->unk0, p, (short)gPlayerCatchProgress >> 5, 0xC00);
            }
        }
    } else {
        SpriteDrawRotatedScaled(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, o->unk0, &p[(o->unk1C >> 8) + 1], MathAtan2(o->unkC, o->unk10), 0xC00);
    }
}

extern short kSquidSwimFrames[];
short MathLength2D(int vx, int vy);

void SquidUpdate(Obj *o) {
    short kind;
    short sp;
    short c;
    short s;
    short d;
    Obj *pl;

    kind = o->unk2C & 0xF000;
    switch (kind) {
    case 0:
    case 0x1000:
    case 0x2000:
        if (o->unk30 == 0) {
            switch (kind) {
            case 0:
                if (o->unk2C & 0xF00) {
                    o->unk32 = gSquidTurnHistory[o->unk2C & 0x3F];
                } else {
                    pl = (Obj *)gPlayer;
                    gSquidTurnHistory[o->unk2C & 0x3F] = o->unk32 = MathAtan2(
                        (pl->unk4 - o->unk4) >> 8,
                        (pl->unk8 - o->unk8) >> 8);
                }
                if ((o->unk2C & 0x3F) < 0x1F) {
                    o->unk2C++;
                } else {
                    o->unk2C &= 0xFFC0;
                }
                break;
            case 0x1000:
                if (o->unk2C & 0xF00) {
                    o->unk32 = gSquidTurnHistory[o->unk2C & 0x3F];
                } else {
                    pl = (Obj *)gPlayer;
                    gSquidTurnHistory[o->unk2C & 0x3F] = o->unk32 = ((o->unk2E - MathAtan2(
                        (pl->unk4 - o->unk4) >> 8,
                        (pl->unk8 - o->unk8) >> 8)) & 0x200) ? 8 : -8;
                }
                if ((o->unk2C & 0x3F) < 0x1F) {
                    o->unk2C++;
                } else {
                    o->unk2C &= 0xFFC0;
                }
                break;
            case 0x2000:
                pl = (Obj *)gPlayer;
                o->unk32 = ((o->unk2E - MathAtan2(
                    (pl->unk4 - o->unk4) >> 8,
                    (pl->unk8 - o->unk8) >> 8)) & 0x200) ? 8 : -8;
                break;
            }
        }
        o->unk30 += 0xE;
        if (o->unk30 >= 0x480) {
            o->unk30 = 0;
        }
        if (o->unk30 < 0x80) {
            o->unk1C = (o->unk30 / 64) << 8;
            o->unkC = o->unkC * 15 / 16;
            o->unk10 = o->unk10 * 15 / 16;
        } else {
            if (o->unk30 < 0x8E) {
                SoundPlaySe(0x20);
            }
            o->unk1C = kSquidSwimFrames[(o->unk30 - 0x80) * 18 / 1024];
            if (o->unk30 < 0x1C0) {
                c = kSinTable[o->unk2E & 0x3FF] * 5 / 8;
                s = kSinTable[(o->unk2E - 0x100) & 0x3FF] * 5 / 8;
                o->unkC = c - (o->unkC - c) / 16;
                o->unk10 = s - (o->unk10 - s) / 16;
                switch (kind) {
                case 0:
                    if (o->unk32 != o->unk2E) {
                        d = (o->unk32 - o->unk2E) & 0x200;
                        if (d) {
                            o->unk2E -= 12;
                        } else {
                            o->unk2E += 12;
                        }
                        if ((d ^ (o->unk32 - o->unk2E)) & 0x200) {
                            o->unk2E = o->unk32;
                        }
                    }
                    break;
                case 0x1000:
                case 0x2000:
                    o->unk2E += o->unk32;
                    break;
                }
            } else {
                sp = MathLength2D(o->unkC, o->unk10) - 2;
                if (sp < 0) {
                    sp = 0;
                }
                c = kSinTable[o->unk2E & 0x3FF] * sp / 1024;
                s = kSinTable[(o->unk2E - 0x100) & 0x3FF] * sp / 1024;
                o->unkC += (c - o->unkC) / 16;
                o->unk10 += (s - o->unk10) / 16;
                switch (kind) {
                case 0:
                    if (o->unk32 != o->unk2E) {
                        d = (o->unk32 - o->unk2E) & 0x200;
                        if (d) {
                            o->unk2E -= 12;
                        } else {
                            o->unk2E += 12;
                        }
                        if ((d ^ (o->unk32 - o->unk2E)) & 0x200) {
                            o->unk2E = o->unk32;
                        }
                    }
                    break;
                case 0x1000:
                case 0x2000:
                    o->unk2E += o->unk32 * sp / 1024;
                    break;
                }
            }
        }
        o->unk4 += o->unkC;
        o->unk8 += o->unk10;
        break;
    }
    if (MapTestBox4(o->unk4 >> 8, o->unk8 >> 8)) {
        o->unk0 |= 0x1000;
    } else {
        o->unk0 &= ~0x1000;
    }
}

void DoorBoardsDraw(Obj *o) {
    SprDef *p;
    short x, y;

    p = &gSpriteDefs[o->unk28->unk2];
    x = (o->unk4 >> 8) * 56 / 64 - gDoorLayerScrollX[0] + 0xA0;
    y = (o->unk8 >> 8) * 56 / 64 - gDoorLayerScrollY[0] + 0x70;
    SpriteDraw(OtSlotCurrent(29), x, y, o->unk0, &p[(o->unk1C >> 8) + 1]);
}

void PufferfishDraw(Obj *o) {
    SprDef *p;
    short x, y;
    unsigned char *prim;
    short v;
    int cy;

    p = &gSpriteDefs[o->unk28->unk2];
    x = ((o->unk4 >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->unk8 >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    prim = SpriteDrawRotatedScaled(OtSlotCurrent(32), x, y, o->unk0, &p[(o->unk1C >> 8) + 1], o->unk2E, o->unk30);
    v = 16 - (unsigned char)((unsigned short)o->unk2C >> 4);
    SetShadeTex(prim, 0);
    prim[4] = v - 0x80;
    prim[5] = -0x80 - v * 2;
    prim[6] = -0x80 - v * 2;
}

typedef struct {
    unsigned short unk0;
    char pad2[0x96];
    short unk98;
    short unk9A;
    char pad9C[8];
    short unkA4;
    short unkA6[8];
    short unkB6[8];
} Rope;

extern short gStageFrameCount;
short MapTestPoint(short x, short y);
void ObjectMoveHookedNoPull(Obj *o, Rope *r);

void PufferfishUpdateHooked(Obj *o, Rope *r) {
    int s;
    short *q;

    o->unk1C += 0x40;
    if (o->unk1C >= 0x600) {
        o->unk1C &= 0xFF;
    }
    o->unk2E = kSinTable[(gStageFrameCount << 3) & 0x3F8] / 16;
    s = r->unk98 - r->unk9A;
    if (r->unk0 & 2) {
        s >>= 2;
    }
    s -= 8;
    if (s < 0) {
        s = 0;
    }
    o->unk30 += s * 4 - 4;
    if (o->unk30 < 0x1000) {
        o->unk30 = 0x1000;
    }
    if (o->unk30 >= 0x1800) {
        o->unk30 = 0x1800;
    }
    s = kSinTable[(gStageFrameCount << 3) & 0x3F8] / 16;
    if (MapTestPoint(o->unk4 >> 8, (o->unk8 >> 8) - 0x30)) {
        s += 16;
    }
    if (MapTestPoint(o->unk4 >> 8, (o->unk8 >> 8) + 0x30)) {
        s -= 16;
    }
    if (o->unk10 >= s) {
        o->unk10 -= 16;
        if (o->unk10 < s) {
            o->unk10 = s;
        }
    } else {
        o->unk10 += 16;
        if (o->unk10 >= s) {
            o->unk10 = s;
        }
    }
    if (o->unkC >= 0) {
        o->unkC -= 16;
        if (o->unkC < 0) {
            o->unkC = 0;
        }
    } else {
        o->unkC += 16;
        if (o->unkC >= 0) {
            o->unkC = 0;
        }
    }
    ObjectMoveHookedNoPull(o, r);
    q = r->unkA4 != 1 ? r->unkB6 : r->unkA6;
    o->unk32 = MathAtan2(q[0] - q[8], q[1] - q[9]);
    o->unk2C |= 0x4000;
}

short PufferfishTakeHit(Obj *o) {
    short a;

    SoundPlaySe(0x22);
    if ((o->unk2C & 0x3F0) == 0) {
        return 0;
    }
    o->unk2C -= 0x10;
    if ((o->unk2C & 0x3F0) != 0) {
        return 0;
    }
    PlayerAddScore(gPlayer, o->unk28->unk2A);
    o->unk32 = 0xB4;
    gBossDefeated++;
    o->unk2C |= 0xF;
    a = MathAtan2(o->unkC, o->unk10);
    o->unkC = kSinTable[a & 0x3FF] * 2;
    o->unk10 = kSinTable[(a - 0x100) & 0x3FF] * 2;
    SoundPlaySe(0x21);
    o->unk0 |= 0x3000;
    return 1;
}

void PufferfishUpdateReleased(Obj *o) {
    short f;
    int r;
    short s;

    if (o->unk2C & 0x4000) {
        s = o->unk30 >> 3;
        if (s >= 0x220) {
            o->unkC = kSinTable[o->unk32 & 0x3FF] * s >> 8;
            o->unk10 = kSinTable[(o->unk32 - 0x100) & 0x3FF] * s >> 8;
            SoundPlaySe(0x21);
            o->unk32 = 0xB4;
            o->unk2C = (o->unk2C & 0xBFF0) | 4;
        } else {
            o->unk24 = 0;
            if (!(o->unk0 & 0x80)) {
                o->unk28->unk8(o);
            }
            o->unk32 = -1;
            o->unk2C &= 0xBFF0;
        }
    }
    o->unk30 -= 8;
    if (o->unk30 < 0x400) {
        o->unk30 = 0x400;
        if (o->unk24 >= 5) {
            o->unk24 -= 2;
        }
    }
    o->unkC = o->unkC * 127 / 128;
    o->unk10 = o->unk10 * 127 / 128;
    r = CollideMove16x32(o);
    if (r & 1) {
        ObjectKill(o);
        return;
    }
    f = 0;
    if ((o->unk8 < -0x1000 && o->unk10 < 0) || ((gWaterLevel << 8) < o->unk8 && o->unk10 > 0)) {
        f = 1;
        o->unk10 = -o->unk10;
    } else if (r & 0xC000) {
        f = 1;
        o->unk10 = -o->unk10;
    }
    if (r & 0x3000) {
        f = 1;
        o->unkC = -o->unkC;
    }
    if (f) {
        if (o->unkC >= -0x40 && o->unkC < 0x40) {
            if (o->unkC < 0) {
                o->unk0 ^= 1;
            } else {
                o->unk0 &= ~1;
            }
        }
        if (PufferfishTakeHit(o)) {
            o->unk24 = 0;
        }
    }
}

int ObjectMoveBox16x32(Obj *o);

#define TOWARD(v, t, d)                                     \
    if ((v) >= (t)) {                                       \
        (v) -= (d);                                         \
        if ((v) < (t)) {                                    \
            (v) = (t);                                      \
        }                                                   \
    } else {                                                \
        (v) += (d);                                         \
        if ((v) >= (t)) {                                   \
            (v) = (t);                                      \
        }                                                   \
    }

#define TOWARD0(v, d)                                       \
    if ((v) >= 0) {                                         \
        (v) -= (d);                                         \
        if ((v) < 0) {                                      \
            (v) = 0;                                        \
        }                                                   \
    } else {                                                \
        (v) += (d);                                         \
        if ((v) >= 0) {                                     \
            (v) = 0;                                        \
        }                                                   \
    }

#define TURN0(o, d)                                         \
    if ((o)->unk2E != 0) {                                  \
        if ((o)->unk2E & 0x200) {                           \
            (o)->unk2E += (d);                              \
            if (!((o)->unk2E & 0x200)) {                    \
                (o)->unk2E = 0;                             \
            }                                               \
        } else {                                            \
            (o)->unk2E -= (d);                              \
            if ((o)->unk2E & 0x200) {                       \
                (o)->unk2E = 0;                             \
            }                                               \
        }                                                   \
    }

#define SCALE1000(o)                                        \
    if ((o)->unk30 != 0) {                                  \
        if ((o)->unk30 >= 0x1000) {                         \
            (o)->unk30 -= 8;                                \
            if ((o)->unk30 < 0x1000) {                      \
                (o)->unk30 = 0x1000;                        \
            }                                               \
        } else {                                            \
            (o)->unk30 += 8;                                \
            if ((o)->unk30 >= 0x1000) {                     \
                (o)->unk30 = 0x1000;                        \
            }                                               \
        }                                                   \
    }

#define BOB(o, s)                                           \
    s = kSinTable[(gStageFrameCount << 3) & 0x3F8] / 16;         \
    if (MapTestPoint((o)->unk4 >> 8, ((o)->unk8 >> 8) - 0x30)) { \
        s += 16;                                            \
    }                                                       \
    if (MapTestPoint((o)->unk4 >> 8, ((o)->unk8 >> 8) + 0x30)) { \
        s -= 16;                                            \
    }

int PufferfishUpdateStates(Obj *o) {
    int s;
    int r;
    int v;
    int w;
    short a;
    short t;
    Obj *pl;

    if ((o->unk2C & 0xF) == 0xF) {
        o->unk2E = a = o->unk2E + 0x40;
        o->unkC -= kSinTable[a & 0x3FF] >> 4;
        o->unk10 -= kSinTable[(a - 0x100) & 0x3FF] >> 4;
        o->unk30 = o->unk30 * 63 / 64;
        if (o->unk30 <= 0x100) {
            o->unk30 = 0x100;
        }
        if (--o->unk32 < 0) {
            return 1;
        }
        o->unk4 += o->unkC;
        o->unk8 += o->unk10;
        return 0;
    }
    switch (o->unk2C & 0xF) {
    case 0:
        o->unk1C += 0x40;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        BOB(o, s);
        TOWARD(o->unk10, s, 16);
        s = 0x80;
        if (o->unk0 & 1) {
            s = -0x80;
        }
        TOWARD(o->unkC, s, 16);
        r = ObjectMoveBox16x32(o);
        if (r & 1) {
            return 1;
        }
        if (r & 0x3000) {
            o->unkC = 0;
        }
        if (o->unk0 & 1) {
            if (MapTestPoint((o->unk4 >> 8) - 0x40, o->unk8 >> 8)) {
                r |= 0x2000;
            }
        } else {
            if (MapTestPoint((o->unk4 >> 8) + 0x40, o->unk8 >> 8)) {
                r |= 0x1000;
            }
        }
        if (o->unk32 != 0) {
            o->unk32--;
        }
        if (!(r & 0x3000)) {
            return 0;
        }
        if (o->unk32 != 0) {
            o->unk32 = 0;
            o->unk0 ^= 1;
        } else {
            r = ObjectRandom();
            o->unk32 = 0x3C;
            o->unk2C = (o->unk2C & 0xDFF0) | (w = (r & 0x2000) | 1);
        }
        break;
    case 1:
        o->unk1C += 0x40;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        BOB(o, s);
        TOWARD(o->unk10, s, 16);
        v = o->unk10;
        if (v >= s) {
            o->unk10 = v - 4;
            if (o->unk10 < s) {
                o->unk10 = s;
            }
        } else {
            o->unk10 = v + 4;
            if (o->unk10 >= s) {
                o->unk10 = s;
            }
        }
        if (ObjectMoveBox16x32(o) & 1) {
            return 1;
        }
        if (--o->unk32 < 0) {
            o->unk32 = 0x168;
            o->unk2C++;
        }
        break;
    case 2:
        o->unk1C += 0x40;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        s = -0x80;
        if (o->unk2C & 0x2000) {
            s = 0x80;
        }
        TOWARD(o->unk10, s, 4);
        TOWARD0(o->unkC, 8);
        r = ObjectMoveBox16x32(o);
        if (r & 1) {
            return 1;
        }
        if (r & 0x3000) {
            o->unkC = 0;
        }
        if (o->unk2C & 0x2000) {
            if ((gWaterLevel << 8) < o->unk8 || MapTestPoint(o->unk4 >> 8, (o->unk8 >> 8) + 0x30) || (r & 0x8000)) {
                o->unk2C &= ~0x2000;
            }
        } else {
            if (o->unk8 < -0x1000 || MapTestPoint(o->unk4 >> 8, (o->unk8 >> 8) - 0x30) || (r & 0x4000)) {
                o->unk2C |= 0x2000;
            }
        }
        if (--o->unk32 < 0) {
            o->unk32 = 0x3C;
            o->unk2C &= 0xFFF0;
        }
        break;
    case 4:
        o->unk1C += 0x80;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        if (o->unk32 > 0x3C) {
            TURN0(o, 6);
            SCALE1000(o);
        } else {
            pl = (Obj *)gPlayer;
            a = MathAtan2((pl->unk4 - o->unk4) >> 8, (pl->unk8 - o->unk8) >> 8);
            if (o->unk32 == 0x3C) {
                int f = ((short)o->unk0 & 0xFFFE) | ((unsigned short)a >> 9 & 1);
                o->unk0 = f;
            }
            a = a + ((o->unk0 & 1) ? 0x100 : -0x100);
            if (o->unk2E != a) {
                if ((o->unk2E - a) & 0x200) {
                    o->unk2E += 8;
                    if (!((o->unk2E - a) & 0x200)) {
                        o->unk2E = a;
                    }
                } else {
                    o->unk2E -= 8;
                    if ((o->unk2E - a) & 0x200) {
                        o->unk2E = a;
                    }
                }
            }
        }
        BOB(o, s);
        TOWARD(o->unk10, s, 16);
        TOWARD0(o->unkC, 8);
        if (ObjectMoveBox16x32(o) & 1) {
            return 1;
        }
        if (--o->unk32 != 0) {
            return 0;
        }
        o->unk32 = 0xF0;
        o->unk2C++;
        a = o->unk2E + ((o->unk0 & 1) ? -0x100 : 0x100);
        o->unkC = kSinTable[a & 0x3FF] * 2;
        o->unk10 = kSinTable[(a - 0x100) & 0x3FF] * 2;
        break;
    case 5:
        o->unk1C += 0x80;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        if (o->unk32 >= 0x3C) {
            o->unkC = o->unkC * 127 / 128;
            o->unk10 = o->unk10 * 127 / 128;
        } else {
            TURN0(o, 6);
            SCALE1000(o);
            o->unkC = o->unkC * 7 / 8;
            o->unk10 = o->unk10 * 7 / 8;
        }
        r = CollideMove16x32(o);
        if (r & 1) {
            return 1;
        }
        a = 0;
        if ((o->unk8 < -0x1000 && o->unk10 < 0) || ((gWaterLevel << 8) < o->unk8 && o->unk10 > 0)) {
            a = 1;
            o->unk10 = -o->unk10;
        } else if (r & 0xC000) {
            a = 1;
            o->unk10 = -o->unk10;
        }
        if (r & 0x3000) {
            a = 1;
            o->unkC = -o->unkC;
        }
        if (a) {
            if (o->unk32 > 0x3C) {
                o->unk32 = 0x3C;
                if (PufferfishTakeHit(o)) {
                    return 0;
                }
            }
        }
        if (--o->unk32 != 0) {
            return 0;
        }
        o->unk32 = -1;
        o->unk2C &= 0xFFF0;
        break;
    }
    return 0;
}

int TadpoleInit(Obj *o, short a1) {
    if (a1 == 0) {
        ObjectDefMarkNeeded((short)(o->unk22 + 1));
        o->unk2E = 0x5A;
        o->unk8 -= 0x4000;
    }
    return 0;
}

void TadpoleUpdateSingle(Obj *o) {
    TadpoleUpdateCommon(o, 0);
}

void TadpoleUpdatePair(Obj *o) {
    TadpoleUpdateCommon(o, 1);
}

int FrogInit(Obj *o) {
    short v = (ObjectRandom() & 0xFF) + 0x10;
    int r;

    if (o->unk0 & 1) {
        r = -v;
    } else {
        r = v;
    }
    o->unkC = r;
    o->unk2C = 0x8014;
    return 0;
}
