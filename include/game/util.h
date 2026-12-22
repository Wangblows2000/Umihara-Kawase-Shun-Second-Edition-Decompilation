/* Math, random numbers, heap, unpacking of files. */
#ifndef GAME_UTIL_H
#define GAME_UTIL_H

#include "psyq/types.h"

typedef struct {
    short x, y;
} Vec2s; /* 4 bytes */

typedef struct {
    short x, y, z;
} Vec3s; /* 6 bytes */

/* ---- Math ---- */

/* Angles: 0x400 = full turn, clockwise on the screen. MathAtan2: 0 = up, 0x100 = right */
#define ANGLE_FULL 0x400
#define ANGLE_QUARTER 0x100
#define ANGLE_HALF 0x200
#define ANGLE_MASK (ANGLE_FULL - 1) /* index of kSinTable for any angle */

extern short kSinTable[];   /* [0x400] sine, amplitude 1024 = 1.0; cosine: index + ANGLE_QUARTER */
extern short kHypotTable[]; /* [129] sqrt(1 + (i / 128)^2) * 256 */
extern short kAtanTable[];  /* [257] arc tangent of i / 256, 128 = 45 degrees */

short MathLength3D(short x, short y, short z);
/* declared by the callers:
     short MathLength2D(short x, short y);
         boss_update.c, player.c and rope.c need int or no parameters
     short MathAtan2(short x, short y);
         boss_init.c needs int parameters; boss_update.c, player.c, player_draw.c, player_rope.c and
         rope.c an int result with int or no parameters */
#ifdef DREAMCAST /* the SH-4 code needs the real types in every file */
short MathLength2D(short x, short y);
short MathAtan2(short x, short y);
#endif
short MathNestedSine(short phase, short *params);
void RandomInitFromStage(void);
short RandomNext(void); /* ranking.c casts the result to u_char */
extern short gRandomState;

/* ---- Heap ---- */

/* header of a heap block; the block starts behind it */
typedef struct HeapBlock {
    struct HeapBlock *next; /* 0x0 next block by address */
    int size;               /* 0x4 in bytes with this header, 0 = free */
} HeapBlock; /* 8 bytes */

extern HeapBlock *gHeapHead; /* first block */
extern HeapBlock **gHeapHeadPtr; /* address of gHeapHead, never read */
extern char *gHeapEnd;       /* end of the heap */

void HeapInit(void);
void *HeapAlloc(int size);
void HeapFree(void *ptr);

/* ---- Packed files ---- */

void *DataUnpack(void *src, void *dest);
void DataUnpackFree(void *ptr);
void *FileLoadUnpacked(const char *name, void *dest);

#endif /* GAME_UTIL_H */
