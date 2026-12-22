#include "common.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/stage.h"

unsigned char *gMapShapes;
unsigned char *gMapAttrs;

short gMapWidth;

static inline short PistonStepInline(Piston *p)
{
    short d = 0;
    short old;
    short step;

    p->speedAccum += p->speed;
    if (p->speedAccum & 0xFF00) {
        step = p->speedAccum >> 8;
        old = p->pos;
        p->speedAccum &= 0xFF;
        if (p->pauseTimer) {
            p->pauseTimer--;
        } else {
            p->pos += step;
            if (p->pos < 0) {
                p->pos = 0;
                p->speed = -p->speed;
                p->pauseTimer = p->pauseRetracted;
            }
            if (p->pos >= p->stroke) {
                p->pos = p->stroke - 1;
                p->speed = -p->speed;
                p->pauseTimer = p->pauseExtended;
            }
            d = p->pos - old;
        }
    }
    return d;
}

void FloorPistonUpdate(Piston *p, short n)
{
    static const u8 tbl[] = { 8, 7, 6, 5, 4, 3, 2, 1, 0 };
    short d;
    short h;
    short r;
    short i;
    u8 a;
    u8 b;
    short idx;
    u8 *q;

    d = PistonStepInline(p);
    gTileAttrMoveY[n] = -d;
    if (d == 0) {
        return;
    }
    h = p->stroke - p->pos;
    if (d < 0) {
        r = (h - 1) >> 3;
        if (p->pos != 0) {
            a = tbl[((h - 1) & 7) + 1];
        } else {
            a = 0;
        }
    } else {
        r = h >> 3;
        a = tbl[h & 7];
    }
    b = 0;
    if (a != 0) {
        b = n;
    }
    for (i = 0; i < 8; i++) {
        if (p->height[i] != 0 && (u16)r < (u16)p->height[i]) {
            idx = p->tileX[i] + (p->tileY[i] + r) * gMapWidth;
            q = gMapShapes + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = a;
            q = gMapAttrs + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = b;
        }
    }
}

void CeilingPistonUpdate(Piston *p, short n)
{
    static const u8 tbl[] = { 8, 9, 10, 11, 12, 13, 14, 15, 0 };
    short d;
    short h;
    short r;
    short i;
    u8 a;
    u8 b;
    short idx;
    u8 *q;

    d = PistonStepInline(p);
    gTileAttrMoveY[n] = d;
    if (d == 0) {
        return;
    }
    h = p->stroke - p->pos;
    if (d < 0) {
        r = (h - 1) >> 3;
        if (p->pos != 0) {
            a = tbl[((h - 1) & 7) + 1];
        } else {
            a = 0;
        }
    } else {
        r = h >> 3;
        a = tbl[h & 7];
    }
    b = 0;
    if (a != 0) {
        b = n;
    }
    for (i = 0; i < 8; i++) {
        if (p->height[i] != 0 && (u16)r < (u16)p->height[i]) {
            idx = p->tileX[i] + (p->tileY[i] + p->height[i] - 1 - r) * gMapWidth;
            q = gMapShapes + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = a;
            q = gMapAttrs + idx;
            q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = b;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/gimmick/piston", D_80010704);

extern short gCameraCenterY;

/* The shorts are scaled with `<< 3` and `<< 2`, not `* 8` and `* 4`: the target
 * loads them with lhu, which cc1 only does for the shift. In y the order
 * `- 1 - p->unk6` gives the target's x - (unk6 + 1); written as
 * `- p->unk6 - 1` the constant is added last. */
void FloorPistonDraw(Piston *p, short s)
{
    short i;
    short x;
    short y;
    short h;
    short c;
    u16 ty;

    if (p->pos == 0) {
        return;
    }
    for (i = 0; i < 8; i++) {
        if (p->height[i] != 0) {
            ty = ((u16)p->tileY[i]) * 8;
            y = ty + p->stroke - 1 - p->pos;
            x = ((u16)p->tileX[i]) * 8;
            if (gCameraX < x + 0x45 && x - 0x15 <= gCameraX + 0x140) {
                h = p->height[i] << 3;
                if (p->pos < p->stroke - h) {
                    continue;
                }
                if (y + h + 0xF > gCameraY && y - 0xF <= gCameraY + 0xE0) {
                    c = gStageFrameCount << 2;
                    PistonDrawBody(x, y, ty + h - y, 0, c, s);
                    if (gCameraYByDepth[0x20] < y) {
                        PistonDrawCap(x, y, c, p->spriteIndex, 0x9D);
                    }
                }
            }
        }
    }
}

void CeilingPistonDraw(Piston *p, short s)
{
    short i;
    short x;
    short y;
    short h;
    short c;
    short ty;

    if (p->pos == 0) {
        return;
    }
    for (i = 0; i < 8; i++) {
        if (p->height[i] != 0) {
            ty = ((u16)p->tileY[i]) * 8;
            y = ty - (p->stroke - (p->height[i] << 3)) + p->pos;
            x = ((u16)p->tileX[i]) * 8;
            if (gCameraX < x + 0x45 && x - 0x15 <= gCameraX + 0x140) {
                h = p->height[i] << 3;
                if (p->pos < p->stroke - h) {
                    continue;
                }
                if (y + 0xF > gCameraY && ty - 0xF <= gCameraY + 0xE0) {
                    c = -(gStageFrameCount << 2);
                    PistonDrawBody(x, ty, y - ty, ty - y, c, s);
                    if (y < gCameraCenterY) {
                        PistonDrawCap(x, y - 1, c, p->spriteIndex, 0x40);
                    }
                }
            }
        }
    }
}

