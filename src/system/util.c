#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/malloc.h"
#include "game/file.h"
#include "game/main.h"
#include "game/stage.h"
#include "game/util.h"

/* Heap block header: blocks form a singly linked list in address order,
 * size == 0 marks a free (or sentinel) block. Payload follows header. */

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short gRandomState;           /* RNG state */
HeapBlock *gHeapHead;        /* heap head */
char *gHeapEnd;           /* heap end */
HeapBlock **gHeapHeadPtr;

/* Generic game object (actor), 0x34 bytes */

static inline short MathLength2DInline(short a, short b)
{
    if (a == 0 && b == 0) {
        return 0;
    }
    if (a < 0) {
        a = -a;
    }
    if (b < 0) {
        b = -b;
    }
    if (a < b) {
        return (kHypotTable[(a << 7) / b] * b) >> 8;
    }
    return (kHypotTable[(b << 7) / a] * a) >> 8;
}

/* Approximate 3D length */
short MathLength3D(short a, short b, short c)
{
    return MathLength2DInline(MathLength2DInline(a, b), c);
}

/* atan2: returns angle 0..0x3FF */
short MathAtan2(short x, short y)
{
    if (x >= 0) {
        if (y >= 0) {
            if (x >= y) {
                if ((x | y) == 0) {
                    return 0;
                }
                return kAtanTable[(y << 8) / x] + 0x100;
            }
            return 0x200 - kAtanTable[(x << 8) / y];
        }
        if (x >= -y) {
            return 0x100 - kAtanTable[(-y << 8) / x];
        }
        return kAtanTable[(x << 8) / -y];
    }
    if (y >= 0) {
        if (-x >= y) {
            return 0x300 - kAtanTable[(y << 8) / -x];
        }
        return kAtanTable[(-x << 8) / y] + 0x200;
    }
    if (-x >= -y) {
        return kAtanTable[(-y << 8) / -x] + 0x300;
    }
    return (0x400 - kAtanTable[(-x << 8) / -y]) & 0x3FF;
}

short MathNestedSine(short a, short *m)
{
    short v;

    v = kSinTable[(a * m[3] >> 8) & 0x3FF] * m[7] / 1024;
    v = kSinTable[((a * m[2] >> 8) + v) & 0x3FF] * m[6] / 1024;
    v = kSinTable[((a * m[1] >> 8) + v) & 0x3FF] * m[5] / 1024;
    return kSinTable[((a * m[0] >> 8) + v) & 0x3FF] * m[4] / 1024;
}

/* Same allocator as HeapAlloc, inlined */
static inline void *HeapAllocInline(int size)
{
    HeapBlock *b, *next, *nb;
    char *end;

    size = (size + 11) & ~3;
    b = gHeapHead;
    for (;;) {
        next = b->next;
        nb = (HeapBlock *)((char *)b + b->size);
        end = (char *)next;
        if (next == NULL) {
            end = gHeapEnd;
        }
        if (end - (char *)nb >= size) {
            nb->next = next;
            nb->size = size;
            if (b != nb) {
                b->next = nb;
            }
            return nb + 1;
        }
        b = next;
        if (next == NULL) {
            return NULL;
        }
    }
}

/* LZ-style decompressor: 256-byte ring buffer. dest == NULL allocates the
 * output. The run length has its own variable n: the target computes len + 1
 * first and then adds count, while count + len + 1 in one expression adds the
 * 1 last. That it was a named variable is inferred. */
void *DataUnpack(void *file, void *dest)
{
    unsigned char ring[256];
    unsigned char *src;
    unsigned char *p;
    int size;
    int count;
    unsigned char flags;
    short bit;
    short pos;
    int off;
    int len;
    int n;

    size = *(int *)file;
    if (dest != NULL) {
        p = dest;
    } else {
        while ((p = HeapAllocInline(size)) == NULL) {
            if (FileCacheEvict() != 0) {
                FatalError();
            }
        }
    }
    src = (unsigned char *)file + 8;
    flags = pos = 0;
    bit = 8;
    count = 0;
    while (count < size) {
        if (++bit >= 8) {
            flags = *src++;
            bit = 0;
        } else {
            flags <<= 1;
        }
        if (!(flags & 0x80)) {
            unsigned char c = *src++;

            p[count++] = c;
            ring[pos++] = c;
            pos &= 0xFF;
        } else {
            off = *src++ - 0x100;
            len = *src++;           /* run length - 1 */
            if (len == 0) {
                len = *src++;
                len |= *src++ << 8;
            }
            n = len + 1;
            if (size < count + n) {
                FatalError();
            }
            for (; len >= 0; len--) {
                unsigned char c = ring[(pos + off) & 0xFF];

                p[count++] = c;
                ring[pos++] = c;
                pos &= 0xFF;
            }
        }
    }
    return p;
}

void HeapInit(void)
{
    unsigned int lo, hi, mid;
    HeapBlock *p;
    int *q;

    lo = 0;
    hi = 0x200000;
    do {
        mid = ((lo + hi) >> 1) & ~3;
        p = malloc(mid);
        if (p != NULL) {
            free(p);
            lo = mid;
        } else {
            hi = mid;
        }
    } while (lo < hi - 4);
    p = malloc(lo);
    if (p == NULL) {
        FatalError();
    }
    gHeapHead = p;
    gHeapEnd = (char *)gHeapHead + lo;
    *(int *)gHeapHead = 0;
    q = (int *)gHeapHead + 1;
    *q = 0;
    gHeapHeadPtr = &gHeapHead;
}

/* heap alloc */
void *HeapAlloc(int size)
{
    HeapBlock *b, *next, *nb;
    char *end;

    size = (size + 11) & ~3;
    b = gHeapHead;
    do {
        next = b->next;
        nb = (HeapBlock *)((char *)b + b->size);
        end = (char *)next;
        if (next == NULL) {
            end = gHeapEnd;
        }
        if (end - (char *)nb >= size) {
            nb->next = next;
            nb->size = size;
            if (b != nb) {
                b->next = nb;
            }
            return nb + 1;
        }
        b = next;
    } while (next != NULL);
    return NULL;
}

/* heap free + coalesce */
void HeapFree(void *ptr)
{
    HeapBlock *b, *n;
    HeapBlock *target;

    b = gHeapHead;
    target = (HeapBlock *)ptr - 1;
    for (;;) {
        if (b == target) {
            if (b->size == 0) {
                FatalError();
            }
            b->size = 0;
            break;
        }
        b = b->next;
        if (b == NULL) {
            FatalError();
        }
    }
    b = gHeapHead;
    while ((n = b->next) != NULL) {
        if (n->size == 0) {
            b->next = n->next;
        } else {
            b = n;
        }
    }
}

/* Approximate hypot(a, b) */
short MathLength2D(short a, short b)
{
    if (a == 0 && b == 0) {
        return 0;
    }
    if (a < 0) {
        a = -a;
    }
    if (b < 0) {
        b = -b;
    }
    if (a < b) {
        return (kHypotTable[(a << 7) / b] * b) >> 8;
    }
    return (kHypotTable[(b << 7) / a] * a) >> 8;
}

/* identical to HeapFree */
void DataUnpackFree(void *ptr)
{
    HeapBlock *b, *n;
    HeapBlock *target;

    b = gHeapHead;
    target = (HeapBlock *)ptr - 1;
    for (;;) {
        if (b == target) {
            if (b->size == 0) {
                FatalError();
            }
            b->size = 0;
            break;
        }
        b = b->next;
        if (b == NULL) {
            FatalError();
        }
    }
    b = gHeapHead;
    while ((n = b->next) != NULL) {
        if (n->size == 0) {
            b->next = n->next;
        } else {
            b = n;
        }
    }
}

void *FileLoadUnpacked(char *name, void *dest)
{
    void *file;
    void *r;

    file = FileLoad(name, 0);
    r = DataUnpack(file, dest);
    FileRelease(file);
    return r;
}

void ScreenClear(void)
{
    RECT r;

    r.x = 0;
    r.y = 0;
    r.w = 0x140;
    r.h = 0x1E0;
    ClearImage(&r, 0, 0, 0);
    VSync(0);
}

void RandomInitFromStage(void)
{
    gRandomState = gStageIndex;
}

short RandomNext(void)
{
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

