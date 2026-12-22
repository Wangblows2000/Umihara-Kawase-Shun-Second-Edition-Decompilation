#include "common.h"
#include "psyq/libgpu.h"
#include "game/input.h"
#include "game/menu.h"
#include "game/replay.h"
#include "game/save.h"
#include "game/sound.h"
#include "game/stage.h"

short gMenuBlinkTimer;
short gMenuMainCursor;

unsigned int gPadPressed;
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

int MenuRunMode(short mode, void (*cb)(void)) {
    DR_MODE dm[2][8];
    DR_MODE *dmp[2];
    SPRT sp[2][178];
    SPRT *spp[2];
    short r;
    short k;
    short state;
    short sel;
    short res;
    short sub;
    short sub2;
    short sub3;

    sel = 0;
    dmp[0] = dm[0];
    dmp[1] = dm[1];
    gMenuDrawModes = dmp;
    spp[0] = sp[0];
    spp[1] = sp[1];
    r = 0;
    gMenuSprites = spp;
    res = 0;
    MenuResetState();
    state = 0;
    gCardListShowBlocks = 0;
    SetDispMask(1);
    k = 0;
    gMenuDrawCallback = cb;
    for (;;) {
    top:
        switch (mode) {
        case 0:
            if (k == 0) {
                state = MenuSelectMainItem(0, 0);
            } else {
                gMenuMainWindow = 0;
                state = MenuSelectMainItem(1, 0);
            }
            if (state >= 0) {
                state = kReplayMenuActions[state];
            }
            break;
        case 1:
            switch (k) {
            case 0:
                state = MenuSelectMainItem(0, 1);
                break;
            case 1:
                state = MenuSelectMainItem(1, 1);
                break;
            case 2:
                state = MenuSelectMainItem(2, 1);
                break;
            case -1:
                MenuSlideOutMain(1);
                MenuBeginFrame();
                DrawSync(0);
                return -1;
            }
            switch (state) {
            case 1:
                state = 2;
                break;
            case 2:
                state = 4;
                break;
            case 3:
                state = 3;
                break;
            case 4:
                state = 5;
                break;
            }
            break;
        case 2:
            switch (k) {
            case 0:
                state = MenuSelectMainItem(0, 2);
                break;
            case 1:
                state = MenuSelectMainItem(1, 2);
                break;
            case 2:
                state = MenuSelectMainItem(2, 2);
                break;
            case -1:
                MenuSlideOutMain(2);
                MenuBeginFrame();
                DrawSync(0);
                return -1;
            }
            if (state == 1) {
                state = 5;
            }
            break;
        case 3:
            switch (k) {
            case 0:
                state = MenuSelectMainItem(0, 3);
                break;
            case 2:
                state = MenuSelectMainItem(2, 3);
                break;
            case -1:
                MenuSlideOutMain(3);
                MenuBeginFrame();
                DrawSync(0);
                return 2;
            case -2:
                MenuSlideOutMain(3);
                MenuBeginFrame();
                DrawSync(0);
                return 3;
            }
            switch (state) {
            case -1:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return -1;
            case 0:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return 0;
            case 1:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return 1;
            case 2:
                state = 6;
                break;
            case 3:
                state = 7;
                break;
            case 4:
                MenuSlideOutMain(mode);
                MenuBeginFrame();
                DrawSync(0);
                return 4;
            }
            break;
        }
        k = 0;
        switch (state) {
        case -1:
            MenuSlideOutMain(mode);
            MenuBeginFrame();
            DrawSync(0);
            return 0;
        case 0:
            MenuSlideOutMain(mode);
            MenuBeginFrame();
            DrawSync(0);
            return 0;
        case 1:
            sub = 0;
            gCardListCursor = 0;
            gCardListScroll = 0;
            for (;;) {
                switch (sub) {
                case 0:
                    sel = MenuSelectCardFile(0);
                    break;
                case 1:
                    MenuSlideOutFileList();
                    MenuBeginFrame();
                    DrawSync(0);
                    return 1;
                case 2:
                    sel = MenuSelectCardFile(2);
                    break;
                }
                if (sel == -1 || sel == 0) {
                    gMenuReturnWindow = k = 1;
                    goto top;
                }
                gMenuCardFile = sel - 2;
                if (DialogConfirmReplay(0) == -1) {
                    sub = 2;
                    continue;
                }
                if ((short)ReplayCheckCard() == -1) {
                    gMenuDialog = -1;
                    sub = 2;
                    continue;
                }
                switch (CardLoadReplay(gMenuCardFile)) {
                case 0:
                    gMenuPlayedFile = gMenuCardFile;
                    sub = 1;
                    break;
                case 4:
                    DialogShowFileBroken();
                    sub = 2;
                    break;
                default:
                    DialogShowLoadFailed();
                    sub = 2;
                    break;
                }
            }
        case 2:
            sub3 = 0;
            gBufferListCursor = 0;
            gBufferListScroll = 0;
            for (;;) {
                if (sub3 == 0) {
                    r = MenuSelectBufferReplay(0);
                }
                if (sub3 == 1) {
                    gMenuMainWindow = 2;
                    gMenuMainSlide = 0;
                    r = MenuSelectBufferReplay(1);
                }
                if (r == -1) {
                    gMenuReturnWindow = 2;
                    k = 1;
                    goto top;
                }
                if (r == 0) {
                    gMenuReturnWindow = 2;
                    k = 1;
                    goto top;
                }
                sub2 = 0;
                gMenuBufferReplay = gBufferListCursor + gBufferListScroll - 1;
                for (;;) {
                    short i;

                    gNameEntryClosed = 0;
                    if (sub2 == -2) {
                        break;
                    }
                    if (sub2 == 0) {
                        for (i = 0; i != 8; i++) {
                            gNameEntryText[i] = 0x40;
                        }
                        gNameEntryText[8] = 0;
                        for (i = 0;; i++) {
                            unsigned char ch;
                            if ((ch = kDefaultNamePrefix[i]) == 0) {
                                break;
                            }
                            gNameEntryText[i] = ch;
                        }
                        if (gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber >= 10) {
                            gNameEntryText[i] = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber / 10 + 0x10;
                            gNameEntryText[i + 1] = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber % 10 + 0x10;
                        } else {
                            gNameEntryText[i] = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].fieldNumber + 0x10;
                        }
                        gNameEntryBlocks = ReplayGetInfo(gMenuBufferReplay)[3];
                        gNameEntryResult = ReplayGetInfo(gMenuBufferReplay)[2];
                        gNameEntryArea = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].area;
                        gMenuMainWindow = 2;
                        gMenuMainSlide = 0;
                        res = MenuEditReplayName(0);
                    }
                    if (sub2 == 1) {
                        gMenuMainWindow = 3;
                        gMenuMainSlide = 0;
                        res = MenuEditReplayName(2);
                    }
                    if (res == -1) {
                        gMenuReturnWindow = 3;
                        sub3 = 1;
                        break;
                    }
                    if (res == 0) {
                        i = DialogConfirmSaveReplay(0);
                        if (i == 0) {
                            if ((short)ReplaySaveWithDialogs(gMenuBufferReplay) == 0) {
                                gMenuDialog = -1;
                                sub2 = -2;
                                sub3 = 1;
                            } else {
                                gMenuDialog = -1;
                                sub2 = 1;
                            }
                        }
                        if (i == -1) {
                            gMenuDialog = -1;
                            sub2 = 1;
                        }
                    }
                }
            }
        case 3:
            sub = 0;
            gCardListCursor = 0;
            gCardListScroll = 0;
            for (;;) {
                switch (sub) {
                case 0:
                    sel = MenuSelectCardFile(0);
                    break;
                case 1:
                    MenuSlideOutFileList();
                    MenuBeginFrame();
                    DrawSync(0);
                    return 1;
                case 2:
                    sel = MenuSelectCardFile(2);
                    break;
                }
                if (sel == -1 || sel == 0) {
                    gMenuReturnWindow = k = 1;
                    goto top;
                }
                gMenuCardFile = sel - 2;
                if ((short)DialogConfirmDelete() == -1) {
                    sub = 2;
                    continue;
                }
                if ((short)ReplayDeleteFile(gMenuCardFile) == -1) {
                    gMenuDialog = -1;
                    sub = 2;
                    continue;
                }
                DialogShowDeleteDone();
                sub = 2;
            }
        case 4:
            sub = 0;
            gCardListCursor = 0;
            gCardListScroll = 0;
            for (;;) {
                switch (sub) {
                case 0:
                    sel = MenuSelectCardFile(0);
                    break;
                case 2:
                    sel = MenuSelectCardFile(2);
                    break;
                case 3:
                    gMenuMainWindow = 1;
                    gMenuMainSlide = 0;
                    sel = MenuSelectCardFile(1);
                    break;
                case 1:
                    MenuSlideOutFileList();
                    MenuBeginFrame();
                    DrawSync(0);
                    return 1;
                }
                if (sel == -1 || sel == 0) {
                    gMenuReturnWindow = k = 1;
                    goto top;
                }
                gMenuCardFile = sel - 2;
                sub2 = 0;
                for (;;) {
                    CardFileEntry *p;
                    short i;

                    gNameEntryClosed = 0;
                    if (sub2 == -2) {
                        break;
                    }
                    if (sub2 == 0) {
                        p = CardGetFileEntry(gMenuCardFile);
                        for (i = 0; i != 8; i++) {
                            gNameEntryText[i] = p->name[i];
                        }
                        gNameEntryText[8] = 0;
                        for (i = 0; i < 9; i++) {
                            gNameEntryOldText[i] = gNameEntryText[i];
                        }
                        gNameEntryText[6] = 0x40;
                        gNameEntryText[7] = 0x40;
                        gNameEntryBlocks = p->blocks;
                        gNameEntryResult = p->result;
                        gNameEntryArea = gStageDefs[p->stage].area;
                        gMenuMainWindow = 2;
                        gMenuMainSlide = 0;
                        res = MenuEditReplayName(0);
                    }
                    if (sub2 == 1) {
                        gMenuMainWindow = 3;
                        gMenuMainSlide = 0;
                        res = MenuEditReplayName(2);
                    }
                    if (res == -1) {
                        gMenuReturnWindow = sub = 3;
                        break;
                    }
                    if (res == 0) {
                        i = DialogConfirmRename(0);
                        if (i == 0) {
                            if (ReplayRenameFile(gMenuCardFile) == 0) {
                                DialogShowRenameDone();
                                sub2 = -2;
                                gMenuDialog = -1;
                                gMenuReturnWindow = sub = 3;
                            } else {
                                gMenuDialog = -1;
                                sub2 = 1;
                            }
                        }
                        if (i == -1) {
                            gMenuDialog = -1;
                            sub2 = 1;
                        }
                    }
                }
            }
        case 5:
            if ((short)DialogConfirmQuit() == -1) {
                k = 2;
            } else {
                k = -1;
            }
            break;
        case 6:
            if ((short)DialogConfirmLoad() != 0 || (short)GameDataLoadWithDialogs() != 0) {
                k = 2;
            } else {
                k = -1;
            }
            break;
        case 7:
            if ((short)DialogConfirmSave() != 0 || (short)GameDataSaveWithDialogs() != 0) {
                k = 2;
            } else {
                k = -2;
            }
            break;
        }
    }
}

short MenuSelectMainItem(short flag, short mode) {
    short max;

    max = 0;
    switch (mode) {
    case 0:
        gMenuMainWindow = 0;
        max = 4;
        if (flag == 0) {
            MenuSlideIn(0, 0);
        }
        break;
    case 1:
        max = 4;
        gMenuMainWindow = 4;
        if (flag == 0) {
            MenuSlideIn(4, 0);
        }
        break;
    case 2:
        gMenuMainWindow = 5;
        max = 1;
        if (flag == 0) {
            MenuSlideIn(5, 0);
        }
        break;
    case 3:
        gMenuMainWindow = 6;
        max = 4;
        if (flag == 0) {
            MenuSlideIn(6, 0);
        }
        break;
    }
    if (flag == 1) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    gMenuMainSlide = 0;
    do {
        MenuBeginFrame();
        if (((gPadPressed >> 12) & 1) & (gMenuMainCursor != 0)) {
            SoundPlaySe(0x15);
            gMenuMainCursor--;
        }
        if (((gPadPressed >> 14) & 1) & (gMenuMainCursor < max)) {
            SoundPlaySe(0x15);
            gMenuMainCursor++;
        }
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            return gMenuMainCursor;
        }
    } while (!(gPadPressed & 0x40));
    return -1;
}

void MenuBuildReplayMain(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    MenuPutFrame(&buf[1][0], 16, 7, 1);
    MenuPutString(kTextReplayTitle, &buf[1][1]);
    MenuPutString(kTextReplayBack, &buf[2][2]);
    MenuPutString(kTextReplayPlay, &buf[3][2]);
    MenuPutString(kTextReplaySave, &buf[4][2]);
    MenuPutString(kTextReplayRename, &buf[5][2]);
    MenuPutString(kTextReplayDelete, &buf[6][2]);
    if (gMenuBlinkTimer & 8) {
        buf[gMenuMainCursor + 2][1] = 0x1CA;
    }
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

void MenuBuildReplayPause(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    MenuPutFrame(&buf[1][0], 16, 7, 1);
    MenuPutString(kTextPauseTitle, &buf[1][1]);
    MenuPutString(kTextPauseBack, &buf[2][2]);
    MenuPutString(kTextPauseSave, &buf[3][2]);
    MenuPutString(kTextPauseRename, &buf[4][2]);
    MenuPutString(kTextPauseDelete, &buf[5][2]);
    MenuPutString(kTextPauseQuit, &buf[6][2]);
    if (gMenuBlinkTimer & 8) {
        buf[gMenuMainCursor + 2][1] = 0x1CA;
    }
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

void MenuBuildReplayAbort(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    MenuPutFrame(&buf[2][0], 16, 4, 1);
    MenuPutString(kTextAbortTitle, &buf[2][1]);
    MenuPutString(kTextAbortBack, &buf[3][2]);
    MenuPutString(kTextAbortQuit, &buf[4][2]);
    if (gMenuBlinkTimer & 8) {
        buf[gMenuMainCursor + 3][1] = 0x1CA;
    }
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

void MenuBuildPracticeMain(short n, unsigned short *dst) {
    short buf[8][16];
    short i, y, x;

    for (y = 0; y != 8; y++) {
        for (x = 0; x != 16; x++) {
            buf[y][x] = 0;
        }
    }
    MenuPutFrame(&buf[1][0], 16, 7, 1);
    MenuPutString(kTextPracticeTitle, &buf[1][1]);
    MenuPutString(kTextPracticeBack, &buf[2][2]);
    MenuPutString(kTextPracticePlay, &buf[3][2]);
    MenuPutString(kTextPracticeLoad, &buf[4][2]);
    MenuPutString(kTextPracticeSave, &buf[5][2]);
    MenuPutString(kTextPracticeEnd, &buf[6][2]);
    if (gMenuBlinkTimer & 8) {
        buf[gMenuMainCursor + 2][1] = 0x1CA;
    }
    i = y;
    for (y = 0; y != i - n; y++) {
        for (x = 0; x != 16; x++) {
            *dst++ = buf[y][x];
        }
    }
}

short MenuSelectCardFile(short flag) {
    short cur;
    short r;
    short prev;
    int s;
    short chg;

    if (flag == 0) {
        MenuSlideIn(1, 1);
        gMenuSubWindow = -1;
    }
    if (flag == 1) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    prev = CardRefresh() == 1;
    gMenuMainWindow = 1;
    gMenuMainSlide = 0;
    for (;;) {
        r = CardPoll();
        cur = r != 1;
        chg = cur ^ prev;
        prev = cur;
        if (chg) {
            switch (r) {
            case 1:
                DialogShowNoCard();
                break;
            case 2:
                DialogShowCardBroken();
                break;
            case 3:
                DialogShowCardFull();
                break;
            case 4:
                DialogShowCardUnformatted();
                break;
            }
        }
        MenuBeginFrame();
        gMenuMainWindow = 1;
        gMenuMainSlide = 0;
        MenuDraw();
        if (gPadPressed & 0x1000) {
            do {
                if (gCardListCursor != 0) {
                    SoundPlaySe(0x15);
                    gCardListCursor--;
                    break;
                }
                if (gCardListScroll != 0) {
                    SoundPlaySe(0x15);
                    gCardListScroll--;
                }
            } while (0);
        }
        if (gPadPressed & 0x4000) {
            do {
                if ((gCardListCursor < 4) & (gCardListCursor < CardGetFileCount() + 1)) {
                    SoundPlaySe(0x15);
                    gCardListCursor++;
                    break;
                }
                if ((gCardListCursor == 4) & (gCardListScroll + gCardListCursor < CardGetFileCount() + 1)) {
                    SoundPlaySe(0x15);
                    gCardListScroll++;
                }
            } while (0);
        }
        if (gPadPressed & 0x80) {
            s = gCardListCursor + gCardListScroll;
            if (s != 1) {
                if (s < CardGetFileCount() + 2) {
                    SoundPlaySe(0x14);
                    return gCardListCursor + gCardListScroll;
                }
            } else {
                SoundPlaySe(0x15);
                gCardListShowBlocks = (gCardListShowBlocks + 1) & 1;
            }
        }
        if (gPadPressed & 0x40) {
            return -1;
        }
    }
}

void MenuBuildCardList(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short *row;
    short *p;
    CardFileEntry *r;
    short v;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = 0;
        }
    }
    MenuPutFrame(&buf[0][0], 16, 8, 1);
    for (i = 0; i != 5; i++) {
        row = buf[i + 2];
        p = &row[2];
        switch (gCardListScroll + i) {
        case 0:
            MenuPutString(kTextCardBack, p);
            break;
        case 1:
            MenuPutString(kTextCardDisplay, p);
            if (gCardListShowBlocks == 0) {
                MenuPutString(kTextCardByField, &row[9]);
            } else {
                MenuPutString(kTextCardByBlock, &row[9]);
            }
            break;
        default:
            if (gCardListScroll + i >= CardGetFileCount() + 2) {
                MenuPutString(kTextCardEmptyRow, p);
                break;
            }
            r = CardGetFileEntry(gCardListScroll + i - 2);
            for (j = 0; j != 8; j++) {
                if (r->name[j] == 0) {
                    break;
                }
                p[j] = r->name[j] | 0x100;
            }
            if (gCardListShowBlocks == 0) {
                p[11] = (gStageDefs[r->stage].fieldNumber % 10 + 0x10) | 0x500;
                if (gStageDefs[r->stage].fieldNumber >= 10) {
                    p[10] = (gStageDefs[r->stage].fieldNumber / 10 + 0x10) | 0x500;
                }
            } else {
                p[11] = (r->blocks % 10 + 0x10) | 0x500;
                if (r->blocks >= 10) {
                    p[10] = (r->blocks / 10 + 0x10) | 0x500;
                }
            }
            if (r->result == 0) {
                p[12] = (gStageDefs[r->stage].area + 0xD0) | 0x100;
            }
            if (r->result == 1) {
                p[12] = (gStageDefs[r->stage].area + 0xD0) | 0x200;
            }
            if (r->result == 2) {
                p[12] = (gStageDefs[r->stage].area + 0xD0) | 0x300;
            }
            break;
        }
    }
    MenuPutString(kTextCardTitle, &buf[0][1]);
    MenuPutString(kTextCardFreeBlocks, &buf[1][2]);
    v = CardGetFreeBlocks();
    if (v >= 0) {
        buf[1][13] = (v % 10 + 0x10) | 0x500;
        if (v >= 10) {
            buf[1][12] = (v / 10 + 0x10) | 0x500;
        }
    } else {
        buf[1][13] = 0x550;
        buf[1][12] = 0x550;
    }
    if (gMenuBlinkTimer & 8) {
        buf[gCardListCursor + 2][1] = 0x1CA;
    }
    if (gCardListScroll > 0) {
        buf[1][1] = 0x1C8;
    }
    if (gCardListScroll + 5 < CardGetFileCount() + 2) {
        buf[7][1] = 0x1C9;
    }
    for (i = 0; i != 8 - n; i++) {
        for (j = 0; j != 16; j++) {
            *dst++ = buf[i][j];
        }
    }
}

short gMenuCardFile;

void DialogBuildPlayConfirm(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    CardFileEntry *p;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = kDialogPlayConfirm[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    p = CardGetFileEntry(gMenuCardFile);
    for (i = 0; i != 8; i++) {
        buf[3][i + 2] = p->name[i] | 0x100;
    }
    if (gCardListShowBlocks == 0) {
        buf[3][13] = (gStageDefs[p->stage].fieldNumber % 10 + 0x10) | 0x500;
        if (gStageDefs[p->stage].fieldNumber >= 10) {
            buf[3][12] = (gStageDefs[p->stage].fieldNumber / 10 + 0x10) | 0x500;
        }
    } else {
        buf[3][13] = (p->blocks % 10 + 0x10) | 0x500;
        if (p->blocks >= 10) {
            buf[3][12] = (p->blocks / 10 + 0x10) | 0x500;
        }
    }
    if (p->result == 0) {
        buf[3][14] = (gStageDefs[p->stage].area + 0xD0) | 0x100;
    }
    if (p->result == 1) {
        buf[3][14] = (gStageDefs[p->stage].area + 0xD0) | 0x200;
    }
    if (p->result == 2) {
        buf[3][14] = (gStageDefs[p->stage].area + 0xD0) | 0x300;
    }
    MenuPutFrame(&buf[2][n], (8 - n) * 2, 5, 5);
    if (gMenuBlinkTimer & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 32;
    for (i = 2; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

short MenuSelectBufferReplay(short flag) {
    short a;
    short b;

    if (flag == 0) {
        MenuSlideIn(2, 1);
        gMenuSubWindow = -1;
    }
    if (flag == 1) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    for (;;) {
        MenuBeginFrame();
        if (gPadPressed & 0x1000) {
            do {
                if (gBufferListCursor != 0) {
                    SoundPlaySe(0x15);
                    gBufferListCursor--;
                    break;
                }
                if (gBufferListScroll != 0) {
                    SoundPlaySe(0x15);
                    gBufferListScroll--;
                }
            } while (0);
        }
        if (gPadPressed & 0x4000) {
            do {
                if ((gBufferListCursor < 4) & (gBufferListCursor < ReplayListRowCount() - 1)) {
                    SoundPlaySe(0x15);
                    gBufferListCursor++;
                    break;
                }
                if ((gBufferListCursor == 4) & (gBufferListScroll + gBufferListCursor < ReplayListRowCount() - 1)) {
                    SoundPlaySe(0x15);
                    gBufferListScroll++;
                }
            } while (0);
        }
        gMenuMainWindow = 2;
        gMenuMainSlide = 0;
        MenuDraw();
        a = ReplayListGetRow(gBufferListCursor + gBufferListScroll);
        b = ReplayListGetRow(gBufferListCursor + gBufferListScroll);
        if (((gPadPressed >> 7) & 1) & (a != -1) & (b != -2)) {
            SoundPlaySe(0x14);
            return gBufferListCursor + gBufferListScroll;
        }
        if (gPadPressed & 0x40) {
            return -1;
        }
    }
}

void MenuBuildBufferList(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short v;
    short r;
    short *p;
    CardFileEntry *e;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = 0;
        }
    }
    MenuPutFrame(&buf[0][0], 16, 8, 1);
    MenuPutString(kTextBufferTitle, &buf[0][1]);
    MenuPutString(kTextBufferCount, &buf[1][2]);
    v = ReplayListCountValid();
    r = v % 100;
    buf[1][13] = r % 10 + 0x510;
    if (v >= 10) {
        buf[1][12] = r / 10 + 0x510;
    }
    if (v >= 100) {
        buf[1][11] = v / 100 + 0x510;
    }
    if (gMenuBlinkTimer & 8) {
        buf[gBufferListCursor + 2][1] = 0x1CA;
    }
    if (gBufferListScroll > 0) {
        buf[1][1] = 0x1C8;
    }
    if (gBufferListScroll + 5 < ReplayListRowCount()) {
        buf[7][1] = 0x1C9;
    }
    for (i = 0; i != 5; i++) {
        p = &buf[i + 2][2];
        switch (ReplayListGetRow(gBufferListScroll + i)) {
        case -3:
            MenuPutString(kTextBufferBack, p);
            break;
        case -2:
            MenuPutString(kTextBufferEmptyRow, p);
            break;
        case -1:
            MenuPutString(kTextBufferLostRow, p);
            break;
        default:
            e = ReplayListGetInfo(gBufferListScroll + i);
            MenuPutString(kTextBufferFld, p);
            if (gStageDefs[e->stage].fieldNumber >= 10) {
                p[3] = gStageDefs[e->stage].fieldNumber / 10 + 0x110;
                p[4] = gStageDefs[e->stage].fieldNumber % 10 + 0x110;
            } else {
                p[3] = gStageDefs[e->stage].fieldNumber + 0x110;
            }
            p[11] = e->blocks % 100 % 10 + 0x510;
            if (e->blocks >= 10) {
                p[10] = e->blocks % 100 / 10 + 0x510;
            }
            if (e->blocks >= 100) {
                p[9] = e->blocks / 100 + 0x510;
            }
            if (e->result == 0) {
                p[12] = (gStageDefs[e->stage].area + 0xD0) | 0x100;
            }
            if (e->result == 1) {
                p[12] = (gStageDefs[e->stage].area + 0xD0) | 0x200;
            }
            if (e->result == 2) {
                p[12] = (gStageDefs[e->stage].area + 0xD0) | 0x300;
            }
            break;
        }
    }
    for (i = 0; i != 8 - n; i++) {
        for (j = 0; j != 16; j++) {
            *dst++ = buf[i][j];
        }
    }
}

short MenuEditReplayName(short flag) {
    gNameCursor = 0;
    gNameGridColumn = 13;
    gNameGridRow = 0;
    gNameGridScroll = 0;
    if (flag == 0) {
        MenuSlideIn(3, 1);
        gMenuSubWindow = -1;
    }
    if (flag == 1) {
        MenuSlideOut(gMenuReturnWindow, 1);
    }
    do {
        MenuBeginFrame();
        if (gPadPressed & 0x80) {
            if ((gNameGridRow == 0) & (gNameGridScroll == 0) & (gNameGridColumn >= 11 && gNameGridColumn <= 13)) {
                if (gNameGridColumn == 13) {
                    SoundPlaySe(0x14);
                    gNameEntryClosed = 1;
                    return 0;
                }
                if ((gNameGridColumn == 11) & (gNameCursor != 0)) {
                    SoundPlaySe(0x14);
                    gNameCursor--;
                }
                if ((gNameGridColumn == 12) & (gNameCursor < 5)) {
                    SoundPlaySe(0x14);
                    gNameCursor++;
                }
            } else {
                gNameEntryText[gNameCursor] = kNameGridChars[gNameGridScroll + gNameGridRow][gNameGridColumn];
                SoundPlaySe(0x14);
                if (gNameCursor < 5) {
                    gNameCursor++;
                }
            }
        }
        if (gPadPressed & 0x1000) {
            do {
                if (gNameGridRow != 0) {
                    SoundPlaySe(0x15);
                    gNameGridRow--;
                    break;
                }
                if (gNameGridScroll != 0) {
                    SoundPlaySe(0x15);
                    gNameGridScroll--;
                }
            } while (0);
        }
        if (gPadPressed & 0x4000) {
            do {
                if (gNameGridRow < 4) {
                    SoundPlaySe(0x15);
                    gNameGridRow++;
                    break;
                }
                if ((gNameGridRow == 4) & (gNameGridScroll < 3)) {
                    SoundPlaySe(0x15);
                    gNameGridScroll++;
                }
            } while (0);
        }
        if (gPadPressed & 0x2000) {
            SoundPlaySe(0x15);
            if (gNameGridColumn < 13) {
                gNameGridColumn++;
            } else {
                gNameGridColumn = 0;
            }
        }
        if (gPadPressed & 0x8000) {
            SoundPlaySe(0x15);
            if (gNameGridColumn != 0) {
                gNameGridColumn--;
            } else {
                gNameGridColumn = 13;
            }
        }
        gMenuMainWindow = 3;
        gMenuMainSlide = 0;
        MenuDraw();
    } while (!(gPadPressed & 0x40));
    return -1;
}
