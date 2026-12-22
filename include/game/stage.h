/* Stages ("fields"): stage table and state of the running stage. */
#ifndef GAME_STAGE_H
#define GAME_STAGE_H

#include "psyq/types.h"

#define STAGE_COUNT 64
#define STAGE_ENEMY_TYPE_COUNT 3 /* StageDef.enemyTypes */

/* Stage definition, 0x28 bytes. Instance: gStageDefs[STAGE_COUNT] */
typedef struct {
    short fieldNumber;     /* 0x00 number shown to the player */
    u_char area;           /* 0x02 0-3: background files, panel picture, icon */
    u_char music;          /* 0x03 song 0-3 */
    short water;           /* 0x04 WATER_* */
#define WATER_HEIGHT_MASK 0x7FFF /* surface, pixels above the lower map edge; 0 = no water */
#define WATER_WAVES_FLAG 0x8000  /* rolling waves (gWaterMode 1) */
    u_char timeMinutes;    /* 0x06 time limit */
    u_char timeSeconds;    /* 0x07 */
    signed char exits[3];  /* 0x08 stage behind each exit or STAGE_EXIT_*; practice tree: 0 down, 1 left, 2 right */
#define STAGE_EXIT_NONE (-1)
#define STAGE_EXIT_ENDING (-2) /* staff roll */
    u_char enemyTypes[STAGE_ENEMY_TYPE_COUNT];   /* 0x0B object types that appear again and again, 0 = none */
    u_char spawnLimits[STAGE_ENEMY_TYPE_COUNT]; /* 0x0E a new one appears while random + gEnemyLoad is below */
    u_char spawnWeights[STAGE_ENEMY_TYPE_COUNT]; /* 0x11 part of gEnemyLoad of one living enemy */
    /* saved in the system file: */
    u_char bestMinutes;    /* 0x14 record: most time left at the exit */
    u_char bestSeconds;    /* 0x15 */
    u_char bestFrames;     /* 0x16 1/60 s */
    u_char clearedExits;   /* 0x17 bit k: exit k was used */
    int reserved18;        /* 0x18 cleared, saved and loaded, otherwise unused */
    int reserved1C;        /* 0x1C the same */
    /* end of the saved part */
    short exitPictures[3]; /* 0x20 of each exit: 0 = none, else 1 + number of the picture of ExitPictureShow */
    short lessonReplay;    /* 0x26 lesson replay shown before the stage (index in kLessonReplays), 0 = none */
#define STAGE_LESSON_FIRST_TRY 0x8000 /* not when the stage is played again */
} StageDef;

extern StageDef gStageDefs[]; /* [STAGE_COUNT] */

extern short gStageIndex; /* current stage, index of gStageDefs */

/* state of the stage loop */
extern short gStageFlags;
#define STAGE_FLAG_FROZEN 0x0001  /* start scroll or pause: the arm of the player does not follow the line */
#define STAGE_FLAG_QUIT 0x0080    /* left through the pause menu */
#define STAGE_FLAG_LESSON 0x0100  /* lesson replay: no HUD, score, background, water; START, confirm, cancel end it */
#define STAGE_FLAG_ENDING 0x0200  /* exit to the ending taken: no pause */
#define STAGE_FLAG_CLOCK_STOPPED 0x0400
#define STAGE_FLAG_PRACTICE 0x0800
#define STAGE_FLAG_REPLAY 0x1000  /* replay from the memory card or the replay ring */
#define STAGE_FLAG_DEMO 0x2000    /* demo from the title */
#define STAGE_FLAG_CLEARED 0x4000 /* the player went through an exit */
#define STAGE_FLAG_RUNNING 0x8000 /* cleared at the end of the door or death sequence */
#define STAGE_FLAG_PLAYBACK_MASK 0x3100 /* the input comes from a replay */
#define STAGE_FLAG_MODE_MASK 0x3900     /* any mode other than the normal game */

/* state kept when a stage is played again; bit 0 is stored in a replay */
extern short gStageRunFlags;
#define STAGE_RUN_LIFE_TAKEN 0x0001 /* the backpack of the stage was taken */
#define STAGE_RUN_RETRY 0x0002      /* not the first try */
#define STAGE_RUN_COMPLETED 0x8000  /* the ending was reached */

extern short gStageFrameCount; /* frames since the start, stands still in pause */
extern short gTimeLeftMinutes;
extern short gTimeLeftSeconds;
extern short gTimeLeftFrames;  /* 0-59 */
extern short gTimerBlinkCount; /* 59-0, blinks the separators of the time */

#endif /* GAME_STAGE_H */
