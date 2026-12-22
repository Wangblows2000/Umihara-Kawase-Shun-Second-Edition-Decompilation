#include "common.h"
short gDrawBufferIndex;
extern char kReplayMenuPictureFile[];
unsigned int gPadPressed;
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
extern unsigned char gNameEntryText[];
extern short gDisplayBufferIndex;
unsigned int gPadRaw;
unsigned int gPadHeld;
unsigned int gPadHeldCopy;
short gMenuDrawModeCount;
short gMenuSpriteCount;
void (*gMenuDrawCallback)(void);
short gFontClut;

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */

SPRT **gMenuSprites;

extern unsigned char kTextReplayFailed[2][10];
extern unsigned char kTextConfirmQuit[2][14];
extern unsigned char kTextConfirmLoad[2][14];
extern unsigned char kTextConfirmSave[2][14];
void MenuPutFrame(unsigned short *dst, short w, short h, int pal);
void SpriteInit(SPRT *p, short x, short y, unsigned char u, unsigned char v,
                   short clut, short w, short h);

void MenuDraw(void);
void MenuBeginFrame(void);
void DialogOpen(void);
void DialogClose(short);
void SoundPlaySe(short id);
void MenuSlideOut(int, int);

void DialogBuildReplayFailed(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 3][j + 3] = kTextReplayFailed[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[2][n + 2], (6 - n) * 2, 4, 2);
    if (gMenuBlinkTimer & 8) {
        buf[5][12] = 0x2C9;
    }
    dst += n + 34;
    for (i = 2; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void DialogBuildConfirmQuit(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = kTextConfirmQuit[i][j] | 0x100;
        }
    }
    buf[4][4] = 0x5D5;
    MenuPutFrame(&buf[2][n], (8 - n) * 2, 4, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 32;
    for (i = 2; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void DialogBuildConfirmLoad(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = kTextConfirmLoad[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    MenuPutFrame(&buf[3][n], (8 - n) * 2, 4, 5);
    if (gMenuBlinkTimer & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void DialogBuildConfirmSave(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = kTextConfirmSave[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    MenuPutFrame(&buf[3][n], (8 - n) * 2, 4, 5);
    if (gMenuBlinkTimer & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DrMode12;
DrMode12 **gMenuDrawModes;
unsigned short GetClut();
unsigned short GetTPage();
void SetDrawMode();
void SetTile();
void SetSemiTrans();

typedef struct {
    /* 0x00 */ unsigned int tag;
    /* 0x04 */ unsigned char r0, g0, b0, code;
    /* 0x08 */ short x0, y0;
    /* 0x0C */ short w, h;
} TILE16;
extern TILE16 gMenuShadowTiles[];
short gMenuMainWindow;
short gMenuMainSlide;
short gMenuSubSlide;
short gFontTPage;

void MenuBuildReplayMain(short n, short *dst);
void MenuBuildCardList(short n, short *dst);
void MenuBuildBufferList(short n, short *dst);
void MenuBuildNameEntry(short n, short *dst);
void MenuBuildReplayPause(short n, short *dst);
void MenuBuildReplayAbort(short n, short *dst);
void MenuBuildPracticeMain(short n, short *dst);
void DialogBuildSaveConfirm(short n, short *dst);
void DialogBuildSaveDone(short n, short *dst);
void DialogBuildSaveFailed(short n, short *dst);
void DialogBuildNoCard(short n, short *dst);
void DialogBuildCardBroken(short n, short *dst);
void DialogBuildCardFull(short n, short *dst);
void DialogBuildFormatConfirm(short n, short *dst);
void DialogBuildFormatDone(short n, short *dst);
void DialogBuildFormatFailed(short n, short *dst);
void DialogBuildPlayConfirm(short n, short *dst);
void DialogBuildDeleteFailed(short n, short *dst);
void DialogBuildDeleteConfirm(short n, short *dst);
void DialogBuildDeleteDone(short n, short *dst);
void DialogBuildLoadDone(short n, short *dst);
void DialogBuildLoadFailed(short n, short *dst);
void DialogBuildFileNotFound(short n, short *dst);
void DialogBuildFileBroken(short n, short *dst);
void DialogBuildRenameConfirm(short n, short *dst);
void DialogBuildRenameFailed(short n, short *dst);
void DialogBuildRenameDone(short n, short *dst);
void DialogBuildCardUnformatted(short n, short *dst);
void MenuDrawText(short x, short y, short *str);

void MenuDraw(void) {
    short a[8][16];
    short b[8][16];
    short s[2];
    short i, j;
    short found;
    short top;
    short x, y, h;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            a[i][j] = 0;
            b[i][j] = -1;
        }
    }
    switch (gMenuMainWindow) {
    case 0:
        MenuBuildReplayMain(gMenuMainSlide, a[gMenuMainSlide]);
        break;
    case 1:
        MenuBuildCardList(gMenuMainSlide, a[gMenuMainSlide]);
        break;
    case 2:
        MenuBuildBufferList(gMenuMainSlide, a[gMenuMainSlide]);
        break;
    case 3:
        MenuBuildNameEntry(gMenuMainSlide, a[gMenuMainSlide]);
        break;
    case 4:
        MenuBuildReplayPause(gMenuMainSlide, b[gMenuMainSlide]);
        break;
    case 5:
        MenuBuildReplayAbort(gMenuMainSlide, b[gMenuMainSlide]);
        break;
    case 6:
        MenuBuildPracticeMain(gMenuMainSlide, b[gMenuMainSlide]);
        break;
    }
    switch ((short)(gMenuSubWindow + 1)) {
    case 0:
        break;
    case 1:
        MenuBuildReplayMain(gMenuSubSlide, b[gMenuSubSlide]);
        break;
    case 2:
        MenuBuildCardList(gMenuSubSlide, b[gMenuSubSlide]);
        break;
    case 3:
        MenuBuildBufferList(gMenuSubSlide, b[gMenuSubSlide]);
        break;
    case 4:
        MenuBuildNameEntry(gMenuSubSlide, b[gMenuSubSlide]);
        break;
    case 5:
        MenuBuildReplayPause(gMenuSubSlide, b[gMenuSubSlide]);
        break;
    case 6:
        MenuBuildReplayAbort(gMenuSubSlide, b[gMenuSubSlide]);
        break;
    case 7:
        MenuBuildPracticeMain(gMenuSubSlide, b[gMenuSubSlide]);
        break;
    }
    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            if (b[i][j] != -1) {
                a[i][j] = b[i][j];
            }
        }
    }
    switch ((short)(gMenuDialog + 1)) {
    case 0:
        break;
    case 1:
        DialogBuildSaveConfirm(gMenuDialogClosed, a[0]);
        break;
    case 2:
        DialogBuildSaveDone(gMenuDialogClosed, a[0]);
        break;
    case 3:
        DialogBuildSaveFailed(gMenuDialogClosed, a[0]);
        break;
    case 4:
        DialogBuildNoCard(gMenuDialogClosed, a[0]);
        break;
    case 5:
        DialogBuildCardBroken(gMenuDialogClosed, a[0]);
        break;
    case 6:
        DialogBuildCardFull(gMenuDialogClosed, a[0]);
        break;
    case 7:
        DialogBuildFormatConfirm(gMenuDialogClosed, a[0]);
        break;
    case 8:
        DialogBuildFormatDone(gMenuDialogClosed, a[0]);
        break;
    case 9:
        DialogBuildFormatFailed(gMenuDialogClosed, a[0]);
        break;
    case 10:
        DialogBuildPlayConfirm(gMenuDialogClosed, a[0]);
        break;
    case 11:
        DialogBuildReplayFailed(gMenuDialogClosed, a[0]);
        break;
    case 12:
        DialogBuildDeleteFailed(gMenuDialogClosed, a[0]);
        break;
    case 13:
        DialogBuildDeleteConfirm(gMenuDialogClosed, a[0]);
        break;
    case 14:
        DialogBuildDeleteDone(gMenuDialogClosed, a[0]);
        break;
    case 15:
        DialogBuildConfirmQuit(gMenuDialogClosed, a[0]);
        break;
    case 16:
        DialogBuildLoadDone(gMenuDialogClosed, a[0]);
        break;
    case 17:
        DialogBuildLoadFailed(gMenuDialogClosed, a[0]);
        break;
    case 18:
        DialogBuildConfirmLoad(gMenuDialogClosed, a[0]);
        break;
    case 19:
        DialogBuildConfirmSave(gMenuDialogClosed, a[0]);
        break;
    case 20:
        DialogBuildFileNotFound(gMenuDialogClosed, a[0]);
        break;
    case 21:
        DialogBuildFileBroken(gMenuDialogClosed, a[0]);
        break;
    case 22:
        DialogBuildRenameConfirm(gMenuDialogClosed, a[0]);
        break;
    case 23:
        DialogBuildRenameFailed(gMenuDialogClosed, a[0]);
        break;
    case 24:
        DialogBuildRenameDone(gMenuDialogClosed, a[0]);
        break;
    case 25:
        DialogBuildCardUnformatted(gMenuDialogClosed, a[0]);
        break;
    }
    SetTile(&gMenuShadowTiles[gDrawBufferIndex]);
    SetSemiTrans(&gMenuShadowTiles[gDrawBufferIndex], 1);
    gMenuShadowTiles[gDrawBufferIndex].r0 = 0;
    gMenuShadowTiles[gDrawBufferIndex].g0 = 0;
    gMenuShadowTiles[gDrawBufferIndex].b0 = 0;
    found = 0;
    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            if ((unsigned char)a[i][j] == 0xC0) {
                found = 1;
                break;
            }
        }
        if (found) {
            break;
        }
    }
    x = j * 10 + 0x5B;
    y = i * 8 + 0x52;
    found = 0;
    top = i;
    for (i = 7; i >= 0; i--) {
        for (j = 15; j >= 0; j--) {
            if ((unsigned char)a[i][j] == 0xC5) {
                found = 1;
                break;
            }
        }
        if (found) {
            break;
        }
    }
    if (found) {
        h = (top == 8) ? 0 : (i - top) * 8 + 4; top = 0x9A;
    } else {
        h = (top == 8) ? 0 : (9 - top) * 8 - 4; top = 0x9A;
    }
    gMenuShadowTiles[gDrawBufferIndex].x0 = x;
    gMenuShadowTiles[gDrawBufferIndex].y0 = y;
    gMenuShadowTiles[gDrawBufferIndex].w = top;
    gMenuShadowTiles[gDrawBufferIndex].h = h;
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[78], &gMenuShadowTiles[gDrawBufferIndex]);
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0, GetTPage(0, 0, 0, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[78], &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            if (a[i][j] != 0) {
                s[0] = a[i][j];
                s[1] = 0;
                MenuDrawText(j * 10 + 0x58, i * 8 + 0x58, s);
            }
        }
    }
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
}

void MenuDrawText(short x, short y, short *str) {
    int v, h, w;
    int c;
    v = h = w = 0;

    for (; *str != 0; str++, x += w) {
        if (gMenuSpriteCount < 0xB2) {
            switch (((unsigned short)*str >> 12) & 7) {
            case 0:
                w = 10;
                h = 8;
                v = 0;
                break;
            case 1:
                w = 12;
                h = 16;
                v = 0x80;
                break;
            case 2:
                w = 16;
                h = 16;
                v = 0xD0;
                break;
            }
            {
                SPRT *p;
                int u, vv;
                c = *str & 0xFF;
                u = w * (c % 16);
                vv = v + h * (c / 16);
                p = &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount];
                SpriteInit(p, x, y - h, u, vv,
                              gFontClut + (((unsigned short)*str >> 8) & 0xF), w, h);
            }
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[79], &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount]);
            gMenuSpriteCount++;
        }
    }
}

void MenuBeginFrame(void) {
    unsigned int pad;
    unsigned int trig;

    gMenuSpriteCount = 0;
    gMenuDrawModeCount = 0;
    gDrawEnvs[gDisplayBufferIndex].isbg = 1;
    gMenuDrawCallback();
    pad = gPadRaw;
    trig = pad & ~gPadHeld;
    gPadHeldCopy = pad;
    gPadPressed = trig;
    gPadHeld = pad;
    switch (gMenuRepeatState) {
    case 0:
        if (trig & 0xF000) {
            gMenuRepeatTimer = 0;
            gMenuRepeatState = 1;
        } else {
            gMenuRepeatState = 0;
        }
        break;
    case 1:
        if (pad & 0xF000) {
            if (gMenuRepeatTimer < 0x18) {
                gMenuRepeatTimer++;
            } else {
                gMenuRepeatState = 2;
                gMenuRepeatTimer = 0;
            }
        } else {
            gMenuRepeatState = 0;
        }
        break;
    case 2:
        if (pad & 0xF000) {
            if (gMenuRepeatTimer < 4) {
                gMenuRepeatTimer++;
            } else {
                gPadPressed = trig | (pad & 0xF000);
                gMenuRepeatTimer = 0;
            }
        } else {
            gMenuRepeatState = 0;
            gMenuRepeatTimer = 0;
        }
        break;
    }
    gMenuBlinkTimer = (gMenuBlinkTimer + 1) & 0x3FF;
}

void ReplayMenuInitScreen(short arg0) {
    int *p;
    DRAWENV *draw;
    DRAWENV *draw2;

    FrameFlipWait();
    ScreenClear();
    SetDispMask(0);
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    draw = &gDrawEnvs[0];
    SetDefDrawEnv(draw, 0, 8, 0x140, 0xE0);
    draw2 = &gDrawEnvs[1];
    SetDefDrawEnv(draw2, 0, 0xF8, 0x140, 0xE0);
    draw->r0 = 0;
    draw->g0 = 0;
    draw->b0 = 0;
    draw2->r0 = 0;
    draw2->g0 = 0;
    draw2->b0 = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    gDrawBufferIndex = 0;
    p = (int *)FileLoad(kReplayMenuPictureFile, 0);
    TimLoadPacked((char *)p + p[arg0 + 1], 0, 0x1FF, 0x200, 0);
    FileRelease(p);
    SetDispMask(1);
}

void ReplayMenuDrawBackground(void) {
    DrawSync(0);
    FrameFlipWait();
    gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
    SpriteInit(&gMenuSprites[gDrawBufferIndex][gMenuSpriteCount], 0, 0, 0, 0, GetClut(0, 0x1FF), 0x100, 0x100);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount]);
    gMenuSpriteCount++;
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0, GetTPage(1, 0, 0x200, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
    SpriteInit(&gMenuSprites[gDrawBufferIndex][gMenuSpriteCount], 0x100, 0, 0, 0, GetClut(0, 0x1FF), 0x40, 0x100);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuSprites[gDrawBufferIndex][gMenuSpriteCount]);
    gMenuSpriteCount++;
    SetDrawMode(&gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount], 0, 0, GetTPage(1, 0, 0x280, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0], &gMenuDrawModes[gDrawBufferIndex][gMenuDrawModeCount]);
    gMenuDrawModeCount++;
}

void MenuPutFrame(unsigned short *dst, short w, short h, int pal) {
    short i;
    short j;
    unsigned short attr;

    if ((w < 2) | (h < 2)) {
        return;
    }
    attr = pal << 8;
    *dst++ = attr | 0xC0;
    for (i = 0; i != w - 2; i++) {
        *dst++ = attr | 0xC1;
    }
    *dst = attr | 0xC2;
    dst = dst - w + 17;
    for (j = 0; j != h - 2; j++) {
        *dst = attr | 0xC6;
        dst += w - 1;
        *dst = attr | 0xC7;
        dst = dst - w + 17;
    }
    *dst++ = attr | 0xC3;
    for (i = 0; i != w - 2; i++) {
        *dst++ = attr | 0xC4;
    }
    *dst = attr | 0xC5;
}

void MenuPutString(short *src, short *dst) {
loop:
    if (*src != 0) {
        *dst++ = *src++;
        goto loop;
    }
}

void MenuResetState(void) {
    gMenuSubWindow = -1;
    gMenuDialog = -1;
    gNameEntryText[0] = 0x40;
    gMenuRepeatTimer = 0;
    gMenuRepeatState = 0;
    gMenuMainCursor = 0;
    gBufferListCursor = 0;
    gBufferListScroll = 0;
    gCardListCursor = 0;
    gCardListScroll = 0;
    gNameCursor = 0;
    gMenuBlinkTimer = 0;
    gNameEntryText[1] = 0x40;
    gNameEntryText[2] = 0x40;
    gNameEntryText[3] = 0x40;
    gNameEntryText[4] = 0x40;
    gNameEntryText[5] = 0x40;
    gNameEntryText[6] = 0x40;
    gNameEntryText[7] = 0x40;
    gNameEntryText[8] = 0;
}

void MenuSlideOutFileList(void) {
    MenuSlideOut(1, 0);
}

void MenuSlideOutMain(short arg0) {
    switch (arg0) {
    case 0:
        MenuSlideOut(0, 0);
        break;
    case 1:
        MenuSlideOut(4, 0);
        break;
    case 2:
        MenuSlideOut(5, 0);
        break;
    case 3:
        MenuSlideOut(6, 0);
        break;
    }
}

/* a0 is not used; the only caller (MenuRunMode) passes 0 and sign-extends
 * the result to short. */
short DialogConfirmSaveReplay(int a0) {
    gMenuDialog = 0;
    gMenuDialogClosed = 8;
    DialogOpen();
    for (;;) {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
        if (gPadPressed & 0x40) {
            DialogClose(8);
            return -1;
        }
    }
}

/* a0 is not used; the only caller (MenuRunMode) passes 0, as for
 * DialogConfirmSaveReplay. */
short DialogConfirmRename(int a0) {
    gMenuDialog = 0x15;
    gMenuDialogClosed = 8;
    DialogOpen();
    for (;;) {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
        if (gPadPressed & 0x40) {
            DialogClose(8);
            return -1;
        }
    }
}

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

void DialogClose(short arg0) {
    int done = 0;
    do {
        MenuBeginFrame();
        if (gMenuDialogClosed != arg0) {
            gMenuDialogClosed++;
        } else {
            done = 1;
        }
        MenuDraw();
    } while (done != 1);
}

void DialogShowSaveDone(void) {
    gMenuDialog = 1;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}

void DialogShowLoadDone(void) {
    gMenuDialog = 0xF;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}

void DialogShowSaveFailed(void) {
    gMenuDialog = 2;
    gMenuDialogClosed = 7;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(7);
}

void DialogShowLoadFailed(void) {
    gMenuDialog = 0x10;
    gMenuDialogClosed = 7;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(7);
}

void DialogShowFileNotFound(void) {
    gMenuDialog = 0x13;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(8);
}

void DialogShowFileBroken(void) {
    gMenuDialog = 0x14;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(8);
}
