/* Program frame: double buffer, ordering tables, VSync handler, stage loop,
   debug stubs. */
#ifndef GAME_MAIN_H
#define GAME_MAIN_H

#include "psyq/libgpu.h"

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224  /* drawing area ... */
#define SCREEN_TOP 8       /* ... and its first line in the display area */
#define DISPLAY_HEIGHT 240 /* display area; the second frame buffer stands below the first */

/* ---- Ordering tables ---- */

#define OT_LENGTH 0x50
#define OT_HUD 0x4E   /* entry of the HUD */
#define OT_FRONT 0x4F /* last entry, drawn over everything */

typedef struct {
    u_long ot[OT_LENGTH];
} OTBUF; /* 0x140 bytes */

extern OTBUF gOrderingTables[]; /* [2] one for each frame buffer */
extern DRAWENV gDrawEnvs[2];
extern DISPENV gDispEnvs[2];

extern short gDisplayBufferIndex; /* buffer being drawn, 0 or 1; the next swap shows it */
extern short gDrawBufferIndex;    /* ordering table and packet buffers being built, 0 or 1 */
extern short gFlipEnabled;        /* set while waiting for VSync: the handler may swap the buffers and draw */

/* Default environments of both frame buffers; width: 320 or 256 pixels. */
static inline void ScreenSetup(int width) {
    SetDefDispEnv(&gDispEnvs[0], 0, 0, width, DISPLAY_HEIGHT);
    SetDefDispEnv(&gDispEnvs[1], 0, DISPLAY_HEIGHT, width, DISPLAY_HEIGHT);
    SetDefDrawEnv(&gDrawEnvs[0], 0, SCREEN_TOP, width, SCREEN_HEIGHT);
    SetDefDrawEnv(&gDrawEnvs[1], 0, DISPLAY_HEIGHT + SCREEN_TOP, width, SCREEN_HEIGHT);
}

void VSyncHandler(void);
void FrameSwap(void);
short FrameFlipWait(void);
void ScreenClear(void); /* util.c */

/* ---- Stage loop ---- */

/* mode argument of StageLoop; the result is -1 when it is left early, else 0 */
#define STAGE_MODE_NEW_GAME (-1)
#define STAGE_MODE_DEMO 0x0000     /* | demo number: attract mode of the title */
#define STAGE_MODE_PRACTICE 0x1000 /* | stage index */
#define STAGE_MODE_REPLAY 0x2000   /* the replay in gReplayLoadBuffer */
#define STAGE_MODE_LESSON 0x3000   /* | lesson number: short replay shown before a stage */
#define STAGE_MODE_MASK 0xF000
#define STAGE_MODE_NUMBER_MASK 0x00FF
#define DEMO_COUNT 4

int StageLoop(short mode);
void StageDrawFrozenFrame(void);
void StageInitStub(void); /* texture.c, empty */
void GameOverRun(void);

/* state of the loop (stage_loop.c) */
extern short gGameRunning;    /* 0 = paused */
extern short gStageEndTimer;  /* frames until the loop ends after an exit or a death, 0 = not started */
extern short gStageMusic;     /* song of the stages that is loaded, -1 = none */
extern int gLivePadHeld;      /* buttons of the real pad while a replay moves the player */
extern int gLivePadPressed;
extern short gPlayTimeMinutes; /* total time, at most 99 minutes */
extern short gPlayTimeSeconds[2]; /* [1]: another variable, the CLUT of the staff roll */
extern short gPlayTimeFrames;
extern short gFrameCpuTime;   /* scan lines used by the frame, never read */
extern short gFrameTotalTime;
extern char *gStaffRollImage; /* TIM with 4 bits per pixel, 192 wide; 0 = not loaded */
extern RECT gStaffRollRect;   /* window in VRAM */
extern u_short kTextTimeUp[]; /* HudSetMessage: "TIME UP"; "GAME OVER" follows it, not used */
extern u_short kTextPause[];  /* "PAUSE" */

extern const char sStaffRollFileName[]; /* "\\U3STAFF.BIN;1" */
extern const char sGameOverFileName[];  /* "\\U3GMOV.BIN;1" */
extern short kGameOverImagePos[][2]; /* [3] VRAM positions of the three game over pictures */

/* ---- Errors and empty debug functions ---- */

void FatalError(void);
void DebugPrintf(const char *format, ...);
void DebugStubStageStart(void);
void DebugFrameStub(short unused);
void DebugEmptyStub1(void);
void DebugEmptyStub2(void);
void DebugEmptyStub3(void);
void DebugEmptyStub4(void);

#endif /* GAME_MAIN_H */
