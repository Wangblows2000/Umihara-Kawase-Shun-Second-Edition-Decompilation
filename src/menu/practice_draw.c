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

void PanelProjectLitQuad(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, SVEC3 n, SVEC3 l, int unused, QUAD4 *p) {
    SVEC3 v;
    SVEC3 w;
    int cx, cy, cz;
    short len;
    int nx, ny, nz;
    int col;
    int r;

    v.x = 180;
    v.y = -100;
    v.z = -150;
    cx = (a.x + b.x + c.x + d.x) / 4;
    cy = (a.y + d.y) / 2;
    cz = (a.z + b.z + c.z + d.z) / 4;
    w.x = v.x - cx;
    w.y = v.y - cy;
    w.z = cz - v.z;
    len = MathLength3D(w.x, w.y, w.z);
    nx = (w.x << 10) / len;
    ny = (w.y << 10) / len;
    nz = (w.z << 10) / len;
    if (n.z > 0) {
        n.z = -n.z;
        n.y = -n.y;
        n.x = -n.x;
    }
    r = (nx * n.x + ny * n.y + nz * n.z) / 1024;
    cx = -r;
    if (cx > 0x400) {
        cx = 0x400;
    }
    if (cx < 0) {
        cx = 0;
    }
    col = cx * 100 / 1024 * l.x / 256 + l.x * 100 / 256;
    p->r0 = col;
    p->g0 = col;
    p->b0 = col;
    r = r * (n.z << 1) / 1024 - nz;
    if (0x400 - l.y < r) {
        len = l.z * (r - (0x400 - l.y)) / l.y;
    } else {
        len = 0;
    }
    p->clut = GetClut(0x300, (short)len + 0x1E0);
    PanelProjectQuad(a, b, c, d, p);
}

/* only the div macro differs: after the expanded div's mflo, ASPSX adds a
 * nop when the next insn reads the mflo result (mflo v0; nop; addiu v0..);
 * tools/maspsx.py does not */
void PanelProjectQuad(SVEC3 a, SVEC3 b, SVEC3 c, SVEC3 d, QUAD4 *p) {
    p->x0 = a.x * 100 / a.z + 0xA0;
    p->y0 = a.y * 100 / a.z + 0x80;
    p->x1 = b.x * 100 / b.z + 0xA0;
    p->y1 = b.y * 100 / b.z + 0x80;
    p->x2 = c.x * 100 / c.z + 0xA0;
    p->y2 = c.y * 100 / c.z + 0x80;
    p->x3 = d.x * 100 / d.z + 0xA0;
    p->y3 = d.y * 100 / d.z + 0x80;
}

short gPracticeTransition;

/* Pad handler: 0x1000 steps back one entry in gPracticePath, 0x8000 / 0x4000 /
 * 0x2000 append the stage's b9 / b8 / b10 link when b17 allows it. */
void PracticeMoveSelection(short pad) {
    if (((pad & 0x1000) != 0) & (gPracticePath[(gPracticePathPos - 1) & 0xFF] != -1)) {
        SoundPlaySe(0x15);
        gPracticeTransition = 0x801F;
        gPracticeLeftField = gPracticePath[gPracticePathPos];
        gPracticePath[gPracticePathPos] = -1;
        gPracticePathPos = (gPracticePathPos - 1) & 0xFF;
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].b9) {
            gPracticeTransition = 0x841F;
        }
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].b8) {
            gPracticeTransition |= 0x100;
        }
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].b10) {
            gPracticeTransition |= 0x200;
        }
        gPanelSlotFields[gPracticePanels[1].sub.unk8] = -1;
        gPanelSlotFields[gPracticePanels[2].sub.unk8] = -1;
        gPanelSlotFields[gPracticePanels[3].sub.unk8] = -1;
        gPanelSlotFields[gPracticePanels[4].sub.unk8] = -1;
        gPracticePanels[4].unk0 = gPracticePanels[0].unk0;
        gPracticePanels[4].sub = gPracticePanels[0].sub;
        gPracticePanels[4].unkA0C = gPracticePanels[0].unkA0C;
        gPracticeField = gPracticePath[gPracticePathPos];
    } else if (((pad & 0x8000) != 0) & (gStageDefs[gPracticePath[gPracticePathPos]].b9 != -1)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].b9 != -2 && (gStageDefs[gPracticePath[gPracticePathPos]].b17 & 2)) {
            SoundPlaySe(0x15);
            gPracticePathPos = (gPracticePathPos + 1) & 0xFF;
            gPracticePath[gPracticePathPos] = gStageDefs[gPracticePath[(gPracticePathPos - 1) & 0xFF]].b9;
            gPanelSlotFields[gPracticePanels[2].sub.unk8] = -1;
            gPanelSlotFields[gPracticePanels[3].sub.unk8] = -1;
            gPanelSlotFields[gPracticePanels[4].sub.unk8] = -1;
            gPracticePanels[4].unk0 = gPracticePanels[0].unk0;
            gPracticePanels[4].sub = gPracticePanels[0].sub;
            gPracticePanels[4].unkA0C = gPracticePanels[0].unkA0C;
            gPracticePanels[0].unk0 = gPracticePanels[1].unk0;
            gPracticePanels[0].sub = gPracticePanels[1].sub;
            gPracticePanels[0].unkA0C = gPracticePanels[1].unkA0C;
            gPracticeTransition = 0x401F;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    } else if (((pad & 0x4000) != 0) & (gStageDefs[gPracticePath[gPracticePathPos]].b8 != -1)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].b8 != -2 && (gStageDefs[gPracticePath[gPracticePathPos]].b17 & 1)) {
            SoundPlaySe(0x15);
            gPracticePathPos = (gPracticePathPos + 1) & 0xFF;
            gPracticePath[gPracticePathPos] = gStageDefs[gPracticePath[(gPracticePathPos - 1) & 0xFF]].b8;
            gPanelSlotFields[gPracticePanels[1].sub.unk8] = -1;
            gPanelSlotFields[gPracticePanels[3].sub.unk8] = -1;
            gPanelSlotFields[gPracticePanels[4].sub.unk8] = -1;
            gPracticePanels[4].unk0 = gPracticePanels[0].unk0;
            gPracticePanels[4].sub = gPracticePanels[0].sub;
            gPracticePanels[4].unkA0C = gPracticePanels[0].unkA0C;
            gPracticePanels[0].unk0 = gPracticePanels[2].unk0;
            gPracticePanels[0].sub = gPracticePanels[2].sub;
            gPracticePanels[0].unkA0C = gPracticePanels[2].unkA0C;
            gPracticeTransition = 0x101F;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    } else if (((pad & 0x2000) != 0) & (gStageDefs[gPracticePath[gPracticePathPos]].b10 != -1)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].b10 != -2 && (gStageDefs[gPracticePath[gPracticePathPos]].b17 & 4)) {
            SoundPlaySe(0x15);
            gPracticePathPos = (gPracticePathPos + 1) & 0xFF;
            gPracticePath[gPracticePathPos] = gStageDefs[gPracticePath[(gPracticePathPos - 1) & 0xFF]].b10;
            gPanelSlotFields[gPracticePanels[2].sub.unk8] = -1;
            gPanelSlotFields[gPracticePanels[1].sub.unk8] = -1;
            gPanelSlotFields[gPracticePanels[4].sub.unk8] = -1;
            gPracticePanels[4].unk0 = gPracticePanels[0].unk0;
            gPracticePanels[4].sub = gPracticePanels[0].sub;
            gPracticePanels[4].unkA0C = gPracticePanels[0].unkA0C;
            gPracticePanels[0].unk0 = gPracticePanels[3].unk0;
            gPracticePanels[0].sub = gPracticePanels[3].sub;
            gPracticePanels[0].unkA0C = gPracticePanels[3].unkA0C;
            gPracticeTransition = 0x201F;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    }
}

void PracticeDrawFieldInfo(short id) {
    unsigned short buf[4];
    short t;

    PracticeDrawString(0xA5, 0x28, kTextFieldLabel);
    if (gStageDefs[id].num < 10) {
        buf[0] = gStageDefs[id].num + 0x2510;
        buf[1] = 0;
        PracticeDrawString(0xFF, 0x28, buf);
    } else {
        buf[0] = gStageDefs[id].num / 10 + 0x1510;
        buf[1] = gStageDefs[id].num % 10 + 0x1510;
        buf[2] = 0;
        PracticeDrawString(0xFA, 0x28, buf);
    }
    PracticeDrawString(0xA5, 0x50, kTextTimeLabel);
    buf[0] = gStageDefs[id].b6 / 10 + 0x1110;
    buf[1] = gStageDefs[id].b6 % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xC3, 0x64, buf);
    PracticeDrawString(0xDB, 0x64, kTextTimeColon);
    buf[0] = gStageDefs[id].b7 / 10 + 0x1110;
    buf[1] = gStageDefs[id].b7 % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xE7, 0x64, buf);
    PracticeDrawString(0xA5, 0x7F, kTextRecordLabel);
    buf[0] = gStageDefs[id].b14 / 10 + 0x1110;
    buf[1] = gStageDefs[id].b14 % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xC3, 0x93, buf);
    PracticeDrawString(0xDB, 0x93, kTextTimeColon);
    buf[0] = gStageDefs[id].b15 / 10 + 0x1110;
    buf[1] = gStageDefs[id].b15 % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xE7, 0x93, buf);
    PracticeDrawString(0xFF, 0x93, kTextTimePoint);
    t = gStageDefs[id].b16 * 100 / 60;
    buf[0] = t / 10 + 0x1110;
    buf[1] = t % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0x10B, 0x93, buf);
    SetDrawMode(&gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[3], &gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount]);
    gPracticeDrawModeCount++;
}

void PracticeDrawString(short x, short y, unsigned short *str) {
    int w, h, v;
    int c;
    int u, vv;

    w = h = v = 0;
    while (*(short *)str != 0) {
        if (gPracticeSpriteCount < 0x100) {
            switch ((*str >> 12) & 7) {
            case 0:
                w = 10;
                h = 8;
                v = 0;
                break;
            case 1:
                w = 12;
                h = 16;
                v = 0x80;
                break;
            case 2:
                w = 16;
                h = 16;
                v = 0xC0;
                break;
            }
            c = *(unsigned char *)str;
            u = w * (c % 16);
            vv = v + h * (c / 16);
            SpriteInit(&gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount], x, y - h,
                          u & 0xFE, vv & 0xFF,
                          gFontClut + ((*str >> 8) & 0xF), w, h);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[3], &gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount]);
            gPracticeSpriteCount++;
        } else {
            DebugPrintf(kDebugErrorText);
        }
        str++;
        x += w;
    }
}

void PracticeDrawBackground(void) {
    SpriteInit(&gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount], 0, 0, 0, 0,
                  GetClut(0, 0x1FF), 0xFF, 0xE0);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount]);
    gPracticeSpriteCount++;
    SetDrawMode(&gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount], 0, 0, GetTPage(1, 0, 0x200, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount]);
    gPracticeDrawModeCount++;
    SpriteInit(&gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount], 0xFF, 0, 0, 0,
                  GetClut(0, 0x1FF), 0x40, 0xE0);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount]);
    gPracticeSpriteCount++;
    SetDrawMode(&gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount], 0, 0, GetTPage(1, 0, 0x280, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount]);
    gPracticeDrawModeCount++;
}

void PracticeResetPanels(void) {
    short a[5][5];
    MenuPos b;
    short i;

    memset(a, 0, sizeof(a));
    b = kPanelMaterials;
    for (i = 0; i != 5; i++) {
        gPracticePanels[i].unk0 = a[i][0];
        gPracticePanels[i].sub.v[0] = b.v[i][0];
        gPracticePanels[i].sub.v[1] = b.v[i][1];
        gPracticePanels[i].sub.v[2] = b.v[i][2];
        gPracticePanels[i].unkA0C = 0;
    }
    for (i = 0; i != 5; i++) {
        gPanelSlotFields[i] = -1;
    }
}

void PracticeLoadGraphics(void) {
    RECT rect;
    unsigned short buf[0x100];
    int *file;
    unsigned short *src;
    short c;
    int i;
    int j;
    int r, g, b;
    char *p;

    file = FileLoad(kPracticeFileName, 0);
    TimLoadPacked((char *)file + file[0], 0, 0x1FF, 0x200, 0);
    gPanelDigitBitmaps = (char *)file + file[1];
    gPanelDigitBitmaps = DataUnpack(gPanelDigitBitmaps, 0);
    gPanelPictures = (unsigned char *)file + file[2];
    p = DataUnpack(gPanelPictures, 0);
    gPanelTimData = p;
    gPanelPictures = p + 0x220;
    src = (unsigned short *)(p + 0x14);
    FileRelease(file);
    for (j = 0; j != 0x20; j++) {
        for (i = 0; i != 0x100; i++) {
            c = src[i];
            if (c) {
                r = c & 0x1F;
                g = (c >> 5) & 0x1F;
                b = (c >> 10) & 0x1F;
                r = (0x1F - r) * (0x1F - j) / 0x1F;
                r = 0x1F - r;
                g = (0x1F - g) * (0x1F - j) / 0x1F;
                g = 0x1F - g;
                g <<= 5;
                b = (0x1F - b) * (0x1F - j) / 0x1F;
                b = 0x1F - b;
                b <<= 10;
                buf[i] = r + g + b + (c & 0x8000);
            } else {
                buf[i] = 0;
            }
        }
        rect.x = 0x300;
        rect.y = j + 0x1E0;
        rect.w = 0x100;
        rect.h = 1;
        LoadImage(&rect, buf);
        DrawSync(0);
    }
}

void PracticeDrawFrame(void) {
    gPracticeSpriteCount = 0;
    gPracticeDrawModeCount = 0;
    DrawSync(0);
    FrameFlipWait();
    gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
    PracticeDrawBackground();
    PracticeDrawFieldTree(gPracticePath[gPracticePathPos]);
    PracticeDrawFieldInfo(gPracticeField);
}

void PracticeResetPath(void) {
    short i;

    gPracticePathPos = 0;
    gPracticePath[0] = 0;
    gPracticeField = 0;
    gPracticeLeftField = 0;
    for (i = 1; i != 0x100; i++) {
        gPracticePath[i] = -1;
    }
}

void PanelFreeTextureSlot(short i) {
    gPanelSlotFields[i] = -1;
}

void PanelDrawDigit(unsigned char *dst, unsigned char *src) {
    short i;
    short j;
    short k;

    for (i = 0; i != 0x30; i++, dst += 0x38) {
        for (j = 0; j != 3; j++) {
            for (k = 7; k != -1; k--) {
                if ((*src >> k) & 1) {
                    *dst = 0xF9;
                }
                dst++;
            }
            src++;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/menu/practice_draw", kReplayMenuPictureFile);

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
