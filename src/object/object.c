#include "common.h"
typedef struct HeapBlk {
    struct HeapBlk *next;
    int size;               /* bytes incl. header, 0 = free */
} HeapBlk;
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

void *SpriteDraw(void *ot, short x, short y, short flags, SprDef *d);
void *SpriteDrawPinched(void *ot, short x, short y, short flags, SprDef *d, short a, short sc);
SPRT *SpriteDrawShaded(void *ot, short x, short y, short shade, SprDef *d);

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
