#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/player.h"

static inline int PlayerIsCrushedByMap(BoxBody *o)
{
    BoxBody tmp;

    if (((u16)o->flags) & 0x2000) {
        return 0;
    }
    tmp = *o;
    return CollideMove16x32(&tmp) & 1;
}

void LoadLiftUpdate(Lift *p, short id, short lim)
{
    short d;
    short y;
    short y0;

    LoadLiftApplyLoad(p, id, p->restSpeed);
    if (p->travel == 0) {
        if (p->restSpeed >= 0) {
            if (p->speed < 0) {
                p->speed = 0;
            }
        }
        if (p->restSpeed < 0) {
            if (p->speed > 0) {
                p->speed = 0;
            }
        }
    }
    d = 0;
    y = y0 = p->pos[0];
    p->speedAccum += p->speed;
    if (p->speedAccum & 0xFF00) {
        d = p->speedAccum >> 8;
        p->speedAccum &= 0xFF;
        if (p->travel != 0) {
            p->pos[0] += d;
            if (p->pos[0] < lim) {
                p->pos[0] = lim;
            }
            if (p->pos[0] >= p->travel * 8) {
                p->pos[0] = p->travel * 8;
            }
            d = p->pos[0] - y;
        } else {
            p->pos[0] += d;
            if (p->spacing[0] != 0) {
                p->pos[0] = p->pos[0] % p->spacing[0];
            }
        }
        y = p->pos[0];
    }
    if (id < 0x48) {
        LoadLiftMoveTiles(p, id, y, y0, d, lim);
    } else {
        TallLoadLiftMoveTiles(p, id, y, y0, d, lim);
    }
    if (d != 0 && PlayerIsCrushedByMap(&gPlayer)) {
        if (id < 0x48) {
            LoadLiftMoveTiles(p, id, y0, y, d, lim);
        } else {
            TallLoadLiftMoveTiles(p, id, y0, y, d, lim);
        }
        p->speed = 0;
        d = 0;
    }
    gTileAttrMoveY[id] = d;
}

void LoadLiftDraw(Lift *p, short s, short yoff)
{
    short i;
    short x;
    short y;
    short off;
    u16 e;
    u16 tx;
    u16 ty;
    u16 w;
    short h;

    w = p->travel;
    for (i = 0; i < 8; i++) {
        e = p->height[i];
        if (p->height[i] != 0) {
            tx = p->tileX[i] * 8;
            ty = p->tileY[i] * 8;
            x = tx;
            if (gCameraX < x + 0x45 && x - 0x15 <= gCameraX + 0x140) {
                if (w != 0) {
                    y = ty + ((u16)p->pos[i]) - yoff;
                    if (gCameraY < y + 0x27 && y - 0xF <= gCameraY + 0xE0) {
                        LiftDrawClipped(x, y, ty, e * 8, p->spriteIndex, s);
                    }
                } else {
                    h = e * 8;
                    for (off = ((u16)p->pos[i]) - yoff; off < h + 0x10; off += ((u16)p->spacing[i])) {
                        y = ty + off;
                        if (y + 0x27 > gCameraY && y - 0xF <= gCameraY + 0xE0) {
                            LiftDrawClipped(tx, y, ty, h, p->spriteIndex, s);
                        }
                    }
                }
            }
        }
    }
}

void TallLoadLiftDraw(Lift *p, short s, short yoff)
{
    short i;
    short x;
    short y;
    u16 e;
    u16 ty;

    for (i = 0; i < 8; i++) {
        e = p->height[i];
        if (p->height[i] != 0) {
            ty = p->tileY[i] * 8;
            x = p->tileX[i] * 8;
            if (gCameraX < x + 0x2D && x - 0x15 <= gCameraX + 0x140) {
                y = ty + ((u16)p->pos[i]) - yoff;
                if (gCameraY < y + 0x3F && y - 0xF <= gCameraY + 0xE0) {
                    LiftDrawClipped(x, y, ty, e * 8, p->spriteIndex, s);
                }
            }
        }
    }
}

