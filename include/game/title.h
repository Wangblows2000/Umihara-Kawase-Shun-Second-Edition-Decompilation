/* Title screen: src/menu/title.c. */
#ifndef GAME_TITLE_H
#define GAME_TITLE_H

#include "psyq/libgpu.h"

int TitleRun(short skipLoad);
/* result */
#define TITLE_START 0
#define TITLE_REPLAY 1
#define TITLE_PRACTICE 2
#define TITLE_TIMEOUT (-1)

#define TITLE_IDLE_FRAMES 600

void TitleLoad(void);
void TitleResetMenu(void);
int TitleUpdate(void);
short TitleUpdateMenu(void); /* chosen item or: */
#define TITLE_MENU_OPEN (-1) /* nothing chosen yet */
#define TITLE_MENU_CANCEL (-2)
void TitleDraw(void);
void TitleDrawBackground(void);
void TitleDrawPicture(void);
void TitleDrawText(short x, short y, short *text);

extern short gTitleState;
#define TITLE_STATE_WAIT 0
#define TITLE_STATE_SLIDE 1 /* the picture comes in */
#define TITLE_STATE_IDLE 2

extern short gTitleTimer;       /* frames of the state */
extern short gTitleSlideOffset; /* distance left for the picture, 180 to 0 */
extern short gTitleScrollY;     /* background */
extern short gTitleMenuCursor;  /* 0-2 */
extern short gTitleCursorTimer; /* 0-43 */
extern short gTitleUnused;      /* only set to 0 */

/* cursor picture, 8 bytes. Instances: kTitleCursorFrames[6] */
typedef struct {
    short pageX, pageY; /* 0x0 arguments of GetTPage */
    u_char u, pad5;     /* 0x4 */
    u_char v, pad7;     /* 0x6 */
} TitleCursorFrame;

extern TitleCursorFrame kTitleCursorFrames[];
extern u_short kTitleTextStart[];
extern u_short kTitleTextReplay[];
extern u_short kTitleTextPractice[];

/* packets: one array for each frame buffer */
#define TITLE_SPRITE_MAX 128
#define TITLE_DRAW_MODE_MAX 12
extern SPRT **gTitleSprites;
extern DR_MODE **gTitleDrawModes;
extern short gTitleSpriteCount;
extern short gTitleDrawModeCount;
extern TILE gTitleMenuBoxes[]; /* [2] */

#endif /* GAME_TITLE_H */
