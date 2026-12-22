/* English texts of the menus: conversion of ASCII, the character grid of the name entry, and the message boxes, which
   replace the DialogBuild* functions of src/menu. The texts of the windows are in en/include/game/menu.h. */
#define ENGLISH_MENU_TEXTS
#include "common.h"
#include "game/menu.h"
#include "game/save.h"

/* signs that en/art/glyphs.txt adds to the font */
#define CHR_BUTTON_A 0xD6
#define CHR_BUTTON_X 0xD7
#define CHR_MIDDLE_DOT 0x45 /* one of the original font */

/* Code in the font. Capitals, digits and most signs stand there in the order of ASCII. */
#define FONT(c) ((c) - 0x20)
#define FONT_COUNT 0x40 /* so many of them */

/* The original grid has 8 rows with the kana. Names with kana from another version still show, the font has them. */
u_char kEnglishNameGrid[NAME_GRID_ROWS][NAME_GRID_COLUMNS] = {
    {FONT('0'), FONT('1'), FONT('2'), FONT('3'), FONT('4'), FONT('5'), FONT('6'), FONT('7'), FONT('8'), FONT('9'),
     TEXT_BLANK, MENU_CHR_LEFT, MENU_CHR_RIGHT, MENU_CHR_END},
    {FONT('A'), FONT('B'), FONT('C'), FONT('D'), FONT('E'), FONT('F'), FONT('G'), FONT('H'), FONT('I'), FONT('J'),
     FONT('K'), FONT('L'), FONT('M'), FONT('N')},
    {FONT('O'), FONT('P'), FONT('Q'), FONT('R'), FONT('S'), FONT('T'), FONT('U'), FONT('V'), FONT('W'), FONT('X'),
     FONT('Y'), FONT('Z'), FONT('!'), FONT('?')},
    {TEXT_DASH, FONT('.'), FONT(','), FONT('\''), FONT('"'), FONT(':'), FONT('/'), FONT('&'), FONT('+'), FONT('*'),
     FONT('#'), FONT('('), FONT(')'), TEXT_BLANK},
};

static int FontCode(char c) {
    switch (c) {
    case ' ':
        return TEXT_BLANK;
    case '-':
        return TEXT_DASH;
    case '~':
        return CHR_MIDDLE_DOT;
    case '{':
        return CHR_BUTTON_A;
    case '}':
        return CHR_BUTTON_X;
    }
    return FONT(c) & (FONT_COUNT - 1);
}

short *MenuText(const char *text, int clut) {
    static short sText[MENU_MAP_WIDTH + 1];
    int i;

    for (i = 0; i < MENU_MAP_WIDTH && text[i] != 0; i++) {
        sText[i] = FontCode(text[i]) | TEXT_CLUT(clut);
    }
    sText[i] = 0;
    return sText;
}

/* ---- Message boxes ---- */

#define BOX_ROWS 4

typedef struct {
    signed char top;       /* first row and rows with the frame */
    signed char height;
    signed char left;      /* first column, half of the columns */
    signed char halfWidth;
    signed char clut;      /* of the frame */
    signed char oldHalfWidth; /* of the Japanese box: from there on the callers count the opening and closing */
    const char *rows[BOX_ROWS]; /* they start in the first column inside the frame */
} MenuBox;

/* The buttons stand in the same columns in each question. */
#define ANSWERS " } YES  { NO"

static const MenuBox kBoxSaveConfirm = {1, 6, 0, 8, MENU_CLUT_BOX, 8, {"", " SAVE REPLAY", " TO THE VMU?", ANSWERS}};
static const MenuBox kBoxPlayConfirm = {2, 5, 0, 8, MENU_CLUT_BOX, 8, {"", " PLAY REPLAY?", ANSWERS}};
static const MenuBox kBoxRenameConfirm = {1, 6, 0, 8, MENU_CLUT_BOX, 8, {"", " RENAME TO", "", ANSWERS}};
static const MenuBox kBoxDeleteConfirm = {1, 6, 0, 8, MENU_CLUT_ALERT, 8,
                                          {"", " DELETE FILE?", " START  YES", " {      NO"}};
static const MenuBox kBoxFormatConfirm = {1, 6, 0, 8, MENU_CLUT_ALERT, 8,
                                          {" VMU IS NOT", " FORMATTED.", " FORMAT IT?", ANSWERS}};
static const MenuBox kBoxConfirmQuit = {2, 4, 0, 8, MENU_CLUT_BOX, 8, {" REALLY QUIT?", ANSWERS}};
static const MenuBox kBoxConfirmLoad = {3, 4, 0, 8, MENU_CLUT_BOX, 8, {" LOAD DATA?", ANSWERS}};
static const MenuBox kBoxConfirmSave = {3, 4, 0, 8, MENU_CLUT_BOX, 8, {" SAVE DATA?", ANSWERS}};

static const MenuBox kBoxLoadDone = {3, 3, 2, 6, MENU_CLUT_BOX, 6, {" LOADED."}};
static const MenuBox kBoxLoadFailed = {3, 4, 1, 7, MENU_CLUT_BOX, 7, {" COULD NOT", " LOAD."}};
static const MenuBox kBoxFileNotFound = {3, 4, 1, 7, MENU_CLUT_BOX, 8, {" THERE IS NO", " SAVE DATA."}};
static const MenuBox kBoxFileBroken = {3, 4, 1, 7, MENU_CLUT_BOX, 8, {" THE DATA IS", " DAMAGED."}};
static const MenuBox kBoxSaveDone = {3, 3, 2, 6, MENU_CLUT_BOX, 6, {" SAVED."}};
static const MenuBox kBoxSaveFailed = {2, 4, 1, 7, MENU_CLUT_BOX, 7, {" COULD NOT", " SAVE."}};
static const MenuBox kBoxNoCard = {3, 4, 1, 7, MENU_CLUT_BOX, 7, {" NO VMU IS", " INSERTED."}};
static const MenuBox kBoxCardBroken = {2, 4, 1, 7, MENU_CLUT_BOX, 7, {" THE VMU IS", " DAMAGED."}};
static const MenuBox kBoxCardFull = {3, 4, 0, 8, MENU_CLUT_BOX, 8, {" NOT ENOUGH", " FREE BLOCKS."}};
static const MenuBox kBoxFormatDone = {3, 3, 1, 7, MENU_CLUT_BOX, 7, {" FORMATTED."}};
static const MenuBox kBoxFormatFailed = {2, 4, 0, 8, MENU_CLUT_BOX, 8, {" COULD NOT", " FORMAT VMU."}};
static const MenuBox kBoxCardUnformatted = {3, 4, 0, 8, MENU_CLUT_BOX, 8, {" VMU IS NOT", " FORMATTED."}};
static const MenuBox kBoxDeleteFailed = {2, 4, 2, 6, MENU_CLUT_ALERT, 6, {" COULD NOT", " DELETE."}};
static const MenuBox kBoxDeleteDone = {3, 3, 2, 6, MENU_CLUT_BOX, 4, {" DELETED."}};
static const MenuBox kBoxRenameFailed = {2, 4, 2, 6, MENU_CLUT_ALERT, 6, {" COULD NOT", " RENAME."}};
static const MenuBox kBoxRenameDone = {3, 3, 2, 6, MENU_CLUT_BOX, 6, {" RENAMED."}};
static const MenuBox kBoxReplayFailed = {2, 4, 2, 6, MENU_CLUT_ALERT, 6, {" PLAYBACK", " FAILED."}};

static void PutBoxTexts(short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH], const MenuBox *box) {
    const char *text;
    short *cells;
    int clut;
    int i, j;

    for (i = 0; i < MENU_MAP_HEIGHT; i++) {
        for (j = 0; j < MENU_MAP_WIDTH; j++) {
            map[i][j] = MENU_CELL_UNSET;
        }
    }
    for (i = 0; i < box->height - 2; i++) {
        text = box->rows[i];
        cells = &map[box->top + 1 + i][box->left + 1];
        for (j = 0; j < box->halfWidth * 2 - 2; j++) {
            /* the buttons have the color of the frame of most boxes, as in the original */
            clut = *text == '{' || *text == '}' ? MENU_CLUT_BOX : MENU_CLUT_TEXT;
            cells[j] = (*text != 0 ? FontCode(*text++) : TEXT_BLANK) | TEXT_CLUT(clut);
        }
    }
}

/* Puts frame and arrow around the visible part of the box and copies it to dst. closed: columns hidden on both sides,
   counted for the Japanese box. */
static void CopyBox(short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH], const MenuBox *box, int closed, u_short *dst) {
    int first, end;
    int i, j;

    if (closed >= box->oldHalfWidth || closed >= box->halfWidth) {
        return;
    }
    first = box->left + closed;
    end = box->left + box->halfWidth * 2 - closed;
    MenuPutFrame((u_short *)&map[box->top][first], end - first, box->height, box->clut);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[box->top + box->height - 1][box->left + box->halfWidth * 2 - 2] =
            MENU_CHR_ARROW_DOWN | TEXT_CLUT(box->clut);
    }
    for (i = box->top; i < box->top + box->height; i++) {
        for (j = first; j < end; j++) {
            dst[i * MENU_MAP_WIDTH + j] = map[i][j];
        }
    }
}

static void PutName(short *cells, const u_char *name) {
    int i;

    for (i = 0; i < CARD_NAME_LENGTH && name[i] != 0; i++) {
        cells[i] = name[i] | TEXT_CLUT(MENU_CLUT_TEXT);
    }
}

#define SIMPLE_BOX(name, box) \
    void name(short closed, u_short *dst) { \
        short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH]; \
\
        PutBoxTexts(map, &box); \
        CopyBox(map, &box, closed, dst); \
    }

SIMPLE_BOX(DialogBuildSaveDone, kBoxSaveDone)
SIMPLE_BOX(DialogBuildSaveFailed, kBoxSaveFailed)
SIMPLE_BOX(DialogBuildNoCard, kBoxNoCard)
SIMPLE_BOX(DialogBuildCardBroken, kBoxCardBroken)
SIMPLE_BOX(DialogBuildCardFull, kBoxCardFull)
SIMPLE_BOX(DialogBuildFormatConfirm, kBoxFormatConfirm)
SIMPLE_BOX(DialogBuildFormatDone, kBoxFormatDone)
SIMPLE_BOX(DialogBuildFormatFailed, kBoxFormatFailed)
SIMPLE_BOX(DialogBuildReplayFailed, kBoxReplayFailed)
SIMPLE_BOX(DialogBuildDeleteFailed, kBoxDeleteFailed)
SIMPLE_BOX(DialogBuildDeleteDone, kBoxDeleteDone)
SIMPLE_BOX(DialogBuildConfirmQuit, kBoxConfirmQuit)
SIMPLE_BOX(DialogBuildLoadDone, kBoxLoadDone)
SIMPLE_BOX(DialogBuildLoadFailed, kBoxLoadFailed)
SIMPLE_BOX(DialogBuildConfirmLoad, kBoxConfirmLoad)
SIMPLE_BOX(DialogBuildConfirmSave, kBoxConfirmSave)
SIMPLE_BOX(DialogBuildFileNotFound, kBoxFileNotFound)
SIMPLE_BOX(DialogBuildFileBroken, kBoxFileBroken)
SIMPLE_BOX(DialogBuildRenameFailed, kBoxRenameFailed)
SIMPLE_BOX(DialogBuildRenameDone, kBoxRenameDone)
SIMPLE_BOX(DialogBuildCardUnformatted, kBoxCardUnformatted)

/* name, size and area icon of the replay stand over the question */
void DialogBuildSaveConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    int blocks = gNameEntryBlocks;

    PutBoxTexts(map, &kBoxSaveConfirm);
    PutName(&map[2][2], gNameEntryText);
    map[2][13] = (blocks % 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX);
    if (blocks >= 10) {
        map[2][12] = (blocks / 10 % 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX);
    }
    if (blocks >= 100) {
        map[2][11] = (blocks / 100 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_PUT_AREA_ICON(map[2][14], gNameEntryArea, gNameEntryResult);
    CopyBox(map, &kBoxSaveConfirm, closed, dst);
}

void DialogBuildPlayConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    CardFileEntry *file = CardGetFileEntry(gMenuCardFile);

    PutBoxTexts(map, &kBoxPlayConfirm);
    if (file != 0) {
        PutName(&map[3][2], file->name);
        MENU_PUT_FILE_INFO(map[3], 12, file);
    }
    CopyBox(map, &kBoxPlayConfirm, closed, dst);
}

void DialogBuildDeleteConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    CardFileEntry *file = CardGetFileEntry(gMenuCardFile);
    int i;

    PutBoxTexts(map, &kBoxDeleteConfirm);
    if (file != 0) {
        PutName(&map[2][2], file->name);
        MENU_PUT_FILE_INFO(map[2], 12, file);
    }
    for (i = 0; i < 5; i++) { /* the word START is a button too */
        map[4][i + 2] = (map[4][i + 2] & 0xFF) | TEXT_CLUT(MENU_CLUT_BOX);
    }
    CopyBox(map, &kBoxDeleteConfirm, closed, dst);
}

/* the old name over "RENAME TO", under it the new one with a question mark */
void DialogBuildRenameConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    int end = 0;
    int i;

    PutBoxTexts(map, &kBoxRenameConfirm);
    PutName(&map[2][2], gNameEntryOldText);
    PutName(&map[4][2], gNameEntryText);
    for (i = 0; i < CARD_NAME_LENGTH && gNameEntryText[i] != 0; i++) {
        if (gNameEntryText[i] != TEXT_BLANK) {
            end = i + 1;
        }
    }
    map[4][end + 2] = FONT('?') | TEXT_CLUT(MENU_CLUT_TEXT);
    CopyBox(map, &kBoxRenameConfirm, closed, dst);
}
