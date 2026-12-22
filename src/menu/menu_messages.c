/* Message boxes and questions of the menus, the actions on the replay files of the memory card,
   the sliding of the windows and the rows of the list of replays in memory. */
#include "common.h"
#include "game/input.h"
#include "game/menu.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/sound.h"

/* Defined here: reached through $gp */
short gMenuDialog;
short gMenuDialogClosed;
u_int gPadPressed;
short gMenuMainSlide;
short gMenuSubSlide;
short gMenuMainWindow;
short gMenuSubWindow;

/* Messages: open the box, wait for a button, close it. */

void DialogShowNoCard(void) {
    DialogShowMessage(MENU_DLG_NO_CARD, 7);
}

void DialogShowCardBroken(void) {
    DialogShowMessage(MENU_DLG_CARD_BROKEN, 7);
}

void DialogShowCardFull(void) {
    DialogShowMessage(MENU_DLG_CARD_FULL, 8);
}

/* Questions: 0 = yes (PAD_CONFIRM, START to delete a file), -1 = cancelled. */

int DialogConfirmFormat(void) {
    gMenuDialog = MENU_DLG_FORMAT_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & PAD_CANCEL));
    DialogClose(8);
    return -1;
}

void DialogShowFormatDone(void) {
    DialogShowMessage(MENU_DLG_FORMAT_DONE, 7);
}

/* The box is 8 columns wide on each side, but opens from step 7. */
void DialogShowFormatFailed(void) {
    gMenuDialog = MENU_DLG_FORMAT_FAILED;
    gMenuDialogClosed = 7;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & (PAD_CONFIRM | PAD_CANCEL)));
    DialogClose(8);
}

void DialogShowCardUnformatted(void) {
    DialogShowMessage(MENU_DLG_CARD_UNFORMATTED, 8);
}

short DialogConfirmReplay(int unused) {
    gMenuDialog = MENU_DLG_PLAY_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & PAD_CANCEL));
    DialogClose(8);
    return -1;
}

/* Checks that the card can be read before a replay is loaded. 0 = yes, -1 = no, after the message
   "playback failed". No CARD_* state has the value 3, which is accepted too. */
int ReplayCheckCard(void) {
    short state = CardPoll();

    if (state == CARD_READY || state == 3) {
        return 0;
    }
    DialogShowReplayFailed();
    return -1;
}

void DialogShowReplayFailed(void) {
    DialogShowMessage(MENU_DLG_PLAY_FAILED, 6);
}

/* Deletes a replay file. 0 = done, -1 = not, after a message. The case 3 cannot occur (see above). */
int ReplayDeleteFile(short fileIndex) {
    switch (CardRefresh()) {
    case CARD_READY:
        if (CardDeleteReplay(fileIndex) == 0) {
            return 0;
        }
        DialogShowDeleteFailed();
        return -1;
    case 3:
        if (CardDeleteReplay(fileIndex) == 0) {
            return 0;
        }
    }
    DialogShowDeleteFailed();
    return -1;
}

void DialogShowDeleteFailed(void) {
    DialogShowMessage(MENU_DLG_DELETE_FAILED, 6);
}

int DialogConfirmDelete(void) {
    gMenuDialog = MENU_DLG_DELETE_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_START) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & PAD_CANCEL));
    DialogClose(8);
    return -1;
}

void DialogShowDeleteDone(void) {
    DialogShowMessage(MENU_DLG_DELETE_DONE, 4);
}

int DialogConfirmQuit(void) {
    gMenuDialog = MENU_DLG_QUIT_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & PAD_CANCEL));
    DialogClose(8);
    return -1;
}

int DialogConfirmLoad(void) {
    gMenuDialog = MENU_DLG_LOAD_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & PAD_CANCEL));
    DialogClose(8);
    return -1;
}

int DialogConfirmSave(void) {
    gMenuDialog = MENU_DLG_SAVE_DATA_CONFIRM;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & PAD_CANCEL));
    DialogClose(8);
    return -1;
}

/* Moves a window down until it is out of view, one row of characters in each frame.
   isSub: 0 = main window, else the sub window that lies over it. */
void MenuSlideOut(short window, short isSub) {
    int done;

    if (isSub == 0) {
        gMenuMainSlide = 0;
    } else {
        gMenuSubSlide = 0;
    }
    done = 0;
    do {
        MenuBeginFrame();
        if (isSub == 0) {
            if (gMenuMainSlide != MENU_MAP_HEIGHT) {
                gMenuMainSlide++;
            } else {
                done = 1;
            }
            gMenuMainWindow = window;
        } else {
            if (gMenuSubSlide != MENU_MAP_HEIGHT) {
                gMenuSubSlide++;
            } else {
                done = 1;
            }
            gMenuSubWindow = window;
        }
        MenuDraw();
    } while (done != 1);
}

/* Moves a window up into view; the counterpart of MenuSlideOut. */
void MenuSlideIn(short window, short isSub) {
    int done;

    if (isSub == 0) {
        gMenuMainSlide = MENU_MAP_HEIGHT - 1;
    } else {
        gMenuSubSlide = MENU_MAP_HEIGHT - 1;
    }
    done = 0;
    do {
        MenuBeginFrame();
        if (isSub == 0) {
            if (gMenuMainSlide != 0) {
                gMenuMainSlide--;
            } else {
                done = 1;
            }
            gMenuMainWindow = window;
        } else {
            if (gMenuSubSlide != 0) {
                gMenuSubSlide--;
            } else {
                done = 1;
            }
            gMenuSubWindow = window;
        }
        MenuDraw();
    } while (done != 1);
}

/* Row of the list of replays in memory: "back" is row 0, then the newest replay follows.
   Returns the stage of the replay or REPLAY_LIST_*. */
short ReplayListGetRow(short row) {
    if (row == 0) {
        return REPLAY_LIST_BACK;
    }
    if (row >= ReplayGetCount() + 1) {
        return REPLAY_LIST_EMPTY;
    }
    return *ReplayGetInfo(row - 1);
}

/* Information about the replay in a row (not row 0): the four values from gReplayInfo on. */
short *ReplayListGetInfo(short row) {
    return ReplayGetInfo(row - 1);
}

/* Number of replays without the separators between two games. */
short ReplayListCountValid(void) {
    short count = ReplayGetCount();
    short i;
    short valid;

    i = 0;
    valid = 0;
    for (; i != count; i++) {
        if (*ReplayGetInfo(i) != REPLAY_LIST_SEPARATOR) {
            valid++;
        }
    }
    return valid;
}

/* Number of rows with "back". */
short ReplayListRowCount(void) {
    return ReplayGetCount() + 1;
}

/* Renames a replay file to gNameEntryText. 0 = done, -1 = not, after a message.
   After a failure the first case falls through, so the card is tried a second time. */
int ReplayRenameFile(short fileIndex) {
    switch (CardRefresh()) {
    case CARD_READY:
        if (!CardRenameReplay(gNameEntryText, fileIndex)) {
            return 0;
        }
    case 3: /* not a CARD_* state */
        if (!CardRenameReplay(gNameEntryText, fileIndex)) {
            return 0;
        }
        break;
    }
    DialogShowRenameFailed();
    return -1;
}

void DialogShowRenameFailed(void) {
    DialogShowMessage(MENU_DLG_RENAME_FAILED, 6);
}

void DialogShowRenameDone(void) {
    DialogShowMessage(MENU_DLG_RENAME_DONE, 6);
}
