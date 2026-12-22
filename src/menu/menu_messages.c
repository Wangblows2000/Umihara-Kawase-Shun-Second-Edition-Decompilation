#include "common.h"

short gMenuDialog;
short gMenuDialogClosed;
int gPadPressed;
short gMenuMainSlide;
short gMenuSubSlide;
short gMenuMainWindow;
short gMenuSubWindow;
extern char gNameEntryText[];

short CardPoll(void);
short CardRefresh(void);
short CardDeleteReplay(short);
short CardRenameReplay(void *, short);
short ReplayGetCount(void);
short *ReplayGetInfo(short);
void DialogShowReplayFailed(void);
void DialogShowDeleteFailed(void);

void DialogShowNoCard(void) {
    gMenuDialog = 3;
    gMenuDialogClosed = 7;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(7);
}

void DialogShowCardBroken(void) {
    gMenuDialog = 4;
    gMenuDialogClosed = 7;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(7);
}

void DialogShowCardFull(void) {
    gMenuDialog = 5;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(8);
}

int DialogConfirmFormat(void) {
    gMenuDialog = 6;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & 0x40));
    DialogClose(8);
    return -1;
}

void DialogShowFormatDone(void) {
    gMenuDialog = 7;
    gMenuDialogClosed = 7;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(7);
}

void DialogShowFormatFailed(void) {
    gMenuDialog = 8;
    gMenuDialogClosed = 7;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(8);
}

void DialogShowCardUnformatted(void) {
    gMenuDialog = 0x18;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(8);
}

/* a0 is not used; the only caller (MenuRunMode) passes 0 and sign-extends
 * the result to short. */
short DialogConfirmReplay(int a0) {
    gMenuDialog = 9;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & 0x40));
    DialogClose(8);
    return -1;
}

int ReplayCheckCard(void) {
    short r = CardPoll();

    if (r == 0 || r == 3) {
        return 0;
    }
    DialogShowReplayFailed();
    return -1;
}

void DialogShowReplayFailed(void) {
    gMenuDialog = 0xA;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}

int ReplayDeleteFile(short a0) {
    switch (CardRefresh()) {
    case 0:
        if (CardDeleteReplay(a0) == 0) {
            return 0;
        }
        DialogShowDeleteFailed();
        return -1;
    case 3:
        if (CardDeleteReplay(a0) == 0) {
            return 0;
        }
    }
    DialogShowDeleteFailed();
    return -1;
}

void DialogShowDeleteFailed(void) {
    gMenuDialog = 0xB;
    gMenuDialogClosed = 6;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(6);
}

int DialogConfirmDelete(void) {
    gMenuDialog = 0xC;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x800) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & 0x40));
    DialogClose(8);
    return -1;
}

void DialogShowDeleteDone(void) {
    gMenuDialog = 0xD;
    gMenuDialogClosed = 4;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
    } while (!(gPadPressed & 0xC0));
    DialogClose(4);
}

int DialogConfirmQuit(void) {
    gMenuDialog = 0xE;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & 0x40));
    DialogClose(8);
    return -1;
}

int DialogConfirmLoad(void) {
    gMenuDialog = 0x11;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & 0x40));
    DialogClose(8);
    return -1;
}

int DialogConfirmSave(void) {
    gMenuDialog = 0x12;
    gMenuDialogClosed = 8;
    DialogOpen();
    do {
        MenuBeginFrame();
        MenuDraw();
        if (gPadPressed & 0x80) {
            SoundPlaySe(0x14);
            DialogClose(8);
            return 0;
        }
    } while (!(gPadPressed & 0x40));
    DialogClose(8);
    return -1;
}

void MenuSlideOut(short val, short sel) {
    int done;

    if (sel == 0) {
        gMenuMainSlide = 0;
    } else {
        gMenuSubSlide = 0;
    }
    done = 0;
    do {
        MenuBeginFrame();
        if (sel == 0) {
            if (gMenuMainSlide != 8) {
                gMenuMainSlide++;
            } else {
                done = 1;
            }
            gMenuMainWindow = val;
        } else {
            if (gMenuSubSlide != 8) {
                gMenuSubSlide++;
            } else {
                done = 1;
            }
            gMenuSubWindow = val;
        }
        MenuDraw();
    } while (done != 1);
}

void MenuSlideIn(short val, short sel) {
    int done;

    if (sel == 0) {
        gMenuMainSlide = 7;
    } else {
        gMenuSubSlide = 7;
    }
    done = 0;
    do {
        MenuBeginFrame();
        if (sel == 0) {
            if (gMenuMainSlide != 0) {
                gMenuMainSlide--;
            } else {
                done = 1;
            }
            gMenuMainWindow = val;
        } else {
            if (gMenuSubSlide != 0) {
                gMenuSubSlide--;
            } else {
                done = 1;
            }
            gMenuSubWindow = val;
        }
        MenuDraw();
    } while (done != 1);
}

short ReplayListGetRow(short idx) {
    if (idx == 0) {
        return -3;
    }
    if (idx >= ReplayGetCount() + 1) {
        return -2;
    }
    return *ReplayGetInfo(idx - 1);
}

short *ReplayListGetInfo(short idx) {
    return ReplayGetInfo(idx - 1);
}

short ReplayListCountValid(void) {
    short n = ReplayGetCount();
    short i;
    short cnt;

    i = 0;
    cnt = 0;
    for (; i != n; i++) {
        if (*ReplayGetInfo(i) != -1) {
            cnt++;
        }
    }
    return cnt;
}

short ReplayListRowCount(void) {
    return ReplayGetCount() + 1;
}

int ReplayRenameFile(short a0) {
    switch (CardRefresh()) {
    case 0:
        if (!CardRenameReplay(gNameEntryText, a0)) {
            return 0;
        }
    case 3:
        if (!CardRenameReplay(gNameEntryText, a0)) {
            return 0;
        }
        break;
    }
    DialogShowRenameFailed();
    return -1;
}
