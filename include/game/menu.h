/* Menu windows for replays, memory card and practice, with their message
   boxes: src/menu/menu_*.c. Everything is drawn as text on a map of 16x8 characters. */
#ifndef GAME_MENU_H
#define GAME_MENU_H

#include "psyq/libgpu.h"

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

/* entry: 0 = slide the window in, 1 = slide the window before it out, 2 = neither.
   Result: 0 = "back", -1 = cancel, else the row or item */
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
extern short gMenuMainSlide;    /* rows hidden: 0 = open, 8 = out of view */
extern short gMenuSubSlide;

extern short gMenuMainCursor;   /* item of the main window */
extern short gMenuCardFile;     /* selected file, index of gCardFiles */
extern short gMenuPlayedFile;   /* last one played, never read */
extern short gMenuBufferReplay; /* selected replay in the memory, 0 = newest */
extern short gCardListCursor;   /* row 0-4 on the screen */
extern short gCardListScroll;   /* first row shown */
extern short gCardListShowBlocks; /* 0: field number, 1: size in blocks */
extern short gBufferListCursor;
extern short gBufferListScroll;

/* window texts: dst = map of 16x8 characters, hiddenRows = rows outside the screen */
void MenuBuildReplayMain(short hiddenRows, u_short *dst);
void MenuBuildReplayPause(short hiddenRows, u_short *dst);
void MenuBuildReplayAbort(short hiddenRows, u_short *dst);
void MenuBuildPracticeMain(short hiddenRows, u_short *dst);
void MenuBuildCardList(short hiddenRows, u_short *dst);
void MenuBuildBufferList(short hiddenRows, u_short *dst);
void MenuBuildNameEntry(short hiddenRows, u_short *dst); /* menu_dialogs.c */

/* characters of the maps besides the font; bits 8-11: CLUT */
#define MENU_CHR_FRAME 0xC0 /* 8 corners and edges */
#define MENU_CHR_ARROW_UP 0xC8
#define MENU_CHR_ARROW_DOWN 0xC9
#define MENU_CHR_CURSOR 0xCA
#define MENU_CHR_LEFT 0xCB  /* in kNameGridChars */
#define MENU_CHR_RIGHT 0xCC
#define MENU_CHR_END 0xCD
#define MENU_CHR_BOX 0xCE   /* cursor of the name entry */
#define MENU_CHR_AREA 0xD0  /* icon, + StageDef.area */
#define MENU_CHR_CANCEL_BUTTON 0xD5
#define MENU_CHR_BLANK 0x40

/* ---- Entry of the replay name ---- */

#define MENU_NAME_LENGTH 6 /* characters that can be changed */
extern u_char gNameEntryText[];    /* [9] codes of the font */
extern u_char gNameEntryOldText[]; /* [9] before the change */
extern short gNameCursor;          /* character being changed */
extern short gNameGridColumn, gNameGridRow; /* cursor in the visible part of kNameGridChars */
extern short gNameGridScroll;      /* first row shown */
extern short gNameEntryClosed;     /* "end" chosen: nothing blinks */
extern short gNameEntryArea;       /* of the replay: StageDef.area, */
extern short gNameEntryResult;     /* REPLAY_RESULT_*, */
extern short gNameEntryBlocks;     /* size in blocks */
extern u_char kNameGridChars[][14]; /* [8] */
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
extern char kReplayMenuPictureFile[]; /* "\\REG.BIN;1" */

extern void (*gMenuDrawCallback)(void); /* argument of MenuRunMode: draws what is behind the windows */
extern short gMenuBlinkTimer;   /* frame counter */
extern short gMenuRepeatState;  /* directions: 0 = none, 1 = held, 2 = repeats */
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

short ReplayListGetRow(short row);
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

extern short gMenuDialogClosed; /* columns hidden on both sides: 0 = open, 8 = closed */

void DialogOpen(void);
void DialogClose(short lastStep);

/* questions: 0 = yes, -1 = no */
short DialogConfirmSaveReplay(int unused);
short DialogConfirmRename(int unused);
short DialogConfirmReplay(int unused);
int DialogConfirmDelete(void); /* START = yes */
int DialogConfirmFormat(void);
int DialogConfirmQuit(void);
int DialogConfirmLoad(void);
int DialogConfirmSave(void);

/* messages: wait for a button */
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
void DialogShowRenameDone(void); /* menu_messages_rename.c */
void DialogShowRenameFailed(void); /* menu_messages_rename.c */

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
extern u_short kTextBufferLostRow[]; /* Dashes in another colour for a replay that cannot be used */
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
