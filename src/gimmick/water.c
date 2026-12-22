#include "common.h"
#include "psyq/libgpu.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/sprite.h"
#include "game/util.h"

short gDrawBufferIndex;

short gGimmickPrimUsed;
short gWaterPhase;

extern short gCameraCenterY;

int *gGimmickPrims;

short gWaterMode; /* water mode */
short gWaterBaseLevel; /* water base level */
SpriteDef *gWaterSprite; /* water sprite */
short gWaterLevel; /* water level */
short gPrevWaterLevel; /* previous water level */

void WaterDraw(void)
{
    POLY_FT4 *p;
    TILE *t;
    short w;
    short h;
    short sy;
    short sx;
    short x;
    short nx;
    short hh;
    short cur;
    short prev;
    short ty;

    gPrevWaterLevel = gWaterLevel;
    switch (gWaterMode) {
    case 0:
        h = gWaterSprite->h;
        w = gWaterSprite->w;
        gWaterLevel = gWaterBaseLevel;
        sy = (gWaterBaseLevel - gCameraCenterY) * 72 / 64 + 0x70;
        if (sy >= 0xE1) {
            return;
        }
        sx = gCameraXByDepth[0x20] * 72 / 64;
        x = sx;
        while ((u16)x >= (u16)w) {
            if (x >= 0) {
                x = x % w;
            } else {
                x = w - (short)(-x % w + 1);
            }
        }
        hh = h * (MathNestedSine(gWaterPhase * 4, kWaterWaveParams) + 0x20) / 64;
        sx = sx / w * w;
        cur = MathNestedSine(sx + gWaterPhase * 2, kWaterWaveParams);
        x = -x - 8;
        if (x < 0x148) {
            do {
                prev = cur;
                cur = MathNestedSine(w + (sx + gWaterPhase * 2), kWaterWaveParams);
                if ((unsigned)(gGimmickPrimUsed + 0x14) >= 0x601) {
                    break;
                }
                p = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
                gGimmickPrimUsed += 0x14;
                SetPolyFT4(p);
                SetShadeTex(p, 1);
                SetSemiTrans(p, 1);
                nx = x + w;
                p->tpage = ((u16)gWaterSprite->tpage);
                p->clut = gWaterSprite->clut;
                p->x0 = x + prev;
                p->y0 = sy;
                p->x1 = cur + nx;
                p->y1 = sy;
                p->x2 = x + prev;
                p->y2 = sy + hh;
                p->x3 = cur + nx;
                p->y3 = sy + hh;
                p->u0 = gWaterSprite->u;
                p->v0 = gWaterSprite->v;
                p->u1 = gWaterSprite->u + w;
                p->v1 = gWaterSprite->v;
                p->u2 = gWaterSprite->u;
                p->v2 = gWaterSprite->v + h;
                p->u3 = gWaterSprite->u + w;
                p->v3 = gWaterSprite->v + h;
                AddPrim(&gOtWater[gDrawBufferIndex], p);
                x = nx;
                sx += w;
            } while (nx < 0x148);
        }
        ty = sy + hh;
        if (ty < 0xE0 && (unsigned)(gGimmickPrimUsed + 8) < 0x601) {
            t = (TILE *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += 8;
            SetTile(t);
            SetShadeTex(t, 0);
            SetSemiTrans(t, 1);
            t->r0 = 0;
            t->g0 = 0x8B;
            t->b0 = 0x83;
            t->x0 = 0;
            t->y0 = ty;
            t->w = 0x140;
            t->h = 0xE0 - ty;
            AddPrim(&gOtWater[gDrawBufferIndex], t);
        }
        break;
    case 1:
    {
        int d;
        short ybot;
        short dh;
        short xx;

        h = gWaterSprite->h;
        w = gWaterSprite->w;
        gWaterLevel = gWaterBaseLevel + kSinTable[(gWaterPhase * 8) & 0x3FF] / 64;
        sy = (gWaterLevel - gCameraCenterY) * 72 / 64 + 0x70;
        if (sy >= 0xE1) {
            return;
        }
        sx = (gWaterPhase + gCameraXByDepth[0x20]) * 72 / 64;
        xx = sx;
        while ((u16)xx >= (u16)w) {
            if (xx >= 0) {
                xx = xx % w;
            } else {
                xx = w - (short)(-xx % w + 1);
            }
        }
        prev = kSinTable[(gWaterPhase * 8 + 0x200) & 0x3FF] / 128;
        cur = MathNestedSine(w + (sx + gWaterPhase * 2), kWaterWaveParams);
        d = kSinTable[(gWaterPhase * 8 + 0x80) & 0x3FF] * 3 / 512;
        ybot = sy + (h + d) / 2;
        dh = sy - d - ybot;
        gWaterLevel = gWaterLevel + (h - dh) / 4 - 2;
        xx = -xx - 8;
        if (xx < 0x148) {
            do {
                if ((unsigned)(gGimmickPrimUsed + 0x14) < 0x601) {
                p = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
                gGimmickPrimUsed += 0x14;
                SetPolyFT4(p);
                SetShadeTex(p, 1);
                SetSemiTrans(p, 1);
                p->tpage = ((u16)gWaterSprite->tpage);
                p->clut = gWaterSprite->clut;
                nx = xx + w;
                p->x0 = xx + prev;
                p->y0 = ybot + dh;
                p->x1 = prev + nx;
                p->y1 = ybot + dh;
                p->x2 = xx + cur;
                p->y2 = ybot;
                p->x3 = cur + nx;
                p->y3 = ybot;
                p->u0 = gWaterSprite->u;
                p->v0 = gWaterSprite->v;
                p->u1 = gWaterSprite->u + w - 1;
                p->v1 = gWaterSprite->v;
                p->u2 = gWaterSprite->u;
                p->v2 = gWaterSprite->v + h;
                p->u3 = gWaterSprite->u + w - 1;
                p->v3 = gWaterSprite->v + h;
                AddPrim(&gOtWater[gDrawBufferIndex], p);
                xx = nx;
                sx += w;
                } else {
                    break;
                }
            } while (nx < 0x148);
        }
        sy = ybot;
        if (sy < 0xE0 && (unsigned)(gGimmickPrimUsed + 8) < 0x601) {
            t = (TILE *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += 8;
            SetTile(t);
            SetShadeTex(t, 0);
            SetSemiTrans(t, 1);
            t->r0 = 0;
            t->g0 = 0x53;
            t->b0 = 0x79;
            t->x0 = 0;
            t->y0 = sy;
            t->w = 0x140;
            t->h = 0xE0 - sy;
            AddPrim(&gOtWater[gDrawBufferIndex], t);
        }
        break;
    }
    }
}
