#include "common.h"

short gDrawBufferIndex;
short gPracticeLeftField;
short gPracticeDrawModeCount;
short gPracticeSpriteCount;
short gPracticePathPos;
short gPracticeField;
extern short gPracticePath[0x100];
extern short gPanelSlotFields[5];

void PracticeDrawFieldTree();
void PracticeDrawFieldInfo(short id);
void PracticeDrawString(short x, short y, unsigned short *str);
void PracticeDrawBackground();
void MenuPutFrame(unsigned short *dst, short w, short h, int pal);
void MenuPutString();
extern unsigned char kTextReplayTitle[];
extern unsigned char kTextReplayBack[];
extern unsigned char kTextReplayPlay[];
extern unsigned char kTextReplaySave[];
extern unsigned char kTextReplayRename[];
extern unsigned char kTextReplayDelete[];
extern unsigned char kTextPauseTitle[];
extern unsigned char kTextPauseBack[];
extern unsigned char kTextPauseSave[];
extern unsigned char kTextPauseRename[];
extern unsigned char kTextPauseDelete[];
extern unsigned char kTextPauseQuit[];
extern unsigned char kTextPracticeTitle[];
extern unsigned char kTextPracticeBack[];
extern unsigned char kTextPracticePlay[];
extern unsigned char kTextPracticeLoad[];
extern unsigned char kTextPracticeSave[];
extern unsigned char kTextPracticeEnd[];
extern unsigned char kTextAbortTitle[];
extern unsigned char kTextAbortBack[];
extern unsigned char kTextAbortQuit[];
short gMenuBlinkTimer;
short gMenuMainCursor;

typedef struct {
    short v[5][3];
} MenuPos;
extern const MenuPos kPanelMaterials;
extern const char kPracticeFileName[];

typedef struct {
    short v[3];
    short unk8;
    short unkA;
} MenuSub;
typedef struct {
    short unk0;
    MenuSub sub;
    unsigned char padC[0xA00];
    short unkA0C;
    short padA0E;
} MenuEntry; /* 0xA10 */
MenuEntry *gPracticePanels;

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT; /* 0x14 */
SPRT **gPracticeSprites;
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE; /* 0xC */
DR_MODE **gPracticeDrawModes;
typedef struct {
    short x, y, z;
} SVEC3; /* passed by value in an 8-byte arg slot */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} QUAD4; /* POLY_FT4 */
unsigned short GetClut(int, int);
unsigned short GetTPage(int, int, int, int);
void SetDrawMode(DR_MODE *, int, int, int, RECT *);
short gFontClut;
extern char kDebugErrorText[];
void SpriteInit(SPRT *p, short x, short y, int u, int v, short clut, int w, int h);
void DebugPrintf(char *fmt, ...);
unsigned int gPadPressed;
short gMenuMainWindow;
short gMenuReturnWindow;
short gMenuMainSlide;
void MenuSlideIn();
short gMenuSubWindow;
short gBufferListCursor;
short gBufferListScroll;
short ReplayListRowCount(void);
short gCardListScroll;
typedef struct {
    short num;
    unsigned char b2;
    unsigned char pad3[3];
    unsigned char b6, b7;
    signed char b8, b9, b10;
    unsigned char padB[9];
    unsigned char b14, b15, b16;
    unsigned char b17;
    unsigned char pad18[0x10];
} StageInfo; /* 0x28 */
extern StageInfo gStageDefs[];
extern unsigned short kTextFieldLabel[];
extern unsigned short kTextTimeLabel[];
extern unsigned short kTextRecordLabel[];
extern unsigned short kTextTimeColon[];
extern unsigned short kTextTimePoint[];
short gFontTPage;
short gCardListCursor;
short gCardListShowBlocks;
short gNameGridScroll;
short gNameEntryClosed;
short gNameCursor;
short gNameGridColumn;
short gNameGridRow;
extern unsigned char gNameEntryText[];
extern unsigned char kNameGridChars[][14];
short CardRefresh(void);
short CardPoll(void);
short CardGetFileCount(void);
void DialogShowNoCard(void);
void DialogShowCardBroken(void);
void DialogShowCardFull(void);
void DialogShowCardUnformatted(void);
short ReplayListGetRow(short);
void MenuSlideOut();
void MenuBeginFrame();
void MenuDraw();
void SoundPlaySe();
char *gPanelDigitBitmaps;
unsigned char *gPanelPictures;
char *gPanelTimData;
void *FileLoad(char *name, void *dest);
void FileRelease(void *p);
void *DataUnpack(void *file, void *dest);
void TimLoadPacked();
void *memset(void *, int, int);

short MathLength3D(short x, short y, short z);
void PanelProjectQuad(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, QUAD4 *p);

short gPracticeTransition;

typedef struct {
    short unk0;
    short unk2;
    short unk4;
    short unk6;
    unsigned char unk8[8];
} Unk800B5190; /* 0x10 */
Unk800B5190 *CardGetFileEntry(short i);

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
extern unsigned short kReplayMenuActions[];
extern unsigned char kDefaultNamePrefix[];
extern unsigned char gNameEntryOldText[];
void MenuResetState(void);
void SetDispMask(int);
void MenuSlideOutMain(short);
void DrawSync(int);
short MenuSelectMainItem(short flag, short mode);
short MenuSelectCardFile(short flag);
short MenuSelectBufferReplay(short flag);
short MenuEditReplayName(short flag);
short DialogConfirmReplay(int a0);
int ReplayCheckCard(void);
short CardLoadReplay(short slot);
void DialogShowFileBroken(void);
void DialogShowLoadFailed(void);
short *ReplayGetInfo(short);
short DialogConfirmSaveReplay(int a0);
int ReplaySaveWithDialogs(short arg);
int DialogConfirmDelete(void);
int ReplayDeleteFile(short a0);
void DialogShowDeleteDone(void);
void MenuSlideOutFileList(void);
short DialogConfirmRename(int a0);
int ReplayRenameFile(short a0);
void DialogShowRenameDone(void);
int DialogConfirmQuit(void);
int DialogConfirmLoad(void);
int GameDataLoadWithDialogs(void);
int DialogConfirmSave(void);
int GameDataSaveWithDialogs(void);


short MenuRunMode(short mode, void (*cb)(void)) {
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
                        if (gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].num >= 10) {
                            gNameEntryText[i] = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].num / 10 + 0x10;
                            gNameEntryText[i + 1] = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].num % 10 + 0x10;
                        } else {
                            gNameEntryText[i] = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].num + 0x10;
                        }
                        gNameEntryBlocks = ReplayGetInfo(gMenuBufferReplay)[3];
                        gNameEntryResult = ReplayGetInfo(gMenuBufferReplay)[2];
                        gNameEntryArea = gStageDefs[*ReplayGetInfo(gMenuBufferReplay)].b2;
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
                    Unk800B5190 *p;
                    short i;

                    gNameEntryClosed = 0;
                    if (sub2 == -2) {
                        break;
                    }
                    if (sub2 == 0) {
                        p = CardGetFileEntry(gMenuCardFile);
                        for (i = 0; i != 8; i++) {
                            gNameEntryText[i] = p->unk8[i];
                        }
                        gNameEntryText[8] = 0;
                        for (i = 0; i < 9; i++) {
                            gNameEntryOldText[i] = gNameEntryText[i];
                        }
                        gNameEntryText[6] = 0x40;
                        gNameEntryText[7] = 0x40;
                        gNameEntryBlocks = p->unk6;
                        gNameEntryResult = p->unk4;
                        gNameEntryArea = gStageDefs[p->unk0].b2;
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

short CardGetFreeBlocks(void);
extern unsigned char kTextCardTitle[];
extern unsigned char kTextCardFreeBlocks[];
extern unsigned char kTextCardBack[];
extern unsigned char kTextCardDisplay[];
extern unsigned char kTextCardByField[];
extern unsigned char kTextCardByBlock[];
extern unsigned char kTextCardEmptyRow[];

void MenuBuildCardList(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short *row;
    short *p;
    Unk800B5190 *r;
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
                if (r->unk8[j] == 0) {
                    break;
                }
                p[j] = r->unk8[j] | 0x100;
            }
            if (gCardListShowBlocks == 0) {
                p[11] = (gStageDefs[r->unk0].num % 10 + 0x10) | 0x500;
                if (gStageDefs[r->unk0].num >= 10) {
                    p[10] = (gStageDefs[r->unk0].num / 10 + 0x10) | 0x500;
                }
            } else {
                p[11] = (r->unk6 % 10 + 0x10) | 0x500;
                if (r->unk6 >= 10) {
                    p[10] = (r->unk6 / 10 + 0x10) | 0x500;
                }
            }
            if (r->unk4 == 0) {
                p[12] = (gStageDefs[r->unk0].b2 + 0xD0) | 0x100;
            }
            if (r->unk4 == 1) {
                p[12] = (gStageDefs[r->unk0].b2 + 0xD0) | 0x200;
            }
            if (r->unk4 == 2) {
                p[12] = (gStageDefs[r->unk0].b2 + 0xD0) | 0x300;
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
extern unsigned char kDialogPlayConfirm[][14];

void DialogBuildPlayConfirm(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    Unk800B5190 *p;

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
        buf[3][i + 2] = p->unk8[i] | 0x100;
    }
    if (gCardListShowBlocks == 0) {
        buf[3][13] = (gStageDefs[p->unk0].num % 10 + 0x10) | 0x500;
        if (gStageDefs[p->unk0].num >= 10) {
            buf[3][12] = (gStageDefs[p->unk0].num / 10 + 0x10) | 0x500;
        }
    } else {
        buf[3][13] = (p->unk6 % 10 + 0x10) | 0x500;
        if (p->unk6 >= 10) {
            buf[3][12] = (p->unk6 / 10 + 0x10) | 0x500;
        }
    }
    if (p->unk4 == 0) {
        buf[3][14] = (gStageDefs[p->unk0].b2 + 0xD0) | 0x100;
    }
    if (p->unk4 == 1) {
        buf[3][14] = (gStageDefs[p->unk0].b2 + 0xD0) | 0x200;
    }
    if (p->unk4 == 2) {
        buf[3][14] = (gStageDefs[p->unk0].b2 + 0xD0) | 0x300;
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

short ReplayListCountValid(void);
Unk800B5190 *ReplayListGetInfo(short i);
extern unsigned char kTextBufferFld[];
extern unsigned char kTextBufferTitle[];
extern unsigned char kTextBufferCount[];
extern unsigned char kTextBufferBack[];
extern unsigned char kTextBufferEmptyRow[];
extern unsigned char kTextBufferLostRow[];

void MenuBuildBufferList(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short v;
    short r;
    short *p;
    Unk800B5190 *e;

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
            if (gStageDefs[e->unk0].num >= 10) {
                p[3] = gStageDefs[e->unk0].num / 10 + 0x110;
                p[4] = gStageDefs[e->unk0].num % 10 + 0x110;
            } else {
                p[3] = gStageDefs[e->unk0].num + 0x110;
            }
            p[11] = e->unk6 % 100 % 10 + 0x510;
            if (e->unk6 >= 10) {
                p[10] = e->unk6 % 100 / 10 + 0x510;
            }
            if (e->unk6 >= 100) {
                p[9] = e->unk6 / 100 + 0x510;
            }
            if (e->unk4 == 0) {
                p[12] = (gStageDefs[e->unk0].b2 + 0xD0) | 0x100;
            }
            if (e->unk4 == 1) {
                p[12] = (gStageDefs[e->unk0].b2 + 0xD0) | 0x200;
            }
            if (e->unk4 == 2) {
                p[12] = (gStageDefs[e->unk0].b2 + 0xD0) | 0x300;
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
