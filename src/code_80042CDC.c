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

INCLUDE_RODATA("asm/nonmatchings/code_80042CDC", kReplayMenuPictureFile);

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
