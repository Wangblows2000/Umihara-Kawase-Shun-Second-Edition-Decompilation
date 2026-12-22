#include "common.h"

short CardRefresh(void);
short CardLoadSystem(void);
short CardSaveSystem(void);
short DialogConfirmFormat(void);
short CardFormat(void);
short CardSaveReplay();
extern unsigned char gNameEntryText[];
extern unsigned char gNameEntryOldText[];
extern unsigned char kDialogRenameConfirm[][14];
extern unsigned char kDialogSaveConfirm[][14];
short gNameEntryArea;
short gNameEntryResult;
short gNameEntryBlocks;
extern unsigned char kDialogFileNotFound[][14];
extern unsigned char kDialogFileBroken[][14];
extern unsigned char kDialogCardFull[][14];
extern unsigned char kDialogFormatConfirm[][14];
extern unsigned char kDialogFormatFailed[][14];
extern unsigned char kDialogCardUnformatted[][14];
extern unsigned char kDialogLoadDone[][10];
extern unsigned char kDialogSaveDone[][10];
extern unsigned char kDialogLoadFailed[][12];
extern unsigned char kDialogNoCard[][12];
extern unsigned char kDialogSaveFailed[][12];
extern unsigned char kDialogCardBroken[][12];
extern unsigned char kDialogFormatDone[][12];
extern unsigned char kDialogDeleteFailed[][10];
extern unsigned char kDialogRenameFailed[][10];
unsigned char kDialogDeleteDone[1][6];
extern unsigned char kDialogRenameDone[10];
short gMenuBlinkTimer;
void MenuPutFrame(unsigned short *dst, short w, short h, int pal);

void MenuPutString();
extern unsigned char kTextNameTitle[];
extern unsigned char kNameGridChars[][14];
short gNameEntryClosed;
short gNameCursor;
short gNameGridColumn;
short gNameGridRow;
short gNameGridScroll;

void MenuBuildNameEntry(short n, unsigned short *dst) {
    short name[12];
    short buf[8][16];
    short i, j;
    short v;
    short r;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = 0;
        }
    }
    MenuPutFrame(&buf[0][0], 16, 8, 1);
    MenuPutString(kTextNameTitle, &buf[0][1]);
    for (i = 0; i != 9; i++) {
        if (gNameEntryText[i] != 0) {
            name[i] = gNameEntryText[i] | 0x100;
        } else {
            name[i] = 0;
        }
    }
    if (gNameEntryClosed == 0) {
        if ((gNameGridColumn == 13) & (gNameGridRow == 0) & (gNameGridScroll == 0)) {
            if (gMenuBlinkTimer & 8) {
                MenuPutString(name, &buf[1][2]);
            }
        } else {
            MenuPutString(name, &buf[1][2]);
            if (gMenuBlinkTimer & 8) {
                buf[1][gNameCursor + 2] = 0x5CE;
            }
        }
    } else {
        MenuPutString(name, &buf[1][2]);
    }
    v = gNameEntryBlocks;
    r = v % 100;
    buf[1][13] = r % 10 + 0x510;
    if (v >= 10) {
        buf[1][12] = r / 10 + 0x510;
    }
    if (v >= 100) {
        buf[1][11] = v / 100 + 0x510;
    }
    if (gNameEntryResult == 0) {
        buf[1][14] = (gNameEntryArea + 0xD0) | 0x100;
    }
    if (gNameEntryResult == 1) {
        buf[1][14] = (gNameEntryArea + 0xD0) | 0x200;
    }
    if (gNameEntryResult == 2) {
        buf[1][14] = (gNameEntryArea + 0xD0) | 0x300;
    }
    for (i = 0; i != 5; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 2][j + 1] = kNameGridChars[i + gNameGridScroll][j] + 0x100;
        }
    }
    if (gMenuBlinkTimer & 8) {
        buf[gNameGridRow + 2][gNameGridColumn + 1] = 0x5CE;
    }
    if (gNameGridScroll > 0) {
        buf[1][1] = 0x1C8;
    }
    if (gNameGridScroll + 5 < 8) {
        buf[7][1] = 0x1C9;
    }
    for (i = 0; i != 8 - n; i++) {
        for (j = 0; j != 16; j++) {
            *dst++ = buf[i][j];
        }
    }
}

void DialogBuildSaveConfirm(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short v;
    short r;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 4; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 2][j + 1] = kDialogSaveConfirm[i][j] | 0x100;
        }
    }
    for (i = 0; i != 8; i++) {
        if (gNameEntryText[i] == 0) {
            break;
        }
        buf[2][i + 2] = gNameEntryText[i] | 0x100;
    }
    v = gNameEntryBlocks;
    r = v % 100;
    buf[5][4] = 0x5D5;
    buf[2][13] = r % 10 + 0x510;
    if (v >= 10) {
        buf[2][12] = r / 10 + 0x510;
    }
    if (v >= 100) {
        buf[2][11] = v / 100 + 0x510;
    }
    if (gNameEntryResult == 0) {
        buf[2][14] = (gNameEntryArea + 0xD0) | 0x100;
    }
    if (gNameEntryResult == 1) {
        buf[2][14] = (gNameEntryArea + 0xD0) | 0x200;
    }
    if (gNameEntryResult == 2) {
        buf[2][14] = (gNameEntryArea + 0xD0) | 0x300;
    }
    MenuPutFrame(&buf[1][n], (8 - n) * 2, 6, 5);
    if (gMenuBlinkTimer & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 16;
    for (i = 1; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void DialogBuildRenameConfirm(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i < 0x80; i++) {
        ((short *)buf)[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 16; j++) {
            buf[i + 2][j + 1] = kDialogRenameConfirm[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    for (i = 0; i < 8; i++) {
        if (gNameEntryOldText[i] == 0) {
            break;
        }
        buf[2][i + 2] = gNameEntryOldText[i] | 0x100;
    }
    for (i = 0; i < 8; i++) {
        if (gNameEntryText[i] == 0) {
            break;
        }
        buf[3][i + 2] = gNameEntryText[i] | 0x100;
    }
    MenuPutFrame(&buf[1][n], (8 - n) * 2, 6, 5);
    if (gMenuBlinkTimer & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 16;
    for (i = 1; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

int ReplaySaveWithDialogs(short arg) {
    short r;

    while (1) {
        switch (CardRefresh()) {
        case 0:
            switch (CardSaveReplay(&gNameEntryText, arg)) {
            case 0:
                DialogShowSaveDone();
                return 0;
            case 1:
                DialogShowCardFull();
                return -1;
            default:
                DialogShowSaveFailed();
                return -1;
            }
        case 1:
            DialogShowNoCard();
            return -1;
        case 2:
            DialogShowCardBroken();
            return -1;
        case 4:
            r = DialogConfirmFormat();
            if (r == -1) {
                return -1;
            }
            if (r != 0) {
                break;
            }
            if (CardFormat() == 0) {
                DialogShowFormatDone();
                break;
            }
            DialogShowFormatFailed();
            return -1;
        }
    }
}

int GameDataLoadWithDialogs(void) {
    while (1) {
        switch (CardRefresh()) {
        case 0:
            switch (CardLoadSystem()) {
            case 0:
                DialogShowLoadDone();
                return 0;
            case 3:
                DialogShowFileNotFound();
                return -1;
            case 4:
                DialogShowFileBroken();
                return -1;
            default:
                DialogShowLoadFailed();
                return -1;
            }
        case 1:
            DialogShowNoCard();
            return -1;
        case 2:
            DialogShowCardBroken();
            return -1;
        case 4:
            DialogShowCardUnformatted();
            return -1;
        }
    }
}

int GameDataSaveWithDialogs(void) {
    short r;

    while (1) {
        switch (CardRefresh()) {
        case 0:
            switch (CardSaveSystem()) {
            case 0:
                DialogShowSaveDone();
                return 0;
            case 1:
                DialogShowCardFull();
                return -1;
            default:
                DialogShowSaveFailed();
                return -1;
            }
        case 1:
            DialogShowNoCard();
            return -1;
        case 2:
            DialogShowCardBroken();
            return -1;
        case 4:
            r = DialogConfirmFormat();
            if (r == -1) {
                return -1;
            }
            if (r != 0) {
                break;
            }
            if (CardFormat() == 0) {
                DialogShowFormatDone();
                break;
            }
            DialogShowFormatFailed();
            return -1;
        }
    }
}

void DialogBuildLoadDone(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 4][j + 3] = kDialogLoadDone[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n + 2], (6 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][12] = 0x5C9;
    }
    dst += n + 2 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void DialogBuildLoadFailed(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 4][j + 2] = kDialogLoadFailed[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n + 1], (7 - n) * 2, 4, 5);
    if (gMenuBlinkTimer & 8) {
        buf[6][13] = 0x5C9;
    }
    dst += n + 1 + 48;
    for (i = 3; i != 7; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void DialogBuildFileNotFound(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = kDialogFileNotFound[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n], (8 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void DialogBuildFileBroken(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = kDialogFileBroken[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n], (8 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void DialogBuildSaveDone(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 4][j + 3] = kDialogSaveDone[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n + 2], (6 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][12] = 0x5C9;
    }
    dst += n + 2 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void DialogBuildSaveFailed(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 3][j + 2] = kDialogSaveFailed[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[2][n + 1], (7 - n) * 2, 4, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][13] = 0x5C9;
    }
    dst += n + 1 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void DialogBuildNoCard(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 4][j + 2] = kDialogNoCard[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n + 1], (7 - n) * 2, 4, 5);
    if (gMenuBlinkTimer & 8) {
        buf[6][13] = 0x5C9;
    }
    dst += n + 1 + 48;
    for (i = 3; i != 7; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void DialogBuildCardBroken(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 3][j + 2] = kDialogCardBroken[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[2][n + 1], (7 - n) * 2, 4, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][13] = 0x5C9;
    }
    dst += n + 1 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void DialogBuildCardFull(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = kDialogCardFull[i][j] | 0x100;
        }
    }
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

void DialogBuildFormatConfirm(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 3; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = kDialogFormatConfirm[i][j] | 0x100;
        }
    }
    buf[5][5] = 0x5D5;
    MenuPutFrame(&buf[2][n], (8 - n) * 2, 5, 2);
    if (gMenuBlinkTimer & 8) {
        buf[6][14] = 0x2C9;
    }
    dst += n + 32;
    for (i = 2; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void DialogBuildFormatDone(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 4][j + 2] = kDialogFormatDone[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n + 1], (7 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[7][13] = 0x5C9;
    }
    dst += n + 1 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void DialogBuildFormatFailed(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = kDialogFormatFailed[i][j] | 0x100;
        }
    }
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

void DialogBuildCardUnformatted(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = kDialogCardUnformatted[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n], (8 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void DialogBuildDeleteFailed(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 3][j + 4] = kDialogDeleteFailed[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[2][n + 3], (6 - n) * 2, 4, 2);
    if (gMenuBlinkTimer & 8) {
        buf[5][13] = 0x2C9;
    }
    dst += n + 3 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 3; j != (6 - n) * 2 + n + 3; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void DialogBuildDeleteDone(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 6; j++) {
            buf[i + 4][j + 5] = kDialogDeleteDone[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[3][n + 4], (4 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][10] = 0x5C9;
    }
    dst += n + 4 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 4; j != (4 - n) * 2 + n + 4; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (4 - n) * 2 - 16;
    }
}

void DialogBuildRenameFailed(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 3][j + 4] = kDialogRenameFailed[i][j] | 0x100;
        }
    }
    MenuPutFrame(&buf[2][n + 3], (6 - n) * 2, 4, 2);
    if (gMenuBlinkTimer & 8) {
        buf[5][13] = 0x2C9;
    }
    dst += n + 3 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 3; j != (6 - n) * 2 + n + 3; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void DialogBuildRenameDone(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i < 0x80; i++) {
        ((short *)buf)[i] = -1;
    }
    for (i = 0; i < 10; i++) {
        buf[4][i + 3] = kDialogRenameDone[i] | 0x100;
    }
    MenuPutFrame(&buf[3][n + 2], (6 - n) * 2, 3, 5);
    if (gMenuBlinkTimer & 8) {
        buf[5][12] = 0x5C9;
    }
    dst += n + 2 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

typedef struct {
    short unk0, unk2, unk4, unk6;
    unsigned char unk8[8];
} Unk800B5190;
typedef struct {
    short num;
    unsigned char b2;
    unsigned char pad3[0x25];
} StageInfo;
Unk800B5190 *CardGetFileEntry(short i);
extern unsigned char kDialogDeleteConfirm[][14];
extern unsigned char kDialogStartWord[];
extern StageInfo gStageDefs[];
short gMenuCardFile;
short gCardListShowBlocks;

void DialogBuildDeleteConfirm(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    Unk800B5190 *p;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 3; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = kDialogDeleteConfirm[i][j] | 0x100;
        }
    }
    for (i = 0; i != 5; i++) {
        buf[3][i + 8] = kDialogStartWord[i] | 0x500;
    }
    buf[5][4] = 0x5D5;
    p = CardGetFileEntry(gMenuCardFile);
    for (i = 0; i != 8; i++) {
        buf[2][i + 2] = p->unk8[i] | 0x100;
    }
    if (gCardListShowBlocks == 0) {
        buf[2][13] = (gStageDefs[p->unk0].num % 10 + 0x10) | 0x500;
        if (gStageDefs[p->unk0].num >= 10) {
            buf[2][12] = (gStageDefs[p->unk0].num / 10 + 0x10) | 0x500;
        }
    } else {
        buf[2][13] = (p->unk6 % 10 + 0x10) | 0x500;
        if (p->unk6 >= 10) {
            buf[2][12] = (p->unk6 / 10 + 0x10) | 0x500;
        }
    }
    if (p->unk4 == 0) {
        buf[2][14] = (gStageDefs[p->unk0].b2 + 0xD0) | 0x100;
    }
    if (p->unk4 == 1) {
        buf[2][14] = (gStageDefs[p->unk0].b2 + 0xD0) | 0x200;
    }
    if (p->unk4 == 2) {
        buf[2][14] = (gStageDefs[p->unk0].b2 + 0xD0) | 0x300;
    }
    MenuPutFrame(&buf[1][n], (8 - n) * 2, 6, 2);
    if (gMenuBlinkTimer & 8) {
        buf[6][14] = 0x2C9;
    }
    dst += n + 16;
    for (i = 1; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}
