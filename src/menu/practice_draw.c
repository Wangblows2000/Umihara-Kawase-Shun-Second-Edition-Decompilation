/* Field select screen of the practice mode: projection and light of the panels, movement of the selection,
   field information, background and graphics. The loop is in practice_select.c. */
#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/memory.h"
#include "game/file.h"
#include "game/input.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/practice.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* Defined here: reached through $gp */
short gDrawBufferIndex;
short gPracticeLeftField;
short gPracticeDrawModeCount;
short gPracticeSpriteCount;
short gPracticePathPos;
short gPracticeField;
short gPracticeTransition;
Panel *gPracticePanels;
SPRT **gPracticeSprites;
DR_MODE **gPracticeDrawModes;
u_short gFontClut;
short gFontTPage;
char *gPanelDigitBitmaps;
u_char *gPanelPictures;
char *gPanelTimData;

#define PANEL_DIGIT_COLOR 0xF9 /* index of the CLUT */

/* light source of the panels */
#define PANEL_LIGHT_X 180
#define PANEL_LIGHT_Y (-100)
#define PANEL_LIGHT_Z (-150)
#define PANEL_LIGHT_AMBIENT 100 /* brightness without light, the same is added at full light */

/* perspective: distance of the screen and its center */
#define PROJECT_DISTANCE 100
#define PROJECT_CENTER_X 160
#define PROJECT_CENTER_Y 128

/* Sets brightness and highlight of one part of a panel and projects it. a-d: corners, normal: 1024 = 1.0.
   The highlight selects a CLUT row that is nearer to white. */
void PanelProjectLitQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, Vec3s normal, PanelMaterial material, POLY_FT4 *poly) {
    Vec3s light;
    Vec3s dir; /* from the quad to the light */
    int cx, cy, cz;
    short len;
    int nx, ny, nz;
    int color;
    int dot;

    light.x = PANEL_LIGHT_X;
    light.y = PANEL_LIGHT_Y;
    light.z = PANEL_LIGHT_Z;
    cx = (a.x + b.x + c.x + d.x) / 4;
    cy = (a.y + d.y) / 2;
    cz = (a.z + b.z + c.z + d.z) / 4;
    dir.x = light.x - cx;
    dir.y = light.y - cy;
    dir.z = cz - light.z; /* sign opposite to x and y */
    len = MathLength3D(dir.x, dir.y, dir.z);
    nx = (dir.x << 10) / len;
    ny = (dir.y << 10) / len;
    nz = (dir.z << 10) / len;
    if (normal.z > 0) {
        normal.z = -normal.z;
        normal.y = -normal.y;
        normal.x = -normal.x;
    }
    dot = (nx * normal.x + ny * normal.y + nz * normal.z) / 1024;
    cx = -dot; /* from here on the light on the surface */
    if (cx > 1024) {
        cx = 1024;
    }
    if (cx < 0) {
        cx = 0;
    }
    color = cx * PANEL_LIGHT_AMBIENT / 1024 * material.brightness / 256
            + material.brightness * PANEL_LIGHT_AMBIENT / 256;
    poly->r0 = color;
    poly->g0 = color;
    poly->b0 = color;
    dot = dot * (normal.z << 1) / 1024 - nz; /* z of the reflected light */
    if (1024 - material.highlightWidth < dot) {
        len = material.highlightLevel * (dot - (1024 - material.highlightWidth)) / material.highlightWidth;
    } else {
        len = 0;
    }
    poly->clut = GetClut(PANEL_CLUT_X, (short)len + PANEL_CLUT_Y);
    PanelProjectQuad(a, b, c, d, poly);
}

/* Perspective projection of four corners. */
void PanelProjectQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, POLY_FT4 *poly) {
    poly->x0 = a.x * PROJECT_DISTANCE / a.z + PROJECT_CENTER_X;
    poly->y0 = a.y * PROJECT_DISTANCE / a.z + PROJECT_CENTER_Y;
    poly->x1 = b.x * PROJECT_DISTANCE / b.z + PROJECT_CENTER_X;
    poly->y1 = b.y * PROJECT_DISTANCE / b.z + PROJECT_CENTER_Y;
    poly->x2 = c.x * PROJECT_DISTANCE / c.z + PROJECT_CENTER_X;
    poly->y2 = c.y * PROJECT_DISTANCE / c.z + PROJECT_CENTER_Y;
    poly->x3 = d.x * PROJECT_DISTANCE / d.z + PROJECT_CENTER_X;
    poly->y3 = d.y * PROJECT_DISTANCE / d.z + PROJECT_CENTER_Y;
}

/* takes over the angle, the speed of the rotation and the material with the texture slot of another panel */
#define PANEL_COPY(dst, src) \
    (dst).angle = (src).angle; \
    (dst).material = (src).material; \
    (dst).spinPhase = (src).spinPhase

/* the picture may be replaced; the slot number stays in the panel */
#define PANEL_FREE_SLOT(panel) gPanelSlotFields[(panel).material.textureSlot] = PANEL_SLOT_FREE

/* Moves the selection: up goes back to the field before, the other directions go through an exit that was already
   used in the game, but not to the ending. Starts the movement of the panels. */
void PracticeMoveSelection(short pressed) {
    if (((pressed & PAD_UP) != 0) & (gPracticePath[(gPracticePathPos - 1) & PRACTICE_PATH_MASK] != -1)) {
        SoundPlaySe(SE_CURSOR);
        gPracticeTransition = PRACTICE_MOVE_BACK | PRACTICE_MOVE_FRAMES;
        gPracticeLeftField = gPracticePath[gPracticePathPos];
        gPracticePath[gPracticePathPos] = -1;
        gPracticePathPos = (gPracticePathPos - 1) & PRACTICE_PATH_MASK;
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_LEFT]) {
            gPracticeTransition = PRACTICE_MOVE_BACK | PRACTICE_MOVE_EXIT_LEFT | PRACTICE_MOVE_FRAMES;
        }
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_DOWN]) {
            gPracticeTransition |= PRACTICE_MOVE_EXIT_DOWN;
        }
        if (gPracticeLeftField == gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_RIGHT]) {
            gPracticeTransition |= PRACTICE_MOVE_EXIT_RIGHT;
        }
        PANEL_FREE_SLOT(gPracticePanels[PANEL_LEFT]);
        PANEL_FREE_SLOT(gPracticePanels[PANEL_DOWN]);
        PANEL_FREE_SLOT(gPracticePanels[PANEL_RIGHT]);
        PANEL_FREE_SLOT(gPracticePanels[PANEL_LEAVING]);
        PANEL_COPY(gPracticePanels[PANEL_LEAVING], gPracticePanels[PANEL_CURRENT]);
        gPracticeField = gPracticePath[gPracticePathPos];
    } else if (((pressed & PAD_LEFT) != 0) &
               (gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_LEFT] != STAGE_EXIT_NONE)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_LEFT] != STAGE_EXIT_ENDING &&
            PRACTICE_EXIT_IS_OPEN(gPracticePath[gPracticePathPos], PRACTICE_EXIT_LEFT)) {
            SoundPlaySe(SE_CURSOR);
            gPracticePathPos = (gPracticePathPos + 1) & PRACTICE_PATH_MASK;
            gPracticePath[gPracticePathPos] =
                gStageDefs[gPracticePath[(gPracticePathPos - 1) & PRACTICE_PATH_MASK]].exits[PRACTICE_EXIT_LEFT];
            PANEL_FREE_SLOT(gPracticePanels[PANEL_DOWN]);
            PANEL_FREE_SLOT(gPracticePanels[PANEL_RIGHT]);
            PANEL_FREE_SLOT(gPracticePanels[PANEL_LEAVING]);
            PANEL_COPY(gPracticePanels[PANEL_LEAVING], gPracticePanels[PANEL_CURRENT]);
            PANEL_COPY(gPracticePanels[PANEL_CURRENT], gPracticePanels[PANEL_LEFT]);
            gPracticeTransition = PRACTICE_MOVE_LEFT | PRACTICE_MOVE_FRAMES;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    } else if (((pressed & PAD_DOWN) != 0) &
               (gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_DOWN] != STAGE_EXIT_NONE)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_DOWN] != STAGE_EXIT_ENDING &&
            PRACTICE_EXIT_IS_OPEN(gPracticePath[gPracticePathPos], PRACTICE_EXIT_DOWN)) {
            SoundPlaySe(SE_CURSOR);
            gPracticePathPos = (gPracticePathPos + 1) & PRACTICE_PATH_MASK;
            gPracticePath[gPracticePathPos] =
                gStageDefs[gPracticePath[(gPracticePathPos - 1) & PRACTICE_PATH_MASK]].exits[PRACTICE_EXIT_DOWN];
            PANEL_FREE_SLOT(gPracticePanels[PANEL_LEFT]);
            PANEL_FREE_SLOT(gPracticePanels[PANEL_RIGHT]);
            PANEL_FREE_SLOT(gPracticePanels[PANEL_LEAVING]);
            PANEL_COPY(gPracticePanels[PANEL_LEAVING], gPracticePanels[PANEL_CURRENT]);
            PANEL_COPY(gPracticePanels[PANEL_CURRENT], gPracticePanels[PANEL_DOWN]);
            gPracticeTransition = PRACTICE_MOVE_DOWN | PRACTICE_MOVE_FRAMES;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    } else if (((pressed & PAD_RIGHT) != 0) &
               (gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_RIGHT] != STAGE_EXIT_NONE)) {
        if (gStageDefs[gPracticePath[gPracticePathPos]].exits[PRACTICE_EXIT_RIGHT] != STAGE_EXIT_ENDING &&
            PRACTICE_EXIT_IS_OPEN(gPracticePath[gPracticePathPos], PRACTICE_EXIT_RIGHT)) {
            SoundPlaySe(SE_CURSOR);
            gPracticePathPos = (gPracticePathPos + 1) & PRACTICE_PATH_MASK;
            gPracticePath[gPracticePathPos] =
                gStageDefs[gPracticePath[(gPracticePathPos - 1) & PRACTICE_PATH_MASK]].exits[PRACTICE_EXIT_RIGHT];
            PANEL_FREE_SLOT(gPracticePanels[PANEL_DOWN]);
            PANEL_FREE_SLOT(gPracticePanels[PANEL_LEFT]);
            PANEL_FREE_SLOT(gPracticePanels[PANEL_LEAVING]);
            PANEL_COPY(gPracticePanels[PANEL_LEAVING], gPracticePanels[PANEL_CURRENT]);
            PANEL_COPY(gPracticePanels[PANEL_CURRENT], gPracticePanels[PANEL_RIGHT]);
            gPracticeTransition = PRACTICE_MOVE_RIGHT | PRACTICE_MOVE_FRAMES;
            gPracticeField = gPracticePath[gPracticePathPos];
        }
    }
}

#define TIME_DIGIT (TEXT_DIGIT | TEXT_CLUT(1) | TEXT_12X16)

/* Writes field number, time limit and record time of a stage on the right side. */
void PracticeDrawFieldInfo(short field) {
    u_short text[4];
    short hundredths;

    PracticeDrawString(165, 40, kTextFieldLabel);
    if (gStageDefs[field].fieldNumber < 10) {
        text[0] = gStageDefs[field].fieldNumber + (TEXT_DIGIT | TEXT_CLUT(5) | TEXT_16X16);
        text[1] = 0;
        PracticeDrawString(255, 40, text);
    } else {
        text[0] = gStageDefs[field].fieldNumber / 10 + (TEXT_DIGIT | TEXT_CLUT(5) | TEXT_12X16);
        text[1] = gStageDefs[field].fieldNumber % 10 + (TEXT_DIGIT | TEXT_CLUT(5) | TEXT_12X16);
        text[2] = 0;
        PracticeDrawString(250, 40, text);
    }

    PracticeDrawString(165, 80, kTextTimeLabel);
    text[0] = gStageDefs[field].timeMinutes / 10 + TIME_DIGIT;
    text[1] = gStageDefs[field].timeMinutes % 10 + TIME_DIGIT;
    text[2] = 0;
    PracticeDrawString(195, 100, text);
    PracticeDrawString(219, 100, kTextTimeColon);
    text[0] = gStageDefs[field].timeSeconds / 10 + TIME_DIGIT;
    text[1] = gStageDefs[field].timeSeconds % 10 + TIME_DIGIT;
    text[2] = 0;
    PracticeDrawString(231, 100, text);

    PracticeDrawString(165, 127, kTextRecordLabel);
    text[0] = gStageDefs[field].bestMinutes / 10 + TIME_DIGIT;
    text[1] = gStageDefs[field].bestMinutes % 10 + TIME_DIGIT;
    text[2] = 0;
    PracticeDrawString(195, 147, text);
    PracticeDrawString(219, 147, kTextTimeColon);
    text[0] = gStageDefs[field].bestSeconds / 10 + TIME_DIGIT;
    text[1] = gStageDefs[field].bestSeconds % 10 + TIME_DIGIT;
    text[2] = 0;
    PracticeDrawString(231, 147, text);
    PracticeDrawString(255, 147, kTextTimePoint);
    hundredths = gStageDefs[field].bestFrames * 100 / 60;
    text[0] = hundredths / 10 + TIME_DIGIT;
    text[1] = hundredths % 10 + TIME_DIGIT;
    text[2] = 0;
    PracticeDrawString(267, 147, text);

    SetDrawMode(&gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount], 0, 0, gFontTPage, 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_TEXT],
            &gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount]);
    gPracticeDrawModeCount++;
}

/* Draws a text with the lower edge at y; format: see TEXT_CLUT in menu.h. */
void PracticeDrawString(short x, short y, u_short *text) {
    int w, h, v;
    int c;
    int u, glyphV;

    w = h = v = 0;
    while (*(short *)text != 0) {
        if (gPracticeSpriteCount < PRACTICE_SPRITE_MAX) {
            switch ((*text >> 12) & 7) {
            case TEXT_10X8 >> 12:
                w = 10;
                h = 8;
                v = 0;
                break;
            case TEXT_12X16 >> 12:
                w = 12;
                h = 16;
                v = 0x80;
                break;
            case TEXT_16X16 >> 12:
                w = 16;
                h = 16;
                v = 0xC0;
                break;
            }
            c = *text & 0xFF;
            u = w * (c % 16);
            glyphV = v + h * (c / 16);
            SpriteInit(&gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount], x, y - h, u, glyphV,
                       (short)gFontClut + ((*text >> 8) & 0xF), w, h);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_TEXT],
                    &gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount]);
            gPracticeSpriteCount++;
        } else {
            DebugPrintf(kDebugErrorText);
        }
        text++;
        x += w;
    }
}

/* Draws the background picture as two sprites from two texture pages. */
void PracticeDrawBackground(void) {
    SpriteInit(&gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount], 0, 0, 0, 0,
               GetClut(0, MENU_PICTURE_CLUT_Y), 255, SCREEN_HEIGHT);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_BACKGROUND],
            &gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount]);
    gPracticeSpriteCount++;
    SetDrawMode(&gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount], 0, 0,
                GetTPage(1, 0, MENU_PICTURE_X, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_BACKGROUND],
            &gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount]);
    gPracticeDrawModeCount++;
    SpriteInit(&gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount], 255, 0, 0, 0,
               GetClut(0, MENU_PICTURE_CLUT_Y), 64, SCREEN_HEIGHT);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_BACKGROUND],
            &gPracticeSprites[gDrawBufferIndex][gPracticeSpriteCount]);
    gPracticeSpriteCount++;
    SetDrawMode(&gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount], 0, 0,
                GetTPage(1, 0, MENU_PICTURE_X + 0x80, 0), 0);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_BACKGROUND],
            &gPracticeDrawModes[gDrawBufferIndex][gPracticeDrawModeCount]);
    gPracticeDrawModeCount++;
}

/* Start position and material of all panels; all texture slots are free. */
void PracticeResetPanels(void) {
    short angles[PANEL_COUNT][5]; /* only column 0 is used, all are 0 */
    PanelMaterialTable materials;
    short i;

    memset((char *)angles, 0, sizeof(angles));
    materials = kPanelMaterials;
    for (i = 0; i != PANEL_COUNT; i++) {
        gPracticePanels[i].angle = angles[i][0];
        gPracticePanels[i].material.brightness = materials.values[i][0];
        gPracticePanels[i].material.highlightWidth = materials.values[i][1];
        gPracticePanels[i].material.highlightLevel = materials.values[i][2];
        gPracticePanels[i].spinPhase = 0;
    }
    for (i = 0; i != PANEL_SLOT_COUNT; i++) {
        gPanelSlotFields[i] = PANEL_SLOT_FREE;
    }
}

/* Loads RENSYUU.BIN: background, digits and area pictures. Makes PANEL_CLUT_LEVELS CLUTs for the pictures that
   go in steps from their own colors (row 0) to white. */
void PracticeLoadGraphics(void) {
    RECT rect;
    u_short clut[256];
    int *file; /* starts with the offsets of the three parts */
    u_short *src;
    short c;
    int i;
    int level;
    int r, g, b;
    char *tim;

    file = FileLoad(kPracticeFileName, 0);
    TimLoadPacked((char *)file + file[0], 0, MENU_PICTURE_CLUT_Y, MENU_PICTURE_X, 0);
    gPanelDigitBitmaps = (char *)file + file[1];
    gPanelDigitBitmaps = DataUnpack(gPanelDigitBitmaps, 0);
    gPanelPictures = (u_char *)file + file[2];
    tim = DataUnpack(gPanelPictures, 0);
    gPanelTimData = tim;
    gPanelPictures = (u_char *)((Tim8 *)tim)->pixels;
    src = ((Tim8 *)tim)->clut;
    FileRelease(file);
    for (level = 0; level != PANEL_CLUT_LEVELS; level++) {
        for (i = 0; i != 256; i++) {
            c = src[i];
            if (c) {
                r = c & 0x1F;
                g = (c >> 5) & 0x1F;
                b = (c >> 10) & 0x1F;
                r = (0x1F - r) * (0x1F - level) / 0x1F;
                r = 0x1F - r;
                g = (0x1F - g) * (0x1F - level) / 0x1F;
                g = 0x1F - g;
                g <<= 5;
                b = (0x1F - b) * (0x1F - level) / 0x1F;
                b = 0x1F - b;
                b <<= 10;
                clut[i] = r + g + b + (c & 0x8000);
            } else {
                clut[i] = 0;
            }
        }
        rect.x = PANEL_CLUT_X;
        rect.y = level + PANEL_CLUT_Y;
        rect.w = 256;
        rect.h = 1;
        LoadImage(&rect, clut);
        DrawSync(0);
    }
}

/* Waits for the next frame, swaps the buffers and draws the screen. Also the background callback of the menu. */
void PracticeDrawFrame(void) {
    gPracticeSpriteCount = 0;
    gPracticeDrawModeCount = 0;
    DrawSync(0);
    FrameFlipWait();
    gDrawBufferIndex = (gDrawBufferIndex + 1) & 1;
    ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
    PracticeDrawBackground();
    PracticeDrawFieldTree(gPracticePath[gPracticePathPos]);
    PracticeDrawFieldInfo(gPracticeField);
}

/* Selects the first field and forgets the way. */
void PracticeResetPath(void) {
    short i;

    gPracticePathPos = 0;
    gPracticePath[0] = 0;
    gPracticeField = 0;
    gPracticeLeftField = 0;
    for (i = 1; i != PRACTICE_PATH_LENGTH; i++) {
        gPracticePath[i] = -1;
    }
}

/* Not called. */
void PanelFreeTextureSlot(short slot) {
    gPanelSlotFields[slot] = PANEL_SLOT_FREE;
}

/* Draws a digit (1 bit per pixel) into a picture of PANEL_PICTURE_SIZE pixels width with 8 bits per pixel. */
void PanelDrawDigit(u_char *dst, u_char *digit) {
    short i;
    short j;
    short k;

    for (i = 0; i != PANEL_DIGIT_HEIGHT; i++, dst += PANEL_PICTURE_SIZE - PANEL_DIGIT_WIDTH) {
        for (j = 0; j != PANEL_DIGIT_WIDTH / 8; j++) {
            for (k = 7; k != -1; k--) {
                if ((*digit >> k) & 1) {
                    *dst = PANEL_DIGIT_COLOR;
                }
                dst++;
            }
            digit++;
        }
    }
}

/* Used by menu_draw.c. It stands in this file because the original has it here; the array size gives the zeros
   that follow it. */
const char kReplayMenuPictureFile[16] = "\\REG.BIN;1";
