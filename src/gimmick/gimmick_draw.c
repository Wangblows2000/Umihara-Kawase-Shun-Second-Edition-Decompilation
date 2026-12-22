/* Drawing of lift blocks (front, sides, spikes) and pistons (cylinder and cap). The packets are copied into
   gGimmickPrims as long as there is room. */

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

extern short gCameraCenterY[]; /* as an array: reached without $gp */

/* scale of distances from the centre of the screen at the back edge of a lift block and of a piston cap;
   the front has the scale 1 */
#define LIFT_BACK_SCALE(d) ((d) * 56 / 64)
#define CAP_BACK_SCALE(d) ((d) * 58 / 64)

#define SPIKE_HEIGHT 16

/* Draws the rows firstRow to firstRow + height - 1 of a sprite on the front face of a lift block, with its
   upper left corner at the screen position (x, y). Added before the wall texture and so drawn over it.
   `semi` is always 0; the test on it and the two assignments are needed for matching, what the original
   tested there is not known. */
void LiftDrawFrontSprite(short x, short y, short spriteIndex, short firstRow, short height, int surface) {
    SPRT sprt;
    short palette;
    short semi;
    SPRT *prim;
    OTBUF *ot;

    palette = 1;
    semi = 0;
    if (surface & 1) {
        palette = 5;
        semi = 0;
    }
    if (gGimmickPrimUsed + GIMMICK_PRIM_SIZE(SPRT) + GIMMICK_PRIM_SIZE(DR_MODE) <= GIMMICK_PRIM_WORDS) {
        SetSprt(&sprt);
        SetShadeTex(&sprt, 1);
        SetSemiTrans(&sprt, semi);
        sprt.clut = GetClut(palette * 16, MAP_CLUT_Y);
        sprt.x0 = x + gSpriteDefs[spriteIndex].x;
        sprt.y0 = firstRow + (y + gSpriteDefs[spriteIndex].y);
        sprt.u0 = gSpriteDefs[spriteIndex].u;
        sprt.v0 = firstRow + gSpriteDefs[spriteIndex].v;
        sprt.w = gSpriteDefs[spriteIndex].w;
        sprt.h = height;
        prim = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
        *prim = sprt;
        AddPrim(&gOtLiftFront[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(SPRT);
        ot = gOtLiftFront;
        prim = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
        if (semi) {
            SetDrawMode((DR_MODE *)prim, 0, 0, gSpriteDefs[spriteIndex].tpage | 0x20, NULL);
        } else {
            SetDrawMode((DR_MODE *)prim, 0, 0, gSpriteDefs[spriteIndex].tpage, NULL);
        }
        AddPrim(&ot[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(DR_MODE);
    }
}

/* Fills a rectangle of the map with the wall texture of the stage. The picture repeats on a grid that is fixed to
   the map; gWallPatternMode shifts every second row or column by half a picture.
   (`ot` is set in the inner loop of the first branch only: needed for matching.) */
void LiftDrawFrontWall(short x, short y, short w, short h, int surface) {
    SPRT sprt;
    short row;
    short column;
    short firstU;
    short firstV;
    short baseU;
    short baseV;
    short clutRow;
    short count;
    short i;
    short j;
    short partW;
    short partH;
    short u;
    short v;
    SPRT *prim;
    OTBUF *ot;

    if (surface & 1) {
        baseU = WALL_TILE_WIDTH;
        baseV = 0;
        clutRow = WALL_CLUT_ROW_ODD;
    } else {
        baseU = 0;
        baseV = 0;
        clutRow = WALL_CLUT_ROW_EVEN;
    }
    column = x;
    while (column < 0) {
        column += WALL_TILE_WIDTH;
    }
    row = y;
    while (row < 0) {
        row += WALL_TILE_HEIGHT;
    }
    count = (short)((column + w) / WALL_TILE_WIDTH - column / WALL_TILE_WIDTH + 1) *
            (short)((row + h) / WALL_TILE_HEIGHT - row / WALL_TILE_HEIGHT + 1);
    firstU = column % WALL_TILE_WIDTH;
    firstV = row % WALL_TILE_HEIGHT;
    column = column / WALL_TILE_WIDTH;
    v = firstV;
    row = row / WALL_TILE_HEIGHT;
    if (gGimmickPrimUsed + count * GIMMICK_PRIM_SIZE(SPRT) + GIMMICK_PRIM_SIZE(DR_MODE) <= GIMMICK_PRIM_WORDS) {
        SetSprt(&sprt);
        SetShadeTex(&sprt, 1);
        SetSemiTrans(&sprt, 0);
        sprt.clut = GetClut(0, clutRow + MAP_CLUT_Y);
        if (gWallPatternMode != WALL_PATTERN_COLUMN_SHIFT) {
            partH = WALL_TILE_HEIGHT - firstV;
            sprt.v0 = baseV + v;
            for (j = 0; j < h; j += partH, partH = WALL_TILE_HEIGHT, row++) {
                sprt.y0 = y + j - gCameraY;
                if (j + partH < h) {
                    sprt.h = partH;
                } else {
                    sprt.h = h - j;
                }
                if (gWallPatternMode != WALL_PATTERN_GRID && (row & 1)) {
                    u = firstU + WALL_TILE_WIDTH / 2;
                    while (u >= WALL_TILE_WIDTH) {
                        u -= WALL_TILE_WIDTH;
                    }
                } else {
                    u = firstU;
                }
                partW = WALL_TILE_WIDTH - u;
                sprt.u0 = baseU + u;
                for (i = 0; i < w; i += partW, partW = WALL_TILE_WIDTH) {
                    sprt.x0 = x + i - gCameraX;
                    if (i + partW < w) {
                        sprt.w = partW;
                    } else {
                        sprt.w = w - i;
                    }
                    ot = gOtLiftFront;
                    prim = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
                    *prim = sprt;
                    AddPrim(&ot[gDrawBufferIndex], prim);
                    gGimmickPrimUsed += GIMMICK_PRIM_SIZE(SPRT);
                    sprt.u0 = baseU;
                }
                sprt.v0 = baseV;
            }
        } else {
            partW = WALL_TILE_WIDTH - firstU;
            sprt.u0 = baseU + firstU;
            for (i = 0; i < w; i += partW, partW = WALL_TILE_WIDTH, column++) {
                sprt.x0 = x + i - gCameraX;
                if (i + partW < w) {
                    sprt.w = partW;
                } else {
                    sprt.w = w - i;
                }
                if (column & 1) {
                    v = firstV + WALL_TILE_HEIGHT / 2;
                    while (v >= WALL_TILE_HEIGHT) {
                        v -= WALL_TILE_HEIGHT;
                    }
                } else {
                    v = firstV;
                }
                partH = WALL_TILE_HEIGHT - v;
                sprt.v0 = baseV + v;
                for (j = 0; j < h; j += partH, partH = WALL_TILE_HEIGHT) {
                    sprt.y0 = y + j - gCameraY;
                    if (j + partH < h) {
                        sprt.h = partH;
                    } else {
                        sprt.h = h - j;
                    }
                    prim = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
                    *prim = sprt;
                    AddPrim(&gOtLiftFront[gDrawBufferIndex], prim);
                    gGimmickPrimUsed += GIMMICK_PRIM_SIZE(SPRT);
                    sprt.v0 = baseV;
                }
                sprt.u0 = baseU;
            }
        }
        prim = (SPRT *)(gGimmickPrims + gGimmickPrimUsed);
        SetDrawMode((DR_MODE *)prim, 0, 0, GetTPage(1, 0, 0x200, 0x100), NULL);
        AddPrim(&gOtLiftFront[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(DR_MODE);
    }
}

/* Draws the sides of a lift block between the front face and its smaller image at the back: only those that face
   the centre of the screen, each with the grey level of its direction. x, y, w, h: front face in the map.
   (centerY is used again as the texture position of the left and right side: needed for matching.) */
void LiftDrawSides(short x, short y, short w, short h, int surface) {
    POLY_FT4 poly;
    POLY_FT4 *prim;
    short palette;
    short left;
    short right;
    short top;
    short bottom;
    short backLeft;
    short backRight;
    short backTop;
    short backBottom;
    short centerX;
    short centerY;
    short screenX, screenY;

    palette = 0xE;
    if (surface & 1) {
        palette = 0xD;
    }
    SetPolyFT4(&poly);
    SetShadeTex(&poly, 0);
    SetSemiTrans(&poly, 0);
    poly.clut = GetClut(palette * 16, MAP_CLUT_Y);
    poly.tpage = GetTPage(0, 0, 0x200, 0);
    centerX = gCameraCenterX[0];
    centerY = gCameraCenterY[0];
    screenX = gCameraCenterX[0] - SCREEN_WIDTH / 2;
    screenY = gCameraCenterY[0] - SCREEN_HEIGHT / 2;
    left = x - screenX;
    right = x + w - screenX;
    top = y - screenY;
    bottom = y + h - screenY;
    backLeft = LIFT_BACK_SCALE(x - centerX) + SCREEN_WIDTH / 2;
    backRight = LIFT_BACK_SCALE(x + w - centerX) + SCREEN_WIDTH / 2;
    backTop = LIFT_BACK_SCALE(y - centerY) + SCREEN_HEIGHT / 2;
    backBottom = LIFT_BACK_SCALE(y + h - centerY) + SCREEN_HEIGHT / 2;
    poly.u0 = 0;
    poly.v0 = 0x40;
    poly.u1 = w - 1;
    poly.v1 = 0x40;
    poly.u2 = 0;
    poly.v2 = 0x4F;
    poly.u3 = w - 1;
    poly.v3 = 0x4F;
    if (top >= SCREEN_HEIGHT / 2 && gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) <= GIMMICK_PRIM_WORDS) {
        poly.r0 = SHADE_FACE_UP;
        poly.g0 = SHADE_FACE_UP;
        poly.b0 = SHADE_FACE_UP;
        poly.x0 = left;
        poly.y0 = top;
        poly.x1 = right;
        poly.y1 = top;
        poly.x2 = backLeft;
        poly.y2 = backTop;
        poly.x3 = backRight;
        poly.y3 = backTop;
        prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *prim = poly;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
    }
    if (bottom <= SCREEN_HEIGHT / 2 && gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) <= GIMMICK_PRIM_WORDS) {
        poly.r0 = SHADE_FACE_AWAY;
        poly.g0 = SHADE_FACE_AWAY;
        poly.b0 = SHADE_FACE_AWAY;
        poly.x0 = right;
        poly.y0 = bottom;
        poly.x1 = left;
        poly.y1 = bottom;
        poly.x2 = backRight;
        poly.y2 = backBottom;
        poly.x3 = backLeft;
        poly.y3 = backBottom;
        prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *prim = poly;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
    }
    centerY = y & 0xF; /* now the texture position */
    poly.u0 = centerY;
    poly.v0 = 0x40;
    poly.u1 = centerY + h - 1;
    poly.v1 = 0x40;
    poly.u2 = centerY;
    poly.v2 = 0x4F;
    poly.u3 = centerY + h - 1;
    poly.v3 = 0x4F;
    if (left >= SCREEN_WIDTH / 2 && gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) <= GIMMICK_PRIM_WORDS) {
        poly.r0 = SHADE_FACE_LEFT;
        poly.g0 = SHADE_FACE_LEFT;
        poly.b0 = SHADE_FACE_LEFT;
        poly.x0 = left;
        poly.y0 = top;
        poly.x1 = left;
        poly.y1 = bottom;
        poly.x2 = backLeft;
        poly.y2 = backTop;
        poly.x3 = backLeft;
        poly.y3 = backBottom;
        prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *prim = poly;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
    }
    if (right <= SCREEN_WIDTH / 2 && gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) <= GIMMICK_PRIM_WORDS) {
        poly.r0 = SHADE_FACE_AWAY;
        poly.g0 = SHADE_FACE_AWAY;
        poly.b0 = SHADE_FACE_AWAY;
        poly.x0 = right;
        poly.y0 = bottom;
        poly.x1 = right;
        poly.y1 = top;
        poly.x2 = backRight;
        poly.y2 = backBottom;
        poly.x3 = backRight;
        poly.y3 = backTop;
        prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *prim = poly;
        AddPrim(&gOtLiftSides[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
    }
}

/* Draws the spikes on the top of a lift block: three pictures of 16 pixels that run zigzag between the front and
   the back edge. y: top of the block, height: visible rows from the tips on. */
void LiftDrawSpikes(short x, short y, short w, short height) {
    POLY_FT4 poly;
    POLY_FT4 *prim;
    short i;
    short top;
    short bottom;
    short frontCenterX;
    short frontCenterY;
    short centerX;
    short centerY;
    short right;
    short left;
    short x0, y0, x1, y1, x2, y2, x3, y3;

    if (height < 0) {
        return;
    }
    if (height > SPIKE_HEIGHT) {
        height = SPIKE_HEIGHT;
    }
    SetPolyFT4(&poly);
    SetShadeTex(&poly, 1);
    SetSemiTrans(&poly, 0);
    poly.clut = GetClut(7 * 16, MAP_CLUT_Y);
    poly.tpage = GetTPage(0, 0, 0x200, 0);
    top = y - SPIKE_HEIGHT;
    bottom = top + height;
    poly.u0 = 0;
    poly.v0 = 0x50;
    poly.u1 = 0xF;
    poly.v1 = 0x50;
    poly.u2 = 0;
    poly.v2 = height + 0x4F;
    poly.u3 = 0xF;
    poly.v3 = height + 0x4F;
    frontCenterX = gCameraCenterX[0];
    centerX = gCameraCenterX[0];
    frontCenterY = gCameraCenterY[0];
    centerY = gCameraCenterY[0];
    for (left = x, i = 0; i < 3; i++, left += 16) {
        right = left + 16;
        if (gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) <= GIMMICK_PRIM_WORDS) {
            if (i & 1) {
                x0 = x2 = LIFT_BACK_SCALE(left - centerX) + SCREEN_WIDTH / 2;
                y0 = LIFT_BACK_SCALE(top - centerY) + SCREEN_HEIGHT / 2;
                y2 = LIFT_BACK_SCALE(bottom - centerY) + SCREEN_HEIGHT / 2;
                x1 = x3 = right - (short)(frontCenterX - SCREEN_WIDTH / 2);
                y1 = top - (short)(frontCenterY - SCREEN_HEIGHT / 2);
                y3 = bottom - (short)(frontCenterY - SCREEN_HEIGHT / 2);
            } else {
                x0 = x2 = left - (short)(frontCenterX - SCREEN_WIDTH / 2);
                y0 = top - (short)(frontCenterY - SCREEN_HEIGHT / 2);
                y2 = bottom - (short)(frontCenterY - SCREEN_HEIGHT / 2);
                x1 = x3 = LIFT_BACK_SCALE(right - centerX) + SCREEN_WIDTH / 2;
                y1 = LIFT_BACK_SCALE(top - centerY) + SCREEN_HEIGHT / 2;
                y3 = LIFT_BACK_SCALE(bottom - centerY) + SCREEN_HEIGHT / 2;
            }
            poly.x0 = x0;
            poly.y0 = y0;
            poly.x1 = x1;
            poly.y1 = y1;
            poly.x2 = x2;
            poly.y2 = y2;
            poly.x3 = x3;
            poly.y3 = y3;
            prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
            *prim = poly;
            AddPrim(&gOtLiftSpikes[gDrawBufferIndex], prim);
            gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
        }
    }
}

/* Draws a lift block at the map position (x, y), cut off at the ends of its shaft (in pixels). surface: number of
   the lift; spikes when its flag TILE_ATTR_SPIKES is set. */
void LiftDrawClipped(short x, short y, short shaftTop, short shaftHeight, short spriteIndex, short surface) {
    short height;
    short w;
    short visibleY;
    short spikeHeight;
    short firstRow;

    height = gSpriteDefs[spriteIndex].h;
    w = gSpriteDefs[spriteIndex].w;
    visibleY = y;
    if (y < shaftTop) {
        height -= shaftTop - y;
        visibleY = shaftTop;
    }
    if (visibleY + height > shaftTop + shaftHeight) {
        height = shaftTop + shaftHeight - visibleY;
    }
    firstRow = visibleY - y;
    if (height > 0) {
        LiftDrawFrontSprite(x - (short)(gCameraCenterX[0] - SCREEN_WIDTH / 2),
                            visibleY - (short)(gCameraCenterY[0] - SCREEN_HEIGHT / 2) - firstRow, spriteIndex, firstRow,
                            height, surface);
        LiftDrawFrontWall(x, visibleY, w, height, surface);
        LiftDrawSides(x, visibleY, w, height, surface);
    }
    if (gTileAttrFlags[surface] & TILE_ATTR_SPIKES) {
        if (visibleY == y) {
            spikeHeight = (short)(shaftTop + shaftHeight + SPIKE_HEIGHT) - visibleY;
            if (spikeHeight > 0) {
                LiftDrawSpikes(x, visibleY, w, spikeHeight);
            }
        }
    }
}

#define PISTON_RADIUS (PISTON_WIDTH / 2)
#define PISTON_SLATS 16
#define PISTON_SLAT_ANGLE (ANGLE_FULL / PISTON_SLATS)
#define PISTON_SLAT_WIDTH 12   /* in the texture: 8 slats for one picture */
#define PISTON_AXIS_SCALE 0x3C0 /* 60/64, 0x400 = 1; the nearest and farthest points have 64/64 and 56/64 */

/* Draws the cylinder of a piston, a prism with PISTON_SLATS sides, with the wall texture. (x, y): upper left corner
   in the map, v: row of the texture at the top, angle: rotation, surface: bit 0 selects the picture. */
void PistonDrawBody(short x, short y, short height, short v, short angle, short surface) {
    POLY_FT4 poly;
    POLY_FT4 *prim;
    short startV;
    short baseU;
    short baseV;
    short clutRow;
    short centerX;
    short centerY;
    short slat;
    short slatAngle;
    short mapX0;
    short mapX1;
    short scale0;
    short scale1;
    short x1;
    short x3;
    short x0;
    short x2;
    short otIndex;
    short light;
    short normalX;
    short normalZ;
    short shade;
    short slatU;
    short partV;
    short row;
    short j;
    short partH;
    short partY;
    short y0;
    short y1;
    short y2;
    short y3;
    short u;

    if (surface & 1) {
        baseU = WALL_TILE_WIDTH;
        baseV = 0;
        clutRow = WALL_CLUT_ROW_ODD;
    } else {
        baseU = 0;
        baseV = 0;
        clutRow = WALL_CLUT_ROW_EVEN;
    }
    SetPolyFT4(&poly);
    SetShadeTex(&poly, 0);
    SetSemiTrans(&poly, 0);
    poly.clut = GetClut(0, clutRow + MAP_CLUT_Y);
    poly.tpage = GetTPage(1, 0, 0x200, 0x100);
    centerX = gCameraCenterX[0];
    centerY = gCameraCenterY[0];
    startV = v;
    x += PISTON_RADIUS;
    while ((u_short)v >= WALL_TILE_HEIGHT) {
        if (v >= 0) {
            v %= WALL_TILE_HEIGHT;
        } else {
            v += WALL_TILE_HEIGHT;
        }
    }
    for (slat = 0; slat < PISTON_SLATS; slat++) {
        slatAngle = angle + slat * PISTON_SLAT_ANGLE;
        mapX0 = x + kSinTable[(slatAngle - ANGLE_QUARTER) & ANGLE_MASK] * PISTON_RADIUS / 1024;
        scale0 = (kSinTable[slatAngle & ANGLE_MASK] >> 4) + PISTON_AXIS_SCALE;
        mapX1 = x + kSinTable[(slatAngle - ANGLE_QUARTER + PISTON_SLAT_ANGLE) & ANGLE_MASK] * PISTON_RADIUS / 1024;
        scale1 = (kSinTable[(slatAngle + PISTON_SLAT_ANGLE) & ANGLE_MASK] >> 4) + PISTON_AXIS_SCALE;
        x0 = x2 = ((mapX0 - centerX) * scale0 >> 10) + SCREEN_WIDTH / 2;
        x1 = x3 = ((mapX1 - centerX) * scale1 >> 10) + SCREEN_WIDTH / 2;
        otIndex = ((scale0 + scale1) >> 6) + 3;
        if (x0 < x1) {
            normalX = kSinTable[(slatAngle - ANGLE_QUARTER + PISTON_SLAT_ANGLE / 2) & ANGLE_MASK];
            normalZ = -kSinTable[(slatAngle + PISTON_SLAT_ANGLE / 2) & ANGLE_MASK];
            light = -(normalX * LIGHT_X + normalZ * LIGHT_Z) / 1024;
            if (light < 0) {
                light = 0;
            }
            shade = light / 8 + LIGHT_AMBIENT;
            poly.r0 = shade;
            poly.g0 = shade;
            poly.b0 = shade;
            slatU = (slat & 7) * PISTON_SLAT_WIDTH;
            partV = v;
            if (gWallPatternMode == WALL_PATTERN_COLUMN_SHIFT && (slat & 8)) {
                partV += WALL_TILE_HEIGHT / 2;
                while (partV >= WALL_TILE_HEIGHT) {
                    partV -= WALL_TILE_HEIGHT;
                }
            }
            if (startV >= 0) {
                row = startV / WALL_TILE_HEIGHT;
            } else {
                row = (startV - (WALL_TILE_HEIGHT - 1)) / WALL_TILE_HEIGHT;
            }
            for (j = 0; j < height; j += partH, partV = 0) {
                partH = WALL_TILE_HEIGHT - partV;
                if (j + partH > height) {
                    partH = height - j;
                }
                partY = y + j;
                y0 = ((partY - centerY) * scale0 >> 10) + SCREEN_HEIGHT / 2;
                y1 = ((partY - centerY) * scale1 >> 10) + SCREEN_HEIGHT / 2;
                y2 = ((partY + partH - centerY) * scale0 >> 10) + SCREEN_HEIGHT / 2;
                y3 = ((partY + partH - centerY) * scale1 >> 10) + SCREEN_HEIGHT / 2;
                if (gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) > GIMMICK_PRIM_WORDS) {
                    break;
                }
                poly.x0 = x0;
                poly.y0 = y0;
                poly.x1 = x1;
                poly.y1 = y1;
                poly.x2 = x2;
                poly.y2 = y2;
                poly.x3 = x3;
                poly.y3 = y3;
                if (gWallPatternMode == WALL_PATTERN_ROW_SHIFT && (row & 1)) {
                    u = slatU + WALL_TILE_WIDTH / 2;
                    while (u >= WALL_TILE_WIDTH) {
                        u -= WALL_TILE_WIDTH;
                    }
                } else {
                    u = slatU;
                }
                poly.u0 = baseU + u;
                poly.v0 = baseV + partV;
                poly.u1 = baseU + u + PISTON_SLAT_WIDTH - 1;
                poly.v1 = baseV + partV;
                poly.u2 = baseU + u;
                poly.v2 = baseV + partV + partH - 1;
                poly.u3 = baseU + u + PISTON_SLAT_WIDTH - 1;
                poly.v3 = baseV + partV + partH - 1;
                prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
                *prim = poly;
                row++;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[otIndex], prim);
                gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
            }
        }
    }
}

/* Draws the round end of a piston. The corners on the screen do not turn: the rotation is in the texture
   coordinates. shade: grey level. (angle is an int that only the cosine narrows: needed for
   matching.) */
void PistonDrawCap(short x, short y, int angle, short spriteIndex, short shade) {
    POLY_FT4 poly;
    POLY_FT4 *prim;
    short x0, x1, x2, x3;
    short y0, y2;
    short centerX;
    short centerY;
    SpriteDef *sprite;
    short sine;
    short cosine;
    short centerU;
    short centerV;

    if (gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) <= GIMMICK_PRIM_WORDS) {
        centerX = gCameraCenterX[0];
        centerY = gCameraCenterY[0];
        SetPolyFT4(&poly);
        SetShadeTex(&poly, 0);
        SetSemiTrans(&poly, 0);
        sprite = &gSpriteDefs[spriteIndex];
        poly.r0 = shade;
        poly.g0 = shade;
        poly.b0 = shade;
        poly.clut = sprite->clut;
        poly.tpage = sprite->tpage;
        centerU = sprite->u + sprite->w / 2;
        centerV = sprite->v + sprite->h / 2;
        sine = kSinTable[angle & ANGLE_MASK] / 32;
        cosine = kSinTable[((short)angle + ANGLE_QUARTER) & ANGLE_MASK] / 32;
        poly.u0 = centerU - sine;
        poly.v0 = centerV - cosine;
        poly.u1 = centerU + cosine;
        poly.v1 = centerV - sine;
        poly.u2 = centerU - cosine;
        poly.v2 = centerV + sine;
        poly.u3 = centerU + sine;
        poly.v3 = centerV + cosine;
        x0 = x - centerX + SCREEN_WIDTH / 2;
        x1 = x - centerX + PISTON_WIDTH - 2 + SCREEN_WIDTH / 2;
        x2 = CAP_BACK_SCALE(x - centerX) + SCREEN_WIDTH / 2;
        x3 = CAP_BACK_SCALE(x + PISTON_WIDTH - 2 - centerX) + SCREEN_WIDTH / 2;
        y0 = y - centerY + SCREEN_HEIGHT / 2;
        y2 = CAP_BACK_SCALE(y - centerY) + SCREEN_HEIGHT / 2;
        poly.y1 = poly.y0 = y0;
        poly.y3 = poly.y2 = y2;
        poly.x0 = x0;
        poly.x1 = x1;
        poly.x2 = x2;
        poly.x3 = x3;
        prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
        *prim = poly;
        AddPrim(&gOtGimmickCaps[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
    }
}
