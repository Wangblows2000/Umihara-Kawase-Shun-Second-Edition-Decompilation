#include "common.h"
RECT *gVramRects;           /* rect allocation buffer (0x1000 bytes) */
short kVramPixelShift[4];
short gFontTPage;
short gFontClut;
int gEnemyArchiveSector;
int gLastFileSize;
int gMapArchiveSector;
RECT gClutAllocRect;            /* rect returned by ClutAlloc */
short gWallPatternMode;
short gVramRectCount;
short gVramSearchMode;
short gSpriteDefCount;
unsigned short gVramSearchHeight;
unsigned short gVramSearchWidth;

extern unsigned char gHudGlyphs[][40];

extern short gFileCacheStates[32];    /* loaded-file slot state: 0 free, 1 used, 2 release pending */
extern void *gFileCacheBuffers[32];    /* loaded-file slot buffer */
extern short gClutRowUsage[13];
extern char kMapNamePrefix[];
extern char kEnemyNamePrefix[];
extern int gMapFileSizes[];
extern int gEnemyFileSizes[];
extern short gMapFileSectors[];
extern short gEnemyFileSectors[];
extern char *kBackgroundFileNames[];
extern unsigned short kWallPatternModes[];

typedef struct {
    int unk0;
    int unk4;
    unsigned char unk8;
} LoadHdr;

typedef struct {
    short idx;      /* TIM index in archive, <0 terminates */
    short x, y;     /* VRAM image position */
    short cx, cy;   /* VRAM CLUT position */
} TexEnt;

extern TexEnt *kBackgroundTimLists[];
extern TexEnt kCommonTimList[];

typedef struct {
    char pad0[0x14];
    unsigned char unk14;
    unsigned char unk15;
    unsigned char unk16;
    unsigned char unk17;
    int unk18;
    int unk1C;
    char pad20[8];
} Obj28; /* 0x28 */

extern Obj28 gStageDefs[64];
extern char kFontFileName[];

typedef struct {
    int unk0;
    int size;
    int unk8[4];
} LoadFile; /* 0x18 */

extern LoadFile gLastFileInfo;
extern unsigned char gSectorBuffer[];
void *FileCacheReclaim(char *name);
void *FileCacheAlloc(int size, char *name);
LoadHdr *FileFind(LoadHdr *hdr, unsigned char *name);

void *FileLoadPart(char *name, void *dest, int flag);
void *FileLoad(char *name, void *dest);
void FileRelease(void *p);
void *DataUnpack(void *file, void *dest);
void HeapFree(void *p);
void *HeapAlloc(int size);
short FileCacheEvict(void);
void TimArchiveLoad(char *name, TexEnt *list);

static inline int FileCacheEvictInline2(void)
{
    short i;

    for (i = 31; i >= 0; i--) {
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

short SsVabTransBodyPartly(void *buf, int size, short vab);
short SsVabOpenHeadSticky(void *vh, int id, int spu);

typedef struct {
    short x, y;
} Pt;

typedef struct {
    short u, v;
    short w, h;
    short x;
    short y;
    short tpage;
    short clut;
} SprEnt;

extern SprEnt gSpriteDefs[];
short kPixelsPerVramUnit[4];


/* Redraws the changed span of a text line: glyphs are 8 rows x 5 bytes */
void HudUpdateGlyphs(char *old, char *str, short len, unsigned char *buf, RECT *r)
{
    short i, j;
    short first, n;
    unsigned char *dst;
    unsigned char *src;
    short c;
    short odd, stride;

    first = -1;
    n = 0;
    for (i = 0; i < len; i++) {
        if (str[i] != old[i]) {
            old[i] = str[i];
            if (first < 0) {
                first = i;
            }
            n = i - first + 1;
        }
    }
    if (first < 0) {
        return;
    }
    odd = first & 1;
    first -= odd;
    n = (n + odd + 1) & ~1;
    stride = n * 5;
    for (i = 0; i < n; i++) {
        c = str[first + i];
        dst = (unsigned char *)(i * 5 + (int)buf);
        if (c >= 0) {
            src = gHudGlyphs[c];
            for (j = 0; j < 8; j++) {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst += stride;
                src += 5;
            }
        } else {
            for (j = 0; j < 8; j++) {
                dst[0] = dst[1] = dst[2] = dst[3] = dst[4] = 0;
                dst += stride;
            }
        }
    }
    r->x += first * 10 / 4;
    r->w = n * 10 / 4;
    LoadImage(r, buf);
}

/* Writes n as 6 decimal digits, leading zeros as 0xFF (blank).
 * Each digit needs its own block-scoped `d` to match the register allocation. */
#define DIGIT(i, k)                 \
    {                               \
        int d = n / (k);            \
        c = d;                      \
        z |= d;                     \
        if (z) {                    \
            buf[i] = c;             \
            n -= d * (k);           \
        } else {                    \
            buf[i] = 0xFF;          \
        }                           \
    }

void FormatScoreDigits(unsigned char *buf, int n)
{
    short z;
    short c;

    {
        int d = n / 100000;
        c = d;
        z = d;
        if (z) {
            buf[0] = c;
            n -= d * 100000;
        } else {
            buf[0] = 0xFF;
        }
    }
    DIGIT(1, 10000)
    DIGIT(2, 1000)
    DIGIT(3, 100)
    {
        int d = n / 10;
        buf[4] = d;
        n -= d * 10;
        buf[5] = n;
    }
}

#undef DIGIT
