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

/* start values: brightness, highlightWidth and highlightLevel of each panel */
typedef struct {
    short values[PANEL_COUNT][3];
} PanelMaterialTable;

extern const PanelMaterialTable kPanelMaterials;
extern Vec3s kPanelExitOffsetX[]; /* one Vec3s: left, down, right */
extern Vec3s kPanelExitOffsetY[];

/* pictures in VRAM */
extern short gPanelSlotFields[5]; /* field in each slot, PANEL_SLOT_* */
#define PANEL_SLOT_FREE (-1)
#define PANEL_SLOT_ENDING (-2)    /* picture of the last exit */
extern RECT kPanelTextureSlots[]; /* [5] x, y: texture page; w, h: u, v in it */
int PanelGetTextureSlot(short field);
void PanelFreeTextureSlot(short slot);
/* (short slot, short area, short number); no parameters here because callers pass int values: */
void PanelUploadTexture();
void PanelDrawDigit(u_char *dst, u_char *digit);

/* state */
extern short gPracticeField;     /* selected field, index of gStageDefs */
extern short gPracticePath[256]; /* ring: fields on the way to it, -1 = empty */
extern short gPracticePathPos;   /* index of the selected field in it */
extern short gPracticeLeftField; /* field that was selected before "up" */
extern short gPracticeOpenMenu;  /* 1 = open the menu at once */
extern short gPracticeTransition; /* movement: bits 0-7 frames left (0x1F to 0), bits 12-15 direction: 1 down,
                                     2 right, 4 left, 8 back; bits 8-11 for "back": exit of the old field */

void PracticeResetPath(void);
void PracticeResetPanels(void);
void PracticeLoadGraphics(void);
void PracticeMoveSelection(short pressed);
void PracticeDrawFrame(void);
void PracticeDrawBackground(void);
/* (short field); no parameters here because callers pass int values: */
void PracticeDrawFieldTree();
void PracticeDrawFieldInfo(short field);
void PracticeDrawString(short x, short y, u_short *text);
void PanelDrawRotating(Panel *panel, int x, int y, int z, short size);
void PanelProjectQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, POLY_FT4 *poly);
/* declared by the callers:
     void PanelProjectLitQuad(Vec3s a, Vec3s b, Vec3s c, Vec3s d, Vec3s normal, Vec3s material, int unused, POLY_FT4 *poly);
         (practice_draw.c) practice_select.c passes a PanelMaterial, which fills the last vector and the unused word */

/* packets: one array for each frame buffer */
#define PRACTICE_SPRITE_MAX 256
extern SPRT **gPracticeSprites;
extern DR_MODE **gPracticeDrawModes;
extern short gPracticeSpriteCount;
extern short gPracticeDrawModeCount;

/* RENSYUU.BIN */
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
