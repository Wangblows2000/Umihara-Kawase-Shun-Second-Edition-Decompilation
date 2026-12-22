/* Pictures that are shown behind some exits of the stages: up to 320x512 pixels,
   scrolling, with a blinking caption. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/ranking.h"
#include "game/sprite.h"
#include "game/util.h"

/* places in VRAM */
#define PICTURE_X 0x280
#define CAPTION_X 0x340
#define PICTURE_CLUT_Y 0x1F2 /* rows of the sprites (CLUT_ALLOC_FIRST_ROW): these are loaded again for a stage */
#define CAPTION_CLUT_Y 0x1F3

#define PICTURE_STRIPS 4 /* sprites of the picture */
#define CAPTION_LAYERS 2 /* additive, subtractive */
#define CAPTION_RIGHT 312
#define CAPTION_BOTTOM 216
#define SCROLL_DELAY 120 /* frames until the picture scrolls by itself */
#define WAIT_SCROLLED_BY_HAND (-0x100) /* bits set in `wait`: UP and DOWN scroll the picture */

/* Defined here: reached through $gp */
short gDrawBufferIndex;
short gExitPictureStripHeight;
short gExitCaptionLayerHeight;
short gExitCaptionHeight;
short gExitPictureWidth;
short gExitPictureHeight;
short gExitCaptionWidth;
u_int gPadRaw;

/* Loads the picture and the caption (parts 0 and 1 of the archive, packed TIMs
   with 256 colors) into VRAM and sets their sizes. */
void ExitPictureLoad(short index) {
    int *archive; /* starts with the offsets of the parts */
    Tim8 *tim;
    RECT r;

    archive = FileLoad(kExitPictures[index].fileName, 0);
    tim = (Tim8 *)DataUnpack((char *)archive + archive[0], 0);
    gExitPictureWidth = tim->imageW;
    gExitPictureHeight = tim->imageH;
    setRECT(&r, 0, PICTURE_CLUT_Y, 256, 1);
    LoadImage(&r, (u_long *)tim->clut);
    setRECT(&r, PICTURE_X, 0, gExitPictureWidth, gExitPictureHeight);
    LoadImage(&r, (u_long *)tim->pixels);
    DrawSync(0);
    DataUnpackFree(tim);
    tim = (Tim8 *)DataUnpack((char *)archive + archive[1], 0);
    gExitCaptionWidth = tim->imageW;
    gExitCaptionHeight = tim->imageH;
    setRECT(&r, 0, CAPTION_CLUT_Y, 256, 1);
    LoadImage(&r, (u_long *)tim->clut);
    setRECT(&r, CAPTION_X, 0, gExitCaptionWidth, gExitCaptionHeight);
    LoadImage(&r, (u_long *)tim->pixels);
    DrawSync(0);
    DataUnpackFree(tim);
    FileRelease(archive);
}

/* Shows a picture (index of kExitPictures) until a confirm, cancel or START
   button is pressed. It scrolls by itself after SCROLL_DELAY, or with UP and
   DOWN as soon as one of them was used. Returns 0. */
int ExitPictureShow(int index) {
    DR_MODE pictureModes[2][PICTURE_STRIPS];
    SPRT pictureSprites[2][PICTURE_STRIPS];
    DR_MODE captionModes[2][CAPTION_LAYERS];
    SPRT captionSprites[2][CAPTION_LAYERS];
    int i;
    int j;
    int speed;
    int delay;
    int scroll;
    int wait;
    u_int pad;
    u_int pressed;

    ScreenClear();
    ScreenSetup(SCREEN_WIDTH);
    gDrawEnvs[1].isbg = 1;
    gDrawEnvs[0].isbg = 1;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    gDrawBufferIndex = 0;
    ExitPictureLoad(index);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < PICTURE_STRIPS; j++) {
            SetDrawMode(&pictureModes[i][j], 0, 0, kExitPictureStrips[0][j], 0);
            pictureSprites[i][j].tag = 4 << 24; /* length */
            pictureSprites[i][j].code = 0x65;   /* sprite with the colors of the texture */
            pictureSprites[i][j].clut = getClut(0, PICTURE_CLUT_Y);
            setXY0(&pictureSprites[i][j], kExitPictureStrips[1][j], 0);
            setUV0(&pictureSprites[i][j], 0, 0);
            gExitPictureStripHeight = gExitPictureHeight - kExitPictureStrips[2][j];
            if (gExitPictureStripHeight >= 0x100) {
                gExitPictureStripHeight = 0x100;
            }
            if (gExitPictureStripHeight < 0) {
                gExitPictureStripHeight = 0;
            }
            pictureSprites[i][j].w = kExitPictureStrips[3][j];
            pictureSprites[i][j].h = gExitPictureStripHeight;
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < CAPTION_LAYERS; j++) {
            gExitCaptionLayerHeight = gExitCaptionHeight >> 1;
            SetDrawMode(&captionModes[i][j], 0, 0, kExitPictureCaptionTPages[j], 0);
            captionSprites[i][j].tag = 4 << 24;
            captionSprites[i][j].code = 0x67; /* also semi-transparent */
            captionSprites[i][j].clut = getClut(0, CAPTION_CLUT_Y);
            setXY0(&captionSprites[i][j], CAPTION_RIGHT - gExitCaptionWidth * 2,
                   CAPTION_BOTTOM - gExitCaptionLayerHeight);
            setUV0(&captionSprites[i][j], 0, j != 0 ? gExitCaptionLayerHeight : 0);
            setWH(&captionSprites[i][j], gExitCaptionWidth * 2, gExitCaptionLayerHeight);
        }
    }
    SetDispMask(1);
    speed = kExitPictures[index].scrollSpeed;
    wait = kExitPictures[index].waitTime;
    delay = SCROLL_DELAY;
    if (speed >= 0) {
        scroll = 0;
    } else {
        scroll = gExitPictureHeight - SCREEN_HEIGHT;
    }
    pad = 0xFFFF;
    for (;;) {
        DrawSync(0);
        FrameFlipWait();
        gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
        ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
        pressed = gPadRaw & ~pad;
        pad = gPadRaw;
        if (pressed & (PAD_START | PAD_CONFIRM | PAD_CANCEL)) {
            break;
        }
        if (speed != 0 && (pad & ((pad & PAD_DOWN) | PAD_UP))) { /* UP or DOWN */
            delay = 0;
            wait |= WAIT_SCROLLED_BY_HAND;
        }
        wait--;
        if (wait == 0) {
            wait = 0x40;
        }
        if (wait >= 0) {
            if (delay != 0) {
                delay--;
            } else {
                scroll += speed;
            }
        } else {
            wait |= WAIT_SCROLLED_BY_HAND;
            if (pad & PAD_UP) {
                scroll--;
            }
            if (pad & PAD_DOWN) {
                scroll++;
            }
        }
        if (scroll < 0) {
            scroll = 0;
        }
        if (scroll >= gExitPictureHeight - SCREEN_HEIGHT) {
            scroll = gExitPictureHeight - SCREEN_HEIGHT;
        }
        if (wait < 0x41) {
            /* the caption gets brighter and darker in 64 frames */
            i = wait & 0x3F;
            if (wait & 0x20) {
                i = 0x40 - i;
            }
            i = i * 8 - 0x40;
            if (i < 0) {
                i = 0;
            }
            if (i >= 0x80) {
                i = 0x80;
            }
            /* color and code of both layers; code 0x66: semi-transparent sprite */
            *(int *)&captionSprites[gDrawBufferIndex][0].r0 = *(int *)&captionSprites[gDrawBufferIndex][1].r0 =
                (0x66 << 24) | (i << 16) | (i << 8) | i;
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &captionSprites[gDrawBufferIndex][0]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &captionModes[gDrawBufferIndex][0]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &captionSprites[gDrawBufferIndex][1]);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &captionModes[gDrawBufferIndex][1]);
        }
        for (i = 0; i < PICTURE_STRIPS; i++) {
            pictureSprites[gDrawBufferIndex][i].y0 = -scroll + kExitPictureStripY[i];
            if (pictureSprites[gDrawBufferIndex][i].y0 < SCREEN_HEIGHT
                && pictureSprites[gDrawBufferIndex][i].y0 + pictureSprites[gDrawBufferIndex][i].h >= 0) {
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &pictureSprites[gDrawBufferIndex][i]);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &pictureModes[gDrawBufferIndex][i]);
            }
        }
    }
    DrawSync(0);
    SetDispMask(0);
    return 0;
}
