#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/map.h"
#include "game/player.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

short gDrawBufferIndex;           /* current OT index */

short gDoorAngle;

int *gPlayerGfxFile;
char *gPlayerBodyCels;
char *gPlayerArmCels;
char *gPlayerHookImage;
short gPlayerClutX;
short gPlayerClutY;
short gHookClutX;
short gHookClutY;

extern short gCameraCenterY[];

short gDoorPixelX;
short gDoorPixelY;

/* Draws the player: picks the body/hook frames (unk20, unk22), fills both POLY_FT4 and uploads changed cels.
 * - img, the entry that describes the upload, is a whole SprEnt (12 bytes) of which only .rect is used.
 *   The only evidence for that type is the frame: the target has 16 bytes of locals and never touches
 *   the upper 8. With a plain RECT everything else matches but the frame is 0x28 instead of 0x30.
 * - The frame selection is a one-trip block left with break: without loop notes the unk5C load delay,
 *   a nop in the target, gets filled. The exact wording (do {} while (0)) is inferred.
 * - MathAtan2 has no declaration here: its real prototype (short parameters and result) does not
 *   match, so the original probably called it undeclared (inferred).
 * - angle: the whole `((f() + 0x110) >> 5) & 0x1F` is in both arms (cross-jumped), so s has two sets.
 * - u constants are literals and w is signed, otherwise 0xA0 + w is folded with +0xA0 instead of -0x60. */
void PlayerDraw(Player *o) {
    short f;
    short s;
    short k;
    short dx;
    short dy;
    short d;
    short y;
    short x;
    short sx;
    short px;
    short py;
    short w;
    short h;
    PlayerCel *e;
    PlayerCel img;
    int off;

    if (!(o->flags & 0x8000)) {
        return;
    }
    f = o->bodyFrame;
    do {
        if (o->doorTimer != 0 || o->deathTimer != 0) {
            if (o->flags & 0x2000) {
                o->aimIndex = 0x20;
            }
            break;
        }
        if ((o->stunTimer != 0 && o->stunKind != 0) || (o->flags & 0x3000)) {
            if (o->flags & 0x2000) {
                o->aimIndex = 0x20;
            }
            if (o->flags & 0x1000) {
                o->aimIndex = 0x21;
            }
            break;
        }
        if (o->catchProgress != 0) {
            s = (o->catchProgress >> 5) & 0x7F;
            if (s < 4) {
                s = 4;
            }
            if (s > 0x10) {
                s = 0x10;
            }
            o->aimIndex = s;
            f = s + 0x3B;
            break;
        }
        if (o->ropeState & 0x8000) {
            if (!(((unsigned short)gStageFlags) & 1)) {
                s = o->ropeNodeCount;
                if (o->ropeNodeCount == 1 && o->ropeNodes[1].length < 8) {
                    s = 0;
                }
                dx = o->ropeNodes[s].x - o->pixelX;
                dy = o->ropeNodes[s].y - o->pixelY;
                if (o->flags & 1) {
                    dx = 1 - dx;
                }
                if (o->castTimer < 4) {
                    s = ((MathAtan2(dx, dy - 8) + 0x110) >> 5) & 0x1F;
                } else {
                    s = ((MathAtan2(dx, dy) + 0x110) >> 5) & 0x1F;
                }
                if (o->aimIndex < 0x20) {
                    d = o->aimIndex - s;
                    if (d & 0x10) {
                        d = -d;
                    }
                    if ((d & 0xF) >= 2) {
                        s = (o->aimIndex + (((o->aimIndex - s) & 0x10) ? 2 : -2)) & 0x1F;
                    }
                }
                o->aimIndex = s;
                f = s + 0x3B;
                if ((((u16)o->reelFrames) & 4) && s < 0x20) {
                    o->aimIndex = (s - 2) & 0x1F;
                    f = o->aimIndex + 0x3B;
                }
            } else {
                s = o->aimIndex;
                f = s + 0x3B;
            }
            if (!(o->flags & 0x3002) && o->animTimer >= 0xF && (o->ropeState & 0xC000) == 0xC000) {
                k = (o->tumbleDirection << 5) + 0x3B;
                o->bodyFrame = s + k;
            }
        }
    } while (0);
    if (kPlayerBodyCels[o->bodyFrame] < 0) {
        return;
    }
    if (o->depthOffset != 0) {
        x = ((o->x >> 8) - gCameraCenterX[0]) * (o->depthOffset + 0x3C) / 64 + 0xA0;
        y = ((o->y >> 8) + 16 - gCameraCenterY[0]) * (o->depthOffset + 0x3C) / 64 + 0x62;
    } else {
        x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
        y = ((o->y >> 8) + 16 - gCameraCenterY[0]) * 60 / 64 + 0x62;
    }
    o->armFrame = f;
    e = &((PlayerCel *)(gPlayerArmCels + 8))[kPlayerArmCels[f]];
    w = e->rect.w;
    h = e->rect.h;
    k = kPlayerBodyCels[o->bodyFrame];
    o->armY = o->pixelY + 2 + kPlayerArmOffsets[k][1];
    py = e->rect.y + (y + kPlayerArmOffsets[k][1]);
    sx = o->pixelX;
    if (o->flags & 0x2001) {
        o->armX = sx + kPlayerArmOffsets[k][0];
        px = e->rect.x + (x + kPlayerArmOffsets[k][0]);
        (o->armPolys + gDrawBufferIndex)->x0 = px;
        (o->armPolys + gDrawBufferIndex)->y0 = py;
        (o->armPolys + gDrawBufferIndex)->x1 = px + w;
        (o->armPolys + gDrawBufferIndex)->y1 = py;
        (o->armPolys + gDrawBufferIndex)->x2 = px;
        (o->armPolys + gDrawBufferIndex)->y2 = py + h;
        (o->armPolys + gDrawBufferIndex)->x3 = px + w;
        (o->armPolys + gDrawBufferIndex)->y3 = py + h;
        (o->armPolys + gDrawBufferIndex)->u0 = 0xA0;
        (o->armPolys + gDrawBufferIndex)->v0 = 0;
        (o->armPolys + gDrawBufferIndex)->u1 = 0xA0 + w;
        (o->armPolys + gDrawBufferIndex)->v1 = 0;
        (o->armPolys + gDrawBufferIndex)->u2 = 0xA0;
        (o->armPolys + gDrawBufferIndex)->v2 = h;
        (o->armPolys + gDrawBufferIndex)->u3 = 0xA0 + w;
        (o->armPolys + gDrawBufferIndex)->v3 = h;
    } else {
        o->armX = sx - kPlayerArmOffsets[k][0];
        px = x - kPlayerArmOffsets[k][0] - e->rect.x;
        (o->armPolys + gDrawBufferIndex)->x0 = px;
        (o->armPolys + gDrawBufferIndex)->y0 = py;
        (o->armPolys + gDrawBufferIndex)->x1 = px - w;
        (o->armPolys + gDrawBufferIndex)->y1 = py;
        (o->armPolys + gDrawBufferIndex)->x2 = px;
        (o->armPolys + gDrawBufferIndex)->y2 = py + h;
        (o->armPolys + gDrawBufferIndex)->x3 = px - w;
        (o->armPolys + gDrawBufferIndex)->y3 = py + h;
        (o->armPolys + gDrawBufferIndex)->u0 = 0x9F;
        (o->armPolys + gDrawBufferIndex)->v0 = 0;
        (o->armPolys + gDrawBufferIndex)->u1 = 0x9F + w;
        (o->armPolys + gDrawBufferIndex)->v1 = 0;
        (o->armPolys + gDrawBufferIndex)->u2 = 0x9F;
        (o->armPolys + gDrawBufferIndex)->v2 = h;
        (o->armPolys + gDrawBufferIndex)->u3 = 0x9F + w;
        (o->armPolys + gDrawBufferIndex)->v3 = h;
    }
    if (kPlayerArmCels[o->armFrame] >= 0 && o->armFrame != o->loadedArmFrame) {
        o->loadedArmFrame = o->armFrame;
        img.rect.x = 0x1D0;
        img.rect.y = 0x100;
        img.rect.w = (e->rect.w + 1) >> 1;
        img.rect.h = e->rect.h;
        off = e->dataOffset;
        if (off < 0) {
            off = ((PlayerCel *)(gPlayerArmCels + 8))[off & 0xFFFF].dataOffset;
        }
        LoadImage(&img.rect, gPlayerArmCels + off);
    }
    e = &((PlayerCel *)(gPlayerBodyCels + 8))[kPlayerBodyCels[o->bodyFrame]];
    w = e->rect.w;
    h = e->rect.h;
    if ((o->flags & 0x2001) || (o->deathTimer != 0 && o->deathMode == 0xFF)) {
        px = x + e->rect.x;
        py = y + e->rect.y;
        (o->bodyPolys + gDrawBufferIndex)->x0 = px;
        (o->bodyPolys + gDrawBufferIndex)->y0 = py;
        (o->bodyPolys + gDrawBufferIndex)->x1 = px + w;
        (o->bodyPolys + gDrawBufferIndex)->y1 = py;
        (o->bodyPolys + gDrawBufferIndex)->x2 = px;
        (o->bodyPolys + gDrawBufferIndex)->y2 = py + h;
        (o->bodyPolys + gDrawBufferIndex)->x3 = px + w;
        (o->bodyPolys + gDrawBufferIndex)->y3 = py + h;
        (o->bodyPolys + gDrawBufferIndex)->u0 = 0x40;
        (o->bodyPolys + gDrawBufferIndex)->v0 = 0;
        (o->bodyPolys + gDrawBufferIndex)->u1 = 0x40 + w;
        (o->bodyPolys + gDrawBufferIndex)->v1 = 0;
        (o->bodyPolys + gDrawBufferIndex)->u2 = 0x40;
        (o->bodyPolys + gDrawBufferIndex)->v2 = h;
        (o->bodyPolys + gDrawBufferIndex)->u3 = 0x40 + w;
        (o->bodyPolys + gDrawBufferIndex)->v3 = h;
    } else {
        px = x - e->rect.x;
        py = y + e->rect.y;
        (o->bodyPolys + gDrawBufferIndex)->x0 = px;
        (o->bodyPolys + gDrawBufferIndex)->y0 = py;
        (o->bodyPolys + gDrawBufferIndex)->x1 = px - w;
        (o->bodyPolys + gDrawBufferIndex)->y1 = py;
        (o->bodyPolys + gDrawBufferIndex)->x2 = px;
        (o->bodyPolys + gDrawBufferIndex)->y2 = py + h;
        (o->bodyPolys + gDrawBufferIndex)->x3 = px - w;
        (o->bodyPolys + gDrawBufferIndex)->y3 = py + h;
        (o->bodyPolys + gDrawBufferIndex)->u0 = 0x3F;
        (o->bodyPolys + gDrawBufferIndex)->v0 = 0;
        (o->bodyPolys + gDrawBufferIndex)->u1 = 0x3F + w;
        (o->bodyPolys + gDrawBufferIndex)->v1 = 0;
        (o->bodyPolys + gDrawBufferIndex)->u2 = 0x3F;
        (o->bodyPolys + gDrawBufferIndex)->v2 = h;
        (o->bodyPolys + gDrawBufferIndex)->u3 = 0x3F + w;
        (o->bodyPolys + gDrawBufferIndex)->v3 = h;
    }
    if (o->deathTimer != 0 && o->deathMode == 1) {
        o->bodyPolys[gDrawBufferIndex].y0 = o->bodyPolys[gDrawBufferIndex].y1 = py + h - o->crushHeight;
        s = (0x20 - o->crushHeight) / 4;
        if (!(o->flags & 0x2001)) {
            s = -s;
        }
        o->bodyPolys[gDrawBufferIndex].x0 = o->bodyPolys[gDrawBufferIndex].x2 = o->bodyPolys[gDrawBufferIndex].x0 - s;
        o->bodyPolys[gDrawBufferIndex].x1 = o->bodyPolys[gDrawBufferIndex].x3 = o->bodyPolys[gDrawBufferIndex].x1 + s;
    }
    if (o->bodyFrame != o->loadedBodyFrame) {
        o->loadedBodyFrame = o->bodyFrame;
        img.rect.x = 0x1A0;
        img.rect.y = 0x100;
        img.rect.w = (e->rect.w + 1) >> 1;
        img.rect.h = e->rect.h;
        off = e->dataOffset;
        if (off < 0) {
            off = ((PlayerCel *)(gPlayerBodyCels + 8))[off & 0xFFFF].dataOffset;
        }
        LoadImage(&img.rect, gPlayerBodyCels + off);
    }
    RopeDraw(o);
    if (o->depthOffset == 0) {
        s = 0x21;
    } else {
        s = o->depthOffset + 0x20;
    }
    if (kPlayerArmCels[o->bodyFrame] >= 0 && kPlayerArmCels[o->armFrame] >= 0) {
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[s], &o->armPolys[gDrawBufferIndex]);
    }
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[s], &o->bodyPolys[gDrawBufferIndex]);
}

void PlayerLoad(void) {
    RECT r;
    char *p;

    gDoorAngle = -1;
    if (gPlayerGfxFile == NULL) {
        gPlayerGfxFile = FileLoad("\\U3PLY.BIN;1", 0);
    }
    gPlayerBodyCels = (char *)gPlayerGfxFile + gPlayerGfxFile[0];
    gPlayerArmCels = (char *)gPlayerGfxFile + gPlayerGfxFile[1];
    gPlayerHookImage = (char *)gPlayerGfxFile + gPlayerGfxFile[2];
    r = *ClutAlloc(((short *)gPlayerBodyCels)[1]);
    LoadImage(&r, gPlayerBodyCels + ((int *)gPlayerBodyCels)[1]);
    gPlayerClutX = r.x;
    gPlayerClutY = r.y;
    r = *ClutAlloc(0x10);
    LoadImage(&r, gPlayerHookImage + 0x14);
    gHookClutX = r.x;
    gHookClutY = r.y;
    p = gPlayerHookImage + (*(int *)(gPlayerHookImage + 8) / 2 * 2 + 8);
    r.x = 0x1A0;
    r.y = 0x130;
    r.w = *(short *)(p + 8);
    r.h = *(short *)(p + 0xA);
    LoadImage(&r, p + 0xC);
    PlayerInit(&gPlayer);
}

short gDoorPixelX;
short gDoorPixelY;

#define PRJX(x, z) ((x) * ((z) + 0x20) / 64 - (short)(gCameraXByDepth[z] - 0xA0))
#define PRJY(y, z) ((y) * ((z) + 0x20) / 64 - (short)(gCameraYByDepth[z] - 0x70))

void PlayerDrawAll(void) {
    short x2;
    short a;
    short z;
    short x0;
    short x1;
    short y0;
    short y2;
    short c;
    short xb;
    short ya;
    short yb;

    PlayerDraw(&gPlayer);
    if (gDoorAngle < 0) {
        return;
    }
    ((P_TAG *)&gDoorLeafPolys[gDrawBufferIndex])->len = 9;
    gDoorLeafPolys[gDrawBufferIndex].code = 0x2C;
    SetShadeTex(&gDoorLeafPolys[gDrawBufferIndex], 0);
    SetSemiTrans(&gDoorLeafPolys[gDrawBufferIndex], 0);
    gDoorEdgePolys[gDrawBufferIndex].clut = gDoorLeafPolys[gDrawBufferIndex].clut = GetClut(0, 0x1F1);
    gDoorEdgePolys[gDrawBufferIndex].tpage = gDoorLeafPolys[gDrawBufferIndex].tpage = GetTPage(1, 0, 0x240, 0);
    gDoorLeafPolys[gDrawBufferIndex].u0 = 0xE;
    gDoorLeafPolys[gDrawBufferIndex].v0 = 0x81;
    gDoorLeafPolys[gDrawBufferIndex].u1 = 0x29;
    gDoorLeafPolys[gDrawBufferIndex].v1 = 0x81;
    gDoorLeafPolys[gDrawBufferIndex].u2 = 0xE;
    gDoorLeafPolys[gDrawBufferIndex].v2 = 0xA8;
    gDoorLeafPolys[gDrawBufferIndex].u3 = 0x29;
    gDoorLeafPolys[gDrawBufferIndex].v3 = 0xA8;
    a = gDoorAngle;
    x2 = gDoorPixelX + (0x2A - kSinTable[(a + 0x100) & 0x3FF] * 27 / 1024) * 64 / 56;
    z = (kSinTable[a & 0x3FF] >> 7) + 0x18;
    xb = gDoorPixelX + 0x30;
    ya = gDoorPixelY + 1;
    yb = gDoorPixelY + 0x30;
    gDoorLeafPolys[gDrawBufferIndex].x0 = x0 = PRJX(x2, z);
    gDoorLeafPolys[gDrawBufferIndex].y0 = y0 = PRJY(ya, z);
    gDoorLeafPolys[gDrawBufferIndex].x1 = x1 = PRJX(xb, 0x18);
    gDoorLeafPolys[gDrawBufferIndex].y1 = PRJY(ya, 0x18);
    gDoorLeafPolys[gDrawBufferIndex].x2 = PRJX(x2, z);
    gDoorLeafPolys[gDrawBufferIndex].y2 = y2 = PRJY(yb, z);
    gDoorLeafPolys[gDrawBufferIndex].x3 = PRJX(xb, 0x18);
    gDoorLeafPolys[gDrawBufferIndex].y3 = PRJY(yb, 0x18);
    c = (kSinTable[a] * 373 - kSinTable[(a + 0x100) & 0x3FF] * 592) / 1024;
    if (x0 <= x1) {
        c = -c;
    }
    if (c < 0) {
        c = 0;
    }
    c = c / 8 + 0x36;
    gDoorLeafPolys[gDrawBufferIndex].r0 = c;
    gDoorLeafPolys[gDrawBufferIndex].g0 = c;
    gDoorLeafPolys[gDrawBufferIndex].b0 = c;
    ((P_TAG *)&gDoorEdgePolys[gDrawBufferIndex])->len = 9;
    gDoorEdgePolys[gDrawBufferIndex].code = 0x2C;
    SetShadeTex(&gDoorEdgePolys[gDrawBufferIndex], 0);
    SetSemiTrans(&gDoorEdgePolys[gDrawBufferIndex], 0);
    gDoorEdgePolys[gDrawBufferIndex].u0 = 0x2A;
    gDoorEdgePolys[gDrawBufferIndex].v0 = 0x81;
    gDoorEdgePolys[gDrawBufferIndex].u1 = 0x2D;
    gDoorEdgePolys[gDrawBufferIndex].v1 = 0x81;
    gDoorEdgePolys[gDrawBufferIndex].u2 = 0x2A;
    gDoorEdgePolys[gDrawBufferIndex].v2 = 0xA8;
    gDoorEdgePolys[gDrawBufferIndex].u3 = 0x2D;
    gDoorEdgePolys[gDrawBufferIndex].v3 = 0xA8;
    x2 = PRJX((short)(x2 - (kSinTable[a] >> 8)), z);
    gDoorEdgePolys[gDrawBufferIndex].x0 = x0;
    gDoorEdgePolys[gDrawBufferIndex].y0 = y0;
    gDoorEdgePolys[gDrawBufferIndex].x1 = x2;
    gDoorEdgePolys[gDrawBufferIndex].y1 = y0;
    gDoorEdgePolys[gDrawBufferIndex].x2 = x0;
    gDoorEdgePolys[gDrawBufferIndex].y2 = y2;
    gDoorEdgePolys[gDrawBufferIndex].x3 = x2;
    gDoorEdgePolys[gDrawBufferIndex].y3 = y2;
    c = (kSinTable[(a - 0x100) & 0x3FF] * 373 - kSinTable[a] * 592) / 1024;
    if (x0 >= x2) {
        c = -c;
    }
    if (c < 0) {
        c = 0;
    }
    c = c / 8 + 0x36;
    gDoorEdgePolys[gDrawBufferIndex].r0 = c;
    gDoorEdgePolys[gDrawBufferIndex].g0 = c;
    gDoorEdgePolys[gDrawBufferIndex].b0 = c;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[z + 4], &gDoorEdgePolys[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[z + 4], &gDoorLeafPolys[gDrawBufferIndex]);
}
