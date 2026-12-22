/* Rows of rotating pegs that rise and sink one after the other: collision tiles and drawing. A peg is a prism with
   three sides, 16 pixels long and two tiles wide; it stands on the floor or hangs from the ceiling. */

#include "common.h"
#include "psyq/libgpu.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/sprite.h"
#include "game/util.h"

/* Defined here: reached through $gp */
u_char *gMapShapes;
u_char *gMapAttrs;
short gMapWidth;
short gDrawBufferIndex;
int *gGimmickPrims;
short gGimmickPrimUsed;
u_char *kPegUpperTiles[2];
u_char *kPegLowerTiles[2];

#define PEG_HEIGHT 16
#define PEG_RADIUS 10
#define PEG_SIDE_ANGLE 341    /* a third of ANGLE_FULL */
#define PEG_AXIS_SCALE 0x3C0  /* 60/64, 0x400 = 1; the nearest and farthest points have 62/64 and 58/64 */

/* Inline copy of PegGetHeight (gimmick_util.c). */
static inline short PegGetHeightInline(short phase, short sinkPhase) {
    short height = phase;

    if (phase < sinkPhase) {
        if (phase >= 16) {
            height = 16;
        }
        return height;
    }
    height = 16 - (phase - sinkPhase);
    if (height < 0) {
        height = 0;
    }
    return height;
}

/* Advances the phases of a peg row and rewrites its two rows of tiles. From peg to peg the phase grows by phaseStep.
   Its height selects the shapes, its movement the surface: the even number of the pair moves up, the odd one down.
   A peg that rests has no attribute. */
void PegRowUpdate(row, surface)
    PegRow *row;
    u_char surface;
{
    short i;
    short j;
    short height;
    short oldHeight;
    short change;
    u_char attr;
    u_char shape;
    u_short phase;
    u_short oldPhase;
    u_short sinkPhase;
    u_short phaseStep;
    u_short period;
    char standing;
    u_char *upperShape;
    u_char *lowerShape;
    u_char *upperAttr;
    u_char *lowerAttr;
    int rowTile;

    surface &= 0xFE;
    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (row->width[i] == 0) {
            continue;
        }
        row->speedAccum[i] += row->speed[i];
        oldPhase = row->phase[i];
        if (row->speedAccum[i] & 0xFF00) {
            row->phase[i] += row->speedAccum[i] >> 8;
            row->speedAccum[i] &= 0xFF;
            while (row->phase[i] >= row->period[i]) {
                row->phase[i] -= row->period[i];
            }
        }
        rowTile = row->tileY[i] * gMapWidth;
        phase = row->phase[i];
        upperShape = gMapShapes + rowTile + row->tileX[i];
        upperAttr = gMapAttrs + rowTile + row->tileX[i];
        lowerShape = upperShape + gMapWidth;
        lowerAttr = upperAttr + gMapWidth;
        sinkPhase = row->sinkPhase[i];
        phaseStep = row->phaseStep[i];
        period = row->period[i];
        standing = row->standing[i] % 2;
        for (j = 0; j < row->width[i]; j += 2) {
            height = PegGetHeightInline(phase, sinkPhase);
            oldHeight = PegGetHeightInline(oldPhase, sinkPhase);
            change = height - oldHeight;
            attr = 0;
            if (change != 0) {
                if (change >= 0) {
                    attr = surface + (standing ^ 1);
                } else {
                    attr = surface | standing;
                }
            }
            upperShape[0] = upperShape[1] = shape = kPegUpperTiles[standing][height];
            if (shape) {
                upperAttr[0] = upperAttr[1] = attr;
            } else {
                upperAttr[0] = upperAttr[1] = 0;
            }
            lowerShape[0] = lowerShape[1] = shape = kPegLowerTiles[standing][height];
            if (shape) {
                lowerAttr[0] = lowerAttr[1] = attr;
            } else {
                lowerAttr[0] = lowerAttr[1] = 0;
            }
            phase += phaseStep;
            oldPhase += phaseStep;
            while (phase >= period) {
                if ((short)phase >= 0) {
                    phase -= period;
                } else {
                    phase += period;
                }
            }
            while (oldPhase >= period) {
                if ((short)oldPhase >= 0) {
                    oldPhase -= period;
                } else {
                    oldPhase += period;
                }
            }
            upperShape += 2;
            lowerShape += 2;
            upperAttr += 2;
            lowerAttr += 2;
        }
    }
}

/* Draws the triangular end of a peg at the map position (x, y); angle: rotation, shade: grey level. The corners lie on
   a circle of 10 pixels around (x + 10, y), each with the scale of its distance to the viewer. */
void PegDrawCap(short x, short y, short angle, short spriteIndex, u_short shade) {
    POLY_FT3 poly;
    short centerX;
    short centerY;
    short centerU;
    short centerV;
    short dx0;
    short dz0;
    short dx1;
    short dz1;
    short dx2;
    short dz2;
    POLY_FT3 *prim;
    SpriteDef *sprite;
    short x0;
    short y0;
    short x1;
    short y1;
    short x2;
    short y2;

    if (gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT3) <= GIMMICK_PRIM_WORDS) {
        centerX = gCameraXByDepth[DEPTH_FRONT];
        centerY = gCameraYByDepth[DEPTH_FRONT];
        x += PEG_RADIUS;
        SetPolyFT3(&poly);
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
        dx0 = kSinTable[(angle - ANGLE_QUARTER) & ANGLE_MASK];
        dz0 = kSinTable[angle & ANGLE_MASK];
        dx1 = kSinTable[(angle - ANGLE_QUARTER + PEG_SIDE_ANGLE) & ANGLE_MASK];
        dz1 = kSinTable[(angle + PEG_SIDE_ANGLE) & ANGLE_MASK];
        dx2 = kSinTable[(angle - ANGLE_QUARTER + 2 * PEG_SIDE_ANGLE + 1) & ANGLE_MASK];
        dz2 = kSinTable[(angle + 2 * PEG_SIDE_ANGLE + 1) & ANGLE_MASK];
        poly.u0 = centerU + dx0 * PEG_RADIUS / 1024;
        poly.v0 = centerV + dz0 * PEG_RADIUS / 1024;
        poly.u1 = centerU + dx1 * PEG_RADIUS / 1024;
        poly.v1 = centerV + dz1 * PEG_RADIUS / 1024;
        poly.u2 = centerU + dx2 * PEG_RADIUS / 1024;
        poly.v2 = centerV + dz2 * PEG_RADIUS / 1024;
        x0 = (x + dx0 * PEG_RADIUS / 1024 - centerX) * ((dz0 >> 5) + PEG_AXIS_SCALE) / 1024 + SCREEN_WIDTH / 2;
        y0 = (y - centerY) * ((dz0 >> 5) + PEG_AXIS_SCALE) / 1024 + SCREEN_HEIGHT / 2;
        x1 = (x + dx1 * PEG_RADIUS / 1024 - centerX) * ((dz1 >> 5) + PEG_AXIS_SCALE) / 1024 + SCREEN_WIDTH / 2;
        y1 = (y - centerY) * ((dz1 >> 5) + PEG_AXIS_SCALE) / 1024 + SCREEN_HEIGHT / 2;
        x2 = (x + dx2 * PEG_RADIUS / 1024 - centerX) * ((dz2 >> 5) + PEG_AXIS_SCALE) / 1024 + SCREEN_WIDTH / 2;
        y2 = (y - centerY) * ((dz2 >> 5) + PEG_AXIS_SCALE) / 1024 + SCREEN_HEIGHT / 2;
        poly.x0 = x0;
        poly.y0 = y0;
        poly.x1 = x1;
        poly.y1 = y1;
        poly.x2 = x2;
        poly.y2 = y2;
        prim = (POLY_FT3 *)(gGimmickPrims + gGimmickPrimUsed);
        *prim = poly;
        AddPrim(&gOtGimmickCaps[gDrawBufferIndex], prim);
        gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT3);
    }
}

/* Inline copy of LightDot2 (gimmick_util.c). */
static inline short LightDot2Inline(short x, short z) {
    short light = -(x * LIGHT_X + z * LIGHT_Z) / 1024;

    if (light < 0) {
        light = 0;
    }
    return light;
}

/* Draws the sides of a peg at the map position (x, y) that face the viewer, `height` pixels long. standing: 0 turns the
   picture upside down (hanging pegs). */
void PegDrawBody(short x, short y, short height, short angle, short spriteIndex, short standing) {
    POLY_FT4 poly;
    SpriteDef *sprite;
    short side;
    short sideAngle;
    short x0;
    short x1;
    short otIndex;
    short light;
    short centerX;
    short centerY;
    short scale0;
    short scale1;
    short dx0;
    short dx1;
    short y0;
    short y1;
    short y2;
    short y3;
    u_char shade;
    POLY_FT4 *prim;

    SetPolyFT4(&poly);
    SetShadeTex(&poly, 0);
    SetSemiTrans(&poly, 0);
    sprite = &gSpriteDefs[spriteIndex];
    poly.clut = sprite->clut;
    poly.tpage = sprite->tpage;
    if (standing) {
        poly.u0 = sprite->u;
        poly.v0 = sprite->v;
        poly.u1 = sprite->u + sprite->w - 1;
        poly.v1 = sprite->v;
        poly.u2 = sprite->u;
        poly.v2 = sprite->v + sprite->h - 1;
        poly.u3 = sprite->u + sprite->w - 1;
        poly.v3 = sprite->v + sprite->h - 1;
    } else {
        poly.u0 = sprite->u;
        poly.v0 = sprite->v + sprite->h - 1;
        poly.u1 = sprite->u + sprite->w - 1;
        poly.v1 = sprite->v + sprite->h - 1;
        poly.u2 = sprite->u;
        poly.v2 = sprite->v;
        poly.u3 = sprite->u + sprite->w - 1;
        poly.v3 = sprite->v;
    }
    x += PEG_RADIUS;
    centerX = gCameraXByDepth[DEPTH_FRONT];
    centerY = gCameraYByDepth[DEPTH_FRONT];
    for (side = 0; side < 3; side++) {
        sideAngle = angle + side * PEG_SIDE_ANGLE;
        dx0 = kSinTable[(sideAngle - ANGLE_QUARTER) & ANGLE_MASK] * PEG_RADIUS >> 10;
        scale0 = (kSinTable[sideAngle & ANGLE_MASK] >> 5) + PEG_AXIS_SCALE;
        dx1 = kSinTable[(sideAngle - ANGLE_QUARTER + PEG_SIDE_ANGLE) & ANGLE_MASK] * PEG_RADIUS >> 10;
        x0 = x + dx0;
        scale1 = (kSinTable[(sideAngle + PEG_SIDE_ANGLE) & ANGLE_MASK] >> 5) + PEG_AXIS_SCALE;
        x1 = x + dx1;
        otIndex = ((scale0 + scale1) >> 6) + 3;
        x0 = ((x0 - centerX) * scale0 >> 10) + SCREEN_WIDTH / 2;
        x1 = ((x1 - centerX) * scale1 >> 10) + SCREEN_WIDTH / 2;
        if (x0 < x1) {
            /* normal: the direction in the middle of the side */
            light = LightDot2Inline(kSinTable[(sideAngle - ANGLE_QUARTER + PEG_SIDE_ANGLE / 2) & ANGLE_MASK],
                                    -kSinTable[(sideAngle + PEG_SIDE_ANGLE / 2) & ANGLE_MASK]);
            shade = light / 8 + LIGHT_AMBIENT;
            poly.r0 = shade;
            poly.g0 = shade;
            poly.b0 = shade;
            y0 = ((y - centerY) * scale0 >> 10) + SCREEN_HEIGHT / 2;
            y1 = ((y - centerY) * scale1 >> 10) + SCREEN_HEIGHT / 2;
            y2 = ((y + height - centerY) * scale0 >> 10) + SCREEN_HEIGHT / 2;
            y3 = ((y + height - centerY) * scale1 >> 10) + SCREEN_HEIGHT / 2;
            if (gGimmickPrimUsed + GIMMICK_PRIM_SIZE(POLY_FT4) > GIMMICK_PRIM_WORDS) {
                return;
            }
            poly.x0 = x0;
            poly.y0 = y0;
            poly.x1 = x1;
            poly.y1 = y1;
            poly.x2 = x0;
            poly.y2 = y2;
            poly.x3 = x1;
            poly.y3 = y3;
            prim = (POLY_FT4 *)(gGimmickPrims + gGimmickPrimUsed);
            *prim = poly;
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[otIndex], prim);
            gGimmickPrimUsed += GIMMICK_PRIM_SIZE(POLY_FT4);
        }
    }
}

/* Draws the pegs of all visible rows that are not down: the sides, and the end cap when the viewer can see it.
   The first rotation and the step from peg to peg depend on the place of the row. surface is not used. */
void PegRowDraw(PegRow *row, short surface) {
    short i;
    short j;
    short height;
    short x;
    short y;
    short top;
    short angleIndex;
    u_short phase;
    u_short sinkPhase;
    short angleStep;
    u_short period;
    u_short phaseStep;

    for (i = 0; i < GIMMICK_SHAFT_MAX; i++) {
        if (row->width[i] == 0) {
            continue;
        }
        angleIndex = i * 3;
        phase = row->phase[i];
        x = TILES_TO_PIXELS(row->tileX[i]);
        y = TILES_TO_PIXELS(row->tileY[i]);
        angleStep = ((row->tileX[i] + row->tileY[i]) & 3) + 1;
        sinkPhase = row->sinkPhase[i];
        period = row->period[i];
        phaseStep = row->phaseStep[i];
        if (x + row->width[i] * 8 + GIMMICK_MARGIN_X > gCameraX && x - GIMMICK_MARGIN_X <= gCameraX + SCREEN_WIDTH &&
            y + PEG_HEIGHT + GIMMICK_MARGIN_Y > gCameraY && y - GIMMICK_MARGIN_Y <= gCameraY + SCREEN_HEIGHT) {
            if (!(row->standing[i] & 1)) {
                for (j = 0; j < row->width[i]; j += 2) {
                    height = PegGetHeightInline(phase, sinkPhase);
                    if (height != 0) {
                        PegDrawBody(x, y, height, kPegAngles[angleIndex & 7], row->spriteIndex + 1, 0);
                        if (y + height - 2 < gCameraYByDepth[DEPTH_FRONT]) {
                            PegDrawCap(x, y + height - 2, kPegAngles[angleIndex & 7], row->spriteIndex,
                                       SHADE_FACE_AWAY);
                        }
                    }
                    phase += phaseStep;
                    while (phase >= period) {
                        if ((short)phase >= 0) {
                            phase -= period;
                        } else {
                            phase += period;
                        }
                    }
                    angleIndex += angleStep;
                    x += 16;
                }
            } else {
                for (j = 0; j < row->width[i]; j += 2) {
                    height = PegGetHeightInline(phase, sinkPhase);
                    if (height != 0) {
                        top = y + PEG_HEIGHT - height;
                        PegDrawBody(x, top, height, kPegAngles[angleIndex & 7], row->spriteIndex + 1, 1);
                        if (y + PEG_HEIGHT - height > gCameraYByDepth[DEPTH_FRONT]) {
                            PegDrawCap(x, top, kPegAngles[angleIndex & 7], row->spriteIndex, SHADE_FACE_UP);
                        }
                    }
                    phase += phaseStep;
                    while (phase >= period) {
                        if ((short)phase >= 0) {
                            phase -= period;
                        } else {
                            phase += period;
                        }
                    }
                    angleIndex += angleStep;
                    x += 16;
                }
            }
        }
    }
}
