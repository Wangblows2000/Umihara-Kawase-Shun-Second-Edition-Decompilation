/* Field select screen of the practice mode: its loop, the pictures of the fields in VRAM and the rotating
   panels of the selected field and of the fields behind its exits. Dreamcast version of src/menu/practice_select.c: the
   field number is drawn into the picture in double resolution, too (PanelUploadTexture). */
#include <string.h>

#include "common.h"
#include "psyq/libgpu.h"
#include "game/input.h"
#include "game/main.h"
#include "game/menu.h"
#include "game/practice.h"
#include "game/sound.h"
#include "game/stage.h"
#include "game/util.h"
#include "gfx_dc.h"

/* Defined here: reached through $gp */
char *gPanelDigitBitmaps;
u_char *gPanelPictures;
u_int gPadPressed;
u_int gPadHeld;
u_int gPadRaw;
u_int gPadHeldCopy;
short gPracticeField;
short gPracticeOpenMenu;
short gPracticeTransition;
short gDrawBufferIndex;
SPRT **gPracticeSprites;
char *gPanelTimData;
DR_MODE **gPracticeDrawModes;
Panel *gPracticePanels;
short gPracticeLeftField;
short gPracticePathPos;

#define PANEL_DIGIT_COLOR 0xF9 /* index of the CLUT, as in practice_draw.c */

/* Used by practice_draw.c. They stand here because the original has them in front of the jump table of
   PracticeSelectUpdate. */
const PanelMaterialTable kPanelMaterials = {
    { { 256, 512, 16 }, /* PANEL_CURRENT */
      { 256, 512, 12 }, /* PANEL_LEFT */
      { 256, 512, 12 }, /* PANEL_DOWN */
      { 256, 512, 12 }, /* PANEL_RIGHT */
      { 0, 0, 0 } }     /* PANEL_LEAVING: gets a copy of PANEL_CURRENT */
};
const char kPracticeFileName[] = "\\RENSYUU.BIN;1";

/* Runs the field select screen. keepPath 0: starts at the first field; else the selection of the last time stays
   and the menu opens at once. Returns the index of the chosen stage or PRACTICE_LEAVE. */
int PracticeSelectRun(short keepPath) {
    DR_MODE drawModes[2][PRACTICE_DRAW_MODE_MAX];
    DR_MODE *drawModePtrs[2];
    SPRT sprites[2][PRACTICE_SPRITE_MAX];
    SPRT *spritePtrs[2];
    Panel panels[PANEL_COUNT];
    DRAWENV *env0;
    DRAWENV *env1;
    short result;

    SetDispMask(0);
    DrawSync(0);
    ScreenSetup(SCREEN_WIDTH);
    env0 = &gDrawEnvs[0];
    env1 = &gDrawEnvs[1];
    env0->r0 = 0;
    env0->g0 = 100;
    env0->b0 = 128;
    env1->r0 = 0;
    env1->g0 = 100;
    env1->b0 = 128;
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    drawModePtrs[0] = drawModes[0];
    drawModePtrs[1] = drawModes[1];
    gPracticeDrawModes = drawModePtrs;
    spritePtrs[0] = sprites[0];
    spritePtrs[1] = sprites[1];
    gPracticeSprites = spritePtrs;
    gPracticePanels = panels;
    gDrawBufferIndex = 0;
    PracticeResetPanels();
    PracticeLoadGraphics();
    gPracticeTransition = 0;
    if (keepPath == 0) {
        gPracticeOpenMenu = 0;
        PracticeResetPath();
    } else {
        gPracticeOpenMenu = 1;
    }
    SetDispMask(1);
    gPracticeTransition = 0;
    while ((result = PracticeSelectUpdate()) == PRACTICE_CONTINUE);
    DrawSync(0);
    DataUnpackFree(gPanelDigitBitmaps);
    DataUnpackFree(gPanelTimData);
    return result;
}

/* One frame: draws the screen, moves the selection and opens the menu with START or PAD_CONFIRM.
   Returns PRACTICE_CONTINUE, PRACTICE_LEAVE or the chosen stage. */
short PracticeSelectUpdate(void) {
    short result;
    int openMenu;

    PracticeDrawFrame();
    gPadHeldCopy = gPadRaw;
    gPadPressed = gPadRaw & ~gPadHeld;
    gPadHeld = gPadRaw;
    if (gPadPressed) {
        PracticeMoveSelection((short)gPadPressed);
    }
    openMenu = gPadPressed & (PAD_START | PAD_CONFIRM);
    if ((openMenu != 0) | (gPracticeOpenMenu != 0)) {
        if (openMenu) {
            SoundPlaySe(SE_CONFIRM);
        }
        result = MenuRunMode(MENU_MODE_PRACTICE, PracticeDrawFrame);
        gPracticeOpenMenu = 0;
        switch (result) {
        case MENU_PRACTICE_CANCEL:
        case MENU_PRACTICE_BACK:
            break;
        case MENU_PRACTICE_PLAY:
            return gPracticeField;
        case MENU_PRACTICE_LOADED:
            PracticeResetPanels();
            PracticeResetPath();
            break;
        case MENU_PRACTICE_SAVED:
            break;
        case MENU_PRACTICE_END:
            return PRACTICE_LEAVE;
        }
    }
    if (gPadPressed & PAD_CANCEL) {
        return PRACTICE_LEAVE;
    }
    return PRACTICE_CONTINUE;
}

/* Returns the texture slot with the picture of a field (stage index or PANEL_SLOT_ENDING). If there is none,
   takes a free slot and loads the picture into it; 0 if no slot is free. */
int PanelGetTextureSlot(short field) {
    short i;

    for (i = 0; i != PANEL_SLOT_COUNT; i++) {
        if (gPanelSlotFields[i] == field) {
            return i;
        }
    }
    for (i = 0; i != PANEL_SLOT_COUNT; i++) {
        if (gPanelSlotFields[i] == PANEL_SLOT_FREE) {
            gPanelSlotFields[i] = field;
            if (field != PANEL_SLOT_ENDING) {
                PanelUploadTexture(i, gStageDefs[field].area, gStageDefs[field].fieldNumber);
            } else {
                PanelUploadTexture(i, PANEL_PICTURE_ENDING, PANEL_SLOT_ENDING);
            }
            return i;
        }
    }
    return 0;
}

/* Draws a digit in double resolution over the picture at this place, as PanelDrawDigit does with the normal one. */
static void PanelDrawDigitHd(RECT *rect, short x, short digit) {
    GfxHdBitmap(rect->x * 2 + x, rect->y + 18, (u_char *)gPanelDigitBitmaps + digit * PANEL_DIGIT_BYTES,
                PANEL_DIGIT_WIDTH, PANEL_DIGIT_HEIGHT, PANEL_DIGIT_COLOR);
}

/* Loads the two sides of a panel into a texture slot: the picture of the area with the field number and beside it
   the picture alone. number PANEL_SLOT_ENDING: no number. Old-style definition: the callers pass int values. */
void PanelUploadTexture(slot, area, number)
short slot;
short area;
short number;
{
    RECT rect;
    u_char picture[PANEL_PICTURE_BYTES];
    u_char *src;
    short i;
    short digit;

    src = gPanelPictures + area * PANEL_PICTURE_BYTES;
    for (i = 0; i != PANEL_PICTURE_BYTES; i++) {
        picture[i] = *src++;
    }
    if (number != PANEL_SLOT_ENDING) {
        if (number < 10) {
            PanelDrawDigit(&picture[18 * PANEL_PICTURE_SIZE + 28],
                           (u_char *)gPanelDigitBitmaps + number * PANEL_DIGIT_BYTES);
        } else {
            digit = number / 10;
            PanelDrawDigit(&picture[18 * PANEL_PICTURE_SIZE + 14],
                           (u_char *)gPanelDigitBitmaps + digit * PANEL_DIGIT_BYTES);
            digit = number % 10;
            PanelDrawDigit(&picture[18 * PANEL_PICTURE_SIZE + 42],
                           (u_char *)gPanelDigitBitmaps + digit * PANEL_DIGIT_BYTES);
        }
    }
    /* widths in VRAM units of 2 pixels */
    rect.x = kPanelTextureSlots[slot].x + kPanelTextureSlots[slot].w / 2;
    rect.y = kPanelTextureSlots[slot].y + kPanelTextureSlots[slot].h;
    rect.w = PANEL_PICTURE_SIZE / 2;
    rect.h = PANEL_PICTURE_SIZE;
    LoadImage(&rect, (u_long *)picture);
    if (number != PANEL_SLOT_ENDING && GfxHdPicture(rect.x, rect.y, rect.w, rect.h, src - PANEL_PICTURE_BYTES)) {
        if (number < 10) {
            PanelDrawDigitHd(&rect, 28, number);
        } else {
            PanelDrawDigitHd(&rect, 14, number / 10);
            PanelDrawDigitHd(&rect, 42, number % 10);
        }
    }
    DrawSync(0);
    rect.x = kPanelTextureSlots[slot].x + kPanelTextureSlots[slot].w / 2 + PANEL_PICTURE_SIZE / 2;
    src = gPanelPictures + area * PANEL_PICTURE_BYTES;
    rect.y = kPanelTextureSlots[slot].y + kPanelTextureSlots[slot].h;
    rect.w = PANEL_PICTURE_SIZE / 2;
    rect.h = PANEL_PICTURE_SIZE;
    LoadImage(&rect, (u_long *)src);
    DrawSync(0);
}

/* place and movement of the panels */
#define PANEL_Z 200
#define PANEL_SPIN_DIVISOR 24 /* of the sine that gives the speed of the rotation */
#define PANEL_X (-100)        /* panel of the selected field; its y is 0 */
#define PANEL_PART_TEXELS (PANEL_PICTURE_SIZE / PANEL_PARTS)

/* frames left of the movement, from PRACTICE_MOVE_FRAMES down */
#define MOVE_TIMER (gPracticeTransition & PRACTICE_MOVE_TIMER_MASK)

/* rotates a panel by one frame; the speed swings between both directions */
#define PANEL_SPIN(panel, speed) \
    speed = kSinTable[(panel).spinPhase] / PANEL_SPIN_DIVISOR; \
    (panel).spinPhase = ((panel).spinPhase + 1) & ANGLE_MASK; \
    (panel).angle = ((panel).angle + speed) & ANGLE_MASK

/* Draws the panel of the selected field and of the fields behind its open exits. While the selection moves, only
   the old and the new field are drawn: they slide and change their size.
   Old-style definition: the callers pass int values. */
void PracticeDrawFieldTree(field)
short field;
{
    Vec3s offsetX; /* x, y, z: of the left, lower and right panel */
    Vec3s offsetY;
    Vec3s offsetZ;
    short x, y, z;          /* PANEL_CURRENT */
    short oldX, oldY, oldZ; /* PANEL_LEAVING */
    short shrink;           /* from the full to the small size */
    short speed;

    offsetX = kPanelExitOffsetX[0];
    offsetY = kPanelExitOffsetY[0];
    memset((char *)&offsetZ, 0, sizeof(offsetZ));
    shrink = PANEL_SIZE_SMALL - PANEL_SIZE;
    oldX = oldY = oldZ = 0;
    switch (gPracticeTransition & PRACTICE_MOVE_DIRECTION_MASK) {
    case PRACTICE_MOVE_DOWN:
        x = PANEL_X;
        y = MOVE_TIMER * 150 / 32;
        z = PANEL_Z;
        oldX = PANEL_X;
        oldY = MOVE_TIMER * 200 / 32 - 200;
        oldZ = PANEL_Z;
        break;
    case PRACTICE_MOVE_RIGHT:
        x = MOVE_TIMER * 120 / 32 + PANEL_X;
        y = MOVE_TIMER * 75 / 32;
        z = PANEL_Z;
        oldX = PANEL_X;
        oldY = MOVE_TIMER * 200 / 32 - 200;
        oldZ = PANEL_Z;
        break;
    case PRACTICE_MOVE_LEFT:
        x = -(MOVE_TIMER * 120) / 32 + PANEL_X;
        y = MOVE_TIMER * 75 / 32;
        z = PANEL_Z;
        oldX = PANEL_X;
        oldY = MOVE_TIMER * 200 / 32 - 200;
        oldZ = PANEL_Z;
        break;
    case PRACTICE_MOVE_BACK:
        x = PANEL_X;
        y = -(MOVE_TIMER * 200) / 32;
        z = PANEL_Z;
        if ((gPracticeTransition & PRACTICE_MOVE_EXIT_MASK) == PRACTICE_MOVE_EXIT_LEFT) {
            oldX = MOVE_TIMER * 120 / 32 + PANEL_X - 120;
            oldY = -(MOVE_TIMER * 75) / 32 + 75;
            oldZ = PANEL_Z;
        }
        if ((gPracticeTransition & PRACTICE_MOVE_EXIT_MASK) == PRACTICE_MOVE_EXIT_DOWN) {
            oldX = PANEL_X;
            oldY = -(MOVE_TIMER * 150) / 32 + 150;
            oldZ = PANEL_Z;
        }
        if ((gPracticeTransition & PRACTICE_MOVE_EXIT_MASK) == PRACTICE_MOVE_EXIT_RIGHT) {
            oldX = -(MOVE_TIMER * 120) / 32 + PANEL_X + 120;
            oldY = -(MOVE_TIMER * 75) / 32 + 75;
            oldZ = PANEL_Z;
        }
        break;
    default:
        x = PANEL_X;
        y = 0;
        z = PANEL_Z;
        break;
    }
    PANEL_SPIN(gPracticePanels[PANEL_CURRENT], speed);
    gPracticePanels[PANEL_CURRENT].material.textureSlot = PanelGetTextureSlot(field);
    PanelDrawRotating(&gPracticePanels[PANEL_CURRENT], x, y, z, shrink * MOVE_TIMER / 32 + PANEL_SIZE);
    if (MOVE_TIMER != 0) {
        PANEL_SPIN(gPracticePanels[PANEL_LEAVING], speed);
        if ((gPracticeTransition & PRACTICE_MOVE_DIRECTION_MASK) == PRACTICE_MOVE_BACK) {
            gPracticePanels[PANEL_LEAVING].material.textureSlot = PanelGetTextureSlot(gPracticeLeftField);
        } else {
            gPracticePanels[PANEL_LEAVING].material.textureSlot =
                PanelGetTextureSlot(gPracticePath[(gPracticePathPos - 1) & PRACTICE_PATH_MASK]);
        }
        PanelDrawRotating(&gPracticePanels[PANEL_LEAVING], oldX, oldY, oldZ,
                          shrink + (short)(MOVE_TIMER * (PANEL_SIZE - PANEL_SIZE_SMALL) / 32 + PANEL_SIZE));
        gPracticeTransition--;
        return;
    }
    gPracticeTransition = 0;
    gPanelSlotFields[gPracticePanels[PANEL_LEAVING].material.textureSlot] = PANEL_SLOT_FREE;
    if ((gStageDefs[field].exits[PRACTICE_EXIT_LEFT] != STAGE_EXIT_NONE) &
        (PRACTICE_EXIT_IS_OPEN(field, PRACTICE_EXIT_LEFT) != 0)) {
        PANEL_SPIN(gPracticePanels[PANEL_LEFT], speed);
        gPracticePanels[PANEL_LEFT].material.textureSlot =
            PanelGetTextureSlot(gStageDefs[field].exits[PRACTICE_EXIT_LEFT]);
        PanelDrawRotating(&gPracticePanels[PANEL_LEFT], (short)(offsetX.x + PANEL_X), offsetY.x,
                          (short)(offsetZ.x + PANEL_Z), shrink + PANEL_SIZE);
    }
    if ((gStageDefs[field].exits[PRACTICE_EXIT_DOWN] != STAGE_EXIT_NONE) &&
        PRACTICE_EXIT_IS_OPEN(field, PRACTICE_EXIT_DOWN)) {
        PANEL_SPIN(gPracticePanels[PANEL_DOWN], speed);
        gPracticePanels[PANEL_DOWN].material.textureSlot =
            PanelGetTextureSlot(gStageDefs[field].exits[PRACTICE_EXIT_DOWN]);
        PanelDrawRotating(&gPracticePanels[PANEL_DOWN], (short)(offsetX.y + PANEL_X), offsetY.y,
                          (short)(offsetZ.y + PANEL_Z), shrink + PANEL_SIZE);
    }
    if ((gStageDefs[field].exits[PRACTICE_EXIT_RIGHT] != STAGE_EXIT_NONE) &
        (PRACTICE_EXIT_IS_OPEN(field, PRACTICE_EXIT_RIGHT) != 0)) {
        PANEL_SPIN(gPracticePanels[PANEL_RIGHT], speed);
        gPracticePanels[PANEL_RIGHT].material.textureSlot =
            PanelGetTextureSlot(gStageDefs[field].exits[PRACTICE_EXIT_RIGHT]);
        PanelDrawRotating(&gPracticePanels[PANEL_RIGHT], (short)(offsetX.z + PANEL_X), offsetY.z,
                          (short)(offsetZ.z + PANEL_Z), shrink + PANEL_SIZE);
    }
}

/* Draws a panel at x, y, z, rotated around its vertical axis; size = half of its width and height. It consists of
   4 x 4 quads with their own light, drawn twice: the face and, moved to the side and white, the edge.
   The side that is turned away shows the picture without a number. */
void PanelDrawRotating(Panel *panel, int x, int y, int z, short size) {
    Vec3s va, vb, vc, vd;
    Vec3s normal;
    POLY_FT4 outline;
    short left, top, front;
    int dz, dx;
    short isBack;
    int i, j;
    POLY_FT4 *face;
    POLY_FT4 *edge;
    short u, v;
    short thickness, edgeShift;
    int faceShift;

    normal.x = -kSinTable[panel->angle];
    normal.y = 0;
    normal.z = -kSinTable[(panel->angle + ANGLE_QUARTER) & ANGLE_MASK];
    dx = kSinTable[(panel->angle + ANGLE_QUARTER) & ANGLE_MASK] * size / 1024;
    dz = kSinTable[panel->angle] * size / 2048; /* half the depth of a real rotation */
    va.x = vc.x = x - dx;
    va.y = vb.y = y - size;
    va.z = vc.z = z - dz;
    vb.x = vd.x = va.x + dx * 2;
    vb.z = vd.z = va.z + dz * 2;
    vc.y = vd.y = va.y + size * 2;
    left = va.x;
    top = va.y;
    front = va.z;
    PanelProjectQuad(va, vb, vc, vd, &outline);
    isBack = 0;
    if ((outline.x1 - outline.x0) * (outline.y3 - outline.y0) - (outline.x3 - outline.x0) * (outline.y1 - outline.y0) <
        0) {
        isBack = -1;
    }
    for (i = 0; i != PANEL_PARTS; i++) {
        for (j = 0; j != PANEL_PARTS; j++) {
            face = &panel->polys[gDrawBufferIndex][0][i * PANEL_PARTS + j];
            va.x = vc.x = left + dx * (j << 1) / PANEL_PARTS;
            va.y = vb.y = top + size * (i << 1) / PANEL_PARTS;
            va.z = vc.z = front + dz * (j << 1) / PANEL_PARTS;
            vb.x = vd.x = left + dx * (j * 2 + 2) / PANEL_PARTS;
            vb.z = vd.z = front + dz * (j * 2 + 2) / PANEL_PARTS;
            vc.y = vd.y = top + size * ((i + 1) << 1) / PANEL_PARTS;
            SetPolyFT4(face);
            face->tpage = GetTPage(1, 0, kPanelTextureSlots[panel->material.textureSlot].x,
                                   kPanelTextureSlots[panel->material.textureSlot].y);
            SetShadeTex(face, 0);
            PanelProjectLitQuad(va, vb, vc, vd, normal, panel->material, face);
            thickness = kSinTable[panel->angle] / 512;
            if (isBack) {
                u = kPanelTextureSlots[panel->material.textureSlot].w + PANEL_PICTURE_SIZE;
                thickness = -thickness;
            } else {
                u = kPanelTextureSlots[panel->material.textureSlot].w;
            }
            v = kPanelTextureSlots[panel->material.textureSlot].h;
            face->u0 = u + j * PANEL_PART_TEXELS;
            face->v0 = v + i * PANEL_PART_TEXELS;
            face->u1 = u + (j + 1) * PANEL_PART_TEXELS - 1;
            face->v1 = v + i * PANEL_PART_TEXELS;
            face->u2 = u + j * PANEL_PART_TEXELS;
            face->v2 = v + (i + 1) * PANEL_PART_TEXELS - 1;
            face->u3 = u + (j + 1) * PANEL_PART_TEXELS - 1;
            face->v3 = v + (i + 1) * PANEL_PART_TEXELS - 1;
            edge = &panel->polys[gDrawBufferIndex][1][i * PANEL_PARTS + j];
            *edge = *face;
            edgeShift = thickness / 2;
            faceShift = thickness - edgeShift;
            face->x0 += faceShift;
            face->x1 += faceShift;
            face->x2 += faceShift;
            face->x3 += faceShift;
            edge->x0 -= edgeShift;
            edge->x1 -= edgeShift;
            edge->x2 -= edgeShift;
            edge->x3 -= edgeShift;
            edge->clut = GetClut(PANEL_CLUT_X, PANEL_CLUT_Y + PANEL_CLUT_LEVELS - 1);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_FACE], face);
            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[PRACTICE_OT_EDGE], edge);
        }
    }
}
