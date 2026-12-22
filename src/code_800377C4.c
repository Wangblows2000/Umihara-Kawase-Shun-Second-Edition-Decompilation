#include "common.h"

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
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

/* Loads a file from CD (cached copy first), retrying until it succeeds. */
void *FileLoadPart(char *name, void *dest, int size)
{
    LoadFile hdr;
    int pad[2];
    unsigned char res[8];
    void *buf;
    short retry;
    int rem;
    int r;
    int n;
    short i;

    buf = FileCacheReclaim(name);
    if (buf != NULL) {
        return buf;
    }
    for (;;) {
        buf = NULL;
        retry = 29;
        do {
            do {
                if (FileFind((LoadHdr *)&hdr, (unsigned char *)name) != NULL) {
                    break;
                }
            } while (--retry > 0);
            gLastFileInfo = hdr;
            if (retry <= 0) break;
            while (CdControl(2, &hdr, 0) == 0) {
            }
            if (retry <= 0) break;
            if (size == 0) {
                size = hdr.size;
            }
            gLastFileSize = size;
            n = (size + 3) & ~3;
            if (dest != NULL) {
                buf = dest;
            } else {
                buf = FileCacheAlloc(n + 4, name);
                if (buf == NULL) {
                    FatalError();
                }
            }
            rem = size % 2048;
            if (size >= 0x800) {
                while (CdRead(size / 2048, buf, 0x80) == 0) {
                }
                if (retry <= 0) break;
                while ((r = CdReadSync(0, res)) > 0) {
                }
                if (r == -1) {
                    retry = 0;
                    break;
                }
            }
            if (rem > 0) {
                if (size >= 0x800) {
                    CdIntToPos(CdPosToInt(&hdr) + size / 2048, &hdr);
                    while (CdControl(2, &hdr, 0) == 0) {
                    }
                    if (retry <= 0) break;
                }
                while (CdRead(1, gSectorBuffer, 0x80) == 0) {
                }
                if (retry <= 0) break;
                while ((r = CdReadSync(1, res)) > 0) {
                }
                if (r == -1) {
                    retry = 0;
                    break;
                }
                bcopy(gSectorBuffer, (char *)buf + (size - rem), rem + 1);
            }
        } while (0);
        if (retry > 0) {
            break;
        }
        if (buf != NULL && dest == NULL) {
            for (i = 0; i < 32; i++) {
                if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == buf) {
                    break;
                }
            }
            if (i < 32) {
                gFileCacheStates[i] = 0;
            }
            HeapFree(buf);
        }
    }
    return buf;
}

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
/* Loads a VAB body from CD into SPU RAM through a 128KB bounce buffer. */
short SoundLoadVabBody(char *name, void *vh)
{
    LoadFile hdr;
    int pad[2];
    unsigned char res[8];
    void *buf;
    int spu;
    short vab;
    short retry;
    int size;
    int pos;
    int chunk;
    int r;

    while ((buf = HeapAlloc(0x20000)) == NULL) {
        if (FileCacheEvictInline2() != 0) {
            FatalError();
        }
    }
    for (;;) {
        vab = -1;
        spu = -1;
        retry = 29;
        do {
            if (FileFind((LoadHdr *)&hdr, (unsigned char *)name) != NULL) {
                break;
            }
        } while (--retry > 0);
        gLastFileInfo = hdr;
        if (retry > 0) {
            while (--retry > 0) {
                if (CdControl(2, &hdr, 0) != 0) {
                    break;
                }
            }
            if (retry > 0) {
                size = hdr.size;
                spu = SpuMalloc(size);
                if (spu == -1) {
                    FatalError();
                }
                vab = SsVabOpenHeadSticky(vh, -1, spu);
                if (vab == -1) {
                    FatalError();
                }
                for (pos = 0; pos < size; pos += chunk) {
                    if (pos + 0x20000 > size) {
                        chunk = size - pos;
                    } else {
                        chunk = 0x20000;
                    }
                    while (CdRead(0x40, buf, 0x80) == 0) {
                        if (--retry > 0) {
                            break;
                        }
                    }
                    if (retry <= 0) {
                        break;
                    }
                    while ((r = CdReadSync(1, res)) > 0) {
                    }
                    if (r == -1) {
                        retry = 0;
                        break;
                    }
                    CdIntToPos(CdPosToInt(&hdr) + 0x40, &hdr);
                    while (--retry > 0) {
                        if (CdControl(2, &hdr, 0) != 0) {
                            break;
                        }
                    }
                    if (retry <= 0) {
                        break;
                    }
                    r = SsVabTransBodyPartly(buf, chunk, vab);
                    SsVabTransCompleted(1);
                    if (r == -1) {
                        FatalError();
                    }
                    if (r != -2) {
                        break;
                    }
                }
                if (retry > 0) {
                    break;
                }
            }
        }
        if (spu != -1) {
            SpuFree(spu);
        }
        if (vab >= 0) {
            SsVabClose(vab);
        }
    }
    HeapFree(buf);
    return vab;
}

short FileCacheEvict(void)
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

void *FileLoad(char *name, void *dest)
{
    return FileLoadPart(name, dest, 0);
}

void FileRelease(void *p)
{
    short i;

    if (p == NULL) {
        return;
    }
    if ((unsigned int)p <= 0x801FFFFF) {
        for (i = 0; i < 32; i++) {
            if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == p) {
                break;
            }
        }
        if (i < 32) {
            gFileCacheStates[i] = 2;
        } else {
            HeapFree(p);
        }
    }
}

LoadHdr *FileFind(LoadHdr *hdr, unsigned char *name)
{
    if (strncmp(name, kMapNamePrefix, 3) == 0) {
        hdr->unk8 = 0;
        hdr->unk4 = gMapFileSizes[name[3]];
        CdIntToPos(gMapArchiveSector + gMapFileSectors[name[3]], hdr);
    } else if (strncmp(name, kEnemyNamePrefix, 4) != 0) {
        return (LoadHdr *)CdSearchFile(hdr, name);
    } else {
        hdr->unk8 = 0;
        hdr->unk4 = gEnemyFileSizes[name[4]];
        CdIntToPos(gEnemyArchiveSector + gEnemyFileSectors[name[4]], hdr);
    }
    return hdr;
}

void FileCacheClear(void)
{
    short i;

    for (i = 0; i < 32; i++) {
        gFileCacheStates[i] = 0;
    }
}

void FileCacheDiscard(void *p)
{
    short i;

    for (i = 0; i < 32; i++) {
        if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == p) {
            break;
        }
    }
    if (i < 32) {
        gFileCacheStates[i] = 0;
    }
    HeapFree(p);
}

void FileCacheRelease(void *p)
{
    short i;

    for (i = 0; i < 32; i++) {
        if (gFileCacheStates[i] == 1 && gFileCacheBuffers[i] == p) {
            break;
        }
    }
    if (i < 32) {
        gFileCacheStates[i] = 2;
    } else {
        HeapFree(p);
    }
}

int FileGetLastSize(void)
{
    return gLastFileSize;
}

INCLUDE_RODATA("asm/nonmatchings/code_800377C4", kFontFileName);

void FontLoad(void)
{
    int *file;
    int *tim;
    unsigned short *p;
    RECT r;
    short i;

    gFontTPage = GetTPage(0, 0, 0x140, 0);
    gFontClut = GetClut(0, 0x1E0);
    file = FileLoad(kFontFileName, 0);
    tim = DataUnpack(file, 0);
    FileRelease(file);
    p = (unsigned short *)(tim + 2);
    r.x = 0;
    r.y = 0x1E0;
    r.w = 0x80;
    r.h = 1;
    LoadImage(&r, tim + 5);
    p += tim[2] / 2;
    r.x = 0x140;
    r.y = 0;
    r.w = p[4];
    r.h = p[5];
    LoadImage(&r, p + 6);
    DrawSync(0);
    DataUnpackFree(tim);
    for (i = 0; i < 64; i++) {
        gStageDefs[i].unk17 = 0;
        gStageDefs[i].unk1C = 0;
        gStageDefs[i].unk18 = 0;
        gStageDefs[i].unk14 = 0;
        gStageDefs[i].unk15 = 0;
        gStageDefs[i].unk16 = 0;
    }
}

void TimArchiveLoad(char *name, TexEnt *list)
{
    int *file;
    int *tim;
    unsigned short *p;
    RECT r;
    short i;

    file = FileLoad(name, 0);
    for (i = 0; list[i].idx >= 0; i++) {
        tim = DataUnpack((char *)file + file[list[i].idx], 0);
        p = (unsigned short *)(tim + 2);
        if (((unsigned short *)tim)[2] & 8) {
            r.x = list[i].cx;
            r.y = list[i].cy;
            r.w = p[4];
            r.h = p[5];
            LoadImage(&r, tim + 5);
            p += tim[2] / 2;
        }
        r.x = list[i].x;
        r.y = list[i].y;
        r.w = p[4];
        r.h = p[5];
        LoadImage(&r, p + 6);
        DrawSync(0);
        DataUnpackFree(tim);
    }
    FileRelease(file);
}

short VramFitRightEdge(RECT *rc)
{
    short x, y, top;
    short lo, hi;
    short i, w;

    lo = 0x200;
    hi = 0x400;
    top = rc->y - gVramSearchHeight;
    y = rc->y;
    x = rc->x;
    for (i = 0; i < gVramRectCount; i++) {
        if (gVramRects[i].y < y && top < gVramRects[i].y + gVramRects[i].h) {
            if (x < gVramRects[i].x + gVramRects[i].w) {
                if (gVramRects[i].x < hi) {
                    hi = gVramRects[i].x;
                }
            } else {
                if (lo < (short)(gVramRects[i].x + gVramRects[i].w)) {
                    lo = gVramRects[i].x + gVramRects[i].w;
                }
            }
        }
    }
    w = hi - gVramSearchWidth;
    if ((hi - (w & 0xFFC0)) << kVramPixelShift[gVramSearchMode] >= 0x100) {
        w = (hi & ~0x3F) - gVramSearchWidth;
    }
    if (w < lo) {
        return 0;
    }
    rc->y = y;
    return w + gVramSearchWidth;
}

short VramFitBottomEdge(RECT *rc)
{
    short x, y, left, top;
    short lo, hi;
    short i, w;

    left = rc->x - gVramSearchWidth;
    x = rc->x;
    top = rc->y - gVramSearchHeight;
    y = rc->y;
    if (((short)x - (left & 0xFFC0)) << kVramPixelShift[gVramSearchMode] > 0x100) {
        x &= 0xFFC0;
        left = x - gVramSearchWidth;
    }
    if ((top ^ y) & 0xFF00) {
        y = gVramSearchHeight + (y & ~0xFF);
    }
    lo = 0x100;
    hi = 0x1FF;
    for (i = 0; i < gVramRectCount; i++) {
        if (gVramRects[i].x < x && left < gVramRects[i].x + gVramRects[i].w) {
            if (y < gVramRects[i].y + gVramRects[i].h) {
                if (gVramRects[i].y < hi) {
                    hi = gVramRects[i].y;
                }
            } else {
                if (lo < (short)(gVramRects[i].y + gVramRects[i].h)) {
                    lo = gVramRects[i].y + gVramRects[i].h;
                }
            }
        }
    }
    w = hi - gVramSearchHeight;
    if (w < lo) {
        return 0;
    }
    rc->x = x;
    return w + gVramSearchHeight;
}

typedef struct {
    short x, y;
} Pt;

/* Finds a free VRAM area of w x h (w in pixels at the given depth mode). */
RECT *VramAlloc(short w, short h, short mode)
{
    Pt pts[1025];
    short flags[1025];
    short n;
    short x, y;
    short i, j, k;
    RECT *r;
    int s;

    gVramSearchMode = mode;
    s = kVramPixelShift[mode];
    pts[0].x = 0x400;
    pts[0].y = 0x1FF;
    gVramSearchHeight = h;
    flags[0] = 0;
    gVramSearchWidth = (w + (1 << s) - 1) >> s;
    n = 1;
    x = y = 0;
    for (i = 0; i < gVramRectCount; i++) {
        x = gVramRects[i].x + gVramRects[i].w;
        y = gVramRects[i].y;
        if (gVramRects[i].y - (short)gVramSearchHeight >= 0x100) {
            for (j = 0; j < n; j++) {
                if (pts[j].x < x) {
                    break;
                }
                if (x == pts[j].x && pts[j].y < y) {
                    break;
                }
            }
            for (k = n; k > j; k--) {
                pts[k] = pts[k - 1];
                flags[k] = flags[k - 1];
            }
            n++;
            pts[j].x = x;
            pts[j].y = y;
            flags[j] = 0;
        }
        y = gVramRects[i].y + gVramRects[i].h;
        x = gVramRects[i].x;
        if (gVramRects[i].x - (short)gVramSearchWidth >= 0x200) {
            for (j = 0; j < n; j++) {
                if (pts[j].x < x) {
                    break;
                }
                if (x == pts[j].x && pts[j].y < y) {
                    break;
                }
            }
            for (k = n; k > j; k--) {
                pts[k] = pts[k - 1];
                flags[k] = flags[k - 1];
            }
            n++;
            pts[j].x = x;
            pts[j].y = y;
            flags[j] = 1;
        }
    }
    for (i = 0; i < n; i++) {
        if (flags[i] == 0) {
            x = VramFitRightEdge((RECT *)&pts[i]);
            if (x != 0) {
                y = pts[i].y;
                break;
            }
        } else {
            y = VramFitBottomEdge((RECT *)&pts[i]);
            if (y != 0) {
                x = pts[i].x;
                break;
            }
        }
    }
    if (i < n) {
        if (gVramRectCount >= 0x200) {
            FatalError();
            return NULL;
        }
        i = gVramRectCount++;
        gVramRects[i].x = x - gVramSearchWidth;
        gVramRects[i].y = y - gVramSearchHeight;
        gVramRects[i].w = gVramSearchWidth;
        gVramRects[i].h = gVramSearchHeight;
        return &gVramRects[gVramRectCount - 1];
    }
    FatalError();
    return NULL;
}

/* Allocates a 16px-granular slot in CLUT rows 0x1F2..0x1FE (bitmap gClutRowUsage). */
RECT *ClutAlloc(short w)
{
    short k;
    unsigned short mask;
    unsigned short bits;
    short i, j;

    k = (w + 15) >> 4;
    mask = ~(0xFFFF << k);
    for (i = 12; i >= 0; i--) {
        bits = gClutRowUsage[i];
        if (bits == 0xFFFF) {
            continue;
        }
        for (j = 0; j < 17 - k; j++) {
            if ((bits & mask) == 0) {
                int jj = j;
                gClutRowUsage[i] |= mask << jj;
                gClutAllocRect.x = jj << 4;
                gClutAllocRect.y = i + 0x1F2;
                gClutAllocRect.w = w;
                gClutAllocRect.h = 1;
                return &gClutAllocRect;
            }
            bits >>= 1;
        }
    }
    FatalError();
    return NULL;
}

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

/* Uploads a sprite set (CLUTs + images) to VRAM, appends entries to gSpriteDefs.
 * Returns the index of the first new entry. x and w double as the colour count
 * of the current CLUT row and the maximum per row in the first loop. */
short SpriteSetLoad(void *data)
{
    short count;
    short first;
    short clut;
    short mode;
    short i;
    short *p;
    short *q;
    int ofs;
    RECT *r;
    SprEnt *e;
    short x, y, w, h;

    first = gSpriteDefCount;
    p = data;
    count = (*(short *)(p + 2) - 8) / 12;
    switch (p[0]) {
    default:
        mode = 1;
        break;
    case 4:
        mode = 0;
        break;
    case 8:
        mode = 1;
        break;
    case 16:
    case 24:
        mode = 2;
        break;
    }
    clut = 0;
    if (p[1] != 0) {
        w = 1 << p[0];
        q = (short *)((char *)p + *(int *)(p + 2));
        for (i = p[1]; i > 0; i -= x) {
            x = i;
            if (w < i) {
                x = w;
            }
            r = ClutAlloc(x);
            LoadImage(r, q);
            q += x;
            clut = GetClut(r->x, r->y);
        }
    }
    q = p + 4;
    for (i = 0; i < count; i++) {
        x = *q++;
        y = *q++;
        w = *q++;
        h = *q++;
        ofs = *(int *)q;
        q += 2;
        if (ofs < 0) {
            if (gSpriteDefCount >= 0x100) {
                FatalError();
            }
            gSpriteDefs[gSpriteDefCount] = gSpriteDefs[first + (unsigned short)ofs];
            gSpriteDefCount++;
        } else {
            r = VramAlloc(w, h, mode);
            LoadImage(r, (char *)p + ofs);
            if (gSpriteDefCount >= 0x100) {
                FatalError();
            }
            e = &gSpriteDefs[gSpriteDefCount];
            e->u = x;
            e->v = y;
            e->w = w;
            e->h = h;
            gSpriteDefCount++;
            x = r->x;
            y = r->y;
            e->tpage = GetTPage(mode, 0, x & 0xFFC0, r->y & 0xFF00);
            e->x = (x - (x & 0xFFC0)) * kPixelsPerVramUnit[mode];
            e->y = y & 0xFF;
            e->clut = clut;
        }
    }
    return first;
}

void BackgroundLoadTextures(short n)
{
    RECT r;

    r.x = 0x200;
    r.y = 0;
    r.w = 0x200;
    r.h = 0x200;
    ClearImage(&r, 0, 0, 0);
    TimArchiveLoad("\\BGS.BIN;1", kCommonTimList);
    TimArchiveLoad(kBackgroundFileNames[n], kBackgroundTimLists[n]);
    gWallPatternMode = kWallPatternModes[n];
}

void SpriteDefsReset(void)
{
    gSpriteDefCount = 0;
}

void VramAllocInit(void)
{
    short i;

    if (gVramRects == NULL) {
        while ((gVramRects = HeapAlloc(0x1000)) == NULL) {
            if (FileCacheEvict() != 0) {
                FatalError();
            }
        }
    }
    gVramRectCount = 0;
    for (i = 0; i < 13; i++) {
        gClutRowUsage[i] = 0;
    }
}

void VramAllocFree(void)
{
    DrawSync(0);
    if (gVramRects != NULL) {
        HeapFree(gVramRects);
        gVramRects = NULL;
    }
}

void StageInitStub(void)
{
}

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
