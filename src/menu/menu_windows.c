/* The windows of the replay, pause and practice menus: the menu loop, the main windows, the lists of the replay
   files on the memory card and of the replays in memory, and the entry of a replay name. */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/input.h"
#include "game/menu.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/sound.h"
#include "game/stage.h"

/* Defined here: reached through $gp */
short gMenuBlinkTimer;
short gMenuMainCursor;
u_int gPadPressed;
short gMenuMainWindow;
short gMenuReturnWindow;
short gMenuMainSlide;
short gMenuSubWindow;
short gBufferListCursor;
short gBufferListScroll;
short gCardListScroll;
short gCardListCursor;
short gCardListShowBlocks;
short gNameGridScroll;
short gNameEntryClosed;
short gNameCursor;
short gNameGridColumn;
short gNameGridRow;
DR_MODE **gMenuDrawModes;
SPRT **gMenuSprites;
void (*gMenuDrawCallback)(void);
short gMenuDialog;
short gMenuCardFile;
short gMenuPlayedFile;
short gMenuBufferReplay;
short gNameEntryBlocks;
short gNameEntryResult;
short gNameEntryArea;

/* Next step of MenuRunMode, in addition to MENU_ENTRY_* */
#define ENTRY_LEAVE (-1)       /* main window: end the menu */
#define ENTRY_LEAVE_SAVED (-2) /* practice menu: the same after saving */
#define ENTRY_PLAY 1           /* card list: a replay is loaded, end the menu */
#define ENTRY_FROM_NAME 3      /* card list: slide the name entry out */
#define ENTRY_NAME_AGAIN 1     /* name entry: open it again without sliding */
#define ENTRY_NAME_DONE (-2)   /* name entry: finished */

/* Cursor of a list with MENU_LIST_ROWS visible rows: at the edge the list scrolls instead. */
#define MENU_LIST_UP(cursor, scroll) \
    do { \
        if (cursor != 0) { \
            SoundPlaySe(SE_CURSOR); \
            cursor--; \
            break; \
        } \
        if (scroll != 0) { \
            SoundPlaySe(SE_CURSOR); \
            scroll--; \
        } \
    } while (0)

#define MENU_LIST_DOWN(cursor, scroll, canMove, canScroll) \
    do { \
        if (canMove) { \
            SoundPlaySe(SE_CURSOR); \
            cursor++; \
            break; \
        } \
        if (canScroll) { \
            SoundPlaySe(SE_CURSOR); \
            scroll++; \
        } \
    } while (0)

/* Runs a menu until the player leaves it. drawBackground is called in every frame and draws what is behind the
   windows. Mode and result: MENU_MODE_*. The loop asks for an item of the main window, then runs its action;
   the actions with a list return to `top` when the list is left. */
int MenuRunMode(short mode, void (*drawBackground)(void)) {
    DR_MODE drawModes[2][MENU_DRAW_MODE_MAX];
    DR_MODE *drawModePtrs[2];
    SPRT sprites[2][MENU_SPRITE_MAX];
    SPRT *spritePtrs[2];
    short bufferRow;
    short entry;
    short action;
    short cardRow;
    short nameResult;
    short cardEntry;
    short nameEntry;
    short bufferEntry;

    cardRow = 0;
    drawModePtrs[0] = drawModes[0];
    drawModePtrs[1] = drawModes[1];
    gMenuDrawModes = drawModePtrs;
    spritePtrs[0] = sprites[0];
    spritePtrs[1] = sprites[1];
    bufferRow = 0;
    gMenuSprites = spritePtrs;
    nameResult = 0;
    MenuResetState();
    action = 0;
    gCardListShowBlocks = 0;
    SetDispMask(1);
    entry = MENU_ENTRY_SLIDE_IN;
    gMenuDrawCallback = drawBackground;
    for (;;) {
    top:
        switch (mode) {
        case MENU_MODE_REPLAY:
            if (entry == MENU_ENTRY_SLIDE_IN) {
                action = MenuSelectMainItem(MENU_ENTRY_SLIDE_IN, MENU_MODE_REPLAY);
            } else {
                gMenuMainWindow = MENU_WIN_REPLAY;
                action = MenuSelectMainItem(MENU_ENTRY_RETURN, MENU_MODE_REPLAY);
            }
            if (action >= 0) {
                action = kReplayMenuActions[action];
            }
            break;
        case MENU_MODE_PAUSE_GAME:
            switch (entry) {
            case MENU_ENTRY_SLIDE_IN:
                action = MenuSelectMainItem(MENU_ENTRY_SLIDE_IN, MENU_MODE_PAUSE_GAME);
                break;
            case MENU_ENTRY_RETURN:
                action = MenuSelectMainItem(MENU_ENTRY_RETURN, MENU_MODE_PAUSE_GAME);
                break;
            case MENU_ENTRY_STAY:
                action = MenuSelectMainItem(MENU_ENTRY_STAY, MENU_MODE_PAUSE_GAME);
                break;
            case ENTRY_LEAVE:
                MenuSlideOutMain(MENU_MODE_PAUSE_GAME);
                MenuBeginFrame();
                DrawSync(0);
                return -1;
            }
            switch (action) { /* items of MenuBuildReplayPause */
            case 1:
                action = MENU_ACT_SAVE;
                break;
            case 2:
                action = MENU_ACT_RENAME;
                break;
            case 3:
                action = MENU_ACT_DELETE;
                break;
            case 4:
                action = MENU_ACT_QUIT;
                break;
            }
            break;
        case MENU_MODE_PAUSE_REPLAY:
            switch (entry) {
            case MENU_ENTRY_SLIDE_IN:
                action = MenuSelectMainItem(MENU_ENTRY_SLIDE_IN, MENU_MODE_PAUSE_REPLAY);
                break;
            case MENU_ENTRY_RETURN:
                action = MenuSelectMainItem(MENU_ENTRY_RETURN, MENU_MODE_PAUSE_REPLAY);
                break;
            case MENU_ENTRY_STAY:
                action = MenuSelectMainItem(MENU_ENTRY_STAY, MENU_MODE_PAUSE_REPLAY);
                break;
            case ENTRY_LEAVE:
                MenuSlideOutMain(MENU_MODE_PAUSE_REPLAY);
                MenuBeginFrame();
                DrawSync(0);
                return -1;
            }
            if (action == 1) { /* item "quit" of MenuBuildReplayAbort */
                action = MENU_ACT_QUIT;
            }
            break;
        case MENU_MODE_PRACTICE:
            switch (entry) {
            case MENU_ENTRY_SLIDE_IN:
                action = MenuSelectMainItem(MENU_ENTRY_SLIDE_IN, MENU_MODE_PRACTICE);
                break;
            case MENU_ENTRY_STAY:
                action = MenuSelectMainItem(MENU_ENTRY_STAY, MENU_MODE_PRACTICE);
                break;
            case ENTRY_LEAVE:
                MenuSlideOutMain(MENU_MODE_PRACTICE);
                MenuBeginFrame();
                DrawSync(0);
                return MENU_PRACTICE_LOADED;
            case ENTRY_LEAVE_SAVED:
                MenuSlideOutMain(MENU_MODE_PRACTICE);
                MenuBeginFrame();
                DrawSync(0);
                return MENU_PRACTICE_SAVED;
            }
            switch (action) { /* items of MenuBuildPracticeMain */
            case -1:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return MENU_PRACTICE_CANCEL;
            case 0:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return MENU_PRACTICE_BACK;
            case 1:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return MENU_PRACTICE_PLAY;
            case 2:
                action = MENU_ACT_LOAD_DATA;
                break;
            case 3:
                action = MENU_ACT_SAVE_DATA;
                break;
            case 4:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return MENU_PRACTICE_END;
            }
            break;
        }
        entry = MENU_ENTRY_SLIDE_IN;
        switch (action) {
        case -1:
            MenuSlideOutMain(mode);
            MenuBeginFrame();
            DrawSync(0);
            return 0;
        case MENU_ACT_BACK:
            MenuSlideOutMain(mode);
            MenuBeginFrame();
            DrawSync(0);
            return 0;
        case MENU_ACT_PLAY:
            cardEntry = MENU_ENTRY_SLIDE_IN;
            gCardListCursor = 0;
            gCardListScroll = 0;
            for (;;) {
                switch (cardEntry) {
                case MENU_ENTRY_SLIDE_IN:
                    cardRow = MenuSelectCardFile(MENU_ENTRY_SLIDE_IN);
                    break;
                case ENTRY_PLAY:
                    MenuSlideOutFileList();
                    MenuBeginFrame();
                    DrawSync(0);
                    return 1;
                case MENU_ENTRY_STAY:
                    cardRow = MenuSelectCardFile(MENU_ENTRY_STAY);
                    break;
                }
                if (cardRow == -1 || cardRow == CARD_LIST_BACK) {
                    gMenuReturnWindow = entry = MENU_ENTRY_RETURN; /* = MENU_WIN_CARD_LIST */
                    goto top;
                }
                gMenuCardFile = cardRow - CARD_LIST_FIRST_FILE;
                if (DialogConfirmReplay(0) == -1) {
                    cardEntry = MENU_ENTRY_STAY;
                    continue;
                }
                if ((short)ReplayCheckCard() == -1) {
                    gMenuDialog = MENU_DLG_NONE;
                    cardEntry = MENU_ENTRY_STAY;
                    continue;
                }
                switch (CardLoadReplay(gMenuCardFile)) {
                case CARD_LOAD_OK:
                    gMenuPlayedFile = gMenuCardFile;
                    cardEntry = ENTRY_PLAY;
                    break;
                case CARD_LOAD_BAD_DATA:
                    DialogShowFileBroken();
                    cardEntry = MENU_ENTRY_STAY;
                    break;
                default:
                    DialogShowLoadFailed();
                    cardEntry = MENU_ENTRY_STAY;
                    break;
                }
            }
        case MENU_ACT_SAVE:
            bufferEntry = MENU_ENTRY_SLIDE_IN;
            gBufferListCursor = 0;
            gBufferListScroll = 0;
            for (;;) {
                if (bufferEntry == MENU_ENTRY_SLIDE_IN) {
                    bufferRow = MenuSelectBufferReplay(MENU_ENTRY_SLIDE_IN);
                }
                if (bufferEntry == MENU_ENTRY_RETURN) {
                    gMenuMainWindow = MENU_WIN_BUFFER_LIST;
                    gMenuMainSlide = 0;
                    bufferRow = MenuSelectBufferReplay(MENU_ENTRY_RETURN);
                }
                if (bufferRow == -1) {
                    gMenuReturnWindow = MENU_WIN_BUFFER_LIST;
                    entry = MENU_ENTRY_RETURN;
                    goto top;
                }
                if (bufferRow == 0) {
                    gMenuReturnWindow = MENU_WIN_BUFFER_LIST;
                    entry = MENU_ENTRY_RETURN;
                    goto top;
                }
                nameEntry = MENU_ENTRY_SLIDE_IN;
                gMenuBufferReplay = gBufferListCursor + gBufferListScroll - 1;
                for (;;) {
                    short i;

                    gNameEntryClosed = 0;
                    if (nameEntry == ENTRY_NAME_DONE) {
                        break;
                    }
                    if (nameEntry == MENU_ENTRY_SLIDE_IN) { /* proposal: "FLD" and the field number */
                        for (i = 0; i != CARD_NAME_LENGTH; i++) {
                            gNameEntryText[i] = MENU_CHR_BLANK;
                        }
                        gNameEntryText[MENU_NAME_TEXT_LENGTH] = 0;
                        for (i = 0;; i++) {
                            u_char ch;
                            if ((ch = kDefaultNamePrefix[i]) == 0) {
                                break;
                            }
                            gNameEntryText[i] = ch;
                        }
                        if (gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber >= 10) {
                            gNameEntryText[i] =
                                gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber / 10 + TEXT_DIGIT;
                            gNameEntryText[i + 1] =
                                gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber % 10 + TEXT_DIGIT;
                        } else {
                            gNameEntryText[i] = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber + TEXT_DIGIT;
                        }
                        gNameEntryBlocks = ReplayGetInfo(gMenuBufferReplay)[REPLAY_INFO_BLOCKS];
                        gNameEntryResult = ReplayGetInfo(gMenuBufferReplay)[REPLAY_INFO_RESULT];
                        gNameEntryArea = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].area;
                        gMenuMainWindow = MENU_WIN_BUFFER_LIST;
                        gMenuMainSlide = 0;
                        nameResult = MenuEditReplayName(MENU_ENTRY_SLIDE_IN);
                    }
                    if (nameEntry == ENTRY_NAME_AGAIN) {
                        gMenuMainWindow = MENU_WIN_NAME_ENTRY;
                        gMenuMainSlide = 0;
                        nameResult = MenuEditReplayName(MENU_ENTRY_STAY);
                    }
                    if (nameResult == -1) {
                        gMenuReturnWindow = MENU_WIN_NAME_ENTRY;
                        bufferEntry = MENU_ENTRY_RETURN;
                        break;
                    }
                    if (nameResult == 0) {
                        i = DialogConfirmSaveReplay(0);
                        if (i == 0) {
                            if ((short)ReplaySaveWithDialogs(gMenuBufferReplay) == 0) {
                                gMenuDialog = MENU_DLG_NONE;
                                nameEntry = ENTRY_NAME_DONE;
                                bufferEntry = MENU_ENTRY_RETURN;
                            } else {
                                gMenuDialog = MENU_DLG_NONE;
                                nameEntry = ENTRY_NAME_AGAIN;
                            }
                        }
                        if (i == -1) {
                            gMenuDialog = MENU_DLG_NONE;
                            nameEntry = ENTRY_NAME_AGAIN;
                        }
                    }
                }
            }
        case MENU_ACT_DELETE:
            cardEntry = MENU_ENTRY_SLIDE_IN;
            gCardListCursor = 0;
            gCardListScroll = 0;
            for (;;) {
                switch (cardEntry) {
                case MENU_ENTRY_SLIDE_IN:
                    cardRow = MenuSelectCardFile(MENU_ENTRY_SLIDE_IN);
                    break;
                case ENTRY_PLAY: /* never set here */
                    MenuSlideOutFileList();
                    MenuBeginFrame();
                    DrawSync(0);
                    return 1;
                case MENU_ENTRY_STAY:
                    cardRow = MenuSelectCardFile(MENU_ENTRY_STAY);
                    break;
                }
                if (cardRow == -1 || cardRow == CARD_LIST_BACK) {
                    gMenuReturnWindow = entry = MENU_ENTRY_RETURN; /* = MENU_WIN_CARD_LIST */
                    goto top;
                }
                gMenuCardFile = cardRow - CARD_LIST_FIRST_FILE;
                if ((short)DialogConfirmDelete() == -1) {
                    cardEntry = MENU_ENTRY_STAY;
                    continue;
                }
                if ((short)ReplayDeleteFile(gMenuCardFile) == -1) {
                    gMenuDialog = MENU_DLG_NONE;
                    cardEntry = MENU_ENTRY_STAY;
                    continue;
                }
                DialogShowDeleteDone();
                cardEntry = MENU_ENTRY_STAY;
            }
        case MENU_ACT_RENAME:
            cardEntry = MENU_ENTRY_SLIDE_IN;
            gCardListCursor = 0;
            gCardListScroll = 0;
            for (;;) {
                switch (cardEntry) {
                case MENU_ENTRY_SLIDE_IN:
                    cardRow = MenuSelectCardFile(MENU_ENTRY_SLIDE_IN);
                    break;
                case MENU_ENTRY_STAY: /* never set here */
                    cardRow = MenuSelectCardFile(MENU_ENTRY_STAY);
                    break;
                case ENTRY_FROM_NAME:
                    gMenuMainWindow = MENU_WIN_CARD_LIST;
                    gMenuMainSlide = 0;
                    cardRow = MenuSelectCardFile(MENU_ENTRY_RETURN);
                    break;
                case ENTRY_PLAY: /* never set here */
                    MenuSlideOutFileList();
                    MenuBeginFrame();
                    DrawSync(0);
                    return 1;
                }
                if (cardRow == -1 || cardRow == CARD_LIST_BACK) {
                    gMenuReturnWindow = entry = MENU_ENTRY_RETURN; /* = MENU_WIN_CARD_LIST */
                    goto top;
                }
                gMenuCardFile = cardRow - CARD_LIST_FIRST_FILE;
                nameEntry = MENU_ENTRY_SLIDE_IN;
                for (;;) {
                    CardFileEntry *file;
                    short i;

                    gNameEntryClosed = 0;
                    if (nameEntry == ENTRY_NAME_DONE) {
                        break;
                    }
                    if (nameEntry == MENU_ENTRY_SLIDE_IN) {
                        file = CardGetFileEntry(gMenuCardFile);
                        for (i = 0; i != CARD_NAME_LENGTH; i++) {
                            gNameEntryText[i] = file->name[i];
                        }
                        gNameEntryText[MENU_NAME_TEXT_LENGTH] = 0;
                        for (i = 0; i < MENU_NAME_TEXT_LENGTH + 1; i++) {
                            gNameEntryOldText[i] = gNameEntryText[i];
                        }
                        gNameEntryText[MENU_NAME_LENGTH] = MENU_CHR_BLANK;
                        gNameEntryText[MENU_NAME_LENGTH + 1] = MENU_CHR_BLANK;
                        gNameEntryBlocks = file->blocks;
                        gNameEntryResult = file->result;
                        gNameEntryArea = gStageDefs[file->stage].area;
                        /* the wrong list: the name entry slides over the buffer list instead of the card list */
                        gMenuMainWindow = MENU_WIN_BUFFER_LIST;
                        gMenuMainSlide = 0;
                        nameResult = MenuEditReplayName(MENU_ENTRY_SLIDE_IN);
                    }
                    if (nameEntry == ENTRY_NAME_AGAIN) {
                        gMenuMainWindow = MENU_WIN_NAME_ENTRY;
                        gMenuMainSlide = 0;
                        nameResult = MenuEditReplayName(MENU_ENTRY_STAY);
                    }
                    if (nameResult == -1) {
                        gMenuReturnWindow = cardEntry = ENTRY_FROM_NAME; /* = MENU_WIN_NAME_ENTRY */
                        break;
                    }
                    if (nameResult == 0) {
                        i = DialogConfirmRename(0);
                        if (i == 0) {
                            if (ReplayRenameFile(gMenuCardFile) == 0) {
                                DialogShowRenameDone();
                                nameEntry = ENTRY_NAME_DONE;
                                gMenuDialog = MENU_DLG_NONE;
                                gMenuReturnWindow = cardEntry = ENTRY_FROM_NAME; /* = MENU_WIN_NAME_ENTRY */
                            } else {
                                gMenuDialog = MENU_DLG_NONE;
                                nameEntry = ENTRY_NAME_AGAIN;
                            }
                        }
                        if (i == -1) {
                            gMenuDialog = MENU_DLG_NONE;
                            nameEntry = ENTRY_NAME_AGAIN;
                        }
                    }
                }
            }
        case MENU_ACT_QUIT:
            if ((short)DialogConfirmQuit() == -1) {
                entry = MENU_ENTRY_STAY;
            } else {
                entry = ENTRY_LEAVE;
            }
            break;
        case MENU_ACT_LOAD_DATA:
            if ((short)DialogConfirmLoad() != 0 || (short)GameDataLoadWithDialogs() != 0) {
                entry = MENU_ENTRY_STAY;
            } else {
                entry = ENTRY_LEAVE;
            }
            break;
        case MENU_ACT_SAVE_DATA:
            if ((short)DialogConfirmSave() != 0 || (short)GameDataSaveWithDialogs() != 0) {
                entry = MENU_ENTRY_STAY;
            } else {
                entry = ENTRY_LEAVE_SAVED;
            }
            break;
        }
    }
}

/* Lets the player choose an item of the main window of a mode. entry and result: see menu.h. */
short MenuSelectMainItem(short entry, short mode) {
    short lastItem;

    lastItem = 0;
    switch (mode) {
    case MENU_MODE_REPLAY:
        gMenuMainWindow = MENU_WIN_REPLAY;
        lastItem = 4;
        if (entry == MENU_ENTRY_SLIDE_IN) {
            MenuSlideIn(MENU_WIN_REPLAY, 0);
        }
        break;
    case MENU_MODE_PAUSE_GAME:
        lastItem = 4;
        gMenuMainWindow = MENU_WIN_PAUSE;
        if (entry == MENU_ENTRY_SLIDE_IN) {
            MenuSlideIn(MENU_WIN_PAUSE, 0);
        }
        break;
    case MENU_MODE_PAUSE_REPLAY:
        gMenuMainWindow = MENU_WIN_ABORT;
        lastItem = 1;
        if (entry == MENU_ENTRY_SLIDE_IN) {
            MenuSlideIn(MENU_WIN_ABORT, 0);
        }
        break;
    case MENU_MODE_PRACTICE:
        gMenuMainWindow = MENU_WIN_PRACTICE;
        lastItem = 4;
        if (entry == MENU_ENTRY_SLIDE_IN) {
            MenuSlideIn(MENU_WIN_PRACTICE, 0);
        }
        break;
    }
    if (entry == MENU_ENTRY_RETURN) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    gMenuMainSlide = 0;
    do {
        MenuBeginFrame();
        if (((gPadPressed & PAD_UP) != 0) & (gMenuMainCursor != 0)) {
            SoundPlaySe(SE_CURSOR);
            gMenuMainCursor--;
        }
        if (((gPadPressed & PAD_DOWN) != 0) & (gMenuMainCursor < lastItem)) {
            SoundPlaySe(SE_CURSOR);
            gMenuMainCursor++;
        }
        MenuDraw();
        if (gPadPressed & PAD_CONFIRM) {
            SoundPlaySe(SE_CONFIRM);
            return gMenuMainCursor;
        }
    } while (!(gPadPressed & PAD_CANCEL));
    return -1;
}

/* Window texts. A window that slides is written from row hiddenRows of the screen map on, so only its upper
   rows are copied. The cursor blinks. */

void MenuBuildReplayMain(short hiddenRows, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_EMPTY);
    MenuPutFrame(&map[1][0], MENU_MAP_WIDTH, 7, MENU_CLUT_TEXT);
    MenuPutString(kTextReplayTitle, &map[1][1]);
    MenuPutString(kTextReplayBack, &map[2][2]);
    MenuPutString(kTextReplayPlay, &map[3][2]);
    MenuPutString(kTextReplaySave, &map[4][2]);
    MenuPutString(kTextReplayRename, &map[5][2]);
    MenuPutString(kTextReplayDelete, &map[6][2]);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[gMenuMainCursor + 2][1] = MENU_CHR_CURSOR | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows);
}

void MenuBuildReplayPause(short hiddenRows, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_EMPTY);
    MenuPutFrame(&map[1][0], MENU_MAP_WIDTH, 7, MENU_CLUT_TEXT);
    MenuPutString(kTextPauseTitle, &map[1][1]);
    MenuPutString(kTextPauseBack, &map[2][2]);
    MenuPutString(kTextPauseSave, &map[3][2]);
    MenuPutString(kTextPauseRename, &map[4][2]);
    MenuPutString(kTextPauseDelete, &map[5][2]);
    MenuPutString(kTextPauseQuit, &map[6][2]);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[gMenuMainCursor + 2][1] = MENU_CHR_CURSOR | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows);
}

void MenuBuildReplayAbort(short hiddenRows, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_EMPTY);
    MenuPutFrame(&map[2][0], MENU_MAP_WIDTH, 4, MENU_CLUT_TEXT);
    MenuPutString(kTextAbortTitle, &map[2][1]);
    MenuPutString(kTextAbortBack, &map[3][2]);
    MenuPutString(kTextAbortQuit, &map[4][2]);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[gMenuMainCursor + 3][1] = MENU_CHR_CURSOR | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows);
}

void MenuBuildPracticeMain(short hiddenRows, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;

    MENU_MAP_FILL(map, i, j, MENU_CELL_EMPTY);
    MenuPutFrame(&map[1][0], MENU_MAP_WIDTH, 7, MENU_CLUT_TEXT);
    MenuPutString(kTextPracticeTitle, &map[1][1]);
    MenuPutString(kTextPracticeBack, &map[2][2]);
    MenuPutString(kTextPracticePlay, &map[3][2]);
    MenuPutString(kTextPracticeLoad, &map[4][2]);
    MenuPutString(kTextPracticeSave, &map[5][2]);
    MenuPutString(kTextPracticeEnd, &map[6][2]);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[gMenuMainCursor + 2][1] = MENU_CHR_CURSOR | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows);
}

/* Lets the player choose a file on the memory card; the row CARD_LIST_DISPLAY switches between field number and
   size. When the card is inserted or removed, a message tells what is wrong with it (none for a card that is
   ready); the first pass always counts as a change.
   Result: row (CARD_LIST_*) or -1. */
short MenuSelectCardFile(short entry) {
    short present;
    short state;
    short wasPresent;
    int row;
    short changed;

    if (entry == MENU_ENTRY_SLIDE_IN) {
        MenuSlideIn(MENU_WIN_CARD_LIST, 1);
        gMenuSubWindow = MENU_WIN_NONE;
    }
    if (entry == MENU_ENTRY_RETURN) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    wasPresent = CardRefresh() == CARD_NONE; /* the opposite, so that the first pass sees a change */
    gMenuMainWindow = MENU_WIN_CARD_LIST;
    gMenuMainSlide = 0;
    for (;;) {
        state = CardPoll();
        present = state != CARD_NONE;
        changed = present ^ wasPresent;
        wasPresent = present;
        if (changed) {
            switch (state) {
            case CARD_NONE:
                DialogShowNoCard();
                break;
            case CARD_ERROR:
                DialogShowCardBroken();
                break;
            case 3: /* not a CARD_* state */
                DialogShowCardFull();
                break;
            case CARD_UNFORMATTED:
                DialogShowCardUnformatted();
                break;
            }
        }
        MenuBeginFrame();
        gMenuMainWindow = MENU_WIN_CARD_LIST;
        gMenuMainSlide = 0;
        MenuDraw();
        if (gPadPressed & PAD_UP) {
            MENU_LIST_UP(gCardListCursor, gCardListScroll);
        }
        if (gPadPressed & PAD_DOWN) {
            MENU_LIST_DOWN(gCardListCursor, gCardListScroll,
                           (gCardListCursor < MENU_LIST_ROWS - 1) &
                               (gCardListCursor < CardGetFileCount() + CARD_LIST_FIRST_FILE - 1),
                           (gCardListCursor == MENU_LIST_ROWS - 1) &
                               (gCardListScroll + gCardListCursor < CardGetFileCount() + CARD_LIST_FIRST_FILE - 1));
        }
        if (gPadPressed & PAD_CONFIRM) {
            row = gCardListCursor + gCardListScroll;
            if (row != CARD_LIST_DISPLAY) {
                if (row < CardGetFileCount() + CARD_LIST_FIRST_FILE) {
                    SoundPlaySe(SE_CONFIRM);
                    return gCardListCursor + gCardListScroll;
                }
            } else {
                SoundPlaySe(SE_CURSOR);
                gCardListShowBlocks = (gCardListShowBlocks + 1) & 1;
            }
        }
        if (gPadPressed & PAD_CANCEL) {
            return -1;
        }
    }
}

/* List of the replay files: free blocks (dashes: unknown), then "back", the display row and the files. */
void MenuBuildCardList(short hiddenRows, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;
    short *row;
    short *cells;
    CardFileEntry *file;
    short freeBlocks;

    MENU_MAP_FILL(map, i, j, MENU_CELL_EMPTY);
    MenuPutFrame(&map[0][0], MENU_MAP_WIDTH, 8, MENU_CLUT_TEXT);
    for (i = 0; i != MENU_LIST_ROWS; i++) {
        row = map[i + 2];
        cells = &row[2];
        switch (gCardListScroll + i) {
        case CARD_LIST_BACK:
            MenuPutString(kTextCardBack, cells);
            break;
        case CARD_LIST_DISPLAY:
            MenuPutString(kTextCardDisplay, cells);
            if (gCardListShowBlocks == 0) {
                MenuPutString(kTextCardByField, &row[9]);
            } else {
                MenuPutString(kTextCardByBlock, &row[9]);
            }
            break;
        default:
            if (gCardListScroll + i >= CardGetFileCount() + CARD_LIST_FIRST_FILE) {
                MenuPutString(kTextCardEmptyRow, cells);
                break;
            }
            file = CardGetFileEntry(gCardListScroll + i - CARD_LIST_FIRST_FILE);
            for (j = 0; j != CARD_NAME_LENGTH; j++) {
                if (file->name[j] == 0) {
                    break;
                }
                cells[j] = file->name[j] | TEXT_CLUT(MENU_CLUT_TEXT);
            }
            MENU_PUT_FILE_INFO(cells, 10, file);
            break;
        }
    }
    MenuPutString(kTextCardTitle, &map[0][1]);
    MenuPutString(kTextCardFreeBlocks, &map[1][2]);
    freeBlocks = CardGetFreeBlocks();
    if (freeBlocks >= 0) {
        map[1][13] = (freeBlocks % 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX);
#ifdef DREAMCAST /* a VMU has 200 blocks; the text has a dash in this column */
        if (freeBlocks >= 100) {
            map[1][11] = (freeBlocks / 100 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX);
            freeBlocks %= 100;
            map[1][12] = TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX);
        }
#endif
        if (freeBlocks >= 10) {
            map[1][12] = (freeBlocks / 10 + TEXT_DIGIT) | TEXT_CLUT(MENU_CLUT_BOX);
        }
    } else {
        map[1][13] = TEXT_DASH | TEXT_CLUT(MENU_CLUT_BOX);
        map[1][12] = TEXT_DASH | TEXT_CLUT(MENU_CLUT_BOX);
    }
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[gCardListCursor + 2][1] = MENU_CHR_CURSOR | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    if (gCardListScroll > 0) {
        map[1][1] = MENU_CHR_ARROW_UP | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    if (gCardListScroll + MENU_LIST_ROWS < CardGetFileCount() + CARD_LIST_FIRST_FILE) {
        map[7][1] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows);
}

/* Message box "play the replay", with name, field number or size and area icon of the selected file. */
void DialogBuildPlayConfirm(short closed, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;
    CardFileEntry *file;

    MENU_MAP_FILL(map, i, j, MENU_CELL_UNSET);
    MENU_MAP_PUT_ROWS(map, i, j, 4, 1, kDialogPlayConfirm, 2, 14);
    map[5][4] = MENU_CHR_CANCEL_BUTTON | TEXT_CLUT(MENU_CLUT_BOX);
    file = CardGetFileEntry(gMenuCardFile);
    for (i = 0; i != CARD_NAME_LENGTH; i++) {
        map[3][i + 2] = file->name[i] | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    MENU_PUT_FILE_INFO(map[3], 12, file);
    MenuPutFrame(&map[2][closed], (8 - closed) * 2, 5, MENU_CLUT_BOX);
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[6][14] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_BOX);
    }
    MENU_MAP_COPY_BOX(dst, map, i, j, closed, 2, 5, 0, 8);
}

/* Lets the player choose a replay in memory. Result: row (0 = "back", then the newest replay) or -1. */
short MenuSelectBufferReplay(short entry) {
    short shown;
    short chosen;

    if (entry == MENU_ENTRY_SLIDE_IN) {
        MenuSlideIn(MENU_WIN_BUFFER_LIST, 1);
        gMenuSubWindow = MENU_WIN_NONE;
    }
    if (entry == MENU_ENTRY_RETURN) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    for (;;) {
        MenuBeginFrame();
        if (gPadPressed & PAD_UP) {
            MENU_LIST_UP(gBufferListCursor, gBufferListScroll);
        }
        if (gPadPressed & PAD_DOWN) {
            MENU_LIST_DOWN(gBufferListCursor, gBufferListScroll,
                           (gBufferListCursor < MENU_LIST_ROWS - 1) & (gBufferListCursor < ReplayListRowCount() - 1),
                           (gBufferListCursor == MENU_LIST_ROWS - 1) &
                               (gBufferListScroll + gBufferListCursor < ReplayListRowCount() - 1));
        }
        gMenuMainWindow = MENU_WIN_BUFFER_LIST;
        gMenuMainSlide = 0;
        MenuDraw();
        shown = ReplayListGetRow(gBufferListCursor + gBufferListScroll);
        chosen = ReplayListGetRow(gBufferListCursor + gBufferListScroll);
        if (((gPadPressed & PAD_CONFIRM) != 0) & (shown != REPLAY_LIST_SEPARATOR) & (chosen != REPLAY_LIST_EMPTY)) {
            SoundPlaySe(SE_CONFIRM);
            return gBufferListCursor + gBufferListScroll;
        }
        if (gPadPressed & PAD_CANCEL) {
            return -1;
        }
    }
}

/* List of the replays in memory: number of replays, then "back" and the replays. */
void MenuBuildBufferList(short hiddenRows, u_short *dst) {
    short map[MENU_MAP_HEIGHT][MENU_MAP_WIDTH];
    short i, j;
    short count;
    short rest;
    short *cells;
    CardFileEntry *info; /* ReplayListGetInfo gives four shorts in the same order as CardFileEntry */

    MENU_MAP_FILL(map, i, j, MENU_CELL_EMPTY);
    MenuPutFrame(&map[0][0], MENU_MAP_WIDTH, 8, MENU_CLUT_TEXT);
    MenuPutString(kTextBufferTitle, &map[0][1]);
    MenuPutString(kTextBufferCount, &map[1][2]);
    count = ReplayListCountValid();
    rest = count % 100;
    map[1][13] = rest % 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    if (count >= 10) {
        map[1][12] = rest / 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    }
    if (count >= 100) {
        map[1][11] = count / 100 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
    }
    if (gMenuBlinkTimer & MENU_BLINK_ON) {
        map[gBufferListCursor + 2][1] = MENU_CHR_CURSOR | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    if (gBufferListScroll > 0) {
        map[1][1] = MENU_CHR_ARROW_UP | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    if (gBufferListScroll + MENU_LIST_ROWS < ReplayListRowCount()) {
        map[7][1] = MENU_CHR_ARROW_DOWN | TEXT_CLUT(MENU_CLUT_TEXT);
    }
    for (i = 0; i != MENU_LIST_ROWS; i++) {
        cells = &map[i + 2][2];
        switch (ReplayListGetRow(gBufferListScroll + i)) {
        case REPLAY_LIST_BACK:
            MenuPutString(kTextBufferBack, cells);
            break;
        case REPLAY_LIST_EMPTY:
            MenuPutString(kTextBufferEmptyRow, cells);
            break;
        case REPLAY_LIST_SEPARATOR:
            MenuPutString(kTextBufferSeparatorRow, cells);
            break;
        default:
            info = ReplayListGetInfo(gBufferListScroll + i);
            MenuPutString(kTextBufferFld, cells);
            if (gStageDefs[info->stage].fieldNumber >= 10) {
                cells[3] = gStageDefs[info->stage].fieldNumber / 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_TEXT));
                cells[4] = gStageDefs[info->stage].fieldNumber % 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_TEXT));
            } else {
                cells[3] = gStageDefs[info->stage].fieldNumber + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_TEXT));
            }
            cells[11] = info->blocks % 100 % 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
            if (info->blocks >= 10) {
                cells[10] = info->blocks % 100 / 10 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
            }
            if (info->blocks >= 100) {
                cells[9] = info->blocks / 100 + (TEXT_DIGIT | TEXT_CLUT(MENU_CLUT_BOX));
            }
            MENU_PUT_AREA_ICON(cells[12], gStageDefs[info->stage].area, info->result);
            break;
        }
    }
    MENU_MAP_COPY_WINDOW(dst, map, i, j, hiddenRows);
}

/* Lets the player write a name into gNameEntryText with a grid of characters. The cursor starts on "end".
   Result: 0 = "end" chosen, -1 = cancel. */
short MenuEditReplayName(short entry) {
    gNameCursor = 0;
    gNameGridColumn = NAME_GRID_END;
    gNameGridRow = 0;
    gNameGridScroll = 0;
    if (entry == MENU_ENTRY_SLIDE_IN) {
        MenuSlideIn(MENU_WIN_NAME_ENTRY, 1);
        gMenuSubWindow = MENU_WIN_NONE;
    }
    if (entry == MENU_ENTRY_RETURN) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    do {
        MenuBeginFrame();
        if (gPadPressed & PAD_CONFIRM) {
            if ((gNameGridRow == 0) & (gNameGridScroll == 0) &
                (gNameGridColumn >= NAME_GRID_LEFT && gNameGridColumn <= NAME_GRID_END)) {
                if (gNameGridColumn == NAME_GRID_END) {
                    SoundPlaySe(SE_CONFIRM);
                    gNameEntryClosed = 1;
                    return 0;
                }
                if ((gNameGridColumn == NAME_GRID_LEFT) & (gNameCursor != 0)) {
                    SoundPlaySe(SE_CONFIRM);
                    gNameCursor--;
                }
                if ((gNameGridColumn == NAME_GRID_RIGHT) & (gNameCursor < MENU_NAME_LENGTH - 1)) {
                    SoundPlaySe(SE_CONFIRM);
                    gNameCursor++;
                }
            } else {
                gNameEntryText[gNameCursor] = kNameGridChars[gNameGridScroll + gNameGridRow][gNameGridColumn];
                SoundPlaySe(SE_CONFIRM);
                if (gNameCursor < MENU_NAME_LENGTH - 1) {
                    gNameCursor++;
                }
            }
        }
        if (gPadPressed & PAD_UP) {
            MENU_LIST_UP(gNameGridRow, gNameGridScroll);
        }
        if (gPadPressed & PAD_DOWN) {
            MENU_LIST_DOWN(gNameGridRow, gNameGridScroll,
                           gNameGridRow < NAME_GRID_VISIBLE_ROWS - 1,
                           (gNameGridRow == NAME_GRID_VISIBLE_ROWS - 1) &
                               (gNameGridScroll < NAME_GRID_ROWS - NAME_GRID_VISIBLE_ROWS));
        }
        if (gPadPressed & PAD_RIGHT) {
            SoundPlaySe(SE_CURSOR);
            if (gNameGridColumn < NAME_GRID_COLUMNS - 1) {
                gNameGridColumn++;
            } else {
                gNameGridColumn = 0;
            }
        }
        if (gPadPressed & PAD_LEFT) {
            SoundPlaySe(SE_CURSOR);
            if (gNameGridColumn != 0) {
                gNameGridColumn--;
            } else {
                gNameGridColumn = NAME_GRID_COLUMNS - 1;
            }
        }
        gMenuMainWindow = MENU_WIN_NAME_ENTRY;
        gMenuMainSlide = 0;
        MenuDraw();
    } while (!(gPadPressed & PAD_CANCEL));
    return -1;
}
