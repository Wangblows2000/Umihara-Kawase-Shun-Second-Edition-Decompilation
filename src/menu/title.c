/* Title screen: start of the screen, picture that comes in from the side, and the menu "start, replay, practice"
   that opens with START or PAD_CONFIRM. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/title.h"

/* Defined here: reached through $gp */
short gTitleScrollY;
short gTitleMenuCursor;
short gTitleState;
short gTitleUnused;
short gTitleTimer;
short gTitleSlideOffset;
short gTitleCursorTimer;
u_int gPadPressed;
u_int gPadHeld;
u_int gPadRaw;
short gDrawBufferIndex;
SPRT **gTitleSprites;
short gTitleSpriteCount;
u_short gFontClut;
DR_MODE **gTitleDrawModes;
short gTitleDrawModeCount;
short gFontTPage;

#define TITLE_SCREEN_WIDTH 256
#define TITLE_SLIDE_DISTANCE 180 /* start value of gTitleSlideOffset */

/* CLUT rows of the pictures in VRAM. BOTTOM, LEFT, BLENDED: the three small ones, by their place on the screen and
   by the blending. */
#define CLUT_Y_BOTTOM 0x1FA
#define CLUT_Y_CURSOR 0x1FC
#define CLUT_Y_BLENDED 0x1FD
#define CLUT_Y_BACKGROUND 0x1FE
#define CLUT_Y_LEFT 0x1FF

/* entries of the ordering table */
#define TITLE_OT_BACKGROUND 0
#define TITLE_OT_BLENDED 1
#define TITLE_OT_PICTURE 2
#define TITLE_OT_LEFT 3
#define TITLE_OT_BOTTOM 4
#define TITLE_OT_MENU_BOX 5
#define TITLE_OT_MENU 6

/* Runs the title screen; skipLoad: the pictures are still in VRAM. Returns the chosen item (TITLE_START,
   TITLE_REPLAY, TITLE_PRACTICE) or TITLE_TIMEOUT when nothing was pressed for a while. */
int TitleRun(short skipLoad) {
    DR_MODE drawModes[2][TITLE_DRAW_MODE_MAX];
    DR_MODE *drawModePtrs[2];
    SPRT sprites[2][TITLE_SPRITE_MAX];
    SPRT *spritePtrs[2];
    RECT rect;
    short menuOpen;
    short result;

    menuOpen = 0;
    SetDispMask(0);
    ScreenSetup(TITLE_SCREEN_WIDTH);
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    drawModePtrs[0] = drawModes[0];
    drawModePtrs[1] = drawModes[1];
    gTitleDrawModes = drawModePtrs;
    spritePtrs[0] = sprites[0];
    spritePtrs[1] = sprites[1];
    gDrawBufferIndex = 0;
    gTitleSprites = spritePtrs;
    if (skipLoad == 0) {
        TitleLoad();
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = TITLE_SCREEN_WIDTH;
    rect.h = 2 * DISPLAY_HEIGHT;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
    for (;;) {
        gTitleSpriteCount = 0;
        gTitleDrawModeCount = 0;
        DebugFrameStub(1);
        DrawSync(0);
        FrameFlipWait();
        gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
        ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
        gPadPressed = gPadRaw & ~gPadHeld;
        gPadHeld = gPadRaw;
        if (((gPadPressed & (PAD_START | PAD_CONFIRM)) != 0) & (menuOpen != 1)) {
            SoundPlaySe(SE_CONFIRM);
            menuOpen = 1;
            gPadPressed = 0;
            gTitleSlideOffset = 0;
        }
        if (((short)TitleUpdate() != 0) & (menuOpen == 0)) {
            DrawSync(0);
            return TITLE_TIMEOUT;
        }
        if (menuOpen) {
            result = TitleUpdateMenu();
            if (result != TITLE_MENU_OPEN && result != TITLE_MENU_CANCEL) {
                DrawSync(0);
                return result;
            }
            if (result == TITLE_MENU_CANCEL) {
                gTitleTimer = TITLE_IDLE_FRAMES - 90; /* a shorter wait after the menu */
                menuOpen = 0;
            }
        }
    }
}

/* Draws everything but the menu. */
void TitleDraw(void) {
    TitleDrawBackground();
    TitleDrawPicture();
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 24, 184, 0, 224, GetClut(0, CLUT_Y_BOTTOM), 208,
               32);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BOTTOM],
            &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(0, 0, 0x380, 0x100), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BOTTOM],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 18, -8, 0, 0, GetClut(0, CLUT_Y_LEFT), 64, 192);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_LEFT], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(0, 0, 0x380, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_LEFT],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0, 88, 0, 0, GetClut(0, CLUT_Y_BLENDED), 128, 128);
    SetSemiTrans(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 1);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BLENDED],
            &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(0, 1, 0x380, 0x100), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BLENDED],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
}

/* The background moves down by 8 pixels in every frame; two sprites, because the picture is 256 lines high. */
void TitleDrawBackground(void) {
    gTitleScrollY = (gTitleScrollY + 8) & 0xFF;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0, 0, 0, (u_char)gTitleScrollY,
               GetClut(0, CLUT_Y_BACKGROUND), 256, (short)(256 - gTitleScrollY));
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BACKGROUND],
            &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(1, 0, 0x180, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BACKGROUND],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 0, 256 - gTitleScrollY, 0, 0,
               GetClut(0, CLUT_Y_BACKGROUND), 256, gTitleScrollY);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BACKGROUND],
            &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(1, 0, 0x180, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_BACKGROUND],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
}

/* The main picture, up to four sprites because it is larger than a texture page. While gTitleSlideOffset goes to 0
   it moves 60 pixels to the left and down until its first line is at the top. */
void TitleDrawPicture(void) {
    int shift;
    short rest;
    short height;
    short rightWidth;
    u_short slide;

    slide = gTitleSlideOffset;
    shift = (TITLE_SLIDE_DISTANCE - gTitleSlideOffset) / 3;
    rest = slide & 0xFF;
    height = 256 - rest;
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], -shift, 0, 0, (u_char)slide, GetClut(0, 0), 256,
               height);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
            &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(2, 0, 0x200, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    rightWidth = shift;
    if (rightWidth != 0) {
        SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 256 - shift, 0, 0, (u_char)slide, GetClut(0, 0),
                   (short)(256 - shift), height);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
                &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
        gTitleSpriteCount++;
        SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(2, 0, 0x300, 0), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
                &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
        gTitleDrawModeCount++;
    }
    if (rest >= 13) {
        rest = (short)(rest - (256 - SCREEN_HEIGHT)); /* 13 to 32: not positive, but below the screen */
        SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], -shift, height, 0, 0, GetClut(0, 0), 256, rest);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
                &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
        gTitleSpriteCount++;
        SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(2, 0, 0x200, 0x100), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
                &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
        gTitleDrawModeCount++;
        if (rightWidth != 0) {
            SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 256 - shift, height, 0, 0, GetClut(0, 0),
                       rightWidth, rest);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
                    &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
            gTitleSpriteCount++;
            SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(2, 0, 0x300, 0x100), 0);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_PICTURE],
                    &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
            gTitleDrawModeCount++;
        }
    }
}

/* One frame of the menu, on top of the title picture. Returns the chosen item, TITLE_MENU_OPEN or
   TITLE_MENU_CANCEL. */
short TitleUpdateMenu(void) {
    TILE *box;
    short frame;

    SetTile(&gTitleMenuBoxes[gDrawBufferIndex]);
    SetSemiTrans(&gTitleMenuBoxes[gDrawBufferIndex], 1);
    gTitleMenuBoxes[gDrawBufferIndex].r0 = 0;
    gTitleMenuBoxes[gDrawBufferIndex].g0 = 0;
    gTitleMenuBoxes[gDrawBufferIndex].b0 = 0;
    box = &gTitleMenuBoxes[gDrawBufferIndex];
    box->x0 = 90;
    box->y0 = 140;
    box->w = 158;
    box->h = 70;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_MENU_BOX], box);
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, GetTPage(0, 0, 0, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_MENU_BOX],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    if (((gPadPressed & PAD_UP) != 0) & (gTitleMenuCursor != 0)) {
        SoundPlaySe(SE_CURSOR);
        gTitleMenuCursor--;
    }
    if (((gPadPressed & PAD_DOWN) != 0) & (gTitleMenuCursor < TITLE_PRACTICE)) {
        SoundPlaySe(SE_CURSOR);
        gTitleMenuCursor++;
    }
    if (gTitleCursorTimer != 43) {
        gTitleCursorTimer++;
    } else {
        gTitleCursorTimer = 0;
    }
    frame = gTitleCursorTimer * 6 / 45; /* of kTitleCursorFrames */
    SpriteInit(&gTitleSprites[gDrawBufferIndex][gTitleSpriteCount], 90, gTitleMenuCursor * 22 + 140,
               kTitleCursorFrames[frame].u, kTitleCursorFrames[frame].v, GetClut(0, CLUT_Y_CURSOR), 28, 24);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_MENU], &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
    gTitleSpriteCount++;
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0,
                GetTPage(1, 0, kTitleCursorFrames[frame].pageX, kTitleCursorFrames[frame].pageY), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_MENU],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    TitleDrawText(122, 160, kTitleTextStart);
    TitleDrawText(122, 182, kTitleTextReplay);
    TitleDrawText(122, 204, kTitleTextPractice);
    SetDrawMode(&gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_MENU],
            &gTitleDrawModes[gDrawBufferIndex][gTitleDrawModeCount]);
    gTitleDrawModeCount++;
    if (gPadPressed & (PAD_START | PAD_CONFIRM)) {
        SoundPlaySe(SE_CONFIRM);
        return gTitleMenuCursor;
    }
    if (gPadPressed & PAD_CANCEL) {
        return TITLE_MENU_CANCEL;
    }
    return TITLE_MENU_OPEN;
}

/* Loads the six pictures of U3TITL.BIN and starts the screen from the beginning. */
void TitleLoad(void) {
    int *file; /* starts with the offsets of the pictures */
    char *left, *blended, *picture, *background, *cursor, *bottom;
    short clut[16];
    short blendedClut[16];
    RECT rect;
    short i;

    file = FileLoad("\\U3TITL.BIN;1", 0);
    left = (char *)file + file[0];
    blended = (char *)file + file[1];
    picture = (char *)file + file[2];
    background = (char *)file + file[3];
    cursor = (char *)file + file[4];
    bottom = (char *)file + file[5];
    TimLoadPacked(left, 0, CLUT_Y_LEFT, 0x380, 0);
    TimLoadPacked(blended, 0, CLUT_Y_BLENDED, 0x380, 0x100);
    TimLoadPacked(picture, 0, 0, 0x200, 0); /* 16 bits per pixel */
    TimLoadPacked(background, 0, CLUT_Y_BACKGROUND, 0x180, 0);
    TimLoadPacked(cursor, 0, CLUT_Y_CURSOR, 0x3C0, 0);
    TimLoadPacked(bottom, 0, CLUT_Y_BOTTOM, 0x380, 0x1E0);

    /* all colors of the blended picture become semi-transparent, 0 stays invisible */
    rect.x = 0;
    rect.y = CLUT_Y_BLENDED;
    rect.w = 16;
    rect.h = 1;
    StoreImage(&rect, clut);
    for (i = 0; i != 16; i++) {
        if (clut[i]) {
            blendedClut[i] = clut[i] | 0x8000;
        } else {
            blendedClut[i] = 0;
        }
    }
    rect.x = 0;
    rect.y = CLUT_Y_BLENDED;
    rect.w = 16;
    rect.h = 1;
    LoadImage(&rect, blendedClut);
    DrawSync(0);
    FileRelease(file);
    gTitleSlideOffset = TITLE_SLIDE_DISTANCE;
    gTitleTimer = 0;
    gTitleState = TITLE_STATE_WAIT;
    gTitleMenuCursor = 0;
    gTitleCursorTimer = 0;
}

/* Draws a text with the lower edge at y; format: see TEXT_CLUT in menu.h. */
void TitleDrawText(short x, short y, short *text) {
    int v, h, w;
    int c;
    SPRT *sprt;
    int u, glyphV;

    v = h = w = 0;
    for (; *text != 0; text++, x += w) {
        if (gTitleSpriteCount < TITLE_SPRITE_MAX) {
            switch (((u_short)*text >> 12) & 7) {
            case TEXT_10X8 >> 12:
            default:
                w = 10;
                h = 8;
                v = 0;
                break;
            case TEXT_12X16 >> 12:
                w = 12;
                h = 16;
                v = 0x80;
                break;
            case TEXT_16X16 >> 12:
                w = 16;
                h = 16;
                v = 0xD0;
                break;
            }
            c = *text & 0xFF;
            u = w * (c % 16);
            glyphV = v + h * (c / 16);
            sprt = &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount];
            SpriteInit(sprt, x, y - h, u, glyphV, (short)gFontClut + (((u_short)*text >> 8) & 0xF), w, h);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[TITLE_OT_MENU],
                    &gTitleSprites[gDrawBufferIndex][gTitleSpriteCount]);
            gTitleSpriteCount++;
        }
    }
}

/* Not called. */
void TitleResetMenu(void) {
    gTitleMenuCursor = 0;
    gTitleUnused = 0;
    gTitleScrollY = 0;
}

/* One frame of the title: the picture comes in, then the screen waits. Returns 1 at the end of the wait. */
int TitleUpdate(void) {
    switch (gTitleState) {
    case TITLE_STATE_WAIT:
        if (gTitleTimer < 0) { /* never: TitleLoad sets 0 */
            gTitleTimer++;
        } else {
            gTitleTimer = 0;
            gTitleState = TITLE_STATE_SLIDE;
        }
        break;
    case TITLE_STATE_SLIDE:
        if (gTitleSlideOffset > 0) {
            gTitleSlideOffset -= 3;
        } else {
            gTitleSlideOffset = 0;
            gTitleState = TITLE_STATE_IDLE;
        }
        break;
    case TITLE_STATE_IDLE:
        if (gTitleTimer < TITLE_IDLE_FRAMES) {
            gTitleTimer++;
        } else {
            gTitleTimer = 0;
            TitleDraw();
            return 1;
        }
        break;
    }
    TitleDraw();
    return 0;
}
