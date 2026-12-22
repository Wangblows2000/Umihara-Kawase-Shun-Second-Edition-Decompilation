/* Field select screen of the practice mode: src/menu/practice_select.c,
   practice_draw.c. The selected field and the fields behind its exits are
   shown as rotating panels. */
#ifndef GAME_PRACTICE_H
#define GAME_PRACTICE_H

#include "psyq/libgpu.h"
#include "game/util.h"

int PracticeSelectRun(short keepPath);
#define PRACTICE_LEAVE (-1) /* result instead of a stage index */
short PracticeSelectUpdate(void);
#define PRACTICE_CONTINUE (-2) /* PracticeSelectUpdate: still open */

/* material of a panel, 0xA bytes */
typedef struct {
    short brightness;     /* 0x0 256 = 1.0 */
    short highlightWidth; /* 0x2 range below 0x400 in which the highlight is seen */
    short highlightLevel; /* 0x4 palette of the strongest highlight */
    short textureSlot;    /* 0x6 index of gPanelSlotFields */
    short pad8;
} PanelMaterial;

/* rotating panel, 0xA10 bytes. Instances: gPracticePanels[PANEL_COUNT] */
typedef struct {
    short angle;             /* 0x000 */
    PanelMaterial material;  /* 0x002 */
    POLY_FT4 polys[2][2][16]; /* 0x00C [frame buffer][0 = face, 1 = edge][4 x 4 parts] */
    short spinPhase;         /* 0xA0C index of kSinTable, gives the speed of the rotation */
    short padA0E;
} Panel;

#define PANEL_COUNT 5
extern Panel *gPracticePanels;
#define PANEL_CURRENT 0
#define PANEL_LEFT 1
#define PANEL_DOWN 2
#define PANEL_RIGHT 3
#define PANEL_LEAVING 4 /* field that is being left */

#define PANEL_SIZE 80       /* half of the width of the panel of the selected field */
#define PANEL_SIZE_SMALL 20 /* the other ones */
#define PANEL_PARTS 4       /* parts in each direction, each with its own light */

/* start values: brightness, highlightWidth and highlightLevel of each panel */
typedef struct {
    short values[PANEL_COUNT][3];
} PanelMaterialTable;

extern const PanelMaterialTable kPanelMaterials;
extern Vec3s kPanelExitOffsetX[]; /* one Vec3s: left, down, right */
extern Vec3s kPanelExitOffsetY[];

/* pictures in VRAM */
#define PANEL_SLOT_COUNT 5
extern short gPanelSlotFields[PANEL_SLOT_COUNT]; /* field in each slot, PANEL_SLOT_* */
#define PANEL_SLOT_FREE (-1)
#define PANEL_SLOT_ENDING (-2)    /* picture of the last exit */
extern RECT kPanelTextureSlots[]; /* [PANEL_SLOT_COUNT] x, y: texture page; w, h: u, v in it */
int PanelGetTextureSlot(short field);
void PanelFreeTextureSlot(short slot);
/* (short slot, short area, short number); no parameters here because callers pass int values: */
#ifdef DREAMCAST /* the SH-4 code needs the conversion in the caller */
void PanelUploadTexture(short slot, short area, short number);
#else
void PanelUploadTexture();
#endif
void PanelDrawDigit(u_char *dst, u_char *digit);

/* picture of an area, 8 bits per pixel */
#define PANEL_PICTURE_SIZE 80 /* pixels in each direction */
#define PANEL_PICTURE_BYTES (PANEL_PICTURE_SIZE * PANEL_PICTURE_SIZE)
#define PANEL_PICTURE_ENDING 4 /* number of the picture of the last exit */
#define PANEL_DIGIT_WIDTH 24
#define PANEL_DIGIT_HEIGHT 48
#define PANEL_DIGIT_BYTES (PANEL_DIGIT_WIDTH / 8 * PANEL_DIGIT_HEIGHT)

/* CLUTs of the pictures: row 0 normal, the last row white */
#define PANEL_CLUT_X 0x300
#define PANEL_CLUT_Y 0x1E0
#define PANEL_CLUT_LEVELS 32

/* state */
extern short gPracticeField;     /* selected field, index of gStageDefs */
#define PRACTICE_PATH_LENGTH 256
#define PRACTICE_PATH_MASK (PRACTICE_PATH_LENGTH - 1)
extern short gPracticePath[PRACTICE_PATH_LENGTH]; /* ring: fields on the way to it, -1 = empty */
extern short gPracticePathPos;   /* index of the selected field in it */
extern short gPracticeLeftField; /* field that was selected before "up" */
extern short gPracticeOpenMenu;  /* 1 = open the menu at once */
extern short gPracticeTransition; /* movement to another field, 0 = none */
#define PRACTICE_MOVE_TIMER_MASK 0x00FF /* frames left */
#define PRACTICE_MOVE_FRAMES 0x001F
#define PRACTICE_MOVE_DIRECTION_MASK 0xF000
#define PRACTICE_MOVE_DOWN 0x1000
#define PRACTICE_MOVE_RIGHT 0x2000
#define PRACTICE_MOVE_LEFT 0x4000
#define PRACTICE_MOVE_BACK 0x8000
/* with PRACTICE_MOVE_BACK: exit that leads to the old field */
#define PRACTICE_MOVE_EXIT_MASK 0x0F00
#define PRACTICE_MOVE_EXIT_DOWN 0x0100
#define PRACTICE_MOVE_EXIT_RIGHT 0x0200
#define PRACTICE_MOVE_EXIT_LEFT 0x0400

/* index of StageDef.exits, bit of StageDef.clearedExits */
#define PRACTICE_EXIT_DOWN 0
#define PRACTICE_EXIT_LEFT 1
#define PRACTICE_EXIT_RIGHT 2
#define PRACTICE_EXIT_IS_OPEN(field, exit) (gStageDefs[field].clearedExits & (1 << (exit)))

void PracticeResetPath(void);
void PracticeResetPanels(void);
void PracticeLoadGraphics(void);
void PracticeMoveSelection(short pressed);
void PracticeDrawFrame(void);
void PracticeDrawBackground(void);
/* (short field); no parameters here because callers pass int values: */
#ifdef DREAMCAST /* the SH-4 code needs the conversion in the caller */
void PracticeDrawFieldTree(short field);
#else
void PracticeDrawFieldTree();
#endif
void PracticeDrawFieldInfo(short field);
void PracticeDrawString(short x, short y, u_short *text);
void PanelDrawRotating(Panel *panel, int x, int y, int z, short size);
void PanelProjectQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, POLY_FT4 *poly);
void PanelProjectLitQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, Vec3s normal, PanelMaterial material, POLY_FT4 *poly);

/* entries of the ordering table */
#define PRACTICE_OT_BACKGROUND 0
#define PRACTICE_OT_EDGE 1
#define PRACTICE_OT_FACE 2
#define PRACTICE_OT_TEXT 3

/* packets: one array for each frame buffer */
#define PRACTICE_SPRITE_MAX 256
#define PRACTICE_DRAW_MODE_MAX 32
extern SPRT **gPracticeSprites;
extern DR_MODE **gPracticeDrawModes;
extern short gPracticeSpriteCount;
extern short gPracticeDrawModeCount;

/* RENSYUU.BIN: background, digits, area pictures */
extern const char kPracticeFileName[];
extern char *gPanelDigitBitmaps; /* 10 digits, 24x48 pixels of 1 bit */
extern char *gPanelTimData;      /* unpacked TIM with the area pictures */
extern u_char *gPanelPictures;   /* its pictures: 80x80 pixels of 8 bits; number 4 = last exit */

extern u_short kTextFieldLabel[]; /* "FIELD" */
extern u_short kTextTimeLabel[]; /* "TIME" */
extern u_short kTextRecordLabel[]; /* "RECORD" */
extern u_short kTextTimeColon[]; /* Colon between minutes and seconds */
extern u_short kTextTimePoint[]; /* Point between seconds and hundredths */
extern char kDebugErrorText[]; /* "ERR" */

#endif /* GAME_PRACTICE_H */
