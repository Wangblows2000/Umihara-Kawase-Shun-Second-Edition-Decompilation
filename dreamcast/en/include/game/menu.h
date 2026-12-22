/* The menus in English: changes of include/game/menu.h, which this file includes. */
#ifndef ENGLISH_MENU_H
#define ENGLISH_MENU_H

#include_next "game/menu.h"

/* Text for MenuPutString from ASCII; signs: { = button A, } = button X, - = long dash. The result is good until the
   next call. */
short *MenuText(const char *text, int clut); /* en/src/menu/menu_texts.c */

/* ---- Texts of the windows ---- */

#define MENU_ENGLISH_TEXT(text) ((u_short *)MenuText(text, MENU_CLUT_TEXT))

#define kTextReplayBack MENU_ENGLISH_TEXT("BACK")
#define kTextReplayPlay MENU_ENGLISH_TEXT("PLAY REPLAY")
#define kTextReplaySave MENU_ENGLISH_TEXT("SAVE REPLAY")
#define kTextReplayRename MENU_ENGLISH_TEXT("RENAME FILE")
#define kTextReplayDelete MENU_ENGLISH_TEXT("DELETE FILE")
#define kTextPauseBack kTextReplayBack
#define kTextPauseSave kTextReplaySave
#define kTextPauseRename kTextReplayRename
#define kTextPauseDelete kTextReplayDelete
#define kTextPauseQuit MENU_ENGLISH_TEXT("QUIT")
#define kTextAbortBack kTextReplayBack
#define kTextAbortQuit kTextPauseQuit
#define kTextPracticeBack kTextReplayBack
#define kTextPracticePlay MENU_ENGLISH_TEXT("PLAY")
#define kTextPracticeLoad MENU_ENGLISH_TEXT("LOAD")
#define kTextPracticeSave MENU_ENGLISH_TEXT("SAVE")
#define kTextPracticeEnd MENU_ENGLISH_TEXT("EXIT")
#define kTextCardTitle MENU_ENGLISH_TEXT("VMU")
/* the dots lead to the number, which is written over the last ones */
#define kTextCardFreeBlocks ((u_short *)MenuText("FREE~~~~~~~", MENU_CLUT_BOX))
#define kTextCardBack kTextReplayBack
#define kTextCardDisplay MENU_ENGLISH_TEXT("SHOW")
#define kTextCardByField MENU_ENGLISH_TEXT("FIELD")
#define kTextCardByBlock MENU_ENGLISH_TEXT("BLOCKS")
#define kTextBufferCount ((u_short *)MenuText("REPLAYS~~~~", MENU_CLUT_BOX))
#define kTextBufferBack kTextReplayBack

/* ---- Entry of the replay name ---- */

/* digits, letters and signs need four rows, so the grid does not scroll */
#undef NAME_GRID_ROWS
#undef NAME_GRID_VISIBLE_ROWS
#define NAME_GRID_ROWS 4
#define NAME_GRID_VISIBLE_ROWS 4
#define kNameGridChars kEnglishNameGrid
extern u_char kEnglishNameGrid[][NAME_GRID_COLUMNS]; /* [NAME_GRID_ROWS] */

/* ---- Message boxes ---- */

/* en/src/menu/menu_texts.c has its own versions; those of src/menu give way to them */
#ifndef ENGLISH_MENU_TEXTS
#pragma weak DialogBuildSaveConfirm
#pragma weak DialogBuildSaveDone
#pragma weak DialogBuildSaveFailed
#pragma weak DialogBuildNoCard
#pragma weak DialogBuildCardBroken
#pragma weak DialogBuildCardFull
#pragma weak DialogBuildFormatConfirm
#pragma weak DialogBuildFormatDone
#pragma weak DialogBuildFormatFailed
#pragma weak DialogBuildPlayConfirm
#pragma weak DialogBuildReplayFailed
#pragma weak DialogBuildDeleteFailed
#pragma weak DialogBuildDeleteConfirm
#pragma weak DialogBuildDeleteDone
#pragma weak DialogBuildConfirmQuit
#pragma weak DialogBuildLoadDone
#pragma weak DialogBuildLoadFailed
#pragma weak DialogBuildConfirmLoad
#pragma weak DialogBuildConfirmSave
#pragma weak DialogBuildFileNotFound
#pragma weak DialogBuildFileBroken
#pragma weak DialogBuildRenameConfirm
#pragma weak DialogBuildRenameFailed
#pragma weak DialogBuildRenameDone
#pragma weak DialogBuildCardUnformatted
#endif

#endif
