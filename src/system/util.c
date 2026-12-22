/* Fixed-point math, the unpacker of the data files, the heap and the random
   number generator. */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/malloc.h"
#include "game/file.h"
#include "game/main.h"
#include "game/stage.h"
#include "game/util.h"

/* Defined here: reached through $gp */
short gRandomState;
HeapBlock *gHeapHead;
char *gHeapEnd;
HeapBlock **gHeapHeadPtr;

/* the same as MathLength2D, needed inline in MathLength3D */
static inline short MathLength2DInline(short x, short y) {
    if (x == 0 && y == 0) {
        return 0;
    }
    if (x < 0) {
        x = -x;
    }
    if (y < 0) {
        y = -y;
    }
    if (x < y) {
        return (kHypotTable[(x << 7) / y] * y) >> 8;
    }
    return (kHypotTable[(y << 7) / x] * x) >> 8;
}

/* Returns the approximate length of the vector (x, y, z). */
short MathLength3D(short x, short y, short z) {
    return MathLength2DInline(MathLength2DInline(x, y), z);
}

/* Returns the angle of the vector (x, y): 0 = up, ANGLE_QUARTER = right,
   ANGLE_HALF = down, always below ANGLE_FULL; 0 for the zero vector. */
short MathAtan2(short x, short y) {
    if (x >= 0) {
        if (y >= 0) {
            if (x >= y) {
                if ((x | y) == 0) {
                    return 0;
                }
                return kAtanTable[(y << 8) / x] + ANGLE_QUARTER;
            }
            return ANGLE_HALF - kAtanTable[(x << 8) / y];
        }
        if (x >= -y) {
            return ANGLE_QUARTER - kAtanTable[(-y << 8) / x];
        }
        return kAtanTable[(x << 8) / -y];
    }
    if (y >= 0) {
        if (-x >= y) {
            return 3 * ANGLE_QUARTER - kAtanTable[(y << 8) / -x];
        }
        return kAtanTable[(-x << 8) / y] + ANGLE_HALF;
    }
    if (-x >= -y) {
        return kAtanTable[(-y << 8) / -x] + 3 * ANGLE_QUARTER;
    }
    return (ANGLE_FULL - kAtanTable[(-x << 8) / -y]) & ANGLE_MASK;
}

/* Returns an irregular wave at the time `phase`: four sines, each one shifts the
   angle of the next. params: [0-3] frequencies (8.8), [4-7] amplitudes; the first
   of each group belongs to the last sine. */
short MathNestedSine(short phase, short *params) {
    short value;

    value = kSinTable[(phase * params[3] >> 8) & ANGLE_MASK] * params[7] / 1024;
    value = kSinTable[((phase * params[2] >> 8) + value) & ANGLE_MASK] * params[6] / 1024;
    value = kSinTable[((phase * params[1] >> 8) + value) & ANGLE_MASK] * params[5] / 1024;
    return kSinTable[((phase * params[0] >> 8) + value) & ANGLE_MASK] * params[4] / 1024;
}

/* size with the block header, rounded up to 4 bytes */
#define HEAP_BLOCK_SIZE(size) (((size) + 11) & ~3)

/* the same as HeapAlloc, needed inline in DataUnpack */
static inline void *HeapAllocInline(int size) {
    HeapBlock *block, *next, *new;
    char *gapEnd;

    size = HEAP_BLOCK_SIZE(size);
    block = gHeapHead;
    for (;;) {
        next = block->next;
        new = (HeapBlock *)((char *)block + block->size);
        gapEnd = (char *)next;
        if (next == NULL) {
            gapEnd = gHeapEnd;
        }
        if (gapEnd - (char *)new >= size) {
            new->next = next;
            new->size = size;
            if (block != new) {
                block->next = new;
            }
            return new + 1;
        }
        block = next;
        if (next == NULL) {
            return NULL;
        }
    }
}

/* Unpacks LZ data to dest, or into a new heap block if dest is NULL, and returns
   the output. Format: size of the output (int), 4 bytes that are not read, then
   groups of a flag byte and 8 items, highest bit first. 0: one byte; 1: copy from
   the last 256 bytes: distance (0x100 - byte), length - 1, or 0 and length - 1 as
   two bytes. */
void *DataUnpack(void *src, void *dest) {
    u8 ring[256];
    u8 *in;
    u8 *out;
    int size;
    int count;
    u8 flags;
    short bit;
    short pos;
    int offset;
    int len;
    int length;

    size = *(int *)src;
    if (dest != NULL) {
        out = dest;
    } else {
        while ((out = HeapAllocInline(size)) == NULL) {
            if (FileCacheEvict() != 0) {
                FatalError();
            }
        }
    }
    in = (u8 *)src + 8;
    flags = pos = 0;
    bit = 8;
    count = 0;
    while (count < size) {
        if (++bit >= 8) {
            flags = *in++;
            bit = 0;
        } else {
            flags <<= 1;
        }
        if (!(flags & 0x80)) {
            u8 value = *in++;

            out[count++] = value;
            ring[pos++] = value;
            pos &= 0xFF;
        } else {
            offset = *in++ - 0x100;
            len = *in++; /* length - 1 */
            if (len == 0) {
                len = *in++;
                len |= *in++ << 8;
            }
            length = len + 1;
            if (size < count + length) {
                FatalError();
            }
            for (; len >= 0; len--) {
                u8 value = ring[(pos + offset) & 0xFF];

                out[count++] = value;
                ring[pos++] = value;
                pos &= 0xFF;
            }
        }
    }
    return out;
}

/* Makes the largest block that malloc can give (found by bisection) the heap of
   the game. It starts with one free block, which always stays in the list. */
void HeapInit(void) {
    u_int low, high, mid;
    HeapBlock *block;
    int *size;

    low = 0;
#ifdef DREAMCAST
    high = 0x150000; /* a little more than the PlayStation has: the rest is for the files of the port */
#else
    high = 0x200000;
#endif
    do {
        mid = ((low + high) >> 1) & ~3;
        block = malloc(mid);
        if (block != NULL) {
            free(block);
            low = mid;
        } else {
            high = mid;
        }
    } while (low < high - 4);
    block = malloc(low);
    if (block == NULL) {
        FatalError();
    }
    gHeapHead = block;
    gHeapEnd = (char *)gHeapHead + low;
    *(int *)gHeapHead = 0; /* next = NULL: gHeapHead is read again after an int store, as in the original */
    size = &gHeapHead->size;
    *size = 0;
    gHeapHeadPtr = &gHeapHead;
}

/* Allocates size bytes in the first gap that is large enough. Returns the block
   or NULL. */
void *HeapAlloc(int size) {
    HeapBlock *block, *next, *new;
    char *gapEnd;

    size = HEAP_BLOCK_SIZE(size);
    block = gHeapHead;
    do {
        next = block->next;
        new = (HeapBlock *)((char *)block + block->size);
        gapEnd = (char *)next;
        if (next == NULL) {
            gapEnd = gHeapEnd;
        }
        if (gapEnd - (char *)new >= size) {
            new->next = next;
            new->size = size;
            if (block != new) {
                block->next = new;
            }
            return new + 1;
        }
        block = next;
    } while (next != NULL);
    return NULL;
}

/* Frees a block of HeapAlloc. Free blocks are taken out of the list, their
   memory is then a gap between two others. Stops the game if ptr is not an
   allocated block. */
void HeapFree(void *ptr) {
    HeapBlock *block, *next;
    HeapBlock *target;

    block = gHeapHead;
    target = (HeapBlock *)ptr - 1;
    for (;;) {
        if (block == target) {
            if (block->size == 0) {
                FatalError();
            }
            block->size = 0;
            break;
        }
        block = block->next;
        if (block == NULL) {
            FatalError();
        }
    }
    block = gHeapHead;
    while ((next = block->next) != NULL) {
        if (next->size == 0) {
            block->next = next->next;
        } else {
            block = next;
        }
    }
}

/* Returns the approximate length of the vector (x, y): the larger part times a
   factor by the ratio of both. */
short MathLength2D(short x, short y) {
    if (x == 0 && y == 0) {
        return 0;
    }
    if (x < 0) {
        x = -x;
    }
    if (y < 0) {
        y = -y;
    }
    if (x < y) {
        return (kHypotTable[(x << 7) / y] * y) >> 8;
    }
    return (kHypotTable[(y << 7) / x] * x) >> 8;
}

/* Frees a buffer of DataUnpack. The same code as HeapFree. */
void DataUnpackFree(void *ptr) {
    HeapBlock *block, *next;
    HeapBlock *target;

    block = gHeapHead;
    target = (HeapBlock *)ptr - 1;
    for (;;) {
        if (block == target) {
            if (block->size == 0) {
                FatalError();
            }
            block->size = 0;
            break;
        }
        block = block->next;
        if (block == NULL) {
            FatalError();
        }
    }
    block = gHeapHead;
    while ((next = block->next) != NULL) {
        if (next->size == 0) {
            block->next = next->next;
        } else {
            block = next;
        }
    }
}

/* Loads and unpacks a file, see DataUnpack for dest. */
void *FileLoadUnpacked(const char *name, void *dest) {
    void *file;
    void *data;

    file = FileLoad(name, NULL);
    data = DataUnpack(file, dest);
    FileRelease(file);
    return data;
}

/* Clears both frame buffers and waits for the next VSync. */
void ScreenClear(void) {
    RECT rect;

    setRECT(&rect, 0, 0, SCREEN_WIDTH, 2 * DISPLAY_HEIGHT);
    ClearImage(&rect, 0, 0, 0);
    VSync(0);
}

/* Starts the random numbers with the stage number: the same sequence in each try
   and in replays. */
void RandomInitFromStage(void) {
    gRandomState = gStageIndex;
}

/* Returns the next random number, 16 bits. */
short RandomNext(void) {
    int x;

    x = (gRandomState - 0x789B) & 0xFFFF;
    x = (x << 9) | (x >> 7);
    x = (x ^ 0xBCDE) & 0xFFFF;
    x = (x << 14) | (x >> 2);
    x = (x + 0x1969) & 0xFFFF;
    x = (x << 15) | (x >> 1);
    gRandomState += x;
    return gRandomState;
}

