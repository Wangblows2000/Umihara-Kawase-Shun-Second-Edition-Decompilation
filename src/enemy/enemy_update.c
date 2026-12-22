#include "common.h"

struct Actor;

/* Actor type descriptor, 0x3C bytes (tables at gObjectDefs, gObjectDefPuff) */
typedef struct {
    short unk0;
    short unk2;             /* sprite set index */
    char pad4[0x10];
    int (*unk14)(struct Actor *);
    char pad18[0x20];
    short unk38;            /* draw mode */
    short unk3A;
} ActorDef;

/* Generic game object (actor), 0x34 bytes */
typedef struct Actor {
    short flags;            /* 0x00: bit0 = facing left, bit15 = active */
    short pad02;
    int x;                  /* 0x04: 24.8 fixed */
    int y;                  /* 0x08: 24.8 fixed */
    int vx;                 /* 0x0C */
    int vy;                 /* 0x10 */
    char pad14[8];
    short unk1C;            /* 0x1C: timer */
    short unk1E;
    short unk20;
    short unk22;            /* 0x22: type id */
    short unk24;
    short unk26;
    ActorDef *unk28;        /* 0x28 */
    unsigned short unk2C;   /* 0x2C: state */
    short unk2E;
    short unk30;
    short unk32;
} Actor;

typedef struct {
    Actor a;
    char pad34[0x38];
    unsigned short unk6C;
    char pad6E[0xE];
    short unk7C;
} Player;

extern Player gPlayer;
extern Actor gObjects[];
extern ActorDef gObjectDefs[];
extern ActorDef gObjectDefPuff;
extern unsigned short kPerchOffsetsPose8[];
extern unsigned short kPerchOffsetsPose20[];

typedef struct {
    short x, y, z, w;
} Spark; /* 8 bytes */

typedef struct {
    char data[16];
} Spr16;

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short gMapPixelWidth;
short gMapPixelHeight;
unsigned char *gMapShapes;  /* collision map */
short gDrawBufferIndex;
unsigned short gMapWidth;  /* map width */
short gMapHeight;           /* map height */
short gPerchPointCount;           /* spark count */

extern unsigned short gStageRunFlags;
extern short gWaterLevel;
extern Spark gPerchPoints[32];
extern Spr16 gSpriteDefs[];

void SpriteDrawShaded(void *ot, short x, short y, int z, void *p);
extern unsigned short gCameraXByDepth[];   /* camera x per zoom level */
extern unsigned short gCameraYByDepth[];   /* camera y per zoom level */

void *ObjectSpawnChild(int x, int y, int id, int flags);   /* spawn actor */
short ObjectWalkTurnAtEdge(Actor *o, short a1, short a2, short a3);
short ObjectFallAndMove(Actor *o);
void ObjectKill(Actor *o);                            /* kill actor */
short ObjectWalkTurnAtWall(Actor *o, short a1, short a2, short a3);
short ObjectNoise(Actor *o, int a);
void SmallFishUpdate(Actor *o);
void SoundPlaySe(short id);                               /* play sfx */

void ObjectHitPlayerAndVanish(Actor *o, Actor *b)
{
    int d;
    short s;
    short k;

    d = o->vx - b->vx;
    if (d == 0) {
        s = (o->flags & 1) ? 0 : 0x8000;
    } else {
        s = (d < 0) ? 0 : 0x8000;
    }
    PlayerKnockOut(b, s, 0x1C0);
    EnemyLoadRemove(o);
    o->unk22 = 6;
    o->unk28 = &gObjectDefPuff;
    o->flags = 0xB000;
    o->unk1C = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    k = gPlayer.unk7C;
    if ((k & 0xF000) == 0x1000 && o == &gObjects[k]) {
        gPlayer.unk6C &= 0x9FFF;
    }
    if (o->unk24 != 0) {
        o->unk24 = 0;
        SoundPlaySe(0xD);
    }
}

void ObjectHitPlayer(Actor *a, Actor *b)
{
    int d;
    short s;

    d = a->vx - b->vx;
    if (d == 0) {
        s = (a->flags & 1) ? 0 : 0x8000;
    } else {
        s = (d < 0) ? 0 : 0x8000;
    }
    PlayerKnockOut(b, s, 0x1C0);
}

void ObjectHitPlayerAndTurn(Actor *a, Actor *b)
{
    int d;
    short s;

    d = a->vx - b->vx;
    if (d == 0) {
        s = (a->flags & 1) ? 0 : 0x8000;
    } else {
        s = (d < 0) ? 0 : 0x8000;
    }
    PlayerKnockOut(b, s | 1, 0x1C0);
}

void SplashDraw(Actor *o)
{
    Spr16 *p;
    int x, y;

    p = &gSpriteDefs[o->unk28->unk2];
    x = ((o->x >> 8) - (short)gCameraXByDepth[0x20]) * 60 / 64 + 0xA0;
    y = (gWaterLevel - (short)gCameraYByDepth[0x20]) * 72 / 64 + 0x70;
    SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[0x22], x, y, 0x80, &p[(o->unk1C >> 8) + 1]);
}

void ShooterFishUpdateCommon(Actor *o, short *prm)
{
    int f;
    Player *pl;
    int fl;

    f = (unsigned short)o->flags;
    if (o->unk2E >= 0) {
        if (f & 2) {
            if ((short)--o->unk2E < 0) {
                o->unk2E = 0x1E;
                pl = &gPlayer;
                fl = o->flags;
                /* facing the player? */
                if ((o->x - pl->a.x < 0) ? ((fl ^ 1) & 1) : (fl & 1)) {
                    if ((unsigned int)(o->y - pl->a.y + 0x3000) <= 0x6000) {
                        o->unk2E = prm[1];
                    }
                }
            }
        }
        if (ObjectWalkTurnAtEdge(o, 0xF0, 0x30, 0x600)) {
            goto kill;
        }
        if (((unsigned short)o->flags ^ f) & 1) {
            if ((short)o->unk2C >= 0) {
                if ((short)--o->unk2C < 0) {
                    goto kill;
                }
            }
        }
        return;
    }
    if (f & 2) {
        o->vx = 0;
        if ((short)--o->unk2E == prm[2]) {
            if (ObjectSpawnChild(o->x, o->y, o->unk22 + 1, o->flags & 1)) {
                SoundPlaySe(0x1A);
            }
        }
        if (o->unk2E == -0x8000) {
            o->unk2E = prm[0] + ((short)ObjectNoise(o, 0) >> 2);
        }
    }
    if (ObjectFallAndMove(o)) {
        goto kill;
    }
    return;
kill:
    ObjectKill(o);
}

void BucketUpdateSpawn(Actor *o, short start, short n, short step, short mode)
{
    short i;
    short d;
    Player *pl;

    o->unk1C = 0;
    if ((short)o->unk2C >= start && (short)o->unk2C < start + 0x30) {
        o->unk1C = (((o->unk2C - start) << 6) & 0x300) + 0x100;
    }
    for (i = 0; i < n; i++) {
        d = o->unk2C - (start + (i * step + 0x3C));
        if ((unsigned short)d < 0x10) {
            o->unk1C = ((d << 6) & 0x300) + 0x100;
        }
        if (d == 0) {
            pl = &gPlayer;
            if (mode != 0
                || ((unsigned int)(pl->a.y - o->y + 0x8000) <= 0xE000
                    && (unsigned int)(pl->a.x - o->x + 0xC000) <= 0x18000)) {
                if (ObjectSpawnChild(o->x, o->y, o->unk22 + 1, (unsigned int)(pl->a.x - o->x) >> 31)) {
                    SoundPlaySe(0x1B);
                }
            }
        }
    }
    if ((short)o->unk2C >= step * (n - 1) + start + 0x78) {
        o->unk2C = 0;
    }
}

int MapMoveBox4(Actor *o);
short ObjectRandom(void);

void SmallFishUpdate(Actor *o)
{
    unsigned short f;
    short t;
    int r;

    if (o->unk2E <= 0) {
        f = o->flags;
        if (ObjectWalkTurnAtWall(o, 0x1C0, 0x40, 0x300)) {
            goto kill;
        }
        if (o->flags & 2) {
            if (o->unk2E != 0) {
                if (((unsigned short)o->flags ^ f) & 1) {
                    if ((short)o->unk2C >= 0) {
                        if ((short)--o->unk2C < 0) {
                            goto kill;
                        }
                    }
                }
            } else {
                o->unk2E = 1;
                o->unk1C = 0x300;
            }
            o->unk30 = 0;
            return;
        }
        if ((short)++o->unk30 >= 0x3D) {
            goto kill;
        }
        t = (o->vy >> 1) + 0x700;
        if (t < 0x500) {
            t = 0x500;
        }
        if (t >= 0xA00) {
            t = 0x9FF;
        }
        o->unk1C = t;
        return;
    }
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    r = MapMoveBox4(o);
    if (r & 1) {
kill:
        ObjectKill(o);
        return;
    }
    if (r & 0x8000) {
        o->flags |= 2;
        if (o->unk2E >= 0x3D) {
            o->unk2E = -2;
        } else {
            o->vx = (ObjectRandom() & 0x1FF) - 0x100;
            o->vy = (ObjectRandom() & 0xFF) - 0x300;
        }
    } else {
        o->flags &= ~2;
    }
    o->unk30 = 0;
    o->unk2E++;
    o->unk1C = (o->vy >= 0) ? 0x300 : 0x400;
}

void FlyingFishUpdate(Actor *o)
{
    int r;
    int t;

    if (o->unk2E == 0) {
        o->vy += 0x30;
        if (o->vy > 0x600) {
            o->vy = 0x600;
        }
        r = MapMoveBox4(o);
        if (r & 0x3001) {
            goto kill;
        }
        if (o->x < -0x2000 || o->x > (gMapPixelWidth << 8) + 0x2000) {
            ObjectVanish(o);
            return;
        }
        if (r & 0x8000) {
            o->unk2E = 1;
        }
        if (r & 0x4000) {
            o->vy = 0;
        }
        if (o->y > (gMapPixelHeight << 8) + 0x1000) {
            o->vy = -0x700;
        }
        t = (o->vy + 0x400) >> 1;
        if (t < 0) {
            t = 0;
        }
        if (t >= 0x500) {
            t = 0x4FF;
        }
        o->unk1C = t;
        return;
    }
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    r = MapMoveBox4(o);
    if (r & 1) {
        goto kill;
    }
    if (r & 0x8000) {
        o->flags |= 2;
        if (o->unk2E >= 0x5B) {
kill:
            ObjectKill(o);
            return;
        }
        o->vx = (ObjectRandom() & 0x1FF) - 0x100;
        o->vy = (ObjectRandom() & 0xFF) - 0x300;
    } else {
        o->flags &= ~2;
    }
    o->unk2E++;
    o->unk1C = (o->vy >= 0) ? 0x500 : 0x600;
}

int DropFishInit(Actor *o, short flag)
{
    short i, row, idx;
    unsigned char *p;

    if (flag == 0) {
        row = (o->y >> 11) + 1;
        idx = gMapWidth * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
        for (i = 0; i < 20; i++) {
            p = &gMapShapes[idx];
            if (p[0] != 0 || p[1] != 0 || row >= gMapHeight) {
                break;
            }
            idx += gMapWidth;
            row++;
        }
        o->unk2C = 0;
        o->unk32 = (i + 1) << 3;
        o->y -= 0x600;
    } else {
        o->unk2C = 2;
        o->vy = -0x500;
        if (o->flags & 1) {
            o->vx = -0x300;
        } else {
            o->vx = 0x300;
        }
    }
    return 0;
}

extern short gStageFrameCount;     /* frame counter */
extern short kSinTable[];   /* sine table, 1024 entries */

void DropFishUpdate(Actor *o)
{
    Player *pl;
    int r;
    short t;

    if (o->unk32 == 0) {
        SmallFishUpdate(o);
        return;
    }
    if (o->unk32 >= 0) {
        pl = &gPlayer;
        if ((unsigned int)(o->x + kSinTable[(gStageFrameCount << 4) & 0x3F0] * 4 - pl->a.x + 0x800) <= 0x1000
            && (unsigned int)(pl->a.y - o->y) <= (o->unk32 << 8)) {
            o->unk32 = -0x20;
        }
        if ((short)--o->unk2C >= 5) {
            o->unk1C = 0xA00;
            return;
        }
        o->unk1C = 0xB00;
        if ((short)o->unk2C < 0) {
            r = ((short)ObjectNoise(o, gStageFrameCount) + 0x80) >> 2;
            t = r;
            if (r >= 0x10) {
                t = r + 0x2C;
            }
            o->unk2C = t + 7;
        }
    } else {
        o->unk1C = (o->unk32 & 4) ? 0xA00 : 0xB00;
        if (++o->unk32 == 0) {
            o->vy = 0;
            o->vx = 0;
            o->unk2C = 2;
            o->unk2E = 0;
        }
    }
}

typedef struct { short x, y; } Vec2s;
extern Vec2s kSnailTurnVelocity[];   /* velocity per direction (unk2C & 7) */

/* corner index (0..15) between direction a and its neighbour b */
static inline int SnailCornerFrame(int a, int b)
{
    int s = a << 2;
    if (((b - a) & 3) == 1) return (s + 1) & 0xF;
    return (s - 1) & 0xF;
}

int SnailTurnCorner(Actor *o, int d)
{
    unsigned short old;
    short n, od;
    short s, t;

    old = o->unk2C;
    o->unk2C = (old & 0xFFFC) | (d & 3);
    od = old & 3;
    n = o->unk2C & 7;
    o->vx = kSnailTurnVelocity[n].x;
    o->vy = kSnailTurnVelocity[n].y;
    o->unk2E = 0xC;

    o->unk30 = SnailCornerFrame(od, n);
    o->unk32 = SnailCornerFrame(n, od);
    if (((((od - n) & 2) << 1) ^ (short)o->unk2C) & 4) {
        o->unk2C &= ~0x20;
    } else {
        o->unk2C |= 0x20;
    }
    if (!(o->unk2C & 0x80)) {
        s = (((n - od) & 2) - 1) << 12;
        t = s;
        if (!(o->unk2C & 4)) t = -s;
        o->unk2C += t;
        if ((o->unk2C & 0xF000) == 0x5000 || (o->unk2C & 0xF000) == 0xB000) {
            return 1;
        }
    }
    return 0;
}

int CollideMove12x12(Actor *o);
short MapTestPoint(short x, short y);
short MapTestBox12(short x, short y);
extern Vec2s kSnailCrawlVelocity[];
extern Vec2s kSnailProbeOffset[];
extern Vec2s kSnailProbeStep[];
extern Vec2s kSnailOuterCornerOffset[];
extern short kSnailWallFlags[];
extern unsigned short kSnailAttachDirection[];
short kSnailSlopeMasks[4];

static const unsigned short kSnailSlopeFrames[16] = {
    0xF, 0xF, 1, 1, 9, 9, 7, 7, 0xD, 0xD, 3, 3, 0xB, 0xB, 5, 5,
};

/* Wall crawler. Every table is indexed by the short d directly: the int
 * (short) extension is emitted after the table base, as in the target. */
void SnailUpdate(Actor *o)
{
    short d;
    int r;
    short k, j;
    short c, t;
    int x, y;
    int dx, dy;
    int nx, ny;
    short u;

    d = o->unk2C & 7;
    if (!(o->unk2C & 8)) {
        o->unk1C = 0;
        o->vy += 0x48;
        if (o->vy > 0x600) {
            o->vy = 0x600;
        }
        r = CollideMove12x12(o);
        if (r & 1) {
            goto kill;
        }
        if (r & 0xF000) {
            o->unk2C = kSnailAttachDirection[(r >> 12) & 0xF] | (o->unk2C & 0xFFF0) | ((o->flags & 1) << 2);
            o->unk2E = 0;
        }
        return;
    }
    if (o->unk2E != 0) {
        if (--o->unk2E == 4) {
            o->unk30 = o->unk32;
        }
        o->vy = 0;
        o->vx = 0;
        r = CollideMove12x12(o);
        if (r & 1) {
            goto kill;
        }
        if (r & 0xF000) {
            o->unk2C = kSnailAttachDirection[(r >> 12) & 0xF] | (o->unk2C & 0xFFF0) | ((o->flags & 1) << 2);
            o->unk2E = 0;
        }
        goto anim;
    }
    o->vx = kSnailCrawlVelocity[d].x;
    o->vy = kSnailCrawlVelocity[d].y;
    r = CollideMove12x12(o);
    if (r & 1) {
        goto kill;
    }
    if (!(r & 0xF000)) {
        o->unk1C = 0;
        o->unk2C &= 0xFFF7;
        return;
    }
    if (r & 0xA00) {
        r &= 0x3FFF;
    }
    if (r & 0x100) {
        r |= 0x4000;
    }
    if (r & 0x400) {
        r |= 0x8000;
    }
    if (r & kSnailWallFlags[d]) {
        if (((r & 0x2000) && (o->x >> 8) < 7) || ((r & 0x1000) && (o->x >> 8) >= gMapPixelWidth - 6)) {
            o->flags ^= 1;
            o->unk2C ^= 4;
        } else {
            d += (d & 4) ? 1 : -1;
            if ((short)SnailTurnCorner(o, d)) {
                goto kill;
            }
        }
    }
    if (o->unk2E != 0) {
        goto anim;
    }
    x = o->x + kSnailProbeOffset[d].x;
    y = o->y + kSnailProbeOffset[d].y;
    dx = kSnailProbeStep[d].x;
    dy = kSnailProbeStep[d].y;
    for (k = 0; k < 4; k++) {
        c = MapTestPoint(x >> 8, y >> 8);
        if (c != 0) {
            break;
        }
        x += dx;
        y += dy;
    }
    o->unk30 = (o->unk2C & 3) << 2;
    if (k < 4) {
        j = k;
    loop2:
        u = MapTestPoint(x >> 8, y >> 8);
        if (u != 0) {
            c = u;
            x += dx;
            y += dy;
            if (++j < 4) goto loop2;
        }
        if (j < 4) {
            t = c >> 8;
            if ((t & 0x7F) >= 0x10 && ((kSnailSlopeMasks[d & 3] >> (t & 0xF)) & 1)) {
                o->unk30 = kSnailSlopeFrames[t & 0xF];
            }
        }
    }
    if (k < 4) {
        goto set10;
    }
    if (o->unk2C & 0x10) {
        o->unk2C &= 0xFFEF;
        nx = o->x + kSnailOuterCornerOffset[d].x;
        ny = o->y + kSnailOuterCornerOffset[d].y;
        if (MapTestBox12(nx >> 8, ny >> 8) == 0) {
            o->x = nx;
            o->y = ny;
            t = d + ((d & 4) ? -1 : 1);
            if ((short)SnailTurnCorner(o, t)) {
                goto kill;
            }
        }
    }
    goto anim;
kill:
    ObjectKill(o);
    return;
set10:
    o->unk2C |= 0x10;
anim:
    k = ((o->unk30 + 1) & 3) << 10;
    if (!(o->unk2C & 4)) {
        k = 0x800 - k;
    }
    if (o->unk2E != 0 && (o->unk2C & 0x20)) {
        k += 0xC00;
    }
    o->unk1C = k | ((o->unk1C + 0x30) & 0x3FF);
}

extern unsigned short gPlayerCatchProgress;
void ObjectDrawStunStars(Actor *o, short a, short b);
void *SpriteDraw(void *ot, short x, short y, short z, void *p);
void SpriteDrawTaperedFullSize(void *ot, short x, short y, short z, void *p, short a5);
void SpriteDrawQuarterTurn();

/* 1 insn differs: `sra` vs `srl` for the last argument of SpriteDrawQuarterTurn
 * (target does not know the masked value is non-negative). */
void SnailDraw(Actor *o)
{
    Spr16 *p;
    short x, y;
    int cy;

    p = &gSpriteDefs[o->unk28->unk2];
    x = ((o->x >> 8) - (short)gCameraXByDepth[0x20]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = (short)gCameraYByDepth[0x20] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            ObjectDrawStunStars(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags, p);
            } else {
                SpriteDrawTaperedFullSize(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags, p, (short)gPlayerCatchProgress >> 5);
            }
        }
    } else {
        SpriteDrawQuarterTurn(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags, &p[(o->unk1C >> 8) + 1],
                      (((short)o->unk30 + 1) & 0xF) >> 2);
    }
}


void PiranhaUpdate(Actor *o)
{
    unsigned short f;
    short st;
    Player *pl;

    f = o->flags;
    if (ObjectWalkTurnAtWall(o, 0x1C0, 0x40, 0x600)) {
        goto kill;
    }
    if (!(o->flags & 2)) {
        if ((short)++o->unk30 >= 0x2E) {
            goto kill;
        }
    } else {
        o->unk30 = 0;
    }
    st = o->unk2E;
    switch (st) {
    default:
        
        if (((unsigned short)o->flags ^ f) & 1) {
            if ((short)o->unk2C >= 0) {
                if ((short)--o->unk2C < 0) {
                    goto kill;
                }
            }
        }
        pl = &gPlayer;
        if (!(o->flags & 2)) {
            return;
        }
        
        if ((unsigned int)(pl->a.y - o->y + 0x6000) > 0x8000) {
            return;
        }
        if ((unsigned int)(pl->a.x - o->x + 0x5000) > 0xA000) {
            return;
        }
        o->unk2E = 2;
        o->vy = -0x600;
        if (o->flags & 1) {
            o->vx = -0x280;
        } else {
            o->vx = 0x280;
        }
        return;
    case 1:
    case 2:
        if (o->flags & 2) {
            switch (st) {
            case 1:
                o->unk2C = 2;
                o->unk2E = 0;
                break;
            case 2:
                goto kill;
            }
        }
        return;
    }
kill:
    ObjectKill(o);
}

void PerchUpdatePlayerPoints(void)
{
    Player *pl;
    short px, py;
    short i;
    unsigned short *tbl;

    pl = &gPlayer;
    px = (unsigned int)pl->a.x >> 8;
    py = (unsigned int)pl->a.y >> 8;
    if ((gPlayer.a.flags & 0x3006) == 2) {
        if (pl->a.unk20 != 8 && pl->a.unk20 != 0x14) {
            goto off;
        }
        tbl = (pl->a.unk20 == 8) ? kPerchOffsetsPose8 : kPerchOffsetsPose20;
        for (i = 0; i < 3; i++) {
            gPerchPoints[i].w &= ~2;
            if (pl->a.flags & 1) {
                gPerchPoints[i].x = px + *tbl++;
            } else {
                gPerchPoints[i].x = px - *tbl++;
            }
            gPerchPoints[i].y = py + *tbl++;
        }
        return;
    }
off:
    for (i = 0; i < 3; i++) {
        gPerchPoints[i].w |= 2;
    }
}

void BirdDraw(Actor *o)
{
    Spr16 *p;
    short sc;
    int s;
    int x, y;

    sc = o->unk32;
    p = &gSpriteDefs[o->unk28->unk2];
    s = sc / 4;
    x = (o->x >> 8) * (s + 0x40) / 64 - gCameraXByDepth[s + 0x20] + 0xA0;
    y = (o->y >> 8) * (s + 0x40) / 64 - gCameraYByDepth[s + 0x20] + 0x70;
    if (!(o->flags & 1)) {
        p += 8;
    }
    SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[s + 0x25], x, y, sc + 0x80, p + (o->unk1C >> 8));
}

static inline unsigned short PerchAddPointInline(short x, short y, short z, short w)
{
    if (gPerchPointCount >= 0x20) {
        return 1;
    }
    gPerchPoints[gPerchPointCount].x = x;
    gPerchPoints[gPerchPointCount].y = y;
    gPerchPoints[gPerchPointCount].z = z;
    gPerchPoints[gPerchPointCount].w = w;
    return gPerchPointCount++;
}

int BirdInitNear(Actor *o)
{
    o->unk2C = 0x80;
    o->y -= 0x600;
    o->unk2E = (ObjectRandom() & 0x3FF) + 0xF0;
    o->unk30 = 1;
    o->unk32 = 0;
    o->unk2C |= PerchAddPointInline(o->x >> 8, o->y >> 8, 0, 1) << 8;
    return 0;
}

int BirdInitFar(Actor *o)
{
    o->unk2C = 0x80;
    o->y -= 0x600;
    o->unk2E = (ObjectRandom() & 0x3FF) + 0xF0;
    o->unk30 = 1;
    o->unk32 = 0;
    o->unk2C |= PerchAddPointInline(o->x >> 8, o->y >> 8, -0x20, 1) << 8;
    return 0;
}

int BirdTryApproachPerch(Actor *o)
{
    int vx, a, d, tx;
    unsigned short px, py;
    short i, best, bestd;
    short dx, dy, adx, ady;
    Spark *s;
    int t;

    if ((o->unk2E & 3) || (unsigned int)(o->vx + 0x17F) < 0x2FF) {
        return 0;
    }
    vx = o->vx;
    if (vx >= 0) {
        a = vx;
    } else {
        a = -vx;
    }
    d = a * 32 - 0x800;
    if (vx >= 0) {
        tx = o->x + d;
    } else {
        tx = o->x - d;
    }
    s = gPerchPoints;
    px = (unsigned int)tx >> 8;
    bestd = 0x100;
    best = -1;
    py = (unsigned int)o->y >> 8;
    for (i = 0; i < gPerchPointCount; s++, i++) {
        if (s->w & 1) {
            continue;
        }
        dx = px - s->x;
        if ((unsigned short)(dx + 4) >= 9) {
            continue;
        }
        dy = py - s->y;
        if ((unsigned short)(dy + 0x20) >= 0x41) {
            continue;
        }
        adx = dx; if (dx < 0) adx = -dx; ady = dy; if (dy < 0) ady = -dy;
        if (bestd > adx + ady) {
            bestd = adx + ady;
            best = i;
        }
    }
    if (best < 0) {
        return 0;
    }
    s = &gPerchPoints[best];
    t = (((s->y << 8) - o->y) / 16 - (o->vy / 16) * 2) / 2;
    if ((unsigned short)(t + 0xC0) > 0x180) {
        return 0;
    }
    o->unk30 = t;
    o->unk2E = 0x28;
    o->unk2C = (o->unk2C & 0x80F8) | ((best << 8) | 4);
    return 1;
}

static inline void BirdStartFlappingInline(Actor *o)
{
    o->unk30 = (ObjectRandom() & 0x1FF) - 0x100;
    o->unk2E = (ObjectRandom() & 0x3F) + 0x5A;
    o->unk2C = (o->unk2C & 0xFFF8) | 1;
}

/* Bird: perches on sparks (gPerchPoints), state in unk2C & 7. */
void BirdUpdate(Actor *o)
{
    Spark *s;
    int t;
    short u;

    switch (o->unk2C & 7) {
    default:
    case 0:
        s = &gPerchPoints[(o->unk2C >> 8) & 0x7F];
        o->x = s->x << 8;
        o->y = s->y << 8;
        o->unk32 = s->z;
        if (o->unk2C & 0x80) {
            o->unk1C += 0x40;
            if (o->unk1C >= 0x200) {
                o->unk1C &= 0xFF;
            }
        } else {
            o->unk1C = 0;
        }
        if ((short)--o->unk30 < 0) {
            o->unk2C ^= 0x80;
            if (o->unk2C & 0x80) {
                o->unk30 = 0x5A;
            } else {
                o->unk30 = (ObjectRandom() & 0xFF) + 0x1E;
            }
        }
        if (!(s->w & 2) && --o->unk2E != 0) {
            return;
        }
        if (!(o->unk2C & 0x40)) {
            gPerchPoints[(o->unk2C >> 8) & 0x7F].w &= ~1;
        }
        o->vx = (ObjectRandom() & 0xFF) - 0x80;
        o->vy = -0x1000;
        BirdStartFlappingInline(o);
        return;
    case 1:
        if (o->unk32 != 0) {
            o->unk32 += (o->unk32 >= 0) ? -1 : 1;
        }
        t = 0x1C0;
        o->unk1C = ((o->unk1C - 0x1A0) & 0x1FF) + 0x200;
        if (o->flags & 1) {
            t = -0x1C0;
        }
        if (o->vx != t) {
            if (o->vx < t) {
                o->vx += 8;
            } else {
                o->vx -= 8;
            }
        }
        t = (short)o->unk30 * 16;
        if (o->vy != t) {
            if (o->vy < t) {
                o->vy += 0x80;
            } else {
                o->vy -= 0x80;
            }
        }
        BirdTryApproachPerch(o);
        if (--o->unk2E == 0) {
            if ((unsigned short)ObjectRandom() < 0xC000) {
                o->unk2E = 0x3C;
                o->unk2C = (o->unk2C & 0xFFF8) | 2;
            } else {
                o->unk2E = o->flags & 1;
                o->unk2C = (o->unk2C & 0xFFF8) | 3;
            }
        }
        break;
    case 2:
        if (o->unk32 != 0) {
            o->unk32 += (o->unk32 >= 0) ? -1 : 1;
        }
        t = 0x1C0;
        o->unk1C = 0x400;
        if (o->flags & 1) {
            t = -0x1C0;
        }
        if (o->vx != t) {
            if (o->vx < t) {
                o->vx += 8;
            } else {
                o->vx -= 8;
            }
        }
        o->vy += 0x40;
        if (o->vy >= 0x800) {
            o->vy -= 0x800;
        }
        BirdTryApproachPerch(o);
        if (--o->unk2E == 0) {
            BirdStartFlappingInline(o);
        }
        break;
    case 3:
        if (o->unk32 <= 0x20) {
            o->unk32++;
        }
        if ((unsigned int)(o->vx + 0xC0) <= 0x180) {
            o->unk1C = 0x500;
        } else {
            o->unk1C = 0x400;
        }
        if (o->vx <= 0) {
            o->flags |= 1;
        } else {
            o->flags &= ~1;
        }
        t = (o->unk2E & 1) ? 0x1C0 : -0x1C0;
        if (o->vx != t) {
            if (o->vx < t) {
                o->vx += 8;
            } else {
                o->vx -= 8;
            }
        }
        o->vy += 0x40;
        if (o->vy >= 0x800) {
            o->vy -= 0x800;
        }
        if ((unsigned int)(o->vx - t + 8) <= 0x10) {
            if ((unsigned short)ObjectRandom() < 0x6000) {
                o->unk2E ^= 1;
            } else {
                o->unk2E = 0x1E;
                o->unk2C = (o->unk2C & 0xFFF8) | 2;
            }
        }
        break;
    case 4:
        if ((short)o->unk30 < 0) {
            o->unk1C = ((o->unk1C - 0x1A0) & 0x1FF) + 0x200;
        } else {
            o->unk1C = 0x400;
        }
        if (o->vx >= 0) {
            o->vx -= 4;
            if (o->vx < 5) {
                break;
            }
        } else {
            o->vx += 4;
            if (o->vx >= -4) {
                break;
            }
        }
        s = &gPerchPoints[(o->unk2C >> 8) & 0x7F];
        o->vy += (short)o->unk30;
        if (s->z != o->unk32) {
            if (s->z < o->unk32) {
                o->unk32--;
            } else {
                o->unk32++;
            }
        }
        if (s->w & 1) {
            BirdStartFlappingInline(o);
        }
        if ((unsigned short)((o->x >> 8) - s->x + 2) < 5 && (unsigned short)((o->y >> 8) - s->y + 2) < 5) {
            if ((s->w & 3) || (unsigned short)ObjectRandom() < 0x4000) {
                BirdStartFlappingInline(o);
            } else {
                s->w |= 1;
                o->unk2C = (o->unk2C & 0xFFF8) | 0x80;
                o->unk2E = (ObjectRandom() & 0x3FF) + 0xF0;
                o->unk30 = 1;
            }
        }
        if (--o->unk2E == 0) {
            BirdStartFlappingInline(o);
        }
        break;
    }
    o->x += o->vx;
    o->y += o->vy / 16;
    if ((unsigned short)((o->x >> 8) + 0x20) >= (unsigned short)gMapPixelWidth + 0x40) {
        if (o->x >= 0) {
            o->x = -0x20;
        } else {
            o->x = (gMapPixelWidth << 8) + 0x2000;
        }
    }
    if (o->y < -0x2000) {
        o->y = -0x2000;
        o->vy = 0x2000;
    }
    if (o->y >= (gWaterLevel << 8) - 0x3000) {
        o->unk30 = -0x80;
        if ((o->unk2C & 7) != 1) {
            o->unk2E = (ObjectRandom() & 0x3F) + 0x5A;
            o->unk2C = (o->unk2C & 0xFFF8) | 1;
        }
    }
}

void SplashUpdateFast(Actor *o)
{
    o->unk1C += 0xA0;
    if (o->unk1C >= 0x700) {
        ObjectVanish(o);
    }
}

void SplashUpdateSlow(Actor *o)
{
    o->unk1C += 0x40;
    if (o->unk1C >= 0x600) {
        ObjectVanish(o);
    }
}

void PuffUpdate(Actor *o)
{
    unsigned short n;
    Player *pl;

    o->unk1C += 0x50;
    if (o->unk1C < 0xD00) {
        return;
    }
    o->flags = o->unk32;
    if (!(o->flags & 0x8000)) {
        return;
    }
    n = o->unk30;
    o->unk32 = 0;
    o->unk30 = 0;
    o->unk1C = 0;
    o->unk22 = n & 0xFF;
    o->unk28 = &gObjectDefs[n & 0xFF];
    pl = &gPlayer;
    if ((!(n & 0x8000)
         && (unsigned int)(pl->a.y - o->y + 0x2000) <= 0x4000
         && (unsigned int)(pl->a.x - o->x + 0x2000) <= 0x4000)
        || (o->unk28->unk14(o) & 1)) {
        o->flags = 0;
    }
}

int BackpackInit(Actor *o)
{
    o->y += 0x200;
    return gStageRunFlags & 1;
}
