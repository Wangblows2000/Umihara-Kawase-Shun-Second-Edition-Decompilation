/* The water: level of the frame and drawing. The surface is a strip of wave pictures across the screen, below it
   lies a half transparent tile. It is nearer than the play plane (scale 72/64). */

#include "common.h"
#include "psyq/libgpu.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/sprite.h"
#include "game/util.h"

/* Defined here: reached through $gp */
int *gGimmickPrims;
short gGimmickPrimUsed;
short gDrawBufferIndex;
short gWaterPhase;
short gWaterMode;
short gWaterBaseLevel;
short gWaterLevel;
short gPrevWaterLevel;
SpriteDef *gWaterSprite;

extern short gCameraCenterY; /* as a scalar: another addressing form than in map.h */

/* gGimmickPrimUsed counts words, but the water reserves the size in shorts: twice as much as needed */
#define WATER_PRIM_SIZE(type) (sizeof(type) / sizeof(short))

#define WATER_SCALE(d) ((d) * 72 / 64)

/* Computes gWaterLevel and draws the water; also called for stages without water (level at the lower edge of the
   map). WATER_SWAYING: the level stands still, the strip sways and changes its height. WATER_WAVES: the level goes
   up and down and the waves roll. */
void WaterDraw(void) {
    POLY_FT4 *poly;
    TILE *tile;
    short w;
    short h;
    short y;
    short phase;
    short x;
    short nextX;
    short stripHeight;
    short sway;
    short prevSway;
    short tileY;
    int swell;
    short bottom;
    short topOffset;

    gPrevWaterLevel = gWaterLevel;
    switch (gWaterMode) {
    case WATER_SWAYING:
        h = gWaterSprite->h;
        w = gWaterSprite->w;
        gWaterLevel = gWaterBaseLevel;
        y = WATER_SCALE(gWaterBaseLevel - gCameraCenterY) + SCREEN_HEIGHT / 2;
        if (y > SCREEN_HEIGHT) {
            return;
        }
        phase = WATER_SCALE(gCameraXByDepth[DEPTH_FRONT]);
        x = phase;
        while ((u_short)x >= (u_short)w) {
            if (x >= 0) {
                x = x % w;
            } else {
                x = w - (short)(-x % w + 1);
            }
        }
        stripHeight = h * (MathNestedSine(gWaterPhase * 4, kWaterWaveParams) + 0x20) / 64;
        phase = phase / w * w;
        sway = MathNestedSine(phase + gWaterPhase * 2, kWaterWaveParams);
        x = -x - 8;
        while (x < SCREEN_WIDTH + 8) {
            prevSway = sway;
            sway = MathNestedSine(w + (phase + gWaterPhase * 2), kWaterWaveParams);
            if (gGimmickPrimUsed + WATER_PRIM_SIZE(POLY_FT4) > GIMMICK_PRIM_WORDS) {
                break;
            }
            poly = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += WATER_PRIM_SIZE(POLY_FT4);
            SetPolyFT4(poly);
            SetShadeTex(poly, 1);
            SetSemiTrans(poly, 1);
            nextX = x + w;
            poly->tpage = gWaterSprite->tpage;
            poly->clut = gWaterSprite->clut;
            poly->x0 = x + prevSway;
            poly->y0 = y;
            poly->x1 = sway + nextX;
            poly->y1 = y;
            poly->x2 = x + prevSway;
            poly->y2 = y + stripHeight;
            poly->x3 = sway + nextX;
            poly->y3 = y + stripHeight;
            poly->u0 = gWaterSprite->u;
            poly->v0 = gWaterSprite->v;
            poly->u1 = gWaterSprite->u + w;
            poly->v1 = gWaterSprite->v;
            poly->u2 = gWaterSprite->u;
            poly->v2 = gWaterSprite->v + h;
            poly->u3 = gWaterSprite->u + w;
            poly->v3 = gWaterSprite->v + h;
            AddPrim(&gOtWater[gDrawBufferIndex], poly);
            x = nextX;
            phase += w;
        }
        tileY = y + stripHeight;
        if (tileY < SCREEN_HEIGHT && gGimmickPrimUsed + WATER_PRIM_SIZE(TILE) <= GIMMICK_PRIM_WORDS) {
            tile = (TILE *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += WATER_PRIM_SIZE(TILE);
            SetTile(tile);
            SetShadeTex(tile, 0);
            SetSemiTrans(tile, 1);
            tile->r0 = 0;
            tile->g0 = 0x8B;
            tile->b0 = 0x83;
            tile->x0 = 0;
            tile->y0 = tileY;
            tile->w = SCREEN_WIDTH;
            tile->h = SCREEN_HEIGHT - tileY;
            AddPrim(&gOtWater[gDrawBufferIndex], tile);
        }
        break;
    case WATER_WAVES:
        h = gWaterSprite->h;
        w = gWaterSprite->w;
        gWaterLevel = gWaterBaseLevel + kSinTable[(gWaterPhase * 8) & ANGLE_MASK] / 64;
        y = WATER_SCALE(gWaterLevel - gCameraCenterY) + SCREEN_HEIGHT / 2;
        if (y > SCREEN_HEIGHT) {
            return;
        }
        phase = WATER_SCALE(gWaterPhase + gCameraXByDepth[DEPTH_FRONT]);
        x = phase;
        while ((u_short)x >= (u_short)w) {
            if (x >= 0) {
                x = x % w;
            } else {
                x = w - (short)(-x % w + 1);
            }
        }
        /* here prevSway moves the upper edge of the strip and sway the lower edge */
        prevSway = kSinTable[(gWaterPhase * 8 + ANGLE_FULL / 2) & ANGLE_MASK] / 128;
        sway = MathNestedSine(w + (phase + gWaterPhase * 2), kWaterWaveParams);
        swell = kSinTable[(gWaterPhase * 8 + ANGLE_QUARTER / 2) & ANGLE_MASK] * 3 / 512;
        bottom = y + (h + swell) / 2;
        topOffset = y - swell - bottom;
        gWaterLevel = gWaterLevel + (h - topOffset) / 4 - 2;
        x = -x - 8;
        while (x < SCREEN_WIDTH + 8) {
            if (gGimmickPrimUsed + WATER_PRIM_SIZE(POLY_FT4) > GIMMICK_PRIM_WORDS) {
                break;
            }
            poly = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += WATER_PRIM_SIZE(POLY_FT4);
            SetPolyFT4(poly);
            SetShadeTex(poly, 1);
            SetSemiTrans(poly, 1);
            poly->tpage = gWaterSprite->tpage;
            poly->clut = gWaterSprite->clut;
            nextX = x + w;
            poly->x0 = x + prevSway;
            poly->y0 = bottom + topOffset;
            poly->x1 = prevSway + nextX;
            poly->y1 = bottom + topOffset;
            poly->x2 = x + sway;
            poly->y2 = bottom;
            poly->x3 = sway + nextX;
            poly->y3 = bottom;
            poly->u0 = gWaterSprite->u;
            poly->v0 = gWaterSprite->v;
            poly->u1 = gWaterSprite->u + w - 1;
            poly->v1 = gWaterSprite->v;
            poly->u2 = gWaterSprite->u;
            poly->v2 = gWaterSprite->v + h;
            poly->u3 = gWaterSprite->u + w - 1;
            poly->v3 = gWaterSprite->v + h;
            AddPrim(&gOtWater[gDrawBufferIndex], poly);
            x = nextX;
            phase += w; /* no effect, needed for matching */
        }
        y = bottom;
        if (y < SCREEN_HEIGHT && gGimmickPrimUsed + WATER_PRIM_SIZE(TILE) <= GIMMICK_PRIM_WORDS) {
            tile = (TILE *)(gGimmickPrims + gGimmickPrimUsed);
            gGimmickPrimUsed += WATER_PRIM_SIZE(TILE);
            SetTile(tile);
            SetShadeTex(tile, 0);
            SetSemiTrans(tile, 1);
            tile->r0 = 0;
            tile->g0 = 0x53;
            tile->b0 = 0x79;
            tile->x0 = 0;
            tile->y0 = y;
            tile->w = SCREEN_WIDTH;
            tile->h = SCREEN_HEIGHT - y;
            AddPrim(&gOtWater[gDrawBufferIndex], tile);
        }
        break;
    }
}
