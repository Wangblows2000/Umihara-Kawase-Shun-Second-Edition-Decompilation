#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/practice.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

short gDrawBufferIndex;
short gPracticeLeftField;
short gPracticeDrawModeCount;
short gPracticeSpriteCount;
short gPracticePathPos;
short gPracticeField;

Panel *gPracticePanels;

SPRT **gPracticeSprites;

DR_MODE **gPracticeDrawModes;

u_short gFontClut;

short gFontTPage;

char *gPanelDigitBitmaps;
unsigned char *gPanelPictures;
char *gPanelTimData;

void PanelProjectLitQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, Vec3s n, Vec3s l, int unused, POLY_FT4 *p) {
    Vec3s v;
    Vec3s w;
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
void PanelProjectQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, POLY_FT4 *p) {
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
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].exits[1]) {
            gPracticeTransition = 0x841F;
        }
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].exits[0]) {
            gPracticeTransition |= 0x100;
        }
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].exits[2]) {
            gPracticeTransition |= 0x200;
        }
        gPanelSlotFields[gPracticePanels[1].material.textureSlot] = -1;
        gPanelSlotFields[gPracticePanels[2].material.textureSlot] = -1;
        gPanelSlotFields[gPracticePanels[3].material.textureSlot] = -1;
        gPanelSlotFields[gPracticePanels[4].material.textureSlot] = -1;
        gPracticePanels[4].angle = gPracticePanels[0].angle;
        gPracticePanels[4].material = gPracticePanels[0].material;
        gPracticePanels[4].spinPhase = gPracticePanels[0].spinPhase;
        gPracticeField = gPracticePath[gPracticePathPos];
    } else if (((pad & 0x8000) != 0) & (gStageDefs[gPracticePath[gPracticePathPos]].exits[1] != -1)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].exits[1] != -2 && (gStageDefs[gPracticePath[gPracticePathPos]].clearedExits & 2)) {
            SoundPlaySe(0x15);
            gPracticePathPos = (gPracticePathPos + 1) & 0xFF;
            gPracticePath[gPracticePathPos] = gStageDefs[gPracticePath[(gPracticePathPos - 1) & 0xFF]].exits[1];
            gPanelSlotFields[gPracticePanels[2].material.textureSlot] = -1;
            gPanelSlotFields[gPracticePanels[3].material.textureSlot] = -1;
            gPanelSlotFields[gPracticePanels[4].material.textureSlot] = -1;
            gPracticePanels[4].angle = gPracticePanels[0].angle;
            gPracticePanels[4].material = gPracticePanels[0].material;
            gPracticePanels[4].spinPhase = gPracticePanels[0].spinPhase;
            gPracticePanels[0].angle = gPracticePanels[1].angle;
            gPracticePanels[0].material = gPracticePanels[1].material;
            gPracticePanels[0].spinPhase = gPracticePanels[1].spinPhase;
            gPracticeTransition = 0x401F;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    } else if (((pad & 0x4000) != 0) & (gStageDefs[gPracticePath[gPracticePathPos]].exits[0] != -1)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].exits[0] != -2 && (gStageDefs[gPracticePath[gPracticePathPos]].clearedExits & 1)) {
            SoundPlaySe(0x15);
            gPracticePathPos = (gPracticePathPos + 1) & 0xFF;
            gPracticePath[gPracticePathPos] = gStageDefs[gPracticePath[(gPracticePathPos - 1) & 0xFF]].exits[0];
            gPanelSlotFields[gPracticePanels[1].material.textureSlot] = -1;
            gPanelSlotFields[gPracticePanels[3].material.textureSlot] = -1;
            gPanelSlotFields[gPracticePanels[4].material.textureSlot] = -1;
            gPracticePanels[4].angle = gPracticePanels[0].angle;
            gPracticePanels[4].material = gPracticePanels[0].material;
            gPracticePanels[4].spinPhase = gPracticePanels[0].spinPhase;
            gPracticePanels[0].angle = gPracticePanels[2].angle;
            gPracticePanels[0].material = gPracticePanels[2].material;
            gPracticePanels[0].spinPhase = gPracticePanels[2].spinPhase;
            gPracticeTransition = 0x101F;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    } else if (((pad & 0x2000) != 0) & (gStageDefs[gPracticePath[gPracticePathPos]].exits[2] != -1)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].exits[2] != -2 && (gStageDefs[gPracticePath[gPracticePathPos]].clearedExits & 4)) {
            SoundPlaySe(0x15);
            gPracticePathPos = (gPracticePathPos + 1) & 0xFF;
            gPracticePath[gPracticePathPos] = gStageDefs[gPracticePath[(gPracticePathPos - 1) & 0xFF]].exits[2];
            gPanelSlotFields[gPracticePanels[2].material.textureSlot] = -1;
            gPanelSlotFields[gPracticePanels[1].material.textureSlot] = -1;
            gPanelSlotFields[gPracticePanels[4].material.textureSlot] = -1;
            gPracticePanels[4].angle = gPracticePanels[0].angle;
            gPracticePanels[4].material = gPracticePanels[0].material;
            gPracticePanels[4].spinPhase = gPracticePanels[0].spinPhase;
            gPracticePanels[0].angle = gPracticePanels[3].angle;
            gPracticePanels[0].material = gPracticePanels[3].material;
            gPracticePanels[0].spinPhase = gPracticePanels[3].spinPhase;
            gPracticeTransition = 0x201F;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    }
}

void PracticeDrawFieldInfo(short id) {
    unsigned short buf[4];
    short t;

    PracticeDrawString(0xA5, 0x28, kTextFieldLabel);
    if (gStageDefs[id].fieldNumber < 10) {
        buf[0] = gStageDefs[id].fieldNumber + 0x2510;
        buf[1] = 0;
        PracticeDrawString(0xFF, 0x28, buf);
    } else {
        buf[0] = gStageDefs[id].fieldNumber / 10 + 0x1510;
        buf[1] = gStageDefs[id].fieldNumber % 10 + 0x1510;
        buf[2] = 0;
        PracticeDrawString(0xFA, 0x28, buf);
    }
    PracticeDrawString(0xA5, 0x50, kTextTimeLabel);
    buf[0] = gStageDefs[id].timeMinutes / 10 + 0x1110;
    buf[1] = gStageDefs[id].timeMinutes % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xC3, 0x64, buf);
    PracticeDrawString(0xDB, 0x64, kTextTimeColon);
    buf[0] = gStageDefs[id].timeSeconds / 10 + 0x1110;
    buf[1] = gStageDefs[id].timeSeconds % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xE7, 0x64, buf);
    PracticeDrawString(0xA5, 0x7F, kTextRecordLabel);
    buf[0] = gStageDefs[id].bestMinutes / 10 + 0x1110;
    buf[1] = gStageDefs[id].bestMinutes % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xC3, 0x93, buf);
    PracticeDrawString(0xDB, 0x93, kTextTimeColon);
    buf[0] = gStageDefs[id].bestSeconds / 10 + 0x1110;
    buf[1] = gStageDefs[id].bestSeconds % 10 + 0x1110;
    buf[2] = 0;
    PracticeDrawString(0xE7, 0x93, buf);
    PracticeDrawString(0xFF, 0x93, kTextTimePoint);
    t = gStageDefs[id].bestFrames * 100 / 60;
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
                          ((short)gFontClut) + ((*str >> 8) & 0xF), w, h);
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
    PanelMaterialTable b;
    short i;

    memset(a, 0, sizeof(a));
    b = kPanelMaterials;
    for (i = 0; i != 5; i++) {
        gPracticePanels[i].angle = a[i][0];
        gPracticePanels[i].material.brightness = b.values[i][0];
        gPracticePanels[i].material.highlightWidth = b.values[i][1];
        gPracticePanels[i].material.highlightLevel = b.values[i][2];
        gPracticePanels[i].spinPhase = 0;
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

