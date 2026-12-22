#include "common.h"
#include "game/collision.h"
#include "game/enemy.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* Actor type descriptor, 0x3C bytes (tables at gObjectDefs, gObjectDefPuff) */

/* Generic game object (actor), 0x34 bytes */

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short gMapPixelWidth;
short gMapPixelHeight;
unsigned char *gMapShapes;  /* collision map */
short gDrawBufferIndex;
short gMapWidth;  /* map width */
short gMapHeight;           /* map height */
short gPerchPointCount;           /* spark count */

void SpriteDrawShaded(void *ot, short x, short y, int z, void *p);

void ObjectHitPlayerAndVanish(Object *o, Object *b)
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
    o->type = 6;
    o->def = &gObjectDefPuff;
    o->flags = 0xB000;
    o->animFrame = 0;
    o->work32 = 0;
    o->work30 = 0;
    k = gPlayer.hookTarget;
    if ((k & 0xF000) == 0x1000 && o == &gObjects[k]) {
        gPlayer.ropeState &= 0x9FFF;
    }
    if (o->hookState != 0) {
        o->hookState = 0;
        SoundPlaySe(0xD);
    }
}

void ObjectHitPlayer(Object *a, Object *b)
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

void ObjectHitPlayerAndTurn(Object *a, Object *b)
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

void SplashDraw(Object *o)
{
    SpriteDef *p;
    int x, y;

    p = &gSpriteDefs[o->def->spriteBase];
    x = ((o->x >> 8) - (short)((unsigned short)gCameraXByDepth[0x20])) * 60 / 64 + 0xA0;
    y = (gWaterLevel - (short)((unsigned short)gCameraYByDepth[0x20])) * 72 / 64 + 0x70;
    SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[0x22], x, y, 0x80, &p[(o->animFrame >> 8) + 1]);
}

void ShooterFishUpdateCommon(Object *o, short *prm)
{
    int f;
    Player *pl;
    int fl;

    f = (unsigned short)o->flags;
    if (o->timer >= 0) {
        if (f & 2) {
            if ((short)--o->timer < 0) {
                o->timer = 0x1E;
                pl = &gPlayer;
                fl = o->flags;
                /* facing the player? */
                if ((o->x - pl->x < 0) ? ((fl ^ 1) & 1) : (fl & 1)) {
                    if ((unsigned int)(o->y - pl->y + 0x3000) <= 0x6000) {
                        o->timer = prm[1];
                    }
                }
            }
        }
        if (ObjectWalkTurnAtEdge(o, 0xF0, 0x30, 0x600)) {
            goto kill;
        }
        if (((unsigned short)o->flags ^ f) & 1) {
            if ((short)((unsigned short)o->state) >= 0) {
                if ((short)--o->state < 0) {
                    goto kill;
                }
            }
        }
        return;
    }
    if (f & 2) {
        o->vx = 0;
        if ((short)--o->timer == prm[2]) {
            if (ObjectSpawnChild(o->x, o->y, o->type + 1, o->flags & 1)) {
                SoundPlaySe(0x1A);
            }
        }
        if (o->timer == -0x8000) {
            o->timer = prm[0] + ((short)ObjectNoise(o, 0) >> 2);
        }
    }
    if (ObjectFallAndMove(o)) {
        goto kill;
    }
    return;
kill:
    ObjectKill(o);
}

void BucketUpdateSpawn(Object *o, short start, short n, short step, short mode)
{
    short i;
    short d;
    Player *pl;

    o->animFrame = 0;
    if ((short)((unsigned short)o->state) >= start && (short)((unsigned short)o->state) < start + 0x30) {
        o->animFrame = (((((unsigned short)o->state) - start) << 6) & 0x300) + 0x100;
    }
    for (i = 0; i < n; i++) {
        d = ((unsigned short)o->state) - (start + (i * step + 0x3C));
        if ((unsigned short)d < 0x10) {
            o->animFrame = ((d << 6) & 0x300) + 0x100;
        }
        if (d == 0) {
            pl = &gPlayer;
            if (mode != 0
                || ((unsigned int)(pl->y - o->y + 0x8000) <= 0xE000
                    && (unsigned int)(pl->x - o->x + 0xC000) <= 0x18000)) {
                if (ObjectSpawnChild(o->x, o->y, o->type + 1, (unsigned int)(pl->x - o->x) >> 31)) {
                    SoundPlaySe(0x1B);
                }
            }
        }
    }
    if ((short)((unsigned short)o->state) >= step * (n - 1) + start + 0x78) {
        o->state = 0;
    }
}

short ObjectRandom(void);

void SmallFishUpdate(Object *o)
{
    unsigned short f;
    short t;
    int r;

    if (o->timer <= 0) {
        f = o->flags;
        if (ObjectWalkTurnAtWall(o, 0x1C0, 0x40, 0x300)) {
            goto kill;
        }
        if (o->flags & 2) {
            if (o->timer != 0) {
                if (((unsigned short)o->flags ^ f) & 1) {
                    if ((short)((unsigned short)o->state) >= 0) {
                        if ((short)--o->state < 0) {
                            goto kill;
                        }
                    }
                }
            } else {
                o->timer = 1;
                o->animFrame = 0x300;
            }
            o->work30 = 0;
            return;
        }
        if ((short)++o->work30 >= 0x3D) {
            goto kill;
        }
        t = (o->vy >> 1) + 0x700;
        if (t < 0x500) {
            t = 0x500;
        }
        if (t >= 0xA00) {
            t = 0x9FF;
        }
        o->animFrame = t;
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
        if (o->timer >= 0x3D) {
            o->timer = -2;
        } else {
            o->vx = (ObjectRandom() & 0x1FF) - 0x100;
            o->vy = (ObjectRandom() & 0xFF) - 0x300;
        }
    } else {
        o->flags &= ~2;
    }
    o->work30 = 0;
    o->timer++;
    o->animFrame = (o->vy >= 0) ? 0x300 : 0x400;
}

void FlyingFishUpdate(Object *o)
{
    int r;
    int t;

    if (o->timer == 0) {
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
            o->timer = 1;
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
        o->animFrame = t;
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
        if (o->timer >= 0x5B) {
kill:
            ObjectKill(o);
            return;
        }
        o->vx = (ObjectRandom() & 0x1FF) - 0x100;
        o->vy = (ObjectRandom() & 0xFF) - 0x300;
    } else {
        o->flags &= ~2;
    }
    o->timer++;
    o->animFrame = (o->vy >= 0) ? 0x500 : 0x600;
}

int DropFishInit(Object *o, short flag)
{
    short i, row, idx;
    unsigned char *p;

    if (flag == 0) {
        row = (o->y >> 11) + 1;
        idx = ((unsigned short)gMapWidth) * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
        for (i = 0; i < 20; i++) {
            p = &gMapShapes[idx];
            if (p[0] != 0 || p[1] != 0 || row >= gMapHeight) {
                break;
            }
            idx += ((unsigned short)gMapWidth);
            row++;
        }
        o->state = 0;
        o->work32 = (i + 1) << 3;
        o->y -= 0x600;
    } else {
        o->state = 2;
        o->vy = -0x500;
        if (o->flags & 1) {
            o->vx = -0x300;
        } else {
            o->vx = 0x300;
        }
    }
    return 0;
}

void DropFishUpdate(Object *o)
{
    Player *pl;
    int r;
    short t;

    if (o->work32 == 0) {
        SmallFishUpdate(o);
        return;
    }
    if (o->work32 >= 0) {
        pl = &gPlayer;
        if ((unsigned int)(o->x + kSinTable[(gStageFrameCount << 4) & 0x3F0] * 4 - pl->x + 0x800) <= 0x1000
            && (unsigned int)(pl->y - o->y) <= (o->work32 << 8)) {
            o->work32 = -0x20;
        }
        if ((short)--o->state >= 5) {
            o->animFrame = 0xA00;
            return;
        }
        o->animFrame = 0xB00;
        if ((short)((unsigned short)o->state) < 0) {
            r = ((short)ObjectNoise(o, gStageFrameCount) + 0x80) >> 2;
            t = r;
            if (r >= 0x10) {
                t = r + 0x2C;
            }
            o->state = t + 7;
        }
    } else {
        o->animFrame = (o->work32 & 4) ? 0xA00 : 0xB00;
        if (++o->work32 == 0) {
            o->vy = 0;
            o->vx = 0;
            o->state = 2;
            o->timer = 0;
        }
    }
}

/* corner index (0..15) between direction a and its neighbour b */
static inline int SnailCornerFrame(int a, int b)
{
    int s = a << 2;
    if (((b - a) & 3) == 1) return (s + 1) & 0xF;
    return (s - 1) & 0xF;
}

int SnailTurnCorner(Object *o, int d)
{
    unsigned short old;
    short n, od;
    short s, t;

    old = ((unsigned short)o->state);
    o->state = (old & 0xFFFC) | (d & 3);
    od = old & 3;
    n = ((unsigned short)o->state) & 7;
    o->vx = kSnailTurnVelocity[n].x;
    o->vy = kSnailTurnVelocity[n].y;
    o->timer = 0xC;

    o->work30 = SnailCornerFrame(od, n);
    o->work32 = SnailCornerFrame(n, od);
    if (((((od - n) & 2) << 1) ^ (short)((unsigned short)o->state)) & 4) {
        o->state &= ~0x20;
    } else {
        o->state |= 0x20;
    }
    if (!(((unsigned short)o->state) & 0x80)) {
        s = (((n - od) & 2) - 1) << 12;
        t = s;
        if (!(((unsigned short)o->state) & 4)) t = -s;
        o->state += t;
        if ((((unsigned short)o->state) & 0xF000) == 0x5000 || (((unsigned short)o->state) & 0xF000) == 0xB000) {
            return 1;
        }
    }
    return 0;
}

short kSnailSlopeMasks[4];

static const unsigned short kSnailSlopeFrames[16] = {
    0xF, 0xF, 1, 1, 9, 9, 7, 7, 0xD, 0xD, 3, 3, 0xB, 0xB, 5, 5,
};

/* Wall crawler. Every table is indexed by the short d directly: the int
 * (short) extension is emitted after the table base, as in the target. */
void SnailUpdate(Object *o)
{
    short d;
    int r;
    short k, j;
    short c, t;
    int x, y;
    int dx, dy;
    int nx, ny;
    short u;

    d = ((unsigned short)o->state) & 7;
    if (!(((unsigned short)o->state) & 8)) {
        o->animFrame = 0;
        o->vy += 0x48;
        if (o->vy > 0x600) {
            o->vy = 0x600;
        }
        r = CollideMove12x12(o);
        if (r & 1) {
            goto kill;
        }
        if (r & 0xF000) {
            o->state = kSnailAttachDirection[(r >> 12) & 0xF] | (((unsigned short)o->state) & 0xFFF0) | ((o->flags & 1) << 2);
            o->timer = 0;
        }
        return;
    }
    if (o->timer != 0) {
        if (--o->timer == 4) {
            o->work30 = o->work32;
        }
        o->vy = 0;
        o->vx = 0;
        r = CollideMove12x12(o);
        if (r & 1) {
            goto kill;
        }
        if (r & 0xF000) {
            o->state = kSnailAttachDirection[(r >> 12) & 0xF] | (((unsigned short)o->state) & 0xFFF0) | ((o->flags & 1) << 2);
            o->timer = 0;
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
        o->animFrame = 0;
        o->state &= 0xFFF7;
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
            o->state ^= 4;
        } else {
            d += (d & 4) ? 1 : -1;
            if ((short)SnailTurnCorner(o, d)) {
                goto kill;
            }
        }
    }
    if (o->timer != 0) {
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
    o->work30 = (((unsigned short)o->state) & 3) << 2;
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
                o->work30 = kSnailSlopeFrames[t & 0xF];
            }
        }
    }
    if (k < 4) {
        goto set10;
    }
    if (((unsigned short)o->state) & 0x10) {
        o->state &= 0xFFEF;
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
    o->state |= 0x10;
anim:
    k = ((o->work30 + 1) & 3) << 10;
    if (!(((unsigned short)o->state) & 4)) {
        k = 0x800 - k;
    }
    if (o->timer != 0 && (((unsigned short)o->state) & 0x20)) {
        k += 0xC00;
    }
    o->animFrame = k | ((o->animFrame + 0x30) & 0x3FF);
}

extern unsigned short gPlayerCatchProgress;

/* 1 insn differs: `sra` vs `srl` for the last argument of SpriteDrawQuarterTurn
 * (target does not know the masked value is non-negative). */
void SnailDraw(Object *o)
{
    SpriteDef *p;
    short x, y;
    int cy;

    p = &gSpriteDefs[o->def->spriteBase];
    x = ((o->x >> 8) - (short)((unsigned short)gCameraXByDepth[0x20])) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = (short)((unsigned short)gCameraYByDepth[0x20]) - 16)) * 60 / 64 + 0x62;
    if (o->hookState != 0 && o->def->stunStarY != 1) {
        if (o->def->stunStarY != 0) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        if ((unsigned short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != -0x20) {
                SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags, p);
            } else {
                SpriteDrawTaperedFullSize(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags, p, (short)gPlayerCatchProgress >> 5);
            }
        }
    } else {
        SpriteDrawQuarterTurn(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags, &p[(o->animFrame >> 8) + 1],
                      (((short)o->work30 + 1) & 0xF) >> 2);
    }
}

void PiranhaUpdate(Object *o)
{
    unsigned short f;
    short st;
    Player *pl;

    f = o->flags;
    if (ObjectWalkTurnAtWall(o, 0x1C0, 0x40, 0x600)) {
        goto kill;
    }
    if (!(o->flags & 2)) {
        if ((short)++o->work30 >= 0x2E) {
            goto kill;
        }
    } else {
        o->work30 = 0;
    }
    st = o->timer;
    switch (st) {
    default:

        if (((unsigned short)o->flags ^ f) & 1) {
            if ((short)((unsigned short)o->state) >= 0) {
                if ((short)--o->state < 0) {
                    goto kill;
                }
            }
        }
        pl = &gPlayer;
        if (!(o->flags & 2)) {
            return;
        }

        if ((unsigned int)(pl->y - o->y + 0x6000) > 0x8000) {
            return;
        }
        if ((unsigned int)(pl->x - o->x + 0x5000) > 0xA000) {
            return;
        }
        o->timer = 2;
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
                o->state = 2;
                o->timer = 0;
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
    px = (unsigned int)pl->x >> 8;
    py = (unsigned int)pl->y >> 8;
    if ((gPlayer.flags & 0x3006) == 2) {
        if (pl->bodyFrame != 8 && pl->bodyFrame != 0x14) {
            goto off;
        }
        tbl = (pl->bodyFrame == 8) ? kPerchOffsetsPose8 : kPerchOffsetsPose20;
        for (i = 0; i < 3; i++) {
            gPerchPoints[i].flags &= ~2;
            if (pl->flags & 1) {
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
        gPerchPoints[i].flags |= 2;
    }
}

void BirdDraw(Object *o)
{
    SpriteDef *p;
    short sc;
    int s;
    int x, y;

    sc = o->work32;
    p = &gSpriteDefs[o->def->spriteBase];
    s = sc / 4;
    x = (o->x >> 8) * (s + 0x40) / 64 - ((unsigned short)gCameraXByDepth[s + 0x20]) + 0xA0;
    y = (o->y >> 8) * (s + 0x40) / 64 - ((unsigned short)gCameraYByDepth[s + 0x20]) + 0x70;
    if (!(o->flags & 1)) {
        p += 8;
    }
    SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[s + 0x25], x, y, sc + 0x80, p + (o->animFrame >> 8));
}

static inline unsigned short PerchAddPointInline(short x, short y, short z, short w)
{
    if (gPerchPointCount >= 0x20) {
        return 1;
    }
    gPerchPoints[gPerchPointCount].x = x;
    gPerchPoints[gPerchPointCount].y = y;
    gPerchPoints[gPerchPointCount].depth = z;
    gPerchPoints[gPerchPointCount].flags = w;
    return gPerchPointCount++;
}

int BirdInitNear(Object *o)
{
    o->state = 0x80;
    o->y -= 0x600;
    o->timer = (ObjectRandom() & 0x3FF) + 0xF0;
    o->work30 = 1;
    o->work32 = 0;
    o->state |= PerchAddPointInline(o->x >> 8, o->y >> 8, 0, 1) << 8;
    return 0;
}

int BirdInitFar(Object *o)
{
    o->state = 0x80;
    o->y -= 0x600;
    o->timer = (ObjectRandom() & 0x3FF) + 0xF0;
    o->work30 = 1;
    o->work32 = 0;
    o->state |= PerchAddPointInline(o->x >> 8, o->y >> 8, -0x20, 1) << 8;
    return 0;
}

int BirdTryApproachPerch(Object *o)
{
    int vx, a, d, tx;
    unsigned short px, py;
    short i, best, bestd;
    short dx, dy, adx, ady;
    PerchPoint *s;
    int t;

    if ((o->timer & 3) || (unsigned int)(o->vx + 0x17F) < 0x2FF) {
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
        if (s->flags & 1) {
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
    o->work30 = t;
    o->timer = 0x28;
    o->state = (u_short)((o->state & 0x80F8) | ((best << 8) | 4));
    return 1;
}

static inline void BirdStartFlappingInline(Object *o)
{
    o->work30 = (ObjectRandom() & 0x1FF) - 0x100;
    o->timer = (ObjectRandom() & 0x3F) + 0x5A;
    o->state = (((unsigned short)o->state) & 0xFFF8) | 1;
}

/* Bird: perches on sparks (gPerchPoints), state in unk2C & 7. */
void BirdUpdate(Object *o)
{
    PerchPoint *s;
    int t;
    short u;

    switch (((unsigned short)o->state) & 7) {
    default:
    case 0:
        s = &gPerchPoints[(((unsigned short)o->state) >> 8) & 0x7F];
        o->x = s->x << 8;
        o->y = s->y << 8;
        o->work32 = s->depth;
        if (((unsigned short)o->state) & 0x80) {
            o->animFrame += 0x40;
            if (o->animFrame >= 0x200) {
                o->animFrame &= 0xFF;
            }
        } else {
            o->animFrame = 0;
        }
        if ((short)--o->work30 < 0) {
            o->state ^= 0x80;
            if (((unsigned short)o->state) & 0x80) {
                o->work30 = 0x5A;
            } else {
                o->work30 = (ObjectRandom() & 0xFF) + 0x1E;
            }
        }
        if (!(s->flags & 2) && --o->timer != 0) {
            return;
        }
        if (!(((unsigned short)o->state) & 0x40)) {
            gPerchPoints[(((unsigned short)o->state) >> 8) & 0x7F].flags &= ~1;
        }
        o->vx = (ObjectRandom() & 0xFF) - 0x80;
        o->vy = -0x1000;
        BirdStartFlappingInline(o);
        return;
    case 1:
        if (o->work32 != 0) {
            o->work32 += (o->work32 >= 0) ? -1 : 1;
        }
        t = 0x1C0;
        o->animFrame = ((o->animFrame - 0x1A0) & 0x1FF) + 0x200;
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
        t = (short)o->work30 * 16;
        if (o->vy != t) {
            if (o->vy < t) {
                o->vy += 0x80;
            } else {
                o->vy -= 0x80;
            }
        }
        BirdTryApproachPerch(o);
        if (--o->timer == 0) {
            if ((unsigned short)ObjectRandom() < 0xC000) {
                o->timer = 0x3C;
                o->state = (((unsigned short)o->state) & 0xFFF8) | 2;
            } else {
                o->timer = o->flags & 1;
                o->state = (((unsigned short)o->state) & 0xFFF8) | 3;
            }
        }
        break;
    case 2:
        if (o->work32 != 0) {
            o->work32 += (o->work32 >= 0) ? -1 : 1;
        }
        t = 0x1C0;
        o->animFrame = 0x400;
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
        if (--o->timer == 0) {
            BirdStartFlappingInline(o);
        }
        break;
    case 3:
        if (o->work32 <= 0x20) {
            o->work32++;
        }
        if ((unsigned int)(o->vx + 0xC0) <= 0x180) {
            o->animFrame = 0x500;
        } else {
            o->animFrame = 0x400;
        }
        if (o->vx <= 0) {
            o->flags |= 1;
        } else {
            o->flags &= ~1;
        }
        t = (o->timer & 1) ? 0x1C0 : -0x1C0;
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
                o->timer ^= 1;
            } else {
                o->timer = 0x1E;
                o->state = (((unsigned short)o->state) & 0xFFF8) | 2;
            }
        }
        break;
    case 4:
        if ((short)o->work30 < 0) {
            o->animFrame = ((o->animFrame - 0x1A0) & 0x1FF) + 0x200;
        } else {
            o->animFrame = 0x400;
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
        s = &gPerchPoints[(((unsigned short)o->state) >> 8) & 0x7F];
        o->vy += (short)o->work30;
        if (s->depth != o->work32) {
            if (s->depth < o->work32) {
                o->work32--;
            } else {
                o->work32++;
            }
        }
        if (s->flags & 1) {
            BirdStartFlappingInline(o);
        }
        if ((unsigned short)((o->x >> 8) - s->x + 2) < 5 && (unsigned short)((o->y >> 8) - s->y + 2) < 5) {
            if ((s->flags & 3) || (unsigned short)ObjectRandom() < 0x4000) {
                BirdStartFlappingInline(o);
            } else {
                s->flags |= 1;
                o->state = (((unsigned short)o->state) & 0xFFF8) | 0x80;
                o->timer = (ObjectRandom() & 0x3FF) + 0xF0;
                o->work30 = 1;
            }
        }
        if (--o->timer == 0) {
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
        o->work30 = -0x80;
        if ((((unsigned short)o->state) & 7) != 1) {
            o->timer = (ObjectRandom() & 0x3F) + 0x5A;
            o->state = (((unsigned short)o->state) & 0xFFF8) | 1;
        }
    }
}

void SplashUpdateFast(Object *o)
{
    o->animFrame += 0xA0;
    if (o->animFrame >= 0x700) {
        ObjectVanish(o);
    }
}

void SplashUpdateSlow(Object *o)
{
    o->animFrame += 0x40;
    if (o->animFrame >= 0x600) {
        ObjectVanish(o);
    }
}

void PuffUpdate(Object *o)
{
    unsigned short n;
    Player *pl;

    o->animFrame += 0x50;
    if (o->animFrame < 0xD00) {
        return;
    }
    o->flags = o->work32;
    if (!(o->flags & 0x8000)) {
        return;
    }
    n = o->work30;
    o->work32 = 0;
    o->work30 = 0;
    o->animFrame = 0;
    o->type = n & 0xFF;
    o->def = &gObjectDefs[n & 0xFF];
    pl = &gPlayer;
    if ((!(n & 0x8000)
         && (unsigned int)(pl->y - o->y + 0x2000) <= 0x4000
         && (unsigned int)(pl->x - o->x + 0x2000) <= 0x4000)
        || (o->def->move(o) & 1)) {
        o->flags = 0;
    }
}

int BackpackInit(Object *o)
{
    o->y += 0x200;
    return ((unsigned short)gStageRunFlags) & 1;
}
