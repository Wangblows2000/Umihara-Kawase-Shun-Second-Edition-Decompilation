/* Drawing of the menus: composes the character map of windows and message box and draws it, the frame loop
   with the auto-repeat of the pad, the background of the replay menu, and more message boxes. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/sound.h"
#include "game/sprite.h"

/* Defined here: reached through $gp */
short gDrawBufferIndex;
u_int gPadPressed;
short gMenuSubWindow;
short gBufferListCursor;
short gMenuBlinkTimer;
short gCardListScroll;
short gMenuDialog;
short gCardListCursor;
short gMenuMainCursor;
short gMenuDialogClosed;
short gNameCursor;
short gMenuRepeatState;
short gMenuRepeatTimer;
short gBufferListScroll;
u_int gPadRaw;
u_int gPadHeld;
u_int gPadHeldCopy;
short gMenuDrawModeCount;
short gMenuSpriteCount;
void (*gMenuDrawCallback)(void);
u_short gFontClut;
SPRT **gMenuSprites;
DR_MODE **gMenuDrawModes;
short gMenuMainWindow;
short gMenuMainSlide;
short gMenuSubSlide;
short gFontTPage;

/* place of the character map on the screen */
#define MENU_MAP_X 88
#define MENU_MAP_Y 88 /* lower edge of the first row */
#define MENU_CELL_WIDTH 10
#define MENU_CELL_HEIGHT 8
#define MENU_SHADOW_WIDTH 154

/* entries of the ordering table */
#define MENU_OT_SHADOW OT_HUD
#define MENU_OT_TEXT OT_FRONT

#define MENU_REPEAT_FIRST_DELAY 24 /* frames */
#define MENU_REPEAT_NEXT_DELAY 4

/* Message boxes, built as in menu_dialogs.c. */

void DialogBuildReplayFailed(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 3, kTextReplayFailed, 2, 10);
    MenuPutFrame(&map[2][closed + 2], (6 - closed) * 2, 4, MENU_CLUT_ALERT);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][12] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_ALERT);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 4, 2, 6);
}

void DialogBuildConfirmQuit(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 1, kTextConfirmQuit, 2, 14);
    map[4][4] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    MenuPutFrame(&map[2][closed], (8 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 4, 0, 8);
}

void DialogBuildConfirmLoad(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 1, kTextConfirmLoad, 2, 14);
    map[5][4] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    MenuPutFrame(&map[3][closed], (8 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 4, 0, 8);
}

void DialogBuildConfirmSave(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 1, kTextConfirmSave, 2, 14);
    map[5][4] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    MenuPutFrame(&map[3][closed], (8 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 4, 0, 8);
}

/* Draws the menu: the main window, over it the sub window that slides in or out, over both the message box,
   and behind them a transparent black shadow as high as the frame. */
void MenuDraw(void) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short sub[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short text[2];
    short i, j;
    short found;
    short top; /* first row of the frame, later the width of the shadow */
    short x, y, h;

    for (i = 0; i != MENU_MAP_HEIGHT; i++) {
        for (j = 0; j != MENU_MAP_WIDTH; j++) {
            map[i][j] = MENU_CELL_EMPTY;
            sub[i][j] = MENU_CELL_UNSET;
        }
    }
    switch (gMenuMainWindow) {
    case MENU_WIN_REPLAY:
        MenuBuildReplayMain(gMenuMainSlide, map[gMenuMainSlide]);
        break;
    case MENU_WIN_CARD_LIST:
        MenuBuildCardList(gMenuMainSlide, map[gMenuMainSlide]);
        break;
    case MENU_WIN_BUFFER_LIST:
        MenuBuildBufferList(gMenuMainSlide, map[gMenuMainSlide]);
        break;
    case MENU_WIN_NAME_ENTRY:
        MenuBuildNameEntry(gMenuMainSlide, map[gMenuMainSlide]);
        break;
    case MENU_WIN_PAUSE:
        MenuBuildReplayPause(gMenuMainSlide, sub[gMenuMainSlide]);
        break;
    case MENU_WIN_ABORT:
        MenuBuildReplayAbort(gMenuMainSlide, sub[gMenuMainSlide]);
        break;
    case MENU_WIN_PRACTICE:
        MenuBuildPracticeMain(gMenuMainSlide, sub[gMenuMainSlide]);
        break;
    }
    switch (gMenuSubWindow) {
    case MENU_WIN_NONE:
        break;
    case MENU_WIN_REPLAY:
        MenuBuildReplayMain(gMenuSubSlide, sub[gMenuSubSlide]);
        break;
    case MENU_WIN_CARD_LIST:
        MenuBuildCardList(gMenuSubSlide, sub[gMenuSubSlide]);
        break;
    case MENU_WIN_BUFFER_LIST:
        MenuBuildBufferList(gMenuSubSlide, sub[gMenuSubSlide]);
        break;
    case MENU_WIN_NAME_ENTRY:
        MenuBuildNameEntry(gMenuSubSlide, sub[gMenuSubSlide]);
        break;
    case MENU_WIN_PAUSE:
        MenuBuildReplayPause(gMenuSubSlide, sub[gMenuSubSlide]);
        break;
    case MENU_WIN_ABORT:
        MenuBuildReplayAbort(gMenuSubSlide, sub[gMenuSubSlide]);
        break;
    case MENU_WIN_PRACTICE:
        MenuBuildPracticeMain(gMenuSubSlide, sub[gMenuSubSlide]);
        break;
    }
    for (i = 0; i != MENU_MAP_HEIGHT; i++) {
        for (j = 0; j != MENU_MAP_WIDTH; j++) {
            if (sub[i][j] != MENU_CELL_UNSET) {
                map[i][j] = sub[i][j];
            }
        }
    }
    switch (gMenuDialog) {
    case MENU_DLG_NONE:
        break;
    case MENU_DLG_SAVE_CONFIRM:
        DialogBuildSaveConfirm(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_SAVE_DONE:
        DialogBuildSaveDone(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_SAVE_FAILED:
        DialogBuildSaveFailed(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_NO_CARD:
        DialogBuildNoCard(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_CARD_BROKEN:
        DialogBuildCardBroken(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_CARD_FULL:
        DialogBuildCardFull(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_FORMAT_CONFIRM:
        DialogBuildFormatConfirm(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_FORMAT_DONE:
        DialogBuildFormatDone(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_FORMAT_FAILED:
        DialogBuildFormatFailed(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_PLAY_CONFIRM:
        DialogBuildPlayConfirm(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_PLAY_FAILED:
        DialogBuildReplayFailed(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_DELETE_FAILED:
        DialogBuildDeleteFailed(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_DELETE_CONFIRM:
        DialogBuildDeleteConfirm(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_DELETE_DONE:
        DialogBuildDeleteDone(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_QUIT_CONFIRM:
        DialogBuildConfirmQuit(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_LOAD_DONE:
        DialogBuildLoadDone(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_LOAD_FAILED:
        DialogBuildLoadFailed(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_LOAD_CONFIRM:
        DialogBuildConfirmLoad(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_SAVE_DATA_CONFIRM:
        DialogBuildConfirmSave(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_FILE_NOT_FOUND:
        DialogBuildFileNotFound(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_FILE_BROKEN:
        DialogBuildFileBroken(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_RENAME_CONFIRM:
        DialogBuildRenameConfirm(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_RENAME_FAILED:
        DialogBuildRenameFailed(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_RENAME_DONE:
        DialogBuildRenameDone(gMenuDialogClosed, map[0]);
        break;
    case MENU_DLG_CARD_UNFORMATTED:
        DialogBuildCardUnformatted(gMenuDialogClosed, map[0]);
        break;
    }
    /* shadow: from the first upper left corner of a frame to the row of the last lower right one */
    SetTile(&gMenuShadowTiles[gDrawBufferIndex]);
    SetSemiTrans(&gMenuShadowTiles[gDrawBufferIndex], 1);
    gMenuShadowTiles[gDrawBufferIndex].r0 = 0;
    gMenuShadowTiles[gDrawBufferIndex].g0 = 0;
    gMenuShadowTiles[gDrawBufferIndex].b0 = 0;
    found = 0;
    for (i = 0; i != MENU_MAP_HEIGHT; i++) {
        for (j = 0; j != MENU_MAP_WIDTH; j++) {
            if ((u_char)map[i][j] == MENU_CHR_FRAME_TOP_LEFT) {
                found = 1;
                break;
            }
        }
        if (found) {
            break;
        }
    }
    x = j * MENU_CELL_WIDTH + MENU_MAP_X + 3;
    y = i * MENU_CELL_HEIGHT + MENU_MAP_Y - 6;
    found = 0;
    top = i;
    for (i = MENU_MAP_HEIGHT - 1; i >= 0; i--) {
        for (j = MENU_MAP_WIDTH - 1; j >= 0; j--) {
            if ((u_char)map[i][j] == MENU_CHR_FRAME_BOTTOM_RIGHT) {
                found = 1;
                break;
            }
        }
        if (found) {
            break;
        }
    }
    if (found) {
        h = (top == MENU_MAP_HEIGHT) ? 0 : (i - top) * MENU_CELL_HEIGHT + 4;
        top = MENU_SHADOW_WIDTH;
    } else {
        h = (top == MENU_MAP_HEIGHT) ? 0 : (MENU_MAP_HEIGHT + 1 - top) * MENU_CELL_HEIGHT - 4;
        top = MENU_SHADOW_WIDTH;
    }
    gMenuShadowTiles[gDrawBufferIndex].x0 = x;
    gMenuShadowTiles[gDrawBufferIndex].y0 = y;
    gMenuShadowTiles[gDrawBufferIndex].w = top;
    gMenuShadowTiles[gDrawBufferIndex].h = h;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[MENU_OT_SHADOW], &gMenuShadowTiles[gDrawBufferIndex]);
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0, GetTPage(0, 0, 0, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[MENU_OT_SHADOW],
            &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
    for (i = 0; i != MENU_MAP_HEIGHT; i++) {
        for (j = 0; j != MENU_MAP_WIDTH; j++) {
            if (map[i][j] != MENU_CELL_EMPTY) {
                text[0] = map[i][j];
                text[1] = 0;
                MenuDrawText(j * MENU_CELL_WIDTH + MENU_MAP_X, i * MENU_CELL_HEIGHT + MENU_MAP_Y, text);
            }
        }
    }
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[MENU_OT_TEXT], &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
}

/* Draws a text with the lower edge at y; format: see TEXT_CLUT in menu.h. A character with another size code
   keeps the size of the one before it; at the start of a text it gets a sprite without width. */
void MenuDrawText(short x, short y, short *text) {
    int v, h, w;
    int c;

    v = h = w = 0;
    for (; *text != 0; text++, x += w) {
        if (gMenuSpriteCount < MENU_SPRITE_MAX) {
            switch (((u_short)*text >> 12) & 7) {
            case TEXT_10X8 >> 12:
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
            {
                SPRT *sprt;
                int u, glyphV;

                c = *text & 0xFF;
                u = w * (c % 16);
                glyphV = v + h * (c / 16);
                sprt = &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount];
                SpriteInit(sprt, x, y - h, u, glyphV, (short)gFontClut + (((u_short)*text >> 8) & 0xF), w, h);
            }
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[MENU_OT_TEXT],
                    &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount]);
            gMenuSpriteCount++;
        }
    }
}

/* Start of each frame of a menu: draws what is behind the windows and reads the pad. A direction that is held
   counts as pressed again after 30 frames, then every 5 frames. */
void MenuBeginFrame(void) {
    u_int pad;
    u_int pressed;

    gMenuSpriteCount = 0;
    gMenuDrawModeCount = 0;
    gDrawEnvs[gDisplayBufferIndex].isbg = 1;
    gMenuDrawCallback();
    pad = gPadRaw;
    pressed = pad & ~gPadHeld;
    gPadHeldCopy = pad;
    gPadPressed = pressed;
    gPadHeld = pad;
    switch (gMenuRepeatState) {
    case MENU_REPEAT_OFF:
        if (pressed & PAD_DIRECTIONS) {
            gMenuRepeatTimer = 0;
            gMenuRepeatState = MENU_REPEAT_DELAY;
        } else {
            gMenuRepeatState = MENU_REPEAT_OFF;
        }
        break;
    case MENU_REPEAT_DELAY:
        if (pad & PAD_DIRECTIONS) {
            if (gMenuRepeatTimer < MENU_REPEAT_FIRST_DELAY) {
                gMenuRepeatTimer++;
            } else {
                gMenuRepeatState = MENU_REPEAT_ON;
                gMenuRepeatTimer = 0;
            }
        } else {
            gMenuRepeatState = MENU_REPEAT_OFF;
        }
        break;
    case MENU_REPEAT_ON:
        if (pad & PAD_DIRECTIONS) {
            if (gMenuRepeatTimer < MENU_REPEAT_NEXT_DELAY) {
                gMenuRepeatTimer++;
            } else {
                gPadPressed = pressed | (pad & PAD_DIRECTIONS);
                gMenuRepeatTimer = 0;
            }
        } else {
            gMenuRepeatState = MENU_REPEAT_OFF;
            gMenuRepeatTimer = 0;
        }
        break;
    }
    gMenuBlinkTimer = (gMenuBlinkTimer + 1) & 0x3FF;
}

/* Sets up the screen for the replay menu and loads a background picture (0-4). */
void ReplayMenuInitScreen(short picture) {
    int *file; /* starts with the offsets of the pictures; the first one is not for this menu */
    DRAWENV *env0;
    DRAWENV *env1;

    FrameFlipWait();
    ScreenClear();
    SetDispMask(0);
    ScreenSetup(SCREEN_WIDTH);
    env0 = &gDrawEnvs[0];
    env1 = &gDrawEnvs[1];
    env0->r0 = 0;
    env0->g0 = 0;
    env0->b0 = 0;
    env1->r0 = 0;
    env1->g0 = 0;
    env1->b0 = 0;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    gDrawBufferIndex = 0;
    file = FileLoad(kReplayMenuPictureFile, 0);
    TimLoadPacked((char *)file + file[picture + 1], 0, MENU_PICTURE_CLUT_Y, MENU_PICTURE_X, 0);
    FileRelease(file);
    SetDispMask(1);
}

/* Background callback of the replay menu: waits for the next frame, swaps the buffers and draws the picture. */
void ReplayMenuDrawBackground(void) {
    DrawSync(0);
    FrameFlipWait();
    gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
    ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
    SpriteInit(&gMenuSprites[gDrawBufferIndex][gMenuSpriteCount], 0, 0, 0, 0,
               GetClut(0, MENU_PICTURE_CLUT_Y), 256, 256);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount]);
    gMenuSpriteCount++;
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0, GetTPage(1, 0, MENU_PICTURE_X, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
    SpriteInit(&gMenuSprites[gDrawBufferIndex][gMenuSpriteCount], 256, 0, 0, 0,
               GetClut(0, MENU_PICTURE_CLUT_Y), 64, 256);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount]);
    gMenuSpriteCount++;
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0,
                GetTPage(1, 0, MENU_PICTURE_X + 0x80, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
}

/* Writes a frame of w x h characters into a map of MENU_MAP_WIDTH columns, dst = its upper left corner. */
void MenuPutFrame(u_short *dst, short w, short h, int clut) {
    short i;
    short j;
    u_short attr;

    if ((w < 2) | (h < 2)) {
        return;
    }
    attr = TEXT_CLUT(clut);
    *dst++ = attr | MENU_CHR_FRAME_TOP_LEFT;
    for (i = 0; i != w - 2; i++) {
        *dst++ = attr | MENU_CHR_FRAME_TOP;
    }
    *dst = attr | MENU_CHR_FRAME_TOP_RIGHT;
    dst = dst - w + (MENU_MAP_WIDTH + 1);
    for (j = 0; j != h - 2; j++) {
        *dst = attr | MENU_CHR_FRAME_LEFT;
        dst += w - 1;
        *dst = attr | MENU_CHR_FRAME_RIGHT;
        dst = dst - w + (MENU_MAP_WIDTH + 1);
    }
    *dst++ = attr | MENU_CHR_FRAME_BOTTOM_LEFT;
    for (i = 0; i != w - 2; i++) {
        *dst++ = attr | MENU_CHR_FRAME_BOTTOM;
    }
    *dst = attr | MENU_CHR_FRAME_BOTTOM_RIGHT;
}

/* Copies a text into a map, without the 0 at its end. */
void MenuPutString(short *src, short *dst) {
loop:
    if (*src != 0) {
        *dst++ = *src++;
        goto loop;
    }
}

/* Start of MenuRunMode: no sub window, no message box, all cursors at the top, blank name. */
void MenuResetState(void) {
    gMenuSubWindow = MENU_WIN_NONE;
    gMenuDialog = MENU_DLG_NONE;
    gNameEntryText[0] = MENU_CHR_BLANK;
    gMenuRepeatTimer = 0;
    gMenuRepeatState = MENU_REPEAT_OFF;
    gMenuMainCursor = 0;
    gBufferListCursor = 0;
    gBufferListScroll = 0;
    gCardListCursor = 0;
    gCardListScroll = 0;
    gNameCursor = 0;
    gMenuBlinkTimer = 0;
    gNameEntryText[1] = MENU_CHR_BLANK;
    gNameEntryText[2] = MENU_CHR_BLANK;
    gNameEntryText[3] = MENU_CHR_BLANK;
    gNameEntryText[4] = MENU_CHR_BLANK;
    gNameEntryText[5] = MENU_CHR_BLANK;
    gNameEntryText[MENU_NAME_LENGTH] = MENU_CHR_BLANK;
    gNameEntryText[MENU_NAME_LENGTH + 1] = MENU_CHR_BLANK;
    gNameEntryText[MENU_NAME_TEXT_LENGTH] = 0;
}

void MenuSlideOutFileList(void) {
    MenuSlideOut(MENU_WIN_CARD_LIST, 0);
}

/* Slides out the main window of a mode before the menu ends. */
void MenuSlideOutMain(short mode) {
    switch (mode) {
    case MENU_MODE_REPLAY:
        MenuSlideOut(MENU_WIN_REPLAY, 0);
        break;
    case MENU_MODE_PAUSE_GAME:
        MenuSlideOut(MENU_WIN_PAUSE, 0);
        break;
    case MENU_MODE_PAUSE_REPLAY:
        MenuSlideOut(MENU_WIN_ABORT, 0);
        break;
    case MENU_MODE_PRACTICE:
        MenuSlideOut(MENU_WIN_PRACTICE, 0);
        break;
    }
}

/* Questions: 0 = yes, -1 = cancelled. */

short DialogConfirmSaveReplay(int unused) {
    gMenuDialog = MENU_DLG_SAVE_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    for (;;) {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
        if (gPadPressed & PAD_CANCEL) {
            DialogClose(8);
            return -1;
        }
    }
}

short DialogConfirmRename(int unused) {
    gMenuDialog = MENU_DLG_RENAME_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    for (;;) {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
        if (gPadPressed & PAD_CANCEL) {
            DialogClose(8);
            return -1;
        }
    }
}

/* Opens gMenuDialog from step gMenuDialogClosed on, one column on each side in every frame. */
void DialogOpen(void) {
    int done = 0;
    do {
        MenuBeginFrame();
        if (gMenuDialogClosed != 0) {
            gMenuDialogClosed--;
        } else {
            done = 1;
        }
        MenuDraw();
    } while (done != 1);
}

/* Closes the message box in the same way until halfWidth columns are hidden on each side. */
void DialogClose(short halfWidth) {
    int done = 0;
    do {
        MenuBeginFrame();
        if (gMenuDialogClosed != halfWidth) {
            gMenuDialogClosed++;
        } else {
            done = 1;
        }
        MenuDraw();
    } while (done != 1);
}

/* Messages: open the box, wait for a button, close it. */

void DialogShowSaveDone(void) {
    DialogShowMessage(MENU_DLG_SAVE_DONE, 6);
}

void DialogShowLoadDone(void) {
    DialogShowMessage(MENU_DLG_LOAD_DONE, 6);
}

void DialogShowSaveFailed(void) {
    DialogShowMessage(MENU_DLG_SAVE_FAILED, 7);
}

void DialogShowLoadFailed(void) {
    DialogShowMessage(MENU_DLG_LOAD_FAILED, 7);
}

void DialogShowFileNotFound(void) {
    DialogShowMessage(MENU_DLG_FILE_NOT_FOUND, 8);
}

void DialogShowFileBroken(void) {
    DialogShowMessage(MENU_DLG_FILE_BROKEN, 8);
}
