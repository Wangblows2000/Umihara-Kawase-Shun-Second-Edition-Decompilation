/* Drawing of the player (body and arms), of the door he walks through, and loading of his graphics. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/player.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* Defined here: reached through $gp */
short gDrawBufferIndex;
short gDoorAngle;
short gDoorPixelX;
short gDoorPixelY;
int *gPlayerGfxFile;
char *gPlayerBodyCels;
char *gPlayerArmCels;
char *gPlayerHookImage;
short gPlayerClutX;
short gPlayerClutY;
short gHookClutX;
short gHookClutY;

extern short gCameraCenterY[]; /* an array only in some files, see map.h */
#ifndef DREAMCAST /* the headers have the real types there */
int MathAtan2(); /* does not match with the short parameters and result of the definition */
#endif

/* Place of the current body and arm cel in VRAM (8 bits per pixel) and in the texture page at 0x180, 0x100 */
#define BODY_CEL_X 0x1A0
#define BODY_CEL_U 0x40
#define ARM_CEL_X 0x1D0
#define ARM_CEL_U 0xA0
#define CEL_Y 0x100

/* entries of a cel sheet, behind its header */
#define SHEET_CELS(sheet) ((PlayerCel *)((sheet) + 8))

/* Draws the player and the line: picks the arm frame (while the line is out the arms point along it), places the
   body and arm quads and uploads the cels that changed.
   The selection of the frame must be a block that is left with break to match. */
void PlayerDraw(Player *o) {
    short armFrame;
    short s; /* used for several values, needed for the match: node, aim direction, widening, layer */
    short k;
    short dx;
    short dy;
    short diff;
    short y;
    short x;
    short armX;
    short px;
    short py;
    short w;
    short h;
    PlayerCel *cel;
    PlayerCel upload; /* only .rect is used; a RECT would make the stack frame smaller */
    int offset;

    if (!(o->flags & PLAYER_ACTIVE)) {
        return;
    }
    armFrame = o->bodyFrame;
    do {
        if (o->doorTimer != 0 || o->deathTimer != 0) {
            if (o->flags & PLAYER_ON_LADDER) {
                o->aimIndex = PLAYER_AIM_LADDER;
            }
            break;
        }
        if ((o->stunTimer != 0 && o->stunKind != PLAYER_HIT_DAZE) ||
            (o->flags & (PLAYER_ON_LADDER | PLAYER_ON_LEDGE))) {
            if (o->flags & PLAYER_ON_LADDER) {
                o->aimIndex = PLAYER_AIM_LADDER;
            }
            if (o->flags & PLAYER_ON_LEDGE) {
                o->aimIndex = PLAYER_AIM_LEDGE;
            }
            break;
        }
        if (o->catchProgress != 0) {
            /* the arms swing from the front over the head while the catch comes in */
            s = (o->catchProgress >> 5) & 0x7F;
            if (s < 4) {
                s = 4;
            }
            if (s > 16) {
                s = 16;
            }
            o->aimIndex = s;
            armFrame = s + PLAYER_FRAME_AIM;
            break;
        }
        if (o->ropeState & ROPE_OUT) {
            if (!(gStageFlags & STAGE_FLAG_FROZEN)) {
                /* aim at the first bend of the line, or at the lure when that one is very near */
                s = o->ropeNodeCount;
                if (o->ropeNodeCount == 1 && o->ropeNodes[1].length < 8) {
                    s = 0;
                }
                dx = o->ropeNodes[s].x - o->pixelX;
                dy = o->ropeNodes[s].y - o->pixelY;
                if (o->flags & PLAYER_FACING_LEFT) {
                    dx = 1 - dx;
                }
                if (o->castTimer < 4) {
                    s = ((MathAtan2(dx, dy - 8) + 0x110) >> 5) & 0x1F;
                } else {
                    s = ((MathAtan2(dx, dy) + 0x110) >> 5) & 0x1F;
                }
                /* turn by at most 2 steps in a frame */
                if (o->aimIndex < PLAYER_AIM_LADDER) {
                    diff = o->aimIndex - s;
                    if (diff & 0x10) {
                        diff = -diff;
                    }
                    if ((diff & 0xF) >= 2) {
                        s = (o->aimIndex + (((o->aimIndex - s) & 0x10) ? 2 : -2)) & 0x1F;
                    }
                }
                o->aimIndex = s;
                armFrame = s + PLAYER_FRAME_AIM;
                if ((o->reelFrames & 4) && s < PLAYER_AIM_LADDER) {
                    o->aimIndex = (s - 2) & 0x1F;
                    armFrame = o->aimIndex + PLAYER_FRAME_AIM;
                }
            } else {
                s = o->aimIndex;
                armFrame = s + PLAYER_FRAME_AIM;
            }
            if (!(o->flags & (PLAYER_ON_LADDER | PLAYER_ON_LEDGE | PLAYER_ON_GROUND)) && o->animTimer >= 15 &&
                (o->ropeState & (ROPE_OUT | ROPE_HOOKED)) == (ROPE_OUT | ROPE_HOOKED)) {
                k = (o->tumbleDirection << 5) + PLAYER_FRAME_AIM;
                o->bodyFrame = s + k;
            }
        }
    } while (0);
    if (kPlayerBodyCels[o->bodyFrame] < 0) {
        return;
    }
    /* the cels are placed relative to the point 16 pixels below the centre */
    if (o->depthOffset != 0) {
        x = ((o->x >> 8) - gCameraCenterX[0]) * (o->depthOffset + DEPTH_PLAYER + 0x20) / 64 + SCREEN_WIDTH / 2;
        y = ((o->y >> 8) + 16 - gCameraCenterY[0]) * (o->depthOffset + DEPTH_PLAYER + 0x20) / 64 +
            (SCREEN_HEIGHT / 2 - 14);
    } else {
        x = ((o->x >> 8) - gCameraCenterX[0]) * (DEPTH_PLAYER + 0x20) / 64 + SCREEN_WIDTH / 2;
        y = ((o->y >> 8) + 16 - gCameraCenterY[0]) * (DEPTH_PLAYER + 0x20) / 64 + (SCREEN_HEIGHT / 2 - 14);
    }

    /* arms */
    o->armFrame = armFrame;
    cel = &SHEET_CELS(gPlayerArmCels)[kPlayerArmCels[armFrame]];
    w = cel->rect.w;
    h = cel->rect.h;
    k = kPlayerBodyCels[o->bodyFrame];
    o->armY = o->pixelY + 2 + kPlayerArmOffsets[k][1];
    py = cel->rect.y + (y + kPlayerArmOffsets[k][1]);
    armX = o->pixelX;
    if (o->flags & (PLAYER_ON_LADDER | PLAYER_FACING_LEFT)) {
        o->armX = armX + kPlayerArmOffsets[k][0];
        px = cel->rect.x + (x + kPlayerArmOffsets[k][0]);
        setXYWH(o->armPolys + gDrawBufferIndex, px, py, w, h);
        setUVWH(o->armPolys + gDrawBufferIndex, ARM_CEL_U, 0, w, h);
    } else {
        o->armX = armX - kPlayerArmOffsets[k][0];
        px = x - kPlayerArmOffsets[k][0] - cel->rect.x;
        setXYWH(o->armPolys + gDrawBufferIndex, px, py, -w, h);
        setUVWH(o->armPolys + gDrawBufferIndex, ARM_CEL_U - 1, 0, w, h);
    }
    if (kPlayerArmCels[o->armFrame] >= 0 && o->armFrame != o->loadedArmFrame) {
        o->loadedArmFrame = o->armFrame;
        upload.rect.x = ARM_CEL_X;
        upload.rect.y = CEL_Y;
        upload.rect.w = (cel->rect.w + 1) >> 1;
        upload.rect.h = cel->rect.h;
        offset = cel->dataOffset;
        if (offset < 0) {
            offset = SHEET_CELS(gPlayerArmCels)[offset & 0xFFFF].dataOffset;
        }
        LoadImage(&upload.rect, gPlayerArmCels + offset);
    }

    /* body */
    cel = &SHEET_CELS(gPlayerBodyCels)[kPlayerBodyCels[o->bodyFrame]];
    w = cel->rect.w;
    h = cel->rect.h;
    if ((o->flags & (PLAYER_ON_LADDER | PLAYER_FACING_LEFT)) ||
        (o->deathTimer != 0 && o->deathMode == DEATH_MODE_FLUTTER)) {
        px = x + cel->rect.x;
        py = y + cel->rect.y;
        setXYWH(o->bodyPolys + gDrawBufferIndex, px, py, w, h);
        setUVWH(o->bodyPolys + gDrawBufferIndex, BODY_CEL_U, 0, w, h);
    } else {
        px = x - cel->rect.x;
        py = y + cel->rect.y;
        setXYWH(o->bodyPolys + gDrawBufferIndex, px, py, -w, h);
        setUVWH(o->bodyPolys + gDrawBufferIndex, BODY_CEL_U - 1, 0, w, h);
    }
    if (o->deathTimer != 0 && o->deathMode == DEATH_MODE_CRUSHED) {
        /* the lower the crushed body, the wider it is */
        o->bodyPolys[gDrawBufferIndex].y0 = o->bodyPolys[gDrawBufferIndex].y1 = py + h - o->crushHeight;
        s = (0x20 - o->crushHeight) / 4;
        if (!(o->flags & (PLAYER_ON_LADDER | PLAYER_FACING_LEFT))) {
            s = -s;
        }
        o->bodyPolys[gDrawBufferIndex].x0 = o->bodyPolys[gDrawBufferIndex].x2 = o->bodyPolys[gDrawBufferIndex].x0 - s;
        o->bodyPolys[gDrawBufferIndex].x1 = o->bodyPolys[gDrawBufferIndex].x3 = o->bodyPolys[gDrawBufferIndex].x1 + s;
    }
    if (o->bodyFrame != o->loadedBodyFrame) {
        o->loadedBodyFrame = o->bodyFrame;
        upload.rect.x = BODY_CEL_X;
        upload.rect.y = CEL_Y;
        upload.rect.w = (cel->rect.w + 1) >> 1;
        upload.rect.h = cel->rect.h;
        offset = cel->dataOffset;
        if (offset < 0) {
            offset = SHEET_CELS(gPlayerBodyCels)[offset & 0xFFFF].dataOffset;
        }
        LoadImage(&upload.rect, gPlayerBodyCels + offset);
    }

    RopeDraw(o);
    if (o->depthOffset == 0) {
        s = DEPTH_PLAYER + 5;
    } else {
        s = o->depthOffset + DEPTH_PLAYER + 4;
    }
    if (kPlayerArmCels[o->bodyFrame] >= 0 && kPlayerArmCels[o->armFrame] >= 0) {
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[s], &o->armPolys[gDrawBufferIndex]);
    }
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[s], &o->bodyPolys[gDrawBufferIndex]);
}

/* Loads the player graphics (the file stays in memory), puts the palettes and the lure image into VRAM and resets
   the player. */
void PlayerLoad(void) {
    RECT rect;
    char *image;

    gDoorAngle = -1;
    if (gPlayerGfxFile == NULL) {
        gPlayerGfxFile = FileLoad("\\U3PLY.BIN;1", 0);
    }
    gPlayerBodyCels = (char *)gPlayerGfxFile + gPlayerGfxFile[0];
    gPlayerArmCels = (char *)gPlayerGfxFile + gPlayerGfxFile[1];
    gPlayerHookImage = (char *)gPlayerGfxFile + gPlayerGfxFile[2];
    /* header of the body sheet: number of colors at 2, offset of the palette at 4 */
    rect = *ClutAlloc(((short *)gPlayerBodyCels)[1]);
    LoadImage(&rect, gPlayerBodyCels + ((int *)gPlayerBodyCels)[1]);
    gPlayerClutX = rect.x;
    gPlayerClutY = rect.y;
    /* TIM with 16 colors: palette at 0x14, then the pixel block */
    rect = *ClutAlloc(16);
    LoadImage(&rect, gPlayerHookImage + 0x14);
    gHookClutX = rect.x;
    gHookClutY = rect.y;
    image = gPlayerHookImage + (*(int *)(gPlayerHookImage + 8) / 2 * 2 + 8);
    rect.x = 0x1A0;
    rect.y = 0x130;
    rect.w = *(short *)(image + 8);
    rect.h = *(short *)(image + 0xA);
    LoadImage(&rect, image + 0xC);
    PlayerInit(&gPlayer);
}

/* grey level of a face without light; the gimmicks have LIGHT_AMBIENT for it */
#define DOOR_AMBIENT 54

/* screen position of a map point with depth z */
#define PROJECT_X(x, z) ((x) * ((z) + 0x20) / 64 - (short)(gCameraXByDepth[z] - SCREEN_WIDTH / 2))
#define PROJECT_Y(y, z) ((y) * ((z) + 0x20) / 64 - (short)(gCameraYByDepth[z] - SCREEN_HEIGHT / 2))

/* Draws the player and, while he goes through a door (gDoorAngle >= 0), the turning leaf of the door and its narrow
   edge in perspective. The hinge is on the right side; the light is that of the gimmicks (gimmick.h). */
void PlayerDrawAll(void) {
    short freeX;
    short angle;
    short z;
    short x0;
    short x1;
    short y0;
    short y2;
    short shade;
    short hingeX;
    short top;
    short bottom;

    PlayerDraw(&gPlayer);
    if (gDoorAngle < 0) {
        return;
    }
    setPolyFT4(&gDoorLeafPolys[gDrawBufferIndex]);
    SetShadeTex(&gDoorLeafPolys[gDrawBufferIndex], 0);
    SetSemiTrans(&gDoorLeafPolys[gDrawBufferIndex], 0);
    gDoorEdgePolys[gDrawBufferIndex].clut = gDoorLeafPolys[gDrawBufferIndex].clut = GetClut(0, 0x1F1);
    gDoorEdgePolys[gDrawBufferIndex].tpage = gDoorLeafPolys[gDrawBufferIndex].tpage = GetTPage(1, 0, 0x240, 0);
    setUVWH(&gDoorLeafPolys[gDrawBufferIndex], 14, 129, 27, 39);
    angle = gDoorAngle;
    freeX = gDoorPixelX + (42 - kSinTable[(angle + ANGLE_QUARTER) & ANGLE_MASK] * 27 / 1024) * 64 / 56;
    z = (kSinTable[angle & ANGLE_MASK] >> 7) + DEPTH_BACK;
    hingeX = gDoorPixelX + 48;
    top = gDoorPixelY + 1;
    bottom = gDoorPixelY + 48;
    gDoorLeafPolys[gDrawBufferIndex].x0 = x0 = PROJECT_X(freeX, z);
    gDoorLeafPolys[gDrawBufferIndex].y0 = y0 = PROJECT_Y(top, z);
    gDoorLeafPolys[gDrawBufferIndex].x1 = x1 = PROJECT_X(hingeX, DEPTH_BACK);
    gDoorLeafPolys[gDrawBufferIndex].y1 = PROJECT_Y(top, DEPTH_BACK);
    gDoorLeafPolys[gDrawBufferIndex].x2 = PROJECT_X(freeX, z);
    gDoorLeafPolys[gDrawBufferIndex].y2 = y2 = PROJECT_Y(bottom, z);
    gDoorLeafPolys[gDrawBufferIndex].x3 = PROJECT_X(hingeX, DEPTH_BACK);
    gDoorLeafPolys[gDrawBufferIndex].y3 = PROJECT_Y(bottom, DEPTH_BACK);
    shade = (kSinTable[angle] * LIGHT_X - kSinTable[(angle + ANGLE_QUARTER) & ANGLE_MASK] * LIGHT_Z) / 1024;
    if (x0 <= x1) {
        shade = -shade;
    }
    if (shade < 0) {
        shade = 0;
    }
    shade = shade / 8 + DOOR_AMBIENT;
    setRGB0(&gDoorLeafPolys[gDrawBufferIndex], shade, shade, shade);

    setPolyFT4(&gDoorEdgePolys[gDrawBufferIndex]);
    SetShadeTex(&gDoorEdgePolys[gDrawBufferIndex], 0);
    SetSemiTrans(&gDoorEdgePolys[gDrawBufferIndex], 0);
    setUVWH(&gDoorEdgePolys[gDrawBufferIndex], 42, 129, 3, 39);
    freeX = PROJECT_X((short)(freeX - (kSinTable[angle] >> 8)), z);
    gDoorEdgePolys[gDrawBufferIndex].x0 = x0;
    gDoorEdgePolys[gDrawBufferIndex].y0 = y0;
    gDoorEdgePolys[gDrawBufferIndex].x1 = freeX;
    gDoorEdgePolys[gDrawBufferIndex].y1 = y0;
    gDoorEdgePolys[gDrawBufferIndex].x2 = x0;
    gDoorEdgePolys[gDrawBufferIndex].y2 = y2;
    gDoorEdgePolys[gDrawBufferIndex].x3 = freeX;
    gDoorEdgePolys[gDrawBufferIndex].y3 = y2;
    shade = (kSinTable[(angle - ANGLE_QUARTER) & ANGLE_MASK] * LIGHT_X - kSinTable[angle] * LIGHT_Z) / 1024;
    if (x0 >= freeX) {
        shade = -shade;
    }
    if (shade < 0) {
        shade = 0;
    }
    shade = shade / 8 + DOOR_AMBIENT;
    setRGB0(&gDoorEdgePolys[gDrawBufferIndex], shade, shade, shade);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[z + 4], &gDoorEdgePolys[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[z + 4], &gDoorLeafPolys[gDrawBufferIndex]);
}
