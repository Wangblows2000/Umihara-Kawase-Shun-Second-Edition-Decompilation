#include "common.h"

/* Heap block header: blocks form a singly linked list in address order,
 * size == 0 marks a free (or sentinel) block. Payload follows header. */
typedef struct HeapBlk {
    struct HeapBlk *next;
    int size;               /* bytes incl. header, 0 = free */
} HeapBlk;

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short gRandomState;           /* RNG state */
HeapBlk *gHeapHead;        /* heap head */
char *gHeapEnd;           /* heap end */
HeapBlk **gHeapHeadPtr;

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_MODE;

typedef struct {
    short x, y, w, h;
    unsigned short u, v;
    short tpage;
    unsigned short clut;
} SprDef;

short gSpritePacketPos;
short gDrawBufferIndex;
extern short gSpritePackets[][0x200];
struct Actor;

typedef struct {
    short unk0;
    short unk2;             /* sprite set index */
    int pad4;
    void (*unk8)(struct Actor *);
    char padC[8];
    int (*unk14)(struct Actor *);
    void (*unk18)(struct Actor *);
    void (*unk1C)(struct Actor *, void *);
    void (*unk20)(struct Actor *, void *);
    void (*unk24)(struct Actor *, void *);
    short unk28;
    char pad2A[0xE];
    short unk38;            /* draw mode */
    short unk3A;
} ActorDef;

/* Generic game object (actor), 0x34 bytes */
typedef struct Actor {
    short flags;            /* 0x00: bit0 = facing left, bit15 = active */
    short pad02;
    int x;                  /* 0x04: 24.8 fixed */
    int y;                  /* 0x08: 24.8 fixed */
    int vx;                 /* 0x0C */
    int vy;                 /* 0x10 */
    short unk14;            /* 0x14: half width */
    short unk16;            /* 0x16: half height */
    short unk18;
    short unk1A;
    short unk1C;            /* 0x1C: timer */
    short unk1E;
    short unk20;
    short unk22;            /* 0x22: type id */
    short unk24;
    short unk26;
    ActorDef *unk28;        /* 0x28 */
    unsigned short unk2C;   /* 0x2C: state */
    short unk2E;
    unsigned short unk30;
    short unk32;
} Actor;

extern SprDef gSpriteDefs[];
extern short gCameraCenterX[];
extern short gCameraCenterY[];
extern unsigned short gPlayerCatchProgress[];

void ObjectDrawStunStars(Actor *o, short a, short b);
void *SpriteDraw(void *ot, short x, short y, short flags, SprDef *d);
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SprDef *d, short a, short sc);

SprDef *gStunStarSprites;
extern short gStageFrameCount;
extern Actor gObjects[];

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} POLY_FT4;

short FileCacheEvict(void);

extern short kAtanTable[];  /* atan table */

extern short gStageIndex;
extern short kHypotTable[];  /* hypot ratio table, 129 entries */
extern short kSinTable[];  /* sine table, 1024 entries */

void *FileLoad(char *name, void *dest);
void FileRelease(void *p);
void *DataUnpack(void *file, void *dest);
void *malloc(unsigned int size);
void free(void *p);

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
    HeapBlk *b, *next, *nb;
    char *end;

    size = (size + 11) & ~3;
    b = gHeapHead;
    for (;;) {
        next = b->next;
        nb = (HeapBlk *)((char *)b + b->size);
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
    HeapBlk *p;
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
    HeapBlk *b, *next, *nb;
    char *end;

    size = (size + 11) & ~3;
    b = gHeapHead;
    do {
        next = b->next;
        nb = (HeapBlk *)((char *)b + b->size);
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
    HeapBlk *b, *n;
    HeapBlk *target;

    b = gHeapHead;
    target = (HeapBlk *)ptr - 1;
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
    HeapBlk *b, *n;
    HeapBlk *target;

    b = gHeapHead;
    target = (HeapBlk *)ptr - 1;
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

typedef struct {
    char pad0[0xB];
    unsigned char unkB[6];
    unsigned char unk11[3];
    char pad14[0x14];
} StageDef; /* 0x28 */

extern StageDef gStageDefs[];
extern ActorDef gObjectDefs[];
int gEnemyFileName;             /* file name "TEKI_?" */
char gEnemyFileIndex;
short gEnemyLoad;
void ObjectDefMarkNeeded(short i);
void EnemySpawnReset(void);
void DrawSync(int);
short SpriteSetLoad(void *p);

static inline short ObjectLoadSpriteSet(short *tbl, short idx)
{
    void *h;

    if (idx != 0 && tbl[idx] == -1) {
        gEnemyFileIndex = idx;
        h = FileLoad((char *)&gEnemyFileName, 0);
        tbl[idx] = SpriteSetLoad(h);
        FileRelease(h);
    }
    EnemySpawnReset();
    return tbl[idx];
}

static inline void ObjectAddPopulation(Actor *o)
{
    short j;

    for (j = 0; j < 3; j++) {
        if (o->unk22 == gStageDefs[gStageIndex].unkB[j]) {
            gEnemyLoad += gStageDefs[gStageIndex].unk11[j];
            return;
        }
    }
}

void ObjectLoadGraphics(void)
{
    short tbl[0x100];
    short i, j, k;

    ObjectDefMarkNeeded(1);
    ObjectDefMarkNeeded(6);
    ObjectDefMarkNeeded(4);
    for (i = 0; i < 0x30; i++) {
        if ((gObjectDefs[i].unk0 & 0x8000) && gObjectDefs[i].unk3A != 0) {
            ObjectDefMarkNeeded(gObjectDefs[i].unk3A + 2);
        }
    }
    for (i = 0; i < 3; i++) {
        if ((j = gStageDefs[gStageIndex].unkB[i]) != 0) {
            ObjectDefMarkNeeded(j);
        }
    }
    for (i = 0; i < 0x100; i++) {
        tbl[i] = -1;
    }
    for (i = 0x2F; i >= 0; i--) {
        if ((gObjectDefs[i].unk0 & 0x8000) && (k = gObjectDefs[i].unk28) >= 0) {
            gObjectDefs[i].unk2 = ObjectLoadSpriteSet(tbl, k);
        }
    }
    DrawSync(0);
    gStunStarSprites = &gSpriteDefs[gObjectDefs[1].unk2];
    gEnemyLoad = 0;
    for (i = 0; i < 0x10; i++) {
        if (gObjects[i].flags & 0x8000) {
            ObjectAddPopulation(&gObjects[i]);
        }
    }
}

/* 36 insns differ: regalloc only (d / sx / sy / w swap callee-saved regs). */
void *SpriteDraw(void *ot, short x, short y, short flags, SprDef *d)
{
    POLY_FT4 *p;
    short sx, sy, w, h;
    short idx;

    w = d->w;
    h = d->h;
    sy = d->y + y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    if (flags & 1) {
        sx = x + d->x;
        if (sx + w < 0 || sx >= 0x140) {
            return 0;
        }
    } else {
        sx = x - d->x;
        if (sx < 0 || sx - w >= 0x140) {
            return 0;
        }
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    if (flags & 1) {
        p->x0 = sx;
        p->y0 = sy;
        p->x1 = sx + w - 1;
        p->y1 = sy;
        p->x2 = sx;
        p->y2 = sy + h - 1;
        p->x3 = sx + w - 1;
        p->y3 = sy + h - 1;
        p->u0 = d->u;
        p->v0 = d->v;
        p->u1 = d->u + w - 1;
        p->v1 = d->v;
        p->u2 = d->u;
        p->v2 = d->v + h - 1;
        p->u3 = d->u + w - 1;
        p->v3 = d->v + h - 1;
    } else {
        p->x0 = sx;
        p->y0 = sy;
        p->x1 = sx - w + 1;
        p->y1 = sy;
        p->x2 = sx;
        p->y2 = sy + h - 1;
        p->x3 = sx - w + 1;
        p->y3 = sy + h - 1;
        p->u0 = d->u;
        p->v0 = d->v;
        p->u1 = d->u + w - 1;
        p->v1 = d->v;
        p->u2 = d->u;
        p->v2 = d->v + h - 1;
        p->u3 = d->u + w - 1;
        p->v3 = d->v + h - 1;
    }
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Rotated (by 90 degree steps) sprite */
void *SpriteDrawQuarterTurn(void *ot, short x, short y, short flags, SprDef *d, short rot)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x20) >= 0x120) {
        return 0;
    }
    if ((unsigned short)(x + 0x20) >= 0x180) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x;
    y0 = d->y;
    ax = cx = x0;
    x1 = x0 + w - 1;
    bx = dx = x1;
    y1 = y0 + h - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    switch (rot) {
    case 0:
        p->x0 = x + ax;
        p->y0 = y + y0;
        p->x1 = x + bx;
        p->y1 = y + y0;
        p->x2 = x + cx;
        p->y2 = y + y1;
        p->x3 = x + dx;
        p->y3 = y + y1;
        break;
    case 1:
        p->x0 = x - y0;
        p->y0 = y + ax;
        p->x1 = x - y0;
        p->y1 = y + bx;
        p->x2 = x - y1;
        p->y2 = y + cx;
        p->x3 = x - y1;
        p->y3 = y + dx;
        break;
    case 2:
        p->x0 = x - ax;
        p->y0 = y - y0;
        p->x1 = x - bx;
        p->y1 = y - y0;
        p->x2 = x - cx;
        p->y2 = y - y1;
        p->x3 = x - dx;
        p->y3 = y - y1;
        break;
    case 3:
        p->x0 = x + y0;
        p->y0 = y - ax;
        p->x1 = x + y0;
        p->y1 = y - bx;
        p->x2 = x + y1;
        p->y2 = y - cx;
        p->x3 = x + y1;
        p->y3 = y - dx;
        break;
    }
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Sprite rotated by an arbitrary angle (0..0x3FF) */
void *SpriteDrawRotated(void *ot, short x, short y, short flags, SprDef *d, short ang)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;
    short c, s;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x40) >= 0x160) {
        return 0;
    }
    if ((unsigned short)(x + 0x40) >= 0x1C0) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x;
    y0 = d->y;
    ax = cx = x0;
    x1 = x0 + w - 1;
    bx = dx = x1;
    y1 = y0 + h - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    c = kSinTable[(ang + 0x100) & 0x3FF];
    s = kSinTable[ang & 0x3FF];
    p->x0 = x + (c * ax - s * y0) / 1024;
    p->y0 = y + (c * y0 + s * ax) / 1024;
    p->x1 = x + (c * bx - s * y0) / 1024;
    p->y1 = y + (c * y0 + s * bx) / 1024;
    p->x2 = x + (c * cx - s * y1) / 1024;
    p->y2 = y + (c * y1 + s * cx) / 1024;
    p->x3 = x + (c * dx - s * y1) / 1024;
    p->y3 = y + (c * y1 + s * dx) / 1024;
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Sprite rotated by an arbitrary angle and scaled (sc/4096) */
void *SpriteDrawRotatedScaled(void *ot, short x, short y, short flags, SprDef *d, short ang, short sc)
{
    POLY_FT4 *p;
    short w, h;
    short idx;
    short x0, y0, x1, y1;
    short ax, bx, cx, dx;
    short c, s;

    h = d->h;
    w = d->w;
    if ((unsigned short)(y + 0x40) >= 0x160) {
        return 0;
    }
    if ((unsigned short)(x + 0x40) >= 0x1C0) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->u0 = d->u;
    p->v0 = d->v;
    p->u1 = d->u + w - 1;
    p->v1 = d->v;
    p->u2 = d->u;
    p->v2 = d->v + h - 1;
    p->u3 = d->u + w - 1;
    p->v3 = d->v + h - 1;
    x0 = d->x * sc / 4096;
    ax = cx = x0;
    x1 = x0 + w * sc / 4096 - 1;
    bx = dx = x1;
    y0 = d->y * sc / 4096;
    y1 = y0 + h * sc / 4096 - 1;
    if (!(flags & 1)) {
        ax = cx = -x0;
        bx = dx = -x1;
    }
    c = kSinTable[(ang + 0x100) & 0x3FF];
    s = kSinTable[ang & 0x3FF];
    p->x0 = x + (c * ax - s * y0) / 1024;
    p->y0 = y + (c * y0 + s * ax) / 1024;
    p->x1 = x + (c * bx - s * y0) / 1024;
    p->y1 = y + (c * y0 + s * bx) / 1024;
    p->x2 = x + (c * cx - s * y1) / 1024;
    p->y2 = y + (c * y1 + s * cx) / 1024;
    p->x3 = x + (c * dx - s * y1) / 1024;
    p->y3 = y + (c * y1 + s * dx) / 1024;
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

/* Trapezoid-distorted, scaled sprite: top edge scaled by (a+8)/16, bottom by 2a/16,
 * both by sc/4096. d is the stack parameter itself (its memory equivalence doubles
 * its live length, which places it after x0 in global alloc), and the x offsets and
 * the vertex x share one variable. u1 is adjusted in both arms; the copies are
 * cross-jumped into the join block. */
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SprDef *d, short a, short sc)
{
    POLY_FT4 *p;
    short sx, sy, w, h;
    short ta, ba;
    short x0, x1, x2, x3;
    short v2, u0, v0, u1;
    short y0, y1, y2, y3;
    short idx;

    w = d->w;
    h = d->h;
    sy = y + d->y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    if (flags & 1) {
        sx = x + d->x;
        if (sx + w < 0 || sx >= 0x140) {
            return 0;
        }
    } else {
        sx = x - d->x;
        if (sx < 0 || sx - w >= 0x140) {
            return 0;
        }
    }
    ta = a + 8;
    if (ta > 16) {
        ta = 16;
    }
    ba = a * 2;
    if (ba > 16) {
        ba = 16;
    }
    x0 = d->x * ta / 16 * sc / 4096;
    x1 = (d->x + d->w) * ta / 16 * sc / 4096;
    y0 = y1 = y + d->y * ta / 16 * sc / 4096;
    x2 = d->x * ba / 16 * sc / 4096;
    x3 = (d->x + d->w) * ba / 16 * sc / 4096;
    y2 = y3 = y + (d->y + d->h) * ta / 16 * sc / 4096;
    v0 = d->v;
    v2 = v0 + h;
    u0 = d->u;
    u1 = u0 + w;
    if (flags & 1) {
        x0 = x + x0;
        x1 = x + x1;
        x2 = x + x2;
        x3 = x + x3;
        u1 -= 1;
    } else {
        x0 = x - x0;
        x1 = x - x1;
        x2 = x - x2;
        x3 = x - x3;
        u1 -= 1;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x14) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x14;
    p = (POLY_FT4 *)&gSpritePackets[gDrawBufferIndex][idx];
    SetPolyFT4(p);
    SetShadeTex(p, 1);
    SetSemiTrans(p, 0);
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    p->x2 = x2;
    p->y2 = y2;
    p->x3 = x3;
    p->y3 = y3;
    p->u0 = u0;
    p->v0 = v0;
    p->u1 = u1;
    p->v1 = v0;
    p->u2 = u0;
    p->v2 = v2;
    p->u3 = u1;
    p->v3 = v2;
    p->tpage = d->tpage;
    p->clut = d->clut;
    AddPrim(ot, p);
    return p;
}

SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SprDef *d)
{
    SPRT *s;
    DR_MODE *m;
    short sx, sy, w, h;
    short idx;

    w = d->w;
    h = d->h;
    sy = d->y + y;
    if (sy + d->h < 0 || sy >= 0xE0) {
        return 0;
    }
    sx = x + d->x;
    if (sx + w < 0 || sx >= 0x140) {
        return 0;
    }
    idx = gSpritePacketPos;
    if ((unsigned)(idx + 0x16) > 0x200) {
        return 0;
    }
    gSpritePacketPos = idx + 0x10;
    s = (SPRT *)&gSpritePackets[gDrawBufferIndex][idx];
    m = (DR_MODE *)&gSpritePackets[gDrawBufferIndex][(short)(idx + 10)];
    SetSprt(s);
    if (shade == 0x80) {
        SetShadeTex(s, 1);
    } else {
        SetShadeTex(s, 0);
        s->r0 = shade;
        s->g0 = shade;
        s->b0 = shade;
    }
    SetSemiTrans(s, 0);
    s->x0 = sx;
    s->y0 = sy;
    s->w = w;
    s->h = h;
    s->u0 = d->u;
    s->v0 = d->v;
    s->clut = d->clut;
    SetDrawMode(m, 0, 0, d->tpage, 0);
    AddPrim(ot, s);
    AddPrim(ot, m);
    return s;
}

/* The clamped amplitude is its own variable r: assigning b itself keeps the
 * incoming SI param pseudo live across b's HI copy (global conflict, b in a3).
 * Both arms clamp, as in the target. */
void ObjectDrawStunStars(Actor *o, short a, short b)
{
    short ang, j, i;
    short dx, z, sx, sy;
    short r;

    if (a < 0) {
        if (b < 0) {
            r = -(b << 1);
            if (r >= 0x18) {
                r = 0x18;
            }
        } else {
            r = b;
            if (r >= 0x18) {
                r = 0x18;
            }
        }
        ang = (gStageFrameCount << 3) + ((o - gObjects) << 5);
        j = (short)(gStageFrameCount >> 1) % 6;
        for (i = 0; i < 3; i++) {
            dx = kSinTable[ang & 0x3FF] * r / 1024;
            z = kSinTable[(ang - 0x100) & 0x3FF] * r / 8192;
            sx = ((o->x >> 8) + dx - gCameraCenterX[0]) * (z + 60) / 64 + 0xA0;
            sy = ((o->y >> 8) + a - gCameraCenterY[0]) * (z + 60) / 64 + 0x70;
            SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[33 + z], sx, sy, (z << 4) + 0x80, &gStunStarSprites[j]);
            j += 3;
            while (j >= 6) {
                j -= 6;
            }
            ang += 0x155;
        }
    }
}

void ObjectDraw(Actor *o, short pri)
{
    SprDef *p;
    short x, y;
    int cy;

    p = &gSpriteDefs[o->unk28->unk2];
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            ObjectDrawStunStars(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, o->flags, p);
            } else {
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, o->flags, p, (short)gPlayerCatchProgress[0] >> 5, 0x1000);
            }
        }
    } else {
        SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, o->flags, &p[(o->unk1C >> 8) + 1]);
    }
}

/* gPlayerCatchProgress is an array (not small data), so its address is split and the
 * `lui` gets its own register; s computed before the call gives the high
 * part a low LUID, so sched1 places it early. */
void ObjectDrawUnmirrored(Actor *o, short pri)
{
    SprDef *p;
    short x, y;
    int cy;

    p = &gSpriteDefs[o->unk28->unk2];
    x = ((o->x >> 8) - gCameraCenterX[0]) * 60 / 64 + 0xA0;
    y = ((o->y >> 8) - (cy = gCameraCenterY[0] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            ObjectDrawStunStars(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, 0x80, p);
            } else {
                short s = (short)gPlayerCatchProgress[0] >> 5;
                SpriteDrawPinched(&gOrderingTables[gDrawBufferIndex].ot[33], x, y, 0, p, s, 0x1000);
            }
        }
    } else {
        SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[pri], x, y, 0x80, &p[(o->unk1C >> 8) + 1]);
    }
}

typedef struct {
    char pad0[0x14];
    unsigned short unk14;
    unsigned short unk16;
    unsigned short unk18;
    char pad1A[0x1E];
    unsigned short unk38;
    unsigned short unk3A;
    char pad3C[0x30];
    unsigned short unk6C;
    char pad6E[0xE];
    short unk7C;
    short unk7E;
    short unk80;
    short unk82;
    short unk84;
    char pad86[0x1E];
    short unkA4;
} Player;

extern Player gPlayer;
short gMapPixelHeight;
void PerchUpdatePlayerPoints(void);
void ObjectSplashByDef(Actor *o, int y);
void EnemyLoadRemove(Actor *o);
void SoundPlaySe(short id);

/* Remove an actor that died or fell below the screen; lets go of the
 * player's hook when it is attached to this actor. */
static inline void ObjectRemoveInline(Actor *o)
{
    Player *p = &gPlayer;

    if ((p->unk7C & 0xF000) == 0x1000 && o == &gObjects[p->unk7C]) {
        p->unk6C &= 0x9FFF;
    }
    if (o->unk24 != 0) {
        SoundPlaySe(0xD);
    }
    o->flags = 0;
    EnemyLoadRemove(o);
}

/* Actor update loop. ObjectRemoveInline is inlined twice and the copies are
 * cross-jumped; the extra gPlayer reference orders i/&gPlayer in s3/s2.
 * The player contact test is a one-trip do/while (0) with break as the early
 * exit. The target supports a loop there: t gets t0 ahead of the unk20 temp
 * (t1), and the delay slot of the 0x2000 test is filled from the callback
 * path, not from its branch target; with plain ifs and continue, or an inline
 * function, 11 or more insns differ. The extent of the block is inferred. */
void ObjectUpdateAll(void)
{
    short i;
    Actor *o;
    Player *pl;
    int y;
    short t;
    short w, h;

    PerchUpdatePlayerPoints();
    for (i = 0; i < 0x10; i++) {
        if (!(gObjects[i].flags & 0x8000)) {
            continue;
        }
        o = &gObjects[i];
        y = o->y;
        if (o->unk24 != 0) {
            if (o->unk24 >= 0) {
                if (--o->unk24 == 0) {
                    SoundPlaySe(0xD);
                }
                o->unk28->unk18(o);
            } else if (o->unk24 == -0x20) {
                o->unk28->unk24(o, &gPlayer);
                goto moved;
            } else {
                if (o->unk24 >= -0xF) {
                    if (--o->unk24 == -0x10 && !(o->flags & 0x4000) && (unsigned short)o->unk28->unk38 >= 2) {
                        SoundPlaySe(0xC);
                    }
                }
                pl = &gPlayer;
                if (pl->unk82 != 0) {
                    if (pl->unk82 >= 0) {
                        pl->unk82--;
                    } else {
                        pl->unk82++;
                    }
                }
                if (pl->unk84 != 0) {
                    if (pl->unk84 >= 0) {
                        pl->unk84--;
                    } else {
                        pl->unk84++;
                    }
                }
                pl->unk7E = 0x800;
                o->unk28->unk1C(o, pl);
            }
        } else if (!(o->flags & 0x80)) {
            o->unk28->unk8(o);
        }
        ObjectSplashByDef(o, y);
    moved:
        if (!(o->flags & 0x8000)) {
            ObjectRemoveInline(o);
            return;
        }
        o->unk1E = (o->x >> 8) - (o->flags & 1);
        o->unk20 = o->y >> 8;
        if (o->unk20 >= gMapPixelHeight + 0xE0) {
            ObjectRemoveInline(o);
            return;
        }
        do {
            t = o->unk24;
            if (t > 0) {
                break;
            }
            pl = &gPlayer;
            if (t < 0 && (pl->unkA4 != 1 || pl->unk80 != 0)) {
                break;
            }
            w = o->unk14 + pl->unk14;
            h = o->unk16 + pl->unk16;
            if ((unsigned short)(w + (o->unk1E - pl->unk38)) > w * 2) {
                break;
            }
            if ((unsigned short)(h + (o->unk20 + o->unk18 - (pl->unk3A + pl->unk18))) > h * 2) {
                break;
            }
            /* touching the player: run the callback, or knock out a stunned actor */
            if (t == 0 || (o->flags & 0x4000)) {
                if (!(o->flags & 0x2000)) {
                    o->unk28->unk20(o, pl);
                }
            } else {
                pl->unk80 = 0x200;
                o->unk24 = -0x20;
                o->flags |= 0x1000;
                pl->unk6C &= 0x7FFF;
                SoundPlaySe(0x10);
            }
        } while (0);
    }
}
