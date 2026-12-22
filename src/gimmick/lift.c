#include "common.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/player.h"
#include "game/util.h"

unsigned char *gMapShapes; /* map layer A (tile bytes), row stride gMapWidth */
unsigned char *gMapAttrs; /* map layer B (collision?) */
short gMapWidth; /* map row stride (tiles) */

short MathAtan2(short dx, short dy);

void LiftStampTiles(short x, short y, int v, short h, short t)
{
    int row;
    short r;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += ((unsigned short)gMapWidth) * row;
    p = gMapShapes + x;
    q = gMapAttrs + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = kLiftTopTiles[t + (y & 7)];
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)((unsigned short)gMapWidth);
    q += (short)((unsigned short)gMapWidth);
    if (row + 1 >= h) {
        return;
    }
    if (row + 1 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 8;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)((unsigned short)gMapWidth);
    q += (short)((unsigned short)gMapWidth);
    if (row + 2 >= h) {
        return;
    }
    if (row + 2 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 8;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
    }
    p += (short)((unsigned short)gMapWidth);
    q += (short)((unsigned short)gMapWidth);
    if (row + 3 >= h) {
        return;
    }
    if (row + 3 >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = kLiftBottomTiles[t + (y & 7)];
        if (kLiftBottomTiles[y & 7] != 0) {
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = v;
        }
    }
}

/* 4 insns differ: the original looks like a fully unrolled 4-iteration loop
 * (r = row + i); our cse uses r instead of row for row + 1. */
void LiftClearTiles(short x, short y, short h, short unused)
{
    int row;
    short r;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += ((unsigned short)gMapWidth) * row;
    p = gMapShapes + x;
    q = gMapAttrs + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)((unsigned short)gMapWidth);
    q += (short)((unsigned short)gMapWidth);
    r = row + 1;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)((unsigned short)gMapWidth);
    q += (short)((unsigned short)gMapWidth);
    r = row + 2;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
    p += (short)((unsigned short)gMapWidth);
    q += (short)((unsigned short)gMapWidth);
    r = row + 3;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = 0;
        q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = 0;
    }
}

/* Logic/structure match; register allocation of y vs (y >> 3) is swapped
 * (orig: row in $a1, y copy in $t2), 13 insns differ. */
void TallLiftStampTiles(short x, short y, int v, short h, short t)
{
    int row;
    short r;
    short i;
    unsigned char *p;
    unsigned char *q;

    row = y >> 3;
    x += ((unsigned short)gMapWidth) * row;
    p = gMapShapes + x;
    q = gMapAttrs + x;
    r = row;
    if (r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = kTallLiftTopTiles[t + (y & 7)];
        q[0] = q[1] = q[2] = v;
    }
    p += (short)((unsigned short)gMapWidth);
    q += (short)((unsigned short)gMapWidth);
    for (i = 0; i < 5; i++) {
        if (++r >= h) {
            return;
        }
        if (r >= 0) {
            p[0] = p[1] = p[2] = 8;
            q[0] = q[1] = q[2] = v;
        }
        p += (short)((unsigned short)gMapWidth);
        q += (short)((unsigned short)gMapWidth);
    }
    if (++r >= h) {
        return;
    }
    if (r >= 0) {
        p[0] = p[1] = p[2] = kTallLiftBottomTiles[t + (y & 7)];
        if (kTallLiftBottomTiles[y & 7] != 0) {
            q[0] = q[1] = q[2] = v;
        }
    }
}

void LoopLiftUpdate(Lift *o, short id)
{
    short i;
    short off;
    short yy;
    short h;

    if ((short)((unsigned short)o->speed) >= 0) {
        o->speedAccum += ((unsigned short)o->speed);
        if (o->speedAccum & 0xFF00) {
            o->speedAccum &= 0xFF;
            for (i = 0; i < 8; i++) {
                if (o->height[i] != 0) {
                    o->pos[i]--;
                    if (o->pos[i] < 0) {
                        o->pos[i] = ((unsigned short)o->spacing[i]) - 1;
                    }
                    off = o->tileX[i] + o->tileY[i] * ((unsigned short)gMapWidth);
                    h = o->height[i];
                    for (yy = o->pos[i] - 0x18; yy < h * 8; yy += ((unsigned short)o->spacing[i])) {
                        LiftStampTiles(off, yy, id, h, 0);
                    }
                }
            }
            gTileAttrMoveY[id] = -1;
        } else {
            gTileAttrMoveY[id] = 0;
        }
    } else {
        o->speedAccum -= ((unsigned short)o->speed);
        if (o->speedAccum & 0xFF00) {
            o->speedAccum &= 0xFF;
            for (i = 0; i < 8; i++) {
                if (o->height[i] != 0) {
                    o->pos[i]++;
                    if (o->pos[i] >= (short)((unsigned short)o->spacing[i])) {
                        o->pos[i] = 0;
                    }
                    off = o->tileX[i] + o->tileY[i] * ((unsigned short)gMapWidth);
                    h = o->height[i];
                    for (yy = o->pos[i] - 0x18; yy < h * 8; yy += ((unsigned short)o->spacing[i])) {
                        LiftStampTiles(off, yy, id, h, 1);
                    }
                }
            }
            gTileAttrMoveY[id] = 1;
        } else {
            gTileAttrMoveY[id] = 0;
        }
    }
}

void LoopLiftDraw(Lift *o, short arg1)
{
    short i;
    short f;
    short px;
    short py;
    short sy;
    short hh;
    short yy;
    unsigned short h;

    f = ((unsigned short)o->speed) >> 15;
    for (i = 0; i < 8; i++) {
        h = o->height[i];
        if (o->height[i] != 0) {
            px = o->tileX[i] * 8;
            py = o->tileY[i] * 8;
            if (gCameraX < px + 0x45 && !(px - 0x15 > gCameraX + 0x140)) {
                yy = o->pos[i] + (short)(f - 0x18);
                hh = h << 3;
                for (; yy < hh + 0x10; yy += ((unsigned short)o->spacing[i])) {
                    sy = py + yy;
                    if (sy + 0x27 > gCameraY && !(sy - 0xF > gCameraY + 0xE0)) {
                        LiftDrawClipped(px, sy, py, hh, o->spriteIndex, arg1);
                    }
                }
            }
        }
    }
}

short RopeGetPullOnSurface(short id, Player *p)
{
    int sum;
    short i;
    RopeNode *r;
    short a;

    if ((p->ropeState & 0xC000) != 0xC000) {
        return 0;
    }
    sum = 0;
    r = p->ropeNodes;
    for (i = 0; i <= p->ropeNodeCount; i++) {
        if (r->tileAttr == id) {
            if (i == 0) {
                a = MathAtan2(r[1].x - r->x, r[1].y - r->y);
                sum += kSinTable[(a - 0x100) & 0x3FF];
                if (r->flags & 0x8000) {
                    a = (r->flags & 0xFF) * 4;
                    if (r->flags & 0x2000) {
                        a -= 0x100;
                    } else {
                        a += 0x100;
                    }
                    sum += kSinTable[a & 0x3FF];
                }
            } else if (r->flags & 0x8000) {
                a = MathAtan2(r[1].x - r->x, r[1].y - r->y);
                sum += kSinTable[(a - 0x100) & 0x3FF];
                a = MathAtan2(r[-1].x - r->x, r[-1].y - r->y);
                sum += kSinTable[(a - 0x100) & 0x3FF];
            }
        }
        r++;
    }
    if (sum == 0) {
        return 0;
    }
    i = p->ropeLength - p->ropeRestLength - 4;
    if (i < 0) {
        i = 0;
    }
    if (i >= 0x20) {
        i = 0x20;
    }
    return sum * i / 1024;
}

void LoadLiftApplyLoad(Lift *o, short id, short target)
{
    Player *p;
    short a;
    short d;
    short s;
    short ny;
    RopeNode *r;

    p = &gPlayer;
    if (p->floorAttr == id && (((unsigned short)p->flags) & 0x1002)) {
        o->speed += 8 + (p->prevVy >> 3);
        if ((p->ropeState & 0xC000) == 0xC000) {
            r = &p->ropeNodes[p->ropeNodeCount];
            a = MathAtan2(r[0].x - r[1].x, r[0].y - r[1].y);
            s = kSinTable[(a - 0x100) & 0x3FF];
            d = p->ropeLength - p->ropeRestLength - 4;
            if (d < 0) {
                d = 0;
            }
            if (d >= 0x20) {
                d = 0x20;
            }
            o->speed += s * d / 1024;
        }
    }
    o->speed += RopeGetPullOnSurface(id, p);
    if (o->speed > target) {
        o->speed -= 2;
        if (o->speed < target) {
            o->speed = target;
        }
    } else if (o->speed < target) {
        o->speed += 2;
        if (o->speed > target) {
            o->speed = target;
        }
    }
    if (o->speed < -o->maxSpeed) {
        o->speed = -o->maxSpeed;
    }
    if (o->speed > o->maxSpeed) {
        o->speed = o->maxSpeed;
    }
}

void LoadLiftMoveTiles(Lift *o, short v, short y, short y2, short clear, short yofs)
{
    short i;
    int f;
    short yy;
    short tx;
    short h;

    f = o->travel;
    for (i = 0; i < 8; i++) {
        if (o->height[i] == 0) {
            continue;
        }
        o->pos[i] = y;
        tx = o->tileX[i] + o->tileY[i] * ((unsigned short)gMapWidth);
        h = o->height[i];
        if (f != 0) {
            if (clear) {
                LiftClearTiles(tx, y2 - yofs, h, 0);
            }
            LiftStampTiles(tx, y - yofs, v, h, 0);
        } else {
            for (yy = y - yofs; yy < h * 8; yy += ((unsigned short)o->spacing[i])) {
                if (clear) {
                    LiftClearTiles(tx, y2 + (yy - y), h, 0);
                }
                LiftStampTiles(tx, yy, v, h, 0);
            }
        }
    }
}

void TallLoadLiftMoveTiles(Lift *o, short v, short y, short y2, short clear, short yofs)
{
    short i;
    short j;
    short r;
    int row;
    short tx;
    short h;
    unsigned short w;
    unsigned char *p;
    unsigned char *q;

    for (i = 0; i < 8; i++) {
        if (o->height[i] == 0) {
            continue;
        }
        o->pos[i] = y;
        tx = o->tileX[i] + o->tileY[i] * ((unsigned short)gMapWidth);
        w = ((unsigned short)gMapWidth);
        h = o->height[i];
        if (clear) {
            short off;

            row = (short)(y2 - yofs) >> 3;
            off = tx + w * row;
            p = gMapShapes + off;
            q = gMapAttrs + off;
            r = row;
            for (j = 0; j < 7; j++) {
                if (r >= h) {
                    break;
                }
                if (r >= 0) {
                    p[0] = p[1] = p[2] = 0;
                    q[0] = q[1] = q[2] = 0;
                }
                r++;
                p += (short)((unsigned short)gMapWidth);
                q += (short)((unsigned short)gMapWidth);
            }
        }
        TallLiftStampTiles(tx, y - yofs, v, h, 0);
    }
}
