/* Name entry window and message boxes of the menus as character maps, and the memory card
   operations that show messages. */
#include "common.h"
#include "game/menu.h"
#include "game/replay.h"
#include "game/save.h"

/* Defined here: reached through $gp */
short gNameEntryArea;
short gNameEntryResult;
short gNameEntryBlocks;
u_char kDialogDeleteDone[1][6];
short gMenuBlinkTimer;
short gNameEntryClosed;
short gNameCursor;
short gNameGridColumn;
short gNameGridRow;
short gNameGridScroll;
short gMenuCardFile;
short gCardListShowBlocks;

/* Window for the name of a replay: name, size, area icon and the visible part of the character grid. */
void MenuBuildNameEntry(short hiddenRows, u_short *dst) {
    short name[12];
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;
    short blocks;
    short rest;

    MENU_MAP_FILL(map, i, j, MENU_CELL_EMPTY);
    MenuPutFrame(&map[0][0], MENU_MAP_WIDTH, MENU_MAP_HEIGHT, MENU_CLUT_TEXT);
    MenuPutString(kTextNameTitle, &map[0][1]);
    for (i = 0; i != MENU_NAME_TEXT_LENGTH + 1; i++) {
        if (gNameEntryText[i] != 0) {
            name[i] = gNameEntryText[i] | TEXT_CLUT(MENU_CLUT_TEXT);
        } else {
            name[i] = 0;
        }
    }
    if (gNameEntryClosed == 0) {
        if ((gNameGridColumn == NAME_GRID_END) & (gNameGridRow == 0) & (gNameGridScroll == 0)) {
            if (gMenuBlinkTimer & MENU_BLINK_ON) {
                MenuPutString(name, &map[1][2]);
            }
        } else {
            MenuPutString(name, &map[1][2]);
            if (gMenuBlinkTimer & MENU_BLINK_ON) {
                map[1][gNameCursor + 2] = MENU_CHR_BOX | TEXT_CLUT(MENU_CLUT_BOX);
            }
        }
    } else {
        MenuPutString(name, &map[1][2]);
    }
    blocks = gNameEntryBlocks;
    rest = blocks % 100;
    map[1][13] = rest % 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    if (blocks >= 10) {
        map[1][12] = rest / 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    }
    if (blocks >= 100) {
        map[1][11] = blocks / 100 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    }
    MENU_PUT_AREA_ICON(map[1][14], gNameEntryArea, gNameEntryResult);
    for (i = 0; i != NAME_GRID_VISIBLE_ROWS; i++) {
        for (j = 0; j != NAME_GRID_COLUMNS; j++) {
            map[i + 2][j + 1] = kNameGridChars[i + gNameGridScroll][j] + TEXT_CLUT(MENU_CLUT_TEXT);
        }
    }
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[gNameGridRow + 2][gNameGridColumn + 1] = MENU_CHR_BOX | TEXT_CLUT(MENU_CLUT_BOX);
    }
    if (gNameGridScroll > 0) {
        map[1][1] = MENU_CHR_ARROW_UP | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    if (gNameGridScroll + NAME_GRID_VISIBLE_ROWS < NAME_GRID_ROWS) {
        map[7][1] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows);
}

/* Message boxes. Each function puts its text, the frame and a blinking arrow into a map and copies the box
   to dst. closed: columns hidden on both sides, the frame is drawn around the visible part. */

/* "Save <name> to the memory card": name, size and area icon of the replay stand over the question. */
void DialogBuildSaveConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;
    short blocks;
    short rest;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 2, 1, kDialogSaveConfirm, 4, 14);
    for (i = 0; i != CARD_NAME_LENGTH; i++) {
        if (gNameEntryText[i] == 0) {
            break;
        }
        map[2][i + 2] = gNameEntryText[i] | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    blocks = gNameEntryBlocks;
    rest = blocks % 100;
    map[5][4] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    map[2][13] = rest % 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    if (blocks >= 10) {
        map[2][12] = rest / 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    }
    if (blocks >= 100) {
        map[2][11] = blocks / 100 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    }
    MENU_PUT_AREA_ICON(map[2][14], gNameEntryArea, gNameEntryResult);
    MenuPutFrame(&map[1][closed], (8 - closed) * 2, 6, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 1, 6, 0, 8);
}

/* "Change <old name> to <new name>". The loop over the text reads two columns too many (the start of the next
   row or the bytes behind the table); they fall on the columns of the frame, so they are never visible. */
void DialogBuildRenameConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    for (i = 0; i < MENU_MAP_HEIGHT * MENU_MAP_WIDTH; i++) {
        ((short *)map)[i] = MENU_CELL_UNSET;
    }
#ifdef DREAMCAST /* a modern compiler may do anything when it sees the index leave the row */
#define RENAME_CONFIRM_COLUMNS 14
#else
#define RENAME_CONFIRM_COLUMNS 16
#endif
    for (i = 0; i < 4; i++) {
        for (j = 0; j < RENAME_CONFIRM_COLUMNS; j++) {
            map[i + 2][j + 1] = kDialogRenameConfirm[i][j] | TEXT_CLUT(MENU_CLUT_TEXT);
        }
    }
    map[5][4] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        if (gNameEntryOldText[i] == 0) {
            break;
        }
        map[2][i + 2] = gNameEntryOldText[i] | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    for (i = 0; i < CARD_NAME_LENGTH; i++) {
        if (gNameEntryText[i] == 0) {
            break;
        }
        map[3][i + 2] = gNameEntryText[i] | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MenuPutFrame(&map[1][closed], (8 - closed) * 2, 6, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 1, 6, 0, 8);
}

/* The three functions below run a card operation with its messages: 0 = done, -1 = not.
   A card without format is formatted after a question, then the loop starts again. */

/* Saves a replay of the memory (0 = newest) under the name gNameEntryText. */
int ReplaySaveWithDialogs(short replayIndex) {
    short answer;

    while (1) {
        switch (CardRefresh()) {
        case CARD_READY:
            switch (CardSaveReplay(gNameEntryText, replayIndex)) {
            case CARD_SAVE_OK:
                DialogShowSaveDone();
                return 0;
            case CARD_SAVE_FULL:
                DialogShowCardFull();
                return -1;
            default:
                DialogShowSaveFailed();
                return -1;
            }
        case CARD_NONE:
            DialogShowNoCard();
            return -1;
        case CARD_ERROR:
            DialogShowCardBroken();
            return -1;
        case CARD_UNFORMATTED:
            answer = DialogConfirmFormat();
            if (answer == -1) {
                return -1;
            }
            if (answer != 0) {
                break;
            }
            if ((short)CardFormat() == 0) {
                DialogShowFormatDone();
                break;
            }
            DialogShowFormatFailed();
            return -1;
        }
    }
}

/* Loads the system file: records of the stages and ranking. Offers no formatting. */
int GameDataLoadWithDialogs(void) {
    while (1) {
        switch (CardRefresh()) {
        case CARD_READY:
            switch (CardLoadSystem()) {
            case CARD_LOAD_OK:
                DialogShowLoadDone();
                return 0;
            case CARD_LOAD_NO_FILE:
                DialogShowFileNotFound();
                return -1;
            case CARD_LOAD_BAD_DATA:
                DialogShowFileBroken();
                return -1;
            default:
                DialogShowLoadFailed();
                return -1;
            }
        case CARD_NONE:
            DialogShowNoCard();
            return -1;
        case CARD_ERROR:
            DialogShowCardBroken();
            return -1;
        case CARD_UNFORMATTED:
            DialogShowCardUnformatted();
            return -1;
        }
    }
}

/* Saves the system file. */
int GameDataSaveWithDialogs(void) {
    short answer;

    while (1) {
        switch (CardRefresh()) {
        case CARD_READY:
            switch (CardSaveSystem()) {
            case CARD_SAVE_OK:
                DialogShowSaveDone();
                return 0;
            case CARD_SAVE_FULL:
                DialogShowCardFull();
                return -1;
            default:
                DialogShowSaveFailed();
                return -1;
            }
        case CARD_NONE:
            DialogShowNoCard();
            return -1;
        case CARD_ERROR:
            DialogShowCardBroken();
            return -1;
        case CARD_UNFORMATTED:
            answer = DialogConfirmFormat();
            if (answer == -1) {
                return -1;
            }
            if (answer != 0) {
                break;
            }
            if ((short)CardFormat() == 0) {
                DialogShowFormatDone();
                break;
            }
            DialogShowFormatFailed();
            return -1;
        }
    }
}

void DialogBuildLoadDone(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 3, kDialogLoadDone, 1, 10);
    MenuPutFrame(&map[3][closed + 2], (6 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][12] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 2, 6);
}

void DialogBuildLoadFailed(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 2, kDialogLoadFailed, 2, 12);
    MenuPutFrame(&map[3][closed + 1], (7 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][13] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 4, 1, 7);
}

void DialogBuildFileNotFound(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 1, kDialogFileNotFound, 1, 14);
    MenuPutFrame(&map[3][closed], (8 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 0, 8);
}

void DialogBuildFileBroken(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 1, kDialogFileBroken, 1, 14);
    MenuPutFrame(&map[3][closed], (8 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 0, 8);
}

void DialogBuildSaveDone(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 3, kDialogSaveDone, 1, 10);
    MenuPutFrame(&map[3][closed + 2], (6 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][12] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 2, 6);
}

void DialogBuildSaveFailed(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 2, kDialogSaveFailed, 2, 12);
    MenuPutFrame(&map[2][closed + 1], (7 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][13] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 4, 1, 7);
}

void DialogBuildNoCard(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 2, kDialogNoCard, 2, 12);
    MenuPutFrame(&map[3][closed + 1], (7 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][13] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 4, 1, 7);
}

void DialogBuildCardBroken(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 2, kDialogCardBroken, 2, 12);
    MenuPutFrame(&map[2][closed + 1], (7 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][13] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 4, 1, 7);
}

void DialogBuildCardFull(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 1, kDialogCardFull, 2, 14);
    MenuPutFrame(&map[3][closed], (8 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 4, 0, 8);
}

void DialogBuildFormatConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 1, kDialogFormatConfirm, 3, 14);
    map[5][5] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    MenuPutFrame(&map[2][closed], (8 - closed) * 2, 5, MENU_CLUT_ALERT);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_ALERT);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 5, 0, 8);
}

/* The arrow is set below the box, so it is never visible. */
void DialogBuildFormatDone(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 2, kDialogFormatDone, 1, 12);
    MenuPutFrame(&map[3][closed + 1], (7 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[7][13] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 1, 7);
}

void DialogBuildFormatFailed(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 1, kDialogFormatFailed, 2, 14);
    MenuPutFrame(&map[2][closed], (8 - closed) * 2, 4, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 4, 0, 8);
}

void DialogBuildCardUnformatted(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 1, kDialogCardUnformatted, 2, 14);
    MenuPutFrame(&map[3][closed], (8 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 0, 8);
}

void DialogBuildDeleteFailed(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 4, kDialogDeleteFailed, 2, 10);
    MenuPutFrame(&map[2][closed + 3], (6 - closed) * 2, 4, MENU_CLUT_ALERT);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][13] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_ALERT);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 4, 3, 6);
}

void DialogBuildDeleteDone(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 5, kDialogDeleteDone, 1, 6);
    MenuPutFrame(&map[3][closed + 4], (4 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][10] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 4, 4);
}

void DialogBuildRenameFailed(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 4, kDialogRenameFailed, 2, 10);
    MenuPutFrame(&map[2][closed + 3], (6 - closed) * 2, 4, MENU_CLUT_ALERT);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][13] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_ALERT);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 4, 3, 6);
}

void DialogBuildRenameDone(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    for (i = 0; i < MENU_MAP_HEIGHT * MENU_MAP_WIDTH; i++) {
        ((short *)map)[i] = MENU_CELL_UNSET;
    }
    for (i = 0; i < 10; i++) {
        map[4][i + 3] = kDialogRenameDone[i] | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MenuPutFrame(&map[3][closed + 2], (6 - closed) * 2, 3, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[5][12] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 3, 3, 2, 6);
}

/* "Delete <name>, press the START button": the word START is written over the text in another color. */
void DialogBuildDeleteConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;
    CardFileEntry *file;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 3, 1, kDialogDeleteConfirm, 3, 14);
    for (i = 0; i != 5; i++) {
        map[3][i + 8] = kDialogStartWord[i] | TEXT_CLUT(MENU_CLUT_BOX);
    }
    map[5][4] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    file = CardGetFileEntry(gMenuCardFile);
    for (i = 0; i != CARD_NAME_LENGTH; i++) {
        map[2][i + 2] = file->name[i] | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_PUT_FILE_INFO(map[2], 12, file);
    MenuPutFrame(&map[1][closed], (8 - closed) * 2, 6, MENU_CLUT_ALERT);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_ALERT);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 1, 6, 0, 8);
}
