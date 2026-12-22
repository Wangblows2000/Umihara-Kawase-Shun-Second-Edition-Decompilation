#include "common.h"

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ int unk4[6];
} ObjHead; /* 0x1C */

typedef struct {
    /* 0x00 */ short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ short unk4;
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8;
    /* 0x0A */ short unkA;
    /* 0x0C */ short unkC;
    /* 0x0E */ short unkE;
} Osc;

unsigned char *gMapShapes;
unsigned char *gMapAttrs;
short gDrawBufferIndex;
short gMapWidth;
short gMapHeight;
short gGimmickPrimUsed;
short gWaterPhase;
int *gTrapFile;

typedef struct {
    /* 0x00 */ short unk0[3];
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8[3];
    /* 0x0E */ short unkE[8];
    /* 0x1E */ u16 unk1E[8];
    /* 0x2E */ u16 unk2E[8];
    /* 0x3E */ u16 unk3E[8];
    /* 0x4E */ u16 unk4E[8];
} Obj8;

extern short gCameraX; /* camera x? */
extern short gCameraY; /* camera y? */

void LiftDrawClipped(short, short, short, short, int, short);
int CollideMove16x32();
short SpriteSetLoad();

typedef struct {
    /* 0x00 */ short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ short unk4;
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8;
    /* 0x0A */ short unkA;
    /* 0x0C */ short unkC;
    /* 0x0E */ short h[8];
    /* 0x1E */ u16 x[8];
    /* 0x2E */ u16 ty[8];
    /* 0x3E */ short step[8];
    /* 0x4E */ short y[8];
} Obj3B4;

extern ObjHead gPlayer;
extern short gTileAttrMoveY[];
void LoadLiftApplyLoad(Obj3B4 *, short, short);
void LoadLiftMoveTiles(Obj3B4 *, short, short, short, short, short);
void TallLoadLiftMoveTiles(Obj3B4 *, short, short, short, short, short);

static inline int PlayerIsCrushedByMap(ObjHead *o)
{
    ObjHead tmp;

    if (o->flags & 0x2000) {
        return 0;
    }
    tmp = *o;
    return CollideMove16x32(&tmp) & 1;
}


typedef struct {
    /* 0x00 */ Osc o;
    /* 0x10 */ short unk10;
    /* 0x12 */ short unk12[8];
    /* 0x22 */ short unk22[8];
    /* 0x32 */ short unk32[8];
} ObjA04;

extern short gTileAttrMoveY[];

static inline short PistonStepInline(Osc *p)
{
    short d = 0;
    short old;
    short step;

    p->unk4 += p->unk2;
    if (p->unk4 & 0xFF00) {
        step = p->unk4 >> 8;
        old = p->unk6;
        p->unk4 &= 0xFF;
        if (p->unkA) {
            p->unkA--;
        } else {
            p->unk6 += step;
            if (p->unk6 < 0) {
                p->unk6 = 0;
                p->unk2 = -p->unk2;
                p->unkA = p->unkC;
            }
            if (p->unk6 >= p->unk8) {
                p->unk6 = p->unk8 - 1;
                p->unk2 = -p->unk2;
                p->unkA = p->unkE;
            }
            d = p->unk6 - old;
        }
    }
    return d;
}

typedef struct {
    /* 0x00 */ short unk0[3];
    /* 0x06 */ short unk6;
    /* 0x08 */ short unk8;
    /* 0x0A */ short unkA[3];
    /* 0x10 */ short unk10;
    /* 0x12 */ short unk12[8];
    /* 0x22 */ u16 unk22[8];
    /* 0x32 */ u16 unk32[8];
} ObjE38;

extern short gStageFrameCount;
extern short gCameraCenterY;
extern short gCameraYByDepth[]; /* camera y per zoom level */
void PistonDrawBody(short, short, short, short, short, short);
void PistonDrawCap(short, short, int, short, short);

typedef struct {
    /* 0x00 */ short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ short w[8];
    /* 0x14 */ short x[8];
    /* 0x24 */ short y[8];
    /* 0x34 */ u16 flags[8];
    /* 0x44 */ short spd[8];
    /* 0x54 */ short acc[8];
    /* 0x64 */ u16 step[8];
    /* 0x74 */ u16 thr[8];
    /* 0x84 */ short mod[8];
    /* 0x94 */ short pos[8];
} Obj1C0;

u8 *kPegUpperTiles[2];
u8 *kPegLowerTiles[2];

static inline short PegGetHeightInline(short a, short b)
{
    short r = a;

    if (a < b) {
        if (a >= 16) {
            r = 16;
        }
        return r;
    }
    r = 16 - (a - b);
    if (r < 0) {
        r = 0;
    }
    return r;
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short x1, y1;
    u8 u1, v1;
    u16 tpage;
    short x2, y2;
    u8 u2, v2;
    u16 pad1;
} POLY_FT3;

extern short gCameraXByDepth[];
extern short gCameraYByDepth[];
typedef struct {
    short x, y, w, h;
    u16 u, v;
    u16 tpage, clut;
} SprDef3;

extern SprDef3 gSpriteDefs[];
extern short kSinTable[];
extern short gCameraCenterX;
extern OTBUF gOtGimmickCaps[];
int *gGimmickPrims;

void SetPolyFT3();
void SetShadeTex();
void SetSemiTrans();
void AddPrim();
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short x1, y1;
    u8 u1, v1;
    u16 tpage;
    short x2, y2;
    u8 u2, v2;
    u16 pad1;
    short x3, y3;
    u8 u3, v3;
    u16 pad2;
} POLY_FT4;

typedef struct {
    short x, y, w, h;
    u8 u, pad9, v, padB;
    u16 tpage, clut;
} SprDef4;

void SetPolyFT4();

static inline short LightDotInline(short a, short b)
{
    short r = -(a * 373 + b * 592) / 1024;

    if (r < 0) {
        r = 0;
    }
    return r;
}
extern short kPegAngles[];
void PegDrawCap(short x, short y, short a, short idx, u16 col);
void PegDrawBody(short x, short y, short h, short a, short idx, short flip);

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0;
    u16 clut;
    short x1, y1;
    u8 u1, v1;
    u16 tpage;
    short x2, y2;
    u8 u2, v2;
    u16 pad1;
    short x3, y3;
    u8 u3, v3;
    u16 pad2;
} WPoly;

typedef struct {
    short x, y, w, h;
    u8 u, pad9, v, padB;
    u16 tpage, clut;
} WSpr;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    short w, h;
} TILE;

short gWaterMode; /* water mode */
short gWaterBaseLevel; /* water base level */
WSpr *gWaterSprite; /* water sprite */
short gWaterLevel; /* water level */
short gPrevWaterLevel; /* previous water level */
extern short kWaterWaveParams[];
extern short gCameraXByDepth[];
extern OTBUF gOtWater[];
short MathNestedSine(short a, short *m);
void SetTile();
void SetPolyFT4();

extern short gFileCacheStates[]; /* cache slot state, 32 entries */
extern char gFileCacheNames[][32]; /* cache slot names */
extern int gFileCacheBuffers[];
extern int gFileCacheSizes[];

int strcmp(char *a, char *b);
void strncpy(void *dst, void *src, int n);


int FileCacheReclaim(char *name)
{
    short i;
    int a;
    int b;

    for (i = 0; i < 0x20; i++) {
        if (gFileCacheStates[i] == 2 && strcmp(gFileCacheNames[i], name) == 0) {
            a = gFileCacheBuffers[i];
            b = gFileCacheSizes[i];
            for (; i > 0; i--) {
                gFileCacheBuffers[i] = gFileCacheBuffers[i - 1];
                gFileCacheSizes[i] = gFileCacheSizes[i - 1];
                gFileCacheStates[i] = gFileCacheStates[i - 1];
                strncpy(gFileCacheNames[i], gFileCacheNames[i - 1], 0x20);
            }
            gFileCacheBuffers[0] = a;
            gFileCacheSizes[0] = b;
            gFileCacheStates[0] = 1;
            strncpy(gFileCacheNames[0], name, 0x20);
            return a;
        }
    }
    return 0;
}

int HeapAlloc();
void HeapFree();

static inline int FileCacheEvictInline(void)
{
    short i;

    for (i = 0x1F; i >= 0; i--) {
        if (gFileCacheStates[i] == 2) {
            break;
        }
    }
    if (i >= 0) {
        gFileCacheStates[i] = 0;
        HeapFree(gFileCacheBuffers[i]);
        return 0;
    }
    return 1;
}

int FileCacheAlloc(int size, char *name)
{
    short i;
    int p;

    while (!(p = HeapAlloc(size))) {
        if (FileCacheEvictInline()) {
            return 0;
        }
    }
    for (i = 0; i < 0x20; i++) {
        if (gFileCacheStates[i] == 0) {
            break;
        }
    }
    if (i >= 0x20) {
        return p;
    }
    for (; i > 0; i--) {
        gFileCacheBuffers[i] = gFileCacheBuffers[i - 1];
        gFileCacheSizes[i] = gFileCacheSizes[i - 1];
        gFileCacheStates[i] = gFileCacheStates[i - 1];
        strncpy(gFileCacheNames[i], gFileCacheNames[i - 1], 0x20);
    }
    gFileCacheBuffers[0] = p;
    gFileCacheSizes[0] = size;
    gFileCacheStates[0] = 1;
    strncpy(gFileCacheNames[0], name, 0x20);
    return p;
}

typedef struct {
    int a;
    int b;
} IntPair;

extern int gPlayerGfxFile;
extern short gFileCacheStates[];
extern char gLastFileInfo[];
extern short gMapFileSectors[];
extern int gMapFileSizes[];
extern short gEnemyFileSectors[];
extern int gEnemyFileSizes[];
int gEnemyArchiveSector;
int gMapArchiveSector;

void CdInit();
void CdSetDebug();
void *FileLoad(char *name, void *dest);
void FileRelease();
void *FileLoadPart(char *name, void *dest, int flag);
int CdPosToInt();

static inline void FileCacheClearInline(void)
{
    short i;

    for (i = 0; i < 0x20; i++) {
        gFileCacheStates[i] = 0;
    }
}

void FileSystemInit(void)
{
    int *p;
    short n;
    short i;

    CdInit();
    CdSetDebug(0);
    FileCacheClearInline();
    gPlayerGfxFile = FileLoad("\\U3PLY.BIN;1", 0);

    p = FileLoadPart("\\U3MAP.BIN;1", 0, 0x200);
    gMapArchiveSector = CdPosToInt(gLastFileInfo);
    n = p[0] >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        gMapFileSectors[i] = p[i * 2] / 2048;
        gMapFileSizes[i] = p[i * 2 + 1];
    }
    FileRelease(p);

    p = FileLoadPart("\\U3TEKI.BIN;1", 0, 0x200);
    gEnemyArchiveSector = CdPosToInt(gLastFileInfo);
    n = p[0] >> 2;
    if (n > 0x40) {
        n = 0x40;
    }
    for (i = 0; i < n; i++) {
        gEnemyFileSectors[i] = p[i * 2] / 2048;
        gEnemyFileSizes[i] = p[i * 2 + 1];
    }
    FileRelease(p);
}
