/* Menu windows for replays, memory card and practice, with their message
   boxes: src/menu/menu_*.c. Everything is drawn as text on a map of 16x8 characters. */
#ifndef GAME_MENU_H
#define GAME_MENU_H

#include "psyq/libgpu.h"
#include "game/input.h"

/* ---- Texts of 16-bit characters, ended by 0 (also used by title, practice and ranking) ----
   bits 0-7: code in the font, bits 8-11: CLUT (color), bits 12-14: size */

#define TEXT_CLUT(n) ((n) << 8)
#define TEXT_10X8 0x0000
#define TEXT_12X16 0x1000
#define TEXT_16X16 0x2000
#define TEXT_DIGIT 0x10 /* code of "0" */
#define TEXT_BLANK 0x40
#define TEXT_DASH 0x50

/* ---- Menu (menu_windows.c) ---- */

int MenuRunMode(short mode, void (*drawBackground)(void));
/* mode, and what MenuRunMode returns */
#define MENU_MODE_REPLAY 0         /* title: 0 = back, 1 = play the replay in gReplayLoadBuffer */
#define MENU_MODE_PAUSE_GAME 1     /* normal game and practice: 0 = go on, -1 = quit */
#define MENU_MODE_PAUSE_REPLAY 2   /* while a replay plays: the same, only back and quit */
#define MENU_MODE_PRACTICE 3       /* MENU_PRACTICE_* */
#define MENU_PRACTICE_CANCEL (-1)
#define MENU_PRACTICE_BACK 0
#define MENU_PRACTICE_PLAY 1
#define MENU_PRACTICE_LOADED 2
#define MENU_PRACTICE_SAVED 3
#define MENU_PRACTICE_END 4

/* actions of the menu items, inside MenuRunMode */
#define MENU_ACT_BACK 0
#define MENU_ACT_PLAY 1
#define MENU_ACT_SAVE 2
#define MENU_ACT_DELETE 3
#define MENU_ACT_RENAME 4
#define MENU_ACT_QUIT 5
#define MENU_ACT_LOAD_DATA 6
#define MENU_ACT_SAVE_DATA 7

/* how a window is entered */
#define MENU_ENTRY_SLIDE_IN 0
#define MENU_ENTRY_RETURN 1 /* the window gMenuReturnWindow, which lies over it, slides out */
#define MENU_ENTRY_STAY 2   /* it is already open */

/* entry: MENU_ENTRY_*. Result: 0 = "back" ("end" of the name entry), -1 = cancel, else the row or item */
short MenuSelectMainItem(short entry, short mode);
short MenuSelectCardFile(short entry);
short MenuSelectBufferReplay(short entry);
short MenuEditReplayName(short entry);

extern u_short kReplayMenuActions[]; /* [5] MENU_ACT_* of each item in MENU_WIN_REPLAY */

/* windows; gMenuSubWindow slides over gMenuMainWindow */
#define MENU_WIN_NONE (-1)
#define MENU_WIN_REPLAY 0
#define MENU_WIN_CARD_LIST 1
#define MENU_WIN_BUFFER_LIST 2
#define MENU_WIN_NAME_ENTRY 3
#define MENU_WIN_PAUSE 4
#define MENU_WIN_ABORT 5    /* only back and quit */
#define MENU_WIN_PRACTICE 6
extern short gMenuMainWindow;
extern short gMenuSubWindow;
extern short gMenuReturnWindow; /* window to slide out by entry 1 */
extern short gMenuMainSlide;    /* rows hidden: 0 = open, MENU_MAP_HEIGHT = out of view */
extern short gMenuSubSlide;

extern short gMenuMainCursor;   /* item of the main window */
extern short gMenuCardFile;     /* selected file, index of gCardFiles */
extern short gMenuPlayedFile;   /* last one played, never read */
extern short gMenuBufferReplay; /* selected replay in the memory, 0 = newest */
extern short gCardListCursor;   /* row 0-4 on the screen */
extern short gCardListScroll;   /* first row shown */
#define CARD_LIST_BACK 0         /* rows of the list; the files follow */
#define CARD_LIST_DISPLAY 1      /* switches gCardListShowBlocks */
#define CARD_LIST_FIRST_FILE 2
extern short gCardListShowBlocks; /* 0: field number, 1: size in blocks */
extern short gBufferListCursor;
extern short gBufferListScroll;
#define MENU_LIST_ROWS 5 /* rows of a list on the screen */

/* window texts: dst = map of 16x8 characters, hiddenRows = rows outside the screen */
void MenuBuildReplayMain(short hiddenRows, u_short *dst);
void MenuBuildReplayPause(short hiddenRows, u_short *dst);
void MenuBuildReplayAbort(short hiddenRows, u_short *dst);
void MenuBuildPracticeMain(short hiddenRows, u_short *dst);
void MenuBuildCardList(short hiddenRows, u_short *dst);
void MenuBuildBufferList(short hiddenRows, u_short *dst);
void MenuBuildNameEntry(short hiddenRows, u_short *dst); /* menu_dialogs.c */

/* codes of the font for the maps */
#define MENU_CHR_FRAME 0xC0 /* 8 corners and edges: */
#define MENU_CHR_FRAME_TOP_LEFT 0xC0
#define MENU_CHR_FRAME_TOP 0xC1
#define MENU_CHR_FRAME_TOP_RIGHT 0xC2
#define MENU_CHR_FRAME_BOTTOM_LEFT 0xC3
#define MENU_CHR_FRAME_BOTTOM 0xC4
#define MENU_CHR_FRAME_BOTTOM_RIGHT 0xC5
#define MENU_CHR_FRAME_LEFT 0xC6
#define MENU_CHR_FRAME_RIGHT 0xC7
#define MENU_CHR_ARROW_UP 0xC8
#define MENU_CHR_ARROW_DOWN 0xC9
#define MENU_CHR_CURSOR 0xCA
#define MENU_CHR_LEFT 0xCB  /* in kNameGridChars */
#define MENU_CHR_RIGHT 0xCC
#define MENU_CHR_END 0xCD
#define MENU_CHR_BOX 0xCE   /* cursor of the name entry */
#define MENU_CHR_AREA 0xD0  /* icon, + StageDef.area */
#define MENU_CHR_CANCEL_BUTTON 0xD5
#define MENU_CHR_BLANK TEXT_BLANK

/* background picture of the menus in VRAM: 320 pixels wide, 8 bits per pixel, in two texture pages */
#define MENU_PICTURE_X 0x200
#define MENU_PICTURE_CLUT_Y 0x1FF

/* CLUTs */
#define MENU_CLUT_TEXT 1  /* also the frames of the windows */
#define MENU_CLUT_ALERT 2 /* frames of the questions before formatting and deleting and of some failures */
#define MENU_CLUT_BOX 5   /* frames of the other boxes, numbers, cursors of the name entry */

/* ---- Building the maps ----
   Windows and boxes are put together in a map of the function and copied to dst as far as they are in view.
   Macros with the loop counters i, j of the caller, because inline functions do not give the original code. */

#define MENU_MAP_WIDTH 16
#define MENU_MAP_HEIGHT 8
#define MENU_CELL_EMPTY 0   /* not drawn */
#define MENU_CELL_UNSET (-1) /* sub window: the main window stays visible; also not drawn */

#define MENU_MAP_FILL(map, i, j, value) \
    for (i = 0; i != MENU_MAP_HEIGHT; i++) { \
        for (j = 0; j != MENU_MAP_WIDTH; j++) { \
            map[i][j] = value; \
        } \
    }

/* text: table of 8-bit codes with `columns` columns */
#define MENU_MAP_PUT_ROWS(map, i, j, top, left, text, rows, columns) \
    for (i = 0; i != (rows); i++) { \
        for (j = 0; j != (columns); j++) { \
            map[i + (top)][j + (left)] = text[i][j] | TEXT_CLUT(MENU_CLUT_TEXT); \
        } \
    }

/* copies the upper rows of a window; moves dst */
#define MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows) \
    for (i = 0; i != MENU_MAP_HEIGHT - (hiddenRows); i++) { \
        for (j = 0; j != MENU_MAP_WIDTH; j++) { \
            *dst++ = map[i][j]; \
        } \
    }

/* copies a message box to the same place in dst; left, halfWidth: columns of the open box, of which `closed`
   are hidden on each side; moves dst */
#define MENU_MAP_COPY_BOX(dst, map, i, j, closed, top, height, left, halfWidth) \
    dst += closed + (left) + (top) * MENU_MAP_WIDTH; \
    for (i = (top); i != (top) + (height); i++) { \
        for (j = closed + (left); j != ((halfWidth) - closed) * 2 + closed + (left); j++) { \
            *dst++ = map[i][j]; \
        } \
        dst -= ((halfWidth) - closed) * 2 - MENU_MAP_WIDTH; \
    }

/* icon of the area in the color of the REPLAY_RESULT_* */
#define MENU_PUT_AREA_ICON(cell, area, result) \
    if ((result) == REPLAY_RESULT_ABORTED) { \
        cell = ((area) + MENU_CHR_AREA) | TEXT_CLUT(1); \
    } \
    if ((result) == REPLAY_RESULT_FAILED) { \
        cell = ((area) + MENU_CHR_AREA) | TEXT_CLUT(2); \
    } \
    if ((result) == REPLAY_RESULT_CLEARED) { \
        cell = ((area) + MENU_CHR_AREA) | TEXT_CLUT(3); \
    }

/* CardFileEntry *file: field number or size (gCardListShowBlocks) in 2 columns, then the area icon */
#define MENU_PUT_FILE_INFO(row, column, file) \
    if (gCardListShowBlocks == 0) { \
        row[(column) + 1] = (gStageDefs[file->stage].fieldNumber % 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX); \
        if (gStageDefs[file->stage].fieldNumber >= 10) { \
            row[column] = (gStageDefs[file->stage].fieldNumber / 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX); \
        } \
    } else { \
        row[(column) + 1] = (file->blocks % 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX); \
        if (file->blocks >= 10) { \
            row[column] = (file->blocks / 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX); \
        } \
    } \
    MENU_PUT_AREA_ICON(row[(column) + 2], gStageDefs[file->stage].area, file->result)

/* ---- Entry of the replay name ---- */

#define MENU_NAME_LENGTH 6      /* characters that can be changed */
#define MENU_NAME_TEXT_LENGTH 8 /* with the blanks behind them, = CARD_NAME_LENGTH; then a 0 */
extern u_char gNameEntryText[];    /* [MENU_NAME_TEXT_LENGTH + 1] codes of the font */
extern u_char gNameEntryOldText[]; /* [MENU_NAME_TEXT_LENGTH + 1] before the change */
extern short gNameCursor;          /* character being changed */
extern short gNameGridColumn, gNameGridRow; /* cursor in the visible part of kNameGridChars */
extern short gNameGridScroll;      /* first row shown */
extern short gNameEntryClosed;     /* "end" chosen: nothing blinks */
extern short gNameEntryArea;       /* of the replay: StageDef.area, */
extern short gNameEntryResult;     /* REPLAY_RESULT_*, */
extern short gNameEntryBlocks;     /* size in blocks */
#define NAME_GRID_COLUMNS 14
#define NAME_GRID_ROWS 8
#define NAME_GRID_VISIBLE_ROWS 5
/* columns of the first row that are no characters */
#define NAME_GRID_LEFT 11
#define NAME_GRID_RIGHT 12
#define NAME_GRID_END 13
extern u_char kNameGridChars[][NAME_GRID_COLUMNS]; /* [NAME_GRID_ROWS] */
extern u_char kDefaultNamePrefix[]; /* "FLD" */

/* ---- Frame and drawing (menu_draw.c) ---- */

void MenuResetState(void);
void MenuBeginFrame(void);
void MenuDraw(void);
void MenuDrawText(short x, short y, short *text);
void MenuPutFrame(u_short *dst, short w, short h, int clut);
void MenuPutString(short *src, short *dst);
void MenuSlideIn(short window, short isSub); /* menu_messages.c */
void MenuSlideOut(short window, short isSub); /* menu_messages.c */
void MenuSlideOutMain(short mode);
void MenuSlideOutFileList(void);
void ReplayMenuInitScreen(short picture);
void ReplayMenuDrawBackground(void);
extern const char kReplayMenuPictureFile[]; /* "\\REG.BIN;1" */

extern void (*gMenuDrawCallback)(void); /* argument of MenuRunMode: draws what is behind the windows */
extern short gMenuBlinkTimer;   /* frame counter */
#define MENU_BLINK_ON 8          /* bit of it: blinking parts are visible */
extern short gMenuRepeatState;  /* auto-repeat of the directions */
#define MENU_REPEAT_OFF 0
#define MENU_REPEAT_DELAY 1 /* held, waits for the first repeat */
#define MENU_REPEAT_ON 2
extern short gMenuRepeatTimer;

/* packets: one array for each frame buffer */
#define MENU_SPRITE_MAX 178
#define MENU_DRAW_MODE_MAX 8
extern SPRT **gMenuSprites;
extern DR_MODE **gMenuDrawModes;
extern short gMenuSpriteCount;
extern short gMenuDrawModeCount;
extern TILE gMenuShadowTiles[]; /* [2] */

/* ---- List of the replays in memory (menu_messages.c) ---- */

short ReplayListGetRow(short row); /* stage index or: */
#define REPLAY_LIST_SEPARATOR (-1) /* between the replays of two games */
#define REPLAY_LIST_EMPTY (-2)     /* behind the last replay */
#define REPLAY_LIST_BACK (-3)
short *ReplayListGetInfo(short row);
short ReplayListCountValid(void);
short ReplayListRowCount(void);

/* ---- Actions with their messages; 0 = done, -1 = not ---- */

int ReplaySaveWithDialogs(short replayIndex); /* menu_dialogs.c */
int ReplayCheckCard(void);
int ReplayDeleteFile(short fileIndex);
int ReplayRenameFile(short fileIndex);
int GameDataLoadWithDialogs(void); /* menu_dialogs.c */
int GameDataSaveWithDialogs(void); /* menu_dialogs.c */

/* ---- Message boxes ---- */

extern short gMenuDialog; /* the one that is open */
#define MENU_DLG_NONE (-1)
#define MENU_DLG_SAVE_CONFIRM 0
#define MENU_DLG_SAVE_DONE 1
#define MENU_DLG_SAVE_FAILED 2
#define MENU_DLG_NO_CARD 3
#define MENU_DLG_CARD_BROKEN 4
#define MENU_DLG_CARD_FULL 5
#define MENU_DLG_FORMAT_CONFIRM 6
#define MENU_DLG_FORMAT_DONE 7
#define MENU_DLG_FORMAT_FAILED 8
#define MENU_DLG_PLAY_CONFIRM 9
#define MENU_DLG_PLAY_FAILED 10
#define MENU_DLG_DELETE_FAILED 11
#define MENU_DLG_DELETE_CONFIRM 12
#define MENU_DLG_DELETE_DONE 13
#define MENU_DLG_QUIT_CONFIRM 14
#define MENU_DLG_LOAD_DONE 15
#define MENU_DLG_LOAD_FAILED 16
#define MENU_DLG_LOAD_CONFIRM 17
#define MENU_DLG_SAVE_DATA_CONFIRM 18
#define MENU_DLG_FILE_NOT_FOUND 19
#define MENU_DLG_FILE_BROKEN 20
#define MENU_DLG_RENAME_CONFIRM 21
#define MENU_DLG_RENAME_FAILED 22
#define MENU_DLG_RENAME_DONE 23
#define MENU_DLG_CARD_UNFORMATTED 24

extern short gMenuDialogClosed; /* columns hidden on both sides: 0 = open, half of the width = closed */

void DialogOpen(void);
void DialogClose(short halfWidth);

/* questions: 0 = yes, -1 = no */
short DialogConfirmSaveReplay(int unused);
short DialogConfirmRename(int unused);
short DialogConfirmReplay(int unused);
int DialogConfirmDelete(void); /* START = yes */
int DialogConfirmFormat(void);
int DialogConfirmQuit(void);
int DialogConfirmLoad(void);
int DialogConfirmSave(void);

/* opens a message, waits for a button and closes it; halfWidth: half of the columns of the box */
static inline void DialogShowMessage(short dialog, short halfWidth) {
    gMenuDialog = dialog;
    gMenuDialogClosed = halfWidth;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & (PAD_CONFIRM | PAD_CANCEL)));
    DialogClose(halfWidth);
}

void DialogShowSaveDone(void);
void DialogShowSaveFailed(void);
void DialogShowLoadDone(void);
void DialogShowLoadFailed(void);
void DialogShowFileNotFound(void);
void DialogShowFileBroken(void);
void DialogShowReplayFailed(void);
void DialogShowNoCard(void);
void DialogShowCardBroken(void);
void DialogShowCardFull(void);
void DialogShowCardUnformatted(void);
void DialogShowFormatDone(void);
void DialogShowFormatFailed(void);
void DialogShowDeleteDone(void);
void DialogShowDeleteFailed(void);
void DialogShowRenameDone(void);
void DialogShowRenameFailed(void);

/* texts of the boxes: dst = map of 16x8 characters, closed = gMenuDialogClosed */
void DialogBuildSaveConfirm(short closed, u_short *dst);
void DialogBuildSaveDone(short closed, u_short *dst);
void DialogBuildSaveFailed(short closed, u_short *dst);
void DialogBuildNoCard(short closed, u_short *dst);
void DialogBuildCardBroken(short closed, u_short *dst);
void DialogBuildCardFull(short closed, u_short *dst);
void DialogBuildFormatConfirm(short closed, u_short *dst);
void DialogBuildFormatDone(short closed, u_short *dst);
void DialogBuildFormatFailed(short closed, u_short *dst);
void DialogBuildPlayConfirm(short closed, u_short *dst);
void DialogBuildReplayFailed(short closed, u_short *dst);
void DialogBuildDeleteFailed(short closed, u_short *dst);
void DialogBuildDeleteConfirm(short closed, u_short *dst);
void DialogBuildDeleteDone(short closed, u_short *dst);
void DialogBuildConfirmQuit(short closed, u_short *dst);
void DialogBuildLoadDone(short closed, u_short *dst);
void DialogBuildLoadFailed(short closed, u_short *dst);
void DialogBuildConfirmLoad(short closed, u_short *dst);
void DialogBuildConfirmSave(short closed, u_short *dst);
void DialogBuildFileNotFound(short closed, u_short *dst);
void DialogBuildFileBroken(short closed, u_short *dst);
void DialogBuildRenameConfirm(short closed, u_short *dst);
void DialogBuildRenameFailed(short closed, u_short *dst);
void DialogBuildRenameDone(short closed, u_short *dst);
void DialogBuildCardUnformatted(short closed, u_short *dst);

/* ---- Texts of the windows: 16-bit characters, ends with 0 ---- */

extern u_short kTextReplayTitle[]; /* "REPLAY" (title replay menu) */
extern u_short kTextReplayBack[]; /* "modoru" (back) */
extern u_short kTextReplayPlay[]; /* "saisei suru" (play) */
extern u_short kTextReplaySave[]; /* "seebu suru" (save) */
extern u_short kTextReplayRename[]; /* "namae wo kaeru" (change name) */
extern u_short kTextReplayDelete[]; /* "fairu wo kesu" (delete file) */
extern u_short kTextPauseTitle[]; /* "REPLAY" (in-game menu) */
extern u_short kTextPauseBack[]; /* "modoru" (back) */
extern u_short kTextPauseSave[]; /* "seebu suru" (save) */
extern u_short kTextPauseRename[]; /* "namae wo kaeru" (change name) */
extern u_short kTextPauseDelete[]; /* "fairu wo kesu" (delete file) */
extern u_short kTextPauseQuit[]; /* "chuudan suru" (quit) */
extern u_short kTextAbortTitle[]; /* "REPLAY" (back/quit menu) */
extern u_short kTextAbortBack[]; /* "modoru" (back) */
extern u_short kTextAbortQuit[]; /* "chuudan suru" (quit) */
extern u_short kTextPracticeTitle[]; /* "PRACTICE" */
extern u_short kTextPracticeBack[]; /* "modoru" (back) */
extern u_short kTextPracticePlay[]; /* "purei" (play) */
extern u_short kTextPracticeLoad[]; /* "roodo" (load) */
extern u_short kTextPracticeSave[]; /* "seebu" (save) */
extern u_short kTextPracticeEnd[]; /* "owaru" (end) */
extern u_short kTextCardTitle[]; /* "MEMORY CARD" */
extern u_short kTextCardFreeBlocks[]; /* "aki burokku" (free blocks) */
extern u_short kTextCardBack[]; /* "modoru" (back) */
extern u_short kTextCardDisplay[]; /* "hyouji" (display) */
extern u_short kTextCardByField[]; /* "fiirudo" (field) */
extern u_short kTextCardByBlock[]; /* "burokku" (block) */
extern u_short kTextCardEmptyRow[]; /* Dashes for a row without a file */
extern u_short kTextBufferTitle[]; /* "BUFFER" */
extern u_short kTextBufferFld[]; /* "FLD" */
extern u_short kTextBufferCount[]; /* "fairu suu" (number of files) */
extern u_short kTextBufferBack[]; /* "modoru" (back) */
extern u_short kTextBufferEmptyRow[]; /* Dashes for a row without a replay */
extern u_short kTextBufferSeparatorRow[]; /* Dashes in another colour: separator between two games */
extern u_short kTextNameTitle[]; /* "NAME" */

/* ---- Texts of the boxes: rows of 8-bit characters ---- */

extern u_char kDialogSaveConfirm[][14]; /* save to the memory card, cancel button */
extern u_char kDialogSaveDone[][10]; /* saved */
extern u_char kDialogSaveFailed[][12]; /* saving failed */
extern u_char kDialogNoCard[][12]; /* no memory card is inserted */
extern u_char kDialogCardBroken[][12]; /* the memory card is damaged */
extern u_char kDialogCardFull[][14]; /* not enough free blocks */
extern u_char kDialogFormatConfirm[][14]; /* not formatted, format it? */
extern u_char kDialogFormatDone[][12]; /* formatted */
extern u_char kDialogFormatFailed[][14]; /* formatting failed */
extern u_char kDialogPlayConfirm[][14]; /* play the replay, cancel button */
extern u_char kTextReplayFailed[2][10]; /* "playback failed" */
extern u_char kDialogDeleteFailed[][10]; /* could not be deleted */
extern u_char kDialogDeleteConfirm[][14]; /* delete it, press the START button */
extern u_char kDialogStartWord[]; /* "START", drawn in another colour over the delete question */
extern u_char kDialogDeleteDone[1][6]; /* deleted */
extern u_char kTextConfirmQuit[2][14]; /* "quit" */
extern u_char kDialogLoadDone[][10]; /* loaded */
extern u_char kDialogLoadFailed[][12]; /* loading failed */
extern u_char kTextConfirmLoad[2][14]; /* "load?" */
extern u_char kTextConfirmSave[2][14]; /* "save?" */
extern u_char kDialogFileNotFound[][14]; /* there is no file */
extern u_char kDialogFileBroken[][14]; /* the file is damaged */
extern u_char kDialogRenameConfirm[][14]; /* change the name, cancel button */
extern u_char kDialogRenameFailed[][10]; /* could not be changed */
extern u_char kDialogRenameDone[10]; /* the name was changed */
extern u_char kDialogCardUnformatted[][14]; /* not formatted */

#endif /* GAME_MENU_H */
