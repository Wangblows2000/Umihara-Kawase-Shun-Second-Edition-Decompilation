#include "common.h"
#include "psyq/libcd.h"
#include "psyq/strings.h"
#include "game/file.h"
#include "game/player.h"
#include "game/util.h"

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

int gEnemyArchiveSector;
int gMapArchiveSector;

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
    gMapArchiveSector = CdPosToInt(&gLastFileInfo.pos);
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
    gEnemyArchiveSector = CdPosToInt(&gLastFileInfo.pos);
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
